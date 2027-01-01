// Night Deposit core: what he wears, where it comes from, and how long it deceives whom (Docs/PHASE4_STEP3.md, section 8).
//   Dress D;  D.Doubt(Who, Distance, What) is how fast that person's doubt rises in a second, 1000 when it is over at once. What: bits of EDressWhat, made by D.Look(...)
//   Doubts X;  five times a second: X.Step(Dt, D, everybody within 14 m, What), then read and clear X.Cues;  every morning at seven: D.Dawn(Night)
// NRDrive.h and NRGuns.h bring a helper of the same name, and both sides need this file: so it includes neither.
// In his own coat and in the second one nobody is deceived and nothing rises: the rules for a stranger hold there as always.
#pragma once
#include "NRDay.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace nr {

enum class EDress : uint8_t { Own, Watchman, Telephone, Waiter, Officer, SecondCoat, Count }; // the order of nrp::Borrowed
enum class EEyes : uint8_t { Moreau, Clerk, Customer, HotelClerk, Guest, Waitress, Keeper, Newsman, Walker, Officer, Watchman, Dog, Count }; // who looks at him. Keeper: of any other store
enum class EGround : uint8_t { Street, Alley, Comet, Hotel, Front, Moreau, Staff, Store, Works, Count }; // where he stands. Front: the pavement before Comet and hotel. Staff: behind a counter. Store: any other one. Works: line boxes, fuse boxes, walls with wires, booths
enum class ETailor : uint8_t { None, Ackerly, Halloran, GunSeller };
enum EDressWhat : uint32_t { WhatRuns = 1, WhatWrongPlace = 2, WhatBag = 4, WhatAgain = 8, WhatHot = 16, WhatBulge = 32, WhatNoLantern = 64, WhatCameBack = 128, WhatOver = 256, WhatCoffee = 512 }; // WhatAgain: the same man sees him a second time. WhatCameBack: the telephone man on his second visit today. WhatOver: gun in the hand, a shot, the mask
constexpr int DressCount = int(EDress::Count);
constexpr uint32_t GroundBit(EGround G) { return 1u << int(G); }
constexpr uint32_t DressBit(EDress D) { return 1u << int(D); }

struct DressDef { const char* Name; ETailor From; int Rank, Price; bool bClean; uint32_t Day, Night; const char* Use; const char* Risk; const char* ByDay; const char* ByNight; float FarDay, FarNight; }; // Day, Night: where this dress has business. ByDay, ByNight: what people know it by, and from how far
constexpr uint32_t OutdoorGround = GroundBit(EGround::Street) | GroundBit(EGround::Alley) | GroundBit(EGround::Front);
constexpr DressDef Dresses[] = {
	{"Your own coat", ETailor::None, 1, 0, true, 0, 0, "", "", "a long dark coat", "a long dark coat", 15.f, 10.f},
	{"Watchman", ETailor::Ackerly, 4, 90, true, 0, GroundBit(EGround::Alley) | GroundBit(EGround::Moreau) | GroundBit(EGround::Staff) | GroundBit(EGround::Store) | GroundBit(EGround::Works), "At night you belong in alleys and stores.", "Stay three meters away from everybody. Keep the lantern lit.", "the black coat and the cap", "his lantern", 10.f, 20.f},
	{"Telephone man", ETailor::Halloran, 4, 110, true, OutdoorGround | GroundBit(EGround::Comet) | GroundBit(EGround::Hotel) | GroundBit(EGround::Moreau) | GroundBit(EGround::Staff) | GroundBit(EGround::Store) | GroundBit(EGround::Works), OutdoorGround | GroundBit(EGround::Works), "You may stand at every box and wire, also behind a counter.", "Do not go to the same place twice in a day.", "blue overalls and the tool bag", "the tool bag", 12.f, 6.f},
	{"Waiter", ETailor::Ackerly, 3, 60, true, GroundBit(EGround::Comet) | GroundBit(EGround::Hotel) | GroundBit(EGround::Front), GroundBit(EGround::Comet) | GroundBit(EGround::Hotel) | GroundBit(EGround::Front), "You belong in the Comet and the hotel. Bring the watchman a coffee.", "The waitress knows everybody who works there.", "the white jacket and the tray", "the white jacket", 15.f, 12.f},
	{"Police officer", ETailor::GunSeller, 7, 240, false, OutdoorGround | GroundBit(EGround::Comet) | GroundBit(EGround::Hotel) | GroundBit(EGround::Moreau) | GroundBit(EGround::Store) | GroundBit(EGround::Works), OutdoorGround | GroundBit(EGround::Comet) | GroundBit(EGround::Hotel) | GroundBit(EGround::Moreau) | GroundBit(EGround::Store) | GroundBit(EGround::Works), "Point, and people leave.", "Other officers know their own. Stay ten meters away.", "the blue coat and the star", "the cap and the star", 10.f, 4.f},
	{"Second coat", ETailor::Ackerly, 2, 40, true, 0, 0, "Nobody who saw the other coat knows you.", "It is only a coat.", "a light coat and a flat cap", "a light coat", 15.f, 10.f}};
