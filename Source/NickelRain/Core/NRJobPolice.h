// Night Deposit core: what the police do once it is loud. Part of NRJob.h.
// They act on Knows, which is filled only by their own eyes and ears and by what others shout.
#pragma once

namespace nr {

inline Cop& Job::AddCop(EKind K, Pt At, int Side) {
	Cop C; C.Id = NextCop++; C.Kind = K; C.At = C.Last = C.Goal = At; C.Side = Side; const CopDef& D = CopDefs[int(K)]; C.Health = D.Health * T.CopHealth; C.Gun = D.Gun; C.NextThink = Rng.In(0.f, 0.25f); C.FireIn = 0.5f; C.Pose = EPose::Run;
	if (K == EKind::Bulldog) C.Plate = 320.f * T.CopHealth;
	if (K == EKind::Riot) C.bHelmet = true;
	if (K == EKind::Gasser) C.Gas = 3;
	if (Cops.size() >= 47) for (size_t I = 0; I < Cops.size(); ++I) if (!Fights(Cops[I]) && !Cops[I].bTied && !CanTie(Cops[I]) && Cops[I].Task != ECop::Leave) { Cops.erase(Cops.begin() + long(I)); break; }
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
		if (!G.Up()) { C.bUp = false; C.bTied = G.DownFor < -100.f; C.bOut = !C.bTied; C.Pose = C.bTied ? EPose::Tied : EPose::Downed; C.Health = 0.f; C.Life = 0.f; } else if (G.bSawThief && G.Unseen < 6.f) C.Knows[0] = Trace{G.Interest, G.Unseen, true};
	}
	H.Guards.clear(); H.Tools.Foes.clear(); ToolsRead = H.Tools.Log.size();
	for (Cop& C : Cops) if (C.Kind == EKind::Sergeant) { C.Task = ECop::Advance; if (const float L = C.At.Dist(Me.At); L < 30.f && (Why == 1 || W.Sees(C.At, 1.6f, Me.At, 1.4f))) C.Knows[0] = Trace{Me.At + Pt{Rng.In(-0.12f, 0.12f), Rng.In(-0.12f, 0.12f)} * L, 0.f, false}; } // he heard the shot or saw him; else he only knows which shop it is
	if (Car == ECarState::Here && !Me.bInCar) { Car = ECarState::None; W.Leave(CarSlot); CarSlot = -1; Pull = {CarAt, 0.f, 0.f}; Say(EJobCue::CarLeaves, 0, CarAt); } // the driver pulls out of the alley before it is sealed
	bCarInAlley = JobPlan::Tonight(Setup.Seed).bAlley; bSeenHim = true; Siege.Begin(*this); if (H.bSafeOpened) CallCar();
	for (int I = 0; I < 3; ++I) { Mate& M = Crew[I]; if (!M.Up()) continue; M.Task = EMate::Follow; M.Order = EOrder::Follow; M.Flags |= FlagMasked; M.Path.clear(); M.NextThink = 0.2f * float(I); }
	Line(1, ELine::GoingLoud, 0.f); BeatIn = Setup.bLoudStart || Why == 3 ? -1.f : T.BeatComes; // it was quiet until now: the two on their beat round the corner are here before anybody is called
	for (Civ& C : Civs) if (C.Task != ECiv::Tied && C.Task != ECiv::Floor && C.Task != ECiv::Gone) { C.Task = C.bInside ? ECiv::Frozen : ECiv::Flee; C.Left = Rng.In(8.f, 15.f); C.Path.clear(); Say(EJobCue::CivScream, C.Id, C.At); }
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
	Queue.clear(); const int V = std::max(1, Wave), L = int(Setup.Level), N = std::min(30, T.WaveBase + T.WaveStep * (std::min(V, 4) - 1) + T.LateStep * std::max(0, V - 4) + (V == 1 ? T.FirstExtra : 0)); const auto Add = [&](EKind K, int C) { while (C-- > 0) Queue.push_back(K); };
	Add(EKind::Riot, V == 1 ? 1 : 1 + L + (V > 3)); if (V == 2 || V > 3) Add(EKind::Gasser, 1 + (V > 3 && L > 1)); if (V > 2) Add(EKind::Marksman, 1); if (V > 3) Add(EKind::Bulldog, 1 + (V > 4 && L > 1));
	while (int(Queue.size()) < N) Queue.push_back(EKind::Patrolman);
	for (size_t K = Queue.size(); K > 1; --K) std::swap(Queue[K - 1], Queue[size_t(Rng.Below(int(K)))]);
	for (size_t K = 0; K < 2; ++K) for (size_t J = K; J < Queue.size(); ++J) if (Queue[J] == EKind::Patrolman) { std::swap(Queue[K], Queue[J]); break; } // the plain ones come first
	if (V == T.GasWave || V == 3) for (size_t K = 0; K < Queue.size(); ++K) if (Queue[K] == (V == 3 ? EKind::Marksman : EKind::Gasser)) { std::swap(Queue[K], Queue[std::min<size_t>(3, Queue.size() - 1)]); break; } // the man this wave is about is with the first four
	std::reverse(Queue.begin(), Queue.end()); Planned = Fallen = WaveFor = 0.f; bLineman = false; SquadLeft = 0; for (EKind K : Queue) Planned += float(CopDefs[int(K)].Threat);
}
inline int Job::SpawnSpot(int Side, bool bNext) const {
	const std::vector<Spot>& S = W.Spawns(); int Best = 0; float Low = 1e9f;
	for (size_t K = 0; K < S.size(); ++K) {
		const float D = WayIn[Side & 1][K], Near = S[K].At.Dist(Me.At); if (D > 110.f) continue;
		const bool bSeen = Near < 60.f && (W.Sees(Me.At, 1.62f, S[K].At, 1.5f) || W.Sees(Me.At, 1.62f, S[K].At + Pt{0.8f, 0.8f}, 1.5f));
		const float V = D + (bSeen ? 300.f : 0.f) + (Near < 20.f ? 300.f : 0.f) + float((unsigned(Turn) * 7u + unsigned(K) * 13u) % 11u) * (bNext ? 0.f : 1.6f); if (V < Low) { Low = V; Best = int(K); }
	}
	return Best;
}
inline int Job::BestPost() { // the marksman goes where he can look at what they know: the place where they last had the thieves, the shop window, the car. Never where the thieves are now
	const std::vector<Spot>& P = W.Posts(); int Best = -1; float Top = -1.f; for (size_t I = 0; I < P.size(); ++I) { bool bFree_ = true; for (const Cop& C : Cops) bFree_ &= !(Fights(C) && C.Kind == EKind::Marksman && C.Spot == int(I)); if (!bFree_) continue; float V = Rng.In(0.f, 1.5f); const auto Sees = [&](Pt Q, float Worth) { V += W.Sees(P[I].At, P[I].Z + 1.05f, Q, 1.4f) ? Worth : 0.f; };
		for (const Pt Q : {Pt{-2.f, 3.f}, Pt{0.f, 3.f}, Pt{2.f, 3.f}, Pt{-0.6f, 1.2f}, Pt{-2.6f, 1.5f}}) Sees(Q, 0.6f); if (Siege.HeldAge < 40.f) for (const Pt O : {Pt{}, Pt{0.8f, 0.f}, Pt{-0.8f, 0.f}, Pt{0.f, -0.8f}}) Sees(Siege.HeldAt + O, 1.f); if (Car == ECarState::Here && Siege.bCarKnown) Sees(CarAt, 1.5f);
		for (int K = 1; K < 4; ++K) { const Trace* N = nullptr; for (const Cop& C : Cops) if (Fights(C) && C.Knows[K].bSure && C.Knows[K].Age < 30.f && (!N || C.Knows[K].Age < N->Age)) N = &C.Knows[K]; if (N) Sees(N->At, 1.f); } if (V > Top) { Top = V; Best = int(I); } }
	return Best;
}
inline void Job::Spawn(float Dt) {
	if (Queue.empty() || (SpawnIn -= Dt) > 0.f) return;
	const bool bPush = Phase == EWave::Push; const int Most = bPush ? std::max(T.MaxAlive, std::min(T.PushMost, T.MaxAlive + T.PushMore)) : T.MaxAlive; if (PoliceAlive() >= Most) { SpawnIn = 0.6f; return; }
	SpawnIn = (Phase == EWave::Warning || Phase == EWave::Assault ? (Wave == 1 ? T.FirstGap : std::max(1.5f, T.WaveGap - T.WaveFaster * float(std::min(Wave, 4) - 2))) : T.SpawnGap * (bPush ? T.PushGap : 1.f)) * Rng.In(0.7f, 1.3f);
	if (SquadLeft <= 0) { SquadLeft = 2; SquadSide = Siege.Side < 2 ? Siege.Side : 1 - SquadSide; } --SquadLeft; SpawnIn *= SquadLeft ? 0.5f : 1.5f; // four men together, then a breath. From which side: Front::Sides
	const bool bShown = Siege.Joined > 0 && Siege.bShow && (Phase == EWave::Pause || Phase == EWave::First); const int Side = bShown ? 0 : SquadSide; const Pt At = W.Spawns().empty() ? Pt{-28.f, -3.f} : W.Spawns()[size_t(SpawnSpot(Side, bShown))].At; int First = -1, Live = 0; for (const Cop& C : Cops) Live += Fights(C) && Special(C.Kind); const int Cap = T.Specials + (Wave > 3); bool bNew = false; // never two specialists in one breath: each is called out and shown
	for (int K = 0; K < 2 && !Queue.empty() && PoliceAlive() < Most; ++K) {
		if (Special(Queue.back()) && (bNew || (Live >= Cap && !(Wave == 3 && Queue.back() == EKind::Marksman)))) { size_t J = Queue.size(); while (J > 0 && Special(Queue[J - 1])) --J; if (J == 0) return; std::swap(Queue[J - 1], Queue.back()); } // too many specialists at once: the next plain man goes first. The third wave is about the marksman: he comes whoever else is there
		const EKind Kind = Queue.back(); Queue.pop_back(); Live += Special(Kind); bNew |= Special(Kind); const auto Tell = [&](Cop& C) { if (Special(Kind)) { Say(EJobCue::SpecialComes, C.Id, C.At, C.Z + 1.5f, float(int(Kind))); Line(0, Kind == EKind::Gasser ? ELine::SeeGasser : Kind == EKind::Lineman ? ELine::SeeLineman : Kind == EKind::Marksman ? ELine::SeeMarksman : ELine::SeeBulldog, 0.f); bBulldogSeen |= Kind == EKind::Bulldog; Siege.Arrives(*this, C); } else if (Siege.RoofLeft > 0 && !bShown && Kind == EKind::Patrolman) { --Siege.RoofLeft; C.Duty = EDuty::Roof; } else if (Siege.Joined > 0) { if (--Siege.Joined == 0) Siege.bShow = false; if (bShown || Phase == EWave::Pause || (Phase == EWave::First && Front::Cordons[int(Setup.Level)] > 1)) C.Duty = EDuty::Cordon; } };
		if (Kind == EKind::Marksman) { const std::vector<Spot>& P = W.Posts(); const int Slot = BestPost();
			if (Slot >= 0) { Cop& C = AddCop(EKind::Marksman, P[size_t(Slot)].At, 0); C.Z = P[size_t(Slot)].Z; C.Face = P[size_t(Slot)].Face; C.Spot = Slot; C.Task = ECop::Hold; C.FireIn = T.MarkIn; C.Pose = EPose::CrouchAim; Tell(C); } continue; }
		Cop& C = AddCop(Kind, W.Nearest(At + Pt{0.8f * float(K), 0.8f * float(K)}), Side); C.Task = ECop::Advance; const int Id = C.Id; Tell(C); if (First < 0) First = Id; else { C.Pair = First; for (Cop& O : Cops) if (O.Id == First) O.Pair = Id; }
	}
}
// Somebody is out of the fight: count it against the nerve of this wave.
inline void Job::Fell(const Cop& C, int By) {
	Fallen += float(CopDefs[int(C.Kind)].Threat); if (C.Kind == EKind::Gasser && C.Gas == 3 && Phase == EWave::Assault && Wave == T.GasWave && !Siege.bGasAgain) { Siege.bGasAgain = true; Queue.push_back(EKind::Gasser); SpawnIn = std::max(SpawnIn, 2.f); } // this wave is about gas: who falls before he has thrown is followed by one more
	if (By == 0 && CourageIn <= 0.f && !Me.bDown && C.At.Dist(Me.At) < T.CourageNear && Me.Armour < T.Armour) { CourageIn = T.CourageEvery; Me.Armour = std::min(T.Armour, Me.Armour + T.Courage); Say(EJobCue::Courage, 0, Me.At); }
}
inline void Job::EndWave(bool bBroken) {
	Phase = EWave::Pause; Result.Waves = Wave; Result.Broken += bBroken; PhaseLeft = T.Pause + T.HostagePause * float(std::min(T.HostagesCount, Hostages())); /* who breaks a wave is paid for it (Pay) and has the next one sooner, he does not wait longer */ PauseLong = PhaseLeft; Queue.clear(); TradesLeft = T.TradesEach; PhoneIn = T.PhoneAfter;
	Say(EJobCue::WaveEnd, Wave, jobmap::FrontOut, 1.2f, bBroken ? 1.f : 0.f); if (bBroken) Say(EJobCue::WaveBroken, Wave, jobmap::FrontOut, 1.2f, Danger() * (1.f - Fined()) / 4.f); Line(0, bBroken ? ELine::TheyBreak : ELine::TheyRest, 0.f);
	Siege.Withdraw(*this);
}
// One hostage walks out. A partner under arrest comes back for it, or the police wait longer.
inline void Job::Trade(int With) {
	if (TradesLeft <= 0 || bCivHurt) return; bool bGone = false;
	for (Civ& C : Civs) if (!bGone && C.Task == ECiv::Tied && (With < 0 || C.Id == With)) { C.Task = ECiv::Flee; C.bSaw = C.bSent = true; C.Seen = Me.At; C.Path.clear(); bGone = true; Say(EJobCue::Traded, C.Id, C.At); }
	for (Cop& C : Cops) if (!bGone && C.bTied && !C.bLeft && (With < 0 || C.Id == With)) { C.bTied = C.bOut = false; C.bUp = true; C.Health = 30.f; C.Task = ECop::Leave; C.Path.clear(); C.Stuck = 0.f; C.Life = 0.f; bGone = true; Say(EJobCue::Traded, C.Id, C.At); } // he gets up and walks out to them
	if (!bGone) return; --TradesLeft; bool bBack = Me.bTaken; for (const Mate& M : Crew) bBack |= M.Task == EMate::Arrested;
	if (Me.bTaken) bTradedMe = true; if (bBack && HomeIn < 0.f) HomeIn = 5.f; else if (Phase == EWave::First) FirstMore += T.TradePause; else if (const float More = std::min(T.TradePause, T.PauseMost - PauseLong); More > 0.f) { PauseLong += More; PhaseLeft += More; }
	for (Kit& K : Kits) if (K.Left < KitMost) { ++K.Left; break; } if (TradesLeft <= 0) bPhone = false; Line(1, ELine::TakeTheHostage, 0.f);
}
inline void Job::CallCar() { if (!Loud() || Car == ECarState::Coming || Car == ECarState::Here) return; Siege.bEarly = Phase == EWave::First || Phase == EWave::Warning; CarIn = T.CarAfter; if (SkillNow(1)) { CarIn -= SkillCar[SkillOf(1)]; Say(EJobCue::SkillWorks, 1, Crew[1].At, 1.6f, float(SkillOf(1))); } Car = ECarState::Coming; CarAt = bCarInAlley ? jobmap::CarAlley : jobmap::CarStreet; Say(EJobCue::CarComing, 0, CarAt, 1.f, CarIn); Say(EJobCue::CarCalled, 102, CarAt, 1.f, bCarInAlley ? 1.f : 0.f); Line(2, ELine::CallingCar, 0.f); }
inline void Job::StepWaves(float Dt) {
	const float L = Clock - LoudAt - (H.bLineCut ? T.LineCutDelay : 0.f); PhaseLeft -= Dt; WaveFor += Dt; CourageIn -= Dt; Spawn(Dt);
	if (BeatIn > 0.f && (BeatIn -= Dt) <= 0.f && !W.Spawns().empty()) { const Pt At = W.Spawns()[size_t(SpawnSpot(Siege.Side))].At; int Two = -1; for (int I = 0; I < (Setup.Level == EHardness::Easy ? 1 : 2); ++I) { Cop& C = AddCop(EKind::Patrolman, W.Nearest(At + Pt{0.8f * float(I), 0.8f * float(I)}), Siege.Side); C.Task = ECop::Advance; C.Pair = Two; Two = C.Id; } Say(EJobCue::CopWhistle, Two, At); }
	const auto Warn = [&] { Siege.bGasAgain = Siege.bMarkFired = false; Siege.MarkAgain = 0; Phase = EWave::Warning; PhaseLeft = T.Warning; ++Wave; bPhone = false; PhoneIn = -1.f; Compose(); SpawnIn = Front::Ahead; Say(EJobCue::WaveWarning, Wave, jobmap::FrontOut); Line(1, ELine::TheyCome, 0.f); }; // they set off during the warning and arrive with the assault
	const auto Wake = [&] { for (Cop& C : Cops) if (C.Task == ECop::Fallback) { C.Task = ECop::Advance; C.Path.clear(); C.Wait = 0.f; } };
	const auto Lineman = [&] { if (bLineman || WaveFor < T.LinemanAfter || Bit.State != EDrill::Running || Bit.Done > T.LinemanUntil) return; int Live = 0; for (const Cop& C : Cops) Live += Fights(C) && Special(C.Kind); if (Live >= T.Specials + (Wave > 3) || PoliceAlive() > T.MaxAlive) return; bLineman = true; Queue.push_back(EKind::Lineman); SpawnIn = 0.f; };
	switch (Phase) {
	case EWave::First: {
		PhaseLeft = T.FirstWave + (Setup.bLoudStart && Bit.bPlaced ? T.LoudHead : 0.f) + FirstMore - L;
		if (LateSpawns == 0 && L > T.Patrolmen - Front::Ahead && Siege.Turns == 0) Siege.Call(*this, Siege.Side);
		if (LateSpawns == 0 && L > T.Patrolmen) { ++LateSpawns; Queue.assign(size_t(Front::FirstMen[int(Setup.Level)]), EKind::Patrolman); SpawnIn = 0.f; Say(EJobCue::PoliceHere, 0, jobmap::FrontOut); }
		if (LateSpawns == 1 && L > T.SquadCars - Front::Ahead && !Siege.bCallOut) { Siege.bCallOut = true; Siege.Call(*this, 0); }
		if (LateSpawns == 1 && L > T.SquadCars - 5.f) { // two squad cars, each from its own side and in its own lane, from where no other car is
			const Pt At[] = {{-12.5f, -8.2f}, {15.5f, -11.8f}}; Pt From[2]; bool bRoom = true; for (int K = 0; K < 2; ++K) { float Far = 60.f; const auto Taken = [&] { From[K] = {At[K].X + (K ? Far : -Far), K ? -8.2f : -12.f}; for (const auto& C : W.Rolls(1)) if (C.At.Dist(From[K]) < 9.f) return true; return false; }; while (Taken() && Far > 30.f) Far -= 3.f; bRoom &= !Taken(); }
			if (bRoom || L > T.SquadCars) { ++LateSpawns; for (int K = 0; K < 2; ++K) { ParkedBox B; B.Id = NewId(); B.At = At[K]; B.From = From[K]; B.Yaw = YawOf(K ? Pt{-1.f, 0.f} : Pt{1.f, 0.f}); B.Coming = 5.f; Boxes.push_back(B); Say(EJobCue::SquadCar, B.Id, B.From); } } }
		if (!bFirstCall && L > T.PhoneFirst) { bFirstCall = true; TradesLeft = 1; PhoneIn = 0.f; }
		if (PhaseLeft <= 0.f) Warn(); break; }
	case EWave::Warning: if (PhaseLeft <= 0.f) { Phase = EWave::Assault; PhaseLeft = T.Assault; WaveFor = 0.f; Say(EJobCue::WaveStart, Wave, jobmap::FrontOut); Wake(); } break;
	case EWave::Assault: if (Wave == 3 && !Siege.bMarkFired && Siege.MarkAgain < 3 && WaveFor > 5.f + 7.f * float(Siege.MarkAgain) && std::find(Queue.begin(), Queue.end(), EKind::Marksman) == Queue.end()) { int At = 0; for (const Cop& C : Cops) At += Fights(C) && C.Kind == EKind::Marksman; if (At < 2) { ++Siege.MarkAgain; Queue.push_back(EKind::Marksman); SpawnIn = 0.f; } else ++Siege.MarkAgain; } /* this wave is about the marksman: while none has fired, another takes another roof, where he sees more */  Lineman(); if (WaveFor > T.NerveLeast && (Fallen >= Planned * T.NerveBreaks || (Queue.empty() && PoliceAlive() == 0))) EndWave(true); else if (PhaseLeft <= 0.f) EndWave(false); break;
	case EWave::Pause: if (PhaseLeft <= 0.f) Warn(); break;
	case EWave::Push: if (!bLull) Lineman(); if (!bBulldogSeen && WaveFor > 10.f && !bLull) { bBulldogSeen = true; Queue.push_back(EKind::Bulldog); SpawnIn = 0.f; } if (Queue.empty() && !bLull) { const float P = WaveFor; const bool bMan = bLineman; Compose(); WaveFor = P; bLineman = bMan; }
		if (PhaseLeft <= 0.f) { bLull = !bLull; PhaseLeft = bLull ? T.PushLull : T.Push; if (bLull) { Queue.clear(); Siege.Withdraw(*this); Say(EJobCue::PushLull, 0, jobmap::FrontOut); } else { Wake(); WaveFor = 0.f; bLineman = false; Say(EJobCue::PushStarts, 0, jobmap::FrontOut); } } break;
	default: break;
	}
	// who never sets the drill has nothing that keeps him in the shop, and they know it: for him it begins with the first bag in the car
	const int Got = BagsLoaded(), Made = Got > 0 || H.bSafeOpened ? int(Bags.size()) : Got; // it begins with the first bag in the car, or with the open safe, when enough bags are packed, or he would hardly see it
	if (Phase != EWave::Push && (Phase != EWave::Assault || Wave != 3 || WaveFor > 18.f) && (Car == ECarState::Here || (Car == ECarState::Coming && CarIn < T.PushCar)) && Made + (T.bPushNoPage && NearlyOpen() ? 3 - SafeTaken : 0) >= T.BagsNeeded && (bPage || H.bSafeOpened || NearlyOpen() || Me.bInCar || (Bit.State == EDrill::None && Got > 0) || (T.bPushNoPage && Got >= T.BagsNeeded))) { Phase = EWave::Push; bLull = false; PhaseLeft = T.Push; bPhone = false; PhoneIn = -1.f; Compose(); SpawnIn = 0.f; Wake(); Say(EJobCue::PushStarts, Wave, jobmap::FrontOut); Line(1, ELine::LastPush, 0.f); }
	if (bPhone && !CanTrade()) { bPhone = false; PhoneIn = 0.f; } if (PhoneIn >= 0.f && (PhoneIn = std::max(0.f, PhoneIn - Dt)) <= 0.f && CanTrade()) { PhoneIn = -1.f; bPhone = true; if (!H.bLineCut) { Say(EJobCue::PhoneRings, 0, ToPt(pawnshop::ShopPhone)); Line(2, ELine::PhoneRings, 0.f); } }
	if (Phase == EWave::Push && !bLastOffer && !bPhone && OneTaken() && !Me.bTaken) { const int Had = TradesLeft; TradesLeft = std::max(1, Had); if (CanTrade()) { bLastOffer = true; PhoneIn = T.PhoneAfter; } else TradesLeft = Had; } // there is no pause any more in the last push, and that is where they are taken: the captain rings once more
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
		if (Loud()) for (int K = 0; K < Front::CarCrew[int(Setup.Level)]; ++K) { Cop& C = AddCop(EKind::Patrolman, W.Nearest(B.At + N * 1.6f + F * (0.9f * float(K) - 0.9f)), 0); C.Task = ECop::Advance; C.Pair = K == 1 ? C.Id - 1 : K ? -1 : C.Id + 1; if (Phase == EWave::First && (&B != &Boxes[0] || Front::Cordons[int(Setup.Level)] > 2)) C.Duty = EDuty::Cordon; } }
	if (!Loud()) { // only the sergeant is out, walking up and down
		for (Cop& C : Cops) { C.PoseTime += Dt; if (C.Kind != EKind::Sergeant) continue; if (C.Wait > 0.f) { C.Wait -= Dt; C.Speed = 0.f; SetPose(C, EPose::Stand); TurnTo(C, Heading(std::sin(Clock * 0.5f) * 1.4f + 3.14f), Dt * 2.f); continue; }
			if (C.Path.empty() && !GetPath(C.At, W.Nearest(Pt{C.At.X < 0.f ? 8.f : -8.f, -2.3f}), C.Path)) continue; if (WalkOn(C, C.Path, 1.2f, Dt)) C.Wait = 5.f; SetPose(C, C.Speed > 0.2f ? EPose::Walk : EPose::Stand); }
		return;
	}
	MostHeld = std::max(MostHeld, Hostages()); WhistleIn -= Dt; int Dead = 0; for (size_t K = Cops.size(); K-- > 0;) if (!Cops[K].bUp && !Cops[K].bTied && !CanTie(Cops[K]) && (++Dead > 14 || Cops[K].Life > 60.f || Cops[K].bLeft)) Cops.erase(Cops.begin() + long(K));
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
		float& Sure = C.Notice[I]; if (!bSee) Sure = std::max(0.f, Sure - Passed * 0.6f); else if ((Sure += Passed / std::max(0.01f, Siege.Takes(*this, C, I, L))) < 1.f) { if (Sure > 0.3f && C.Knows[I].Age > 3.f) C.Knows[I] = Trace{ThiefAt(I) + Pt{Rng.In(-0.1f, 0.1f), Rng.In(-0.1f, 0.1f)} * L, 1.f, false}; continue; } else Sure = 1.f; // something moves over there: he looks closer
		if (bSee) {
			const bool bNew = C.Knows[I].Age > 3.f; C.Knows[I] = Trace{ThiefAt(I), 0.f, true};
			if (bNew) Say(EJobCue::CopSees, C.Id, C.At, 1.6f, float(I)); if (bNew && WhistleIn <= 0.f) { WhistleIn = 12.f; Say(EJobCue::CopWhistle, C.Id, C.At); for (Cop& O : Cops) if (&O != &C && Fights(O) && O.At.Dist(C.At) < 40.f && O.Knows[I].Age > 3.f) O.Knows[I] = Trace{C.At + To * 0.7f, 1.f, false}; }
			if (C.NextShout <= 0.f && Words.size() < 30) { C.NextShout = Rng.In(2.f, 3.5f); Words.push_back(Word{T.ShareDelay, C.Id, I, C.Knows[I]}); }
			const float S = L + (I == C.Target ? -3.f : 0.f) + (I == 0 ? -1.f : 0.f) + Rng.In(0.f, 2.f); if (S < Low) { Low = S; Best = I; }
		} else if (C.Knows[I].Age < T.Forget && C.Knows[I].Age > 1.f && L > 1.f && C.At.Dist(C.Knows[I].At) < 12.f && W.Sees(C.At, Eye, C.Knows[I].At, 1.2f) && (C.Knows[I].At - C.At).X * C.Face.X + (C.Knows[I].At - C.At).Y * C.Face.Y > 0.f) C.Lead = C.Knows[I], C.Knows[I].Age = 99.f; // he looked, nobody there
	}
	if (Best != C.Target) { if (C.Lost > 1.2f || C.Target < 0) C.SeenFor = 0.f; if (Best >= 0 && C.Lost > 1.2f) C.FireIn = std::max(C.FireIn, D.Reaction * T.CopReact * Rng.In(0.8f, 1.3f) * (C.Duty == EDuty::WatchCar || C.Duty == EDuty::Cordon ? 0.5f : 1.f)); if (Best < 0) { if (C.SeenFor > 0.8f || C.Kind == EKind::Marksman) Siege.Blind(*this, C); C.Tell = 0.f; C.Shots = 0; } else if (Best == 0) C.Tell = 0.f, C.Shots = 0; }
	C.Target = Best; if (Best >= 0) { C.SeenFor += Passed; C.Lost = 0.f; C.LostAt = ThiefAt(Best); C.Blind = 0; if (!C.bMet && Special(C.Kind)) { C.bMet = true; C.Told = std::max(C.Told, 1.f); } } else C.Lost += Passed;
	// bMet: the first time he meets them a specialist needs a moment
}
inline void Job::SendTo(Cop& C, Pt To) { C.Goal = To; C.NextPath = 0.f; C.Path.clear(); }
inline int Job::PickCover(const Cop& C, Pt Where, bool bAway) const {
	const std::vector<Spot>& S = W.Cover(); int Top[4] = {-1, -1, -1, -1}; float V[4] = {1e9f, 1e9f, 1e9f, 1e9f}; const bool bFull = !bAway && ThiefUp(0) && Where.Dist(Me.At) < 2.f && Siege.Nearer(*this, C, C.At.Dist(Me.At)) >= Front::FaceMen[int(Setup.Level)]; const CopDef& D = CopDefs[int(C.Kind)]; const float Want = std::clamp(D.Near + 2.f, 3.f, 11.f); const bool bIn = W.Inside(Where); Dice R(uint32_t(C.Id * 977 + Turn));
	for (size_t K = 0; K < S.size(); ++K) {
		const Pt P = S[K].At; const float A = P.Dist(Where), B = P.Dist(C.At); if (bAway ? (A < 13.f || A > 40.f || W.Inside(P)) : A > 16.f) continue;
		float E = bAway ? B + (A < 18.f ? 4.f : 0.f) : std::fabs(A - Want) + 0.3f * B + (W.Inside(P) != bIn ? 3.f : 0.f); E += R.In(0.f, 3.f); if (int(K) == C.Spot) E += 2.f; if (bFull && A < Front::FaceFar) E += 12.f;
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
	if (C.Task == ECop::Breach || Siege.Duty(*this, C)) return;
	// errands first
	if (C.Kind == EKind::Lineman && H.Map.Power[2] && C.Gas == 0) { const Pt Box = H.Map.Fuse(); C.Task = ECop::Errand; if (C.At.Dist(Box) > 0.7f && C.Goal.Dist(Box) > 0.3f && !(C.Goal.Dist(OutAt[C.Side]) < 0.5f && !bIn)) SendTo(C, bIn ? Box : OutAt[C.Side]); if (!bIn && C.At.Dist(OutAt[C.Side]) < 1.3f) { if (!Open_()) { C.Task = ECop::Breach; C.Wait = T.BreachTime; Say(EJobCue::Breach, C.Id, C.At, 1.f, 0.f); } else SendTo(C, Box); } return; }
	if (C.Kind == EKind::Gasser && C.Gas > 0 && GasIn <= 0.f && C.Knows[0].Age < T.GasKnows && C.Recover <= 0.f && Siege.MayAct(C) && !Siege.Calm(*this) && ThiefUp(0) && Siege.HeldFor > T.CampTime * (Wave > 3 ? 0.5f : 1.f)) { // he need not see him: roughly where is enough, over a counter or through a door
		const Pt At = C.Knows[0].At; const float L = C.At.Dist(At); if (L < T.GasFar && L > 2.5f && (W.Reach(C.At, 1.8f, At, 1.7f) > 0.98f || (L < T.GasFar * 0.7f && W.Walls(C.At, At) < 2))) { GasIn = T.GasEvery; C.Throw = T.ThrowTime; C.Path.clear(); SetPose(C, EPose::Throw); TurnTo(C, At - C.At, 9.f); C.Goal = At; Siege.Acts(*this, C); Say(EJobCue::CopTell, C.Id, C.At, 1.8f, T.ThrowTime); return; } }
	if (C.Via >= 0) { if (C.Target < 0 && !C.Path.empty() && C.At.Dist(C.ViaAt) > 0.8f) { C.Task = ECop::Flank; return; } C.Via = -1; }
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
	if (Who < 0 && !bIn && C.Lead.Age < 20.f && !W.Inside(C.Lead.At) && C.At.Dist(C.Lead.At) < 30.f) { if (C.Path.empty()) { C.Task = ECop::Search; SendTo(C, W.Nearest(C.Lead.At + Pt{Rng.In(-5.f, 5.f), Rng.In(-5.f, 5.f)})); C.Wait = Rng.In(0.8f, 1.6f); } return; } // he was out here a moment ago
	if (!bIn && bGoIn) { // through his own door, two at a time
		const Pt Door = OutAt[C.Side]; if (C.At.Dist(Door) > 1.6f) { if (C.Goal.Dist(Door) > 1.6f || C.Path.empty()) SendTo(C, W.Nearest(Door + Pt{Rng.In(-0.9f, 0.9f), C.Side ? Rng.In(0.f, 0.7f) : Rng.In(-0.7f, 0.f)})); return; }
		if (!Open_()) { bool bBusy = false; for (const Cop& O : Cops) bBusy |= O.Task == ECop::Breach && Fights(O) && O.Side == C.Side; if (!bBusy) { C.Task = ECop::Breach; C.Wait = T.BreachTime; Say(EJobCue::Breach, C.Id, C.At, 1.f, 0.f); } else C.Wait = 0.7f; return; }
		if (C.Pair > 0 && C.Stuck < 1.f) for (const Cop& O : Cops) if (O.Id == C.Pair && Fights(O) && !W.Inside(O.At) && O.At.Dist(C.At) > 3.f && O.At.Dist(C.At) < 25.f) { C.Stuck += 0.34f; C.Wait = 0.9f; return; }
		C.Stuck = 0.f;
	}
	if (Who < 0) { if (C.Path.empty()) { // nobody knows anything: search the shop, first where he was last
			C.Task = ECop::Search; const bool bLead = C.Lead.Age < 25.f && W.Inside(C.Lead.At); Pt To = C.At; float Low = 1e9f; for (const auto& Q : pawnshop::Cover) { const Pt P = ToPt(Q); const float V = Rng.In(0.f, 6.f) + (bLead ? P.Dist(C.Lead.At) : 0.f) + (P.Dist(C.At) < 1.5f ? 9.f : 0.f); if (V < Low) { Low = V; To = P; } }
			SendTo(C, To); C.Wait = Rng.In(0.6f, 1.4f); } return; }
	if (!C.Path.empty() && C.Goal.Dist(Where) < 9.f && C.NextPath > 0.f) return;
	if (bIn && Siege.Round(*this, C, Where)) return;
	if (C.Kind != EKind::Riot && C.Kind != EKind::Bulldog && C.At.Dist(Where) > 5.f && Rng.Unit() < 0.7f) if (const int S = PickCover(C, Where, false); S >= 0 && S != C.Spot) { C.Spot = S; SendTo(C, W.Cover()[size_t(S)].At); return; }
	C.Spot = -1; SendTo(C, W.Nearest(Where));
}
inline void Job::CopFire(Cop& C, float Dt) {
	const CopDef& D = CopDefs[int(C.Kind)]; C.FireIn = std::max(0.f, C.FireIn - Dt);
	if (C.Kind == EKind::Marksman && C.Target < 0 && C.Blind <= 0 && C.FireIn <= 0.f && C.Recover <= 0.f && C.Lost > T.MarkWaits && Phase == EWave::Assault && Breath <= 0.f && Siege.MayAct(C)) { // nobody shows himself: he puts one through the window, as near as he can to where they were last reported. It glints before, as always
		Pt Near = C.Lead.At; float Age = C.Lead.Age; for (const Trace& Q : C.Knows) if (Q.Age < Age) { Age = Q.Age; Near = Q.At; } float Low = 1e9f; for (const Pt Q : {Pt{-2.6f, 1.5f}, Pt{-0.6f, 1.2f}, Pt{-2.f, 3.f}, Pt{0.f, 3.f}, Pt{2.f, 3.f}, Pt{2.2f, 0.8f}}) if (const float V = Q.Dist(Near); V < Low && W.Sees(C.At, C.Z + 1.45f, Q, 1.3f)) { Low = V; C.LostAt = Q; }
		if (Low < 1e8f) { C.Lost = 0.f; C.Blind = 1; C.FireIn = D.Reaction * T.CopReact; Siege.Acts(*this, C); Say(EJobCue::Glint, C.Id, C.At, C.Z + 1.45f, C.FireIn); } return; }
	if (C.Target < 0 && C.Blind > 0 && C.Recover <= 0.f) { // he fires at the place where he saw him last
		if (C.Lost > 2.5f || Siege.Calm(*this) || (Breath > 0.f && C.LostAt.Dist(Me.At) < 3.f)) { C.Blind = 0; return; } const Pt To = C.LostAt - C.At; TurnTo(C, To, Dt * 5.f); if (C.FireIn > 0.f || Siege.Shooters(*this, C) >= T.LiveShooters) return; const float E = D.Error * T.CopError * 1.6f;
		FireRay(Ray{C.At, C.Z + 1.45f, Heading(YawOf(C.LostAt - C.At) + Rng.In(-E, E)), (Rng.In(0.9f, 1.4f) - C.Z - 1.45f) / std::max(0.8f, Len(To))}, C.Id, D.Damage * T.CopDamage, D.Damage * T.CopDamage, Guns[D.Gun], EGun(D.Gun)); SetPose(C, EPose::Fire); C.PoseTime = 0.f; --C.Blind; Siege.bMarkFired |= C.Kind == EKind::Marksman; C.FireIn = C.Blind ? 0.42f : D.BurstGap; return; }
	if (C.Target < 0 || C.Recover > 0.f) return; if (Siege.Truce(*this, C, C.Target) || (C.Target == 0 && Breath > 0.f && (C.Angry <= 0.f || C.Foe != 0))) { C.Tell = 0.f; C.Shots = 0; C.FireIn = std::max(C.FireIn, 0.4f); return; }
	const Pt At = ThiefAt(C.Target), To = At - C.At; const float L = Len(To); if (!ThiefUp(C.Target)) { C.Tell = 0.f; C.Shots = 0; return; }
	TurnTo(C, To, Dt * (C.Kind == EKind::Bulldog ? 2.6f : 5.f)); C.AimPitch = std::atan2(1.1f - C.Z - 1.45f, std::max(1.f, L));
	const Pt N = Norm(To); const bool bFacing = N.X * C.Face.X + N.Y * C.Face.Y > 0.96f, bMarks = C.Kind == EKind::Marksman; if (L > D.Far * (bMarks ? 1.4f : 1.25f)) return;
	if (C.Tell > 0.f) { if (!bFacing) return; if ((C.Tell -= Dt) > 0.f) return; C.Shots = D.Burst; C.FireIn = 0.f; }
	if (C.Shots > 0) {
		if (C.FireIn > 0.f) return;
		const float Eye = C.Z + 1.45f, Body_ = ThiefTall(C.Target) * 0.62f, Aim = W.Reach(C.At, Eye, At, Body_) > 0.99f ? Body_ : ThiefTall(C.Target) - 0.2f, Moves = C.Target == 0 ? Me.Speed : Crew[C.Target - 1].Speed, E = D.Error * T.CopError / Harder() * (1.f + 0.16f * Moves) * (C.SeenFor < 1.5f ? 1.35f : 1.f) * (C.SeenFor < 4.f && C.Target == 0 && Siege.BehindMe(*this, C) ? Front::BackError : 1.f) * (C.Pin > 0.5f ? 1.4f : 1.f) * (C.Target == 0 && Me.bCrouched ? 1.1f : 1.f);
		const float A = Rng.In(0.f, 6.2832f), R = E * std::sqrt(-2.f * std::log(std::max(1e-4f, Rng.Unit()))) * 0.8f; const int Pellets = C.Kind == EKind::Riot ? 6 : 1; const float Yaw = YawOf(N) + R * std::cos(A), Rise = (Aim - Eye) / std::max(0.8f, L);
		for (int K = 0; K < Pellets; ++K) { Ray Q{C.At, Eye, Heading(Yaw + (Pellets > 1 ? Rng.In(-0.055f, 0.055f) : 0.f)), Rise + R * std::sin(A) + (Pellets > 1 ? Rng.In(-0.05f, 0.05f) : 0.f)}; FireRay(Q, C.Id, D.Damage * T.CopDamage * Harder(), D.Damage * T.CopDamage * Harder(), Guns[D.Gun], EGun(D.Gun)); }
		SetPose(C, EPose::Fire); C.PoseTime = 0.f; --C.Shots; Siege.bMarkFired |= bMarks; C.FireIn = C.Shots > 0 ? (C.Kind == EKind::Bulldog ? 0.1f : 0.42f) : D.BurstGap * T.CopReact * Rng.In(0.75f, 1.35f); return;
	}
	if (C.FireIn > 0.f || C.Pin > 0.7f || !bFacing || (Special(C.Kind) && !Siege.MayAct(C))) return;
	if (!Siege.Slot(*this, C)) { C.FireIn = 0.25f; return; }
	C.Tell = std::max(T.TellLeast, D.Reaction * T.CopReact * (C.SeenFor > 2.f ? 0.75f : 1.f) * Rng.In(0.85f, 1.2f) * (C.Target == 0 && Siege.BehindMe(*this, C) ? Front::BackTell : 1.f)); if (bMarks || C.Kind == EKind::Bulldog) Siege.Acts(*this, C); Say(bMarks ? EJobCue::Glint : EJobCue::CopTell, C.Id, C.At, C.Z + 1.45f, C.Tell); if (!C.Spot) SetPose(C, EPose::Aim);
}
// Traded for a partner: he walks out of the shop and round the corner, and is gone. Nobody shoots at him.
inline void Job::LetGo(Cop& C, float Dt) {
	C.Life += Dt; const auto Gone = [&C] { C.bLeft = true; C.bUp = false; C.Life = 99.f; };
	if (C.Path.empty()) { float D = 1e9f; for (const Spot& S : W.Spawns()) if (const float L = S.At.Dist(C.At); L < D && L > 6.f) { D = L; C.Goal = S.At; } if (D > 1e8f) C.Goal = Pt{-40.f, -2.f}; if (!GetPath(C.At, C.Goal, C.Path) || C.Path.empty()) { if (C.Life > 4.f) Gone(); return; } }
	if (W.Inside(C.At) != W.Inside(C.Path.front())) for (int K = 0; K < 2; ++K) if (bool& bOpen_ = K ? W.bBackOpen : W.bShutterOpen; !bOpen_ && C.At.Dist(K ? jobmap::BackDoor : jobmap::FrontDoor) < 1.3f) { bOpen_ = true; Say(EJobCue::DoorOpen, C.Id, K ? jobmap::BackDoor : jobmap::FrontDoor); }
	const Pt Was_ = C.At; WalkOn(C, C.Path, 2.2f, Dt); if (C.At.Dist(Was_) < 0.4f * Dt) { if ((C.Stuck += Dt) > 1.5f) { C.Stuck = 0.f; C.Path.clear(); C.At = W.Nearest(C.At + Pt{Rng.In(-0.3f, 0.3f), Rng.In(-0.3f, 0.3f)}); } } else C.Stuck = std::max(0.f, C.Stuck - Dt);
	SetPose(C, C.Speed > 0.2f ? EPose::Walk : EPose::Stand); if (C.At.Dist(jobmap::ShopMiddle) > 34.f || C.At.Dist(C.Goal) < 1.5f || C.Life > 90.f) Gone();
}
inline void Job::StepCop(Cop& C, float Dt) {
	C.PoseTime += Dt; C.Last = C.At; C.Speed = 0.f; if (!C.bUp) { C.Life += Dt; if (C.Duty == EDuty::Roof && C.Z > 0.f && C.At.Dist(ToPt(pawnshop::Ways[1].Inside)) < 0.6f) C.Z = std::max(0.f, C.Z - 7.f * Dt); return; } if (C.Task == ECop::Surrender) { SetPose(C, C.bTied ? EPose::Tied : EPose::HandsUp); return; }
	if (C.Task == ECop::Leave) { LetGo(C, Dt); return; }
	C.Life += Dt; C.Recover = std::max(0.f, C.Recover - Dt); C.NextShout -= Dt; C.NextPath -= Dt; C.Pin = std::max(0.f, C.Pin - Dt * 0.7f); C.Wait -= C.Task == ECop::Breach ? 0.f : Dt; for (Trace& K : C.Knows) K.Age += Dt; C.Lead.Age += Dt; C.Told -= Dt; C.Angry -= Dt; C.DutyFor += Dt;
	if (C.Duty == EDuty::Roof && Siege.OnRoof(*this, C, Dt)) return;
	const CopDef& D = CopDefs[int(C.Kind)]; C.HitAgo += Dt; C.Steady -= Dt; if (C.HitAgo > 0.3f) C.HitSum = 0.f;
	if (C.Throw > 0.f) { TurnTo(C, C.Goal - C.At, Dt * 6.f); if ((C.Throw -= Dt) <= 0.f) { --C.Gas; Grenades.push_back(Thrown{NewId(), C.At, W.Nearest(C.Goal + Pt{Rng.In(-0.8f, 0.8f), Rng.In(-0.8f, 0.8f)}), 1.3f, 1.3f}); Say(EJobCue::GasThrown, C.Id, C.At, 1.6f, 1.3f, Grenades.back().To); C.Goal = C.At; C.Recover = 0.4f; } return; }
	if ((C.NextThink -= Dt) <= 0.f) { const float Next = Rng.In(0.18f, 0.3f); C.NextThink = Next; LookRound(C, Next); if (C.Recover <= 0.f) Think(C); }
	if (C.Duty == EDuty::CallBox && Siege.OnCall(*this, C, Dt)) return;
	if (C.Task == ECop::Breach) { const bool bOpen_ = C.Side ? W.bBackOpen : W.bShutterOpen; SetPose(C, EPose::Use); TurnTo(C, (C.Side ? jobmap::BackDoor : jobmap::FrontDoor) - C.At, Dt * 6.f); if (bOpen_ || (C.Wait -= Dt) <= 0.f) { if (!bOpen_) { (C.Side ? W.bBackOpen : W.bShutterOpen) = true; Say(EJobCue::Breach, C.Id, C.Side ? jobmap::BackDoor : jobmap::FrontDoor, 1.f, 1.f); } C.Task = ECop::Advance; C.Wait = 0.4f; } return; }
	if (C.Task == ECop::Errand && C.At.Dist(H.Map.Fuse()) < 0.8f && H.Map.Power[2]) { SetPose(C, EPose::Use); C.Path.clear(); C.Lost += Dt; C.Stuck += Dt; Siege.Acts(*this, C); if (C.Stuck > T.PowerCutTime) { C.Stuck = 0.f; C.Gas = 1; H.Map.Power[1] = H.Map.Power[2] = false; Say(EJobCue::PowerCut, C.Id, C.At); C.Task = ECop::Advance; Line(2, ELine::NoPower, 0.f); } return; }
	if (C.Task != ECop::Fallback && C.Task != ECop::Errand) CopFire(C, Dt); else if (C.Task == ECop::Fallback && C.Target >= 0 && C.Lost <= 0.f && C.Path.empty()) CopFire(C, Dt);
	const bool bShoots = C.Tell > 0.f || C.Shots > 0, bHeavy = C.Kind == EKind::Riot || C.Kind == EKind::Bulldog; const bool bLow = C.Spot >= 0 && C.Kind != EKind::Marksman && size_t(C.Spot) < W.Cover().size() && W.Cover()[size_t(C.Spot)].Kind == 1 && C.At.Dist(W.Cover()[size_t(C.Spot)].At) < 0.6f;
	if (const float Room_ = Siege.Space(*this, C); Room_ > 0.f && C.Recover <= 0.f) { // nobody comes nearer than he has to, and the third waits behind the first two
		const Pt To = Me.At - C.At; const float L = Len(To); if (L < Room_ + 0.2f && !C.Path.empty() && C.Close >= 0.f) { const Pt N = C.Path.front() - C.At; if (N.X * To.X + N.Y * To.Y > 0.f) { C.Path.clear(); C.Goal = C.At; C.Wait = std::max(C.Wait, 0.5f); } }
		const float Least = Room_ > Front::FaceFar - 0.1f ? Room_ - 0.5f : bHeavy ? 1.5f : Room_ * 0.75f; C.Close = L < Least ? C.Close + Dt : 0.f; bool bWay = C.Close <= 0.4f; if (C.Close > 0.4f) for (const float A : {0.f, 0.8f, -0.8f, 1.4f, -1.4f}) { // too near: he gives way, looking at him
			const float S = (bHeavy ? 0.9f : 1.6f) * Dt; const Pt N = Norm(To) * -1.f, Q = W.Slide(C.At, Pt{N.X * std::cos(A) - N.Y * std::sin(A), N.X * std::sin(A) + N.Y * std::cos(A)} * S); if (C.At.Dist(Q) < S * 0.5f || !W.Free(Q) || Q.Dist(Me.At) < L) continue; C.Speed = C.At.Dist(Q) / Dt; C.At = Q; bWay = true; break; }
		if (!bWay && C.Close > (Room_ > Front::FaceFar - 0.1f ? 0.9f : 1.6f) && C.Path.empty()) { C.Close = 0.f; Pt B; float Far = 1e9f; for (int K = 0; K < 8; ++K) { const Pt P = W.Nearest(Me.At + Heading(float(K) * 0.785f) * (Front::FaceFar + 0.8f)); if (const float E = P.Dist(C.At); E < Far && P.Dist(Me.At) > Front::FaceFar - 0.4f) { Far = E; B = P; } } if (Far < 9.f) { C.Spot = -1; SendTo(C, B); C.Close = -1.5f; C.Tell = 0.f; C.Shots = 0; C.Wait = 0.f; C.FireIn = std::max(C.FireIn, 1.2f); } } // the wall is behind him: he goes round to where there is room
	}
	if (C.Path.empty() && C.At.Dist(C.Goal) > 0.5f && C.NextPath <= 0.f && (C.Wait <= 0.f || C.Task == ECop::Fallback) && C.Kind != EKind::Marksman) { if (GetPath(C.At, C.Goal, C.Path)) { C.NextPath = 2.5f; if (C.Path.empty()) C.Goal = C.At; } }
	if (!C.Path.empty() && C.Recover <= 0.f && (!bShoots || bHeavy)) {
		// a shut street or alley door ends the walk: it has to be forced or opened first
		const bool bIn = W.Inside(C.At); for (int K = 0; K < 2; ++K) if (!(K ? W.bBackOpen : W.bShutterOpen) && C.At.Dist(K ? jobmap::BackDoor : jobmap::FrontDoor) < 1.3f && W.Inside(C.Path.front()) != bIn) { if (bIn) { (K ? W.bBackOpen : W.bShutterOpen) = true; Say(EJobCue::DoorOpen, C.Id, K ? jobmap::BackDoor : jobmap::FrontDoor); } else { C.Side = K; C.Path.clear(); C.Task = ECop::Breach; C.Wait = T.BreachTime; Say(EJobCue::Breach, C.Id, C.At, 1.f, 0.f); return; } }
		const Pt F = C.Face, Was_ = C.At; const float V = D.Speed * (bShoots ? 0.5f : 1.f) * (C.Task == ECop::Fallback || (C.Target < 0 && (C.Duty == EDuty::Cordon || C.At.Dist(jobmap::ShopMiddle) > 22.f)) ? 1.35f : C.Target < 0 && W.Inside(C.At) ? 0.8f : 1.f);
		WalkOn(C, C.Path, V, Dt); if (C.Target >= 0) { C.Face = F; } if (C.At.Dist(Was_) < V * Dt * 0.2f) { if ((C.Stuck += Dt) > 1.5f) { C.Stuck = 0.f; C.Path.clear(); C.At = W.Nearest(C.At + Pt{Rng.In(-0.3f, 0.3f), Rng.In(-0.3f, 0.3f)}); C.NextPath = 0.f; } } else C.Stuck = std::max(0.f, C.Stuck - Dt);
	}
	if (C.Target < 0 && C.Speed < 0.1f && C.Path.empty() && !bShoots && C.Blind <= 0 && C.Kind != EKind::Marksman) TurnTo(C, Pt{std::cos(C.Life * 0.7f + float(C.Id)), std::sin(C.Life * 0.7f + float(C.Id))} + (C.Lead.Age < 25.f ? Norm(C.Lead.At - C.At) * (C.Duty == EDuty::None ? 1.2f : 4.f) : Pt{}), Dt * (C.Duty == EDuty::None ? 1.6f : 4.f)); // he looks round, mostly to where he had him last
	if (C.Recover > 0.f && (C.Pose == EPose::Hurt || C.Pose == EPose::Throw)) return;
	SetPose(C, C.Pose == EPose::Fire && C.PoseTime < 0.12f ? EPose::Fire : bShoots ? EPose::Aim : C.Speed > 2.4f ? EPose::Run : C.Speed > 0.2f ? EPose::Walk : bLow && (C.FireIn > 0.35f || C.Pin > 0.7f || C.Target < 0) ? EPose::Crouch : C.Target >= 0 ? EPose::Aim : EPose::Stand);
	C.Flags = (C.Plate <= 0.f && C.Kind == EKind::Bulldog) || (C.Kind == EKind::Riot && !C.bHelmet) ? FlagBroken : 0; if (C.NextShout > 1.8f) C.Flags |= FlagSpeaking; if (!H.Map.Power[1] && W.Inside(C.At)) C.Flags |= FlagTorch;
}

inline void Job::HurtCop(Cop& C, float D, EPart Part, Pt From, int By) {
	if (!C.bUp || C.bLeft || C.Task == ECop::Leave) return; const Pt To = Norm(From - C.At); const int Who = By == 0 ? 0 : By >= 100 && By < 103 ? By - 99 : -1;
	if (Part == EPart::Head && C.bHelmet) { C.bHelmet = false; D *= 0.4f; Say(EJobCue::HelmetOff, C.Id, C.At, 1.7f); }
	if (C.Kind == EKind::Bulldog && C.Plate > 0.f && Part == EPart::Body && To.X * C.Face.X + To.Y * C.Face.Y > 0.1f) { C.Plate -= D; D *= 0.2f; Say(EJobCue::HitPlate, C.Id, C.At, 1.3f); if (C.Plate <= 0.f) Say(EJobCue::PlateGone, C.Id, C.At, 1.3f); }
	if (Part == EPart::Tank) { D = 999.f; Say(EJobCue::TankBurst, C.Id, C.At, 1.3f); if (Gas.size() < 12) Gas.push_back(Puff{NewId(), C.At, T.GasRadius * 0.8f, T.GasTime * 0.5f}); for (Cop& O : Cops) if (&O != &C && Fights(O) && O.At.Dist(C.At) < 2.5f && O.Kind != EKind::Gasser) O.Recover = std::max(O.Recover, 2.f); }
	const float Done = std::min(D, C.Health); if (Who == 0) DamageMine += Done; else if (Who > 0) DamageCrew += Done;
	C.Health -= D; if (Who >= 0) { C.Angry = Front::AngryFor; C.Foe = Who; if (C.Knows[Who].Age > 0.5f) { const float L = C.At.Dist(From) * 0.08f; C.Knows[Who] = Trace{From + Pt{Rng.In(-L, L), Rng.In(-L, L)}, 0.4f, false}; } } // he knows about where it came from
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
		if (ThiefUp(0) && P.At.Dist(Me.At) < P.Radius && W.Walls(P.At, Me.At) == 0) { Me.Tear = 1.f; if (bPulse) { Say(EJobCue::Coughing, 0, Me.At); Me.HurtAgo = 0.f; HitBy = -2; if ((Me.Health -= T.GasHurt * 0.5f * T.CopDamage * 2.f) <= 0.f) { Me.Health = 0.f; DropMe(); } } }
		if (bPulse) for (int I = 0; I < 3; ++I) if (Crew[I].Up() && P.At.Dist(Crew[I].At) < P.Radius && W.Walls(P.At, Crew[I].At) == 0) HurtMate(I, T.GasHurt * 0.6f, -1);
		++K; }
}

