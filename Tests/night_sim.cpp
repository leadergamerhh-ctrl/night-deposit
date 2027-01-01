// Whole nights, the job and the way home, through the same steps and the same keys as the game (nrg::Run). The way home is where loud play once lost everything it had won.
//   night_sim [nights] [level 0-2, -1 all] [first seed]    what every plan earns a night, with everybody who was caught. stands: seconds of a ride with the gas down and under 3 m/s
//   night_sim --limits level [nights] [first seed]         ends with 1 when a loud or a greedy night earns less than a quiet one (90 % on easy and hard), when one plan earns over twice the next, or when the way home is a lottery or a walk in the park
// The job is played by job_bot.h. The man on the way home is Fugitive of drive_bot.h, but he has to walk, hide and steal with the keys, and takes the mask off when nobody looks.
#include "Game/NRGameRun.h"
#include "job_bot.h"
#define YawOf YawOfDrive // both headers bring this helper
#include "drive_bot.h"
#undef YawOf
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace nr;

struct Homer {
	nrg::Run& G; Drive& D; Job& J; Fugitive F; int Level; float Kick = 0.f; Pt KickDir, Old;
	Homer(nrg::Run& R, int Skill, uint32_t Seed) : G(R), D(*R.Streets()), J(*R.Rules()), F(D, J.W, EFlee::Clever, Skill, Seed), Level(Skill) {}
	void Go(Pt Dir, float Speed, uint32_t Keys) { G.Look(Len(Dir) > 0.01f ? std::atan2(-Dir.X, Dir.Y) : G.Latest().Yaw, 0.f); G.Hold(Keys, 0.f, Speed); }
	void Step() {
		constexpr float H = Drive::H; if (D.Mine >= 0) { F.InCar(); G.Wheel(D.Wheel); G.Look(G.Latest().Yaw, 0.f); G.Hold(0, 0.f, 0.f); return; }
		G.Wheel({}); const Pt At = D.Me.At; const bool bHunted = D.Heat > 0; for (float& B : F.Barred) B = std::max(0.f, B - H); if ((F.LostFor -= H) <= 0.f) F.Lost = -1;
		bool bUse = false; float Fast = 1.f; F.Rest -= H; const uint32_t Run_ = J.Me.Stamina > 0.3f && bHunted && !J.Me.Go.bWinded ? uint32_t(BtnSprint) : 0u; if (D.Leaving > 0.f) { Go({}, 0.f, 0); return; }
		if (D.Trail.Hidden()) { F.bWas = true; const bool bOut = !bHunted && F.Rest <= 0.f; Go({}, 0.f, bOut ? uint32_t(BtnUse) : 0u); if (bOut) F.Rest = 0.3f; F.Hole = -1; return; }
		if (F.bWas) { F.bWas = false; if (bHunted) for (size_t K = 0; K < std::size(Nooks); ++K) if (At.Dist({Nooks[K].X, Nooks[K].Y}) < 4.f) F.Barred[K] = 60.f; F.Think = 0.f; }
		if (J.Me.bMasked && (!bHunted || D.Unseen > 4.f) && Level > 0) { Go({}, 0.f, BtnMask); return; } // who thinks takes it off once nobody looks
		const float Out = bHunted ? D.Unseen : 99.f; if ((F.Think -= H) <= 0.f || F.Path.empty()) { F.Think = F.R.In(2.f, 3.4f); F.Plan(Out); }
		if (F.Hole >= 0) {
			const Pt N{Nooks[F.Hole].X, Nooks[F.Hole].Y}; if (Out < 2.f && bHunted) { if (At.Dist(N) < 6.f) { F.Hole = -1; F.Think = 0.f; } }
			else if (At.Dist(N) < 1.f || D.Trail.Hide == EHide::Near || D.Trail.Hide == EHide::GoingIn) { bUse = true; Fast = 0.f; if ((F.Held += H) > 4.f) { F.Barred[F.Hole] = 30.f; F.Hole = -1; F.Held = 0.f; } }
		} else if (F.Want >= 0) {
			if (F.Want >= int(D.Cars.size()) || (!F.Free(D.Cars[size_t(F.Want)]) && D.Cars[size_t(F.Want)].Id != D.HisCar && D.Cars[size_t(F.Want)].Bags == 0)) F.Want = -1;
			else if (const int O = D.CarNear(At); O == F.Want) { bUse = true; Fast = 0.f; } else if (F.Path.empty() && O >= 0 && At.Dist(D.Cars[size_t(F.Want)].At) < 5.f) { F.Want = O; bUse = true; Fast = 0.f; }
		}
		while (!F.Path.empty() && F.Path.front().Dist(At) < 0.4f) F.Path.erase(F.Path.begin());
		Pt Dir = D.Me.Face; if (F.Path.empty()) Fast = 0.f; else if (Fast > 0.f) { Dir = Norm(F.Path.front() - At); if (At.Dist(F.Slow) > 1.f) { F.Slow = At; F.Held = 0.f; } else if ((F.Held += H) > 1.6f) { F.Path.clear(); F.Held = 0.f; Dir = Ahead(F.R.In(-3.14f, 3.14f)); Kick = 0.5f; KickDir = Dir; } }
		if (F.Path.empty() && F.Want >= 0 && !bUse) if (const Pt C = D.Cars[size_t(F.Want)].At; At.Dist(C) < 4.f) { Dir = Norm(C - At); Fast = 0.6f; if (At.Dist(Old) < 0.002f && (F.Held += H) > 2.f) { F.Lost = D.Cars[size_t(F.Want)].Id; F.LostFor = 60.f; F.Want = -1; F.Held = 0.f; } } // the last step to the door
		if ((Kick -= H) > 0.f) { Dir = KickDir; Fast = 1.f; } Old = At; Go(Dir, Fast, Run_ | (bUse ? uint32_t(BtnUse) : 0u));
	}
};
struct Sum { int N = 0, Out = 0, Home = 0, Chased = 0, Fled = 0, Open = 0, Bags = 0, Lost = 0; double Pay = 0, Square = 0, Caught = 0, Job_ = 0, Ride = 0, Hunted = 0, Wrecks = 0, Slow = 0; double Mean() const { return Pay / std::max(1, N); } double Error() const { return std::sqrt(std::max(0.0, Square / std::max(1, N) - Mean() * Mean()) / std::max(1, N)); } };
static void Night(int Level, EStyle Plan_, uint32_t Seed, Sum& T) {
	const bool bLoud = Plan_ != EStyle::Quiet && Plan_ != EStyle::Mixed; nrg::Plan P; P.Seed = Seed; P.Level = Level; P.bLoud = bLoud; P.OpenFor = bLoud || Seed % 2 == 0 ? 0.f : 45.f; P.Gun = int(Seed % 5 == 0 ? EGun::Harbor : Seed % 5 == 1 ? EGun::Longshore : EGun::Riveter); P.Deploy = int(Seed % 3 ? EDeploy::DoctorsBag : EDeploy::AmmoCrate);
	nrg::Memory Town; nrg::Run R; R.Begin(P, Town); R.Clear(); Job& J = *R.Rules(); JobBot B(J, Plan_, Level, Seed); constexpr float Dt = nrg::Run::StepTime; ++T.N;
	while (!J.Over() && J.Stage != EJobStage::Getaway && J.Clock < 1500.f) { B.Tick(Dt); R.Look(B.Keys().Yaw, B.Keys().Pitch); R.Hold(B.Keys().Buttons, B.Keys().MoveX, B.Keys().MoveY); R.Step(Dt); R.Clear(); }
	T.Job_ += double(J.Clock); if (J.Stage != EJobStage::Getaway) { T.Open += !J.Over(); return; } ++T.Out; T.Chased += J.Result.bLoud; T.Bags += J.BagsLoaded(); Homer H(R, Level, Seed); const Drive& D = *R.Streets(); float S = 0.f; bool bFirst = false;
	for (; !J.Over() && S < 900.f; S += Dt) { if (S > 0.f) H.Step(); else R.Hold(0, 0.f, 0.f); R.Step(Dt); for (const nrg::Event& E : R.Events()) if (E.Is(EDriveCue::SquadWrecked)) T.Wrecks += 1.0; R.Clear(); T.Hunted += D.Heat > 0 ? double(Dt) : 0.0; T.Slow += D.Mine >= 0 && D.Wheel.Throttle > 0.5f && std::fabs(D.Cars[size_t(D.Mine)].Speed()) < 3.f ? double(Dt) : 0.0; bFirst |= S < 10.f && D.Heat > 0 && D.Pursuers() > 0; }
	T.Fled += J.Result.bLoud && bFirst; T.Ride += double(S); T.Open += !J.Over(); const bool bHome = J.Stage == EJobStage::Paid; T.Home += bHome; const double Pay = double(J.Result.Share); T.Pay += Pay; T.Square += Pay * Pay; if (!bHome) T.Caught += Pay; T.Lost += J.Result.Lost;
}
static const char* Ln[] = {"easy", "normal", "hard"};
static void Head() { std::printf("%-7s %-13s %6s %6s %6s %7s %9s %9s %9s %7s %7s %7s %7s %7s\n", "level", "plan", "nights", "out", "home", "night", "$ a night", "give or", "$ caught", "job s", "ride s", "hunted", "wrecks", "stands"); }
static void Row(const Sum& T, int L, EStyle Y) { const double Q = 100.0 / std::max(1, T.N), O = 1.0 / std::max(1, T.Out); std::printf("%-7s %-13s %6d %5.0f%% %5.0f%% %6.0f%% %8.0f$ %8.0f$ %8.0f$ %7.0f %7.0f %7.0f %7.1f %7.1f\n", Ln[L], StyleNames[int(Y)], T.N, T.Out * Q, 100.0 * T.Home * O, T.Home * Q, T.Mean(), T.Error(), T.Caught / std::max(1, T.Out - T.Home), T.Job_ / std::max(1, T.N), T.Ride * O, T.Hunted * O, T.Wrecks * O, T.Slow * O); std::fflush(stdout); }
static int Limits(int L, int N, int First) {
	Head(); Sum T[3]; const EStyle Plans[3] = {EStyle::Quiet, EStyle::Loud, EStyle::Greedy}; for (int Y = 0; Y < 3; ++Y) { for (int K = 0; K < N; ++K) Night(L, Plans[Y], uint32_t(First + K), T[Y]); Row(T[Y], L, Plans[Y]); }
	int Bad = 0; const auto Aim = [&](const char* What, double Is, double Least, double Most) { const bool b = Is >= Least && Is <= Most; Bad += !b; std::printf("  %-4s %-72s %7.2f (%.2f to %.2f)\n", b ? "ok" : "OFF", What, Is, Least, Most); };
	const double Quiet = std::max(1.0, T[0].Mean()), Loud = T[1].Mean(), Greedy = T[2].Mean(), Top = std::max({Quiet, Loud, Greedy}), Low = std::min({Quiet, Loud, Greedy}), Mid = Quiet + Loud + Greedy - Top - Low; const int Out = T[1].Out + T[2].Out, Home = T[1].Home + T[2].Home;
	Aim("dollars of a loud and a greedy night together, against two quiet ones", (Loud + Greedy) / (2.0 * Quiet), L == 1 ? 1.0 : 0.9, 1e9); Aim("dollars of the best plan against the next", Top / std::max(1.0, Mid), 0.0, 2.0); Aim("the quiet night against the best", Quiet / Top, 0.33, 1e9);
	Aim("home after getting out of a loud job, share", double(Home) / std::max(1, Out), L == 1 ? 0.6 : 0.5, L == 1 ? 0.85 : 0.95); Aim("loud rides with a police car after him within ten seconds, share", double(T[1].Fled + T[2].Fled) / std::max(1, T[1].Chased + T[2].Chased), 0.9, 1.0); Aim("nights without an end", double(T[0].Open + T[1].Open + T[2].Open), 0.0, 0.0);
	return Bad;
}
int main(int C, char** V) {
	const auto Arg = [&](int K, int Else) { return C > K ? std::atoi(V[K]) : Else; }; if (C > 1 && !std::strcmp(V[1], "--limits")) return Limits(std::clamp(Arg(2, 1), 0, 2), Arg(3, 60), Arg(4, 90000)) != 0;
	Head(); for (int L = 0; L < 3; ++L) if (Arg(2, -1) < 0 || Arg(2, -1) == L) for (const EStyle Y : {EStyle::Quiet, EStyle::Mixed, EStyle::Loud, EStyle::Greedy}) { Sum T; for (int K = 0; K < Arg(1, 20); ++K) Night(L, Y, uint32_t(Arg(3, 1) + K), T); Row(T, L, Y); }
	return 0;
}
