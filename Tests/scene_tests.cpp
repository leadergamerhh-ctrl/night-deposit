// The player for cinematic sequences (NRScenes.h).
#include "NRScenes.h"
#include <cmath>
#include <cstdio>
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
using namespace nr;

int main() {
	for (int E = 1; E < int(EScene::Count); ++E) for (const bool bShort : {false, true}) { // plays to its end by itself, in the length it promises
		const EScene S = EScene(E); const float L = FilmPlayer::Length(S, bShort); T(bShort ? L >= 2.f && L <= 5.f : L >= 5.f && L <= 20.f); FilmPlayer F; T(F.Play(S, bShort)); T(!F.Play(S, bShort)); float Ran = 0.f, Left = 99.f; bool bFalls = true; while (F.On() && Ran < 60.f) { const SceneShow Q = F.Show(); bFalls &= Q.Left <= Left + 1e-3f; Left = Q.Left; T(Q.Blend >= 0.f && Q.Blend <= 1.f && Q.Along >= 0.f && Q.Along <= 1.f && int(Q.Id) == E); F.Step(1.f / 60.f, false, false); Ran += 1.f / 60.f; } T(bFalls); T(std::fabs(Ran - L - FilmPlayer::Out) < 0.1f); T(F.Show().Id == 0.f); }
	{ FilmPlayer F; F.Play(EScene::MasksOn, false); float S = 0.f; while (F.On() && S < 9.f) { F.Step(1.f / 60.f, S > 1.f, false); S += 1.f / 60.f; } T(S < 1.f + FilmPlayer::SkipFor + FilmPlayer::Out + 0.1f); } // one key, held
	{ FilmPlayer F; F.Play(EScene::MasksOn, false); float S = 0.f; while (F.On() && S < 9.f) { F.Step(1.f / 60.f, true, false); S += 1.f / 60.f; } T(S > 4.9f); } // the key that began it does not skip it
	{ FilmPlayer F; F.Play(EScene::FirstSquad, false); F.Step(1.f, false, false); F.Step(1.f / 60.f, false, true); T(!F.On()); } // never in a fight
	{ FilmPlayer F; T(!F.Play(EScene::None, false)); T(!F.Play(EScene::Count, false)); for (int K = 0; K < 200; ++K) F.Step(5.f, false, false); T(!F.On()); }
	std::printf("scene_tests: %d passed, %d failed\n", Pass, Fail); return Fail != 0;
}
