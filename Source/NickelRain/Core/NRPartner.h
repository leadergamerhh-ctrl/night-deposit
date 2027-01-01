// Night Deposit core: Dot, Sal and Augie while Wren sits inside (Docs/PHASE4_STEP4.md, section 7): changing over, what each is good at, the four errands, the chain.
//   the key for orders in the free walk: Crew.Change(Who, In);  E at a place: What = Crew.Near(Book, At), Crew.Can says why not, Crew.Do does it;  the front door: Crew.PayAtDoor(Book, Clean, Dirty, At), then Crew.Out(Book, EOut::Bail, Night)
//   the chain: if (Crew.MayHook(Book, At, Bond) == EAnswer::Ready) Pull.Hook(..);  each step of the drive: if (Pull.Step(..)) Crew.Out(Book, EOut::Chain, Night);  the car is kept at Pull.Keep(Car)
//   every step outside: if (Crew.Ends(Book, In)) Crew.Out(Book, EOut::Served, Night).  Every way out goes through Crew.Out: then Wren is Wren again and nobody is left behind
// Only one of the two worlds moves: HOME steps the cell or the town, never both. A partner who stands is not taken.
#pragma once
#include "NRJail.h"
#include <cmath>

namespace nr {

enum class EWho : uint8_t { Wren, Dot, Sal, Augie, Count };
enum class EErrand : uint8_t { None, File, Bail, Dog, Chain, Count };
constexpr int WhoCount = int(EWho::Count);
constexpr const char* WhoNames[] = {"Wren", "Dot", "Sal", "Augie"};
constexpr const char* WhoTexts[] = {"Your own hands", "People believe her. She can keep Hobb busy.", "He carries. Nothing slows him down.", "Locks and engines open for him."};
struct PartnerSkill { float Looks, Piece, Load, Hook, Door, Start; }; // each is a factor. Looks: how long whoever watches a small place looks away. Piece: seconds for a piece of goods. Load: how much of the slowing by a load is left. Hook: seconds for the chain. Door: seconds at a back door without picks. Start: seconds to get into a parked car
constexpr PartnerSkill PartnerSkills[] = {{1.f, 1.f, 1.f, 1.f, 1.f, 1.f}, {1.5f, 1.f, 1.f, 1.f, 1.f, 1.f}, {1.f, 0.625f, 0.f, 0.5f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f, 0.5f, 0.5f}};
static_assert(sizeof(PartnerSkills) / sizeof(PartnerSkills[0]) == size_t(EWho::Count) && sizeof(WhoNames) / sizeof(WhoNames[0]) == size_t(EWho::Count) && sizeof(WhoTexts) / sizeof(WhoTexts[0]) == size_t(EWho::Count));
constexpr const PartnerSkill& SkillOf(EWho W) { return PartnerSkills[W < EWho::Count ? int(W) : 0]; }
constexpr float DoorSeconds(EWho W, float Plain, float Picked, bool bPicks) { const float S = bPicks ? Picked : Plain; return W != EWho::Augie ? S : bPicks ? S * 2.f / 3.f : S * PartnerSkills[3].Door; } // StreetWork::DoorTime 6 and PickTime 3: Augie 3, with picks 2
constexpr float LoadSpeed(EWho W, float Free, float Loaded) { return Free - (Free - Loaded) * SkillOf(W).Load; }

// Where things stand in the town: the places home_dot, home_sal, home_augie, home_bench and home_lift of NRDistrictMap.h. If one moves there, it moves here
constexpr Pt CrewHome[] = {{0.f, 0.f}, {-77.34f, 20.72f}, {-83.04f, 21.52f}, {-76.64f, 24.82f}}, HomeBench{-75.54f, 21.22f}, HomeLift{-78.34f, 25.47f};
constexpr float CrewHomeYaw[] = {0.f, 1.5707963f, 0.f, 0.f};

enum class ENoChange : uint8_t { Ready, Free, LooksIn, Climbs, Hunted, Robbery, Page, Caught, Same, Count }; // why he cannot change over. Free: Wren is not inside, so the key does nothing
inline std::string NoChangeText(ENoChange N, EWho W) { // W: for Hunted who he is now, for Caught whom he wants
	const char* Name = WhoNames[W < EWho::Count ? int(W) : 0]; switch (N) { case ENoChange::LooksIn: return "Not while Hobb looks in."; case ENoChange::Climbs: return "Not halfway through a window."; case ENoChange::Hunted: return W == EWho::Dot ? "Not while they look for her." : "Not while they look for him."; case ENoChange::Robbery: return "Finish this first."; case ENoChange::Caught: return std::string(Name) + " sits in cell 3."; default: return ""; } }
struct ChangeIn { bool bInside = false, bLooksIn = false, bClimbs = false, bHunted = false, bRobbery = false, bPage = false; Pt At; float Yaw = 0.f; }; // bInside: Book.Inside(). bLooksIn, bClimbs: count while he is Wren. bHunted, bRobbery: count outside. At, Yaw: where the one he is now stands

enum class EAnswer : uint8_t { Ready, Nothing, OnlyDot, NoBond, Twice, TooLate, TooDear, Closed, WrongWindow, Count }; // what an E at a place brings
constexpr const char* AnswerTexts[] = {"", "", "He would not believe you. He might believe Dot.", "Not for this. We do not know each other that well.", "She has looked for that dog tonight.", "Nobody looks for a dog at this hour.", "", "Hobb sits under that window now.", "Wrong window."}; // TooDear: HobbLine(EHobbSays::Short, price)
static_assert(sizeof(AnswerTexts) / sizeof(AnswerTexts[0]) == size_t(EAnswer::Count));
struct ErrandDef { const char* Name; const char* Take; const char* Use; const char* Done; }; // Take, Use: what stands at the key. Done: one line afterwards
constexpr ErrandDef Errands[] = {{"", "", "", ""}, {"The file", "Take the file", "Pass the file through", "He has it. His cuts take half as long."}, {"The bail", "", "Pay the bail", "He walks out with you."}, {"The lost dog", "", "Ask for your dog", "He is brown. Mostly."}, {"The chain", "Take the chain", "Hook it on", "Hooked. Now drive."}};
static_assert(sizeof(Errands) / sizeof(Errands[0]) == size_t(EErrand::Count));
constexpr const char* SayWhenText = "Say when.";

struct Crew4 {
	static constexpr float Dark = 0.35f, HomeReach = 1.5f, DoorReach = 1.5f, WindowReach = 1.2f, DogTime = 45.f, DogFrom = 21.f, DogTo = 5.f, WhistleFrom = 2.f, WhistleTo = 6.f; static constexpr int ChainBond = 30, WhistleBond = 70;
	EWho Now = EWho::Wren; Pt At[4] = {CrewHome[0], CrewHome[1], CrewHome[2], CrewHome[3]}; float Yaw[4] = {CrewHomeYaw[0], CrewHomeYaw[1], CrewHomeYaw[2], CrewHomeYaw[3]}; uint32_t Held = 0; EErrand Has = EErrand::None; float DogWaits = 0.f; // Held: the same bits as JailBook::Held. Has: File or Chain, it lies with whoever is outside. DogWaits: seconds for CellRoom::Dog when Wren is next on

