// The hunt from its first second to its end, without the five-minute cut of drive_sim: how long it lasts, how it ends, how long he may stand beside police.
//   hunt_sim [runs] [level 0-2, -1 all] [skill 0-2] [first seed]   the getaway of a loud job, uncut (30 minutes at most); thrown out he runs on and does not take another car
//   hunt_sim --stand                                               put down on foot at bad places with squad cars near, he only stands: when do they have him?
//   hunt_sim --turn                                                the same places, but he walks round and round a standing car
#include "drive_bot.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct Town { Heist Hs; World W; std::unique_ptr<Drive> D; Town(uint32_t Seed, int Level) : Hs(Seed, EHardness(Level), {}), W(Hs.Map), D(std::make_unique<Drive>(W, Seed, EHardness(Level))) { D->SetFoot({2.f, -2.f}, {0.f, -1.f}, 0.f, false, false); for (int K = 0; K < 60 * 8; ++K) { D->Step(); D->Cues.clear(); } } };
struct Runner { // on foot: to the garage when nobody sees him, else round corners away from them. 5.0 m/s is a run with a bag less
	Drive& D; World& W; Dice R; std::vector<Pt> Path; Pt To, At, Slow; float Think = 0.f, Held = 0.f; Runner(Drive& In, World& InW, uint32_t S) : D(In), W(InW), R(S * 13u + 1u) {}
	void Step(float Fast) {
		At = D.Me.At; if ((Think -= Drive::H) <= 0.f || Path.empty()) { Think = 4.f; Pt Best = D.Hideout; if (D.Unseen < 3.f) { float Top = -1e9f; for (int K = 0; K < 12; ++K) { const Pt P = W.Nearest(At + Ahead(R.In(-3.14f, 3.14f)) * R.In(18.f, 45.f)); float Near = 60.f; for (const Auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f) Near = std::min(Near, C.At.Dist(P)); for (const Walker& O : D.People) if (O.bUsed && O.Want == EWant::Hunt) Near = std::min(Near, O.At.Dist(P)); const float V = Near + (D.KindOf(P) == 2 ? 14.f : 0.f) + R.In(0.f, 12.f); if (V > Top) { Top = V; Best = P; } } } Path = W.Path(At, Best); }
		while (!Path.empty() && Path.front().Dist(At) < 0.4f) Path.erase(Path.begin()); Pt New = At, F = D.Me.Face; if (!Path.empty()) { F = Norm(Path.front() - At); New = W.Slide(At, F * (Fast * Drive::H)); } if (New.Dist(Slow) > 1.f) { Slow = New; Held = 0.f; } else if ((Held += Drive::H) > 1.5f) { Path.clear(); Held = 0.f; }
		D.SetFoot(New, F, New.Dist(At) / Drive::H, true, false);
	}
};
static float Nearest(const Drive& D) { const Pt P = D.Spot(); float N = 99.f; for (const Auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f) N = std::min(N, C.At.Dist(P)); for (const Walker& O : D.People) if (O.bUsed && O.Police() && O.Want != EWant::Down) N = std::min(N, O.At.Dist(P)); return N; }

