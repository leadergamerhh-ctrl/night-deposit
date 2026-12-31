// The police of the job as the player reads them: nerve, side, specialists who announce themselves (NRJobFront.h).
#include "NRJob.h"
#include <memory>
#include <cstdio>
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
using namespace nr;

int main() { // three waves with nobody who fights back: every specialist is announced, the numbers stay in their bounds
	int Came = 0, Shown = 0; for (uint32_t Seed = 1; Seed <= 6; ++Seed) { JobSetup S; S.Seed = Seed; S.OpenFor = 0.f; auto J = std::make_unique<Job>(S); J->GoLoud(1); J->Me.bMasked = true;
		for (int K = 0; K < 60 * 260 && J->Stage == EJobStage::Loud; ++K) { J->Me.Health = 100.f; J->Me.bDown = false; J->Input({}); J->Tick(1.f / 60.f); const FrontShow Q = J->Siege.Show(*J); T(Q.Nerve >= 0.f && Q.Nerve <= 1.f); T(Q.NewIn >= 0.f && Q.NewIn <= Front::Tell); T(Q.Side >= 0.f && Q.Side <= 2.f);
			for (const JobCue& C : J->Cues) if (C.What == EJobCue::SpecialComes) { ++Came; Shown += int(Q.NewWho) == C.Who && int(Q.New) == int(C.Value); } J->Cues.clear(); } }
	std::printf("specialists: %d came, %d of them were shown in the same step\n", Came, Shown); T(Came > 3); T(Shown * 10 >= Came * 9); std::printf("front_tests: %d passed, %d failed\n", Pass, Fail); return Fail != 0; }
