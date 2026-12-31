// Night Deposit core: the hiding places of the city. NRWorld.h makes what stands before them solid, NRHunt.h hides him there.
#pragma once
#include <cstdint>

namespace nr {

enum class ENook : uint8_t { Doorway, Bins, Crates, Yard, Awning };

struct Nook { // where one man on foot can hide, close to a wall
	float X, Y; ENook Kind; const char* Name; float OutX, OutY; // Out: away from the wall. He looks that way
	bool bPiece;                                                // the piece SM_Nook_<Kind> stands there (Art/kit/nooks.py) and its front is solid. Else what the town has already hides him, and he crouches
	// Where the piece stands: the foot of its middle at the wall, and the way its own x runs (its open end)
	float RightX() const { return -OutY; } float RightY() const { return OutX; }
	float PieceX() const { return X + RightX() * 0.38f - OutX * 0.51f; } float PieceY() const { return Y + RightY() * 0.38f - OutY * 0.51f; }
};
constexpr Nook Nooks[] = {{-4.65f, -49.1f, ENook::Crates, "behind the crates", 1.f, 0.f, false}, {-73.1f, -49.1f, ENook::Crates, "behind the crates", 1.f, 0.f, false}, {71.f, -51.83f, ENook::Bins, "behind the dustbins", 0.f, -1.f, true}, {29.98f, 21.5f, ENook::Crates, "behind the crates", -1.f, 0.f, true}, {72.f, 17.1f, ENook::Yard, "in the walled corner", 0.f, -1.f, true},
	{-44.75f, -36.7f, ENook::Crates, "behind the crates", 0.f, 1.f, false}, {-4.98f, 29.f, ENook::Bins, "behind the dustbins", 1.f, 0.f, true}, {-9.f, -37.3f, ENook::Bins, "behind the dustbins", 0.f, 1.f, true}, {92.6f, -32.9f, ENook::Crates, "behind the trunks", 0.f, -1.f, false}, {-41.f, -51.83f, ENook::Yard, "in the walled corner", 0.f, -1.f, true},
	{34.2f, -19.7f, ENook::Awning, "under the awning", 0.f, 1.f, false}, {-74.8f, 67.89f, ENook::Yard, "in the walled corner", 0.f, -1.f, true}, {-40.f, 31.13f, ENook::Crates, "behind the crates", 0.f, 1.f, true}};
constexpr int NookCount = int(sizeof(Nooks) / sizeof(Nooks[0]));
struct NookFront { static constexpr float Off = 0.51f, Side = 0.11f, Long = 0.83f, Deep = 0.19f, High = 1.35f; // the solid front of a piece as seen from his place: so far out, so far towards its open end, half its length, half its depth. Higher up it has gaps to look through
	static constexpr float X(const Nook& N) { return N.X + N.OutX * Off - N.OutY * Side; } static constexpr float Y(const Nook& N) { return N.Y + N.OutY * Off + N.OutX * Side; } };
inline bool NookStands(float X, float Y) { for (const Nook& N : Nooks) if (N.bPiece && (N.X - X) * (N.X - X) + (N.Y - Y) * (N.Y - Y) < 0.25f) return true; return false; } // in a piece he stands and looks out through its gap, elsewhere he crouches

} // namespace nr
