// Night Deposit core: what happens to him by chance in the streets, and the street that lives at night (Docs/PHASE4_STEP3.md, section 10).
//   Chance C(seed);   C.Step(Dt, W, Sees, Say);   W: ChanceWorld, everything the rules know of the world. Sees(Pt): can he see that place from where he is. Say(ChanceSay): what begins, what he gets, what ends
// Every event that has begun says Ends once, whatever happens: then whoever put people or cars there takes them away. No mark on the map, only a sound or a gesture. Every event can be passed by.
#pragma once
#include "NRHeist.h"
#include "NRStreets.h"
#include "NRDay.h"
#include <iterator>

namespace nr {

enum class EChance : uint8_t { LostPurse, Stalled, Crate, EngineRunning, BoothRings, CoffeeForLaw, Bump, LostSailor, LampsOut, WrongMan, TowTruck, Headlines, Count };
constexpr int ChanceCount = int(EChance::Count);
enum EChanceNeeds : uint8_t { NeedsRain = 1, NeedsTruck = 2, NeedsPaper = 4, NeedsNoSight = 8, NeedsCall = 16, NeedsFoot = 32 }; // NeedsPaper: the morning after his own job. NeedsNoSight: he hears it. NeedsCall: it never comes by itself, the car he left behind brings it. NeedsFoot: only for one who walks
struct ChanceDef {
	const char* Name; const char* Sign; const char* Do[2]; const char* Done[2]; // Sign: what he hears or sees. Do: the words at the key, "" nothing to do. Done: one line afterwards
	float From, To; uint8_t Needs; float Hold[2], Wait; int Men, Women, Cars;  // hours of the day. Hold: seconds of E, 0 a press. Wait: then it goes on without him. Men to Cars: who has to be put there
};
constexpr ChanceDef Chances[ChanceCount] = {
	{"The lost purse", "A purse drops before a shop window", {"Call her", "Keep it"}, {"\"Bless you. Mind the corner, two of them stand there.\"", "$12 and a bus ticket."}, 8.f, 19.f, NeedsFoot, {0.f, 0.5f}, 40.f, 0, 1, 0},
	{"Stalled at the crossing", "An open hood, and a man who waves", {"Push", "Take it while he looks at the engine"}, {"\"Go round by there, friend. Nobody is about.\"", "No list has this one."}, 6.f, 1.f, NeedsFoot, {6.f, 1.2f}, 40.f, 1, 0, 1},
	{"A crate off the truck", "Something falls off the truck", {"Carry it after him", "Open it"}, {"\"An honest man! Here.\"", "Spoons, and a good spring."}, 8.f, 18.f, NeedsTruck | NeedsFoot, {0.f, 4.f}, 40.f, 0, 0, 0},
	{"The engine is running", "A car hums at the curb with nobody in it", {"Drive off", ""}, {"He will be a while. Nobody misses it yet.", ""}, 6.f, 1.f, 0, {0.f, 0.f}, 15.f, 0, 0, 0},
	{"The booth rings", "A telephone rings in the booth", {"Answer", ""}, {"\"Wrong number? Then you never heard this.\"", ""}, 20.f, 5.f, NeedsNoSight | NeedsFoot, {0.5f, 0.f}, 40.f, 0, 0, 0},
	{"Coffee for the law", "The officer hangs his cap up in the Comet", {"", ""}, {"", ""}, 1.f, 3.f, 0, {0.f, 0.f}, 90.f, 0, 0, 0},
	{"A bump", "Tin on tin, and two horns", {"", ""}, {"", ""}, 7.f, 2.f, 0, {0.f, 0.f}, 60.f, 2, 0, 2},
	{"The lost sailor", "A man at the corner holds on to a lamp post", {"Show him the way to the ferry", "See what he has in his pocket"}, {"\"You are all right. Want to hear something?\"", "$15, damp."}, 21.f, 4.f, NeedsFoot, {0.f, 2.f}, 40.f, 1, 0, 0},
	{"The lamps go out", "The street lamps flicker", {"", ""}, {"", ""}, 20.f, 5.f, NeedsRain | NeedsNoSight, {0.f, 0.f}, 40.f, 0, 0, 0},
	{"The wrong man", "A man in a doorway looks at every good coat", {"Hold out your hand", ""}, {"An envelope. \"Tell him we are even.\"", ""}, 20.f, 3.f, NeedsFoot, {0.f, 0.f}, 40.f, 1, 0, 0},
	{"The tow truck", "Chains rattle behind your car", {"Pay him $20", ""}, {"\"Next time use the curb.\"", ""}, 0.f, 24.f, NeedsCall | NeedsNoSight, {0.f, 0.f}, 20.f, 1, 0, 1},
	{"The boy with the headlines", "\"Extra! Read all about last night!\"", {"Buy one, 5 cents", ""}, {"", ""}, 6.f, 10.f, NeedsPaper | NeedsFoot, {0.f, 0.f}, 40.f, 0, 0, 0}};
constexpr const char* SailorAngry = "\"Hey! My pay!\""; constexpr const char* NotHim = "\"You are not him. Good night.\""; constexpr const char* WantsItBack = "\"That envelope was not yours.\"";
constexpr const char* WrongNumbers[] = {"\"Both furs are hung for tonight. A blind man could find them.\"", "\"The captain is at the ferry from nine. He wants silver.\"", "\"They leave the lever where anybody can reach it.\"", "\"Mrs. Pell sits on the square at three. Bring something that shines.\"", "\"He walks his round and turns his back at the front door.\""}; 
constexpr int WordFacts[] = {1, -1, 2, -1, 0}; // ESpied, a pin for tonight that he lacks. -1: the hours of a buyer
constexpr const char* HeadlineSays[] = {"The paper calls him a gentleman with bad habits.", "The paper has him two metres tall. Good.", "The paper says the police have a trail. They do not.", "The paper spells everything wrong but the sum."};

enum class EGain : uint8_t { None, Money, Name, Scrap, ShowPatrols, ShowCalmest, FreeCar, Word, Secret, NoBeat, BeatAway, Dark, Paper, HeatUp, Shout, Towed, CarBack, WantsBack, Count };
// Money: dollars, also below 0. Scrap: pieces. ShowCalmest: Value the street. FreeCar: the car at At is his without a warrant, Value seconds until somebody misses it, 0 never. Word: Value the number in WrongNumbers, WordFacts says which fact. NoBeat: street Value has no officer until Ends. BeatAway: the nearest officer goes to At until Ends. Dark: street Value has no light until Ends. HeatUp: HotStreets::Add(At, CarStolen). Shout: Report(1) at At. WantsBack: he stands there and wants $20
enum class EChanceCue : uint8_t { Begins, Chosen, Gains, Ends, Count };
struct ChanceSay { EChanceCue What; EChance Who; int Choice; EGain Gain; float Value; Pt At; }; // Choice: 0, 1, or -1 none. Value of Ends: the choice

struct ChanceSpot { Pt At, Face; Pt Other; }; // Face: where the person looks. Other: the second place: the purse, the hood, the way to the ferry
constexpr ChanceSpot PurseSpots[] = {{{-5.4f, -1.5f}, {0.f, 1.f}, {-7.9f, -1.7f}}, {{21.2f, -18.9f}, {0.f, -1.f}, {17.4f, -18.9f}}, {{-70.4f, -19.f}, {0.f, -1.f}, {-73.4f, -18.8f}}, {{24.6f, 49.6f}, {0.f, -1.f}, {22.2f, 49.8f}}, {{-43.4f, 49.7f}, {0.f, -1.f}, {-46.2f, 49.7f}}, {{81.6f, -1.5f}, {0.f, 1.f}, {78.8f, -1.5f}}, {{26.2f, -69.6f}, {0.f, 1.f}, {29.f, -69.8f}}, {{-67.4f, -69.6f}, {0.f, 1.f}, {-64.6f, -69.8f}}};
constexpr ChanceSpot HumSpots[] = {{{35.f, -5.3f}, {-1.f, 0.f}, {36.9f, 1.2f}}, {{21.6f, -14.9f}, {1.f, 0.f}, {21.6f, -18.7f}}};   // cars that stand there anyway: district::Cars 4 and 8
constexpr ChanceSpot BoothSpots[] = {{{8.9f, -3.6f}, {0.f, 1.f}, {8.9f, -3.6f}}}, CoffeeSpots[] = {{{37.7f, -1.2f}, {0.f, 1.f}, {38.9f, 1.4f}}};
constexpr ChanceSpot SailorSpots[] = {{{-36.4f, -18.9f}, {1.f, 0.f}, {-88.f, -18.9f}}, {{-36.4f, -1.5f}, {1.f, 0.f}, {-88.f, -1.5f}}, {{-36.4f, -69.9f}, {1.f, 0.f}, {-88.f, -69.9f}}, {{-36.4f, 49.7f}, {1.f, 0.f}, {-88.f, 49.7f}}, {{-88.f, -45.f}, {0.f, -1.f}, {-88.f, -18.9f}}, {{-88.f, 30.f}, {0.f, 1.f}, {-88.f, -1.5f}}}; // Other: Quay Road, where the ferry is in sight
constexpr ChanceSpot DoorSpots[] = {{{28.3f, -18.5f}, {0.f, 1.f}, {}}, {{-42.6f, -19.2f}, {0.f, 1.f}, {}}, {{16.4f, 49.2f}, {0.f, 1.f}, {}}, {{-64.5f, -1.2f}, {0.f, -1.f}, {}}, {{82.4f, 49.2f}, {0.f, 1.f}, {}}};
constexpr ChanceSpot PaperSpots[] = {{{21.6f, -18.7f}, {0.f, 1.f}, {}}, {{66.34f, -32.f}, {0.f, -1.f}, {}}};
constexpr Pt TowYard{82.f, -40.f}, TowPay{61.9f, -41.32f}, BackAt{39.6f, -1.6f}; constexpr int TowPrice = 20, BackPrice = 20; // TowYard: where a towed car stands. TowPay: by day at the gate of Low Tide. BackAt: where the man waits the next night

struct ChanceWorld {
	int Day = 1; float Hour = 22.f; Pt Me, Face{0.f, 1.f}; float Speed = 0.f;
	bool bFree = true, bFoot = true, bUse = false, bRain = false, bSecondCoat = false, bPaper = false; // bFree: he walks or drives as he likes, no job, no hunt, no page, not at home. bPaper: last night was a job of his
	bool bTruck = false; Pt Truck;                 // the delivery truck drives on a street near him, best just after a bend, and where it is. While the crate lies there it waits at its next door
	bool bCarThere = true;                         // EngineRunning: the car still stands at the spot. Ask for it with Chance::Spot
	bool bDrives = false;                          // he sits in the car at the spot, or in the car that stalled, hums or hangs on the chain
	Pt Actor;                                      // where the person of this event is now, once Ends has not been said: the sailor, the man who wants it back
	float LeftFor = 0.f; Pt LeftAt;                // his or a stolen car stands in a crossing with nobody in it: how long, and where
	int Dirty = 0; uint32_t Facts = 0;             // what he can pay with; the facts he has (bits of ESpied)
};

class Chance {
public:
	static constexpr float Least = 180.f, Longest = 300.f, Near = 20.f, Far = 45.f, BoothFar = 25.f, Reach = 1.7f, TowAfter = 90.f, Retry = 0.5f, Served = 20.f; // seconds of free walking between two, metres. TowAfter: a car in a crossing. Served: the driver is back at his crate
	static constexpr int PerDay = 3, SameAfter = 4, MostMoney = 65, NeverDay = -99;
	enum class EStage : uint8_t { None, Waits, Busy, After } Stage = EStage::None; EChance Who = EChance::Count; ChanceSpot Spot; int Choice = -1, Wants = 0; float T = 0.f, Hold = 0.f, Left = 0.f;
	int Last[ChanceCount], Night = NeverDay, Today = 0, Money = 0, BackDay = NeverDay; float NextIn = 240.f, Look = 0.f; bool bTowed = false, bBack = false, bAsks = false, bWas = true; // Last: the day on which each happened, the save keeps it. Money: of today. BackDay: the night in which the man wants his envelope back. bTowed: a car of his stands in the yard. bBack: this is that man
	explicit Chance(uint32_t Seed) : Rng(Seed) { for (int& V : Last) V = NeverDay; NextIn = Rng.In(Least, Longest); }

