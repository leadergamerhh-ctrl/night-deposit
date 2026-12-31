// Night Deposit core: the hiding places of the city. NRWorld.h makes what stands before them solid, NRHunt.h hides him there.
#pragma once
#include <cstdint>

namespace nr {

enum class ENook : uint8_t { Doorway, Bins, Crates, Yard, Awning };

struct Nook { float X, Y; ENook Kind; const char* Name; float OutX, OutY; bool bScreen; }; // where one man on foot can hide, half a metre from a wall. Out: the open side, away from the wall. bScreen: something to hide behind stands there and is solid: NookScreen below; elsewhere what the town has already is enough
constexpr Nook Nooks[] = {{-4.65f, -49.1f, ENook::Crates, "behind the crates", 1.f, 0.f, false}, {-73.1f, -49.1f, ENook::Crates, "behind the crates", 1.f, 0.f, false}, {71.f, -51.95f, ENook::Bins, "behind the dustbins", 0.f, -1.f, true}, {29.9f, 22.f, ENook::Crates, "behind the crates", -1.f, 0.f, true}, {72.f, 17.f, ENook::Yard, "the dark yard", 0.f, -1.f, false}, {-44.75f, -36.7f, ENook::Crates, "behind the crates", 0.f, 1.f, false}, {-4.7f, 30.f, ENook::Bins, "behind the dustbins", 1.f, 0.f, true},
	{-9.f, -37.15f, ENook::Bins, "behind the dustbins", 0.f, 1.f, true}, {92.6f, -32.9f, ENook::Crates, "behind the trunks", 0.f, -1.f, false}, {-41.f, -52.f, ENook::Yard, "the dark yard", 0.f, -1.f, false}, {34.2f, -19.7f, ENook::Awning, "under the awning", 0.f, 1.f, false}, {-74.8f, 67.6f, ENook::Yard, "the dark corner", 0.f, -1.f, false}, {-40.f, 31.3f, ENook::Crates, "behind the crates", 0.f, 1.f, true}};
struct NookScreen { static constexpr float Off = 0.8f, Long = 0.7f, Deep = 0.27f, High = 1.35f; }; // the thing he hides behind: its middle Off metres from his place on the open side, half its length along the wall, half its depth, and its height
constexpr int NookCount = int(sizeof(Nooks) / sizeof(Nooks[0]));

} // namespace nr
