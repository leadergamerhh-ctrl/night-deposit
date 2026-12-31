// One minute of keys, written down once: the plain check (trial_check.cpp) and the test inside Unreal (NRTrialTests.cpp) press the same ones.
// The path they lead to is kept in trial_path.txt, together with a stamp of the rules it was made with. No engine code.
#pragma once
#include "Trial/NRTrialControls.h"
#include "Trial/NRTrialRun.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace nrt {

struct PathPoint { int Step = 0; bool bCar = false; float X = 0.f, Y = 0.f, Z = 0.f, Yaw = 0.f; };

struct Script {
	static constexpr int Steps = 60 * 44, Every = 12;
	static Raw At(int N) { // what the keys do in step N
		Raw R; const float T = float(N) / 60.f; const auto Key = [&](EAct A, float From, float To) { auto& K = R.Board[size_t(A)]; const bool b = T >= From && T < To, bWas = N > 0 && float(N - 1) / 60.f >= From && float(N - 1) / 60.f < To; K.bDown |= b; K.bHit |= b && !bWas; };
		// on foot: west along the pavement, run, slide, back, a step to either side, to the kerb
		if (T >= 0.2f && T < 0.7f) R.MouseX = -25.f; // about a quarter turn to the left
		Key(EAct::Forward, 0.8f, 4.4f); Key(EAct::Run, 1.6f, 4.4f); Key(EAct::Crouch, 2.8f, 2.9f);
		if (T >= 5.2f && T < 5.7f) R.MouseX = 50.f; // round
		Key(EAct::Forward, 6.2f, 10.2f); Key(EAct::Run, 6.6f, 9.6f); Key(EAct::Left, 7.4f, 7.5f); Key(EAct::Right, 7.8f, 7.9f);
		if (T >= 12.4f && T < 12.9f) R.MouseX = 25.f; // to the street
		Key(EAct::Forward, 13.2f, 13.75f);
		// into the nearest car. It stands close behind another: back first, then out to the left, up the street, a turn with the handbrake, stop, out, a few steps
		Key(EAct::Use, 14.f, 16.5f);
		Key(EAct::Back, 17.f, 18.6f); Key(EAct::Forward, 18.6f, 25.f); Key(EAct::Left, 18.8f, 20.2f); Key(EAct::Right, 20.5f, 21.4f);
		Key(EAct::Hand, 25.f, 25.8f); Key(EAct::Left, 25.f, 26.f); Key(EAct::Forward, 26.5f, 28.f); Key(EAct::Back, 28.f, 30.5f); Key(EAct::Hand, 30.5f, 39.f);
		Key(EAct::Use, 39.f, 39.3f); Key(EAct::Forward, 41.f, 43.f);
		return R;
	}
	static TrialSetup Setup() { TrialSetup S; S.Traffic = 0; S.At = nr::Pt{0.f, -2.3f}; return S; } // without traffic, so that a last digit cannot grow into another town
	static std::vector<PathPoint> Run(TrialRun& R) {
		std::vector<PathPoint> L; Hands H; float Yaw = 0.f; R.Begin(Setup());
		for (int N = 0; N < Steps; ++N) {
			H.Read(At(N), Wishes{}, TrialRun::Step_, R.InCar(), R.Latest().Slide); if (!R.InCar()) Yaw = nr::Turned(Yaw + H.TurnBy);
			const bool bWas = R.InCar(); R.Look(Yaw, 0.f); R.Hold(H.Buttons, H.Right, H.Forward); R.Press(H.Taps); R.Wheel(H.Wheel); R.Step(); if (bWas && !R.InCar()) Yaw = R.Rules()->Me.Yaw;
			if (N % Every == Every - 1) L.push_back(Point(R, N + 1));
		}
		return L;
	}
	static PathPoint Point(const TrialRun& R, int N) { const Picture& P = R.Latest(); return {N, R.InCar(), P.X, P.Y, P.Z, R.Rules()->Me.Yaw}; }

