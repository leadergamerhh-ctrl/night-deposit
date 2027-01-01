// The people in the rooms one can look into: the Comet cafe, the lobby of the Lantern hotel, the two newsstands. Only a picture: the rules know none of them.
// Three of them follow the small robberies of the rules (EScore), so that he sees what the words say: the waitress turns to the urn, the clerk of the hotel goes to the elevator to look for a guest, the newsagent serves somebody else.
// The places are those of the models: Art/kit/buildings.py, cafe() at (37.7, 0) and hotel() at (26.7, 0), Art/kit/props.py, newsstand().
#pragma once
#include "Core/NRDay.h"
#include "Game/NRPeopleBody.h"

namespace nrp {

enum class ESit : uint8_t { No, Stool, Bench, Armchair };
struct SitAt { ESit How = ESit::No; float Top = 0.f, Board = 0.f, CupX = 0.f, CupY = 0.f, Fright = 0.f; bool bTalks = false; }; // Top: what he sits on, Board: what his arms lie on, from the floor. Cup: where it is in his own frame, x to his left, y behind him

constexpr float CafeX = 37.7f, CafeY = 0.f, CafeFloor = .05f;
constexpr int Waitress = 940, FirstGuest = 941, HotelClerk = 930, FirstReader = 931, FirstNewsman = 935; // Person::Id
struct CafeSeat { float X, Y, Top, Board, CupX, CupY; bool bStool, bBack; }; // in the frame of the house. bBack: he looks towards the street
constexpr CafeSeat CafeSeats[] = {{.57f, 1.465f, .755f, 1.00f, .72f, 2.15f, true, false}, {-4.10f, 1.02f, .47f, .73f, -4.00f, 1.65f, false, false}, {-4.10f, 2.58f, .47f, .73f, -4.20f, 1.98f, false, true}, {3.03f, 1.465f, .755f, 1.00f, 3.05f, 2.15f, true, false}, {2.21f, 1.465f, .755f, 1.00f, 2.40f, 2.15f, true, false}};
constexpr int CafeSeatCount = int(sizeof(CafeSeats) / sizeof(CafeSeats[0]));
// Somebody stands there while the store is open, and while the rules let him be robbed: those eyes must belong to somebody. So the cafe is what its sign says, open all night but for the hour before six
inline bool Manned(nr::EStore Which, float Hour) { nr::CityClock C; C.Hour = Hour; return C.Open(Which) || C.MayRob(Which); }
inline bool CafeOpen(float Hour) { return Manned(nr::EStore::Cafe, Hour); }
inline int CafeGuests(float Hour) { return !CafeOpen(Hour) ? 0 : Hour >= 11.5f && Hour < 14.f ? 5 : Hour >= 9.f && Hour < 11.5f ? 1 : Hour >= 2.f && Hour < 6.5f ? 0 : Hour >= 22.5f || Hour < 2.f ? 1 : 3; } // full at noon, one who can not sleep after half past ten
inline nr::EKind CafeKind(int Seat, int Who) { return Seat == 2 ? nr::EKind::Woman : Seat == 1 ? nr::EKind::Man : (Who * 7 + Seat * 3) % 5 < 2 ? nr::EKind::Woman : nr::EKind::Man; } // in the booth a couple

// The hotel. The clerk stands between his desk and the keys; when he goes looking he walks round the desk to the elevator and is gone
constexpr float HotelX = 26.7f, HotelY = 0.f, HotelFloor = .54f, ClerkPace = 1.25f;
constexpr nr::Pt ClerkWay[] = {{3.35f, 3.78f}, {1.18f, 3.80f}, {.10f, 4.02f}};
struct Walked { nr::Pt At; float Yaw = 0.f; };
inline float ClerkLong() { return ClerkWay[0].Dist(ClerkWay[1]) + ClerkWay[1].Dist(ClerkWay[2]); }
inline Walked ClerkAfter(float S, bool bBack) { // so many metres from his desk, in the frame of the house; bBack: he comes back
	const float A = ClerkWay[0].Dist(ClerkWay[1]); const int K = S < A ? 0 : 1; const nr::Pt P = ClerkWay[K], D = ClerkWay[K + 1] - P; const float L = P.Dist(ClerkWay[K + 1]), T = std::clamp((S - (K ? A : 0.f)) / L, 0.f, 1.f); return {P + D * T, std::atan2(-D.X, D.Y) + (bBack ? Pi : 0.f)};
}
struct Chair { float X, Y, Yaw; }; // Yaw: where he looks, rules' way
constexpr Chair Chairs[] = {{-2.60f, 2.20f, Pi - .611f}, {-4.70f, 2.30f, Pi + .698f}};
inline int HotelGuests(float Hour) { return Hour >= 1.f && Hour < 6.5f ? 0 : Hour >= 17.f && Hour < 23.f ? 2 : 1; }

struct Newsstand { float X, Y, Yaw; };
constexpr Newsstand Stands[] = {{21.6f, -17.0f, 0.f}, {66.34f, -30.8f, Pi}};
inline bool NewsOpen(float Hour) { return Manned(nr::EStore::Newsstand, Hour); }

} // namespace nrp