	bool Caught(EWho W) const { return Held >> int(W) & 1u; } bool AllCaught() const { return (Held & 14u) == 14u; }
	ENoChange May(const ChangeIn& I) const { return !I.bInside ? ENoChange::Free : I.bPage ? ENoChange::Page : Now == EWho::Wren ? (I.bClimbs ? ENoChange::Climbs : I.bLooksIn ? ENoChange::LooksIn : ENoChange::Ready) : I.bHunted ? ENoChange::Hunted : I.bRobbery ? ENoChange::Robbery : ENoChange::Ready; }
	ENoChange May(EWho To, const ChangeIn& I) const { const ENoChange N = May(I); return N != ENoChange::Ready ? N : To >= EWho::Count || To == Now ? ENoChange::Same : Caught(To) ? ENoChange::Caught : N; } // one face of the wheel
	bool Change(EWho To, const ChangeIn& I) { if (May(To, I) != ENoChange::Ready) return false; if (Good(I.At, I.Yaw)) { At[int(Now)] = I.At; Yaw[int(Now)] = I.Yaw; } Now = To; return true; } // then he stands at At[Now], Yaw[Now]
	float TakeDog() { const float S = Now == EWho::Wren ? DogWaits : 0.f; if (S > 0.f) DogWaits = 0.f; return S; } // after every change: CellRoom::Dog(this), when it is over 0

