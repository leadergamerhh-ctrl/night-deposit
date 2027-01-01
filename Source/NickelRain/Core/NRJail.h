// Night Deposit core: what an arrest costs and how he gets out again (Docs/PHASE4_STEP4.md, sections 4, 6 and 9). Plain numbers: it knows no world and no Career, it takes and gives dollars.
//   the handcuffs: Stay S = Book.Arrest(Facts), then save;  the bunk: Book.Leave(EOut::Served, Night);  the bars or the front door: if (Book.Pay(Clean, Dirty, true)) Book.Leave(EOut::Bail, Night)
//   seven every morning: if (Book.Dawn()) his last night is over, and Leave(EOut::Served, Night) as soon as nobody is after a partner.  With partners outside call Crew4::Out instead of Leave (NRPartner.h)
// There is always a way out: Served works on every night, with every save, for nothing. Nobody earns by an arrest: no way out ever gives a dollar, and name only for breaking out, once in five nights.
#pragma once
#include "NRCell.h"
#include <algorithm>
#include <cstdint>
#include <string>

namespace nr {

enum class EJail : uint8_t { Free, Inside };
enum class EOut : uint8_t { None, Served, Bail, Window, Chain, Count };
struct JailTune { // every number of section 4
	static constexpr int BailBase = 60, BailEach = 50, BailMost = 3, BailGun = 30, TipPrice = 40, NameFirst = 8, NameLater = 2, NameEvery = 5, JobsEach = 4, MostRecord = 4, MostLeft = 3, CoatNights = 3, ChainHeat = 2; // BailMost: so many arrests on record make it dearer. NameEvery: nights. JobsEach: so many jobs take one off the record
	static constexpr float Evening = 21.f, Midnight = 24.f, Breakfast = 6.f, Morning = 7.f; // hours
	static constexpr int Nights(int Record) { return Record <= 0 ? 1 : Record == 1 ? 2 : 3; }
	static constexpr int Bail(int Record, bool bGun) { return BailBase + BailEach * (Record < 0 ? 0 : Record > BailMost ? BailMost : Record) + (bGun ? BailGun : 0); }
	static constexpr int InDirty(int Clean) { return (Clean * 3 + 1) / 2; } // the lawyer: three dirty dollars for two, rounded up
};
struct OutDef { const char* Name; const char* Text; }; // Text: one line on the screen when he is out
constexpr OutDef Outs[] = {{"", ""}, {"Served", "Out by the front door. Nobody is looking for you."}, {"Bail", "Paid. Tolliver says you were never here."}, {"The window", "Out. They know your coat for three nights."}, {"The chain", "Out. And so is the window."}};
static_assert(sizeof(Outs) / sizeof(Outs[0]) == size_t(EOut::Count));
constexpr Pt StationFront{45.2f, -44.3f}, StationWindows[3] = {{31.2f, -37.78f}, {33.9f, -37.78f}, {36.6f, -37.78f}}; // in the town. Windows: cells 1 to 3, he stands half a metre north of them
constexpr Pt AtWindow(int Cell) { const Pt W = StationWindows[Cell < 0 || Cell > 2 ? 1 : Cell]; return {W.X, W.Y + 0.48f}; }
constexpr float LooksEast = -1.5707963f, LooksNorth = 0.f; // yaw 0 looks along +y, left is positive

// ---- texts ----
inline std::string InWords(int N) { // 0 to 999: the sergeant says it, he does not write it
	static constexpr const char* Small[] = {"nothing", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"}; static constexpr const char* Tens[] = {"", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"};
	N = std::clamp(N, 0, 999); if (N < 20) return Small[N]; if (N < 100) return std::string(Tens[N / 10]) + (N % 10 ? std::string("-") + Small[N % 10] : ""); const std::string H = N < 200 ? "a hundred" : std::string(Small[N / 100]) + " hundred"; return N % 100 ? H + " and " + InWords(N % 100) : H;
}
enum class EHobbSays : uint8_t { First, Quiet, Again, Dust, Found, Paid, Short, Dog, Night, Morning, Count }; // what he has just seen or heard
constexpr const char* HobbTexts[] = {"Bail is #. Breakfast is at six.", "Quiet in there!", "That is twice. Now I have to stand up.", "Sweep that up, you live here.", "Give me that. And take your blanket, you are moving.", "Sign here. Mind the step, everybody falls up it.", "That is not #.", "Brown. Mostly. Sit down, miss, there is a form for that.", "Good night. I mean that as an order.", "Six o'clock. It is coffee, if nobody asks."}; // #: the bail in words
static_assert(sizeof(HobbTexts) / sizeof(HobbTexts[0]) == size_t(EHobbSays::Count));
inline std::string HobbLine(EHobbSays W, int Bail = JailTune::BailBase) { std::string S = W < EHobbSays::Count ? HobbTexts[size_t(W)] : ""; if (const size_t P = S.find('#'); P != std::string::npos) S.replace(P, 1, InWords(Bail)); return S; }
struct NeighbourDef { const char* Name; const char* Trade; const char* Says[3]; const char* Offer; const char* Sold; const char* Wants; int Fact; }; // Fact: nr::ESpied (NRSpy.h), the bits stand in saves and never move. Wants: for the big prison of step 6
constexpr NeighbourDef Neighbours[] = {
	{"Old Pike", "pockets", {"Hobb jingles before he walks. Thirty years, and he never noticed.", "I picked pockets when there were still watches in them.", "My daughter does not write. She says she has no address."}, "I know where Moreau hangs his furs. Forty dollars, on your word.", "Now you know it, and I never said it.", "a letter from his daughter", 1},
	{"Lenny Crouse", "ferry hand", {"Rain is a friend. So is the eleven-forty.", "Nine years on the ferry. Nobody ever asked why it lay so low.", "They have my boat. They tied it up wrong, too."}, "I know when Moreau gets his cash. Forty dollars, on your word.", "Be there early. And bring a second bag.", "his boat back", 5},
	{"The Professor", "papers", {"Nobody reads a list as carefully as the man who wrote it.", "I never forged anything. I corrected it.", "They kept my glasses. For all I know you are the sergeant."}, "I have typed the list of the road blocks. Forty dollars, on your word.", "I left one out. I am a man of honor.", "his glasses, and a name cleared", 9}};
constexpr int NeighbourCount = int(sizeof(Neighbours) / sizeof(Neighbours[0]));
constexpr const char* TipShortText = "Your word is good. Your safe is empty.";
constexpr const char* ArrivalTexts[] = {"One night. Or less.", "Two nights. Or less.", "Three nights. Or less."};
constexpr const char* TakenGuns[] = {"1 revolver", "1 pump gun", "1 submachine gun", "1 rifle", "1 pocket pistol", "1 army pistol", "1 double barrel", "1 carbine"}; // EGun, as the sergeant writes it
constexpr const char* TakenDresses[] = {"1 belt, 2 laces", "1 cap and lantern, not his", "1 overall, blue, not his", "1 white jacket and tray", "1 police coat. We will talk about that", "1 coat, light"}; // EDress. His own coat he keeps

// ---- the handcuffs and the street ----
struct ArrestFacts { int Day = 1; float Hour = 22.f; uint32_t Seed = 1; bool bJob = false; int Gun = -1, Dress = 0, Pocket = 0; }; // Hour: before the clock is moved. Gun: what TakeGun returned, -1 none. Dress: EDress he wore, 0 his own. Pocket: dollars that are gone now
struct Stay { int Day = 1, Nights = 1, Bail = 60, Who = 0; float Hour = 21.f; bool bNew = false, bMorning = false, bPage = false; std::string Taken, Arrival; }; // the clock is set to Day and Hour. bMorning: seven o'clock lies between, so a new night begins. bPage: the page after the job comes first. Who: the neighbour. bNew: false when he sat inside already, then nothing has changed
struct Freed { // HOME does all of it, then saves
	EOut Way = EOut::None; int Nights = 0, Name = 0, Heat = 0, CoatNights = 0, Fact = -1; // Way None: he is still inside. Nights: so many mornings still have to pass, the last one is the one he walks into. Fact: what the neighbour told him, Spy Learn on the first night in which he is free (the cash: LearnCash), -1 none
	bool bRecord = false, bCoat = false, bCar = false, bGun = false, bDress = false, bAtWheel = false; int Gun = -1, Dress = 0; // the first three: forgotten. bGun, bDress: these two come back now
	Pt At; float Yaw = 0.f; uint32_t Partners = 0; // Partners: bits of EWho who sat in cell 3 and are out with him
};
struct BailCost { int Price = 0, Clean = 0, Dirty = 0, Short = 0; bool bEnough = false; }; // Short: clean dollars that are missing

// Reads whole numbers between commas. Returns how many were good, and whether the line ended with the last one
inline int JailNumbers(const std::string& V, long long* Out, int Most, bool* bWhole = nullptr) {
	int N = 0; size_t P = 0; bool bEnd = false; while (N < Most) { const bool bMinus = P < V.size() && V[P] == '-'; if (bMinus) ++P; const size_t From = P; long long K = 0; while (P < V.size() && V[P] >= '0' && V[P] <= '9') { K = std::min(K * 10 + (V[P] - '0'), 99999999999LL); ++P; } if (P == From) break; Out[N++] = bMinus ? -K : K; if (P == V.size()) { bEnd = true; break; } if (V[P] != ',') { --N; break; } ++P; }
	if (bWhole) *bWhole = bEnd; return N;
}

struct JailBook {
	EJail Now = EJail::Free; int Left = 0, Record = 0, Arrests = 0, Escapes = 0, EscapeNight = 0; uint32_t Met = 0, Held = 0; // Left: nights, with this one; 0 inside: the last one is over. EscapeNight: the last night in which breaking out made a name. Met: bits of Neighbours. Held: bits of EWho, partners in cell 3
	bool bTip = false, bDog = false, bFile = false; CellSave Cell; int Jobs = 0; // bFile: no other file can come through this window. Jobs: since the record last changed
	int Day = 1, Gun = -1, Dress = 0, Finds = 0; uint32_t Seed = 1; bool bPaid = false; int Said = 0; bool bSkipped = false; // of this stay. Gun, Dress: what they took with this arrest. Finds: how often he was found at the bars, as Cell.Tries. Said and bSkipped are not saved

