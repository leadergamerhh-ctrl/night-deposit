// Night Deposit core: what he finds out between two jobs, and what each fact changes in the next one (Docs/PHASE4_STEP3.md, section 7).
//   Spy S;  at seven every morning and after loading: S.Dawn(SpyNight(Days, Hour), Seed of the coming night);  each step of free walking: S.See, then S.Step(In), then read and clear S.Cues
//   a job begins: Setup.Known = S.Book.ForJob(Night), the job reads SpyHelp::From(Setup.Known);  it has ended: S.JobDone(Setup.Known, the back door was opened with his key)
// Nothing in here knows the world: the caller says who stands where and what is in plain sight. Known 0 changes nothing at all.
#pragma once
#include "NRDay.h"
#include "NRHeist.h"
#include "NRJobPlan.h"
#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace nr {

enum class ESpied : uint8_t { Round, Furs, Lever, Way, Number, Cash, Line, Beat, Side, Blocks, Key, Clock, Count }; // bits of JobSetup::Known. 12 to 15 are free, 16 to 27 are kept for the bank of step 5
enum class EHow : uint8_t { Watch, Camera, Tap, Print };
enum class EString : uint8_t { Inside, QuietCar, CalmFloor, Count }; // two facts that belong together
constexpr int FactCount = int(ESpied::Count), StringCount = int(EString::Count), MostPins = 5, FirstBankBit = 16;
constexpr uint32_t FactBit(ESpied F) { return 1u << int(F); }

struct FactDef { const char* Name; EHow How; int Nights; float Far, From, To; const char* Where; const char* With; }; // Nights: so many it holds, tonight is 1. Far: metres. From, To: hours in which it can be had. Where: how he gets it. With: what it changes
constexpr FactDef Facts[] = {
	{"The watchman's round", EHow::Watch, 3, 30.f, 20.f, 5.f, "Watch him through the front window for one round, at night.", "He is on your map for two minutes, and after each clock. Dot tells you when he turns his back."},
	{"Where the furs hang", EHow::Camera, 1, 6.f, 0.f, 24.f, "Photograph them through the window or from inside.", "Both places are marked from the start."},
	{"The fuse lever", EHow::Camera, 1, 5.f, 8.f, 20.f, "Photograph it inside, by day.", "It is marked, and Sal goes to it by himself."},
	{"What stands in the way", EHow::Watch, 1, 20.f, 18.f, 5.f, "Look into the alley or at the street before the shop, after six.", "It is gone when the job begins."},
	{"The first number", EHow::Camera, 1, 4.f, 19.f, 20.f, "Photograph Moreau at his safe, between seven and eight.", "The dial begins with one number done."},
	{"The cash comes", EHow::Tap, 4, 0.f, 0.f, 24.f, "Listen to his telephone, or ask the hotel clerk.", "One more bag of cash stands beside the safe."},
	{"The line is ours", EHow::Tap, 4, 0.f, 0.f, 24.f, "Put a tap on the wall behind Moreau's and listen.", "Their first call reaches Dot. The police start ten seconds later."},
	{"The beat before the shop", EHow::Watch, 3, 24.f, 20.f, 5.f, "Watch the officer pass the shop twice, at night.", "You begin when he is far away. Nobody passes for a minute."},
	{"The side they come from", EHow::Camera, 1, 6.f, 0.f, 24.f, "Photograph the list in the east call box while it is open, at seven or eleven.", "The side of the first attack is marked, and crates stand there."},
	{"The road blocks", EHow::Camera, 3, 6.f, 0.f, 24.f, "Take a second picture of the list in the call box.", "All road blocks are on the map, and the car starts on the open side."},
	{"His key", EHow::Print, 4, 1.3f, 18.5f, 19.5f, "Press his key in wax in the Comet, at seven, when the waitress looks away.", "The back door opens in a second, without a sound."},
	{"What he says at the clock", EHow::Tap, 3, 0.f, 0.f, 24.f, "Listen to the tap once more.", "Dot answers two missed clocks for him."}};
struct StringDef { ESpied A, B; const char* Name; const char* With; };
constexpr StringDef Strings[] = {{ESpied::Round, ESpied::Key, "In by the back", "You may begin inside the back door, with the watchman at the front."}, {ESpied::Cash, ESpied::Side, "The quiet side", "The car stands on the quiet side and comes ten seconds sooner."}, {ESpied::Line, ESpied::Clock, "All is well", "One watchman on the floor raises no alarm for a minute."}};
static_assert(sizeof(Facts) / sizeof(Facts[0]) == size_t(FactCount) && sizeof(Strings) / sizeof(Strings[0]) == size_t(StringCount));
constexpr const char* EmptyBoard = "Tonight as always";
constexpr bool Tied(uint32_t Known, EString S) { const uint32_t Both = FactBit(Strings[int(S)].A) | FactBit(Strings[int(S)].B); return (Known & Both) == Both; }

