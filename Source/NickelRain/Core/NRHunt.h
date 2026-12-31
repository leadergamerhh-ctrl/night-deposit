// Night Deposit core: the hunt as a game of its own. Law() in NRDriveLaw.h decides who saw what; this says in which stage they are, how near they are to losing him, when they get tired, when he is surrounded, and where he hides.
// The bodies are in NRDriveLaw.h.
#pragma once
#include "NRHeist.h"
#include "NRRoom.h"
#include <cstdint>

namespace nr {
class Drive; struct Auto; struct Walker;

enum class EHunt : uint8_t { None, Chase, Lost, Search, GiveUp, Count }; // Chase: they see him. Lost: they drive to where he was last. Search: a circle that grows round that place. GiveUp: car after car turns away
struct HuntWords { const char* Head; const char* Say; };
constexpr HuntWords Hunts[] = {{"", ""}, {"They see you", "Get out of their sight."}, {"Out of sight", "They go to where they saw you last. Be somewhere else."}, {"They search", "Stay out of the circle, or hide."}, {"They are giving up", "Not much longer. Do not show yourself."}};
enum class EHide : uint8_t { None, Near, GoingIn, In, Checked, Count }; // Near: a hiding place is in reach. Checked: an officer looks at it
enum class ENook : uint8_t { Doorway, Bins, Crates, Yard, Awning };

struct Nook { float X, Y; ENook Kind; const char* Name; float OutX, OutY; bool bScreen; }; // where one man on foot can hide, half a metre from a wall. Out: the open side, away from the wall. bScreen: something to hide behind stands there and is solid: NookScreen below; elsewhere what the town has already is enough
constexpr Nook Nooks[] = {{-4.65f, -49.1f, ENook::Crates, "behind the crates", 1.f, 0.f, false}, {-73.1f, -49.1f, ENook::Crates, "behind the crates", 1.f, 0.f, false}, {71.f, -51.95f, ENook::Bins, "behind the dustbins", 0.f, -1.f, true}, {29.9f, 22.f, ENook::Crates, "behind the crates", -1.f, 0.f, true}, {72.f, 17.f, ENook::Yard, "the dark yard", 0.f, -1.f, false}, {-44.75f, -36.7f, ENook::Crates, "behind the crates", 0.f, 1.f, false}, {-4.7f, 30.f, ENook::Bins, "behind the dustbins", 1.f, 0.f, true},
	{-9.f, -37.15f, ENook::Bins, "behind the dustbins", 0.f, 1.f, true}, {92.6f, -32.9f, ENook::Crates, "behind the trunks", 0.f, -1.f, false}, {-41.f, -52.f, ENook::Yard, "the dark yard", 0.f, -1.f, false}, {34.2f, -19.7f, ENook::Awning, "under the awning", 0.f, 1.f, false}, {-74.8f, 67.6f, ENook::Yard, "the dark corner", 0.f, -1.f, false}, {-40.f, 31.3f, ENook::Crates, "behind the crates", 0.f, 1.f, true}};
struct NookScreen { static constexpr float Off = 0.85f, Long = 0.7f, Deep = 0.35f, High = 1.35f; }; // the thing he hides behind: its middle Off metres from his place on the open side, half its length along the wall, half its depth, and its height
constexpr int NookCount = int(sizeof(Nooks) / sizeof(Nooks[0]));

struct HuntTune { // every number of the hunt itself; those of the cars are in NRDriveTune.h. BOTS balances both
	float Lose = 34.f, PerHeat = 6.f;            // seconds unseen until it is over, and more for each level of heat above 1
	float Glimpse = 1.5f;                        // seen for less than this costs a third of what he has, longer costs all of it
	float Tire = 230.f, Quit = 300.f, Again = 120.f; // no new car and duller eyes; one car stays and the others turn away; an attack sets the clock back to Again
	float Hold = 10.f, Warn = 4.f, Near = 14.f, Round = 5.f, RoundCar = 7.5f, Grip = 1.55f, Tear = 3.6f, Slip = 0.22f; // surrounded: this long in one circle of Round metres (RoundCar in a car: creeping along between them is no way out) with police within Near, the call at Warn. Grip: from the first hand on him to the arrest. Tear: only who runs faster than this tears himself away; a walk does not. Slip: how fast their hold on him fades, in a second
	float Look = 3.4f;                           // an officer looks at a hiding place for 1.4 s to this long; at 3 s he has him
	int Feet = 3;                                // officers on foot who search
	float Fury = 10.f, FuryFar = 25.f, FuryHit = 1.3f, FuryTell = 0.6f; // whoever attacks the police on foot is shot at: for so long after his last blow, from so far, by all who see him, with so much of HitChance (half of it while he runs) and so little warning
	static HuntTune For(EHardness H) {
		HuntTune T; if (H == EHardness::Easy) { T.Lose = 26.f; T.Tire = 180.f; T.Quit = 240.f; T.Look = 3.15f; T.Feet = 2; T.Slip = 0.3f; T.RoundCar = 5.f; } if (H == EHardness::Hard) { T.Lose = 44.f; T.Tire = 280.f; T.Quit = 340.f; T.Look = 3.8f; T.Feet = 4; T.Slip = 0.22f; } return T;
	}
};

struct HuntShow { // for the screen, all float
	float Stage = 0.f, Close = 0.f, LostIn = 0.f;                       // EHunt. Close 0..1: how near they are to losing him. LostIn: seconds until they give up when nobody sees him again
	float SearchX = 0.f, SearchY = 0.f, SearchR = 0.f, Searchers = 0.f; // the circle in which they look, 0 while they see him; officers on foot who look
	float Hide = 0.f, HideX = 0.f, HideY = 0.f, HideIn = 0.f, HideCheck = 0.f; // EHide, place (within 12 m of him, else 0), 0..1 of going in, 0..1 how near the officer is to finding him
	float KnowsCar = 0.f, KnowsFace = 0.f;                              // what they look for: this car, this face or mask
	float Ring = 0.f, Length = 0.f;                                     // Ring 0..1: surrounded, at 1 it is over. Length: seconds since the hunt began
};

struct Pursuit {
	static constexpr float GoIn = 0.8f, NookReach = 1.6f, Calm = 2.f, Find = 3.f, Beside = 2.2f, Every = 0.25f, FaceSeen = 12.f; // hiding: seconds of holding, metres, seconds unseen before it, seconds an officer needs, his distance. FaceSeen: how near they must be to know him in another car
	static constexpr int Marks = 44;
	EHunt Stage = EHunt::None; HuntTune T;
	float Length = 0.f, Age = 0.f, Ring = 0.f;   // Length: the clock that makes them tired, an attack sets it back. Age: since the hunt began
	int Top = 0, Attacks = 0;                    // Top: the heat when the bar began to fill. Attacks: how often he struck in this hunt
	float Glance = 0.f; bool bNear = false, bOther = false, bDrove = false; // Glance: how long they have seen him this time. bOther: he sits in a car nobody has seen him take. bDrove: he was in a car when they saw him last
	EHide Hide = EHide::None; int NookAt = -1; float HideFor = 0.f, Check = 0.f; bool bFresh = false; // bFresh: the key was up since he went in, the next press gets him out
	int Trod = 0; float TrodIn = 0.f, Loose = 0.f, HoldFire = 0.f; bool bHeldFire = false, bWarned = false; // the ring: his last places, four a second
	float FuryFor = 0.f; bool Furious() const { return FuryFor > 0.f; }
	float NextGo = 0.f, Dark = 0.f, NextShun = 0.f; bool bDark = false; // when the next car turns away; standing in an alley with the engine off
	Pt Trodden[Marks];

