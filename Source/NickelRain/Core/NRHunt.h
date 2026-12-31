// Night Deposit core: the hunt as a game of its own, what the player sees of it. Law() in NRDriveLaw.h decides who saw what; this says in which stage they are and how near they are to losing him.
// The bodies are in NRDriveLaw.h.
#pragma once
#include "NRRoom.h"
#include <cstdint>

namespace nr {
class Drive;

enum class EHunt : uint8_t { None, Chase, Lost, Search, GiveUp, Count }; // Chase: they see him. Lost: they drive to where he was last. Search: a circle that grows round that place. GiveUp: car after car turns away
struct HuntWords { const char* Head; const char* Say; };
constexpr HuntWords Hunts[] = {{"", ""}, {"They see you", "Get out of their sight."}, {"Out of sight", "They go to where they saw you last. Be somewhere else."}, {"They search", "Stay out of the circle, or hide."}, {"They are giving up", "Not much longer. Do not show yourself."}};
enum class EHide : uint8_t { None, Near, GoingIn, In, Checked, Count }; // Near: a hiding place is in reach. Checked: an officer looks at it
enum class ENook : uint8_t { Doorway, Bins, Crates, Yard, Awning };

struct Nook { float X, Y; ENook Kind; const char* Name; }; // where one man on foot can hide. The town has these places already; the Game designer may dress them, the place stays
constexpr Nook Nooks[] = {{21.f, -45.f, ENook::Crates, "behind the crates"}, {-70.f, -46.f, ENook::Yard, "the dark yard"}, {71.f, -52.f, ENook::Bins, "behind the dustbins"}, {30.f, 22.f, ENook::Crates, "behind the crates"}, {72.f, 17.f, ENook::Yard, "the dark yard"}, {-49.f, -17.f, ENook::Doorway, "the doorway"}, {-5.f, 30.f, ENook::Bins, "behind the dustbins"},
	{-9.f, -37.f, ENook::Bins, "behind the dustbins"}, {96.f, -18.f, ENook::Doorway, "the doorway"}, {-41.f, -52.f, ENook::Yard, "the dark yard"}, {34.f, -19.f, ENook::Awning, "under the awning"}, {-70.f, 67.f, ENook::Doorway, "the doorway"}, {-40.f, 31.f, ENook::Crates, "behind the crates"}};

struct HuntShow { // for the screen, all float
	float Stage = 0.f, Close = 0.f, LostIn = 0.f;                       // EHunt. Close 0..1: how near they are to losing him. LostIn: seconds until they give up when nobody sees him again
	float SearchX = 0.f, SearchY = 0.f, SearchR = 0.f, Searchers = 0.f; // the circle in which they look, 0 while they see him; officers on foot who look
	float Hide = 0.f, HideX = 0.f, HideY = 0.f, HideIn = 0.f, HideCheck = 0.f; // EHide, place, 0..1 of going in, 0..1 how near the officer is to finding him
	float KnowsCar = 0.f, KnowsFace = 0.f;                              // what they look for: this car, this face or mask
	float Ring = 0.f, Length = 0.f;                                     // Ring 0..1: surrounded, at 1 it is over. Length: seconds since the hunt began
};

struct Pursuit {
	EHunt Stage = EHunt::None; float Length = 0.f, Ring = 0.f, CloseWas = 0.f; EHide Hide = EHide::None; int NookAt = -1; float HideFor = 0.f, Check = 0.f; bool bNear = false;
	bool Hidden() const { return Hide == EHide::In || Hide == EHide::Checked; } // the game holds him in his place while this is true
	void Step(Drive& D);
	HuntShow Show(const Drive& D) const;
};
static_assert(sizeof(HuntShow) == 16 * sizeof(float) && sizeof(Hunts) / sizeof(Hunts[0]) == size_t(EHunt::Count));

} // namespace nr
