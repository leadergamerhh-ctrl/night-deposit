// Night Deposit core: the player for cinematic sequences. Which shots, how long, from where, and when they stop is here; light and looks are made in Unreal.
//   FilmPlayer F;  F.Play(EScene::MasksOn, bSeenBefore);  each picture: F.Step(Dt, bSkipKeyHeld, bDanger);  while (F.On()) show F.Show()
// When one may begin: FilmQueue. Something happens: Q.Ask(EScene::SafeOpens);  each picture: Q.Step(Dt, M) with what is going on around him (Moment) gives the sequence that may begin now, or None. What finds no quiet moment within a few seconds is dropped, never saved up.
// Where the eye may stand: FitShot. It turns the shot round its subject, draws it nearer or lifts it, until nothing stands between, and says when no place is good: then the shot is left out.
// A shot looks from one mark to another. A mark is a thing of the game (EMark), and the offset is in its own frame: right, ahead, up, in metres. So the real weather, masks, guns and cars are in the picture.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace nr {

enum class EScene : uint8_t { None, BigTarget, MasksOn, SafeOpens, FirstSquad, LastDoor, HomeWithLoot, HomeGrows, Count }; // add at the end; the save file keeps them as bits
enum class EMark : uint8_t { Me, Shop, Safe, Car, Squad, Garage, Stop, Count }; // the player, the shop's front door, the safe, the getaway car or the one he drives, the nearest police car, the garage where the car stands, the place where that police car will stand
struct SceneMark { EMark What; float Right, Ahead, Up; };
struct FilmShot { float For; SceneMark From, FromEnd, To; float Fov = 40.f; bool bShort = false; }; // the eye glides from From to FromEnd and looks at To. bShort: also in the short form
struct ScenePlan { const char* Name; const char* Words; FilmShot Shots[4]; int N; }; // Words: the subtitle, "" for none

constexpr ScenePlan ScenePlans[] = {
	{"none", "", {}, 0},
	{"big target", "Moreau's. Closed at eight, and the safe is as old as he is.", {{3.5f, {EMark::Shop, -7.f, 10.5f, 1.5f}, {EMark::Shop, -4.f, 9.5f, 1.6f}, {EMark::Shop, 0.f, 0.f, 3.f}, 42.f, true}, {4.5f, {EMark::Shop, 3.f, 5.f, 1.5f}, {EMark::Shop, 1.2f, 4.2f, 1.5f}, {EMark::Shop, 0.f, 0.f, 1.6f}, 38.f}}, 2},
	{"masks on", "", {{2.5f, {EMark::Me, 0.55f, 1.4f, 1.5f}, {EMark::Me, 0.35f, 1.2f, 1.55f}, {EMark::Me, 0.f, 0.f, 1.6f}, 36.f, true}, {2.5f, {EMark::Me, -1.6f, -2.6f, 1.7f}, {EMark::Me, -1.1f, -2.1f, 1.7f}, {EMark::Me, 0.f, 0.f, 1.5f}, 48.f}}, 2},
	{"safe opens", "", {{2.2f, {EMark::Safe, 0.6f, 1.5f, 1.2f}, {EMark::Safe, 0.5f, 1.3f, 1.2f}, {EMark::Safe, 0.f, 0.f, 0.9f}, 34.f, true}, {2.8f, {EMark::Safe, -0.9f, 1.9f, 1.5f}, {EMark::Safe, -0.6f, 1.6f, 1.4f}, {EMark::Safe, 0.f, 0.f, 0.8f}, 40.f}}, 2},
	{"first police car", "", {{5.f, {EMark::Stop, 2.4f, 6.4f, 0.75f}, {EMark::Stop, 2.f, 5.6f, 0.8f}, {EMark::Squad, 0.f, 0.f, 0.9f}, 40.f, true}}, 1},
	{"last car door", "", {{2.5f, {EMark::Car, 3.2f, -1.5f, 1.52f}, {EMark::Car, 2.8f, -1.f, 1.62f}, {EMark::Car, 0.f, 0.1f, 1.16f}, 40.f, true}, {2.5f, {EMark::Car, 0.8f, 5.5f, 1.35f}, {EMark::Car, 0.5f, 6.5f, 1.45f}, {EMark::Car, 0.f, 0.1f, 1.16f}, 40.f}}, 2},
	{"home with the loot", "", {{4.f, {EMark::Garage, 3.f, 5.f, 1.4f}, {EMark::Garage, 2.2f, 4.f, 1.5f}, {EMark::Garage, 0.f, 0.f, 1.2f}, 46.f, true}, {5.f, {EMark::Car, -2.4f, -3.8f, 1.6f}, {EMark::Car, -1.6f, -3.2f, 1.4f}, {EMark::Car, 0.f, -1.5f, 0.9f}, 42.f}}, 2},
	{"the garage grows", "", {{2.5f, {EMark::Garage, 3.f, 5.f, 1.4f}, {EMark::Garage, 2.2f, 4.f, 1.5f}, {EMark::Garage, 0.f, 0.f, 1.2f}, 46.f, true}, {3.5f, {EMark::Garage, -3.f, 5.f, 1.6f}, {EMark::Garage, -2.2f, 4.2f, 1.8f}, {EMark::Garage, 0.f, 0.f, 1.3f}, 50.f}}, 2}}; // the last one: first shots, HOME fits them to what is new