	bool On() const { return Stage != EStage::None; } const ChanceDef& Def() const { return Chances[Who < EChance::Count ? size_t(Who) : 0]; }
	bool Follows() const { return Stage == EStage::Busy && Who == EChance::LostSailor; } // the sailor walks behind him
	bool Chases() const { return On() && bBack && bAsks; }                               // the man runs after him, 3.2 m/s
	float Ring() const { const float N = Choice >= 0 ? 0.f : Def().Hold[Wants]; return N > 0.f ? std::min(1.f, Hold / N) : 0.f; }
	// What the key does here: 0 or 1, -1 nothing. The words are Def().Do
	int Offers(const ChanceWorld& W) const {
		if (Stage != EStage::Waits || !W.bFoot) return -1; const float A = W.Me.Dist(Spot.At), B = W.Me.Dist(Spot.Other); switch (Who) {
		case EChance::LostPurse: return std::min(A, B) > Reach ? -1 : B < A ? 1 : 0;
		case EChance::Stalled: return W.Me.Dist(Tail()) < Reach ? 0 : B < Reach ? 1 : -1;
		case EChance::LostSailor: { const Pt D = W.Me - W.Actor; return W.Me.Dist(W.Actor) > Reach ? -1 : D.X * Spot.Face.X + D.Y * Spot.Face.Y < -0.3f ? 1 : 0; }
		case EChance::WrongMan: return W.Me.Dist(bBack ? W.Actor : Spot.At) < Reach ? 0 : -1;
		case EChance::TowTruck: return A < 4.f ? 0 : -1;
		case EChance::Crate: case EChance::BoothRings: case EChance::Headlines: return A < Reach ? 0 : -1;
		default: return -1; }
	}
	Pt Tail() const { return Spot.At - Spot.Face * 3.3f; } Pt DoorOf() const { return Spot.Other; } // of the stalled car: where he pushes, where he gets in

