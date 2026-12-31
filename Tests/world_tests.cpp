// Promises of the open district: everything can be reached, nobody gets stuck, sight is honest.
#include "NRHeist.h"
#include "NRWorld.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <queue>
#include <set>
using namespace nr;
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static double Ms() { timespec T; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &T); return double(T.tv_sec) * 1e3 + double(T.tv_nsec) * 1e-6; } // time of this program alone, so a busy machine does not matter
static Pt Any(const World& W, Dice& D) { for (;;) { const Pt P{D.In(district::MinX + 1.f, district::MaxX - 1.f), D.In(district::MinY + 1.f, district::MaxY - 1.f)}; if (W.Free(P)) return P; } }
static Pt Joined_(const World& W, Dice& D) { for (;;) if (const Pt P = Any(W, D); W.Inside(P) || W.Linked(P)) return P; } // where one can walk to. The few pockets that need a climb, as among the armchairs of the hotel, are for Holes()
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
// ---- lanes
static Pt Joint(const World& W, int A, int B) { // where one lane passes over into the next
	const auto &P = W.Lanes()[size_t(A)], &Q = W.Lanes()[size_t(B)]; return P.Kind == 2 && Q.Kind != 2 ? P.B : Q.A;
}
static std::vector<std::vector<int>> Follow(const World& W) { // every way on, those off the middle of a street included
	const auto& L = W.Lanes(); std::vector<std::vector<int>> On(L.size()); for (size_t K = 0; K < L.size(); ++K) { for (int N : L[K].Next) if (N >= 0) On[K].push_back(N); if (L[K].From >= 0) On[size_t(L[K].From)].push_back(int(K)); } return On;
}
static size_t Spread(const std::vector<std::vector<int>>& On, int From) { std::vector<char> Hit(On.size()); std::vector<int> S{From}; Hit[size_t(From)] = 1; size_t N = 0; while (!S.empty()) { const int K = S.back(); S.pop_back(); ++N; for (int J : On[size_t(K)]) if (!Hit[size_t(J)]) { Hit[size_t(J)] = 1; S.push_back(J); } } return N; }
static void Roads(const World& W) { // everybody can drive and walk from any stretch to any other, and back
	const auto& L = W.Lanes(); int Gaps = 0, Both = 0, Streets = 0, Bent = 0; float Tight_ = 99.f; const auto Dot = [](Pt A, Pt B) { return A.X * B.X + A.Y * B.Y; }; const auto Way = [&](int K) { return Norm(L[size_t(K)].B - L[size_t(K)].A); };
	const auto Meet = [&](int A, int B, bool bOut) { // A runs into B, or (bOut) B leaves A anywhere: no gap, and never round a corner on the spot
		const auto &P = L[size_t(A)], &Q = L[size_t(B)]; const Pt X = bOut ? Q.A : Joint(W, A, B); const float D = std::max(bOut || (P.Kind == 2 && Q.Kind != 2) ? 0.f : P.B.Dist(Q.A), SegmentDistance(X, bOut ? P.A : Q.A, bOut ? P.B : Q.B));
		if (D > 0.3f || P.bWalk != Q.bWalk) { ++Gaps; std::printf("  gap of %.2f at %.1f %.1f, kind %d\n", double(D), double(X.X), double(X.Y), P.Kind); } if ((P.Kind == 2 || Q.Kind == 2) && Dot(Way(A), Way(B)) < 0.85f) { ++Bent; std::printf("  kink at %.1f %.1f\n", double(X.X), double(X.Y)); } };
	for (size_t K = 0; K < L.size(); ++K) { for (int N : L[K].Next) if (N >= 0) { T(size_t(N) < L.size()); Meet(int(K), N, false); } if (L[K].From >= 0) { T(L[K].Kind == 2 && L[size_t(L[K].From)].Kind == 0 && !L[size_t(L[K].From)].bWalk); Meet(L[K].From, int(K), true); } } T(Gaps == 0); T(Bent == 0);
	for (int Kind = 0; Kind < 3; ++Kind) { // streets alone, pavements, then streets and back lanes together
		const auto Mine_ = [&](size_t K) { return L[K].bWalk == (Kind == 1) && (Kind == 2 || L[K].Kind != 2); }; size_t Mine = 0; int First = -1; auto On = Follow(W); std::vector<std::vector<int>> Back(L.size());
		for (size_t K = 0; K < L.size(); ++K) { if (!Mine_(K)) { On[K].clear(); continue; } ++Mine; if (First < 0) First = int(K); auto& O = On[K]; O.erase(std::remove_if(O.begin(), O.end(), [&](int N) { return !Mine_(size_t(N)); }), O.end()); for (int N : O) Back[size_t(N)].push_back(int(K)); }
		const size_t A = Spread(On, First), B = Spread(Back, First); T(A == Mine && B == Mine); if (A != Mine || B != Mine) std::printf("  kind %d: %zu there, %zu back, of %zu\n", Kind, A, B, Mine); }
	for (const auto& A : L) if (!A.bWalk && A.Kind == 0) { ++Streets; for (const auto& B : L) if (!B.bWalk && B.Kind == 0 && A.A.Dist(B.B) < 5.f && A.B.Dist(B.A) < 5.f) { ++Both; break; } } T(Both == Streets);
	int Blocked = 0, Back = 0; for (const auto& A : L) if (!A.bWalk) { Back += A.Kind == 2; const Pt D = Norm(A.B - A.A); const float E = A.A.Dist(A.B); for (float S = 0.f; S <= E; S += 0.4f) for (int Kind = 0; Kind < 2; ++Kind) { // room for the sedan with 15 cm to spare on each side, and for the truck
		const Pt P = A.A + D * S, V = W.PushBox(P, D, Kind ? Pt{3.0f, 1.12f} : Pt{2.7f, 1.11f}); if (Len(V) > 0.02f) { ++Blocked; std::printf("  lane kind %d is too tight for the %s at %.1f %.1f, %.2f m\n", A.Kind, Kind ? "truck" : "sedan", double(P.X), double(P.Y), double(Len(V))); S = 1e9f; break; } } } T(Blocked == 0);
	for (size_t K = 0; K < L.size(); ++K) if (L[K].Kind == 2) for (int N : L[K].Next) if (N >= 0 && L[size_t(N)].Kind == 2) { const float A = std::acos(std::clamp(Dot(Way(int(K)), Way(N)), -1.f, 1.f)); if (A > 0.3f) Tight_ = std::min(Tight_, 0.5f * (L[K].A.Dist(L[K].B) + L[size_t(N)].A.Dist(L[size_t(N)].B)) / A); } T(Tight_ > 5.8f); // the measured cars turn on 11.6 m
	std::printf("%d back lanes, sharpest turn %.1f m\n", Back, double(Tight_));
	Blocked = 0; for (const auto& A : L) if (A.bWalk) for (float S = 0.f; S <= 1.f; S += 0.1f) if (!W.Free(A.A + (A.B - A.A) * S, 0.25f)) { ++Blocked; const Pt P = A.A + (A.B - A.A) * S; std::printf("  pavement blocked at %.1f %.1f\n", double(P.X), double(P.Y)); break; } T(Blocked == 0);
}
// Ways home by car, from both sides of the shop: over the lanes, in the direction they run, streets dearer or cheaper than back lanes.
struct Ride { float Long = 1e9f, Street = 0.f; std::vector<int> Way; };
static Ride Home(const World& W, Pt From, const std::set<int>& Off, float Back, float Street) {
	const auto& L = W.Lanes(); const Pt To = W.Find("hideout")->At; struct Stop { int Lane; float S; }; std::vector<Stop> St; std::vector<std::vector<int>> Of(L.size()); struct Edge { int To; float M; int Lane; }; std::vector<std::vector<Edge>> E;
	const auto Along = [&](int K, Pt P) { const auto& A = L[size_t(K)]; const float M = A.A.Dist(A.B); return M < 0.01f ? 0.f : std::clamp(((P.X - A.A.X) * (A.B.X - A.A.X) + (P.Y - A.A.Y) * (A.B.Y - A.A.Y)) / M, 0.f, M); };
	const auto Add = [&](int K, float S) { for (int I : Of[size_t(K)]) if (std::fabs(St[size_t(I)].S - S) < 0.01f) return I; St.push_back({K, S}); E.emplace_back(); Of[size_t(K)].push_back(int(St.size()) - 1); return int(St.size()) - 1; };
	const auto Join = [&](int A, float S, int B, Pt P) { const int X = Add(A, S), Y = Add(B, Along(B, P)); E[size_t(X)].push_back({Y, 0.f, -1}); };
	for (size_t K = 0; K < L.size(); ++K) if (!L[K].bWalk) { Add(int(K), 0.f); for (int N : L[K].Next) if (N >= 0) Join(int(K), L[K].A.Dist(L[K].B), N, Joint(W, int(K), N)); if (L[K].From >= 0) Join(L[K].From, Along(L[K].From, L[K].A), int(K), L[K].A); }
	std::vector<int> Start; std::set<int> Goals; int Goal = -1; for (size_t K = 0; K < L.size(); ++K) if (!L[K].bWalk && !Off.count(int(K))) { if (L[K].A.Dist(L[K].B) > 8.f && SegmentDistance(From, L[K].A, L[K].B) < 4.2f) Start.push_back(Add(int(K), Along(int(K), From))); if (SegmentDistance(To, L[K].A, L[K].B) < 1.5f) Goals.insert(Add(int(K), Along(int(K), To))); }
	for (size_t K = 0; K < L.size(); ++K) { auto& O = Of[K]; std::sort(O.begin(), O.end(), [&](int A, int B) { return St[size_t(A)].S < St[size_t(B)].S; }); if (!Off.count(int(K))) for (size_t I = 1; I < O.size(); ++I) E[size_t(O[I - 1])].push_back({O[I], St[size_t(O[I])].S - St[size_t(O[I - 1])].S, int(K)}); }
	std::vector<float> D(St.size(), 1e9f), M(St.size()), Str(St.size()); std::vector<int> Up(St.size(), -1); using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> O; for (int S : Start) { D[size_t(S)] = 0.f; O.push({0.f, S}); }
	while (!O.empty()) { const Q C = O.top(); O.pop(); const size_t K = size_t(C.second); if (C.first > D[K]) continue; if (Goals.count(C.second)) { Goal = C.second; break; } for (const Edge& G : E[K]) { const bool bBack = L[size_t(G.Lane < 0 ? 0 : G.Lane)].Kind == 2; const float F = C.first + G.M * (bBack ? Back : Street); const size_t T_ = size_t(G.To); if (F < D[T_]) { D[T_] = F; M[T_] = M[K] + G.M; Str[T_] = Str[K] + (bBack ? 0.f : G.M); Up[T_] = int(K); O.push({F, G.To}); } } }
	Ride R; if (Goal < 0) return R; R.Long = M[size_t(Goal)]; R.Street = Str[size_t(Goal)]; for (int K = Goal; K >= 0; K = Up[size_t(K)]) if (const int A = St[size_t(K)].Lane; R.Way.empty() || R.Way.back() != A) R.Way.push_back(A); std::reverse(R.Way.begin(), R.Way.end()); return R;
}
static void Getaways(const World& W) { // two that feel different, whichever side of the shop the car stands on
	const struct { const char* Name; Pt At; } Side[] = {{"street", {0.4f, -8.f}}, {"alley", {4.9f, 14.8f}}};
	for (const auto& S : Side) {
		const Ride A = Home(W, S.At, {}, 3.f, 1.f), B = Home(W, S.At, {}, 1.f, 3.f); std::set<int> Used; for (int K : A.Way) if (W.Lanes()[size_t(K)].A.Dist(S.At) > 45.f && W.Lanes()[size_t(K)].B.Dist(W.Find("hideout")->At) > 12.f) Used.insert(K); const Ride C = Home(W, S.At, Used, 1.f, 1.f);
		int Same = 0; for (int K : B.Way) Same += int(std::count(A.Way.begin(), A.Way.end(), K)); std::printf("home from the %s: by the streets %.0f m (%.0f %% street), by the back lanes %.0f m (%.0f %% street), without the first way %.0f m; %d lanes in common\n", S.Name, double(A.Long), double(100.f * A.Street / A.Long), double(B.Long), double(100.f * B.Street / B.Long), double(C.Long), Same);
		T(A.Long > 100.f && A.Long < 330.f); T(B.Long > 90.f && B.Long < 330.f); T(A.Street > 0.6f * A.Long); T(B.Street < 0.45f * B.Long); T(C.Long < 420.f); }
}
// ---- on foot: the graph of DESIGN.md, walked
struct Floor_ { // what somebody of a given half width can reach, in squares of S metres
	float S; int NX = int((district::MaxX - district::MinX) / S), NY = int((district::MaxY - district::MinY) / S); std::vector<uint8_t> Ok; std::vector<float> D;
	Floor_(const World& W, float R, float S_ = 0.25f) : S(S_), Ok(size_t(NX * NY)) { for (int Y = 0; Y < NY; ++Y) for (int X = 0; X < NX; ++X) if (const Pt P = At(X, Y); !W.Inside(P)) Ok[size_t(Y * NX + X)] = W.Free(P, R); }
	Pt At(int X, int Y) const { return {district::MinX + (float(X) + 0.5f) * S, district::MinY + (float(Y) + 0.5f) * S}; }
	int Of(Pt P) const { int B = -1; float E = 1.6f; const int X0 = int((P.X - district::MinX) / S), Y0 = int((P.Y - district::MinY) / S); const int R = int(1.6f / S); for (int Y = Y0 - R; Y <= Y0 + R; ++Y) for (int X = X0 - R; X <= X0 + R; ++X) if (X >= 0 && Y >= 0 && X < NX && Y < NY && Ok[size_t(Y * NX + X)]) if (const float F = At(X, Y).Dist(P); F < E) { E = F; B = Y * NX + X; } return B; }
	float Walk(Pt A, Pt B, std::vector<int>* Way = nullptr) {
		const int F = Of(A), Z = Of(B); if (F < 0 || Z < 0) return 1e9f; D.assign(Ok.size(), 1e9f); std::vector<int> Up(Way ? Ok.size() : 0, -1); using Q = std::pair<float, int>; std::priority_queue<Q, std::vector<Q>, std::greater<Q>> O; D[size_t(F)] = 0.f; O.push({0.f, F});
		while (!O.empty()) { const Q C = O.top(); O.pop(); if (C.second == Z) break; if (C.first > D[size_t(C.second)]) continue; const int X = C.second % NX, Y = C.second / NX; for (int I = 0; I < 9; ++I) { const int A_ = X + I % 3 - 1, B_ = Y + I / 3 - 1; if (A_ < 0 || B_ < 0 || A_ >= NX || B_ >= NY || !Ok[size_t(B_ * NX + A_)] || !Ok[size_t(Y * NX + A_)] || !Ok[size_t(B_ * NX + X)]) continue; const float E = C.first + (I % 2 ? 1.f : 1.4142f) * S; if (E < D[size_t(B_ * NX + A_)]) { D[size_t(B_ * NX + A_)] = E; if (Way) Up[size_t(B_ * NX + A_)] = C.second; O.push({E, B_ * NX + A_}); } } }
		if (Way) for (int K = D[size_t(Z)] < 1e8f ? Z : -1; K >= 0; K = Up[size_t(K)]) Way->push_back(K); return D[size_t(Z)]; }
	float Other(Pt A, Pt B, float Keep, float Shut) { // the way that is left when the shortest one is closed, but for its two ends
		std::vector<int> Way; if (Walk(A, B, &Way) > 1e8f) return 1e9f; const auto Was = Ok; const int R = int(Shut / S); for (int K : Way) { const Pt P = At(K % NX, K / NX); if (P.Dist(A) < Keep || P.Dist(B) < Keep) continue; for (int Y = -R; Y <= R; ++Y) for (int X = -R; X <= R; ++X) if (const int C = K + Y * NX + X; C >= 0 && size_t(C) < Ok.size() && std::hypot(float(X), float(Y)) <= float(R)) Ok[size_t(C)] = 0; }
		const float L = Walk(A, B); Ok = Was; return L; }
};
static void Routes(World& W) {
	W.bShutterOpen = W.bBackOpen = false; Floor_ Slim(W, 0.3f), Broad(W, 0.55f, 0.125f); /* finer: the door of the cafe is 1.16 m wide between its posts, and squares of a quarter metre step over the 6 cm that leaves */ const auto At = [&](const char* Id) { return W.Find(Id)->At; }; const Pt Front = At("pawnshop"), Alley = At("alley"), Way_{5.6f, 5.f};
	const struct { const char* Name; Pt A, B; float Most; bool bTwo; } Links[] = { // the connections a job needs. Broad: 1.1 m free all the way, so that a man with a bag need not aim
		{"Canal Street, the shop", {-14.f, -2.f}, Front, 20.f, false}, {"the shop, the walkway", Front, Way_, 10.f, true}, {"the walkway, the alley", Way_, Alley, 11.f, true}, {"the shop, the alley", Front, Alley, 20.f, true}, {"the alley, the yard", Alley, At("yard"), 22.f, true}, {"the yard, the alley to the north", At("yard"), {20.f, 34.1f}, 22.f, true},
		{"the shop, the Cut", Front, At("cut"), 32.f, true}, {"the Cut, the lane to the south", At("cut"), {12.5f, -34.3f}, 12.f, true}, {"the shop, under the tracks", Front, {52.7f, -8.f}, 58.f, true}, {"the shop, Lantern Square", Front, At("square"), 80.f, true}, {"Canal Street, Bell's Court", {-50.f, -2.f}, At("court"), 12.f, true}, {"Bell's Court, the yard gate", At("court"), At("back_gate"), 40.f, true},
		{"the yard gate, the hideout", At("back_gate"), At("hideout"), 11.f, true}, {"the hideout, Quay Road", At("hideout"), At("garage_door"), 11.f, true}, {"the square, the bank", At("square"), At("bank_front"), 25.f, true}, {"the bank's side, its back", At("bank_side"), At("bank_back"), 24.f, true}, {"Canal Street, the cafe till", {37.7f, -2.f}, At("cafe_till"), 10.f, false}, {"Canal Street, the hotel desk", {26.7f, -2.f}, At("hotel_desk"), 10.f, false}};
	for (const auto& L : Links) { const float A = Slim.Walk(L.A, L.B), B = Broad.Walk(L.A, L.B), C = L.bTwo ? Slim.Other(L.A, L.B, std::min(6.f, 0.25f * A), 1.2f) : 0.f; const bool bOk = A <= L.Most && B <= A * 1.15f + 2.f && C < 260.f; T(A <= L.Most); T(B <= A * 1.15f + 2.f); T(C < 260.f); std::printf("%s %-34s %5.1f m, with 1.1 m of room %5.1f m, another way %5.1f m\n", bOk ? " " : "!", L.Name, double(A), double(std::min(B, 999.f)), double(std::min(C, 999.f))); }
	for (const auto& P : W.Places()) { const bool bBig = P.Kind != 4 && P.Kind != 8 && P.Kind != 2; const float A = (bBig ? Broad : Slim).Walk(Front, P.At); T(A < 400.f); if (A > 400.f) std::printf("  place %s is hard to reach\n", P.Id); }
}
static bool Climbs(const World& W, Pt P) { // over something low, straight away from here
	for (int K = 0; K < 16; ++K) { const Pt D{std::cos(0.3927f * float(K)), std::sin(0.3927f * float(K))}; bool bHigh = false; for (float S = 0.f; S < 2.6f && !bHigh; S += 0.1f) { const Pt Q = P + D * S; if (W.Linked(Q)) return true; for (const auto& B : district::Boxes) if (B.Z1 > 1.1f && B.Z0 < 1.9f) { const float A = B.Yaw * 0.0174533f, X = Q.X - B.X, Y = Q.Y - B.Y; if (std::fabs(X * std::cos(A) + Y * std::sin(A)) < B.HX + 0.27f && std::fabs(Y * std::cos(A) - X * std::sin(A)) < B.HY + 0.27f) { bHigh = true; break; } } } } return false;
}
static void Holes(World& W) { // nobody stands where he cannot walk away from, and nobody stays outside the town
	int N = 0, Off = 0; float Worst = 0.f; Pt Was{1e3f, 1e3f}; for (float Y = district::MinY + 0.1f; Y < district::MaxY; Y += 0.2f) for (float X = district::MinX + 0.1f; X < district::MaxX; X += 0.2f) { const Pt P{X, Y}; if (!W.Free(P)) continue; ++N; if (W.Linked(P) || Climbs(W, P)) continue; ++Off; const Pt Q = W.Rescue(P); Worst = std::max(Worst, Q.Dist(P)); if (P.Dist(Was) > 1.5f) { std::printf("  hole at %.1f %.1f, way out %.1f m\n", double(X), double(Y), double(Q.Dist(P))); Was = P; } }
	T(Off == 0); std::printf("%d places to stand, %d of them closed in\n", N, Off); Dice D(5); int Bad = 0;
	for (int K = 0; K < 300; ++K) { const Pt P{D.In(district::MinX - 60.f, district::MaxX + 60.f), D.In(district::MinY - 60.f, district::MaxY + 60.f)}; const Pt Q = W.Rescue(P); const bool bBad = !W.Linked(Q) || !W.Free(Q, 0.25f) || W.Path(Q, Shopfront).empty(); if (bBad) std::printf("  rescue from %.1f %.1f to %.2f %.2f\n", double(P.X), double(P.Y), double(Q.X), double(Q.Y)); Bad += bBad; } T(Bad == 0); T(W.Rescue({5.6f, 5.f}).Dist({5.6f, 5.f}) < 0.01f);
	int Out = 0; for (int K = 0; K < 400; ++K) { Pt P = K % 2 ? Pt{K % 4 == 1 ? district::MinX + 0.6f : district::MaxX - 0.6f, D.In(district::MinY + 1.f, district::MaxY - 1.f)} : Pt{D.In(district::MinX + 1.f, district::MaxX - 1.f), K % 4 ? district::MinY + 0.6f : district::MaxY - 0.6f}; P = W.Nearest(P); const Pt M{0.f, 0.f}, By = Norm(P - M); for (int J = 0; J < 200; ++J) P = W.Slide(P, By * 0.12f); Out += P.X < district::MinX || P.Y < district::MinY || P.X > district::MaxX || P.Y > district::MaxY; } T(Out == 0);
}
static void Fight(World& W) { // cover is never far where the shooting is, and never in the way
	const auto Zone = [&](const char* Name, float X0, float X1, float Y0, float Y1, float Most, float Mean) { int N = 0, Far = 0; float Sum = 0.f, Worst = 0.f; Pt At; for (float Y = Y0; Y <= Y1; Y += 0.5f) for (float X = X0; X <= X1; X += 0.5f) { const Pt P{X, Y}; if (W.Inside(P) || !W.Linked(P)) continue; float D = 99.f; for (const Spot& S : W.Cover()) if (!W.Inside(S.At)) D = std::min(D, S.At.Dist(P)); ++N; Sum += D; Far += D > Most; if (D > Worst) { Worst = D; At = P; } }
		T(Far == 0); T(Sum / float(N) < Mean); std::printf("cover %-14s %.1f m away on average, %.1f m at most (at %.0f %.0f)\n", Name, double(Sum / float(N)), double(Worst), double(At.X), double(At.Y)); };
	Zone("on the street", -15.f, 34.f, -20.f, -0.3f, 7.f, 2.6f); Zone("in the alley", -15.f, 34.f, 12.f, 16.2f, 7.f, 2.8f); Zone("in the yard", 13.5f, 30.f, 16.5f, 32.f, 5.f, 2.5f); Zone("in the Cut", 7.8f, 17.2f, -32.f, -20.5f, 6.f, 3.2f);
	for (int Side = 0; Side < 2; ++Side) { int N = 0; float Near = 1e9f, Far = 0.f; const Pt Door = Side ? Pt{2.75f, 12.05f} : Pt{2.2f, -1.1f}; for (const Spot& S : W.Spawns()) { const float L = Room::Length(S.At, W.Path(S.At, Door)); Near = std::min(Near, L); if (L < 75.f) ++N, Far = std::max(Far, L); } T(N >= 5); T(Near > 14.f); std::printf("police reach the %s door from %d places on foot, %.0f to %.0f m\n", Side ? "alley" : "street", N, double(Near), double(Far)); }
}
static void Marks(const World& W) { // something to steer by from every crossing
	for (float Y : {-78.54f, -10.1f, 58.34f}) for (float X : {-96.16f, -27.72f, 52.72f, 109.16f}) { int N = 0; for (const auto& M : district::Landmarks) for (float Z : {0.95f, 0.75f}) { bool bSee = false; for (float A : {-1.5f, 1.5f}) for (float B : {-1.5f, 1.5f}) bSee |= W.Sees({X + A, Y + B}, 1.6f, {M.At.X, M.At.Y}, M.Top * Z); if (bSee) { ++N; break; } } std::printf("%d ", N); } std::printf("landmarks in sight from the crossings\n");
}
static void Wandering(World& W, int Walks) { // drunk walks through everything, then home
	Dice D(7); int Stuck = 0, In = 0; W.bShutterOpen = W.bBackOpen = true; for (Door& Q : W.Shop.Doors) Q.bOpen = true;
	for (int K = 0; K < Walks; ++K) {
		Pt P = K % 5 ? Joined_(W, D) : W.Nearest({D.In(-4.f, 4.f), D.In(0.3f, 10.7f)}); float A = D.In(0.f, 6.28f); const float S = D.In(0.03f, 0.12f);
		for (int J = 0; J < 300; ++J) { const Pt Q = W.Slide(P, Pt{std::cos(A), std::sin(A)} * S); if (Q.Dist(P) < S * 0.3f || J % 60 == 59) A += D.In(-2.f, 2.f); P = Q; } In += W.Inside(P);
		const Pt Goal = K % 3 ? W.Places()[size_t(K) % W.Places().size()].At : Shopfront; const auto Way = W.Path(P, Goal); bool bThere = !Way.empty(); int Steps = 0; const Pt Start = P;
		for (Pt To : Way) while (P.Dist(To) > 0.12f && ++Steps < 9000) P = W.Slide(P, Norm(To - P) * std::min(0.09f, P.Dist(To)));
		if (!bThere || P.Dist(Goal) > 0.6f) { ++Stuck; std::printf("  stuck: from %.2f %.2f, now %.2f %.2f, goal %.2f %.2f\n", double(Start.X), double(Start.Y), double(P.X), double(P.Y), double(Goal.X), double(Goal.Y)); }
	}
	T(Stuck == 0); T(In > 0); std::printf("%d random walks, %d ended in the shop, %d stuck\n", Walks, In, Stuck);
	W.bShutterOpen = W.bBackOpen = false; for (Door& Q : W.Shop.Doors) Q.bOpen = false;
}
static void Speed(const World& W, int N) {
	Dice D(11); double Sum = 0., Worst = 0.; int None = 0, Bad = 0; std::vector<std::pair<Pt, Pt>> Q; for (int K = 0; K < N; ++K) Q.push_back({Joined_(W, D), K % 4 ? Joined_(W, D) : Office});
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
	for (const Nook& N_ : Nooks) if (N_.bScreen) Add({N_.X + N_.OutX * NookScreen::Off, N_.Y + N_.OutY * NookScreen::Off}, N_.OutX != 0.f ? 1.5708f : 0.f, NookScreen::Long, NookScreen::Deep, 0.f, NookScreen::High);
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
	const Pt V = W.PushBox({-50.f, -0.9f}, {1.f, 0.f}, {2.66f, 0.96f}); T(V.Y < -0.05f && V.Y > -0.2f);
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
	Reachable(W); Arrivals(W); Roads(W); Getaways(W); Routes(W); Holes(W); Fight(W); Marks(W); Doors(W); Cars(W); Looking(W, N * 4); Speed(W, N); Wandering(W, N);
	std::printf("world: %d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0;
}
