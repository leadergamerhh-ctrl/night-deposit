// Night Deposit core: the climb. Everything he owns between two jobs as one block (Career), and everything that changes it: buying, fitting, the tin, small robberies, the page after a job, his name in ten ranks, goals, the bond with the three. No world in here, only numbers.
//   Career C;   NightBegins(C, seed);   Buy(C, EGoods::Part, PartCode(0, 1, 1));   FitOn(C, 0, 1, 1);   Pack(setup, C, gun, second);   ... the job ...   Bill B = Settle(C, facts);
// The page after the job shows B. When he turns the split there: set Career::Split in the copy from before the job and call Settle with it again; the same facts always give the same bill.
#pragma once
#include "NRMoney.h"
#include <algorithm>
#include <string>

namespace nr {

constexpr int RankCount = 10;
constexpr const char* RankNames[RankCount] = {"Nobody", "On the Corner", "Small Fry", "Known Hand", "Safe Hand", "Talk of the Docks", "Front Page", "Night Name", "Untouchable", "The Night Crew"};
constexpr int RankFrom[RankCount] = {0, 4, 18, 36, 60, 88, 120, 158, 202, 250}; // so much name for it
constexpr const char* RankOpens[RankCount] = {"The hardware shop, the workbench and the lane", "The gun seller, parts for the drill, goals", "Doorman, magazines, a bigger bag, bribes", "The scrapyard, second barrels, the split", "The Riveter, Oiled Bit, Old Friend", "The Canal, heavy actions, the car wash", "The Longshore", "Begin at the skylight or in the alley, the cafe", "Any gun in the second hand", "A third gadget, and Meridian Bank on the table"};
constexpr int RankOf(int Name) { int R = 1; while (R < RankCount && Name >= RankFrom[R]) ++R; return R; } // 1 to 10
// Half way between two ranks: something to look at, no number of a fight changes. Career::Wear says what he has on
enum class ELook : uint8_t { Mask, Gloves, Paint, Trophy, Count };
struct HalfWords { ELook What; int Number; const char* Text; };                                 // Number: 1 or 2, 0 is what he had from the start
constexpr int HalfCount = 8, HalfFrom[HalfCount] = {11, 27, 48, 74, 104, 139, 180, 226};
constexpr HalfWords Halves[HalfCount] = {{ELook::Gloves, 1, "Brown driving gloves"}, {ELook::Paint, 1, "Bottle green for the car"}, {ELook::Mask, 1, "A mask of the night ferry"}, {ELook::Trophy, 1, "Moreau's shop bell for the shelf"}, {ELook::Gloves, 2, "Gray evening gloves"}, {ELook::Paint, 2, "Wine red for the car"}, {ELook::Mask, 2, "A mask of the Comet cafe"}, {ELook::Trophy, 2, "The worn-out drill bit, framed"}};
constexpr int HalfOf(int Name) { int H = 0; while (H < HalfCount && Name >= HalfFrom[H]) ++H; return H; } // how many he has

// ---- goals ----
enum class EFeat : uint8_t { NoShot, NobodyHurt, BagsHome, Fast, Waves, NoFall, CrewStands, DrillRuns, Heads, PistolOnly, ShakenOff, Unseen, Count }; // the goals he can choose at the table. EGoal is something else: the sign in a job
struct FeatWords { const char* Text; int Grade[3]; }; // #: the number of the grade. Without numbers the grade is the level: the first on any, the second on normal or hard, the third on hard
constexpr FeatWords GoalTexts[] = {{"Do not fire a shot", {0, 0, 0}}, {"Nobody gets hurt", {0, 0, 0}}, {"Bring # bags home", {5, 7, 8}}, {"Be done in # minutes", {7, 6, 5}}, {"Break # waves", {1, 2, 3}}, {"Never go down", {0, 0, 0}}, {"No partner goes down", {0, 0, 0}}, {"The drill never stands over # seconds", {8, 5, 3}}, {"Hit # heads", {5, 10, 20}}, {"Fire only pistols", {0, 0, 0}}, {"Shake the hunt off in # seconds", {120, 80, 50}}, {"Not seen until the safe is open", {0, 0, 0}}};
static_assert(sizeof(GoalTexts) / sizeof(GoalTexts[0]) == size_t(EFeat::Count));
constexpr int FeatCount = int(EFeat::Count), GoalSlots = 3;
inline std::string GoalSays(int Feat, int Grade) { // Grade 1 to 3: the one he is after
	if (Feat < 0 || Feat >= FeatCount) return {}; Grade = std::clamp(Grade, 1, 3); const FeatWords& W = GoalTexts[Feat]; std::string S = W.Text; const size_t At = S.find('#');
	if (At != std::string::npos) { S.replace(At, 1, std::to_string(W.Grade[Grade - 1])); if (W.Grade[Grade - 1] == 1 && S.size() > 5 && S.back() == 's') S.pop_back(); } else if (Grade > 1) S += Grade == 2 ? ", on normal or hard" : ", on hard"; return S;
}

// ---- the three ----
constexpr int BondFrom[2] = {30, 70}; // from here a partner has his skill, from here it grows
constexpr int BondLeast = -20, BondMost = 100, BondRefuses = -10, BondSteps[] = {10, 30, 50, 70, 100}, BondStepCount = 5;
constexpr const char* BondTexts[3][2] = {{"Dot calls the side of the next wave 4 seconds early", "Dot calls the side of the next wave 6 seconds early"}, {"Sal carries faster and the car comes 8 seconds sooner", "Sal carries much faster and the car comes 14 seconds sooner"}, {"Augie mends the first jam alone", "Augie mends the first two jams alone"}};
constexpr const char* BondLines[3][BondStepCount] = { // what a partner says when the bond reaches a step of BondSteps, as text
	{"You did not run when it got loud. I noticed.", "I will tell you which side they come from. Listen for me.", "I used to work alone. This is better.", "I hear them before they turn the corner now. So will you.", "Put that photograph where I can see it from the switchboard."},
	{"You carry your own bags. I like that in a man.", "Give me the heavy ones. I will have the car there sooner, too.", "My brother asked who you are. I said: family.", "I know every step of that way by now. Watch me run it.", "If anybody asks, I have known you since school."},
	{"The garage has been quiet for years. Not any more.", "That drill talks to me. If it jams, stay where you are.", "My father would have shaken your hand. Then counted his fingers.", "Twice it may jam, and twice you will not notice.", "Bell and Son. I have been thinking about a longer sign."}};
constexpr const char* BondLowSays[3] = {"Dot: We all stood in there. Count again next time.", "Sal: My quarter was thin. I can count, you know.", "Augie: The rent is the same for all of us."};              // below 0
constexpr const char* BondRefusesSays[3] = {"Dot: No. This time it is a quarter for each.", "Sal: I am not carrying your share again.", "Augie: Fair shares, or you drill yourself."}; // below -10: no greedy split with him
constexpr const char* GiftTexts[3] = {"Dot has left something on the shelf for you", "Sal has left something on the shelf for you", "Augie has left something on the shelf for you"};

// What he owns between two jobs: the lines of save version 3 (section 8). Everything that changes it stands below; HOME keeps it in nrg::Profile and writes it, BOTS play careers with it
struct Career {
	int Dirty = StartDirty, Clean = StartClean, Carried = 0, Tin = 0, Risk = 0; // dollars. Tin: what Bell and Son cleans with the next job. Risk: of every hundred, what is left of the risk he took with the jobs before
	int Name = 0, Bond[3] = {}; ESplit Split = ESplit::Fair;       // Bond: Dot, Sal, Augie, -20 to 100
	int Goal[3] = {-1, -1, -1}, Grades[int(EFeat::Count)] = {};    // Goal: EFeat, -1 none. Grades: how many of the three grades are met
	std::vector<int> Guns{0}, Tricks;                             // EGun; number of the bit in ETrick
	std::vector<int> Own; Fit Fits[GunCount]; float Used[GunCount] = {}; // Own: PartCode of every bought part. Used: how often he has worked with a gun
	int Scrap = 0, Gone = -1, Home = 1;                            // Gone: the gun the police have, -1 none. Home: step of the garage, 1 to 5
	uint32_t CarParts = 0, CarOn = 0, DrillParts = 0, DrillOn = 0, Vests = 0; EVest VestOn = EVest::None; bool bBigBag = false; // owned, and what is on. Vests: bits, 1 << EVest
	uint32_t Business = 0, Shops = 0, Tried = 0, Robbed = 0; int RobbedNight = -1; // EBusiness; bits of EStore he has found; EGun he has tried; EScore robbed in that night
	int Wanted = 3, WantedLast = 0, Sold[2][3] = {}, Dry = 0, Bad = 0; // Bad: nights in a row that brought nothing. Wanted: EBag, jewels in the first night. Sold: bags of silver, jewels and furs in the last two jobs, the newest first. Dry: jobs in a row without anything new
	EBribe Bribe = EBribe::None; int Wear[3] = {};                 // Bribe: paid for tonight. Wear: mask, gloves, paint of the car, 0 what he had from the start (ELook)
	int Rank() const { return RankOf(Name); }
	bool OwnsGun(int G) const { return std::find(Guns.begin(), Guns.end(), G) != Guns.end(); } bool OwnsPart(int Code) const { return std::find(Own.begin(), Own.end(), Code) != Own.end(); } bool Learned(int T) const { return std::find(Tricks.begin(), Tricks.end(), T) != Tricks.end(); }
	bool HasGun(int G) const { return G != Gone && OwnsGun(G); }   // his, and not with the police
	uint32_t TrickBits() const { uint32_t B = 0; for (int T : Tricks) B |= 1u << T; return B; }
	int Skill(int Who) const { return Bond[Who] >= BondFrom[1] ? 2 : Bond[Who] >= BondFrom[0] ? 1 : 0; }
	int Safe() const { return Dirty + Clean; }
};
inline int BondStep(int Bond) { int S = 0; while (S < BondStepCount && Bond >= BondSteps[S]) ++S; return S; } // 0 to 5
inline bool LookOpen(const Career& C, ELook What, int Number) { if (Number == 0) return true; for (int H = 0; H < HalfOf(C.Name); ++H) if (Halves[H].What == What && Halves[H].Number == Number) return true; return false; }

// ---- buying ----
enum class ECan : uint8_t { Ready, Yours, TooDear, NeedsRank, NeedsUse, NeedsGun, NotReady, Count };
struct Tag { int Price = 0; bool bClean = false, bBoth = false; int Rank = 1, Use = 0, Scrap = 0, Short = 0; ECan Can = ECan::Ready; }; // bBoth: dirty money first, clean for the rest. Use: how often he must have worked with the gun. Scrap: pieces it needs. Short: dollars that are missing
inline int Funds(const Career& C, ECoin W) { return (W == ECoin::Clean ? 0 : C.Carried + C.Dirty) + (W == ECoin::Dirty ? 0 : C.Clean); }
inline bool Spend(Career& C, int Dollars, ECoin W) { if (Dollars < 0 || Funds(C, W) < Dollars) return false; if (W != ECoin::Clean) for (int* P : {&C.Carried, &C.Dirty}) { const int D = std::min(*P, Dollars); *P -= D; Dollars -= D; } C.Clean -= Dollars; return true; }
inline bool Has(const Career& C, EGoods What, int N) {
	switch (What) {
	case EGoods::Gun: return C.OwnsGun(N);
	case EGoods::Part: return C.OwnsPart(N);
	case EGoods::CarPart: return C.CarParts & uint32_t(N);
	case EGoods::DrillPart: return C.DrillParts & uint32_t(N);
	case EGoods::Vest: return C.Vests >> N & 1u;
	case EGoods::Bag: return C.bBigBag;
	case EGoods::Trick: return C.Learned(N);
	case EGoods::Garage: return C.Home >= N;
	case EGoods::Business: return C.Business & uint32_t(N);
	default: return false; }
}
inline Tag TagOf(const Career& C, EGoods What, int N) {
	Tag T; if (!IsGoods(What, N)) { T.Can = ECan::NotReady; return T; }
	const ECoin W = CoinOf(What, N); T.Price = PriceOf(What, N); T.bClean = W == ECoin::Clean; T.bBoth = W == ECoin::Both; T.Rank = RankFor(What, N); T.Short = std::max(0, T.Price - Funds(C, W)); if (IsHeavy(What, N)) T.Scrap = HeavyScrap;
	if (Has(C, What, N)) { T.Can = ECan::Yours; T.Short = 0; return T; } if (What == EGoods::Part && !(PartReady[PartGun(N)][PartSlot(N)] & PartKind(N))) { T.Can = ECan::NotReady; return T; }
	if (What == EGoods::Part && PartSlot(N) == int(EFitSlot::Action)) T.Use = ActionUse[PartKind(N) - 1];
	if ((What == EGoods::Garage && N != C.Home + 1) || (What == EGoods::GunBack && N != C.Gone)) T.Can = ECan::NotReady; else if (C.Rank() < T.Rank) T.Can = ECan::NeedsRank; else if (What == EGoods::Part && !C.OwnsGun(PartGun(N))) T.Can = ECan::NeedsGun; else if (T.Use > 0 && C.Used[PartGun(N)] + 0.001f < float(T.Use)) T.Can = ECan::NeedsUse; else if (T.Short > 0 || C.Scrap < T.Scrap) T.Can = ECan::TooDear;
	return T;
}
// Takes the money and gives the thing. It lies on the shelf then: nothing is put on here. At: where he stands, any other place than the right one refuses
inline bool Buy(Career& C, EGoods What, int N, ESite At = ESite::Any) {
	const Tag T = TagOf(C, What, N); if (T.Can != ECan::Ready || (At != ESite::Any && At != SiteOf(What, N)) || !Spend(C, T.Price, CoinOf(What, N))) return false; C.Scrap -= T.Scrap; if (What != EGoods::GunBack) C.Dry = 0; // what he only gets back is nothing new
	switch (What) {
	case EGoods::Gun: C.Guns.push_back(N); break;
	case EGoods::Part: C.Own.push_back(N); break;
	case EGoods::CarPart: C.CarParts |= uint32_t(N); break;
	case EGoods::DrillPart: C.DrillParts |= uint32_t(N); break;
	case EGoods::Vest: C.Vests |= 1u << N; break;
	case EGoods::Bag: C.bBigBag = true; break;
	case EGoods::Trick: C.Tricks.push_back(N); break;
	case EGoods::Garage: C.Home = N; break;
	case EGoods::Business: C.Business |= uint32_t(N); break;
	case EGoods::GunBack: C.Gone = -1; break;
	default: break; }
	return true;
}
// A new gun on the lane at home before he pays for it: once each, without parts
inline bool MayTry(const Career& C, int G) { return G > 0 && G < GunCount && !C.OwnsGun(G) && !(C.Tried >> G & 1u) && C.Rank() >= GunRanks[G]; }
inline bool Try(Career& C, int G) { if (!MayTry(C, G)) return false; C.Tried |= 1u << G; return true; }

// ---- putting things on, only at home and each at its place ----
inline bool FitOn(Career& C, int Gun, int Slot, int Kind, ESite At = ESite::Bench) { if (At != ESite::Bench || Gun < 0 || Gun >= GunCount || Slot < 0 || Slot >= FitSlots || Kind < 0 || Kind >= FitKinds || !C.HasGun(Gun) || (Kind > 0 && !C.OwnsPart(PartCode(Gun, Slot, Kind)))) return false; C.Fits[Gun].Kind[Slot] = uint8_t(Kind); return true; } // Kind 0: the old piece again
inline bool CarPut(Career& C, uint32_t Part, bool bOn, ESite At = ESite::Lift) { if (At != ESite::Lift || !(C.CarParts & Part)) return false; C.CarOn = bOn ? C.CarOn | Part : C.CarOn & ~Part; return true; }
inline bool DrillPut(Career& C, uint32_t Part, bool bOn, ESite At = ESite::Bench) { if (At != ESite::Bench || !(C.DrillParts & Part)) return false; C.DrillOn = bOn ? C.DrillOn | Part : C.DrillOn & ~Part; return true; }
inline bool VestPut(Career& C, EVest V, ESite At = ESite::Shelves) { if (At != ESite::Shelves || V >= EVest::Count || (V != EVest::None && !(C.Vests >> int(V) & 1u))) return false; C.VestOn = V; return true; }
// Everything of his that a job must know. Setup is a JobSetup; a gun he has not got becomes the Alderman, a second one that does not fit leaves that hand empty. The pieces of the bigger bag, of the vest and of the drill are those that are on
template <class Setup> void Pack(Setup& S, const Career& C, int Gun, int Second = -1) {
	if (!C.HasGun(Gun)) Gun = 0; if (!C.HasGun(Second) || !FitsSecond(EGun(Second), C.Rank())) Second = Gun;
	S.Gun = EGun(Gun); S.Gun2 = EGun(Second); S.Fits[0] = C.Fits[Gun]; S.Fits[1] = C.Fits[Second]; S.Rank = C.Rank(); S.Vest = C.VestOn; S.DrillParts = C.DrillOn; S.bBigBag = C.bBigBag; S.Tricks = C.TrickBits(); S.Bribe = C.Bribe; for (int K = 0; K < 3; ++K) S.Skill[K] = C.Skill(K);
}

// ---- the tin of Bell and Son ----
inline int TinMost(const Career& C) { int D = TinSteps[std::clamp(C.Home, 1, 5) - 1]; for (int K = 0; K < 2; ++K) if (C.Business >> K & 1u) D += BusinessTin[K]; return D; } // without risk
inline int TinRiskOf(const Career& C, int Dollars) { const int Over = Dollars - TinMost(C); return Over <= 0 ? 0 : std::min(RiskMost, C.Risk + (Over * RiskEach100 + 99) / 100); } // of every hundred, if so much lies in it
inline int TinRisk(const Career& C) { return TinRiskOf(C, C.Tin); }
inline int TinPut(Career& C, int Dollars) { const int D = std::clamp(Dollars, -C.Tin, std::max(0, std::min(C.Dirty, TinMost(C) * TinTimes - C.Tin))); C.Dirty -= D; C.Tin += D; return D; } // below 0: takes it out again. Returns what has moved
inline int Roll100(uint32_t Seed, uint32_t Salt) { uint32_t X = Seed * 2654435761u + Salt * 40503u + 0x9E3779B9u; X ^= X >> 16; X *= 2246822519u; X ^= X >> 13; X *= 3266489917u; X ^= X >> 16; return int(X % 100u); } // the same seed, the same luck: opening the save again changes nothing

// ---- a night in the city ----
inline void NightBegins(Career& C, uint32_t Seed) { // once for every new night: what the buyers want, never the same twice running
	const int Was = std::clamp(C.Wanted, 0, 4); int Next = 2 + Roll100(Seed, 7) % 3; if (Next == Was) Next = 2 + (Next - 2 + 1 + Roll100(Seed, 8) % 2) % 3; C.WantedLast = Was; C.Wanted = Next;
}
inline bool SetBribe(Career& C, EBribe B) { if (B >= EBribe::Count || B == C.Bribe) return B == C.Bribe; if (!RankOpen(EOpen::Bribes, C.Rank()) && B != EBribe::None) return false; const int Back = BribePrices[size_t(C.Bribe)]; if (Funds(C, ECoin::Dirty) + Back < BribePrices[size_t(B)]) return false; C.Dirty += Back; C.Bribe = B; return Spend(C, BribePrices[size_t(B)], ECoin::Dirty); } // one a job; another one or none gives the money for the first back
inline int StreetPay(Career& C, int Dollars, int Score, int Night) { // a small robbery: what goes into the pocket. Each once a night, and the next of the same night brings less
	if (Night != C.RobbedNight) { C.RobbedNight = Night; C.Robbed = 0; } if (Score < 0 || Score > 3 || C.Robbed >> Score & 1u || Dollars <= 0) return 0; int N = 0; for (uint32_t B = C.Robbed; B; B &= B - 1) ++N;
	const int Got = int(std::lround(float(Dollars) * ScoreShare[N])); C.Robbed |= 1u << Score; C.Carried += Got; if (N == 0) ++C.Name; if (Score == 3) ++C.Scrap; return Got;
}
inline bool RobbedTonight(const Career& C, int Score, int Night) { return Night == C.RobbedNight && (C.Robbed >> Score & 1u); }
inline int PocketHome(Career& C) { const int D = C.Carried; C.Dirty += D; C.Carried = 0; return D; }
inline int EmptyPocket(Career& C) { const int D = C.Carried; C.Carried = 0; return D; } // arrested. Returns what is lost
inline void SecretCounts(Career& C) { C.Name += 3; C.Dry = 0; }                              // call it once for each secret he finds

// ---- goals ----
inline bool GoalOpen(const Career& C, int Feat) { if (Feat < 0 || Feat >= FeatCount || C.Grades[Feat] >= 3) return false; for (int G : C.Goal) if (G == Feat) return false; return true; }
inline bool SetGoal(Career& C, int Slot, int Feat) { if (Slot < 0 || Slot >= GoalSlots || !RankOpen(EOpen::Goals, C.Rank()) || !GoalOpen(C, Feat)) return false; C.Goal[Slot] = Feat; return true; }
inline bool InReach(const Career& C, int Feat, int Level) { return GoalTexts[Feat].Grade[0] > 0 || C.Grades[Feat] <= Level; } // the next grade of this goal can be met on this level, 0 to 2
inline void FillGoals(Career& C, int Level = 2) { // an empty place gets a goal that fits every way to play, so that none of the three ever stands for nothing. He changes them as he likes
	if (!RankOpen(EOpen::Goals, C.Rank())) return; constexpr EFeat Order[] = {EFeat::BagsHome, EFeat::NoFall, EFeat::Waves, EFeat::DrillRuns, EFeat::Fast, EFeat::ShakenOff, EFeat::Heads, EFeat::CrewStands, EFeat::NobodyHurt, EFeat::Unseen, EFeat::PistolOnly, EFeat::NoShot};
	for (int& G : C.Goal) if (G < 0 || G >= FeatCount || C.Grades[G] >= 3) { G = -1; for (bool bReach : {true, false}) for (EFeat F : Order) if (G < 0 && GoalOpen(C, int(F)) && (!bReach || InReach(C, int(F), Level))) G = int(F); }
}

// ---- the page after a job ----
struct JobFacts { // everything Settle has to know of it. FactsOf fills it from a JobResult
	uint32_t Seed = 1; int Level = 1; bool bWon = false, bLoud = false; float Seconds = 0.f; // Level 0 to 2
	int Share = 0, Danger = 0, Bags = 0, Sent = 0, Kinds[5] = {}; float Worth[5] = {}; // Share: his quarter as the rules pay it, also when he was caught and his partners brought Sent bags home. Danger: how much of it is danger money, which no buyer asks about. Kinds and Worth: bags home and what they are worth to each other, by EBag
	int CivHurt = 0, CopsDown = 0, Falls = 0, CrewFalls = 0, Shots = 0, LongShots = 0, Heads = 0, Waves = 0, ByGun[GunCount] = {}; // Falls, Shots, Heads, ByGun: his own. LongShots: not from a pistol. Waves: broken ones
	float DrillStood = 0.f, Hunt = -1.f; bool bDrill = true, bUnseen = false; // the longest time the drill stood, if one was set up; seconds until the hunt was shaken off, below 0: there was none, or it was not
	bool bArrested = false, bWrecked = false, bKnown = false;       // he sat in handcuffs at the end; his car is a wreck; they know its plates
	int Helped[3] = {}; bool bThrough[3] = {true, true, true};      // how often he helped up Dot, Sal, Augie; who of them came through
	int Gun = 0, Gun2 = 0;                                          // what he had in his hands
};
// From the result of a job (JobResult) and its set-up. Hunt, bWrecked and, after a hunt, bArrested and bKnown come from the streets: whoever calls this fills them afterwards
template <class Result, class Setup> JobFacts FactsOf(const Result& J, const Setup& S, bool bHome) {
	JobFacts F; using Why = decltype(J.Why); using Seen_ = typename decltype(J.Seen)::value_type; F.Seed = S.Seed; F.Level = int(S.Level); F.bWon = bHome; F.bLoud = J.bLoud; F.Seconds = J.Seconds; F.Share = J.Share; F.Danger = int(std::lround(J.Danger)); F.Bags = J.Bags; F.Sent = J.Sent; for (int K = 0; K < 5; ++K) { F.Kinds[K] = J.Kinds[K]; F.Worth[K] = float(J.KindPay[K]); }
	F.CivHurt = J.CivHurt; F.CopsDown = J.CopsDown; F.Falls = J.Downs; F.CrewFalls = J.MateDowns; F.Shots = J.Shots; F.LongShots = J.LongShots; F.Heads = J.Heads; F.Waves = J.Broken; for (int G = 0; G < GunCount; ++G) F.ByGun[G] = J.ByGun[G]; F.DrillStood = J.DrillStood; F.bDrill = J.bDrill; F.bUnseen = J.bUnseen;
	F.bArrested = !bHome && (J.Why == Why::NoHostage || J.Why == Why::CivilianHurt || J.Why == Why::SecondArrest || J.Why == Why::OnTheWay || J.Why == Why::NoWatchman || J.Why == Why::HeldOut || J.Why == Why::AllTraded || J.Why == Why::Unanswered); F.bKnown = J.Seen.count(Seen_::SawCar) > 0; for (int K = 0; K < 3; ++K) { F.Helped[K] = J.Helped[K]; F.bThrough[K] = J.Through[K]; } F.Gun = int(S.Gun); F.Gun2 = int(S.Gun2); return F;
}
inline int GradeMet(int Feat, const JobFacts& F) { // 0 to 3
	if (Feat < 0 || Feat >= FeatCount) return 0; const int* G = GoalTexts[Feat].Grade; const int Level = std::clamp(F.Level, 0, 2) + 1; const auto Up = [G](float V) { int N = 0; while (N < 3 && V >= float(G[N])) ++N; return N; }; const auto Down = [G](float V) { int N = 0; while (N < 3 && V <= float(G[N])) ++N; return N; };
	if (EFeat(Feat) == EFeat::Waves) return Up(float(F.Waves)); if (EFeat(Feat) == EFeat::Heads) return Up(float(F.Heads)); if (!F.bWon) return 0; // what he has done to the police counts even when the job is lost
	switch (EFeat(Feat)) {
	case EFeat::NoShot: return F.Shots == 0 ? Level : 0;
	case EFeat::NobodyHurt: return F.CivHurt == 0 && F.CopsDown == 0 ? Level : 0;
	case EFeat::BagsHome: return Up(float(F.Bags));
	case EFeat::Fast: return Down(F.Seconds / 60.f);
	case EFeat::NoFall: return F.Falls == 0 ? Level : 0;
	case EFeat::CrewStands: return F.CrewFalls == 0 ? Level : 0;
	case EFeat::DrillRuns: return F.bDrill ? Down(F.DrillStood) : 0;
	case EFeat::PistolOnly: return F.Shots > 0 && F.LongShots == 0 ? Level : 0;
	case EFeat::ShakenOff: return F.Hunt >= 0.f ? Down(F.Hunt) : 0;
	case EFeat::Unseen: return F.bUnseen ? Level : 0;
	default: return 0; }
}
// An arrest, in a job or on the street: the police keep the long gun he had. Returns it, or -1. The pieces on it stay his; before rank 3 Sal hides it in time, and never more than one is gone
inline int TakeGun(Career& C, int Gun, int Second, int Rank = 0) { if ((Rank ? Rank : C.Rank()) < 3 || C.Gone >= 0) return -1; for (int G : {Gun, Second}) if (G > 0 && G < GunCount && !IsPistol(EGun(G)) && C.OwnsGun(G)) return C.Gone = G; return -1; }
struct Bill { // every line of the page after a job. Dirty and clean money: what comes in and goes out below is all that has changed in the safe (Adds)
	int Share = 0, Danger = 0, Buyers = 0, Split = 0; ESplit How = ESplit::Fair; bool bRefused = false; // his quarter; how much of it is danger money; more or less for what the buyers want; more or less by the split. bRefused: he wanted more, and one of them said no
	int Repairs = 0, Business = 0, GoalsPaid = 0;                  // clean
	int Doctor = 0, Car = 0, Plates = 0, CostsDirty = 0, CostsClean = 0; // what the costs are for, and out of which money they went
	int Cleaned = 0, Fee = 0, Taken = 0, RiskWas = 0;              // what lay in the tin and is clean now, before the fee; the fee; what was over the edge and is gone; the risk of it
	int PocketHome = 0, PocketLost = 0;                            // what he had in the pocket, now in the safe or gone
	int DirtyWas = 0, CleanWas = 0, TinWas = 0, CarriedWas = 0;
	int NameWas = 0, Name = 0, RankWas = 1, Rank = 1, HalfWas = 0, Half = 0; // Half: how many of Halves he has
	int GoalFeat[3] = {-1, -1, -1}, GoalMet[3] = {};               // the three goals as he had chosen them; the grade that is met now, 0 not
	int BondWas[3] = {}, Bond[3] = {}; bool bBondStep[3] = {}, bBondLow[3] = {}; // a step of BondSteps is reached; it fell below 0 with this job, and he says so
	float UsedWas = 0.f, Used = 0.f; int UsedGun = 0;              // the gun that was used most
	int GunGone = -1, GiftBy = -1, GiftPart = -1;                  // the gun the police have now; the partner who left something, and its PartCode, -1 for two pieces of scrap
	int Help = 0;                                                  // what his partners gave him after bad nights, dirty
	int ScrapGot = 0; bool bNew = false;                           // bNew: something new opened with this job, the gift counted
	int DirtyIn() const { return Share + Buyers + Split + PocketHome + Help - CostsDirty; } int CleanIn() const { return Repairs + Business + GoalsPaid + Cleaned - Fee - CostsClean; } int Costs() const { return Doctor + Car + Plates; }
};
inline bool RefusesGreedy(const Career& C, int Who) { return C.Bond[Who] < BondRefuses; }
inline bool MaySplit(const Career& C, ESplit S) { if (S == ESplit::Fair) return true; if (S >= ESplit::Count || !RankOpen(EOpen::Split, C.Rank())) return false; return S != ESplit::Greedy || !(RefusesGreedy(C, 0) || RefusesGreedy(C, 1) || RefusesGreedy(C, 2)); }
inline bool TooMuchOf(const Career& C, int Kind) { return Kind >= 2 && Kind <= 4 && C.Sold[0][Kind - 2] + C.Sold[1][Kind - 2] > TooMuch; }
inline float BuyerShare(const Career& C, int Kind) { return Kind < 2 || Kind > 4 ? 1.f : (Kind == C.Wanted ? WantedShare : OtherShare) * (TooMuchOf(C, Kind) ? TooMuchShare : 1.f); } // Kind: EBag, cash as ever. Known before the job, the table shows it
// The cheapest piece he lacks for this gun and could buy by his rank; the action has to be earned. -1: none
inline int CheapestPart(const Career& C, int Gun) { int Best = -1; for (int S = 0; S < int(EFitSlot::Action); ++S) for (int K = 1; K < FitKinds; ++K) { const int P = PartCode(Gun, S, K); if (!C.OwnsPart(P) && C.Rank() >= RankFor(EGoods::Part, P) && (Best < 0 || PriceOf(EGoods::Part, P) < PriceOf(EGoods::Part, Best))) Best = P; } return Best; }

inline Bill Settle(Career& C, const JobFacts& F) {
	Bill B; B.DirtyWas = C.Dirty; B.CleanWas = C.Clean; B.TinWas = C.Tin; B.CarriedWas = C.Carried; B.NameWas = C.Name; B.RankWas = C.Rank(); B.HalfWas = HalfOf(C.Name); for (int K = 0; K < 3; ++K) { B.BondWas[K] = C.Bond[K]; B.GoalFeat[K] = C.Goal[K]; }
	const float Played = F.bWon || C.Name == 0 ? 1.f : std::clamp(F.Seconds / PlayedLong, 0.f, 1.f); const auto Part = [Played](int D) { return int(std::lround(float(D) * Played)); };
	if (F.bArrested) B.PocketLost = EmptyPocket(C); else B.PocketHome = PocketHome(C);
	int Left = C.Safe() / CostsPart; const auto Cost = [&Left](int D) { D = std::clamp(D, 0, Left); Left -= D; return D; }; // a fifth of what lay in the safe before this job pays
	B.Doctor = Cost(std::min(DoctorMost, DoctorEach * F.Falls)); B.Car = Cost(F.bWrecked ? WreckCost : 0); B.Plates = Cost(F.bKnown && !F.bWrecked ? PlatesCost : 0); B.CostsDirty = std::min(C.Dirty, B.Costs()); B.CostsClean = B.Costs() - B.CostsDirty; C.Dirty -= B.CostsDirty; C.Clean -= B.CostsClean;
	// what the job pays: the quarter, the buyers, the split
	B.How = C.Split; if (!MaySplit(C, C.Split)) { B.bRefused = RankOpen(EOpen::Split, C.Rank()); B.How = C.Split = ESplit::Fair; }
	const bool bPaid = F.bWon || F.Share > 0; // caught on the way, but his partners brought their bags home
	if (bPaid) {
		B.Share = std::max(0, F.Share); B.Danger = std::clamp(F.Danger, 0, B.Share); float All = 0.f, Now = 0.f; for (int K = 1; K < 5; ++K) { const float W = std::max(0.f, F.Worth[K]); All += W; Now += W * BuyerShare(C, K); } if (All > 0.f) B.Buyers = int(std::lround(float(B.Share - B.Danger) * (Now / All - 1.f)));
		B.Split = int(std::lround(float(B.Share + B.Buyers) * (SplitShare[size_t(B.How)] - 1.f))); C.Dirty += B.Share + B.Buyers + B.Split; if (F.bWon) { ++C.Scrap; B.ScrapGot = 1; }
	}
	C.Bad = bPaid ? 0 : C.Bad + int(Played >= 0.5f); if (!bPaid && C.Bad >= 2 && Played >= 0.5f && C.Dirty < HelpUnder) { B.Help = HelpBase + HelpEach * std::min(B.RankWas, HelpRank); C.Dirty += B.Help; C.Bad = 0; }
	for (int K = 0; K < 3; ++K) { C.Sold[1][K] = C.Sold[0][K]; C.Sold[0][K] = bPaid ? std::max(0, F.Kinds[K + 2]) : 0; }
	// honest money, and the tin
	B.Repairs = Part(RepairPay); for (int K = 0; K < 2; ++K) if (C.Business >> K & 1u) B.Business += Part(BusinessPay[K]);
	const int Over = std::max(0, C.Tin - TinMost(C)); B.RiskWas = TinRisk(C); if (Over > 0 && Roll100(F.Seed, 31) < B.RiskWas) B.Taken = Over; B.Cleaned = C.Tin - B.Taken; B.Fee = (B.Cleaned * FeeOf100 + 99) / 100; C.Risk = Over > 0 ? B.RiskWas : C.Risk * 3 / 4; C.Tin = 0;
	// name, goals, bond
	int Name = F.bWon ? 10 + 3 * std::clamp(F.Level, 0, 2) + (F.bLoud ? 0 : 3) + (F.CivHurt == 0 ? 2 : 0) : std::max(1, Part(4)), Met = 0;
	for (int K = 0; K < GoalSlots; ++K) { const int G = C.Goal[K]; if (G < 0 || G >= FeatCount || C.Grades[G] >= 3 || GradeMet(G, F) <= C.Grades[G]) continue; bool bTwice = false; for (int L = 0; L < K; ++L) bTwice |= B.GoalFeat[L] == G; if (bTwice) continue; B.GoalMet[K] = ++C.Grades[G]; ++Met; if (!InReach(C, G, std::clamp(F.Level, 0, 2))) C.Goal[K] = -1; } // one grade with one job
	Name += 3 * Met; B.GoalsPaid = GoalPay * Met; C.Name += Name; C.Clean += B.Repairs + B.Business + B.GoalsPaid + B.Cleaned - B.Fee;
	for (int K = 0; K < 3; ++K) { const int Was = C.Bond[K]; C.Bond[K] = std::clamp(Was + Met + 2 * std::max(0, F.Helped[K]) + (bPaid ? SplitBond[size_t(B.How)] : !F.bArrested && F.bThrough[K] ? 1 : 0), BondLeast, BondMost); B.Bond[K] = C.Bond[K]; B.bBondStep[K] = BondStep(C.Bond[K]) > BondStep(Was); B.bBondLow[K] = Was >= 0 && C.Bond[K] < 0; }
	// the guns
	int Most = GunFrom(F.Gun) == EGun(F.Gun) ? F.Gun : 0; for (int G = 0; G < GunCount; ++G) if (F.ByGun[G] > F.ByGun[Most]) Most = G; B.UsedGun = Most; B.UsedWas = C.Used[Most];
	for (int G = 0; G < GunCount; ++G) C.Used[G] = std::min(99.f, C.Used[G] + (F.bWon && !F.bLoud && G == F.Gun ? 1.f : std::clamp(float(F.ByGun[G]) / 25.f, 0.f, 1.f))); B.Used = C.Used[Most];
	if (F.bArrested) B.GunGone = TakeGun(C, F.Gun, F.Gun2, B.RankWas);
	// what is new
	B.Name = C.Name; B.Rank = C.Rank(); B.Half = HalfOf(C.Name); B.bNew = B.Rank > B.RankWas || B.Half > B.HalfWas || Met > 0 || B.bBondStep[0] || B.bBondStep[1] || B.bBondStep[2]; C.Dry = B.bNew ? 0 : C.Dry + 1;
	if (C.Dry >= 2) { const int G = C.HasGun(F.Gun) ? F.Gun : 0; B.GiftBy = Roll100(F.Seed, 53) % 3; B.GiftPart = CheapestPart(C, G); if (B.GiftPart < 0) B.GiftPart = CheapestPart(C, 0); if (B.GiftPart >= 0) C.Own.push_back(B.GiftPart); else { C.Scrap += 2; B.ScrapGot += 2; } B.bNew = true; C.Dry = 0; }
	C.Bribe = EBribe::None; FillGoals(C, std::clamp(F.Level, 0, 2)); return B;
}

// ---- old and damaged saves ----
inline void Tidy(Career& C) { // after reading a file: numbers that cannot be are brought back to those that can, a piece without its part comes off, a part twice counts once
	for (int* P : {&C.Dirty, &C.Clean, &C.Carried, &C.Tin, &C.Name, &C.Scrap, &C.Dry, &C.Bad}) *P = std::clamp(*P, 0, 99999999); C.Risk = std::clamp(C.Risk, 0, RiskMost); C.Home = std::clamp(C.Home, 1, 5); for (int& B : C.Bond) B = std::clamp(B, BondLeast, BondMost); if (C.Split >= ESplit::Count) C.Split = ESplit::Fair; if (C.Bribe >= EBribe::Count) C.Bribe = EBribe::None;
	const auto Once = [](std::vector<int>& L, auto Good) { std::vector<int> N; for (int V : L) if (Good(V) && std::find(N.begin(), N.end(), V) == N.end()) N.push_back(V); L = N; }; Once(C.Guns, [](int G) { return G >= 0 && G < GunCount; }); if (!C.OwnsGun(0)) C.Guns.insert(C.Guns.begin(), 0); Once(C.Tricks, [](int T) { return T >= 0 && T < int(std::size(TrickPrices)); }); Once(C.Own, [](int P) { return IsPart(P); });
	for (int G = 0; G < GunCount; ++G) { if (!(C.Used[G] >= 0.f)) C.Used[G] = 0.f; C.Used[G] = std::min(C.Used[G], 99.f); for (int S = 0; S < FitSlots; ++S) if (const int K = C.Fits[G].Kind[S]; K > 0 && (K >= FitKinds || !C.OwnsGun(G) || !C.OwnsPart(PartCode(G, S, K)))) C.Fits[G].Kind[S] = 0; }
	if (C.Gone <= 0 || C.Gone >= GunCount || !C.OwnsGun(C.Gone)) C.Gone = -1; C.CarParts &= 15u; C.CarOn &= C.CarParts; C.DrillParts &= 7u; C.DrillOn &= C.DrillParts; C.Vests &= 14u; if (C.VestOn >= EVest::Count || !(C.Vests >> int(C.VestOn) & 1u)) C.VestOn = EVest::None; C.Business &= 3u; C.Tried &= (1u << GunCount) - 1u; C.Robbed &= 15u;
	if (C.Wanted < 2 || C.Wanted > 4) C.Wanted = 3; if (C.WantedLast < 2 || C.WantedLast > 4) C.WantedLast = 0; for (auto& J : C.Sold) for (int& N : J) N = std::clamp(N, 0, 8); for (int& N : C.Grades) N = std::clamp(N, 0, 3); for (int K = 0; K < GoalSlots; ++K) { if (C.Goal[K] < 0 || C.Goal[K] >= FeatCount) C.Goal[K] = -1; for (int L = 0; L < K; ++L) if (C.Goal[L] == C.Goal[K]) C.Goal[K] = -1; } FillGoals(C);
	for (int K = 0; K < 3; ++K) if (C.Wear[K] < 0 || C.Wear[K] > 2 || !LookOpen(C, ELook(K), C.Wear[K])) C.Wear[K] = 0; C.Tin = std::min(C.Tin, TinMost(C) * TinTimes);
}
inline Career FromVersion2(int Cash, int Jobs, const std::vector<int>& OldGuns, const std::vector<int>& OldTricks) { Career C; if (Jobs > 0 || Cash > 0) { C.Dirty = 0; C.Clean = std::max(0, Cash); } C.Name = std::min(158, 12 * std::max(0, std::min(Jobs, 1000))); C.Guns = OldGuns; C.Tricks = OldTricks; Tidy(C); return C; } // the one currency of old becomes clean money, and everything he had stays his

// ---- what a card shows ----
struct CardPair { const char* Word = ""; float Old = 0.f, New = 0.f; bool bLess = false; int Digits = 0; }; // bLess: a smaller number is the better one
struct Card { const char* Name = ""; const char* Plus = ""; const char* Minus = ""; Tag Cost; ESite Site = ESite::Any; int Gun = -1; CardPair Pairs[6]; int N = 0; void Add(const CardPair& P) { if (N < 6 && std::fabs(P.Old - P.New) > 0.0005f) Pairs[N++] = P; } }; // Gun: for its picture, -1 none
inline void ShowGun(Card& K, const GunDef& A, const GunDef& B) { // the numbers that differ, the weightiest first
	constexpr float Deg = 57.29578f; K.Add({"Damage", A.Body * float(A.Pellets), B.Body * float(B.Pellets), false, 0}); K.Add({"To the head", A.Head * float(A.Pellets), B.Head * float(B.Pellets), false, 0}); K.Add({"Full force up to, m", A.Near, B.Near, false, 0}); K.Add({"Rounds", float(A.Magazine), float(B.Magazine), false, 0}); K.Add({"Spare rounds", float(A.Reserve), float(B.Reserve), false, 0});
	K.Add({"Shots a second", A.Rate, B.Rate, false, 1}); K.Add({"Loading, s", A.Reload * (A.bShells ? float(A.Magazine) : 1.f), B.Reload * (B.bShells ? float(B.Magazine) : 1.f), true, 2}); K.Add({"To the eye, s", A.AimIn, B.AimIn, true, 2}); K.Add({"In the hand, s", A.Ready, B.Ready, true, 2}); K.Add({"Kick, degrees", A.KickPitch * Deg, B.KickPitch * Deg, true, 1}); K.Add({"Spread aimed, degrees", A.SpreadAim * Deg, B.SpreadAim * Deg, true, 2}); K.Add({"Spread from the hip", A.Spread * Deg, B.Spread * Deg, true, 2}); K.Add({"Spread on the run", A.SpreadMove * Deg, B.SpreadMove * Deg, true, 2}); K.Add({"Heard up to, m", A.Loud, B.Loud, true, 0}); K.Add({"Spread after a shot", A.SpreadShot * Deg, B.SpreadShot * Deg, true, 2});
}
// Against: the gun he compares a new one with. Bridge from here to the page: name, plus, minus, price, what is missing, six pairs of old and new
inline Card CardOf(const Career& C, EGoods What, int N, int Against = 0) {
	Card K; K.Cost = TagOf(C, What, N); K.Site = SiteOf(What, N); const PartWords& W = WordsOf(What, N); K.Name = W.Name; K.Plus = W.Plus; K.Minus = W.Minus; if (!IsGoods(What, N)) return K;
	if (What == EGoods::Gun || What == EGoods::GunBack) { K.Gun = N; const EGun A = GunFrom(Against); ShowGun(K, Fitted(A, C.Fits[int(A)]), Fitted(EGun(N), C.Fits[N])); }
	if (What == EGoods::Part) { const int G = PartGun(N), S = PartSlot(N); K.Gun = G; Fit F = C.Fits[G]; const bool bOn = F.Kind[S] == PartKind(N); if (bOn) F.Kind[S] = 0; const GunDef A = Fitted(EGun(G), F); F.Kind[S] = uint8_t(PartKind(N)); ShowGun(K, A, Fitted(EGun(G), F)); } // what is on already is shown against the old piece
	if (What == EGoods::CarPart) { const uint32_t P = uint32_t(N); const CarGear A = CarWith(C.CarOn & ~P), B = CarWith(C.CarOn | P); K.Add({"Grip, %", A.Grip * 100.f, B.Grip * 100.f, false, 0}); K.Add({"Brakes, %", A.Brake * 100.f, B.Brake * 100.f, false, 0}); K.Add({"Pull, %", A.Pull * 100.f, B.Pull * 100.f, false, 0}); K.Add({"Top speed, km/h", (30.f + A.Top) * 3.6f, (30.f + B.Top) * 3.6f, false, 0}); K.Add({"Takes, %", A.Tough * 100.f, B.Tough * 100.f, false, 0}); K.Add({"Weight, kg", 1760.f + A.Mass, 1760.f + B.Mass, true, 0}); K.Add({"Lost for each bag, %", A.Bag * 100.f, B.Bag * 100.f, true, 1}); }
	if (What == EGoods::DrillPart) { const uint32_t P = uint32_t(N); const bool bOil = C.Learned(4); const DrillGear A = DrillWith(C.DrillOn & ~P, bOil), B = DrillWith(C.DrillOn | P, bOil); K.Add({"Time for the safe, %", A.Time * 100.f, B.Time * 100.f, true, 0}); K.Add({"Jams, on normal", float(DrillJams(2, A)), float(DrillJams(2, B)), true, 0}); K.Add({"Longer to mend, s", A.Mend, B.Mend, true, 0}); }
	if (What == EGoods::Vest) { const bool bLine = C.Learned(1); const EVest On = C.VestOn == EVest(N) ? EVest::None : C.VestOn; const VestGear A = VestWith(On, bLine), B = VestWith(EVest(N), bLine); K.Add({"Armour", 60.f + A.Armour, 60.f + B.Armour, false, 0}); K.Add({"Back after, s", A.Wait > 0.f ? A.Wait : 3.f, B.Wait > 0.f ? B.Wait : 3.f, true, 1}); K.Add({"Spare rounds, %", A.Spare * 100.f, B.Spare * 100.f, false, 0}); K.Add({"Walking, %", A.Walk * 100.f, B.Walk * 100.f, false, 0}); K.Add({"Running, %", A.Run * 100.f, B.Run * 100.f, false, 0}); }
	if (What == EGoods::Bag) { K.Add({"Helps, times", float(BagUses[0]), float(BagUses[1]), false, 0}); K.Add({"Longer to put down, s", 0.f, BagSlower, true, 0}); }
	if (What == EGoods::Garage || What == EGoods::Business) { Career D = C; if (What == EGoods::Garage) D.Home = N; else D.Business |= uint32_t(N); K.Add({"The tin holds, $", float(TinMost(C)), float(TinMost(D)), false, 0}); if (What == EGoods::Business) K.Add({"Clean with each job, $", 0.f, float(BusinessPay[BitOf(uint32_t(N))]), false, 0}); }
	return K;
}

} // namespace nr