	// ---- E at a place ----
	EErrand Near(const JailBook& B, Pt P) const { // what there is to do here. Bail and dog share the door: a tap is the dog while he can be looked for, holding E pays
		if (Now == EWho::Wren || !B.Inside()) return EErrand::None; if (P.Dist(HomeBench) <= HomeReach && Has != EErrand::File) return EErrand::File; if (P.Dist(HomeLift) <= HomeReach && Has != EErrand::Chain) return EErrand::Chain; if (Has != EErrand::None && P.Dist(AtWindow(B.Cell.Cell)) <= WindowReach) return Has; return P.Dist(StationFront) <= DoorReach ? EErrand::Bail : EErrand::None; }
	EAnswer Can(EErrand What, const JailBook& B, Pt P, float Hour, int Bond) const { // Bond: with the one he is now
		if (Now == EWho::Wren || !B.Inside()) return EAnswer::Nothing; const bool bWindow = P.Dist(AtWindow(B.Cell.Cell)) <= WindowReach; bool bOther = false; for (int K = 0; K < 3; ++K) bOther |= K != B.Cell.Cell && P.Dist(AtWindow(K)) <= WindowReach;
		switch (What) {
		case EErrand::File: if (Has != What) return P.Dist(HomeBench) <= HomeReach ? EAnswer::Ready : EAnswer::Nothing; return bWindow ? (B.bFile ? EAnswer::Closed : EAnswer::Ready) : bOther ? EAnswer::WrongWindow : EAnswer::Nothing;
		case EErrand::Chain: if (Has != What && P.Dist(HomeLift) > HomeReach) return EAnswer::Nothing; if (Bond < ChainBond) return EAnswer::NoBond; if (Has != What) return EAnswer::Ready; return bWindow ? EAnswer::Ready : bOther ? EAnswer::WrongWindow : EAnswer::Nothing;
		case EErrand::Dog: return P.Dist(StationFront) > DoorReach ? EAnswer::Nothing : Now != EWho::Dot ? EAnswer::OnlyDot : B.bDog ? EAnswer::Twice : Hour >= DogFrom || Hour < DogTo ? EAnswer::Ready : EAnswer::TooLate;
		case EErrand::Bail: return P.Dist(StationFront) <= DoorReach ? EAnswer::Ready : EAnswer::Nothing;
		default: return EAnswer::Nothing; } }
	EAnswer Do(EErrand What, JailBook& B, Pt P, float Hour, int Bond) { // file: takes it, or passes it through. Chain: takes it, hooking is ChainPull. Dog. What he had before hangs at home again
		const EAnswer A = Can(What, B, P, Hour, Bond); if (A != EAnswer::Ready) return A; if (What == EErrand::File && Has == What) { B.File(); Has = EErrand::None; } else if (What == EErrand::File || What == EErrand::Chain) Has = What; else if (What == EErrand::Dog) { B.bDog = true; DogWaits = DogTime; } return A; }
	EAnswer PayAtDoor(JailBook& B, int& Clean, int& Dirty, Pt P, bool bGun = true) { const EAnswer A = Can(EErrand::Bail, B, P, 0.f, 0); return A != EAnswer::Ready ? A : B.Pay(Clean, Dirty, bGun) ? A : EAnswer::TooDear; } // then Out(Book, EOut::Bail, Night): whoever pays walks out with him
	EAnswer MayHook(const JailBook& B, Pt P, int Bond) const { return Has == EErrand::Chain ? Can(EErrand::Chain, B, P, 0.f, Bond) : EAnswer::Nothing; } // P: where the partner stands, at Wren's own window
	EWho Whistles(const JailBook& B, const int (&Bond)[3], float Hour) const { if (!B.Inside() || Now != EWho::Wren || Hour < WhistleFrom || Hour >= WhistleTo) return EWho::Wren; int Best = -1; for (int K = 0; K < 3; ++K) if (!Caught(EWho(K + 1)) && Bond[K] >= WhistleBond && (Best < 0 || Bond[K] > Bond[Best])) Best = K; return EWho(Best + 1); } // from two o'clock: who stands outside with car and chain. Wren: nobody. E at the window: Out(Book, EOut::Chain, Night)

	// ---- the end ----
	int Take(JailBook& B, int& Pocket) { if (Now == EWho::Wren || !B.Inside()) return 0; Held |= 1u << int(Now); B.Held = Held; At[int(Now)] = CrewHome[int(Now)]; Yaw[int(Now)] = CrewHomeYaw[int(Now)]; Has = EErrand::None; Now = EWho::Wren; const int Lost = std::max(0, Pocket); Pocket = std::min(0, Pocket); return Lost; } // the police have the one he is now: cell 3, and he is Wren again. Returns the dollars that are gone
	bool Ends(const JailBook& B, const ChangeIn& I) const { return B.Due() && !I.bPage && (Now == EWho::Wren ? !I.bClimbs : !I.bHunted && !I.bRobbery); } // his last night is over and nobody is after the partner
	Freed Out(JailBook& B, EOut Way, int Night) { const Freed F = B.Leave(Way, Night); if (F.Way != EOut::None) { Held = 0; Home(); } return F; }
	void Home() { Now = EWho::Wren; Has = EErrand::None; DogWaits = 0.f; for (int K = 0; K < WhoCount; ++K) { At[K] = CrewHome[K]; Yaw[K] = CrewHomeYaw[K]; } } // everybody to his place in the garage, except who is caught
	void Opened(const JailBook& B) { Held = B.Inside() ? B.Held & 14u : 0u; Home(); } // after loading: he is Wren, the partners are at home

