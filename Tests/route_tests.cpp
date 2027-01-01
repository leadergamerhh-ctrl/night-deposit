// Proves the space by playing it: the player's own body walks every way with a bag on his back, decent and blind drivers drive every street,
// whole jobs run from the pavement outside to the car in the hideout, and whatever ends where nobody can stand comes back by itself.
//   route_tests space [walks]        every place to every other, distances and pace, arrival points, coming back from nowhere, blind walks
//   route_tests drives [starts]      home from every street and from blind drives, from both sides of the shop
//   route_tests drive x y degrees    one drive home, step by step
//   route_tests jobs [runs] [way]    whole jobs, so many for each way in and out; way: only this one
//   route_tests list                 the ways
#include "job_bot.h"
#define YawOf YawOfDrive // both headers bring this helper
#define main drive_main  // the drivers of drive_sim, without its main
#include "drive_sim.cpp"
#undef main
#undef YawOf
#include <functional>
#include <set>
#include <string>
using namespace nr;
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static const Pt Street{2.2f, -1.6f};
static double D2(float V) { return double(V); }

// ---- the player's body on foot, with the legs of the game ----
struct Walk {
	Hero M; const World& W; MoveTune Tune; float Load = 1.f, Clock = 0.f, Way = 0.f, Held = 0.f; bool bRun = false, bSide = false; // bSide: steps back and aside when something stands in the way
	Walk(const World& In, Pt At, float InLoad = 1.f, bool bInRun = false) : W(In), Load(InLoad), bRun(bInRun) { M.At = At; M.Yaw = 0.f; M.EyeH = Tune.Eye; M.Go.Eye = M.Go.EyeWas = Tune.Eye; }
	void Step(WalkWish I, float Dt = 1.f / 60.f) { const Pt A = M.At; I.Load = Load; M.Yaw = I.Yaw; WalkHero(M, W, Tune, I, Dt); Clock += Dt; Way += A.Dist(M.At); }
	bool Go(Pt To, float Near = 0.45f) { // along the path of the rules, turning at once as a mouse does. False when he is held for four seconds
		std::vector<Pt> P = W.Path(M.At, To); if (P.empty()) return false; Held = 0.f; float Best = 1e9f; int Again = 0;
		while (!P.empty()) { const float L = M.At.Dist(P.front()); if (L < (P.size() > 1 ? 0.15f : Near)) { P.erase(P.begin()); Best = 1e9f; Held = 0.f; continue; } if (L < Best - 0.05f) { Best = L; Held = 0.f; } else if ((Held += 1.f / 60.f) > 2.f) { if (++Again > (bSide ? 8 : 2)) return false; if (bSide) for (int K = 0; K < 45; ++K) { WalkWish S; S.Yaw = M.Yaw; S.X = Again & 1 ? 1.f : -1.f; S.Y = Again & 2 ? 0.5f : -0.5f; Step(S); } P = W.Path(M.At, To); if (P.empty()) return false; Best = 1e9f; Held = 0.f; }
			WalkWish I; I.Yaw = nr::YawOf(P.front() - M.At); I.Y = std::min(1.f, std::max(0.35f, L * 3.f)); I.bRun = bRun && L > 1.5f; Step(I); }
		return true;
	}
};
static void OpenAll(World& W, bool b) { W.bShutterOpen = W.bBackOpen = b; for (Door& D : W.Shop.Doors) D.bOpen = b; W.Settle(); }
struct Mark { std::string Name; Pt At; };
static std::vector<Mark> Marks(const World& W) { // everything a job or a walk needs to get to
	using namespace jobmap; std::vector<Mark> L; for (const auto& P : W.Places()) L.push_back({P.Id, P.At});
	L.push_back({"start", W.Nearest({7.6f, -2.2f})}); L.push_back({"front", FrontOut}); L.push_back({"back", BackOut}); L.push_back({"skylight", SkyOut}); L.push_back({"grate", GrateOut}); L.push_back({"safe", ToPt(pawnshop::SafeStand)}); L.push_back({"fuse", ToPt(pawnshop::FuseStand)}); L.push_back({"clock", ClockStand});
	L.push_back({"pile_front", W.Nearest(PileFront)}); L.push_back({"pile_back", W.Nearest(PileBack)}); L.push_back({"car_street", W.Nearest(CarStreet + Pt{0.f, 1.9f})}); L.push_back({"car_alley", W.Nearest(CarAlley + Pt{0.f, -1.9f})}); for (const auto& G : Shelf) L.push_back({"counter", G.Stand}); return L;
}
static void Reach(World& W) { // on his own legs, with silver on his back, there and back
	OpenAll(W, true); const auto L = Marks(W); int N = 0, Bad = 0; double Way = 0.; std::set<std::string> Told;
	for (const Mark& A : L) if (!W.Free(A.At, 0.25f) && Told.insert(A.Name).second) { ++Bad; std::printf("  %s at %.2f %.2f is in a wall\n", A.Name.c_str(), D2(A.At.X), D2(A.At.Y)); }
	for (size_t A = 0; A < L.size(); ++A) for (size_t B = 0; B < L.size(); ++B) if (A != B && L[A].At.Dist(L[B].At) > 0.6f) { Walk Q(W, W.Nearest(L[A].At), 0.6f); ++N; const bool bThere = Q.Go(L[B].At); Way += D2(Q.Way); if (!bThere) { if (++Bad < 12) std::printf("  %s to %s: held at %.2f %.2f\n", L[A].Name.c_str(), L[B].Name.c_str(), D2(Q.M.At.X), D2(Q.M.At.Y)); } }
	T(Bad == 0); std::printf("%d walks with a heavy bag between %zu places, both directions, %.1f km: %d failed\n", N, L.size(), Way * 1e-3, Bad); OpenAll(W, false);
}