	bool Inside() const { return Now == EJail::Inside; } bool Due() const { return Inside() && Left <= 0; } bool GunHeld() const { return Inside() && Gun >= 0; }
	float Bars() const { return Escapes > 0 ? Ward.NewBars : 1.f; } uint32_t CellSeed() const { return Seed + uint32_t(Left) * 0x9E3779B9u; } // for CellRoom: new bars after an escape; every night of a stay is another one, and opening the save again brings the same
	int Who() const { return Arrests > 0 ? (Arrests - 1) % NeighbourCount : 0; }
	Stay Arrest(const ArrestFacts& F) {
		Stay S; S.Who = Who(); if (Inside()) { S.Day = Day; S.Nights = std::max(1, Left); S.Bail = Bail(true); return S; }
		Now = EJail::Inside; Arrests = std::min(std::max(0, Arrests) + 1, 9999); Left = JailTune::Nights(Record); Empty(); Seed = F.Seed; Day = std::max(1, F.Day); Gun = F.Gun >= 0 && F.Gun < int(std::size(TakenGuns)) ? F.Gun : -1; Dress = F.Dress > 0 && F.Dress < int(std::size(TakenDresses)) ? F.Dress : 0; Cell.Place = HidePlace(Seed, Arrests == 1);
		S.bNew = true; S.bPage = F.bJob; S.Day = Day; S.Hour = F.Hour >= JailTune::Evening && F.Hour < JailTune::Midnight ? F.Hour : JailTune::Evening; S.bMorning = F.Hour < JailTune::Morning; S.Nights = Left; S.Bail = Bail(true); S.Who = Who(); S.Arrival = ArrivalTexts[Left - 1];
		if (Gun >= 0) S.Taken = std::string(TakenGuns[Gun]) + ". "; S.Taken += F.Pocket > 0 ? "$" + std::to_string(F.Pocket) + ". " : "No money. "; S.Taken += std::string(TakenDresses[Dress]) + "."; return S;
	}
	void Skipped() { bSkipped = true; }                                        // one of the three films at the beginning was skipped: the others too
	bool Film(int K) const { return !bSkipped && (K < 2 || Arrests <= 1); }    // 0 Arrest, 1 Booked, 2 FirstNight: once in the whole game

