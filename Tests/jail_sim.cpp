// Nights in the cell with the real rules and four players (jail_bot.h).   jail_sim [nights a player, 400]     jail_sim --tell <player 0-3> <seed> [dry|rain] [place]   one night, line by line     jail_sim --cost   what a step costs
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "jail_bot.h"
using namespace nr;

struct Sum { int N = 0, How[4] = {}; std::vector<float> Out, Tool, Alarm; float Warned = 0.f, Drops = 0.f, Close = 0.f, Scares = 0.f, Work = 0.f, Wait = 0.f, Sweeps = 0.f; float Pct(int K) const { return 100.f * float(How[K]) / float(N); } float Gone() const { return Pct(0) + Pct(1); } };
static float At(std::vector<float>& V, float P) { if (V.empty()) return 0.f; std::sort(V.begin(), V.end()); return V[std::min(V.size() - 1, size_t(P * float(V.size())))]; }
static Sum Play(EInmate Who, int Nights, NightPlan P, int Rain, bool bPlaces = false) { Sum S; for (int K = 0; K < Nights; ++K) { P.bRain = Rain < 0 ? K % 4 != 0 : Rain > 0; if (bPlaces) P.Place = K % 3; const CellNight N = PlayNight(Who, uint32_t(K * 7 + 11), P); ++S.N; ++S.How[N.How]; if (N.How < 2) { S.Out.push_back(N.Time); if (N.Alarm > 0.f) S.Alarm.push_back(N.Alarm); } if (N.FirstTool > 0.f) S.Tool.push_back(N.FirstTool); S.Warned += float(N.Warned); S.Drops += float(N.Drops); S.Close += float(N.Close); S.Scares += float(N.Scares); S.Work += N.Work; S.Wait += N.Wait; S.Sweeps += float(N.Sweeps); } return S; }

int main(int C, char** V) {
	if (C > 3 && !std::strcmp(V[1], "--tell")) { NightPlan P; P.bRain = C < 5 || V[4][0] != 'd'; P.Place = C > 5 ? std::atoi(V[5]) : 0; const CellNight N = PlayNight(EInmate(std::atoi(V[2]) & 3), uint32_t(std::atoi(V[3])), P, Ward, true); std::printf("how %d after %.1f s\n", N.How, double(N.Time)); return 0; }
	if (C > 1 && !std::strcmp(V[1], "--cost")) { const auto T0 = std::chrono::steady_clock::now(); long Steps = 0; for (int K = 0; K < 40; ++K) { CellRoom R(Ward, uint32_t(K), {}); CellIn I; for (int N = 0; N < 14400; ++N, ++Steps) { R.Step(.05f, I); R.Cues.clear(); } } const double S = std::chrono::duration<double>(std::chrono::steady_clock::now() - T0).count(); std::printf("%ld steps, %.5f ms a step\n", Steps, S * 1000. / double(Steps)); return 0; }
	const int Nights = C > 1 ? std::max(20, std::atoi(V[1])) : 400; struct Mode { const char* Name; NightPlan P; int Rain; bool bPlaces; }; NightPlan A, New, File, Dog, Cell3, Short; New.Hard = Ward.NewBars; File.bFile = true; Dog.bDog = true; Cell3.Cell = 2; Cell3.bFile = true; Short.Start = 0.f;
	const Mode Modes[] = {{"rain in 3 nights of 4", A, -1, false}, {"dry", A, 0, false}, {"new bars, iron in one of three places", New, -1, true}, {"with the file", File, -1, false}, {"Dot at the desk", Dog, -1, false}, {"cell 3 with the file", Cell3, -1, false}, {"the shortest night, from midnight", Short, -1, false}};
	// the aims of Docs/PHASE4_STEP4.md, section 11. The hasty one is measured without the nights in which the police run after him: to break the corner out with Hobb already coming is allowed, and costs a hunt
	int Bad = 0; float Base[4] = {}, Mid[4] = {}; const float Low[4] = {90.f, 65.f, 50.f, 0.f}, High[4] = {100.f, 90.f, 80.f, 40.f};
	for (size_t M = 0; M < std::size(Modes); ++M) { std::printf("%s\n", Modes[M].Name); for (int W = 0; W < 4; ++W) { Sum S = Play(EInmate(W), Nights, Modes[M].P, Modes[M].Rain, Modes[M].bPlaces); const float F = float(S.N);
		std::printf("  %-15s unseen %5.1f  heard %4.1f  found %5.1f  morning %4.1f %%   out after %3.0f %3.0f %3.0f, longest %3.0f s   iron at %3.0f   called %.1f  swept %.2f  comes %.1f  drops %.1f, close %.2f   works %3.0f waits %3.0f s   bed seen after %.0f\n", Inmates[W].Name, double(S.Pct(0)), double(S.Pct(1)), double(S.Pct(2)), double(S.Pct(3)), double(At(S.Out, .1f)), double(At(S.Out, .5f)), double(At(S.Out, .9f)), double(At(S.Out, 1.f)), double(At(S.Tool, .5f)), double(S.Warned / F), double(S.Sweeps / F), double(S.Scares / F), double(S.Drops / F), double(S.Close / F), double(S.Work / F), double(S.Wait / F), double(At(S.Alarm, .5f)));
		if (M == 0) { Base[W] = S.Gone(); Mid[W] = At(S.Out, .5f); const float Aim = W == 3 ? S.Pct(0) : S.Gone(); if (Aim < Low[W] - 10.f || Aim > High[W] + 10.f || Mid[W] > 360.f) { ++Bad; std::printf("OFF  %s: out %.1f %%, aim %.0f to %.0f\n", Inmates[W].Name, double(Aim), double(Low[W]), double(High[W])); } }
		if (M == 3 && W < 3 && At(S.Out, .5f) > Mid[W] - 10.f) { ++Bad; std::printf("OFF  the file does not help %s\n", Inmates[W].Name); } if (M == 4 && W == 1 && S.Gone() < Base[W] - 4.f) { ++Bad; std::printf("OFF  Dot makes it worse\n"); } } }
	std::printf("%d nights a player and line, %d aims missed by more than ten points\n", Nights, Bad); return Bad ? 1 : 0;
}
