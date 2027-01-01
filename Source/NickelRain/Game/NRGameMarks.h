// The whole game in Unreal, the part without Unreal in it: what stands on the map now. The screen draws it, on the big map and at the edge of the picture; here is only what, where and how far.
//   std::vector<nrg::MapMark> L;  nrg::MarksOf(Game, L);   each picture. Empty in a cinematic sequence and in the gray room
#pragma once
#include "Game/NRGameFlow.h"

namespace nrg {

enum class EMapMark : uint8_t { Rob, Visit, Shut, Home, Bed, HisCar, Search, LastSeen, Hide, Roadblock, Till, Task, Goal, CrewCar, Way, Shop, Wash, Count }; // Shop: a counter he knows, Value: the hour it opens, 0 while it is open. Wash: his own car wash
struct MapMark {
	EMapMark What; float X = 0.f, Y = 0.f;
	float Round = 0.f;             // metres, for a circle on the ground: the search. 0: a point
	float Value = 0.f;             // Shut: the hour from which it goes. Hide: 0..1 how near an officer is to finding him. Search: 0..1 how near they are to giving up. Way: 0..1 cleared
	const char* Name = "";         // plain words for the big map
};
inline const char* TillName(int K) { constexpr const char* L[] = {"The till of the Comet cafe", "The desk of the hotel", "The newsstand", "The truck"}; return L[std::clamp(K, 0, 3)]; }

inline void MarksOf(const Flow& G, std::vector<MapMark>& L) {
	L.clear(); const State& S = G.World.Latest(); const Road& D = S.Drive; const nr::HuntShow& H = D.Hunt; if (!G.World.Ready() || G.bGray || G.Rolling() || (G.Screen != EScreen::Roam && G.Screen != EScreen::Job)) return;
	const auto Add = [&L](EMapMark W, float X, float Y, const char* N, float Round = 0.f, float Value = 0.f) { L.push_back({W, X, Y, Round, Value, N}); }; const bool bRoam = G.Screen == EScreen::Roam, bWay = !bRoam && S.StageOf() == nr::EJobStage::Getaway, bWanted = D.Heat > 0.f; constexpr nr::Pt Door = nr::jobmap::FrontDoor;
	if (bRoam || bWay) Add(EMapMark::Home, D.HomeX, D.HomeY, "Bell and Son, home");
	if (bRoam) {
		if (G.Clock.MayRob(nr::EStore::Moreau)) Add(EMapMark::Rob, Door.X, Door.Y, "Moreau's Loans, shut for the night"); else if (G.Clock.Visits()) Add(EMapMark::Visit, Door.X, Door.Y, "Moreau's Loans, open"); else Add(EMapMark::Shut, Door.X, Door.Y, "Moreau's Loans", 0.f, nr::CityClock::RobFrom);
		if (const nr::World::Place* B = G.World.Town()->Find("home_bed"); B && !bWanted) Add(EMapMark::Bed, B->At.X, B->At.Y, "Your bed");
		for (int K = 0; K < 4; ++K) if (D.Scores[K].State == float(int(nr::EScoreState::Ready)) && (K == 3 || G.Clock.MayRob(nr::EStore(K + 1)))) Add(EMapMark::Till, D.Scores[K].X, D.Scores[K].Y, TillName(K));
	}
	if (bRoam && !bWanted) for (const nr::StoreSpot& Q : nr::StoreSpots) { const bool bWash = Q.Store == nr::EStore::Count; if (bWash ? !(G.Owned.Business & nr::CarWash) : !(G.Owned.Shops >> int(Q.Store) & 1u)) continue; const auto* P = G.World.Town()->Find(Q.Id); const bool bOpen = bWash || G.Clock.Open(Q.Store); Add(bWash ? EMapMark::Wash : EMapMark::Shop, P ? P->At.X : Q.X, P ? P->At.Y : Q.Y, bWash ? "Your car wash" : Q.Store == nr::EStore::Hardware ? "Hardware shop" : Q.Store == nr::EStore::GunSeller ? "The gun seller, a back door" : "Scrapyard", 0.f, bOpen ? 0.f : nr::StoreHours[size_t(Q.Store)].Open); }
	if (const nr::Drive* R = G.World.Streets(); (bRoam || bWay) && R && !S.Driving() && R->HisCar >= 0) for (const CarPic& C : S.Cars) if (C.Id == R->HisCar && !C.Has(CarDead)) { Add(EMapMark::HisCar, C.X, C.Y, "Your car"); break; }
	if (bWanted && (bRoam || bWay)) {
		if (H.SearchR > 0.f) Add(EMapMark::Search, H.SearchX, H.SearchY, "They look for you here", H.SearchR, H.Close); else if (D.Seen <= 0.f) Add(EMapMark::LastSeen, D.LastX, D.LastY, "They saw you here last");
		if (!S.Driving()) for (const nr::Nook& Q : nr::Nooks) if (std::hypot(Q.X - S.X, Q.Y - S.Y) < 90.f) Add(EMapMark::Hide, Q.X, Q.Y, Q.Name, 0.f, std::hypot(Q.X - H.HideX, Q.Y - H.HideY) < 1.f ? H.HideCheck : 0.f);
		if (const nr::Drive* R = G.World.Streets(); R && R->bCafe && !S.Driving() && std::hypot(nr::CafeNook.X - S.X, nr::CafeNook.Y - S.Y) < 90.f) Add(EMapMark::Hide, nr::CafeNook.X, nr::CafeNook.Y, nr::CafeNook.Name, 0.f, std::hypot(nr::CafeNook.X - H.HideX, nr::CafeNook.Y - H.HideY) < 1.f ? H.HideCheck : 0.f);
		if (D.Block > 0.f) Add(EMapMark::Roadblock, D.BlockX, D.BlockY, "Roadblock");
	}
	if (!bRoam && !bWay && !G.Visiting()) {
		if (S.Plan.Bar > 0.f && S.Plan.BarDone < 1.f) Add(EMapMark::Way, S.Plan.BarX, S.Plan.BarY, S.Plan.Bar < 1.5f ? "A van in the way of our car" : "A locked gate in the way of our car", 0.f, S.Plan.BarDone); if (S.CarState >= 1.f) Add(EMapMark::CrewCar, S.CarX, S.CarY, "Our car");
	}
	if (!bRoam) { if (S.Plan.Task > 0.f) Add(EMapMark::Task, S.Plan.TaskX, S.Plan.TaskY, "Do this first"); else if (S.Goal > 0.f && !bWay) Add(EMapMark::Goal, S.GoalX, S.GoalY, "Your task"); }
}

} // namespace nrg