// ---- a fair fight, NRJobFront.h ----
inline void Front::Begin(Job& J) { Side = JobPlan::Tonight(J.Setup.Seed).Side; J.SquadSide = Side; Next = Early = -1; Turns = 0; NextCall = J.T.Patrolmen + 2.f; NextDuty = 0.f; }
inline void Front::Arrives(Job&, Cop& C) { New = C.Kind; NewWho = C.Id; NewIn = C.Told = Tell; }
inline void Front::Acts(Job& J, Cop& C) { if (!C.bActed) { C.bActed = true; J.Say(EJobCue::SpecialActs, C.Id, C.At, C.Z + 1.5f, float(int(C.Kind))); } }
inline bool Front::Calm(const Job& J) const { return J.Phase == EWave::Pause || J.Phase == EWave::Warning || (J.Phase == EWave::Push && J.bLull); }
inline bool Front::Truce(const Job& J, const Cop& C, int I) const {
	if (!Calm(J) || (C.Angry > 0.f && (C.Foe == I || C.Foe < 0))) return false; const Pt At = J.ThiefAt(I); const float L = At.Dist(C.At); return L > (J.W.Inside(At) ? TruceNear : TruceOut); // who walks up to them, or out to them, wants a fight
}
inline int Front::Shooters(const Job& J, const Cop& Not) const { int N = 0; for (const Cop& O : J.Cops) N += &O != &Not && Job::Fights(O) && ((O.Target == 0 && (O.Tell > 0.f || O.Shots > 0)) || (O.Target < 0 && O.Blind > 0 && O.LostAt.Dist(J.Me.At) < 3.f)); return N; }
inline bool Front::Slot(const Job& J, const Cop& C) const { return C.Target != 0 || Shooters(J, C) < J.T.LiveShooters; }
inline bool Front::BehindMe(const Job& J, const Cop& C) const { const Pt N = Norm(C.At - J.Me.At), F = Heading(J.Me.Yaw); return N.X * F.X + N.Y * F.Y < 0.25f; }
inline int Front::Nearer(const Job& J, const Cop& C, float L) const { int N = 0; for (const Cop& O : J.Cops) if (O.Id != C.Id && Job::Fights(O) && O.Z < 1.f) { const float K = O.At.Dist(J.Me.At); N += K < FaceFar && (K < L || (K == L && O.Id < C.Id)); } return N; }
inline float Front::Space(const Job& J, const Cop& C) const {
	if (C.Task == ECop::Errand || C.Task == ECop::Fallback || C.Task == ECop::Breach || C.Z > 1.f || !J.ThiefUp(0) || C.Knows[0].Age > 1.5f) return 0.f; const float L = C.At.Dist(J.Me.At); if (L > FaceFar + 1.f) return 0.f;
	return Nearer(J, C, L) >= FaceMen[int(J.Setup.Level)] ? FaceFar : C.Kind == EKind::Riot ? 2.f : C.Kind == EKind::Bulldog ? 2.4f : 2.7f;
}
inline float Front::Takes(const Job& J, const Cop& C, int I, float L) const { // near and in the light at once; far, dark, low and still up to two seconds
	const Pt P = J.ThiefAt(I); const float Light = J.W.Inside(P) ? J.H.Map.LightAt(P) : P.Y > 11.f ? 0.45f : 0.65f, V = I == 0 ? J.Me.Speed : J.Crew[I - 1].Speed;
	return std::clamp((L - 5.f) / 30.f, 0.f, 1.f) * (1.8f - 1.1f * std::clamp(Light, 0.f, 1.f)) * (I == 0 && J.Me.bCrouched && V < 0.5f ? 1.7f : V > 4.f ? 0.6f : 1.f) * (C.Knows[I].Age < 4.f ? C.Knows[I].bSure ? 0.3f : 0.6f : 1.f) * (C.Kind == EKind::Marksman ? 0.5f : 1.f);
}
inline void Front::StepOut(Job& J, bool bKnown) { // nobody to see for a while: two of them step out on the street where he can see them from the shop, and watch the front. In a pause they keep the peace as long as he does
	const Pt From[] = {JobPlan::LookFrom[0], J.GuardPost(), bKnown ? J.Me.At : JobPlan::LookFrom[0]}; const auto Worth = [&](Pt P) { int V = 0; for (const Pt Q : From) V += J.W.Inside(Q) && J.W.Sees(Q, 1.62f, P, 1.5f); return V; };
	J.Twist.Alone = 0.f; Bare = 0.f; int N = 0; for (; N < 2; ++N) { Cop* B = nullptr; for (Cop& C : J.Cops) if (Job::Fights(C) && (C.Duty == EDuty::None || (C.Duty == EDuty::Cordon && C.DutyFor >= 0.f)) && C.Target < 0 && C.Task != ECop::Breach && C.Task != ECop::Errand && C.Kind == EKind::Patrolman && C.Z < 1.f && C.At.Y < 2.f && !J.W.Inside(C.At) && C.At.Dist(jobmap::FrontOut) < 45.f && (!B || C.At.Dist(jobmap::FrontOut) < B->At.Dist(jobmap::FrontOut))) B = &C; if (!B) break;
		Pt To = J.W.Nearest({N ? 3.f : -1.f, -7.f}); int Top = -1; for (int K = 0; K < 30; ++K) { const Pt P{-5.f + 2.f * float((K + 7 * N) % 6), -5.5f - 1.3f * float(K / 6)}; if (!J.W.Free(P, 0.3f)) continue; bool bTaken = false; for (const Cop& O : J.Cops) bTaken |= &O != B && Job::Fights(O) && O.Goal.Dist(P) < 1.f; if (const int V = Worth(P); V > Top && !bTaken) { Top = V; To = P; } }
		B->Duty = EDuty::Cordon; B->DutyFor = -16.f; B->Side = 0; B->Spot = -1; B->Task = ECop::Hold; B->Wait = 0.f; J.SendTo(*B, To); }
	if (N < 2 && J.Phase != EWave::Warning) { J.Queue.insert(J.Queue.end(), size_t(2 - N), EKind::Patrolman); Joined += 2 - N; bShow = true; J.SpawnIn = 0.f; J.Twist.Alone = Bare = -4.f; }
}
inline void Front::Withdraw(Job& J) { for (Cop& C : J.Cops) if (Job::Fights(C) && C.Z * float(C.Duty == EDuty::Roof) <= 0.f) { C.Task = ECop::Fallback; C.Duty = EDuty::None; C.Work = 0.f; C.Via = -1; C.Path.clear(); C.Wait = 0.f; C.Shots = C.Blind = 0; C.Tell = C.Throw = 0.f; if (J.Rng.Unit() < 0.3f) J.Say(EJobCue::CopFallsBack, C.Id, C.At); } Next = -1; SideLeft = 0.f; }
inline void Front::Call(Job& J, int Which) { ++Turns; J.Say(EJobCue::SquadTurns, 0, Which == 1 ? jobmap::BackOut : jobmap::FrontOut, 1.5f, float(Which)); J.SquadLeft = 0; Word = int(Which == 2 ? ELine::TwoSides : Which ? ELine::FromAlley : ELine::FromFront); WordFor = 2.6f; if (J.Phase == EWave::First) Side = Which; }
inline void Front::Blind(Job& J, Cop& C) { if (C.Kind == EKind::Marksman) { if (C.Tell > 0.f && !Calm(J)) { C.Blind = 1; C.FireIn = C.Tell; } return; } /* his rifle has glinted: he fires where he had him, and the glass breaks */ if ((C.Kind == EKind::Patrolman || C.Kind == EKind::Sergeant || C.Kind == EKind::Riot) && !Calm(J) && J.Rng.Unit() < BlindOdds) { C.Blind = CopDefs[int(C.Kind)].Burst; C.FireIn = std::max(C.FireIn, 0.45f); } }

