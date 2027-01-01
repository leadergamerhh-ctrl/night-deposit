// People of phase 4, step 3, the part without Unreal in it: the three buyers, somebody who doubts him, and the officers of a hot street. Used by nrp::Bodies::Gather. Data: NRTownCity.h
#pragma once
#include "Game/NRGameState.h"
#include "Game/NRPeopleAct.h"
#include "Game/NRPeopleLook.h"
#include "Game/NRPeopleRooms.h"
#include "Game/NRTownCity.h"
#include <algorithm>
#include <map>
#include <vector>

namespace nrp {

struct City {
	static constexpr int Doubter = 923, FirstBeat = 925;
	int Asked = -1, Stage = -1; float Age = 0.f, X = 0.f, Y = 0.f, Yaw0 = 0.f, Yaw = 0.f, BeatT = 0.f, Act = 0.f;
	static float To(float X, float Y, float TX, float TY) { return std::atan2(-(TX - X), TY - Y); } // the yaw that looks there

	template <class Add_, class Sit_> void Step(const nrg::Moment& M, Add_&& Add, Sit_&& Sit) { nrt::Doubted.clear(); Doubts_(M, Add); Buyers(M, Add, [&](const nrg::Person& P, float Fright) { Sit(P, SitAt{ESit::Bench, .47f, .62f, 0.f, 0.f, Fright, false}); }); Beats(M, Add); Chances_(M, Add, Sit); Evening(M, Add); }

private:
	/** The small scenes of chance (point 13): who stands where. Cars, crate, purse and light: ANRTown::ShowChance. */
	template <class Add_, class Sit_> void Chances_(const nrg::Moment& M, Add_&& Add, Sit_&& Sit) {
		nrt::Scene& Q = nrt::Chanced; if (!Q.On()) return; Q.T += M.WorldDt; const nr::EChance E = nr::EChance(Q.Who); const nr::Pt F = Q.Face, R{F.Y, -F.X}; if (std::hypot(M.S.X - Q.At.X, M.S.Y - Q.At.Y) > 90.f) return;
		const auto Put = [&](int K, nr::Pt At, float Yaw, int Act, nr::EPose Pose = nr::EPose::Stand) { nrg::Person P; P.Id = FirstScene + K; P.Kind = K == 0 ? nr::EKind::Woman : nr::EKind::Man; P.X = At.X; P.Y = At.Y; P.Z = M.World.Ground(At.X, At.Y); P.Yaw = Yaw; P.PoseTime = Q.T; P.Flags = Act * Mover::Plays; P.Pose = Pose; if (M.S.Masked > 0.f && M.S.Gun >= 0.f && std::hypot(M.S.X - At.X, M.S.Y - At.Y) < 8.f) { P.Flags = 0; P.Pose = nr::EPose::HandsUp; } return P; };
		const float Way = To(0.f, 0.f, F.X, F.Y), Me = To(Q.At.X, Q.At.Y, M.S.X, M.S.Y);
		switch (E) {
		case nr::EChance::LostPurse: Add(Put(0, Q.At, Q.Choice == 0 ? Me : Way, 0)); break;
		case nr::EChance::Stalled: if (Q.Choice == 0) { nrg::Person P = Put(1, Q.At + F * (Q.Roll() - 3.52f) + R * .30f, Way, 7, Q.Roll() > 0.f && Q.Rolls() ? nr::EPose::Walk : nr::EPose::Stand); P.Speed = Q.Rolls() ? nrt::Scene::Pace : 0.f; Add(P); } else Add(Put(1, Q.At + F * 2.5f + R * 1.45f, Me + .15f, 1)); break;
		case nr::EChance::Bump: { const nr::Pt A = Q.At + F * 1.6f - R * 1.75f, B = A + F * 1.35f; Add(Put(2, A, To(A.X, A.Y, B.X, B.Y), 3)); Add(Put(3, B, To(B.X, B.Y, A.X, A.Y), 3)); break; }
		case nr::EChance::LostSailor: { nr::Pt Post = Q.At; float Near = 7.f; for (const auto& B : nr::district::Boxes) if (B.HX > .15f && B.HX < .22f && std::fabs(B.HY - B.HX) < .01f && B.Z1 > 3.2f && B.Z1 < 4.f) /* a lamp or a traffic light */ if (const float D = Q.At.Dist({B.X, B.Y}); D < Near) { Near = D; Post = {B.X, B.Y}; }
			Mover::PostX = Post.X; Mover::PostY = Post.Y; Add(Put(4, Post - F * .40f + R * .10f, Way, Near < 7.f ? 2 : 0)); break; }
		case nr::EChance::WrongMan: Add(Put(5, Q.At, Q.Choice == 0 ? Me : Way, Q.Choice == 0 ? 5 : 4)); break;
		case nr::EChance::TowTruck: Add(Put(6, Q.At + F * 2.95f - R * .62f, To(0.f, 0.f, R.X, R.Y) + .25f, 0, nr::EPose::Use)); break;
		case nr::EChance::Headlines: Add(Put(7, Q.At, Me, 6)); break;
		case nr::EChance::CoffeeForLaw: { const CafeSeat& S = CafeSeats[4]; nrg::Person P = Put(8, {CafeX + S.X, CafeY + S.Y}, 0.f, 0); P.Kind = nr::EKind::Patrolman; P.Z = CafeFloor; Sit(P, SitAt{ESit::Stool, S.Top, S.Board, S.X - S.CupX, S.Y - S.CupY, P.Pose == nr::EPose::HandsUp ? 1.f : 0.f, false}); break; }
		default: break; }
	}
	/** The living street (point 14), only to look at and to measure until the rules have nr::LiveStreet: pairs on both pavements who stop at lit windows, and groups who come out of a door and go their ways. */
	struct Couple { bool bUsed = false; int Number = 0, Side = 0, Stop = -1, Door = -1, Count = 2; float X = 0.f, Dir = 1.f, Pace = 1.2f, Wait = 0.f, Out = 0.f, Age = 0.f; };
	std::vector<Couple> Couples; int Born = 0; float NextOut = 3.f;
	template <class Add_> void Evening(const nrg::Moment& M, Add_&& Add) {
		using L = nr::LiveStreet; if (nrt::TryCrowd <= 0) { Couples.clear(); return; } const float Dt = M.WorldDt; if (std::hypot(M.S.X - 12.f, M.S.Y + 10.f) > 80.f) return;
		const auto Chance = [&](int N, int K) { return float(Mixed_(unsigned(N) * 131u + unsigned(K) * 977u) % 1000u) / 1000.f; }; int There = 0; for (const Couple& C : Couples) There += C.Count;
		const auto Fresh = [&](bool bAnywhere) { Couple C; C.bUsed = true; C.Number = Born++; C.Side = C.Number & 1; C.Dir = Chance(C.Number, 1) < .5f ? -1.f : 1.f; C.Pace = 1.05f + .30f * Chance(C.Number, 2); C.X = bAnywhere ? L::X0 + (L::X1 - L::X0) * Chance(C.Number, 3) : C.Dir > 0.f ? L::X0 : L::X1; return C; };
		const bool bFirst = Couples.empty(); while (There + 2 <= nrt::TryCrowd) { Couples.push_back(Fresh(bFirst)); There += 2; }
		if ((NextOut -= Dt) <= 0.f) { NextOut = 18.f; const int N = Born++; Couple C; C.bUsed = true; C.Number = N; C.Door = N % 3; C.Side = 0; C.Count = 2 + int(Chance(N, 4) * 2.99f); C.X = L::Doors[C.Door].X; C.Dir = Chance(N, 1) < .5f ? -1.f : 1.f; C.Pace = 1.2f; if (There + C.Count > nrt::TryCrowd) for (size_t I = 0; I < Couples.size(); ++I) if (Couples[I].Door < 0 && std::hypot(Couples[I].X - M.S.X, 0.f) > 14.f) { Couples.erase(Couples.begin() + long(I)); break; } Couples.push_back(C); } // somebody far away makes room
		for (Couple& C : Couples) { C.Age += Dt; const float WallY = C.Side ? -18.9f : -1.5f, LaneY = C.Side ? -18.15f : -2.15f, In = C.Side ? -1.f : 1.f;
			if (C.Door >= 0 && C.Out < 1.f) C.Out = std::min(1.f, C.Out + Dt * .55f); else if (C.Wait > 0.f) { if ((C.Wait -= Dt) <= 0.f) C.Wait = 0.f; }
			else { const float Was = C.X; C.X += C.Dir * C.Pace * Dt; for (int K = 0; K < int(std::size(L::Windows)); ++K) if (const nr::Pt W = L::Windows[K]; (W.Y < -10.f) == (C.Side == 1) && (Was - W.X) * (C.X - W.X) <= 0.f && K != C.Stop && Chance(C.Number, 20 + K) < .55f) { C.Stop = K; C.Wait = 5.f + 7.f * Chance(C.Number, 40 + K); } }
			const float Turn = C.Wait > 0.f ? std::min(1.f, std::min(C.Wait, 12.f)) : 0.f; (void)Turn;
			for (int I = 0; I < C.Count; ++I) { nrg::Person P; P.bWalker = true; P.Id = 3000 + C.Number * 4 % 4000 + I; P.Kind = (C.Number + I) % 2 ? nr::EKind::Woman : nr::EKind::Man; P.Look = C.Number * 3 + I * 5; const float Lane = (float(I % 2) - .5f) * .74f, Behind = float(I / 2) * .95f; const bool bStops = C.Wait > 0.f;
				if (C.Door >= 0 && C.Out < 1.f) { const nr::Pt D = L::Doors[C.Door]; const float K = Clamp(C.Out * 1.5f - .25f * float(I), 0.f, 1.f); P.X = D.X + Lane * K; P.Y = D.Y + (LaneY - D.Y) * K; P.Yaw = Pi; if (K <= 0.f) continue; P.Pose = K < 1.f ? nr::EPose::Walk : nr::EPose::Stand; P.Speed = K < 1.f ? 1.0f : 0.f; }
				else if (bStops) { const nr::Pt W = L::Windows[C.Stop]; P.X = W.X + (float(I) - .5f * float(C.Count - 1)) * .72f; P.Y = WallY - In * (.55f + .06f * float(I)); P.Yaw = (C.Side ? Pi : 0.f) + (I ? .22f : -.22f); P.Pose = nr::EPose::Stand; }
				else { P.X = C.X - C.Dir * Behind; P.Y = LaneY + Lane; P.Yaw = C.Dir > 0.f ? -Pi * .5f : Pi * .5f; P.Pose = nr::EPose::Walk; P.Speed = C.Pace; }
				Eased& E = Walks[P.Id]; if (!E.bKnown || std::hypot(E.X - P.X, E.Y - P.Y) > 4.f) E = {true, P.X, P.Y, P.Yaw}; const float DX = P.X - E.X, DY = P.Y - E.Y, D = std::hypot(DX, DY), Go = std::min(D, 1.55f * Dt); if (D > .001f) { E.X += DX / D * Go; E.Y += DY / D * Go; } // he walks to where he should be and does not jump
				const bool bGoes = Dt > 0.f ? D > .05f : P.Pose == nr::EPose::Walk; const float Aim = bGoes ? To(0.f, 0.f, DX, DY) : P.Yaw; E.Yaw += std::remainder(Aim - E.Yaw, 2.f * Pi) * Ease(6.f, Dt); P.X = E.X; P.Y = E.Y; P.Yaw = E.Yaw; if (!bStops || bGoes) { P.Pose = bGoes ? nr::EPose::Walk : nr::EPose::Stand; P.Speed = bGoes ? std::max(.6f, Dt > 0.f ? Go / Dt : C.Pace) : 0.f; }
				P.Z = M.World.Ground(P.X, P.Y); P.PoseTime = C.Age; if (std::fmod(C.Age + float(C.Number), 9.f) < 4.5f == (I == 0)) P.Flags |= bStops || C.Count > 2 ? nr::FlagSpeaking : 0; Add(P); } }
		Couples.erase(std::remove_if(Couples.begin(), Couples.end(), [](const Couple& C) { return C.X < L::X0 - 1.f || C.X > L::X1 + 1.f; }), Couples.end()); if (Walks.size() > 400) Walks.clear();
	}
	struct Eased { bool bKnown = false; float X = 0.f, Y = 0.f, Yaw = 0.f; }; std::map<int, Eased> Walks;
	/** nr.Doubt: one person 3.4 m before him. 0 looks at the houses, 1 the head turns, 2 the body too, 3 he comes: a man one step, an officer after him with a hand at the belt. */
	template <class Add_> void Doubts_(const nrg::Moment& M, Add_&& Add) {
		if (nrt::TryDoubt < 0) { Asked = -1; return; } const nr::Pt F = nr::Heading(M.S.Yaw); const bool bLaw = nrt::TryDoubtWho > 0;
		if (Asked != nrt::DoubtAsked) { if (Asked < 0 || nrt::TryDoubt == 0) { X = M.S.X + F.X * 3.4f + F.Y * .35f; Y = M.S.Y + F.Y * 3.4f - F.X * .35f; Yaw0 = Yaw = M.S.Yaw + 1.75f; } Asked = nrt::DoubtAsked; } if (Stage != nrt::TryDoubt) { Stage = nrt::TryDoubt; Age = 0.f; } Age += M.WorldDt;
		const float At = To(X, Y, M.S.X, M.S.Y), Far = std::hypot(M.S.X - X, M.S.Y - Y); const float Want = Stage >= 2 ? At : Yaw0; Yaw += std::remainder(Want - Yaw, 6.28319f) * Ease(4.5f, M.WorldDt);
		nrg::Person P; P.Id = Doubter + (bLaw ? 1 : 0); P.Kind = bLaw ? nr::EKind::Patrolman : nr::EKind::Man; P.Look = 2; P.PoseTime = Age; P.Flags = Stage * Mover::Doubts; float Go = 0.f;
		if (Stage == 3) { if (bLaw) { P.Flags |= Mover::AtBelt; if (Age > nr::Stare::Stand && Far > 2.4f) Go = nr::Stare::Pace; } else if (Age > .15f && Age < .80f && Far > 1.3f) Go = 1.15f; }
		if (Go > 0.f) { const nr::Pt H = nr::Heading(At); X += H.X * Go * M.WorldDt; Y += H.Y * Go * M.WorldDt; P.Pose = nr::EPose::Walk; P.Speed = Go; }
		P.X = X; P.Y = Y; P.Z = M.World.Ground(X, Y); P.Yaw = Yaw; Add(P); nrt::Doubted.push_back({X, Y, P.Z + 2.06f, Stage == 0 ? 0.f : Stage == 1 ? .3f : Stage == 2 ? .5f : 1.f});
	}
	/** The three buyers at their hours. They look at whoever stands before them. Without rules each goes through what he can do, three seconds each. */
	template <class Add_, class Sit_> void Buyers(const nrg::Moment& M, Add_&& Add, Sit_&& Sit) {
		if (nrt::TryBuyer < 0 && !(M.World.Rules() && M.World.Rules()->W.Free({26.4f, -23.f}))) return; /* the map has the rooms of step 3 */ Act += M.WorldDt;
		for (int K = 0; K < 3; ++K) if (nrt::BuyerThere(K, M.Game.Day.Hour)) { const nrt::BuyerSpot& Q = nrt::BuyerSpots[K]; const float DX = M.S.X - Q.X, DY = M.S.Y - Q.Y, D = std::hypot(DX, DY); if (D > 60.f) continue;
			const int Does = nrt::TryBuyer >= 0 ? nrt::TryBuyerDoes >= 0 ? nrt::TryBuyerDoes : int(Act / 3.f) % 5 : 0; nrg::Person P; P.Id = FirstBuyer + K; P.Kind = K ? nr::EKind::Man : nr::EKind::Woman; P.Look = K; P.X = Q.X; P.Y = Q.Y; P.Z = M.World.Ground(Q.X, Q.Y); P.Yaw = Q.Yaw; P.PoseTime = M.Game.Day.Hour; P.Flags = (Does + 1) * Mover::Deals;
			const float Turn = D < 5.f ? std::remainder(std::atan2(-DX, DY) - Q.Yaw, 6.28319f) : 0.f; if (M.S.Masked > 0.f && M.S.Gun >= 0.f && D < 8.f) { P.Flags = 0; P.Pose = nr::EPose::HandsUp; }
			if (Q.bSits) { P.Aim = Turn / Deg; Sit(P, P.Pose == nr::EPose::HandsUp ? 1.f : 0.f); } else { P.Yaw += Clamp(Turn, -1.1f, 1.1f); Add(P); } }
	}
	/** One more officer on a warm street, two side by side on a hot one: where the rules will have them, nr::HotStreets::BeatAt. */
	template <class Add_> void Beats(const nrg::Moment& M, Add_&& Add) {
		const int S = nrt::HotNear(M.S.X, M.S.Y, nr::EBand::Warm); if (S < 0) return; BeatT += M.WorldDt; const bool bPair = nrt::Hot.RuleOf(S).bPair;
		for (int K = 0; K < (bPair ? 2 : 1); ++K) { const nr::BeatPost Q = nr::HotStreets::BeatAt(S, BeatT, K == 1); nrg::Person P; P.Id = FirstBeat + K; P.Kind = nr::EKind::Patrolman; P.Look = K * 3; P.X = Q.At.X; P.Y = Q.At.Y; P.Z = M.World.Ground(P.X, P.Y); P.Yaw = To(0.f, 0.f, Q.Face.X, Q.Face.Y); P.PoseTime = BeatT; P.Pose = Q.bStands ? nr::EPose::Stand : nr::EPose::Walk; P.Speed = Q.bStands ? 0.f : nr::HotStreets::Step;
			if (!bPair || K == 0 || !Q.bStands) { Add(P); continue; } P.Flags = nr::FlagSpeaking; P.Yaw += .5f; Add(P); } // the second one says something to the first
	}
};

} // namespace nrp
