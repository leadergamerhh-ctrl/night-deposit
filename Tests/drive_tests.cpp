// Promises of the wheel: how the cars pull, stop, turn, slide and hit, the same at every frame rate. Prints the player metrics as a Markdown table.
// Usage: drive_tests [--table]     --table prints only the metrics
#include "NRDrive.h"
#include <array>
#include <cstdio>
#include <cstring>
using namespace nr;
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static constexpr float Mph = 0.44704f, H = Drive::H;

// An open field of 200 by 560 m without anybody in it, or the real district with its streets emptied.
struct Bench {
	Heist Hs{7, EHardness::Normal, {}}; World W{Hs.Map}; std::unique_ptr<Drive> D; int Wall = 0;
	explicit Bench(bool bField, bool bKeepParked = false) {
		D = std::make_unique<Drive>(W, 7, EHardness::Normal); D->T.Traffic = D->T.People = D->T.Beat = 0; D->bDispatch = false; for (Walker& P : D->People) P.bUsed = false; for (Auto& C : D->Cars) if (!bKeepParked || C.By != EDriver::None) C.bGhost = true;
		if (bField) { D->Everywhere = 0; D->Flat.Bake(-100.f, -60.f, 100.f, 500.f, [&](Pt P) { return P.X < 60.f; }); } D->Step();
	}
	Auto& Car() { return D->Cars[size_t(D->Mine)]; }
	Auto& Sit(EAuto M, bool bWet, Pt At = {}, float Yaw = 0.f, float Speed = 0.f) { // a fresh car, the player in it
		if (D->Mine >= 0) { D->Cars[size_t(D->Mine)].bGhost = true; D->Mine = -1; } D->bRain = bWet; D->Wet = bWet ? 1.f : 0.f; const int I = D->AddCar(M, At, Yaw, EDriver::None); D->SeatIn(I); Auto& C = Car(); C.V = Ahead(Yaw) * Speed; D->Cues.clear(); return C;
	}
	void Go(float Throttle, float Steer = 0.f, bool bHand = false) { D->Wheel = {Throttle, Steer, bHand, false}; D->Step(); D->Cues.clear(); }
	void Hold(float Speed, float Steer) { const float E = Speed - Car().Speed(); Go(std::clamp(E * 0.8f + 0.12f, -0.3f, 1.f), Steer); }
};
static float To40(Bench& B, EAuto M, bool bWet) { Auto& C = B.Sit(M, bWet); float S = 0.f; while (C.Speed() < 40.f * Mph && S < 30.f) { B.Go(1.f); S += H; } return S; }
static float TopSpeed(Bench& B, EAuto M) { Auto& C = B.Sit(M, false); for (int K = 0; K < 60 * 14; ++K) B.Go(1.f); C.At.Y = 0.f; for (int K = 0; K < 60 * 14; ++K) B.Go(1.f); return C.Speed(); }
static float StopFrom(Bench& B, EAuto M, bool bWet, float Speed) { Auto& C = B.Sit(M, bWet, {}, 0.f, Speed); const Pt A = C.At; for (int K = 0; K < 600 && C.Speed() > 0.1f; ++K) B.Go(-1.f); return A.Dist(C.At); }
static float Circle(Bench& B, EAuto M, bool bWet, float Speed) { // diameter with the wheel fully turned
	Auto& C = B.Sit(M, bWet, {-20.f, 200.f}, 0.f, Speed); for (int K = 0; K < 60 * 4; ++K) B.Hold(Speed, 1.f); float V = 0.f, W = 0.f; for (int K = 0; K < 60 * 3; ++K) { B.Hold(Speed, 1.f); V += Len(C.V); W += std::fabs(C.Spin); } return 2.f * V / std::max(0.01f, W);
}
struct Flick { float Angle = 0.f, Time = 0.f, To90 = 0.f, To180 = 0.f, Room = 0.f; };
static Flick HandTurn(Bench& B, EAuto M, bool bWet, float Speed) { // wheel over, handbrake held until the car stands
	Auto& C = B.Sit(M, bWet, {0.f, 200.f}, 0.f, Speed); Flick F; const Pt A = C.At; float Was = C.Yaw;
	for (; F.Time < 6.f && (Len(C.V) > 1.f || F.Time < 0.3f); F.Time += H) { B.Go(0.f, 1.f, true); F.Angle += Turned(C.Yaw - Was); Was = C.Yaw; const float Q = F.Angle * 57.2958f; if (Q >= 90.f && F.To90 == 0.f) F.To90 = F.Time; if (Q >= 180.f && F.To180 == 0.f) F.To180 = F.Time; F.Room = std::max(F.Room, A.Dist(C.At)); } F.Angle *= 57.2958f; return F;
}
struct Scrape { float Kept = 0.f, Off = 0.f, Worst = 9.f; };
static Scrape Glance(Bench& B, EAuto M, float Angle, float Speed) { // into a straight wall at x = 60, foot down, wheel straight
	Auto& C = B.Sit(M, true, {60.f - 1.f - 12.f * std::sin(Angle) - 2.f, 200.f}, -Angle, Speed); Scrape S; float Since = -1.f; for (int K = 0; K < 60 * 5 && Since < 1.f; ++K) { B.Go(0.5f); if (C.Impact > 0.5f && Since < 0.f) Since = 0.f; if (Since >= 0.f) { Since += H; S.Worst = std::min(S.Worst, Len(C.V) / Speed); } } S.Kept = Len(C.V) / Speed; S.Off = std::fabs(Turned(C.Yaw)) * 57.2958f; return S;
}
// Seconds of holding the gas until the car drives again. How: 0 nose in the wall, 1 wedged between wall and cars, 2 on its side, 3 on its roof
static float Recover(Bench& B, EAuto M, int How) {
	Auto& Me = B.Sit(M, true, How < 2 ? Pt{60.f - AutoDefs[size_t(M)].Long - 0.05f, 200.f} : Pt{0.f, 200.f}, How < 2 ? -1.5708f : 0.f); if (How == 1) for (float S : {-1.f, 1.f}) { const int I = B.D->AddCar(EAuto::Sedan, {56.9f, 200.f + S * 2.4f}, -1.5708f, EDriver::None); B.D->Cars[size_t(I)].bSleep = true; }
	Auto& C = B.D->Cars[size_t(B.D->Mine)]; (void)Me; if (How > 1) { C.Tip = How == 2 ? 1.5f : 3.1f; C.Upset = 0.f; } const Pt A = C.At; float S = 0.f; while (S < 20.f && !(C.Tip == 0.f && C.Freeing <= 0.f && Len(C.V) > 2.5f && (How > 1 || C.At.Dist(A) > 1.5f))) { B.Go(1.f, How < 2 ? 0.6f : 0.f); S += H; }
	for (Auto& O : B.D->Cars) if (&O != &C) O.bGhost = true; return S;
}
static void Table(Bench& B) {
	const EAuto Ms[4] = {EAuto::Sedan, EAuto::Getaway, EAuto::Taxi, EAuto::Truck};
	const auto Row = [&](const char* Name, const char* Form, auto&& F) { std::printf("| %s |", Name); for (EAuto M : Ms) { std::printf(" "); std::printf(Form, double(F(M))); std::printf(" |"); } std::printf("\n"); };
	std::printf("| Car metric | Black sedan | Getaway sedan | Taxi | Delivery truck |\n|---|---|---|---|---|\n");
	Row("0 to 40 mph, dry", "%.1f s", [&](EAuto M) { return To40(B, M, false); }); Row("0 to 40 mph, wet", "%.1f s", [&](EAuto M) { return To40(B, M, true); });
	Row("Top speed", "%.0f mph", [&](EAuto M) { return TopSpeed(B, M) / Mph; });
	Row("Braking from 40 mph, dry", "%.1f m", [&](EAuto M) { return StopFrom(B, M, false, 40.f * Mph); }); Row("Braking from 40 mph, wet", "%.1f m", [&](EAuto M) { return StopFrom(B, M, true, 40.f * Mph); });
	for (float V : {10.f, 25.f, 40.f}) { char N[64]; std::snprintf(N, 64, "Turning circle at %.0f mph, wet", double(V)); Row(N, "%.1f m", [&](EAuto M) { return Circle(B, M, true, V * Mph); }); }
	for (float V : {25.f, 35.f}) { char N[80]; std::snprintf(N, 80, "Handbrake turn from %.0f mph, wet: angle", double(V)); Row(N, "%.0f degrees", [&](EAuto M) { return HandTurn(B, M, true, V * Mph).Angle; }); std::snprintf(N, 80, "Handbrake turn from %.0f mph, wet: time", double(V)); Row(N, "%.1f s", [&](EAuto M) { return HandTurn(B, M, true, V * Mph).Time; }); std::snprintf(N, 80, "Handbrake turn from %.0f mph, wet: first 90 degrees", double(V)); Row(N, "%.2f s", [&](EAuto M) { return HandTurn(B, M, true, V * Mph).To90; }); }
	for (float A : {15.f, 30.f, 45.f, 60.f}) { char N[64]; std::snprintf(N, 64, "Speed kept 1 s after a wall at %.0f degrees", double(A)); Row(N, "%.0f %%", [&](EAuto M) { return Glance(B, M, A / 57.2958f, 15.f).Kept * 100.f; }); }
	const char* Hows[4] = {"Back on the road, nose in a wall", "Back on the road, wedged in", "Back on the road, on its side", "Back on the road, on its roof"}; for (int K = 0; K < 4; ++K) Row(Hows[K], "%.1f s", [&](EAuto M) { return Recover(B, M, K); });
}
static void Metrics(Bench& B) {
	for (EAuto M : {EAuto::Sedan, EAuto::Getaway, EAuto::Taxi, EAuto::Truck}) {
		const bool bTruck = M == EAuto::Truck; const float Dry = To40(B, M, false), Damp = To40(B, M, true); T(Dry > (bTruck ? 8.f : 3.4f) && Dry < (bTruck ? 11.5f : 6.f)); T(Damp >= Dry && Damp < Dry * 1.25f);
		const float V = TopSpeed(B, M) / Mph; T(bTruck ? V > 38.f && V < 48.f : V > 52.f && V < 68.f);
		const float A = StopFrom(B, M, false, 40.f * Mph), Z = StopFrom(B, M, true, 40.f * Mph); T(A > 12.f && A < 21.f); T(Z > A * 1.12f && Z < A * 1.45f);
		const float C1 = Circle(B, M, true, 10.f * Mph), C2 = Circle(B, M, true, 25.f * Mph), C3 = Circle(B, M, true, 40.f * Mph); T(C1 > 10.f && C1 < 13.5f); T(C2 > C1 * 2.f && C2 < 42.f); T(C3 > C2 && C3 < 90.f);
		const Flick F = HandTurn(B, M, true, 25.f * Mph), G = HandTurn(B, M, true, 35.f * Mph); T(F.Angle > 150.f && F.Angle < 210.f && F.Time < 2.8f && F.To90 < 1.2f); T(G.Angle > 180.f && G.Time < 3.5f && G.To90 < 1.2f && G.Room < 28.f);
		T(Glance(B, M, 0.2618f, 15.f).Kept > 0.9f); T(Glance(B, M, 0.5236f, 15.f).Kept > 0.75f); T(Glance(B, M, 0.5236f, 15.f).Worst > 0.5f); T(Glance(B, M, 0.7854f, 15.f).Kept > 0.5f);
		T(Recover(B, M, 0) < 4.f); T(Recover(B, M, 1) < (bTruck ? 7.f : 4.f)); T(Recover(B, M, 2) < 4.5f); T(Recover(B, M, 3) < 5.f);
	}
}
// The same drive at 30, 60 and 144 pictures a second: gas, two bends, handbrake, wall, reverse.
struct Trip { Pt At; float Yaw = 0.f, Speed = 0.f, Health = 0.f, Worst = 0.f; };
static Trip Drive_(int Fps) {
	Bench B(true); Auto& C = B.Sit(EAuto::Sedan, true, {40.f, 60.f}); Trip R; double Time = 0.; Pt Was = B.D->ShownAt(C); float Step = 0.f;
	for (int K = 0; K < 14 * Fps; ++K) {
		const float S = float(K) / float(Fps); B.D->Wheel = {S < 9.f ? 1.f : S < 10.5f ? -1.f : S < 13.f ? -0.8f : 0.f, S < 3.f ? 0.f : S < 4.f ? 0.8f : S < 5.f ? -0.7f : S < 7.f ? 0.f : S < 7.5f ? 1.f : S < 9.f ? -0.5f : 0.f, S > 7.f && S < 7.5f, false}; B.D->Tick(1.f / float(Fps)); B.D->Cues.clear(); Time += 1. / Fps;
		const Pt P = B.D->ShownAt(C); const float Go = P.Dist(Was) * float(Fps); if (S > 1.f && S < 6.f) R.Worst = std::max(R.Worst, std::fabs(Go - Step)); Step = Go; Was = P; // how evenly the picture moves
	}
	R.At = C.At; R.Yaw = C.Yaw; R.Speed = C.Speed(); R.Health = C.Health; return R;
}
static void Rates() {
	const Trip A = Drive_(60); for (int Fps : {30, 144}) { const Trip Q = Drive_(Fps); std::printf("%d frames a second: ends %.2f m and %.1f degrees from the drive at 60, speed %.2f against %.2f m/s, largest change of speed between two pictures %.2f m/s\n", Fps, double(Q.At.Dist(A.At)), double(std::fabs(Turned(Q.Yaw - A.Yaw)) * 57.2958f), double(Q.Speed), double(A.Speed), double(Q.Worst)); T(Q.At.Dist(A.At) < 1.f); T(std::fabs(Turned(Q.Yaw - A.Yaw)) < 0.06f); T(std::fabs(Q.Speed - A.Speed) < 0.3f); T(std::fabs(Q.Health - A.Health) < 0.02f); T(Q.Worst < 0.9f); }
}
static void Body(Bench& B) { // what the springs, the gears and the rails do
	{ Auto& C = B.Sit(EAuto::Sedan, false); float Least = 0.f, Most = 0.f, Dive = 0.f; int Gears = 1, Shifts = 0; for (int K = 0; K < 60 * 12; ++K) { B.Go(1.f); if (C.Gear != Gears) { T(C.Gear == Gears + 1); Gears = C.Gear; ++Shifts; } Most = std::max(Most, C.Pitch); } T(Shifts == 2 && Gears == 3); for (int K = 0; K < 60; ++K) { B.Go(-1.f); Dive = std::min(Dive, C.Pitch); } T(Most > 0.012f); T(Dive < -0.03f && Dive > -0.12f); (void)Least; }
	{ Auto& C = B.Sit(EAuto::Sedan, false, {0.f, 100.f}, 0.f, 15.f); for (int K = 0; K < 60; ++K) B.Hold(15.f, 0.5f); T(C.Spin > 0.2f && C.Roll > 0.03f && C.Roll < 0.16f); T(C.Tip == 0.f); }
	{ Auto& C = B.Sit(EAuto::Sedan, false); for (int K = 0; K < 60 * 3; ++K) B.Go(-1.f); T(C.Speed() < -5.f && C.Speed() > -9.f && C.Gear == -1); for (int K = 0; K < 50; ++K) B.Go(1.f, 0.f); T(C.Speed() > -1.f); } // reverse, and the brake out of it
	{ Auto& C = B.Sit(EAuto::Sedan, true); C.Health = Drive::Limp; for (int K = 0; K < 60 * 8; ++K) B.Go(1.f); T(C.Speed() > 9.f); T(!C.bGhost && B.D->Mine >= 0); } // shot to pieces it still limps
	{ Auto& C = B.Sit(EAuto::Sedan, true, {40.f, 200.f}, -1.5708f, 24.f); for (int K = 0; K < 60 * 4; ++K) B.Go(1.f); T(C.At.X < 60.f); T(C.Health > 0.05f); for (int R = 0; R < 12; ++R) { C.V = Ahead(C.Yaw) * 24.f; for (int K = 0; K < 60; ++K) B.Go(1.f); } T(C.Health >= 0.059f && C.At.X < 60.f); } // walls hurt but never strand, and nothing goes through
	for (bool bWet : {false, true}) { // rails under every wheel: the car turns wider, and more so in the rain
		float Way[2]; for (int On = 0; On < 2; ++On) { B.D->Rails.clear(); if (On) for (float X = -30.f; X < 30.f; X += 0.14f) B.D->Rails.push_back({{X, 90.f}, {X, 400.f}}); Auto& C = B.Sit(EAuto::Sedan, bWet, {0.f, 100.f}, 0.f, 14.f); for (int K = 0; K < 90; ++K) B.Hold(14.f, 1.f); Way[On] = std::fabs(C.Yaw); } B.D->Rails.clear(); T(Way[1] < Way[0] * (bWet ? 0.8f : 0.95f)); T(Way[1] > Way[0] * 0.25f);
	}
}
static void City() { // in the real streets, emptied
	Bench B(false, true); Drive& D = *B.D;
	{ Auto& C = B.Sit(EAuto::Sedan, true, {-10.f, -10.1f}, -1.5708f, 12.f); float Low = 9.f, High = -9.f; for (int K = 0; K < 60 * 3; ++K) { B.Go(0.4f, K > 20 && K < 60 ? 0.7f : 0.f); T(D.Fits(C, C.At, C.Yaw, 0.12f)); Low = std::min(Low, C.Heave); High = std::max(High, C.Heave); } T(Low < -0.1f); }
	for (int S = 0; S < 60; ++S) { // blind driving for eight seconds from sixty places: never in a wall, never through one, never stranded
		Dice R(uint32_t(S * 77 + 5)); Pt P; float Yaw = 0.f; for (int Q = 0; Q < 400; ++Q) { P = {R.In(-100.f, 113.f), R.In(-83.f, 63.f)}; Yaw = R.In(-3.14f, 3.14f); Auto Try; Try.At = P; if (D.KindOf(P) == 0 && D.Fits(Try, P, Yaw, -0.2f)) { bool bFree = true; for (const Auto& O : D.Cars) bFree = bFree && (O.bGhost || O.At.Dist(P) > 7.f); if (bFree) break; } }
		Auto& C = B.Sit(EAuto::Sedan, true, P, Yaw); int In = 0; Pt Was = C.At; float Jump = 0.f, Steer = 0.f; for (int K = 0; K < 60 * 8; ++K) { if (K % 40 == 0) Steer = R.In(-1.f, 1.f); B.Go(1.f, Steer, R.Below(200) == 0); In += !D.Fits(C, C.At, C.Yaw, 0.12f); Jump = std::max(Jump, C.At.Dist(Was)); Was = C.At; } T(In == 0); T(Jump < 0.75f); T(C.Health > 0.05f);
	}
	{ // in through the door, out to the pavement, back in
		Auto& C = B.Sit(EAuto::Sedan, true, {-10.f, -10.1f}, -1.5708f); T(D.CanLeave()); T(D.Leave()); T(D.Mine < 0); const Pt Out = D.Me.At; T(D.Flat.At(Out) > 0.3f); T(Out.Dist(C.At) < 4.f); for (int K = 0; K < 60; ++K) D.Step(); D.SetFoot(Out, {0.f, 1.f}, 0.f, false, false); float S = 0.f; for (int K = 0; K < 300 && D.Mine < 0; ++K) { D.SetFoot(Out, {0.f, 1.f}, 0.f, false, false, true); S = D.Enter(H); D.Step(); } T(S >= 1.f && D.Mine >= 0); C.V = Ahead(C.Yaw) * 12.f; T(!D.CanLeave()); T(!D.Leave()); }
}
static bool Away(Drive& D, float Gas, float Turn, float Most) { // holds one input until the car is 3 m from where it was
	const Pt A = D.Cars[size_t(D.Mine)].At; for (float S = 0.f; S < Most; S += H) { D.Wheel = {Gas, Turn, false, false}; D.Step(); D.Cues.clear(); D.Meets.clear(); if (D.Mine < 0 || D.Cars[size_t(D.Mine)].At.Dist(A) > 3.f) return true; } return false;
}
static void Wedged() { // a thousand places close to walls and standing cars: held gas brings it out within ten seconds, and so does held reverse
	Bench B(false, true); Drive& D = *B.D; Dice R(3); int Runs = 0, Gas = 0, Back = 0, Both = 0; D.Mine = D.AddCar(EAuto::Sedan, {0.f, -10.f}, 0.f, EDriver::Player); Auto& C = D.Cars[size_t(D.Mine)];
	for (int K = 0; Runs < 1000 && K < 400000; ++K) {
		C.Model = EAuto(int(EAuto::Sedan) + Runs % 5); const Pt P = Runs % 4 == 0 ? Pt{R.In(-108.f, -97.f), R.In(43.f, 57.f)} : Pt{R.In(-106.f, 118.f), R.In(-90.f, 68.f)}; const float Y = R.In(-3.14f, 3.14f); if (D.Flat.At(P) > 2.4f || !D.Fits(C, P, Y)) continue;
		const AutoDef& M = Drive::Def(C); const Pt F = Ahead(Y), L = LeftOf(F); bool bFree = true; for (const Auto& O : D.Cars) if (&O != &C && !O.bGhost && O.At.Dist(P) < 7.f) for (float U = -1.f; U < 1.1f; U += 0.25f) for (float V : {-1.f, 0.f, 1.f}) bFree = bFree && Drive::Gap(O, P + F * (U * M.Long) + L * (V * M.Wide)) > 0.f; if (!bFree || B.W.Path({2.f, -2.f}, P).empty()) continue;
		++Runs; Auto New; New.Id = C.Id; New.Model = C.Model; New.By = EDriver::Player; New.At = New.Was = New.Anchor = P; New.Yaw = New.YawWas = New.AnchorYaw = Y; C = New; const auto Was = D.Cars; bool bOut[2]; for (int Q = 0; Q < 2; ++Q) { std::copy(Was.begin(), Was.end(), D.Cars.begin()); bOut[Q] = Away(D, Q ? -1.f : 1.f, 0.f, 10.f); } std::copy(Was.begin(), Was.end(), D.Cars.begin());
		Gas += !bOut[0]; Back += !bOut[1]; Both += !bOut[0] && !bOut[1]; if (!bOut[0] || !bOut[1]) std::printf("   %s holds the %s at %.2f %.2f, yaw %.2f\n", bOut[0] ? "backwards" : bOut[1] ? "forwards" : "both ways", M.Name, double(P.X), double(P.Y), double(Y)); }
	std::printf("from %d places close to a wall, not 3 m away after 10 s: %d with gas alone, %d with reverse alone, %d with either\n", Runs, Gas, Back, Both); T(Runs == 1000); T(Both == 0); T(Gas <= 5); T(Back <= 5);
}
static void Blind() { // somebody who presses anything for six minutes, in the towns that once held a car for good. Whenever it stands, the gas or else the reverse gets it out
	int Stood = 0, Held = 0; for (uint32_t Seed : {9303u, 9304u, 9308u, 9314u, 9328u, 9335u}) {
		Heist Hs(Seed, EHardness::Normal, {}); World W(Hs.Map); auto D = std::make_unique<Drive>(W, Seed, EHardness((Seed - 9301) % 3)); Dice R(Seed * 31 + 1); const EAuto M = std::array{EAuto::Sedan, EAuto::Getaway, EAuto::Taxi, EAuto::Truck}[(Seed - 9301) % 4]; Pt A; float Still = 0.f, Left = 0.f; Controls In;
		for (float S = 0.f; S < 360.f; S += H) {
			if (D->Mine < 0) { for (int K = 0; K < 4000; ++K) { Auto Try; Try.Model = M; Try.At = {R.In(-104.f, 117.f), R.In(-87.f, 66.f)}; const float Y = R.In(-3.14f, 3.14f); bool bFree = D->Fits(Try, Try.At, Y, -0.1f); for (const Auto& O : D->Cars) bFree = bFree && (O.bGhost || O.At.Dist(Try.At) > 6.f); if (!bFree || W.Path({2.f, -2.f}, Try.At).empty()) continue; D->SeatIn(D->AddCar(M, Try.At, Y, EDriver::None)); A = Try.At; break; } Still = 0.f; if (D->Mine < 0) break; }
			if ((Left -= H) <= 0.f) { Left = R.In(0.3f, 3.f); In = {R.Unit() < 0.68f ? 1.f : -1.f, R.Unit() < 0.4f ? 0.f : R.Unit() < 0.5f ? 1.f : -1.f, R.Unit() < 0.08f, false}; } D->Wheel = In; D->Step(); D->Cues.clear(); D->Meets.clear(); if (D->Mine < 0) continue;
			const Pt P = D->Cars[size_t(D->Mine)].At; if (P.Dist(A) > 1.5f) { A = P; Still = 0.f; } else if ((Still += H) > 2.f) { ++Stood; const float G = Stood & 1 ? 1.f : -1.f; if (!Away(*D, G, 0.f, 10.f) && !Away(*D, -G, 0.f, 10.f)) { ++Held; std::printf("   held at %.2f %.2f, seed %u\n", double(P.X), double(P.Y), Seed); } Still = 0.f; if (D->Mine >= 0) A = D->Cars[size_t(D->Mine)].At; }
		} }
	std::printf("36 minutes of blind driving: stood %d times, held %d times\n", Stood, Held); T(Stood > 100); T(Held == 0);
}
static void Touching() { // the same careless driver in cars from the whole list, among parked and moving ones: they shove each other, and none drives into another
	float Most = 0.f, Leap = 0.f, Glide = 0.f; int Deep = 0; for (uint32_t Seed : {51006u, 51011u, 51013u, 51022u, 51025u, 51033u, 51043u, 51047u, 52000u, 52040u}) {
		Heist Hs(Seed, EHardness::Normal, {}); World W(Hs.Map); auto D = std::make_unique<Drive>(W, Seed, EHardness(Seed % 3)); Dice R(Seed * 31 + 1); const EAuto M = std::array{EAuto::Getaway, EAuto::Taxi, EAuto::Truck}[Seed % 3]; float Left = 0.f, Slid = 0.f; Controls In;
		for (float S = 0.f; S < 240.f; S += H) {
			for (int K = 0; D->Mine < 0 && K < 4000; ++K) { Auto Try; Try.Model = M; Try.At = {R.In(-104.f, 117.f), R.In(-87.f, 66.f)}; const float Y = R.In(-3.14f, 3.14f); bool bFree = D->Fits(Try, Try.At, Y, -0.1f); for (const Auto& O : D->Cars) bFree = bFree && (O.bGhost || O.At.Dist(Try.At) > 6.5f); if (bFree && !W.Path({2.f, -2.f}, Try.At).empty()) D->SeatIn(D->AddCar(M, Try.At, Y, EDriver::None)); } if (D->Mine < 0) break;
			if ((Left -= H) <= 0.f) { Left = R.In(0.3f, 3.f); In = {R.Unit() < 0.68f ? 1.f : -1.f, R.Unit() < 0.4f ? 0.f : R.Unit() < 0.5f ? 1.f : -1.f, R.Unit() < 0.08f, false}; } const int I = D->Mine; const Pt A = D->Cars[size_t(I)].At; D->Wheel = In; D->Step(); D->Cues.clear(); D->Meets.clear(); if (D->Mine != I) continue;
			const Auto& C = D->Cars[size_t(I)]; const float Z = D->Into(C); Most = std::max(Most, Z); Deep += Z > 0.15f; Leap = std::max(Leap, C.At.Dist(A)); Slid = C.Freeing > 0.f ? Slid + H : 0.f; Glide = std::max(Glide, Slid);
		} }
	std::printf("40 minutes among other cars: deepest %.2f m into one, %d steps over 0.15 m, longest step %.2f m, longest slide out of a wall %.1f s\n", double(Most), Deep, double(Leap), double(Glide)); T(Most < 0.15f); T(Deep == 0); T(Leap < 0.7f); T(Glide < 2.5f);
}
static void Lanes() { // traffic starts on the road and never on top of somebody
	int Off = 0, Moving = 0, Touch = 0; for (uint32_t Seed = 1; Seed <= 24; ++Seed) {
		Heist Hs(Seed, EHardness::Normal, {}); World W(Hs.Map); auto D = std::make_unique<Drive>(W, Seed, EHardness::Normal); D->SetFoot({2.f, -2.2f}, {0.f, 1.f}, 0.f, false, false); const auto Check = [&] { for (const Auto& C : D->Cars) if (!C.bGhost && C.By == EDriver::Traffic) { ++Moving; Off += D->KindOf(C.At) != 0; Touch += Len(C.V) > 0.5f && Drive::Gap(C, D->Me.At) < 0.1f; } }; Check(); for (int K = 0; K < 60; ++K) D->Step(); Check();
	} std::printf("traffic: %d cars seen in 24 towns, %d off the road, %d on the player\n", Moving, Off, Touch); T(Moving > 300); T(Off == 0); T(Touch == 0);
}
static void Standing() { // somebody on foot in the middle of a lane: the traffic waits
	float Over = 0.f; int Near = 0; for (uint32_t Seed = 1; Seed <= 6; ++Seed) {
		Heist Hs(Seed, EHardness::Normal, {}); World W(Hs.Map); auto D = std::make_unique<Drive>(W, Seed, EHardness::Normal); const Pt P{Seed & 1 ? 20.f : -50.f, Seed & 2 ? -8.3f : -11.9f}; for (int K = 0; K < 60 * 25; ++K) { D->SetFoot(P, {1.f, 0.f}, 0.f, false, false); D->Step(); D->Cues.clear(); for (const Auto& C : D->Cars) if (!C.bGhost) { const float G = Drive::Gap(C, P); if (C.By == EDriver::Traffic && G < 6.f) ++Near; if (Len(C.V) > 0.3f) Over = std::max(Over, -G); } }
	} std::printf("standing in a lane: %d steps with a car within 6 m, deepest %.2f m into the player\n", Near, double(Over)); T(Near > 100); T(Over < 0.05f);
}
static void Gray() { // the plain test room: no lanes, no traffic, no people
	Room Shop{Heist(1, EHardness::Easy, {}).Map}; World W(Shop, true); auto D = std::make_unique<Drive>(W, 1, EHardness::Easy); D->T.Traffic = D->T.People = 0; D->bDispatch = false; D->bRain = false; for (int K = 0; K < 30; ++K) D->Step(); int I = -1; for (size_t K = 0; K < D->Cars.size(); ++K) if (!D->Cars[K].bGhost) I = int(K); T(I >= 0); if (I < 0) return;
	T(D->Cars.size() == 1); D->SeatIn(I); Auto& C = D->Cars[size_t(I)]; const Pt A = C.At; T(D->KindOf(A) == 1); for (int K = 0; K < 60 * 2; ++K) { D->Wheel = {0.6f, 0.f, false, false}; D->Step(); D->Cues.clear(); T(D->Fits(C, C.At, C.Yaw, 0.12f)); } T(C.At.Dist(A) > 5.f); T(std::fabs(C.Heave) < 0.05f);
	float Way[2]; int N = 0; for (Pt P : {Pt{86.f, 54.f}, Pt{86.f, 43.f}}) { C.At = C.Was = P; C.Yaw = C.YawWas = -1.5708f; C.V = {11.f, 0.f}; C.Spin = 0.f; const Pt S = P; for (int K = 0; K < 200 && C.Speed() > 0.1f; ++K) { D->Wheel = {-1.f, 0.f, false, false}; D->Step(); } Way[N++] = S.Dist(C.At); } std::printf("gray room: stops from 11 m/s in %.1f m dry, %.1f m on the wet patch\n", double(Way[0]), double(Way[1])); T(Way[1] > Way[0] * 1.1f);
}
static void NookTest() { // a driver of the rules, squad cars too, with his nose in the narrow yard at the edge of town: he must back out, not push for ever
	Bench B(false, true); const Pt P{-81.63f, -86.82f}; int Held = 0, Tries = 0; for (float Yaw = -3.1f; Yaw < 3.1f; Yaw += 0.2f) { Auto& C = B.Sit(EAuto::Getaway, true, P, Yaw); float Best = 0.f, Sum = 0.f, Gas = 0.f, Side = 0.f; for (int K = 0; K < 60 * 40 && Best < 2.f; ++K) { if (K % 2 == 0) { const Controls O = B.D->Pilot(C, B.D->Home, 21.5f, 8.f, 1.f / 30.f); Gas = O.Throttle > 0.15f ? 1.f : O.Throttle < -0.15f ? -1.f : 0.f; Sum += O.Steer; Side = Sum > 0.5f ? 1.f : Sum < -0.5f ? -1.f : 0.f; Sum -= Side; } B.Go(Gas, Side); Best = std::max(Best, C.At.Dist(P)); } ++Tries; Held += Best < 2.f; }
	std::printf("nose in the narrow yard: %d of %d drivers stay there\n", Held, Tries); T(Held == 0);
}
static void Penned() { // four places where posts close a car in all round, so that no way out exists: it is lifted over a post, with gas and with reverse, and nobody waits there for ever
	struct { EAuto M; Pt At; float Yaw; } const L[] = {{EAuto::Truck, {46.39f, 52.34f}, 0.17f}, {EAuto::Truck, {-3.244f, 26.567f}, 0.414f}, {EAuto::Truck, {12.469f, -1.541f}, 1.600f}, {EAuto::Truck, {91.020f, 17.041f}, 1.378f}};
	int Kept = 0; float Longest = 0.f, Leap = 0.f; for (uint32_t Seed : {5u, 347u, 5060u, 9295u}) for (const auto& Q : L) for (float Gas : {1.f, -1.f}) {
		Heist Hs(Seed, EHardness::Normal, {}); World W(Hs.Map); auto D = std::make_unique<Drive>(W, Seed, EHardness::Normal); D->SeatIn(D->AddCar(Q.M, Q.At, Q.Yaw, EDriver::None)); const int I = D->Mine; float S = 0.f; for (; S < 12.f && D->Mine == I && D->Cars[size_t(I)].At.Dist(Q.At) < 3.f; S += H) { const Pt A = D->Cars[size_t(I)].At; D->Wheel = {Gas, 0.f, false, false}; D->Step(); D->Cues.clear(); D->Meets.clear(); Leap = std::max(Leap, D->Cars[size_t(I)].At.Dist(A)); } Kept += S >= 12.f; Longest = std::max(Longest, S); }
	std::printf("penned in between posts: %d of 32 stay there, longest %.1f s, longest step %.2f m\n", Kept, double(Longest), double(Leap)); T(Kept == 0); T(Leap < 0.7f);
}
static void Halfway() { // while the car slides out of a wall he stays in it; then he gets out, it stands where it is, and nothing of the way is left for this car or the next
	Bench B(false, true); Drive& D = *B.D; const Pt P{-81.63f, -86.82f}; int Glides = 0, Early = 0, Kept = 0, Wrong = 0; float Longest = 0.f; for (float Yaw = -3.1f; Yaw < 3.1f; Yaw += 0.2f) {
		Auto* C = &B.Sit(EAuto::Getaway, true, P, Yaw); const int I = D.Mine; for (int K = 0; K < 60 * 8 && C->Freeing <= 0.f; ++K) B.Go(1.f); if (C->Freeing <= 0.f) continue; ++Glides; Early += D.Leave(); float S = 0.f; while (C->Freeing > 0.f && S < 9.f) { B.Go(0.f); S += H; } Longest = std::max(Longest, S); Kept += !D.Leave(); C = &D.Cars[size_t(I)];
		const Pt A = C->At; for (int K = 0; K < 60; ++K) D.Step(); Wrong += C->At.Dist(A) > 0.6f; const Pt E = C->At; D.SeatIn(I); for (int K = 0; K < 60; ++K) B.Go(0.f); Wrong += D.Cars[size_t(I)].At.Dist(E) > 0.6f || D.Cars[size_t(I)].Freeing > 0.f; }
	std::printf("getting out while it slides free: %d slides, longest %.1f s, out too early %d, not out afterwards %d, moved by itself %d\n", Glides, double(Longest), Early, Kept, Wrong); T(Glides > 5); T(Early == 0); T(Kept == 0); T(Wrong == 0); T(Longest < 2.5f);
}
static void Corner() { // pressed into the outer corner of the town, where the car no longer fits: gas or reverse must bring it out again
	Bench B(false); int Held = 0, Tries = 0; for (const Pt P : {Pt{117.48f, -85.84f}, Pt{116.66f, -86.91f}}) for (int M = 0; M < 4; ++M) for (float Yaw : {0.f, 0.8f, 1.57f, 2.4f, 3.14f, 3.9f, 4.71f, 5.5f}) { float Best = 0.f; for (float Way : {1.f, -1.f}) { Auto& C = B.Sit(EAuto(M), true, P, Yaw); for (int K = 0; K < 60 * 9; ++K) { B.Go(Way); Best = std::max(Best, C.At.Dist(P)); } } ++Tries; Held += Best < 3.f; }
	std::printf("pressed into the corner of the town: %d of %d stay there\n", Held, Tries); T(Held == 0);
}
struct Trip3 { float X, Y, Turn; };
static void Doors() { // getting out beside walls, benches and posts: he stands on free ground
	Bench B(false); Drive& D = *B.D; Dice R(41); int Outs = 0, Into = 0, Penned_ = 0; const Trip3 Known[] = {{-66.97f, 18.40f, -93.f}, {-26.57f, 23.28f, 135.f}, {-70.80f, -81.84f, 0.f}, {79.2f, 65.3f, 50.f}};
	for (int K = 0; K < 1500; ++K) { Auto Try; Try.Model = EAuto(K % 4); float Y = 0.f; bool bOk = false; if (K < 4) { Try.At = {Known[K].X, Known[K].Y}; Try.Model = EAuto::Sedan; Y = Known[K].Turn * 0.0174533f; bOk = D.Fits(Try, Try.At, Y, 0.f); } for (int Q = 0; K > 3 && Q < 3000 && !bOk; ++Q) { Try.At = {R.In(-105.f, 118.f), R.In(-88.f, 67.f)}; Y = R.In(-3.14f, 3.14f); bOk = D.Flat.At(Try.At) < 1.6f && D.Fits(Try, Try.At, Y, 0.f) && !D.W.Path({2.f, -2.f}, Try.At).empty(); }
		if (!bOk) continue; for (Auto& C : D.Cars) C.bGhost = true; B.Sit(Try.Model, true, Try.At, Y); if (!D.Leave()) continue; ++Outs; Into += !D.W.Free(D.Me.At, 0.2f); if (!D.Away(D.Me.At)) { ++Penned_; std::printf("  penned in at %.2f %.2f by a car of kind %d at %.2f %.2f turned %.0f\n", double(D.Me.At.X), double(D.Me.At.Y), int(Try.Model), double(Try.At.X), double(Try.At.Y), double(Y * 57.3f)); } }
	std::printf("getting out: %d times, %d of them into something, %d penned in between the car and a wall\n", Outs, Into, Penned_); T(Outs > 1200); T(Into == 0); T(Penned_ <= Outs / 500);
}
static void Boxed_() { // held by a squad car: whoever hops out and in again is pulled out no later than whoever stays seated
	float Took[2] = {}; for (int Hop = 0; Hop < 2; ++Hop) { Bench B(false); Drive& D = *B.D; B.Sit(EAuto::Getaway, true, {-40.f, -8.f}, 0.f); const int I = D.Mine, Q = D.AddCar(EAuto::Squad, {-40.f, -12.f}, 0.f, EDriver::Police); float In = 0.f; bool bOut = false;
		for (int K = 0; K < 60 * 60 && !bOut; ++K) { D.Heat = 3; D.Known = 1.f; D.Cars[size_t(Q)].V = {}; D.Cars[size_t(Q)].At = {-40.f, -12.f}; if (D.Mine >= 0) In += H; const bool bSat = D.Mine >= 0; B.Go(0.f); bOut = bSat && D.Mine < 0; if (!bOut && Hop) { if (D.Mine >= 0 && K % 150 == 149) D.Leave(); else if (D.Mine < 0 && K % 150 == 30) D.SeatIn(I); } } Took[Hop] = bOut ? In : 99.f; }
	std::printf("boxed in: out of the car after %.1f s seated, %.1f s when he hops out and in\n", double(Took[0]), double(Took[1])); T(Took[0] < 10.f); T(Took[1] < Took[0] + 1.f);
}
static void View_() { // the view behind the car opens with the speed, leans in a turn and shakes after a hit (a comment in the middle of the line once swallowed all three)
	Bench B(true); B.Sit(EAuto::Getaway, false); for (int K = 0; K < 240; ++K) B.Go(0.f); T(B.D->Cam.Fov < 62.f); for (int K = 0; K < 900 && B.Car().Speed() < 20.f; ++K) B.Go(1.f); for (int K = 0; K < 90; ++K) B.Hold(20.f, 0.f); T(B.D->Cam.Fov > 70.f); for (int K = 0; K < 40; ++K) B.Hold(20.f, 0.5f); T(std::fabs(B.D->Cam.Roll) > 0.005f); B.Car().Impact = 6.f; B.Go(0.f); T(B.D->Cam.Shake > 0.2f);
}
static void Parts() { // what he buys for his own sedan: felt from the next step on, each with a price at the wheel, and on no other car
	Bench B(true); Drive& D = *B.D; struct Feel { float To, Top, Wet, Turn, Bags, Hurt; }; const EAuto G = EAuto::Getaway;
	const auto Wall = [&](EAuto M) { Auto& C = B.Sit(M, false, {60.f - AutoDefs[size_t(M)].Long - 4.f, 200.f}, -1.5708f, 16.f); for (int K = 0; K < 60; ++K) B.Go(0.f); return 1.f - C.Health; };
	const auto Loaded = [&](EAuto M) { Auto& C = B.Sit(M, false); C.Bags = 8; float S = 0.f; while (C.Speed() < 40.f * Mph && S < 30.f) { B.Go(1.f); S += H; } C.Bags = 0; return S; };
	const auto Hold = [&](EAuto M) { Auto& C = B.Sit(M, true, {-20.f, 200.f}, 0.f, 15.f); float V = 0.f, W = 0.f; for (int K = 0; K < 60 * 5; ++K) { B.Hold(15.f, 1.f); if (K > 120) { V += Len(C.V); W += std::fabs(C.Spin); } } return 2.f * V / std::max(.01f, W); };
	const auto Try = [&](EAuto M) { return Feel{To40(B, M, false), TopSpeed(B, M), StopFrom(B, M, true, 20.f), Hold(M), Loaded(M), Wall(M)}; };
	std::printf("\n| His sedan | 0 to 40 mph, dry | the same with 8 bags | top speed | 45 mph to a stop, wet | tightest circle at 34 mph, wet | a wall at 36 mph costs |\n|---|---|---|---|---|---|---|\n"); Feel F[6]; const uint32_t Bits[6] = {0, CarTyres, CarBoot, CarPlates, CarEngine, 15}; const char* Name[6] = {"as it is", "tyres", "boot", "plates", "engine", "all four"};
	for (int K = 0; K < 6; ++K) { D.CarParts = Bits[K]; D.Step(); F[K] = Try(G); std::printf("| %s | %.2f s | %.2f s | %.1f mph | %.1f m | %.1f m | %.0f %% |\n", Name[K], double(F[K].To), double(F[K].Bags), double(F[K].Top / Mph), double(F[K].Wet), double(F[K].Turn), double(F[K].Hurt * 100.f)); }
	T(F[1].Wet < F[0].Wet * .96f); T(F[1].Turn < F[0].Turn * .96f); T(F[1].Top < F[0].Top - .8f); // tyres: stops and turns better, not as fast
	T(F[2].Bags < F[0].Bags * .97f); T(F[2].Wet > F[0].Wet); // boot: eight bags weigh less, it holds the road less
	T(F[3].Hurt < F[0].Hurt * .8f); T(F[3].To > F[0].To * 1.02f); // plates: it takes more, it starts slower
	T(F[4].To < F[0].To * .96f); T(F[4].Top > F[0].Top + 1.f); T(F[4].Hurt > F[0].Hurt * 1.05f); // engine
	T(F[5].Hurt < F[0].Hurt); for (const EAuto M : {EAuto::Sedan, EAuto::Taxi}) { D.CarParts = 0; D.Step(); const Feel A = Try(M); D.CarParts = 15; D.Step(); const Feel Z = Try(M); T(!std::memcmp(&A, &Z, sizeof(Feel))); } // a borrowed car drives as it was built
	D.CarParts = 0; D.Step(); const Feel Off = Try(G); T(!std::memcmp(&Off, &F[0], sizeof(Feel))); // taken off again: as before
	{ Auto& C = B.Sit(G, false, {}, 0.f, 10.f); B.Go(1.f); const float A = C.Speed(); B.Go(1.f); const float One = C.Speed() - A; D.CarParts = CarEngine; const float Q = C.Speed(); B.Go(1.f); T(C.Speed() - Q > One * 1.05f); D.CarParts = 0; } // while he drives
}
static void OwnCar() { // his own sedan waits in the yard: he gets in and it is no theft, and it stands in nobody's way
	Bench B(false, true); Drive& D = *B.D; D.SetFoot(D.Hideout, D.HideoutFace, 0.f, false, false); const int I = D.BringOwnCar(); T(I >= 0); if (I < 0) return; const Pt At = D.Cars[size_t(I)].At; T(Drive::His(D.Cars[size_t(I)])); T(D.BringOwnCar() == I); T(D.HisCar == D.Cars[size_t(I)].Id); T(D.KindOf(At) == 2); T(D.Home.Far(D.Map.Of(At)) < 1e8f); T(!B.W.Path(D.Hideout, At + Pt{0.f, -2.f}).empty());
	for (int K = 0; K < 60 * 90; ++K) { D.Step(); } T(!D.Cars[size_t(I)].bGhost); T(D.Cars[size_t(I)].At.Dist(At) < .05f); D.Cues.clear(); D.SetFoot(B.W.Nearest(At + Pt{0.f, -1.5f}), {0.f, 1.f}, 0.f, false, false); for (int K = 0; K < 100 && D.Mine < 0; ++K) { D.Step(); D.Enter(H); } T(D.Mine == I); bool bTheft = false; for (const DriveCue& C : D.Cues) bTheft |= C.What == EDriveCue::CarTaken; T(!bTheft); T(D.Heat == 0); D.Wheel = {}; for (int K = 0; K < 90; ++K) D.Step();
	const auto Goes = [&](Pt To) { Flow F; F.Start(D.Map, To); F.Finish(D.Map); return F.Far(D.Map.Of(At)); }; for (const StoreSpot& Q : StoreSpots) { const float Far = Goes({Q.X, Q.Y}); std::printf("from the yard by car to %s: %.0f\n", Q.Id, double(Far)); T(Far < 1e8f); }
	D.Leave(); for (int K = 0; K < 60; ++K) D.Step(); D.Cars[size_t(I)].Health = .1f; T(D.Wrecked()); const int N = D.BringOwnCar(); T(N >= 0 && D.Cars[size_t(N)].Health == 1.f); T(!D.Wrecked()); int His_ = 0; for (const Auto& C : D.Cars) His_ += !C.bGhost && Drive::His(C); T(His_ == 1);
}
static void Pushing() { // Quay Road, the real run of 2027-01-01: full gas, a hurt engine and eight bags behind two parked cars in a row. He pushes them out of the way, he does not creep behind them at walking pace
	float Worst[2] = {}; int Runs = 0, Far = 0; for (int Law = 0; Law < 2; ++Law) for (const float X : {-101.6f, -101.f, -100.4f}) for (const float Turn : {-0.35f, 0.f, 0.35f, 0.7f}) {
		Bench B(false, true); Drive& D = *B.D; { Auto& C = B.Sit(EAuto::Getaway, true, {X, 11.5f}, Turn); C.Health = 0.28f; C.Bags = 8; } if (Law) for (int K = 0; K < 2; ++K) { Auto& O = D.Cars[size_t(D.AddCar(EAuto::Squad, {K ? -98.f : -101.f, 4.5f - 6.5f * float(K)}, 0.f, EDriver::Police))]; O.Crew = 2; }
		++Runs; float Slow = 0.f; for (int K = 0; K < 60 * 25 && D.Mine >= 0; ++K) { if (Law) { D.Heat = 3; D.Known = 1.f; } const Auto& C = B.Car(); if (C.At.Y > 41.5f) { ++Far; break; } const Pt To = Pt{-97.5f, C.At.Y + 12.f} - C.At, F = Ahead(C.Yaw); B.Go(1.f, std::clamp(2.f * std::atan2(Cross(F, To), Dot(F, To)), -1.f, 1.f)); if (D.Mine < 0) { ++Far; break; } Slow = Len(B.Car().V) < 2.5f ? Slow + H : 0.f; Worst[Law] = std::max(Worst[Law], Slow); } }
	std::printf("full gas behind two parked cars: %d tries, %d of them 30 m on or held by the police, longest under 2.5 m/s %.1f s alone, %.1f s with the police behind him\n", Runs, Far, double(Worst[0]), double(Worst[1])); T(Far == Runs); T(Worst[0] < 6.f); T(Worst[1] < 10.f);
	Bench B(true); Drive& D = *B.D; B.Sit(EAuto::Getaway, false); const int I = D.AddCar(EAuto::Sedan, {0.f, 5.6f}, 0.f, EDriver::None); for (int K = 0; K < 60 * 4; ++K) B.Go(1.f); const Pt A = D.Cars[size_t(I)].At; const float V = D.Cars[size_t(I)].Speed(); for (int K = 0; K < 60 * 6; ++K) B.Go(-1.f); T(A.Y > 12.f); T(D.Cars[size_t(I)].bSleep); T(D.Cars[size_t(I)].At.Dist(A) < 2.f + V * V / 5.f); // nobody pushes any more: its brake is on again
}
int main(int Argc, char** Argv) {
	Bench Field(true); Table(Field); if (Argc > 1 && !std::strcmp(Argv[1], "--table")) return 0; std::printf("\n");
	Metrics(Field); Rates(); Body(Field); City(); Lanes(); Wedged(); Blind(); Touching(); Standing(); Gray(); Corner(); NookTest(); Penned(); Halfway(); Doors(); Boxed_(); View_(); Parts(); OwnCar(); Pushing();
	std::printf("drive_tests: %d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0;
}