// ---- pace ----
struct Beat { float Long = 0.f, Seconds = 0.f, Dull = 0.f; Pt Where; };
// Walks or rides along a line. Something new is: a place he can go to coming into view or being reached, a corner, another street. Dull: the longest time without any of it.
static Beat Pace(const World& W, const std::vector<Pt>& P, float Speed) {
	Beat B; float Last = 0.f; std::set<int> Seen, Met; Pt Was = P[0], Old{}; bool bRoad = W.OnRoad(P[0]); const auto& L = W.Places();
	const auto New = [&](Pt At) { if (B.Long - Last > B.Dull * Speed) { B.Dull = (B.Long - Last) / Speed; B.Where = At; } Last = B.Long; };
	for (size_t K = 1; K < P.size(); ++K) { const float E = P[K].Dist(P[K - 1]); if (E < 0.01f) continue; const Pt D = Norm(P[K] - P[K - 1]); if (E > 2.f || K == 1) { if (K > 1 && D.X * Old.X + D.Y * Old.Y < 0.7f) New(P[K - 1]); Old = D; }
		for (float S = 0.f; S < E; S += 0.5f) { const Pt A = P[K - 1] + D * S; B.Long += A.Dist(Was); Was = A; if (W.OnRoad(A) != bRoad) { bRoad = !bRoad; if (Speed < 7.f) New(A); }
			for (size_t I = 0; I < L.size(); ++I) { const Pt To = L[I].At - A; const float G = Len(To); if (G < 9.f && Met.insert(int(I)).second) New(A); if (G < 70.f && !Seen.count(int(I)) && (To.X * D.X + To.Y * D.Y) > 0.5f * G && W.Sees(A, 1.62f, L[I].At, 1.7f)) { Seen.insert(int(I)); New(A); } } } }
	B.Long += Was.Dist(P.back()); New(P.back()); B.Seconds = B.Long / Speed; return B;
}
static std::vector<Pt> Road(Drive& D, Pt From, Pt To) { Flow F; F.Start(D.Map, To); F.Finish(D.Map); std::swap(D.Home, F); static Pt R[96]; const int N = D.Route(R, 96, From); std::swap(D.Home, F); std::vector<Pt> P{From}; P.insert(P.end(), R, R + N); return P; }
static void Pacing(World& W) {
	OpenAll(W, true); Drive D(W, 5, EHardness::Normal); const auto At = [&](const char* Id) { const auto* P = W.Find(Id); return P ? P->At : Pt{}; }; const Pt Start = W.Nearest({7.6f, -2.2f}); int Slow = 0;
	struct Leg { const char* Name; Pt A, B; float Speed; bool bCar; }; const Pt Home = At("hideout"), Door = At("garage_door"), InStreet = jobmap::CarStreet, InAlley = jobmap::CarAlley, Safe = ToPt(pawnshop::SafeStand);
	const Leg L[] = {{"look: from the car to the front door", Start, jobmap::FrontOut, 3.5f, false}, {"look: round the shop to the back door", Start, jobmap::BackOut, 3.5f, false}, {"in: front door to the safe", jobmap::FrontOut, Safe, 3.5f, false}, {"in: back door to the safe", jobmap::BackOut, Safe, 1.7f, false},
		{"bag: safe to the car in the alley", Safe, W.Nearest(InAlley + Pt{0.f, -1.9f}), 2.1f, false}, {"bag: safe to the car in the street", Safe, W.Nearest(InStreet + Pt{0.f, 1.9f}), 2.1f, false}, {"home by car from the street", InStreet, Home, 9.f, true}, {"home by car from the alley", InAlley, Home, 9.f, true},
		{"home on foot from the street", jobmap::FrontOut, Home, 3.5f, false}, {"home on foot from the alley", jobmap::BackOut, Home, 3.5f, false}, {"hideout to the shop by car", Door, InStreet, 9.f, true}, {"walk: hideout to the square", Home, At("square"), 3.5f, false}, {"walk: shop to the cafe", Start, At("cafe_till"), 3.5f, false}, {"walk: shop to the loading yard", Start, At("yard"), 3.5f, false}, {"walk: square to the water tower", At("square"), At("secret_5"), 3.5f, false}};
	std::printf("%-42s %7s %7s %9s\n", "leg", "metres", "seconds", "longest without anything new");
	for (const Leg& G : L) { std::vector<Pt> P = G.bCar ? Road(D, G.A, G.B) : W.Path(G.A, G.B); if (P.empty()) { ++Slow; std::printf("  %s: no way\n", G.Name); continue; } if (!G.bCar) P.insert(P.begin(), G.A); const Beat B = Pace(W, P, G.Speed); Slow += B.Dull > 20.f; std::printf("%-42s %7.0f %7.1f %9.1f s%s", G.Name, D2(B.Long), D2(B.Seconds), D2(B.Dull), B.Dull > 20.f ? "" : "\n"); if (B.Dull > 20.f) std::printf("  TOO LONG, ends at %.0f %.0f\n", D2(B.Where.X), D2(B.Where.Y)); }
	T(Slow == 0); OpenAll(W, false);
}

