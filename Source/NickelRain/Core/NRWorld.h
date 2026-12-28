// Nickel Rain core: the open district and the shop as one place to walk, look, hide and drive in.
#pragma once
#include "NRDistrictMap.h"
#include "NRRoom.h"
#include <cstring>
#include <memory>

namespace nr {

struct Spot { Pt At; Pt Face; float Z = 0.f; int Kind = 0; }; // cover: 1 low, 2 tall corner. Spawns: 0 on foot, 1 by car. Posts: 0 window, 1 roof

class World {
public:
	struct Lane { Pt A, B; int Next[3]; float Speed; bool bWalk; int Junction; bool bNorthSouth; int Kind; }; // Next: straight, left, right or -1. Kind: 0 street, 1 crossing or turn, 2 alley
	struct Car { Pt At, Face; int Model; bool bHere; };                                                        // Model as in district::CarDef
	struct Place { const char* Id; const char* Name; Pt At, Face; int Kind; };                                 // 0 job, 1 hideout, 2 small score, 3 call box, 4 secret, 5 other

	Room& Shop;                                     // doors, power, smoke inside, as today
	bool bShutterOpen = false, bBackOpen = false;   // the shop's street and back doors
	static constexpr float Body = 0.27f;

	explicit World(Room& InShop) : Shop(InShop), Map(Base()) {
		for (const auto& C : district::Cars) CarList.push_back(Car{ToPt(C.At), ToPt(C.Face), C.Model, true});
		Hide();
	}

	bool Inside(Pt P) const { return std::fabs(P.X) < 4.2f && P.Y > 0.f && P.Y < 11.f; }
	bool OnRoad(Pt P) const { for (const auto& R : district::Roads) if (P.X > R[0].X && P.X < R[1].X && P.Y > R[0].Y && P.Y < R[1].Y) return true; return false; }
	float Ground(Pt P) const { for (const auto& F : district::Floors) if (P.X > F[0] && P.X < F[2] && P.Y > F[1] && P.Y < F[3]) return F[4]; return OnRoad(P) ? -0.13f : 0.f; } // pavement and shop floor are 0, a hotel lobby lies higher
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
	// Walls between two points, for sound.
	int Walls(Pt A, Pt B) const {
		int N = Shut(A, 1.f, B, 1.f) < 1.f ? 1 : 0; float T0, T1; if (Clip(A, B, 0.f, T0, T1)) N += Shop.Walls(Mix(A, B, T0), Mix(A, B, T1));
		int Seen[24], S = 0; Along(A, B, 0.f, [&](int I) { const Slab& Q = Map->Slabs[size_t(I)]; if (Q.Kind != 0 && Q.Kind != 3) return true; for (int K = 0; K < S; ++K) if (Seen[K] == I) return true; if (S < 24 && Hit(Q, A, 1.f, B, 1.f) < 1.f) { Seen[S++] = I; N += Q.Kind == 0 ? 2 : 1; } return true; });
		return N;
	}

