// Night Deposit core: the stores he can look at by day and rob by night, the small robberies under somebody's eyes, buyers with tastes and bribes in the street (Docs/PHASE4_STEP3.md, sections 3, 4 and 6).
//   StoreBook B;            what he has done to whom, what he keeps, what he owns of the spy's tools. The save keeps it
//   B.Door(Store, night)    may he break in, and what the door says      BreakIn I; I.Begin(Store, ...); I.Step(feed, say)     the break-in itself
//   SmallPays(...)          what a small robbery brings                  Sell(...), BribeBeat(...)                              buyers, bribes
// The world is handed in: no streets, no map, no people in here. Places robbed are counted by the number of their EScore, stores by that of their EStore
#pragma once
#include "NRDay.h"
#include "NRStreets.h"
#include <iterator>

namespace nr {

enum class EHouse : uint8_t { Moreau, Hardware, Coats, Radio, Salvage, GunSeller, Count };   // rows of Stores[]
enum class ERobbed : uint8_t { Cafe, Hotel, News, Truck, NewsEast, TicketBox, Hardware, Coats, Radio, Salvage, Count, None = 255 }; // the numbers of EScore, the last six are the new names of step 3
constexpr int RobbedCount = int(ERobbed::Count), SmallCount = 6;                            // below SmallCount under somebody's eyes, from there on a break-in
enum EKit : uint32_t { KitCamera = 1, KitTap = 2, KitPicks = 4, KitCutter = 8, KitScope = 16 };  // the order of the save line "kit"
struct KitGoods { const char* Name; const char* Plus; const char* Minus; int Price; EHouse From; }; // clean money, no rank. None is needed anywhere
constexpr KitGoods KitTable[] = {{"Camera", "Pictures for the board", "Noticed in a shop", 60, EHouse::Radio}, {"Telephone tap", "Hear their line", "Four nights, then gone", 90, EHouse::Radio}, {"Lock picks", "Doors open twice as fast", "", 70, EHouse::Hardware}, {"Glass cutter", "A window without a sound", "", 60, EHouse::Hardware}, {"Stethoscope", "A wider mark on the dial", "", 80, EHouse::Radio}};
constexpr int KitCount = int(std::size(KitTable));

// ---- the stores ----
enum class EWake : uint8_t { Nobody, Upstairs, WindowOver, Bell, Dog };                      // who hears him at night
struct Haul { Pt Stand; const char* Name; int Worth, Scrap; bool bHeavy; };                   // one piece: where he stands to take it, what it is worth. bHeavy: a load for two arms, it counts when it lies in the car
struct StoreDef {
	const char* Name; int Store; ERobbed Score; Pt House, Front, Back, BackFace; float Open, Shut; // Store: number of its EStore. Front: where he stands at the counter. Back: where he stands at the door he breaks
	const char* Keeper; int Customers; const char* Sells; const char* DaySays; const char* NightSays; const char* AtDoor; uint32_t Dresses; // Dresses: bits of EDress. AtDoor: what he knows after he has looked round by day
	EWake Wake; int Noises; float Call, EarAt; const char* WakeSays; uint32_t Spares; // Noises: the lamp goes on at this one. Call: seconds from then to the telephone, or from the open door to the bell, or from the bark to the man. EarAt: how far the ear is from the floor. Spares: the tool that makes the first noise free
	float Room[4]; Haul Goods[4];                                            // Room: x0, y0, x1, y1 of the room he walks into, all 0: he reaches in from the door, or it is a yard
	int Value() const { int N = 0; for (const Haul& H : Goods) N += H.Worth; return N; } int Scrap() const { int N = 0; for (const Haul& H : Goods) N += H.Scrap; return N; } int Pieces() const { int N = 0; for (const Haul& H : Goods) N += H.Worth > 0; return N; }
	bool bRoom() const { return Room[2] > Room[0]; }
};
constexpr StoreDef Stores[] = {
	{"Moreau's Loans", 0, ERobbed::None, {0.f, -0.3f}, {2.2f, -1.3f}, {2.75f, 12.f}, {0.f, -1.f}, 8.f, 20.f, "Moreau", 3, "Loans on anything", "Look round. Look well.", "", "", 0, EWake::Nobody, 0, 0.f, 0.f, "", 0, {}, {}},
	{"Canal Hardware", 4, ERobbed::Hardware, {-68.94f, -20.2f}, {-66.54f, -19.4f}, {-66.5f, -33.2f}, {0.f, 1.f}, 8.f, 18.f, "the keeper", 1, "Sights, grips, drill, picks, glass cutter", "Need a hand, or just looking?", "Shut. He sleeps upstairs.", "A till and three boxes. He sleeps right above.", 0, EWake::Upstairs, 3, 15.f, 4.f, "A lamp upstairs", 0, {-73.63f, -27.6f, -64.25f, -20.5f},
		{{{-68.79f, -24.8f}, "the till", 60, 0, false}, {{-70.56f, -24.8f}, "a box of brass", 20, 0, false}, {{-71.08f, -24.8f}, "a box of bits", 20, 1, false}, {{-71.64f, -24.8f}, "a box of steel", 20, 1, false}}},
	{"Ackerly, Coats and Furs", 7, ERobbed::Coats, {24.f, -20.2f}, {26.4f, -19.2f}, {26.4f, -33.2f}, {0.f, 1.f}, 9.f, 19.f, "Mrs. Ackerly", 2, "Coats and work clothes", "We have your size. We have everybody's size.", "Shut. Her window is over the door.", "Four furs. Her window is right over the back door.", 1u << 5 | 1u << 3 | 1u << 1, EWake::WindowOver, 2, 12.f, 3.5f, "A light over the door", KitCutter, {21.8f, -27.2f, 30.2f, -20.5f},
		{{{29.5f, -24.75f}, "a mink", 60, 0, false}, {{29.5f, -25.f}, "a fox collar", 60, 0, false}, {{29.5f, -25.65f}, "a long mink", 60, 0, false}, {{29.5f, -26.3f}, "a silver fox", 60, 0, false}}},
	{"Halloran Radio and Camera", 8, ERobbed::Radio, {26.f, 48.24f}, {28.4f, 49.4f}, {28.4f, 35.2f}, {0.f, 1.f}, 9.f, 19.f, "Halloran", 1, "Camera, telephone tap, stethoscope", "Hear that? No hum at all.", "Shut. There is a bell wire left of the door.", "Four sets at the back. A bell, and its wire left of the door.", 1u << 2, EWake::Bell, 0, 25.f, 0.f, "The bell rings", 0, {},
		{{{28.4f, 35.6f}, "a table radio", 50, 0, true}, {{28.4f, 35.6f}, "a table radio", 50, 0, true}, {{28.4f, 35.6f}, "a walnut set", 50, 0, true}, {{28.4f, 35.6f}, "a walnut set", 50, 0, true}}},
	{"Low Tide Salvage", 6, ERobbed::Salvage, {62.94f, -44.32f}, {61.9f, -41.32f}, {69.f, -36.4f}, {0.f, -1.f}, 7.f, 19.f, "the salvage man", 0, "Car parts, vests, plates", "If it floats or rolls, I have it.", "Shut. Something breathes behind the gate.", "Good brass in the yard. The dog likes sausage.", 0, EWake::Dog, 0, 12.f, 0.f, "The dog barks", 0, {},
		{{{69.f, -36.4f}, "a brass lamp", 25, 0, false}, {{69.f, -36.4f}, "a coil of copper", 25, 1, false}, {{69.f, -36.4f}, "a ship's bell", 25, 1, false}, {{69.f, -36.4f}, "a good starter", 25, 1, false}}},
	{"The gun seller", 5, ERobbed::None, {-64.94f, -56.44f}, {-64.94f, -55.5f}, {-64.94f, -55.5f}, {0.f, -1.f}, 21.f, 5.f, "a man with a lantern", 0, "Guns, barrels, magazines, one uniform", "Quick, before the lantern goes out.", "Put that thought away. I know all four of you.", "", 1u << 4, EWake::Nobody, 0, 0.f, 0.f, "", 0, {}, {}}};
static_assert(std::size(Stores) == size_t(EHouse::Count));
constexpr const StoreDef& StoreOf(EHouse H) { return Stores[H < EHouse::Count ? size_t(H) : 0]; }
constexpr EHouse HouseOf(ERobbed R) { for (int K = 0; K < int(EHouse::Count); ++K) if (R != ERobbed::None && Stores[K].Score == R) return EHouse(K); return EHouse::Count; }
constexpr int SausagePrice = 2; constexpr Pt SausageAt{37.7f, -1.2f}; constexpr Pt DogAt{71.5f, -36.5f}; // bought at the Comet; where the dog lies

// ---- the small robberies under somebody's eyes ----
struct SmallDef { const char* Name; const char* Idea; Pt At; float Need; int Pay; EHeat Unseen, SeenAs; int Back[3]; float From, To; }; // Back: percent of the pay one, two, three nights after the last time. From, To: when somebody is there
constexpr SmallDef Smalls[SmallCount] = {
	{"Comet, till", "Empty the till while the waitress is at the urn. Stop when she turns round.", {36.5f, 2.3f}, 6.f, 55, EHeat::Small, EHeat::SmallSeen, {60, 80, 100}, 20.f, 5.f},
	{"Hotel Lantern, desk", "Ring the desk from the phone booth. The clerk goes looking for the guest.", {30.1f, 2.2f}, 12.f, 90, EHeat::Small, EHeat::SmallSeen, {60, 80, 100}, 20.f, 5.f},
	{"Corner newsstand", "Take the money box while he serves somebody else.", {21.6f, -18.7f}, 5.f, 30, EHeat::News, EHeat::NewsSeen, {60, 80, 100}, 20.f, 1.f},
	{"Delivery truck", "Follow the truck. When it stops, the back is open until the driver returns. Or take the truck.", {23.6f, 18.9f}, 9.f, 120, EHeat::Small, EHeat::TruckSeen, {30, 60, 100}, 20.f, 5.f},
	{"Newsstand on the square", "Take the money box while he serves somebody else.", {66.34f, -32.f}, 5.f, 30, EHeat::News, EHeat::NewsSeen, {60, 80, 100}, 20.f, 1.f},
	{"Movie theater, ticket box", "After a show begins she counts with her back to the street. Twice, and not for long.", {13.7f, -1.2f}, 7.f, 70, EHeat::Small, EHeat::SmallSeen, {60, 80, 100}, 18.f, 24.f}};
constexpr int TruckHomePay = 150; constexpr float LoudPace = 1.4f, PryBoards = 5.f; // driven home; with mask and gun so much quicker; a shut newsstand is pried open first and holds half
constexpr int BackBreak[] = {0, 20, 40, 70, 100}; // percent of a store's value one to five nights after the last time
constexpr bool IsTruck(int R) { return R == int(ERobbed::Truck); }
constexpr bool NightHours(float Hour) { return Hour >= 20.f || Hour < 5.f; }

enum class EStock : uint8_t { Jewels, Silver, Furs, Sets, Count };
constexpr const char* StockNames[] = {"jewels", "silver", "furs", "radio sets"};
enum class EDoor : uint8_t { Opens, NotAtNight, EnoughTonight, Empty, Hunted, Never, Count };   // why a back door stays shut
constexpr const char* DoorSays[] = {"", "Come back when it is dark.", "Enough for one night. They are awake.", "You were here last night. The shelves are bare.", "Not with them behind you.", "Put that thought away. I know all four of you."};
static_assert(std::size(DoorSays) == size_t(EDoor::Count) && std::size(StockNames) == size_t(EStock::Count));

struct StoreBook {
	static constexpr int Never = -99, WatchNights = 2, RefuseDays = 3, DearDays = 3, MostKept = 6, KeepEach = 3, Everybody = 15;
	int Night[RobbedCount] = {Never, Never, Never, Never, Never, Never, Never, Never, Never, Never}; // when it was robbed last, NightOf()
	int ShutBy[RobbedCount] = {};   // below SmallCount: the last night in which they look twice as well. From there on: day * 16 + coat, until when the keeper serves nobody in that coat
	int Stock[int(EStock::Count)] = {}, BuyerDay[3] = {Never, Never, Never}, BuyerLast = -1, Bribes = 0, BribeNight = Never; uint32_t Kit = 0, Looked = 0; // Stock: bags he keeps for somebody. Looked: bits of EHouse, he knows what is there and it stands on the map

