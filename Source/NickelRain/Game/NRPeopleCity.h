// People of phase 4, step 3, the part without Unreal in it: the three buyers, somebody who doubts him, and the officers of a hot street. Used by nrp::Bodies::Gather. Data: NRTownCity.h
#pragma once
#include "Game/NRGameState.h"
#include "Game/NRPeopleAct.h"
#include "Game/NRPeopleLook.h"
#include "Game/NRTownCity.h"

namespace nrp {

struct City {
	static constexpr int Doubter = 923, FirstBeat = 925;
	int Asked = -1, Stage = -1; float Age = 0.f, X = 0.f, Y = 0.f, Yaw0 = 0.f, Yaw = 0.f, BeatT = 0.f, Act = 0.f;
	static float To(float X, float Y, float TX, float TY) { return std::atan2(-(TX - X), TY - Y); } // the yaw that looks there

	template <class Add_, class Sit_> void Step(const nrg::Moment& M, Add_&& Add, Sit_&& Sit) { nrt::Doubted.clear(); Doubts_(M, Add); Buyers(M, Add, Sit); Beats(M, Add); }

private:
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