	int Bail(bool bGun) const { return bPaid ? 0 : JailTune::Bail(Record, bGun && Gun >= 0); } // bGun: he wants the gun back they took with this arrest. Without one it is no dearer
	BailCost Cost(int Clean, int Dirty, bool bGun) const { BailCost C; C.Price = Bail(bGun); C.Clean = std::min(std::max(0, Clean), C.Price); const int Rest = C.Price - C.Clean; C.Dirty = JailTune::InDirty(Rest); C.bEnough = C.Dirty <= std::max(0, Dirty); if (!C.bEnough) C.Short = Rest - std::max(0, Dirty) * 2 / 3; return C; } // clean first, Tolliver takes the rest in dirty money
	bool Pay(int& Clean, int& Dirty, bool bGun) { if (!Inside()) return false; const BailCost C = Cost(Clean, Dirty, bGun); if (!C.bEnough) return false; if (!bPaid) { if (C.Clean > 0) Clean -= C.Clean; if (C.Dirty > 0) Dirty -= C.Dirty; if (!bGun) Gun = -1; } return bPaid = true; } // then Leave. Paid once is paid: a save between the two loses nothing. Without bGun his gun stays with them

	bool Dawn() { if (!Inside()) return false; bDog = false; Left = std::max(0, Left - 1); return Left == 0; } // seven o'clock. True: he is to be let out, now or when nobody is after the partner
	void Found() { if (!Inside()) return; if (++Finds == 1) { if (Left > 0) Left = std::min(JailTune::MostLeft, Left + 1); bFile = false; } else { Finds = 2; bFile = true; } const int Place = Cell.Place; Cell = CellSave{}; Cell.Cell = 2; Cell.Tries = Finds; Cell.Place = Place; } // call it once for each CellRoom::Found, before or after Cell = Room.Keep(). The first time one night more; the second time nothing comes through the window any more, and bunk, bail and chain are left
	bool File() { if (!Inside() || bFile) return false; bFile = true; Cell.Tool = ETool::File; return true; } // a partner has passed it through his window
	Freed Leave(EOut Way, int Night) {
		Freed F; if (!Inside() || Way == EOut::None || Way >= EOut::Count || (Way == EOut::Bail && !bPaid)) return F; F.Way = Way; F.Partners = Held; if (bTip) F.Fact = Neighbours[Who()].Fact; const bool bBroke = Way == EOut::Window || Way == EOut::Chain; Night = std::max(1, Night);
		if (Way == EOut::Served) { F.Nights = std::max(0, Left); F.bRecord = F.bCoat = F.bCar = true; Record = Jobs = 0; } else { Record = std::min(JailTune::MostRecord, Record + 1); Jobs = 0; }
		if (Way == EOut::Bail) { F.bGun = Gun >= 0; F.bDress = Dress > 0; if (F.bGun) F.Gun = Gun; F.Dress = Dress; }
		if (bBroke) { EscapeNight = std::min(EscapeNight, Night); if (Escapes <= 0) F.Name = JailTune::NameFirst; else if (Night - EscapeNight >= JailTune::NameEvery) F.Name = JailTune::NameLater; if (F.Name > 0) EscapeNight = Night; Escapes = std::min(std::max(0, Escapes) + 1, 9999); F.CoatNights = JailTune::CoatNights; }
		if (Way == EOut::Chain) { F.Heat = JailTune::ChainHeat; F.bAtWheel = true; } F.At = bBroke ? AtWindow(Cell.Cell) : StationFront; F.Yaw = bBroke ? LooksNorth : LooksEast;
		Now = EJail::Free; Left = 0; Empty(); return F;
	}
	void JobPlayed() { if (Record <= 0) { Jobs = 0; return; } if (++Jobs >= JailTune::JobsEach) { Jobs = 0; --Record; } } // after every job that did not end in handcuffs