	bool Hidden() const { return Hide == EHide::In || Hide == EHide::Checked; } // the game holds him in his place while this is true
	bool Seeks() const { return Stage == EHunt::Search || Stage == EHunt::GiveUp; }
	bool Tired() const { return Length > T.Tire; }
	bool Spent() const { return Length > T.Quit; } // one car stays
	float Need() const { return T.Lose + T.PerHeat * float(Spent() ? 0 : std::max(1, Top) - 1); } // seconds the bar takes from empty to full
	float Circle(const Drive& D) const;          // radius in which they look now
	void Fresh() { const HuntTune Keep = T; *this = Pursuit(); T = Keep; }
	void Attack() { ++Attacks; FuryFor = T.Fury; Length = std::min(Length, T.Again); }
	void Saw(Drive& D, bool bHit, float Rate);   // one step of the bar
	void KnowCar(Drive& D);                      // from now on they look for the car he sits in
	void Squeeze(Drive& D);                      // the ring round him
	void Hiding(Drive& D);
	void Lamps(Drive& D);
	void Step(Drive& D);
	HuntShow Show(const Drive& D) const;
};
static_assert(sizeof(HuntShow) == 16 * sizeof(float) && sizeof(Hunts) / sizeof(Hunts[0]) == size_t(EHunt::Count));

} // namespace nr
