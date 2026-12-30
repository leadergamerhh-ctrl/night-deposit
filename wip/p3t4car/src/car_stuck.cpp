// Drives the getaway again and again and reports what happened.
// Ends with 1 when a car stood in a wall or his in another car, or when more than a quarter of 20 or more chases found no end. --speed: what one step costs.
// Usage: drive_sim [runs] [level 0-2, -1 all] [skill 0-2, -1 all] [side 0 street, 1 alley, -1 both] [first seed]
//        drive_sim --trace seed level skill side     one run, a line every half second, then the track as numbers
//        drive_sim --stuck [hours] [first seed]      somebody presses anything; from every place he reaches, held gas and held reverse are tried in a copy of the program (Linux and Mac). Ends with 1 when neither frees the car in ten seconds
#include "NRDrive.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if __has_include(<sys/wait.h>)
#include <sys/wait.h>
#include <unistd.h>
#endif
using namespace nr;

// A driver who looks, decides a few times each second and is not perfect. Skill 0 is new to it, 1 is decent, 2 knows the streets.
class Driver {
public:
	Drive& D; int Skill; Dice R; Flow Way; float Think = 0.f, Slack = 0.f, Err = 0.f; Pt To; bool bHome = false; std::vector<Pt> Spots; Controls Late[24]; int Head = 0;
	Driver(Drive& In, int InSkill, uint32_t Seed) : D(In), Skill(InSkill), R(Seed * 31u + 5u) {
		for (const auto& L : D.Legs) if (L.bRoad) Spots.push_back(Blend(L.P[0], L.P[1], 0.5f));
	}
	Controls Step(float Dt) {
		static const float Cap[3] = {16.f, 21.5f, 26.f}, Bend[3] = {6.6f, 8.f, 9.4f}, Sway[3] = {0.16f, 0.07f, 0.03f}, Pause[3] = {1.6f, 0.8f, 0.45f}; static const int Lag[3] = {17, 11, 7};
		Auto& C = D.Cars[size_t(D.Mine)]; Think -= Dt; Slack -= Dt;
		if (Think <= 0.f) {
			Think = Pause[Skill] * R.In(0.7f, 1.4f); Err = R.In(-Sway[Skill], Sway[Skill]); const bool bCan = D.Heat <= D.T.GateHeat && (D.Heat == 0 || D.Unseen > 2.f);
			if (bCan != bHome || (!bCan && (Slack <= 0.f || C.At.Dist(To) < 16.f || !Way.Ready()))) { bHome = bCan; Slack = Skill > 1 ? R.In(8.f, 13.f) : R.In(5.f, 9.f); if (!bHome) { To = Choose(C); Way.Start(D.Map, To); Way.Finish(D.Map); } }
		}
		const Pt Now_ = C.At; const float Yaw = C.Yaw, Late_ = float(Lag[Skill]) * Dt * 0.85f; const Pt Then = C.At + C.V * Late_; if (D.Flat.At(Then) > 1.2f) { C.At = Then; C.Yaw += C.Spin * Late_; } // he steers for where the car will be
		Controls O = D.Pilot(C, bHome && D.Home.Ready() ? D.Home : Way.Ready() ? Way : D.Home, bHome && C.At.Dist(D.Hideout) < 14.f ? std::max(0.f, (C.At.Dist(D.Hideout) - 1.f) * 1.2f) : Cap[Skill], Bend[Skill], Dt); C.At = Now_; C.Yaw = Yaw;
		if (C.Back <= 0.f) O.Steer = std::clamp(O.Steer + Err, -1.f, 1.f);
		Late[Head] = O; const Controls Now = Late[(Head + 24 - Lag[Skill]) % 24]; Head = (Head + 1) % 24; return Now; // hands are slower than eyes
	}
private:
	Pt Choose(const Auto& C) { // away from the sirens; who knows the streets thinks further, keeps to his plan longer and does not turn back
		Pt Best = D.Hideout; float Top = -1e9f; for (Pt P : Spots) {
			const float L = P.Dist(C.At); if (L < 28.f) continue; float Near = 90.f, Side = 0.f; for (const Auto& O : D.Cars) if (!O.bGhost && O.By == EDriver::Police && O.Health > 0.f) { Near = std::min(Near, O.At.Dist(P)); const Pt A = Norm(P - C.At), B = O.At - C.At; if (Len(B) < 40.f) Side = std::max(Side, Dot(A, Norm(B))); }
			const float V = Near * (0.2f + 0.3f * (Skill ? 1.f : 0.f)) - std::fabs(L - (Skill > 1 ? 110.f : 65.f)) * 0.4f - Side * 14.f * float(Skill) + Dot(Norm(P - C.At), Ahead(C.Yaw)) * (Skill > 1 ? 45.f : 22.f) - P.Dist(D.Hideout) * 0.12f + R.In(0.f, 26.f); if (V > Top) { Top = V; Best = P; } }
		return Best;
	}
};

