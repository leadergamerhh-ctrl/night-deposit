// Night Deposit core: the open district and the shop as one place to walk, look, hide and drive in.
#pragma once
#include "NRDistrictMap.h"
#include "NRNooks.h"
#include "NRRoom.h"
#include <cstring>
#include <functional>
#include <memory>

namespace nr {

// The plain gray test room: x 30 to 112, y 22 to 60, far from the shop so that nothing of the city touches it. Open it with World(Room, true) or nj_start with bag -9.
namespace graymap {
struct Mark { float X, Y, Z, Yaw, Size; const char* Text; };      // big words and numbers. Yaw 0 reads for somebody who looks along +y; Z below 0.05: painted on the floor
struct Station { const char* Id; float X, Y, Yaw; };              // where a test or a person starts, and which way to look
constexpr district::BoxDef Boxes[] = {                             // kind 0 wall, 1 block, 5 slope: rises along its own x axis from Z0 to Z1
	{29.85f, 41.f, 0.f, 0.15f, 19.3f, 0.f, 3.2f, 0, 0}, {71.f, 21.85f, 0.f, 41.3f, 0.15f, 0.f, 3.2f, 0, 0}, {71.f, 60.15f, 0.f, 41.3f, 0.15f, 0.f, 3.2f, 0, 0}, {112.15f, 41.f, 0.f, 0.15f, 19.3f, 0.f, 3.2f, 0, 0},
	{62.f, 25.f, 0.f, 0.15f, 3.f, 0.f, 3.2f, 0, 0}, {62.f, 46.f, 0.f, 0.15f, 14.f, 0.f, 3.2f, 0, 0},                                                              // the wall to the yard, with its gate
	{33.f, 25.6f, 0.f, 2.4f, 0.15f, 0.f, 1.f, 1, 0}, {36.f, 42.f, 0.f, 0.1f, 15.f, 0.f, 1.f, 1, 0},                                                              // shooting bench, long low wall
	{42.f, 28.f, 0.f, 0.8f, 0.025f, 0.f, 2.6f, 0, 0}, {45.f, 28.f, 0.f, 0.8f, 0.05f, 0.f, 2.6f, 0, 0}, {48.f, 28.f, 0.f, 0.8f, 0.1f, 0.f, 2.6f, 0, 0}, {51.f, 28.f, 0.f, 0.8f, 0.2f, 0.f, 2.6f, 0, 0}, // thickness
	{43.025f, 32.f, 0.f, 2.025f, 0.075f, 0.f, 2.6f, 0, 0}, {47.975f, 32.f, 0.f, 2.025f, 0.075f, 0.f, 2.6f, 0, 0}, {45.5f, 32.f, 0.f, 0.45f, 0.075f, 2.1f, 2.6f, 0, 0},           // doorway
	{52.1f, 32.f, 0.f, 1.1f, 0.1f, 0.f, 2.6f, 0, 0}, {55.9f, 32.f, 0.f, 1.1f, 0.1f, 0.f, 2.6f, 0, 0}, {54.f, 32.f, 0.f, 0.8f, 0.1f, 0.f, 0.9f, 1, 0}, {54.f, 32.f, 0.f, 0.8f, 0.1f, 2.2f, 2.6f, 0, 0}, // sill
	{41.9f, 37.55f, 0.f, 0.1f, 3.55f, 0.f, 2.6f, 0, 0}, {43.f, 37.f, 0.f, 0.1f, 3.f, 0.f, 2.6f, 0, 0}, {43.9f, 41.f, 0.f, 2.1f, 0.1f, 0.f, 2.6f, 0, 0}, {44.5f, 39.9f, 0.f, 1.5f, 0.1f, 0.f, 2.6f, 0, 0}, // corridor with a bend
	{47.9f, 35.5f, 0.f, 0.1f, 1.5f, 0.f, 1.45f, 0, 0}, {49.3f, 35.5f, 0.f, 0.1f, 1.5f, 0.f, 1.45f, 0, 0}, {48.6f, 35.5f, 0.f, 0.6f, 1.5f, 1.25f, 1.45f, 0, 0},                     // crawl
	{53.f, 36.f, 0.f, 2.f, 2.f, 1.95f, 2.15f, 0, 0}, {51.1f, 34.1f, 0.f, 0.1f, 0.1f, 0.f, 1.95f, 0, 0}, {54.9f, 34.1f, 0.f, 0.1f, 0.1f, 0.f, 1.95f, 0, 0}, {51.1f, 37.9f, 0.f, 0.1f, 0.1f, 0.f, 1.95f, 0, 0}, {54.9f, 37.9f, 0.f, 0.1f, 0.1f, 0.f, 1.95f, 0, 0}, // low ceiling
	{48.15f, 43.f, 0.f, 0.15f, 1.f, 0.f, 0.17f, 1, 0}, {48.45f, 43.f, 0.f, 0.15f, 1.f, 0.f, 0.34f, 1, 0}, {48.75f, 43.f, 0.f, 0.15f, 1.f, 0.f, 0.51f, 1, 0}, {49.05f, 43.f, 0.f, 0.15f, 1.f, 0.f, 0.68f, 1, 0}, {49.35f, 43.f, 0.f, 0.15f, 1.f, 0.f, 0.85f, 1, 0},
	{49.65f, 43.f, 0.f, 0.15f, 1.f, 0.f, 1.02f, 1, 0}, {49.95f, 43.f, 0.f, 0.15f, 1.f, 0.f, 1.19f, 1, 0}, {50.25f, 43.f, 0.f, 0.15f, 1.f, 0.f, 1.36f, 1, 0}, {50.55f, 43.f, 0.f, 0.15f, 1.f, 0.f, 1.53f, 1, 0}, {50.85f, 43.f, 0.f, 0.15f, 1.f, 0.f, 1.7f, 1, 0},
	{51.15f, 43.f, 0.f, 0.15f, 1.f, 0.f, 1.87f, 1, 0}, {51.45f, 43.f, 0.f, 0.15f, 1.f, 0.f, 2.04f, 1, 0}, {51.75f, 43.f, 0.f, 0.15f, 1.f, 0.f, 2.21f, 1, 0}, {53.55f, 43.f, 0.f, 1.65f, 2.f, 0.f, 2.38f, 1, 0}, {58.15f, 43.f, 180.f, 2.95f, 1.f, 0.f, 2.38f, 5, 0}, // steps, platform, slope of 22 degrees
	{42.2f, 48.6f, 0.f, 0.6f, 0.6f, 0.f, 0.3f, 1, 0}, {43.8f, 48.6f, 0.f, 0.6f, 0.6f, 0.f, 0.5f, 1, 0}, {45.4f, 48.6f, 0.f, 0.6f, 0.6f, 0.f, 0.7f, 1, 0}, {47.f, 48.6f, 0.f, 0.6f, 0.6f, 0.f, 0.9f, 1, 0}, {48.6f, 48.6f, 0.f, 0.6f, 0.6f, 0.f, 1.1f, 1, 0}, {50.2f, 48.6f, 0.f, 0.6f, 0.6f, 0.f, 1.3f, 1, 0}, {51.8f, 48.6f, 0.f, 0.6f, 0.6f, 0.f, 1.6f, 1, 0}, // ledges
	{54.4f, 48.6f, 0.f, 0.7f, 0.15f, 0.f, 0.6f, 1, 0}, {56.2f, 48.6f, 0.f, 0.7f, 0.15f, 0.f, 0.9f, 1, 0}, {58.f, 48.6f, 0.f, 0.7f, 0.15f, 0.f, 1.1f, 1, 0}, {59.8f, 48.6f, 0.f, 0.7f, 0.15f, 0.f, 1.2f, 1, 0},                                                         // low walls
	{42.25f, 54.f, 0.f, 0.75f, 0.75f, 0.f, 0.9f, 1, 0}, {43.75f, 54.f, 0.f, 0.75f, 0.75f, 0.f, 1.8f, 1, 0}, {46.f, 54.f, 0.f, 1.5f, 1.5f, 0.f, 2.7f, 1, 0},          // climb point
	{52.5f, 53.f, 0.f, 1.5f, 0.1f, 0.f, 2.6f, 0, 0}, {57.5f, 53.f, 0.f, 1.25f, 0.15f, 0.f, 1.f, 1, 0},                                                           // corner to lean from, low cover
	{65.8f, 58.f, 0.f, 0.1f, 2.f, 0.f, 1.f, 0, 0}, {69.f, 58.f, 0.f, 0.1f, 2.f, 0.f, 1.f, 0, 0}, {108.f, 36.f, 0.f, 0.05f, 2.f, 0.f, 1.2f, 0, 0}, {104.f, 43.f, 0.f, 0.15f, 0.15f, 0.f, 2.6f, 0, 0}, {68.5f, 47.f, 0.f, 2.5f, 1.6f, 0.f, 0.5f, 5, 0}}; // yard: bay, thin wall, post, ramp
constexpr district::CarDef Cars[] = {{{68.f, 30.f}, {1.f, 0.f}, 0}};
constexpr district::XY Cones[] = {{76.f, 30.f}, {89.f, 30.f}, {102.f, 30.f}, {84.f, 38.f}, {100.f, 38.f}, {84.f, 48.f}, {100.f, 48.f}};
constexpr float WetPatch[] = {84.f, 38.f, 100.f, 48.f}; // x0, y0, x1, y1
constexpr district::XY Targets[] = {{31.6f, 30.f}, {33.f, 40.f}, {34.4f, 55.f}, {53.7f, 58.5f}, {57.5f, 58.5f}}; // 5, 15 and 30 m from the line at y 25, one behind the corner, one behind the low cover
constexpr struct { district::XY At; int Kind; } Bags[] = {{{43.6f, 23.6f}, 1}, {{43.6f, 24.6f}, 2}, {{65.f, 33.5f}, 4}}; // cash, silver, furs
constexpr Station Stations[] = {{"start", 38.2f, 23.4f, 0.f}, {"track", 38.2f, 25.f, 0.f}, {"range", 33.f, 25.f, 0.f}, {"bags", 42.5f, 23.f, -1.5708f}, {"thin", 42.f, 26.6f, 0.f}, {"door", 45.5f, 30.4f, 0.f}, {"sill", 54.f, 30.6f, 0.f}, {"corridor", 42.45f, 33.2f, 0.f}, {"crawl", 48.6f, 33.f, 0.f}, {"ceiling", 53.f, 33.f, 0.f},
	{"steps", 47.f, 43.f, -1.5708f}, {"slope", 61.45f, 43.f, 1.5708f}, {"drop", 53.55f, 43.f, 0.f}, {"ledges", 42.2f, 46.f, -0.7f}, {"walls", 54.4f, 46.8f, 0.f}, {"climb", 40.9f, 54.f, -1.5708f}, {"corner", 53.72f, 52.6f, 0.f}, {"cover", 57.5f, 52.5f, 0.f}, {"yard", 67.2f, 31.8f, -1.9f}};
constexpr Mark Marks[] = {{33.f, 25.44f, 0.5f, 0.f, 0.3f, "SHOOT"}, {31.6f, 28.9f, 0.f, 0.f, 0.9f, "5"}, {33.f, 38.6f, 0.f, 0.f, 1.4f, "15"}, {34.4f, 52.6f, 0.f, 0.f, 2.f, "30"},
	{39.4f, 25.f, 0.f, 0.f, 1.1f, "0"}, {39.4f, 30.f, 0.f, 0.f, 1.1f, "5"}, {39.4f, 35.f, 0.f, 0.f, 1.1f, "10"}, {39.4f, 40.f, 0.f, 0.f, 1.1f, "15"}, {39.4f, 45.f, 0.f, 0.f, 1.1f, "20"}, {39.4f, 50.f, 0.f, 0.f, 1.1f, "25"}, {39.4f, 55.f, 0.f, 0.f, 1.1f, "30"},
	{45.5f, 23.f, 0.f, -1.5708f, 0.7f, "3 m"}, {48.5f, 23.f, 0.f, -1.5708f, 0.7f, "6 m"}, {42.f, 27.94f, 2.2f, 0.f, 0.26f, "5 cm"}, {45.f, 27.92f, 2.2f, 0.f, 0.26f, "10 cm"}, {48.f, 27.87f, 2.2f, 0.f, 0.26f, "20 cm"}, {51.f, 27.77f, 2.2f, 0.f, 0.26f, "40 cm"},
	{45.5f, 31.9f, 2.36f, 0.f, 0.26f, "0.9 x 2.1"}, {54.f, 31.87f, 0.5f, 0.f, 0.3f, "0.9"}, {42.45f, 34.4f, 0.f, 0.f, 0.6f, "0.9"}, {48.6f, 33.98f, 1.35f, 0.f, 0.16f, "1.25"}, {53.f, 33.98f, 2.05f, 0.f, 0.17f, "1.95"},
	{47.4f, 43.f, 0.f, -1.5708f, 0.4f, "2.4"}, {53.55f, 40.97f, 1.6f, 0.f, 0.5f, "2.4"}, {61.4f, 43.f, 0.f, 1.5708f, 0.4f, "22\u00b0"},
	{42.2f, 47.4f, 0.f, 0.f, 0.6f, "0.3"}, {43.8f, 47.4f, 0.f, 0.f, 0.6f, "0.5"}, {45.4f, 47.4f, 0.f, 0.f, 0.6f, "0.7"}, {47.f, 47.4f, 0.f, 0.f, 0.6f, "0.9"}, {48.6f, 47.4f, 0.f, 0.f, 0.6f, "1.1"}, {50.2f, 47.4f, 0.f, 0.f, 0.6f, "1.3"}, {51.8f, 47.4f, 0.f, 0.f, 0.6f, "1.6"},
	{54.4f, 47.6f, 0.f, 0.f, 0.6f, "0.6"}, {56.2f, 47.6f, 0.f, 0.f, 0.6f, "0.9"}, {58.f, 47.6f, 0.f, 0.f, 0.6f, "1.1"}, {59.8f, 47.6f, 0.f, 0.f, 0.6f, "1.2"}, {41.47f, 54.f, 0.55f, -1.5708f, 0.3f, "0.9"}, {42.97f, 54.f, 1.4f, -1.5708f, 0.3f, "1.8"}, {44.47f, 54.f, 2.3f, -1.5708f, 0.3f, "2.7"},
	{45.4f, 47.97f, 0.4f, 0.f, 0.36f, "0.7"}, {47.f, 47.97f, 0.55f, 0.f, 0.36f, "0.9"}, {48.6f, 47.97f, 0.7f, 0.f, 0.36f, "1.1"}, {50.2f, 47.97f, 0.85f, 0.f, 0.36f, "1.3"}, {51.8f, 47.97f, 1.1f, 0.f, 0.36f, "1.6"}, {56.2f, 48.42f, 0.6f, 0.f, 0.36f, "0.9"}, {58.f, 48.42f, 0.75f, 0.f, 0.36f, "1.1"}, {59.8f, 48.42f, 0.85f, 0.f, 0.36f, "1.2"}, 
	{52.5f, 52.88f, 1.9f, 0.f, 0.3f, "LEAN"}, {57.5f, 52.83f, 0.6f, 0.f, 0.3f, "1.0"}, {70.f, 52.2f, 0.f, 0.f, 1.6f, "0"}, {80.f, 52.2f, 0.f, 0.f, 1.6f, "10"}, {90.f, 52.2f, 0.f, 0.f, 1.6f, "20"}, {100.f, 52.2f, 0.f, 0.f, 1.6f, "30"}, {110.f, 52.2f, 0.f, 0.f, 1.6f, "40"},
	{78.f, 27.9f, 0.f, 0.f, 1.4f, "8 m"}, {92.f, 43.f, 0.f, 0.f, 2.4f, "WET"}, {67.4f, 54.8f, 0.f, 0.f, 1.2f, "3.0"}};
}

struct Spot { Pt At; Pt Face; float Z = 0.f; int Kind = 0; }; // cover: 1 low, 2 tall corner. Spawns: 0 on foot, 1 by car. Posts: 0 window, 1 roof

class World {
public:
	struct Lane { Pt A, B; int Next[3]; float Speed; bool bWalk; int Junction; bool bNorthSouth; int Kind; int From = -1; }; // Next: straight, left, right or -1. Kind: 0 street, 1 crossing or turn, 2 back lane: alley, yard, garage. A back lane that ends on a street lane does so anywhere along it; one that leaves a street lane names it in From
	struct Car { Pt At, Face; int Model; bool bHere; int Who = 1; };                                                        // Model as in district::CarDef
	struct Place { const char* Id; const char* Name; Pt At, Face; int Kind; };                                 // 0 job, 1 hideout, 2 small score, 3 call box, 4 secret, 5 other, 6 a job for later, 7 where one of the crew waits, 8 inside the garage

