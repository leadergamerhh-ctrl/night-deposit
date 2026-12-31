// Night Deposit core: the player for cinematic sequences. Which shots, how long, from where, and when they stop is here; light and looks are made in Unreal.
//   FilmPlayer F;  F.Play(EScene::MasksOn, bSeenBefore);  each picture: F.Step(Dt, bSkipKeyHeld, bDanger);  while (F.On()) show F.Show()
// A shot looks from one mark to another. A mark is a thing of the game (EMark), and the offset is in its own frame: right, ahead, up, in metres. So the real weather, masks, guns and cars are in the picture.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace nr {

enum class EScene : uint8_t { None, BigTarget, MasksOn, SafeOpens, FirstSquad, LastDoor, HomeWithLoot, Count }; // add at the end; the save file keeps them as bits
enum class EMark : uint8_t { Me, Shop, Safe, Car, Squad, Garage }; // the player, the shop's front door, the safe, the getaway car or the one he drives, the nearest police car, the garage door
struct SceneMark { EMark What; float Right, Ahead, Up; };
struct FilmShot { float For; SceneMark From, FromEnd, To; float Fov = 40.f; bool bShort = false; }; // the eye glides from From to FromEnd and looks at To. bShort: also in the short form
struct ScenePlan { const char* Name; const char* Words; FilmShot Shots[4]; int N; }; // Words: the subtitle, "" for none

constexpr ScenePlan ScenePlans[] = {
	{"none", "", {}, 0},
	{"big target", "Moreau's. Closed at eight, and the safe is as old as he is.", {{3.5f, {EMark::Shop, -7.f, 13.f, 1.5f}, {EMark::Shop, -4.f, 12.f, 1.6f}, {EMark::Shop, 0.f, 0.f, 3.f}, 42.f, true}, {4.5f, {EMark::Shop, 3.f, 5.f, 1.5f}, {EMark::Shop, 1.2f, 4.2f, 1.5f}, {EMark::Shop, 0.f, -3.f, 1.3f}, 38.f}}, 2},
	{"masks on", "", {{2.5f, {EMark::Me, 0.55f, 1.4f, 1.5f}, {EMark::Me, 0.35f, 1.2f, 1.55f}, {EMark::Me, 0.f, 0.f, 1.6f}, 36.f, true}, {2.5f, {EMark::Me, -1.6f, -2.6f, 1.7f}, {EMark::Me, -1.1f, -2.1f, 1.7f}, {EMark::Me, 0.f, 2.f, 1.5f}, 48.f}}, 2},
	{"safe opens", "", {{2.2f, {EMark::Safe, 0.6f, 1.5f, 1.2f}, {EMark::Safe, 0.5f, 1.3f, 1.2f}, {EMark::Safe, 0.f, 0.f, 0.9f}, 34.f, true}, {2.8f, {EMark::Safe, -0.9f, 1.9f, 1.5f}, {EMark::Safe, -0.6f, 1.6f, 1.4f}, {EMark::Safe, 0.f, 0.f, 0.8f}, 40.f}}, 2},
	{"first police car", "", {{5.f, {EMark::Squad, 2.6f, 5.5f, 0.6f}, {EMark::Squad, 2.2f, 4.5f, 0.7f}, {EMark::Squad, 0.f, 0.f, 1.f}, 44.f, true}}, 1},
	{"last car door", "", {{2.5f, {EMark::Car, 3.2f, -1.5f, 0.9f}, {EMark::Car, 2.8f, -1.f, 1.f}, {EMark::Car, 0.f, 0.f, 1.1f}, 40.f, true}, {2.5f, {EMark::Car, 0.8f, 5.5f, 0.6f}, {EMark::Car, 0.5f, 6.5f, 0.7f}, {EMark::Car, 0.f, 0.f, 1.f}, 40.f}}, 2},
	{"home with the loot", "", {{4.f, {EMark::Garage, 3.f, 5.f, 1.4f}, {EMark::Garage, 2.2f, 4.f, 1.5f}, {EMark::Garage, 0.f, 0.f, 1.2f}, 46.f, true}, {5.f, {EMark::Car, -2.4f, -3.8f, 1.6f}, {EMark::Car, -1.6f, -3.2f, 1.4f}, {EMark::Car, 0.f, -1.5f, 0.9f}, 42.f}}, 2}};
static_assert(sizeof(ScenePlans) / sizeof(ScenePlans[0]) == size_t(EScene::Count));

struct SceneShow { // for camera, light and screen
	float Id = 0.f, Shot = 0.f, Time = 0.f, Left = 0.f;                 // EScene, 0 none; which shot; seconds in this shot; seconds to the end of the whole
	float Along = 0.f, Blend = 0.f, Skip = 0.f, Short = 0.f;            // 0..1 of this shot; 0 the player's own eye to 1 the shot; 0..1 of the held key; 1 the short form
};

struct FilmPlayer {
	static constexpr float SkipFor = 0.6f, In = 0.35f, Out = 0.35f; // hold use so long to skip; the way from his eye into the shot and back, without a cut
	EScene Now = EScene::None; int Shot = 0; float Time = 0.f, Held = 0.f, Fade = 0.f; bool bShort = false, bEnding = false, bFresh = false;
	bool On() const { return Now != EScene::None; }
	static bool Has(const ScenePlan& S, int K, bool bShort_) { return K < S.N && (!bShort_ || S.Shots[size_t(K)].bShort); }
	static float Length(EScene E, bool bShort_) { const ScenePlan& S = ScenePlans[size_t(E)]; float L = 0.f; for (int K = 0; K < S.N; ++K) if (Has(S, K, bShort_)) L += S.Shots[size_t(K)].For; return L; }
	bool Play(EScene E, bool bSeenBefore) { if (On() || E == EScene::None || E >= EScene::Count) return false; *this = FilmPlayer(); Now = E; bShort = bSeenBefore; bFresh = true; return true; } // bFresh: the key is still down from play, it does not skip until it was let go
	void Stop() { if (On()) bEnding = true; }
	void Step(float Dt, bool bKey, bool bDanger) { // bDanger: somebody shoots at him, or he was hit. Then he has his eyes and hands back at once
		if (!On()) return; if (bDanger) { *this = FilmPlayer(); return; } if (!bKey) { bFresh = false; Held = 0.f; } else if (!bFresh) Held += Dt; if (Held >= SkipFor) bEnding = true;
		if (bEnding) { if ((Fade -= Dt / Out) <= 0.f) *this = FilmPlayer(); return; } Fade = std::min(1.f, Fade + Dt / In); const ScenePlan& S = ScenePlans[size_t(Now)]; Time += Dt;
		while (Time >= S.Shots[size_t(Shot)].For) { int Next = Shot + 1; while (Next < S.N && !Has(S, Next, bShort)) ++Next; if (Next >= S.N) { Time = S.Shots[size_t(Shot)].For; bEnding = true; return; } Time -= S.Shots[size_t(Shot)].For; Shot = Next; }
	}
	SceneShow Show() const {
		SceneShow Q; if (!On()) return Q; const ScenePlan& S = ScenePlans[size_t(Now)]; const float L = S.Shots[size_t(Shot)].For; Q.Id = float(int(Now)); Q.Shot = float(Shot); Q.Time = Time; Q.Along = Time / L; Q.Blend = Fade * Fade * (3.f - 2.f * Fade); Q.Skip = std::min(1.f, Held / SkipFor); Q.Short = bShort; Q.Left = L - Time; for (int K = Shot + 1; K < S.N; ++K) if (Has(S, K, bShort)) Q.Left += S.Shots[size_t(K)].For; return Q;
	}
};

} // namespace nr
