// Night Deposit core: money. One table for rules, screen and bots: nobody writes a price anywhere else.
// Here now: the prices as they were before phase 4, step 2, and the types of that step. MONEY brings its prices and functions (Docs/PHASE4_STEP2.md, section 3).
#pragma once
#include "NRParts.h"

namespace nr {

constexpr int TrickPrices[] = {150, 300, 250, 250, 350, 150, 300, 400}; // in the order of ETrick
constexpr int GunPrices[] = {0, 0, 350, 500, 90, 180, 260, 520};        // EGun. The first four as before; the four new ones as in section 3, no page sells them yet
static_assert(sizeof(GunPrices) / sizeof(GunPrices[0]) == size_t(EGun::Count));

enum class EGoods : uint8_t { Gun, Part, CarPart, DrillPart, Vest, Bag, Trick, Garage, Business, GunBack, Count }; // what EOwn::Bought says in Who. Its Value: EGun, PartCode, bit of ECarPart or EDrillPart, EVest, 1, number of the bit in ETrick, the new step, bit of EBusiness, EGun
enum class ESplit : uint8_t { Fair, Generous, Greedy, Count };
enum class EBribe : uint8_t { None, Tip, Watchman, Sergeant, Count };
enum EBusiness : uint32_t { CarWash = 1, CafeShare = 2 };
constexpr const char* SplitNames[] = {"Fair", "Generous", "Greedy"};
constexpr const char* BribeNames[] = {"", "A tip", "The watchman", "The desk sergeant"};
static_assert(sizeof(SplitNames) / sizeof(SplitNames[0]) == size_t(ESplit::Count) && sizeof(BribeNames) / sizeof(BribeNames[0]) == size_t(EBribe::Count));

} // namespace nr