	Room& Shop;                                     // doors, power, smoke inside, as today
	bool bShutterOpen = false, bBackOpen = false;   // the shop's street and back doors
	bool bSafeOpen = false, bGrateOpen = false, bDrill = false; // what else opens in the shop, and whether the drill hangs on the safe. The job sets them
	bool bRain = false;                             // set by whoever runs the weather; Wet() asks it
	const bool bGray;                               // the plain test room instead of the city
	static constexpr float Body = 0.27f, StepUp = 0.30f, LeafGap = 0.22f, SwingGap = 0.20f; // LeafGap: how close he comes to a leaf that stands. SwingGap: how close one that moves comes to him

	explicit World(Room& InShop, bool bInGray = false) : Shop(InShop), bGray(bInGray), Map(Base(bInGray)) {
		const auto Put = [&](const district::CarDef& C) { CarList.push_back(Car{ToPt(C.At), ToPt(C.Face), C.Model, true}); };
		if (bGray) for (const auto& C : graymap::Cars) Put(C); else for (const auto& C : district::Cars) Put(C);
		Planned = CarList.size(); Hide();
	}

	bool Inside(Pt P) const { return !bGray && std::fabs(P.X) < 4.2f && P.Y > 0.f && P.Y < 11.f; }
	bool Home(Pt P) const { if (bGray) return false; for (const auto& H : district::Home) if (P.X > H[0] && P.X < H[2] && P.Y > H[1] && P.Y < H[3]) return true; return false; } // in the crew's garage or its shooting lane
	static bool Roofed(Pt P) { const auto In = [P](const float* R) { return P.X > R[0] && P.X < R[2] && P.Y > R[1] && P.Y < R[3]; }; static constexpr float Cafe[4] = {33.f, 0.05f, 42.4f, 4.f}; return In(district::Home[0]) || In(district::Floors[0]) || In(Cafe); } // in one of the other rooms of the city one can walk into: garage, hotel, café. Dry whatever the weather
	bool OnRoad(Pt P) const { if (bGray) return false; for (const auto& R : district::Roads) if (P.X > R[0].X && P.X < R[1].X && P.Y > R[0].Y && P.Y < R[1].Y) return true; return false; }
	bool Corner(Pt P) const { if (bGray) return false; for (const auto& A : district::Roads) if (A[1].X - A[0].X > A[1].Y - A[0].Y && P.X > A[0].X && P.X < A[1].X) for (const auto& B : district::Roads) if (B[1].X - B[0].X < B[1].Y - B[0].Y && P.Y > B[0].Y && P.Y < B[1].Y) { const float U = 2.4f - std::max(B[0].X - P.X, P.X - B[1].X), V = 2.4f - std::max(A[0].Y - P.Y, P.Y - A[1].Y); if (U > 0.f && U < 2.4f && V > 0.f && V < 2.4f && U * U + V * V > 5.76f) return true; } return false; } // the kerb goes round the corner
	float Dropped(Pt P) const { // how much lower the pavement is where the kerb goes down for prams, two at every corner
		for (const auto& A : district::Roads) if (A[1].X - A[0].X > A[1].Y - A[0].Y && P.X > A[0].X && P.X < A[1].X) for (const auto& B : district::Roads) if (B[1].X - B[0].X < B[1].Y - B[0].Y && P.Y > B[0].Y && P.Y < B[1].Y) {
			const float X = std::fabs(P.X - (B[0].X + B[1].X) * 0.5f), Y = std::fabs(P.Y - (A[0].Y + A[1].Y) * 0.5f), V = std::max(X, Y) - 8.98f, T = (std::min(X, Y) - 6.f) / 1.55f; if (T > 0.f && V < 0.98f) return 0.15f * std::max(0.f, 1.f - T - std::max(0.f, std::fabs(V) - 0.36f) / 0.62f); } return 0.f; }
	float Ground(Pt P) const { if (bGray) return 0.f; for (const auto& F : district::Floors) if (P.X > F[0] && P.X < F[2] && P.Y > F[1] && P.Y < F[3]) return F[4]; return OnRoad(P) || Corner(P) ? -0.13f : -Dropped(P); } // pavement and shop floor are 0, a hotel lobby lies higher
	bool Free(Pt P, float Radius = Body) const {
		if (Inside(P)) return Doorway(P) || (Shop.Free(P, Radius < 0.2f) && Joined(P));
		if (P.X < district::MinX || P.Y < district::MinY || P.X > district::MaxX || P.Y > district::MaxY) return false;
		return !Touch(P, Radius);
	}
	// The nearest place a person can stand.
	Pt Nearest(Pt P) const {
		if (Free(P)) return P;
		if (Inside(P)) { // the nearest square that has a way out: a few free ones lie enclosed behind furniture
			const Pt Q = Shop.Nearest(P); if (Joined(Q)) return Q; Pt Best = Q; float D = 1e9f;
			for (int Y = 0; Y < Room::NY; ++Y) for (int X = 0; X < Room::NX; ++X) { const Pt S{pawnshop::MinX + (float(X) + 0.5f) * Room::Cell, pawnshop::MinY + (float(Y) + 0.5f) * Room::Cell}; if (S.Dist(P) < D && Joined(S) && Shop.Free(S)) { D = S.Dist(P); Best = S; } }
			return Best;
		}
		P.X = std::clamp(P.X, district::MinX + 0.5f, district::MaxX - 0.5f); P.Y = std::clamp(P.Y, district::MinY + 0.5f, district::MaxY - 0.5f);
		for (float R = 0.1f; R < 30.f; R += R < 1.f ? 0.1f : 0.4f) {
			const int N = int(6.f + R * 12.f);
			for (int K = 0; K < N; ++K) { const float A = 6.2832f * float(K) / float(N); const Pt Q{P.X + R * std::cos(A), P.Y + R * std::sin(A)}; if (!Inside(Q) && Free(Q)) return Q; }
		}
		return P;
	}
	// Can he walk from here to the rest of the town? Not from a hole between boxes, nor from outside the town. Cars that were parked later are not counted.
	bool Linked(Pt P) const { if (bGray) return Free(P); if (Inside(P)) return Joined(P) && Shop.Free(P, true); if (!Free(P, 0.25f)) return false; const int X = int((P.X - district::MinX) / Fine), Y = int((P.Y - district::MinY) / Fine); for (int J = Y - 1; J <= Y + 1; ++J) for (int I = X - 1; I <= X + 1; ++I) if (I >= 0 && J >= 0 && I < Map->NX && J < Map->NY && (*Map->Main)[size_t(J * Map->NX + I)]) return true; return false; }
	// Where somebody goes who ended up where nobody can be: the nearest place that Linked() likes.
	Pt Rescue(Pt P) const {
		if (Linked(P)) return P; if (bGray) return Nearest(P);
		for (float R = 0.2f; R < 3.f; R += 0.2f) for (int K = 0; K < 24; ++K) { const Pt Q{P.X + R * std::cos(0.2618f * float(K)), P.Y + R * std::sin(0.2618f * float(K))}; if (Inside(Q) == Inside(P) && Free(Q) && Linked(Q)) return Q; }
		const Data& M = *Map; Pt Best = P; float D = 1e9f;
		for (int Y = 0; Y < M.NY; ++Y) for (int X = 0; X < M.NX; ++X) if ((*M.Main)[size_t(Y * M.NX + X)]) if (const Pt Q = Mid(X, Y); Q.Dist(P) < D && Free(Q)) { D = Q.Dist(P); Best = Q; }
		return Best;
	}
	// Slide along whatever is in the way instead of sticking to it. Closed doors stop you.
	Pt Slide(Pt From, Pt By) const {
		const float L = Len(By); const int N = std::max(1, int(std::ceil(L / 0.06f))); const Pt S = By * (1.f / float(N));
		for (int K = 0; K < N; ++K) {
			const Pt To = From + S;
			if (Inside(From) && Inside(To) && !Doorway(From) && !Doorway(To)) { From = Shop.Slide(From, S); continue; }
			if (Step(From, To)) { From = To; continue; }
			if (!Inside(From)) { // pushed out sideways by the walls it touches
				Pt Q = To; for (int T = 0; T < 4; ++T) { const Pt O = Out(Q, Body + 0.001f); if (O.X == 0.f && O.Y == 0.f) break; Q = Q + O; }
				if (Q.Dist(From) < 0.2f && (Q - From).X * S.X + (Q - From).Y * S.Y > 1e-7f && Step(From, Q)) { From = Q; continue; }
			}
			const Pt X = From + Pt{S.X, 0.f}, Y = From + Pt{0.f, S.Y};
			if (Step(From, X)) From = X; else if (Step(From, Y)) From = Y; else break;
		}
		return From;
	}