struct Tally { int Runs = 0, Home = 0, Lost = 0, Dead = 0, Boxed = 0, Slow = 0, Blocks = 0, Broke = 0, InWall = 0, InCar = 0, Wrecks = 0; float Time = 0.f, Least = 1e9f, Most = 0.f, Fast = 0.f, Hurt = 0.f; std::vector<float> Times; double Ms = 0., Worst = 0.; long Steps = 0; std::vector<double> Each; };
static void Play(uint32_t Seed, int Level, int Skill, int Side, Tally& T, bool bTrace = false) {
	Heist H(Seed, EHardness(Level), {}); World W(H.Map); auto Own = std::make_unique<Drive>(W, Seed, EHardness(Level)); Drive& D = *Own; D.bCrewAboard = true; D.SetFoot({2.f, -2.f}, {0.f, -1.f}, 0.f, false, false);
	for (int K = 0; K < 60 * 8; ++K) { D.Step(); D.Cues.clear(); }
	D.StartGetaway(Side ? Pt{-3.5f, 14.15f} : Pt{-2.f, -7.6f}, 1.5708f, 5, 3); Driver Me(D, Skill, Seed); float Next = 0.f, Slow = 0.f; bool bOut = false, bBoxed = false, bBlock = false;
	while (D.Getaway == EGetaway::Running && D.ChaseFor < 300.f) {
		D.Wheel = Me.Step(Drive::H); const auto A = std::chrono::steady_clock::now(); D.Step(); const double Ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - A).count(); T.Ms += Ms; T.Worst = std::max(T.Worst, Ms); ++T.Steps; T.Each.push_back(Ms);
		if (D.Mine >= 0) { const Auto& C = D.Cars[size_t(D.Mine)]; T.Fast = std::max(T.Fast, Len(C.V)); T.InCar += D.Into(C) > 0.2f; if (Len(C.V) < 1.f) Slow += Drive::H; } if (D.Block.bUp && !bBlock) { bBlock = true; ++T.Blocks; }
		for (const Auto& C : D.Cars) if (!C.bGhost && !D.Fits(C, C.At, C.Yaw, 0.12f)) ++T.InWall;
		for (const DriveCue& Q : D.Cues) { if (Q.What == EDriveCue::ForcedOut) bOut = true; if (Q.What == EDriveCue::BoxedIn) bBoxed = true; if (Q.What == EDriveCue::SawhorseBreaks) ++T.Broke; if (Q.What == EDriveCue::SquadWrecked) ++T.Wrecks; if (bTrace && Q.What != EDriveCue::PersonGreets && Q.What != EDriveCue::GearShift && Q.What != EDriveCue::SignalChange && Q.What != EDriveCue::CallBox) printf("   %.1f %s %.1f\n", D.ChaseFor, DriveCueNames[int(Q.What)], Q.Value); } D.Cues.clear();
		if (bTrace && D.ChaseFor > Next && D.Mine >= 0) { Next += 0.5f; const Auto& C = D.Cars[size_t(D.Mine)]; printf("T %.1f %.1f %.1f %.2f v %.1f hp %.2f heat %d unseen %.1f slip %.2f %s |", D.ChaseFor, C.At.X, C.At.Y, C.Yaw, C.Speed(), C.Health, D.Heat, D.Unseen, C.Slip, Me.bHome ? "home" : "away"); for (const Auto& O : D.Cars) if (!O.bGhost && O.By == EDriver::Police) printf(" %d:%.0f,%.0f,%.0f", int(O.Role), O.At.X, O.At.Y, O.Speed()); printf("\n"); }
	}
	const bool bHome = D.Getaway == EGetaway::Delivered; ++T.Runs; T.Home += bHome; if (!bHome) { if (D.ChaseFor >= 300.f) ++T.Slow; else if (bOut && bBoxed) ++T.Boxed; else ++T.Dead; } if (bHome) { T.Time += D.ChaseFor; T.Times.push_back(D.ChaseFor); T.Least = std::min(T.Least, D.ChaseFor); T.Most = std::max(T.Most, D.ChaseFor); } T.Hurt += Slow;
	if (bTrace) printf("END %s after %.0f s, bags lost %d\n", bHome ? "home" : "lost", D.ChaseFor, D.LostBags);
}
static int Speed() { // the same chases three times over, the fastest time of each step: what the code costs, not what else the machine does
	std::vector<double> All; for (uint32_t Seed = 1; Seed < 7; ++Seed) { std::vector<double> Low; for (int K = 0; K < 3; ++K) { Tally T; Play(Seed, int(Seed) % 3, 1, int(Seed) & 1, T); if (Low.empty()) Low = T.Each; for (size_t I = 0; I < std::min(Low.size(), T.Each.size()); ++I) Low[I] = std::min(Low[I], T.Each[I]); } All.insert(All.end(), Low.begin(), Low.end()); }
	double Sum = 0.; for (double A : All) Sum += A; std::sort(All.begin(), All.end()); const auto At = [&](double Q) { return All[size_t(double(All.size() - 1) * Q)]; }; printf("one step of a chase, ms: mean %.3f, middle %.3f, 99 of 100 under %.3f, 999 of 1000 under %.3f, worst %.3f (%zu steps)\n", Sum / double(All.size()), At(.5), At(.99), At(.999), All.back(), All.size()); return At(.999) < 2. ? 0 : 1;
}
#if __has_include(<sys/wait.h>)
static void Tell(Drive& D0, Pt P) { for (const auto& O : D0.Cars) if (!O.bGhost && O.At.Dist(P) < 9.f) printf("  car model %d by %d stand %d at %.2f %.2f yaw %.0f v %.1f hp %.2f stuck %.1f freeing %.1f\n", int(O.Model), int(O.By), O.Stand, O.At.X, O.At.Y, O.Yaw*57.3f, O.Speed(), O.Health, O.Stuck, O.Freeing); printf("  heat %d wall %.2f\n", D0.Heat, D0.Flat.At(P)); fflush(stdout);
 for (int Q = 0; Q < 4; ++Q) { pid_t I = fork(); if (!I) { Drive* D = &D0; float t = 0; bool ok = false; for (; t < 60.f; t += Drive::H) { D->Wheel = {Q == 0 ? 1.f : Q == 1 ? -1.f : (int(t / 1.5f) & 1) ? 1.f : -1.f, Q < 2 ? 0.f : (((int(t / 1.5f) & 1) != 0) == (Q == 2)) ? 1.f : -1.f, false, false}; D->Step(); D->Cues.clear(); D->Meets.clear(); if (D->Mine < 0) break; if (D->Cars[size_t(D->Mine)].At.Dist(P) > 3.f) { ok = true; break; } if (int(t/2) != int((t-Drive::H)/2)) { const auto& C = D->Cars[size_t(D->Mine)]; printf("[%.1f %.1f %.0f s%.1f f%.1f]", C.At.X, C.At.Y, C.Yaw*57.3f, C.Stuck, C.Freeing); } } printf("\n  input %d: %s after %.1f s\n", Q, ok ? "free" : D->Mine < 0 ? "taken out" : "HELD", t); fflush(stdout); _exit(0); } waitpid(I, 0, 0); } }