	template <class Sees_, class Say_> void Step(float Dt, const ChanceWorld& W, Sees_&& Sees, Say_&& Say) {
		if (!(Dt > 0.f)) return; if (const int N = NightOf(W.Day, W.Hour); N != Night) { Night = N; Today = Money = 0; }
		if (On()) { if (!W.bFree) { End(Say); return; } Goes(Dt, W, Say); return; } if (!W.bFree) return;
		if (W.LeftFor > TowAfter && !bTowed) { Begin(EChance::TowTruck, {W.LeftAt, {0.f, 1.f}, W.LeftAt}, W, Say); return; } // not by the clock of chance: whoever leaves a car there brings it on himself
		if (bTowed && Towing(Dt, W, Say)) return;
		NextIn -= Dt; if ((Look -= Dt) > 0.f) return; Look = Retry;
		if (Night == BackDay && CityClock::Within(W.Hour, 20.f, 3.f)) { const float D = W.Me.Dist(BackAt); if (D > 12.f && D < 40.f && Sees(BackAt)) { BackDay = NeverDay; bBack = true; Begin(EChance::WrongMan, {BackAt, {0.f, -1.f}, BackAt}, W, Say); return; } } else if (Night > BackDay) BackDay = NeverDay;
		if (NextIn > 0.f || Today >= PerDay) return;
		const EChance E = Next(W); ChanceSpot S; if (E == EChance::Count || !Find(E, W, Sees, S)) return; ++Today; Begin(E, S, W, Say);
	}
	bool Fits(EChance E, const ChanceWorld& W) const { // today, at this hour, in this weather
		const ChanceDef& D = Chances[size_t(E)]; return !(D.Needs & NeedsCall) && W.Day - Last[size_t(E)] >= SameAfter && CityClock::Within(W.Hour, D.From, D.To >= 24.f ? 24.1f : D.To) && (!(D.Needs & NeedsRain) || W.bRain) && (!(D.Needs & NeedsTruck) || W.bTruck) && (!(D.Needs & NeedsPaper) || W.bPaper) && (!(D.Needs & NeedsFoot) || W.bFoot);
	}
	void Mend(int Day) { for (int& V : Last) V = std::clamp(V, int(NeverDay), Day); } // after a save was read
private:
	Dice Rng; int Turn = 0; bool bPress = false, bHeld = false;
	EChance Next(const ChanceWorld& W) { // one a look, in turn, those of longer ago first: so that all of them happen
		int Best = -1; for (int K = 0; K < ChanceCount; ++K) { const int E = (Turn + K) % ChanceCount; if (Fits(EChance(E), W) && (Best < 0 || Last[E] < Last[Best])) { Best = E; if (Rng.Below(3) == 0) break; } } Turn = (Turn + 1 + Rng.Below(3)) % ChanceCount; return Best < 0 ? EChance::Count : EChance(Best);
	}
	template <class Sees_> bool Find(EChance E, const ChanceWorld& W, Sees_&& Sees, ChanceSpot& Out) {
		const auto In = [&](const auto& L) { const int N = int(std::size(L)), From = Rng.Below(N); for (int K = 0; K < N; ++K) { const ChanceSpot& S = L[(From + K) % N]; const float D = W.Me.Dist(S.At), F = E == EChance::BoothRings ? BoothFar : Far, A = E == EChance::BoothRings ? 4.f : Near; if (D > A && D < F && ((Chances[size_t(E)].Needs & NeedsNoSight) || Sees(S.At))) { Out = S; return true; } } return false; };
		switch (E) {
		case EChance::LostPurse: return In(PurseSpots);
		case EChance::EngineRunning: return In(HumSpots);
		case EChance::BoothRings: return In(BoothSpots);
		case EChance::CoffeeForLaw: return In(CoffeeSpots);
		case EChance::LostSailor: return In(SailorSpots);
		case EChance::WrongMan: return In(DoorSpots);
		case EChance::Headlines: return In(PaperSpots);
		case EChance::Crate: { const float D = W.Me.Dist(W.Truck); if (D <= Near || D >= Far || !Sees(W.Truck)) return false; Out = {W.Truck, {0.f, 1.f}, W.Truck}; return true; }
		case EChance::LampsOut: { const int S = StreetOf(W.Me); const StreetPiece Q = PieceOf(S); Out = {(Q.A + Q.B) * 0.5f, {0.f, 1.f}, {}}; return true; }
		case EChance::Stalled: case EChance::Bump: { // the twelve crossings; a bump happens a little before one
			const int From = Rng.Below(12); for (int K = 0; K < 12; ++K) { const int Q = (From + K) % 12; const float X = district::Streets[3 + Q % 4].A.X, Y = district::Streets[Q / 4].A.Y; const Pt P = E == EChance::Stalled ? Pt{X, Y - 2.f} : Pt{X + (Q % 4 == 3 ? -16.f : 16.f), Y - 1.9f}; const float D = W.Me.Dist(P); if (D > Near && D < Far && Sees(P)) { Out = {P, {1.f, 0.f}, P + Pt{0.3f, 1.9f}}; return true; } } return false; }
		default: return false; }
	}
	template <class Say_> void Begin(EChance E, const ChanceSpot& S, const ChanceWorld& W, Say_&& Say) {
		Who = E; Spot = S; Stage = EStage::Waits; Choice = -1; T = Hold = Left = 0.f; bPress = false; bHeld = W.bUse; Wants = 0; bAsks = false; const bool bFollow = bBack; if (!bFollow) { bWas = Last[size_t(E)] / 7 == W.Day / 7 && Last[size_t(E)] > NeverDay; Last[size_t(E)] = W.Day; } NextIn = Rng.In(Least, Longest); Look = 0.f; Say(ChanceSay{EChanceCue::Begins, E, -1, EGain::None, Def().Wait, S.At});
		if (E == EChance::CoffeeForLaw) Give(EGain::NoBeat, float(StreetOf(S.At)), S.At, Say); if (E == EChance::Bump) Give(EGain::BeatAway, 0.f, S.At, Say); if (E == EChance::LampsOut) Give(EGain::Dark, float(StreetOf(S.At)), S.At, Say); if (bFollow) Give(EGain::WantsBack, float(BackPrice), S.At, Say);
	}
	template <class Say_> void End(Say_&& Say) { if (!On()) return; Stage = EStage::None; bBack = bAsks = false; Say(ChanceSay{EChanceCue::Ends, Who, Choice, EGain::None, float(Choice), Spot.At}); }
	template <class Say_> void Give(EGain G, float V, Pt P, Say_&& Say) { if (G == EGain::Money && V > 0.f) { V = std::min(V, float(MostMoney - Money)); if (V <= 0.f) return; Money += int(V); } Say(ChanceSay{EChanceCue::Gains, Who, Choice, G, V, P}); } // never more than $65 a day from all of them
	template <class Say_> void Choose(int K, Say_&& Say) { Choice = K; Hold = 0.f; Stage = EStage::Busy; T = 0.f; Say(ChanceSay{EChanceCue::Chosen, Who, K, EGain::None, 0.f, Spot.At}); }
	template <class Say_> void Goes(float Dt, const ChanceWorld& W, Say_&& Say) {
		T += Dt; const ChanceDef& D = Def(); bPress = W.bUse && !bHeld; const bool bLet = !W.bUse && bHeld; bHeld = W.bUse; const int At = Offers(W);
		if (Stage == EStage::After) { if (Who == EChance::Crate && T >= Served) { if (W.Me.Dist(Spot.At) < 8.f) Give(EGain::Shout, 1.f, Spot.At, Say); End(Say); } else if (Who != EChance::Crate && T >= Left) End(Say); return; }
		if (Stage == EStage::Busy) { Runs(W, Say); return; }
		if (bAsks) { if (W.Me.Dist(W.Actor) < 1.2f) { Give(EGain::Money, -float(std::min(BackPrice, std::max(0, W.Dirty))), W.Me, Say); End(Say); } else if (T > 20.f || W.Me.Dist(W.Actor) > 25.f) End(Say); return; } // he runs, or he is caught
		if (T >= D.Wait && !(At >= 0 && Hold > 0.f)) { if (Who == EChance::TowTruck) { bTowed = true; Give(EGain::Towed, 0.f, TowYard, Say); } if (bBack) { bAsks = true; T = 0.f; return; } End(Say); return; }
		if (Who == EChance::EngineRunning) { if (W.bDrives) { Choose(0, Say); Give(EGain::FreeCar, 300.f, Spot.At, Say); Give(EGain::HeatUp, 5.f, Spot.At, Say); End(Say); } else if (!W.bCarThere) End(Say); return; }
		if (Who == EChance::TowTruck && W.bDrives) { End(Say); return; }
		if (Who == EChance::WrongMan && bBack && W.Me.Dist(Spot.At) < 7.f && W.Speed > 3.4f) { bAsks = true; T = 0.f; return; }
		if (At < 0) { Hold = 0.f; return; } const int Was = Wants; Wants = Who == EChance::Crate ? 1 : At; if (Was != Wants && Hold > 0.f) Hold = 1e-4f; if (bPress) Hold = 1e-4f; if (W.bUse && Hold > 0.f) Hold += Dt;
		if (Who == EChance::Crate) { if (Hold >= D.Hold[1]) { Choose(1, Say); Give(EGain::Money, 20.f, Spot.At, Say); Give(EGain::Scrap, 1.f, Spot.At, Say); Stage = EStage::After; T = 0.f; } else if (bLet && Hold > 0.f) { if (Hold < 0.8f) Choose(0, Say); Hold = 0.f; } return; } // a short press lifts it, holding opens it
		if (!W.bUse) { Hold = 0.f; return; } if (Hold <= 0.f || Hold < D.Hold[At]) return; if (Who == EChance::TowTruck && W.Dirty < TowPrice) { Hold = 0.f; return; } Choose(At, Say); Gets(W, Say);
	}
	template <class Say_> void Gets(const ChanceWorld& W, Say_&& Say) {
		switch (Who) {
		case EChance::LostPurse: if (Choice == 1) Give(EGain::Money, 12.f, Spot.Other, Say); else { if (!bWas) Give(EGain::Name, 1.f, Spot.At, Say); Give(EGain::ShowPatrols, 60.f, Spot.At, Say); } End(Say); return; // his name once a week
		case EChance::Stalled: if (Choice == 1) Give(EGain::FreeCar, 0.f, Spot.At, Say); else Give(EGain::ShowCalmest, -1.f, Spot.At, Say); End(Say); return; // the value -1: ask HotStreets::Calmest
		case EChance::BoothRings: { int K = Rng.Below(5); for (int Q = 0; Q < 5 && WordFacts[K] >= 0 && (W.Facts >> WordFacts[K] & 1u); ++Q) K = (K + 1) % 5; Give(EGain::Word, float(K), Spot.At, Say); End(Say); return; }
		case EChance::LostSailor: if (Choice == 0) { Left = 90.f; return; } Give(EGain::Money, 15.f, W.Actor, Say); if (Rng.Below(4) == 0) Give(EGain::Shout, 1.f, W.Actor, Say); End(Say); return;
		case EChance::WrongMan: if (bBack) { Give(EGain::Money, -float(std::min(BackPrice, std::max(0, W.Dirty))), Spot.At, Say); End(Say); return; } if (W.bSecondCoat) { Give(EGain::Money, 40.f, Spot.At, Say); BackDay = Night + 1; } else Choice = -1; End(Say); return; // without the good coat: NotHim
		case EChance::TowTruck: Give(EGain::Money, -float(TowPrice), Spot.At, Say); Give(EGain::CarBack, 0.f, Spot.At, Say); End(Say); return;
		case EChance::Headlines: Give(EGain::Paper, float(Rng.Below(int(std::size(HeadlineSays)))), Spot.At, Say); End(Say); return;
		default: End(Say); }
	}
	template <class Say_> void Runs(const ChanceWorld& W, Say_&& Say) { // what takes its time
		if (Who == EChance::Crate) { if (W.bTruck && W.Me.Dist(W.Truck) < 4.5f) { Give(EGain::Money, 15.f, W.Me, Say); End(Say); } else if (T > 60.f) End(Say); return; }
		if (Who == EChance::LostSailor) { if (W.Actor.Dist(Spot.Other) < 5.f) { Give(EGain::Secret, 0.f, W.Actor, Say); End(Say); } else if (T > Left || W.Me.Dist(W.Actor) > 30.f) End(Say); return; }
		End(Say);
	}
	template <class Say_> bool Towing(float, const ChanceWorld& W, Say_&& Say) { // his car in the yard of Low Tide: $20 by day at the gate, at night over the fence
		if (W.bDrives && W.Me.Dist(TowYard) < 8.f) { bTowed = false; return false; } const bool bNew = W.bUse && !bHeld; bHeld = W.bUse; if (!bNew || !W.bFoot || W.Me.Dist(TowPay) > Reach || !CityClock::Within(W.Hour, 7.f, 19.f) || W.Dirty < TowPrice) return false;
		bTowed = false; Who = EChance::TowTruck; Choice = 0; Give(EGain::Money, -float(TowPrice), TowPay, Say); Give(EGain::CarBack, 0.f, TowYard, Say); return true;
	}
};

// ---- the street that lives: Canal Street by the hotel, from six in the evening to one. Light and looks come in phase 5 ----
struct LiveStreet {
	static constexpr float X0 = -17.f, X1 = 42.f, Y0 = -20.2f, Y1 = 0.f, From = 18.f, To = 1.f; static constexpr int Usual = 24, Full = 30;
	static constexpr Pt Windows[] = {{-9.6f, -1.6f}, {-2.6f, -1.4f}, {17.6f, -1.5f}, {22.6f, -1.5f}, {31.4f, -1.5f}, {40.4f, -1.5f}, {-8.4f, -18.9f}, {3.4f, -18.9f}, {21.2f, -18.9f}, {33.4f, -18.9f}}; // where one stops before a lit window (EWant::Window)
	static constexpr Pt Doors[] = {{26.7f, -1.4f}, {37.7f, -1.2f}, {13.7f, -1.4f}}; // hotel, Comet, theater: there people come out
	static bool Lives(float Hour) { return CityClock::Within(Hour, From, To); }
	static bool In(Pt P) { return P.X > X0 && P.X < X1 && P.Y > Y0 && P.Y < Y1; }
	static int Most(float Hour, float Folk = 1.f) { return int(std::lround(float(Lives(Hour) ? Full : Usual) * Folk)); } // people in the whole city. Folk: BandRule::Folk of the street he is in
	static int Here(float Hour) { return Lives(Hour) ? Full / 2 : 0; }                     // so many of them belong to this street, in pairs
	static bool Belongs(int Number, float Hour) { return Number >= 0 && Number < Here(Hour); } static int PalOf(int Number) { return Number ^ 1; } // walkers by their number: 0 and 1 go together, 2 and 3, and so on
	struct Group { int Count = 0, Door = 0; };                                              // 2 to 4 people who come out of Doors[Door]
	// Between two moments of the same night: does a group come out. About every 70 seconds from the hotel or the Comet, every 18 seconds for a minute and a half when a film is over, a quarter before ten and before twelve
	static Group Out(uint32_t Seed, float Was, float Hour) {
		Group G; if (!Lives(Hour) || Hour <= Was || Hour - Was > 0.2f) return G; const auto Beat = [&](float Each) { return std::floor(Hour / Each) != std::floor(Was / Each); }; constexpr float Film = 18.f / 80.f, Night = 70.f / 80.f; const float Over = Hour >= 21.75f && Hour < 22.87f ? 21.75f : Hour >= 23.75f ? 23.75f : -1.f;
		if (Over > 0.f && Beat(Film)) { G.Door = 2; } else if (Beat(Night)) G.Door = int((Seed >> 3) + uint32_t(Hour / Night)) & 1; else return G; uint32_t X = Seed + uint32_t(Hour / Film) * 2654435761u; X ^= X >> 15; X *= 2246822519u; X ^= X >> 13; G.Count = 2 + int(X % 3u); return G;
	}
};

} // namespace nr