	// ---- heights, for the player's feet, hands and eyes. Metres; 0 is the pavement. The city itself is still flat: only the test room has things to stand on.
	// The top of what carries feet that are at Z, never higher than one step above them.
	float Floor(Pt P, float Z, float R = 0.1f) const {
		if (!bGray) { if (const auto& F = district::Floors[1]; P.X > F[0] && P.X < F[2] && P.Y > F[1] && P.Y < F[3]) return F[4] * std::min(1.f, (P.Y - F[1]) / 0.75f); return Ground(P); } // the hotel's front steps
		float H = 0.f; Around(P, R, [&](int I) { const Slab& Q = Map->Slabs[size_t(I)]; if (Off(Q, P) < R) if (const float T = Top(Q, P); T <= Z + StepUp + 0.002f) H = std::max(H, T); return true; }); return H;
	}
	// The lowest underside above the feet, 99 in the open.
	float Roof(Pt P, float Z, float R = 0.2f) const {
		if (Inside(P)) return 3.4f; float H = 99.f; Around(P, R, [&](int I) { const Slab& Q = Map->Slabs[size_t(I)]; if (Q.Z0 > Z + StepUp && Off(Q, P) < R) H = std::min(H, Q.Z0); return true; }); return H;
	}
	// Is there room for somebody this tall with his feet at Z?
	bool Fits(Pt P, float Z, float Tall, float R = Body) const {
		if (Rolled(P, Z, Tall, R)) return false; if (!bGray) return Free(P, R);
		bool bOk = P.X > district::MinX && P.Y > district::MinY && P.X < district::MaxX && P.Y < district::MaxY;
		if (bOk) Around(P, R, [&](int I) { const Slab& Q = Map->Slabs[size_t(I)]; bOk = !(Bars(Q, P, Z, Tall) && Off(Q, P) < R); return bOk; });
		for (size_t K = 0; bOk && K < CarSlabs.size(); K += 2) bOk = !(Bars(CarSlabs[K], P, Z, Tall) && Off(CarSlabs[K], P) < R);
		return bOk;
	}
	// Slide() for the player: goes up and down steps, under what hangs higher than he is tall, and along walls.
	Pt Walk(Pt From, Pt By, float Z, float Tall) const {
		if (!bGray) return Leaves(From, Slide(From, By));
		const int N = std::max(1, int(std::ceil(Len(By) / 0.05f))); const Pt S = By * (1.f / float(N));
		const auto Go = [&](Pt To) { if (!Fits(To, Z, Tall) && (Fits(From, Z, Tall) || Len(OutOf(To, Body, Z, Tall)) >= Len(OutOf(From, Body, Z, Tall)) - 1e-5f)) return false; From = To; if (const float F = Floor(To, Z); F > Z || Z - F <= StepUp) Z = F; return true; };
		for (int K = 0; K < N; ++K) {
			if (Go(From + S)) continue;
			Pt Q = From + S; for (int T = 0; T < 4; ++T) { const Pt O = OutOf(Q, Body + 0.001f, Z, Tall); if (O.X == 0.f && O.Y == 0.f) break; Q = Q + O; }
			if (Q.Dist(From) < 0.2f && (Q - From).X * S.X + (Q - From).Y * S.Y > 1e-7f && Go(Q)) continue;
			if (!Go(From + Pt{S.X, 0.f}) && !Go(From + Pt{0.f, S.Y})) break;
		}
		return From;
	}
	int OpenDoors() const { int B = 0; for (int K = 3; K < 6; ++K) if (Wants(K)) B |= 1 << (Shop.Ajar[size_t(K)] < 0.f ? K + 6 : K); for (int K = 6; K < Hangs; ++K) if (Wants(K)) B |= 1 << (K + 6); return B | (bGrateOpen ? 1 << 14 : 0); } // bits of OpenLeaf that Room does not know by itself
	bool Wants(int K) const { return K < 3 ? Shop.Doors[size_t(K)].bOpen : K == 3 ? bBackOpen : K < 6 ? bShutterOpen : K == 6 ? Shop.Lever == 0 && (!Shop.Power[1] || !Shop.Power[2]) : bSafeOpen; }
	// Turns every leaf toward open or shut. It swings away from the player, waits when he stands in its way and gives way when he walks into it, so it never passes through him. P: where he is; nullptr when nobody is there.
	void Swing(float Dt, const Pt* P) {
		if (bGray) return;
		for (size_t K = 0; K < size_t(Hangs); ++K) {
			const Hinge& H = Hinges[K]; const auto& L = OpenLeaf[K]; float& A = Shop.Ajar[K]; int8_t& Way = Shop.Swings[K]; const bool bOpen = Wants(int(K)); if (!bOpen && A == 0.f) { Way = 0; continue; }
			const Pt D = P ? *P - L.At : Pt{9.f, 9.f}; const float R = Len(D), At = std::atan2((H.Shut.X * D.Y - H.Shut.Y * D.X) * H.Sense, H.Shut.X * D.X + H.Shut.Y * D.Y), Thick = SwingGap + ((At > A) == (H.Sense > 0.f) ? H.Y1 : -H.Y0); // where he is, seen from the hinge
			if (bOpen && Way == 0) Way = H.Back > 0.f && R < 2.6f && At > 0.f ? -1 : 1;
			const float Goal = !bOpen ? 0.f : Way > 0 ? H.Far : -H.Back, Was = A, Go = (K == 7 ? 0.45f : 1.f) * (1.4f + 5.5f * std::fabs(Goal - A)) * Dt; A = A < Goal ? std::min(Goal, A + Go) : std::max(Goal, A - Go);
			if (R <= Thick || R >= L.Long + SwingGap) continue;
			float Wide_ = std::asin(Thick / R); if (R * std::cos(Wide_) > L.Long) Wide_ = std::acos(std::clamp((L.Long * L.Long + R * R - SwingGap * SwingGap) / (2.f * L.Long * R), -1.f, 1.f));
			if (Was >= At ? A < At + Wide_ : A > At - Wide_) A = std::clamp(Was >= At ? At + Wide_ : At - Wide_, -H.Back, H.Far);
			if (bOpen && H.Back > 0.f && Was != 0.f && (Way > 0 ? A <= 0.f : A >= 0.f)) Way = int8_t(-Way); // he pushed it right through
		}
	}
	// Standing where the fuse box or the safe swings he steps back out of its way: what to add to his place in this time. With a wall behind him the leaf waits, as every door does.
	Pt Aside(Pt P, float Dt) const {
		if (!bGray) for (int K = 6; K < Hangs; ++K) {
			const Hinge& H = Hinges[K]; const Pt D = P - OpenLeaf[K].At; const float A = Shop.Ajar[size_t(K)], Goal = Wants(K) ? H.Far : 0.f, R = Len(D), Need = OpenLeaf[K].Long + SwingGap + 0.01f - R; if (std::fabs(Goal - A) < 0.01f || Need <= 0.f || R < 0.1f) continue;
			if (const float At = std::atan2((H.Shut.X * D.Y - H.Shut.Y * D.X) * H.Sense, H.Shut.X * D.X + H.Shut.Y * D.Y); (Goal > A ? At > A && At < Goal + 0.6f : At < A && At > -0.6f)) return D * (std::min(Need, 1.4f * Dt) / R);
		}
		return {};
	}
	void Settle() { for (size_t K = 0; K < size_t(Hangs); ++K) { const bool B = !bGray && Wants(int(K)); Shop.Swings[K] = B ? 1 : 0; Shop.Ajar[K] = B ? Hinges[K].Far : 0.f; } } // every leaf at rest at once
	// Where the drill touches the door of the safe: over the dial, on the face of the door, wherever the door stands.
	Pt DrillAt() const { const Pt D = Room::LeafDir(7, Shop.Ajar[7]); return OpenLeaf[7].At + D * 0.42f + Pt{D.Y, -D.X} * 0.027f; }
	float DrillYaw() const { return Shop.Ajar[7] * Hinges[7].Sense; }
	// A leaf that has come to its stop is solid for the player: he slides along it and round its edge. One that swung into him lets him out.
	Pt Leaves(Pt From, Pt To) const {
		if (std::fabs(To.X) > 5.f || To.Y < -1.5f || To.Y > 12.2f) return To;
		for (int K = 0; K < Hangs + 2; ++K) {
			if (K < Hangs) { const float Now_ = Shop.Ajar[size_t(K)]; if (Now_ < Hinges[K].Far - 0.02f && (Now_ > -Hinges[K].Back + 0.02f || Hinges[K].Back <= 0.f)) continue; } else if (K == Hangs ? !bDrill : !bGrateOpen) continue;
			const Slab Q = K > Hangs ? Slab{Room::GrateAt, {1.f, 0.f}, Room::GrateX, Room::GrateY, 0.f, 0.76f, 0.6f, 3, -1, true, true} : Hung(K); const Pt Dir = Q.Dir; const float A = Off(Q, From), B = Off(Q, To); if (B >= LeafGap || B >= A || A <= 0.f) continue;
			Pt Best = To; float Deep = 0.f; Push(Q, To, std::min(LeafGap, A), Deep, Best); Pt P = Deep > 0.f ? To + Best : To; const Pt In = Local(Q, P); if (const float Rest = Q.HX - In.X; Rest > 0.f && Rest < 0.35f && P.Dist(From) < 0.4f * To.Dist(From)) P = P + Dir * (0.6f * To.Dist(From)); // round the free edge
			To = Free(P) || (!Free(From) && Free(P, 0.16f)) ? P : From;
		}
		return To;
	}
	// The low thing in front of him and where he comes down behind it. Works at the shop's counters, at cars and railings, and in the test room.
	struct Vault { bool bOk = false, bOnto = false; Pt To; float Top = 0.f, Floor = 0.f; }; // Top: how high it is. bOnto: he ends on it, because it has no far side within 1.3 m
	Vault Over(Pt At, Pt Dir, float Z, float Reach = 0.45f, float Most = 1.12f) const {
		Vault V; Dir = Norm(Dir); const Pt N{-Dir.Y, Dir.X}; const float Least = StepUp + 0.05f; float D0 = -1.f;
		for (float D = 0.05f; D <= Reach + 1.4f; D += 0.05f) {
			const Pt C = At + Dir * D; const float T = std::max({Height(C, Z + Most + 0.9f), Height(C + N * 0.2f, Z + Most + 0.9f), Height(C - N * 0.2f, Z + Most + 0.9f)}) - Z;
			if (T > Most) break;
			if (T > Least) { if (D0 < 0.f) { if (D > Reach) return V; D0 = D; } V.Top = std::max(V.Top, Z + T); } else if (D0 < 0.f) continue;
			if (D0 >= 0.f && T <= Least && D - D0 <= 1.35f) { const float F = Floor(C, V.Top - StepUp - 0.01f); if (Fits(C, F, 1.15f)) { V.To = C; V.Floor = F; V.bOk = Reach_(At, V.Top + 0.45f, C, V.Top + 0.45f); return V; } }
		}
		if (D0 < 0.f || !bGray) return V;
		const Pt C = At + Dir * (D0 + 0.32f); const float F = Floor(C, V.Top); V.bOk = V.bOnto = std::fabs(F - V.Top) < 0.02f && Fits(C, F, 1.15f) && Reach_(At, V.Top + 0.45f, C, V.Top + 0.45f); V.To = C; V.Floor = F; return V;
	}
	// Aiming past a tall corner: -1 the left is open, 1 the right, 0 there is none.
	int Corner(Pt At, Pt Dir, float Z) const {
		Dir = Norm(Dir); const Pt R{Dir.Y, -Dir.X}; const auto Bare = [&](Pt P, float Far) { return this->Reach(P, Z + 1.5f, P + Dir * Far, Z + 1.5f) >= 0.999f; };
		if (Bare(At, 0.95f)) return 0;
		for (const float S : {0.35f, 0.2f}) { const bool bR = EyeRoom(At, R, Z + 1.5f, S) >= S - 0.01f && Bare(At + R * S, 2.2f), bL = EyeRoom(At, R * -1.f, Z + 1.5f, S) >= S - 0.01f && Bare(At - R * S, 2.2f); if (bR != bL) return bR ? 1 : -1; if (bR) return 1; }
		return 0;
	}
	// Low cover straight ahead that he could look over.
	bool Low(Pt At, Pt Dir, float Z) const { Dir = Norm(Dir); float H = 0.f; for (float D = 0.25f; D <= 0.66f; D += 0.05f) H = std::max(H, Height(At + Dir * D, Z + 1.9f) - Z); return H > 0.7f && H < 1.2f; }
	// How far an eye at height Z can move that way (unit vector), at most Want, and still have 0.12 m to every wall.
	float EyeRoom(Pt At, Pt By, float Z, float Want) const { float Good = 0.f; for (float D = 0.025f; D <= Want + 1e-4f; D += 0.025f) { if (Gap(At + By * D, Z, 0.13f) < 0.12f) break; Good = D; } return Good; }
	// Metres from a point to the nearest solid thing, 0 inside one, never more than Most. Floors, walls, doors, furniture and cars. For the eye, and for the camera tests.
	float Gap(Pt P, float Z, float Most = 0.5f) const {
		float D = std::min(Most, std::max(0.f, Z - Floor(P, Z)));
		const auto Try = [&](const Slab& Q, bool bCar) { const float H = bCar ? Q.Z1 : Top(Q, P), Up = std::max({0.f, Q.Z0 - Z, Z - H}); D = std::min(D, std::hypot(Off(Q, P), Up)); };
		Around(P, Most, [&](int I) { if (const Slab& Q = Map->Slabs[size_t(I)]; Q.Kind != 3) Try(Q, false); return true; }); for (const auto* L : {&CarSlabs, &Rolling[0], &Rolling[1]}) for (const Slab& Q : *L) if (P.Dist(Q.At) < Q.R + Most) Try(Q, true);
		if (bGray || std::fabs(P.X) > 5.5f || P.Y < -1.5f || P.Y > 12.5f) return D;
		if (!bShutterOpen) Try(Leaf(0), true); if (!bBackOpen) Try(Leaf(1), true);
		for (int K = 0; K < Hangs; ++K) if (Shop.Ajar[size_t(K)] != 0.f) Try(Hung(K), true); if (bDrill) Try(Hung(Hangs), true); if (bGrateOpen) Try(Slab{{-3.985f, Room::GrateAt.Y}, {0.f, 1.f}, 0.37f, 0.04f, 0.f, 0.76f, 0.5f, 3, -1, true, true}, true);
		for (const Door& Dr : Shop.Doors) if (!Dr.bOpen) Try(Slab{Dr.At, Dr.bAlongY ? Pt{0.f, 1.f} : Pt{1.f, 0.f}, Room::DoorHalf, 0.03f, 0.f, 2.1f, 0.5f, 3, -1, true, true}, true);
		const int R = int(Most / Room::Cell) + 1, X0 = int(std::floor((P.X + 4.2f) / Room::Cell)), Y0 = int(std::floor(P.Y / Room::Cell));
		for (int Y = std::max(0, Y0 - R); Y <= std::min(Room::NY - 1, Y0 + R); ++Y) for (int X = std::max(0, X0 - R); X <= std::min(Room::NX - 1, X0 + R); ++X) if (const float H = Tenths(pawnshop::Solid[Y][X]); H > 0.f) {
			const float Ax = -4.2f + (float(X) + 0.5f) * Room::Cell, Ay = (float(Y) + 0.5f) * Room::Cell; D = std::min(D, std::hypot(std::max(0.f, std::fabs(P.X - Ax) - 0.05f), std::max(0.f, std::fabs(P.Y - Ay) - 0.05f), std::max(0.f, Z - (H > 1.9f ? 3.5f : H)))); }
		return D;
	}
	bool Wet(Pt P) const { if (bGray) { const auto& B = graymap::WetPatch; return P.X > B[0] && P.X < B[2] && P.Y > B[1] && P.Y < B[3]; } return bRain && !Inside(P) && !Roofed(P); }