static_assert(sizeof(ScenePlans) / sizeof(ScenePlans[0]) == size_t(EScene::Count));

// ---- where a mark is, and a place for the eye ----
struct MarkFrame { float X = 0.f, Y = 0.f, Z = 0.f, Yaw = 0.f; // Yaw as in the rules: 0 looks along +y, left counts up
	void At(float Right, float Ahead, float Up, float* P) const { const float FX = -std::sin(Yaw), FY = std::cos(Yaw); P[0] = X + FX * Ahead + FY * Right; P[1] = Y + FY * Ahead - FX * Right; P[2] = Z + Up; } };
constexpr float MarkReach[] = {0.35f, 0.25f, 0.75f, 2.9f, 2.9f, 3.2f, 2.9f}; // so near to its middle the thing itself is in the way, and that is what we want to see
static_assert(sizeof(MarkReach) / sizeof(MarkReach[0]) == size_t(EMark::Count));
struct FilmSpot { float From[3]{}, End[3]{}; bool bGood = false; }; // the eye glides from From to End
constexpr float FilmRoom = 0.2f; // the eye keeps so far from everything
// FrameOf(EMark) gives its MarkFrame at this moment. Free(A, B): how far of the way from A to B nothing stands, 0..1. Room(P): metres to the nearest thing, at least up to FilmRoom. Both take three floats
template <class FrameT, class FreeT, class RoomT> FilmSpot FitShot(const FilmShot& Q, const FrameT& FrameOf, const FreeT& Free, const RoomT& Room) {
	const MarkFrame F = FrameOf(Q.From.What), G = FrameOf(Q.To.What); float To[3], Own[3], A[3], B[3]; F.At(0.f, 0.f, Q.To.Up, Own); G.At(Q.To.Right, Q.To.Ahead, Q.To.Up, To); F.At(Q.From.Right, Q.From.Ahead, Q.From.Up, A); F.At(Q.FromEnd.Right, Q.FromEnd.Ahead, Q.FromEnd.Up, B);
	const float Near = MarkReach[size_t(Q.From.What)]; const float* Sub = Q.From.What == EMark::Stop ? Own : To; FilmSpot Out;
	const auto Good = [&](const float* P, const float* E) { float Last[3]{}; for (int K = 0; K <= 4; ++K) { const float U = float(K) / 4.f; const float X[3] = {P[0] + (E[0] - P[0]) * U, P[1] + (E[1] - P[1]) * U, P[2] + (E[2] - P[2]) * U}; if (Room(X) < FilmRoom || (K && Free(Last, X) < 0.999f)) return false; const float L = std::hypot(Sub[0] - X[0], Sub[1] - X[1], Sub[2] - X[2]); if (L < 0.6f || Free(X, Sub) * L < L - Near) return false; std::copy(X, X + 3, Last); } return true; };
	constexpr float Turns[] = {0.f, 0.3f, -0.3f, 0.65f, -0.65f, 1.05f, -1.05f, 1.5f, -1.5f, 2.f, -2.f, 2.6f, -2.6f, 3.14f}, Sizes[] = {1.f, 0.8f, 0.62f}, Lifts[] = {0.f, 0.45f};
	for (const float Lift : Lifts) for (const float Size : Sizes) for (const float Turn : Turns) { const float C = std::cos(Turn) * Size, S = std::sin(Turn) * Size; const auto Set = [&](const float* P, float* R) { const float DX = P[0] - Sub[0], DY = P[1] - Sub[1]; R[0] = Sub[0] + DX * C - DY * S; R[1] = Sub[1] + DX * S + DY * C; R[2] = P[2] + Lift; }; Set(A, Out.From); Set(B, Out.End); if (Good(Out.From, Out.End)) { Out.bGood = true; return Out; } }
	return Out;
}