static_assert(sizeof(Dresses) / sizeof(Dresses[0]) == size_t(DressCount));
constexpr const char* AskTexts[] = {"Have we met, sir?", "Do I know you?", "You there. Were you not here before?", "I know every face in this house. Not yours.", "Who sent you?", "Since when do you work here?", "I did not call for anybody.", "You are new on this street.", "Have I seen you somewhere?", "Which precinct?", "Who gave you that lantern?", ""}; // at half a doubt, in the order of EEyes
constexpr const char* KnowTexts[] = {"Out, please. Now.", "He does not work for anybody!", "That man is not what he says!", "Sir, you will leave my hotel.", "That is no waiter!", "You never carried a tray in your life.", "Out of my store.", "Officer! That one there!", "Officer!", "He is none of ours!", "There is only one watchman here.", ""}; // at a whole one
static_assert(sizeof(AskTexts) / sizeof(AskTexts[0]) == size_t(EEyes::Count) && sizeof(KnowTexts) / sizeof(KnowTexts[0]) == size_t(EEyes::Count));
constexpr EDress DressFrom(int V) { return V > 0 && V < DressCount ? EDress(V) : EDress::Own; }
constexpr bool Deceives(EDress D) { return D != EDress::Own && D != EDress::SecondCoat; }

struct DressLook { // what the world says about him
	EGround Ground = EGround::Street; bool bNight = false, bRuns = false, bBag = false, bHotStreet = false, bMask = false, bShot = false, bGunOut = false, bHandsFull = false, bSecondVisit = false; // bBag: a bag of loot. bHandsFull: he carries, pries or drills, so the lantern is down
	int Guns[2] = {-1, -1}; // EGun of both hands, -1 none
};
struct DressHelp { // what a dress changes in the pawnshop job, before the alarm and without a mask
	bool bStranger = false, bCoffee = false, bWorksInside = false, bSilentCut = false, bGreeted = false, bPoints = false; float WatchmanFrom = 0.f, CoffeeFor = 0.f, HuntLate = 0.f; // bStranger: the coat seen there is not his own. bWorksInside: at the line box and the lever nobody sends him out. bSilentCut: cutting the line looks like work. WatchmanFrom: farther than this the watchman takes him for a colleague, 0: nowhere
	static constexpr DressHelp From(EDress D) { DressHelp H; H.bStranger = D != EDress::Own; H.bCoffee = D == EDress::Waiter; H.CoffeeFor = H.bCoffee ? 40.f : 0.f; H.bWorksInside = H.bSilentCut = D == EDress::Telephone; H.bGreeted = D == EDress::Watchman; H.WatchmanFrom = D == EDress::Watchman ? 3.f : 0.f; H.bPoints = D == EDress::Officer; H.HuntLate = D == EDress::Officer ? 15.f : 0.f; return H; }
};