// ---- where people arrive, and coming back from nowhere ----
static void Arrive(World& W) { // the points where the game puts somebody down: free, with a way out, away from walls, and the police out of sight
	int Bad = 0; const auto Good = [&](const char* Name, Pt P, bool bExact = true) { const bool b = W.Free(P, 0.27f) && !W.Path(P, jobmap::FrontOut).empty() && !W.Path(jobmap::FrontOut, P).empty(); if (!b && bExact) { ++Bad; std::printf("  %s at %.2f %.2f is no place to stand\n", Name, D2(P.X), D2(P.Y)); } return b; };
	const auto* H = W.Find("hideout"); T(H); const Pt R{H->Face.Y, -H->Face.X}; Good("start of the job", W.Nearest({7.6f, -2.2f})); Good("start in front of the door", jobmap::FrontOut); Good("let go at the hideout", W.Nearest(H->At + R * 3.f)); T(W.Nearest(H->At + R * 3.f).Dist(H->At) < 7.f);
	for (const auto& P : W.Places()) Good(P.Id, P.At);
	OpenAll(W, true); std::vector<std::array<float, 2>> Far; std::vector<int> Eyes(W.Spawns().size()); for (const Spot& S : W.Spawns()) { Good("arrival of the police", S.At); std::array<float, 2> L{}; for (int K = 0; K < 2; ++K) { Pt Q = W.Nearest(S.At); for (const Pt& N : W.Path(Q, W.Nearest(K ? jobmap::BackOut : jobmap::FrontOut))) { L[size_t(K)] += Q.Dist(N); Q = N; } } Far.push_back(L); }
	int Places = 0, None = 0, Least = 99; for (float Y = -8.f; Y < 15.4f; Y += 0.7f) for (float X = -14.f; X < 16.f; X += 0.7f) if (const Pt P{X, Y}; W.Free(P)) { ++Places; // as Job::SpawnSpot chooses: up to 110 m of way, 20 m away, not in sight. One such point must be left for both sides wherever he stands
		int Left[2] = {0, 0}; for (size_t K = 0; K < Far.size(); ++K) { const Pt A = W.Spawns()[K].At; const bool bSeen = W.Sees(P, 1.62f, A, 1.5f) || W.Sees(P, 1.62f, A + Pt{0.8f, 0.8f}, 1.5f); Eyes[K] += bSeen; if (!bSeen && A.Dist(P) >= 20.f) for (int S = 0; S < 2; ++S) Left[S] += Far[K][size_t(S)] <= 110.f; } const int M = std::min(Left[0], Left[1]); Least = std::min(Least, M); if (M == 0 && ++None < 4) std::printf("  at %.1f %.1f every arrival point is in sight\n", D2(X), D2(Y)); }
	std::printf("arrival of the police: from %d places round the shop at least %d of %zu points are out of sight; seen from", Places, Least, Far.size()); for (int E : Eyes) std::printf(" %d", E); std::printf("\n"); T(None == 0); T(Bad == 0); OpenAll(W, false);
}
static std::vector<Pt> Nowhere(const World& W, Dice& D, int N) { // outside the town, in walls, in cars
	std::vector<Pt> L{{500.f, 500.f}, {-400.f, 3.f}, {0.f, -300.f}, {district::MinX - 0.5f, 0.f}, {district::MaxX + 0.5f, 40.f}}; while (int(L.size()) < N) { const Pt P{D.In(district::MinX, district::MaxX), D.In(district::MinY, district::MaxY)}; if (!W.Free(P, 0.15f) && !W.Inside(P)) L.push_back(P); } return L;
}
static void Lost(int N) {
	JobSetup S; S.Seed = 4; S.OpenFor = 0.f; auto J = std::make_unique<Job>(S); Dice R(17); const Pt Shop = jobmap::FrontOut; int Bad = 0; float Far = 0.f; std::vector<Pt> L = Nowhere(J->W, R, N);
	const auto Run = [&](float Time) { for (float A = 0.f; A < Time; A += 1.f / 30.f) { JobInput I; I.Yaw = J->Me.Yaw; J->Input(I); J->Tick(1.f / 30.f); J->Cues.clear(); } }; const auto Fine = [&](const char* What, Pt P, Pt Was) { if (J->Reachable(P)) { if (std::fabs(Was.X) < 90.f && std::fabs(Was.Y) < 60.f) Far = std::max(Far, P.Dist(Was)); return; } if (++Bad < 10) std::printf("  %s put to %.1f %.1f is lost at %.1f %.1f\n", What, D2(Was.X), D2(Was.Y), D2(P.X), D2(P.Y)); };
	J->Crew[0].Task = EMate::Outside; for (int K = 0; K < 3; ++K) { LootBag B; B.Id = 700 + K; J->Bags.push_back(B); }
	for (size_t K = 0; K + 3 < L.size(); ++K) { J->Me.At = J->Me.Last = L[K]; J->Crew[K % 3].At = L[K + 1]; for (size_t I = 0; I < 3; ++I) { J->Bags[I].At = L[K + 1 + I]; J->Bags[I].By = -2; } Civ* C = J->Civs.empty() ? nullptr : &J->Civs[K % J->Civs.size()]; if (C) { C->Task = ECiv::Stroll; C->Path.clear(); C->At = L[K + 2]; } Run(2.4f);
		Fine("the player", J->Me.At, L[K]); Fine("a helper", J->Crew[K % 3].At, L[K + 1]); for (size_t I = 0; I < 3; ++I) Fine("a bag", J->Bags[I].At, L[K + 1 + I]); if (C && C->Task != ECiv::Gone) Fine("a passer-by", C->At, L[K + 2]); }
	J->GoLoud(1); int Men = 0; for (size_t K = 0; K < L.size(); ++K) { J->Cops.clear(); J->Me.Health = 100.f; J->AddCop(EKind::Patrolman, Shop, 0).At = L[K]; Run(2.f); if (!J->Cops.empty() && J->Cops[0].bUp) { ++Men; Fine("a policeman", J->Cops[0].At, L[K]); } if (J->Over()) break; }
	T(Bad == 0); T(Men > int(L.size()) / 2); std::printf("%zu times put outside the town or into walls: %d stayed lost, brought back at most %.1f m away; %d policemen among them\n", L.size(), Bad, D2(Far), Men);
	// a bag thrown from everywhere in every direction comes down where somebody can fetch it
	auto Q = std::make_unique<Job>(S); int Thrown = 0, Gone = 0, Kept = 0; Q->Me.bMasked = true; Q->Stage = EJobStage::Quiet; Q->H.Guards.clear(); LootBag B; B.Id = 800; Q->Bags.push_back(B);
	for (int K = 0; K < N * 6; ++K) { Pt P; do P = K % 3 ? Pt{R.In(-14.f, 24.f), R.In(-20.f, 24.f)} : Pt{R.In(district::MinX, district::MaxX), R.In(district::MinY, district::MaxY)}; while (!Q->W.Free(P) || !Q->Reachable(P)); Q->Bags[0].By = -1; Q->Bags[0].bLoaded = false; Q->Me.Bag = 800; Q->Me.At = Q->Me.Last = P; const float Yaw = R.In(-3.14f, 3.14f);
		for (int F = 0; F < 60; ++F) { JobInput I; I.Yaw = Yaw; I.Buttons = F == 2 ? uint32_t(BtnThrow) : 0u; Q->Input(I); Q->OnFoot(1.f / 30.f); } Q->Cues.clear(); ++Thrown; if (Q->Bags[0].By == -1) { ++Kept; continue; } if (!Q->Bags[0].bLoaded && !Q->Reachable(Q->Bags[0].At)) { if (++Gone < 6) std::printf("  thrown from %.1f %.1f, lost at %.1f %.1f\n", D2(P.X), D2(P.Y), D2(Q->Bags[0].At.X), D2(Q->Bags[0].At.Y)); } }
	T(Gone == 0); T(Kept == 0); std::printf("%d bags thrown all over the town: %d lost\n", Thrown, Gone);
}
static void Blind(World& W, int N) { // runs, slides and climbs anywhere without looking; after that he walks back to the shop on his own legs
	OpenAll(W, true); Dice R(23); int Bad = 0, Climbs = 0; float Way = 0.f; for (int K = 0; K < N; ++K) { Pt P; do P = Pt{R.In(district::MinX + 1.f, district::MaxX - 1.f), R.In(district::MinY + 1.f, district::MaxY - 1.f)}; while (!W.Free(P) || W.Path(P, Street).empty());
		Walk Q(W, P); WalkWish I; float Next = 0.f; for (float S = 0.f; S < 30.f; S += 1.f / 60.f) { if (S >= Next) { Next = S + R.In(0.3f, 2.5f); I.Yaw += R.In(-1.6f, 1.6f); I.Y = R.Unit() < 0.85f ? 1.f : -1.f; I.X = R.Unit() < 0.7f ? 0.f : R.In(-1.f, 1.f); const bool bRun = R.Unit() < 0.7f, bLow = R.Unit() < 0.15f; I.bRunNew = bRun && !I.bRun; I.bLowNew = bLow && !I.bLow; I.bRun = bRun; I.bLow = bLow; } else I.bRunNew = I.bLowNew = false; Q.Step(I); Climbs += (Q.M.Go.Did & Motion::Climbed) != 0; }
		for (int F = 0; F < 60; ++F) { WalkWish Rest; Rest.Yaw = Q.M.Yaw; Q.Step(Rest); } const Pt End = Q.M.At; if (!Q.Go(Street)) { // walls may be climbed back over: that counts as a way out
			if (++Bad < 12) std::printf("  a blind walk from %.1f %.1f ended at %.2f %.2f and could not get home, held at %.2f %.2f\n", D2(P.X), D2(P.Y), D2(End.X), D2(End.Y), D2(Q.M.At.X), D2(Q.M.At.Y)); } Way += Q.Way; }
	T(Bad == 0); std::printf("%d blind walks, %.1f km, %d climbs: %d could not get home\n", N, D2(Way) * 1e-3, Climbs, Bad); OpenAll(W, false);
}
static void Pockets(const World& W) { // ground he can stand on and that no way leads to
	int Free = 0, Shut = 0; std::vector<Pt> L; for (float Y = district::MinY + 0.5f; Y < district::MaxY; Y += 0.8f) for (float X = district::MinX + 0.5f; X < district::MaxX; X += 0.8f) if (const Pt P{X, Y}; !W.Inside(P) && W.Free(P)) { ++Free; if (W.Path(P, Street).empty()) { ++Shut; bool bNear = false; for (Pt Q : L) bNear |= Q.Dist(P) < 4.f; if (!bNear) L.push_back(P); } }
	std::printf("%d spots 0.8 m apart, %d of them without a way", Free, Shut); for (size_t K = 0; K < std::min(size_t(12), L.size()); ++K) std::printf("%s %.1f %.1f", K ? "," : ":", D2(L[K].X), D2(L[K].Y)); std::printf("\n");
}

