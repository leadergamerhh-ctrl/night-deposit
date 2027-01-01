// The player for cinematic sequences (NRScenes.h).
#include "NRJob.h"
#include "NRScenes.h"
#include <cmath>
#include <cstdio>
#include <cstring>
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
using namespace nr;

// Every shot in the real town: the eye keeps free of walls and sees what it looks at. Returns how many shots of this sequence find a place, as bits.
struct Town { Heist H; World W; explicit Town(uint32_t Seed) : H(Seed, EHardness::Normal, {}), W(H.Map) {} };
static uint32_t Fits(const World& W, EScene E, const MarkFrame* F) {
	const auto Of = [&](EMark M) { return F[int(M)]; }; const auto Free = [&](const float* A, const float* B) { return W.Reach({A[0], A[1]}, A[2], {B[0], B[1]}, B[2]); }; const auto Room = [&](const float* A) { return W.Gap({A[0], A[1]}, A[2], 0.3f); };
	const ScenePlan& S = ScenePlans[int(E)]; uint32_t Good = 0; for (int K = 0; K < S.N; ++K) { const FilmSpot Q = FitShot(S.Shots[K], Of, Free, Room); if (!Q.bGood) continue; Good |= 1u << K;
		for (int I = 0; I <= 20; ++I) { float P[3]; for (int C = 0; C < 3; ++C) P[C] = Q.From[C] + (Q.End[C] - Q.From[C]) * float(I) / 20.f; T(W.Gap({P[0], P[1]}, P[2], 0.3f) > 0.1f && P[2] > 0.3f); } } // also between the five places FitShot looks at
	return Good;
}