	// Can someone with eyes at height ZA see a point at height ZB?
	bool Sees(Pt A, float ZA, Pt B, float ZB) const {
		for (const Cloud& C : Shop.Smoke) if (SegmentDistance(C.At, A, B) < C.Radius) return false;
		Pt P, Q; float T0, T1;
		if (Clip(A, B, 0.3f, T0, T1)) {
			P = Mix(A, B, T0); Q = Mix(A, B, T1); const float ZP = ZA + (ZB - ZA) * T0, ZQ = ZA + (ZB - ZA) * T1;
			if (P.Dist(Q) > 0.01f && std::min(ZP, ZQ) < 3.6f && !Shop.Sees(P, ZP, Q, ZQ)) return false;
			if (Shut(A, ZA, B, ZB) < 1.f) return false;
		}
		return First(A, ZA, B, ZB, true) >= 1.f;
	}
	// How far a shot from A towards B gets, 0..1. Doors, walls, cars and furniture stop it; smoke does not.
	float Reach(Pt A, float ZA, Pt B, float ZB) const {
		float T = std::min(First(A, ZA, B, ZB, false), Shut(A, ZA, B, ZB)), T0, T1;
		if (Clip(A, B, 0.f, T0, T1) && T0 < T) {
			const float L = A.Dist(B), D = 0.05f / std::max(L, 0.05f); Pt Was = Mix(A, B, T0);
			for (float K = T0; K < std::min(T, T1); K += D) { const Pt P = Mix(A, B, K); const float Z = ZA + (ZB - ZA) * K; if ((K * L > 0.25f && !Open(P, Z)) || (K > T0 && Behind(Was, P))) return K; Was = P; }
		}
		return std::max(0.f, std::min(1.f, T));
	}
	// The same for what stands open: 0..1, 2 when a shot meets none of it. The street doors are glass, and whoever stands in a leaf shoots out of it.
	float Ajar(Pt A, float ZA, Pt B, float ZB) const {
		float T = 2.f; if (!bGray && std::min(A.Y, B.Y) < 12.5f && std::max(A.Y, B.Y) > 5.f) for (int K = 0; K <= Hangs; ++K) if (K != 4 && K != 5 && (K == Hangs ? bDrill : Shop.Ajar[size_t(K)] != 0.f)) if (const float U = Hit(Hung(K), A, ZA, B, ZB); U > 0.f) T = std::min(T, U);
		return T;
	}
	// Walls between two points, for sound.
	int Walls(Pt A, Pt B) const {
		int N = Shut(A, 1.f, B, 1.f) < 1.f ? 1 : 0; float T0, T1; if (Clip(A, B, 0.f, T0, T1)) N += Shop.Walls(Mix(A, B, T0), Mix(A, B, T1));
		int Seen[24], S = 0; Along(A, B, 0.f, [&](int I) { const Slab& Q = Map->Slabs[size_t(I)]; if (Q.Kind != 0 && Q.Kind != 3) return true; for (int K = 0; K < S; ++K) if (Seen[K] == I) return true; if (S < 24 && Hit(Q, A, 1.f, B, 1.f) < 1.f) { Seen[S++] = I; N += Q.Kind == 0 ? 2 : 1; } return true; });
		return N;
	}

	// Shortest walk, straightened. A closed shop door costs extra but does not end the path: whoever walks it has to open it. Empty when there is none.
	std::vector<Pt> Path(Pt A, Pt B) const {
		A = Nearest(A); B = Nearest(B); const bool bA = Inside(A), bB = Inside(B);
		if (bA && bB) return Shop.Path(A, B, OpenDoors());
		if (!bA && !bB) return Outside(A, B);
		const Pt In = bA ? A : B, Off = bA ? B : A; int Best = -1; float Cost = 1e9f; std::vector<Pt> Way;
		for (int K = 0; K < 2; ++K) {
			std::vector<Pt> W = bA ? Outside(Step_[K], Off) : Outside(Off, Step_[K]); if (W.empty()) continue;
			const float C = Map->Indoor[size_t(K)][Cell10(In)] + Room::Length(bA ? Step_[K] : Off, W) + ((K ? bBackOpen : bShutterOpen) ? 0.f : 14.f);
			if (C < Cost) { Cost = C; Best = K; Way = std::move(W); }
		}
		if (Best < 0) return {};
		std::vector<Pt> R = bA ? Shop.Path(A, Mat_[Best], OpenDoors()) : Shop.Path(Mat_[Best], B, OpenDoors());
		if (bA) { R.push_back(Step_[Best]); R.insert(R.end(), Way.begin(), Way.end()); return R; }
		Way.push_back(Mat_[Best]); Way.insert(Way.end(), R.begin(), R.end()); return Way;
	}
	// The place nearest to B that he can walk to from A, for who finds no way to B itself; A when there is none within twelve metres. First those from which he sees it.
	Pt Nearby(Pt A, Pt B) const {
		Pt Shut_[6]; int N = 0; for (const bool bSight : {true, false}) for (float R = 0.4f; R < 12.f && N < 6; R += 0.4f) for (int K = 0, M = int(6.f + R * 4.f); K < M && N < 6; ++K) { const Pt Q = B + Pt{std::cos(6.2832f * float(K) / float(M)), std::sin(6.2832f * float(K) / float(M))} * R; if (Inside(Q) || !Linked(Q) || !Free(Q) || (bSight && !Sees(Q, 1.6f, B, 1.2f))) continue; bool bSame = false; for (int I = 0; I < N; ++I) bSame |= Clear(Q, Shut_[I]); if (bSame) continue; if (!Path(A, Q).empty()) return Q; Shut_[N++] = Q; } // what lies open to a place that was no good is no good either
		return A;
	}
	bool Clear(Pt A, Pt B, float R = 0.262f) const { // a straight walk outside
		if (Clip(A, B, 0.f, T0_, T1_)) return false;
		bool bOk = true; Along(A, B, R, [&](int I) { const Slab& Q = Map->Slabs[size_t(I)]; if (Q.bSolid && Near(Q, A, B) < R) bOk = false; return bOk; });
		for (size_t K = 0; bOk && K < CarSlabs.size(); K += 2) if (Near(CarSlabs[K], A, B) < R) bOk = false;
		return bOk && !(!bShutterOpen && Near(Leaf(0), A, B) < R) && !(!bBackOpen && Near(Leaf(1), A, B) < R);
	}

	const std::vector<Spot>& Cover() const { return CoverList; }
	const std::vector<Spot>& Spawns() const { return Map->Spawns; }
	const std::vector<Spot>& Posts() const { return Map->Posts; }
	const std::vector<Lane>& Lanes() const { return Map->Lanes; }
	const std::vector<Place>& Places() const { return Map->Places; }
	const Place* Find(const char* Id) const { for (const Place& P : Map->Places) if (!std::strcmp(P.Id, Id)) return &P; return nullptr; }
	// The lamp at the end of a lane: 0 red, 1 amber, 2 green. Everybody, the picture too, asks here.
	static int Signal(int Junction, bool bNorthSouth, float Clock) {
		if (Junction < 0) return 2;
		const float T = std::fmod(Clock + float(Junction % 4) * 5.f + (bNorthSouth ? 14.f : 0.f), 28.f); return T < 10.5f ? 2 : T < 12.5f ? 1 : 0;
	}
	static int Signal(const Lane& L, float Clock) { return Signal(L.Junction, L.bNorthSouth, Clock); }

