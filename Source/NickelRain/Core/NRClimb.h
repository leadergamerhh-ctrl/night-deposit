// Night Deposit core: the climb. His name in ten ranks, the goals of a job, the bond with the three, and everything he owns between two jobs as one block.
// Here now: types, names and thresholds of phase 4, step 2. What raises them comes from MONEY (Docs/PHASE4_STEP2.md, section 6).
#pragma once
#include "NRMoney.h"
#include <vector>

namespace nr {

constexpr int RankCount = 10;
constexpr const char* RankNames[RankCount] = {"Nobody", "On the Corner", "Small Fry", "Known Hand", "Safe Hand", "Talk of the Docks", "Front Page", "Night Name", "Untouchable", "The Night Crew"};
constexpr int RankFrom[RankCount] = {0, 4, 18, 36, 60, 88, 120, 158, 202, 250}; // so much name for it
constexpr const char* RankOpens[RankCount] = {"The hardware shop, the workbench and the lane", "The gun seller, parts for the drill, goals", "Doorman, magazines, a bigger bag, bribes", "The scrapyard, second barrels, the split", "The Riveter, Oiled Bit, Old Friend", "The Canal, heavy actions, the car wash", "The Longshore", "Begin at the skylight or in the alley, the cafe", "Any gun in the second hand", "A third gadget, and Meridian Bank on the table"};
constexpr int RankOf(int Name) { int R = 1; while (R < RankCount && Name >= RankFrom[R]) ++R; return R; } // 1 to 10

enum class EFeat : uint8_t { NoShot, NobodyHurt, BagsHome, Fast, Waves, NoFall, CrewStands, DrillRuns, Heads, PistolOnly, ShakenOff, Unseen, Count }; // the goals he can choose at the table. EGoal is something else: the sign in a job
struct FeatWords { const char* Text; int Grade[3]; }; // #: the number of the grade
constexpr FeatWords GoalTexts[] = {{"Do not fire a shot", {0, 0, 0}}, {"Nobody gets hurt", {0, 0, 0}}, {"Bring # bags home", {5, 7, 8}}, {"Be done in # minutes", {7, 6, 5}}, {"Break # waves", {1, 2, 3}}, {"Never go down", {0, 0, 0}}, {"No partner goes down", {0, 0, 0}}, {"The drill never stands over # seconds", {8, 5, 3}}, {"Hit # heads", {5, 10, 20}}, {"Fire only pistols", {0, 0, 0}}, {"Shake the hunt off in # seconds", {120, 80, 50}}, {"Not seen until the safe is open", {0, 0, 0}}};
static_assert(sizeof(GoalTexts) / sizeof(GoalTexts[0]) == size_t(EFeat::Count));
constexpr int BondFrom[2] = {30, 70}; // from here a partner has his skill, from here it grows
constexpr const char* BondTexts[3][2] = {{"Dot calls the side of the next wave 4 seconds early", "Dot calls the side of the next wave 6 seconds early"}, {"Sal carries faster and the car comes 8 seconds sooner", "Sal carries much faster and the car comes 14 seconds sooner"}, {"Augie mends the first jam alone", "Augie mends the first two jams alone"}};
constexpr const char* GiftTexts[3] = {"Dot has left something on the shelf for you", "Sal has left something on the shelf for you", "Augie has left something on the shelf for you"};

// What he owns between two jobs: the lines of save version 3 (section 8). MONEY changes it, HOME keeps it in nrg::Profile and writes it, BOTS play careers with it. Nothing uses it yet.
struct Career {
	int Dirty = 80, Clean = 40, Carried = 0, Tin = 0, Risk = 0;    // dollars. Tin: what Bell and Son cleans with the next job. Risk: of every hundred, how likely the part over the edge is lost
	int Name = 0, Bond[3] = {}; ESplit Split = ESplit::Fair;       // Bond: Dot, Sal, Augie, -20 to 100
	int Goal[3] = {-1, -1, -1}, Grades[int(EFeat::Count)] = {};    // Goal: EFeat, -1 none. Grades: how many of the three grades are met
	std::vector<int> Own; Fit Fits[GunCount]; float Used[GunCount] = {}; // Own: PartCode of every bought part. Used: how often he has worked with a gun
	int Scrap = 0, Gone = -1, Home = 1;                            // Gone: the gun the police have, -1 none. Home: step of the garage, 1 to 5
	uint32_t CarParts = 0, CarOn = 0, DrillParts = 0, DrillOn = 0, Vests = 0; EVest VestOn = EVest::None; bool bBigBag = false; // owned, and what is on. Vests: bits, 1 << EVest
	uint32_t Business = 0, Shops = 0, Tried = 0, Robbed = 0; int RobbedNight = -1; // EBusiness; bits of EStore he has found; EGun he has tried; EScore robbed in that night
	int Wanted = 0, WantedLast = 0, Sold[2][3] = {}, Dry = 0;      // Wanted: EBag. Sold: bags of silver, jewels and furs in the last two jobs. Dry: jobs in a row without anything new
	int Rank() const { return RankOf(Name); }
};

} // namespace nr
