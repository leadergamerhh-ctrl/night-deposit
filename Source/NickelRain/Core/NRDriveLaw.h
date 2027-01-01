// Night Deposit core: the police of the streets. What a police car does, who is sent, roadblocks, who saw what, how long they look for him. Part of NRDrive.h, read by it at its end.
#pragma once
#include "NRDrive.h"

namespace nr {

inline void Drive::Police(Auto& C) {
	C.OnRole += H; C.NextFire -= H; const Pt P = Spot(), V = Pace(); const float D = C.At.Dist(P), PV = Len(V); const bool bCar = Mine >= 0, bEye = C.Sees > 0.f;
	if (C.Health <= 0.f) { if (C.bSiren) { C.bSiren = false; Say(EDriveCue::SquadWrecked, C.Id, C.At); } C.In = {}; return; }
	if (C.Crew <= 0 || C.Role == ERole::Block || (Trail.Seeks() && !bEye && AwaitsCrew(C))) { C.In = {0.f, C.Role == ERole::Block ? 0.5f : 0.f, true, false}; if (C.Role != ERole::Block) { if (Trail.Seeks() && Trail.Lets() && C.Crew > 0 && C.At.Dist(LastSeen) < Trail.Circle(*this) + 15.f && Searchers() < Trail.T.Feet) Drop(C, true); return; } }
	if (C.Shoved > 0.f) { C.Shoved -= H; C.In = {}; return; }
	if (C.Halt > 0.f) { C.Halt -= H; SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); return; }
	if (Heat > 0 && !W.Home(P) && Known >= 1.f && bEye && D > 5.f && D < 25.f && Heat >= 2 && C.Crew > 0) { // the officer beside the driver leans out, and only then shoots
		if (C.Tell > 0.f) { C.Tell -= H; if (C.Tell <= 0.f) { const bool bHit = Rng.Unit() < Odds(1.15f - D / 30.f) * (C.Role == ERole::Block ? 1.35f : 1.f) * (PV > 14.f ? 0.7f : 1.f); if (bCar) Say(EDriveCue::OfficerFires, C.Id, C.At, bHit ? 1.f : 0.f); else Shoot(C.Id, C.At, bHit ? 12.f : 0.f); if (bHit && bCar) { Auto& M = Cars[size_t(Mine)]; const float Was = M.Health; M.Health = std::max(std::min(Was, Limp), M.Health - 0.02f * T.CarHurt / Tuned(M).Tough); Say(EDriveCue::CarHit, M.Id, M.At, 0.02f); if (Was > 0.35f && M.Health <= 0.35f) Say(EDriveCue::CarSmokes, M.Id, M.At); if (Was > 0.f && M.Health <= 0.f) Say(EDriveCue::CarDead, M.Id, M.At); } C.NextFire = Trail.Furious() && !bCar ? Rng.In(0.9f, 1.7f) : Rng.In(2.4f, 4.6f); } }
		else if (C.NextFire <= 0.f) { C.Tell = Tell(); Say(EDriveCue::OfficerAims, C.Id, C.At, C.Tell); }
	} else C.Tell = 0.f;
	if (C.Role == ERole::Block) return; C.Sat += H; if (C.At.Dist(C.SatAt) > 4.f) { C.Sat = 0.f; C.SatAt = C.At; }
	const bool bGap = C.Surface == 2 && Flat.At(C.At) < 2.f; const float Top = std::min(Def(C).Top, T.Top) * (Trail.Spent() ? 0.7f : 1.f) * (bGap ? 0.5f : 1.f); // between walls less than 4 m apart they have to creep
	if (C.Role == ERole::None) { if (Heat == 0 && (C.Crew <= 0 || AwaitsCrew(C))) SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); else Cruise(C, 9.f, false); return; } // it waits for its officers; an empty one stays where it is
	if (!bCar && !Trail.Lets() && bEye && D < 9.f) { SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); return; } // nobody gets out any more: they stand and watch him
	if (!bCar && Trail.Lets() && ((bEye && D < (Me.Speed > 4.f ? 9.f : 13.f)) || (Unseen < 5.f && (!Trail.bDrove || C.At.Dist(LastSeen) < 9.f) && (Mouth(C) || (std::min(C.Sat, C.OnRole) > 3.f && D < 30.f))))) { Drop(C, true); return; } // on foot: they get out, also where the alley is too narrow for the car and where it gets no nearer
	if (C.Role == ERole::Sweep) { const float Off = C.At.Dist(LastSeen); if (Trail.Stage == EHunt::Search && Trail.Lets() && Off < Trail.Circle(*this) && KindOf(C.At) == 0 && C.Crew > 1 && C.OnRole > 2.f && Searchers() < Trail.T.Feet) { Drop(C, false); return; }
		if ((C.OnRole < 14.f || (Trail.Stage == EHunt::Search && Off > Trail.Circle(*this) + 14.f)) && C.At.Dist(Hunt.Goal) > 13.f && Hunt.Ready()) { C.In = Pilot(C, Hunt, Top * 0.85f, T.Corner, H); C.Leg = -1; } else if (C.Back > 0.f) { C.Back -= H; C.In = {-0.7f, C.BackSteer, false, false}; } else { C.OnRole = 99.f; Cruise(C, 13.f, true); } return; }
	C.Leg = -1; const Pt Way = PV > 1.f ? V * (1.f / PV) : Ahead(bCar ? Cars[size_t(Mine)].Yaw : 0.f), Rel = C.At - P; const float Front = Dot(Rel, Way), Aside = Cross(Way, Rel);
	const bool bStraight = bEye && D < 30.f && Flat.Clear(C.At, P, 1.15f);
	if (C.Back > 0.f) { C.Back -= H; C.In = {-0.9f, C.BackSteer, false, false}; return; }
	if (bStraight && PV < 2.f && D < 13.f && Trail.Ring > 0.35f && Trail.Lets() && C.Crew > 1 && Len(C.V) < 1.f) { Drop(C, false); return; } // he is stuck: one gets out and comes to his door
	if (bStraight && PV < 2.f && D < 13.f) { float Free; const Pt A = AroundCars(C, P + Norm(Rel) * T.Room, Free); SteerTo(C, A, D > 5.f + T.Room ? 4.f : 0.f); return; } // he has stopped: stand round him, Room metres from his bumper
	if (C.Role == ERole::Pass && bStraight) {
		if (Front > 3.f && std::fabs(Aside) < 6.f) { // in front of him: get across his line and slow down
			const Pt A = C.At + Way * 9.f - LeftOf(Way) * std::clamp(Aside, -2.4f, 2.4f); SteerTo(C, A, Front > 13.f ? PV * 0.7f : PV < 5.f ? 0.f : PV - 2.6f * T.Ram); return;
		}
		const float Pick_ = Aside > 0.f ? 1.f : -1.f; float Free; const Pt A = AroundCars(C, P + LeftOf(Way) * (Pick_ * 2.9f) + Way * (Front > -6.f ? 9.f : 3.f), Free); if (Flat.Clear(C.At, A, 1.05f)) { SteerTo(C, A, std::min(Top, PV + 6.f)); return; }
	}
	if ((C.Role == ERole::Chase || C.Role == ERole::Pass || D < 12.f) && bStraight) {
		const bool bRam = std::fmod(C.OnRole, 8.f) > 8.f - 2.1f * T.Ram; const Pt Lead = P + V * (std::min(0.45f, D / 30.f) - T.React * 0.6f) + (bRam ? LeftOf(Way) * (Aside > 0.f ? 0.9f : -0.9f) : Pt{});
		float Free; const Pt A = AroundCars(C, Lead, Free); SteerTo(C, A, std::min(Top, std::max(3.f, PV + (bRam ? 4.f : (D - 8.5f) * 0.6f)))); if (Free < 4.f && D > 8.f) C.In.Throttle = std::min(C.In.Throttle, -0.3f);
		if (std::fabs(C.Speed()) < 0.6f && PV > 3.f) { C.Still += H; if (C.Still > 0.8f) { C.Still = 0.f; C.Back = 1.2f; C.BackSteer = C.In.Steer > 0.f ? -1.f : 1.f; } } return;
	}
	const bool bCut = C.Role != ERole::Chase && Cut.Ready() && D > 18.f; if (bCut && C.At.Dist(Cut.Goal) < 9.f) { SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); return; }
	const float Nerve = std::fmod(float(C.Id) * 0.37f + std::floor(C.Age / 6.f) * 0.618f, 1.f); C.In = Pilot(C, bCut ? Cut : Hunt, Top, T.Corner * (Nerve < T.Slips ? 1.5f : 1.f), H); // now and then he takes a corner too fast
}
inline bool Drive::Drop(Auto& C, bool bBoth) { // it stops, and one after the other gets out
	SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); if (Len(C.V) >= 1.f || C.Crew <= (bBoth ? 0 : 1) || (C.Dodge -= H) > 0.f) return false; C.Dodge = 0.7f; const Pt S = LeftOf(Ahead(C.Yaw)) * (C.Crew == 2 ? 1.5f : -1.5f); const int I = Hire(1, W.Nearest(C.At + S)); if (I < 0) return false;
	Walker& O = People[size_t(I)]; O.Want = EWant::Hunt; O.Car = int(&C - Cars.data()); --C.Crew; Say(EDriveCue::OfficerOut, O.Id, O.At); return true;
}
inline bool Drive::Mouth(const Auto& C) const { // does its way to him lead between walls less than 4 m apart, within the next ten metres?
	if (C.Surface == 0 && KindOf(LastSeen) == 0) return false; int K = Map.Of(C.At); for (int Q = 0; Q < 5; ++Q) { const int O = Hunt.To(K); if (O < 0 || O == K) return false; K = O; if (Map.Kind[size_t(K)] == 2 && Flat.At(Map.Best[size_t(K)]) < 2.f && Map.Best[size_t(K)].Dist(C.At) < 10.f) return true; } return false;
}
inline void Drive::Retire(Auto& C) { // it turns away and is a patrol car again, with everything a driver knows about getting out of a jam
	if (C.bSiren) { C.bSiren = false; Say(EDriveCue::SirenOff, C.Id, C.At); } C.Role = ERole::None; C.By = EDriver::Traffic; C.Leg = -1; C.Halt = 0.6f; C.Back = C.Tell = C.Idle = C.Sat = C.Blocked = 0.f; C.SatAt = C.IdleAt = C.At; C.Most = C.Made; C.Tries = 0; C.Mood = EMood::Calm; C.bPass = false; C.Sees = 0.f; std::fill(std::begin(C.Move), std::end(C.Move), 0.f);
}
inline void Drive::Roles() {
	int Near[20], N = 0; const Pt P = Unseen < 1.5f ? Spot() : LastSeen; for (size_t K = 0; K < Cars.size(); ++K) { const Auto& C = Cars[K]; if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f && C.Role != ERole::Block && N < 20) Near[N++] = int(K); }
	std::sort(Near, Near + N, [&](int A, int B) { const float X = Cars[size_t(A)].At.Dist(P) - (Cars[size_t(A)].Role == ERole::Chase ? 6.f : 0.f), Y = Cars[size_t(B)].At.Dist(P) - (Cars[size_t(B)].Role == ERole::Chase ? 6.f : 0.f); return X < Y || (X == Y && A < B); });
	const bool bHot = Unseen < 2.5f && Known >= 1.f;
	for (int K = 0; K < N; ++K) { Auto& C = Cars[size_t(Near[K])]; const ERole R = Heat == 0 ? ERole::None : !bHot ? ERole::Sweep : K == 0 ? ERole::Chase : K == 1 ? ERole::Pass : K == 2 ? ERole::Flank : ERole::Chase; if (R != C.Role) { C.Role = R; C.OnRole = 0.f; } const bool bOn = R != ERole::None; if (bOn != C.bSiren) { C.bSiren = bOn; Say(bOn ? EDriveCue::SirenOn : EDriveCue::SirenOff, C.Id, C.At); }
		if (Heat == 0 && R == ERole::None && C.OnRole > 1.5f && C.Crew > 0 && !AwaitsCrew(C)) Retire(C); } // the hunt is over: back on patrol
	if (Heat > 0 && (Trail.Stage == EHunt::GiveUp || Trail.Spent()) && !Trail.Pinned() && N > (Trail.Over() ? 0 : 1) && Trail.NextGo <= 0.f) for (int K = N - 1; K >= 0; --K) if (Auto& C = Cars[size_t(Near[K])]; C.Crew > 0 && !AwaitsCrew(C)) { Trail.NextGo = 2.5f; Retire(C); break; } // car after car turns away, the furthest first; one stays a little longer
}
inline void Drive::Dispatch() {
	NextDispatch -= H; int N = 0; for (Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Police) { if (C.Health > 0.f) ++N; const float D = C.At.Dist(Spot());
		if ((C.Health <= 0.f && D > 45.f && C.Age > 8.f && !W.Sees(Spot(), 1.6f, C.At, 1.2f)) || (Heat == 0 && D > 40.f && C.Role == ERole::None && !W.Sees(Spot(), 1.6f, C.At, 1.2f))) { C.bGhost = true; C.bSiren = false; } }
	if (Heat == 0 || !bDispatch || NextDispatch > 0.f || Trail.Tired() || Trail.Stage == EHunt::GiveUp) return; if (N >= std::min(Heat, T.Squads)) return; NextDispatch = 0.5f;
	for (Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.Model == EAuto::Squad && C.Health > 0.f && C.At.Dist(LastSeen) < 60.f) { C.By = EDriver::Police; C.Crew = 2; C.Halt = 0.f; Say(EDriveCue::SquadJoins, C.Id, C.At); NextDispatch = T.Dispatch + Late; Late = 0.f; NextRole = 0.f; return; }
	const Pt P = LastSeen, V = Norm(LastV); float Best = -1e9f; int Bl = -1; float Bs = 0.f; const Pt Eye = Spot();
	for (int Q = 0; Q < 12; ++Q) { const int L = RoadLegs[size_t(Rng.Below(int(RoadLegs.size())))]; const float S = Rng.In(3.f, Legs[size_t(L)].Long - 8.f); const Pt A = On(L, S); const float D = A.Dist(P); const float Least = FirstCars > 0 ? 30.f : 48.f; if (D < Least || D > 125.f || A.Dist(Eye) < Least || W.Sees(Eye, 1.6f, A, 1.3f)) continue; bool bOk = true; for (const Auto& O : Cars) if (!O.bGhost && O.At.Dist(A) < 9.f) bOk = false; if (!bOk) continue; const float G = -std::fabs(D - (FirstCars > 0 ? 40.f : 68.f)) + (N & 1 ? 22.f : 6.f) * Dot(Norm(A - P), V) + 14.f * Dot(Along(L, S), Norm(P - A)); if (G > Best) { Best = G; Bl = L; Bs = S; } }
	if (Bl < 0) return;
	const Pt A = On(Bl, Bs); float Yaw = YawOf(Along(Bl, Bs)); if (Dot(Along(Bl, Bs), P - A) < 0.f) Yaw = Turned(Yaw + 3.14159f);
	Auto Try; Try.Model = EAuto::Squad; if (!Fits(Try, A, Yaw)) return; const int I = AddCar(EAuto::Squad, A, Yaw, EDriver::Police); if (I < 0) return;
	Auto& C = Cars[size_t(I)]; C.V = Ahead(Yaw) * 8.f; C.bSiren = true; C.Role = ERole::Sweep; Say(EDriveCue::SquadJoins, C.Id, A); Say(EDriveCue::SirenOn, C.Id, A); NextDispatch = (FirstCars > 0 ? 0.8f : T.Dispatch * Rng.In(0.8f, 1.3f)) + Late; Late = 0.f; FirstCars = std::max(0, FirstCars - 1); NextRole = 0.f;
}
// A roadblock goes up out of sight on the shortest way home, and only when another way is left that is not much longer.
inline void Drive::PlanBlock() {
	const Pt P = Spot();
	if (Block.bUp) {
		Block.Left -= H; const float D = Block.At.Dist(P);
		if (Block.Left <= 0.f && (D > 40.f || !W.Sees(P, 1.6f, Block.At, 1.2f))) { Block.bUp = false; std::fill(Map.Shut.begin(), Map.Shut.end(), uint8_t(0)); if (Block.Car >= 0 && Cars[size_t(Block.Car)].Role == ERole::Block) Cars[size_t(Block.Car)].Role = ERole::Sweep; Home.Start(Map, Hideout); }
		for (int K = 0; K < Block.N; ++K) { Sawhorse& S = Block.Horse[K]; if (!S.bBroken) continue; S.At = S.At + S.V * H; S.V = S.V * (1.f - 2.2f * H); S.Yaw += S.Spin * H; S.Spin *= 1.f - 2.f * H; }
		return;
	}
	NextBlock -= H; if (NextBlock > 0.f || Mine < 0 || Getaway != EGetaway::Running || Unseen > 6.f || Trail.Tired() || !(Heat >= 3 || bRoadblockExpected) || !Home.Ready() || Home.Busy()) return; NextBlock = 2.f;
	int K = Map.Of(LastSeen); float Run = 0.f; const float Direct = Home.Far(K); const int Start = K;
	for (int Q = 0; Q < 90; ++Q) {
		const int O = Home.To(K); if (O < 0 || O == K) return; const Pt A = Map.Best[size_t(K)], B = Map.Best[size_t(O)]; Run += A.Dist(B); K = O; if (Run < 42.f) continue; if (Run > 120.f) return; if (Map.Kind[size_t(K)] != 0 || B.Dist(Hideout) < 34.f || W.Sees(P, 1.6f, B, 1.3f)) continue;
		int L = -1; float S = 0.f; for (size_t G = 0; G < Legs.size(); ++G) if (Legs[G].bRoad) { const Pt D = Along(int(G), 0.f); const float U = Dot(B - Legs[G].P[0], D); if (U > 11.f && U < Legs[G].Long - 11.f && On(int(G), U).Dist(B) < 3.f) { L = int(G); S = U; } } if (L < 0) continue;
		const Pt Dir = Along(L, S), Mid = On(L, S) + LeftOf(Dir) * 1.9f, X = LeftOf(Dir); bool bClear = true; for (const Auto& C : Cars) if (!C.bGhost && !C.bSleep && std::fabs(Dot(C.At - Mid, Dir)) < 7.f && std::fabs(Dot(C.At - Mid, X)) < 6.f) bClear = false; if (!bClear) return;
		for (int Y = 0; Y < Map.NY; ++Y) for (int Z = 0; Z < Map.NX; ++Z) { const Pt R = Map.Best[size_t(Y * Map.NX + Z)] - Mid; if (std::fabs(Dot(R, Dir)) < 2.2f && std::fabs(Dot(R, X)) < 10.5f) Map.Shut[size_t(Y * Map.NX + Z)] = 1; }
		Flow Other; Other.Start(Map, Hideout); Other.Finish(Map); const float Round = Other.Far(Start); if (Map.Shut[size_t(Start)] || Round > Direct * 2.2f + 60.f) { std::fill(Map.Shut.begin(), Map.Shut.end(), uint8_t(0)); return; }
		// one squad car across the street and sawhorses beside it
		Auto Try; Try.Model = EAuto::Squad; const float Yaw = YawOf(X) + Rng.In(-0.2f, 0.2f), Place_ = Rng.Below(2) ? 1.2f : -1.2f; int I = Pursuers() < 4 && Fits(Try, Mid + X * Place_, Yaw) ? AddCar(EAuto::Squad, Mid + X * Place_, Yaw, EDriver::Police) : -1; if (I < 0) { std::fill(Map.Shut.begin(), Map.Shut.end(), uint8_t(0)); return; }
		Cars[size_t(I)].Role = ERole::Block; Cars[size_t(I)].bSiren = true; Home = Other; Block = Roadblock{}; Block.bUp = true; Block.At = Mid; Block.Across = X; Block.Left = 45.f; Block.Car = I;
		for (int H_ = 0; H_ < 3; ++H_) { const float U = Place_ > 0.f ? -2.4f - 1.7f * float(H_) : 2.4f + 1.7f * float(H_); Sawhorse& O2 = Block.Horse[Block.N++]; O2.At = Mid + X * U + Dir * Rng.In(-0.3f, 0.3f); O2.Yaw = YawOf(Dir) + Rng.In(-0.12f, 0.12f); }
		Say(EDriveCue::RoadblockSet, Cars[size_t(I)].Id, Mid); NextBlock = T.BlockEvery + 45.f; bRoadblockExpected = false; return;
	}
}

