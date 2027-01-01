// Night Deposit core: passers-by and hostages, the watchman's clock, drill, bags, car, pay, and what the view asks for. Part of NRJob.h.
#pragma once

namespace nr {

inline void Job::StepPeople(float Dt) {
	StreetHeat = 0.f; const bool bQuiet = Quietly(), bPosters = !Setup.bVisit && Setup.Counters.count(ECounter::WantedPosters) > 0;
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
			if (Was_ <= 0.f && C.Alarm > 0.f && See > 0.f) { if (!Setup.bLoudStart) Say(EJobCue::StreetSees, C.Id, C.At, 1.6f); /* who comes to storm the shop knows */ if (C.Task == ECiv::Browse) { C.Task = ECiv::Frozen; C.Left = 99.f; } }
			if (C.Alarm >= 1.f) { Say(C.bInside ? EJobCue::CivScream : EJobCue::CivPhones, C.Id, C.At); Say(EJobCue::StreetAlarm, C.Id, C.At); C.bSaw = true; GoLoud(C.bInside ? 0 : 4); return; }
		}
		StreetHeat = std::max(StreetHeat, C.Alarm);
		if (C.Task == ECiv::Browse) { SetPose(C, EPose::Stand); if (C.Left <= 0.f) { C.Left = Rng.In(4.f, 9.f); C.Goal = C.bClerk ? jobmap::ClerkAt + Pt{0.f, Rng.In(-1.4f, 1.f)} : Pt{Rng.In(-0.8f, 3.f), Rng.In(0.9f, 4.f)}; C.Path.clear(); GetPath(C.At, C.Goal, C.Path); } if (WalkOn(C, C.Path, C.bClerk && Twist.StaffLeft > 0.f ? 2.2f : 1.1f, Dt)) C.Path.clear(); if (C.Speed > 0.2f) SetPose(C, EPose::Walk); continue; }
		if (C.Task == ECiv::Frozen) { SetPose(C, EPose::HandsUp); TurnTo(C, Me.At - C.At, Dt * 3.f); if (bQuiet && C.Alarm <= 0.f && C.Left < 90.f) { C.Task = ECiv::Browse; if (bClosing || (!bOpen && !Setup.bLoudStart)) C.Task = ECiv::Stroll; } if (!bQuiet && C.Left <= 0.f) { C.Task = ECiv::Flee; C.bSaw = true; C.Seen = Me.At; C.Path.clear(); Say(EJobCue::CivRuns, C.Id, C.At); } continue; }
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

inline void Job::OpenSafe() { H.bSafeOpened = true; Result.bUnseen = Quietly() && !bSeenHim; Bit.State = EDrill::Done; Bit.Done = 1.f; bDialling = false; Line(2, ELine::SafeIsOpen, 0.f); CallCar(); }
inline void Job::StepDrill(float Dt) {
	if (Bit.State == EDrill::None || Bit.State == EDrill::Done) return; const Pt At = ToPt(pawnshop::SafeStand); Stood = Bit.State == EDrill::Running ? 0.f : Stood + Dt; Result.DrillStood = std::max(Result.DrillStood, Stood); const bool bPower = H.Map.Power[2]; Bit.Fixed -= Dt;
	if (Bit.State == EDrill::NoPower) { if (bPower) { Bit.State = EDrill::Running; Say(EJobCue::DrillRuns, 0, At); } return; }
	if (!bPower && Bit.State == EDrill::Running) { Bit.State = EDrill::NoPower; Bit.Fixed = 0.f; Say(EJobCue::DrillStops, 0, At); Line(2, ELine::NoPower, 0.f); return; }
	JamFor = Bit.State == EDrill::Jammed ? JamFor + Dt : 0.f; if (JamFor > 1.5f && SkillNow(2) && (bCrewIn || Loud())) { ++Mended; JamFor = 0.f; Bit.State = EDrill::Running; Say(EJobCue::DrillFixed, Crew[2].Id, At); Say(EJobCue::SkillWorks, 2, At, 1.2f, float(SkillOf(2))); Line(2, ELine::DrillFixed, 0.f); } // Augie has put a clamp on it: a pull at the cable, from wherever he is
	if (Bit.State != EDrill::Running) return;
	const float Was_ = Bit.Done; Bit.Done = std::min(1.f, Bit.Done + Dt / Bit.Seconds); if ((DrillNoise -= Dt) <= 0.f) { DrillNoise = 0.5f; H.AddNoise(At, 12.f); }
	if (Bit.NextJam < 4 && Bit.Done >= Bit.JamAt[Bit.NextJam]) { ++Bit.NextJam; Bit.State = EDrill::Jammed; Say(EJobCue::DrillJams, 0, At); Line(2, ELine::DrillJammed, 0.f); return; }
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
	Twist.HandOver(*this);
}
inline void Job::StepCar(float Dt) {
	if (Pull.Out >= 0.f) { // it pulls out, brakes for people, and is gone when nobody can see it any more
		const Pt P = CarLane(Pull.At, -Pull.Out), F = Heading(LaneYaw(Pull.At, -Pull.Out)); const float Want = 14.f * Brake(P, F, Pull.V); Pull.V += std::clamp(Want - Pull.V, -14.f * Dt, 3.6f * Dt); Pull.Out += Pull.V * Dt; Sweep(P, F);
		if (Pull.Out > 88.f || (Pull.Out > 26.f && !W.Sees(Me.At, Me.Z + 1.6f, P, 1.4f)) || (Car == ECarState::Coming && CarIn < CarRoll + 1.f)) Pull.Out = -1.f;
	}
	if (Car == ECarState::Coming) { const float Was_ = CarIn; if (CarIn >= CarRoll) { if (CarIn - Dt < CarRoll) { if (Twist.Waits(*this)) return; Twist.TurnsIn(*this); } CarIn -= Dt; CarHeld = 0.f; if (Was_ > 12.f && CarIn <= 12.f) Line(2, ELine::CarSoon, 0.f); CarAt = Twist.CarStand(*this); }
		else { const Pt P = CarLane(CarAt, CarLeft()), F = Heading(LaneYaw(CarAt, CarLeft())); bool bMe = false; const float Go = Brake(P, F, 2.f * CarFar * CarIn / (CarRoll * CarRoll), &bMe); CarIn -= Dt * Go; Sweep(P, F); if (Go < 0.05f && (CarHeld += Dt * (bMe ? 1.f : 0.3f)) > 3.f) { CarAt = P; CarIn = 0.f; } } // somebody will not let it through: it stops there
		if (CarIn <= 0.f) { CarYaw = 1.5708f; CarIn = 0.f; Car = ECarState::Here; CarSlot = W.Park(CarAt, Pt{-1.f, 0.f}, 0, 0);
			for (Mate& M : Crew) if (!W.Free(M.At)) M.At = W.Nearest(M.At); for (Cop& C : Cops) if (C.Z < 1.f && !W.Free(C.At)) C.At = W.Nearest(C.At); if (!W.Free(Me.At)) Me.At = W.Nearest(Me.At); for (LootBag& B : Bags) if (B.By == -2 && !B.bLoaded && !W.Free(B.At)) B.At = W.Nearest(B.At);
			Say(EJobCue::CarHere, 0, CarAt, 1.f, bCarInAlley ? 1.f : 0.f); Line(2, ELine::CarHere, 0.f); } return; }
	if (!Me.bInCar || Car != ECarState::Here) return;
	CarIn -= Dt; bool bAll = true; for (const Mate& M : Crew) if (M.Up() && M.Task != EMate::InCar) bAll = false; if (!bAll && CarIn > 0.f) return;
	for (const Cop& C : Cops) if (Fights(C) && C.At.Dist(CarAt) < 45.f && W.Sees(C.At, C.Z + 1.6f, CarAt, 1.4f)) Facts.insert(EFact::SawCar);
	for (Mate& M : Crew) if (M.Task != EMate::InCar) { ++Result.Left; Result.bAllHome = false; M.Task = EMate::Arrested; }
	Stage = EJobStage::Getaway; Car = ECarState::Driving; W.Leave(CarSlot); CarSlot = -1; HandOver(); Say(EJobCue::CarLeaves, 0, CarAt, 1.2f, LateCars());
}
inline int Job::BagsLeft() const { int N = 8; for (const LootBag& B : Bags) N -= B.bLoaded; return N; }
inline void Job::Lose(ELoss Why, float Kept) { if (Over()) return; Stage = EJobStage::Lost; Pay(std::clamp(Kept, 0.f, 1.f)); Result.Stage = Stage; Result.Why = Why; Say(EJobCue::JobLost, 0, Me.At, 1.2f, float(int(Why))); }
inline bool Job::Someone(Pt From) const { for (const Cop& C : Cops) if (Fights(C) && (C.Target == 0 || (C.At.Dist(From) < 45.f && W.Sees(From, EyeOfMe(), C.At, C.Z + 1.5f)))) return true; return false; }
inline bool Job::CanTrade() const { if (bCivHurt || TradesLeft <= 0) return false; if (Hostages() > 0) return true; if (Me.Ropes <= 0) return false; for (const Civ& C : Civs) if (C.Health > 0.f && (C.Task == ECiv::Floor || C.Task == ECiv::Frozen) && W.Inside(C.At)) return true; for (const Cop& C : Cops) if (CanTie(C)) return true; return false; }
inline ELoss Job::Reason() const { return !Me.bTaken || !Helpers() ? FellTo : bTradedMe ? ELoss::SecondArrest : NoTrade(ELoss::NoHostage); }
inline ELoss Job::NoTrade(ELoss Never) const { return bCivHurt ? ELoss::CivilianHurt : TradeNow() ? ELoss::Unanswered : Hostages() > 0 ? ELoss::HeldOut : MostHeld > 0 ? ELoss::AllTraded : Setup.bLoudStart ? Never : ELoss::NoWatchman; } // somebody sat in handcuffs to the end: why nobody was given back for him
inline const char* Job::DownSay() const { return Me.ReviveFor > 0.f ? "Hold on, they have you." : Helpers() ? Me.Gun[LowSlot()] == EGun::Alderman ? "Your revolver still works. Somebody is coming." : "You can still shoot. Somebody is coming." : Setup.Tricks & SecondWind && !bWind ? "Nobody is standing. Get your breath back, you can get up once by yourself." : LastFor > 0.f && !bLastOne ? "Nobody is standing. One of them is trying to get up." : "Nobody is left standing."; }
inline void Job::ReachHideout(float Kept) { if (Stage != EJobStage::Getaway) return; Stage = EJobStage::Paid; Car = ECarState::Safe; Pay(std::clamp(Kept, 0.f, 1.f)); Say(EJobCue::JobPaid, 0, Me.At, 1.f, float(Result.Share)); }
inline void Job::Pay(float Kept) {
	JobResult& R = Result; R.Stage = Stage; { const int All = BagsLoaded(), Home_ = int(std::lround(float(All) * Kept)); R.Bags = Stage == EJobStage::Paid ? Home_ : All; R.Lost = All - Home_; R.Sent = Stage == EJobStage::Paid ? 0 : Home_; } R.bPage = bPage && Stage == EJobStage::Paid; R.Seconds = Clock; R.Hostages = Hostages(); R.Tied = 0; for (const Cop& C : Cops) R.Tied += C.bTied; R.CrewDamage = DamageMine + DamageCrew > 0.f ? DamageCrew / (DamageMine + DamageCrew) : 0.f; R.Waves = Wave;
	float Loot = 0.f, Of[int(EBag::Count)] = {}; int In_[int(EBag::Count)] = {}; for (const LootBag& B : Bags) if (B.bLoaded) { Of[int(B.Kind)] += float(T.BagPay[int(B.Kind)]); ++In_[int(B.Kind)]; } for (float V : Of) Loot += V; const float Scale = T.PayScale * Kept * (R.bPage ? 1.f : T.NoPage); Loot *= Scale; const float Brave = Loot > 0.f ? (Danger() + Silence()) * Kept : 0.f, Sum = Loot + Brave; R.Gross = int(Sum); const int Came = R.Bags * int(Stage == EJobStage::Paid) + R.Sent;
	{ int Left_ = Came, Rest = int(Loot), Last = 0; float Part[int(EBag::Count)] = {}; for (size_t K = 1; K < std::size(Of); ++K) { const float Home = float(In_[K]) * Kept; R.Kinds[K] = int(Home); Part[K] = Home - float(R.Kinds[K]); Left_ -= R.Kinds[K]; R.KindPay[K] = int(Of[K] * Scale); Rest -= R.KindPay[K]; if (Of[K] > 0.f) Last = int(K); } while (Left_ > 0) { const size_t K = size_t(std::max_element(Part, Part + std::size(Part)) - Part); if (Part[K] <= 0.f) break; ++R.Kinds[K]; Part[K] = 0.f; --Left_; } R.KindPay[Last] += Rest; } // what was lost on the way is taken from every kind alike; the dollar that rounding leaves goes to the last. Danger money is nobody's bag
	R.bDrill = Bit.bPlaced; for (int I = 0; I < 3; ++I) { R.Through[I] = !Me.bTaken && Crew[I].Task != EMate::Arrested; } R.Penalty = int(Sum * Fined()); R.Share = (R.Gross - R.Penalty) / 4; R.Danger = Sum > 0.f ? Brave * float(R.Gross - R.Penalty) / (4.f * Sum) : 0.f;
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
inline bool Job::Still(EGoal G) const {
	switch (G) {
	case EGoal::Revive: for (const Mate& M : Crew) if (M.Down()) return true; return false; case EGoal::Phone: return TradeNow(); case EGoal::Bags: if (Me.Bag) return true; for (const LootBag& B : Bags) if (B.By == -2 && !B.bLoaded && !Me.Bag && B.Fly <= 0.f && B.At.Dist(SignAt) < 1.f) return true; return false;
	case EGoal::Safe: return !H.bSafeOpened && Bit.State == EDrill::None; case EGoal::FixDrill: return Bit.State == EDrill::Jammed; case EGoal::Power: return Bit.State == EDrill::NoPower; case EGoal::Drill: return Bit.State == EDrill::Running; case EGoal::Car: return Car == ECarState::Here; case EGoal::GetIn: return !W.Inside(Me.At); case EGoal::Loot: if (H.bSafeOpened && SafeTaken < 3) return true; for (const Counter& C : Counters) if (C.State < 2) return true; return false; case EGoal::Hold: return true; default: return false; }
}
inline EGoal Job::Goal(Pt& At) const {
	const EGoal G = Want(At); if (G == SignIs || !Loud() || Over() || Clock - SignFrom >= JobPlan::Keep || (Me.Bag && G == EGoal::Bags && SignIs != EGoal::Revive) || Me.bDown || Me.bTaken || Me.bInCar || (Clock - SignFrom >= (SignIs == EGoal::Bags ? 0.6f : JobPlan::Least) && !Still(SignIs))) return G; At = SignAt; return SignIs;
}
inline EGoal Job::Want(Pt& At) const {
	const Pt Safe = ToPt(pawnshop::SafeStand); At = Me.At; if (Setup.bVisit) return EGoal::None; if (Stage == EJobStage::Look) { At = jobmap::BackOut; return EGoal::Look; } if (Stage == EJobStage::Getaway) return EGoal::Drive; if (Over()) return EGoal::None;
	for (int I = 0; I < 3; ++I) if (const Mate& M = Crew[I]; M.Down() && M.DownLeft < 38.f) { bool bHelped = false; for (const Mate& O : Crew) bHelped |= O.Up() && O.Task == EMate::Revive && O.Target == 100 + I; const bool bFar = Fighting() && W.Inside(M.At) != W.Inside(Me.At); if (M.DownLeft < 14.f || (!bHelped && (!bFar || M.DownLeft < 24.f))) { At = M.At; return EGoal::Revive; } } // one of them is on his way already: two beside him are two more to shoot at. In the middle of a wave he does not run out of the shop for it before he has to
	const int In_ = BagsLoaded(); const bool bCar = Car == ECarState::Here; const Pt Drop = bCar ? CarAt : Pile(); if (Me.Bag) { At = Drop; return EGoal::Bags; }
	if (bLastOffer && TradeNow() && !H.bLineCut && W.Inside(Me.At) && Me.Downs < 2) { At = ToPt(pawnshop::ShopPhone); return EGoal::Phone; }
	if ((bCar && In_ >= 8) || (Quietly() && In_ >= 8) || (bCar && In_ >= T.BagsNeeded && ((Phase == EWave::Push && (bPage || (!H.bSafeOpened && !NearlyOpen()))) || (Loud() && Me.Downs >= 2)))) { At = CarAt; return EGoal::Car; } /* the last push does not end by itself: what still lies there he may fetch, but the way out comes first */ if (!W.Inside(Me.At) && In_ == 0 && Bags.empty()) { At = W.bShutterOpen ? jobmap::FrontOut : jobmap::BackOut; return EGoal::GetIn; }
	if (ClockIsOurs() && ClockDue < T.ClockWarn && PunchesLeft > 0) { At = jobmap::ClockStand; return EGoal::Clock; }
	if (Bit.State == EDrill::NoPower) { At = H.Map.Fuse(); return EGoal::Power; } if (Bit.State == EDrill::Jammed && (JamFor > 6.f || !Crew[2].Up()) && Crew[2].Task != EMate::Fix) { At = Safe; return EGoal::FixDrill; } if (!H.bSafeOpened && Bit.State == EDrill::None) { At = Safe; return EGoal::Safe; }
	if (TradeNow() && !H.bLineCut) { At = ToPt(pawnshop::ShopPhone); return EGoal::Phone; }
	const Pt Guard_ = GuardPost(); if (Phase == EWave::Assault && Bit.State == EDrill::Running && (PoliceAlive() > 2 || Twist.GuardFor > 0.f)) { At = Guard_; return EGoal::Drill; } /* in the middle of a wave nobody is sent to the shelves by the window */
	if (SafeTaken < 3 && H.bSafeOpened) { At = Safe; return EGoal::Loot; } float D = 1e9f;
	for (const Counter& C : Counters) if (C.State < 2 && C.Stand.Dist(Me.At) < D) { D = C.Stand.Dist(Me.At); At = C.Stand; } if (D < 1e8f) return EGoal::Loot;
	for (const LootBag& B : Bags) if (B.By == -2 && !B.bLoaded && B.Fly <= 0.f && (bCar || B.At.Dist(Drop) > 2.6f) && B.At.Dist(Me.At) < D) { D = B.At.Dist(Me.At); At = B.At; } if (D < 1e8f) return EGoal::Bags;
	if (bCar && In_ >= T.BagsNeeded && !(Loud() && Bit.State == EDrill::Running)) { At = CarAt; return EGoal::Car; } At = Bit.State != EDrill::Running ? Pile() : Loud() ? Guard_ : Safe; /* the drill is guarded from the shop floor: beside it he sees nobody come and has one way out */ return Bit.State == EDrill::Running ? EGoal::Drill : EGoal::Hold;
}
inline Pt Job::GuardPost() const { // three places from which the front and both doors of the back room are seen. Every 25 s the next one, and never one in the gas: who stays is smoked out
	static constexpr Pt Posts[] = {{-3.f, 5.6f}, {0.45f, 5.85f}, {2.6f, 6.f}}; if (Twist.ElseFor > 0.f) { bool bGas = false; for (const Puff& G : Gas) bGas |= G.At.Dist(Twist.Else) < G.Radius + 0.8f; if (!bGas) return Twist.Else; } const int First = int(Clock / 25.f); for (int K = 0; K < 3; ++K) { const Pt P = Posts[(First + K) % 3]; bool bGas = false; for (const Puff& G : Gas) bGas |= G.At.Dist(P) < G.Radius + 0.8f; if (!bGas) return P; } return ToPt(pawnshop::SafeStand);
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
	Put("won", B(Stage == EJobStage::Paid)); Put("loud", B(R.bLoud)); Put("bags", I(R.Bags)); Put("page", B(R.bPage)); Put("gross", I(R.Gross)); Put("penalty", I(R.Penalty)); Put("share", I(R.Share)); Put("left", I(R.Left)); Put("seconds", I(long(R.Seconds))); Put("waves", I(R.Waves)); Put("broken", I(R.Broken)); Put("police", I(R.CopsDown)); Put("byCrew", I(R.ByCrew)); Put("downs", I(R.Downs)); Put("civilians", I(R.CivHurt)); Put("hostages", I(R.Hostages)); Put("shots", I(R.Shots)); Put("hits", I(R.Hits)); Put("heads", I(R.Heads)); Put("crewDamage", I(long(R.CrewDamage * 100.f))); Put("why", I(int(R.Why))); Put("sent", I(R.Sent));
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
	Span("offer", DoNames, std::size(DoNames)); Span("goal", GoalNames, std::size(GoalNames)); Span("kind", KindNames, std::size(KindNames)); Span("bag", BagNames, std::size(BagNames)); Span("trick", TrickNames, std::size(TrickNames)); Span("trickNote", TrickNotes, std::size(TrickNotes)); const char* G[GunCount]; for (int K = 0; K < GunCount; ++K) G[K] = Guns[K].Name; Span("gun", G, GunCount);
	S += ",\"trickPrice\":["; for (size_t K = 0; K < std::size(TrickPrices); ++K) S += (K ? "," : "") + std::to_string(TrickPrices[K]); S += "],\"gunPrice\":["; for (size_t K = 0; K < std::size(GunPrices); ++K) S += (K ? "," : "") + std::to_string(GunPrices[K]); return S + "]}";
}

// ---- what differs from night to night, NRJobPlan.h ----
inline NightPlan JobPlan::Tonight(uint32_t Seed) { // its own dice, so that nothing else of the night changes
	uint32_t K = Seed * 2654435761u; K ^= K >> 15; K *= 0x85ebca6bu; K ^= K >> 13; NightPlan N; N.Furs = int(K & 3u); N.Lever = int(K >> 8 & 1u); N.bAlley = Seed % 3 != 0; N.Side = Seed / 3 % 2 ? 0 : 1; N.Bar = (K >> 16) % 3 == 0 ? EBar::None : N.bAlley ? EBar::Gate : EBar::Van; return N;
}
inline void JobPlan::Begin(Job& J) {
	if (J.W.bGray) return; const NightPlan N = Tonight(J.Setup.Seed); Furs = N.Furs; Lever = N.Lever; J.H.Map.Lever = Lever; J.H.Tools.FuseBoxes[1] = J.H.Tools.FuseBoxes[2] = J.H.Map.Fuse();
	for (size_t I = 0; I < 2; ++I) { const auto& G = jobmap::Furs[Furs][I]; J.Counters[I + 3] = Counter{G.At, G.Stand, G.Kind, 1}; }
	if (J.Setup.bVisit) { // a customer: nobody of the crew is about, and there is nothing to call a watchman for
		J.H.Guards.clear(); J.W.Leave(J.CarSlot); J.CarSlot = -1; J.Car = ECarState::None; J.CrewHome(); return; }
	if (N.Bar == EBar::None) return; Bar = N.Bar; bClear = false; BarAt = Bar == EBar::Van ? VanAt : GateAt; Bars(J);
}
inline void JobPlan::Bars(Job& J) const { // the two halves of the gate, shut across the alley or folded back against its walls
	if (Bar != EBar::Gate) return; if (BarDone > 0.f && BarDone < 1.f) { J.W.Fence({}); return; }
	const Pt D = BarDone > 0.f ? Pt{1.f, 0.f} : Pt{0.f, 1.f}; const float X = GateAt.X; J.W.Fence(BarDone > 0.f ? std::vector<World::Bar>{{{X - 0.75f, 12.1f}, D, 0.75f, 2.2f}, {{X - 0.75f, 16.3f}, D, 0.75f, 2.2f}} : std::vector<World::Bar>{{{X, 12.8f}, D, 0.75f, 2.2f}, {{X, 15.6f}, D, 0.75f, 2.2f}});
}
inline Pt JobPlan::CarStand(const Job& J) const { const Pt P = J.bCarInAlley ? jobmap::CarAlley : Bar == EBar::Van ? jobmap::CarStreet + Pt{1.f, 0.f} : jobmap::CarStreet; return bFar ? P + Pt{FarAway, J.bCarInAlley ? -0.3f : 0.f} : P; }
inline Pt JobPlan::Hand(Pt P) const { return Bar == EBar::Van ? Pt{std::clamp(P.X, BarAt.X - 2.4f, BarAt.X - 0.9f), BarAt.Y + (P.Y > BarAt.Y ? 1.08f : -1.08f)} : BarAt; }
inline bool JobPlan::Waits(const Job& J) const { return !bClear && Late < 6.f && (J.Me.Busy.Do == EDo::RollVan || J.Me.Busy.Do == EDo::CutGate || (Helper >= 0 && HelpFor > 0.f)); }
inline void JobPlan::TurnsIn(Job& J) { if (bClear) return; bFar = true; Helper = -1; J.Say(EJobCue::CarFar, 0, CarStand(J), 1.f, FarAway); }
inline void JobPlan::Clear(Job& J, int Who) {
	if (bClear) return; bClear = true; Helper = -1; J.Say(EJobCue::WayClear, Who, BarAt, 1.f, float(int(Bar))); J.H.AddNoise(BarAt, 5.f); J.Ears(BarAt, 5.f, Who >= 100 ? Who - 99 : 0); if (J.Loud()) J.Line(2, ELine::WayIsFree, 0.f);
	BarDone = 0.001f; if (Bar == EBar::Van) { J.W.Leave(BarSlot); BarSlot = -1; } Bars(J);
}
inline void JobPlan::Roll(Job& J, float D) {
	if (Bar == EBar::Van && BarSlot < 0 && BarDone <= 0.f) BarSlot = J.W.Park(BarAt, Pt{-1.f, 0.f}, 4, 0);
	if (BarDone <= 0.f || BarDone >= 1.f) return; const bool bVan = Bar == EBar::Van; float Go = D / (bVan ? VanTime : GateTime);
	if (bVan) { const Pt F{-1.f, 0.f}; Go *= J.Brake(BarAt, F, 2.f); J.Sweep(BarAt, F, 2.f); } BarDone = std::min(1.f, BarDone + Go);
	if (bVan) { const float S = BarDone * BarDone * (3.f - 2.f * BarDone); BarAt = VanAt + (VanTo - VanAt) * S; } if (BarDone < 1.f) return;
	if (bVan) { BarSlot = J.W.Park(BarAt, Pt{-1.f, 0.f}, 4, 0); for (Mate& M : J.Crew) if (!J.W.Free(M.At)) M.At = J.W.Nearest(M.At); for (Cop& C : J.Cops) if (C.Z < 1.f && !J.W.Free(C.At)) C.At = J.W.Nearest(C.At); if (!J.Me.bInCar && !J.W.Free(J.Me.At)) J.Me.At = J.W.Nearest(J.Me.At); for (LootBag& B : J.Bags) if (B.By == -2 && !B.bLoaded && !J.W.Free(B.At)) B.At = J.W.Nearest(B.At); } else Bars(J);
}
inline void JobPlan::HandOver(Job& J) { // the van is a car like any other from now on, and the gate stands open; before a job begins there is neither
	if (Bar == EBar::None) return; const bool bDrive = J.Stage == EJobStage::Getaway; bClear = true; Task = EStep::None; Helper = -1;
	if (Bar == EBar::Van) { if (bDrive) J.W.Own(BarSlot >= 0 ? BarSlot : J.W.Park(BarAt, Pt{-1.f, 0.f}, 4), 1); else J.W.Leave(BarSlot); BarSlot = -1; Bar = EBar::None; }
	else { if (!bDrive) Bar = EBar::None; BarDone = 1.f; if (bDrive) Bars(J); else J.W.Fence({}); }
}
inline bool JobPlan::Refuses(Job& J, uint32_t New, bool bTakes) {
	if (J.bFree || J.Stage != EJobStage::Look || J.Me.bMasked) return false; bool bNo = false;
	if (bTakes) { const Pt P = J.Me.At; bNo = P.Dist(ToPt(pawnshop::SafeStand)) < 1.2f || P.Dist(J.H.Map.Fuse()) < 1.2f || P.Dist(J.H.LineBox()) < 1.1f; for (const Counter& C : J.Counters) bNo |= C.Stand.Dist(P) < 1.2f; }
	else if (J.Setup.bVisit) bNo = (New & (BtnMask | BtnFire | BtnAim | BtnThrow | BtnMelee | BtnDeploy | BtnGadget)) != 0 || (J.In.Buttons & BtnMask);
	else bNo = J.bOpen && J.W.Inside(J.Me.At) && (J.In.Buttons & BtnMask);
	if (bNo && NoIn <= 0.f) { NoIn = 2.f; J.Say(EJobCue::NotByDay, 0, J.Me.At, 1.6f, Closing); } return bNo;
}
inline void JobPlan::ShowOut(Job& J, Pt To, float D) { // he is led out, as at closing time
	if ((OutIn -= D) <= 0.f || OutPath.empty()) { OutIn = 0.5f; OutPath = J.W.Path(J.Me.At, To); } while (!OutPath.empty() && OutPath.front().Dist(J.Me.At) < 0.12f) OutPath.erase(OutPath.begin());
	for (Door& Q : J.H.Map.Doors) if (!Q.bOpen && Q.At.Dist(J.Me.At) < 0.9f) { Q.bOpen = true; J.Say(EJobCue::DoorOpen, 0, Q.At); } if (!OutPath.empty()) J.Me.At = J.W.Walk(J.Me.At, Norm(OutPath.front() - J.Me.At) * (1.4f * D), J.Me.Z, 1.15f);
}
inline void JobPlan::Staff(Job& J, float D) {
	Civ* C = nullptr; for (Civ& Q : J.Civs) if (Q.bClerk && Q.Task != ECiv::Gone && Q.Health > 0.f) C = &Q;
	if (J.Setup.bVisit && !J.bOpen && J.W.Inside(J.Me.At)) { if ((Late += D) > 8.f) { if (!J.W.bShutterOpen) { J.W.bShutterOpen = true; J.Say(EJobCue::DoorOpen, 0, jobmap::FrontDoor); } ShowOut(J, jobmap::FrontOut, D); } return; } // the last customer
	const bool bStill = bOut && J.W.Inside(J.Me.At) && J.Me.At.Y > 6.35f; // led out means right through the door
	if ((!J.bStaff && !bStill) || !J.bOpen || J.Me.bMasked || J.Stage != EJobStage::Look) { if (StaffLeft > 0.f || bOut) WarnedAgo = 0.f; WarnedAgo += D; StaffLeft = 0.f; bOut = false; if (Task == EStep::WalkOut) Task = EStep::None; return; }
	const int By = C ? C->Id : 0; const Pt From = C ? C->At : TaskAt; TaskAt = {J.Me.At.X < 0.f ? -3.15f : 3.15f, 6.2f}; const auto Remember = [&] { bOut = true; StaffLeft = 0.f; OutPath.clear(); J.Facts.insert(EFact::SawFace); J.Say(EJobCue::StaffAlarm, By, From, 1.6f); J.H.SendTo(J.Me.At, 8.f); };
	if (StaffLeft > 0.f) { if ((StaffLeft -= D) <= 0.f) Remember(); } else if (!bOut) { if (++Warned; Warned > 1 && WarnedAgo < SentAgain) Remember(); else { StaffLeft = SentOut; J.Say(EJobCue::StaffOnly, By, From, 1.6f, SentOut); } }
	Task = EStep::WalkOut; TaskLeft = StaffLeft; if (bOut) ShowOut(J, TaskAt, D);
	if (C && C->Task == ECiv::Browse) { C->Left = 3.f; if (C->At.Dist(J.Me.At) < 1.3f) { C->Path.clear(); J.TurnTo(*C, J.Me.At - C->At, D * 6.f); } else if (C->Path.empty() || C->Path.back().Dist(J.Me.At) > 1.5f) J.GetPath(C->At, J.Me.At, C->Path); }
}
inline void JobPlan::Beat(Job& J, float D) { // while the drill runs quietly there is always somebody to look out for
	const auto Gone = [&] { J.Cops.erase(std::remove_if(J.Cops.begin(), J.Cops.end(), [&](const Cop& Q) { return Q.Id == BeatId; }), J.Cops.end()); BeatId = 0; BeatIn = 12.f; if (Task == EStep::Watch) Task = EStep::None; }; Pt At;
	if (!BeatId) { if (J.Stage != EJobStage::Quiet || J.Bit.State != EDrill::Running || (BeatIn -= D) > 0.f) return; if (const EGoal G = J.Goal(At); G != EGoal::Drill && G != EGoal::Car && G != EGoal::Hold) return; const float S = J.Turn % 2 ? 1.f : -1.f; Cop& N = J.AddCop(EKind::Patrolman, J.W.Nearest(Pt{S * 20.f, -2.3f}), 0); N.Task = ECop::Search; N.Pose = EPose::Walk; N.Face = Pt{-S, 0.f}; BeatId = N.Id; BeatWait = 4.f; Leg = S > 0.f ? 1 : -1; }
	Cop* C = nullptr; for (Cop& Q : J.Cops) if (Q.Id == BeatId) C = &Q; if (!C || !C->bUp) { BeatId = 0; if (Task == EStep::Watch) Task = EStep::None; return; }
	if (J.Loud()) { C->Task = ECop::Advance; C->Path.clear(); C->NextThink = 0.f; C->Life = 0.f; BeatId = 0; if (Task == EStep::Watch) Task = EStep::None; return; } if (J.Stage != EJobStage::Quiet) { Gone(); return; }
	const Pt Look{0.4f, -1.5f}, Off{float(-Leg) * 20.f, -2.3f}; const bool bPast = BeatWait <= 0.f; C->Speed = 0.f; const Pt N = J.Me.At - C->At;
	if (!bPast && C->At.Dist(Look) < 0.4f) { BeatWait -= D; C->Path.clear(); J.SetPose(*C, EPose::Stand); J.TurnTo(*C, Pt{0.1f, 1.f}, D * 3.f); } else { if (C->Path.empty() && !J.GetPath(C->At, bPast ? Off : Look, C->Path)) return; J.WalkOn(*C, C->Path, 1.4f, D); J.SetPose(*C, C->Speed > 0.2f ? EPose::Walk : EPose::Stand); }
	const bool bSees = !J.Me.bDown && J.Me.bMasked && Len(N) < 12.f && (Norm(N).X * C->Face.X + Norm(N).Y * C->Face.Y) > 0.4f && (!J.W.Inside(J.Me.At) || J.H.LightOnThief() > 0.3f) && J.W.Sees(C->At, 1.65f, J.Me.At, J.Me.bCrouched ? 0.9f : 1.5f);
	if (bSees) { if (C->Life <= 0.f) J.Say(EJobCue::CopSees, C->Id, C->At); C->Life += D / 2.5f; } else C->Life = std::max(0.f, C->Life - D * 0.3f); J.StreetHeat = std::max(J.StreetHeat, C->Life); if (C->Life >= 1.f) { C->Life = 0.f; C->Knows[0] = Trace{J.Me.At, 0.f, true}; J.Say(EJobCue::CopWhistle, C->Id, C->At); J.GoLoud(4); return; }
	const float To = bPast ? 0.f : C->At.Dist(Look) / 1.4f + BeatWait; if (bPast && C->At.Dist(Look) > 6.f) { if (Task == EStep::Watch) Task = EStep::None; if (C->At.Dist(Off) < 1.f || C->At.Dist(Look) > 17.f) Gone(); return; } Task = EStep::Watch; TaskAt = C->At; TaskLeft = To + 4.f;
}
inline bool JobPlan::Ready(const Job& J) const { return J.Clock - std::max(Seen[0], Seen[1]) < 60.f; }
// The small steps of a loud job. Choose: what would be the best one now. Holds: the one that stands there can still be done, with wider borders than for a new one, so that the sign does not shake when he stands on a border.
inline EStep JobPlan::Choose(const Job& J, Pt& At) const {
	const Hero& M = J.Me; if (M.bDown || M.bTaken || M.bInCar || M.Bag) return EStep::None; const EGoal G = J.Goal(At); const bool bCalm_ = J.Phase == EWave::First || J.Phase == EWave::Pause, bIn = J.W.Inside(M.At);
	const bool bWants = M.Ropes > 0 && !J.bCivHurt && G != EGoal::Car && G != EGoal::Revive && (bCalm_ || G == EGoal::Drill || G == EGoal::Hold) && J.Hostages() < (G == EGoal::Drill || G == EGoal::Hold ? J.T.HostagesCount : 2);
	const bool bLies = std::any_of(J.Civs.begin(), J.Civs.end(), [&](const Civ& C) { return C.Task == ECiv::Floor && C.At.Dist(M.At) < 14.f && J.W.Inside(C.At); });
	if (bWants && bIn && !bLies && J.Hostages() < 2) { float Low = J.T.Shout - 1.f; for (const Civ& C : J.Civs) if (const float L = C.At.Dist(M.At); C.Health > 0.f && !C.bSent && (C.Task == ECiv::Frozen || (C.Task == ECiv::Flee && !C.Path.empty())) && L < Low && J.W.Inside(C.At) && J.W.Walls(C.At, M.At) < 2) { Low = L; At = C.At; } if (Low < J.T.Shout - 1.f) return EStep::Shout; }
	const auto Swap = [&] { float Low = 20.f; for (const Civ& C : J.Civs) if (const float L = C.At.Dist(M.At); C.Task == ECiv::Tied && L < Low) { Low = L; At = C.At; } for (const Cop& C : J.Cops) if (const float L = C.At.Dist(M.At); C.bTied && !C.bLeft && L < Low) { Low = L; At = C.At; } return Low < 20.f; };
	if (J.H.bLineCut && J.bLastOffer && J.TradeNow() && bIn && M.Downs < 2 && G != EGoal::Revive && Swap()) return EStep::Swap; // the last push: as with the telephone, this comes before the bags, police in sight or not
	if (QuietIn > 0.f) { if (Task != EStep::TieUp || !bCalm_ || M.HurtAgo < 3.f || !Holds(J)) return EStep::None; At = TaskAt; return Task; } // two policemen over there do not call him away from a knot he has begun
	if (G != EGoal::Car && G != EGoal::Revive && (M.Health < 60.f || M.Downs > 0)) { float Low = 16.f; for (const Kit& K : J.Kits) if (const float L = K.At.Dist(M.At); K.Kind == EDeploy::DoctorsBag && K.Left > 0 && L < Low) { Low = L; At = K.At; } if (Low < 16.f) return EStep::Patch; if (M.Kits > 0 && J.Setup.Deploy == EDeploy::DoctorsBag && bIn) { At = M.At; return EStep::Patch; } } // before he goes on with half his health: he carries the bag for it
	if (J.H.bLineCut && J.TradeNow() && Swap()) return EStep::Swap;
	if (bWants) { float Low = 14.f; for (const Civ& C : J.Civs) if (const float L = C.At.Dist(M.At); C.Task == ECiv::Floor && L < Low && J.W.Inside(C.At) == bIn) { Low = L; At = C.At; } for (const Cop& C : J.Cops) if (const float L = C.At.Dist(M.At); Job::CanTie(C) && L < Low && J.W.Inside(C.At) == bIn) { Low = L; At = C.At; } if (Low < 14.f) return EStep::TieUp; }
	if (G != EGoal::Drill && G != EGoal::Hold) return EStep::None;
	if (M.Reserve[0] < Def(M.Gun[0]).Reserve || M.Reserve[1] < Def(M.Gun[1]).Reserve) { float Low = 14.f; for (const Drop& Q : J.Drops) if (const float L = Q.At.Dist(M.At); Q.Left > 5.f && L < Low && (J.W.Inside(Q.At) || L < 6.f)) { Low = L; At = Q.At; } if (Low < 14.f) return EStep::Drops; }
	int Best = -1; for (int K = 0; K < 2; ++K) if (J.Clock - Seen[K] > LookAgain && (Best < 0 || LookFrom[K].Dist(M.At) < LookFrom[Best].Dist(M.At))) Best = K; if (Best < 0) return EStep::None; At = LookFrom[Best]; return EStep::Scout;
}
inline bool JobPlan::Holds(const Job& J) const {
	const Hero& M = J.Me; if (M.bDown || M.bTaken || M.bInCar || M.Bag) return false; const float L = TaskAt.Dist(M.At); if (Task != EStep::Patch && (J.SignIs == EGoal::Revive || (J.SignIs == EGoal::Car && !(Task == EStep::Swap && J.bLastOffer)))) return false;
	switch (Task) {
	case EStep::Patch: if (M.Health >= 60.f && M.Downs == 0) return false; for (const Kit& K : J.Kits) if (K.Left > 0 && K.At.Dist(TaskAt) < 0.1f) return L < 18.f; return M.Kits > 0 && J.W.Inside(M.At);
	case EStep::Drops: for (const Drop& Q : J.Drops) if (Q.Left > 0.f && Q.At.Dist(TaskAt) < 0.1f) return L < 16.f && (J.W.Inside(Q.At) || L < 8.f); return false;
	case EStep::TieUp: for (const Civ& C : J.Civs) if (C.Task == ECiv::Floor && C.At.Dist(TaskAt) < 0.5f) return L < 16.f && M.Ropes > 0; for (const Cop& C : J.Cops) if (Job::CanTie(C) && C.At.Dist(TaskAt) < 0.5f) return L < 16.f && M.Ropes > 0; return false;
	case EStep::Shout: for (const Civ& C : J.Civs) if (C.Health > 0.f && !C.bSent && (C.Task == ECiv::Frozen || (C.Task == ECiv::Flee && !C.Path.empty())) && C.At.Dist(M.At) < J.T.Shout && J.W.Inside(C.At)) return true; return false;
	case EStep::Swap: return J.TradeNow() && J.H.bLineCut && L < 22.f;
	case EStep::Scout: return J.Clock - Seen[TaskAt.Y > 5.f] > LookAgain;
	default: return false; }
}
inline void JobPlan::Lull(Job& J, float D) { // it is loud, the drill or the car takes its time and nobody comes: he fills up, then he looks out on both sides
	const Hero& M = J.Me; bool bSee = false; for (const Cop& C : J.Cops) if (Job::Fights(C) && (C.Target == 0 || (C.Task != ECop::Fallback && C.At.Dist(M.At) < 45.f && J.W.Sees(M.At, J.EyeOfMe(), C.At, C.Z + 1.5f)))) { bSee = true; break; } // who runs away or stands behind a wall is nothing to do
	QuietIn = bSee ? 2.f : QuietIn - D; { Pt Sign = TaskAt; if (Task == EStep::None) J.Goal(Sign); if (M.HurtAgo < 3.f || J.Someone(M.At) || J.Someone(Sign)) Alone = std::min(Alone + D, 0.f); else Alone += D; } ElseFor -= D; if (J.Phase == EWave::Assault && Alone > 6.f && ElseFor <= 0.f) for (const Pt P : {Pt{-3.f, 5.6f}, Pt{0.45f, 5.85f}, Pt{2.6f, 6.f}, LookFrom[0], LookFrom[1]}) if (J.Someone(P)) { Else = P; ElseFor = 10.f; break; }  GuardFor = J.Phase == EWave::Assault && J.PoliceAlive() > 2 ? Keep : J.Phase == EWave::Assault ? GuardFor - D : 0.f;
	const bool bMine = Task == EStep::Drops || Task == EStep::Scout || Task == EStep::TieUp || Task == EStep::Patch || Task == EStep::Shout || Task == EStep::Swap; if (Task != EStep::None && !bMine) return; StepAge += D;
	Pt At; EStep New = Choose(J, At); const bool bFree = !M.bDown && !M.bTaken && !M.bInCar && !M.Bag && J.SignIs != EGoal::Revive && J.SignIs != EGoal::Car; if (StepAge < Least && bFree && New != Task && New != EStep::Patch && (bMine || Task == EStep::None)) return; const bool bHolds = bMine && Holds(J); if (!(bHolds && (New == Task || StepAge < Keep))) { if (New != Task) { StepAge = 0.f; if (New == EStep::None) J.SignFrom = J.Clock; } Task = New; TaskAt = At; TaskLeft = 0.f; }
	if (Task != EStep::Scout) return; static constexpr Pt Out[2] = {{0.f, -1.f}, {0.f, 1.f}}; const int K = TaskAt.Y > 5.f; const Pt F = Heading(M.Yaw); if (M.At.Dist(TaskAt) > 1.2f || F.X * Out[K].X + F.Y * Out[K].Y < 0.5f) { ScoutFor = 0.f; return; } if ((ScoutFor += D) > 1.5f) { ScoutFor = 0.f; Seen[K] = J.Clock; J.Line(0, ELine::Holding, 0.f); }
}
inline void JobPlan::Step(Job& J, float D) {
	NoIn = std::max(0.f, NoIn - D); if (J.Stage == EJobStage::Look) { Roll(J, D); Staff(J, D); return; } if (Task == EStep::WalkOut) { Task = EStep::None; StaffLeft = 0.f; bOut = false; }
	Roll(J, D); Beat(J, D); if (J.Quietly()) return; if (J.Loud()) Lull(J, D);
	if (J.Car == ECarState::Coming && Called < 0.f) { Called = 0.f; Late = 0.f; if (!bClear) J.Say(EJobCue::WayBlocked, 0, BarAt, 1.f, float(int(Bar))); } if (Called < 0.f) return; Called += D;
	const bool bHelp = J.SignIs == EGoal::Revive; /* a partner on the floor comes before the car */ if (J.Siege.bCarHeld && (bClear || bFar) && !bHelp) { Task = EStep::ClearCar; TaskAt = J.CarAt; TaskLeft = 0.f; if (J.Me.At.Dist(J.CarAt) < 7.f) { float Low = Front::HoldNear; for (const Cop& C : J.Cops) if (const float L = C.At.Dist(J.CarAt); Job::Fights(C) && C.Z < 1.f && !J.W.Inside(C.At) && L < Low) { Low = L; TaskAt = C.At; } } return; } /* he stands where the car should: then the marker shows whom it waits for */ if (Task == EStep::ClearCar) Task = EStep::None;
	const bool bAsk = !bClear && !bFar && J.Car == ECarState::Coming; if (!bAsk) { Helper = -1; if (Task == EStep::RollVan || Task == EStep::CutGate) { TaskLeft = 0.f; if (BarDone <= 0.f || BarDone >= 1.f) Task = EStep::None; } return; } /* while it moves the sign says so, and then it is gone */
	if (!bTold && Called > 2.f) { bTold = true; J.Line(2, Bar == EBar::Van ? ELine::VanInWay : ELine::GateInWay, 0.f); }
	Task = bHelp ? EStep::None : Bar == EBar::Van ? EStep::RollVan : EStep::CutGate; TaskAt = Hand(J.Me.At); TaskLeft = std::max(0.f, J.CarIn - Job::CarRoll); if (J.CarIn < Job::CarRoll + 0.1f) Late += D;
	const bool bMine = J.Me.Busy.Do == EDo::RollVan || J.Me.Busy.Do == EDo::CutGate || (!J.Me.bDown && !J.Me.bTaken && J.Me.At.Dist(TaskAt) < 2.5f);
	if (Helper >= 0 && (bMine || !J.Crew[Helper].Up() || J.Crew[Helper].Task == EMate::Revive)) Helper = -1;
	if (Helper < 0 && !bMine && Called > HelpAfter) { float Low = 1e9f; for (int I = 0; I < 3; ++I) { const Mate& M = J.Crew[I]; if (!M.Up() || M.Bag || M.Task == EMate::Revive || M.Task == EMate::Fix || M.Task == EMate::InCar || M.Task == EMate::ToCar) continue; if (const float V = M.At.Dist(TaskAt) + (I == 2 ? 3.f : 0.f); V < Low) { Low = V; Helper = I; } } if (Helper >= 0) { HelpFor = 0.f; J.Crew[Helper].NextThink = 0.f; J.Crew[Helper].NextPath = 0.f; } }
}
inline HeistShow JobPlan::Show(const Job& J) const {
	HeistShow S; S.Task = float(int(Task)); S.TaskX = TaskAt.X; S.TaskY = TaskAt.Y; S.TaskLeft = TaskLeft; S.Staff = J.bStaff && J.bOpen && !J.Me.bMasked; S.StaffLeft = StaffLeft; S.Warned = float(Warned); S.Bar = float(int(Bar)); S.BarX = BarAt.X; S.BarY = BarAt.Y; S.BarDone = BarDone;
	S.Alley = J.Loud() ? float(J.bCarInAlley) : float(J.Setup.Seed % 3 != 0); S.Furs = float(Furs); S.Lever = float(Lever); S.FirstSide = J.Setup.Seed / 3 % 2 ? 0.f : 1.f; return S;
}

} // namespace nr