// ---- whole jobs, from the pavement outside to standing in the hideout ----
struct Plan { const char* Name; EStyle Style; EWayIn In; bool bAlley, bOpen, bFoot; }; // bAlley: where the car waits once it is loud. bFoot: he leaves the car on the way and walks the rest
static constexpr Plan Plans[] = {
	{"quiet, back door", EStyle::Quiet, EWayIn::Back, true, false, false}, {"quiet, skylight", EStyle::Quiet, EWayIn::Skylight, true, false, false}, {"quiet, cellar grate", EStyle::Quiet, EWayIn::Grate, true, false, false},
	{"loud, open front door, out by the alley", EStyle::Loud, EWayIn::Front, true, true, false}, {"loud, open front door, out by the street", EStyle::Loud, EWayIn::Front, false, true, false}, {"loud, front smashed, out by the alley", EStyle::Loud, EWayIn::Front, true, false, false}, {"loud, front smashed, out by the street", EStyle::Loud, EWayIn::Front, false, false, false},
	{"loud, back door, out by the alley", EStyle::Loud, EWayIn::Back, true, false, false}, {"loud, back door, out by the street", EStyle::Loud, EWayIn::Back, false, false, false}, {"loud, skylight, out by the street", EStyle::Loud, EWayIn::Skylight, false, false, false}, {"loud, cellar grate, out by the alley", EStyle::Loud, EWayIn::Grate, true, false, false},
	{"quiet, back door, last part on foot", EStyle::Quiet, EWayIn::Back, true, false, true}, {"loud, front smashed, last part on foot", EStyle::Loud, EWayIn::Front, false, false, true}};