	int Since(int R, int N) const { return R < 0 || R >= RobbedCount ? 99 : std::max(0, N - Night[R]); }
	float Full(int R, int N) const { // how much is there again, 0 to 1
		const int S = Since(R, N); if (S == 0) return 0.f; if (R < SmallCount) return float(Smalls[R].Back[std::min(S, 3) - 1]) * 0.01f; return float(BackBreak[std::min(S, 5) - 1]) * 0.01f;
	}
	void Look(EHouse H) { Looked |= 1u << int(H); } bool Knows(EHouse H) const { return Looked >> int(H) & 1u; }
	// ---- by night
	bool BrokeIn(int N) const { for (int R = SmallCount; R < RobbedCount; ++R) if (Night[R] == N) return true; return false; } // one a night, for all four together
	EDoor Door(EHouse H, int Day, float Hour, bool bHunted = false) const {
		const int R = int(StoreOf(H).Score), N = NightOf(Day, Hour); if (R >= RobbedCount) return EDoor::Never; if (bHunted) return EDoor::Hunted; if (!NightHours(Hour)) return EDoor::NotAtNight; if (BrokeIn(N)) return EDoor::EnoughTonight; return Full(R, N) > 0.f ? EDoor::Opens : EDoor::Empty;
	}
	void Took(int R, int N) { if (R >= 0 && R < RobbedCount) Night[R] = N; } // from the first piece or the first dollar on
	void Caught(int R, int N, int Coat, bool bMasked) { if (R < 0 || R >= RobbedCount) return; if (R < SmallCount) ShutBy[R] = N + WatchNights; else if (!bMasked && Coat >= 0 && Coat < Everybody) ShutBy[R] = (N + 1 + RefuseDays) * 16 + Coat; } // somebody of the place has seen him
	bool Sharp(int R, int N) const { return R >= 0 && R < SmallCount && ShutBy[R] >= N && ShutBy[R] > 0; } // they look away half as long
	float AwayFor(int R, int N, float Usual) const { return Sharp(R, N) ? Usual * 0.5f : Usual; }
	// ---- by day
	bool Open(EHouse H, int Day, float Hour) const { const StoreDef& S = StoreOf(H); if (!CityClock::Within(Hour, S.Open, S.Shut)) return false; const int R = int(S.Score); return R >= RobbedCount || Day != Night[R] + 1; } // the day after a break-in it stays shut
	bool Dear(EHouse H, int Day) const { const int R = int(StoreOf(H).Score); return R < RobbedCount && Day > Night[R] + 1 && Day <= Night[R] + 1 + DearDays; } // then three days of ten percent more
	int Price(EHouse H, int Day, int Usual) const { return Dear(H, Day) ? (Usual * 11 + 9) / 10 : Usual; }
	bool Serves(EHouse H, int Day, int Coat) const { const int R = int(StoreOf(H).Score); return R >= RobbedCount || ShutBy[R] % 16 != Coat || ShutBy[R] / 16 < Day || ShutBy[R] <= 0; }
	// ---- bags for somebody
	int Kept() const { int N = 0; for (int V : Stock) N += V; return N; }
	int Keep(EStock What, int Bags) { if (What >= EStock::Count) return 0; const int N = std::clamp(std::min(Bags, KeepEach), 0, std::max(0, MostKept - Kept())); Stock[size_t(What)] += N; return N; } // after a job: how many he may put aside, one kind, at most three
	void Mend(int Day) { for (int& V : Night) V = std::clamp(V, int(Never), Day); for (int R = 0; R < RobbedCount; ++R) ShutBy[R] = std::clamp(ShutBy[R], 0, R < SmallCount ? Day + 9 : (Day + 9) * 16); for (int& V : Stock) V = std::clamp(V, 0, int(MostKept)); for (int& V : BuyerDay) V = std::clamp(V, int(Never), Day); BuyerLast = std::clamp(BuyerLast, -1, int(EStock::Count) - 1); Bribes = std::clamp(Bribes, 0, 2); BribeNight = std::clamp(BribeNight, int(Never), Day); Kit &= (1u << KitCount) - 1u; } // after a save was read
};

// What a small robbery brings when all of it is taken. Order: ScoreShare of this night, break-ins do not count in that row (Drive::StreetShare). bPried: a newsstand with its boards down. bHome: the whole truck
inline bool SmallOpen(int R, EBand Here, float Hour) { if (R < 0 || R >= SmallCount || !NightHours(Hour) || (Here == EBand::Boiling && !IsTruck(R))) return false; const bool bNews = R == int(ERobbed::News) || R == int(ERobbed::NewsEast); return bNews || CityClock::Within(Hour, Smalls[R].From, Smalls[R].To); }
inline int SmallPays(const StoreBook& B, int R, int N, EBand Here, float Order, bool bPried = false, bool bHome = false) {
	if (R < 0 || R >= SmallCount || Here >= EBand::Count) return 0; const BandRule& Q = BandRules[size_t(Here)]; return int(std::lround(float(IsTruck(R) && bHome ? TruckHomePay : Smalls[R].Pay) * B.Full(R, N) * (IsTruck(R) ? Q.TruckPay : Q.SmallPay) * Order * (bPried ? 0.5f : 1.f)));
}
inline EHeat SmallHeat(int R, bool bSeen, bool bLoud) { return bLoud ? EHeat::SmallLoud : R < 0 || R >= SmallCount ? EHeat::Small : bSeen ? Smalls[R].SeenAs : Smalls[R].Unseen; }
// ---- whose eyes: what the clock decides. Seed: of the night
inline bool NewsmanThere(float Hour) { return CityClock::Within(Hour, 6.f, 1.f); }
inline int CometGuests(uint32_t Seed, float Hour) { return CityClock::Within(Hour, 20.f, 2.f) ? 1 + int((Seed ^ Seed >> 7) % 3u) : 0; }
inline bool LobbyGuest(float Hour) { return CityClock::Within(Hour, 20.f, 1.f); }
constexpr float GuestLooksUp = 4.f; // so long he may stand at the till before a guest looks up
inline float ClerkLetsRing(const StoreBook& B, int N) { const int S = B.Since(int(ERobbed::Hotel), N); return S > 0 && S < 5 ? 6.f : 0.f; } // robbed once in the last nights he takes his time
constexpr float ShowAt[] = {20.f, 22.f}, HourLong = 80.f; // an hour of the night is 80 seconds of play
constexpr float CountsAt = 40.f / HourLong, CountsFor = 20.f / HourLong; // the cashier has her back to the street: twice a night, 40 s after a show begins, for 20 s
inline bool CashierCounts(float Hour, bool bSharp) { for (float S : ShowAt) if (Hour >= S + CountsAt && Hour < S + CountsAt + CountsFor * (bSharp ? 0.5f : 1.f)) return true; return false; }
constexpr int TicketQueue(float Hour) { for (float S : ShowAt) if (Hour >= S - 0.6f && Hour < S + 0.1f) return Hour < S - 0.4f ? 1 : Hour < S - 0.2f ? 2 : 3; return 0; }

// ---- a break-in. Everything about the world comes in with BreakFeed, everything that happens goes out through Say(EBreak, place, value)
enum class EBreak : uint8_t { Starts, DoorPried, GoodsTaken, InArms, InCar, LampUpstairs, DogHears, DogBarks, BellRings, WireCut, Calls, Over, Count }; // GoodsTaken: Value dollars. Calls: Report(1) at the place. Over: Value dollars in all
struct BreakFeed {
	float Dt = 0.f; Pt Me; float Speed = 0.f; bool bUse = false, bQuiet = false; // bUse: E is held. bQuiet: he crouches or goes on tiptoe
	bool bSeen = false, bCar = false; Pt Car;                                    // bSeen: somebody has him in plain sight in there, through the window or at the door. bCar: a car of his stands there with room in it
	bool bSausage = false; Pt Dog = DogAt; bool bMasked = false; int Coat = 0;   // bSausage: he throws it now
};
class BreakIn { // the store room or the yard from the door he forces to the last piece. He may go at any time
public:
	static constexpr float DoorTime = 6.f, PickTime = 3.f, DoorSound = 6.f, PickSound = 3.f, PieceTime = 4.f, PieceSound = 5.f, RunSound = 7.f, RunSpeed = 3.4f, RunEvery = 2.f, WireTime = 3.f; // seconds of holding E, metres one hears it
	static constexpr float Reach = 1.6f, CarReach = 3.f, CarFar = 12.f, Away = 16.f, DogRun = 10.f, DogWalk = 3.f, DogBusy = 40.f, DogSure = 1.f, DogThrow = 12.f; // CarFar: from the door to his car. Away: so far off it is over. DogSure: seconds of steps until he barks
	static constexpr int Wire = 4, Door = 5;     // places in Begun after the four pieces
	EHouse House = EHouse::Count; bool bOn = false, bOpen = false, bSeen = false, bWire = false, bAwake = false, bCalled = false, bSpared = false; uint32_t Kit = 0, Left = 0; // bOpen: the door. bWire: cut. Left: pieces, as bits
	float Share = 1.f, Begun[6] = {}, ToCall = -1.f, Busy = 0.f, Heard = 0.f, NextRun = 0.f; int At = -1, Noise = 0, Took = 0, Dollars = 0, Scrap = 0, Arms = -1; // At: what he works on. ToCall: seconds until somebody telephones, -1 nobody thinks of it. Arms: the piece in his arms

