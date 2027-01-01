// The three shops of phase 4, step 2, as one sees them: when they are open and who stands behind the counter. The models are Art/stores.py, the places Content/Python/nr_plan.py (STORES, same order).
// The hours are those of Docs/PHASE4_STEP2.md, section 6. Once CityClock knows these shops (EStore::Hardware and so on), Open() asks it and the two numbers here go.
#pragma once
#include "Core/NRDay.h"

namespace nrt {
struct Store { const char* Name; float From, To; float X, Y, Z, Yaw; }; // X, Y, Yaw: the man behind the counter
constexpr Store Stores[] = {{"hardware", 8.f, 18.f, -66.56f, -21.72f, .05f, 0.f}, {"guns", 21.f, 5.f, -64.94f, -57.52f, .02f, 0.f}, {"scrap", 7.f, 19.f, 64.66f, -42.35f, .015f, 1.5708f}};
constexpr int StoreCount = int(sizeof(Stores) / sizeof(Stores[0]));
constexpr int FirstKeeper = 951; // Person::Id of the first of them
inline bool StoreOpen(int K, float Hour) { return K >= 0 && K < StoreCount && nr::CityClock::Within(Hour, Stores[K].From, Stores[K].To); }
constexpr float HomeLight[5] = {1.f, 1.7f, 1.95f, 2.1f, 2.4f}; // the lamps of the garage at its five steps, as a share of the first
constexpr float PileFrom[5] = {1.f, 100.f, 500.f, 1500.f, 4000.f}; // so many dollars make the money in the safe one size bigger
constexpr int PileOf(float Dollars) { int N = 0; for (float F : PileFrom) N += Dollars >= F ? 1 : 0; return N; }
} // namespace nrt
