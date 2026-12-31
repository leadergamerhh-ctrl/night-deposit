// Night Deposit core: walls, sight lines, light and walking inside the pawnshop.
#pragma once
#include "NRGadgets.h"
#include "NRPawnshopMap.h"
#include <array>
#include <cmath>
#include <functional>
#include <queue>
#include <vector>

namespace nr {

inline Pt operator+(Pt A, Pt B) { return Pt{A.X + B.X, A.Y + B.Y}; }
inline Pt operator-(Pt A, Pt B) { return Pt{A.X - B.X, A.Y - B.Y}; }
inline Pt operator*(Pt A, float K) { return Pt{A.X * K, A.Y * K}; }
inline float Len(Pt A) { return std::hypot(A.X, A.Y); }
inline Pt Norm(Pt A) { const float L = Len(A); return L > 1e-5f ? A * (1.f / L) : Pt{}; }
inline Pt ToPt(pawnshop::XY A) { return Pt{A.X, A.Y}; }

struct Leaf { Pt At, Dir; float Long; };       // a door that stands open: hinge, direction to its free edge, width. 0 office, 1 stock, 2 connecting, 3 back door, 4 and 5 the two halves of the street door, 6 the fuse box, 7 the safe
inline constexpr int Hangs = 8;
inline constexpr Leaf OpenLeaf[Hangs] = {{{-3.598f, 6.716f}, {-0.1736f, -0.9848f}, 0.9f}, {{2.702f, 6.716f}, {-0.1736f, -0.9848f}, 0.9f}, {{0.024f, 7.402f}, {0.9848f, -0.1736f}, 0.9f}, {{2.275f, 11.f}, {-0.2588f, -0.9659f}, 0.9f}, {{1.542f, -0.05f}, {-0.0872f, 0.9962f}, 0.65f}, {{2.858f, -0.05f}, {0.0872f, 0.9962f}, 0.65f}, {{4.061f, 9.65f}, {-0.866f, 0.5f}, 0.4f}, {{-3.57f, 9.982f}, {-0.4226f, -0.9063f}, 0.8f}};
// How a leaf hangs: which way it points when shut, the sense in which it turns to where OpenLeaf has it, and how far it goes that way and the other way, radians. A door swings both ways, always away from the player; the fuse box and the safe only one way. Y0 to Y1: its thickness, to the left of where it points. Z0 to Z1: how high it hangs.
struct Hinge { Pt Shut; float Sense, Far, Back, Y0 = -0.025f, Y1 = 0.025f, Z0 = 0.f, Z1 = 2.1f; };
inline constexpr Hinge Hinges[Hangs] = {{{1.f, 0.f}, -1.f, 1.745f, 1.745f}, {{1.f, 0.f}, -1.f, 1.745f, 1.745f}, {{0.f, 1.f}, -1.f, 1.745f, 1.745f}, {{1.f, 0.f}, -1.f, 1.833f, 1.466f}, {{1.f, 0.f}, 1.f, 1.658f, 1.361f}, {{-1.f, 0.f}, -1.f, 1.658f, 1.361f}, {{0.f, -1.f}, -1.f, 2.0944f, 0.f, -0.034f, 0.006f, 1.15f, 1.712f}, {{1.f, 0.f}, -1.f, 2.0071f, 0.f, -0.076f, 0.281f, 0.21f, 1.42f}};
struct Door { Pt At; bool bAlongY = false; bool bOpen = false; bool bLeftByThief = false; };
struct Cloud { Pt At; float Radius = 0.f, Left = 0.f; };

class Room {
public:
	static constexpr int NX = pawnshop::NX, NY = pawnshop::NY;
	static constexpr float Cell = pawnshop::Cell, DoorHalf = 0.46f;
	std::vector<Door> Doors;
	std::vector<Cloud> Smoke;
	std::array<float, size_t(Hangs)> Ajar{}; std::array<int8_t, size_t(Hangs)> Swings{}; // for every leaf: its angle now, 0 shut, positive toward OpenLeaf; and which way it is opening
	std::array<bool, 3> Power{{true, true, true}}; // index 1 shop, 2 back rooms
	int Lever = 0;                                 // where the fuse lever is tonight: 0 the box by the back door, 1 a bare switch on the wall of the shop, left of the stock room door
	Pt Fuse() const { return Lever ? Pt{3.3f, 6.f} : ToPt(pawnshop::FuseStand); } // where one stands to throw it: everybody asks here