	// Shortest walk, straightened. A closed shop door costs extra but does not end the path: whoever walks it has to open it. Empty when there is none.
	std::vector<Pt> Path(Pt A, Pt B) const {
		A = Nearest(A); B = Nearest(B); const bool bA = Inside(A), bB = Inside(B);
		if (bA && bB) return Shop.Path(A, B);
		if (!bA && !bB) return Outside(A, B);
		const Pt In = bA ? A : B, Off = bA ? B : A; int Best = -1; float Cost = 1e9f; std::vector<Pt> Way;
		for (int K = 0; K < 2; ++K) {
			std::vector<Pt> W = bA ? Outside(Step_[K], Off) : Outside(Off, Step_[K]); if (W.empty()) continue;
			const float C = Map->Indoor[size_t(K)][Cell10(In)] + Room::Length(bA ? Step_[K] : Off, W) + ((K ? bBackOpen : bShutterOpen) ? 0.f : 14.f);
			if (C < Cost) { Cost = C; Best = K; Way = std::move(W); }
		}
		if (Best < 0) return {};
		std::vector<Pt> R = bA ? Shop.Path(A, Mat_[Best]) : Shop.Path(Mat_[Best], B);
		if (bA) { R.push_back(Step_[Best]); R.insert(R.end(), Way.begin(), Way.end()); return R; }
		Way.push_back(Mat_[Best]); Way.insert(Way.end(), R.begin(), R.end()); return Way;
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
	int Park(Pt At, Pt Face, int Model) {
		size_t K = std::size(district::Cars); while (K < CarList.size() && CarList[K].bHere) ++K;
		if (K >= CarList.size()) CarList.resize(K + 1); CarList[K] = Car{At, Norm(Face), Model, true}; Stamp(CarList[K], 1); Hide(); return int(K);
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
		std::array<std::vector<float>, 2> Indoor;
		std::vector<Spot> Spawns, Posts, Cover; std::vector<Lane> Lanes; std::vector<Place> Places;
	};
	std::shared_ptr<const Data> Map; std::vector<Car> CarList; std::vector<Slab> CarSlabs; std::vector<Spot> CoverList;
	mutable std::vector<float> G; mutable std::vector<int> Came; mutable std::vector<uint32_t> Mark; mutable uint32_t Now = 0; mutable float T0_ = 0.f, T1_ = 0.f;

	static Pt Mix(Pt A, Pt B, float T) { return Pt{A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T}; }
	static Pt Local(const Slab& Q, Pt P) { const Pt D = P - Q.At; return Pt{D.X * Q.Dir.X + D.Y * Q.Dir.Y, D.Y * Q.Dir.X - D.X * Q.Dir.Y}; }
	static Pt Turn(const Slab& Q, Pt V) { return Pt{V.X * Q.Dir.X - V.Y * Q.Dir.Y, V.X * Q.Dir.Y + V.Y * Q.Dir.X}; }
	static float Off(const Slab& Q, Pt P) { const Pt L = Local(Q, P); return std::hypot(std::max(0.f, std::fabs(L.X) - Q.HX), std::max(0.f, std::fabs(L.Y) - Q.HY)); }
	static Slab Leaf(int K) { return K ? Slab{{2.75f, 11.1f}, {1.f, 0.f}, 0.46f, 0.09f, 0.f, 2.1f, 0.5f, 3, -1, true, true} : Slab{{2.2f, -0.19f}, {1.f, 0.f}, 0.61f, 0.16f, 0.f, 2.66f, 0.7f, 3, -1, true, true}; }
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
	Pt Out(Pt P, float R) const {
		Pt Best{}; float Deep = 0.f;
		const auto Try = [&](const Slab& Q) {
			const Pt L = Local(Q, P), E{std::fabs(L.X) - Q.HX, std::fabs(L.Y) - Q.HY}; const float Sx = L.X < 0.f ? -1.f : 1.f, Sy = L.Y < 0.f ? -1.f : 1.f; Pt V; float D;
			if (E.X > 0.f && E.Y > 0.f) { const float H = std::hypot(E.X, E.Y); D = R - H; V = Pt{E.X * Sx, E.Y * Sy} * (D / std::max(H, 1e-4f)); }
			else if (E.X > E.Y) { D = R - E.X; V = Pt{Sx * D, 0.f}; } else { D = R - E.Y; V = Pt{0.f, Sy * D}; }
			if (D > Deep) { Deep = D; Best = Turn(Q, V); }
		};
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
		const Pt P = Local(Q, A), E = Local(Q, B); float T0 = 0.f, T1 = 1.f; const float O[3] = {P.X, P.Y, ZA - (Q.Z0 + Q.Z1) * 0.5f}, D[3] = {E.X - P.X, E.Y - P.Y, ZB - ZA}, H[3] = {Q.HX, Q.HY, (Q.Z1 - Q.Z0) * 0.5f};
		for (int K = 0; K < 3; ++K) {
			if (std::fabs(D[K]) < 1e-7f) { if (std::fabs(O[K]) >= H[K]) return 2.f; continue; }
			float U = (-H[K] - O[K]) / D[K], V = (H[K] - O[K]) / D[K]; if (U > V) std::swap(U, V); T0 = std::max(T0, U); T1 = std::min(T1, V); if (T0 >= T1) return 2.f;
		}
		return T0;
	}
	float First(Pt A, float ZA, Pt B, float ZB, bool bAny) const {
		float T = 2.f; Along(A, B, 0.f, [&](int I) { const Slab& Q = Map->Slabs[size_t(I)]; if (Q.bOpaque) T = std::min(T, Hit(Q, A, ZA, B, ZB)); return !bAny || T >= 1.f; });
		for (const Slab& Q : CarSlabs) { if (bAny && T < 1.f) break; if (SegmentDistance(Q.At, A, B) < Q.R) T = std::min(T, Hit(Q, A, ZA, B, ZB)); }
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
				const uint16_t* F = &M.Far[size_t((Y * M.SX + X) * Ends * Ends + K * Ends)]; for (int J = 0; J < Ends; ++J) if (J != K && F[J] != Never) Put(Id(M, X, Y, J), C + float(F[J]), I);
			}
		}
		if (Last == -2) return {};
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
	static void Walk2(std::vector<Pt>& Raw, int& Cx, int& Cy, int X, int Y) { Raw.push_back(Mid(X, Y)); Cx = X; Cy = Y; }

