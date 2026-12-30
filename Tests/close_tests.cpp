// Closing time: the customers of an open shop leave by the one door, whoever stands about, and nobody jumps. The crew waits for it, so a job where they hold each other up at the door never begins.
#include "NRJob.h"
#include <cstdio>
#include <memory>
using namespace nr;

static int Good = 0, Bad = 0;
static void Check(bool b, const char* What, int Line) { if (b) { ++Good; return; } ++Bad; std::printf("FAIL line %d: %s\n", Line, What); }
#define T(X) Check((X), #X, __LINE__)

int main(int C, char** V) {
	const int N = C > 1 ? std::atoi(V[1]) : 40; constexpr float Dt = 1.f / 60.f; constexpr Pt Watch[] = {{7.6f, -2.2f}, {1.2f, 3.4f}, {3.1f, 0.7f}, {2.2f, -1.3f}}; const char* Name[] = {"on the pavement", "among them in the shop", "beside the door", "in front of the door"};
	for (int Place = 0; Place < 4; ++Place) {
		int Open = 0, Left = 0, Jobs = 0; float Late = 0.f, Jump = 0.f;
		for (int Level = 0; Level < 3; ++Level) for (int S = 0; S < N; ++S) {
			JobSetup Set; Set.Seed = uint32_t(S * 7919 + 1 + Place * 13); Set.Level = EHardness(Level); auto J = std::make_unique<Job>(Set); J->Me.At = J->Me.Last = J->W.Nearest(Watch[Place]); float T_ = 0.f; ++Jobs;
			for (; T_ < Set.OpenFor + 60.f && J->bOpen && J->Stage == EJobStage::Look; T_ += Dt) {
				Pt Was[16]; for (size_t K = 0; K < J->Civs.size(); ++K) Was[K] = J->Civs[K].At; JobInput I; I.Yaw = J->Me.Yaw; J->Input(I); J->Tick(Dt); J->Cues.clear();
				for (size_t K = 0; K < J->Civs.size(); ++K) if (J->Civs[K].Task != ECiv::Gone) Jump = std::max(Jump, Was[K].Dist(J->Civs[K].At));
			}
			Open += J->bOpen; Late = std::max(Late, T_ - Set.OpenFor); for (const Civ& P : J->Civs) Left += P.Task != ECiv::Gone && J->W.Inside(P.At);
		}
		std::printf("he stands %-23s %d jobs, %d still open after a minute, %d customers left inside, the last door shut after %.1f s, biggest step %.3f m\n", Name[Place], Jobs, Open, Left, double(Late), double(Jump)); T(Open == 0); T(Left == 0); T(Late < 30.f); T(Jump < 0.15f);
	}
	std::printf("close_tests: %d passed, %d failed\n", Good, Bad); return Bad ? 1 : 0;
}
