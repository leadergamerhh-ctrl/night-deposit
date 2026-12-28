// Nickel Rain core: everything the player does in a job. Part of NRJob.h.
#pragma once

namespace nr {

inline Job::Job(const JobSetup& S) : Setup(S), T(JobTune::For(S.Level)), H(S.Seed, S.Level, S.Bag, S.Counters), W(H.Map), Rng(S.Seed + 5u) {
	H.bJob = true; Cues.reserve(400); Cops.reserve(48); Civs.reserve(16); Queue.reserve(48); Words.reserve(32); Bags.reserve(12); Drops.reserve(24); Gas.reserve(16);
	if (S.Tricks & SteelLining) T.Armour += 20.f;
	if (S.Tricks & SpareRope) { T.Ropes += 4; T.TieTime = 1.f; }
	if (S.Tricks & OldFriend) T.CarAfter -= 25.f;
	if (S.Tricks & MuleStraps) for (float& B : T.BagSpeed) B = 1.f - (1.f - B) * 0.5f;
	Me.Gun[0] = S.Gun == EGun::Alderman ? EGun::Riveter : S.Gun; Me.Gun[1] = EGun::Alderman;
	for (int K = 0; K < 2; ++K) { Me.Mag[K] = Def(Me.Gun[K]).Magazine; Me.Reserve[K] = Def(Me.Gun[K]).Reserve; }
	Me.Health = T.Health; Me.Armour = T.Armour; Me.Ropes = T.Ropes; Me.Kits = S.Deploy == EDeploy::None ? 0 : 1; Me.At = Me.Last = W.Nearest(Pt{7.6f, -2.2f}); Me.Yaw = 1.2f;
	Bit.Seconds = T.DrillTime * (S.Tricks & OiledBit ? 0.85f : 1.f) * (S.Counters.count(ECounter::ReinforcedSafe) ? 1.3f : 1.f);
	const int Jams = std::max(1, T.Jams - (S.Tricks & OiledBit ? 1 : 0)); for (int K = 0; K < Jams && K < 3; ++K) Bit.JamAt[K] = (float(K) + Rng.In(0.35f, 0.85f)) / float(Jams);
	for (const auto& G : jobmap::Shelf) Counters.push_back(Counter{G.At, G.Stand, G.Kind, G.Kind == EBag::Furs ? 1 : 0});
	for (int K = 0; K < 2; ++K) for (const Spot& P : W.Spawns()) { float L = 0.f; Pt Q = W.Nearest(P.At); for (const Pt& N : W.Path(Q, W.Nearest(K ? jobmap::BackOut : jobmap::FrontOut))) { L += Q.Dist(N); Q = N; } WayIn[K].push_back(L > 0.f ? L : 200.f); }
	bRoadblock = S.Counters.count(ECounter::Roadblock) > 0; bOpen = S.OpenFor > 0.f; W.bShutterOpen = bOpen; ClockDue = T.ClockEvery + (bOpen ? S.OpenFor : 0.f); PunchesLeft = T.CrewPunches;
	bCarInAlley = true; CarAt = jobmap::CarAlley; CarYaw = 1.5708f; Car = ECarState::Here; CarSlot = W.Park(CarAt, Pt{-1.f, 0.f}, 0);
	const EKind K[] = {EKind::Dot, EKind::Sal, EKind::Augie}; const int G[] = {3, 1, 2}; const Pt P[] = {{7.6f, 13.2f}, {1.6f, 13.4f}, {3.4f, 13.2f}};
	for (int I = 0; I < 3; ++I) { Mate& M = Crew[I]; M.Id = 100 + I; M.Kind = K[I]; M.Gun = G[I]; M.At = M.Last = M.Goal = M.Slot = W.Nearest(P[I]); M.Face = Pt{0.f, -1.f}; M.Health = T.MateHealth; M.Armour = T.MateArmour; M.Mag = Guns[G[I]].Magazine; M.NextThink = 0.1f * float(I); }
	const Pt Places_[] = {jobmap::ClerkAt, {2.9f, 2.1f}, {0.2f, 2.6f}, {0.9f, 1.2f}, {2.6f, 5.7f}}; // clerk and customers
	const auto Person = [&](Pt At, bool bIn) { Civ C; C.Id = 400 + int(Civs.size()); C.Kind = Rng.Below(2) ? EKind::Woman : EKind::Man; C.At = C.Last = C.Goal = W.Nearest(At); C.bInside = bIn; C.Task = bIn ? ECiv::Browse : ECiv::Stroll; C.NextThink = Rng.In(0.f, 4.f); C.Face = Heading(Rng.In(-3.f, 3.f)); Civs.push_back(C); };
	if (bOpen) for (int I = 0; I < T.CivInside && I < 5; ++I) { Person(Places_[I], true); Civs.back().bClerk = I == 0; }
	if (!S.bKeepStreetEmpty) for (int I = 0; I < T.CivStreet; ++I) Person(Pt{Rng.In(-24.f, 30.f), I % 2 ? -17.6f : -2.4f}, false);
	if (S.Counters.count(ECounter::Sergeant)) { Cop& C = AddCop(EKind::Sergeant, W.Nearest(Pt{-6.5f, -2.2f}), 0); C.Task = ECop::Search; C.Goal = C.At; }
}

inline void Job::Tick(float Dt) {
	for (Dt = std::clamp(Dt, 0.f, 0.5f); Dt > 1e-6f && !Over(); Dt -= 0.05f) {
		const float D = std::min(Dt, 0.05f); Clock += D; PathsLeft = 2; ++Turn;
		if (Stage == EJobStage::Getaway) { Was = In.Buttons; continue; }
		StepMe(D);
		// the quiet half sees the player only where it can matter: masked, after closing time, or behind the counter
		const bool bIn = W.Inside(Me.At) && !Me.bDown; bStaff = bIn && Me.At.Y > 6.9f;
		H.Stage = bIn && (Me.bMasked || !bOpen || bStaff) ? EStage::Inside : EStage::Outside;
		H.bLoud = Loud(); H.Wren.At = Me.At; H.Wren.Face = Heading(Me.Yaw); H.Wren.Speed = Me.Speed * (Setup.Tricks & SoftSoles ? 0.67f : 1.f); H.Wren.bCrouched = Me.bCrouched; H.Wren.bSprinting = Me.bSprinting; H.Wren.Health = 50; H.Wren.Stamina = std::max(0.3f, H.Wren.Stamina);
		H.Tick(D);
		for (const Cue& C : H.Cues) if (C.What != ECue::Escaped && C.What != ECue::Caught) Say(EJobCue(int(C.What)), C.Who, C.At);
		H.Cues.clear();
		if (H.Wren.Stun > Me.Stun) Me.Stun = H.Wren.Stun;
		if (const int Lost = 50 - H.Wren.Health; Lost > 0 && !Over()) { HurtMe(float(Lost) * (100.f / float(H.T.ThiefHealth)) + T.Armour * 0.25f, 1, Me.At + Heading(Me.Yaw)); }
		if (H.bPoliceCalled && Quietly()) GoLoud(H.bBell ? 0 : 1);
		if (H.bSafeOpened && Bit.State != EDrill::Done) OpenSafe();
		StepPeople(D); StepClock(D); StepDrill(D); StepCar(D); StepBags(D);
		for (int I = 0; I < 3; ++I) StepMate(I, D);
		StepPolice(D); StepGas(D); Apart(D);
		if (Stage != EJobStage::Paid && Stage != EJobStage::Lost && !Standing()) Lose();
	}
}

inline bool Job::GetPath(Pt A, Pt B, std::vector<Pt>& Out) { if (PathsLeft <= 0) return false; --PathsLeft; Out = W.Path(A, B); return true; }
inline void Job::TurnTo(Body& B, Pt Dir, float Step) {
	if (Len(Dir) < 0.01f) return;
	const float A = std::atan2(B.Face.Y, B.Face.X), D = std::clamp(WrapAngle(std::atan2(Dir.Y, Dir.X) - A), -Step, Step); B.Face = Pt{std::cos(A + D), std::sin(A + D)};
}
// Nobody stands inside anybody else. Those who are standing still give way to those who walk.
inline void Job::Apart(float Dt) {
	Body* All[80]; int N = 0;
	for (Mate& M : Crew) if (M.Task != EMate::InCar && M.Task != EMate::Arrested) All[N++] = &M;
	for (Cop& C : Cops) if (C.bUp && C.Z < 1.f && N < 80) All[N++] = &C;
	for (Civ& C : Civs) if (C.Task != ECiv::Gone && N < 80) All[N++] = &C;
	const auto Push = [&](Body& B, Pt By) { const Pt Q = W.Slide(B.At, By); if (W.Free(Q)) B.At = Q; };
	for (int A = 0; A < N; ++A) {
		if (!Me.bInCar) if (const Pt D = All[A]->At - Me.At; std::fabs(D.X) < 0.6f && std::fabs(D.Y) < 0.6f && Len(D) < 0.6f) { // pushed by the player: step aside
			const Pt N1 = Len(D) > 0.02f ? Norm(D) : Pt{1.f, 0.f}; Push(*All[A], N1 * std::min(0.6f - Len(D), Dt * 3.2f));
			if (All[A]->Id >= 100 && All[A]->Id < 103 && Me.Speed > 0.5f) { Mate& M = Crew[All[A]->Id - 100]; const Pt F = Heading(Me.Yaw), S{F.Y, -F.X}; M.Aside = 0.9f; M.AsideTo = M.At + S * (S.X * D.X + S.Y * D.Y >= 0.f ? 1.1f : -1.1f); }
		}
		for (int B = A + 1; B < N; ++B) { const Pt D = All[B]->At - All[A]->At; if (std::fabs(D.X) > 0.55f || std::fabs(D.Y) > 0.55f) continue; const float L = Len(D); if (L > 0.55f) continue;
			const Pt N1 = L > 0.02f ? Norm(D) : Pt{std::cos(float(A)), std::sin(float(A))}; const float K = std::min(0.55f - L, Dt * 1.6f); Push(*All[B], N1 * (All[B]->Speed > All[A]->Speed + 0.5f ? 0.3f * K : K)); Push(*All[A], N1 * -(All[A]->Speed > All[B]->Speed + 0.5f ? 0.3f * K : K)); }
	}
}
// Follow a path; opens the doors inside the shop. True on arrival. The shop's outer doors stop everyone here.
inline bool Job::WalkOn(Body& B, std::vector<Pt>& Path, float Speed, float Dt) {
	B.Speed = 0.f; if (Path.empty()) return true;
	float Left = Speed * Dt; const Pt Start = B.At;
	while (Left > 1e-5f && !Path.empty()) {
		const Pt To = Path.front(); const float D = B.At.Dist(To); if (D < 0.05f) { Path.erase(Path.begin()); continue; }
		if (W.Inside(B.At)) for (Door& Dr : H.Map.Doors) if (!Dr.bOpen && Dr.At.Dist(B.At) < 0.9f && Room::Crosses(Dr, B.At, B.At + Norm(To - B.At) * 1.1f)) { Dr.bOpen = true; Say(EJobCue::DoorOpen, B.Id, Dr.At); }
		const Pt Was_ = B.At, Next = D <= Left ? To : B.At + Norm(To - B.At) * Left; B.At = W.Slide(B.At, Next - B.At);
		if (B.At.Dist(To) < 0.05f) Path.erase(Path.begin()); Left -= std::max(Was_.Dist(B.At), Left * 0.34f);
	}
	B.Speed = B.At.Dist(Start) / Dt; TurnTo(B, (Path.empty() ? B.At : Path.front()) - Start, Dt * 9.f); return Path.empty();
}

inline bool Job::SwitchGun(int Slot) {
	Slot = Slot < 0 ? 1 - Me.Slot : Slot & 1; if (Slot == Me.Slot || Me.Switch > 0.f || (Me.bDown && Slot == 0)) return false;
	Me.Slot = Slot; Me.Switch = 0.55f * (Setup.Tricks & QuickHands ? 0.75f : 1.f); Me.ReloadLeft = 0.f; Say(EJobCue::GunSwitch, 0, Me.At, 1.2f, float(int(Me.Gun[Slot]))); return true;
}
inline SafeLock::EEvent Job::Dial(int Dir) { return bDialling && Me.Stun <= 0.f ? H.Turn(Dir) : SafeLock::EEvent::None; }
inline bool Job::Handle() { return bDialling && H.PullHandle(); }

inline void Job::StepMe(float Dt) {
	Hero& M = Me; const uint32_t B = In.Buttons, New = B & ~Was; Was = B;
	M.Last = M.At; M.Yaw = std::isfinite(In.Yaw) ? WrapAngle(In.Yaw) : M.Yaw; M.Pitch = std::isfinite(In.Pitch) ? std::clamp(In.Pitch, -1.4f, 1.4f) : M.Pitch;
	M.HurtAgo += Dt; M.FireIn = std::max(0.f, M.FireIn - Dt); M.Switch = std::max(0.f, M.Switch - Dt); M.MeleeIn = std::max(0.f, M.MeleeIn - Dt); M.Stun = std::max(0.f, M.Stun - Dt); M.Tear = std::max(0.f, M.Tear - Dt * 0.5f);
	const float Back = std::exp(-T.RecoilFall * Dt); M.RecoilPitch *= Back; M.RecoilYaw *= Back; M.Speed = 0.f; SayIn -= Dt;
	if (M.bTaken) return;
	if (M.bInCar) { M.bCrouched = M.bSprinting = false; M.At = CarAt; if (New & BtnUse) { M.bInCar = false; M.At = M.Last = W.Nearest(CarAt + Heading(M.Yaw) * 1.8f); bOffered = true; CarIn = 0.f; for (Mate& C : Crew) if (C.Up()) { if (C.Task == EMate::InCar) C.At = C.Last = W.Nearest(CarAt + Pt{float(C.Id - 101) * 0.8f, -1.8f}); C.Task = EMate::Follow; C.Order = EOrder::Follow; C.NextThink = 0.f; } Say(EJobCue::OutOfCar, 0, M.At); return; }
		if (M.HurtAgo > T.ArmourWait) M.Armour = std::min(T.Armour, M.Armour + T.ArmourFill * Dt); M.bAiming = (B & BtnAim) && M.ReloadLeft <= 0.f; StepGuns(Dt, true); return; }
	if (M.HurtAgo > T.ArmourWait && M.Armour < T.Armour && !M.bDown) { if (M.Armour <= 0.f) Say(EJobCue::ArmourBack, 0, M.At); M.Armour = std::min(T.Armour, M.Armour + T.ArmourFill * Dt); }
	if (M.HurtAgo > T.HealWait && !M.bDown && M.Health < T.HealTo) M.Health = std::min(T.HealTo, M.Health + T.HealRate * Dt);
	float X = std::clamp(std::isfinite(In.MoveX) ? In.MoveX : 0.f, -1.f, 1.f), Y = std::clamp(std::isfinite(In.MoveY) ? In.MoveY : 0.f, -1.f, 1.f); if (const float L = std::hypot(X, Y); L > 1.f) { X /= L; Y /= L; }
	M.bCrouched = (B & BtnCrouch) && !M.bDown; const LootBag* Bag = M.Bag ? FindBag(M.Bag) : nullptr;
	const bool bGun = M.bMasked && !bDialling && M.Busy.Do == EDo::None && M.Stun <= 0.f; M.bAiming = bGun && (B & BtnAim) && M.ReloadLeft <= 0.f;
	M.bSprinting = (B & BtnSprint) && Y > 0.3f && !Bag && !M.bAiming && !M.bDown && M.Stamina > 0.03f && !(B & BtnFire); if (M.bSprinting) M.bCrouched = false;
	M.Stamina = std::clamp(M.Stamina + Dt * (M.bSprinting ? -0.12f : 0.15f), 0.f, 1.f);
	if (bDialling && (std::hypot(X, Y) > 0.4f || M.bDown || !H.AtSafe() || M.Stun > 0.f)) bDialling = false;
	if (M.Busy.Do == EDo::None && !bDialling && M.Stun <= 0.f && std::hypot(X, Y) > 0.05f) {
		const Pt F = Heading(M.Yaw), R{F.Y, -F.X}; const float V = (M.bDown ? T.Crawl : M.bCrouched ? T.Sneak : M.bAiming ? T.AimWalk : M.bSprinting ? T.Sprint : T.Walk) * (Bag ? T.BagSpeed[int(Bag->Kind)] : 1.f) * (M.Tear > 0.3f ? 0.8f : 1.f);
		M.At = W.Slide(M.At, (F * Y + R * X) * (V * Dt)); M.Speed = M.At.Dist(M.Last) / Dt;
	} else if (!W.Free(M.At)) M.At = W.Slide(M.At, Heading(M.Yaw) * 0.001f);
	if (Loud()) { if ((StepNoise -= Dt) <= 0.f && M.Speed > 1.8f) { StepNoise = 0.45f; Ears(M.At, M.bSprinting ? 14.f : 7.f, 0); } if (M.At.Dist(CampAt) > T.CampRadius) { CampAt = M.At; CampFor = 0.f; } else CampFor += Dt; }

	if (M.bDown) {
		M.DownLeft -= Dt * (M.ReviveFor > 0.f ? 0.f : 1.f); if (Setup.Tricks & SecondWind && !bWind && T.DownTime - M.DownLeft > 6.f) { bWind = true; RaiseMe(40.f); }
		else if (M.DownLeft <= 0.f) { M.bDown = false; M.bTaken = true; HomeIn = -1.f; TakenFor = 0.f; if (M.Bag) if (LootBag* L = FindBag(M.Bag)) { L->By = -2; L->At = M.At; M.Bag = 0; } Say(EJobCue::MateTaken, 0, M.At); }
	}
	// mask
	if ((B & BtnMask) && !M.bDown && M.Busy.Do == EDo::None && !(M.bMasked && Stage != EJobStage::Quiet)) {
		if (M.Mask >= 0.f && (M.Mask += Dt) >= T.MaskTime) { M.Mask = -1.f; if (!M.bMasked) { M.bMasked = true; Say(EJobCue::MaskOn, 0, M.At); if (Stage == EJobStage::Look) Stage = EJobStage::Quiet; } else Order(EOrder::Follow); }
	} else M.Mask = B & BtnMask ? M.Mask : 0.f;
	if (New & BtnShout) Shout();
	if (!M.bDown && M.bMasked) { if (New & BtnThrow) ThrowBag(); if (New & BtnMelee) Melee(); if (New & BtnGadget) UseGadget();
		if ((New & BtnDeploy) && M.Kits > 0 && M.Busy.Do == EDo::None && M.Bag == 0) { --M.Kits; Kits.push_back(Kit{NewId(), Setup.Deploy, W.Slide(M.At, Heading(M.Yaw) * 0.7f), 3}); Say(EJobCue::Deployed, 0, Kits.back().At, 0.2f, float(int(Setup.Deploy))); } }
	bool bChased = false; if (Stage == EJobStage::Quiet) for (const Guard& G : H.Guards) bChased |= G.Up() && G.Task == ETask::Chase && G.At.Dist(M.At) < 2.6f;
	H.SetBlock(bChased && (B & BtnAim)); if (bChased) M.bAiming = false;
	StepUse(Dt); StepGuns(Dt, bGun && !M.bInCar);
	for (Drop& D : Drops) if (D.Left > 0.f && !M.bDown && D.At.Dist(M.At) < T.AmmoReach) { // whatever you carry, some of it fits
		bool bUse = false; for (int K = 0; K < 2; ++K) { const GunDef& G = Def(M.Gun[K]); if (M.Reserve[K] < G.Reserve) { M.Reserve[K] = std::min(G.Reserve, M.Reserve[K] + int(std::ceil(float(G.Reserve) * T.AmmoShare * (float(M.Reserve[K]) < float(G.Reserve) * T.AmmoLow ? 2.f : 1.f) - 1e-3f))); bUse = true; } }
		if (bUse) { D.Left = 0.f; Say(EJobCue::AmmoTaken, 0, D.At, 0.1f); } }
}

// ---- hands ----
inline JobOffer Job::Nearby() const {
	JobOffer Best; float Low = 0.6f; const Pt F = Heading(Me.Yaw); using namespace jobmap;
	if (Me.bDown || Me.bTaken || Me.bInCar || Over() || Stage == EJobStage::Getaway || bDialling) return Best;
	const auto Try = [&](Pt At, float Reach, EDo Do, int With, float Seconds, float Extra = 0.f) {
		const float D = At.Dist(Me.At); if (D > Reach) return; const Pt To = Norm(At - Me.At); const float Look = D < 0.35f ? 0.7f : To.X * F.X + To.Y * F.Y; if (Look < 0.1f && D > 0.6f) return;
		if (const float S = D / Reach * 0.5f - 0.6f * Look - Extra; S < Low) { Low = S; Best = JobOffer{Do, With, Seconds, At}; } };
	const bool bIn = W.Inside(Me.At), bQuiet = Quietly();
	for (size_t K = 0; K < H.Map.Doors.size(); ++K) if (bIn) Try(H.Map.Doors[K].At, 1.15f, EDo::OpenDoor, int(K), 0.f, -0.2f);
	if (!Me.bMasked) return Best;
	if (H.WayOpened[0] || W.bBackOpen || bIn) Try(BackDoor, 1.5f, EDo::OpenDoor, 4, 0.f, -0.2f); else Try(BackDoor, 1.5f, EDo::PryBack, 0, T.PryTime + (Setup.Counters.count(ECounter::GuardedDoors) ? T.CounterExtra : 0.f));
	if (W.bShutterOpen || bIn) Try(FrontDoor, 1.45f, EDo::OpenDoor, 3, 0.f, -0.2f); else if (Setup.Counters.count(ECounter::SteelShutter)) Try(FrontDoor, 1.5f, EDo::CrankShutter, 0, T.CrankTime); else Try(FrontDoor, 1.5f, EDo::SmashFront, 0, T.FrontTime);
	if (bQuiet && !bIn) { Try(SkyOut, 1.4f, EDo::Skylight, 0, T.SkylightTime + (Setup.Counters.count(ECounter::LockedSkylights) ? T.CounterExtra : 0.f)); Try(GrateOut, 1.3f, EDo::Grate, 0, T.GrateTime + (Setup.Counters.count(ECounter::WeldedGrates) ? T.CounterExtra : 0.f)); }
	if (bIn) {
		Try(ToPt(pawnshop::FuseStand), 1.2f, EDo::Lever, 0, 0.5f, H.Map.Power[2] ? -0.15f : 0.3f); if (!H.bLineCut && bQuiet) Try(H.LineBox(), 1.1f, EDo::CutLine, 0, 2.2f, -0.1f);
		if (Setup.Counters.count(ECounter::BatteryBell) && !bBattery && bQuiet) Try(Battery, 1.2f, EDo::CutBattery, 0, 2.5f);
		if (bQuiet && Me.bKey && PunchesLeft > 0 && ClockDue < 45.f) Try(ClockStand, 1.2f, EDo::PunchClock, 0, 0.8f, 0.2f);
		if (!H.bSafeOpened) { if (Bit.State == EDrill::None) { Try(ToPt(pawnshop::SafeStand), 1.1f, EDo::Dial, 0, 0.f, Me.bCrouched ? 0.2f : -0.2f); Try(ToPt(pawnshop::SafeStand), 1.1f, EDo::PlaceDrill, 0, T.DrillPlace); } else if (Bit.State == EDrill::Jammed) Try(ToPt(pawnshop::SafeStand), 1.4f, EDo::FixDrill, 0, T.FixTime, 0.3f); }
		else if (SafeTaken < 3 && !Me.Bag) Try(ToPt(pawnshop::SafeStand), 1.2f, EDo::TakeSafe, SafeTaken, 1.2f, 0.1f);
		for (size_t K = 0; K < Counters.size(); ++K) if (Counters[K].State < 2 && !Me.Bag) Try(Counters[K].Stand, 1.15f, Counters[K].State ? EDo::BagGoods : EDo::Smash, int(K), Counters[K].State ? T.BagTime : T.SmashTime, -0.05f);
	}
	if (bQuiet) for (const Guard& G : H.Guards) {
		if (G.Up()) { const Pt D = Norm(Me.At - G.At); if (G.Task != ETask::Chase && (D.X * G.Face.X + D.Y * G.Face.Y < 0.1f || G.Stagger > 0.f) && W.Inside(G.At) && W.Walls(G.At, Me.At) == 0) Try(G.At, 1.3f, EDo::Takedown, G.Id, G.bPolice ? 2.2f : 1.4f, 0.5f); }
		else if (G.DownFor > -100.f && Me.Ropes > 0) Try(G.At, 1.2f, EDo::Tie, G.Id, T.TieTime, 0.1f); }
	if (Me.Ropes > 0) { for (const Civ& C : Civs) if (C.Task == ECiv::Floor) Try(C.At, 1.3f, EDo::Tie, C.Id, T.TieTime); for (const Cop& C : Cops) if (C.Task == ECop::Surrender && !C.bTied) Try(C.At, 1.4f, EDo::Tie, C.Id, T.TieTime, 0.2f); }
	if (bPhone && TradesLeft > 0 && HomeIn < 0.f && !bCivHurt && Hostages() > 0) { if (!H.bLineCut) Try(ToPt(pawnshop::ShopPhone), 1.6f, EDo::Trade, -1, T.TradeTime, 0.5f); else for (const Civ& C : Civs) if (C.Task == ECiv::Tied) Try(C.At, 1.4f, EDo::Trade, C.Id, T.TradeTime * 3.f, 0.2f); } // the captain is on the line
	for (int I = 0; I < 3; ++I) if (Crew[I].Down()) Try(Crew[I].At, 1.5f, EDo::Revive, I, T.ReviveTime, 0.6f);
	if (!Me.Bag) for (const LootBag& B : Bags) if (B.By == -2 && !B.bLoaded && B.Fly <= 0.f) Try(B.At, 1.3f, EDo::PickBag, B.Id, 0.35f, 0.05f);
	if (CarHere()) { if (Me.Bag) Try(CarAt, T.LoadReach, EDo::LoadBag, Me.Bag, 0.3f, 0.6f); else if (BagsLoaded() >= T.BagsNeeded) Try(CarAt, 2.9f, EDo::EnterCar, 0, 1.f, 0.1f); }
	for (const Kit& K : Kits) if (K.Left > 0) Try(K.At, 1.3f, K.Kind == EDeploy::DoctorsBag ? EDo::UseDoctor : EDo::UseCrate, K.Id, K.Kind == EDeploy::DoctorsBag ? 2.f : 1.f, Me.Health < 50.f || Me.Downs > 0 ? 0.2f : -0.1f);
	return Best;
}
inline void Job::StepUse(float Dt) {
	Hero& M = Me; const bool bHeld = (In.Buttons & BtnUse) != 0 && !M.bDown && M.Stun <= 0.f; const auto Let = [&] { if (M.Busy.Do == EDo::Takedown) H.Cancel(); M.Busy = {}; M.BusyFor = 0.f; };
	if (!bHeld) { bOffered = false; if (M.Busy.Do != EDo::None) Let(); return; }
	if (M.Busy.Do == EDo::None) {
		const JobOffer O = Nearby(); if (O.Do == EDo::None || (bOffered && (O.Seconds <= 0.f || O.Do == EDo::EnterCar || O.Do == EDo::PlaceDrill))) return; // a held key goes on to the next piece of the same work, never to a door or the car
		bOffered = true; if (O.Seconds <= 0.f) { Finish(O); return; }
		M.Busy = O; M.BusyFor = 0.f; M.ReloadLeft = 0.f; if (O.Do == EDo::Takedown) H.Start({EAct::Takedown, O.With, O.Seconds});
	}
	M.BusyFor += Dt;
	if (M.Busy.Do == EDo::Takedown && H.Wren.Busy != EAct::Takedown) { const Guard* G = H.Find(M.Busy.With); if (G && !G->Up()) Finish(M.Busy); Let(); return; }
	if (M.Busy.Do == EDo::Revive) { Mate& C = Crew[M.Busy.With]; if (!C.Down()) { Let(); return; } C.DownLeft += Dt; }
	if ((M.Busy.Do == EDo::PryBack || M.Busy.Do == EDo::Grate || M.Busy.Do == EDo::Skylight) && int(M.BusyFor * 4.f) != int((M.BusyFor - Dt) * 4.f)) H.AddNoise(M.Busy.Do == EDo::PryBack ? jobmap::BackIn : M.Busy.At, 1.6f);
	if (M.BusyFor >= M.Busy.Seconds && M.Busy.Do != EDo::Takedown) { const JobOffer O = M.Busy; M.Busy = {}; M.BusyFor = 0.f; Finish(O); }
}
inline int Job::NewBag(EBag K, Pt At) { LootBag B; B.Id = NewId(); B.Kind = K; B.At = At; B.Yaw = Rng.In(-3.f, 3.f); Bags.push_back(B); Say(EJobCue::BagReady, B.Id, At, 0.4f, float(int(K))); return B.Id; }
inline void Job::Finish(JobOffer O) {
	Hero& M = Me; using namespace jobmap;
	const auto Enter = [&](EWay Way, Pt In_, EFact) { const bool bWas = H.WayOpened[size_t(Way)]; H.Way = Way; H.Finish(EAct::Enter, int(Way)); (void)bWas; M.At = M.Last = W.Nearest(In_); };
	switch (O.Do) {
	case EDo::OpenDoor:
		if (O.With < 3) { Door& D = H.Map.Doors[size_t(O.With)]; D.bOpen = !D.bOpen; D.bLeftByThief = D.bOpen && !Loud(); Say(D.bOpen ? EJobCue::DoorOpen : EJobCue::DoorShut, 0, D.At); H.AddNoise(D.At, M.bCrouched ? 1.6f : 4.f); }
		else { bool& B = O.With == 3 ? W.bShutterOpen : W.bBackOpen; B = !B; Say(B ? EJobCue::DoorOpen : EJobCue::DoorShut, 0, O.At); H.AddNoise(O.At, M.bCrouched ? 2.f : 4.f); if (O.With == 4 && B) H.WayOpened[0] = true; }
		break;
	case EDo::PryBack: { const Pt At = M.At; Enter(EWay::BackDoor, At, EFact::EntryDoor); M.At = M.Last = At; W.bBackOpen = true; Say(EJobCue::DoorOpen, 0, BackDoor); break; }
	case EDo::Skylight: Enter(EWay::Skylight, ToPt(pawnshop::Ways[1].Inside), EFact::EntrySkylight); break;
	case EDo::Grate: Enter(EWay::Grate, ToPt(pawnshop::Ways[2].Inside), EFact::EntrySewer); break;
	case EDo::SmashFront: case EDo::CrankShutter: W.bShutterOpen = true; Say(O.Do == EDo::SmashFront ? EJobCue::FrontSmashed : EJobCue::ShutterUp, 0, FrontDoor); Facts.insert(EFact::EntryFront); GoLoud(3); break;
	case EDo::Lever: H.Finish(EAct::Lever, 0); if (!H.Map.Power[1]) bLeverUsed = true; break;
	case EDo::CutLine: H.Finish(EAct::CutLine, 0); Facts.insert(EFact::CutLine); break;
	case EDo::CutBattery: bBattery = true; Say(EJobCue::BatteryCut, 0, Battery); break;
	case EDo::PunchClock: --PunchesLeft; ClockDue = T.ClockEvery; MissLeft = -1.f; Say(EJobCue::ClockPunched, 0, ClockStand, 1.4f, float(PunchesLeft)); break;
	case EDo::Takedown: break;
	case EDo::PlaceDrill: Bit.State = H.Map.Power[2] ? EDrill::Running : EDrill::NoPower; Say(EJobCue::DrillPlaced, 0, ToPt(pawnshop::SafeStand)); Facts.insert(EFact::UsedDrill); break;
	case EDo::FixDrill: if (Bit.State == EDrill::Jammed) { Bit.State = EDrill::Running; Say(EJobCue::DrillFixed, 0, ToPt(pawnshop::SafeStand)); } break;
	case EDo::Dial: bDialling = true; M.bAiming = false; break;
	case EDo::TakeSafe: { static const EBag Order_[] = {EBag::Cash, EBag::Cash, EBag::Silver}; if (SafeTaken >= 3) break; if (!bPage) { bPage = true; Say(EJobCue::PageFound, 0, O.At); }
		const int Id = NewBag(Order_[SafeTaken++], M.At); if (!M.Bag) { M.Bag = Id; FindBag(Id)->By = -1; Say(EJobCue::BagUp, 0, M.At); } break; }
	case EDo::Smash: Counters[size_t(O.With)].State = 1; Say(EJobCue::GlassSmash, 0, Counters[size_t(O.With)].At, 1.f); H.AddNoise(O.At, 11.f); Ears(O.At, 11.f, 0); if (Quietly()) for (Civ& C : Civs) if (!C.bInside && C.At.Dist(FrontDoor) < (H.bRaining ? 5.f : 10.f)) C.Alarm += 0.35f; break;
	case EDo::BagGoods: { Counter& C = Counters[size_t(O.With)]; if (C.State > 1) break; C.State = 2; const int Id = NewBag(C.Kind, M.At); if (!M.Bag) { M.Bag = Id; FindBag(Id)->By = -1; Say(EJobCue::BagUp, 0, M.At); } break; }
	case EDo::PickBag: if (LootBag* B = FindBag(O.With)) if (B->By == -2 && !B->bLoaded && !M.Bag) { B->By = -1; M.Bag = B->Id; Say(EJobCue::BagUp, 0, B->At, 0.4f, float(int(B->Kind))); } break;
	case EDo::LoadBag: if (LootBag* B = FindBag(M.Bag)) { B->By = -2; B->bLoaded = true; B->At = CarAt; M.Bag = 0; Say(EJobCue::BagLoaded, 0, CarAt, 0.8f, float(BagsLoaded())); } break;
	case EDo::Tie: { if (M.Ropes <= 0) break;
		if (O.With < 100) { for (Guard& G : H.Guards) if (G.Id == O.With && !G.Up() && G.At.Dist(M.At) < 1.8f) { G.DownFor = -1e9f; --M.Ropes; Say(EJobCue::CivTied, G.Id, G.At); } for (Cop& C : Cops) if (C.Id == O.With && C.Task == ECop::Surrender && C.At.Dist(M.At) < 1.9f) { C.bTied = true; --M.Ropes; Say(EJobCue::CivTied, C.Id, C.At); } break; }
		for (Civ& C : Civs) if (C.Id == O.With && C.Task == ECiv::Floor && C.At.Dist(M.At) < 1.8f) { C.Task = ECiv::Tied; --M.Ropes; Say(EJobCue::CivTied, C.Id, C.At); }
		for (Cop& C : Cops) if (C.Id == O.With && C.Task == ECop::Surrender && C.At.Dist(M.At) < 1.9f) { C.bTied = true; --M.Ropes; Say(EJobCue::CivTied, C.Id, C.At); } break; }
	case EDo::Trade: if (bPhone) { if (!H.bLineCut) Say(EJobCue::PhoneTaken, 0, O.At); Trade(O.With); } break;
	case EDo::Revive: { Mate& C = Crew[O.With]; if (C.Down()) { C.Health = T.MateHealth * 0.6f; C.HurtAgo = 0.f; C.Task = EMate::Follow; C.NextThink = 0.f; Say(EJobCue::MateUp, C.Id, C.At); Line(O.With, ELine::BackAgain, 0.f); } break; }
	case EDo::EnterCar: if (CarHere()) { M.bInCar = true; M.bAiming = false; CarIn = T.CarWait; for (int I = 0; I < 3; ++I) if (Crew[I].Up()) { Crew[I].Order = EOrder::Car; Crew[I].NextThink = 0.f; } Line(2, ELine::LetsGo, 0.f); } break;
	case EDo::UseDoctor: for (Kit& K : Kits) if (K.Id == O.With && K.Left > 0) { --K.Left; M.Health = T.Health; M.Downs = std::max(0, M.Downs - 1); Say(EJobCue::BagUsed, 0, K.At, 0.3f, float(K.Left)); } break;
	case EDo::UseCrate: for (Kit& K : Kits) if (K.Id == O.With && K.Left > 0) { --K.Left; for (int S = 0; S < 2; ++S) M.Reserve[S] = Def(M.Gun[S]).Reserve; Say(EJobCue::CrateUsed, 0, K.At, 0.3f, float(K.Left)); } break;
	default: break;
	}
}

inline Pt Job::Landing(float Far) const { // where something thrown the way he looks comes down
	const Pt F = Heading(Me.Yaw); const float Want = std::clamp(Far * (Me.Pitch < 0.f ? 1.f + Me.Pitch * 0.9f : 1.f), 0.9f, Far); Pt Good = Me.At;
	for (float D = 0.3f; D <= Want; D += 0.15f) { const Pt P = Me.At + F * D; if (W.Reach(Me.At, 1.5f, P, 1.35f) < 0.999f) break; if (W.Free(P)) Good = P; }
	return Good;
}
inline void Job::ThrowBag() {
	LootBag* B = Me.Bag ? FindBag(Me.Bag) : nullptr; if (!B || Me.Busy.Do != EDo::None) return;
	B->To = Landing(T.ThrowFar); B->At = Me.At; B->By = -2; B->Fly = B->FlyTotal = 0.25f + 0.1f * B->To.Dist(Me.At); Me.Bag = 0; Say(EJobCue::BagThrown, 0, Me.At, 1.3f, float(int(B->Kind)), B->To);
}
inline void Job::UseGadget() {
	const bool bIn = W.Inside(Me.At); if (!bIn || H.Stage != EStage::Inside) return;
	if (GadgetSlot < int(H.Wren.Bag.size())) {
		const EGadget G = H.Wren.Bag[size_t(GadgetSlot)]; const bool bThrown = G == EGadget::NoiseMaker || G == EGadget::Decoy || G == EGadget::Smoke || G == EGadget::SleepGas;
		int Link = 0; if (G == EGadget::Tripwire) for (const auto& P : H.Tools.Gadgets) if (!P.second.bSpent && P.second.Type == EGadget::SleepGas && P.second.At.Dist(Me.At) < 4.f) Link = P.first;
		const bool bSetDown = G == EGadget::SleepGas && Me.Pitch < -0.6f; // looking at your feet sets the gas down for a wire
		const Pt At = G == EGadget::FuseJumper ? ToPt(pawnshop::FuseStand) : bThrown && !bSetDown ? Landing(5.8f) : W.Slide(Me.At, Heading(Me.Yaw) * 0.9f);
		if (const int Id = H.PlaceGadget(size_t(GadgetSlot), At, Link)) { if (GadgetSlot >= int(H.Wren.Bag.size())) GadgetSlot = std::max(0, int(H.Wren.Bag.size()) - 1); if ((bThrown && !bSetDown) || G == EGadget::Magnet) { if (Loud()) ToolsOnCops(); H.TriggerGadget(Id); } return; }
	}
	for (const auto& P : H.Tools.Gadgets) if (!P.second.bSpent && (P.second.Type == EGadget::FuseJumper || P.second.Type == EGadget::SleepGas)) { if (Loud()) ToolsOnCops(); H.TriggerGadget(P.first); return; }
}
inline void Job::Shout() {
	Say(EJobCue::IShout, 0, Me.At, 1.6f); Ears(Me.At, 12.f, 0); if (Quietly()) H.AddNoise(Me.At, 12.f);
	if (Me.bDown || !Me.bMasked) return;
	for (Civ& C : Civs) if (C.Task != ECiv::Tied && C.Task != ECiv::Gone && C.At.Dist(Me.At) < T.Shout && W.Walls(C.At, Me.At) < 2) { if (C.Task != ECiv::Floor) Say(EJobCue::CivDown, C.Id, C.At); C.Task = ECiv::Floor; C.Left = Rng.In(T.CivStay[0], T.CivStay[1]); C.Alarm = 0.f; C.bSaw = true; C.Path.clear(); }
	const Pt F = Heading(Me.Yaw);
	for (Cop& C : Cops) if (Fights(C) && C.Kind != EKind::Bulldog && C.Kind != EKind::Marksman && C.At.Dist(Me.At) < 10.f && C.Health < CopDefs[int(C.Kind)].Health * T.CopHealth * T.GiveUpHealth) {
		const Pt D = Norm(C.At - Me.At); if (D.X * F.X + D.Y * F.Y < 0.94f || !W.Sees(Me.At, EyeOfMe(), C.At, 1.2f)) continue;
		bool bAlone = true; for (const Cop& O : Cops) if (&O != &C && Fights(O) && O.At.Dist(C.At) < 7.f && W.Walls(O.At, C.At) == 0) bAlone = false;
		if (bAlone) { C.Task = ECop::Surrender; C.Path.clear(); C.Shots = 0; C.Tell = C.Throw = 0.f; Fell(C, 0); Say(EJobCue::CopGivesUp, C.Id, C.At); }
	}
}

// ---- guns ----
inline void Job::StepGuns(float Dt, bool bCan) {
	Hero& M = Me; if (M.bDown && M.Slot == 0) { M.Slot = 1; M.Switch = 0.3f; M.ReloadLeft = 0.f; }
	const GunDef& G = Gun(); int& Mag = M.Mag[M.Slot]; int& Res = M.Reserve[M.Slot];
	const float Rest = (M.bAiming ? G.SpreadAim : G.Spread) * (M.bCrouched ? 0.8f : 1.f) + G.SpreadMove * std::min(1.5f, M.Speed / T.Walk) * (M.bAiming ? 0.5f : 1.f);
	M.Spread = M.Spread > Rest ? std::max(Rest, M.Spread - T.SpreadFall * Dt) : std::min(Rest, M.Spread + T.SpreadFall * 1.5f * Dt);
	if (!bCan || M.Switch > 0.f) { if (!bCan) M.ReloadLeft = 0.f; return; }
	const bool bFire = (In.Buttons & BtnFire) != 0, bPress = bFire && !bNear; bNear = bFire;
	if (M.ReloadLeft > 0.f) {
		if (G.bShells && bPress && Mag > 0) M.ReloadLeft = 0.f;
		else if ((M.ReloadLeft -= Dt * (Setup.Tricks & QuickHands ? 1.33f : 1.f)) <= 0.f) {
			const int N = G.bShells ? 1 : std::min(Res, G.Magazine - Mag); Mag += std::min(N, Res); Res -= std::min(N, Res); M.ReloadLeft = 0.f; Say(G.bShells ? EJobCue::ShellIn : EJobCue::Reloaded, 0, M.At);
			if (G.bShells && Mag < G.Magazine && Res > 0) M.ReloadLeft = G.Reload; else if (G.bShells) Say(EJobCue::Reloaded, 0, M.At);
		}
		if (M.ReloadLeft > 0.f) return;
	}
	if (((In.Buttons & BtnReload) || (Mag <= 0 && bPress)) && Mag < G.Magazine && Res > 0 && !M.bSprinting) { M.ReloadLeft = G.Reload; Say(EJobCue::Reload, 0, M.At, 1.2f, G.Reload); return; }
	if (M.FireIn > 0.f || M.bSprinting || !(G.bAuto ? bFire : bPress)) return;
	if (Mag <= 0) { M.FireIn = 0.3f; Say(EJobCue::DryFire, 0, M.At); return; }
	Shoot();
}
inline void Job::Shoot() {
	Hero& M = Me; const GunDef& G = Gun(); --M.Mag[M.Slot]; M.FireIn = 1.f / G.Rate; ++Result.Shots;
	if (Quietly()) GoLoud(1);
	bool bHit = false; const float Yaw = M.Yaw + M.RecoilYaw, Pitch = M.Pitch + M.RecoilPitch;
	for (int K = 0; K < G.Pellets; ++K) { const float A = Rng.In(0.f, 6.2832f), R = M.Spread * std::sqrt(Rng.Unit()); const float Was_ = DamageMine; FireRay(RayAt(M.bInCar ? M.At + Heading(M.Yaw) * 2.7f : M.At, EyeOfMe() - 0.06f, Yaw + R * std::cos(A), Pitch + R * std::sin(A)), 0, G.Body, G.Head, G); bHit |= DamageMine > Was_; }
	Result.Hits += bHit; M.RecoilPitch += G.KickPitch * (M.bAiming ? 0.75f : 1.f) * (M.bCrouched ? 0.85f : 1.f) * Rng.In(0.8f, 1.2f); M.RecoilYaw += G.KickYaw * Rng.In(-1.f, 1.f); M.Spread = std::min(G.SpreadMax, M.Spread + G.SpreadShot); Ears(M.At, G.Loud, 0);
}
// One bullet from anybody. Thieves hit police and careless civilians, police hit thieves. Returns how far it went in metres.
inline float Job::FireRay(const Ray& R, int Who, float Damage, float HeadDamage, const GunDef& G) {
	const float Max = G.Far * 1.4f; const bool bThief = Who < 1 || (Who >= 100 && Who < 200); RayHit Best; Cop* C = nullptr; Civ* V = nullptr; int Thief = -1;
	if (bThief) {
		for (Cop& Q : Cops) if (Q.bUp && !Q.bLeft && !Q.bTied) { RayHit K = HitPerson(R, Q.At, Q.Z, Q.Tall()); if (Q.Kind == EKind::Gasser && K.Part == EPart::Body && (R.Dir.X * Q.Face.X + R.Dir.Y * Q.Face.Y) > 0.2f) K.Part = EPart::Tank; if (K.Part != EPart::None && K.Along < Best.Along && K.Along < Max) { Best = K; C = &Q; } }
		if (Who == 0) for (Civ& Q : Civs) if (Q.Task != ECiv::Gone && Q.Health > 0.f) { const RayHit K = HitPerson(R, Q.At, 0.f, Q.Tall()); if (K.Part != EPart::None && K.Along < Best.Along && K.Along < Max) { Best = K; V = &Q; C = nullptr; } }
	} else {
		for (int I = 0; I < CrewSize; ++I) if (ThiefUp(I)) { const RayHit K = HitPerson(R, ThiefAt(I), 0.f, ThiefTall(I)); if (K.Part != EPart::None && K.Along < Best.Along && K.Along < Max) { Best = K; Thief = I; } }
	}
	float Go = Best.Part != EPart::None ? Best.Along : Max; if (R.Rise < -1e-3f) Go = std::min(Go, R.Z / -R.Rise);
	const float K = W.Reach(R.From, R.Z, R.From + R.Dir * Go, R.Z + R.Rise * Go), Far = Go * K; const Pt End = R.From + R.Dir * Far; const float ZE = R.Z + R.Rise * Far; const bool bLands = Best.Part != EPart::None && Go == Best.Along && (K > 0.995f || (Thief == 0 && Me.bInCar && End.Dist(Me.At) < 2.9f));
	Say(EJobCue::Shot, Who, R.From, R.Z, float(int(&G - Guns)), End, ZE);
	if (!bLands) { if (Go * K < Max * 0.99f) Say(EJobCue::HitWall, Who, End, ZE);
		if (!bThief && ThiefUp(0)) if (const float D = SegmentDistance(Me.At, R.From, End); D < 0.9f) Say(EJobCue::NearMiss, Who, End, ZE, D);
		if (bThief) for (Cop& Q : Cops) if (Fights(Q) && SegmentDistance(Q.At, R.From, End) < 0.8f) Q.Pin = std::min(1.4f, Q.Pin + 0.25f); // bullets close by keep heads down
		return Far; }
	const float F = Falloff(G, Far);
	if (C) { HurtCop(*C, (Best.Part == EPart::Head ? HeadDamage : Damage) * F, Best.Part, R.From, Who); Say(Best.Part == EPart::Head ? EJobCue::HitHead : EJobCue::HitBody, C->Id, End, ZE, Damage * F); if (Who == 0 && Best.Part == EPart::Head) ++Result.Heads; }
	else if (V) HurtCiv(*V, Who);
	else if (Thief == 0) HurtMe(Damage * F * (Best.Part == EPart::Head ? 1.4f : 1.f), Who, R.From); else if (Thief > 0) HurtMate(Thief - 1, Damage * F, Who);
	return Far;
}
inline void Job::Melee() {
	if (Me.MeleeIn > 0.f || Me.Busy.Do != EDo::None) return; Me.MeleeIn = 0.6f; Me.ReloadLeft = 0.f; Say(EJobCue::Melee, 0, Me.At); const Pt F = Heading(Me.Yaw);
	if (Quietly()) { H.Punch(); return; }
	Cop* Best = nullptr; for (Cop& C : Cops) if (Fights(C)) { const Pt D = C.At - Me.At; if (Len(D) < 1.7f && Norm(D).X * F.X + Norm(D).Y * F.Y > 0.6f && (!Best || Len(D) < Best->At.Dist(Me.At)) && W.Walls(Me.At, C.At) == 0) Best = &C; }
	if (Best) { HurtCop(*Best, T.MeleeDamage, EPart::None, Me.At, 0); Best->Recover = std::max(Best->Recover, Best->Kind == EKind::Bulldog ? 0.4f : 1.f); Best->Tell = 0.f; Best->Shots = 0; Say(EJobCue::HitBody, Best->Id, Best->At, 1.3f, T.MeleeDamage); }
}

inline void Job::HurtMe(float D, int By, Pt From) {
	Hero& M = Me; if (M.bDown || M.bTaken || Over()) return; if (M.bInCar) D *= 0.35f;
	M.HurtAgo = 0.f; bDialling = false; Say(EJobCue::HitMe, By, M.At, 1.2f, D, From);
	if (M.Armour > 0.f) { const float A = std::min(M.Armour, D); M.Armour -= A; D = (D - A) * 0.5f; if (M.Armour <= 0.f) Say(EJobCue::ArmourGone, 0, M.At); }
	M.Health -= D; if (M.Health <= 0.f) { M.Health = 0.f; DropMe(); } else if (M.Health < 35.f) for (int I = 0; I < 3; ++I) if (Crew[I].Up() && Loud()) { Line(I, ELine::TheyHurtYou, 6.f); break; }
}
inline void Job::DropMe() {
	Hero& M = Me; if (M.bInCar) { M.bInCar = false; M.At = W.Nearest(CarAt); }
	M.bDown = true; ++M.Downs; ++Result.Downs; M.DownLeft = T.DownTime; M.ReviveFor = 0.f; M.Busy = {}; M.ReloadLeft = 0.f; M.Slot = 1; M.Switch = 0.4f; H.Cancel(); if (M.Mag[1] == 0) M.Mag[1] = 6;
	if (LootBag* B = M.Bag ? FindBag(M.Bag) : nullptr) { B->By = -2; B->At = M.At; } M.Bag = 0;
	Say(EJobCue::IAmDown, 0, M.At, 0.5f, float(M.Downs)); if (Quietly()) GoLoud(0);
	if (M.Downs > T.DownsAllowed) M.DownLeft = 0.01f; // out of luck: they take him
}
inline void Job::RaiseMe(float Health) { Me.bDown = false; Me.bTaken = false; Me.Health = Health; Me.Armour = T.Armour * 0.5f; Me.HurtAgo = 0.f; Me.ReviveFor = 0.f; Say(EJobCue::IAmUp, 0, Me.At); }

} // namespace nr
