// Promises of the open district: everything can be reached, nobody gets stuck, sight is honest.
#include "NRHeist.h"
#include "NRWorld.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <set>
using namespace nr;
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static double Ms() { timespec T; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &T); return double(T.tv_sec) * 1e3 + double(T.tv_nsec) * 1e-6; } // time of this program alone, so a busy machine does not matter
static Pt Any(const World& W, Dice& D) { for (;;) { const Pt P{D.In(district::MinX + 1.f, district::MaxX - 1.f), D.In(district::MinY + 1.f, district::MaxY - 1.f)}; if (W.Free(P)) return P; } }
static const Pt Office{-2.2f, 8.5f}, Shopfront{2.2f, -1.4f};

static void Reachable(World& W) { // every named place, arrival point, cover spot and call box can be stood on and walked to, there and back
	for (const auto& P : W.Places()) { T(W.Free(P.At)); T(!W.Path(P.At, Office).empty()); const auto B = W.Path(Office, P.At); T(!B.empty() && B.back().Dist(P.At) < 0.5f); if (B.empty() || !W.Free(P.At)) std::printf("  place %s\n", P.Id); }
	int N = 0; for (const Spot& S : W.Spawns()) { ++N; const auto P = W.Path(S.At, Shopfront); T(W.Free(S.At) && !P.empty() && P.back().Dist(Shopfront) < 0.5f); if (P.empty() || !W.Free(S.At)) std::printf("  spawn %d at %.1f %.1f\n", N - 1, double(S.At.X), double(S.At.Y)); }
	for (const char* Id : {"pawnshop", "hideout", "cafe_till", "hotel_desk", "newsstand", "truck", "callbox_1", "callbox_2", "secret_1", "secret_2", "secret_3", "secret_4", "secret_5"}) T(W.Find(Id));
	int Near = 0, In = 0, Low = 0, Tall = 0, Lost = 0;
	for (const Spot& S : W.Cover()) { if (S.At.Dist(Pt{0.f, 2.f}) < 35.f) { ++Near; In += W.Inside(S.At); (S.Kind == 1 ? Low : Tall)++; } if (!W.Free(S.At, 0.2f) || W.Path(Shopfront, S.At).empty()) { ++Lost; std::printf("  cover at %.2f %.2f\n", double(S.At.X), double(S.At.Y)); } T(std::fabs(Len(S.Face) - 1.f) < 0.01f); }
	T(Near >= 40); T(In >= 4); T(Low >= 15); T(Tall >= 10); T(Lost == 0); std::printf("cover: %zu, near the shop %d (inside %d, low %d, tall %d)\n", W.Cover().size(), Near, In, Low, Tall);
}
static void Arrivals(World& W) { // police never appear in sight of anybody in the shop, whatever is open
	const float Was = float(W.Spawns().size()); T(Was >= 6.f); std::set<int> Ways; for (const Spot& S : W.Spawns()) Ways.insert(int(std::floor((std::atan2(S.At.Y - 4.f, S.At.X) + 3.1416f) / 1.5708f)) % 4); T(Ways.size() >= 3);
	W.bShutterOpen = W.bBackOpen = true; for (Door& D : W.Shop.Doors) D.bOpen = true;
	int Seen = 0; for (float Y = 0.3f; Y < 11.f; Y += 0.3f) for (float X = -4.f; X < 4.1f; X += 0.3f) if (W.Free({X, Y})) for (const Spot& S : W.Spawns()) for (float Z : {0.4f, 1.1f, 1.7f}) if (W.Sees({X, Y}, 1.65f, S.At, Z)) { if (!Seen++) std::printf("  spawn %.1f %.1f seen from %.1f %.1f\n", double(S.At.X), double(S.At.Y), double(X), double(Y)); }
	T(Seen == 0); int Good = 0; for (const Spot& S : W.Posts()) for (float X : {2.2f, -1.f, 5.6f}) Good += W.Sees(S.At, S.Z + 1.5f, {X, S.At.Y < 0.f ? -2.f : 12.8f}, 1.4f); T(Good >= int(W.Posts().size())); T(W.Posts().size() >= 4);
	W.bShutterOpen = W.bBackOpen = false; for (Door& D : W.Shop.Doors) D.bOpen = false;
}
static void Roads(const World& W) { // everybody can drive and walk from any stretch to any other, and back
	const auto& L = W.Lanes(); int Gaps = 0, Both = 0, Streets = 0;
	for (const auto& A : L) for (int N : A.Next) if (N >= 0) { T(size_t(N) < L.size()); if ((A.Kind == 2 ? SegmentDistance(A.B, L[size_t(N)].A, L[size_t(N)].B) > 4.f : A.B.Dist(L[size_t(N)].A) > 0.3f) || A.bWalk != L[size_t(N)].bWalk) { ++Gaps; std::printf("  gap at %.1f %.1f, %.1f %.1f, kind %d\n", double(A.B.X), double(A.B.Y), double(L[size_t(N)].A.X), double(L[size_t(N)].A.Y), A.Kind); } } T(Gaps == 0);
	for (int Kind = 0; Kind < 2; ++Kind) {
		std::vector<int> Mine; for (size_t K = 0; K < L.size(); ++K) if (L[K].bWalk == (Kind == 1) && L[K].Kind != 2) Mine.push_back(int(K)); std::vector<std::vector<int>> On(L.size()), Back(L.size()); for (int K : Mine) for (int N : L[size_t(K)].Next) if (N >= 0) { On[size_t(K)].push_back(N); Back[size_t(N)].push_back(K); }
		for (const auto* E : {&On, &Back}) { std::vector<char> Hit(L.size()); std::vector<int> S{Mine[0]}; Hit[size_t(Mine[0])] = 1; size_t N = 0; while (!S.empty()) { const int K = S.back(); S.pop_back(); ++N; for (int J : (*E)[size_t(K)]) if (!Hit[size_t(J)]) { Hit[size_t(J)] = 1; S.push_back(J); } } T(N == Mine.size()); if (N != Mine.size()) std::printf("  %zu of %zu\n", N, Mine.size()); }
	}
	for (const auto& A : L) if (!A.bWalk && A.Kind == 0) { ++Streets; for (const auto& B : L) if (!B.bWalk && B.Kind == 0 && A.A.Dist(B.B) < 5.f && A.B.Dist(B.A) < 5.f) { ++Both; break; } } T(Both == Streets);
	int Blocked = 0; for (const auto& A : L) if (!A.bWalk) { const Pt D = Norm(A.B - A.A); const float E = A.A.Dist(A.B); for (float S = 0.f; S <= E; S += 0.8f) { const Pt P = A.A + D * S, V = W.PushBox(P, D, A.Kind == 2 ? Pt{2.66f, 0.96f} : Pt{2.7f, 1.0f}); if (Len(V) > 0.02f) { ++Blocked; std::printf("  lane kind %d blocked at %.1f %.1f\n", A.Kind, double(P.X), double(P.Y)); break; } } } T(Blocked == 0);
	Blocked = 0; for (const auto& A : L) if (A.bWalk) for (float S = 0.f; S <= 1.f; S += 0.1f) if (!W.Free(A.A + (A.B - A.A) * S, 0.25f)) { ++Blocked; const Pt P = A.A + (A.B - A.A) * S; std::printf("  pavement blocked at %.1f %.1f\n", double(P.X), double(P.Y)); break; } T(Blocked == 0);
	// two ways home by car
	const auto Drive = [&](const std::set<int>& Off, std::vector<int>& Way) { const Pt From{2.2f, -8.2f}, To = W.Find("garage_door")->At; const auto Closest = [&](Pt P) { int B = -1; float D = 1e9f; for (size_t K = 0; K < L.size(); ++K) if (!L[K].bWalk && L[K].Kind != 1) { const float E = SegmentDistance(P, L[K].A, L[K].B); if (E < D) { D = E; B = int(K); } } return B; };
		const int A = Closest(From), Z = Closest(To); std::vector<float> D(L.size(), 1e9f); std::vector<int> Up(L.size(), -1); D[size_t(A)] = L[size_t(A)].B.Dist(From); using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> O; O.push({D[size_t(A)], A});
		while (!O.empty()) { const Q C = O.top(); O.pop(); if (C.first > D[size_t(C.second)]) continue; for (int N : L[size_t(C.second)].Next) if (N >= 0 && !Off.count(N)) { const float E = C.first + (N == Z ? L[size_t(N)].A.Dist(To) : L[size_t(N)].A.Dist(L[size_t(N)].B)); if (E < D[size_t(N)]) { D[size_t(N)] = E; Up[size_t(N)] = C.second; O.push({E, N}); } } }
		Way.clear(); for (int K = Z; K >= 0; K = Up[size_t(K)]) Way.push_back(K); return D[size_t(Z)]; };
	std::vector<int> One, Two; const float A = Drive({}, One); std::set<int> Shut(One.begin() + 1, One.end() - 1); const float B = Drive(Shut, Two); T(A > 110.f && A < 260.f); T(B < 1e8f); std::printf("drive to the hideout: %.0f m, another way %.0f m\n", double(A), double(B));
}
static void Wandering(World& W, int Walks) { // drunk walks through everything, then home
	Dice D(7); int Stuck = 0, In = 0; W.bShutterOpen = W.bBackOpen = true; for (Door& Q : W.Shop.Doors) Q.bOpen = true;
	for (int K = 0; K < Walks; ++K) {
		Pt P = K % 5 ? Any(W, D) : W.Nearest({D.In(-4.f, 4.f), D.In(0.3f, 10.7f)}); float A = D.In(0.f, 6.28f); const float S = D.In(0.03f, 0.12f);
		for (int J = 0; J < 300; ++J) { const Pt Q = W.Slide(P, Pt{std::cos(A), std::sin(A)} * S); if (Q.Dist(P) < S * 0.3f || J % 60 == 59) A += D.In(-2.f, 2.f); P = Q; } In += W.Inside(P);
		const Pt Goal = K % 3 ? W.Places()[size_t(K) % W.Places().size()].At : Shopfront; const auto Way = W.Path(P, Goal); bool bThere = !Way.empty(); int Steps = 0; const Pt Start = P;
		for (Pt To : Way) while (P.Dist(To) > 0.12f && ++Steps < 9000) P = W.Slide(P, Norm(To - P) * std::min(0.09f, P.Dist(To)));
		if (!bThere || P.Dist(Goal) > 0.6f) { ++Stuck; std::printf("  stuck: from %.2f %.2f, now %.2f %.2f, goal %.2f %.2f\n", double(Start.X), double(Start.Y), double(P.X), double(P.Y), double(Goal.X), double(Goal.Y)); }
	}
	T(Stuck == 0); T(In > 0); std::printf("%d random walks, %d ended in the shop, %d stuck\n", Walks, In, Stuck);
	W.bShutterOpen = W.bBackOpen = false; for (Door& Q : W.Shop.Doors) Q.bOpen = false;
}
static void Speed(const World& W, int N) {
	Dice D(11); double Sum = 0., Worst = 0.; int None = 0, Bad = 0; std::vector<std::pair<Pt, Pt>> Q; for (int K = 0; K < N; ++K) Q.push_back({Any(W, D), K % 4 ? Any(W, D) : Office});
	for (auto& [A, B] : Q) { const double S = Ms(); const auto P = W.Path(A, B); const double E = Ms() - S; Sum += E; Worst = std::max(Worst, E); None += P.empty(); Pt Was = A; for (Pt R : P) { if (!W.Inside(Was) && !W.Inside(R) && Was.Dist(A) > 0.01f && !W.Clear(Was, R, 0.2f) && Was.Dist({2.2f, -0.72f}) > 0.1f && Was.Dist({2.75f, 11.62f}) > 0.1f) ++Bad; Was = R; } }
	T(None == 0); T(Bad == 0);
#ifndef __SANITIZE_ADDRESS__
	T(Sum / N < 1.);
#endif
	std::printf("%d paths across the district: %.3f ms on average, %.2f ms at worst\n", N, Sum / N, Worst);
	long Seen = 0; const double S = Ms(); for (auto& [A, B] : Q) for (int K = 0; K < 10; ++K) Seen += W.Sees(A, 1.6f, A + (B - A) * (0.05f * float(K + 1)), 1.4f); std::printf("%d looks: %.4f ms each (%ld clear)\n", N * 10, (Ms() - S) / (N * 10.), Seen);
}
static void Looking(World& W, int N) { // against the plainest possible check: walk along the line and ask every box
	struct Q { float X, Y, C, S, HX, HY, Z0, Z1; }; std::vector<Q> All; const auto Add = [&](Pt P, float Yaw, float HX, float HY, float Z0, float Z1) { All.push_back({P.X, P.Y, std::cos(Yaw), std::sin(Yaw), HX, HY, Z0, Z1}); };
	for (const auto& B : district::Boxes) if (!B.See) Add({B.X, B.Y}, B.Yaw * 0.0174533f, B.HX, B.HY, B.Z0, B.Z1);
	for (const auto& C : W.Cars()) if (C.bHere) { const Pt H = World::CarSize(C.Model); const float Y = std::atan2(C.Face.Y, C.Face.X); const bool V = C.Model == 4; Add(C.At, Y, H.X, H.Y, 0.f, V ? 1.2f : 1.f); Add(C.At - C.Face * (V ? 0.4f : 0.25f), Y, V ? 2.6f : 1.25f, V ? 1.f : 0.72f, 0.9f, V ? 2.45f : 1.52f); }
	const auto Blocked = [&](Pt A, float ZA, Pt B, float ZB, float Fat) { const float L = A.Dist(B); const int M = int(L / 0.02f) + 2; for (const Q& C : All) { if (SegmentDistance({C.X, C.Y}, A, B) > std::hypot(C.HX, C.HY) + 0.2f) continue; for (int K = 0; K <= M; ++K) { const float U = float(K) / float(M), X = A.X + (B.X - A.X) * U - C.X, Y = A.Y + (B.Y - A.Y) * U - C.Y, Z = ZA + (ZB - ZA) * U; if (std::fabs(X * C.C + Y * C.S) < C.HX + Fat && std::fabs(Y * C.C - X * C.S) < C.HY + Fat && Z > C.Z0 - Fat && Z < C.Z1 + Fat) return true; } } return false; };
	Dice D(3); int Same = 0, Thin = 0, Wrong = 0, Clear = 0, Shots = 0;
	for (int K = 0; K < N; ++K) { Pt A = Any(W, D), B; do { const float R = D.In(1.f, 45.f), G = D.In(0.f, 6.283f); B = A + Pt{std::cos(G), std::sin(G)} * R; } while (!W.Free(B)); if (W.Inside(A) || W.Inside(B)) continue; const Pt M{(A.X + B.X) * 0.5f, (A.Y + B.Y) * 0.5f}; if (M.Dist({0.f, 5.5f}) < 30.f && SegmentDistance({0.f, 5.5f}, A, B) < 7.4f) continue; // the shop answers for itself
		const float ZA = D.In(0.4f, 1.8f), ZB = K % 8 ? D.In(0.2f, 1.8f) : D.In(5.f, 20.f); const bool bMine = W.Sees(A, ZA, B, ZB); Clear += bMine; T((W.Reach(A, ZA, B, ZB) >= 1.f) == bMine); ++Shots;
		if (bMine == !Blocked(A, ZA, B, ZB, 0.f)) ++Same; else if (bMine == !Blocked(A, ZA, B, ZB, bMine ? -0.03f : 0.03f)) ++Thin; else { if (!Wrong++) std::printf("  sight %.2f %.2f %.2f to %.2f %.2f %.2f says %d\n", double(A.X), double(A.Y), double(ZA), double(B.X), double(B.Y), double(ZB), bMine); } }
	T(Wrong == 0); T(Clear > Shots / 10); std::printf("%d sight lines: %d the same, %d within 3 cm of an edge, %d wrong; %d clear\n", Shots, Same, Thin, Wrong, Clear);
}
static void Cars(World& W) { // a car that leaves opens the way, one that parks closes it
	const auto C = W.Cars()[0]; T(!W.Free(C.At)); const size_t Was = W.Cover().size(); const Pt A = C.At + Pt{-C.Face.Y, C.Face.X} * 2.f, B = C.At - Pt{-C.Face.Y, C.Face.X} * 2.f; T(!W.Sees(A, 0.6f, B, 0.6f)); const float Round = Room::Length(A, W.Path(A, B));
	W.Leave(0); T(W.Free(C.At)); T(W.Sees(A, 0.6f, B, 0.6f)); T(Room::Length(A, W.Path(A, B)) < Round - 0.5f); T(W.Cover().size() < Was); const int Id = W.Park(C.At, C.Face, C.Model); T(!W.Free(C.At)); T(!W.Sees(A, 0.6f, B, 0.6f)); T(std::fabs(Room::Length(A, W.Path(A, B)) - Round) < 0.01f); W.Leave(Id); W.Park(C.At, C.Face, C.Model);
	const Pt V = W.PushBox({-15.f, -0.9f}, {1.f, 0.f}, {2.66f, 0.96f}); T(V.Y < -0.05f && V.Y > -0.2f);
	int G = 0; for (int J = 0; J < 12; ++J) for (float S = 0.f; S < 56.f; S += 0.25f) G += World::Signal(J, true, S) == 2 && World::Signal(J, false, S) != 0; T(G == 0);
}
static void Doors(World& W) { // the shop and the street are one place, joined by two doors
	const Pt Out{2.2f, -2.f}, In{2.2f, 1.6f}, Alley{2.75f, 12.8f}, Back{2.75f, 10.f}; T(!W.Sees(Out, 1.6f, In, 1.6f)); T(!W.Sees(Alley, 1.6f, Back, 1.6f)); Pt P = Out; for (int K = 0; K < 60; ++K) P = W.Slide(P, {0.f, 0.08f}); T(!W.Inside(P));
	T(W.Reach(Out, 1.5f, In, 1.5f) < 0.7f); W.bShutterOpen = W.bBackOpen = true; T(W.Sees(Out, 1.6f, In, 1.6f)); T(W.Sees(Alley, 1.6f, Back, 1.6f)); T(W.Reach(Out, 1.5f, In, 1.5f) >= 1.f);
	P = Out; for (int K = 0; K < 60; ++K) P = W.Slide(P, {0.f, 0.08f}); T(W.Inside(P)); P = Alley; for (int K = 0; K < 60; ++K) P = W.Slide(P, {0.f, -0.08f}); T(W.Inside(P));
	const auto Way = W.Path(Out, Alley); T(!Way.empty()); W.bShutterOpen = W.bBackOpen = false; const Pt H = W.Find("hotel_desk")->At; T(W.Ground(H) > 0.5f); T(W.Ground({0.f, -10.f}) < -0.1f); T(W.Ground({0.f, 5.f}) == 0.f);
	T(W.Walls(Out, In) >= 1); T(W.Walls({-11.f, -2.f}, {-11.f, 13.f}) >= 2);
}
int main(int C, char** V) {
	const int N = C > 1 ? std::atoi(V[1]) : 2000; Room R; const double S = Ms(); World W(R); std::printf("built in %.1f ms\n", Ms() - S); { const double A = Ms(); World X(R); std::printf("a second one in %.2f ms\n", Ms() - A); }
	Reachable(W); Arrivals(W); Roads(W); Doors(W); Cars(W); Looking(W, N * 4); Speed(W, N); Wandering(W, N);
	std::printf("world: %d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0;
}