	Room() {
		for (const auto& D : pawnshop::Doors) Doors.push_back(Door{ToPt(D.At), D.bAlongY});
		for (int Y = 0; Y < NY; ++Y)
			for (int X = 0; X < NX; ++X) {
				Solid[I(X, Y)] = Digit(pawnshop::Solid[Y][X]);
				Opaque[I(X, Y)] = Digit(pawnshop::Opaque[Y][X]);
			}
		Inflate(BodyRadius, Wide); Inflate(0.16f, Slim);
		for (int Y = 0; Y < NY; ++Y) for (int X = 0; X < NX; ++X) for (int K = 0; K < 12; ++K) if (const Leaf& L = OpenLeaf[K % 6]; SegmentDistance(Mid(X, Y), L.At, L.At + (K < 6 ? L.Dir : LeafDir(K % 6, -Hinges[K % 6].Back)) * L.Long) < 0.22f) Leaves[I(X, Y)] = uint16_t(Leaves[I(X, Y)] | 1 << K);
		for (int Y = 0; Y < NY; ++Y) for (int X = 0; X < NX; ++X) for (int K = 12; K < 15; ++K) if ((K < 14 ? Beside(K - 6, Hinges[K - 6].Far, Mid(X, Y)) : std::hypot(std::max(0.f, std::fabs(Mid(X, Y).X - GrateAt.X) - GrateX), std::max(0.f, std::fabs(Mid(X, Y).Y - GrateAt.Y) - GrateY))) < 0.22f) Leaves[I(X, Y)] = uint16_t(Leaves[I(X, Y)] | 1 << K);
	}

	static Pt LeafDir(int K, float A) { const Hinge& H = Hinges[K]; const float C = std::cos(A), S = std::sin(A) * H.Sense; return Pt{H.Shut.X * C - H.Shut.Y * S, H.Shut.X * S + H.Shut.Y * C}; } // where a leaf points at an angle of Ajar
	static float Beside(int K, float A, Pt P) { const Hinge& H = Hinges[K]; const Pt D = LeafDir(K, A), Q = P - OpenLeaf[K].At; const float X = Q.X * D.X + Q.Y * D.Y, Y = Q.Y * D.X - Q.X * D.Y; return std::hypot(std::max({0.f, -X, X - OpenLeaf[K].Long}), std::max({0.f, H.Y0 - Y, Y - H.Y1})); } // metres from a leaf at that angle
	static constexpr Pt GrateAt{-3.615f, 0.525f}; static constexpr float GrateX = 0.405f, GrateY = 0.365f; // the open hole in the floor and the lid that leans on the wall behind it
	static constexpr float BodyRadius = 0.27f;
	bool Free(Pt P, bool bSlim = false) const {
		const int X = CX(P.X), Y = CY(P.Y);
		return In(X, Y) && !(bSlim ? Slim : Wide)[I(X, Y)];
	}
	// The nearest place a person can stand.
	Pt Nearest(Pt P) const {
		if (Free(P)) return P;
		const int X0 = std::clamp(CX(P.X), 0, NX - 1), Y0 = std::clamp(CY(P.Y), 0, NY - 1);
		Pt Best = Mid(X0, Y0); float D = 1e9f;
		for (int R = 0; R < std::max(NX, NY) && D > 1e8f; ++R)
			for (int Y = Y0 - R; Y <= Y0 + R; ++Y)
				for (int X = X0 - R; X <= X0 + R; ++X)
					if (In(X, Y) && !Wide[I(X, Y)] && Mid(X, Y).Dist(P) < D) { Best = Mid(X, Y); D = Best.Dist(P); }
		return Best;
	}
	// Is this inside the building and not in a wall or on top of a tall cabinet?
	bool Lands(Pt P) const { const int X = CX(P.X), Y = CY(P.Y); return In(X, Y) && Solid[I(X, Y)] < 12; }
	// Slide along walls instead of sticking to them. Closed doors stop you.
	Pt Slide(Pt From, Pt By) const {
		const float L = Len(By); const int N = std::max(1, int(std::ceil(L / 0.05f)));
		const Pt S = By * (1.f / float(N));
		for (int K = 0; K < N; ++K) {
			const Pt Both = From + S, OnlyX = From + Pt{S.X, 0.f}, OnlyY = From + Pt{0.f, S.Y};
			if (CanStep(From, Both)) From = Both;
			else if (const Pt Aside = Round(From, S); Aside.X != 0.f || Aside.Y != 0.f) From = From + Aside;
			else if (CanStep(From, OnlyX)) From = OnlyX;
			else if (CanStep(From, OnlyY)) From = OnlyY;
			else break;
		}
		return From;
	}
	// Walking into the edge of a door frame or a cabinet steers you round it, if a clear way starts within 35 cm.
	Pt Round(Pt From, Pt S) const {
		const bool bX = std::fabs(S.X) >= std::fabs(S.Y); const float Main = bX ? S.X : S.Y, Minor = bX ? S.Y : S.X;
		if (std::fabs(Main) < 1e-5f || std::fabs(Minor) > 0.45f * std::fabs(Main)) return {};
		const auto Mk = [bX](float Ahead, float Side) { return bX ? Pt{Ahead, Side} : Pt{Side, Ahead}; };
		const float Ahead = Main > 0.f ? Cell : -Cell, First = Minor < 0.f ? -1.f : 1.f;
		if (CanStep(From, From + Mk(Ahead, 0.f))) return {};
		bool bOn[2] = {true, true};
		for (float D = 0.025f; D <= 0.36f; D += 0.025f)
			for (int K = 0; K < 2; ++K) {
				const float Side = (K ? -First : First) * D; const Pt Q = From + Mk(0.f, Side);
				if (bOn[K] && !Free(Q)) bOn[K] = false;
				if (bOn[K] && CanStep(Q, Q + Mk(Ahead, 0.f)) && Free(Q + Mk(Ahead * 2.f, 0.f))) return Mk(0.f, (Side > 0.f ? 1.f : -1.f) * std::min(D, std::fabs(Main) * 0.8f));
			}
		return {};
	}
	bool CanStep(Pt A, Pt B) const {
		if (!Free(B)) return !Free(A) && Free(B, true); // never trapped by a doubtful square
		for (const Door& D : Doors) if (!D.bOpen && NearDoor(D, B) && Closer(D, A, B)) return false;
		return true;
	}