	// ---- the save: a line "crew=who,x,y,yaw" for each partner, in hundredths. Opened sends them home all the same
	std::string Pack() const { std::string S; for (int K = 1; K < WhoCount; ++K) S += "crew=" + std::to_string(K) + "," + std::to_string(std::lround(At[K].X * 100.f)) + "," + std::to_string(std::lround(At[K].Y * 100.f)) + "," + std::to_string(std::lround(Yaw[K] * 100.f)) + "\n"; return S; }
	bool Line(const std::string& Name, const std::string& Value) { if (Name != "crew") return false; long long V[4] = {}; bool bWhole = false; if (JailNumbers(Value, V, 4, &bWhole) != 4 || !bWhole || V[0] < 1 || V[0] >= WhoCount) return true; const Pt P{float(V[1]) / 100.f, float(V[2]) / 100.f}; const float Y = float(V[3]) / 100.f; if (Good(P, Y)) { At[V[0]] = P; Yaw[V[0]] = Y; } return true; }
private:
	static bool Good(Pt P, float Y) { return std::fabs(P.X) < 200.f && std::fabs(P.Y) < 200.f && std::fabs(Y) < 100.f; } // the town, and no broken numbers
};

// One chain between a window and a car. STREET steps it with the car, one object for each try
class ChainPull {
public:
	static constexpr float Length = 8.f, Near = 6.f, HookTime = 3.f, Stands = 0.5f, Slack = 0.3f, Gas = 0.6f, PullTime = 1.2f, Slips = 2.f; // metres, seconds, metres a second. Gas: throttle from 0 to 1, with less it only creaks. Slips: so far past its length it comes off, and has to be hooked on again
	explicit ChainPull(int Cell = 1, EWho Who = EWho::Sal) : Window_(StationWindows[Cell < 0 || Cell > 2 ? 1 : Cell]), Need_(HookTime * SkillOf(Who).Hook) {}
	bool Hook(Pt Car, float Speed, float Hold, float Dt) { // Hold: 1 while E is held at the window. True: it hangs at the car
		if (bHooked_ || bOut_) return bHooked_; Dt = Safe_(Dt); if (!(Hold > 0.5f) || !(std::fabs(Speed) <= Stands) || !(Car.Dist(Window_) <= Near)) { HookFor_ = 0.f; return false; } HookFor_ += Dt; return bHooked_ = HookFor_ >= Need_; }
	bool Step(Pt Car, float Speed, float Throttle, float Dt) { // true once: the grille is out
		bCreaks_ = false; if (!bHooked_ || bOut_) return false; Dt = Safe_(Dt); const float D = Car.Dist(Window_); if (!(D <= Length + Slips)) { bHooked_ = false; HookFor_ = PullFor_ = 0.f; return false; }
		bTight_ = D >= Length - Slack; const bool bPulls = bTight_ && std::fabs(Throttle) >= Gas; bCreaks_ = bTight_ && !bPulls && (std::fabs(Throttle) > 0.05f || std::fabs(Speed) > 0.3f); PullFor_ = bPulls ? PullFor_ + Dt : 0.f; return bOut_ = PullFor_ >= PullTime; }
	Pt Keep(Pt Car) const { const float D = Car.Dist(Window_); if (!bHooked_ || bOut_ || !(D > Length)) return Car; const float K = Length / D; return {Window_.X + (Car.X - Window_.X) * K, Window_.Y + (Car.Y - Window_.Y) * K}; } // where the chain holds the car
	bool Hooked() const { return bHooked_ && !bOut_; } bool Tight() const { return Hooked() && bTight_; } bool Creaks() const { return bCreaks_; } bool Done() const { return bOut_; }
	float Ring() const { return bOut_ ? 1.f : bHooked_ ? PullFor_ / PullTime : HookFor_ / Need_; } // for the screen, 0 to 1
private:
	static float Safe_(float Dt) { return Dt > 0.f ? std::min(Dt, 0.1f) : 0.f; }
	Pt Window_; float Need_, HookFor_ = 0.f, PullFor_ = 0.f; bool bHooked_ = false, bTight_ = false, bCreaks_ = false, bOut_ = false;
};

} // namespace nr
