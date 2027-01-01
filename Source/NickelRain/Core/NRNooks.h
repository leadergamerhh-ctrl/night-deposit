// Night Deposit core: the hiding places of the city. NRWorld.h makes what stands before them solid, NRHunt.h hides him there.
#pragma once
#include <cstdint>

namespace nr {

enum class ENook : uint8_t { Doorway, Bins, Crates, Yard, Awning };

struct Nook { // where one man on foot can hide, close to a wall
	float X, Y; ENook Kind; const char* Name; float OutX, OutY; // Out: away from the wall. He looks that way
	bool bPiece;                                                // the piece SM_Nook_<Kind> stands there (Art/kit/nooks.py, put there by Content/Python/nr_plan.py) and is solid all through: the rules put him in and take him out. Else what the town has already hides him, and he crouches
	float RightX() const { return -OutY; } float RightY() const { return OutX; } // the way the x of the piece runs, to its open end
	float DoorX() const { return X + RightX() * 0.9f + OutX * 1.15f; } float DoorY() const { return Y + RightY() * 0.9f + OutY * 1.15f; } // before the open end: there he comes out
	float LookX() const { return X + OutX * (bPiece ? 0.85f : 0.f); } float LookY() const { return Y + OutY * (bPiece ? 0.85f : 0.f); } // whoever sees this point from close by can look in
	// the foot of its middle at the wall
	float PieceX() const { return X + RightX() * 0.38f - OutX * 0.51f; } float PieceY() const { return Y + RightY() * 0.38f - OutY * 0.51f; }
};
constexpr Nook Nooks[] = {{-4.65f, -49.1f, ENook::Crates, "behind the crates", 1.f, 0.f, false}, {-73.1f, -49.1f, ENook::Crates, "behind the crates", 1.f, 0.f, false}, {71.f, -51.83f, ENook::Bins, "behind the dustbins", 0.f, -1.f, true}, {29.98f, 21.5f, ENook::Crates, "behind the crates", -1.f, 0.f, true}, {72.f, 17.1f, ENook::Yard, "in the walled corner", 0.f, -1.f, true},
	{-44.75f, -36.7f, ENook::Crates, "behind the crates", 0.f, 1.f, false}, {-4.98f, 29.f, ENook::Bins, "behind the dustbins", 1.f, 0.f, true}, {-9.f, -37.3f, ENook::Bins, "behind the dustbins", 0.f, 1.f, true}, {92.6f, -32.9f, ENook::Crates, "behind the trunks", 0.f, -1.f, false}, {-41.f, -51.83f, ENook::Yard, "in the walled corner", 0.f, -1.f, true},
	{28.3f, -19.68f, ENook::Doorway, "in the dark doorway", 0.f, 1.f, true}, {-74.8f, 67.89f, ENook::Yard, "in the walled corner", 0.f, -1.f, true}, {-40.f, 31.13f, ENook::Crates, "behind the crates", 0.f, 1.f, true}};
constexpr int NookCount = int(sizeof(Nooks) / sizeof(Nooks[0]));
struct NookBox { static constexpr float Off = 0.095f, Side = 0.38f, Long = 1.1f, Deep = 0.605f, High = 2.05f; // a piece as the rules know it, seen from his place: its middle so far out and so far towards its open end, half its length, half its depth
	static constexpr float X(const Nook& N) { return N.X + N.OutX * Off - N.OutY * Side; } static constexpr float Y(const Nook& N) { return N.Y + N.OutY * Off + N.OutX * Side; } };
// Behind the counter of the Comet, for who owns a share of it (Drive::bCafe). It is no place of the list above: nobody else knows it, no officer picks it to look into; but one who followed him in and stands before the counter sees him.
constexpr Nook CafeNook = {41.6f, 3.05f, ENook::Crates, "behind the counter", 0.f, -1.f, false};
constexpr const Nook& NookOf(int K) { return K == NookCount ? CafeNook : Nooks[K]; } // the number as HideIn and the other cues of the hunt have it in Who
inline bool NookStands(float X, float Y) { for (const Nook& N : Nooks) if (N.bPiece && (N.X - X) * (N.X - X) + (N.Y - Y) * (N.Y - Y) < 0.25f) return true; return false; } // in a piece he stands and looks out through its gap, elsewhere he crouches

} // namespace nr
