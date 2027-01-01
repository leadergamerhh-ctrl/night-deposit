// The three shops of phase 4, step 2, as one sees them: when they are open and who stands behind the counter. The models are Art/stores.py, the places Content/Python/nr_plan.py (STORES, same order).
// The hours are those of nr::StoreHours.
#pragma once
#include "Core/NRDay.h"
#include <cmath>

namespace nrt {
struct Store { const char* Name; float X, Y, Z, Yaw; }; // X, Y, Yaw: the man behind the counter
constexpr Store Stores[] = {{"hardware", -66.56f, -21.72f, .05f, 0.f}, {"guns", -64.94f, -57.52f, .02f, 0.f}, {"scrap", 64.66f, -42.35f, .015f, 1.5708f}, {"coats", 23.65f, -26.35f, .05f, 0.f}, {"radio", 28.38f, 46.72f, .05f, 0.f}, {"box", 13.7f, .24f, .03f, 3.1416f}};
constexpr Store HardwareRoom{"hardware", -70.24f, -26.62f, .052f, 0.f}; // where he stands once the map has his shop as a room
constexpr Store RadioBoy{"boy", 25.0f, 45.72f, .05f, 0.f}; // he repairs a set at the bench behind Halloran and looks up when somebody comes
inline int TryNews = -1, TryBox = -1, TryQueue = -1, TryBoxLeft = 1; // testers, nr.Box
constexpr int TicketBox = 5, BoxQueue = 960; // the cashier of the theater; Person::Id of the first who waits before her
/** What she does, as the rules will say it: 0 she sells, 2 she counts with her back to the street, 40 seconds of play after a show begins and for 20; an hour of the night is 80 of them. */
inline int BoxDoes(float Hour) { for (const float Show : {20.f, 22.f}) if (Hour >= Show + .5f && Hour < Show + .75f) return 2; return 0; }
inline int BoxWaits(float Hour) { for (const float Show : {20.f, 22.f}) if (Hour > Show - .6f && Hour < Show + .2f) return Hour < Show - .35f ? 2 : Hour < Show + .05f ? 3 : 1; return Hour >= 18.5f && Hour < 19.f ? 1 : 0; }
constexpr int StoreCount = int(sizeof(Stores) / sizeof(Stores[0]));
constexpr int FirstKeeper = 951; // Person::Id of the first of them
constexpr int KnownStores = 3; // the rules know the hours of so many; the stores of step 3 open from 9 to 19 until "the split of step 3"
inline bool StoreOpen(int K, float Hour) { if (K == TicketBox) return Hour >= 18.f; if (K >= KnownStores && K < StoreCount) return Hour >= 9.f && Hour < 19.f; nr::CityClock C; C.Hour = Hour; return K >= 0 && K < StoreCount && C.Open(nr::EStore(int(nr::EStore::Hardware) + K)); }
constexpr int Comet = StoreCount; // the cafe: nobody of the three, but its lamps, its sign and its chairs go by the clock too
struct CafeDoor { // the Comet as one sees it: it is open all night but for the hour before six, as long as it is open or the rules let him rob it under the eyes of the waitress; and it never shuts while he stands in it or right before it, or the waitress would be gone before his eyes. Everybody who asks has one of these and hears the same
	bool bOpen = true, bKnown = false;
	bool Ask(float Hour, float X, float Y) { nr::CityClock C; C.Hour = Hour; const bool bNow = C.Open(nr::EStore::Cafe) || C.MayRob(nr::EStore::Cafe); if (!bKnown || std::hypot(X - 37.7f, Y - 1.5f) > 13.f) bOpen = bNow; bKnown = true; return bOpen; }
};
constexpr float HomeLight[5] = {1.f, 1.7f, 1.95f, 2.1f, 2.4f}; // the lamps of the garage at its five steps, as a share of the first
constexpr float PileFrom[5] = {1.f, 100.f, 500.f, 1500.f, 4000.f}; // so many dollars make the money in the safe one size bigger
constexpr int PileOf(float Dollars) { int N = 0; for (float F : PileFrom) N += Dollars >= F ? 1 : 0; return N; }
} // namespace nrt