	// Standing cars are walls, cover and obstacles. A car that drives off leaves its place; one that stops takes one.
	const std::vector<Car>& Cars() const { return CarList; }
	void Leave(int Id) { if (Id >= 0 && size_t(Id) < CarList.size() && CarList[size_t(Id)].bHere) { Car& C = CarList[size_t(Id)]; C.bHere = false; Stamp(C, -1); Hide(); } }
	int Park(Pt At, Pt Face, int Model, int Who = 1) { // Who: 0 the job, which shows and moves it, 1 the streets. NRDrive.h knows every car that stands, whoever parked it
		size_t K = Planned; while (K < CarList.size() && CarList[K].bHere) ++K;
		if (K >= CarList.size()) CarList.resize(K + 1); CarList[K] = Car{At, Norm(Face), Model, true, Who}; Stamp(CarList[K], 1); Hide(); return int(K);
	}
	struct Bar { Pt At, Dir; float Long, High; }; // half of a gate: middle, direction, half its length
	void Fence(std::vector<Bar> L) { for (const Slab& Q : Bars_) Stamp(Q, -1); Bars_.clear(); for (const Bar& B : L) { Bars_.push_back(Slab{B.At, Norm(B.Dir), B.Long, 0.05f, 0.f, B.High, B.Long + 0.1f, 1, -3, true, false}); Stamp(Bars_.back(), 1); } Hide(); } // the gate in the alley: nobody walks or drives through its bars, but one sees and shoots between them
	void Own(int Id, int Who) { if (Id >= 0 && size_t(Id) < CarList.size()) CarList[size_t(Id)].Who = Who; }
	// What moves and still stops the player: cars that drive (0 from the job, 1 from the streets) and people on their feet. Only his own body and eye ask for them; everybody else has his own way round.
	void Rolls(int Who, const std::vector<Car>& L) { auto& R = Rolling[size_t(Who)]; R.clear(); for (const Car& C : L) for (bool bCab : {false, true}) R.push_back(CarSlab(C, -2, bCab)); Told[size_t(Who)] = L; }
	const std::vector<Car>& Rolls(int Who) const { return Told[size_t(Who)]; } // so that the cars of the job and those of the streets brake for each other
	void Stands(int Who, std::vector<Pt> L) { Folk[size_t(Who)] = std::move(L); }
	bool Rolled(Pt P, float Z, float Tall, float R = Body) const { for (const auto& L : Rolling) for (size_t K = 0; K < L.size(); K += 2) if (P.Dist(L[K].At) < L[K].R + R && Bars(L[K], P, Z, Tall) && Off(L[K], P) < R) return true; return false; }
	bool Penned(Pt P, float Z, float Tall) const { // cars in the road stand so close round him that he gets nowhere
		constexpr int N = 61; constexpr float S = 0.2f; std::vector<uint8_t> Was(size_t(N * N)); std::vector<int> Open{N * N / 2}; Was[size_t(N * N / 2)] = 1;
		while (!Open.empty()) { const int X = Open.back() % N, Y = Open.back() / N; Open.pop_back(); if (X == 0 || Y == 0 || X == N - 1 || Y == N - 1) return false; for (int I = 0; I < 4; ++I) { const int A = X + (I == 0) - (I == 1), B = Y + (I == 2) - (I == 3); uint8_t& T = Was[size_t(B * N + A)]; if (T) continue; T = 1; if (Fits(P + Pt{float(A - N / 2), float(B - N / 2)} * S, Z, Tall)) Open.push_back(B * N + A); } }
		return true;
	}
	// Where he ends up between them. What he walks into stops him; what comes to him pushes him along, no faster than Shove metres a second.
	Pt Past(Pt From, Pt To, float Z, float Tall, float Dt, float Slim = Body) const { // Slim: how thin he makes himself between cars
		constexpr float Shove = 9.f, Nudge = 1.4f, Arm = 0.5f;
		for (const auto& L : Rolling) for (size_t K = 0; K < L.size(); K += 2) if (const Slab& Q = L[K]; To.Dist(Q.At) < Q.R + Slim && Bars(Q, To, Z, Tall)) {
			Pt O{}; float Deep = 0.f; Push(Q, To, Slim + 0.001f, Deep, O); if (Deep <= 0.f) continue; Pt Q0{}; float Was = 0.f; Push(Q, From, Slim + 0.001f, Was, Q0);
			To = Walk(To, O * std::min(1.f, (std::max(0.f, Deep - Was) + Shove * Dt) / Deep), Z, Tall); if (Deep = 0.f, Push(Q, To, Slim + 0.001f, Deep, O), Deep > std::max(Was, 0.002f)) To = From; } // no way round: he stays where he is
		for (const auto& L : Folk) for (const Pt P : L) { const Pt D = To - P; if (std::fabs(D.X) > Arm || std::fabs(D.Y) > Arm) continue; const float Q = Len(D); if (Q >= Arm) continue;
			To = Walk(To, (Q > 0.01f ? D * (1.f / Q) : Pt{1.f, 0.f}) * std::min(Arm - Q, std::max(0.f, std::min(Arm, From.Dist(P)) - Q) + Nudge * Dt), Z, Tall); if (To.Dist(P) < std::min(Arm, From.Dist(P)) - 1e-3f) To = From; }
		return To;
	}
	static Pt CarSize(int Model) { return Model == 4 ? Pt{3.0f, 1.08f} : Pt{2.66f, 0.96f}; } // half length, half width
	// The shortest way to move a box (a car, half sizes H) so that it touches nothing. Zero when it touches nothing. Skip: a standing car to ignore.
	Pt PushBox(Pt At, Pt Face, Pt H, int Skip = -1) const {
		Pt Sum{}; const float R = Len(H);
		for (int Pass = 0; Pass < 3; ++Pass) {
			Pt Best{}; float Deep = 1e-4f; const Pt C = At + Sum;
			const auto Try = [&](const Slab& Q) { Pt V; const float D = Overlap(Q, C, Face, H, V); if (D > Deep) { Deep = D; Best = V; } };
			Around(C, R, [&](int I) { if (Map->Slabs[size_t(I)].bSolid) Try(Map->Slabs[size_t(I)]); return true; });
			for (size_t K = 0; K < CarSlabs.size(); K += 2) if (CarSlabs[K].Id != Skip) Try(CarSlabs[K]);
			if (Best.X == 0.f && Best.Y == 0.f) break; Sum = Sum + Best;
		}
		return Sum;
	}

private:
	struct Slab { Pt At, Dir; float HX, HY, Z0, Z1, R; int Kind, Id; bool bSolid, bOpaque; };
	static constexpr float Fine = 0.25f, Wide = 6.f, Roomy = 0.325f; // walking grid, search bucket, clearance on the grid
	static constexpr int Side = 20, Slots = 4, Ends = 16; static constexpr uint16_t Never = 65535;
	static constexpr Pt Step_[2] = {{2.2f, -0.72f}, {2.75f, 11.62f}}, Mat_[2] = {{2.2f, 0.48f}, {2.75f, 10.5f}}; // outside and inside of the shop's doors
	struct Gate { int16_t AX = -1, AY = -1; }; // a crossing on the east or north edge of a sector: the cell on the near side
	struct Data {
		std::vector<Slab> Slabs; std::vector<std::vector<int>> Bucket; int BX = 0, BY = 0;
		int NX = 0, NY = 0, SX = 0, SY = 0; std::vector<uint8_t> Block; std::vector<Gate> Gates; std::vector<uint16_t> Far; // Far: sector * 16 * 16, eighths of a cell
		std::array<std::vector<float>, 2> Indoor; std::vector<uint8_t> Old; std::shared_ptr<const std::vector<uint8_t>> Main; // Old: sectors whose Far is not true any more. Main: cells joined to the street before the shop
		std::vector<Spot> Spawns, Posts, Cover; std::vector<Lane> Lanes; std::vector<Place> Places;
	};
	std::shared_ptr<const Data> Map; size_t Planned = 0; std::vector<Car> CarList; std::vector<Slab> CarSlabs, Bars_; std::vector<Spot> CoverList; std::array<std::vector<Slab>, 2> Rolling; std::array<std::vector<Pt>, 2> Folk; std::array<std::vector<Car>, 2> Told;
	mutable std::vector<float> G; mutable std::vector<int> Came; mutable std::vector<uint32_t> Mark; mutable uint32_t Now = 0; mutable float T0_ = 0.f, T1_ = 0.f;