struct Sum { int Runs = 0, Home = 0, Foot = 0, Swaps = 0, Caught = 0, Lost = 0, Stuck = 0, Loud = 0, Pops = 0; float Job = 0.f, Ride = 0.f; };
struct Legs { // the way he walks when the car is gone. Held for a second he steps aside, longer each time, and after a few tries he looks for a way round, as anybody would
	std::vector<Pt> P; float In = 0.f, Look = 1.f, Aside = 0.f; int Turn = 0; Pt Was, To; bool Go(Job& J, Pt Goal, float Near, bool bRun, JobInput& I, float Dt) {
		if (J.Me.At.Dist(Goal) < Near) return true; if (Aside > 0.f) { Aside -= Dt; I.Yaw = J.Me.Yaw; I.MoveX = Turn & 1 ? 1.f : -1.f; I.MoveY = Turn & 2 ? 0.6f : -0.6f; if (Turn > 6) { I.Yaw = float(Turn) * 2.4f; I.MoveX = 0.f; I.MoveY = 1.f; } In = 0.f; return false; } if ((Look -= Dt) <= 0.f) { Look = 1.f; if (J.Me.At.Dist(Was) < 0.4f) { Aside = 0.7f + (Turn > 6 ? 0.8f : 0.3f) * float(Turn % 5); ++Turn; } Was = J.Me.At; } if ((In -= Dt) <= 0.f || To.Dist(Goal) > 1.f) { In = 1.5f; To = Goal; P = J.W.Path(J.Me.At, Goal); } while (P.size() > 1 && J.Me.At.Dist(P.front()) < 0.2f) P.erase(P.begin()); const Pt A = P.empty() ? Goal : P.front(); I.Yaw = nr::YawOf(A - J.Me.At); I.MoveY = 1.f; I.MoveX = 0.f; if (bRun) I.Buttons |= BtnSprint; return false; } };