// One side for 20 s, then the other, each called out 3 s before. From wave 3 on every second turn is both at once, from wave 4 (hard: 3) with two men over the roof.
inline int Front::Turn(const Job& J, int Wave) const { return Wave >= TwoFrom && Side != 2 && Turns % 2 ? 2 : Side == 2 ? 1 - J.SquadSide : 1 - Side; }
inline void Front::Sides(Job& J, float D) {
	if (const float Soon = J.SkillNow(0) ? SkillEarly[J.SkillOf(0)] : 0.f; Soon > 0.f && Early < 0 && (J.Phase == EWave::First || J.Phase == EWave::Pause) && J.PhaseLeft <= Soon) { Early = Turn(J, J.Wave + 1); const EWave Was = J.Phase; J.Phase = EWave::Warning; Call(J, Early); J.Phase = Was; J.Say(EJobCue::SkillWorks, 0, J.Crew[0].At, 1.6f, float(J.SkillOf(0))); } // Dot hears them talk before they set off
	const bool bComing = J.Phase == EWave::Warning || J.Phase == EWave::Assault || (J.Phase == EWave::Push && !J.bLull); if (!bComing || (J.Queue.empty() && SideLeft <= 0.f)) { SideLeft = 0.f; Next = -1; return; }
	if (SideLeft <= 0.f && Next < 0) { if (J.Queue.size() < 2) return; SideLeft = Ahead; } // the first side of a wave
	if (Next < 0 && SideLeft <= Ahead && !J.Queue.empty()) { if (Early >= 0) Next = Early; else { Next = Turn(J, J.Wave); Call(J, Next); } Early = -1; }
	if ((SideLeft -= D) > 0.f) return; SideLeft = 0.f; if (Next < 0) return; Side = Next; Next = -1; SideLeft = SideFor; J.SquadLeft = 0;
	if (Side == 2 && !bRoofDone && J.Wave >= RoofFrom[int(J.Setup.Level)] && HeldAge < 20.f && J.W.Inside(HeldAt)) { bRoofDone = true; RoofLeft = 2; }
}
// Before the first wave: who runs to the call box for more men, and who has seen the car and waits there.
inline void Front::Send(Job& J) {
	const int L = int(J.Setup.Level); const float T = float(J.SecondsLoud()); if (J.Phase != EWave::First && J.Phase != EWave::Warning && (!bEarly || Calm(J))) return; // a car that was called before the first wave is watched in the waves as well
	if (!bCarKnown && (J.Car == ECarState::Here || (J.Car == ECarState::Coming && J.CarIn < Job::CarRoll))) for (const Cop& C : J.Cops) if (Job::Fights(C)) { const float D = C.At.Dist(J.CarAt); if (D < 14.f || (D < 45.f && J.W.Sees(C.At, 1.6f, J.CarAt, 1.4f))) { bCarKnown = true; J.Say(EJobCue::CopWhistle, C.Id, C.At); break; } } // seen, or heard behind the corner
	const auto Pick = [&](Pt At, float Most) { Cop* B = nullptr; for (Cop& C : J.Cops) if (Job::Fights(C) && (C.Duty == EDuty::None || C.Duty == EDuty::Cordon) && C.Task != ECop::Breach && (C.Target < 0 || (bCarKnown && J.W.Inside(J.ThiefAt(C.Target)))) && C.Z < 1.f && C.At.Dist(At) < Most && !J.W.Inside(C.At) && (C.Kind == EKind::Patrolman || C.Kind == EKind::Sergeant) && (!B || C.At.Dist(At) < B->At.Dist(At))) B = &C; if (B) { B->DutyFor = 0.f; B->Path.clear(); B->Goal = B->At; B->Wait = 0.f; } return B; };
	if (J.Phase == EWave::First && Called < Calls[L] && T > NextCall && J.PhaseLeft > 12.f) { bool bOne = false; for (const Cop& C : J.Cops) bOne |= Job::Fights(C) && C.Duty == EDuty::CallBox; const World::Place* Box = nullptr; for (const char* N : {"callbox_1", "callbox_2"}) if (const World::Place* P = J.W.Find(N)) if (!Box) Box = P; if (!bOne && Box) if (Cop* C = Pick(Box->At, 70.f)) { C->Duty = EDuty::CallBox; C->ViaAt = J.W.Nearest(Box->At); } }
	if (bCarKnown && J.Car == ECarState::Here) { int N = 0; for (const Cop& C : J.Cops) N += Job::Fights(C) && C.Duty == EDuty::WatchCar; if (N < CarMen[L]) if (Cop* C = Pick(J.CarAt, 60.f)) C->Duty = EDuty::WatchCar; }
}
inline void Front::HoldCar(Job& J, float D) { // nobody drives into a line of guns: whoever wants to leave at once has to clear the way first
	const bool bWas = bCarHeld; bCarHeld = false; if (J.Car == ECarState::Coming && J.CarIn >= Job::CarRoll && J.CarIn < Job::CarRoll + 0.5f && CarHeld < HoldMost[int(J.Setup.Level)] && (bWas || bEarly)) {
		int N = 0; for (const Cop& C : J.Cops) N += Job::Fights(C) && C.Z < 1.f && !J.W.Inside(C.At) && C.At.Dist(J.CarAt) < HoldNear; if (N >= (bWas ? 1 : HoldMen)) { bCarHeld = true; CarHeld += D; J.CarIn += D; } }
	if (bCarHeld != bWas && (bCarHeld || J.Car == ECarState::Coming)) J.Say(bCarHeld ? EJobCue::WayBlocked : EJobCue::WayClear, 102, J.CarAt, 1.f, 3.f); if (bCarHeld && !bWas) { Word = int(J.CarAt.Y > 0.f ? ELine::FromAlley : ELine::FromFront); WordFor = 2.6f; }
}
inline bool Front::Duty(Job& J, Cop& C) {
	if (C.Duty == EDuty::CallBox) { if (C.Angry > 0.f || (C.Target >= 0 && C.At.Dist(J.ThiefAt(C.Target)) < 9.f) || C.DutyFor > 30.f || J.Phase != EWave::First) { C.Duty = EDuty::None; NextCall = float(J.SecondsLoud()) + CallAgain; return false; } C.Task = ECop::Errand; if (C.At.Dist(C.ViaAt) > 0.9f && C.Goal.Dist(C.ViaAt) > 0.3f) J.SendTo(C, C.ViaAt); return true; }
	if (C.Duty == EDuty::WatchCar) { if (J.Car != ECarState::Here) { C.Duty = EDuty::None; return false; } if (C.Target >= 0) { C.Path.clear(); C.Task = ECop::Hold; return true; } const float L = C.At.Dist(J.CarAt); if (C.Path.empty() && (L > 14.f || L < 4.f || C.Spot < 0)) { C.Spot = J.PickCover(C, J.CarAt, false); J.SendTo(C, C.Spot >= 0 && !J.W.Inside(J.W.Cover()[size_t(C.Spot)].At) ? J.W.Cover()[size_t(C.Spot)].At : J.W.Nearest(J.CarAt + Norm(C.At - J.CarAt) * 7.f)); if (C.Spot < 0) C.Spot = 0; } C.Task = ECop::Hold; C.Lead = Trace{J.CarAt, 0.f, false}; return true; }
	if (C.Duty == EDuty::Cordon) { if ((J.Phase != EWave::First && J.Phase != EWave::Pause && (J.Phase != EWave::Warning || C.DutyFor >= 0.f)) || J.W.Inside(C.At)) { C.Duty = EDuty::None; return false; } const Pt Door = C.Side ? jobmap::BackOut : jobmap::FrontOut; if (C.Target >= 0 && !J.W.Inside(J.ThiefAt(C.Target))) return false; // he is out here: now it is a fight
		const auto Kept = [&] { return C.Spot >= 0 && size_t(C.Spot) < J.W.Cover().size() && C.Goal.Dist(J.W.Cover()[size_t(C.Spot)].At) < 0.6f; };
		if (C.DutyFor < 0.f) { if (C.Path.empty() && C.Target < 0) J.TurnTo(C, Door - C.At, 1.f); } else if (C.Path.empty() && (!Kept() || C.DutyFor > 9.f)) { C.DutyFor = J.Rng.In(0.f, 4.f); C.Spot = J.PickCover(C, Door, false); if (C.Spot >= 0 && J.W.Inside(J.W.Cover()[size_t(C.Spot)].At)) C.Spot = -1; J.SendTo(C, C.Spot >= 0 ? J.W.Cover()[size_t(C.Spot)].At : J.W.Nearest(Door + Pt{C.Id % 2 ? 6.f : -6.f, C.Side ? 2.f : -2.f})); } C.Wait = 0.f; C.Task = ECop::Hold; C.Lead = Trace{Door, 0.f, false}; return true; }
	if (C.Duty == EDuty::Roof) { if (C.Target >= 0 && C.At.Dist(jobmap::SkyOut) > 6.f && C.At.Dist(J.ThiefAt(C.Target)) < 14.f) { C.Duty = EDuty::None; return false; } C.Task = ECop::Errand; if (C.At.Dist(jobmap::SkyOut) > 0.7f && C.Goal.Dist(jobmap::SkyOut) > 0.3f) J.SendTo(C, jobmap::SkyOut); return true; }
	return false;
}
// At the call box he talks for four seconds; then more of them come. Whoever shoots at him before that has stopped it for now.
inline bool Front::OnCall(Job& J, Cop& C, float D) {
	if (C.At.Dist(C.ViaAt) > 0.9f) { C.Work = 0.f; return false; } if (C.Work <= 0.f) J.Say(EJobCue::PoliceCalled, C.Id, C.At, 1.5f, 0.f);
	C.Work += D; C.Path.clear(); C.Goal = C.At; Job::SetPose(C, EPose::Phone); C.Flags = FlagSpeaking; if (C.Work < CallTime) return true;
	C.Work = 0.f; C.Duty = EDuty::None; ++Called; NextCall = float(J.SecondsLoud()) + CallAgain; J.Say(EJobCue::PoliceCalled, C.Id, C.At, 1.5f, 1.f); for (int K = 0; K < CallMen[int(J.Setup.Level)]; ++K) { J.Queue.push_back(EKind::Patrolman); ++Joined; }
	int At[2] = {0, 0}; for (const Cop& O : J.Cops) if (Job::Fights(O) && !J.W.Inside(O.At)) ++At[O.At.Y > 5.5f]; J.SquadLeft = 0; J.SpawnIn = Ahead; Call(J, At[1] < At[0] ? 1 : 0); return true; // they go where fewer of them are
}
// Up the wall of the walkway, over the roof, two seconds of hammering on the glass, and down on a rope: the way the player can take himself.
inline bool Front::OnRoof(Job& J, Cop& C, float D) {
	constexpr float Up = 1.8f, Over = 1.6f, Glass = 2.2f, Down = 0.7f, Top = 4.2f; const Pt In = ToPt(pawnshop::Ways[1].Inside), Rim = In + Pt{0.f, 0.9f}, Wall{4.2f, jobmap::SkyOut.Y};
	if (C.Work <= 0.f) { if (C.Task != ECop::Errand || C.At.Dist(jobmap::SkyOut) > 0.75f || C.Recover > 0.f) return false; C.Path.clear(); C.Tell = 0.f; C.Shots = C.Blind = 0; }
	const float Was = C.Work; C.Work += D; C.Speed = 0.f; C.Target = -1; bool& bOpen = J.H.WayOpened[size_t(EWay::Skylight)]; if (bOpen && C.Z >= Top) C.Work = std::min(C.Work, Up + Over + 0.3f + D); float K = C.Work; // his partner broke it: from now on he falls, too, and does not simply stand below
	if (K < Up) { C.At = jobmap::SkyOut; C.Z = Top * K / Up; Job::TurnTo(C, Pt{-1.f, 0.f}, D * 9.f); Job::SetPose(C, EPose::Use); return true; } K -= Up;
	if (K < Over) { const Pt To = Rim - Wall; C.At = Wall + To * (K / Over); C.Z = Top; C.Speed = Len(To) / Over; Job::TurnTo(C, To, D * 9.f); Job::SetPose(C, EPose::Run); return true; } K -= Over;
	if (!bOpen || K < 0.3f) { if (Was < Up + Over && !bOpen) J.Say(EJobCue::Breach, C.Id, In, 3.4f, 0.f); C.At = Rim; C.Z = Top; Job::TurnTo(C, In - Rim, D * 9.f); Job::SetPose(C, EPose::Use); if (K >= Glass) { bOpen = true; C.Work = Up + Over + 0.3f; J.Say(EJobCue::GlassSmash, C.Id, In, 3.4f); J.Say(EJobCue::Breach, C.Id, In, 3.f, 1.f); } return true; } K -= 0.3f;
	if (K < Down) { for (const Cop& O : J.Cops) if (O.Id != C.Id && O.bUp && O.Z < 3.f && O.At.Dist(In) < 0.6f) { C.Work = Was; return true; } C.At = J.W.Nearest(In); C.Z = Top * (1.f - K / Down); Job::SetPose(C, EPose::Crouch); return true; } // one after the other
	C.At = J.W.Nearest(In); C.Z = C.Work = 0.f; C.Duty = EDuty::None; C.Task = Calm(J) ? ECop::Fallback : ECop::Advance; C.Goal = C.At; C.Path.clear(); C.Wait = 0.f; C.Recover = 0.4f; return true;
}
// Between the front of the shop and the back there are two doors. When one of them has somebody already, the next man takes the other.
inline bool Front::Round(Job& J, Cop& C, Pt Where) {
	constexpr float Y = 6.74f; if (!J.W.Inside(Where) || (C.At.Y < Y) == (Where.Y < Y) || C.Target >= 0) return false; int N[2] = {0, 0}; float L[2]; for (int K = 0; K < 2; ++K) { const Pt P = J.H.Map.Doors[size_t(K)].At; L[K] = C.At.Dist(P) + P.Dist(Where); for (const Cop& O : J.Cops) N[K] += O.Id != C.Id && Job::Fights(O) && (O.Via == K || O.At.Dist(P) < 2.f); }
	const int Short = L[0] <= L[1] ? 0 : 1, K = N[Short] > N[1 - Short] ? 1 - Short : Short; C.Via = K; C.ViaAt = J.W.Nearest(J.H.Map.Doors[size_t(K)].At + Pt{0.f, Where.Y > Y ? 0.8f : -0.8f}); J.SendTo(C, C.ViaAt); C.Task = K == Short ? ECop::Advance : ECop::Flank; C.Spot = -1; return true;
}
inline void Front::Step(Job& J, float D) {
	NewIn = std::max(0.f, NewIn - D); if (!J.Loud()) return; if (J.Phase == EWave::Warning && J.PhaseLeft > J.T.Warning - 2.f * D) bRoofDone = false, RoofLeft = 0;
	HeldAge += D; for (const Cop& C : J.Cops) if (Job::Fights(C) && C.Knows[0].bSure && C.Knows[0].Age < std::min(HeldAge, 1.f)) { HeldAge = C.Knows[0].Age; if (HeldAt.Dist(C.Knows[0].At) > J.T.CampRadius) { HeldAt = C.Knows[0].At; HeldFor = 0.f; } } if (HeldAge < J.T.CampLost) HeldFor += D; else HeldFor = 0.f; // out of their sight he is still where they had him, as far as they know
	bool Knows = false, bSeen = false; for (const Cop& C : J.Cops) { Knows |= C.Knows[0].Age < 90.f; bSeen |= Job::Fights(C) && C.At.Dist(JobPlan::LookFrom[0]) < 45.f && J.W.Sees(JobPlan::LookFrom[0], 1.62f, C.At, C.Z + 1.5f); } Bare = bSeen ? std::min(Bare + D, 0.f) : Bare + D;
	if ((J.Phase == EWave::Pause || J.Phase == EWave::Warning || (J.Phase == EWave::First && J.Queue.empty())) && J.PhaseLeft > 2.f && (Bare > 2.5f || (Knows && J.Twist.Alone > 2.5f))) StepOut(J, Knows); /* what he sees counts only when they know of him */
	HoldCar(J, D); Sides(J, D); if ((NextDuty -= D) <= 0.f) { NextDuty = 0.4f; Send(J); }
	if (Word >= 0) { WordFor -= D; if (J.SayIn <= 0.f || WordFor <= 0.f) { J.Line(0, ELine(Word), 0.f); Word = -1; } }
}
inline FrontShow Front::Show(const Job& J) const {
	FrontShow S; S.Nerve = J.Nerve(); S.Side = float(Side); S.SideLeft = SideLeft; S.More = float(J.Queue.size()); if (!NewWho) return S;
	for (const Cop& C : J.Cops) if (C.Id == NewWho && Job::Fights(C)) { S.New = float(int(New)); S.NewWho = float(NewWho); S.NewX = C.At.X; S.NewY = C.At.Y; S.NewIn = NewIn; } return S;
}

} // namespace nr