// ---- the night that comes ----
constexpr int SpyNight(int Days, float Hour) { const int N = Hour < CityClock::Morning ? Days - 1 : Days; return N < 1 ? 1 : N; } // the number of a night is the day on which it began, and here it ends at seven, when the next seed is drawn. NightOf in NRStreets.h gives the same number
inline uint32_t NightSeed(uint32_t City, int Night) { uint32_t K = City * 2654435761u + uint32_t(Night) * 0x9E3779B1u; K ^= K >> 16; K *= 0x7feb352du; K ^= K >> 15; K *= 0x846ca68bu; K ^= K >> 16; return K ? K : 1u; } // drawn at seven in the morning, and saved

struct Tonight { // what the seed decides at Moreau's. JobPlan::Begin and Heist choose by the same sums: whoever changes them there changes them here, spy_tests compares both
	uint32_t Seed = 1; int Furs = 0, Lever = 0, First = 0; EBar Bar = EBar::None; bool bAlley = true, bFromStreet = true; // First: the first number of the dial. bAlley: the car stops in the alley. bFromStreet: the side of the first attack
	static Tonight Of(uint32_t Seed) {
		Tonight T; T.Seed = Seed; uint32_t K = Seed * 2654435761u; K ^= K >> 15; K *= 0x85ebca6bu; K ^= K >> 13; T.Furs = int(K & 3u); T.Lever = int(K >> 8 & 1u); T.bAlley = Seed % 3 != 0; T.bFromStreet = Seed / 3 % 2 != 0;
		T.Bar = (K >> 16) % 3 == 0 ? EBar::None : T.bAlley ? EBar::Gate : EBar::Van; Dice D(Seed); T.First = D.Below(SafeLock::Numbers); return T; }
};

struct RoundPic { Pt At, Face; bool bStands = false, bBackTurned = false; }; // bBackTurned: he is in the back rooms or walks away from the front door: Dot says "Now"
inline float RoundTime(float Pace = 1.3f) { float S = 0.f; const int N = int(std::size(pawnshop::Patrol)); for (int K = 0; K < N; ++K) S += pawnshop::Patrol[K].Wait + ToPt(pawnshop::Patrol[K].At).Dist(ToPt(pawnshop::Patrol[(K + 1) % N].At)) / Pace; return S; }
inline RoundPic RoundAt(float T, float Pace = 1.3f) { // the watchman on a night without a job, T seconds after any moment: the same round as in the job. It costs nothing while nobody looks
	static const float Whole = RoundTime(); const int N = int(std::size(pawnshop::Patrol)); T = std::fmod(std::max(0.f, T), Pace == 1.3f ? Whole : RoundTime(Pace)); RoundPic R;
	for (int K = 0; K < N; ++K) { const auto& S = pawnshop::Patrol[K]; const Pt A = ToPt(S.At), B = ToPt(pawnshop::Patrol[(K + 1) % N].At); R.At = A; R.Face = Norm(B - A);
		if (T < S.Wait) { R.bStands = true; if (S.LookYaw >= 0.f) { const float Y = S.LookYaw / 57.2958f; R.Face = Pt{std::sin(Y), -std::cos(Y)}; } break; } T -= S.Wait; const float L = A.Dist(B) / Pace; if (T < L) { R.At = A + (B - A) * (T / L); break; } T -= L; }
	R.bBackTurned = R.At.Y > 6.7f || (R.At.Y > 2.5f && R.Face.Y > 0.5f); return R;
}
inline bool BoxOpen(float Hour) { return CityClock::Within(Hour, 19.f, 20.5f) || CityClock::Within(Hour, 23.f, 0.5f); }      // call box 2: the sergeant telephones twice, two minutes of play each
inline bool AtHisSafe(float Hour) { return CityClock::Within(Hour, 19.1f, 19.35f) || CityClock::Within(Hour, 19.55f, 19.8f); } // Moreau counts twice before he shuts, 20 seconds each: the door of the office stands open