int main() {
	for (uint32_t Seed = 1; Seed <= 8; ++Seed) { Town Q(Seed); World& W = Q.W; MarkFrame F[int(EMark::Count)]; F[int(EMark::Shop)] = {jobmap::FrontDoor.X, jobmap::FrontDoor.Y, 0.f, 3.1416f}; T(Fits(W, EScene::BigTarget, F) == 3u);
		F[int(EMark::Safe)] = {pawnshop::SafeStand.X - .05f, pawnshop::SafeStand.Y + .65f, 0.f, 3.1416f}; W.bSafeOpen = false; T(Fits(W, EScene::SafeOpens, F) == 3u); W.bSafeOpen = true; W.Settle(); T(Fits(W, EScene::SafeOpens, F) == 3u);
		const Pt Stops[2] = {{-12.5f, -8.2f}, {15.5f, -11.8f}}; for (int K = 0; K < 2; ++K) { const float Yaw = YawOf(K ? Pt{-1.f, 0.f} : Pt{1.f, 0.f}); F[int(EMark::Stop)] = {Stops[K].X, Stops[K].Y, 0.f, Yaw}; F[int(EMark::Squad)] = {Stops[K].X + (K ? 60.f : -60.f), Stops[K].Y, 0.f, Yaw}; T(Fits(W, EScene::FirstSquad, F) == 1u); }
		for (const bool bAlley : {true, false}) { const Pt At = bAlley ? jobmap::CarAlley : jobmap::CarStreet; const int Slot = W.Park(At, {-1.f, 0.f}, 0, 0); F[int(EMark::Car)] = {At.X, At.Y, 0.f, 1.5708f}; const uint32_t G = Fits(W, EScene::LastDoor, F); if (Seed == 1) std::printf("last door, %s: shots %u\n", bAlley ? "alley" : "street", G); T(G == 3u); W.Leave(Slot); }
		{ const auto* H = W.Find("hideout"); const float Yaw = YawOf(H->Face); F[int(EMark::Garage)] = {H->At.X, H->At.Y, 0.f, Yaw}; F[int(EMark::Car)] = F[int(EMark::Garage)]; const int Slot = W.Park(H->At, H->Face, 0, 1); const uint32_t G = Fits(W, EScene::HomeWithLoot, F); if (Seed == 1) std::printf("home: shots %u\n", G); T(G == 3u); T(Fits(W, EScene::HomeGrows, F) != 0u); W.Leave(Slot); }
		int Some = 0, Both = 0, All = 0; Dice R(Seed * 5); for (int K = 0; K < 4000 && All < 300; ++K) { const bool bIn = K % 2; const Pt P = bIn ? Pt{-3.5f + 7.f * R.Unit(), 0.5f + 10.f * R.Unit()} : Pt{-20.f + 40.f * R.Unit(), K % 4 ? -7.f + 6.f * R.Unit() : 12.f + 4.f * R.Unit()}; if (!W.Fits(P, 0.f, 1.15f)) continue; ++All; F[int(EMark::Me)] = {P.X, P.Y, W.Ground(P), 6.28f * R.Unit()}; const uint32_t G = Fits(W, EScene::MasksOn, F); Some += G != 0; Both += G == 3u; }
		if (Seed == 1) std::printf("masks on, %d places in the shop, the street and the alley: %d with both shots, %d with one at least\n", All, Both, Some); T(All == 300 && Some >= All * 95 / 100); }
	{ FilmQueue Q; FilmMoment M; T(Q.Step(1.f, M) == EScene::None); Q.Ask(EScene::MasksOn); M.bSeenNear = true; T(Q.Step(1.f, M) == EScene::None); M.bSeenNear = false; T(Q.Step(1.f, M) == EScene::MasksOn && Q.Step(1.f, M) == EScene::None); // it waits for a quiet moment
		Q.Ask(EScene::SafeOpens); M.HitAgo = 0.5f; for (int K = 0; K < 5; ++K) T(Q.Step(1.f, M) == EScene::None); M.HitAgo = 99.f; T(Q.Step(1.f, M) == EScene::None); // and is dropped after four seconds
		M.bHurt = true; Q.Ask(EScene::HomeWithLoot); T(Q.Step(0.1f, M) == EScene::HomeWithLoot); Q.Ask(EScene::LastDoor); T(Q.Step(0.1f, M) == EScene::None && Q.Next == EScene::None); Q.Ask(EScene::None); Q.Ask(EScene::Count); T(Q.Next == EScene::None); }
	{ FilmPlayer F; T(!F.Play(EScene::MasksOn, false, 3u)); T(F.Play(EScene::MasksOn, false, 1u)); T(F.Shot == 1); float S = 0.f; while (F.On() && S < 9.f) { F.Step(1.f / 60.f, false, false); S += 1.f / 60.f; } T(S < 3.f); T(!F.Play(EScene::MasksOn, true, 1u)); } // a shot without a place is left out
	for (int E = 1; E < int(EScene::Count); ++E) for (const bool bShort : {false, true}) { // plays to its end by itself, in the length it promises
		const EScene S = EScene(E); const float L = FilmPlayer::Length(S, bShort); T(bShort ? L >= 2.f && L <= 5.f : L >= 5.f && L <= 20.f); FilmPlayer F; T(F.Play(S, bShort)); T(!F.Play(S, bShort)); float Ran = 0.f, Left = 99.f; bool bFalls = true; while (F.On() && Ran < 60.f) { const SceneShow Q = F.Show(); bFalls &= Q.Left <= Left + 1e-3f; Left = Q.Left; T(Q.Blend >= 0.f && Q.Blend <= 1.f && Q.Along >= 0.f && Q.Along <= 1.f && int(Q.Id) == E); F.Step(1.f / 60.f, false, false); Ran += 1.f / 60.f; } T(bFalls); T(std::fabs(Ran - L - FilmPlayer::Out) < 0.1f); T(F.Show().Id == 0.f); }
	{ FilmPlayer F; F.Play(EScene::MasksOn, false); float S = 0.f; while (F.On() && S < 9.f) { F.Step(1.f / 60.f, S > 1.f, false); S += 1.f / 60.f; } T(S < 1.f + FilmPlayer::SkipFor + FilmPlayer::Out + 0.1f); } // one key, held
	{ FilmPlayer F; F.Play(EScene::MasksOn, false); float S = 0.f; while (F.On() && S < 9.f) { F.Step(1.f / 60.f, true, false); S += 1.f / 60.f; } T(S > 4.9f); } // the key that began it does not skip it
	{ FilmPlayer F; F.Play(EScene::FirstSquad, false); F.Step(1.f, false, false); F.Step(1.f / 60.f, false, true); T(!F.On()); } // never in a fight
	{ FilmPlayer F; T(!F.Play(EScene::None, false)); T(!F.Play(EScene::Count, false)); for (int K = 0; K < 200; ++K) F.Step(5.f, false, false); T(!F.On()); }
	std::printf("scene_tests: %d passed, %d failed\n", Pass, Fail); return Fail != 0;
}
