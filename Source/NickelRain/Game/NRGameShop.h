// The whole game in Unreal, the part without Unreal in it: what he buys, learns, fits and takes along, what the places of the garage offer, and the page that is open while he does it.
// Flow owns one Shop and calls it. Shop changes the options and the profile, sets its marks and says what has happened; Flow saves and tells everybody (Flow::Kept). It never saves while a job runs.
// Prices, ranks and parts are in Core/NRMoney.h, NRParts.h and NRClimb.h. Pages, ranks and the three shops of phase 4, step 2 are empty here: HOME fills them.
#pragma once
#include "Game/NRGameHome.h"
#include "Game/NRGameProfile.h"
#include "Game/NRGameState.h"

namespace nrg {

enum class ENear : uint8_t { None, Shop, Home, Bed, Store, Shut,
	Bench, Range, Lift, Shelves, Masks, Safe, Radio, Crew, Door, Hardware, GunSeller, Scrapyard, Wash }; // where the free walk offers more. Shop: Moreau's at night, a job begins here. Home: the table of the garage, a job is planned. Bed: he can sleep, Flow::BedTo tells until when. Store: Moreau's by day, he may go in as a customer. Shut: one of these places, but not now, Flow::ShutTill tells why
	// Bench to Door: the places of the garage, Crew is Dot, Sal or Augie (Flow::HomeAt says who). Hardware to Scrapyard: the three shops. Wash: his own car wash. So far only Home and Bed are given
constexpr const auto& GunPrice = nr::GunPrices; constexpr const auto& TrickPrice = nr::TrickPrices;

struct PurseShow { // for the screen, all float. Until version 3 of the save: Clean is all the money he has, and the rest stands at its beginning
	float Dirty = 0.f, Clean = 0.f, Carried = 0.f, Tin = 0.f, TinMost = 0.f, TinRisk = 0.f; // dollars. TinMost: what the tin takes without risk. TinRisk: 0..1
	float Name = 0.f, Rank = 1.f, RankFrom = 0.f, RankTo = 0.f;                              // Rank 1 to 10; its bar goes from RankFrom to RankTo
	float Bond[3] = {}, Home = 1.f, Scrap = 0.f, Wanted = 0.f, Business = 0.f;               // Dot, Sal, Augie, -20 to 100; step of the garage; nr::EBag that is wanted tonight; bits of nr::EBusiness
	float Goal[3] = {-1.f, -1.f, -1.f}, GoalDone[3] = {};                                    // nr::EFeat or -1; the grade that is met, 0 to 3
};
enum class EDesk : uint8_t { None, Bench, Range, Lift, Shelves, Masks, Table, Safe, Crew, Hardware, GunSeller, Scrapyard, After, Count }; // the page that is open. After: after a job
enum class EOffer : uint8_t { Yours, On, Ready, TooDear, NeedsRank, NeedsUse, NeedsGun, NotReady, Count };
struct Offer { // one row of a page
	struct Pair { const char* Word = ""; float Old = 0.f, New = 0.f; bool bLess = false; }; // bLess: a smaller number is the better one
	std::string Name, Plus, Minus; int Price = 0; bool bClean = false; EOffer State = EOffer::Ready; int Needs = 0; // Needs: the rank for NeedsRank, the jobs for NeedsUse
	Pair Pairs[6]; int N = 0;      // N: how many of the six are used
};
struct BenchShow { int Gun = 0, Slot = -1, Kind = 0; float T = -1.f; }; // nr::EGun, nr::EFitSlot, 0 to 2, and the second of the move, 0 to 2.9; below 0 nothing moves
struct DeskShow { EDesk Kind = EDesk::None; int Row = 0, Page = 0, Pages = 1; std::vector<Offer> Offers; BenchShow Bench; bool Open() const { return Kind != EDesk::None; } };

class Shop {
public:
	struct News_ { EOwn What; int Who = 0; float Value = 0.f; };
	bool bKeep = false, bKeepOptions = false; std::vector<News_> Said; // Flow::Kept reads and clears them after every call
	Shop(Options& O, Profile& P, PurseShow& Money, DeskShow& Page) : Opt(O), Owned(P), Purse(Money), Desk(Page) {} Shop(const Shop&) = delete; Shop& operator=(const Shop&) = delete;

	static ENear At(const nr::World::Place* H) { return !H ? ENear::None : !std::strcmp(H->Id, "home_table") ? ENear::Home : !std::strcmp(H->Id, "home_bed") ? ENear::Bed : ENear::None; } // what this place of the garage offers
	bool BuyGun(int Gun) { if (Gun < 0 || Gun >= int(nr::EGun::Count)) return false; if (!Owned.Owns(Gun)) { if (Owned.Cash < GunPrice[Gun]) return false; Owned.Cash -= GunPrice[Gun]; Owned.Guns.push_back(Gun); bKeep = true; } if (Gun > 0) { Opt.Gun = Gun; bKeepOptions = true; } return true; } // also chooses it. false: too little money
	bool BuyTrick(int Trick) { if (Trick < 0 || Trick >= int(std::size(TrickPrice)) || Owned.Knows(Trick)) return false; if (Owned.Cash < TrickPrice[Trick]) return false; Owned.Cash -= TrickPrice[Trick]; Owned.Tricks.push_back(Trick); bKeep = true; return true; }
	void ToggleGadget(int G) { const auto I = std::find(Opt.Bag.begin(), Opt.Bag.end(), G); if (I != Opt.Bag.end()) Opt.Bag.erase(I); else { Opt.Bag.push_back(G); if (Opt.Bag.size() > 2) Opt.Bag.erase(Opt.Bag.begin()); } bKeepOptions = true; }

	PurseShow Show() const { PurseShow S; S.Clean = float(Owned.Cash); S.RankTo = float(nr::RankFrom[1]); return S; }
	void Open(EDesk Kind) { Desk = {}; Desk.Kind = Kind; if (Desk.Open()) Say(EOwn::DeskOpen, 0, float(int(Kind))); } // HOME: fills Offers
	void Pick(int Row) { if (Desk.Open() && Row >= 0 && Row < int(Desk.Offers.size())) Desk.Row = Row; }              // HOME: buys, fits or takes what stands there
	void Turn(int By) { if (Desk.Open()) Desk.Page = std::clamp(Desk.Page + By, 0, std::max(0, Desk.Pages - 1)); }
	void Shut() { if (!Desk.Open()) return; Say(EOwn::DeskShut, 0, float(int(Desk.Kind))); Desk = {}; }
private:
	Options& Opt; Profile& Owned; PurseShow& Purse; DeskShow& Desk;
	void Say(EOwn What, int Who = 0, float Value = 0.f) { Said.push_back({What, Who, Value}); }
};

} // namespace nrg
