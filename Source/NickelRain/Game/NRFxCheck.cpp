// Proves the effects without Unreal. Unreal reads this file too, but finds nothing in it: NR_FX_CHECK is only set here. From the project folder:
//   g++ -std=c++20 -O2 -Wall -Wextra -Wno-misleading-indentation -DNR_FX_CHECK -ISource/NickelRain -ISource/NickelRain/Core Source/NickelRain/Game/NRFxCheck.cpp -o fx_check && ./fx_check
// Against the rules of phase 3: put a folder with its Core before the two -I, as Tests/game_check.cpp says.
#ifdef NR_FX_CHECK
#include "Game/NRFxSums.h"
#include <cstdio>
#include <memory>
using namespace nrfx;
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; if (Fail < 30) std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
static uint32_t Seed = 5; static float U(float A, float B) { Seed = Seed * 1664525u + 1013904223u; return A + float(Seed >> 8) / 16777216.f * (B - A); }
static bool Fine(float V) { return std::isfinite(V) && std::fabs(V) < 5000.f; }
static void Whole(const Fx& F) { int Bad = 0, N = 0; Card C; for (const Puff& P : F.Puffs) if (P.T > 0.f) { ++N; Bad += !(Fine(P.X) && Fine(P.Y) && Fine(P.Z) && P.Z > -3.f && P.Cell < 16); if (Fx::Draw(P, {0.f, -10.f, 1.6f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, C)) Bad += !(Fine(C.At.X) && std::fabs(C.N.Length() - 1.f) < .01f && std::fabs(C.Up.Length() - 1.f) < .01f && std::fabs(C.N.Dot(C.Up)) < .01f && C.A >= 0.f && C.A <= 1.01f && C.Wide > 0.f && C.Wide < 8.f && C.High < 5.f); } T(!Bad); T(N <= F.Cap); for (const Loose& L : F.Chip) Bad += !(Fine(L.P.X) && Fine(L.P.Z)); for (const Loose& L : F.Brass) Bad += !Fine(L.P.Z); T(!Bad); }

int main() {
	const std::vector<nrg::Person> Nobody; auto Flow_ = std::make_unique<nrg::Flow>(); const nrg::Flow& Game = *Flow_;
	for (const bool bGray : {false, true}) {
		nrg::Run R; nrg::Memory City; nrg::Plan Pl; Pl.Seed = 3; Pl.bGray = bGray; R.Begin(Pl, City); nrg::State S = R.Shown(); nrg::Sees V; nrg::Options O; std::vector<nrg::Event> E; const nr::World& W = *R.Town(); auto X = std::make_unique<Fx>(); X->Hits.Town = &W; X->Hits.bGray = bGray;
		// the rules let a shot fly until something stops it: does the picture know what stands there?
		int Asked = 0, Found = 0, Close = 0, Marked = 0, Kinds[6] = {}; struct Room { const char* Name; float X0, Y0, X1, Y1; int N, F; } Rooms[2] = {{"shop", -3.9f, .4f, 3.9f, 10.6f, 0, 0}, {"street", -60.f, -40.f, 60.f, 40.f, 0, 0}};
		for (int I = 0; I < 60000; ++I) { Room& Q = Rooms[bGray ? 1 : I & 1]; const nr::Pt A{bGray ? U(31.f, 110.f) : U(Q.X0, Q.X1), bGray ? U(23.f, 59.f) : U(Q.Y0, Q.Y1)}; if (!W.Free(A)) continue; const float Yaw = U(-3.14f, 3.14f), Pitch = U(-.25f, .2f), Z = W.Ground(A) + 1.5f; const P3 From{A.X, A.Y, Z}, Dir{-std::sin(Yaw) * std::cos(Pitch), std::cos(Yaw) * std::cos(Pitch), std::sin(Pitch)}, End = From + Dir * 40.f; const float K = W.Reach(A, Z, {End.X, End.Y}, End.Z); if (K > .98f || K * 40.f < .3f) continue; ++Asked; ++Q.N; const Touch H = X->Hits.Ray(From, Dir, K * 40.f + 1.2f); if (H.bHit && H.T > K * 40.f - .8f) { ++Found; ++Q.F; Close += std::fabs(H.T - K * 40.f) < .3f; Marked += H.bMark; ++Kinds[int(H.Kind)]; T(std::fabs(H.N.Length() - 1.f) < .001f && H.N.Dot(Dir) < .001f); } }
		std::printf("%s: %d shots stopped by the rules, the picture knows the surface of %.1f %% (shop %.1f, outside %.1f), within 30 cm %.1f %%, with a mark %.1f %%. Plaster %d stone %d wood %d metal %d cloth %d glass %d\n", bGray ? "test room" : "town", Asked, 100. * Found / Asked, 100. * Rooms[0].F / std::max(1, Rooms[0].N), 100. * Rooms[1].F / std::max(1, Rooms[1].N), 100. * Close / Asked, 100. * Marked / Asked, Kinds[0], Kinds[1], Kinds[2], Kinds[3], Kinds[4], Kinds[5]); T(Asked > 5000 && Found > Asked * (bGray ? .9 : .8));
		// everything that can happen, thrown together for five minutes
		Lent L; L.Muzzle = [&](P3& P) { P = {S.X + .1f, S.Y + .5f, 1.5f}; return true; }; L.Port = [&](P3& P) { P = {S.X + .1f, S.Y + .2f, 1.5f}; return true; }; L.Head = [&](int, P3& P) { P = {S.X + 2.f, S.Y, 1.6f}; return true; }; int Most = 0; X->Clear();
		for (int F = 0; F < 18000; ++F) { E.clear(); O.Quality = F / 6000; O.bFlash = F % 4000 < 2000; V.Eye.X = S.X; V.Eye.Y = S.Y; V.Eye.Yaw = float(F) * .01f; V.Mode = nrg::EEye::Foot;
			if (F % 5 == 0) for (int K = 0, N = F % 15 ? 1 : 8; K < N; ++K) { nrg::Event Q; Q.From = nrg::EFrom::Job; Q.What = int(nr::EJobCue::Shot); Q.Who = F % 10 ? 0 : 201; Q.X = S.X; Q.Y = S.Y; Q.Z = 1.5f; Q.ToX = S.X + U(-9.f, 9.f); Q.ToY = S.Y + U(-9.f, 9.f); Q.ToZ = U(0.f, 3.f); Q.Value = float(F / 5 % 4); Q.bFirst = !K; E.push_back(Q); Q.What = int(nr::EJobCue::HitWall); Q.X = Q.ToX; Q.Y = Q.ToY; Q.Z = Q.ToZ; E.push_back(Q); }
			if (F % 40 == 0) { nrg::Event Q; Q.From = F % 80 ? nrg::EFrom::Job : nrg::EFrom::Drive; Q.What = F / 40 % int(F % 80 ? int(nr::EJobCue::Count) : int(nr::EDriveCue::Count)); Q.X = S.X + 2.f; Q.Y = S.Y + 2.f; Q.Z = 1.4f; Q.Value = 8.f; Q.bMine = true; E.push_back(Q); Q.From = nrg::EFrom::Own; Q.What = int(nrg::EOwn::StepOther); E.push_back(Q); }
			S.Things.clear(); for (int K = 0; K < 15; ++K) S.Things.push_back({K, nr::EThing(K), S.X + float(K) * .3f, S.Y, 1.f, 1.f, float(F / 100 % 5)}); S.Cars.clear(); for (int K = 0; K < 6; ++K) { nrg::CarPic C; C.Id = K; C.X = S.X + 5.f; C.Y = S.Y + float(K) * 3.f; C.VX = float(K) * 3.f; C.Slip = float(K) * .2f; C.By = nr::EDriver::Traffic; C.Flags = K << 2; C.Tip = K == 5 ? 1.4f : 0.f; C.Health = .1f * float(K); S.Cars.push_back(C); }
			X->Show({S, R, E, V, O, Game, 1 / 60.f, F % 700 < 40 ? .004f : 1 / 60.f, F % 900 < 9, Nobody}, L); int N = 0; for (const Puff& P : X->Puffs) N += P.T > 0.f; Most = std::max(Most, N); if (F % 50 == 0) Whole(*X); }
		std::printf("  five minutes of everything: at most %d puffs at once, %d marks made, %d of them kept\n", Most, X->Holed, std::min(X->Holed, int(Marks))); T(Most > 200 && Most <= Caps[2] && X->Holed > 300);
		O.Quality = 0; E.clear(); S.Things.clear(); S.Cars.clear(); S.Rain = 0.f; for (int F = 0; F < 1200; ++F) X->Show({S, R, E, V, O, Game, 1 / 60.f, 1 / 60.f, false, Nobody}, L); int Left = 0; for (const Puff& P : X->Puffs) Left += P.T > 0.f; for (const Loose& Q : X->Brass) Left += Q.T > 0.f; for (const Flash& Q : X->Glows) Left += Q.T > 0.f; T(!Left); X->Clear(); T(X->Holed == 0); }
	Fx F; for (const char* K : {"Glass", "Sparks", "Spark", "Chips", "Dust", "Smoke", "Steam", "Splash", "Wound", "Flash", "ToolSmoke", "ToolGas", "SleepGas", "ToolLands", "Rattle", "Tick", "Fuse", "SmokeLater"}) T(F.Burst(K, {0.f, 0.f, 1.f}, {0.f, 0.f, 1.f}, 1.f)); T(!F.Burst("Nonsense", {}, {}, 1.f));
	std::printf("EFFECTS %s: %d right, %d wrong\n", Fail ? "FAIL" : "PASS", Pass, Fail); return Fail ? 1 : 0; }
#endif