	static Pt Mix(Pt A, Pt B, float T) { return Pt{A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T}; }
	static Pt Local(const Slab& Q, Pt P) { const Pt D = P - Q.At; return Pt{D.X * Q.Dir.X + D.Y * Q.Dir.Y, D.Y * Q.Dir.X - D.X * Q.Dir.Y}; }
	static Pt Turn(const Slab& Q, Pt V) { return Pt{V.X * Q.Dir.X - V.Y * Q.Dir.Y, V.X * Q.Dir.Y + V.Y * Q.Dir.X}; }
	static float Tenths(char C) { return 0.1f * float(C <= '9' ? C - '0' : C - 'A' + 10); }
	// Height of the top of a box over the point of it that is nearest to P. A slope rises along its own x axis.
	static float Top(const Slab& Q, Pt P) { return Q.Kind == 5 ? Q.Z0 + (Q.Z1 - Q.Z0) * std::clamp((Local(Q, P).X + Q.HX) / (2.f * Q.HX), 0.f, 1.f) : Q.Z1; }
	static bool Bars(const Slab& Q, Pt P, float Z, float Tall) { return Top(Q, P) > Z + StepUp + 0.002f && Q.Z0 < Z + Tall; }
	bool Reach_(Pt A, float ZA, Pt B, float ZB) const { return Reach(A, ZA, B, ZB) >= 0.999f; }
	// How high the solid things at a point are. What hangs above Under does not count.
	float Height(Pt P, float Under) const {
		if (Inside(P)) { for (const Door& D : Shop.Doors) if (!D.bOpen && D.At.Dist(P) < Room::DoorHalf) return 2.1f; const int X = std::clamp(int((P.X + 4.2f) / Room::Cell), 0, Room::NX - 1), Y = std::clamp(int(P.Y / Room::Cell), 0, Room::NY - 1); return Tenths(pawnshop::Solid[Y][X]); }
		if (!bGray && std::fabs(P.X) < 4.4f && P.Y > -0.35f && P.Y < 11.3f && !Doorway(P)) return 3.5f; // the shop's own walls
		float H = Floor(P, -1.f); const auto Try = [&](const Slab& Q) { if (Q.Z0 < Under && Off(Q, P) < 0.02f) H = std::max(H, Top(Q, P)); };
		Around(P, 0.02f, [&](int I) { if (const Slab& Q = Map->Slabs[size_t(I)]; bGray || Q.bSolid) Try(Q); return true; }); for (const Slab& Q : CarSlabs) if (P.Dist(Q.At) < Q.R) Try(Q); return H;
	}
	static float Off(const Slab& Q, Pt P) { const Pt L = Local(Q, P); return std::hypot(std::max(0.f, std::fabs(L.X) - Q.HX), std::max(0.f, std::fabs(L.Y) - Q.HY)); }
	static Slab Leaf(int K) { return K ? Slab{{2.75f, 11.1f}, {1.f, 0.f}, 0.46f, 0.09f, 0.f, 2.1f, 0.5f, 3, -1, true, true} : Slab{{2.2f, -0.19f}, {1.f, 0.f}, 0.61f, 0.16f, 0.f, 2.66f, 0.7f, 3, -1, true, true}; }
	Slab Hung(int K) const { // a leaf where it stands now; Hangs is the drill, which rides on the door of the safe
		if (K == Hangs) { const Pt D = Room::LeafDir(7, Shop.Ajar[7]); return Slab{DrillAt() + Pt{D.Y, -D.X} * 0.15f, D, 0.15f, 0.15f, 0.86f, 1.23f, 0.5f, 3, -1, true, true}; }
		const auto& L = OpenLeaf[K]; const Hinge& H = Hinges[K]; const Pt D = Room::LeafDir(K, Shop.Ajar[size_t(K)]); return Slab{L.At + D * (L.Long * 0.5f) + Pt{-D.Y, D.X} * (0.5f * (H.Y0 + H.Y1)), D, L.Long * 0.5f, 0.5f * (H.Y1 - H.Y0), H.Z0, H.Z1, 0.5f, 3, -1, true, true};
	}
	bool Joined(Pt P) const { const size_t C = Cell10(P); return Map->Indoor[0][C] < 1e5f || Map->Indoor[1][C] < 1e5f || !Shop.Free(P); }
	bool Doorway(Pt P) const { return (bShutterOpen && P.Y < 0.45f && P.Y > -0.6f && std::fabs(P.X - 2.2f) < 0.335f) || (bBackOpen && P.Y > 10.55f && P.Y < 11.5f && std::fabs(P.X - 2.75f) < 0.185f); }
	template <class F> void Around(Pt P, float R, F Do) const {
		const Data& M = *Map; const int X0 = std::max(0, int((P.X - R - district::MinX + Wide) / Wide)), X1 = std::min(M.BX - 1, int((P.X + R - district::MinX + Wide) / Wide)), Y0 = std::max(0, int((P.Y - R - district::MinY + Wide) / Wide)), Y1 = std::min(M.BY - 1, int((P.Y + R - district::MinY + Wide) / Wide));
		for (int Y = Y0; Y <= Y1; ++Y) for (int X = X0; X <= X1; ++X) for (int I : M.Bucket[size_t(Y * M.BX + X)]) if (!Do(I)) return;
	}
	// Every bucket a segment of half width R runs through.
	template <class F> void Along(Pt A, Pt B, float R, F Do) const {
		const Data& M = *Map; const float Ox = district::MinX - Wide, Oy = district::MinY - Wide; const bool bX = std::fabs(B.X - A.X) >= std::fabs(B.Y - A.Y); if (bX ? A.X > B.X : A.Y > B.Y) std::swap(A, B);
		const float A0 = bX ? A.X - Ox : A.Y - Oy, A1 = bX ? B.X - Ox : B.Y - Oy, C0 = bX ? A.Y - Oy : A.X - Ox, C1 = bX ? B.Y - Oy : B.X - Ox, K = A1 - A0 > 1e-5f ? (C1 - C0) / (A1 - A0) : 0.f; const int NA = bX ? M.BX : M.BY, NC = bX ? M.BY : M.BX;
		for (int I = std::max(0, int((A0 - R) / Wide)); I <= std::min(NA - 1, int((A1 + R) / Wide)); ++I) {
			const float U = C0 + K * (std::clamp(float(I) * Wide - R, A0, A1) - A0), V = C0 + K * (std::clamp(float(I + 1) * Wide + R, A0, A1) - A0);
			for (int J = std::max(0, int((std::min(U, V) - R) / Wide)); J <= std::min(NC - 1, int((std::max(U, V) + R) / Wide)); ++J)
				for (int Q : M.Bucket[size_t(bX ? J * M.BX + I : I * M.BX + J)]) if (!Do(Q)) return;
		}
	}
	bool Touch(Pt P, float R) const {
		bool bHit = false; Around(P, R, [&](int I) { const Slab& Q = Map->Slabs[size_t(I)]; bHit = Q.bSolid && Off(Q, P) < R; return !bHit; });
		for (size_t K = 0; !bHit && K < CarSlabs.size(); K += 2) bHit = P.Dist(CarSlabs[K].At) < CarSlabs[K].R + R && Off(CarSlabs[K], P) < R;
		return bHit || (!bShutterOpen && Off(Leaf(0), P) < R) || (!bBackOpen && Off(Leaf(1), P) < R);
	}
	// How to leave the deepest thing touched.
	static void Push(const Slab& Q, Pt P, float R, float& Deep, Pt& Best) {
		const Pt L = Local(Q, P), E{std::fabs(L.X) - Q.HX, std::fabs(L.Y) - Q.HY}; const float Sx = L.X < 0.f ? -1.f : 1.f, Sy = L.Y < 0.f ? -1.f : 1.f; Pt V; float D;
		if (E.X > 0.f && E.Y > 0.f) { const float H = std::hypot(E.X, E.Y); D = R - H; V = Pt{E.X * Sx, E.Y * Sy} * (D / std::max(H, 1e-4f)); }
		else if (E.X > E.Y) { D = R - E.X; V = Pt{Sx * D, 0.f}; } else { D = R - E.Y; V = Pt{0.f, Sy * D}; }
		if (D > Deep) { Deep = D; Best = Turn(Q, V); }
	}
	Pt OutOf(Pt P, float R, float Z, float Tall) const { // the same for a body with its feet at Z
		Pt Best{}; float Deep = 0.f; Around(P, R, [&](int I) { if (const Slab& Q = Map->Slabs[size_t(I)]; Bars(Q, P, Z, Tall)) Push(Q, P, R, Deep, Best); return true; });
		for (size_t K = 0; K < CarSlabs.size(); K += 2) if (P.Dist(CarSlabs[K].At) < CarSlabs[K].R + R && Bars(CarSlabs[K], P, Z, Tall)) Push(CarSlabs[K], P, R, Deep, Best);
		return Best;
	}
	Pt Out(Pt P, float R) const {
		Pt Best{}; float Deep = 0.f; const auto Try = [&](const Slab& Q) { Push(Q, P, R, Deep, Best); };
		Around(P, R, [&](int I) { if (Map->Slabs[size_t(I)].bSolid) Try(Map->Slabs[size_t(I)]); return true; });
		for (size_t K = 0; K < CarSlabs.size(); K += 2) if (P.Dist(CarSlabs[K].At) < CarSlabs[K].R + R) Try(CarSlabs[K]);
		if (!bShutterOpen) Try(Leaf(0)); if (!bBackOpen) Try(Leaf(1));
		return Best;
	}
	bool Step(Pt A, Pt B) const {
		if (Free(B)) return true;
		if (Free(A)) return false;
		return !Inside(B) && !Inside(A) ? Len(Out(B, Body)) < Len(Out(A, Body)) - 1e-5f : Inside(A) == Inside(B) || Free(B, 0.16f); // never trapped by a door that closes or a car that stops
	}

	// ---- sight
	static float Hit(const Slab& Q, Pt A, float ZA, Pt B, float ZB) {
		if (Q.Kind == 5) { Slab Flat = Q; Flat.Kind = 1; const float T = Hit(Flat, A, ZA, B, ZB); if (T > 1.f) return T; const float L = std::max(0.1f, A.Dist(B)); for (float K = T; K <= 1.f; K += 0.04f / L) { const Pt P = Mix(A, B, K); if (Off(Q, P) > 0.f && K > T + 0.05f / L) break; if (ZA + (ZB - ZA) * K < Top(Q, P)) return K; } return 2.f; }
		const Pt P = Local(Q, A), E = Local(Q, B); float T0 = 0.f, T1 = 1.f; const float O[3] = {P.X, P.Y, ZA - (Q.Z0 + Q.Z1) * 0.5f}, D[3] = {E.X - P.X, E.Y - P.Y, ZB - ZA}, H[3] = {Q.HX, Q.HY, (Q.Z1 - Q.Z0) * 0.5f};
		for (int K = 0; K < 3; ++K) {
			if (std::fabs(D[K]) < 1e-7f) { if (std::fabs(O[K]) >= H[K]) return 2.f; continue; }
			float U = (-H[K] - O[K]) / D[K], V = (H[K] - O[K]) / D[K]; if (U > V) std::swap(U, V); T0 = std::max(T0, U); T1 = std::min(T1, V); if (T0 >= T1) return 2.f;
		}
		return T0;
	}
	float First(Pt A, float ZA, Pt B, float ZB, bool bAny) const {
		float T = 2.f; Along(A, B, 0.f, [&](int I) { const Slab& Q = Map->Slabs[size_t(I)]; if (Q.bOpaque) T = std::min(T, Hit(Q, A, ZA, B, ZB)); return !bAny || T >= 1.f; });
		for (const Slab& Q : CarSlabs) { if (bAny && T < 1.f) break; if (Q.bOpaque && SegmentDistance(Q.At, A, B) < Q.R) T = std::min(T, Hit(Q, A, ZA, B, ZB)); }
		return T;
	}
	float Shut(Pt A, float ZA, Pt B, float ZB) const { return std::min(bShutterOpen ? 2.f : Hit(Leaf(0), A, ZA, B, ZB), bBackOpen ? 2.f : Hit(Leaf(1), A, ZA, B, ZB)); }
	static bool Clip(Pt A, Pt B, float M, float& T0, float& T1) { // the part of a segment that runs through the shop
		T0 = 0.f; T1 = 1.f; const float O[2] = {A.X, A.Y - 5.5f}, D[2] = {B.X - A.X, B.Y - A.Y}, H[2] = {4.2f + M, 5.5f + M};
		for (int K = 0; K < 2; ++K) { if (std::fabs(D[K]) < 1e-7f) { if (std::fabs(O[K]) >= H[K]) return false; continue; } float U = (-H[K] - O[K]) / D[K], V = (H[K] - O[K]) / D[K]; if (U > V) std::swap(U, V); T0 = std::max(T0, U); T1 = std::min(T1, V); }
		return T0 < T1;
	}
	static bool Open(Pt P, float Z) {
		const int X = int((P.X + 4.2f) / Room::Cell), Y = int(P.Y / Room::Cell); if (X < 0 || Y < 0 || X >= Room::NX || Y >= Room::NY) return true;
		const char C = pawnshop::Opaque[Y][X]; return float(C <= '9' ? C - '0' : C - 'A' + 10) * 0.1f < Z || C == '0';
	}
	bool Behind(Pt A, Pt B) const { for (const Door& D : Shop.Doors) if (!D.bOpen && Room::Crosses(D, A, B)) return true; return false; }