	// The wall to cell 1. Talk: what he says next. bAsks: the next E is Tip
	struct Words { const char* Text = ""; bool bAsks = false; };
	Words Talk() { if (!Inside()) return {}; const NeighbourDef& N = Neighbours[Who()]; Met |= 1u << Who(); if (Said < 3) return {N.Says[Said++], false}; if (bTip) return {N.Sold, false}; return {N.Offer, true}; }
	Words Tip(int& Dirty) { if (!Inside()) return {}; if (bTip) return {Neighbours[Who()].Sold, false}; if (Dirty < JailTune::TipPrice) return {TipShortText, false}; Dirty -= JailTune::TipPrice; bTip = true; Met |= 1u << Who(); return {Neighbours[Who()].Sold, false}; }

	// ---- the save: lines "jail", "cell", "stay". Read: give every line to Line, then Tidy. No line: free, record 0
	std::string Pack() const {
		const auto S = [](long long K) { return std::to_string(K); }; std::string T = "jail=" + S(Inside()) + "," + S(Left) + "," + S(Record) + "," + S(Arrests) + "," + S(Escapes) + "," + S(EscapeNight) + "," + S(Met) + "," + S(Held) + "," + S(Jobs) + "\n"; if (!Inside()) return T;
		T += "cell=" + S(Cell.Cell) + "," + S(Cell.Cuts) + "," + S(Cell.Work > 0.f ? std::min(99, int(Cell.Work * 100.f + 0.5f)) : 0) + "," + S(int(Cell.Tool)) + "," + S(Cell.Tries) + "," + S(Cell.Place) + "," + S(Cell.bOpen) + "\n"; return T + "stay=" + S(Seed) + "," + S(Day) + "," + S(Flags()) + "\n"; }
	bool Line(const std::string& Name, const std::string& Value) { // false: not one of these. A cut jail line counts as far as it goes, a cut cell or stay line not at all: then he is inside with empty hands
		long long V[9] = {}; bool bWhole = false; const auto I = [&V](int K) { return int(std::clamp(V[K], -1LL, 1000000LL)); };
		if (Name == "jail") { JailNumbers(Value, V, 9); Now = V[0] == 1 ? EJail::Inside : EJail::Free; Left = I(1); Record = I(2); Arrests = I(3); Escapes = I(4); EscapeNight = I(5); Met = uint32_t(I(6)); Held = uint32_t(I(7)); Jobs = I(8); return true; }
		if (Name == "cell") { Cell = CellSave{}; if (JailNumbers(Value, V, 7, &bWhole) == 7 && bWhole) { Cell.Cell = I(0); Cell.Cuts = I(1); Cell.Work = float(I(2)) / 100.f; Cell.Tool = V[3] == 1 ? ETool::Iron : V[3] == 2 ? ETool::File : ETool::None; Cell.Tries = I(4); Cell.Place = I(5); Cell.bOpen = V[6] == 1; } return true; }
		if (Name == "stay") { if (JailNumbers(Value, V, 3, &bWhole) == 3 && bWhole && V[0] >= 0 && V[2] >= 0) { Seed = uint32_t(V[0]); Day = I(1); Flags(uint32_t(V[2] & 0xFFFF)); } return true; }
		return false; }
	static JailBook Unpack(const std::string& Text) { JailBook B; for (size_t P = 0; P < Text.size();) { const size_t E = std::min(Text.find('\n', P), Text.size()), Q = Text.find('=', P); if (Q != std::string::npos && Q < E) B.Line(Text.substr(P, Q - P), Text.substr(Q + 1, E - Q - 1)); P = E + 1; } B.Tidy(); return B; }
	void Tidy() { // once after loading. Whatever the file says, he can lie down and go
		Record = std::clamp(Record, 0, JailTune::MostRecord); Arrests = std::clamp(Arrests, int(Inside()), 9999); Escapes = std::clamp(Escapes, 0, 9999); EscapeNight = Escapes > 0 ? std::clamp(EscapeNight, 0, 1000000) : 0; Met &= (1u << NeighbourCount) - 1u; Jobs = Record > 0 ? std::clamp(Jobs, 0, JailTune::JobsEach - 1) : 0; Day = std::max(1, Day);
		if (!Inside()) { Left = 0; Empty(); return; }
		Left = std::clamp(Left, 1, JailTune::MostLeft); Held &= 14u; if (Gun >= int(std::size(TakenGuns))) Gun = -1; if (Dress < 0 || Dress >= int(std::size(TakenDresses))) Dress = 0; Finds = std::clamp(std::max({Finds, Cell.Tries, int(Cell.Cell == 2)}), 0, 2); Cell.Tries = Finds; Cell.Cell = Finds > 0 ? 2 : 1; if (Finds == 2) { bFile = true; Cell.Tool = ETool::None; }
		Cell.Cuts = std::clamp(Cell.Cuts, 0, Ward.Cuts); Cell.Work = Cell.Work > 0.f && Cell.Work < 1.f ? Cell.Work : 0.f; if (Cell.Place < 0 || Cell.Place > 2) Cell.Place = 0; if (Cell.Cuts < Ward.Cuts) Cell.bOpen = false; }
private:
	void Empty() { Held = 0; bTip = bDog = bFile = bPaid = bSkipped = false; Said = Finds = Dress = 0; Gun = -1; Day = 1; Seed = 1; Cell = CellSave{}; } // all that belongs to one stay
	uint32_t Flags() const { return uint32_t(bTip) | uint32_t(bDog) << 1 | uint32_t(bFile) << 2 | uint32_t(Gun >= 0) << 3 | uint32_t(Dress > 0) << 4 | uint32_t(bPaid) << 5 | uint32_t(Finds & 3) << 6 | uint32_t(Gun >= 0 ? Gun : 0) << 8 | uint32_t(Dress) << 12; }
	void Flags(uint32_t F) { bTip = F & 1u; bDog = F & 2u; bFile = F & 4u; Gun = F & 8u ? int(F >> 8 & 15u) : -1; Dress = F & 16u ? int(F >> 12 & 15u) : 0; bPaid = F & 32u; Finds = int(F >> 6 & 3u); }
};

} // namespace nr
