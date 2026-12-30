// Proves the part of the small Unreal test that has no Unreal in it. Unreal reads this file too, but finds nothing in it: NR_TRIAL_CHECK is only set here.
// From the project folder:
//   g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Wno-misleading-indentation -DNR_TRIAL_CHECK -ISource/NickelRain -ISource/NickelRain/Core -ISource/NickelRain/Tests/plain Source/NickelRain/Tests/trial_check.cpp -o trial_check && ./trial_check
//   ./trial_check --write     after a change of the rules: writes Source/NickelRain/Tests/trial_path.txt anew
#ifdef NR_TRIAL_CHECK
#include "Tests/NRTrialScript.h"
#include "Trial/NRTrialLight.h"
#include "Trial/NRTrialView.h"
#include "../../../Web/bridge_job.cpp" // the real bridge of the browser, compiled as plain C++, is what everything is held against
#include <fstream>
#include <iostream>
#include <sstream>

static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static bool Near_(double A, double B, double E = 1e-6) { return std::fabs(A - B) < E; }
static const std::string Here = "Source/NickelRain/";
static std::string Slurp(const std::string& F) { std::ifstream I(F, std::ios::binary); std::stringstream S; S << I.rdbuf(); return S.str(); }
static float Get(const nr::Hero& M, int K) { const float V[] = {M.At.X, M.At.Y, M.Z, M.EyeH, M.Lean, M.Yaw, M.Speed, M.Slide, M.Climb, M.Stamina, M.V.X, M.V.Y}; return V[K]; }