	// ---- walking outside: a grid cut into sectors, with the crossings between sectors as a small road map
	static size_t Cell10(Pt P) { return size_t(std::clamp(int(P.Y / Room::Cell), 0, Room::NY - 1) * Room::NX + std::clamp(int((P.X + 4.2f) / Room::Cell), 0, Room::NX - 1)); }
	static Pt Mid(int X, int Y) { return Pt{district::MinX + (float(X) + 0.5f) * Fine, district::MinY + (float(Y) + 0.5f) * Fine}; }
	static float Near(const Slab& Q, Pt A, Pt B) { // distance from a segment to a box
		const Pt P = Local(Q, A), E = Local(Q, B); if (std::min(P.X, E.X) > Q.HX + 1.f || std::max(P.X, E.X) < -Q.HX - 1.f || std::min(P.Y, E.Y) > Q.HY + 1.f || std::max(P.Y, E.Y) < -Q.HY - 1.f) return 1.f;
		if (Hit(Q, A, (Q.Z0 + Q.Z1) * 0.5f, B, (Q.Z0 + Q.Z1) * 0.5f) <= 1.f) return 0.f;
		float D = std::min(Off(Q, A), Off(Q, B)); for (int K = 0; K < 4; ++K) D = std::min(D, SegmentDistance(Pt{K & 1 ? Q.HX : -Q.HX, K & 2 ? Q.HY : -Q.HY}, P, E)); return D;
	}
	static void Paint(Data& M, const Slab& Q, int By) {
		if (!Q.bSolid) return; const float R = Q.R + Roomy; const int X0 = std::max(0, int((Q.At.X - R - district::MinX) / Fine)), X1 = std::min(M.NX - 1, int((Q.At.X + R - district::MinX) / Fine)), Y0 = std::max(0, int((Q.At.Y - R - district::MinY) / Fine)), Y1 = std::min(M.NY - 1, int((Q.At.Y + R - district::MinY) / Fine));
		for (int Y = Y0; Y <= Y1; ++Y) for (int X = X0; X <= X1; ++X) if (Off(Q, Mid(X, Y)) < Roomy) { uint8_t& C = M.Block[size_t(Y * M.NX + X)]; C = uint8_t(C + By); }
	}
	static void Doors(Data& M, int Sx, int Sy, int Dir) { // crossings on the east (0) or north (1) edge
		Gate* Out = &M.Gates[size_t(((Sy * M.SX + Sx) * 2 + Dir) * Slots)]; for (int K = 0; K < Slots; ++K) Out[K] = Gate{};
		const int Fx = Sx * Side + (Dir ? 0 : Side - 1), Fy = Sy * Side + (Dir ? Side - 1 : 0); if (Dir ? Fy + 1 >= M.NY : Fx + 1 >= M.NX) return; int N = 0, Run = 0;
		const auto Ok = [&](int K) { const int X = Fx + (Dir ? K : 0), Y = Fy + (Dir ? 0 : K); return K < Side && X < M.NX && Y < M.NY && !M.Block[size_t(Y * M.NX + X)] && !M.Block[size_t((Y + Dir) * M.NX + X + 1 - Dir)]; };
		for (int K = 0; K <= Side; ++K) {
			if (Ok(K)) { ++Run; continue; }
			if (Run) { const int A = K - Run; int At[3] = {A + Run / 2, -1, -1}; if (Run > 7) { At[0] = A + 1; At[1] = K - 2; } if (Run > 14) At[2] = A + Run / 2; for (int I : At) if (I >= 0 && N < Slots) Out[N++] = Gate{int16_t(Fx + (Dir ? I : 0)), int16_t(Fy + (Dir ? 0 : I))}; }
			Run = 0;
		}
	}
	static Gate End(const Data& M, int Sx, int Sy, int K) { // crossing K of a sector, as the cell on this sector's side; also the shared number
		const int Q = K / Slots, X = Sx - (Q == 2), Y = Sy - (Q == 3); if (X < 0 || Y < 0) return Gate{}; Gate O = M.Gates[size_t(Id(M, Sx, Sy, K))]; if (O.AX >= 0) { O.AX = int16_t(O.AX + (Q == 2)); O.AY = int16_t(O.AY + (Q == 3)); } return O;
	}
	static int Id(const Data& M, int Sx, int Sy, int K) { const int Q = K / Slots; return (((Sy - (Q == 3)) * M.SX + Sx - (Q == 2)) * 2 + (Q & 1)) * Slots + K % Slots; }
	// Walking distance from one cell to all cells of its sector.
	static void Flood(const Data& M, int Sx, int Sy, int X, int Y, uint16_t* D, int16_t* Up = nullptr) {
		std::fill(D, D + Side * Side, Never); if (Up) std::fill(Up, Up + Side * Side, int16_t(-1)); const int Ox = Sx * Side, Oy = Sy * Side; int16_t Ring[16][Side * Side * 2]; int N[16] = {}, Left = 1, Cost = 0;
		const auto Ok = [&](int A, int B) { return A >= 0 && B >= 0 && A < Side && B < Side && Ox + A < M.NX && Oy + B < M.NY && !M.Block[size_t((Oy + B) * M.NX + Ox + A)]; };
		D[(Y - Oy) * Side + X - Ox] = 0; Ring[0][N[0]++] = int16_t((Y - Oy) * Side + X - Ox);
		for (; Left > 0; ++Cost) { int& Count = N[Cost & 15]; for (int K = 0; K < Count; ++K) { const int C = Ring[Cost & 15][K], A = C % Side, B = C / Side; --Left; if (D[C] != Cost) continue;
			for (int Dy = -1; Dy <= 1; ++Dy) for (int Dx = -1; Dx <= 1; ++Dx) { if ((!Dx && !Dy) || !Ok(A + Dx, B + Dy) || !Ok(A + Dx, B) || !Ok(A, B + Dy)) continue; const int T = C + Dy * Side + Dx, W = Cost + (Dx && Dy ? 11 : 8); if (W < D[T] && N[W & 15] < Side * Side * 2) { D[T] = uint16_t(W); if (Up) Up[T] = int16_t(C); Ring[W & 15][N[W & 15]++] = int16_t(T); ++Left; } } } Count = 0; }
	}
	static void Survey(Data& M, int Sx, int Sy) {
		uint16_t* F = &M.Far[size_t((Sy * M.SX + Sx) * Ends * Ends)]; std::fill(F, F + Ends * Ends, Never); uint16_t D[Side * Side]; Gate E[Ends]; for (int K = 0; K < Ends; ++K) E[K] = End(M, Sx, Sy, K);
		bool bBare = (Sx + 1) * Side <= M.NX && (Sy + 1) * Side <= M.NY; for (int Y = 0; bBare && Y < Side; ++Y) for (int X = 0; X < Side; ++X) if (M.Block[size_t((Sy * Side + Y) * M.NX + Sx * Side + X)]) { bBare = false; break; }
		for (int K = 0; K < Ends; ++K) { if (E[K].AX < 0) continue; if (!bBare) Flood(M, Sx, Sy, E[K].AX, E[K].AY, D);
			for (int J = 0; J < Ends; ++J) if (E[J].AX >= 0) { if (bBare) { const int A = std::abs(E[J].AX - E[K].AX), B = std::abs(E[J].AY - E[K].AY); F[K * Ends + J] = uint16_t(8 * std::max(A, B) + 3 * std::min(A, B)); } else F[K * Ends + J] = D[(E[J].AY - Sy * Side) * Side + E[J].AX - Sx * Side]; } }
	}
	bool Cell(Pt P, int& X, int& Y) const { // the open grid cell a person at P can start from
		const Data& M = *Map; const int X0 = int((P.X - district::MinX) / Fine), Y0 = int((P.Y - district::MinY) / Fine); float Best = 1e9f;
		for (int R = 0; R < 8 && Best > 1e8f; ++R) for (int B = Y0 - R; B <= Y0 + R; ++B) for (int A = X0 - R; A <= X0 + R; ++A) if (A >= 0 && B >= 0 && A < M.NX && B < M.NY && !M.Block[size_t(B * M.NX + A)]) { const float D = Mid(A, B).Dist(P) + (R && !Clear(P, Mid(A, B), 0.2f) ? 3.f : 0.f); if (D < Best) { Best = D; X = A; Y = B; } }
		return Best < 1e8f;
	}
	std::vector<Pt> Outside(Pt A, Pt B) const {
		if (Clear(A, B)) return {B};
		const Data& M = *Map; int Ax = 0, Ay = 0, Bx = 0, By = 0; if (!Cell(A, Ax, Ay) || !Cell(B, Bx, By)) return {};
		const int Sa = Ax / Side, Ta = Ay / Side, Sb = Bx / Side, Tb = By / Side; uint16_t Da[Side * Side], Db[Side * Side]; int16_t Up[Side * Side]; Flood(M, Sa, Ta, Ax, Ay, Da); Flood(M, Sb, Tb, Bx, By, Db);
		const size_t N = M.Gates.size(); if (G.size() != N) { G.assign(N, 0.f); Came.assign(N, -1); Mark.assign(N, 0); } ++Now;
		using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> Open; float Best = 1e9f; int Last = -2;
		if (Sa == Sb && Ta == Tb && Da[(By - Tb * Side) * Side + Bx - Sb * Side] != Never) { Best = float(Da[(By - Tb * Side) * Side + Bx - Sb * Side]); Last = -1; }
		const auto H = [&](int I) { const float X = float(std::abs(M.Gates[size_t(I)].AX - Bx)), Y = float(std::abs(M.Gates[size_t(I)].AY - By)); return 8.f * std::max(X, Y) + 3.f * std::min(X, Y); };
		const auto Put = [&](int I, float C, int F) { if (Mark[size_t(I)] == Now && G[size_t(I)] <= C) return; Mark[size_t(I)] = Now; G[size_t(I)] = C; Came[size_t(I)] = F; Open.push({C + H(I), I}); };
		for (int K = 0; K < Ends; ++K) { const Gate E = End(M, Sa, Ta, K); if (E.AX >= 0 && Da[(E.AY - Ta * Side) * Side + E.AX - Sa * Side] != Never) Put(Id(M, Sa, Ta, K), float(Da[(E.AY - Ta * Side) * Side + E.AX - Sa * Side]), -1); }
		while (!Open.empty()) {
			const Q T = Open.top(); Open.pop(); if (T.first >= Best) break; const int I = T.second; if (T.first > G[size_t(I)] + H(I) + 0.01f) continue;
			const int S = I / (2 * Slots), Dir = I / Slots % 2, Sx = S % M.SX, Sy = S / M.SX;
			for (int W = 0; W < 2; ++W) { // the sectors on both sides of the crossing
				const int X = Sx + (W && !Dir), Y = Sy + (W && Dir), K = (W ? 2 * Slots : 0) + Dir * Slots + I % Slots; if (X >= M.SX || Y >= M.SY) continue; const float C = G[size_t(I)] + (W ? 8.f : 0.f);
				const Gate E = End(M, X, Y, K); if (X == Sb && Y == Tb) { const uint16_t D = Db[(E.AY - Tb * Side) * Side + E.AX - Sb * Side]; if (D != Never && C + float(D) < Best) { Best = C + float(D); Last = I; } }
				if (M.Old[size_t(Y * M.SX + X)]) { Data& Mine = const_cast<Data&>(M); Mine.Old[size_t(Y * M.SX + X)] = 0; Survey(Mine, X, Y); } // only a World's own copy ever has old ones
				const uint16_t* F = &M.Far[size_t((Y * M.SX + X) * Ends * Ends + K * Ends)]; for (int J = 0; J < Ends; ++J) if (J != K && F[J] != Never) Put(Id(M, X, Y, J), C + float(F[J]), I);
			}
		}
		if (Last == -2) return Narrow(A, B);
		std::vector<Pt> Raw{B}; int Cx = Bx, Cy = By; std::vector<Pt> Bit;
		const auto Walk = [&](int Tx, int Ty) { // back from the current cell to a cell of the same sector
			if (!Clear(Mid(Cx, Cy), Mid(Tx, Ty))) { const int Sx = Cx / Side, Sy = Cy / Side; uint16_t D[Side * Side]; Flood(M, Sx, Sy, Tx, Ty, D, Up); for (int C = Up[(Cy - Sy * Side) * Side + Cx - Sx * Side]; C >= 0 && Up[C] >= 0; C = Up[C]) Raw.push_back(Mid(Sx * Side + C % Side, Sy * Side + C / Side)); }
			Raw.push_back(Mid(Tx, Ty)); Cx = Tx; Cy = Ty; };
		Raw.push_back(Mid(Bx, By));
		for (int I = Last; I >= 0; I = Came[size_t(I)]) {
			const Gate E = M.Gates[size_t(I)]; const int Dir = I / Slots % 2, Fx = E.AX + (Dir ? 0 : 1), Fy = E.AY + Dir; const bool bFar = Cx / Side == Fx / Side && Cy / Side == Fy / Side && !(Cx / Side == E.AX / Side && Cy / Side == E.AY / Side);
			if (bFar) { Walk(Fx, Fy); Walk2(Raw, Cx, Cy, E.AX, E.AY); } else { Walk(E.AX, E.AY); Walk2(Raw, Cx, Cy, Fx, Fy); }
		}
		Walk(Ax, Ay); std::reverse(Raw.begin(), Raw.end()); Raw.insert(Raw.begin(), A);
		std::vector<Pt> Way; for (size_t K = 0; K + 1 < Raw.size();) { size_t F = K + 1, Miss = 0; for (size_t T = K + 2; T < Raw.size() && Miss < 4; ++T) if (Clear(Raw[K], Raw[T])) { F = T; Miss = 0; } else ++Miss; Way.push_back(Raw[F]); K = F; }
		return Way;
	}
	// A gap he fits through can be too narrow for the squares of the walking grid. From an end that lies cut off behind one: the way through it in steps of a tenth, to the first square that is joined to the street.
	bool Street(Pt P, int& X, int& Y) const { X = int((P.X - district::MinX) / Fine); Y = int((P.Y - district::MinY) / Fine); return X >= 0 && Y >= 0 && X < Map->NX && Y < Map->NY && !Map->Block[size_t(Y * Map->NX + X)] && Map->Main && (*Map->Main)[size_t(Y * Map->NX + X)] && Clear(P, Mid(X, Y)); }
	std::vector<Pt> Gap_(Pt P) const {
		constexpr int N = 101, C = N / 2; constexpr float S = 0.1f; std::vector<int> From(size_t(N * N), -2), Open{C * N + C}; From[size_t(Open[0])] = -1; const auto At = [&](int K) { return P + Pt{float(K % N - C), float(K / N - C)} * S; };
		for (size_t I = 0; I < Open.size(); ++I) {
			const int K = Open[I], X = K % N, Y = K / N; int A, B; if (Street(At(K), A, B)) { std::vector<Pt> Raw; for (int Q = K; Q >= 0; Q = From[size_t(Q)]) Raw.push_back(At(Q)); std::reverse(Raw.begin(), Raw.end()); std::vector<Pt> Way{P}; for (size_t Q = 0; Q + 1 < Raw.size();) { size_t F = Q + 1; while (F + 1 < Raw.size() && Clear(Raw[Q], Raw[F + 1], Body - 0.001f)) ++F; Way.push_back(Raw[F]); Q = F; } return Way; }
			if (X == 0 || Y == 0 || X == N - 1 || Y == N - 1) continue; for (const int J : {K - 1, K + 1, K - N, K + N}) if (From[size_t(J)] == -2 && !Inside(At(J)) && Free(At(J))) { From[size_t(J)] = K; Open.push_back(J); } }
		return {};
	}
	std::vector<Pt> Narrow(Pt A, Pt B) const {
		if (bGray) return {}; int X = 0, Y = 0; const auto Cut = [&](Pt P) { return !(Cell(P, X, Y) && (*Map->Main)[size_t(Y * Map->NX + X)]); }; const bool bA = Cut(A), bB = Cut(B); if (!bA && !bB) return {};
		std::vector<Pt> Out{A}, In{B}; if (bA && (Out = Gap_(A)).empty()) return {}; if (bB && (In = Gap_(B)).empty()) return {}; std::vector<Pt> Way = Outside(Out.back(), In.back()); if (Way.empty()) return {};
		Way.insert(Way.begin(), Out.begin() + 1, Out.end()); Way.insert(Way.end(), In.rbegin() + 1, In.rend()); return Way;
	}
	static void Walk2(std::vector<Pt>& Raw, int& Cx, int& Cy, int X, int Y) { Raw.push_back(Mid(X, Y)); Cx = X; Cy = Y; }

