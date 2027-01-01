// The Comet cafe as one sees it while it is open: guests on the stools and in the booth by the window, and the waitress behind the counter. Only a picture: the rules know none of them.
// The waitress follows the small robbery of the till (EScore::CafeTill): while the rules say that her eyes are away she stands at the urn with her back to the room, else she looks over the counter.
// The places are those of the room in Art/kit/buildings.py, cafe(): stools at y 1.52, counter from y 1.95, height 1.05, booth at x -4.1 with its table between y 1.45 and 2.15; the house stands at (37.7, 0).
#pragma once
#include "Core/NRDay.h"
#include "Game/NRPeopleBody.h"

namespace nrp {

constexpr float CafeX = 37.7f, CafeY = 0.f, CafeFloor = .05f;
constexpr int FirstGuest = 941, Waitress = 940; // Person::Id
struct CafeSeat { float X, Y, Top, Board, CupX, CupY; bool bStool, bBack; }; // in the frame of the house, Top: what he sits on, Board: what his arms lie on, both from the floor of the room. bBack: he looks towards the street
constexpr CafeSeat CafeSeats[] = {{.57f, 1.50f, .755f, 1.00f, .72f, 2.15f, true, false}, {-4.10f, 1.02f, .47f, .73f, -4.00f, 1.65f, false, false}, {-4.10f, 2.58f, .47f, .73f, -4.20f, 1.98f, false, true}, {3.03f, 1.50f, .755f, 1.00f, 3.05f, 2.15f, true, false}, {2.21f, 1.50f, .755f, 1.00f, 2.40f, 2.15f, true, false}};
constexpr int CafeSeatCount = int(sizeof(CafeSeats) / sizeof(CafeSeats[0]));
constexpr float CafeFrom = 6.f, CafeTo = 23.f;
inline bool CafeOpen(float Hour) { return nr::CityClock::Within(Hour, CafeFrom, CafeTo); }
inline int CafeGuests(float Hour) { return !CafeOpen(Hour) ? 0 : Hour >= 11.5f && Hour < 14.f ? 5 : Hour >= 9.f && Hour < 11.5f ? 1 : Hour >= 22.5f ? 1 : 3; } // full at noon, the last one before they shut
inline nr::EKind CafeKind(int Seat, int Who) { return Seat == 2 ? nr::EKind::Woman : Seat == 1 ? nr::EKind::Man : (Who * 7 + Seat * 3) % 5 < 2 ? nr::EKind::Woman : nr::EKind::Man; } // in the booth a couple

} // namespace nrp