	// ---- the file ----
	static std::string Write(const std::vector<PathPoint>& L, const std::string& Stamp) {
		std::string S = "rules " + Stamp + "\nstep car x y z yaw\n"; char B[96]; for (const PathPoint& P : L) { std::snprintf(B, sizeof B, "%d %d %.4f %.4f %.4f %.4f\n", P.Step, int(P.bCar), double(P.X), double(P.Y), double(P.Z), double(P.Yaw)); S += B; } return S;
	}
	static bool Read(const std::string& S, std::vector<PathPoint>& L, std::string& Stamp) {
		const size_t A = S.find('\n'); if (S.rfind("rules ", 0) != 0 || A == std::string::npos) return false; Stamp = S.substr(6, A - 6); while (!Stamp.empty() && Stamp.back() == '\r') Stamp.pop_back();
		size_t At_ = S.find('\n', A + 1); L.clear(); while (At_ != std::string::npos && At_ + 1 < S.size()) { const char* C = S.c_str() + At_ + 1; char* E = nullptr; double V[6]; int N = 0; for (; N < 6; ++N, C = E) { V[N] = std::strtod(C, &E); if (E == C) break; } if (N < 6) break; PathPoint P; P.Step = int(V[0]); P.bCar = V[1] != 0.0; P.X = float(V[2]); P.Y = float(V[3]); P.Z = float(V[4]); P.Yaw = float(V[5]); L.push_back(P); At_ = S.find('\n', At_ + 1); } return !L.empty();
	}
	// how far apart two paths are at the worst point: metres on foot, in the car, and radians
	struct Apart { float Foot = 0.f, Car = 0.f, Yaw = 0.f; bool bSame = true; };
	static Apart Compare(const std::vector<PathPoint>& A, const std::vector<PathPoint>& B) {
		Apart R; R.bSame = A.size() == B.size(); for (size_t K = 0; K < std::min(A.size(), B.size()); ++K) { const float D = std::hypot(A[K].X - B[K].X, A[K].Y - B[K].Y); if (A[K].bCar != B[K].bCar || A[K].Step != B[K].Step) R.bSame = false; float& W = A[K].bCar || (K && A[K - 1].bCar) ? R.Car : R.Foot; W = std::max(W, D); R.Yaw = std::max(R.Yaw, std::fabs(nr::Turned(A[K].Yaw - B[K].Yaw))); } return R;
	}
	// The same run on another compiler: 2 cm until the car has skidded and stopped, half a metre from there to the end. Last digits differ from compiler to compiler,
	// and a skid makes them grow: with careless arithmetic (-ffast-math) it was under 5 mm up to second 29 and 14 cm at the end.
	static constexpr int Strict = 60 * 28;
	static std::vector<PathPoint> Until(const std::vector<PathPoint>& L, int Step) { std::vector<PathPoint> R; for (const PathPoint& P : L) if (P.Step <= Step) R.push_back(P); return R; }
	static bool Close(const std::vector<PathPoint>& A, const std::vector<PathPoint>& B) { const Apart E = Compare(Until(A, Strict), Until(B, Strict)), L = Compare(A, B); return E.bSame && L.bSame && std::max(E.Foot, E.Car) < 0.02f && std::max(L.Foot, L.Car) < 0.5f; }
	// a stamp of the text of the rules, the same with either kind of line ends
	struct Stamper { uint32_t H = 2166136261u; void Add(const char* P, size_t N) { for (size_t K = 0; K < N; ++K) if (P[K] != '\r') { H ^= uint8_t(P[K]); H *= 16777619u; } } std::string Text() const { char B[16]; std::snprintf(B, sizeof B, "%08x", H); return B; } };
	static constexpr const char* RuleFiles[] = {"NRDistrictMap.h", "NRDrive.h", "NRDriveLaw.h", "NRDriveTune.h", "NRGuns.h", "NRHunt.h", "NRJob.h", "NRJobPlayer.h", "NRJobTune.h", "NRJobTypes.h", "NRPawnshopMap.h", "NRRoom.h", "NRWorld.h"}; // what a walk and a drive without a job depend on
};

} // namespace nrt