	// Can someone with eyes at height ZA see a point at height ZB?
	bool Sees(Pt A, float ZA, Pt B, float ZB) const {
		for (const Door& D : Doors) if (!D.bOpen && Crosses(D, A, B)) return false;
		for (const Cloud& C : Smoke) if (SegmentDistance(C.At, A, B) < C.Radius) return false;
		const float L = A.Dist(B); const int N = std::max(1, int(L / 0.06f));
		for (int K = 1; K < N; ++K) {
			const float T = float(K) / float(N);
			const Pt P{A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T};
			if (P.Dist(A) < 0.2f || P.Dist(B) < 0.2f) continue;
			const int X = CX(P.X), Y = CY(P.Y);
			if (In(X, Y) && Opaque[I(X, Y)] * 0.1f >= ZA + (ZB - ZA) * T) return false;
		}
		return true;
	}
	// How many walls a sound has to pass.
	int Walls(Pt A, Pt B) const {
		int Count = 0; bool bIn = false;
		for (const Door& D : Doors) if (!D.bOpen && Crosses(D, A, B)) ++Count;
		const float L = A.Dist(B); const int N = std::max(1, int(L / 0.08f));
		for (int K = 1; K < N; ++K) {
			const float T = float(K) / float(N);
			const int X = CX(A.X + (B.X - A.X) * T), Y = CY(A.Y + (B.Y - A.Y) * T);
			const bool bWall = In(X, Y) && Solid[I(X, Y)] >= 17;
			if (bWall && !bIn) ++Count;
			bIn = bWall;
		}
		return Count;
	}
	float LightAt(Pt P) const {
		float L = 0.05f + (P.Y < 1.6f ? 0.14f * (1.f - P.Y / 1.6f) : 0.f); // street glow through the window
		for (const auto& Lamp : pawnshop::Lamps) {
			if (!Power[size_t(Lamp.Circuit)]) continue;
			const Pt At = ToPt(Lamp.At); const float D = At.Dist(P);
			if (D > 4.5f || (Lamp.Circuit == 1) != (P.Y < 6.74f) || !Sees(At, Lamp.Z, P, 0.9f)) continue;
			const float K = 1.f - D / 4.5f;
			L += 0.75f * K * K;
		}
		return std::min(1.f, L);
	}

