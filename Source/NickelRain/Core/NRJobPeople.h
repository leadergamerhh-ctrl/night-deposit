// Night Deposit core: passers-by and hostages, the watchman's clock, drill, bags, car, pay, and what the view asks for. Part of NRJob.h.
#pragma once

namespace nr {

inline void Job::StepPeople(float Dt) {
	StreetHeat = 0.f; const bool bQuiet = Quietly(), bPosters = Setup.Counters.count(ECounter::WantedPosters) > 0;
	if (bOpen && bQuiet && Clock > Setup.OpenFor) { // closing time
		if (!bClosing) { bClosing = true; Say(EJobCue::ShopCloses, 0, jobmap::ShopMiddle); for (Civ& C : Civs) if (C.bInside && (C.Task == ECiv::Browse || C.Task == ECiv::Frozen)) { C.Task = ECiv::Stroll; C.Path.clear(); C.Goal = C.At; } }
		bool bAny = false; for (const Civ& C : Civs) bAny |= C.Task == ECiv::Stroll && (C.bInside || (Clock < Setup.OpenFor + 25.f && C.At.Dist(jobmap::FrontDoor) < 0.9f)); /* nor in the doorway, unless somebody is held there for ever */
		if (const bool bShown = InDoor >= T.DoorWait; !Me.bMasked && !Me.bDown && !Me.bInCar && std::fabs(Me.At.X - jobmap::FrontDoor.X) < (bShown ? 1.f : 0.75f) && Me.At.Y > (bShown ? -1.5f : -1.f) && Me.At.Y < 0.75f) { // he stands in the door: asked once more, then he is shown out, and to the side
			const float Was_ = InDoor; InDoor += Dt; bAny |= InDoor < T.DoorWait + 6.f; if (Was_ < T.DoorWait && InDoor >= T.DoorWait) Say(EJobCue::ShopCloses, 0, jobmap::FrontDoor);
			if (InDoor >= T.DoorWait) Me.At = W.Walk(Me.At, Norm((Me.At.Y > -0.55f ? Pt{jobmap::FrontDoor.X, -1.2f} : Pt{0.9f, -1.5f}) - Me.At) * (1.4f * Dt), Me.Z, 1.15f); }
		if (!bAny) { bOpen = false; Guest = W.Inside(Me.At) && !Me.bMasked ? T.GuestTime : 0.f; bool bHeld = false; for (const Civ& C : Civs) bHeld |= W.Inside(C.At) && C.Task != ECiv::Gone; if (!bHeld || Stage == EJobStage::Look) W.bShutterOpen = false; Say(EJobCue::DoorShut, 0, jobmap::FrontDoor); }
	}
	else if (!bOpen && Stage == EJobStage::Look && W.bShutterOpen && !W.Inside(Me.At) && Me.At.Dist(jobmap::FrontDoor) > 1.3f) { bool bAny = false; for (const Civ& C : Civs) bAny |= C.Task != ECiv::Gone && (W.Inside(C.At) || C.At.Dist(jobmap::FrontDoor) < 0.9f); if (!bAny) { W.bShutterOpen = false; Say(EJobCue::DoorShut, 0, jobmap::FrontDoor); } } // who was let out late has the door shut behind him
	for (Civ& C : Civs) {
		if (C.Task == ECiv::Gone) continue;
		C.PoseTime += Dt; const float Got = C.At.Dist(C.Last); C.Last = C.At; C.Speed = 0.f; C.Left -= Dt; C.bInside = W.Inside(C.At); if (C.Health <= 0.f) { SetPose(C, EPose::Dead); continue; }
		if (C.Task == ECiv::Tied) { SetPose(C, EPose::Tied); continue; }
		if (C.Task == ECiv::Floor) { SetPose(C, EPose::Cower); if (C.Left <= 0.f) { C.Task = bQuiet ? ECiv::Frozen : ECiv::Flee; C.Left = 1.5f; C.Seen = Me.At; } if (C.Task == ECiv::Floor) continue; }
		// does he see a masked man, or a face from the poster?
		if (bQuiet && (Me.bMasked || bPosters) && !Me.bDown && (C.NextThink -= Dt) <= 0.f) {
			C.NextThink = 0.2f; const Pt To = Me.At - C.At; const float L = Len(To); const Pt N = Norm(To); const bool bInShop = W.Inside(Me.At); float See = 0.f;
			if (L < (Me.bMasked ? bInShop != C.bInside ? 8.f : 18.f : 5.f) && N.X * C.Face.X + N.Y * C.Face.Y > (L < 2.f ? -0.5f : 0.15f) && !(bInShop && !C.bInside && (Me.bCrouched || H.LightOnThief() < 0.3f)) && W.Sees(C.At, 1.6f, Me.At, Me.bCrouched ? 1.f : 1.6f)) See = Me.bMasked ? 1.f : 0.6f;
			const float Was_ = C.Alarm; const float Full = T.StreetNotice[0] + (T.StreetNotice[1] - T.StreetNotice[0]) * float((C.Id * 7 + int(Setup.Seed)) % 5) * 0.25f; C.Alarm = std::max(0.f, C.Alarm + 0.2f * (See > 0.f ? See * (C.bInside ? 1.2f : 1.f) * (L < 6.f ? 1.25f : 0.8f) / Full : -0.05f));
			if (Was_ <= 0.f && C.Alarm > 0.f && See > 0.f) { Say(EJobCue::StreetSees, C.Id, C.At, 1.6f); if (C.Task == ECiv::Browse) { C.Task = ECiv::Frozen; C.Left = 99.f; } }
			if (C.Alarm >= 1.f) { Say(C.bInside ? EJobCue::CivScream : EJobCue::CivPhones, C.Id, C.At); Say(EJobCue::StreetAlarm, C.Id, C.At); C.bSaw = true; GoLoud(C.bInside ? 0 : 4); return; }
		}
		StreetHeat = std::max(StreetHeat, C.Alarm);
		if (C.Task == ECiv::Browse) { SetPose(C, EPose::Stand); if (C.Left <= 0.f) { C.Left = Rng.In(4.f, 9.f); C.Goal = C.bClerk ? jobmap::ClerkAt + Pt{0.f, Rng.In(-1.4f, 1.f)} : Pt{Rng.In(-0.8f, 3.f), Rng.In(0.9f, 4.f)}; C.Path.clear(); GetPath(C.At, C.Goal, C.Path); } if (WalkOn(C, C.Path, 1.1f, Dt)) C.Path.clear(); if (C.Speed > 0.2f) SetPose(C, EPose::Walk); continue; }
		if (C.Task == ECiv::Frozen) { SetPose(C, EPose::HandsUp); TurnTo(C, Me.At - C.At, Dt * 3.f); if (bQuiet && C.Alarm <= 0.f && C.Left < 90.f) { C.Task = ECiv::Browse; if (bClosing || !bOpen) C.Task = ECiv::Stroll; } if (!bQuiet && C.Left <= 0.f) { C.Task = ECiv::Flee; C.bSaw = true; C.Seen = Me.At; C.Path.clear(); Say(EJobCue::CivRuns, C.Id, C.At); } continue; }
		const bool bFlee = C.Task == ECiv::Flee || C.Task == ECiv::Told; const float V = bFlee ? 4.2f : 1.35f;
		if (C.Path.empty()) { if (C.At.Dist(C.Goal) < 0.8f || bFlee || C.Stuck > 1.f) { C.Stuck = 0.f; if (bFlee) { float D = 1e9f; for (const Spot& S : W.Spawns()) if (S.At.Dist(C.At) < D && S.At.Dist(C.At) > 6.f) { D = S.At.Dist(C.At); C.Goal = S.At; } if (D > 1e8f) C.Goal = Pt{-40.f, -2.f}; } else C.Goal = Pt{C.bInside ? 7.f : C.At.X > 0.f ? Rng.In(-28.f, -12.f) : Rng.In(12.f, 34.f), C.At.Y > -10.f ? -2.4f : -17.6f}; } if (!GetPath(C.At, C.Goal, C.Path)) continue; if (C.Path.empty()) { if (bFlee) C.Task = ECiv::Gone; else C.Goal = C.At; continue; } }
		if (W.Inside(C.At) != W.Inside(C.Path.front())) { if (!W.bShutterOpen && C.At.Dist(jobmap::FrontDoor) < 1.3f) { W.bShutterOpen = true; Say(EJobCue::DoorOpen, C.Id, jobmap::FrontDoor); } if (!W.bBackOpen && C.At.Dist(jobmap::BackDoor) < 1.3f) { W.bBackOpen = true; Say(EJobCue::DoorOpen, C.Id, jobmap::BackDoor); } }
		bool bAfter = false; for (const Civ& O : Civs) if (&O != &C && (O.Task == ECiv::Stroll || O.Task == ECiv::Flee || O.Task == ECiv::Told) && !O.Path.empty() && O.At.Dist(C.At) < 0.7f && O.Path.front().Dist(C.Path.front()) < 0.1f) { const float A = O.At.Dist(O.Path.front()), B = C.At.Dist(C.Path.front()); bAfter |= A < B || (A == B && O.Id < C.Id); } // one after the other through a door: who is nearest goes first
		if (!bAfter) { const bool bHeld = Got < V * Dt * 0.2f; WalkOn(C, C.Path, V, Dt); const float Was_ = C.Stuck; C.Stuck = bHeld ? Was_ + Dt : std::max(0.f, Was_ - Dt); if (C.Stuck > 1.5f && (Was_ <= 1.5f || C.Stuck > 3.f)) { const Pt Side = W.Nearest(C.At + Pt{Rng.In(-0.4f, 0.4f), Rng.In(-0.4f, 0.4f)}); if (C.Stuck > 3.f) { C.Path.clear(); if (!W.Free(C.At)) C.At = Side; } else C.Path = {Side}; } } SetPose(C, C.Speed > 2.f ? EPose::Run : C.Speed > 0.2f ? EPose::Walk : EPose::Stand);
		if (C.Task == ECiv::Flee && C.bSaw) for (Cop& P : Cops) if (Fights(P) && P.At.Dist(C.At) < 10.f) { C.Task = ECiv::Told; Say(EJobCue::CivTells, C.Id, C.At); for (Cop& Q : Cops) if (Fights(Q) && Q.At.Dist(C.At) < 25.f && Q.Knows[0].Age > 6.f) Q.Knows[0] = Trace{C.Seen, 2.f, false}; break; }
		if (bFlee && (C.At.Dist(jobmap::ShopMiddle) > 34.f || C.At.Dist(C.Goal) < 1.5f)) C.Task = ECiv::Gone;
	}
	if (bQuiet) for (Cop& S : Cops) if (S.Kind == EKind::Sergeant) { const Pt N = Norm(Me.At - S.At); if (Me.bMasked && S.At.Dist(Me.At) < 22.f && N.X * S.Face.X + N.Y * S.Face.Y > 0.3f && !W.Inside(Me.At) && W.Sees(S.At, 1.65f, Me.At, 1.4f)) { if (S.Life <= 0.f) Say(EJobCue::CopSees, S.Id, S.At); S.Life += Dt / 1.5f; } else S.Life = std::max(0.f, S.Life - Dt * 0.3f); StreetHeat = std::max(StreetHeat, S.Life); if (S.Life >= 1.f) { S.Life = 0.f; Say(EJobCue::CopWhistle, S.Id, S.At); GoLoud(4); return; } }
}
inline void Job::HurtCiv(Civ& C, int By) { if (C.Health <= 0.f) return; C.Health = 0.f; C.Task = C.Task == ECiv::Tied ? ECiv::Frozen : C.Task; SetPose(C, EPose::Dead); ++Result.CivHurt; bCivHurt = true; bPhone = false; Fallen -= T.NerveCiv * Planned; Say(EJobCue::CivHurt, C.Id, C.At, 1.f, float(By)); Line(0, ELine::NotTheCivilians, 0.f); if (Quietly()) GoLoud(1); }

inline void Job::StepClock(float Dt) {
	if (!Quietly() || H.Guards.empty()) return;
	for (const Guard& G : H.Guards) if (!G.Up() && Me.bMasked && !Me.bKey && G.At.Dist(Me.At) < 1.6f) { Me.bKey = true; Say(EJobCue::KeyTaken, G.Id, G.At, 0.4f); }
	const float Was_ = ClockDue; ClockDue -= Dt; const bool bUp = WatchmanUp();
	if (ClockDue < 14.f && bUp) { bool bSent = false; for (const Guard& G : H.Guards) { bSent |= G.Up() && G.bErrand && G.Interest.Dist(jobmap::ClockStand) < 0.5f; if (G.Up() && G.At.Dist(jobmap::ClockStand) < 0.9f && G.Task != ETask::Chase) { ClockDue = T.ClockEvery; MissLeft = -1.f; Say(EJobCue::ClockPunched, G.Id, G.At, 1.4f, -1.f); return; } } if (!bSent) H.SendTo(jobmap::ClockStand, T.ClockWork); }
	if (!bUp && Was_ > T.ClockWarn && ClockDue <= T.ClockWarn) { Say(EJobCue::ClockSoon, 0, jobmap::ClockStand, 1.4f, ClockDue); if (bCrewIn) Line(2, ELine::ClockSoon, 0.f); }
	if (MissLeft >= 0.f) { if ((MissLeft -= Dt) > 0.f) return; MissLeft = -1.f; ClockDue = T.ClockEvery; ++Misses;
		if (!H.bLineCut || Misses > 1) { Say(EJobCue::StreetAlarm, 0, jobmap::ShopMiddle); GoLoud(2); } else { H.SendPatrolman(jobmap::ClockStand); Say(EJobCue::PatrolmanSent, 0, jobmap::FrontOut); } return; }
	if (ClockDue <= (bUp ? -15.f : 0.f) && ClockDue + Dt > (bUp ? -15.f : 0.f)) { Say(EJobCue::ClockMissed, 0, jobmap::ClockStand); if (!H.bLineCut) Say(EJobCue::ExchangeRings, 0, ToPt(pawnshop::ShopPhone)); MissLeft = T.ClockAlarm; }
}

inline void Job::OpenSafe() { H.bSafeOpened = true; Bit.State = EDrill::Done; Bit.Done = 1.f; bDialling = false; Line(2, ELine::SafeIsOpen, 0.f); CallCar(); }
inline void Job::StepDrill(float Dt) {
	if (Bit.State == EDrill::None || Bit.State == EDrill::Done) return; const Pt At = ToPt(pawnshop::SafeStand); const bool bPower = H.Map.Power[2]; Bit.Fixed -= Dt;
	if (Bit.State == EDrill::NoPower) { if (bPower) { Bit.State = EDrill::Running; Say(EJobCue::DrillRuns, 0, At); } return; }
	if (!bPower && Bit.State == EDrill::Running) { Bit.State = EDrill::NoPower; Bit.Fixed = 0.f; Say(EJobCue::DrillStops, 0, At); Line(2, ELine::NoPower, 0.f); return; }
	JamFor = Bit.State == EDrill::Jammed ? JamFor + Dt : 0.f; if (Bit.State != EDrill::Running) return;
	const float Was_ = Bit.Done; Bit.Done = std::min(1.f, Bit.Done + Dt / Bit.Seconds); if ((DrillNoise -= Dt) <= 0.f) { DrillNoise = 0.5f; H.AddNoise(At, 12.f); }
	if (Bit.NextJam < 3 && Bit.Done >= Bit.JamAt[Bit.NextJam]) { ++Bit.NextJam; Bit.State = EDrill::Jammed; Say(EJobCue::DrillJams, 0, At); Line(2, ELine::DrillJammed, 0.f); return; }
	if (Was_ < 0.5f && Bit.Done >= 0.5f) Line(2, ELine::HalfWay); if (Was_ < T.CallAt && Bit.Done >= T.CallAt) CallCar(); if (Was_ < 0.88f && Bit.Done >= 0.88f) Line(2, ELine::AlmostThere);
	if (Bit.Done >= 1.f) { Say(EJobCue::DrillDone, 0, At); Say(EJobCue::SafeOpen, 0, At); OpenSafe(); }
}
inline void Job::StepBags(float Dt) {
	for (LootBag& B : Bags) { if (B.By == -1) B.At = Me.At; else if (B.By >= 0) B.At = Crew[B.By].At;
		if (B.Fly > 0.f) { B.Fly -= Dt; const float K = std::clamp(1.f - B.Fly / B.FlyTotal, 0.f, 1.f); B.Z = 1.2f * (1.f - K) + 1.6f * K * (1.f - K); if (B.Fly <= 0.f) { B.At = W.Nearest(B.To); B.Z = 0.f; Say(EJobCue::BagLands, B.Id, B.At, 0.1f, float(int(B.Kind))); H.AddNoise(B.At, 3.5f); if (Car == ECarState::Here && B.At.Dist(CarAt) < T.LoadReach) { B.bLoaded = true; B.At = CarAt; Say(EJobCue::BagLoaded, 0, CarAt, 0.8f, float(BagsLoaded())); } } } }
	if (const int N = BagsLoaded(); N >= T.BagsNeeded && !bHalf) { bHalf = true; Say(EJobCue::EnoughBags, 0, CarAt); } else if (N == 8 && !(Result.Bags == 8)) { Result.Bags = 8; Say(EJobCue::AllBags, 0, CarAt); }
}
// The driver of an arriving car brakes for whoever is in front of him: 1 drive on, 0 stand.
inline float Job::Brake(Pt At, Pt F, float Fast, bool* bMe) const {
	float Go = 1.f; const auto See = [&](Pt P, float Half, float Side) { const Pt D = P - At; const float Far = D.X * F.X + D.Y * F.Y - 2.66f - Half, Off = std::fabs(D.Y * F.X - D.X * F.Y); if (Far <= -0.5f || Off >= Side) return false; const float K = std::clamp((Far - 1.f) / (0.5f + Fast * 0.7f), 0.f, 1.f); if (K >= Go) return false; Go = K; return true; };
	for (const auto& C : W.Rolls(1)) { const float A = std::fabs(C.Face.X * F.X + C.Face.Y * F.Y), B = std::sqrt(std::max(0.f, 1.f - A * A)); const Pt H_ = World::CarSize(C.Model); See(C.At, H_.X * A + H_.Y * B, 1.15f + H_.Y * A + H_.X * B); }
	const bool b = !Me.bInCar && See(Me.At, 0.f, 1.6f); if (bMe) *bMe = b; return Go;
}
inline void Job::Sweep(Pt At, Pt F, float Fast) { // nobody else is run through: they step out of the way
	const auto Try = [&](Body& B) { const Pt D = B.At - At; const float X = D.X * F.X + D.Y * F.Y, Y = D.Y * F.X - D.X * F.Y; if (X < -3.f || X > 3.6f + 0.5f * Fast || std::fabs(Y) > 1.3f) return; const Pt L{-F.Y, F.X}, Q = W.Slide(B.At, L * ((Y >= 0.f ? 1.f : -1.f) * std::min(0.12f, 1.32f - std::fabs(Y)))); if (W.Free(Q)) B.At = Q; };
	for (Mate& M : Crew) if (M.Task != EMate::InCar && M.Task != EMate::Arrested) Try(M); for (Cop& C : Cops) if (C.bUp && C.Z < 1.f) Try(C); for (Civ& C : Civs) if (C.Task != ECiv::Gone) Try(C);
}
inline void Job::CrewHome() {
	static constexpr const char* Who[] = {"home_dot", "home_sal", "home_augie"};
	for (size_t I = 0; I < 3 && !W.bGray; ++I) if (const World::Place* P = W.Find(Who[I])) { Mate& M = Crew[I]; M.At = M.Last = M.Goal = M.Slot = P->At; M.Face = P->Face; M.Path.clear(); M.Speed = 0.f; bCrewHome = true; }
}
inline void Job::HomeAgain(float D) { // somebody he has pushed aside goes back as soon as the place is free
	for (Mate& M : Crew) { const Pt Way = M.Slot - M.At; const float L = Len(Way), Step = std::min(L, 0.8f * D); M.Speed = 0.f; if (L > 0.02f && M.Slot.Dist(Me.At) > 0.8f) { M.At = M.At + Way * (Step / L); M.Speed = Step / D; } M.PoseTime += D; }
}
inline void Job::HandOver() {
	for (const ParkedBox& B : Boxes) W.Own(B.Slot >= 0 ? B.Slot : W.Park(B.Now(), Heading(B.Turn()), 3), 1); Boxes.clear(); Pull.Out = -1.f;
	if (CarSlot >= 0) { W.Own(CarSlot, 1); CarSlot = -1; Car = ECarState::None; }
}
inline void Job::StepCar(float Dt) {
	if (Pull.Out >= 0.f) { // it pulls out, brakes for people, and is gone when nobody can see it any more
		const Pt P = CarLane(Pull.At, -Pull.Out), F = Heading(LaneYaw(Pull.At, -Pull.Out)); const float Want = 14.f * Brake(P, F, Pull.V); Pull.V += std::clamp(Want - Pull.V, -14.f * Dt, 3.6f * Dt); Pull.Out += Pull.V * Dt; Sweep(P, F);
		if (Pull.Out > 88.f || (Pull.Out > 26.f && !W.Sees(Me.At, Me.Z + 1.6f, P, 1.4f)) || (Car == ECarState::Coming && CarIn < CarRoll + 1.f)) Pull.Out = -1.f;
	}
	if (Car == ECarState::Coming) { const float Was_ = CarIn; if (CarIn >= CarRoll) { CarIn -= Dt; CarHeld = 0.f; if (Was_ > 12.f && CarIn <= 12.f) Line(2, ELine::CarSoon, 0.f); CarAt = bCarInAlley ? jobmap::CarAlley : jobmap::CarStreet; }
		else { const Pt P = CarLane(CarAt, CarLeft()), F = Heading(LaneYaw(CarAt, CarLeft())); bool bMe = false; const float Go = Brake(P, F, 2.f * CarFar * CarIn / (CarRoll * CarRoll), &bMe); CarIn -= Dt * Go; Sweep(P, F); if (Go < 0.05f && (CarHeld += Dt * (bMe ? 1.f : 0.3f)) > 3.f) { CarAt = P; CarIn = 0.f; } } // somebody will not let it through: it stops there
		if (CarIn <= 0.f) { CarYaw = 1.5708f; CarIn = 0.f; Car = ECarState::Here; CarSlot = W.Park(CarAt, Pt{-1.f, 0.f}, 0, 0);
			for (Mate& M : Crew) if (!W.Free(M.At)) M.At = W.Nearest(M.At); for (Cop& C : Cops) if (C.Z < 1.f && !W.Free(C.At)) C.At = W.Nearest(C.At); if (!W.Free(Me.At)) Me.At = W.Nearest(Me.At); for (LootBag& B : Bags) if (B.By == -2 && !B.bLoaded && !W.Free(B.At)) B.At = W.Nearest(B.At);
			Say(EJobCue::CarHere, 0, CarAt, 1.f, bCarInAlley ? 1.f : 0.f); Line(2, ELine::CarHere, 0.f); } return; }
	if (!Me.bInCar || Car != ECarState::Here) return;
	CarIn -= Dt; bool bAll = true; for (const Mate& M : Crew) if (M.Up() && M.Task != EMate::InCar) bAll = false; if (!bAll && CarIn > 0.f) return;
	for (const Cop& C : Cops) if (Fights(C) && C.At.Dist(CarAt) < 45.f && W.Sees(C.At, C.Z + 1.6f, CarAt, 1.4f)) Facts.insert(EFact::SawCar);
	for (Mate& M : Crew) if (M.Task != EMate::InCar) { ++Result.Left; Result.bAllHome = false; M.Task = EMate::Arrested; }
	Stage = EJobStage::Getaway; Car = ECarState::Driving; W.Leave(CarSlot); CarSlot = -1; HandOver(); Say(EJobCue::CarLeaves, 0, CarAt);
}
inline int Job::BagsLeft() const { int N = 8; for (const LootBag& B : Bags) N -= B.bLoaded; return N; }
inline void Job::Lose() { if (Over()) return; Stage = EJobStage::Lost; Pay(0.f); Result.Stage = Stage; Say(EJobCue::JobLost, 0, Me.At); }
inline void Job::ReachHideout(float Kept) { if (Stage != EJobStage::Getaway) return; Stage = EJobStage::Paid; Car = ECarState::Safe; Pay(std::clamp(Kept, 0.f, 1.f)); Say(EJobCue::JobPaid, 0, Me.At, 1.f, float(Result.Share)); }
inline void Job::Pay(float Kept) {
	JobResult& R = Result; R.Stage = Stage; { const int All = BagsLoaded(), Home_ = int(std::lround(float(All) * Kept)); R.Bags = Stage == EJobStage::Paid ? Home_ : All; R.Lost = All - Home_; } R.bPage = bPage && Stage == EJobStage::Paid; R.Seconds = Clock; R.Hostages = Hostages(); R.CrewDamage = DamageMine + DamageCrew > 0.f ? DamageCrew / (DamageMine + DamageCrew) : 0.f; R.Waves = Wave;
	float Sum = 0.f; for (const LootBag& B : Bags) if (B.bLoaded) Sum += float(T.BagPay[int(B.Kind)]); Sum *= T.PayScale * Kept * (bPage ? 1.f : T.NoPage) * (1.f + std::min(T.WavePayMost, T.WavePay * float(R.Broken))); R.Gross = int(Sum); R.Penalty = int(Sum * std::min(0.9f, T.CivPenalty * float(R.CivHurt) + T.LeftPenalty * float(R.Left))); R.Share = Stage == EJobStage::Paid ? (R.Gross - R.Penalty) / 4 : 0;
	if (bLeverUsed || !H.Map.Power[1]) Facts.insert(EFact::CutPower); R.Seen = Facts; for (const auto& L : H.Learned) R.Seen.insert(L.second.begin(), L.second.end());
}
// The morning after: those who saw something tell the owner, the owner telephones, and a day goes by. Everything the crew did loud is known for certain.
inline int Job::SpreadWord(GossipNet& City, int Venue, int Night, int Owner, int PhoneLine) const {
	int Bits = 0; for (EFact F : Result.Seen) Bits |= 1 << int(F); const int Base = 1000 + Night * 20, Friend = Owner + 1; if (!City.Find(Owner)) City.Add(Owner, Venue, PhoneLine); if (!City.Find(Friend)) City.Add(Friend, -1, -1); if (H.bLineCut) City.CutLine(PhoneLine);
	const auto Told = [&](int Id, const std::set<EFact>& What) { City.Add(Id, -1, -1); for (EFact F : What) City.Witness(Id, F, Night); if (H.bLineCut && !Result.bLoud) { City.Meet(Id, Friend); City.Meet(Friend, Owner); } else City.Meet(Id, Owner); City.Silence(Id); }; // no telephone: the story goes round by mouth and arrives weaker
	for (const auto& L : H.Learned) Told(Base + L.first, L.second); if (!Facts.empty()) Told(Base + 19, Facts);
	City.PassTime(8.f); for (const auto& P : City.All()) if (P.first != Owner && P.second.PhoneLine >= 0 && !P.second.bSilenced) { City.Phone(Owner, P.first); } City.PassTime(16.f); return Bits;
}

// What to do next. The drill needs nobody beside it, so it is never the goal while something else can be done.
inline EGoal Job::Goal(Pt& At) const {
	const Pt Safe = ToPt(pawnshop::SafeStand); At = Me.At; if (Stage == EJobStage::Look) { At = jobmap::BackOut; return EGoal::Look; } if (Stage == EJobStage::Getaway) return EGoal::Drive; if (Over()) return EGoal::None;
	for (const Mate& M : Crew) if (M.Down() && M.DownLeft < 38.f) { At = M.At; return EGoal::Revive; }
	const int In_ = BagsLoaded(); const bool bCar = Car == ECarState::Here; const Pt Drop = bCar ? CarAt : Pile(); if (Me.Bag) { At = Drop; return EGoal::Bags; }
	if (In_ >= 8) { At = CarAt; return EGoal::Car; } if (!W.Inside(Me.At) && In_ == 0 && Bags.empty()) { At = W.bShutterOpen ? jobmap::FrontOut : jobmap::BackOut; return EGoal::GetIn; }
	if (ClockIsOurs() && ClockDue < T.ClockWarn && PunchesLeft > 0) { At = jobmap::ClockStand; return EGoal::Clock; }
	if (Bit.State == EDrill::NoPower) { At = ToPt(pawnshop::FuseStand); return EGoal::Power; } if (Bit.State == EDrill::Jammed && (JamFor > 6.f || !Crew[2].Up()) && Crew[2].Task != EMate::Fix) { At = Safe; return EGoal::FixDrill; } if (!H.bSafeOpened && Bit.State == EDrill::None) { At = Safe; return EGoal::Safe; }
	if (bPhone && TradesLeft > 0 && Hostages() > 0 && !H.bLineCut) { At = ToPt(pawnshop::ShopPhone); return EGoal::Phone; }
	if (SafeTaken < 3 && H.bSafeOpened) { At = Safe; return EGoal::Loot; } float D = 1e9f;
	for (const Counter& C : Counters) if (C.State < 2 && C.Stand.Dist(Me.At) < D) { D = C.Stand.Dist(Me.At); At = C.Stand; } if (D < 1e8f) return EGoal::Loot;
	for (const LootBag& B : Bags) if (B.By == -2 && !B.bLoaded && B.Fly <= 0.f && (bCar || B.At.Dist(Drop) > 2.6f) && B.At.Dist(Me.At) < D) { D = B.At.Dist(Me.At); At = B.At; } if (D < 1e8f) return EGoal::Bags;
	if (bCar && In_ >= T.BagsNeeded) { At = CarAt; return EGoal::Car; } At = Bit.State == EDrill::Running ? Safe : Pile(); return Bit.State == EDrill::Running ? EGoal::Drill : EGoal::Hold;
}
inline void Job::EachBody(const std::function<void(const Body&)>& F) const {
	for (const Guard& G : H.Guards) { // the quiet half has its own people; show them the same way
		Body B; B.Id = G.Id; B.Kind = G.bPolice ? EKind::Patrolman : EKind::Watchman; B.At = G.At; B.Face = G.Face; B.Speed = G.Path.empty() ? 0.f : G.Task == ETask::Chase ? H.T.Run : H.T.Walk; B.Gun = 0; B.Health = 100.f * float(G.Toughness) / float(H.T.GuardToughness + 1);
		B.Pose = !G.Up() ? (G.DownFor < -100.f ? EPose::Tied : EPose::Downed) : G.Stagger > 0.f ? EPose::Hurt : G.WindUp > 0.f ? (G.bAiming ? EPose::Aim : EPose::Punch) : G.Task == ETask::Phone && G.Path.empty() ? EPose::Phone : G.Task == ETask::Fuse && G.Path.empty() ? EPose::Use : B.Speed > 2.f ? EPose::Run : B.Speed > 0.1f ? EPose::Walk : EPose::Stand;
		B.PoseTime = !G.Up() ? std::max(0.f, G.DownFor > -100.f ? G.DownFor : 9.f) : Clock; B.Flags = G.Task == ETask::Search || G.Task == ETask::Look ? FlagTorch : 0; F(B); }
	for (const Mate& M : Crew) if (M.Task != EMate::Arrested && M.Task != EMate::InCar) F(M); for (const Cop& C : Cops) if (!C.bLeft) F(C); for (const Civ& C : Civs) if (C.Task != ECiv::Gone) F(C);
}
inline void Job::EachThing(const std::function<void(int, EThing, Pt, float, float, float)>& F) const {
	for (const LootBag& B : Bags) if (!B.bLoaded && B.By == -2) F(B.Id, EThing::Bag, B.Fly > 0.f ? B.At + (B.To - B.At) * std::clamp(1.f - B.Fly / B.FlyTotal, 0.f, 1.f) : B.At, B.Z, B.Yaw, float(int(B.Kind)));
	if (Bit.bPlaced) F(590, EThing::Drill, W.DrillAt(), 1.045f, W.DrillYaw(), float(int(Bit.State)));
	for (const Puff& P : Gas) F(P.Id, EThing::Gas, P.At, 0.f, P.Radius, P.Left); for (size_t K = 0; K < H.Map.Smoke.size(); ++K) F(570 + int(K), EThing::Smoke, H.Map.Smoke[K].At, 0.f, H.Map.Smoke[K].Radius, H.Map.Smoke[K].Left);
	for (const Drop& D : Drops) F(D.Id, EThing::Ammo, D.At, 0.f, float(D.Id), D.Left); for (const Kit& K : Kits) F(K.Id, K.Kind == EDeploy::DoctorsBag ? EThing::DoctorsBag : EThing::AmmoCrate, K.At, 0.f, 0.f, float(K.Left));
	for (const auto& G : H.Tools.Gadgets) if (!G.second.bSpent) F(500 + G.first % 60, EThing::Gadget, G.second.At, 0.f, 0.f, float(int(G.second.Type))); for (size_t K = 0; K < Counters.size(); ++K) if (Counters[K].State) F(580 + int(K), EThing::Counter, Counters[K].At, 0.f, 0.f, float(Counters[K].State));
	for (const ParkedBox& B : Boxes) F(B.Id, B.Kind, B.Now(), 0.f, B.Turn(), B.Coming);
	if (Car == ECarState::Here || (Car == ECarState::Coming && CarIn < CarRoll)) F(599, EThing::GetawayCar, CarLane(CarAt, CarLeft()), 0.f, LaneYaw(CarAt, CarLeft()), Car == ECarState::Here ? 1.f : 0.f); if (Pull.Out >= 0.f) F(598, EThing::GetawayCar, CarLane(Pull.At, -Pull.Out), 0.f, LaneYaw(Pull.At, -Pull.Out), 0.f);
	for (const Thrown& G : Grenades) { const float K = 1.f - G.Left / G.Total; F(G.Id, EThing::Grenade, G.From + (G.To - G.From) * K, 1.7f * (1.f - K) + 5.f * K * (1.f - K), 0.f, G.Left); }
}
inline std::string Job::ResultJson() const {
	const JobResult& R = Result; std::string S = "{"; const auto Put = [&](const char* N, const std::string& V) { if (S.size() > 1) S += ","; S += "\"" + std::string(N) + "\":" + V; }; const auto I = [](long V) { return std::to_string(V); }; const auto B = [](bool V) { return std::string(V ? "true" : "false"); };
	Put("won", B(Stage == EJobStage::Paid)); Put("loud", B(R.bLoud)); Put("bags", I(R.Bags)); Put("page", B(R.bPage)); Put("gross", I(R.Gross)); Put("penalty", I(R.Penalty)); Put("share", I(R.Share)); Put("left", I(R.Left)); Put("seconds", I(long(R.Seconds))); Put("waves", I(R.Waves)); Put("broken", I(R.Broken)); Put("police", I(R.CopsDown)); Put("byCrew", I(R.ByCrew)); Put("downs", I(R.Downs)); Put("civilians", I(R.CivHurt)); Put("hostages", I(R.Hostages)); Put("shots", I(R.Shots)); Put("hits", I(R.Hits)); Put("heads", I(R.Heads)); Put("crewDamage", I(long(R.CrewDamage * 100.f)));
	std::string F = "["; for (EFact X : R.Seen) F += (F.size() > 1 ? "," : "") + I(int(X)); Put("seen", F + "]"); return S + "}";
}
inline std::string Job::NamesJson() {
	std::string S = "{"; const auto List = [&](const char* N, std::initializer_list<const char*> L) { if (S.size() > 1) S += ","; S += "\"" + std::string(N) + "\":["; bool b = false; for (const char* X : L) { S += b ? ",\"" : "\""; S += X; S += "\""; b = true; } S += "]"; };
	const auto Span = [&](const char* N, const char* const* L, size_t C) { S += ",\"" + std::string(N) + "\":["; for (size_t K = 0; K < C; ++K) S += std::string(K ? ",\"" : "\"") + L[K] + "\""; S += "]"; };
#define X(N) #N,
	List("cue", {NR_JOB_CUES(X)}); List("line", {NR_LINES(X)});
#undef X
	List("stage", {"Look", "Quiet", "Loud", "Getaway", "Paid", "Lost"}); List("wavePhase", {"None", "First", "Warning", "Assault", "Pause", "Push"}); List("drillState", {"None", "Running", "Jammed", "NoPower", "Done"}); List("carState", {"None", "Coming", "Here", "Driving", "Safe", "Wrecked"}); List("order", {"Follow", "Hold", "TakeBag", "Revive", "Car"});
	List("pose", {"stand", "walk", "run", "aim", "fire", "reload", "crouch", "crouchAim", "handsUp", "knees", "tied", "hurt", "downed", "dead", "revive", "use", "carryWalk", "throw", "phone", "punch", "cower", "drive"}); List("thing", {"bag", "drill", "gas", "smoke", "ammunition", "doctorsBag", "ammunitionCrate", "gadget", "counter", "squadCar", "getawayCar", "trafficCar", "parkedCar", "roadblock", "grenade"});
	Span("offer", DoNames, std::size(DoNames)); Span("goal", GoalNames, std::size(GoalNames)); Span("kind", KindNames, std::size(KindNames)); Span("bag", BagNames, std::size(BagNames)); Span("trick", TrickNames, std::size(TrickNames)); Span("trickNote", TrickNotes, std::size(TrickNotes)); const char* G[4]; for (int K = 0; K < 4; ++K) G[K] = Guns[K].Name; Span("gun", G, 4);
	S += ",\"trickPrice\":["; for (size_t K = 0; K < std::size(TrickPrices); ++K) S += (K ? "," : "") + std::to_string(TrickPrices[K]); S += "],\"gunPrice\":["; for (size_t K = 0; K < std::size(GunPrices); ++K) S += (K ? "," : "") + std::to_string(GunPrices[K]); return S + "]}";
}

// ---- what differs from night to night, NRJobPlan.h ----
inline void JobPlan::Begin(Job&) {}
inline void JobPlan::Step(Job&, float) {}
inline HeistShow JobPlan::Show(const Job& J) const {
	HeistShow S; S.Task = float(int(Task)); S.TaskX = TaskAt.X; S.TaskY = TaskAt.Y; S.TaskLeft = TaskLeft; S.Staff = J.bStaff && J.bOpen && !J.Me.bMasked; S.StaffLeft = StaffLeft; S.Warned = float(Warned); S.Bar = float(int(Bar)); S.BarX = BarAt.X; S.BarY = BarAt.Y; S.BarDone = BarDone;
	S.Alley = J.Loud() ? float(J.bCarInAlley) : float(J.Setup.Seed % 3 != 0); S.Furs = float(Furs); S.Lever = float(Lever); S.FirstSide = J.Setup.Seed / 3 % 2 ? 0.f : 1.f; return S;
}

} // namespace nr
