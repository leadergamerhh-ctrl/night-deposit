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
	for (int S = 0; S < int(EStore::Count); ++S) { bool bNight = false; for (float H = 0.f; H < 24.f; H += 0.1f) { CityClock C; C.Set(H); bNight |= C.MayRob(EStore(S)); if (C.MayRob(EStore(S))) T(C.Part() == EDayPart::Night); } T(bNight == StoreHours[S].bRob); } // every store that can be robbed every night, none by day
	{ CityClock C; C.Set(-1.f); T(C.Hour == 23.f); C.Step(NAN, false); T(C.Hour == 23.f); C.Step(-5.f, false); T(C.Hour == 23.f); }
	{ CityClock C; C.Set(12.f); const float U = C.Until(20.f); float S = 0.f; while (C.Hour < 20.f && S < 2000.f) { C.Step(1.f / 60.f, false); S += 1.f / 60.f; } T(std::fabs(S - U) < 0.5f && std::fabs(U - 360.f) < 0.5f); C.Set(23.f); T(std::fabs(C.Until(5.f) - 480.f) < 0.5f); C.Set(20.f); T(C.Until(20.f) == 0.f); } // seconds of play
	{ CityClock C; C.Set(12.f, 3); T(C.Begin(false, false) == 0.f && C.Hour == 20.f && C.Days == 3); C.Set(12.f, 3); T(C.Begin(true, false) == CityClock::LastGuests && C.Hour == 20.f && C.Days == 3); // planned by day: tonight at eight
		C.Set(23.f, 3); T(C.Begin(false, false) == 0.f && C.Hour == 23.f && C.Days == 3); T(C.Begin(true, false) == CityClock::LastGuests && C.Hour == 20.f && C.Days == 4); C.Set(2.f, 4); T(C.Begin(true, false) > 0.f && C.Hour == 20.f && C.Days == 4); C.Set(6.f, 4); T(C.Begin(false, false) == 0.f && C.Hour == 20.f && C.Days == 4);
		C.Set(23.f, 3); T(C.Begin(true, true) == 0.f && C.Hour == 23.f && C.Days == 3); C.Set(20.1f, 3); T(C.Begin(true, true) == CityClock::LastGuests && C.Hour == 20.1f); // from the street: now
		C.Set(23.f, 3); C.Over(); T(C.Hour == 7.f && C.Days == 4); C.Set(4.f, 4); C.Over(); T(C.Hour == 7.f && C.Days == 4); C.Over(); T(C.Days == 5); }
	{ CityClock C; int Wet[4] = {}; bool bSame = true; for (int D = 1; D <= 400; ++D) for (int H = 0; H < 24; ++H) { C.Set(float(H) + 0.5f, D); const bool B = C.Rains(); bSame &= B == CityClock::Rains(D, float(H) + 0.1f); Wet[H / 6] += B; if (D == 1 && H >= 18) T(B); }
		std::printf("rain in 400 days: %.0f%% of the night, %.0f%% of the morning, %.0f%% of the afternoon, %.0f%% of the evening\n", Wet[0] / 24., Wet[1] / 24., Wet[2] / 24., Wet[3] / 24.); T(bSame && Wet[1] > Wet[2] + 300 && Wet[2] > 600 && Wet[0] < 2280); }
	{ CityClock C; C.Set(19.99f); T(C.Open(EStore::Moreau) && !C.Visits()); C.Set(12.f); T(C.Visits() && C.Bright() && C.Bed() == 20.f); C.Set(21.f); T(!C.Visits() && !C.Bright() && C.Bed() == 7.f); C.Set(6.f); T(!C.Visits() && !C.MayRob(EStore::Moreau)); }
	{ CityClock C; C.Set(22.f); T(C.MayRob(EStore::Cafe) && C.MayRob(EStore::Hotel) && C.MayRob(EStore::Newsstand)); C.Set(12.f); for (int S = 0; S < int(EStore::Count); ++S) T(C.Open(EStore(S)) == (EStore(S) != EStore::GunSeller) && !C.MayRob(EStore(S))); C.Set(23.f); T(C.Open(EStore::GunSeller) && !C.Open(EStore::Hardware) && !C.Open(EStore::Scrapyard)); }
	{ CityClock C; for (float H = 0.f; H < 24.f; H += 0.1f) { C.Set(H); const bool bDark = H >= 5.f && H < 6.f; T(C.Open(EStore::Cafe) == !bDark && C.Open(EStore::Newsstand) == !bDark); for (const EStore S : {EStore::Cafe, EStore::Hotel, EStore::Newsstand}) if (C.MayRob(S)) T(C.Open(S)); } } // whom he robs quietly is there to look away: rest only from five to six
	{ CityClock C; int N = 0; for (const StoreSpot& Q : StoreSpots) { T(std::fabs(std::hypot(Q.FaceX, Q.FaceY) - 1.f) < 1e-4f); if (Q.Store == EStore::Count) continue; ++N; const Hours& H = StoreHours[size_t(Q.Store)]; C.Set(H.Open + 0.01f); T(C.Open(Q.Store)); C.Set(H.Open - 0.1f); T(!C.Open(Q.Store)); C.Set(H.Shut); T(!C.Open(Q.Store)); T(!C.MayRob(Q.Store)); } T(N == 3); } // the three shops
	std::printf("day_tests: %d passed, %d failed\n", Pass, Fail); return Fail != 0;
}
