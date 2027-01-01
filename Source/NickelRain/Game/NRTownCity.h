// What the city shows of phase 4, step 3, while the rules that know it are not joined yet: who doubts him, which street is still hot, the three buyers. People, screen and town read it from here.
// The rules will fill Doubted and Hot (nr::Doubts in Core/NRDress.h, nr::HotStreets in Core/NRStreets.h); until then testers do: nr.Doubt, nr.Heat, nr.Buyer in NRTownCity.cpp.
#pragma once
#include "Trial/NRTrialRules.h"
#include "Core/NRStores.h"
#include "Core/NRStreets.h"
#include <vector>

namespace nrt {
struct DoubtMark { float X = 0.f, Y = 0.f, Z = 0.f, K = 0.f; }; // K: 0 to 1. The circle stands over his head from a half on
inline std::vector<DoubtMark> Doubted;
inline nr::HotStreets Hot; inline bool bHot = false; // bHot: somebody has filled it
inline int TryDoubt = -1, TryDoubtWho = 0, TryBuyer = -1, TryBuyerDoes = -1, DoubtAsked = 0; // TryDoubt: 0 to 3; Who: 0 a man, 1 an officer. TryBuyerDoes: 0 waits, 1 looks at the piece, 2 nods, 3 shakes the head, 4 counts notes
constexpr float PairApart = .9f; // metres between two officers, as in nr::HotStreets::BeatAt

/** Where the three stand or sit; the man himself stands at nr::Buyers[K].At. Yaw: the way they look. */
struct BuyerSpot { float X, Y, Yaw; bool bSits; };
constexpr BuyerSpot BuyerSpots[3] = {{69.50f, -25.12f, -1.5708f, true}, {-99.95f, -16.55f, -.9f, false}, {13.36f, 12.74f, -.45f, false}};
inline bool BuyerThere(int K, float Hour) { return TryBuyer >= 0 ? K == TryBuyer : nr::CityClock::Within(Hour, nr::Buyers[K].From, nr::Buyers[K].To); }

/** The hot street nearest to him, from this band on; -1 none. */
inline int HotNear(float X, float Y, nr::EBand From, float Most = 90.f) {
	if (!bHot) return -1; int Best = -1; float Near = Most;
	for (int S = 0; S < nr::StreetCount; ++S) if (Hot.BandOf(S) >= From) { const nr::StreetPiece Q = nr::PieceOf(S); const float D = nr::SegmentDistance({X, Y}, Q.A, Q.B); if (D < Near) { Near = D; Best = S; } }
	return Best;
}
} // namespace nrt