class Dress {
public:
	static constexpr float ChangeTime = 6.f, AtOnce = 1000.f, PointFar = 8.f, HuntFar = 10.f, EveningNeeds = 120.f; static constexpr int BurntFor = 3, EveningName = 2; // EveningNeeds: so many seconds under somebody's eyes between six in the evening and five make a whole evening
	uint32_t Owned = DressBit(EDress::Own), Lost = 0, Proved = 0; EDress On = EDress::Own; int Night = 1; std::array<int, size_t(DressCount)> Burnt{}; // Lost: taken at an arrest, for half at Ackerly's. Proved: its photograph hangs on the mask wall. Burnt: the last night in which everybody knows it, 0 none
	float ChangeFor = 0.f, CoffeeLeft = 0.f, Worn = 0.f; bool bOver = false, bFailed = false, bPoured = false, bFooled = false; // bOver: the mask was on, so it deceives nobody until he changes. bFailed: found out tonight. bPoured, bFooled: coffee and hunt, once each

	bool Has(EDress D) const { return (Owned & DressBit(D)) != 0; }
	bool IsBurnt(EDress D) const { return Burnt[size_t(D)] >= Night; }
	int BurntLeft(EDress D) const { return std::max(0, Burnt[size_t(D)] - Night + 1); }
	bool Works() const { return Deceives(On) && !bOver && !IsBurnt(On); } // somebody can be deceived with it now
	// ---- where it comes from ----
	struct Sale { int Price = 0; bool bClean = true; ETailor From = ETailor::None; };
	Sale Offer(EDress D) const { const DressDef& Q = Dresses[size_t(D)]; return Lost & DressBit(D) ? Sale{Q.Price / 2, Q.bClean, ETailor::Ackerly} : Sale{Q.Price, Q.bClean, Q.From}; }
	bool MayBuy(EDress D, int Rank, ETailor At) const { return D != EDress::Own && !Has(D) && Offer(D).From == At && Rank >= Dresses[size_t(D)].Rank; }
	void Buy(EDress D) { Owned |= DressBit(D); Lost &= ~DressBit(D); }
	bool MayWear(EDress D) const { return Has(D) && D != On; }
	void Wear(EDress D) { if (!Has(D)) return; On = D; bOver = false; CoffeeLeft = ChangeFor = 0.f; }
	bool Change(EDress D, bool bPlace, bool bSeen, float Dt) { if (!bPlace || !MayWear(D)) { ChangeFor = 0.f; return false; } if (!bSeen) ChangeFor += std::clamp(Dt, 0.f, 0.5f); if (ChangeFor < ChangeTime) return false; Wear(D); return true; } // in his standing car or a hiding place, while he holds on. At the mask wall: Wear. Nobody changes while somebody looks
	void Burn() { if (Deceives(On)) Burnt[size_t(On)] = Night + BurntFor - 1; bFailed = true; CoffeeLeft = 0.f; }
	void Arrest() { if (On != EDress::Own) { Owned &= ~DressBit(On); Lost |= DressBit(On); } On = EDress::Own; bOver = false; bFailed = true; CoffeeLeft = ChangeFor = 0.f; }
	int Dawn(int InNight) { const bool bGood = On != EDress::Own && Worn >= EveningNeeds && !bFailed && !(Proved & DressBit(On)); if (bGood) Proved |= DressBit(On); Worn = 0.f; bFailed = bPoured = bFooled = false; Night = std::max(1, InNight); return bGood ? EveningName : 0; } // how much name it brings: the first whole evening in each dress
	// ---- whom it deceives ----
	static constexpr bool Hides(EDress D, int Gun) { return Gun < 0 || !Deceives(D) || Gun == 4 || Gun == 8 || (Gun == 10 && D == EDress::Telephone); } // numbers of EGun: 4 the Sparrow, 8 the Night Owl, 10 the Typist in the tool bag
	static constexpr bool Belongs(EDress D, EGround G, bool bNight) { return ((bNight ? Dresses[size_t(D)].Night : Dresses[size_t(D)].Day) & GroundBit(G)) != 0; }
	static constexpr bool Lantern(EDress D, const DressLook& L) { return D == EDress::Watchman && !L.bHandsFull && !L.bBag && !L.bGunOut; } // it burns as long as a hand is free
	static constexpr EDress TakenFor(EDress D, float Distance, bool bNight, bool bLantern) { const DressDef& Q = Dresses[size_t(D)]; return D == EDress::Own || Distance > (bNight ? Q.FarNight : Q.FarDay) || (D == EDress::Watchman && bNight && !bLantern) ? EDress::Own : D; } // for what somebody at that distance takes a figure, him and all others: Own means a man in a coat. By night people know the watchman by his lantern
	uint32_t Look(const DressLook& L) const {
		uint32_t W = 0; if (L.bRuns) W |= WhatRuns; if (!Belongs(On, L.Ground, L.bNight)) W |= WhatWrongPlace; if (L.bBag) W |= WhatBag; if (L.bHotStreet) W |= WhatHot; if (!Hides(On, L.Guns[0]) || !Hides(On, L.Guns[1])) W |= WhatBulge;
		if (On == EDress::Watchman && L.bNight && !Lantern(On, L)) W |= WhatNoLantern; if (L.bSecondVisit && On == EDress::Telephone) W |= WhatCameBack; if (L.bMask || L.bShot || L.bGunOut) W |= WhatOver; if (CoffeeLeft > 0.f) W |= WhatCoffee; return W; }
	static constexpr float Attention(EDress D, EEyes W) { if (W == EEyes::Customer || W == EEyes::Guest || W == EEyes::Walker) return 0.25f; /* they have no reason to look twice */ switch (D) { case EDress::Telephone: return W == EEyes::Moreau || W == EEyes::Clerk || W == EEyes::Officer || W == EEyes::Keeper || W == EEyes::HotelClerk ? 0.5f : 1.f; case EDress::Waiter: return W == EEyes::HotelClerk || W == EEyes::Watchman ? 0.5f : 1.f; case EDress::Officer: return W == EEyes::Officer ? 1.f : 0.5f; default: return 1.f; } }
	static constexpr float DoubtOf(EDress D, EEyes Who, float Distance, uint32_t What) { // how much doubt a second, for somebody who sees him
		if (!Deceives(D)) return 0.f; if (What & WhatOver) return Distance < 30.f ? AtOnce : 0.f; if (Who == EEyes::Watchman && (What & WhatCoffee)) return 0.f;
		if (Who == EEyes::Dog) return Distance < 3.f ? 1.f : 0.f; // no coat smells right
		const bool bDark = D == EDress::Watchman && (What & WhatNoLantern); float V = Distance < 2.f ? 0.30f : Distance < 4.f ? 0.12f : Distance < 8.f ? 0.03f : 0.f; V *= bDark ? 1.f : Attention(D, Who);
		if (D == EDress::Watchman && !bDark && Distance >= 3.f) V = 0.f; // three meters away everybody sees a lantern and no face
		if (D == EDress::Officer && Who == EEyes::Officer && Distance >= 6.f) V = Distance < 10.f ? 0.03f : 0.f;
		if ((What & WhatWrongPlace) || bDark) V *= 4.f; if (What & WhatRuns) V *= 3.f; if (What & WhatBag) V *= 5.f; if (What & WhatAgain) V *= 2.f; if (What & WhatHot) V *= 1.5f; if (What & WhatBulge) V *= 2.f;
		float Least = 0.f; if (D == EDress::Waiter && Who == EEyes::Waitress && Distance < 8.f) Least = 0.25f; if (D == EDress::Officer && Who == EEyes::Officer && Distance < 6.f) Least = 1.f / 3.f; if (D == EDress::Watchman && Who == EEyes::Watchman && Distance < 3.f) Least = 0.5f; if (D == EDress::Telephone && (What & WhatCameBack) && (Who == EEyes::Moreau || Who == EEyes::Clerk || Who == EEyes::Keeper) && Distance < 8.f) Least = 0.25f; // its enemies: 4, 3, 2 and 4 seconds
		return std::max(V, Least); }
	float Doubt(EEyes Who, float Distance, uint32_t What) const { return Works() ? DoubtOf(On, Who, Distance, What) : 0.f; }
	// ---- what it can do ----
	bool MayPour(bool bFrontDoor, bool bQuiet) const { return On == EDress::Waiter && Works() && bFrontDoor && bQuiet && !bPoured; }
	float Pour() { bPoured = true; return CoffeeLeft = DressHelp::From(EDress::Waiter).CoffeeFor; } // the watchman comes to the front door and stands there so long
	bool MayPoint(float Distance) const { return On == EDress::Officer && Works() && Distance < PointFar; } // passers-by leave
	float HuntLate(float Distance) { if (On != EDress::Officer || !Works() || bFooled || Distance < HuntFar) return 0.f; bFooled = true; return DressHelp::From(EDress::Officer).HuntLate; } // in a hunt, once
	void Mask() { if (Deceives(On)) bOver = true; }
	// For the save, line "dress": what he owns, what is on, nights burnt for each of the six, Lost, Proved
	static constexpr int Saved = 4 + DressCount;
	void Pack(int (&Out)[Saved]) const { Out[0] = int(Owned); Out[1] = int(On); for (int K = 0; K < DressCount; ++K) Out[2 + K] = BurntLeft(EDress(K)); Out[2 + DressCount] = int(Lost); Out[3 + DressCount] = int(Proved); }
	void Unpack(int InNight, const int (&In)[Saved]) { constexpr uint32_t All = (1u << DressCount) - 1u; *this = Dress{}; Night = std::max(1, InNight); Owned = (uint32_t(std::max(0, In[0])) & All) | DressBit(EDress::Own); On = Has(DressFrom(In[1])) ? DressFrom(In[1]) : EDress::Own; for (int K = 1; K < DressCount; ++K) Burnt[size_t(K)] = In[2 + K] > 0 ? Night + std::min(In[2 + K], BurntFor) - 1 : 0; Lost = uint32_t(std::max(0, In[2 + DressCount])) & All & ~Owned; Proved = uint32_t(std::max(0, In[3 + DressCount])) & All; }
};