// ---- what the facts change in a job ----
struct SpyHelp { // all numbers of section 7. With Known 0 all of it is nothing
	float RoundFor = 0.f, PolicePlus = 0.f, BeatFree = 0.f, SideWarn = 0.f, KeyTime = -1.f, CarSooner = 0.f, FloorCalm = 0.f; // seconds. RoundFor: he is on the map at first and after each clock. KeyTime: below 0 he has to pry
	int DialDone = 0, CashBags = 0, ClockAnswers = 0; bool bNow = false, bFurs = false, bLever = false, bWay = false, bBlocks = false, bInside = false, bQuietSide = false;
	static constexpr SpyHelp From(uint32_t Known) {
		SpyHelp H; const auto Has = [Known](ESpied F) { return (Known & FactBit(F)) != 0; };
		if (Has(ESpied::Round)) { H.RoundFor = 120.f; H.bNow = true; } H.bFurs = Has(ESpied::Furs); H.bLever = Has(ESpied::Lever); H.bWay = Has(ESpied::Way); H.DialDone = Has(ESpied::Number); H.CashBags = Has(ESpied::Cash); if (Has(ESpied::Line)) H.PolicePlus = 10.f;
		if (Has(ESpied::Beat)) H.BeatFree = 60.f; if (Has(ESpied::Side)) H.SideWarn = 8.f; H.bBlocks = Has(ESpied::Blocks); if (Has(ESpied::Key)) H.KeyTime = 1.f; if (Has(ESpied::Clock)) H.ClockAnswers = 2;
		H.bInside = Tied(Known, EString::Inside); if (Tied(Known, EString::QuietCar)) { H.bQuietSide = true; H.CarSooner = 10.f; } if (Tied(Known, EString::CalmFloor)) H.FloorCalm = 60.f; return H; }
	constexpr float Later(float LineCut, float Sergeant) const { return std::max({PolicePlus, LineCut, Sergeant}); } // three ways to make them late: only the longest counts
};

// ---- what he knows, and what hangs on the board ----
struct FactNews { bool bNew = false; int Name = 0; EString String = EString::Count; }; // Name: 1 when his name grows. String: this fact has just tied it
class Notebook {
public:
	std::array<int, size_t(FactCount)> Last{}, Age{}; // Last: the last night in which it is true, 0: he does not know it. Age: the larger, the newer
	uint32_t Hung = 0; bool bChosen = false;          // the pins on the board. bChosen: he has moved one himself, so they stay as they are until the morning or the end of a job
	int CashNight = 0, Named = 0, NamedOn = 0;        // CashNight: the last night that was named, also when it is over

	bool Has(ESpied F, int Night) const { return Last[size_t(F)] > 0 && Last[size_t(F)] >= Night; }
	bool Counts(ESpied F, int Night) const { return Has(F, Night) && (F != ESpied::Cash || CashNight == Night); } // the cash comes in one night only
	int Left(ESpied F, int Night) const { return Has(F, Night) ? Last[size_t(F)] - Night + 1 : 0; }               // nights, with tonight
	uint32_t Bits(int Night) const { uint32_t B = 0; for (int K = 0; K < FactCount; ++K) if (Has(ESpied(K), Night)) B |= 1u << K; return B; }
	uint32_t ForJob(int Night) const { uint32_t B = 0; int N = 0; for (int K = 0; K < FactCount && N < MostPins; ++K) if ((Hung >> K & 1u) && Counts(ESpied(K), Night)) { B |= 1u << K; ++N; } return B; }
	int Pins() const { int N = 0; for (uint32_t B = Hung; B; B &= B - 1) ++N; return N; }
	FactNews Learn(ESpied F, int Night, int Until = 0) { // Until: another last night than the table says: a word on the telephone holds tonight only
		FactNews W; if (F >= ESpied::Count) return W; const int To = Until > 0 ? Until : Night + Facts[int(F)].Nights - 1; const bool bHad = Has(F, Night); if (bHad && Last[size_t(F)] >= To) return W;
		Last[size_t(F)] = To; if (bHad) return W; W.bNew = true; Age[size_t(F)] = ++Clock_; if (NamedOn != Night) { NamedOn = Night; Named = 0; } if (Named < 2) { ++Named; W.Name = 1; }
		if (!bChosen) Hang(Night); else if (Pins() < MostPins && Counts(F, Night)) Hung |= FactBit(F);
		for (int S = 0; S < StringCount; ++S) if ((Strings[S].A == F || Strings[S].B == F) && Tied(Bits(Night), EString(S))) W.String = EString(S); return W;
	}
	int DrawCash(uint32_t Seed, int Night) const { int May[3], N = 0; for (int K = 1; K <= 3; ++K) if (CashNight <= 0 || Night + K >= CashNight + 4) May[N++] = Night + K; return N ? May[(Seed >> 5) % uint32_t(N)] : 0; } // which night it will be, 0: they do not talk about it now
	FactNews LearnCash(uint32_t Seed, int Night) { if (Has(ESpied::Cash, Night)) return {}; const int To = DrawCash(Seed, Night); if (To <= 0) return {}; CashNight = To; return Learn(ESpied::Cash, Night, To); } // from the tap, or from the hotel clerk for $25
	bool Pin(ESpied F, int Night) { const uint32_t B = FactBit(F); if (Hung & B) { Hung &= ~B; bChosen = true; return true; } if (!Counts(F, Night) || Pins() >= MostPins) return false; Hung |= B; bChosen = true; return true; } // hangs it or takes it down. false: five hang already, or it is of no use tonight
	void Hang(int Night) { bChosen = false; Hung = 0; for (int N = 0; N < MostPins; ++N) { int Best = -1; for (int K = 0; K < FactCount; ++K) if (!(Hung >> K & 1u) && Counts(ESpied(K), Night) && (Best < 0 || Age[size_t(K)] > Age[size_t(Best)])) Best = K; if (Best < 0) return; Hung |= 1u << Best; } } // by themselves: the five newest
	uint32_t Dawn(int Night) { uint32_t Gone = 0; for (int K = 0; K < FactCount; ++K) if (Last[size_t(K)] > 0 && Last[size_t(K)] < Night) { Last[size_t(K)] = 0; Gone |= 1u << K; } Hang(Night); return Gone; }
	uint32_t Used(uint32_t Known, bool bKeyUsed, int Night) { uint32_t Gone = 0; for (int K = 0; K < FactCount; ++K) if ((Known >> K & 1u) && Last[size_t(K)] > 0 && (ESpied(K) != ESpied::Key || bKeyUsed)) { Last[size_t(K)] = 0; Gone |= 1u << K; } Hang(Night); return Gone; } // won or lost. A key that never turned stays
	void Forget(ESpied F) { Last[size_t(F)] = 0; Hung &= ~FactBit(F); }
	ESpied Lacks(uint32_t Roll, int Night, const Tonight& T) const { static constexpr ESpied Words[] = {ESpied::Furs, ESpied::Lever, ESpied::Way, ESpied::Beat, ESpied::Side}; for (uint32_t K = 0; K < 5; ++K) { const ESpied F = Words[(Roll + K) % 5]; if (!Has(F, Night) && (F != ESpied::Way || T.Bar != EBar::None)) return F; } return ESpied::Count; } // what a stranger on the telephone can tell him: Learn(it, Night, Night)
	// For the save, line "holds": 12 numbers, nights left + 10 times their order. "known" is Hung, with bit 31 for bChosen. "cash" is CashNight
	void Pack(int Night, int (&Out)[FactCount]) const { for (int K = 0; K < FactCount; ++K) { int Older = 0; for (int J = 0; J < FactCount; ++J) Older += Has(ESpied(J), Night) && Age[size_t(J)] < Age[size_t(K)]; Out[K] = Has(ESpied(K), Night) ? Left(ESpied(K), Night) + 10 * Older : 0; } }
	void Unpack(int Night, const int (&In)[FactCount], uint32_t Known, int Cash) {
		*this = Notebook{}; for (int K = 0; K < FactCount; ++K) { const int V = std::clamp(In[K], 0, 10 * FactCount); if (V % 10 == 0) continue; Last[size_t(K)] = Night + std::min(V % 10, Facts[K].Nights) - 1; Age[size_t(K)] = V / 10 + 1; } Clock_ = FactCount + 1; CashNight = std::clamp(Cash, 0, Night + 3);
		if (Last[size_t(ESpied::Cash)]) Last[size_t(ESpied::Cash)] = CashNight >= Night ? CashNight : 0; Hang(Night); if (Known >> 31) { bChosen = true; Hung = 0; for (int K = 0; K < FactCount; ++K) if ((Known >> K & 1u) && Counts(ESpied(K), Night) && Pins() < MostPins) Hung |= 1u << K; } }
private:
	int Clock_ = 0;
};