// ---- when one may begin ----
struct FilmMoment { // what is going on around him
	bool bFoot = true, bNight = true, bWanted = false, bSuspicious = false, bSeenNear = false, bHurt = false; float HitAgo = 99.f; // bFoot: not in a car. bWanted: police are after him in the streets. bSuspicious: in a quiet job somebody has noticed something. bSeenNear: an officer sees him within 25 m. bHurt: he lies on the ground, is under arrest or bleeds. HitAgo: seconds since a shot hit or just missed him
	static constexpr float Near = 25.f;
	bool Calm(EScene E) const {
		switch (E) {
			case EScene::BigTarget: return bFoot && bNight && !bWanted && !bHurt && HitAgo > 3.f;
			case EScene::MasksOn: return bFoot && !bSuspicious && !bSeenNear && !bHurt && HitAgo > 3.f;
			case EScene::SafeOpens: case EScene::FirstSquad: return !bSuspicious && !bSeenNear && !bHurt && HitAgo > 3.f;
			case EScene::LastDoor: return !bHurt && HitAgo > 1.f;
			case EScene::HomeWithLoot: return true;
			case EScene::HomeGrows: return bFoot && !bWanted && !bHurt;
			default: return false;
		}
	}
};
struct FilmQueue {
	EScene Next = EScene::None; float Left = 0.f;
	static float Waits(EScene E) { return E == EScene::LastDoor || E == EScene::HomeWithLoot || E == EScene::BigTarget ? 0.f : E == EScene::FirstSquad ? 2.f : 4.f; } // these belong to one instant. The police car takes five seconds to arrive
	void Ask(EScene E) { if (E > EScene::None && E < EScene::Count && (Next == EScene::None || E > Next)) { Next = E; Left = Waits(E); } } // two at once: the later step of the night
	EScene Step(float Dt, const FilmMoment& M) { if (Next == EScene::None) return Next; if (M.Calm(Next)) { const EScene E = Next; Next = EScene::None; return E; } if ((Left -= Dt) <= 0.f) Next = EScene::None; return EScene::None; }
};

struct SceneShow { // for camera, light and screen
	float Id = 0.f, Shot = 0.f, Time = 0.f, Left = 0.f;                 // EScene, 0 none; which shot; seconds in this shot; seconds to the end of the whole
	float Along = 0.f, Blend = 0.f, Skip = 0.f, Short = 0.f;            // 0..1 of this shot; 0 the player's own eye to 1 the shot; 0..1 of the held key; 1 the short form
};

// How often: 0 never, 1 only the first time, 2 every time, from the second on the short form. Moreau's from the street comes back only when the shop has changed.
struct FilmPlayer {
	static constexpr float SkipFor = 0.6f, In = 0.35f, Out = 0.35f; // hold use so long to skip; the way from his eye into the shot and back, without a cut
	EScene Now = EScene::None; int Shot = 0; float Time = 0.f, Held = 0.f, Fade = 0.f; bool bShort = false, bEnding = false, bFresh = false; uint32_t Out_ = 0; // Out_: shots left out, because the eye finds no place
	bool On() const { return Now != EScene::None; }
	static bool Has(const ScenePlan& S, int K, bool bShort_) { return K < S.N && (!bShort_ || S.Shots[size_t(K)].bShort); }
	static float Length(EScene E, bool bShort_) { const ScenePlan& S = ScenePlans[size_t(E)]; float L = 0.f; for (int K = 0; K < S.N; ++K) if (Has(S, K, bShort_)) L += S.Shots[size_t(K)].For; return L; }
	bool Runs(const ScenePlan& S, int K) const { return Has(S, K, bShort) && !((Out_ >> K) & 1u); }
	bool Play(EScene E, bool bSeenBefore, uint32_t Without = 0) { if (On() || E == EScene::None || E >= EScene::Count) return false; FilmPlayer Q; Q.Now = E; Q.bShort = bSeenBefore; Q.bFresh = true; Q.Out_ = Without; const ScenePlan& S = ScenePlans[size_t(E)]; while (Q.Shot < S.N && !Q.Runs(S, Q.Shot)) ++Q.Shot; if (Q.Shot >= S.N) return false; *this = Q; return true; } // Without: bits of shots to leave out. False when nothing is left to see. bFresh: the key is still down from play, it does not skip until it was let go
	void Stop() { if (On()) bEnding = true; }
	void Step(float Dt, bool bKey, bool bDanger) { // bDanger: somebody shoots at him, or he was hit. Then he has his eyes and hands back at once
		if (!On()) return; if (bDanger) { *this = FilmPlayer(); return; } if (!bKey) { bFresh = false; Held = 0.f; } else if (!bFresh) Held += Dt; if (Held >= SkipFor) bEnding = true;
		if (bEnding) { if ((Fade -= Dt / Out) <= 0.f) *this = FilmPlayer(); return; } Fade = std::min(1.f, Fade + Dt / In); const ScenePlan& S = ScenePlans[size_t(Now)]; Time += Dt;
		while (Time >= S.Shots[size_t(Shot)].For) { int Next = Shot + 1; while (Next < S.N && !Runs(S, Next)) ++Next; if (Next >= S.N) { Time = S.Shots[size_t(Shot)].For; bEnding = true; return; } Time -= S.Shots[size_t(Shot)].For; Shot = Next; }
	}
	SceneShow Show() const {
		SceneShow Q; if (!On()) return Q; const ScenePlan& S = ScenePlans[size_t(Now)]; const float L = S.Shots[size_t(Shot)].For; Q.Id = float(int(Now)); Q.Shot = float(Shot); Q.Time = Time; Q.Along = Time / L; Q.Blend = Fade * Fade * (3.f - 2.f * Fade); Q.Skip = std::min(1.f, Held / SkipFor); Q.Short = bShort; Q.Left = L - Time; for (int K = Shot + 1; K < S.N; ++K) if (Runs(S, K)) Q.Left += S.Shots[size_t(K)].For; return Q;
	}
};

} // namespace nr
