// Proves the part of the people in Unreal that has no Unreal in it: puts the bodies on everybody in whole nights played by the test player, and measures them.
// Unreal reads this file too but finds nothing in it: NR_PEOPLE_CHECK is only set here. From the project folder:
//   g++ -std=c++20 -O2 -DNR_PEOPLE_CHECK -ISource/NickelRain -ISource/NickelRain/Core -ISource/NickelRain/Tests/plain -IWeb -ITests Source/NickelRain/Game/NRPeopleCheck.cpp -o people_check && ./people_check
// Against another set of rules: as in Tests/game_check.cpp. Three numbers behind it: how many nights, how many minutes of each, the first night (odd ones are loud).
#ifdef NR_PEOPLE_CHECK
#include "Game/NRGameFlow.h"
#include "Game/NRPeopleAct.h"
#include "Game/NRPeopleLook.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#define private public // the test player hands over what it presses
#include <job_bot.h>
#undef private
using namespace nrp;

static int Pass = 0, Fail = 0;
static void Say(bool bGood, const char* What, double Is, double Most) { std::printf("%s  %-66s %.4f (at most %.4f)\n", bGood ? "ok  " : "FAIL", What, Is, Most); ++(bGood ? Pass : Fail); }
struct Sums { long Frames = 0, Down = 0, Nan = 0, Aims = 0, Pops = 0, Under = 0; double Slid = 0, Walked = 0, Time = 0, MostSlide = 0, MostAim = 0, Reach = 0, MostHand = 0; long Poses[22] = {}, Kinds[13] = {}, Fast = 0, Told = 0; std::map<int, long> Hist, PopOf, SlideOf; } All;
struct One { Mover M; V Heel[2], Ball[2]; bool bWas = false, bDown[2] = {}; float X = 0, Y = 0, Face = 0; V Hip, Skull; long Seen = 0; nr::EPose Pose = nr::EPose::Stand; float Since = 0.f; };

static void Watch(One& O, const nrg::Person& P, float Dt, float Ex, float Ey) {
	O.M.Scale = DressOf(P).Scale; const auto A = std::chrono::steady_clock::now(); O.M.Step(P, Dt, Ex, Ey); All.Time += std::chrono::duration<double>(std::chrono::steady_clock::now() - A).count();
	Mover& M = O.M; ++All.Frames; ++All.Poses[int(P.Pose)]; ++All.Kinds[int(P.Kind)]; O.Since = P.Pose == O.Pose ? O.Since + Dt : 0.f; O.Pose = P.Pose; const Skeleton& R = Rest();
	for (int I = 0; I < Bones; ++I) if (!(std::fabs(M.B.P[I].X) < 9.f && std::fabs(M.B.P[I].Y) < 9.f && std::fabs(M.B.P[I].Z) < 9.f && std::fabs(M.B.D[I].W) <= 1.01f)) { ++All.Nan; break; }
	const float Gone = std::hypot(P.X - O.X, P.Y - O.Y); const bool bUp = P.Pose != nr::EPose::Dead && P.Pose != nr::EPose::Downed && P.Pose != nr::EPose::Tied && P.Pose != nr::EPose::Knees && P.Pose != nr::EPose::Cower && P.Pose != nr::EPose::Revive && P.Pose != nr::EPose::Hurt && P.Pose != nr::EPose::Punch;
	V Hip = M.World(M.B.P[Pelvis]), Skull = M.World(M.B.P[Head]); if (O.bWas && Gone < .3f) { const float Hop = std::max(Len(Hip - O.Hip), Len(Skull - O.Skull)) - Gone; if (Hop > .11f) { ++All.Pops; ++All.PopOf[int(P.Pose)]; } }
	for (int S = 0; S < 2; ++S) { const V An = R.At[FootL + S * LegSide], Bl = R.At[BallL + S * LegSide]; const V He = M.World(M.B.On(FootL + S * LegSide, {An.X, An.Y + .045f, 0.f})), Ba = M.World(M.B.On(BallL + S * LegSide, {Bl.X, Bl.Y - .02f, 0.f})); const bool bBall = Ba.Z < He.Z; const V N = bBall ? Ba : He, W = bBall ? O.Ball[S] : O.Heel[S];
		if (O.bWas && Gone < .3f && bUp && O.Since > .5f && M.Planted[S] && O.bDown[S]) { const double D = std::hypot(N.X - W.X, N.Y - W.Y); ++All.Down; All.Slid += D; if (std::getenv("TELL") && D > .02 && All.Told++ < 25) std::printf("  slide %.3f person %d pose %d since %.2f speed %.2f gone %.3f turn %.3f foot %d pitch %.2f ankle %.3f lag %.3f\n", D, P.Key(), int(P.Pose), double(O.Since), double(P.Speed), double(Gone), double(M.Face - O.Face), S, double(M.Feet[S].Pitch), double(M.B.P[FootL + S * LegSide].Z), double(Len(M.B.P[FootL + S * LegSide] - M.Feet[S].At))); All.MostSlide = std::max(All.MostSlide, D); ++All.Hist[int(D * 1000.)]; if (D > .004) ++All.SlideOf[int(P.Pose)]; if (N.Z - M.Z < -.035f) ++All.Under; }
		O.Heel[S] = He; O.Ball[S] = Ba; O.bDown[S] = M.Planted[S]; }
	if (O.bWas && Gone < .3f && bUp) All.Walked += Gone;
	if (M.bGun && O.Since > .7f && (P.Pose == nr::EPose::Aim || P.Pose == nr::EPose::CrouchAim)) { const V D = Rz(M.Face) * (M.Gun.Turn * V{0.f, -1.f, 0.f}), To{-std::sin(P.Yaw) * std::cos(P.Aim), std::cos(P.Yaw) * std::cos(P.Aim), std::sin(P.Aim)}; const double Off = std::acos(Clamp(Dot(D, To), -1.f, 1.f)) / Deg; ++All.Aims; if (Off > 8.) ++All.Fast; All.MostAim = std::max(All.MostAim, Off);
		const Spot G = M.Gun; const GunShape& H = ShapeOf(M.GunKind); const float U = 1.f / M.Scale; All.MostHand = std::max(All.MostHand, double(Len(M.B.P[HandR] - (G.At + G.Turn * (H.R.At * U))))); if (H.bLong && !P.Carries()) All.MostHand = std::max(All.MostHand, double(Len(M.B.P[HandL] - (G.At + G.Turn * (H.L.At * U))))); }
	for (int S = 0; S < 2; ++S) All.Reach = std::max(All.Reach, double(std::fabs(Len(M.B.P[HandL + S * Side] - M.B.P[LowerArmL + S * Side]) - Len(R.At[HandL + S * Side] - R.At[LowerArmL + S * Side]))));
	O.X = P.X; O.Y = P.Y; O.Face = M.Face; O.Hip = Hip; O.Skull = Skull; O.bWas = true; ++O.Seen;
}