struct Tally { int Runs = 0, Home = 0, Taken = 0, Open = 0, Walked = 0, Over6 = 0; std::vector<float> Long; float Stand = 0.f, Boxed = 0.f, Calm = 0.f; Pt StandAt; uint32_t StandSeed = 0; };
static void Play(uint32_t Seed, int Level, int Skill, Tally& T) {
	Town Own(Seed, Level); Drive& D = *Own.D; D.bCrewAboard = true; D.StartGetaway(Seed & 1 ? Pt{-3.5f, 14.15f} : Pt{-2.f, -7.6f}, 1.5708f, 5, 3); Driver Me(D, Skill, Seed); Runner Legs(D, Own.W, Seed); float S = 0.f, Hot = 0.f, Beside = 0.f, Box = 0.f; bool bOut = false;
	for (; S < 1800.f && D.Getaway != EGetaway::Delivered && D.Getaway != EGetaway::Arrested; S += Drive::H) {
		if (D.Mine >= 0) D.Wheel = Me.Step(Drive::H); else { bOut = true; Legs.Step(5.f); if (Own.W.Home(D.Me.At) && D.Heat == 0) break; }
		D.Step(); D.Cues.clear(); D.Meets.clear(); if (D.Heat > 0) Hot = S; const float Fast = Len(D.Mine >= 0 ? D.Cars[size_t(D.Mine)].V : Pt{D.Me.Speed, 0.f}); Beside = Fast < 0.6f && Nearest(D) < 9.f && D.Heat > 0 && !Own.W.Home(D.Spot()) ? Beside + Drive::H : 0.f; if (Beside > T.Stand) { T.Stand = Beside; T.StandAt = D.Spot(); T.StandSeed = Seed; }
		Box = D.Boxed > 0.f ? Box + Drive::H : 0.f; T.Boxed = std::max(T.Boxed, Box); if (D.Heat == 0 && T.Calm == 0.f) T.Calm = S;
	}
	++T.Runs; T.Walked += bOut; if (D.Getaway == EGetaway::Arrested) ++T.Taken; else if (S < 1800.f) ++T.Home; else ++T.Open; T.Long.push_back(Hot); T.Over6 += Hot > 360.f;
}
static int Stands(bool bTurn) {
	int Bad = 0; for (const Pt P : {Pt{-70.f, 68.f}, Pt{-64.f, 60.f}, Pt{-20.f, 14.f}, Pt{36.f, 14.f}, Pt{60.f, -30.f}, Pt{4.f, -20.f}, Pt{-40.f, -11.f}, Pt{90.f, 40.f}}) for (int L = 0; L < 3; ++L) {
		float Worst = 0.f; int Free = 0; Pt Where; for (uint32_t Seed = 1; Seed <= 4; ++Seed) { Town Own(Seed, L); Drive& D = *Own.D; Pt A = Own.W.Nearest(P); if (bTurn) D.AddCar(EAuto::Sedan, A, 1.5708f, EDriver::None); Where = A; D.SetFoot(A, {1.f, 0.f}, 0.f, true, false); D.Crime(ECrime::BigJob, A); D.Heat = std::max(D.Heat, 3); D.Known = 1.f; D.Unseen = 0.f; D.LastSeen = A; Runner Legs(D, Own.W, Seed); float S = 0.f, Way = 0.f, Near = 0.f;
			for (; S < 300.f && D.Getaway != EGetaway::Arrested; S += Drive::H) { if (bTurn) { Way += 2.9f / 3.6f * Drive::H; const Pt To = Own.W.Slide(D.Me.At, (A + Ahead(Way) * 3.6f - D.Me.At) * 0.2f); const float V = std::min(3.2f, To.Dist(D.Me.At) / Drive::H); D.SetFoot(D.Me.At + Norm(To - D.Me.At) * (V * Drive::H), Norm(To - A), V, true, false); } D.Step(); D.Cues.clear(); D.Meets.clear(); if (D.Known >= 1.f && D.Unseen < 5.f) { D.Unseen = std::min(D.Unseen, 5.f); } D.Heat = std::max(D.Heat, 3); Near = Nearest(D) < 9.f && D.Getaway != EGetaway::Arrested ? Near + Drive::H : 0.f; Worst = std::max(Worst, Near); } Free += D.Getaway != EGetaway::Arrested; }
		printf("%s at %.0f, %.0f level %d: %d of 4 not taken in 5 minutes, longest beside police %.0f s\n", bTurn ? "round a car" : "standing", Where.X, Where.Y, L, Free, Worst); Bad += Free > 0; }
	return Bad;
}
int main(int C, char** V) {
	if (C > 1 && !strcmp(V[1], "--stand")) { Stands(false); return 0; } if (C > 1 && !strcmp(V[1], "--turn")) { Stands(true); return 0; }
	const int N = C > 1 ? atoi(V[1]) : 10, L0 = C > 2 ? atoi(V[2]) : -1, S0 = C > 3 ? atoi(V[3]) : 1, First = C > 4 ? atoi(V[4]) : 1; static const char* Ln[] = {"easy", "normal", "hard"};
	printf("%-7s %5s %5s %6s %5s %6s | %6s %6s %6s %6s | %6s %6s\n", "level", "runs", "home", "taken", "open", "onfoot", "middle", "9of10", "most", "over6", "stand", "boxed");
	for (int L = 0; L < 3; ++L) if (L0 < 0 || L == L0) { Tally T; for (int K = 0; K < N; ++K) Play(uint32_t(First + K), L, S0, T); std::sort(T.Long.begin(), T.Long.end()); const float Q = 100.f / float(N); printf("%-7s %5d %4.0f%% %5.0f%% %4.0f%% %5.0f%% | %6.0f %6.0f %6.0f %6d | %6.0f %6.0f   longest stand at %.0f, %.0f seed %u\n", Ln[L], T.Runs, float(T.Home) * Q, float(T.Taken) * Q, float(T.Open) * Q, float(T.Walked) * Q, T.Long[T.Long.size() / 2], T.Long[size_t(float(T.Long.size() - 1) * 0.9f)], T.Long.back(), T.Over6, T.Stand, T.Boxed, T.StandAt.X, T.StandAt.Y, T.StandSeed); fflush(stdout); }
	return 0;
}