	const StoreDef& Def() const { return StoreOf(House); }
	Pt WireAt() const { const StoreDef& D = Def(); return {D.Back.X - D.BackFace.Y * 1.1f, D.Back.Y + D.BackFace.X * 1.1f}; } // left of the door
	float Need(int What) const { return What == Door ? (Kit & KitPicks ? PickTime : DoorTime) : What == Wire ? WireTime : PieceTime; }
	float Ring() const { return At < 0 ? 0.f : std::min(1.f, Begun[At] / Need(At)); } // the circle on the screen
	bool Slow() const { return Arms >= 0; }      // he carries: the pace of EWant::Carry
	EHeat HeatNow() const { const bool bYard = House == EHouse::Salvage; return bSeen ? (bYard ? EHeat::YardSeen : EHeat::BreakSeen) : bYard ? EHeat::Yard : EHeat::Break; } // for HotStreets::Add when it is over, if Took > 0 or bSeen
	int WorthOf(int K) const { return std::max(1, int(std::lround(float(Def().Goods[K].Worth) * Share))); }
	float FarFrom(Pt P) const { // metres to the door, the room or the nearest piece
		const StoreDef& D = Def(); float V = P.Dist(D.Back); if (!bOpen) return V; if (D.bRoom()) V = std::min(V, std::hypot(std::max({0.f, D.Room[0] - P.X, P.X - D.Room[2]}), std::max({0.f, D.Room[1] - P.Y, P.Y - D.Room[3]}))); for (const Haul& H : D.Goods) if (H.Worth > 0) V = std::min(V, P.Dist(H.Stand)); return V;
	}
	bool CarReady(const BreakFeed& F) const { return F.bCar && F.Car.Dist(Def().Back) < CarFar; }
	bool NeedsCar(const BreakFeed& F) const { return bOn && bOpen && House == EHouse::Radio && Arms < 0 && Left && !CarReady(F); } // the line then: NeedsCarSays
	static constexpr const char* NeedsCarSays = "They are heavy. Bring a car to the alley.";
	int Target(const BreakFeed& F) const { // what E does here: 0 to 3 a piece, Wire, Door, 6 into the car, -1 nothing. While this is not -1 the key belongs to the break-in
		if (!bOn) return -1; const StoreDef& D = Def(); if (Arms >= 0) return F.bCar && F.Me.Dist(F.Car) < CarReach ? 6 : -1; int K = -1; float Best = Reach; const auto Near = [&](Pt P, int What) { if (const float V = F.Me.Dist(P); V < Best) { Best = V; K = What; } };
		if (!bOpen) Near(D.Back, Door); else for (int Q = 0; Q < 4; ++Q) if ((Left >> Q & 1u) && (!D.Goods[Q].bHeavy || CarReady(F))) Near(D.Goods[Q].Stand, Q);
		if (D.Wake == EWake::Bell && !bWire && !bCalled) Near(WireAt(), Wire); return K;
	}
	// Ask StoreBook::Door first. Full: StoreBook::Full of this night. Here: the band of the street. Tools: StoreBook::Kit
	bool Begin(EHouse H, float Full, EBand Here, uint32_t Tools) { if (bOn || StoreOf(H).Score == ERobbed::None || !(Full > 0.f) || Here >= EBand::Count) return false; *this = BreakIn(); House = H; bOn = true; Share = Full * BandRules[size_t(Here)].BreakPay; Kit = Tools; Left = (1u << Def().Pieces()) - 1u; return true; }
	template <class Say_> void Step(const BreakFeed& F, StoreBook& B, int Night, Say_&& Say) {
		if (!bOn || !(F.Dt > 0.f)) return; const StoreDef& D = Def(); const float Far = FarFrom(F.Me); if (Far > Away) { Stop(Say); return; }
		const int What = F.bUse ? Target(F) : -1; if (F.bSeen && Far < 3.f && (bOpen || What >= 0)) Sight(F, B, Night);
		if (bOpen) { if (D.Wake == EWake::Dog) Listens(F, Far, Say); else if (Far < 1.f && F.Speed > RunSpeed && (NextRun -= F.Dt) <= 0.f) { NextRun = RunEvery; Sound(RunSound, Say); }
			if (ToCall > 0.f && !bCalled && (ToCall -= F.Dt) <= 0.f) { bCalled = true; if (D.Wake == EWake::Bell) Say(EBreak::BellRings, D.Back, 0.f); if (D.Wake == EWake::Dog && Far < 3.f) Sight(F, B, Night); Say(EBreak::Calls, D.Back, 1.f); } }
		At = What >= 0 && What <= Door ? What : -1; if (What == 6) { const int K = Arms; Arms = -1; Say(EBreak::InCar, F.Car, float(K)); Gain(K, F.Me, B, Night, Say); return; } if (At < 0) return;
		float& T = Begun[At]; if (At == Door && T == 0.f) Say(EBreak::Starts, D.Back, 0.f); T += F.Dt; if (T < Need(At)) return; const int K = At; At = -1;
		if (K == Door) { const float Loud = Kit & KitPicks ? PickSound : DoorSound; bOpen = true; Say(EBreak::DoorPried, D.Back, Loud); if (D.Wake == EWake::Bell && !bWire) ToCall = D.Call; Sound(Loud, Say); return; }
		if (K == Wire) { bWire = true; ToCall = -1.f; Say(EBreak::WireCut, WireAt(), 0.f); return; }
		Left &= ~(1u << K); Sound(PieceSound, Say); if (D.Wake == EWake::Dog && !F.bQuiet && !bAwake && Busy <= 0.f && F.Me.Dist(F.Dog) < DogWalk) { if (++Noise < 2) Say(EBreak::DogHears, F.Dog, 1.f); else Bark(F, Say); } /* brass rings: the second piece taken standing upright wakes the dog */ if (D.Goods[K].bHeavy) { Arms = K; Say(EBreak::InArms, F.Me, float(K)); } else Gain(K, F.Me, B, Night, Say);
	}
	template <class Say_> void Stop(Say_&& Say) { if (!bOn) return; bOn = false; At = Arms = -1; Say(EBreak::Over, Def().Back, float(Dollars)); } // he has gone. Call it too at an arrest, in the morning and when a hunt begins
private:
	void Sight(const BreakFeed& F, StoreBook& B, int Night) { if (bSeen) return; bSeen = true; B.Caught(int(Def().Score), Night, F.Coat, F.bMasked); }
	template <class Say_> void Gain(int K, Pt P, StoreBook& B, int Night, Say_&& Say) { const int N = WorthOf(K); ++Took; Dollars += N; if (Share >= 0.35f) Scrap += Def().Goods[K].Scrap; B.Took(int(Def().Score), Night); Say(EBreak::GoodsTaken, P, float(N)); } // robbed from the first piece on
	template <class Say_> void Sound(float Loud, Say_&& Say) { const StoreDef& D = Def(); if (D.Noises <= 0 || bAwake || Loud <= D.EarAt) return; if ((Kit & D.Spares) && !bSpared) { bSpared = true; return; } if (++Noise < D.Noises) return; bAwake = true; ToCall = D.Call; Say(EBreak::LampUpstairs, D.Back, D.Call); }
	template <class Say_> void Listens(const BreakFeed& F, float Far, Say_&& Say) {
		Busy = std::max(0.f, Busy - F.Dt); if (F.bSausage && !bAwake && F.Me.Dist(F.Dog) < DogThrow) { Busy = DogBusy; Heard = 0.f; } if (bAwake || Busy > 0.f || Far > DogRun) return; const float V = F.Me.Dist(F.Dog); const bool bHears = (F.Speed > RunSpeed && V < DogRun) || (!F.bQuiet && F.Speed > 0.3f && V < DogWalk);
		if (!bHears) { Heard = std::max(0.f, Heard - F.Dt * 0.5f); return; } if (Heard == 0.f) Say(EBreak::DogHears, F.Dog, 0.f); Heard += F.Dt; if (Heard >= DogSure) Bark(F, Say);
	}
	template <class Say_> void Bark(const BreakFeed& F, Say_&& Say) { bAwake = true; ToCall = Def().Call; Say(EBreak::DogBarks, F.Dog, ToCall); }
};
inline float OfficerComes(EBand Here, float Chance) { const float A = Here < EBand::Count ? BandRules[size_t(Here)].Answer : 0.f; return A > 0.f ? A : 25.f + 15.f * std::clamp(Chance, 0.f, 1.f); } // seconds after a call until the nearest beat officer is there. Chance 0 to 1

// ---- buyers with tastes ----
struct BuyerDef { const char* Name; Pt At; float From, To; int Over[int(EStock::Count)]; const char* Says; const char* No; }; // Over: percent over the table price, 0 not for him
constexpr BuyerDef Buyers[] = {
	{"Mrs. Pell", {69.54f, -24.2f}, 14.f, 17.f, {30, 0, 0, 0}, "Hold it to the light. Yes. That one remembers me.", "Not that. I only wear what glitters."},
	{"Captain Rourke", {-99.3f, -16.f}, 21.f, 24.f, {0, 30, 0, 20}, "Silver does not rust. Put it under the nets.", "No furs, no stones. They smell wet, or they sink."},
	{"Otto", {13.7f, 13.4f}, 16.f, 19.f, {0, 0, 30, 0}, "Second act, the countess. She will weep in it.", "Costumes, my friend. Bring me something with a collar."}};
constexpr int BuyerCount = int(std::size(Buyers)), BuyerRest = 3, BuyerMost = 3, OttoAgain = 10; // days between two visits, bags at a time, percent when Otto gets what was bought last
enum class ESale : uint8_t { Sold, NotHere, NotAgain, NotHisTaste, Nothing, TooHot, Uniform, Count };
constexpr const char* SaleSays[] = {"", "Nobody is here at this hour.", "Enough for now. Ask me in three days.", "", "Your hands are empty.", "Too many policemen on the square today.", "I do not buy from a uniform."}; // NotHisTaste: BuyerDef::No
static_assert(std::size(SaleSays) == size_t(ESale::Count));
struct Sale { ESale How = ESale::NotHere; int Bags = 0, Dollars = 0; };
inline Sale SellTo(StoreBook& B, int Who, EStock What, int Bags, int Day, float Hour, int TablePrice, EBand Here, bool bUniform) { // dirty money. TablePrice: of one bag at home
	Sale S; if (Who < 0 || Who >= BuyerCount || !CityClock::Within(Hour, Buyers[Who].From, Buyers[Who].To)) return S; if (Day - B.BuyerDay[Who] < BuyerRest) { S.How = ESale::NotAgain; return S; } if (Who == 0 && (Here >= EBand::Hot || bUniform)) { S.How = bUniform ? ESale::Uniform : ESale::TooHot; return S; }
	if (What >= EStock::Count || Buyers[Who].Over[size_t(What)] == 0) { S.How = ESale::NotHisTaste; return S; } S.Bags = std::min({Bags, B.Stock[size_t(What)], BuyerMost}); if (S.Bags <= 0 || TablePrice <= 0) { S.Bags = 0; S.How = ESale::Nothing; return S; }
	const int Over = Who == 2 && B.BuyerLast == int(What) ? OttoAgain : Buyers[Who].Over[size_t(What)]; S.How = ESale::Sold; S.Dollars = (S.Bags * TablePrice * (100 + Over) + 50) / 100; B.Stock[size_t(What)] -= S.Bags; B.BuyerDay[Who] = Day; B.BuyerLast = int(What); return S;
}

// ---- bribes in the street, face to face, dirty money. None of them ever in a job ----
enum class EPalm : uint8_t { Taken, Refused, NotNow, TooPoor, Count }; // Refused: the money is gone and it is heat 2
constexpr int BeatPrices[] = {30, 60, 120}, HonestMen[] = {1, 4}; constexpr float BribeReach = 3.f; // BeatMan::Man of the two who never take money
constexpr const char* HonestMarks[] = {"a moustache", "glasses"};
constexpr bool Honest(int Man) { return Man == HonestMen[0] || Man == HonestMen[1]; }
inline int BeatPrice(const StoreBook& B, int Night) { int T = std::clamp(B.Bribes, 0, 2); if (B.BribeNight > StoreBook::Never) T = std::max(0, T - std::max(0, Night - B.BribeNight) / 3); return BeatPrices[T]; } // half as much for every three nights without
inline EPalm BribeBeat(StoreBook& B, int Man, int Heat, bool bGun, float Far, int Dirty, int Night, int& Pays) { // Taken: nobody has seen him, HotStreets::ForgetCoat, heat 0
	Pays = 0; if (Heat != 1 || bGun || Far > BribeReach || Man < 0) return EPalm::NotNow; const int P = BeatPrice(B, Night); if (Dirty < P) return EPalm::TooPoor; if (Honest(Man)) { Pays = std::min(P, BeatPrices[0]); return EPalm::Refused; } Pays = P; int T = 0; while (BeatPrices[T] < P) ++T; B.Bribes = std::min(2, T + 1); B.BribeNight = Night; return EPalm::Taken;
}
struct PalmDef { const char* Name; Pt At; float From, To; int Price; const char* Says; const char* Gives; const char* Free; }; // the other three. Gives: what happens. Free: the way without money
constexpr PalmDef Palms[] = {
	{"The night clerk", {30.1f, 2.2f}, 20.f, 24.f, 25, "I hear the bank sends a boy with a bag.", "The night the cash comes", "Free: a tap on their line"},
	{"The salvage man", {61.9f, -41.32f}, 7.f, 19.f, 40, "New numbers by tomorrow. I never saw it.", "New plates, the car is forgotten", "Free: two nights without the car"},
	{"The sergeant at the call box", {41.4f, -18.2f}, 23.f, 24.f, 75, "My men could use a walk somewhere else.", "The hottest street cools by half", "Free: wait two nights"}}; // Clerk: fact 5. Salvage man: HotStreets::ForgetCar and Drive::NewPlates at the next five o'clock. Sergeant: HotStreets::Ease(Hottest(), SergeantEase)
constexpr float SergeantEase = 50.f;
inline bool PalmOpen(int K, float Hour, bool bJob, int Heat) { return K >= 0 && K < int(std::size(Palms)) && !bJob && Heat == 0 && CityClock::Within(Hour, Palms[K].From, Palms[K].To); }

} // namespace nr
