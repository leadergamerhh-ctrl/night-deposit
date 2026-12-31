// The street without a chase: does the traffic keep moving, do walkers get round a car that stands in their way, does a car that has caught on something get free, and does nothing vanish before his eyes?
// Usage: traffic_tests [worlds, 5] [minutes in each, 12]
#include "NRDrive.h"
#include <cstdio>
#include <cstdlib>
#include <map>
using namespace nr;
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

struct Town {
	Room Rm; World W; std::unique_ptr<Drive> D;
	Town(uint32_t Seed, bool bEmpty) : W(Rm), D(std::make_unique<Drive>(W, Seed, EHardness::Normal)) {
		if (bEmpty) { D->T.Traffic = D->T.People = D->T.Beat = 0; for (Auto& C : D->Cars) if (C.By == EDriver::Traffic) C.bGhost = true; for (Walker& P : D->People) P.bUsed = false; }
		D->SetFoot(D->Hideout, D->HideoutFace, 0.f, false, false);
	}
	void Step() { D->Step(); D->Cues.clear(); D->Meets.clear(); }
};

static void Round() { // a car stands across a crossing, straight and askew: whoever crosses goes round it and does not lean on it
	int Ways = 0, Over = 0; float Leant = 0.f, Slow = 0.f; Town X(1, true); Drive& D = *X.D; const int I = D.AddCar(EAuto::Maroon, {}, 0.f, EDriver::Traffic); D.People.resize(1);
	for (size_t K = 0; K < D.Paths.size(); K += 2) for (const float Askew : {0.f, 0.6f, -0.9f}) {
		const auto& Q = D.Paths[K]; if (!Q.bCross) continue; const Pt A = D.Corners[size_t(Q.A)].At, B = D.Corners[size_t(Q.B)].At, Way = Norm(B - A), M = Blend(A, B, 0.5f); const float Yaw = YawOf(LeftOf(Way)) + Askew; if (!D.Fits(D.Cars[size_t(I)], M, Yaw)) continue;
		Auto C = D.Cars[size_t(I)]; C.At = C.Was = M; C.Yaw = C.YawWas = Yaw; C.V = {}; C.Leg = -1; C.Halt = 1e6f; D.Cars[size_t(I)] = C; Walker P; P.Id = 9000 + int(K); P.At = P.Was = A; P.Way = int(K); P.From = Q.A; P.To = Q.B; P.Side = Askew; P.NextIdea = 1e6f; P.bUsed = true; D.People[0] = P; D.SetFoot(X.W.Nearest(A + Way * -14.f), Way, 0.f, false, false); // near enough that nobody is taken away as too far off
		++Ways; float S = 0.f, Lean = 0.f; bool bOver = false; for (; S < 40.f && !bOver; S += Drive::H) { X.Step(); const Walker& O = D.People[0]; Lean += Drive::Gap(D.Cars[size_t(I)], O.At) < 0.285f ? Drive::H : 0.f; bOver = Dot(O.At - A, Way) > A.Dist(B) - 1.2f && std::fabs(Cross(Way, O.At - A)) < 1.6f; }
		Over += bOver; Leant = std::max(Leant, Lean); Slow = std::max(Slow, S);
	}
	std::printf("a car across the crossing: %d of %d walkers got over, the slowest after %.0f s, leaning on it for %.1f s at most\n", Over, Ways, double(Slow), double(Leant)); T(Ways > 20); T(Over == Ways); T(Leant < 1.f); T(Slow < 25.f);
}

static void Caught() { // poses in which cars of the traffic stood for ever, between parked cars and the posts of the railway
	struct Pose { Pt At; float Deg; int Leg; float S, Off; }; const Pose Poses[] = {{{-64.47f, -12.78f}, 39.f, 7, 26.5f, 0.f}, {{-64.41f, -12.75f}, 40.f, 7, 26.4f, 0.f}, {{-64.75f, -12.9f}, 32.f, 7, 26.7f, 0.f}, {{27.23f, -8.8f}, 124.f, 9, 15.2f, 3.7f}, {{-66.45f, -8.58f}, 94.f, 7, 28.2f, 0.f}};
	for (const Pose& Q : Poses) for (uint32_t Seed = 1; Seed < 4; ++Seed) {
		Town X(Seed, true); Drive& D = *X.D; const int I = D.AddCar(EAuto::Sedan, Q.At, Q.Deg / 57.29578f, EDriver::Traffic); Auto& C = D.Cars[size_t(I)]; C.Leg = Q.Leg; C.S = Q.S; C.Off = C.OffTo = Q.Off; C.Dodge = Q.S + 9.f; C.NextLeg = D.Legs[size_t(Q.Leg)].Turn[0] >= 0 ? D.Legs[size_t(Q.Leg)].Turn[0] : std::max(D.Legs[size_t(Q.Leg)].Turn[1], D.Legs[size_t(Q.Leg)].Turn[2]);
		float S = 0.f; while (S < 40.f && C.At.Dist(Q.At) < 10.f) { X.Step(); S += Drive::H; } std::printf("caught at %.1f %.1f: ten metres on after %.0f s\n", double(Q.At.X), double(Q.At.Y), double(S)); T(S < 30.f);
	}
}

