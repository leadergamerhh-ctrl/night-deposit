// Night Deposit core: money. One table for rules, screen and bots: nobody writes a price, a share or a rank that opens something anywhere else (Docs/PHASE4_STEP2.md, sections 3 to 6).
//   PriceOf(goods, number)   CoinOf(...)   RankFor(...)   SiteOf(...)   WordsOf(...)   for everything that can be had; number as the comment of EGoods says. What he himself may have and pay: TagOf and Buy in NRClimb.h
#pragma once
#include "NRParts.h"
#include <iterator>
#include <vector>

namespace nr {

enum class EGoods : uint8_t { Gun, Part, CarPart, DrillPart, Vest, Bag, Trick, Garage, Business, GunBack, Count }; // what EOwn::Bought says in Who. Its Value: EGun, PartCode, bit of ECarPart or EDrillPart, EVest, 1, number of the bit in ETrick, the new step, bit of EBusiness, EGun
enum class ESplit : uint8_t { Fair, Generous, Greedy, Count };
enum class EBribe : uint8_t { None, Tip, Watchman, Sergeant, Count };
enum EBusiness : uint32_t { CarWash = 1, CafeShare = 2 };
enum class ECoin : uint8_t { Dirty, Clean, Both };                          // what he takes for it. Dirty money comes out of the pocket first, then out of the safe. Both: dirty first, clean for the rest
enum class ESite : uint8_t { Any, Hardware, GunSeller, Scrapyard, Bench, Table, Crew, Lift, Shelves, Range, Street }; // where he stands. Any: nobody asks
constexpr const char* SplitNames[] = {"Fair", "Generous", "Greedy"};
constexpr const char* SplitSays[] = {"A quarter for each", "You take less, they stay", "You take more, they know"};
constexpr const char* BribeNames[] = {"", "A tip", "The watchman", "The desk sergeant"};
constexpr const char* BribeSays[] = {"", "What differs tonight", "His first round is late", "Squad cars come later"};
constexpr const char* BribeFree[] = {"", "Free: go and look by day", "Free: watch his clock", "Free: cut the line"}; // the way without money
static_assert(sizeof(SplitNames) / sizeof(SplitNames[0]) == size_t(ESplit::Count) && sizeof(SplitSays) / sizeof(SplitSays[0]) == size_t(ESplit::Count) && sizeof(BribeNames) / sizeof(BribeNames[0]) == size_t(EBribe::Count) && sizeof(BribeSays) / sizeof(BribeSays[0]) == size_t(EBribe::Count));

// ---- what comes in ----
constexpr int HelpBase = 40, HelpEach = 20, HelpUnder = 300, HelpRank = 5; // after every second bad night in a row, and when less than HelpUnder lies in the safe, his partners put HelpBase and HelpEach for every rank up to HelpRank on the table: enough for one piece, and nobody gets rich by losing
constexpr int StartDirty = 80, StartClean = 40, RepairPay = 40, GoalPay = 25;
constexpr float SplitShare[] = {1.f, 0.8f, 1.3f}; constexpr int SplitBond[] = {3, 6, -4};
constexpr float WantedShare = 1.25f, OtherShare = 0.9f, TooMuchShare = 0.9f; constexpr int TooMuch = 4; // the buyers: more than four bags of one kind in the last two jobs is too much
constexpr float ScoreShare[] = {1.f, 0.6f, 0.3f, 0.1f};                       // the small robberies of one night, in their order
constexpr int BusinessPay[] = {60, 80}, BusinessTin[] = {150, 200};          // in the order of the bits
constexpr float PlayedLong = 120.f;                                        // a job lost sooner than this brings repairs, business and name only in part: nobody climbs by losing quickly
// ---- the tin of Bell and Son ----
constexpr int TinSteps[] = {250, 350, 450, 600, 800}, FeeOf100 = 15, RiskEach100 = 12, RiskMost = 60, TinTimes = 2; // by the step of the garage. TinTimes: so often as much goes in at most
// ---- what goes out ----
constexpr int DoctorEach = 15, DoctorMost = 45, WreckCost = 90, PlatesCost = 20, CostsPart = 5;  // together never over a fifth of the safe
constexpr int BribePrices[] = {0, 40, 60, 90}; constexpr float WatchmanLate = 40.f, SergeantLate = 12.f; // seconds
constexpr int TrickPrices[] = {150, 300, 250, 250, 350, 150, 300, 400}; // in the order of ETrick
constexpr int GunPrices[] = {0, 220, 380, 600, 90, 180, 260, 520};      // EGun
constexpr int CarPrices[] = {140, 160, 220, 280}, DrillPrices[] = {90, 120, 160}, VestPrices[] = {0, 110, 140, 180}, BagPrice = 150, GaragePrices[] = {0, 120, 250, 450, 700}, BusinessPrices[] = {600, 900};
constexpr int PartPrices[2][FitSlots] = {{70, 45, 70, 45, 80}, {80, 70, 60, 55, 40}}, HeavyScrap = 2; // for a share of 1; the heavy action is made at the bench and needs scrap too
constexpr float PartShare[] = {0.7f, 1.f, 1.15f, 1.25f, 0.7f, 0.85f, 0.9f, 1.25f};                   // EGun
// ---- what opens when. A rank 1 to 10 ----
constexpr int GunRanks[] = {1, 2, 5, 7, 2, 2, 3, 6}, TrickRanks[] = {2, 4, 3, 3, 5, 2, 5, 6}, GarageRanks[] = {1, 3, 5, 7, 9}, BusinessRanks[] = {6, 8}, PartRanks[2][FitSlots] = {{2, 1, 3, 1, 4}, {4, 3, 3, 3, 6}}, ActionUse[] = {2, 5}, DrillRank = 2, BagRank = 3, ScrapyardRank = 4;
enum class EOpen : uint8_t { Goals, Bribes, Split, StartPlaces, AnySecond, ThirdGadget, Meridian, Count };
constexpr int OpenRanks[] = {2, 3, 4, 8, 9, 10, 10};
constexpr bool RankOpen(EOpen What, int Rank) { return Rank >= OpenRanks[size_t(What)]; }
constexpr bool RankOpen(ESite At, int Rank) { return Rank >= (At == ESite::GunSeller ? 2 : At == ESite::Scrapyard ? ScrapyardRank : 1); } // the shops
static_assert(sizeof(GunPrices) / sizeof(GunPrices[0]) == size_t(EGun::Count) && sizeof(GunRanks) / sizeof(GunRanks[0]) == size_t(EGun::Count) && sizeof(PartShare) / sizeof(PartShare[0]) == size_t(EGun::Count) && sizeof(OpenRanks) / sizeof(OpenRanks[0]) == size_t(EOpen::Count));

// ---- the same for every kind of goods ----
constexpr int ToFive(float Dollars) { return 5 * int(Dollars / 5.f + 0.501f); }
constexpr int BitOf(uint32_t Bit) { int K = 0; while (K < 31 && !(Bit >> K & 1u)) ++K; return K; }
constexpr bool IsGoods(EGoods What, int N) {
	switch (What) {
	case EGoods::Gun: case EGoods::GunBack: return N > 0 && N < GunCount;
	case EGoods::Part: return IsPart(N);
	case EGoods::CarPart: return N == 1 || N == 2 || N == 4 || N == 8;
	case EGoods::DrillPart: return N == 1 || N == 2 || N == 4;
	case EGoods::Vest: return N > 0 && N < int(EVest::Count);
	case EGoods::Bag: return N == 1;
	case EGoods::Trick: return N >= 0 && N < int(std::size(TrickPrices));
	case EGoods::Garage: return N >= 2 && N <= 5;
	case EGoods::Business: return N == 1 || N == 2;
	default: return false; }
}
constexpr int PriceOf(EGoods What, int N) {
	if (!IsGoods(What, N)) return 0;
	switch (What) {
	case EGoods::Gun: return GunPrices[N];
	case EGoods::GunBack: return ToFive(float(GunPrices[N]) * 0.25f);
	case EGoods::Part: return ToFive(float(PartPrices[PartKind(N) - 1][PartSlot(N)]) * PartShare[PartGun(N)]);
	case EGoods::CarPart: return CarPrices[BitOf(uint32_t(N))];
	case EGoods::DrillPart: return DrillPrices[BitOf(uint32_t(N))];
	case EGoods::Vest: return VestPrices[N];
	case EGoods::Bag: return BagPrice;
	case EGoods::Trick: return TrickPrices[N];
	case EGoods::Garage: return GaragePrices[N - 1];
	case EGoods::Business: return BusinessPrices[N - 1];
	default: return 0; }
}
constexpr bool IsHeavy(EGoods What, int N) { return What == EGoods::Part && PartSlot(N) == int(EFitSlot::Action) && PartKind(N) == 2; }
constexpr ECoin CoinOf(EGoods What, int N) {
	if (What == EGoods::Gun || What == EGoods::GunBack) return ECoin::Dirty; if (What == EGoods::Part) return PartSlot(N) == int(EFitSlot::Barrel) || PartSlot(N) == int(EFitSlot::Magazine) ? ECoin::Dirty : ECoin::Clean;
	return What == EGoods::CarPart || What == EGoods::Vest || What == EGoods::Trick ? ECoin::Both : ECoin::Clean;
}
constexpr int RankFor(EGoods What, int N) {
	if (!IsGoods(What, N)) return 1;
	switch (What) {
	case EGoods::Gun: return GunRanks[N];
	case EGoods::Part: return PartRanks[PartKind(N) - 1][PartSlot(N)];
	case EGoods::CarPart: case EGoods::Vest: return ScrapyardRank;
	case EGoods::DrillPart: return DrillRank;
	case EGoods::Bag: return BagRank;
	case EGoods::Trick: return TrickRanks[N];
	case EGoods::Garage: return GarageRanks[N - 1];
	case EGoods::Business: return BusinessRanks[N - 1];
	default: return 1; }
}
constexpr ESite SiteOf(EGoods What, int N) {
	switch (What) {
	case EGoods::Gun: case EGoods::GunBack: return ESite::GunSeller;
	case EGoods::Part: return IsHeavy(What, N) ? ESite::Bench : CoinOf(What, N) == ECoin::Dirty ? ESite::GunSeller : ESite::Hardware;
	case EGoods::CarPart: case EGoods::Vest: return ESite::Scrapyard;
	case EGoods::DrillPart: case EGoods::Bag: return ESite::Hardware;
	case EGoods::Trick: return ESite::Crew;
	default: return ESite::Table; }
}
constexpr int TrickTeacher[] = {0, 1, 0, 1, 2, 2, 2, 1}; // Dot, Sal, Augie, in the order of ETrick
struct Ware { EGoods What = EGoods::Gun; int Number = 0; };
inline const std::vector<Ware>& Wares() { // all 112 things, in the order in which a page shows them
	static const std::vector<Ware> L = [] { std::vector<Ware> W; for (int G : {4, 5, 1, 6, 2, 7, 3}) W.push_back({EGoods::Gun, G}); for (int G : {0, 4, 5, 1, 6, 2, 7, 3}) for (int S = 0; S < FitSlots; ++S) for (int K = 1; K < FitKinds; ++K) W.push_back({EGoods::Part, PartCode(G, S, K)});
		for (int K = 0; K < CarPartCount; ++K) W.push_back({EGoods::CarPart, 1 << K}); for (int K = 0; K < DrillPartCount; ++K) W.push_back({EGoods::DrillPart, 1 << K}); for (int K = 1; K < int(EVest::Count); ++K) W.push_back({EGoods::Vest, K}); W.push_back({EGoods::Bag, 1});
		for (int K = 0; K < int(std::size(TrickPrices)); ++K) W.push_back({EGoods::Trick, K}); for (int K = 2; K <= 5; ++K) W.push_back({EGoods::Garage, K}); for (int K : {1, 2}) W.push_back({EGoods::Business, K}); return W; }();
	return L;
}

// ---- words: name, what it gives, what it costs him. At most 24 letters each, they stand on the card ----
constexpr PartWords GunWords[] = {{"Alderman revolver", "Always with you", "Six shots"}, {"Harbor pump gun", "Clears a doorway", "Weak from afar"}, {"Riveter submachine gun", "A wall of bullets", "Each one is light"}, {"Longshore rifle", "One shot, one man", "Slow, five rounds"}, {"Sparrow pocket pistol", "First in the hand", "Light bullets"}, {"Courier army pistol", "Eight quick shots", "No match for a long gun"}, {"Doorman double barrel", "Ends a fight up close", "Two shots, then load"}, {"Canal carbine", "Good in the middle", "Best at nothing"}};
constexpr PartWords CarWords[] = {{"Tyres", "Hold the wet road", "Less speed at the top"}, {"Boot", "Bags weigh less", "Holds the road less"}, {"Plates", "Takes far more hits", "Heavy, slower away"}, {"Engine", "Faster away and on top", "Breaks sooner"}};
constexpr PartWords DrillWords[] = {{"Cradle", "Jams once less", "Turns a little slower"}, {"Bit", "Opens the safe sooner", "Takes longer to mend"}, {"Motor", "Opens the safe sooner", "Jams once more"}};
constexpr PartWords VestWords[] = {{"", "", ""}, {"Coat", "A quarter more rounds", "A little less armour"}, {"Padded vest", "Armour is back sooner", "Less of it"}, {"Steel vest", "Much more armour", "Slower on your feet"}};
constexpr PartWords BagWords = {"Bigger doctor's bag", "Helps four times", "Longer to put down"};
constexpr PartWords TrickWords[] = {{"Soft soles", "Steps a third quieter", ""}, {"Steel lining", "20 more armour", ""}, {"Quick hands", "Load and switch faster", ""}, {"Mule straps", "Bags slow you half", ""}, {"Oiled bit", "Drills faster, jams less", ""}, {"Spare rope", "Four ropes, ties faster", ""}, {"Old friend", "The car comes sooner", ""}, {"Second wind", "Get up once by yourself", ""}};
constexpr PartWords GarageWords[] = {{"Bell and Son", "", ""}, {"Light and a stove", "The tin holds $350", ""}, {"Hoist and shelves", "The tin holds $450", ""}, {"Radio and trophies", "The tin holds $600", ""}, {"Everything polished", "The tin holds $800", ""}};
constexpr PartWords BusinessWords[] = {{"The car wash", "$60 clean with each job", ""}, {"A share in the cafe", "$80, and a place to hide", ""}};
constexpr const PartWords& WordsOf(EGoods What, int N) {
	if (!IsGoods(What, N)) return VestWords[0];
	switch (What) {
	case EGoods::Gun: case EGoods::GunBack: return GunWords[N];
	case EGoods::Part: return PartSays(EGun(PartGun(N)), PartSlot(N), PartKind(N));
	case EGoods::CarPart: return CarWords[BitOf(uint32_t(N))];
	case EGoods::DrillPart: return DrillWords[BitOf(uint32_t(N))];
	case EGoods::Vest: return VestWords[N];
	case EGoods::Bag: return BagWords;
	case EGoods::Trick: return TrickWords[N];
	case EGoods::Garage: return GarageWords[N - 1];
	case EGoods::Business: return BusinessWords[N - 1];
	default: return VestWords[0]; }
}

} // namespace nr