	// ---- standing cars
	static Slab CarSlab(const Car& C, int Id, bool bCab) { const Pt H = CarSize(C.Model); const bool bVan = C.Model == 4;
		return bCab ? Slab{C.At + C.Face * (bVan ? -0.4f : -0.25f), C.Face, bVan ? 2.6f : 1.25f, bVan ? 1.0f : 0.72f, 0.9f, bVan ? 2.45f : 1.52f, bVan ? 2.8f : 1.45f, 4, Id, false, true} : Slab{C.At, C.Face, H.X, H.Y, 0.f, bVan ? 1.2f : 1.0f, Len(H), 4, Id, true, true}; }
	void Stamp(const Car& C, int By) { Stamp(CarSlab(C, 0, false), By); }
	void Stamp(const Slab& Q, int By) {
		auto M = Map.use_count() == 1 ? std::const_pointer_cast<Data>(Map) : std::make_shared<Data>(*Map); Paint(*M, Q, By);
		const int X0 = std::max(0, int((Q.At.X - Q.R - 0.6f - district::MinX) / (Fine * Side)) - 1), X1 = std::min(M->SX - 1, int((Q.At.X + Q.R + 0.6f - district::MinX) / (Fine * Side))), Y0 = std::max(0, int((Q.At.Y - Q.R - 0.6f - district::MinY) / (Fine * Side)) - 1), Y1 = std::min(M->SY - 1, int((Q.At.Y + Q.R + 0.6f - district::MinY) / (Fine * Side)));
		for (int Y = Y0; Y <= Y1; ++Y) for (int X = X0; X <= X1; ++X) for (int D = 0; D < 2; ++D) Doors(*M, X, Y, D);
		for (int Y = Y0; Y <= std::min(M->SY - 1, Y1 + 1); ++Y) for (int X = X0; X <= std::min(M->SX - 1, X1 + 1); ++X) M->Old[size_t(Y * M->SX + X)] = 1; // surveyed when somebody walks there
		Map = M;
	}
	void Hide() { // walls of cars, and the cover that goes with them
		CarSlabs.clear(); for (size_t K = 0; K < CarList.size(); ++K) if (CarList[K].bHere) { CarSlabs.push_back(CarSlab(CarList[K], int(K), false)); CarSlabs.push_back(CarSlab(CarList[K], int(K), true)); }
		for (const Slab& Q : Bars_) { CarSlabs.push_back(Q); CarSlabs.push_back(Q); }
		CoverList.clear(); for (const Spot& S : Map->Cover) if (Inside(S.At) || Free(S.At)) CoverList.push_back(S);
		for (const Car& C : CarList) if (C.bHere) { const Pt H = CarSize(C.Model), N{-C.Face.Y, C.Face.X}; for (int S = -1; S <= 1; S += 2) for (float L : {-0.62f, 0.62f}) { const Pt P = C.At + C.Face * (H.X * L) + N * (float(S) * (H.Y + 0.42f)); if (Free(P)) CoverList.push_back(Spot{P, N * float(-S), 0.f, 1}); } }
	}
	static float Overlap(const Slab& Q, Pt C, Pt F, Pt H, Pt& Out) { // separating axes of two turned boxes; Out moves the second one free
		const Pt D = C - Q.At; if (Len(D) > Q.R + Len(H)) return 0.f; const Pt Ax[4] = {Q.Dir, {-Q.Dir.Y, Q.Dir.X}, F, {-F.Y, F.X}}; float Best = 1e9f;
		const auto Dot = [](Pt A, Pt B) { return A.X * B.X + A.Y * B.Y; };
		for (const Pt& A : Ax) { const float R = Q.HX * std::fabs(Dot(A, Ax[0])) + Q.HY * std::fabs(Dot(A, Ax[1])) + H.X * std::fabs(Dot(A, Ax[2])) + H.Y * std::fabs(Dot(A, Ax[3])), S = Dot(D, A), O = R - std::fabs(S); if (O <= 0.f) return 0.f; if (O < Best) { Best = O; Out = A * (S < 0.f ? -O : O); } }
		return Best;
	}
	static Pt ToPt(district::XY P) { return Pt{P.X, P.Y}; }

	static std::shared_ptr<const Data> Base(bool bGray) { if (bGray) { static const std::shared_ptr<const Data> G = Make(true); return G; } static const std::shared_ptr<const Data> B = Make(false); return B; }
	static std::shared_ptr<const Data> Make(bool bGray) {
		auto P = std::make_shared<Data>(); Data& M = *P; const float W = district::MaxX - district::MinX, H = district::MaxY - district::MinY;
		M.BX = int(W / Wide) + 3; M.BY = int(H / Wide) + 3; M.Bucket.resize(size_t(M.BX * M.BY)); M.NX = int(W / Fine); M.NY = int(H / Fine); M.SX = (M.NX + Side - 1) / Side; M.SY = (M.NY + Side - 1) / Side; M.Block.assign(size_t(M.NX * M.NY), 0); M.Gates.resize(size_t(M.SX * M.SY * 2 * Slots)); M.Far.assign(size_t(M.SX * M.SY * Ends * Ends), Never); M.Old.assign(size_t(M.SX * M.SY), 0);
		const auto Build = [&](const district::BoxDef& B) {
			const float A = B.Yaw * 3.14159265f / 180.f; const Slab Q{{B.X, B.Y}, {std::cos(A), std::sin(A)}, B.HX, B.HY, B.Z0, B.Z1, std::hypot(B.HX, B.HY), B.Kind, -1, B.Z0 < 1.9f && !(B.Kind == 5 || B.Z1 < 0.32f), !B.See}; const int I = int(M.Slabs.size()); M.Slabs.push_back(Q); Paint(M, Q, 1);
			const float Rx = Q.HX * std::fabs(Q.Dir.X) + Q.HY * std::fabs(Q.Dir.Y), Ry = Q.HX * std::fabs(Q.Dir.Y) + Q.HY * std::fabs(Q.Dir.X);
			for (int Y = std::max(0, int((B.Y - Ry - district::MinY + Wide) / Wide)); Y <= std::min(M.BY - 1, int((B.Y + Ry - district::MinY + Wide) / Wide)); ++Y) for (int X = std::max(0, int((B.X - Rx - district::MinX + Wide) / Wide)); X <= std::min(M.BX - 1, int((B.X + Rx - district::MinX + Wide) / Wide)); ++X) M.Bucket[size_t(Y * M.BX + X)].push_back(I);
		};
		if (bGray) for (const auto& B : graymap::Boxes) Build(B); else { for (const auto& B : district::Boxes) Build(B); for (const Nook& N : Nooks) if (N.bPiece) Build({NookBox::X(N), NookBox::Y(N), N.OutX != 0.f ? 90.f : 0.f, NookBox::Long, NookBox::Deep, 0.f, NookBox::High, 1, 0}); } // what he hides behind is solid
		Paint(M, Slab{{0.f, 5.4f}, {1.f, 0.f}, 4.4f, 5.75f, 0.f, 4.f, 7.3f, 3, -1, true, true}, 1); // the shop itself belongs to Room
		const auto Stand = [&](const district::CarDef& C) { Paint(M, CarSlab(Car{ToPt(C.At), ToPt(C.Face), C.Model, true}, 0, false), 1); };
		if (bGray) for (const auto& C : graymap::Cars) Stand(C); else for (const auto& C : district::Cars) Stand(C);
		for (int Y = 0; Y < M.SY; ++Y) for (int X = 0; X < M.SX; ++X) for (int D = 0; D < 2; ++D) Doors(M, X, Y, D);
		for (int Y = 0; Y < M.SY; ++Y) for (int X = 0; X < M.SX; ++X) Survey(M, X, Y);
		const Room R; for (int K = 0; K < 2; ++K) { // walking distance from each of the shop's doors, over the room's own grid
			std::vector<float>& D = M.Indoor[size_t(K)]; D.assign(size_t(Room::NX * Room::NY), 1e6f); using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> Open; const int S = int(Cell10(R.Nearest(Mat_[K]))); D[size_t(S)] = 0.f; Open.push({0.f, S});
			while (!Open.empty()) { const Q T = Open.top(); Open.pop(); if (T.first > D[size_t(T.second)]) continue; const int X = T.second % Room::NX, Y = T.second / Room::NX; for (int I = 0; I < 9; ++I) { const int A = X + I % 3 - 1, B = Y + I / 3 - 1; if (A < 0 || B < 0 || A >= Room::NX || B >= Room::NY || !R.Free(Pt{-4.2f + (float(A) + 0.5f) * Room::Cell, (float(B) + 0.5f) * Room::Cell})) continue; const float C = T.first + (I % 2 ? 0.1f : 0.1414f); float& O = D[size_t(B * Room::NX + A)]; if (C + 1e-5f < O) { O = C; Open.push({C, B * Room::NX + A}); } } }
		}
		if (bGray) return P;
		{ auto In = std::make_shared<std::vector<uint8_t>>(M.Block.size(), uint8_t(0)); const auto Ok = [&](int X, int Y) { return X >= 0 && Y >= 0 && X < M.NX && Y < M.NY && !M.Block[size_t(Y * M.NX + X)]; };
			std::vector<int> S{int((-2.5f - district::MinY) / Fine) * M.NX + int((2.2f - district::MinX) / Fine)}; (*In)[size_t(S[0])] = 1;
			while (!S.empty()) { const int C = S.back(), X = C % M.NX, Y = C / M.NX; S.pop_back(); for (int K = 0; K < 4; ++K) { const int A = X + (K == 0) - (K == 1), B = Y + (K == 2) - (K == 3); if (Ok(A, B) && !(*In)[size_t(B * M.NX + A)]) { (*In)[size_t(B * M.NX + A)] = 1; S.push_back(B * M.NX + A); } } } M.Main = In; }
		const auto Copy = [](const district::SpotDef& S) { return Spot{ToPt(S.At), ToPt(S.Face), S.Z, S.Kind}; };
		for (const auto& S : district::Spawns) M.Spawns.push_back(Copy(S)); for (const auto& S : district::Posts) M.Posts.push_back(Copy(S)); for (const auto& C : pawnshop::Cover) M.Cover.push_back(Spot{nr::ToPt(C), {0.f, -1.f}, 0.f, 1}); for (const auto& S : district::Cover) M.Cover.push_back(Copy(S));
		for (const auto& L : district::Lanes) M.Lanes.push_back(Lane{ToPt(L.A), ToPt(L.B), {L.Next[0], L.Next[1], L.Next[2]}, L.Speed, L.bWalk, L.Junction, L.NorthSouth != 0, L.Kind, L.From});
		for (const auto& Q : district::Places) M.Places.push_back(Place{Q.Id, Q.Name, ToPt(Q.At), ToPt(Q.Face), Q.Kind});
		return P;
	}
};

} // namespace nr
