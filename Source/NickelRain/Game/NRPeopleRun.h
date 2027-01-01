// The car is lost: his partners jump out and run their own ways home with the bags. The rules only tell that it happens and how many bags they take; where they run is for the picture alone.
#pragma once
#include "Game/NRGameFlow.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace nrp {

class Runaways {
public:
	struct One { nrg::Person P; nr::Pt At; float Wait = 0.f, Age = 0.f, Goal = 0.f, Stuck = 0.f, Hidden = 0.f, Swerve = 0.f; };
	static constexpr int FirstId = 980; static constexpr float Pace = 5.7f, Longest = 16.f;
	std::vector<One> All; int Test = 0, TestBags = 0; bool bGone = false; // bGone: nobody sits in that car any more
	void Clear() { All.clear(); bGone = false; }

	void Step(const nrg::Moment& M) {
		const nr::Job* J = M.World.Rules(); if (!J) { Clear(); return; }
		for (const nrg::Event& E : M.Events) { if (E.Is(nrg::EOwn::Begin)) Clear(); else if (E.Is(nr::EDriveCue::CrewRuns)) { bGone = true; Start(M, *J, E.Who, int(E.Value + .5f), {E.X, E.Y}); } }
		if (Test > 0) { Start(M, *J, Test, TestBags, {M.S.X, M.S.Y}); Test = 0; }
		const float Dt = std::min(M.WorldDt, .1f); if (Dt <= 0.f) return;
		for (One& O : All) Run(M, *J, O, Dt);
		std::erase_if(All, [](const One& O) { return O.Age > Longest || (O.Age > 2.5f && O.Hidden > .6f); });
	}

private:
	static float Off(float A) { return std::remainder(A, 6.28319f); }
	static nr::Pt Turned(float A) { return nr::Heading(A); }
	// how far he could run that way, in metres: walls, parked things and cars
	static float Way(const nrg::Moment& M, const nr::Job& J, nr::Pt At, float A, float Far) {
		const nr::Pt F = Turned(A); float D = 0.f; while (D < Far && J.W.Free(At + F * (D + .5f), .34f)) D += .5f;
		for (const nrg::CarPic& C : M.S.Cars) { const float X = C.X - At.X, Y = C.Y - At.Y, T = X * F.X + Y * F.Y; if (T > 0.f && T - 1.7f < D && std::fabs(X * F.Y - Y * F.X) < 1.6f) D = std::max(0.f, T - 1.7f); }
		return D;
	}
	void Start(const nrg::Moment& M, const nr::Job& J, int Who, int Bags, nr::Pt By) {
		All.clear(); const nrg::CarPic* C = nullptr; float Best = 9.f; for (const nrg::CarPic& Q : M.S.Cars) if (const float D = std::hypot(Q.X - By.X, Q.Y - By.Y) - (Q.Has(nrg::CarMine) ? 4.f : 0.f); D < Best && Q.By != nr::EDriver::Police) { Best = D; C = &Q; }
		const nr::Pt Mid = C ? nr::Pt{C->X, C->Y} : By; const float Yaw = C ? C->Yaw : M.S.Yaw; const nr::Pt F = Turned(Yaw), L{-F.Y, F.X}; std::vector<float> Taken; const int N = std::clamp(Who, 0, 3);
		for (int I = 0, K = 0; I < 3 && K < N; ++I) { // the one beside him gets out on the right, the two behind on both sides
			if (N < 3 && J.Crew[size_t(I)].Task != nr::EMate::InCar && I < 3 - (N - K)) continue;
			static constexpr float Ahead[] = {.15f, -.75f, -.75f}, Left[] = {-1.25f, 1.25f, -1.25f}; One O; O.At = J.W.Nearest(Mid + F * Ahead[I] + L * Left[I]); O.Wait = .15f + .42f * float(K);
			float Score = -1e9f; for (int A = 0; A < 24; ++A) { const float Q = Yaw + .2618f * float(A); float V = std::min(Way(M, J, O.At, Q, 22.f), 22.f); for (const float T : Taken) V -= 14.f * std::max(0.f, 1.f - std::fabs(Off(Q - T)) / 1.2f); /* each his own way */
				for (const nrg::CarPic& Car : M.S.Cars) if (Car.By == nr::EDriver::Police) { const float X = Car.X - O.At.X, Y = Car.Y - O.At.Y, D = std::max(1.f, std::hypot(X, Y)); if (D < 30.f) V -= 10.f * std::max(0.f, (X * Turned(Q).X + Y * Turned(Q).Y) / D); } if (V > Score) { Score = V; O.Goal = Q; } }
			Taken.push_back(O.Goal); O.P.Id = FirstId + I; O.P.Kind = nr::EKind(int(nr::EKind::Dot) + I); O.P.Yaw = Yaw + (Left[I] > 0.f ? 1.57f : -1.57f); O.P.Flags = (K < Bags ? nr::FlagBag : 0) | (M.S.Masked > 0.f ? nr::FlagMasked : 0); O.P.Health = 100.f; O.Swerve = I % 2 ? 1.f : -1.f; All.push_back(O); ++K; }
	}
	void Run(const nrg::Moment& M, const nr::Job& J, One& O, float Dt) {
		if (O.Wait > 0.f) { O.Wait -= Dt; O.P.Speed = 0.f; }
		else {
			O.Age += Dt; float To = O.Goal; for (int K = 0; K < 15; ++K) { const float A = O.Goal + .22f * float((K + 1) / 2) * (K % 2 ? O.Swerve : -O.Swerve); if (Way(M, J, O.At, A, 2.6f) >= 2.5f) { To = A; if (K) O.Swerve = K % 2 ? O.Swerve : -O.Swerve; break; } }
			const float Turn = Off(To - O.P.Yaw); O.P.Yaw += std::clamp(Turn, -7.f * Dt, 7.f * Dt); const float Want = Pace * std::max(.25f, 1.f - std::fabs(Turn) / 1.6f); O.P.Speed += std::clamp(Want - O.P.Speed, -14.f * Dt, 9.f * Dt);
			const nr::Pt Was = O.At; O.At = J.W.Slide(O.At, Turned(O.P.Yaw) * (O.P.Speed * Dt)); if (O.At.Dist(Was) < .3f * O.P.Speed * Dt) O.Stuck += Dt; else O.Stuck = 0.f;
			if (O.Stuck > .35f) { O.Stuck = 0.f; float Most = -1.f; for (int A = 0; A < 24; ++A) { const float Q = .2618f * float(A), V = Way(M, J, O.At, Q, 16.f) - 2.f * std::fabs(Off(Q - O.Goal)); if (V > Most) { Most = V; O.Goal = Q; } } }
			const nrt::Sight& E = M.View.Eye; const float D = std::hypot(O.At.X - E.X, O.At.Y - E.Y); O.Hidden = D > 75.f || M.World.Free({E.X, E.Y}, E.Z, O.At, 1.3f) < .97f ? O.Hidden + Dt : 0.f;
		}
		O.P.X = O.At.X; O.P.Y = O.At.Y; O.P.Z = J.W.Ground(O.At); O.P.Pose = O.P.Speed > .4f ? nr::EPose::Run : nr::EPose::Stand; O.P.PoseTime = O.Age;
	}
};

} // namespace nrp