// ---- everybody who looks at him ----
struct DressEyes { int Id = 0; EEyes Who = EEyes::Walker; float Distance = 0.f; bool bSees = false; }; // bSees: he faces him and nothing is between them
enum class EDressCue : uint8_t { Asks, LetsGo, Knows, Count };                                        // Asks: AskTexts, the circle is half full. LetsGo: it has sunk again. Knows: KnowTexts, and then HowItEnds
struct DressCue { EDressCue What; int Id = 0; EEyes Who = EEyes::Walker; };
enum class EDressEnd : uint8_t { ShownOut, Whistle, InJob };
constexpr EDressEnd HowItEnds(bool bJob, bool bStore, bool bNight) { return bJob ? EDressEnd::InJob : bStore && !bNight ? EDressEnd::ShownOut : EDressEnd::Whistle; } // ShownOut: that store is shut for him until tomorrow. Whistle: heat 1, and Seen gets the dress. InJob: what being seen does there today, nothing worse

class Doubts {
public:
	static constexpr int Most = 16; static constexpr float Falls = 0.10f, Asks = 0.5f, Calm = 0.3f, StepsBack = 1.2f, Plain = 0.25f, AgainAfter = 20.f, Forgets = 900.f, Near = 14.f; // StepsBack: so much farther than where he was asked, and it sinks, unless he does something worse than standing there (Plain). AgainAfter: who has not seen him for so long sees him a second time
	struct One { int Id = 0; EEyes Who = EEyes::Walker; float Level = 0.f, Age = 0.f, AskedAt = -1.f, Saw = 0.f; bool bAgain = false, bAsking = false; }; // Age: seconds since he saw him. AskedAt: how near he was when that man asked; whoever stays farther away than that is left in peace. Saw: how long he has seen him
	std::array<One, size_t(Most)> All{}; int Count = 0; std::vector<DressCue> Cues;
	float Level() const { float L = 0.f; for (int K = 0; K < Count; ++K) L = std::max(L, All[size_t(K)].Level); return L; } // the circle on the screen
	float Of(int Id) const { for (int K = 0; K < Count; ++K) if (All[size_t(K)].Id == Id) return All[size_t(K)].Level; return 0.f; }
	void Clear() { Count = 0; }   // he has changed his clothes: everybody sees a stranger
	void Add(const DressEyes& E, float V) { if (One* O = Find(E, true)) O->Level = std::min(1.f, O->Level + V); } // a picture in a store: 0.3 for everybody who faces him
	bool Step(float Dt, Dress& D, const std::vector<DressEyes>& Eyes, uint32_t What, bool bEvening = false) { // true: somebody knows him now, the dress is burnt. bEvening: between six and five
		Dt = std::clamp(Dt, 0.f, 0.5f); D.CoffeeLeft = std::max(0.f, D.CoffeeLeft - Dt); for (int K = 0; K < Count; ++K) All[size_t(K)].Age += Dt; if (!D.Works()) { for (int K = 0; K < Count; ++K) All[size_t(K)].Level = std::max(0.f, All[size_t(K)].Level - Falls * Dt); if (D.On == EDress::SecondCoat && bEvening) for (const DressEyes& E : Eyes) if (E.bSees && E.Distance < 8.f) { D.Worn += Dt; break; } Drop(); return false; }
		bool bSeen = false; for (const DressEyes& E : Eyes) { if (!E.bSees || E.Distance > ((What & WhatOver) ? 30.f : Near)) continue; One* O = Find(E, E.Distance < 8.f || (What & WhatOver)); if (!O) continue; bSeen |= E.Distance < 8.f;
			if (O->Age > AgainAfter && O->Saw > 1.f) O->bAgain = true; O->Age = 0.f; O->Saw += Dt; const float Rate = D.Doubt(E.Who, E.Distance, What | (O->bAgain ? uint32_t(WhatAgain) : 0u));
			if (O->AskedAt >= 0.f && Rate <= Plain && E.Distance > O->AskedAt + StepsBack) O->Level = std::max(0.f, O->Level - Falls * Dt); else O->Level = Rate > 0.f ? std::min(1.f, O->Level + Rate * Dt) : std::max(0.f, O->Level - Falls * Dt);
			if (O->Level >= 0.999f) { Say(EDressCue::Knows, *O); D.Burn(); Count = 0; return true; } if (O->Level >= Asks && !O->bAsking) { O->bAsking = true; O->AskedAt = E.Distance; Say(EDressCue::Asks, *O); } Eased(*O); }
		if (bSeen && bEvening) D.Worn += Dt; for (int K = 0; K < Count; ++K) if (One& O = All[size_t(K)]; O.Age > 0.f) { O.Level = std::max(0.f, O.Level - Falls * Dt); Eased(O); } Drop(); return false; }
private:
	void Say(EDressCue C, const One& O) { if (Cues.size() < 32) Cues.push_back({C, O.Id, O.Who}); }
	void Eased(One& O) { if (O.bAsking && O.Level < Calm) { O.bAsking = false; Say(EDressCue::LetsGo, O); } }
	void Drop() { for (int K = 0; K < Count;) if (All[size_t(K)].Age > Forgets) All[size_t(K)] = All[size_t(--Count)]; else ++K; }
	One* Find(const DressEyes& E, bool bMake) { for (int K = 0; K < Count; ++K) if (All[size_t(K)].Id == E.Id) return &All[size_t(K)]; if (!bMake) return nullptr; int At = Count; if (Count < Most) ++Count; else { At = -1; for (int K = 0; K < Most; ++K) if (const One& O = All[size_t(K)]; O.Age > 0.f && (At < 0 || O.Level - O.Age * 0.01f < All[size_t(At)].Level - All[size_t(At)].Age * 0.01f)) At = K; if (At < 0) return nullptr; } All[size_t(At)] = One{E.Id, E.Who}; return &All[size_t(At)]; } // the one who cares least makes room
};

} // namespace nr