// ---------------------------------------------------------------- the law: who saw what, and how much they care
inline void Drive::Report(int L, Pt At) {
	if (Heat == 0) { NextDispatch = T.Dispatch * 0.4f; if (Mine < 0 || Cars[size_t(Mine)].By == EDriver::Player) { Known = std::max(Known, 0.7f); } }
	const int Was = Heat; Heat = std::min(4, std::max(L, Heat + (HeatAge > 10.f && L >= 2 ? 1 : 0))); if (Heat > Was) { HeatAge = 0.f; Say(EDriveCue::HeatUp, 0, At, float(Heat)); }
	Cool = 0.f; Trail.Top = Heat; LastSeen = At; LastV = Pace(); NextHunt = 0.f; bNewFace = false;
}
inline void Drive::Crime(ECrime C, Pt At) {
	const int L = Level_(C); const float Loud = C == ECrime::Gunfire ? 70.f : C == ECrime::RanOver || C == ECrime::RamPolice ? 22.f : 0.f; bool bLaw = C == ECrime::BigJob;
	for (Auto& O : Cars) if (!O.bGhost && O.Model == EAuto::Squad && O.By != EDriver::None && O.By != EDriver::Player && O.Health > 0.f && (O.At.Dist(At) < Loud * 0.7f || (O.At.Dist(At) < T.Sight * (Loud > 0.f || Dot(At - O.At, Ahead(O.Yaw)) > 0.f ? 0.6f : 0.25f) && W.Sees(O.At, 1.4f, At, 1.2f)))) { bLaw = true; if (O.By == EDriver::Traffic && bDispatch) { O.By = EDriver::Police; O.Halt = 0.f; Say(EDriveCue::SquadJoins, O.Id, O.At); } }
	int Seen = 0;
	for (Walker& P : People) {
		if (!P.bUsed || P.Want == EWant::Down || P.Want == EWant::Dive) continue; const float D = P.At.Dist(At); if (D > std::max(30.f, Loud)) continue;
		const bool bSaw = D < 30.f && (D < 5.f || Dot(P.Face, Norm(At - P.At)) > -0.2f) && W.Sees(P.At, 1.6f, At, 1.2f); if (!bSaw && D > Loud * (bRain ? 0.6f : 0.85f)) continue;
		if (P.Police()) { if (P.Want != EWant::Hunt && bDispatch) { P.Want = EWant::Hunt; P.Left = 20.f; P.WantAge = 0.f; Say(EDriveCue::Whistle, P.Id, P.At); } bLaw = true; continue; }
		P.bWitness = bSaw; P.Saw = C; P.Danger = At; ++Seen; const float R = Rng.Unit(); P.WantAge = 0.f; P.Pal = -1;
		if (bSaw && Calls < 2 && P.At.Dist(BoothBack) < 75.f && R < 0.45f) { P.Want = EWant::Call; P.Goal = BoothBack; P.Path = W.Path(P.At, BoothBack); P.Left = 7.f; ++Calls; Say(EDriveCue::PersonCalls, P.Id, P.At); }
		else if (L >= 2 || R > 0.8f) { P.Want = R < 0.75f ? EWant::Flee : EWant::Cower; P.Left = Rng.In(7.f, 13.f); if (Rng.Unit() < 0.4f) Say(EDriveCue::PersonScreams, P.Id, P.At); }
	}
	if (bLaw) { if (Heat > 0 && (C == ECrime::Gunfire || C == ECrime::RanOver || C == ECrime::RamPolice || C == ECrime::OfficerHurt)) Trail.Attack(C == ECrime::Gunfire || (C == ECrime::OfficerHurt && Mine < 0)); if (Heat > 0) Trail.Renew(); Known = 1.f; Unseen = 0.f; Report(L, At); Trail.KnowCar(*this); }
}
inline void Drive::Gunshot(Pt At, bool bMine) {
	Alarm(At, 38.f); for (Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.At.Dist(At) < 42.f && C.Mood == EMood::Calm) { const float R = Rng.Unit(); if (R < 0.6f) { C.Mood = EMood::Panic; C.MoodLeft = Rng.In(6.f, 12.f); C.Halt = 0.f; } else if (R < 0.85f) { C.Mood = EMood::Duck; C.MoodLeft = Rng.In(5.f, 10.f); } else if (Len(C.V) < 4.f && int(&C - Cars.data()) != TruckCar && C.Model != EAuto::Squad) { C.By = EDriver::None; if (const int I = Hire(Rng.Below(2) ? 7 : 8, W.Nearest(C.At + LeftOf(Ahead(C.Yaw)) * 1.5f)); I >= 0) { People[size_t(I)].Want = EWant::Flee; People[size_t(I)].Danger = At; People[size_t(I)].Left = 14.f; } Say(EDriveCue::CarDoor, C.Id, C.At); } }
	if (bMine) { Crime(ECrime::Gunfire, At); if (!Trail.bHeldFire && Trail.Trod > 0) { Trail.bHeldFire = true; Trail.HoldFire = 3.f; } }
}
inline int Drive::ShootAt(Pt From, Pt Dir, float Range, float Damage, bool bMine) {
	Dir = Norm(Dir); float Best = Range; int Hit = -1, Kind = 0;
	for (size_t K = 0; K < Cars.size(); ++K) { const Auto& C = Cars[K]; if (C.bGhost || int(K) == Mine) continue; const Pt F = Ahead(C.Yaw), R = From - C.At, O{Dot(R, F), Cross(F, R)}, D{Dot(Dir, F), Cross(F, Dir)}; float T0 = 0.f, T1 = Best; const float Lo[2] = {Def(C).Long, Def(C).Wide}, P[2] = {O.X, O.Y}, Q[2] = {D.X, D.Y}; bool bOk = true; for (int A = 0; A < 2; ++A) { if (std::fabs(Q[A]) < 1e-5f) { if (std::fabs(P[A]) > Lo[A]) bOk = false; continue; } float X = (-Lo[A] - P[A]) / Q[A], Y = (Lo[A] - P[A]) / Q[A]; if (X > Y) std::swap(X, Y); T0 = std::max(T0, X); T1 = std::min(T1, Y); } if (bOk && T0 < T1 && T0 < Best) { Best = T0; Hit = int(K); Kind = 1; } }
	for (size_t K = 0; K < People.size(); ++K) { const Walker& P = People[K]; if (!P.bUsed || P.Want == EWant::Down) continue; const Pt R = P.At - From; const float S = Dot(R, Dir); if (S > 0.f && S < Best && std::fabs(Cross(Dir, R)) < 0.28f) { Best = S; Hit = int(K); Kind = 2; } }
	if (Hit < 0 || W.Reach(From, 1.4f, From + Dir * Best, 1.1f) < 0.98f) return -1;
	if (Kind == 1) { Auto& C = Cars[size_t(Hit)]; const float Was = C.Health; C.Health = std::max(0.f, C.Health - Damage * 0.0011f / Tuned(C).Tough); Say(EDriveCue::CarHit, C.Id, From + Dir * Best, Damage); if (Was > 0.35f && C.Health <= 0.35f) Say(EDriveCue::CarSmokes, C.Id, C.At); if (Was > 0.f && C.Health <= 0.f) Say(EDriveCue::CarDead, C.Id, C.At); if (C.By == EDriver::Traffic) { C.Mood = EMood::Panic; C.MoodLeft = 10.f; } return C.Id; }
	Walker& P = People[size_t(Hit)]; if (P.Police() && (P.Wound += Damage) < 60.f) { P.V = Dir * 1.2f; if (P.Want == EWant::Aim) P.Left = std::max(P.Left, 0.35f); Say(EDriveCue::PersonHit, P.Id, P.At, Damage); if (bMine) Crime(ECrime::OfficerHurt, P.At); return 1000 + P.Id; } P.Wound = 0.f; P.Want = EWant::Down; P.Left = 25.f; P.V = Dir * 1.2f; Say(EDriveCue::PersonHit, P.Id, P.At, Damage); if (bMine) Crime(P.Police() ? ECrime::OfficerHurt : ECrime::RanOver, P.At); return 1000 + P.Id;
}
inline void Drive::StandDown() { Known = 0.f; bNewFace = false; Cool = 0.f; for (Walker& P : People) if (P.bUsed && P.Police() && (P.Want == EWant::Hunt || P.Want == EWant::Aim)) { const bool bCar = P.Car >= 0 && !Cars[size_t(P.Car)].bGhost && Cars[size_t(P.Car)].By == EDriver::Police && Cars[size_t(P.Car)].Health > 0.f; P.Want = bCar || (Getaway == EGetaway::Arrested && P.At.Dist(Spot()) < 4.f) ? EWant::Hunt : EWant::Walk; P.WantAge = 0.f; P.Path.clear(); if (!bCar) P.Car = -1; } } // whoever came by car goes back to it
inline void Drive::Release() { Getaway = EGetaway::None; Heat = 0; Unseen = 99.f; TooEarly = Boxed = Entering = 0.f; Thrown = 0; Carried = Sent = 0; StandDown(); }
// He is safe in the garage. Whoever stands in the gate sees him go in, but after ShutAfter he is out of their sight, or the night would never end.
inline void Drive::Take(int Who, Pt At) { Part(); Getaway = EGetaway::Arrested; Say(EDriveCue::Arrested, Who, At); Lose(1); Heat = 0; StandDown(); }
inline void Drive::Law() {
	HeatAge += H; const int Tick_ = int(Clock * 60.f + 0.5f); const Pt P = Spot(); const float Fast = Len(Pace()), Dark = bRain ? 0.86f : 1.f; bool bNow = false; float Close = 99.f; Indoors = W.Home(P) ? Indoors + H : 0.f;
	const bool bHiding = Mine >= 0 && Fast < 0.6f && !Cars[size_t(Mine)].bLamps, bOther = Trail.bOther && Mine >= 0; float Far = Indoors > T.ShutAfter || Trail.Hidden() ? 0.f : bHiding ? 13.f : T.Sight * Dark * (Mine >= 0 ? 1.f : 0.6f) * (Trail.Spent() ? 0.55f : Trail.Tired() ? 0.8f : 1.f); if (bOther) Far = std::min(Far, Pursuit::FaceSeen);
	if (Heat > 0) for (size_t K = 0; K < Cars.size(); ++K) { Auto& C = Cars[K]; if (C.bGhost || C.By != EDriver::Police || C.Health <= 0.f || C.Crew <= 0) continue; if (Trail.Over() && !Trail.Pinned()) C.Sees = 0.f; else if ((Tick_ + int(K) * 5) % 12 == 0) { const Pt R = P - C.At; const float D = Len(R), Reach_ = Dot(R, Ahead(C.Yaw)) > -0.3f * D ? Far : Far * 0.45f; C.Sees = D < Reach_ && W.Sees(C.At, 1.4f, P, 1.3f) ? 0.42f : 0.f; } C.Sees = std::max(0.f, C.Sees - H); if (C.Sees > 0.f) { bNow = true; Close = std::min(Close, C.At.Dist(P)); } } // an empty car sees nothing
	for (Walker& O : People) if (O.bUsed && O.Police() && O.Want != EWant::Down && !(Heat > 0 && Trail.Over() && !((O.Want == EWant::Hunt || O.Want == EWant::Aim) && Holds(O)))) {
		O.Notice = std::max(0.f, O.Notice - 0.25f * H); if ((Tick_ + O.Id * 7) % 12 != 0) { if (Heat > 0 && O.Fear > 0.28f && Far > 0.f) { bNow = true; Close = std::min(Close, O.At.Dist(P)); } continue; } const Pt R = P - O.At; const float D = Len(R); if (D > (Heat > 0 ? std::min(32.f, Far) : 32.f) || Far <= 0.f || (D > 4.f && Dot(Norm(R), O.Face) < 0.1f) || !W.Sees(O.At, 1.6f, P, Mine < 0 && D < 7.f ? 1.6f : 1.2f)) continue; // from near he sees the hat behind a car
		if (Heat > 0) { O.Fear = 0.5f; bNow = true; Close = std::min(Close, D); if (Known >= 1.f && bDispatch && (O.Want == EWant::Walk || O.Want == EWant::CheckIn || O.Want == EWant::Wait) && O.Car < 0) { O.Want = EWant::Hunt; O.WantAge = 0.f; O.Path.clear(); Say(EDriveCue::Whistle, O.Id, O.At); } } // a man on his beat who sees him does not stroll on
		else if (Mine < 0 && (Me.bMasked || Me.bGun) && bDispatch && O.Grace <= 0.f) { O.Notice += 0.2f * (Me.bMasked ? 2.2f : 1.2f) * (1.3f - D / 32.f); if (O.Notice > 1.f) { O.Notice = 0.f; Crime(ECrime::Mask, P); } }
	}
	if (bNow != bSeen) SeenHold += H; else SeenHold = 0.f; if (bNow || SeenHold > 0.45f) bSeen = bNow;
	if (Heat == 0) { bSeen = false; Unseen = 99.f; Cool = 0.f; NextRole -= H; if (NextRole <= 0.f) { NextRole = 0.5f; Roles(); } return; } // however it ended: nobody hunts any more
	if (bNow && Known < 1.f) { Known += H / (0.5f + Close * 0.09f) * (Fast > 13.f || (Mine >= 0 && Cars[size_t(Mine)].Impact > 1.f) || Me.bMasked ? 2.6f : 1.f) * (bNewFace ? 0.5f : 1.f); if (Known >= 1.f) { Known = 1.f; bNewFace = false; Trail.KnowCar(*this); Say(EDriveCue::SeenAgain, 0, P); NextRole = 0.f; } }
	else if (Known < 1.f) Known = std::max(0.f, Known - 0.06f * H);
	const float Was = Unseen; const bool bHit = bNow && Known >= 1.f; if (bHit) { if (Unseen > 3.f) { Say(EDriveCue::SeenAgain, 0, P); NextRole = 0.f; } Unseen = 0.f; LastSeen = P; LastV = Pace(); Trail.bDrove = Mine >= 0; if (Mine >= 0) Trail.KnowCar(*this); } else Unseen += H;
	Trail.Saw(*this, bHit, (1.f + (bNewFace ? 0.75f : 0.f) + (P.Dist(LastSeen) > T.Away ? 0.75f : 0.f)) * (Trail.Spent() ? 2.5f : Trail.Tired() ? 1.34f : 1.f)); // the further from where they saw him last, the less they know: speed pays
	if (Was <= 3.f && Unseen > 3.f) Say(EDriveCue::OutOfSight, 0, P);
	if (Heat == 0) return;
	NextTip -= H; if (Unseen > 4.f && NextTip <= 0.f && Heat >= 2 && Known >= 1.f && !bHiding && Far > 0.f && !Trail.Tired()) { NextTip = 0.7f; for (const Walker& O : People) if (O.bUsed && !O.Police() && O.Want != EWant::Flee && O.Want != EWant::Down && O.At.Dist(P) < 20.f && W.Sees(O.At, 1.6f, P, 1.2f)) { NextTip = Rng.In(6.f, 10.f); LastSeen = P; LastV = Pace(); NextHunt = 0.f; for (Auto& C : Cars) if (C.By == EDriver::Police && C.Role == ERole::Sweep) C.OnRole = 0.f; Say(EDriveCue::Tip, O.Id, O.At); break; } } // passers-by point the way
	NextHunt -= H; if (NextHunt <= 0.f && !Hunt.Busy() && !Cut.Busy()) { NextHunt = Unseen < 1.f ? 0.6f : 1.5f; const float Q = std::min(3.f, Unseen); Hunt.Aim(Map, LastSeen + LastV * Q); const Pt D = Norm(LastV); Pt G = LastSeen; const float Run = std::clamp(18.f + Len(LastV) * 2.6f, 20.f, 62.f); for (float S = Run; S > 6.f; S -= 6.f) { G = LastSeen + D * S; if (KindOf(G) == 0 && Flat.At(G) > 1.6f) break; } Cut.Aim(Map, G); }
	NextRole -= H; if (NextRole <= 0.f) { NextRole = 0.5f; Roles(); }
	// his partners lean out and answer: the more of them sit in the car, the faster
	NextCrew -= H; if (Mine >= 0 && Mates > 0 && NextCrew <= 0.f && Known >= 1.f) { NextCrew = 0.4f; float D = 26.f; Auto* O = nullptr; for (Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f && C.At.Dist(P) < D && W.Sees(P, 1.4f, C.At, 1.2f)) { D = C.At.Dist(P); O = &C; } if (O) { NextCrew = Rng.In(1.2f, 2.1f) * T.CrewPause[std::min(Mates, 3) - 1]; const bool bShot = Rng.Unit() < T.CrewHits - D * 0.006f; Say(EDriveCue::CrewFires, O->Id, O->At, bShot ? 1.f : 0.f); if (bShot) { const float Hp = O->Health; O->Health = std::max(0.f, O->Health - T.CrewHurt); Say(EDriveCue::CarHit, O->Id, O->At, T.CrewHurt); if (Hp > 0.f && O->Health <= 0.f) { Say(EDriveCue::CarDead, O->Id, O->At); O->Spin += Rng.In(-1.4f, 1.4f); NextDispatch = std::max(NextDispatch, T.Dispatch * 2.f); } } } }
	// stopped with a squad car beside us
	bool bBy = false; for (const Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f && C.At.Dist(P) < T.BoxNear && Len(C.V) < 5.f) bBy = true; for (const Walker& O : People) if (O.bUsed && O.Police() && O.Want == EWant::Hunt && O.At.Dist(P) < 4.f) bBy = true;
	const float Old = Boxed; if (Mine >= 0 && !W.Home(P) && Known >= 1.f && bBy && Fast < 1.3f) Boxed += H; else if (Mine >= 0 || !bBy || Known < 1.f) Boxed = Trail.Ring < 0.15f && Fast > 1.3f ? 0.f : std::max(0.f, Boxed - H * (Fast > 3.f ? 6.f : 1.5f)); if (Old < 1.5f && Boxed >= 1.5f) Say(EDriveCue::BoxedIn, 0, P, T.ForceOut - Boxed); if (Mine >= 0 && Boxed >= T.ForceOut) OutOfCar(true); // on foot beside them the clock waits: getting out and in again wins no time
	Trail.Squeeze(*this);
}
inline void Drive::Guard(Walker& P, Pt You) {
	const Walker* O = nullptr; for (const Walker& Q : People) if (&Q != &P && Q.bUsed && Q.Police() && Q.Id < P.Id && (Q.Want == EWant::Hunt || Q.Want == EWant::Aim) && Q.At.Dist(P.At) < 0.85f) O = &Q;
	if (O) for (const float K : {P.Id & 1 ? 1.f : -1.f, P.Id & 1 ? -1.f : 1.f}) { const Pt R = Norm(O->At - You), To = You + (R * 0.35f + LeftOf(R) * (0.94f * K)) * 1.1f; bool bFree = Flat.At(To) > 0.35f; for (const Auto& C : Cars) bFree &= C.bGhost || C.At.Dist(To) > 4.f || Gap(C, To) > 0.35f; if (!bFree) continue; Stroll(P, To, 1.8f); P.Face = Norm(P.Face + (Norm(You - P.At) - P.Face) * 0.2f); return; }
	if (const float D = P.At.Dist(You); D < 0.95f && D > 0.05f) { const Pt To = You + Norm(P.At - You) * 1.12f; if (Flat.At(To) > 0.35f) { Stroll(P, To, 0.9f); P.Face = Norm(You - P.At); return; } } // too near: a step back
	P.V = {}; P.Face = Norm(You - P.At);
}

