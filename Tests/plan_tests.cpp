// Tonight at the pawnshop: what the seed changes, the way of the car, the walk out of the back room (NRJobPlan.h).
#include "NRJob.h"
#include <memory>
#include <cstdio>
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
using namespace nr;

static void Words() { for (int K = 1; K < int(EStep::Count); ++K) { T(StepTexts[K].Head[0]); T(StepTexts[K].Say[0]); } for (int K = 1; K < int(EDo::Count); ++K) T(DoNames[K] && DoNames[K][0]); T(std::size(DoNames) == size_t(EDo::Count)); }
static void SameSeedSameNight() { // what he saw while looking around is true when it gets loud, and again when he tries the same night once more
	for (uint32_t Seed = 1; Seed <= 24; ++Seed) { JobSetup S; S.Seed = Seed; S.OpenFor = 0.f; auto A = std::make_unique<Job>(S), B = std::make_unique<Job>(S); const HeistShow Q = A->Twist.Show(*A), R = B->Twist.Show(*B); T(Q.Alley == R.Alley && Q.Furs == R.Furs && Q.Lever == R.Lever && Q.FirstSide == R.FirstSide && Q.Bar == R.Bar); A->GoLoud(1); const HeistShow L = A->Twist.Show(*A); T(L.Alley == Q.Alley); T(L.FirstSide == Q.FirstSide); T(float(A->bCarInAlley) == Q.Alley); }
}
int main() { Words(); SameSeedSameNight(); std::printf("plan_tests: %d passed, %d failed\n", Pass, Fail); return Fail != 0; }