int main(int C, char** A) {
	const int Nights = C > 1 ? std::atoi(A[1]) : 6, Minutes = C > 2 ? std::atoi(A[2]) : 9, First = C > 3 ? std::atoi(A[3]) : 0; constexpr float Dt = 1.f / 60.f; int Ended = 0;
	for (int N = First; N < First + Nights; ++N) { const uint32_t Seed = 11u + 7u * uint32_t(N); nrg::Memory Town; nrg::Plan P; P.Seed = Seed; P.Level = N % 3; P.Gun = N % 4; P.Deploy = N % 3; const nr::EStyle St = N % 2 ? nr::EStyle::Loud : nr::EStyle::Quiet; P.OpenFor = N % 2 ? 0.f : -1.f;
		nrg::Run R; R.Begin(P, Town); if (N % 2) R.Place(2.2f, -3.1f, 0.f); nr::JobBot B(*R.Rules(), St, 1 + N % 2, Seed); std::map<int, One> People;
		for (int I = 0; I < 60 * 60 * Minutes && !R.Rules()->Over(); ++I) { B.Tick(Dt); R.Look(B.In.Yaw, B.In.Pitch); R.Hold(B.In.Buttons, B.In.MoveX, B.In.MoveY); R.Step(Dt); const nrg::State& S = R.Latest(); for (const nrg::Person& X : S.People) if (X.Pose != nr::EPose::Drive) Watch(People[X.Key()], X, Dt, S.X, S.Y);
			for (const nrg::Event& E : R.Events()) if (E.From == nrg::EFrom::Job) { const auto F = People.find(E.Who); if (F == People.end()) continue; if (E.What == int(nr::EJobCue::Shot)) F->second.M.Shot(); if (E.What == int(nr::EJobCue::HitBody)) F->second.M.Hit(E.X - S.X, E.Y - S.Y, .8f); } R.Clear(); }
		Ended += R.Rules()->Over(); }
	const auto Part = [&](double K) { long Need = long(double(All.Down) * K), Sum = 0; for (const auto& [D, M] : All.Hist) if ((Sum += M) >= Need) return double(D) / 1000.; return 0.; };
	std::printf("%d nights (%d ended), %ld pictures of people, %.2f us each, %.0f m walked\n", Nights, Ended, All.Frames, All.Time / double(All.Frames) * 1e6, All.Walked);
	std::printf("poses:"); for (int I = 0; I < 22; ++I) std::printf(" %d:%ld", I, All.Poses[I]); std::printf("\nkinds:"); for (int I = 0; I < 13; ++I) std::printf(" %d:%ld", I, All.Kinds[I]); std::printf("\njumps by pose:"); for (const auto& [K, M] : All.PopOf) std::printf(" %d:%ld", K, M); std::printf("\nslides over 4 mm by pose:"); for (const auto& [K, M] : All.SlideOf) std::printf(" %d:%ld", K, M); std::printf("\n");
	Say(All.Nan == 0, "bodies with a bone nowhere", double(All.Nan), 0); Say(All.Reach < .002, "a forearm changes its length, m", All.Reach, .002);
	Say(All.Slid / std::max(1., All.Walked) < .03, "a planted foot slides, m for each m walked", All.Slid / std::max(1., All.Walked), .03); Say(Part(.99) <= .002, "slide in one picture, 99 of 100 planted feet, m", Part(.99), .002); Say(All.MostSlide < .05, "the worst slide in one picture, m", All.MostSlide, .05);
	Say(double(All.Under) / std::max(1L, All.Down) < .01, "planted feet more than 3.5 cm in the ground, share", double(All.Under) / double(std::max(1L, All.Down)), .01);
	Say(double(All.Fast) / double(std::max(1L, All.Aims)) < .03, "aimed guns more than 8 degrees beside the aim, share", double(All.Fast) / double(std::max(1L, All.Aims)), .03); Say(All.MostHand < .03, "a hand beside its grip while aiming, m", All.MostHand, .03);
	Say(double(All.Pops) / double(All.Frames) < 2e-5, "body jumps more than 11 cm in one picture, share", double(All.Pops) / double(All.Frames), 2e-5);
	std::printf("%d ok, %d failed\n", Pass, Fail); return Fail != 0;
}
#endif