// ---- the three ways ----
struct SpyView { ESpied What; Pt At; float Z = 1.4f; bool bPlain = false; int Which = 0; }; // what stands where now. bPlain: World::Sees from his eye. Which, for Way: 0 the street before the shop, 1 the alley. What he can photograph twice, the list in the call box, is Side
enum class EPhoto : uint8_t { Good, Nothing, Aim, TooFar, Hidden, Shaken, NotNow, HaveThat, Full, Wind, Count }; // why a picture shows nothing
constexpr const char* PhotoTexts[] = {"", "Nothing to learn from that.", "It is not in the middle.", "Too far away.", "Something stands before it.", "Hold it still a moment.", "Nothing to see there now.", "You have that.", "The film is full. A new one tomorrow.", "Turn the film first."};
enum class ESpyCue : uint8_t { FactFound, FactGone, StringDone, CameraOut, CameraAway, PhotoTaken, PhotoNothing, FilmTurned, TapSet, TapGone, Listened, LineQuiet, BankQuiet, WayFree, OtherSide, PrintSpoilt, Count }; // FactFound: Value name gained. StringDone: Value EString. PhotoTaken: Value pictures left. PhotoNothing: Value EPhoto. TapSet: the box hangs on the wall, so he owns none any more. OtherSide: Value 0 look at the street, 1 into the alley
struct SpyCue { ESpyCue What; ESpied Fact = ESpied::Count; int Value = 0; };
struct TapSpot { Pt At; const char* Name; };
constexpr TapSpot TapSpots[] = {{{-2.6f, 12.f}, "behind Moreau's"}, {{86.6f, -33.3f}, "behind the bank"}};
constexpr Pt BoothAt{8.9f, -3.9f}, CoatAt{36.42f, 2.86f}, RosterAt{41.4f, -17.33f}, WatchRoundFrom{1.f, -17.6f}, LookFromAlley{9.6f, 14.2f}, LookFromStreet{0.f, -3.f}, BeatPasses{2.2f, -2.4f}; // CoatAt: the coat rack of the Comet. RosterAt: he photographs it from the pavement south of the box
constexpr float RosterZ = 1.4f;
constexpr const char* TapWords[3][3] = {
	{"Moreau: The station house, please.", "Exchange: One moment. I always have to look for the right plug.", "Dot: Then from tonight I am the right plug."},
	{"Bank clerk: Your cash comes %s.", "Moreau: My safe is full to the door. Put it beside it.", "Bank clerk: It is your floor, Mr. Moreau."},
	{"Watchman: Moreau's. All quiet, and my soup is cold.", "Exchange: You say that every time, Mr. Sully.", "Watchman: Every time it is true."}}; // 4 seconds each