	// Shortest walk between two points, straightened. Empty when there is none.
	// People go round doors that stand open. More: bits 3 to 5 when the back door and the street door are open, 12 the fuse box, 13 the safe, 14 the cellar grate.
	std::vector<Pt> Path(Pt A, Pt B, int More = 0) const {
		for (size_t K = 0; K < Doors.size() && K < 3; ++K) if (Doors[K].bOpen) More |= 1 << (Ajar[K] < 0.f ? K + 6 : K);
		A = Nearest(A); B = Nearest(B);
		const int S = I(CX(A.X), CY(A.Y)), G = I(CX(B.X), CY(B.Y));
		std::vector<float> Cost(size_t(NX * NY), 1e9f); std::vector<int> From(size_t(NX * NY), -1);
		using Q = std::pair<float, int>;
		std::priority_queue<Q, std::vector<Q>, std::greater<Q>> Open;
		Cost[size_t(S)] = 0.f; Open.push({0.f, S});
		while (!Open.empty()) {
			const int C = Open.top().second; Open.pop();
			if (C == G) break;
			const int X = C % NX, Y = C / NX;
			for (int Dy = -1; Dy <= 1; ++Dy)
				for (int Dx = -1; Dx <= 1; ++Dx) {
					if ((!Dx && !Dy) || !In(X + Dx, Y + Dy)) continue;
					const int N = I(X + Dx, Y + Dy);
					if (Wide[size_t(N)] || Wide[size_t(I(X + Dx, Y))] || Wide[size_t(I(X, Y + Dy))]) continue;
					const float W = Cost[size_t(C)] + (Dx && Dy ? 1.414f : 1.f) * (Leaves[size_t(N)] & More ? 12.f : 1.f);
					if (W + 1e-4f < Cost[size_t(N)]) {
						Cost[size_t(N)] = W; From[size_t(N)] = C;
						Open.push({W + std::hypot(float(X + Dx - G % NX), float(Y + Dy - G / NX)), N});
					}
				}
		}
		std::vector<Pt> Out;
		if (S != G && From[size_t(G)] < 0) return Out;
		std::vector<Pt> Raw;
		for (int C = G; C >= 0; C = From[size_t(C)]) Raw.push_back(Mid(C % NX, C / NX));
		std::reverse(Raw.begin(), Raw.end());
		Raw.front() = A; Raw.back() = B;
		for (size_t K = 0; K + 1 < Raw.size();) {
			size_t Far = K + 1;
			for (size_t T = std::min(Raw.size() - 1, K + 60); T > K + 1; --T) if (Clear(Raw[K], Raw[T], More)) { Far = T; break; }
			Out.push_back(Raw[Far]); K = Far;
		}
		if (Out.empty()) Out.push_back(B);
		return Out;
	}
	static float Length(Pt From, const std::vector<Pt>& P) { float L = 0.f; for (Pt Q : P) { L += From.Dist(Q); From = Q; } return L; }
	static bool Crosses(const Door& D, Pt A, Pt B) {
		const float a = D.bAlongY ? A.X - D.At.X : A.Y - D.At.Y, b = D.bAlongY ? B.X - D.At.X : B.Y - D.At.Y;
		if ((a > 0.f) == (b > 0.f)) return false;
		const float T = a / (a - b);
		const float C = D.bAlongY ? A.Y + (B.Y - A.Y) * T - D.At.Y : A.X + (B.X - A.X) * T - D.At.X;
		return std::fabs(C) <= DoorHalf;
	}

private:
	std::array<uint8_t, size_t(NX * NY)> Solid{}, Opaque{}; std::array<uint16_t, size_t(NX * NY)> Leaves{};
	std::array<bool, size_t(NX * NY)> Wide{}, Slim{};
	static size_t I(int X, int Y) { return size_t(Y * NX + X); }
	static bool In(int X, int Y) { return X >= 0 && Y >= 0 && X < NX && Y < NY; }
	static int CX(float X) { return int(std::floor((X - pawnshop::MinX) / Cell)); }
	static int CY(float Y) { return int(std::floor((Y - pawnshop::MinY) / Cell)); }
	static Pt Mid(int X, int Y) { return Pt{pawnshop::MinX + (float(X) + 0.5f) * Cell, pawnshop::MinY + (float(Y) + 0.5f) * Cell}; }
	static uint8_t Digit(char C) { return uint8_t(C <= '9' ? C - '0' : C - 'A' + 10); }
	static bool NearDoor(const Door& D, Pt P) {
		const float Across = std::fabs(D.bAlongY ? P.X - D.At.X : P.Y - D.At.Y), Along = std::fabs(D.bAlongY ? P.Y - D.At.Y : P.X - D.At.X);
		return Across < 0.3f && Along < DoorHalf + 0.1f;
	}
	static bool Closer(const Door& D, Pt A, Pt B) {
		return D.bAlongY ? std::fabs(B.X - D.At.X) < std::fabs(A.X - D.At.X) : std::fabs(B.Y - D.At.Y) < std::fabs(A.Y - D.At.Y);
	}
	void Inflate(float R, std::array<bool, size_t(NX * NY)>& Out) {
		const int K = int(std::ceil(R / Cell));
		for (int Y = 0; Y < NY; ++Y)
			for (int X = 0; X < NX; ++X) {
				bool bHit = false;
				for (int Dy = -K; Dy <= K && !bHit; ++Dy)
					for (int Dx = -K; Dx <= K && !bHit; ++Dx)
						if (std::hypot(float(Dx), float(Dy)) * Cell <= R) bHit = !In(X + Dx, Y + Dy) || Solid[I(X + Dx, Y + Dy)] > 0;
				Out[I(X, Y)] = bHit;
			}
	}
	bool Clear(Pt A, Pt B, int Open = 0) const {
		const float L = A.Dist(B); const int N = std::max(1, int(L / 0.05f));
		for (int K = 0; K <= N; ++K) { const Pt P = A + (B - A) * (float(K) / float(N)); if (!Free(P) || (Open && Leaves[I(CX(P.X), CY(P.Y))] & Open)) return false; }
		return true;
	}
};

} // namespace nr