	// ---- standing cars
	static Slab CarSlab(const Car& C, int Id, bool bCab) { const Pt H = CarSize(C.Model); const bool bVan = C.Model == 4;
		return bCab ? Slab{C.At + C.Face * (bVan ? -0.4f : -0.25f), C.Face, bVan ? 2.6f : 1.25f, bVan ? 1.0f : 0.72f, 0.9f, bVan ? 2.45f : 1.52f, bVan ? 2.8f : 1.45f, 4, Id, false, true} : Slab{C.At, C.Face, H.X, H.Y, 0.f, bVan ? 1.2f : 1.0f, Len(H), 4, Id, true, true}; }
	void Stamp(const Car& C, int By) {
		auto M = Map.use_count() == 1 ? std::const_pointer_cast<Data>(Map) : std::make_shared<Data>(*Map); const Slab Q = CarSlab(C, 0, false); Paint(*M, Q, By);
		const int X0 = std::max(0, int((Q.At.X - Q.R - 0.6f - district::MinX) / (Fine * Side)) - 1), X1 = std::min(M->SX - 1, int((Q.At.X + Q.R + 0.6f - district::MinX) / (Fine * Side)) + 1), Y0 = std::max(0, int((Q.At.Y - Q.R - 0.6f - district::MinY) / (Fine * Side)) - 1), Y1 = std::min(M->SY - 1, int((Q.At.Y + Q.R + 0.6f - district::MinY) / (Fine * Side)) + 1);
		for (int Y = Y0; Y <= Y1; ++Y) for (int X = X0; X <= X1; ++X) for (int D = 0; D < 2; ++D) Doors(*M, X, Y, D);
		for (int Y = Y0; Y <= std::min(M->SY - 1, Y1 + 1); ++Y) for (int X = X0; X <= std::min(M->SX - 1, X1 + 1); ++X) Survey(*M, X, Y);
		Map = M;
	}
	void Hide() { // walls of cars, and the cover that goes with them
		CarSlabs.clear(); for (size_t K = 0; K < CarList.size(); ++K) if (CarList[K].bHere) { CarSlabs.push_back(CarSlab(CarList[K], int(K), false)); CarSlabs.push_back(CarSlab(CarList[K], int(K), true)); }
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

	static std::shared_ptr<const Data> Base() { static const std::shared_ptr<const Data> B = Make(); return B; }
	static std::shared_ptr<const Data> Make() {
		auto P = std::make_shared<Data>(); Data& M = *P; const float W = district::MaxX - district::MinX, H = district::MaxY - district::MinY;
		M.BX = int(W / Wide) + 3; M.BY = int(H / Wide) + 3; M.Bucket.resize(size_t(M.BX * M.BY)); M.NX = int(W / Fine); M.NY = int(H / Fine); M.SX = (M.NX + Side - 1) / Side; M.SY = (M.NY + Side - 1) / Side; M.Block.assign(size_t(M.NX * M.NY), 0); M.Gates.resize(size_t(M.SX * M.SY * 2 * Slots)); M.Far.assign(size_t(M.SX * M.SY * Ends * Ends), Never);
		for (const auto& B : district::Boxes) {
			const float A = B.Yaw * 3.14159265f / 180.f; const Slab Q{{B.X, B.Y}, {std::cos(A), std::sin(A)}, B.HX, B.HY, B.Z0, B.Z1, std::hypot(B.HX, B.HY), B.Kind, -1, B.Z0 < 1.9f, !B.See}; const int I = int(M.Slabs.size()); M.Slabs.push_back(Q); Paint(M, Q, 1);
			const float Rx = Q.HX * std::fabs(Q.Dir.X) + Q.HY * std::fabs(Q.Dir.Y), Ry = Q.HX * std::fabs(Q.Dir.Y) + Q.HY * std::fabs(Q.Dir.X);
			for (int Y = std::max(0, int((B.Y - Ry - district::MinY + Wide) / Wide)); Y <= std::min(M.BY - 1, int((B.Y + Ry - district::MinY + Wide) / Wide)); ++Y) for (int X = std::max(0, int((B.X - Rx - district::MinX + Wide) / Wide)); X <= std::min(M.BX - 1, int((B.X + Rx - district::MinX + Wide) / Wide)); ++X) M.Bucket[size_t(Y * M.BX + X)].push_back(I);
		}
		Paint(M, Slab{{0.f, 5.4f}, {1.f, 0.f}, 4.4f, 5.75f, 0.f, 4.f, 7.3f, 3, -1, true, true}, 1); // the shop itself belongs to Room
		for (const auto& C : district::Cars) Paint(M, CarSlab(Car{ToPt(C.At), ToPt(C.Face), C.Model, true}, 0, false), 1);
		for (int Y = 0; Y < M.SY; ++Y) for (int X = 0; X < M.SX; ++X) for (int D = 0; D < 2; ++D) Doors(M, X, Y, D);
		for (int Y = 0; Y < M.SY; ++Y) for (int X = 0; X < M.SX; ++X) Survey(M, X, Y);
		const Room R; for (int K = 0; K < 2; ++K) { // walking distance from each of the shop's doors, over the room's own grid
			std::vector<float>& D = M.Indoor[size_t(K)]; D.assign(size_t(Room::NX * Room::NY), 1e6f); using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> Open; const int S = int(Cell10(R.Nearest(Mat_[K]))); D[size_t(S)] = 0.f; Open.push({0.f, S});
			while (!Open.empty()) { const Q T = Open.top(); Open.pop(); if (T.first > D[size_t(T.second)]) continue; const int X = T.second % Room::NX, Y = T.second / Room::NX; for (int I = 0; I < 9; ++I) { const int A = X + I % 3 - 1, B = Y + I / 3 - 1; if (A < 0 || B < 0 || A >= Room::NX || B >= Room::NY || !R.Free(Pt{-4.2f + (float(A) + 0.5f) * Room::Cell, (float(B) + 0.5f) * Room::Cell})) continue; const float C = T.first + (I % 2 ? 0.1f : 0.1414f); float& O = D[size_t(B * Room::NX + A)]; if (C + 1e-5f < O) { O = C; Open.push({C, B * Room::NX + A}); } } }
		}
		const auto Copy = [](const district::SpotDef& S) { return Spot{ToPt(S.At), ToPt(S.Face), S.Z, S.Kind}; };
		for (const auto& S : district::Spawns) M.Spawns.push_back(Copy(S)); for (const auto& S : district::Posts) M.Posts.push_back(Copy(S)); for (const auto& C : pawnshop::Cover) M.Cover.push_back(Spot{nr::ToPt(C), {0.f, -1.f}, 0.f, 1}); for (const auto& S : district::Cover) M.Cover.push_back(Copy(S));
		for (const auto& L : district::Lanes) M.Lanes.push_back(Lane{ToPt(L.A), ToPt(L.B), {L.Next[0], L.Next[1], L.Next[2]}, L.Speed, L.bWalk, L.Junction, L.NorthSouth != 0, L.Kind});
		for (const auto& Q : district::Places) M.Places.push_back(Place{Q.Id, Q.Name, ToPt(Q.At), ToPt(Q.Face), Q.Kind});
		return P;
	}
};

} // namespace nr