static void Whole(const Plan& P, int Way, uint32_t Seed, Sum& U, bool bTrace) {
	JobSetup S; S.Seed = Seed * 3u + (P.bAlley ? 1u : 0u); S.Level = EHardness::Easy; S.OpenFor = P.bOpen ? 400.f : 0.f; auto J = std::make_unique<Job>(S); JobBot B(*J, P.Style, 2, S.Seed + 1000u * uint32_t(Way)); B.WayIn = P.In; constexpr float Dt = 1.f / 30.f; std::set<int> Known; float Next = 0.f; // Known: policemen who were there before. Those who climb out of a squad car may be seen
	while (!J->Over() && J->Stage != EJobStage::Getaway && J->Clock < 1500.f) { B.Tick(Dt); J->Tick(Dt); J->Cues.clear(); for (const Cop& C : J->Cops) if (Known.insert(C.Id).second && C.Id >= 200 && C.Kind != EKind::Marksman && std::none_of(J->Boxes.begin(), J->Boxes.end(), [&](const ParkedBox& Q) { return Q.At.Dist(C.At) < 4.f; }) && J->W.Sees(J->Me.At, J->EyeOfMe(), C.At, 1.5f)) { ++U.Pops; if (bTrace) std::printf("  a policeman appears in view at %.1f %.1f, seen from %.1f %.1f\n", D2(C.At.X), D2(C.At.Y), D2(J->Me.At.X), D2(J->Me.At.Y)); } if (bTrace && J->Clock > Next) { Next += 5.f; std::printf("%6.1f st%d %.1f %.1f %s loaded %d\n", D2(J->Clock), int(J->Stage), D2(J->Me.At.X), D2(J->Me.At.Y), B.Doing, J->BagsLoaded()); } }
	++U.Runs; U.Loud += J->Result.bLoud || J->Loud(); U.Job += J->Clock; if (J->Stage == EJobStage::Lost) { ++U.Lost; return; } const auto Held = [&](const char* What) { ++U.Stuck; std::printf("  STUCK %s, seed %u: %s (%s) at %.1f %.1f\n", P.Name, Seed, What, B.Doing, D2(J->Me.At.X), D2(J->Me.At.Y)); }; if (J->Stage != EJobStage::Getaway) { Held("in the job"); return; }
	auto D = std::make_unique<Drive>(J->W, S.Seed + 7, S.Level); D->Mates = J->Aboard(); D->SetFoot(J->CarAt + Pt{0.f, 3.f}, {1.f, 0.f}, 0.f, false, false); D->bDispatch = false; const int All = std::max(1, J->BagsLoaded()); for (int K = 0; K < 60 * 6; ++K) { D->Step(); D->Cues.clear(); }
	D->bDispatch = true; D->StartGetaway(J->CarAt, J->CarYaw, All, J->Result.bLoud ? 3 : 0); Driver Me(*D, 2, Seed); if (bTrace) Next = 0.f; Legs Feet; bool bWalks = false; float Clock = 0.f, FootFor = 0.f; const Pt Off = D->Cars[size_t(D->Mine)].At;
	for (; Clock < 900.f && !J->Over(); Clock += Drive::H) { // as nj_tick does it
		JobInput I; I.Yaw = J->Me.Yaw; bool bUse = false; if (D->Mine >= 0) { D->Wheel = Me.Step(Drive::H); const Auto& C = D->Cars[size_t(D->Mine)]; if (P.bFoot && !bWalks && C.At.Dist(Off) > 25.f && D->Quiet() && D->Known < 1.f) { D->Wheel = {0.f, 0.f, true, false}; if (Len(C.V) < 1.f && D->Leave()) bWalks = true; } }
		else { FootFor += Drive::H; J->Me.bInCar = false; if (D->Leaving > 0.f) J->Me.At = J->Me.Last = D->Me.At; else { int Car = -1; float Near = 1e9f; if (!bWalks) for (size_t K = 0; K < D->Cars.size(); ++K) { const Auto& C = D->Cars[K]; if (!C.bGhost && C.Health > 0.1f && C.By != EDriver::Police && Len(C.V) < 0.5f && C.At.Dist(J->Me.At) < Near) { Near = C.At.Dist(J->Me.At); Car = int(K); } }
				if (Car >= 0) { const Auto& C = D->Cars[size_t(Car)]; const Pt Side{-std::sin(C.Yaw), std::cos(C.Yaw)}; (void)Side; bUse = D->CarNear(J->Me.At) >= 0; if (!bUse) Feet.Go(*J, J->W.Nearest(C.At), 0.2f, true, I, Drive::H); } else Feet.Go(*J, D->Hideout, 0.8f, true, I, Drive::H); if (bUse) I.Buttons |= BtnUse; J->Input(I); J->OnFoot(Drive::H); if (bTrace && Clock > Next && Car >= 0) std::printf("   wants the car of kind %d at %.1f %.1f, %.1f m away, driver %d, stands %d\n", int(D->Cars[size_t(Car)].Model), D2(D->Cars[size_t(Car)].At.X), D2(D->Cars[size_t(Car)].At.Y), D2(Near), int(D->Cars[size_t(Car)].By), D->Cars[size_t(Car)].Stand); }
			D->SetFoot(J->Me.At, Heading(J->Me.Yaw), J->Me.Speed, false, false, bUse); if (bUse) { D->Enter(Drive::H); U.Swaps += D->Mine >= 0; } else D->Entering = 0.f; }
		D->Step(); D->Cues.clear(); D->Meets.clear(); J->Cues.clear(); if (D->Mine >= 0) { J->SetGetaway(D->Cars[size_t(D->Mine)].At, D->Cars[size_t(D->Mine)].Yaw); J->Me.At = J->CarAt; } J->Tick(Drive::H);
		if (D->Getaway == EGetaway::Delivered) J->ReachHideout(float(std::min(D->BagsHome(), All)) / float(All)); else if (D->Getaway == EGetaway::Arrested) J->GetawayLost(float(std::min(D->Sent, All)) / float(All)); else if (D->Mine < 0 && J->HomeOnFoot(D->Hideout, D->Quiet(), Drive::H)) { J->ReachHideout(float(std::min(D->BagsHome(), All)) / float(All)); ++U.Foot; }
		if (bTrace && Clock > Next) Next = Clock + 5.f, std::printf("%6.1f %s %.1f %.1f heat %d unseen %.0f entering %.1f, a car within reach %d, leaving %.1f, way home %d points, down %d in car %d\n", D2(Clock), D->Mine >= 0 ? "car" : "foot", D2(D->Spot().X), D2(D->Spot().Y), D->Heat, D2(D->Unseen), D2(D->Entering), D->CarNear(J->Me.At), D2(D->Leaving), int(J->W.Path(J->Me.At, D->Hideout).size()), J->Me.bDown, J->Me.bInCar), std::for_each(D->Cars.begin(), D->Cars.end(), [&](const Auto& O) { if (D->Mine < 0 && !O.bGhost && O.At.Dist(J->Me.At) < 6.f) std::printf("   beside a car of kind %d driver %d health %.2f stands %d asleep %d at %.1f %.1f turned %.0f, gap %.2f\n", int(O.Model), int(O.By), D2(O.Health), O.Stand, O.bSleep, D2(O.At.X), D2(O.At.Y), D2(O.Yaw) * 57.3, D2(D->Gap(O, J->Me.At))); }); }
	U.Ride += Clock; if (!J->Over()) { Held("on the way home"); return; } if (J->Stage == EJobStage::Lost) { ++U.Caught; return; } ++U.Home; if (bTrace) std::printf("%s\n", J->ResultJson().c_str());
	if (D->Mine >= 0) { D->Wheel = {0.f, 0.f, true, false}; for (int K = 0; K < 240 && !D->Leave(); ++K) D->Step(); for (int K = 0; K < 240; ++K) D->Step(); J->Me.At = J->W.Nearest(D->Me.At); J->W.Rolls(0, {}); } Walk Q(J->W, J->Me.At); Q.bSide = true; if (const auto* G = J->W.Find("garage_door"); !G || !Q.Go(G->At) || !Q.Go(D->Hideout, 3.6f)) { Held("out of the car in the hideout"); std::printf("    on foot at %.2f %.2f;", D2(Q.M.At.X), D2(Q.M.At.Y)); for (const auto& C : D->Cars) if (!C.bGhost && C.At.Dist(D->Hideout) < 14.f) std::printf(" car at %.2f %.2f turned %.0f, stands %d", D2(C.At.X), D2(C.At.Y), D2(C.Yaw) * 57.3, C.Stand); std::printf("\n"); } // out, to the street and back in
}
static void Jobs(int N, int Only, int First) {
	std::printf("%-42s %5s %5s %6s %6s %6s %5s %5s %5s %6s %6s\n", "way", "runs", "home", "caught", "lost", "stuck", "foot", "cars", "loud", "job s", "ride s"); int Stuck = 0, Pops = 0, All = 0, Home = 0;
	for (int K = 0; K < int(std::size(Plans)); ++K) if (Only < 0 || K == Only) { Sum U; for (int I = 0; I < N; ++I) Whole(Plans[K], K, uint32_t(First + I), U, false); const float Q = 1.f / float(U.Runs); std::printf("%-42s %5d %5d %6d %6d %6d %5d %5d %4.0f%% %6.0f %6.0f\n", Plans[K].Name, U.Runs, U.Home, U.Caught, U.Lost, U.Stuck, U.Foot, U.Swaps, D2(100.f * float(U.Loud) * Q), D2(U.Job * Q), D2(U.Ride * Q)); std::fflush(stdout); Stuck += U.Stuck; Pops += U.Pops; T(U.Home * (N < 8 ? 4 : 2) >= U.Runs || N < 4); All += U.Runs; Home += U.Home; } // a handful of runs of one way says little: from 8 on every second must come home, of all together two in three (measured on new seeds: 57 of 65)
	T(Home * 3 >= All * 2 || Only >= 0); T(Stuck == 0); T(Pops == 0); std::printf("policemen who appeared where the player could see it: %d\n", Pops);
}