static void Flows(int Worlds, int Minutes) { // whole streets, he sits in his garage or walks about: nobody stands longer than a minute, nothing changes places before his eyes
	for (int Q = 0; Q < Worlds; ++Q) {
		static const uint32_t Seeds[] = {1010, 1026, 1024, 1028, 1002}; const uint32_t Seed = Seeds[Q % 5] + uint32_t(Q / 5) * 100u; const bool bWalks = Q % 5 == 4; Town X(Seed, false); Drive& D = *X.D; Dice R(Seed); Pt Me = bWalks ? X.W.Nearest({2.f, -2.f}) : D.Hideout; std::vector<Pt> Way; float Rest = 0.f, Most = 0.f, Speed = 0.f; Pt Where; int N = 0, Jumps = 0;
		struct Stand { Pt At; float For; }; std::map<int, Stand> Since; std::vector<std::pair<int, Pt>> Was(Drive::MostCars); const auto Seen = [&](Pt P) { return X.W.Sees(D.Me.At, 1.6f, P, 1.2f); };
		for (int F = 0; F < Minutes * 3600; ++F) {
			if (bWalks) { if (Way.empty() && (Rest -= Drive::H) < 0.f) { const auto& L = X.W.Places(); Way = X.W.Path(Me, L[size_t(R.Below(int(L.size())))].At); Rest = R.In(3.f, 20.f); } Pt Face{0.f, 1.f}; float Go = 0.f; if (!Way.empty()) { const Pt To = Way[0] - Me; const float L = Len(To); if (L < 0.06f) Way.erase(Way.begin()); else { Face = To * (1.f / L); Me = Me + Face * std::min(L, 3.5f * Drive::H); Go = 3.5f; } } D.SetFoot(Me, Face, Go, false, false); }
			X.Step();
			for (size_t K = 0; K < D.Cars.size(); ++K) { const Auto& C = D.Cars[K]; const int Id = C.bGhost ? 0 : C.Id; if (F && (Id != Was[K].first || (Id && C.At.Dist(Was[K].second) > 1.2f)) && ((Was[K].first && Seen(Was[K].second)) || (Id && Seen(C.At)))) ++Jumps; Was[K] = {Id, C.At}; }
			if (F % 30) continue; for (const Auto& C : D.Cars) { if (C.bGhost || C.By != EDriver::Traffic) { Since.erase(C.Id); continue; } auto& S = Since[C.Id]; Speed += C.Speed(); ++N; if (S.For <= 0.f || S.At.Dist(C.At) > 3.f) S = {C.At, 0.5f}; else S.For += 0.5f; const bool bHim = bWalks && C.BlockedBy == 2000; if (S.For > Most && !bHim) { Most = S.For; Where = C.At; } }
		}
		std::printf("town %u, %d minutes, he %s: the longest stand %.0f s at %.1f %.1f, mean speed %.1f m/s, %d taken away, %d changed places in his sight\n", Seed, Minutes, bWalks ? "walks about" : "stays in the garage", double(Most), double(Where.X), double(Where.Y), double(Speed / float(std::max(1, N))), D.Recycled, Jumps);
		T(Most <= 60.f); T(Speed > 4.f * float(N)); T(Jumps == 0);
	}
}
static void Left(int Worlds) { // he leaves a car in the road, straight or askew, and stays where he sees it: they go past where there is room, else they turn, and nobody vanishes before his eyes
	int N_ = 0, Long_ = 0, Jumps = 0; float Most = 0.f, Way = 0.f;
	for (int Q = 0; Q < Worlds; ++Q) {
		Town X(uint32_t(500 + Q), false); Drive& D = *X.D; Dice R(uint32_t(Q * 31 + 7)); for (int K = 0; K < 900; ++K) X.Step(); const auto& G = D.Legs[size_t(D.RoadLegs[size_t(Q) % D.RoadLegs.size()])]; const Pt A = G.P[0], Dir = Norm(G.P[size_t(G.N) - 1] - A), N = LeftOf(Dir); const float S = R.In(14.f, std::max(15.f, G.Long - 10.f)), Off = R.In(-0.4f, 1.8f), Yaw = YawOf(Dir) + (Q % 3 == 0 ? 0.f : Q % 3 == 1 ? R.In(-0.5f, 0.5f) : R.In(-1.6f, 1.6f)); const Pt At = A + Dir * S + N * Off;
		for (Auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.At.Dist(At) < 9.f) C.bGhost = true; Auto Try; Try.Model = EAuto(Q % 4 == 3 ? 5 : Q % 4); if (!D.Fits(Try, At, Yaw)) continue; D.AddCar(Try.Model, At, Yaw, EDriver::None); Pt Me = X.W.Nearest(At - N * 7.f);
		for (float Far = 7.f; Far < 20.f; Far += 1.f) { bool bOk = false; for (int K = 0; K < 16 && !bOk; ++K) { const Pt P = X.W.Nearest(At + Ahead(float(K) * 0.3927f) * Far); D.SetFoot(P, {0.f, 1.f}, 0.f, false, false); if (D.KindOf(P) != 0 && X.W.Sees(P, 1.6f, At, 1.2f)) { Me = P; bOk = true; } } if (bOk) break; }
		std::map<int, std::pair<Pt, float>> Since; std::vector<std::pair<int, Pt>> Was(Drive::MostCars); const auto Seen = [&](Pt P) { return X.W.Sees(Me, 1.6f, P, 1.2f); }; float Top = 0.f; ++N_;
		for (int F = 0; F < 7 * 3600; ++F) { D.SetFoot(Me, Norm(At - Me), 0.f, false, false); X.Step(); for (size_t K = 0; K < D.Cars.size(); ++K) { const Auto& C = D.Cars[K]; const int Id = C.bGhost ? 0 : C.Id; if (F && (Id != Was[K].first || (Id && C.At.Dist(Was[K].second) > 1.2f)) && ((Was[K].first && Seen(Was[K].second)) || (Id && Seen(C.At)))) ++Jumps; Was[K] = {Id, C.At}; }
			if (F % 60) continue; for (const Auto& C : D.Cars) { if (C.bGhost || C.By != EDriver::Traffic) { Since.erase(C.Id); continue; } Way += std::fabs(C.Speed()); auto& Z = Since[C.Id]; if (Z.second <= 0.f || Z.first.Dist(C.At) > 3.f) Z = {C.At, 1.f}; else Z.second += 1.f; Top = std::max(Top, Z.second); } }
		Most = std::max(Most, Top); Long_ += Top > 75.f;
	}
	std::printf("a car left in the road, %d times for seven minutes: the longest stand %.0f s, %d times over 75 s, %.0f km driven, %d changed places in his sight\n", N_, double(Most), Long_, double(Way / 1000.f), Jumps); T(N_ >= Worlds * 3 / 4); T(Long_ * 4 <= N_); T(Way / 1000.f > 18.f * float(N_)); T(Jumps == 0);
}
static void AtTheShop() { // his car stands in the lane in front of the shop, just behind the crossing: in these twelve towns the crossing used to lock up for minutes
	int Long_ = 0, Jumps = 0; float Most = 0.f;
	for (const int Q : {4, 10, 26, 32, 34, 35, 37, 40, 49, 52, 53, 56}) {
		Dice R(uint32_t(703001 * 31 + Q * 7)); Room Rm; World W(Rm); auto O = std::make_unique<Drive>(W, uint32_t(703001 + Q), EHardness::Normal); Drive& D = *O; const auto Step = [&] { D.Step(); D.Cues.clear(); D.Meets.clear(); }; D.SetFoot({2.f, -2.f}, {0.f, -1.f}, 0.f, false, false); for (int K = 0; K < 900; ++K) Step();
		const bool bNear = R.Unit() < 0.6f; const Pt At{R.In(-14.f, 16.f), bNear ? R.In(-8.6f, -7.8f) : R.In(-12.2f, -11.4f)}; const float Yaw = (bNear ? 1.5708f : -1.5708f) + R.In(-0.06f, 0.06f); Auto Try; Try.Model = EAuto(Q % 3); T(D.Fits(Try, At, Yaw));
		for (Auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.At.Dist(At) < 9.f) C.bGhost = true; T(D.AddCar(Try.Model, At, Yaw, EDriver::None) >= 0); const Pt Me = W.Nearest({R.In(-6.f, 8.f), -2.5f});
		std::map<int, std::pair<Pt, float>> Since; std::vector<std::pair<int, Pt>> Was(Drive::MostCars); const auto Seen = [&](Pt P) { return P.Dist(Me) < 120.f && W.Sees(Me, 1.6f, P, 1.2f); }; float Top = 0.f;
		for (int F = 0; F < 10 * 3600; ++F) { D.SetFoot(Me, Norm(At - Me), 0.f, false, false); Step(); for (size_t K = 0; K < D.Cars.size(); ++K) { const auto& C = D.Cars[K]; const int Id = C.bGhost ? 0 : C.Id; if (F && (Id != Was[K].first || (Id && C.At.Dist(Was[K].second) > 1.2f)) && ((Was[K].first && Seen(Was[K].second)) || (Id && Seen(C.At)))) ++Jumps; Was[K] = {Id, C.At}; }
			if (F % 60) continue; for (const Auto& C : D.Cars) { if (C.bGhost || C.By != EDriver::Traffic) { Since.erase(C.Id); continue; } auto& Z = Since[C.Id]; if (Z.second <= 0.f || Z.first.Dist(C.At) > 3.f) Z = {C.At, 1.f}; else Z.second += 1.f; Top = std::max(Top, Z.second); } }
		Most = std::max(Most, Top); Long_ += Top > 120.f;
	}
	std::printf("his car in the lane in front of the shop, 12 towns, ten minutes each: the longest stand %.0f s, %d times over two minutes, %d changed places in his sight\n", double(Most), Long_, Jumps); T(Long_ <= 1); T(Most < 300.f); T(Jumps == 0);
}
static void AfterTheHunt() { // the same place, and the police came for him first: once nobody is wanted the officers go back to their cars, and the cars go on patrol like everybody else
	int Long_ = 0, Out_ = 0, Law_ = 0, Came = 0, Jumps = 0; float Most = 0.f;
	for (int Q = 0; Q < 12; ++Q) {
		Dice R(uint32_t(5101 + Q * 7)); Room Rm; World W(Rm); auto O = std::make_unique<Drive>(W, uint32_t(9101 + Q), EHardness::Normal); Drive& D = *O; const auto Step = [&] { D.Step(); D.Cues.clear(); D.Meets.clear(); }; D.SetFoot({2.f, -2.f}, {0.f, -1.f}, 0.f, false, false); for (int K = 0; K < 900; ++K) Step();
		const Pt At{R.In(-12.f, -4.f), R.In(-8.7f, -7.9f)}; for (auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.At.Dist(At) < 9.f) C.bGhost = true; if (Q % 3) T(D.AddCar(EAuto::Sedan, At, 1.5708f, EDriver::None) >= 0); const Pt Me = W.Nearest({R.In(-6.f, 8.f), -2.5f});
		const float Hunted = R.In(9.f, 40.f); for (float S = 0.f; S < Hunted; S += Drive::H) { if (D.Getaway == EGetaway::Arrested) break; D.Heat = 2; D.Known = 1.f; D.Unseen = 0.f; D.LastSeen = Me; D.SetFoot(Me, Norm(At - Me), 0.f, true, false); Step(); }
		for (int K = 0; K < 140; ++K) { D.SetFoot(Me, Norm(At - Me), 0.f, false, false); Step(); } D.Release(); Came += D.Pursuers() > 0; std::map<int, std::pair<Pt, float>> Since; float Top = 0.f; std::vector<std::pair<int, Pt>> Was(Drive::MostCars); const auto Seen = [&](Pt P) { return P.Dist(Me) < 120.f && W.Sees(Me, 1.6f, P, 1.2f); };
		for (int F = 0; F < 10 * 3600; ++F) { D.SetFoot(Me, Norm(At - Me), 0.f, false, false); Step(); for (size_t K = 0; K < D.Cars.size(); ++K) { const auto& C = D.Cars[K]; const int Id = C.bGhost ? 0 : C.Id; if (F && (Id != Was[K].first || (Id && C.At.Dist(Was[K].second) > 1.2f)) && ((Was[K].first && Seen(Was[K].second)) || (Id && Seen(C.At)))) ++Jumps; Was[K] = {Id, C.At}; }
			if (F % 60) continue; for (const auto& C : D.Cars) { if (C.bGhost || C.By == EDriver::None || C.By == EDriver::Player) { Since.erase(C.Id); continue; } auto& Z = Since[C.Id]; if (Z.second <= 0.f || Z.first.Dist(C.At) > 3.f) Z = {C.At, 1.f}; else Z.second += 1.f; if (Z.second > Top) Top = Z.second; }
			if (F == 90 * 60) { for (const auto& C : D.Cars) Law_ += !C.bGhost && C.By == EDriver::Police && C.Health > 0.f; for (const auto& P : D.People) Out_ += P.bUsed && P.Police() && P.Want == EWant::Hunt; } }
		Most = std::max(Most, Top); Long_ += Top > 120.f;
	}
	std::printf("after a hunt in front of the shop, 12 towns, ten minutes each: police came %d times, after 90 s %d officers still on foot and %d cars not on patrol; the longest stand %.0f s, %d times over two minutes, %d changed places in his sight\n", Came, Out_, Law_, double(Most), Long_, Jumps); T(Came >= 9); T(Out_ == 0); T(Law_ == 0); T(Long_ <= 1); T(Most < 300.f); T(Jumps == 0);
}
static void HisCarWaits() { // seen on the PC: he robs the cafe, comes back, and the car he had left at the shop is gone
	int Kept = 0, Older = 0, Runs = 0; float Far = 0.f;
	for (int Q = 0; Q < 8; ++Q) {
		Room Rm; World W(Rm); auto O = std::make_unique<Drive>(W, uint32_t(7301 + Q), EHardness::Normal); Drive& D = *O; const auto Wait = [&](Pt At, Pt Face, float S) { for (float X = 0.f; X < S; X += Drive::H) { D.SetFoot(At, Face, 0.f, false, false); D.Step(); D.Cues.clear(); D.Meets.clear(); } };
		const auto Take = [&](Pt At) { const int I = D.AddCar(EAuto::Sedan, At, 1.5708f, EDriver::None); if (I < 0) return -1; const int Id = D.Cars[size_t(I)].Id; D.SetFoot(W.Nearest(At + Pt{0.f, 2.f}), {0.f, -1.f}, 0.f, false, false); D.SeatIn(I); for (int K = 0; K < 60; ++K) D.Step(); D.Leave(); return Id; };
		for (auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.At.Dist({-9.2f, -8.5f}) < 12.f) C.bGhost = true;
		const int First = Take({-9.2f, -8.5f}); if (First < 0 || D.HisCar != First) continue; ++Runs;
		const auto There = [&](int Id) { for (const auto& C : D.Cars) if (!C.bGhost && C.Id == Id) { Far = std::max(Far, C.At.Dist({-9.2f, -8.5f})); return true; } return false; };
		Wait(W.Nearest({36.f, 2.3f}), {0.f, 1.f}, 100.f); Wait(W.Nearest({60.f, -40.f}), {1.f, 0.f}, 100.f); Kept += There(First);
		for (auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.At.Dist({40.f, -8.5f}) < 12.f) C.bGhost = true;
		if (Take({40.f, -8.5f}) >= 0 && D.HisCar != First) { Wait(W.Nearest({60.f, -40.f}), {1.f, 0.f}, 100.f); Older += !There(First); }
	}
	std::printf("the car he drove last waits for him: %d of %d still there after 200 s far away, at most %.1f m moved; after he takes another one the old one goes in %d\n", Kept, Runs, double(Far), Older); T(Runs >= 6); T(Kept == Runs); T(Older > 0);
}
int main(int C, char** V) { if (C > 1 && V[1][0] == 'k') { HisCarWaits(); return 0; } if (C > 1 && V[1][0] == 'h') { AfterTheHunt(); return 0; }
	Round(); Caught(); Left(C > 1 ? std::atoi(V[1]) * 3 : 16); AtTheShop(); AfterTheHunt(); HisCarWaits(); Flows(C > 1 ? std::atoi(V[1]) : 5, C > 2 ? std::atoi(V[2]) : 12);
	std::printf("traffic_tests: %d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0;
}
