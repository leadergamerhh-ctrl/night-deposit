// The clock of the city (NRDay.h).
#include "NRDay.h"
#include <cstdio>
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
using namespace nr;

int main() {
	{ CityClock C; C.Set(7.f); float Light = 0.f, Dark = 0.f; DayShow Was = C.Show(); bool bEven = true; for (int K = 0; K < 60 * 60 * 24; ++K) { (CityClock::Within(C.Hour, 7.f, 19.f) ? Light : Dark) += 1.f / 60.f; C.Step(1.f / 60.f, false); const DayShow S = C.Show(); bEven &= std::fabs(S.Sun - Was.Sun) < 0.0017f && std::fabs(S.Lamps - Was.Lamps) < 0.0017f; T(!(S.Open > 0.f && S.MayRob > 0.f)); Was = S; }
		std::printf("a day of 24 minutes: %.0f s of daylight, %.0f s of night, it ends at %.2f o'clock\n", double(Light), double(Dark), double(C.Hour)); T(std::fabs(Light - 480.f) < 2.f); T(std::fabs(Dark - 960.f) < 2.f); T(std::fabs(C.Hour - 7.f) < 0.05f && C.Days == 2); T(bEven); } // Sun and lamps never jump: less than a tenth in a second
	{ CityClock C; C.Set(5.9f); for (int K = 0; K < 60 * 600; ++K) C.Step(1.f / 60.f, true); T(C.Hour == 5.9f); } // nothing is cut off by the morning
	{ CityClock C; C.Set(12.f, 3); C.Sleep(true); T(C.Hour == 20.f && C.Days == 3 && C.MayRob(EStore::Moreau)); C.Sleep(false); T(C.Hour == 7.f && C.Days == 4 && !C.MayRob(EStore::Moreau)); C.Set(2.f, 4); C.Sleep(false); T(C.Hour == 7.f && C.Days == 4); }
	for (int S = 0; S < int(EStore::Count); ++S) { bool bNight = false; for (float H = 0.f; H < 24.f; H += 0.1f) { CityClock C; C.Set(H); bNight |= C.MayRob(EStore(S)); if (C.MayRob(EStore(S))) T(C.Part() == EDayPart::Night); } T(bNight); } // every store every night, none by day
	{ CityClock C; C.Set(-1.f); T(C.Hour == 23.f); C.Step(NAN, false); T(C.Hour == 23.f); C.Step(-5.f, false); T(C.Hour == 23.f); }
	std::printf("day_tests: %d passed, %d failed\n", Pass, Fail); return Fail != 0;
}