constexpr const char* LineQuietText = "Only the hum of the wire. Try again later.";
constexpr const char* BankQuietText = "Nobody talks about money on this line yet.";

struct SpyIn { // one step of free walking or of a visit. The keys as they are held: H, right button, left button, R, E
	float Dt = 0.f, Hour = 12.f; int Days = 1; Pt At; float EyeZ = 1.62f, Yaw = 0.f, Pitch = 0.f, Speed = 0.f;
	bool bVisit = false, bMasked = false, bCamera = false, bTap = false; // bVisit: inside Moreau's as a customer. bCamera, bTap: he owns it
	bool bWatched = false, bWaitress = true, bLineman = false;          // somebody has him in view; the waitress looks his way; he wears the clothes of the telephone man and is believed
	bool bTake = false, bUp = false, bShoot = false, bWind = false, bUse = false;
};
struct SpyShow { float Camera = 0.f, Film = 0.f, Known = 0.f, Ring = 0.f, RingFact = -1.f, Steady = 0.f, Wound = 1.f, Tap = 0.f, Talk = 0.f; }; // for the screen. Camera: 1 in his hand, 2 at his eye. Known: bits. Ring: 0..1. Steady: 1 the picture will count. Tap: nights left. Talk: 0..1 of what he listens to

class Spy {
public:
	static constexpr int FilmADay = 8; static constexpr float Cone = 8.f, Hold = 0.4f, WindTime = 0.7f, StoreDoubt = 0.3f, WatchCone = 40.f, Stroll = 3.5f, RoundNeed = 10.f, WayNeed = 2.f, TapTime = 5.f, TapReach = 1.3f, BoothReach = 1.2f, ListenTime = 12.f, ListenGap = 3.f, WaxTime = 4.f, WaxSlack = 0.6f, TapPress = 0.5f; // StoreDoubt: what a picture in a store adds for everybody who faces him. RoundNeed: with the shutter down he is in sight for 10.7 of the 42 seconds of his round. ListenGap: hours of the city. WaxSlack: so long she may look before she says something. TapPress: whoever holds E longer in the booth rings the hotel
	static constexpr int TapNights = 4;
	Notebook Book; Tonight Now; int Night = 1; std::vector<SpyView> See; std::vector<SpyCue> Cues;
	bool bOut = false, bUp = false, bWound = true; int Film = FilmADay; float Steady = 0.f, WindFor = 0.f; ESpied Aim = ESpied::Count; EPhoto Why = EPhoto::Nothing; // the camera. Why: what is wrong with the picture he would take now
	int TapAt = -1, TapUntil = 0; float TapFor = 0.f, Talk = -1.f, NextTalk = 0.f; ESpied TalkOf = ESpied::Count; // TapAt: place in TapSpots
	float Watched[3] = {}, Ring = 0.f, WaxFor = 0.f, WaxSeen = 0.f; ESpied RingOf = ESpied::Count; int Passes = 0, WaxLost = 0; // Watched: the round, the street, the alley. WaxLost: the night in which she has seen him