static int Stuck(float Hours, uint32_t First) {
	int Places = 0, Stood = 0, Bad[2] = {}, Held = 0, Took = 0; float Slowest = 0.f; const int Runs = std::max(1, int(std::ceil(Hours * 10.f)));
	for (uint32_t Seed = First; Seed < First + uint32_t(Runs); ++Seed) {
		Heist Hs(Seed, EHardness::Normal, {}); World W(Hs.Map); auto D = std::make_unique<Drive>(W, Seed, EHardness(Seed % 3)); Dice R(Seed * 31 + 1); static const EAuto Kinds[] = {EAuto::Sedan, EAuto::Getaway, EAuto::Taxi, EAuto::Truck}; const EAuto M = Kinds[Seed % 4]; Pt A; float Still = 0.f, Left = 0.f, Next = 3.f; Controls In;
		for (float S = 0.f; S < 360.f; S += Drive::H) {
			for (int K = 0; D->Mine < 0 && K < 4000; ++K) { Auto Try; Try.Model = M; Try.At = {R.In(-104.f, 117.f), R.In(-87.f, 66.f)}; const float Y = R.In(-3.14f, 3.14f); bool bFree = D->Fits(Try, Try.At, Y, -0.1f); for (const auto& O : D->Cars) bFree = bFree && (O.bGhost || O.At.Dist(Try.At) > 6.f); if (!bFree || W.Path({2.f, -2.f}, Try.At).empty()) continue; D->SeatIn(D->AddCar(M, Try.At, Y, EDriver::None)); A = Try.At; Still = 0.f; }
			if (D->Mine < 0) break;
			if ((Left -= Drive::H) <= 0.f) { Left = R.In(0.3f, 3.f); In = {R.Unit() < 0.68f ? 1.f : -1.f, R.Unit() < 0.4f ? 0.f : R.Unit() < 0.5f ? 1.f : -1.f, R.Unit() < 0.08f, false}; } D->Wheel = In; D->Step(); D->Cues.clear(); D->Meets.clear(); if (D->Mine < 0) continue;
			const Pt P = D->Cars[size_t(D->Mine)].At; if (P.Dist(A) > 1.5f) { A = P; Still = 0.f; } else Still += Drive::H; if (S < Next && !(Still > 2.f && S > Next - 3.f)) continue; Next = S + 5.f; ++Places; Stood += Still > 1.2f;
			fflush(stdout); pid_t Id[2]; for (int Q = 0; Q < 2; ++Q) if (!(Id[Q] = fork())) { int Out = 255; for (int U = 1; U <= 600; ++U) { D->Wheel = {Q ? -1.f : 1.f, 0.f, false, false}; D->Step(); D->Cues.clear(); D->Meets.clear(); if (D->Mine < 0) { Out = 254; break; } if (D->Cars[size_t(D->Mine)].At.Dist(P) > 3.f) { Out = U / 3; break; } } _exit(Out); } // twentieths of a second, 254 taken, 255 still there
			float Best = 99.f; bool bTook = false; for (int Q = 0; Q < 2; ++Q) { int E = 0; waitpid(Id[Q], &E, 0); const int Out = WIFEXITED(E) ? WEXITSTATUS(E) : 255; bTook = bTook || Out == 254; Bad[Q] += Out == 255; if (Out < 254) Best = std::min(Best, float(Out) * 0.05f); }
			Took += bTook; if (Best < 10.f) Slowest = std::max(Slowest, Best); else if (!bTook) { ++Held; Tell(*D, P); printf("held at %.2f %.2f, seed %u after %.1f s\n", P.X, P.Y, Seed, S); }
		} }
	printf("%.1f hours of blind driving, %d places tried (%d of them standing still): %d not 3 m away after 10 s of gas, %d of reverse, %d of either; slowest %.1f s; the police took the car in %d\n", float(Runs) * 0.1f, Places, Stood, Bad[0], Bad[1], Held, Slowest, Took); return Held ? 1 : 0;
}
#else
static int Stuck(float, uint32_t) { printf("--stuck needs fork, which this system does not have\n"); return 2; }
#endif
int main(int Argc, char** Argv) {
	if (Argc > 1 && !strcmp(Argv[1], "--stuck")) return Stuck(Argc > 2 ? float(atof(Argv[2])) : 5.f, Argc > 3 ? uint32_t(atoi(Argv[3])) : 1u);
	if (Argc > 1 && !strcmp(Argv[1], "--speed")) return Speed();
	if (Argc > 5 && !strcmp(Argv[1], "--trace")) { Tally T; Play(uint32_t(atoi(Argv[2])), atoi(Argv[3]), atoi(Argv[4]), atoi(Argv[5]), T, true); return 0; }
	const int N = Argc > 1 ? atoi(Argv[1]) : 40, L = Argc > 2 ? atoi(Argv[2]) : -1, S = Argc > 3 ? atoi(Argv[3]) : -1, V = Argc > 4 ? atoi(Argv[4]) : -1, First = Argc > 5 ? atoi(Argv[5]) : 1; static const char* Ln[] = {"easy", "normal", "hard"}; static const char* Sn[] = {"new", "decent", "expert"}; static const char* Vn[] = {"street", "alley"}; int Bad = 0;
	printf("%-7s %-7s %-7s %5s %5s %6s %6s %5s | %5s %5s %5s %5s | %6s %6s %6s %7s %7s\n", "level", "driver", "from", "runs", "home", "wreck", "boxed", "slow", "min", "mid", "mean", "max", "blocks", "squads", "top", "ms", "worst");
	for (int A = 0; A < 3; ++A) if (L < 0 || L == A) for (int B = 0; B < 3; ++B) if (S < 0 || S == B) for (int C = 0; C < 2; ++C) if (V < 0 || V == C) {
		Tally T; for (int K = 0; K < N; ++K) Play(uint32_t(First + K), A, B, C, T); Bad += T.InWall + T.InCar + (N >= 20 && T.Slow * 4 > N); const float Q = 100.f / float(T.Runs); std::sort(T.Times.begin(), T.Times.end());
		printf("%-7s %-7s %-7s %5d %4.0f%% %5.0f%% %5.0f%% %4.0f%% | %5.0f %5.0f %5.0f %5.0f | %6.1f %6.1f %6.1f %7.3f %7.2f%s\n", Ln[A], Sn[B], Vn[C], T.Runs, float(T.Home) * Q, float(T.Dead) * Q, float(T.Boxed) * Q, float(T.Slow) * Q, T.Times.empty() ? 0.f : T.Least, T.Times.empty() ? 0.f : T.Times[T.Times.size() / 2], T.Time / float(std::max(1, T.Home)), T.Most, float(T.Blocks) / float(T.Runs), float(T.Wrecks) / float(T.Runs), T.Fast, T.Ms / double(T.Steps), T.Worst, T.InWall ? "  CAR IN A WALL" : T.InCar ? "  BROKEN: CAR IN ANOTHER CAR" : ""); fflush(stdout);
	}
	return Bad ? 1 : 0;
}