// ---- driving ----
struct Trip { std::string Log; bool bHome = false; float Time = 0.f, Way = 0.f, Still = 0.f; Pt End; };
static bool bTell = false;
static Trip HomeFrom(Drive& D, Pt At, float Yaw, float WildFor, Dice& R) { // nobody after him: how long a decent driver takes, after some seconds of blind driving
	Trip Q; D.Getaway = EGetaway::Running; const auto Quit = [&] { if (D.Mine >= 0) { Auto& C = D.Cars[size_t(D.Mine)]; C.By = EDriver::None; C.bGhost = true; D.Mine = -1; } }; Quit(); const int I = D.AddCar(EAuto::Getaway, At, Yaw, EDriver::None); if (I < 0) { Q.End = At; return Q; } D.Getaway = EGetaway::Running; D.SeatIn(I); D.Heat = 0; D.Unseen = 99.f; Controls In; float Next = 0.f, Slow = 0.f, Fed = 0.f, Turn = 1.f; Pt Was = At, Here = At; // Fed: 20 s in the same place, so he backs out a good way, as anybody would
	for (float S = 0.f; S < WildFor + 300.f; S += Drive::H) { if (D.Mine < 0) { D.SeatIn(I); D.Getaway = EGetaway::Running; } Auto& C = D.Cars[size_t(D.Mine)]; D.Heat = 0; D.Unseen = 99.f; C.Health = std::max(C.Health, 0.5f);
		if (S < WildFor) { if (S >= Next) { Next = S + R.In(0.3f, 2.5f); In = {R.Unit() < 0.75f ? 1.f : -1.f, R.Unit() < 0.4f ? 0.f : R.In(-1.f, 1.f), R.Unit() < 0.1f, false}; } D.Wheel = In; } else { const float Gap = C.At.Dist(D.Hideout); D.Wheel = D.Pilot(C, D.Home, Gap < 14.f ? std::max(0.f, (Gap - 1.f) * 1.2f) : 15.f, 7.f, Drive::H); if (C.At.Dist(Here) > 9.f) { Here = C.At; Fed = 0.f; } else if ((Fed += Drive::H) > 20.f) { D.Wheel = {-1.f, Fed < 21.2f ? 0.f : Turn, false, false}; if (Fed > 23.5f) { Fed = 8.f; Turn = -Turn; } } Q.Way += Len(C.V) * Drive::H; Q.Time += Drive::H; Slow = Len(C.V) < 0.5f ? Slow + Drive::H : 0.f; Q.Still = std::max(Q.Still, Slow); }
		D.Step(); D.Cues.clear(); D.Meets.clear(); Was = D.Spot(); if (int(S / Drive::H) % 180 == 0 && D.Mine >= 0) { const Auto& B = D.Cars[size_t(D.Mine)]; const Auto* By = nullptr; float Near = 7.f; for (const Auto& O : D.Cars) if (&O != &B && !O.bGhost && O.At.Dist(B.At) < Near) { Near = O.At.Dist(B.At); By = &O; } char Line[260]; int N_ = std::snprintf(Line, sizeof Line, "%6.1f  %7.1f %6.1f turned %4.0f, %4.1f m/s, gas %4.1f steer %4.1f, wall %.1f m, stuck %.1f", D2(S), D2(B.At.X), D2(B.At.Y), D2(B.Yaw) * 57.3, D2(B.Speed()), D2(D.Wheel.Throttle), D2(D.Wheel.Steer), D2(D.Flat.At(B.At)), D2(B.Stuck)); if (By) std::snprintf(Line + N_, sizeof Line - size_t(N_), ", beside a car of kind %d driver %d at %.1f %.1f turned %.0f\n", int(By->Model), int(By->By), D2(By->At.X), D2(By->At.Y), D2(By->Yaw) * 57.3); else std::snprintf(Line + N_, sizeof Line - size_t(N_), "\n"); if (bTell) std::printf("%s", Line); Q.Log += Line; if (Q.Log.size() > 900) Q.Log.erase(0, Q.Log.find('\n') + 1); } if (S >= WildFor && D.Getaway == EGetaway::Delivered) { Q.bHome = true; break; } if (S < WildFor && D.Getaway == EGetaway::Delivered) D.Getaway = EGetaway::Running; }
	Q.End = Was; Quit(); return Q;
}
static void Drives(int N) {
	Room Rm; World W(Rm); auto Own = std::make_unique<Drive>(W, 11, EHardness::Normal); Drive& D = *Own; D.bDispatch = false; D.SetFoot({2.f, -2.f}, {0.f, -1.f}, 0.f, false, false); Dice R(41); for (int K = 0; K < 240; ++K) { D.Step(); D.Cues.clear(); }
	int Bad = 0, Tried = 0, Late = 0; float Slowest = 0.f, Still = 0.f; const auto Tell = [&](const char* What, Pt A, const Trip& Q) { ++Tried; if (Q.bHome) { Late += Q.Time > 150.f; if (Q.Time > 60.f) std::printf("  %s from %.1f %.1f took %.0f s for %.0f m\n", What, D2(A.X), D2(A.Y), D2(Q.Time), D2(Q.Way)); Slowest = std::max(Slowest, Q.Time); Still = std::max(Still, Q.Still); return; } if (++Bad < 12) std::printf("  %s from %.1f %.1f: not home, ends at %.1f %.1f after %.0f m\n", What, D2(A.X), D2(A.Y), D2(Q.End.X), D2(Q.End.Y), D2(Q.Way)); if (Bad < 4) std::printf("%s", Q.Log.c_str()); };
	std::vector<std::pair<Pt, float>> From; for (const auto& L : W.Lanes()) if (!L.bWalk && L.Kind != 1 && L.A.Dist(L.B) > 7.f) From.push_back({(L.A + L.B) * 0.5f, nr::YawOf(L.B - L.A)}); for (const auto& [A, Y] : From) Tell("a drive", A, HomeFrom(D, A, YawOfDrive(Heading(Y)), 0.f, R));
	std::printf("home from the middle of all %zu streets and alleys: %d of %d did not arrive, slowest %.0f s, longest stand %.0f s\n", From.size(), Bad, Tried, D2(Slowest), D2(Still)); T(Bad == 0); // stuck is not home after 300 s; over 150 s is a jam, and may only be rare
	std::printf("of these %d of %d took over 150 s in traffic\n", Late, Tried); T(Late * 50 <= Tried); Bad = Tried = 0; Slowest = Still = 0.f;
	for (int K = 0; K < N; ++K) { const auto& [A, Y] = From[size_t(R.Below(int(From.size())))]; Tell("a blind drive", A, HomeFrom(D, A, YawOfDrive(Heading(Y)), 40.f, R)); } std::printf("home after 40 s of blind driving: %d of %d did not arrive, slowest %.0f s, longest stand %.0f s\n", Bad, Tried, D2(Slowest), D2(Still)); T(Bad == 0);
	// both sides of the shop: the nearest way home, and what is left when any part of it is shut
	struct Side { const char* Name; Pt At; }; for (const Side& S : {Side{"street", jobmap::CarStreet}, Side{"alley", jobmap::CarAlley}}) { Flow F; F.Start(D.Map, D.Hideout); F.Finish(D.Map); const int K0 = D.Map.Of(S.At); const float Best = F.Far(K0); std::vector<Pt> P; int K = K0; while (true) { const int O = F.To(K); if (O < 0 || O == K) break; K = O; P.push_back(D.Map.Best[size_t(K)]); }
		float Long = 0.f, Most = 0.f; Pt Where; int None = 0; for (size_t I = 1; I < P.size(); ++I) Long += P[I].Dist(P[I - 1]); for (size_t I = 5; I + 8 < P.size(); I += 3) { std::vector<uint8_t> Old = D.Map.Shut; for (size_t G = 0; G < D.Map.Best.size(); ++G) if (D.Map.Best[G].Dist(P[I]) < 7.f) D.Map.Shut[G] = 1; Flow G; G.Start(D.Map, D.Hideout); G.Finish(D.Map); const float E = D.Map.Shut[size_t(K0)] ? 0.f : G.Far(K0); D.Map.Shut = Old; if (E > 1e6f) { ++None; Where = P[I]; } else if (E > Most) Most = E; }
		T(None == 0); std::printf("home from the %s: %.0f m; with any one place on it shut the way costs at most %.1f times as much%s", S.Name, D2(Long), D2(Most / Best), None ? "" : "\n"); if (None) std::printf(", but %d places are the only way, one at %.0f %.0f\n", None, D2(Where.X), D2(Where.Y)); }
	// into the hideout by each of its gates: the other one is shut
	int Not = 0, All = 0; for (const char* Gate : {"garage_door", "back_gate"}) if (const auto* G = W.Find(Gate)) { const std::vector<uint8_t> Old = D.Map.Shut; for (size_t K = 0; K < D.Map.Best.size(); ++K) if (D.Map.Best[K].Dist(G->At) < 4.5f) D.Map.Shut[K] = 1; D.Home.Start(D.Map, D.Hideout); D.Home.Finish(D.Map); float Time = 0.f; int Here = 0;
		for (int K = 0; K < 12; ++K) { const Pt A = K % 2 ? jobmap::CarStreet : jobmap::CarAlley; const Trip Q = HomeFrom(D, A, YawOfDrive(Pt{K % 4 < 2 ? 1.f : -1.f, 0.f}), 0.f, R); ++All; Here += Q.bHome; Time += Q.Time; if (!Q.bHome) { ++Not; std::printf("  %s shut: not home, ends at %.1f %.1f\n", Gate, D2(Q.End.X), D2(Q.End.Y)); } } std::printf("home with %s shut: %d of 12, %.0f s on average\n", Gate, Here, D2(Time / 12.f)); D.Map.Shut = Old; D.Home.Start(D.Map, D.Hideout); D.Home.Finish(D.Map); } T(Not == 0 && All > 0);
	// a car that ends up outside the town or in a house
	int Out = 0; const std::vector<Pt> L = Nowhere(W, R, 30); for (Pt P : L) { const int I = D.AddCar(EAuto::Getaway, {0.f, -10.f}, 0.f, EDriver::None); if (I < 0) continue; D.Getaway = EGetaway::None; D.SeatIn(I); Auto& C = D.Cars[size_t(I)]; C.At = C.Was = P; for (int F = 0; F < 60 * 12; ++F) { D.Wheel = {F % 400 < 260 ? 1.f : -1.f, 0.f, false, false}; D.Heat = 0; D.Step(); D.Cues.clear(); } const Auto& Q = D.Cars[size_t(I)]; if (!D.Fits(Q, Q.At, Q.Yaw, 0.12f) || Q.At.X < district::MinX || Q.At.X > district::MaxX || Q.At.Y < district::MinY || Q.At.Y > district::MaxY || W.Path(Street, Q.At).empty()) { if (++Out < 6) std::printf("  a car put to %.1f %.1f is lost at %.1f %.1f\n", D2(P.X), D2(P.Y), D2(Q.At.X), D2(Q.At.Y)); } D.Cars[size_t(I)].By = EDriver::None; D.Cars[size_t(I)].bGhost = true; D.Mine = -1; }
	T(Out == 0); std::printf("%zu cars put outside the town or into houses: %d stay lost\n", L.size(), Out);
}
int main(int C, char** V) {
	const std::string Do = C > 1 ? V[1] : "space";
	if (Do == "space") { Room R; World W(R); Reach(W); Pacing(W); Arrive(W); Pockets(W); Blind(W, C > 2 ? std::atoi(V[2]) : 150); Lost(40); }
	if (Do == "jobs") Jobs(C > 2 ? std::atoi(V[2]) : 2, C > 3 ? std::atoi(V[3]) : -1, C > 4 ? std::atoi(V[4]) : 1);
	if (Do == "drives") Drives(C > 2 ? std::atoi(V[2]) : 40);
	if (Do == "drive" && C > 4) { Room Rm; World W(Rm); auto D = std::make_unique<Drive>(W, 11, EHardness::Normal); D->bDispatch = false; D->SetFoot({2.f, -2.f}, {0.f, -1.f}, 0.f, false, false); Dice R(41); for (int K = 0; K < 240; ++K) { D->Step(); D->Cues.clear(); } bTell = true; T(HomeFrom(*D, {float(std::atof(V[2])), float(std::atof(V[3]))}, float(std::atof(V[4])) / 57.3f, 0.f, R).bHome); }
	if (Do == "trace" && C > 3) { Sum U; const int K = std::atoi(V[2]); Whole(Plans[K], K, uint32_t(std::atoi(V[3])), U, true); std::printf("home %d caught %d lost %d stuck %d\n", U.Home, U.Caught, U.Lost, U.Stuck); }
	if (Do == "list") for (const Plan& P : Plans) std::printf("%d %s\n", int(&P - Plans), P.Name);
	std::printf("routes: %d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0;
}