// ---------------------------------------------------------------- the hunt as the player sees it
inline float Pursuit::Circle(const Drive& D) const { return std::min(90.f, 25.f + 1.5f * D.Unseen); }
inline void Pursuit::Saw(Drive& D, bool bHit, float Rate) { // one bar: it fills while nobody sees him, a glimpse costs a third of it, a long look all of it. Heat falls with it, step by step
	if (D.Heat > Top) Top = D.Heat;
	if (bHit || (Glance > 0.f && D.Unseen < 0.5f)) { Glance += Drive::H; if (Glance >= T.Glimpse && !Spent()) { D.Cool = 0.f; Top = D.Heat; } return; }
	if (Glance > 0.f) { if (Glance < T.Glimpse) D.Cool *= 0.667f; Glance = 0.f; }
	if (D.Unseen < 0.5f) return; D.Cool += Drive::H * Rate; const int To = std::max(0, int(std::ceil(float(Top) * (1.f - D.Cool / Need())))); while (D.Heat > To) { --D.Heat; D.HeatAge = 0.f; D.NextRole = 0.f; D.Say(EDriveCue::HeatDown, 0, D.Spot(), float(D.Heat)); } if (D.Heat == 0) { D.Cool = 0.f; for (Walker& O : D.People) if (O.bUsed && O.Police() && (O.Want == EWant::Hunt || O.Want == EWant::Aim || O.At.Dist(D.Spot()) < 40.f)) O.Grace = 45.f; D.StandDown(); }
}
inline void Pursuit::KnowCar(Drive& D) { if (D.Mine < 0) return; Auto& C = D.Cars[size_t(D.Mine)]; if (bOther) D.Say(EDriveCue::CarKnown, C.Id, C.At); bOther = false; C.bKnown = true; D.bPlatesKnown |= Drive::His(C); }
// Seen, police close by, and he does not get out of a circle of five metres: standing, rocking the car or walking round it are all the same. He hears it in time, and shooting wins three seconds, once.
inline void Pursuit::Squeeze(Drive& D) {
	const Pt P = D.Spot(); const Auto* C0 = nullptr; const Walker* O0 = nullptr; float Best = T.Near; if (D.Heat > 0 && D.Unseen < 1.f && D.Known >= 1.f && !D.W.Home(P)) { for (const Auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f && C.Crew > 0 && C.At.Dist(P) < Best) { Best = C.At.Dist(P); C0 = &C; } for (const Walker& O : D.People) if (O.bUsed && O.Police() && (O.Want == EWant::Hunt || O.Want == EWant::Aim) && O.At.Dist(P) < Best) { Best = O.At.Dist(P); O0 = &O; } }
	HoldFire = std::max(0.f, HoldFire - Drive::H); if (!C0 && !O0) { if ((Loose += Drive::H) > 1.5f && Trod > 0) { Trod = 0; Ring = 0.f; bWarned = bHeldFire = false; } return; } Loose = 0.f; if (HoldFire > 0.f || (TrodIn -= Drive::H) > 0.f) return; TrodIn = Every;
	if (Trod == Marks) { std::move(Trodden + 1, Trodden + Marks, Trodden); --Trod; } Trodden[Trod++] = P; Pt Lo = P, Hi = P; int N = 1; const float Wide = D.Mine >= 0 ? T.RoundCar : T.Round; for (int K = Trod - 1; K >= 0; --K) { const Pt Q = Trodden[K]; Lo = {std::min(Lo.X, Q.X), std::min(Lo.Y, Q.Y)}; Hi = {std::max(Hi.X, Q.X), std::max(Hi.Y, Q.Y)}; const Pt Mid = Blend(Lo, Hi, 0.5f); bool bA = true, bB = true; for (int I = K; I < Trod && (bA || bB); ++I) { bA &= Trodden[I].Dist(Mid) < Wide; bB &= Trodden[I].Dist(Q) < Wide; } if (bA || bB) N = Trod - K; } // how long ago he came into this circle
	const float For = float(N - 1) * Every; Ring = std::min(1.f, For / T.Hold); if (For < 1.f) bWarned = bHeldFire = false; if (For >= T.Warn && !bWarned) { bWarned = true; D.Say(EDriveCue::Surrounded, C0 ? C0->Id : O0->Id, P, T.Hold - For); }
	if (Ring < 1.f) return; Trod = 0; Ring = 0.f; bWarned = bHeldFire = false; if (D.Mine >= 0) D.OutOfCar(true); else D.Take(O0 ? O0->Id : C0->Id, O0 ? O0->At : C0->At);
}
inline void Pursuit::Leave(Drive& D) { // out of a piece at its open end, not through its front
	if (NookAt < 0 || D.Mine >= 0 || !NookOf(NookAt).bPiece || D.Me.At.Dist({NookOf(NookAt).X, NookOf(NookAt).Y}) > 0.6f) return; D.LeaveFrom = D.Me.At; D.Me.At = D.W.Nearest({NookOf(NookAt).DoorX(), NookOf(NookAt).DoorY()}); D.Me.Speed = 0.f; D.Leaving = 0.4f;
}
// Thirteen places take one man in, and the counter of the Comet when a share of it is his. Not while they see him, and not at once afterwards. The game holds him there; an officer who looks for three seconds has him.
inline bool Pursuit::Before(const Drive& D) const { if (Hide != EHide::Near && Hide != EHide::GoingIn) return false; const int C = D.CarNear(D.Me.At); return C < 0 || (NookAt >= 0 && !D.bSeen && D.Unseen >= Calm && D.Me.At.Dist({NookOf(NookAt).X, NookOf(NookAt).Y}) < D.Gap(D.Cars[size_t(C)], D.Me.At) + 0.6f); }
inline void Pursuit::Hiding(Drive& D) {
	const Pt P = D.Me.At; const bool bWas = Hidden(); const auto Out = [&](EDriveCue C, float V) { if (bWas) { D.Say(C, NookAt, P, V); Leave(D); } Hide = EHide::None; NookAt = -1; HideFor = Check = 0.f; }; if (D.Mine >= 0) { Out(EDriveCue::HideOut, 0.f); return; } NextShun = std::max(0.f, NextShun - Drive::H);
	if (!bWas) { NookAt = -1; float Near = 12.f; for (int K = 0; K < NookCount + int(D.bCafe); ++K) if (const float R = P.Dist({NookOf(K).X, NookOf(K).Y}); R < Near) { Near = R; NookAt = K; } if (NookAt < 0 || Near > NookReach) { Hide = EHide::None; HideFor = 0.f; return; }
		if (Hide != EHide::GoingIn) Hide = EHide::Near; if (!D.Me.bUse || !Before(D)) { Hide = EHide::Near; HideFor = 0.f; return; } if (D.bSeen || D.Unseen < Calm) { Hide = EHide::Near; HideFor = 0.f; if (NextShun <= 0.f) { NextShun = 3.f; D.Say(EDriveCue::NotWhileSeen, 0, P, Calm - std::min(Calm, D.Unseen)); } return; }
		Hide = EHide::GoingIn; if ((HideFor += Drive::H) < GoIn) return; Hide = EHide::In; Check = 0.f; bFresh = false; D.LeaveFrom = P; D.Me.At = {NookOf(NookAt).X, NookOf(NookAt).Y}; D.Me.Speed = 0.f; D.Leaving = 0.4f; D.Say(EDriveCue::HideIn, NookAt, D.Me.At); return; }
	if (!D.Me.bUse) bFresh = true; else if (bFresh || P.Dist({NookOf(NookAt).X, NookOf(NookAt).Y}) > 2.5f) { Out(EDriveCue::HideOut, D.Unseen); return; }
	Walker* By = nullptr; for (Walker& O : D.People) if (O.bUsed && O.Police() && O.Want != EWant::Down && O.At.Dist(P) < Beside && D.W.Sees(O.At, 1.75f, {NookOf(NookAt).LookX(), NookOf(NookAt).LookY()}, 1.5f)) By = &O; // he looks over the crates, not through a wall
	if (!By) { Check = std::max(0.f, Check - 2.f * Drive::H); if (Check <= 0.f) Hide = EHide::In; return; } if (Hide != EHide::Checked) { Hide = EHide::Checked; D.Say(EDriveCue::HideChecked, By->Id, P, Find); }
	if ((Check += Drive::H / Find) < 1.f) return; By->Want = EWant::Hunt; By->Fear = 0.5f; D.Known = 1.f; D.bNewFace = false; D.Unseen = 0.f; D.LastSeen = P; D.LastV = {}; D.NextHunt = 0.f; bDrove = false; Out(EDriveCue::HideFound, 0.f);
}
inline void Pursuit::Lamps(Drive& D) { // foot off the gas in an alley or a yard while nobody looks: he turns engine and lamps off, and is hard to see. The gas turns them on again
	if (D.Mine < 0) { bDark = false; Dark = 0.f; return; } Auto& C = D.Cars[size_t(D.Mine)]; const bool bGo = std::fabs(D.Wheel.Throttle) > 0.05f; if (bDark) { if (!bGo && D.Heat > 0) return; bDark = false; C.bLamps = true; D.Say(EDriveCue::EngineStart, C.Id, C.At); return; }
	Dark = !bGo && C.Surface == 2 && Len(C.V) < 0.5f && D.Unseen > 1.f && D.Heat > 0 ? Dark + Drive::H : 0.f; if (Dark > 0.8f) { Dark = 0.f; bDark = true; C.bLamps = false; D.Say(EDriveCue::EngineStop, C.Id, C.At); }
}
inline void Pursuit::Step(Drive& D) {
	Lamps(D); if (D.Heat <= 0) { if (Stage != EHunt::None) { if (Hidden()) { D.Say(EDriveCue::HideOut, NookAt, D.Spot()); Leave(D); } D.Shook(); D.Say(EDriveCue::HuntOver, 0, D.Spot(), Age); Fresh(); } return; }
	Length += Drive::H; Age += Drive::H; Seize = std::max(0.f, Seize - Drive::H); FuryFor = std::max(0.f, FuryFor - Drive::H); NextGo = std::max(0.f, NextGo - Drive::H); Hiding(D); const float U = D.Unseen, Close = Show(D).Close; const EHunt Now = D.Known >= 1.f && U < 1.5f ? EHunt::Chase : Close > 0.75f ? EHunt::GiveUp : U < 5.f ? EHunt::Lost : EHunt::Search;
	if (Now != Stage) { Stage = Now; D.Say(EDriveCue::HuntStage, int(Stage), D.LastSeen, Close); if (Stage == EHunt::Chase) bNear = false; else if (Stage == EHunt::GiveUp && !bNear) { bNear = true; D.Say(EDriveCue::NearlyFree, 0, D.Spot(), Show(D).LostIn); } }
}
inline HuntShow Pursuit::Show(const Drive& D) const {
	HuntShow S; if (D.Heat <= 0) return S; const float All = Need(), Rate = (1.f + (D.bNewFace ? 0.75f : 0.f) + (D.Spot().Dist(D.LastSeen) > D.T.Away ? 0.75f : 0.f)) * (Spent() ? 2.5f : Tired() ? 1.34f : 1.f); S.Stage = float(int(Stage)); S.Close = std::clamp(D.Cool / All, 0.f, 1.f); S.LostIn = std::max(0.f, All - D.Cool) / Rate;
	if (Stage != EHunt::Chase && Stage != EHunt::None) { S.SearchX = D.LastSeen.X; S.SearchY = D.LastSeen.Y; S.SearchR = Circle(D); S.Searchers = float(D.Searchers()); }
	S.Hide = Hide == EHide::Near && !Before(D) ? 0.f : float(int(Hide)); if (NookAt >= 0) { S.HideX = NookOf(NookAt).X; S.HideY = NookOf(NookAt).Y; } S.HideIn = Hidden() ? 1.f : std::min(1.f, HideFor / GoIn); S.HideCheck = Check; S.KnowsCar = D.Mine >= 0 && D.Cars[size_t(D.Mine)].bKnown; S.KnowsFace = !D.bNewFace; S.Ring = Ring; S.Length = Age; return S;
}
// Where an officer on foot looks next: every third time or so into a hiding place of the neighbourhood, whether he is in there or not, else a corner of the circle. Nobody tells him more than where he was last seen.
inline void Drive::Seek(Walker& P) {
	const float R = Trail.Circle(*this); P.Eyes = 0.f; P.Path.clear(); P.bNoWay = false; P.NextPath = 0.f; P.Stuck = 0.f; int Pick_ = -1; if (Rng.Unit() < 0.4f) { float Best = 34.f; for (int K = 0; K < NookCount; ++K) { const Pt N{Nooks[K].X, Nooks[K].Y}; if (K == P.NookWas || N.Dist(LastSeen) > R) continue; if (const float D = N.Dist(P.At) * Rng.In(0.7f, 1.3f); D < Best) { Best = D; Pick_ = K; } } }
	P.NookWas = Pick_; if (Pick_ >= 0) { const Pt N{Nooks[Pick_].X, Nooks[Pick_].Y}; Pt To = N; float Top = -1.f; for (int K = 0; K < 8; ++K) { const Pt Q = N + Ahead(float(K) * 0.785f) * 1.7f; if (Flat.At(Q) < 0.35f || !W.Sees(Q, 1.75f, {Nooks[Pick_].LookX(), Nooks[Pick_].LookY()}, 1.5f)) continue; const float V = Flat.At(Q) - 0.03f * Q.Dist(P.At); if (V > Top || To.Dist(N) < 0.1f) { Top = V; To = Q; } } P.Goal = To; P.bSeek = true; return; }
	for (int K = 0; K < 6; ++K) { const Pt Q = W.Nearest(LastSeen + Ahead(Rng.In(-3.1416f, 3.1416f)) * (R * std::sqrt(Rng.Unit()))); if (Q.Dist(LastSeen) > R + 3.f || Q.Dist(P.At) < 6.f || Q.Dist(P.At) > 34.f || KindOf(Q) == 0 || W.Home(Q) || W.Inside(Q)) continue; P.Goal = Q; P.bSeek = true; return; }
	P.Goal = P.At; P.bSeek = true; // nothing near: he looks round where he stands
}

} // namespace nr