	void Dawn(int InNight, uint32_t Seed) { Night = std::max(1, InNight); Now = Tonight::Of(Seed); Film = FilmADay; bWound = true; Told(Book.Dawn(Night)); Fresh(); if (TapAt >= 0 && TapUntil < Night) { TapAt = -1; Say(ESpyCue::TapGone); } }
	void Load(int InNight, uint32_t Seed, int InFilm, int InTap, int Nights) { Night = std::max(1, InNight); Now = Tonight::Of(Seed); Film = std::clamp(InFilm, 0, FilmADay); Nights = std::clamp(Nights, 0, TapNights); TapAt = Nights > 0 && InTap >= 0 && InTap < int(std::size(TapSpots)) ? InTap : -1; TapUntil = Night + Nights - 1; Fresh(); } // and Book.Unpack
	int TapLeft() const { return TapAt < 0 ? 0 : std::max(0, TapUntil - Night + 1); }
	void JobDone(uint32_t Known, bool bKeyUsed) { Told(Book.Used(Known, bKeyUsed, Night)); if ((Known & FactBit(ESpied::Line)) && TapAt == 0) { TapAt = -1; Say(ESpyCue::TapGone); } } // who let their call go to Dot has shown them the box on the wall
	bool Learn(ESpied F, int Until = 0) { return Tell(F, F == ESpied::Cash ? Book.LearnCash(Now.Seed, Night) : Book.Learn(F, Night, Until)); } // also for the hotel clerk (Cash) and for the booth that rings (Lacks, Until tonight)
	bool Busy() const { return bOut || TapFor > 0.f || Talk >= 0.f || bWax; } // his hands: no gun, no other offer
	bool CanTap(const SpyIn& I) const { return I.bTap && Spot(I) >= 0 && !(TapAt == Spot(I) && TapLeft() > 0); }
	bool CanListen(const SpyIn& I) const { return TapLeft() > 0 && Talk < 0.f && I.At.Dist(BoothAt) < BoothReach; }
	bool CanPrint(const SpyIn& I) const { return CityClock::Within(I.Hour, Facts[int(ESpied::Key)].From, Facts[int(ESpied::Key)].To) && I.At.Dist(CoatAt) < Facts[int(ESpied::Key)].Far && WaxLost != Night && !Book.Has(ESpied::Key, Night); }
	void Step(const SpyIn& I) {
		const float D = std::clamp(I.Dt, 0.f, 0.5f); const auto Press = [&](bool b, int K) { const bool bNew = b && !(Was >> K & 1u); return bNew; }; const bool bTake = Press(I.bTake, 0), bShoot = Press(I.bShoot, 1), bWind = Press(I.bWind, 2); const bool bLetGo = !I.bUse && UseFor > 0.f && UseFor < TapPress;
		Camera(I, D, bTake, bShoot, bWind); Watch(I, D); Wire(I, D, bLetGo); Print(I, D); UseFor = I.bUse ? UseFor + std::max(D, 1e-4f) : 0.f; Was = uint32_t(I.bTake) | uint32_t(I.bShoot) << 1 | uint32_t(I.bWind) << 2;
	}
	const char* TalkLine() const { const int R = TalkOf == ESpied::Line ? 0 : TalkOf == ESpied::Cash ? 1 : TalkOf == ESpied::Clock ? 2 : -1; return Talk < 0.f || R < 0 ? "" : TapWords[R][std::clamp(int(Talk / 4.f), 0, 2)]; } // %s: CashWhen
	std::string TalkSays() const { std::string S = TalkLine(); if (const size_t P = S.find("%s"); P != std::string::npos) S.replace(P, 2, CashWhen()); return S; }
	std::string CashWhen() const { const int N = Book.CashNight - Night; return N <= 0 ? "tonight" : N == 1 ? "tomorrow night" : "in " + std::to_string(N) + " nights"; }
	std::string Says(ESpied F) const { // the sentence under the photograph
		static constexpr const char* Hangs_[] = {"The furs hang on the rack and in the wardrobe.", "The furs hang in the window and in the wardrobe.", "The furs lie on the front shelf and hang on the rack.", "The furs lie on the rear shelf and hang in the window."};
		switch (F) { case ESpied::Round: return "One round takes him " + std::to_string(int(RoundTime() + 0.5f)) + " seconds. He stops four times."; case ESpied::Furs: return Hangs_[Now.Furs & 3]; case ESpied::Lever: return Now.Lever ? "The lever is in the shop, left of the stock room door." : "The lever is in the box by the back door.";
		case ESpied::Way: return Now.Bar == EBar::Van ? "A van stands where Augie has to stop." : Now.Bar == EBar::Gate ? "The alley gate is chained." : "Nothing stands in the way."; case ESpied::Number: return "The first number is " + std::to_string(Now.First) + "."; case ESpied::Cash: return "The cash comes " + CashWhen() + "."; case ESpied::Line: return "Moreau calls the police, and Dot answers.";
		case ESpied::Beat: return "He needs a long while to come back to the shop."; case ESpied::Side: return Now.bFromStreet ? "Their first men come from the street." : "Their first men come from the alley."; case ESpied::Blocks: return "The list names every road block."; case ESpied::Key: return "His key, pressed in wax."; case ESpied::Clock: return "\"All quiet, and my soup is cold.\""; default: return ""; } }
	SpyShow Show() const { SpyShow S; S.Camera = bOut ? bUp ? 2.f : 1.f : 0.f; S.Film = float(Film); S.Known = float(Book.ForJob(Night)); S.Ring = Ring; S.RingFact = RingOf == ESpied::Count ? -1.f : float(int(RingOf)); S.Steady = std::min(1.f, Steady / Hold); S.Wound = bWound ? 1.f : std::min(1.f, WindFor / WindTime); S.Tap = float(TapLeft()); S.Talk = Talk < 0.f ? 0.f : std::min(1.f, Talk / ListenTime); return S; }
	static float Off(const SpyIn& I, const SpyView& S) { const Pt H{-std::sin(I.Yaw), std::cos(I.Yaw)}, D = S.At - I.At; const float C = std::cos(I.Pitch), Up = S.Z - I.EyeZ, L = std::sqrt(D.X * D.X + D.Y * D.Y + Up * Up); return L < 1e-3f ? 0.f : std::acos(std::clamp((H.X * C * D.X + H.Y * C * D.Y + std::sin(I.Pitch) * Up) / L, -1.f, 1.f)) * 57.2958f; } // degrees from the middle of his view

private:
	uint32_t Was = 0; float UseFor = 0.f; bool bNear = false, bWax = false; float GoneFor = 0.f; int Seen_[2] = {}; // bNear: the officer has passed the shop and has neither been seen far from it nor been out of sight for 8 seconds since. Seen_: the night in which this was told
	void Say(ESpyCue C, ESpied F = ESpied::Count, int V = 0) { if (Cues.size() < 64) Cues.push_back({C, F, V}); }
	void Told(uint32_t Gone) { for (int K = 0; K < FactCount; ++K) if (Gone >> K & 1u) Say(ESpyCue::FactGone, ESpied(K)); }
	void Fresh() { for (float& W : Watched) W = 0.f; Ring = WaxFor = WaxSeen = TapFor = 0.f; RingOf = ESpied::Count; Passes = 0; bNear = false; }
	bool Tell(ESpied F, const FactNews& N) { if (!N.bNew) return false; Say(ESpyCue::FactFound, F, N.Name); if (N.String != EString::Count) Say(ESpyCue::StringDone, F, int(N.String)); return true; }
	bool InHours(ESpied F, float Hour) const { const FactDef& Q = Facts[int(F)]; return F == ESpied::Side || F == ESpied::Blocks ? BoxOpen(Hour) : Q.To - Q.From >= 24.f || CityClock::Within(Hour, Q.From, Q.To); }
	EPhoto Judge(const SpyIn& I, const SpyView& S) const { const ESpied F = S.What == ESpied::Side && Book.Has(ESpied::Side, Night) ? ESpied::Blocks : S.What; if (Facts[int(S.What)].How != EHow::Camera) return EPhoto::Nothing; if (Off(I, S) > Cone) return EPhoto::Aim; if (S.At.Dist(I.At) > Facts[int(F)].Far) return EPhoto::TooFar; if (!S.bPlain) return EPhoto::Hidden; if (!InHours(F, I.Hour) || ((F == ESpied::Lever || F == ESpied::Number) && !I.bVisit)) return EPhoto::NotNow; return Book.Has(F, Night) ? EPhoto::HaveThat : EPhoto::Good; }
	void Camera(const SpyIn& I, float D, bool bTake, bool bShoot, bool bWind) {
		if (bOut ? bTake || I.bMasked || !I.bCamera : bTake && I.bCamera && !I.bMasked) { bOut = !bOut; Say(bOut ? ESpyCue::CameraOut : ESpyCue::CameraAway); } bUp = bOut && I.bUp; if (!bOut) { Steady = 0.f; Aim = ESpied::Count; if (!bWound) WindFor = 0.f; return; }
		if (!bWound) { if (bWind && WindFor <= 0.f && Film > 0) WindFor = 1e-4f; if (WindFor > 0.f && (WindFor += D) >= WindTime) { bWound = true; WindFor = 0.f; Say(ESpyCue::FilmTurned); } }
		Why = EPhoto::Nothing; const SpyView* Best = nullptr; float Low = 1e9f; if (bUp) for (const SpyView& S : See) { const EPhoto J = Judge(I, S); const float A = Off(I, S); if (J == EPhoto::Good && (!Best || A < Low)) { Best = &S; Low = A; } } // the best picture first, else the reason for the nearest to the middle
		if (Best) { Steady = Best->What == Aim ? Steady + D : D; Aim = Best->What; Why = Steady >= Hold ? EPhoto::Good : EPhoto::Shaken; } else { Steady = 0.f; Aim = ESpied::Count; float Near = 25.f; if (bUp) for (const SpyView& S : See) if (const float A = Off(I, S); Facts[int(S.What)].How == EHow::Camera && S.At.Dist(I.At) < 20.f && A < Near) { Near = A; Why = Judge(I, S); } }
		if (!bShoot || !bUp) return; if (Film <= 0) { Say(ESpyCue::PhotoNothing, Aim, int(EPhoto::Full)); return; } if (!bWound) { Say(ESpyCue::PhotoNothing, Aim, int(EPhoto::Wind)); return; }
		--Film; bWound = false; WindFor = 0.f; if (Why != EPhoto::Good) { Say(ESpyCue::PhotoNothing, Aim, int(Why)); return; } const ESpied F = Aim == ESpied::Side && Book.Has(ESpied::Side, Night) ? ESpied::Blocks : Aim; Say(ESpyCue::PhotoTaken, F, Film); Learn(F); Steady = 0.f;
	}
	void Watch(const SpyIn& I, float D) {
		Ring = 0.f; RingOf = ESpied::Count; if (I.Speed > Stroll || I.bMasked) return; bool bClose = false, bFar = false, bBefore = false;
		for (const SpyView& S : See) { const FactDef& Q = Facts[int(S.What)]; if (Q.How != EHow::Watch || !S.bPlain || S.At.Dist(I.At) > Q.Far || !InHours(S.What, I.Hour) || Book.Has(S.What, Night) || Off(I, S) > WatchCone) continue;
			if (S.What == ESpied::Round) { Watched[0] += D; Ring = Watched[0] / RoundNeed; RingOf = S.What; if (Watched[0] >= RoundNeed) Learn(S.What); }
			else if (S.What == ESpied::Way) { const int K = S.Which ? 1 : 0; if (Seen_[K] == Night) continue; Watched[K + 1] += D; Ring = Watched[K + 1] / WayNeed; RingOf = S.What; if (Watched[K + 1] < WayNeed) continue; Seen_[K] = Night; if ((K == 1) != Now.bAlley) Say(ESpyCue::OtherSide, S.What, Now.bAlley ? 1 : 0); else if (Now.Bar == EBar::None) Say(ESpyCue::WayFree, S.What); else Learn(S.What); }
			else if (S.What == ESpied::Beat) { const float L = S.At.Dist(BeatPasses); (L < 9.f ? bClose : bFar) = true; bBefore |= L < 4.f; if (RingOf == ESpied::Count) { RingOf = S.What; Ring = 0.5f * float(Passes); } } }
		if (bBefore && !bNear) { bNear = true; ++Passes; if (Passes >= 2) Learn(ESpied::Beat); } else if (!bClose) { if (bFar || (GoneFor += D) > 8.f) bNear = false; } if (bClose) GoneFor = 0.f; Ring = std::min(1.f, Ring); // looking away for a moment does not make a second pass
	}
	int Spot(const SpyIn& I) const { if (I.bVisit) return I.bLineman && I.At.Dist(Pt{3.55f, 10.35f}) < TapReach ? 0 : -1; for (int K = 0; K < int(std::size(TapSpots)); ++K) if (I.At.Dist(TapSpots[K].At) < TapReach) return K; return -1; } // the telephone man does it at the line box, Heist::LineBox
	void Wire(const SpyIn& I, float D, bool bLetGo) {
		if (CanTap(I) && I.bUse) { if (!I.bWatched && (TapFor += D) >= TapTime) { TapFor = 0.f; UseFor = TapPress; TapAt = Spot(I); TapUntil = Night + TapNights - 1; NextTalk = 0.f; Say(ESpyCue::TapSet, ESpied::Line, TapAt); } if (TapFor > 0.f) { Ring = TapFor / TapTime; RingOf = ESpied::Line; } } else TapFor = 0.f;
		if (Talk >= 0.f) { Talk += D; if (Talk >= ListenTime || I.At.Dist(BoothAt) > BoothReach + 0.6f) { Talk = -1.f; TalkOf = ESpied::Count; } return; }
		if (!bLetGo || !CanListen(I)) return; if (TapAt != 0) { Say(ESpyCue::BankQuiet); return; } const float At = float(I.Days) * 24.f + I.Hour; if (At < NextTalk) { Say(ESpyCue::LineQuiet); return; }
		for (const ESpied F : {ESpied::Line, ESpied::Cash, ESpied::Clock}) if (!Book.Has(F, Night) && Learn(F, F == ESpied::Line ? TapUntil : 0)) { Talk = 0.f; TalkOf = F; NextTalk = At + ListenGap; Say(ESpyCue::Listened, F); return; } Say(ESpyCue::LineQuiet); // he knows it as soon as he lifts the receiver: walking away only skips the words
	}
	void Print(const SpyIn& I, float D) {
		bWax = I.bUse && CanPrint(I); if (!bWax) { WaxSeen = 0.f; return; } Ring = WaxFor / WaxTime; RingOf = ESpied::Key; if (I.bWaitress) { if ((WaxSeen += D) > WaxSlack) { WaxLost = Night; WaxFor = WaxSeen = 0.f; Say(ESpyCue::PrintSpoilt, ESpied::Key); } return; } WaxSeen = 0.f; if ((WaxFor += D) >= WaxTime) { WaxFor = 0.f; Learn(ESpied::Key); } // what is done stays done while he waits for her to turn away again
	}
};
static_assert(sizeof(SpyShow) == 9 * sizeof(float) && sizeof(PhotoTexts) / sizeof(PhotoTexts[0]) == size_t(EPhoto::Count));

} // namespace nr