// ---- places, angles ----
struct Axes { nrt::Place F, R, U; };
static Axes Unreal(const nrt::Turn& A) { // the matrix Unreal makes from a rotator, as documented for FRotationMatrix: ahead, right, up
	const double SP = std::sin(A.Pitch / nrt::Degree), CP = std::cos(A.Pitch / nrt::Degree), SY = std::sin(A.Yaw / nrt::Degree), CY = std::cos(A.Yaw / nrt::Degree), SR = std::sin(A.Roll / nrt::Degree), CR = std::cos(A.Roll / nrt::Degree);
	return {{CP * CY, CP * SY, SP}, {SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -SR * CP}, {-(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP}};
}
static void Conversion() {
	for (int K = 0; K < 2000; ++K) {
		const double X = std::sin(K * 1.7) * 150, Y = std::cos(K * 2.3) * 120, Z = std::sin(K * 0.7) * 12; const nrt::Place Q = nrt::ToRules(nrt::ToUnreal(X, Y, Z)); T(Near_(Q.X, X) && Near_(Q.Y, Y) && Near_(Q.Z, Z));
		const double Yaw = std::remainder(K * 0.37, 6.283185307), Pitch = std::sin(K * 0.9) * 1.3, Roll = std::sin(K * 1.3) * 1.5; T(Near_(std::remainder(nrt::YawToRules(nrt::YawToUnreal(Yaw)) - Yaw, 6.283185307179586), 0.0, 1e-9));
		// the three directions of a body, made in the rules and then moved over, are those Unreal makes from the converted angles
		const double FX = -std::sin(Yaw), FY = std::cos(Yaw), RX = FY, RY = -FX, SP = std::sin(Pitch), CP = std::cos(Pitch), SR = std::sin(Roll), CR = std::cos(Roll);
		const auto Same = [&](nrt::Place A, double E, double N, double H) { const nrt::Place B = nrt::ToUnreal(E, N, H); return Near_(A.X, B.X * 0.01) && Near_(A.Y, B.Y * 0.01) && Near_(A.Z, B.Z * 0.01); };
		const Axes A = Unreal(nrt::TurnToUnreal(Pitch, Yaw, Roll)); // nose up by Pitch, then leaning to the right by Roll about the nose
		T(Same(A.F, FX * CP, FY * CP, SP)); T(Same(A.R, RX * CR + FX * SP * SR, RY * CR + FY * SP * SR, -CP * SR)); T(Same(A.U, RX * SR - FX * SP * CR, RY * SR - FY * SP * CR, CP * CR));
	}
	const nrt::Place N = nrt::ToUnreal(1, 2, 3); T(N.X == 100 && N.Y == -200 && N.Z == 300); T(Near_(nrt::YawToUnreal(0), -90)); T(Near_(nrt::YawToUnreal(-1.5707963267948966), 0)); T(Near_(nrt::SpinToUnreal(1.5707963267948966), -90));
	T(Near_(nrt::Across(nrt::UpFrom(95, 16.0 / 9), 16.0 / 9), 95, 1e-9)); T(Near_(nrt::Across(60, 16.0 / 9), 91.49, 0.01));
}

// ---- the same keys as the browser ----
struct Dice_ { uint32_t S; uint32_t Next() { S = S * 1664525u + 1013904223u; return S >> 8; } float Unit() { return float(Next() & 0xffff) / 65535.f; } bool Now(float P) { return Unit() < P; } };
struct Count_ { int Steps = 0, Walks = 0, Drives_ = 0, Ins = 0, Outs = 0, Slides = 0, Climbs = 0, Caught = 0; float Far = 0.f; };
static void Same(uint32_t Seed, bool bLively, Count_& C, int Steps = 60 * 90) {
	nrt::TrialSetup S; S.Seed = Seed; S.Level = int(Seed % 3); S.bPeople = S.bPolice = bLively; S.bPlace = Seed % 4 != 3; S.Traffic = bLively ? 12 : int(Seed % 2) * 12;
	nrt::TrialRun R; R.Begin(S);
	nj_begin(int(S.Seed), S.Level, 1, 2, 0, 0, 0.f); const float X = S.bPlace ? S.At.X : D->Hideout.X + 3.f, Y = S.bPlace ? S.At.Y : D->Hideout.Y; nj_roam(1, X, Y, S.bPlace ? S.Yaw : -1.57f); nrt::TrialRun::Empty(*J, *D, S); D->bDispatch = S.bPolice;
	Dice_ G{Seed * 77u + 5u}; float Yaw = S.bPlace ? S.Yaw : -1.57f, YawV = 0.f, MX = 0.f, MY = 1.f, Gas = 1.f, Steer = 0.f; bool bRun = true, bLow = false, bHand = false; int UseFor = 0, Bad = 0; bool bWasCar = false; nr::Pt Prev = J->Me.At;
	for (int N = 0; N < Steps && Bad < 3; ++N) {
		const bool bCar = D->Mine >= 0;
		if (G.Now(0.02f)) { MX = G.Unit() * 2.f - 1.f; MY = G.Now(0.8f) ? 1.f : -G.Unit(); bRun = G.Now(0.7f); } if (G.Now(0.03f)) YawV = G.Now(0.5f) ? 0.f : (G.Unit() - 0.5f) * 0.12f; if (G.Now(0.02f)) bLow = !bLow; Yaw = nr::Turned(Yaw + YawV);
		if (G.Now(0.02f)) { Gas = G.Now(0.75f) ? 1.f : -1.f; Steer = G.Now(0.4f) ? 0.f : G.Unit() * 2.f - 1.f; bHand = G.Now(0.1f); } if (UseFor > 0) --UseFor; else if (bCar ? G.Now(0.0015f) : D->CarNear(J->Me.At) >= 0 && G.Now(0.05f)) UseFor = bCar ? 3 : 80;
		const uint32_t B = (bRun ? nr::BtnSprint : 0u) | (bLow ? nr::BtnCrouch : 0u) | (UseFor > 0 ? nr::BtnUse : 0u); const nr::Controls W{Gas, Steer, bHand, G.Now(0.01f)};
		R.Look(Yaw, 0.1f); R.Hold(B, MX, MY); R.Wheel(W); R.Step(); nj_input(MX, MY, Yaw, 0.1f, int(B)); nj_wheel(W.Throttle, W.Steer, W.bHand, W.bHorn); nj_tick(1.f / 60.f);
		const float* Q = nj_cues(); for (int K = 0; K < int(Q[0]); ++K) { C.Slides += int(Q[1 + K * 9]) == int(EJobCue::Slide); C.Climbs += int(Q[1 + K * 9]) == int(EJobCue::Climb); } nj_drive_cues();
		bool bSame = R.Streets()->Mine == D->Mine && R.Streets()->Cars.size() == D->Cars.size() && R.Streets()->Heat == D->Heat; for (int K = 0; K < 12 && bSame; ++K) bSame = Get(R.Rules()->Me, K) == Get(J->Me, K); // to the last bit
		for (size_t K = 0; K < D->Cars.size() && bSame; ++K) { const Auto& A = R.Streets()->Cars[K]; const Auto& O = D->Cars[K]; bSame = A.bGhost == O.bGhost && (O.bGhost || (A.At.X == O.At.X && A.At.Y == O.At.Y && A.Yaw == O.Yaw && A.Roll == O.Roll && A.Heave == O.Heave && A.WheelTurn == O.WheelTurn)); }
		if (!bSame) { ++Bad; std::printf("  seed %u%s: not the same in step %d\n", Seed, bLively ? " lively" : "", N); }
		C.Far += J->Me.At.Dist(Prev) < 2.f ? J->Me.At.Dist(Prev) : 0.f; Prev = J->Me.At; const bool bIn = D->Mine >= 0; C.Ins += bIn && !bWasCar; C.Outs += !bIn && bWasCar; bWasCar = bIn; ++(bIn ? C.Drives_ : C.Walks); ++C.Steps; C.Caught += D->Getaway == EGetaway::Arrested;
	}
	T(Bad == 0);
}

// ---- pictures between the steps ----
static void Pictures() {
	const auto Go = [](const std::vector<float>& Dts, float For) { nrt::TrialRun R; nrt::TrialSetup S; S.Traffic = 0; R.Begin(S); int N = 0; size_t K = 0; std::vector<nr::Pt> Trail; while (N < int(For * 60.f)) { const float Dt = Dts[K++ % Dts.size()]; R.Look(-1.5708f, 0.f); R.Hold(nr::BtnSprint, 0.f, 1.f); N += R.Advance(Dt); while (int(Trail.size()) < N) Trail.push_back({R.Latest().X, R.Latest().Y}); } return Trail.back(); };
	const nr::Pt A = Go({1.f / 60.f}, 3.f); for (const auto& L : std::vector<std::vector<float>>{{1.f / 240.f}, {1.f / 144.f}, {1.f / 30.f}, {0.004f, 0.021f, 0.009f, 0.013f}}) { const nr::Pt B = Go(L, 3.f); T(A.Dist(B) < 0.11f); } // the same place after the same number of steps, give or take the last one
	// a drive at 144 pictures a second: every picture moves on a little, none jumps, none goes back
	nrt::TrialRun R; nrt::TrialSetup S; S.Traffic = 0; R.Begin(S); for (int K = 0; K < 90; ++K) { R.Hold(nr::BtnUse, 0.f, 0.f); R.Advance(1.f / 60.f); } T(R.InCar()); R.Hold(0, 0.f, 0.f);
	nrt::Viewer V; V.Face(0.f); constexpr float Dt = 1.f / 144.f; nr::Pt Prev{}; float Worst = 0.f, Turned_ = 0.f, EyeStep = 0.f; nrt::Sight Old; int Shown = 0; const int Me = R.Latest().Mine; double Jerk = 0.0, Path = 0.0; float Moved = 0.f, StepA = 0.f, StepB = 0.f, Added = 0.f; nr::Pt Rule{R.Latest().Cars[size_t(Me)].X, R.Latest().Cars[size_t(Me)].Y};
	for (int K = 0; K < 144 * 9; ++K) { // back, then out of the row of parked cars
		const float At = float(K) * Dt; R.Wheel(nr::Controls{At < 1.6f ? -1.f : 1.f, At > 1.8f && At < 3.2f ? 1.f : At > 3.5f && At < 4.4f ? -1.f : 0.f, false, false}); if (R.Advance(Dt)) { const nrt::CarShow& Q = R.Latest().Cars[size_t(Me)]; const nr::Pt To{Q.X, Q.Y}; StepA = StepB; StepB = To.Dist(Rule); Rule = To; } const nrt::CarShow& C = R.Shown().Cars[size_t(Me)]; const nr::Pt P{C.X, C.Y}; const nrt::Sight E = V.See(R, Dt, {}, false);
		if (K > 0) { const float M = P.Dist(Prev), Speed = std::fabs(C.Speed); Worst = std::max(Worst, M - Speed * Dt); Added = std::max(Added, M - std::max(StepA, StepB) * Dt * 60.f); if (K > 144) { Jerk += std::fabs(double(M - Moved)); Path += double(M); EyeStep = std::max(EyeStep, std::hypot(E.X - Old.X, E.Y - Old.Y) - (Speed + 24.f) * Dt); Turned_ = std::max(Turned_, std::fabs(nr::Turned(E.Yaw - Old.Yaw))); } Moved = M; }
		Prev = P; Old = E; ++Shown;
	}
	std::printf("blend: %d pictures at 144 a second, at most %.2f mm more than the rules moved the car and %.1f mm more than its speed, unevenness %.2f %% over %.0f m, view turns at most %.2f degrees from picture to picture\n", Shown, double(Added) * 1000.0, double(Worst) * 1000.0, Jerk / Path * 100.0, Path, double(Turned_) * nrt::Degree);
	T(Added < 0.0005f); T(Worst < 0.05f); // what a picture moves is never more than the rules moved the car in that time; they may push it clear of another car
	T(Jerk / Path < 0.06); T(EyeStep < 0.02f); T(Turned_ > 0.003f && Turned_ < 0.12f); T(Path > 40.0);
	// a long stop does not make the rules run after the clock
	T(R.Advance(3.f) <= 6);
}

// ---- keys ----
static void Keys_() {
	using nrt::EAct; const auto Make = [](std::initializer_list<EAct> Down, std::initializer_list<EAct> Hit = {}) { nrt::Raw R; for (EAct A : Down) R.Board[size_t(A)].bDown = true; for (EAct A : Hit) R.Board[size_t(A)].bHit = true; return R; }; constexpr float Dt = 1.f / 60.f; const nrt::Wishes W;
	for (size_t K = 0; K < size_t(EAct::Count); ++K) T(size_t(nrt::KeyRows[K].Act) == K);
	for (const auto& A : nrt::KeyRows) for (const auto& B : nrt::KeyRows) if (A.Act < B.Act && A.When != nrt::EWhen::Menu && B.When != nrt::EWhen::Menu && (A.When == B.When || A.When == nrt::EWhen::Both || B.When == nrt::EWhen::Both)) for (const char* X : {A.Key, A.Also}) for (const char* Y : {B.Key, B.Also}) T(!*X || std::string(X) != Y); // no key does two things at once
	{ nrt::Hands H; H.Read(Make({EAct::Forward, EAct::Right}), W, Dt, false, 0.f); T(Near_(std::hypot(H.Right, H.Forward), 1.0, 1e-5) && H.Right > 0.f && H.Forward > 0.f); nrt::Raw M; M.MouseX = 10.f; M.MouseY = 10.f; H.Read(M, W, Dt, false, 0.f); T(H.TurnBy < 0.f && H.RiseBy > 0.f && !H.bPad); nrt::Wishes I = W; I.bInvert = true; H.Read(M, I, Dt, false, 0.f); T(H.RiseBy < 0.f); }
	{ nrt::Hands H; H.Read(Make({EAct::Crouch}, {EAct::Crouch}), W, Dt, false, 0.f); T(H.Buttons & nr::BtnCrouch); H.Read(Make({}), W, Dt, false, 0.f); T(H.Buttons & nr::BtnCrouch); for (int K = 0; K < 60; ++K) H.Read(Make({}), W, Dt, false, 0.f); H.Read(Make({EAct::Run, EAct::Forward}, {EAct::Run}), W, Dt, false, 0.f); T(!(H.Buttons & nr::BtnCrouch) && (H.Buttons & nr::BtnSprint)); }
	{ nrt::Hands H; nrt::Raw P; P.LX = 0.6f; P.RT = 0.7f; P.LT = 0.05f; H.Read(P, W, Dt, true, 0.f); T(H.bPad && Near_(H.Wheel.Throttle, 0.7, 1e-5) && H.Wheel.Steer < -0.2f && H.Wheel.Steer > -0.6f); P = {}; P.RX = 1.f; H.Read(P, W, Dt, false, 0.f); T(H.TurnBy < -0.05f && H.TurnBy > -0.1f); P.RX = 0.09f; H.Read(P, W, Dt, false, 0.f); T(H.TurnBy == 0.f); }
	{ nrt::Hands H; H.Read(Make({EAct::Pause}, {EAct::Pause}), W, Dt, false, 0.f); T(H.Hit(EAct::Pause)); H.Drop(); H.Read(Make({EAct::Pause}), W, Dt, false, 0.f); T(!H.Hit(EAct::Pause) && !H.Down(EAct::Pause)); H.Read(Make({}), W, Dt, false, 0.f); H.Read(Make({EAct::Pause}, {EAct::Pause}), W, Dt, false, 0.f); T(H.Hit(EAct::Pause)); }
	for (const bool bCar : {false, true}) for (const bool bPad : {false, true}) { const auto L = nrt::Help(bCar, bPad); T(L.size() >= 5 && L.size() < 16); bool bOk = true; for (const auto& R : L) bOk &= !R.Key.empty() && !R.What.empty() && R.Key.find("Gamepad") == std::string::npos; T(bOk); } T(nrt::Prompt(EAct::Use, false) == "E" && nrt::Prompt(EAct::Use, true) == "A");
	// the whole chain: hold E to get in, keep holding it, let go, tap it to get out, keep holding: in once, out once
	nrt::TrialRun R; nrt::TrialSetup S; S.Traffic = 0; R.Begin(S); nrt::Hands H; int In_ = 0, Out_ = 0; bool bWas = false; T(R.NearCar());
	const auto Hold_ = [&](bool bDown, bool bHit, int N) { for (int K = 0; K < N; ++K) { H.Read(Make(bDown ? std::initializer_list<EAct>{EAct::Use} : std::initializer_list<EAct>{}, bHit && !K ? std::initializer_list<EAct>{EAct::Use} : std::initializer_list<EAct>{}), W, 1.f / 144.f, R.InCar(), 0.f); R.Hold(H.Buttons, 0.f, 0.f); R.Press(H.Taps); R.Advance(1.f / 144.f); In_ += R.InCar() && !bWas; Out_ += !R.InCar() && bWas; bWas = R.InCar(); } };
	Hold_(true, true, 144 * 4); T(In_ == 1 && Out_ == 0); Hold_(false, false, 40); Hold_(true, true, 144 * 4); T(In_ == 1 && Out_ == 1); Hold_(false, false, 40); Hold_(true, true, 144 * 2); T(In_ == 2 && Out_ == 1);
	Hold_(false, false, 40); Hold_(false, true, 1); Hold_(false, false, 20); T(Out_ == 2); // a tap that is over before the next step still counts
}

// ---- the eye ----
static void Eye() {
	nrt::Meter M; for (int K = 0; K < 600; ++K) M.Add(K == 590 ? 0.05f : 0.01f); T(M.Now() > 85.f && M.Now() < 101.f && Near_(M.Slowest(), 20.0, 0.01)); T(Near_(nrt::TipLift(0.f), 0.62, 1e-6)); T(nrt::TipLift(1.5708f) > 0.7f && nrt::TipLift(3.1416f) > 0.9f);
	int N = 0, InStone = 0, Bad = 0, Behind = 0; float Near = 1e9f; Dice_ G{99};
	for (uint32_t Seed = 1; Seed <= 4; ++Seed) for (int Mode = 0; Mode < 3; ++Mode) { // foot, behind the car, seat
		nrt::TrialRun R; nrt::TrialSetup S; S.Seed = Seed; R.Begin(S); nrt::Viewer V; V.bSeat = Mode == 2; V.Face(0.f); float Gas = 1.f, Steer = 0.f; if (Mode) for (int K = 0; K < 90; ++K) { R.Hold(nr::BtnUse, 0.f, 0.f); R.Advance(1.f / 60.f); V.See(R, 1.f / 60.f, {}, false); } R.Hold(0, 0.f, 0.f);
		for (int K = 0; K < 60 * 60; ++K) { if (G.Now(0.02f)) { Gas = G.Now(0.75f) ? 1.f : -1.f; Steer = G.Now(0.4f) ? 0.f : G.Unit() * 2.f - 1.f; } V.Turn(G.Now(0.1f) ? (G.Unit() - 0.5f) * 0.3f : 0.f, 0.f, R.InCar()); R.Look(V.Yaw, V.Pitch); if (!R.InCar()) R.Hold(nr::BtnSprint, Steer * 0.3f, Gas); R.Wheel(nr::Controls{Gas, Steer, false, false}); R.Advance(1.f / 60.f);
			const nrt::Sight E = V.See(R, 1.f / 60.f, {}, false); Bad += !std::isfinite(E.X + E.Y + E.Z + E.Yaw + E.Pitch + E.Roll + E.Up) || std::fabs(E.Pitch) > 1.5f || E.Up < 40.f || E.Up > 90.f || E.Z < -0.1f; ++N;
			if (Mode != 1 || K < 40) continue; ++Behind; const float Q = R.Rules()->W.Gap(nr::Pt{E.X, E.Y}, E.Z, 0.5f); InStone += Q <= 0.001f; const nrt::CarShow& C = R.Shown().Cars[size_t(R.Shown().Mine)]; Near = std::min(Near, std::hypot(E.X - C.X, E.Y - C.Y)); } }
	std::printf("eye: %d pictures, %d not usable; behind the car %d pictures, %d with the eye inside something solid (%.2f %%), nearest %.2f m\n", N, Bad, Behind, InStone, 100.0 * InStone / std::max(1, Behind), double(Near)); T(Bad == 0); T(InStone < Behind / 200);
}

// A car stands along every front and the view goes round it: the eye may never be in an awning, a canopy or a bay window, nor behind one.
struct Stand { nrt::Picture P; const nrt::TrialRun& R; const nrt::Picture& Shown() const { return P; } float Free(nr::Pt A, float ZA, nr::Pt B, float ZB) const { return R.Free(A, ZA, B, ZB); } };
static void Fronts_() {
	nrt::TrialRun R; R.Begin(nrt::TrialSetup{}); int N = 0, Inside = 0, Hid = 0; for (const nrt::Front& H : nrt::Fronts) for (const float Off : {1.35f, 2.3f}) for (int M : {0, 4}) for (int K = 0; K < 60; ++K) {
		const float A = H.Yaw * 0.01745329f, U = float(K % 5) * 2.2f - 4.4f; nrt::CarShow C; C.Model = M; C.X = H.X + U * std::cos(A) + Off * std::sin(A); C.Y = H.Y + U * std::sin(A) - Off * std::cos(A); C.Yaw = A + 1.5707963f; if (R.Rules()->W.Gap(nr::Pt{C.X, C.Y}, 1.f, 2.f) < 0.9f) continue;
		Stand S{{}, R}; S.P.Cars.push_back(C); S.P.Mine = 0; nrt::Viewer V; V.See(S, 1.f / 60.f, {}, false); V.Turn(float(K) * 0.10472f, float(K % 3) * 0.25f - 0.2f, true); nrt::Sight E; for (int I = 0; I < 8; ++I) E = V.See(S, 1.f / 60.f, {}, false);
		++N; Hid += nrt::Hanging(nr::Pt{C.X, C.Y}, 1.45f + (M == 4 ? 0.75f : 0.f), nr::Pt{E.X, E.Y}, E.Z) < 0.98f; bool b = false; for (const nrt::Front& G : nrt::Fronts) { const float c = std::cos(G.Yaw * 0.01745329f), s = std::sin(G.Yaw * 0.01745329f), X = (E.X - G.X) * c + (E.Y - G.Y) * s, Y = (E.Y - G.Y) * c - (E.X - G.X) * s; if (std::fabs(X) < 14.f && Y > -4.f && Y < 0.f) for (int I = nrt::HangFrom[G.Kind]; I < nrt::HangFrom[G.Kind + 1]; ++I) { const nrt::Hang& Q = nrt::Hangs[I]; b |= X > Q.X0 && X < Q.X1 && Y > -Q.Out && E.Z > Q.Z0 && E.Z < Q.Z1; } } Inside += b; }
	int Signs = 0, On = 0, Behind = 0; for (const nrt::Front& H : nrt::Boards) for (const float Off : {0.f, 2.f, 4.f}) for (int M : {0, 4}) for (int K = 0; K < 16; ++K) { // and under every sign, lamp, signal and post
		const float A = float(K) * 0.392699f; nrt::CarShow C; C.Model = M; C.X = H.X + Off * std::cos(A * 3.f); C.Y = H.Y + Off * std::sin(A * 3.f); C.Yaw = float(K % 4) * 1.5707963f; if (R.Rules()->W.Gap(nr::Pt{C.X, C.Y}, 1.f, 2.f) < 0.9f) continue;
		Stand S{{}, R}; S.P.Cars.push_back(C); S.P.Mine = 0; nrt::Viewer V; V.See(S, 1.f / 60.f, {}, false); V.Turn(A, float(K % 3) * 0.25f - 0.2f, true); nrt::Sight E; for (int I = 0; I < 8; ++I) E = V.See(S, 1.f / 60.f, {}, false);
		++Signs; Behind += nrt::Hanging(nr::Pt{C.X, C.Y}, 1.45f + (M == 4 ? 0.75f : 0.f), nr::Pt{E.X, E.Y}, E.Z) < 0.98f; for (const nrt::Front& G : nrt::Boards) { const float c = std::cos(G.Yaw * 0.01745329f), s = std::sin(G.Yaw * 0.01745329f), X = (E.X - G.X) * c + (E.Y - G.Y) * s, Y = (E.Y - G.Y) * c - (E.X - G.X) * s; bool b = false; for (int I = nrt::HangFrom[G.Kind]; I < nrt::HangFrom[G.Kind + 1]; ++I) { const nrt::Hang& Q = nrt::Hangs[I]; b |= X > Q.X0 && X < Q.X1 && Y > -Q.Out && Y < -Q.In && E.Z > Q.Z0 && E.Z < Q.Z1; } On += b; } }
	std::printf("eye under the signs: %d places, %d inside one, %d with one before the car\n", Signs, On, Behind); T(Signs > 5000); T(On <= Signs / 1000); T(Behind <= Signs / 200);
	std::printf("eye before the fronts: %d places, %d inside something that hangs there, %d with it before the car\n", N, Inside, Hid); T(N > 5000); T(Inside <= N / 1000); T(Hid <= N / 200);
}

// ---- how bright the night is ----
static void Light_() {
	using namespace nrt; const LightPlan Map{1.3f, 3.4f, 1.f}, None{NotAsked, NotAsked, NotAsked};
	T(IsFull(2, 1) && IsFull(3, 1) && IsFull(3, -1) && !IsFull(1, 1) && !IsFull(1, 0) && !IsFull(0, 0) && !IsFull(3, 0) && !IsFull(-1, 1) && !IsFull(-1, -1));
	T(Chosen(false, Map, None) == Map && Exposure(Chosen(false, Map, None), 0.f) == Map.Stops); // simple lighting, brightness in the middle: exactly the light of the map
	const LightPlan F = Chosen(true, Map, None); T(F == FullLight && F.Stops < Map.Stops && F.Sky < Map.Sky && F.Mist < Map.Mist);
	LightPlan A = None; A.Stops = -1.f; A.Mist = 0.f; const LightPlan C = Chosen(false, Map, A); T(C.Stops == -1.f && C.Mist == 0.f && C.Sky == Map.Sky);
	A.Sky = -5.f; T(Chosen(false, Map, A).Sky == 0.f);
	T(Exposure(Map, .75f) == Map.Stops + .75f && Exposure(Map, 99.f) == Map.Stops + Brightest && Exposure(Map, -99.f) == Map.Stops + Darkest);
}

int main(int Argc, char** Argv) {
	Light_(); Conversion(); Keys_(); Pictures(); Eye(); Fronts_();
	Count_ C, L; for (uint32_t K = 1; K <= 12; ++K) Same(K, false, C); for (uint32_t K = 21; K <= 26; ++K) Same(K, true, L);
	std::printf("same as Web/bridge_job.cpp: %d steps (%d on foot, %d in cars), %.1f km, in %d times, out %d times, %d slides, %d climbs\n", C.Steps, C.Walks, C.Drives_, double(C.Far) / 1000.0, C.Ins, C.Outs, C.Slides, C.Climbs);
	std::printf("the same with people and police: %d steps (%d on foot, %d in cars), in %d times, out %d times, %d steps under arrest\n", L.Steps, L.Walks, L.Drives_, L.Ins, L.Outs, L.Caught); T(C.Ins > 5 && C.Outs > 3 && C.Slides > 5 && C.Climbs > 0 && C.Drives_ > 10000 && C.Walks > 10000);
	// the written path for the test inside Unreal
	nrt::TrialRun R; const auto Path = nrt::Script::Run(R); nrt::Script::Stamper S; for (const char* F : nrt::Script::RuleFiles) { const std::string X = Slurp(Here + "Core/" + F); T(!X.empty()); S.Add(X.data(), X.size()); } const std::string File = Here + "Tests/trial_path.txt"; bool bFoot = false, bCar = false, bAfter = false; for (const auto& P : Path) { bFoot |= !P.bCar && !bCar; bAfter |= !P.bCar && bCar; bCar |= P.bCar; } T(bFoot && bCar && bAfter);
	if (Argc > 1 && std::string(Argv[1]) == "--write") { std::ofstream(File, std::ios::binary) << nrt::Script::Write(Path, S.Text()); std::printf("written: %s, %d points, rules %s\n", File.c_str(), int(Path.size()), S.Text().c_str()); }
	else { std::vector<nrt::PathPoint> Old; std::string Stamp; T(nrt::Script::Read(Slurp(File), Old, Stamp)); const auto A = nrt::Script::Compare(Path, Old); if (Stamp != S.Text()) std::printf("NOTE the rules have changed since trial_path.txt was written (%s, now %s): run ./trial_check --write. Apart: %.3f m on foot, %.3f m in the car\n", Stamp.c_str(), S.Text().c_str(), double(A.Foot), double(A.Car)); else { std::printf("written path: %.4f m apart on foot, %.4f m in the car\n", double(A.Foot), double(A.Car)); T(nrt::Script::Close(Path, Old)); } }
	if (Argc > 1 && std::string(Argv[1]) == "--show") std::cout << nrt::Script::Write(Path, S.Text());
	std::printf("%d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0;
}
#endif
