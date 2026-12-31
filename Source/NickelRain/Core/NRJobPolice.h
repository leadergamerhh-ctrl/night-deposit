// Night Deposit core: what the police do once it is loud. Part of NRJob.h.
// They act on Knows, which is filled only by their own eyes and ears and by what others shout.
#pragma once

namespace nr {

inline Cop& Job::AddCop(EKind K, Pt At, int Side) {
	Cop C; C.Id = NextCop++; C.Kind = K; C.At = C.Last = C.Goal = At; C.Side = Side; const CopDef& D = CopDefs[int(K)]; C.Health = D.Health * T.CopHealth; C.Gun = D.Gun; C.NextThink = Rng.In(0.f, 0.25f); C.FireIn = 0.5f; C.Pose = EPose::Run;
	if (K == EKind::Bulldog) C.Plate = 320.f * T.CopHealth;
	if (K == EKind::Riot) C.bHelmet = true;
	if (K == EKind::Gasser) C.Gas = 3;
	if (Cops.size() >= 47) for (size_t I = 0; I < Cops.size(); ++I) if (!Fights(Cops[I]) && !Cops[I].bTied) { Cops.erase(Cops.begin() + long(I)); break; }
	if (Cops.size() < 47) Cops.push_back(C); else Cops.back() = C;
	return Cops.back();
}

inline void Job::GoLoud(int Why) {
	if (!Quietly()) return;
	Stage = EJobStage::Loud; LoudAt = Clock; H.bLoud = true; H.bPoliceCalled = true; Phase = EWave::First; PhaseLeft = T.FirstWave; Result.bLoud = true; bDialling = false; bClosing = false; StreetHeat = 0.f; MissLeft = -1.f; bCrewIn = true;
	Say(EJobCue::GoesLoud, 0, Me.At, 1.2f, float(Why)); Facts.insert(EFact::WentLoud); if (Why == 1) Facts.insert(EFact::HeardGunfire);
	if (Why != 4) H.RingBell(Setup.Counters.count(ECounter::BatteryBell) > 0 && !bBattery);
	for (const Guard& G : H.Guards) { // the watchmen draw their guns
		Cop& C = AddCop(G.bPolice ? EKind::Patrolman : EKind::Watchman, G.At, 0); C.Id = G.Id; C.Face = G.Face; C.Task = ECop::Advance; C.FireIn = 1.f;
		if (!G.Up()) { C.bUp = false; C.bTied = G.DownFor < -100.f; C.Pose = C.bTied ? EPose::Tied : EPose::Downed; C.Health = 0.f; C.Life = 0.f; } else if (G.bSawThief && G.Unseen < 6.f) C.Knows[0] = Trace{G.Interest, G.Unseen, true};
	}
	H.Guards.clear(); H.Tools.Foes.clear(); ToolsRead = H.Tools.Log.size();
	for (Cop& C : Cops) if (C.Kind == EKind::Sergeant) { C.Task = ECop::Advance; C.Knows[0] = Trace{Me.At, 0.f, false}; }
	if (Car == ECarState::Here && !Me.bInCar) { Car = ECarState::None; W.Leave(CarSlot); CarSlot = -1; Pull = {CarAt, 0.f, 0.f}; Say(EJobCue::CarLeaves, 0, CarAt); } // the driver pulls out of the alley before it is sealed
	bCarInAlley = Setup.Seed % 3 != 0; SquadSide = Setup.Seed / 3 % 2 ? 1 : 0; if (H.bSafeOpened) CallCar();
	for (int I = 0; I < 3; ++I) { Mate& M = Crew[I]; if (!M.Up()) continue; M.Task = EMate::Follow; M.Order = EOrder::Follow; M.Flags |= FlagMasked; M.Path.clear(); M.NextThink = 0.2f * float(I); }
	Line(1, ELine::GoingLoud, 0.f);
	for (Civ& C : Civs) if (C.Task != ECiv::Tied && C.Task != ECiv::Floor && C.Task != ECiv::Gone) { C.Task = C.bInside ? ECiv::Frozen : ECiv::Flee; C.Left = Rng.In(6.f, 14.f); C.Path.clear(); Say(EJobCue::CivScream, C.Id, C.At); }
}

inline void Job::Ears(Pt At, float Loud, int Who) {
	if (!Loud || !this->Loud()) return;
	for (Cop& C : Cops) if (Fights(C)) {
		const float D = C.At.Dist(At); if (D > Loud) continue; const float A = Audibility(Loud, D, D > 3.f ? W.Walls(At, C.At) : 0, (H.bRaining ? 0.3f : 0.f) + (H.bTrain ? 0.5f : 0.f)); if (A < 0.08f) continue;
		Trace& K = C.Knows[Who]; if (K.Age < 1.5f && K.bSure) continue; const float Off = 2.4f * (1.f - A); K = Trace{At + Pt{Rng.In(-Off, Off), Rng.In(-Off, Off)}, 0.3f, false};
	}
}

// ---- the clock of the waves ----
// One new problem in each wave: riot officer, gasser, marksman, Bulldog. The lineman comes on his own while the drill runs.
inline void Job::Compose() {
	Queue.clear(); const int V = std::max(1, Wave), L = int(Setup.Level), N = std::min(30, T.WaveBase + T.WaveStep * (std::min(V, 4) - 1) + T.LateStep * std::max(0, V - 4)); const auto Add = [&](EKind K, int C) { while (C-- > 0) Queue.push_back(K); };
	Add(EKind::Riot, V == 1 ? 1 : 1 + L + (V > 3)); if (V == 2 || V > 3) Add(EKind::Gasser, 1 + (V > 3 && L > 1)); if (V > 2) Add(EKind::Marksman, 1); if (V > 3) Add(EKind::Bulldog, 1 + (V > 4 && L > 1));
	while (int(Queue.size()) < N) Queue.push_back(EKind::Patrolman);
	for (size_t K = Queue.size(); K > 1; --K) std::swap(Queue[K - 1], Queue[size_t(Rng.Below(int(K)))]);
	for (size_t K = 0; K < 2; ++K) for (size_t J = K; J < Queue.size(); ++J) if (Queue[J] == EKind::Patrolman) { std::swap(Queue[K], Queue[J]); break; } // the plain ones come first
	std::reverse(Queue.begin(), Queue.end()); Planned = Fallen = WaveFor = 0.f; bLineman = false; SquadLeft = 0; for (EKind K : Queue) Planned += float(CopDefs[int(K)].Threat);
}
inline int Job::SpawnSpot(int Side) const {
	const std::vector<Spot>& S = W.Spawns(); int Best = 0; float Low = 1e9f;
	for (size_t K = 0; K < S.size(); ++K) {
		const float D = WayIn[Side & 1][K], Near = S[K].At.Dist(Me.At); if (D > 110.f) continue;
		const bool bSeen = Near < 60.f && (W.Sees(Me.At, 1.62f, S[K].At, 1.5f) || W.Sees(Me.At, 1.62f, S[K].At + Pt{0.8f, 0.8f}, 1.5f));
		const float V = D + (bSeen ? 300.f : 0.f) + (Near < 20.f ? 300.f : 0.f) + float((unsigned(Turn) * 7u + unsigned(K) * 13u) % 11u) * 1.6f; if (V < Low) { Low = V; Best = int(K); }
	}
	return Best;
}
inline void Job::Spawn(float Dt) {
	if (Queue.empty() || (SpawnIn -= Dt) > 0.f) return;
	const bool bPush = Phase == EWave::Push; const int Most = bPush ? std::max(T.MaxAlive, std::min(T.PushMost, T.MaxAlive + T.PushMore)) : T.MaxAlive; if (PoliceAlive() >= Most) { SpawnIn = 0.6f; return; }
	SpawnIn = T.SpawnGap * (bPush ? T.PushGap : 1.f) * Rng.In(0.7f, 1.3f);
	if (SquadLeft <= 0) { SquadLeft = 2; SquadSide = 1 - SquadSide; if (Phase != EWave::First) Line(0, SquadSide ? ELine::FromAlley : ELine::FromFront, 3.f); } --SquadLeft; // four men from one side, then the other
	const int Side = Wave > 2 && Rng.Unit() < 0.3f ? 1 - SquadSide : SquadSide; const Pt At = W.Spawns().empty() ? Pt{-28.f, -3.f} : W.Spawns()[size_t(SpawnSpot(Side))].At; int First = -1, Live = 0; for (const Cop& C : Cops) Live += Fights(C) && Special(C.Kind); const int Cap = T.Specials + (Wave > 3);
	for (int K = 0; K < 2 && !Queue.empty() && PoliceAlive() < Most; ++K) {
		if (Special(Queue.back()) && Live >= Cap) { size_t J = Queue.size(); while (J > 0 && Special(Queue[J - 1])) --J; if (J == 0) return; std::swap(Queue[J - 1], Queue.back()); } // too many specialists at once: the next plain man goes first
		const EKind Kind = Queue.back(); Queue.pop_back(); Live += Special(Kind); const auto Tell = [&](Cop& C) { if (Special(Kind)) { Say(EJobCue::SpecialComes, C.Id, C.At, C.Z + 1.5f, float(int(Kind))); Line(0, Kind == EKind::Gasser ? ELine::SeeGasser : Kind == EKind::Lineman ? ELine::SeeLineman : Kind == EKind::Marksman ? ELine::SeeMarksman : ELine::SeeBulldog, 0.f); bBulldogSeen |= Kind == EKind::Bulldog; Siege.Arrives(*this, C); } };
		if (Kind == EKind::Marksman) { const std::vector<Spot>& P = W.Posts(); int Slot = -1; for (size_t J = 0; J < P.size(); ++J) { const size_t I = (J + size_t(Setup.Seed) + size_t(Wave)) % P.size(); bool bOpenSpot = true; for (const Cop& C : Cops) bOpenSpot &= !(Fights(C) && C.Kind == EKind::Marksman && C.Spot == int(I)); if (bOpenSpot) { Slot = int(I); break; } }
			if (Slot >= 0) { Cop& C = AddCop(EKind::Marksman, P[size_t(Slot)].At, 0); C.Z = P[size_t(Slot)].Z; C.Face = P[size_t(Slot)].Face; C.Spot = Slot; C.Task = ECop::Hold; C.FireIn = 3.f; C.Pose = EPose::CrouchAim; Tell(C); } continue; }
		Cop& C = AddCop(Kind, W.Nearest(At + Pt{0.8f * float(K), 0.8f * float(K)}), Side); C.Task = ECop::Advance; const int Id = C.Id; Tell(C); if (First < 0) First = Id; else { C.Pair = First; for (Cop& O : Cops) if (O.Id == First) O.Pair = Id; }
	}
}
// Somebody is out of the fight: count it against the nerve of this wave.
inline void Job::Fell(const Cop& C, int By) {
	Fallen += float(CopDefs[int(C.Kind)].Threat);
	if (By == 0 && CourageIn <= 0.f && !Me.bDown && C.At.Dist(Me.At) < T.CourageNear && Me.Armour < T.Armour) { CourageIn = T.CourageEvery; Me.Armour = std::min(T.Armour, Me.Armour + T.Courage); Say(EJobCue::Courage, 0, Me.At); }
}
inline void Job::EndWave(bool bBroken) {
	Phase = EWave::Pause; Result.Waves = Wave; Result.Broken += bBroken; PhaseLeft = T.Pause + T.HostagePause * float(std::min(T.HostagesCount, Hostages())) + (bBroken ? T.NervePause : 0.f); PauseLong = PhaseLeft; Queue.clear(); TradesLeft = T.TradesEach; PhoneIn = T.PhoneAfter;
	Say(EJobCue::WaveEnd, Wave, jobmap::FrontOut, 1.2f, bBroken ? 1.f : 0.f); if (bBroken) Say(EJobCue::WaveBroken, Wave, jobmap::FrontOut); Line(0, bBroken ? ELine::TheyBreak : ELine::TheyRest, 0.f);
	for (Cop& C : Cops) if (Fights(C)) { C.Task = ECop::Fallback; C.Path.clear(); C.Wait = 0.f; C.Shots = 0; C.Tell = C.Throw = 0.f; if (Rng.Unit() < 0.3f) Say(EJobCue::CopFallsBack, C.Id, C.At); }
}
// One hostage walks out. A partner under arrest comes back for it, or the police wait longer.
inline void Job::Trade(int With) {
	if (TradesLeft <= 0 || bCivHurt) return; bool bGone = false;
	for (Civ& C : Civs) if (!bGone && C.Task == ECiv::Tied && (With < 0 || C.Id == With)) { C.Task = ECiv::Flee; C.bSaw = true; C.Seen = Me.At; C.Path.clear(); bGone = true; Say(EJobCue::Traded, C.Id, C.At); }
	for (Cop& C : Cops) if (!bGone && C.bTied && !C.bLeft && (With < 0 || C.Id == With)) { C.bTied = false; C.bLeft = true; C.Life = 99.f; C.bUp = false; bGone = true; Say(EJobCue::Traded, C.Id, C.At); }
	if (!bGone) return; --TradesLeft; bool bBack = Me.bTaken; for (const Mate& M : Crew) bBack |= M.Task == EMate::Arrested;
	if (Me.bTaken) bTradedMe = true; if (bBack && HomeIn < 0.f) HomeIn = 5.f; else if (Phase == EWave::First) FirstMore += T.TradePause; else if (const float More = std::min(T.TradePause, T.PauseMost - PauseLong); More > 0.f) { PauseLong += More; PhaseLeft += More; }
	for (Kit& K : Kits) if (K.Left < 3) { ++K.Left; break; } if (TradesLeft <= 0) bPhone = false; Line(1, ELine::TakeTheHostage, 0.f);
}
inline void Job::CallCar() { if (!Loud() || Car == ECarState::Coming || Car == ECarState::Here) return; CarIn = T.CarAfter; Car = ECarState::Coming; CarAt = bCarInAlley ? jobmap::CarAlley : jobmap::CarStreet; Say(EJobCue::CarComing, 0, CarAt, 1.f, CarIn); Say(EJobCue::CarCalled, 102, CarAt, 1.f, bCarInAlley ? 1.f : 0.f); Line(2, ELine::CallingCar, 0.f); }
inline void Job::StepWaves(float Dt) {
	const float L = Clock - LoudAt - (H.bLineCut ? T.LineCutDelay : 0.f); PhaseLeft -= Dt; WaveFor += Dt; CourageIn -= Dt; Spawn(Dt);
	const auto Warn = [&] { Phase = EWave::Warning; PhaseLeft = T.Warning; ++Wave; bPhone = false; PhoneIn = -1.f; Compose(); SpawnIn = 2.f; Say(EJobCue::WaveWarning, Wave, jobmap::FrontOut); Line(1, ELine::TheyCome, 0.f); }; // they set off during the warning and arrive with the assault
	const auto Wake = [&] { for (Cop& C : Cops) if (C.Task == ECop::Fallback) { C.Task = ECop::Advance; C.Path.clear(); C.Wait = 0.f; } };
	const auto Lineman = [&] { if (bLineman || WaveFor < T.LinemanAfter || Bit.State != EDrill::Running || Bit.Done > T.LinemanUntil) return; int Live = 0; for (const Cop& C : Cops) Live += Fights(C) && Special(C.Kind); if (Live >= T.Specials + (Wave > 3) || PoliceAlive() > T.MaxAlive) return; bLineman = true; Queue.push_back(EKind::Lineman); SpawnIn = 0.f; };
	switch (Phase) {
	case EWave::First: {
		PhaseLeft = T.FirstWave + FirstMore - L;
		if (LateSpawns == 0 && L > T.Patrolmen) { ++LateSpawns; Queue.assign(2, EKind::Patrolman); SpawnIn = 0.f; Say(EJobCue::PoliceHere, 0, jobmap::FrontOut); }
		if (LateSpawns == 1 && L > T.SquadCars - 5.f) { // two squad cars, each from its own side and in its own lane, from where no other car is
			const Pt At[] = {{-12.5f, -8.2f}, {15.5f, -11.8f}}; Pt From[2]; bool bRoom = true; for (int K = 0; K < 2; ++K) { float Far = 60.f; const auto Taken = [&] { From[K] = {At[K].X + (K ? Far : -Far), K ? -8.2f : -12.f}; for (const auto& C : W.Rolls(1)) if (C.At.Dist(From[K]) < 9.f) return true; return false; }; while (Taken() && Far > 30.f) Far -= 3.f; bRoom &= !Taken(); }
			if (bRoom || L > T.SquadCars) { ++LateSpawns; for (int K = 0; K < 2; ++K) { ParkedBox B; B.Id = NewId(); B.At = At[K]; B.From = From[K]; B.Yaw = YawOf(K ? Pt{-1.f, 0.f} : Pt{1.f, 0.f}); B.Coming = 5.f; Boxes.push_back(B); Say(EJobCue::SquadCar, B.Id, B.From); } } }
		if (!bFirstCall && L > T.PhoneFirst) { bFirstCall = true; TradesLeft = 1; PhoneIn = 0.f; }
		if (PhaseLeft <= 0.f) Warn(); break; }
	case EWave::Warning: if (PhaseLeft <= 0.f) { Phase = EWave::Assault; PhaseLeft = T.Assault; WaveFor = 0.f; Say(EJobCue::WaveStart, Wave, jobmap::FrontOut); Wake(); } break;
	case EWave::Assault: Lineman(); if (WaveFor > T.NerveLeast && (Fallen >= Planned * T.NerveBreaks || (Queue.empty() && PoliceAlive() == 0))) EndWave(true); else if (PhaseLeft <= 0.f) EndWave(false); break;
	case EWave::Pause: if (PhaseLeft <= 0.f) Warn(); break;
	case EWave::Push: if (!bLull) Lineman(); if (!bBulldogSeen && WaveFor > 10.f && !bLull) { bBulldogSeen = true; Queue.push_back(EKind::Bulldog); SpawnIn = 0.f; } if (Queue.empty() && !bLull) { const float P = WaveFor; const bool bMan = bLineman; Compose(); WaveFor = P; bLineman = bMan; }
		if (PhaseLeft <= 0.f) { bLull = !bLull; PhaseLeft = bLull ? T.PushLull : T.Push; if (bLull) { Queue.clear(); Say(EJobCue::PushLull, 0, jobmap::FrontOut); } else { WaveFor = 0.f; bLineman = false; Say(EJobCue::PushStarts, 0, jobmap::FrontOut); } } break;
	default: break;
	}
	if (Phase != EWave::Push && Car == ECarState::Here && BagsLoaded() >= T.BagsNeeded && (bPage || Me.bInCar)) { Phase = EWave::Push; bLull = false; PhaseLeft = T.Push; bPhone = false; PhoneIn = -1.f; Compose(); SpawnIn = 0.f; Wake(); Say(EJobCue::PushStarts, Wave, jobmap::FrontOut); Line(1, ELine::LastPush, 0.f); }
	if (PhoneIn >= 0.f && (PhoneIn -= Dt) < 0.f && !bCivHurt) { bPhone = true; if (!H.bLineCut) { Say(EJobCue::PhoneRings, 0, ToPt(pawnshop::ShopPhone)); Line(2, ELine::PhoneRings, 0.f); } }
	if (Me.bTaken) { TakenFor += Dt; if (HomeIn < 0.f && !bTradedMe && !bCivHurt && Hostages() > 0 && TakenFor > T.TakenWait && (Phase == EWave::Pause || (Phase == EWave::Push && bLull) || Phase == EWave::First)) { TradesLeft = std::max(1, TradesLeft); Trade(-1); } }
	if (HomeIn > 0.f && (HomeIn -= Dt) <= 0.f) { // the hostage walks out, one of ours walks in
		HomeIn = -1.f; const Pt At = W.Nearest(jobmap::FrontOut);
		if (Me.bTaken) { Me.At = Me.Last = At; Me.Downs = T.DownsAllowed - 1; RaiseMe(T.ReviveHealth); Me.Armour = 0.f; TakenFor = 0.f; Say(EJobCue::MateBack, 0, At); }
		else for (Mate& M : Crew) if (M.Task == EMate::Arrested) { M.Task = EMate::Follow; M.Order = EOrder::Follow; M.Health = T.MateHealth; M.Armour = T.MateArmour; M.Downs = 0; M.At = M.Last = At; M.Path.clear(); M.NextThink = 0.f; Say(EJobCue::MateBack, M.Id, At); Line(M.Id - 100, ELine::BackAgain, 0.f); break; }
	}
}

inline void Job::StepPolice(float Dt) {
	for (ParkedBox& B : Boxes) if (B.Coming > 0.f) {
		const Pt F = Heading(B.Turn()), P = B.Now(); bool bMe = false; const float Go = Brake(P, F, P.Dist(B.At) * 2.f / std::max(B.Coming, 0.1f), &bMe);
		B.Coming -= Dt * Go; Sweep(P, F); if (Go < 0.05f && (B.Held += Dt * (bMe ? 1.f : 0.3f)) > 2.f) B.Yaw = B.Turn(), B.At = P, B.Coming = 0.f; if (B.Coming > 0.f) continue; B.Coming = 0.f; // stopped for good: the men get out where it stands
		B.Slot = W.Park(B.At, F, 3, 0); const Pt N{0.f, -1.f}; Say(EJobCue::CarStops, B.Id, B.At);
		if (Loud()) for (int K = 0; K < 2; ++K) { Cop& C = AddCop(EKind::Patrolman, W.Nearest(B.At + N * 1.6f + F * (K ? 0.9f : -0.9f)), &B == &Boxes[0] ? 0 : 1); C.Task = ECop::Advance; C.Pair = K ? C.Id - 1 : C.Id + 1; } }
	if (!Loud()) { // only the sergeant is out, walking up and down
		for (Cop& C : Cops) { C.PoseTime += Dt; if (C.Kind != EKind::Sergeant) continue; if (C.Wait > 0.f) { C.Wait -= Dt; C.Speed = 0.f; SetPose(C, EPose::Stand); TurnTo(C, Heading(std::sin(Clock * 0.5f) * 1.4f + 3.14f), Dt * 2.f); continue; }
			if (C.Path.empty() && !GetPath(C.At, W.Nearest(Pt{C.At.X < 0.f ? 8.f : -8.f, -2.3f}), C.Path)) continue; if (WalkOn(C, C.Path, 1.2f, Dt)) C.Wait = 5.f; SetPose(C, C.Speed > 0.2f ? EPose::Walk : EPose::Stand); }
		return;
	}
	WhistleIn -= Dt; int Dead = 0; for (size_t K = Cops.size(); K-- > 0;) if (!Cops[K].bUp && !Cops[K].bTied && (++Dead > 14 || Cops[K].Life > 60.f || Cops[K].bLeft)) Cops.erase(Cops.begin() + long(K));
	StepWaves(Dt);
	if (!H.Tools.Gadgets.empty()) ToolsOnCops();
	for (size_t K = 0; K < Words.size();) if ((Words[K].In -= Dt) <= 0.f) { const Word V = Words[K]; Words.erase(Words.begin() + long(K)); const Cop* By = nullptr; for (const Cop& C : Cops) if (C.Id == V.By && Fights(C)) By = &C;
		if (By) { Say(EJobCue::CopShout, V.By, By->At, 1.6f, float(V.Who)); for (Cop& C : Cops) if (C.Id != V.By && Fights(C) && C.At.Dist(By->At) < (By->Kind == EKind::Sergeant ? 2.f : 1.f) * T.VoiceFar && C.Knows[V.Who].Age > V.What.Age + 0.5f) C.Knows[V.Who] = Trace{V.What.At, V.What.Age, false}; } } else { Words[K].What.Age += Dt; ++K; }
	for (size_t K = 0; K < Cops.size(); ++K) StepCop(Cops[K], Dt);
}

// Gadgets still work on the police: they step on traps, cough and follow noises.
inline void Job::ToolsOnCops() {
	for (const Cop& C : Cops) { Foe& F = H.Tools.Foes[C.Id]; F.Id = C.Id; F.At = C.Last; F.Target = C.At; F.bHasTarget = true; F.bDown = !Fights(C) || C.Z > 1.f; F.bMask = C.Kind == EKind::Gasser || Setup.Counters.count(ECounter::GasMasks); F.bIgnoresNoise = C.Target >= 0; }
	if (H.Tools.Foes.size() > 64) H.Tools.Foes.clear(); else H.Tools.Step(0.05f, 1000.f);
	for (; ToolsRead < H.Tools.Log.size(); ++ToolsRead) { const Happening E = H.Tools.Log[ToolsRead]; for (Cop& C : Cops) if (C.Id == E.Foe && Fights(C)) {
		if (E.What == EHappening::FoeDown) HurtCop(C, C.Kind == EKind::Bulldog ? 160.f : 500.f, EPart::None, C.At, 0);
		else if (E.What == EHappening::Lured) { C.Goal = H.Tools.Gadgets[E.Gadget].At; C.Wait = 0.f; C.NextThink = 3.f; GetPath(C.At, C.Goal, C.Path); } } }
}

// ---- one man ----
inline void Job::LookRound(Cop& C, float Passed) {
	const CopDef& D = CopDefs[int(C.Kind)]; const float Eye = C.Z + (C.Pose == EPose::Crouch ? 1.05f : 1.62f), Far = C.Kind == EKind::Marksman ? 70.f : 42.f; int Best = -1; float Low = 1e9f;
	for (int I = 0; I < CrewSize; ++I) { if (!ThiefUp(I)) { C.Knows[I].Age = 99.f; continue; }
		const Pt To = ThiefAt(I) - C.At; const float L = Len(To); bool bSee = L < Far;
		if (bSee && L > 2.2f) { const Pt N = Norm(To); bSee = N.X * C.Face.X + N.Y * C.Face.Y > (C.Knows[I].Age < 2.f ? -0.3f : 0.1f); }
		if (bSee) bSee = W.Sees(C.At, Eye, ThiefAt(I), I == 0 && Me.bInCar ? 1.9f : ThiefTall(I) - 0.18f) && !(I == 0 && Me.bCrouched && L > 14.f && Me.Speed < 0.5f && !H.Map.Power[1] && W.Inside(Me.At));
		if (bSee) {
			const bool bNew = C.Knows[I].Age > 3.f; C.Knows[I] = Trace{ThiefAt(I), 0.f, true};
			if (bNew) Say(EJobCue::CopSees, C.Id, C.At, 1.6f, float(I)); if (bNew && WhistleIn <= 0.f) { WhistleIn = 12.f; Say(EJobCue::CopWhistle, C.Id, C.At); for (Cop& O : Cops) if (&O != &C && Fights(O) && O.At.Dist(C.At) < 40.f && O.Knows[I].Age > 3.f) O.Knows[I] = Trace{C.At + To * 0.7f, 1.f, false}; }
			if (C.NextShout <= 0.f && Words.size() < 30) { C.NextShout = Rng.In(2.f, 3.5f); Words.push_back(Word{T.ShareDelay, C.Id, I, C.Knows[I]}); }
			const float S = L + (I == C.Target ? -3.f : 0.f) + (I == 0 ? -1.f : 0.f) + Rng.In(0.f, 2.f); if (S < Low) { Low = S; Best = I; }
		} else if (C.Knows[I].Age < T.Forget && C.Knows[I].Age > 1.f && L > 1.f && C.At.Dist(C.Knows[I].At) < 12.f && W.Sees(C.At, Eye, C.Knows[I].At, 1.2f) && (C.Knows[I].At - C.At).X * C.Face.X + (C.Knows[I].At - C.At).Y * C.Face.Y > 0.f) C.Knows[I].Age = 99.f; // he looked, nobody there
	}
	if (Best != C.Target) { if (C.Lost > 1.2f || C.Target < 0) C.SeenFor = 0.f; if (Best >= 0 && C.Lost > 1.2f) C.FireIn = std::max(C.FireIn, D.Reaction * T.CopReact * Rng.In(0.8f, 1.3f)); if (Best < 0) { C.Tell = 0.f; C.Shots = 0; } }
	C.Target = Best; if (Best >= 0) { C.SeenFor += Passed; C.Lost = 0.f; } else C.Lost += Passed;
}
inline void Job::SendTo(Cop& C, Pt To) { C.Goal = To; C.NextPath = 0.f; C.Path.clear(); }
inline int Job::PickCover(const Cop& C, Pt Where, bool bAway) const {
	const std::vector<Spot>& S = W.Cover(); int Top[4] = {-1, -1, -1, -1}; float V[4] = {1e9f, 1e9f, 1e9f, 1e9f}; const CopDef& D = CopDefs[int(C.Kind)]; const float Want = std::clamp(D.Near + 2.f, 3.f, 11.f); const bool bIn = W.Inside(Where); Dice R(uint32_t(C.Id * 977 + Turn));
	for (size_t K = 0; K < S.size(); ++K) {
		const Pt P = S[K].At; const float A = P.Dist(Where), B = P.Dist(C.At); if (bAway ? (A < 13.f || A > 40.f || W.Inside(P)) : A > 16.f) continue;
		float E = bAway ? B + (A < 18.f ? 4.f : 0.f) : std::fabs(A - Want) + 0.3f * B + (W.Inside(P) != bIn ? 3.f : 0.f); E += R.In(0.f, 3.f); if (int(K) == C.Spot) E += 2.f;
		const Pt N = Norm(Where - P); if (N.X * S[K].Face.X + N.Y * S[K].Face.Y < 0.f) E += 2.f;
		if (E >= V[3]) continue; bool bTaken = false; for (const Cop& O : Cops) if (&O != &C && Fights(O) && O.Spot == int(K)) bTaken = true; if (bTaken) continue;
		int J = 3; while (J > 0 && V[J - 1] > E) { V[J] = V[J - 1]; Top[J] = Top[J - 1]; --J; } V[J] = E; Top[J] = int(K);
	}
	if (bAway) return Top[0]; for (int K = 0; K < 4; ++K) if (Top[K] >= 0 && W.Sees(S[size_t(Top[K])].At, 1.6f, Where, 1.3f)) return Top[K];
	return Top[0];
}
inline void Job::Think(Cop& C) {
	const CopDef& D = CopDefs[int(C.Kind)]; if (C.Kind == EKind::Marksman) return;
	const Pt OutAt[] = {jobmap::FrontOut, jobmap::BackOut}; const bool bIn = W.Inside(C.At); const auto Open_ = [&] { return C.Side ? W.bBackOpen : W.bShutterOpen; };
	int Who = -1; float Age = T.Forget; for (int I = 0; I < CrewSize; ++I) if (ThiefUp(I) && C.Knows[I].Age < Age) { Age = C.Knows[I].Age; Who = I; } if (C.Target >= 0) { Who = C.Target; Age = 0.f; }
	if (C.Task == ECop::Fallback) { if (C.Path.empty() && (C.At.Dist(C.Goal) > 1.5f || C.Wait <= 0.f)) { C.Spot = PickCover(C, jobmap::ShopMiddle, true); C.Wait = 60.f; if (C.Spot >= 0) SendTo(C, W.Cover()[size_t(C.Spot)].At); else SendTo(C, W.Spawns()[size_t(SpawnSpot(C.Side))].At); } return; }
	if (C.Task == ECop::Breach) return;
	// errands first
	if (C.Kind == EKind::Lineman && H.Map.Power[2] && C.Gas == 0) { const Pt Box = ToPt(pawnshop::FuseStand); C.Task = ECop::Errand; if (C.At.Dist(Box) > 0.7f && C.Goal.Dist(Box) > 0.3f && !(C.Goal.Dist(OutAt[C.Side]) < 0.5f && !bIn)) SendTo(C, bIn ? Box : OutAt[C.Side]); if (!bIn && C.At.Dist(OutAt[C.Side]) < 1.3f) { if (!Open_()) { C.Task = ECop::Breach; C.Wait = T.BreachTime; Say(EJobCue::Breach, C.Id, C.At, 1.f, 0.f); } else SendTo(C, Box); } return; }
	if (C.Kind == EKind::Gasser && C.Gas > 0 && GasIn <= 0.f && C.Knows[0].Age < 4.f && C.Recover <= 0.f && ThiefUp(0) && (CampFor > T.CampTime || (Wave > 3 && CampFor > T.CampTime * 0.5f))) {
		const Pt At = C.Knows[0].At; const float L = C.At.Dist(At); if (L < 13.f && L > 2.5f && (W.Reach(C.At, 1.8f, At, 1.7f) > 0.98f || (L < 8.f && W.Walls(C.At, At) < 2))) { GasIn = T.GasEvery; C.Throw = T.ThrowTime; C.Path.clear(); SetPose(C, EPose::Throw); TurnTo(C, At - C.At, 9.f); C.Goal = At; Say(EJobCue::CopTell, C.Id, C.At, 1.8f, T.ThrowTime); return; } }
	C.Task = ECop::Advance; const Pt Where = Who >= 0 ? C.Knows[Who].At : Pt{};
	const bool bPress = C.Target >= 0 && !bIn && W.Inside(Where) && (Phase == EWave::Assault || Phase == EWave::Push) && !bLull && C.SeenFor > T.PressAfter && C.Pin < 0.7f && C.Wait <= 0.f; // enough shooting through the window: in they go
	if (C.Target >= 0 && !bPress) {
		const float L = C.At.Dist(Where); if (C.Wait > 0.f) { C.Task = ECop::Hold; return; }
		if (C.Kind == EKind::Riot || C.Kind == EKind::Bulldog) { if (L > D.Near && (bIn == W.Inside(Where) || Open_())) { if (C.Goal.Dist(Where) > 1.5f || C.Path.empty()) SendTo(C, Where); } else { C.Path.clear(); C.Wait = 1.f; } return; }
		if (L < D.Far && (C.Spot < 0 || C.At.Dist(W.Cover()[size_t(C.Spot)].At) < 0.6f) && Rng.Unit() < (L < D.Near + 4.f ? 0.8f : 0.35f)) { C.Path.clear(); C.Wait = Rng.In(1.5f, 3.5f); return; } // a good place: use it for a while
		if (!C.Path.empty() && C.Goal.Dist(Where) < 16.f) return;
		C.Spot = PickCover(C, Where, false); if (C.Spot >= 0 && (bIn == W.Inside(W.Cover()[size_t(C.Spot)].At) || bIn)) SendTo(C, W.Cover()[size_t(C.Spot)].At); else C.Path.clear(); C.Wait = 0.f; return;
	}
	if (C.Wait > 0.f) return;
	if (bPress) C.Side = C.At.Dist(OutAt[0]) <= C.At.Dist(OutAt[1]) ? 0 : 1; const bool bGoIn = Who < 0 || W.Inside(Where);
	if (!bIn && bGoIn) { // through his own door, two at a time
		const Pt Door = OutAt[C.Side]; if (C.At.Dist(Door) > 1.6f) { if (C.Goal.Dist(Door) > 1.6f || C.Path.empty()) SendTo(C, W.Nearest(Door + Pt{Rng.In(-0.9f, 0.9f), C.Side ? Rng.In(0.f, 0.7f) : Rng.In(-0.7f, 0.f)})); return; }
		if (!Open_()) { bool bBusy = false; for (const Cop& O : Cops) bBusy |= O.Task == ECop::Breach && Fights(O) && O.Side == C.Side; if (!bBusy) { C.Task = ECop::Breach; C.Wait = T.BreachTime; Say(EJobCue::Breach, C.Id, C.At, 1.f, 0.f); } else C.Wait = 0.7f; return; }
		if (C.Pair > 0 && C.Stuck < 1.f) for (const Cop& O : Cops) if (O.Id == C.Pair && Fights(O) && !W.Inside(O.At) && O.At.Dist(C.At) > 3.f && O.At.Dist(C.At) < 25.f) { C.Stuck += 0.34f; C.Wait = 0.9f; return; }
		C.Stuck = 0.f;
	}
	if (Who < 0) { if (C.Path.empty()) { C.Task = ECop::Search; const auto& Q = pawnshop::Cover[size_t(Rng.Below(int(std::size(pawnshop::Cover))))]; SendTo(C, ToPt(Q)); C.Wait = 0.f; } return; } // nobody knows anything: search the shop
	if (!C.Path.empty() && C.Goal.Dist(Where) < 9.f && C.NextPath > 0.f) return;
	if (C.Kind != EKind::Riot && C.Kind != EKind::Bulldog && C.At.Dist(Where) > 5.f && Rng.Unit() < 0.7f) if (const int S = PickCover(C, Where, false); S >= 0 && S != C.Spot) { C.Spot = S; SendTo(C, W.Cover()[size_t(S)].At); return; }
	C.Spot = -1; SendTo(C, W.Nearest(Where));
}
inline void Job::CopFire(Cop& C, float Dt) {
	const CopDef& D = CopDefs[int(C.Kind)]; C.FireIn = std::max(0.f, C.FireIn - Dt); if (C.Target < 0 || C.Recover > 0.f) return;
	const Pt At = ThiefAt(C.Target), To = At - C.At; const float L = Len(To); if (!ThiefUp(C.Target)) { C.Tell = 0.f; C.Shots = 0; return; }
	TurnTo(C, To, Dt * (C.Kind == EKind::Bulldog ? 2.6f : 5.f)); C.AimPitch = std::atan2(1.1f - C.Z - 1.45f, std::max(1.f, L));
	const Pt N = Norm(To); const bool bFacing = N.X * C.Face.X + N.Y * C.Face.Y > 0.96f, bMarks = C.Kind == EKind::Marksman; if (L > D.Far * (bMarks ? 1.4f : 1.25f)) return;
	if (C.Tell > 0.f) { if (!bFacing) return; if ((C.Tell -= Dt) > 0.f) return; C.Shots = D.Burst; C.FireIn = 0.f; }
	if (C.Shots > 0) {
		if (C.FireIn > 0.f) return;
		const float Eye = C.Z + 1.45f, Body_ = ThiefTall(C.Target) * 0.62f, Aim = W.Reach(C.At, Eye, At, Body_) > 0.99f ? Body_ : ThiefTall(C.Target) - 0.2f, Moves = C.Target == 0 ? Me.Speed : Crew[C.Target - 1].Speed, E = D.Error * T.CopError * (1.f + 0.16f * Moves) * (C.SeenFor < 1.5f ? 1.35f : 1.f) * (C.Pin > 0.5f ? 1.4f : 1.f) * (C.Target == 0 && Me.bCrouched ? 1.1f : 1.f);
		const float A = Rng.In(0.f, 6.2832f), R = E * std::sqrt(-2.f * std::log(std::max(1e-4f, Rng.Unit()))) * 0.8f; const int Pellets = C.Kind == EKind::Riot ? 6 : 1; const float Yaw = YawOf(N) + R * std::cos(A), Rise = (Aim - Eye) / std::max(0.8f, L);
		for (int K = 0; K < Pellets; ++K) { Ray Q{C.At, Eye, Heading(Yaw + (Pellets > 1 ? Rng.In(-0.055f, 0.055f) : 0.f)), Rise + R * std::sin(A) + (Pellets > 1 ? Rng.In(-0.05f, 0.05f) : 0.f)}; FireRay(Q, C.Id, D.Damage * T.CopDamage, D.Damage * T.CopDamage, Guns[D.Gun]); }
		SetPose(C, EPose::Fire); C.PoseTime = 0.f; --C.Shots; C.FireIn = C.Shots > 0 ? (C.Kind == EKind::Bulldog ? 0.1f : 0.42f) : D.BurstGap * T.CopReact * Rng.In(0.75f, 1.35f); return;
	}
	if (C.FireIn > 0.f || C.Pin > 0.7f || !bFacing) return;
	if (C.Target == 0 && !bMarks) { int Busy = 0; for (const Cop& O : Cops) Busy += Fights(O) && O.Target == 0 && O.Kind != EKind::Marksman && (O.Tell > 0.f || O.Shots > 0); if (Busy >= T.LiveShooters) { C.FireIn = 0.25f; return; } }
	C.Tell = std::max(T.TellLeast, D.Reaction * T.CopReact * (C.SeenFor > 2.f ? 0.75f : 1.f) * Rng.In(0.85f, 1.2f)); Say(bMarks ? EJobCue::Glint : EJobCue::CopTell, C.Id, C.At, C.Z + 1.45f, C.Tell); if (!C.Spot) SetPose(C, EPose::Aim);
}
inline void Job::StepCop(Cop& C, float Dt) {
	C.PoseTime += Dt; C.Last = C.At; C.Speed = 0.f; if (!C.bUp) { C.Life += Dt; return; } if (C.Task == ECop::Surrender) { SetPose(C, C.bTied ? EPose::Tied : EPose::HandsUp); return; }
	C.Life += Dt; C.Recover = std::max(0.f, C.Recover - Dt); C.NextShout -= Dt; C.NextPath -= Dt; C.Pin = std::max(0.f, C.Pin - Dt * 0.7f); C.Wait -= C.Task == ECop::Breach ? 0.f : Dt; for (Trace& K : C.Knows) K.Age += Dt;
	const CopDef& D = CopDefs[int(C.Kind)]; C.HitAgo += Dt; C.Steady -= Dt; if (C.HitAgo > 0.3f) C.HitSum = 0.f;
	if (C.Throw > 0.f) { TurnTo(C, C.Goal - C.At, Dt * 6.f); if ((C.Throw -= Dt) <= 0.f) { --C.Gas; Grenades.push_back(Thrown{NewId(), C.At, W.Nearest(C.Goal + Pt{Rng.In(-0.8f, 0.8f), Rng.In(-0.8f, 0.8f)}), 1.3f, 1.3f}); Say(EJobCue::GasThrown, C.Id, C.At, 1.6f, 1.3f, Grenades.back().To); C.Goal = C.At; C.Recover = 0.4f; } return; }
	if ((C.NextThink -= Dt) <= 0.f) { const float Next = Rng.In(0.18f, 0.3f); C.NextThink = Next; LookRound(C, Next); if (C.Recover <= 0.f) Think(C); }
	if (C.Task == ECop::Breach) { const bool bOpen_ = C.Side ? W.bBackOpen : W.bShutterOpen; SetPose(C, EPose::Use); TurnTo(C, (C.Side ? jobmap::BackDoor : jobmap::FrontDoor) - C.At, Dt * 6.f); if (bOpen_ || (C.Wait -= Dt) <= 0.f) { if (!bOpen_) { (C.Side ? W.bBackOpen : W.bShutterOpen) = true; Say(EJobCue::Breach, C.Id, C.Side ? jobmap::BackDoor : jobmap::FrontDoor, 1.f, 1.f); } C.Task = ECop::Advance; C.Wait = 0.4f; } return; }
	if (C.Task == ECop::Errand && C.At.Dist(ToPt(pawnshop::FuseStand)) < 0.8f && H.Map.Power[2]) { SetPose(C, EPose::Use); C.Path.clear(); C.Lost += Dt; C.Stuck += Dt; if (C.Stuck > T.PowerCutTime) { C.Stuck = 0.f; C.Gas = 1; H.Map.Power[1] = H.Map.Power[2] = false; Say(EJobCue::PowerCut, C.Id, C.At); C.Task = ECop::Advance; Line(2, ELine::NoPower, 0.f); } return; }
	if (C.Task != ECop::Fallback && C.Task != ECop::Errand) CopFire(C, Dt); else if (C.Task == ECop::Fallback && C.Target >= 0 && C.Lost <= 0.f && C.Path.empty()) CopFire(C, Dt);
	const bool bShoots = C.Tell > 0.f || C.Shots > 0, bHeavy = C.Kind == EKind::Riot || C.Kind == EKind::Bulldog; const bool bLow = C.Spot >= 0 && C.Kind != EKind::Marksman && size_t(C.Spot) < W.Cover().size() && W.Cover()[size_t(C.Spot)].Kind == 1 && C.At.Dist(W.Cover()[size_t(C.Spot)].At) < 0.6f;
	if (C.Path.empty() && C.At.Dist(C.Goal) > 0.5f && C.NextPath <= 0.f && (C.Wait <= 0.f || C.Task == ECop::Fallback) && C.Kind != EKind::Marksman) { if (GetPath(C.At, C.Goal, C.Path)) { C.NextPath = 2.5f; if (C.Path.empty()) C.Goal = C.At; } }
	if (!C.Path.empty() && C.Recover <= 0.f && (!bShoots || bHeavy)) {
		// a shut street or alley door ends the walk: it has to be forced or opened first
		const bool bIn = W.Inside(C.At); for (int K = 0; K < 2; ++K) if (!(K ? W.bBackOpen : W.bShutterOpen) && C.At.Dist(K ? jobmap::BackDoor : jobmap::FrontDoor) < 1.3f && W.Inside(C.Path.front()) != bIn) { if (bIn) { (K ? W.bBackOpen : W.bShutterOpen) = true; Say(EJobCue::DoorOpen, C.Id, K ? jobmap::BackDoor : jobmap::FrontDoor); } else { C.Side = K; C.Path.clear(); C.Task = ECop::Breach; C.Wait = T.BreachTime; Say(EJobCue::Breach, C.Id, C.At, 1.f, 0.f); return; } }
		const Pt F = C.Face, Was_ = C.At; const float V = D.Speed * (bShoots ? 0.5f : 1.f) * (C.Task == ECop::Fallback || (C.Target < 0 && C.At.Dist(jobmap::ShopMiddle) > 22.f) ? 1.35f : C.Target < 0 && W.Inside(C.At) ? 0.8f : 1.f);
		WalkOn(C, C.Path, V, Dt); if (C.Target >= 0) { C.Face = F; } if (C.At.Dist(Was_) < V * Dt * 0.2f) { if ((C.Stuck += Dt) > 1.5f) { C.Stuck = 0.f; C.Path.clear(); C.At = W.Nearest(C.At + Pt{Rng.In(-0.3f, 0.3f), Rng.In(-0.3f, 0.3f)}); C.NextPath = 0.f; } } else C.Stuck = std::max(0.f, C.Stuck - Dt);
	}
	if (C.Recover > 0.f && (C.Pose == EPose::Hurt || C.Pose == EPose::Throw)) return;
	SetPose(C, C.Pose == EPose::Fire && C.PoseTime < 0.12f ? EPose::Fire : bShoots ? EPose::Aim : C.Speed > 2.4f ? EPose::Run : C.Speed > 0.2f ? EPose::Walk : bLow && (C.FireIn > 0.35f || C.Pin > 0.7f || C.Target < 0) ? EPose::Crouch : C.Target >= 0 ? EPose::Aim : EPose::Stand);
	C.Flags = (C.Plate <= 0.f && C.Kind == EKind::Bulldog) || (C.Kind == EKind::Riot && !C.bHelmet) ? FlagBroken : 0; if (C.NextShout > 1.8f) C.Flags |= FlagSpeaking; if (!H.Map.Power[1] && W.Inside(C.At)) C.Flags |= FlagTorch;
}

inline void Job::HurtCop(Cop& C, float D, EPart Part, Pt From, int By) {
	if (!C.bUp || C.bLeft) return; const Pt To = Norm(From - C.At); const int Who = By == 0 ? 0 : By >= 100 && By < 103 ? By - 99 : -1;
	if (Part == EPart::Head && C.bHelmet) { C.bHelmet = false; D *= 0.4f; Say(EJobCue::HelmetOff, C.Id, C.At, 1.7f); }
	if (C.Kind == EKind::Bulldog && C.Plate > 0.f && Part == EPart::Body && To.X * C.Face.X + To.Y * C.Face.Y > 0.1f) { C.Plate -= D; D *= 0.2f; Say(EJobCue::HitPlate, C.Id, C.At, 1.3f); if (C.Plate <= 0.f) Say(EJobCue::PlateGone, C.Id, C.At, 1.3f); }
	if (Part == EPart::Tank) { D = 999.f; Say(EJobCue::TankBurst, C.Id, C.At, 1.3f); if (Gas.size() < 12) Gas.push_back(Puff{NewId(), C.At, T.GasRadius * 0.8f, T.GasTime * 0.5f}); for (Cop& O : Cops) if (&O != &C && Fights(O) && O.At.Dist(C.At) < 2.5f && O.Kind != EKind::Gasser) O.Recover = std::max(O.Recover, 2.f); }
	const float Done = std::min(D, C.Health); if (Who == 0) DamageMine += Done; else if (Who > 0) DamageCrew += Done;
	C.Health -= D; if (Who >= 0 && C.Knows[Who].Age > 0.5f) C.Knows[Who] = Trace{From, 0.4f, false};
	if (C.Health > 0.f) { C.Pin = std::min(1.4f, C.Pin + 0.3f); C.HitSum = C.HitAgo < 0.3f ? C.HitSum + D : D; C.HitAgo = 0.f; const bool bFeels = C.Kind != EKind::Bulldog || C.Plate <= 0.f || Part == EPart::Head || To.X * C.Face.X + To.Y * C.Face.Y < -0.1f; if (C.HitSum >= T.Stagger && bFeels && C.Steady <= 0.f) { C.HitSum = 0.f; C.Steady = T.StaggerFor + T.SteadyFor; C.Recover = T.StaggerFor; C.Tell = 0.f; if (C.Throw > 0.f) { C.Throw = 0.f; C.Goal = C.At; } C.Shots = 0; C.FireIn = std::max(C.FireIn, T.StaggerFor); SetPose(C, EPose::Hurt); } return; }
	C.Health = 0.f; C.bUp = false; C.Life = 0.f; C.Path.clear(); C.Tell = 0.f; C.Shots = 0; C.Spot = -1; SetPose(C, EPose::Dead); C.Speed = 0.f; ++Result.CopsDown; Result.ByCrew += Who > 0; Fell(C, By); C.Throw = 0.f; Say(EJobCue::CopDown, C.Id, C.At, 1.f, float(By));
	if (C.Z < 1.f && Drops.size() < 24) Drops.push_back(Drop{NewId(), C.At, 45.f}); if (C.Kind == EKind::Marksman || C.Kind == EKind::Bulldog) if (Who == 0) Line(0, ELine::NiceShot);
	for (Cop& O : Cops) if (O.Pair == C.Id) O.Pair = -1;
}
inline void Job::StepGas(float Dt) {
	GasIn -= Dt; for (Drop& D : Drops) D.Left -= Dt; Drops.erase(std::remove_if(Drops.begin(), Drops.end(), [](const Drop& D) { return D.Left <= 0.f; }), Drops.end());
	for (size_t K = 0; K < Grenades.size();) if ((Grenades[K].Left -= Dt) <= 0.f) { if (Gas.size() < 12) Gas.push_back(Puff{Grenades[K].Id, Grenades[K].To, 0.6f, T.GasTime}); Say(EJobCue::GasBurst, Grenades[K].Id, Grenades[K].To, 0.2f); Line(1, ELine::Gas); Facts.insert(EFact::HeardGunfire); Grenades.erase(Grenades.begin() + long(K)); } else ++K;
	const bool bPulse = int(Clock * 2.f) != int((Clock - Dt) * 2.f);
	for (size_t K = 0; K < Gas.size();) { Puff& P = Gas[K]; P.Radius = std::min(T.GasRadius, P.Radius + Dt * 1.6f); if ((P.Left -= Dt) <= 0.f) { Gas.erase(Gas.begin() + long(K)); continue; }
		if (ThiefUp(0) && P.At.Dist(Me.At) < P.Radius && W.Walls(P.At, Me.At) == 0) { Me.Tear = 1.f; if (bPulse) { Say(EJobCue::Coughing, 0, Me.At); Me.HurtAgo = 0.f; if ((Me.Health -= T.GasHurt * 0.5f * T.CopDamage * 2.f) <= 0.f) { Me.Health = 0.f; DropMe(); } } }
		if (bPulse) for (int I = 0; I < 3; ++I) if (Crew[I].Up() && P.At.Dist(Crew[I].At) < P.Radius && W.Walls(P.At, Crew[I].At) == 0) HurtMate(I, T.GasHurt * 0.6f, -1);
		++K; }
}

// ---- what the player reads of them, NRJobFront.h ----
inline void Front::Arrives(Job&, const Cop& C) { New = C.Kind; NewWho = C.Id; NewIn = Tell; }
inline void Front::Step(Job&, float D) { NewIn = std::max(0.f, NewIn - D); }
inline FrontShow Front::Show(const Job& J) const {
	FrontShow S; S.Nerve = J.Nerve(); S.Side = float(J.SquadSide); S.SideLeft = SideLeft; S.More = float(J.Queue.size()); if (!NewWho) return S;
	for (const Cop& C : J.Cops) if (C.Id == NewWho && Job::Fights(C)) { S.New = float(int(New)); S.NewWho = float(NewWho); S.NewX = C.At.X; S.NewY = C.At.Y; S.NewIn = NewIn; } return S;
}

} // namespace nr
