// The effects without Unreal in them: what flies, burns, falls and stays on the wall, and what a bullet touches. NRFx.cpp only draws it. Tests: Game/NRFxCheck.cpp.
// The sums are those of Web/src/fx.js, with what job.js and drive.js ask of it. Frame of the rules: metres, x east, y north, z up.
#pragma once
#include "Game/NRGameFlow.h"
#include "Game/NRShopBoxes.h"
#include <array>
#include <functional>
#include <vector>

namespace nrfx {

struct P3 { float X = 0.f, Y = 0.f, Z = 0.f; P3 operator+(const P3& O) const { return {X + O.X, Y + O.Y, Z + O.Z}; } P3 operator-(const P3& O) const { return {X - O.X, Y - O.Y, Z - O.Z}; } P3 operator*(float K) const { return {X * K, Y * K, Z * K}; } float Dot(const P3& O) const { return X * O.X + Y * O.Y + Z * O.Z; } P3 Cross(const P3& O) const { return {Y * O.Z - Z * O.Y, Z * O.X - X * O.Z, X * O.Y - Y * O.X}; } float Length() const { return std::sqrt(Dot(*this)); } P3 Unit() const { const float L = Length(); return L > 1e-6f ? *this * (1.f / L) : P3{0.f, 0.f, 1.f}; } };
struct Tint { float R = .5f, G = .5f, B = .5f; };

struct Touch { bool bHit = false, bMark = false; float T = 0.f; P3 At, N; EStuff Kind = EStuff::Stone; };

// ---- what a bullet touches: the boxes of the rules outside, the models of the shop inside, the ground, cars ----
class Walls {
public:
	bool bGray = false; const nr::World* Town = nullptr;
	Touch Ray(const P3& From, const P3& Dir, float Max) const {
		Touch H; H.T = Max; const P3 To = From + Dir * Max; const auto InShop = [](const P3& P) { return std::fabs(P.X) < 4.7f && P.Y > -.6f && P.Y < 11.6f && P.Z < 4.7f; }; const bool bShop = !bGray && (InShop(From) || InShop(To) || InShop((From + To) * .5f));
		if (bGray) for (const auto& B : nr::graymap::Boxes) Box(H, From, Dir, B); else for (const auto& B : nr::district::Boxes) Box(H, From, Dir, B);
		Touch Pane; Pane.T = Max; // behind a pane the shot may go on: the glass only answers when nothing solid does
		if (bShop) for (const ShopBox& B : Shop) {
			const float A = B.Yaw * .01745329f, C = std::cos(A), S = std::sin(A), MX = (B.X0 + B.X1) * .5f, MY = (B.Y0 + B.Y1) * .5f; Slab(B.Kind == EStuff::Glass ? Pane : H, From, Dir, B.X + MX * C - MY * S, B.Y + MX * S + MY * C, C, S, (B.X1 - B.X0) * .5f, (B.Y1 - B.Y0) * .5f, B.Z0, B.Z1, B.Kind, B.bFlat && B.Kind != EStuff::Glass); } // no crack on a pane: the town breaks it, and the crack would hang in the air
		if (Dir.Z < -1e-4f && Town) { float G = Town->Ground({To.X, To.Y}), T = (G - From.Z) / Dir.Z; if (T > 0.f) { const float G2 = Town->Ground({From.X + Dir.X * T, From.Y + Dir.Y * T}); T = (G2 - From.Z) / Dir.Z; const P3 P = From + Dir * T; if (T > .01f && T < H.T && !(!bGray && std::fabs(P.X) < 4.2f && P.Y > 0.f && P.Y < 11.f)) { H.bHit = H.bMark = true; H.T = T; H.N = {0.f, 0.f, 1.f}; H.Kind = EStuff::Stone; } } }
		if (!H.bHit && Pane.bHit) H = Pane; H.At = From + Dir * H.T; return H;
	}
private:
	template <class B_> static void Box(Touch& H, const P3& O, const P3& D, const B_& B) { if (B.Kind == 3 || B.Kind == 5) return; const float A = B.Yaw * .01745329f; Slab(H, O, D, B.X, B.Y, std::cos(A), std::sin(A), B.HX, B.HY, B.Z0, B.Z1, B.Kind == 2 ? EStuff::Metal : B.Kind == 1 ? EStuff::Wood : EStuff::Stone, true); } // 3: shop windows, 5: a ramp
	static void Slab(Touch& H, const P3& O, const P3& D, float X, float Y, float C, float S, float HX, float HY, float Z0, float Z1, EStuff Kind, bool bFlat) {
		const float RX = O.X - X, RY = O.Y - Y, P[3] = {RX * C + RY * S, -RX * S + RY * C, O.Z}, V[3] = {D.X * C + D.Y * S, -D.X * S + D.Y * C, D.Z}, Lo[3] = {-HX, -HY, Z0}, Hi[3] = {HX, HY, Z1}; float T0 = .001f, T1 = H.T, Sign = 1.f; int Axis = -1;
		for (int K = 0; K < 3; ++K) { if (std::fabs(V[K]) < 1e-9f) { if (P[K] < Lo[K] || P[K] > Hi[K]) return; continue; } float Q = (Lo[K] - P[K]) / V[K], R = (Hi[K] - P[K]) / V[K], W = -1.f; if (Q > R) { std::swap(Q, R); W = 1.f; } if (Q > T0) { T0 = Q; Axis = K; Sign = W; } T1 = std::min(T1, R); if (T1 < T0) return; }
		if (Axis < 0 || T0 >= H.T) return; // begins inside it: as a rule somebody's own cover, which the rules have dealt with
		H.bHit = true; H.bMark = bFlat; H.T = T0; H.Kind = Kind; H.N = Axis == 2 ? P3{0.f, 0.f, Sign} : Axis == 1 ? P3{-S * Sign, C * Sign, 0.f} : P3{C * Sign, S * Sign, 0.f};
	}
};

// ---- pools ----
enum class ECard : uint8_t { Smoke, Spark, Glow, Drop, Star }; // smoke and drops are lit by the lamps, the others shine by themselves
struct Puff { ECard Kind = ECard::Smoke; uint8_t Cell = 0; float X = 0.f, Y = 0.f, Z = 0.f, VX = 0.f, VY = 0.f, VZ = 0.f, T = 0.f, Life = 1.f, Size = 0.f, Grow = 0.f, G = 0.f, Drag = 1.f, A = 1.f, Spin = 0.f, Turn = 0.f, Len = 0.f, Delay = 0.f, Fix = 0.f, Floor = -99.f; Tint C; };
struct Loose { float T = 0.f, Floor = 0.f, Yaw = 0.f, Pitch = 0.f, Roll = 0.f, WY = 0.f, WP = 0.f, WR = 0.f, SX = 1.f, SY = 1.f, SZ = 1.f; P3 P, V; Tint C; bool bRest = true, bLands = false; }; // turns in radians
struct Mark { P3 P, N; float Size = 0.f, Spin = 0.f; uint8_t Cell = 0; };
struct Flash { P3 P; Tint C; float T = 0.f, Life = .1f, Reach = 5.f; float Now() const { return T > 0.f ? T / Life : 0.f; } };
struct Card { P3 At, N, Up; float Wide = 0.f, High = 0.f, A = 0.f; Tint C; uint8_t Cell = 0; ECard Kind = ECard::Smoke; }; // one picture to draw: N looks to the eye
struct Smoky { float Spread = .1f, Speed = .4f, Push = 1.f, Rise = .25f, Grow = 1.6f, A = .28f, Delay = 0.f; Tint C; P3 Dir; bool bDir = false; };
struct Sparky { float Wide = .7f, Speed = 7.f, Life = 1.f, Size = .004f; Tint C{9.f, 4.6f, 1.5f}; };

constexpr int Brasses = 48, Hulls = 16, Chips = 160, Shards = 160, Marks = 220, Lights = 6; constexpr int Caps[3] = {300, 600, 900}; constexpr float Shares[3] = {.5f, 1.f, 1.4f}; // by Opt.Quality
constexpr float Big[] = {1.f, 1.5f, .75f, 1.35f, .65f, 1.05f, 1.7f, 1.05f}, Bite[] = {1.f, .55f, .7f, 1.6f, .75f, 1.05f, .6f, 1.1f}, LateShell[] = {-1.f, .16f, 0.f, .24f, 0.f, 0.f, -1.f, 0.f}; // by nr::EGun: size of the flash, how hard a bullet lands, when the case leaves (never, for the revolver and the gun that breaks open)
static_assert(std::size(Big) == size_t(nr::EGun::Count) && std::size(Bite) == std::size(Big) && std::size(LateShell) == std::size(Big));

struct Lent { // what the other parts know better, asked anew in every picture
	std::function<bool(P3&)> Muzzle, Port; std::function<bool()> Hushed; /* a silencer is on his gun: hardly any flash */ std::function<bool(int, P3&)> Gun, Head; };

class Fx {
public:
	std::vector<Puff> Puffs = std::vector<Puff>(Caps[2]); std::array<Loose, Brasses> Brass; std::array<Loose, Hulls> Hull; std::array<Loose, Chips> Chip; std::array<Loose, Shards> Shard; std::array<Mark, Marks> Holes; std::array<Flash, Lights> Glows; Walls Hits;
	int Holed = 0; int Cap = Caps[1]; float Share = 1.f, Dim = 1.f; bool bMarksNew = false; // Holed: how many marks were made since the world began. bMarksNew: draw them again

	void Clear(const nr::World* T = nullptr) { Town_ = T; Hits.Town = T; for (Puff& P : Puffs) P.T = 0.f; for (Loose& L : Brass) L = {}; for (Loose& L : Hull) L = {}; for (Loose& L : Chip) L = {}; for (Loose& L : Shard) L = {}; for (Mark& M : Holes) M = {}; for (Flash& F : Glows) F = {}; Holed = 0; bMarksNew = true; Held.clear(); Cars.clear(); Breaths.clear(); Late = -1.f; GasT = JamT = StainT = 0.f; }

	// ---- one puff, one spark ... ----
	Puff& Add(ECard K, const P3& P, const P3& V, float Life, float Size, Tint C) { At_ = (At_ + 1) % std::max(1, Cap); Puff& Q = Puffs[size_t(At_)]; Q = {}; Q.Kind = K; Q.Cell = uint8_t(Next() & 15u); Q.X = P.X; Q.Y = P.Y; Q.Z = P.Z; Q.VX = V.X; Q.VY = V.Y; Q.VZ = V.Z; Q.T = Q.Life = Life; Q.Size = Size; Q.C = C; Q.Spin = Any(6.28f); Q.Turn = Any(-.5f, .5f); return Q; }
	void Smoke(const P3& P, float Count, float Size, float Life, const Smoky& O = {}) { for (int I = 0, N = int(std::ceil(Count * Share)); I < N; ++I) { P3 V = P3{Any(-1.f, 1.f), Any(-1.f, 1.f), Any(-.4f, 1.f)} * O.Speed; if (O.bDir) V = V + O.Dir * (Any(.3f, 1.f) * O.Push); V.Z += O.Rise; Puff& Q = Add(ECard::Smoke, {P.X + Any(-O.Spread, O.Spread), P.Y + Any(-O.Spread, O.Spread), P.Z + Any(-O.Spread, O.Spread)}, V, Life * Any(.6f, 1.2f), Size * Any(.6f, 1.2f), O.C); Q.Grow = Size * O.Grow; Q.A = O.A; Q.Drag = 1.8f; Q.Delay = O.Delay > 0.f ? Any(O.Delay) : 0.f; } }
	void Sparks(const P3& P, float Count, const P3& Dir, const Sparky& O = {}) { const float F = FloorAt(P) + .03f; for (int I = 0, N = int(std::ceil(Count * Share)); I < N; ++I) { const P3 V = (Ball() * O.Wide + Dir).Unit() * (Any(.25f, 1.f) * O.Speed); Puff& Q = Add(ECard::Spark, P, V, Any(.12f, .5f) * O.Life, O.Size, O.C); Q.G = 9.f; Q.Drag = .7f; Q.Len = .035f; Q.Floor = F; } }
	void Drops(const P3& P, float Count, const P3& Dir, float Speed, float Size, Tint C, float A = .8f) { const float F = FloorAt(P) + .01f; for (int I = 0, N = int(std::ceil(Count * Share)); I < N; ++I) { Puff& Q = Add(ECard::Drop, P, (Ball() * .6f + Dir).Unit() * (Any(.35f, 1.f) * Speed), Any(.18f, .42f), Size, C); Q.G = 9.f; Q.Drag = .4f; Q.Len = .03f; Q.A = A; Q.Floor = F; } }
	void Bits(const P3& P, float Count, const P3& Dir, Tint C, float Size = .012f, bool bGlass = false, float Speed = 3.f) { const float F = FloorAt(P) + .012f; for (int I = 0, N = int(std::ceil(Count * std::min(1.f, Share))); I < N; ++I) { Loose& L = bGlass ? Shard[size_t(ShardAt = (ShardAt + 1) % Shards)] : Chip[size_t(ChipAt = (ChipAt + 1) % Chips)]; L = {}; L.P = P; L.V = (P3{Any(-1.f, 1.f), Any(-1.f, 1.f), Any(-.5f, 1.2f)} * .6f + Dir) * (Any(.3f, 1.f) * Speed); Whirl(L, 14.f); const float S = Size * Any(.4f, 1.3f); L.SX = S * (bGlass ? .12f : Any(.3f, 1.f)); L.SY = S; L.SZ = S * Any(.5f, 1.3f); L.T = Any(2.5f, 6.f); L.C = C; L.Floor = F; L.bRest = false; } }
	void Case(const P3& P, const P3& V, bool bRed) { Loose& L = bRed ? Hull[size_t(HullAt = (HullAt + 1) % Hulls)] : Brass[size_t(BrassAt = (BrassAt + 1) % Brasses)]; L = {}; L.P = P; L.V = V; Whirl(L, 26.f); L.T = 14.f; L.Floor = FloorAt(P) + .012f; L.bRest = false; L.bLands = true; }
	void Hole(const P3& P, const P3& N, float Size, int Kind) { static constexpr int First[6] = {0, 4, 8, 10, 12, 14}, Count[6] = {4, 4, 2, 2, 2, 2}; Mark& M = Holes[size_t(Holed++ % Marks)]; M.P = P + N * .006f; M.N = N; M.Size = Size; M.Spin = Kind == 1 ? 0.f : Any(6.28f); M.Cell = uint8_t(First[Kind] + int(Next() % uint32_t(Count[Kind]))); bMarksNew = true; } // 0 plaster and stone, 1 wood, 2 metal, 3 cracked glass, 4 stain, 5 scorch: the rows of T_FX_Marks
	void Light(const P3& P, Tint C, float Life, float Reach) { Flash* W = &Glows[0]; for (Flash& F : Glows) if (F.T < W->T) W = &F; *W = {P, {C.R * Dim, C.G * Dim, C.B * Dim}, Life, Life, Reach}; }

	void Tracer(const P3& From, const P3& To, float Hot) { const P3 D = To - From; const float L = D.Length(); if (L < 1.5f) return; const P3 U = D * (1.f / L); constexpr float Fast = 240.f; const float Len = std::min(L * .5f, 7.f); Puff& P = Add(ECard::Spark, From + U * (Len * .5f), U * Fast, std::max(.02f, (L - Len) / Fast), .009f, {7.f * Hot, 4.4f * Hot, 1.9f * Hot}); P.Drag = 0.f; P.Fix = Len; if (Share > .5f) for (int I = 1; I < 5; ++I) if (const float S = L * float(I) / 5.f; S < 14.f) { Puff& Q = Add(ECard::Smoke, From + U * S, {}, .5f, .02f, {}); Q.Grow = .10f; Q.A = .05f; Q.Delay = .02f; } }
	void Muzzle(const P3& P, const P3& Dir, float Size, float Small = 1.f, bool bOutside = false, float Lamp = 1.f) { // Small: how much of the picture of the flash is wanted; its light stays. Lamp: below 1 the light is weaker and further ahead, so that it does not burn out the face of the man who fires
		Light(P + Dir * (Lamp < 1.f ? .6f : 0.f), {9.f * Size * Lamp, 5.4f * Size * Lamp, 2.2f * Size * Lamp}, .055f + .02f * Size, 11.f + 3.f * Size); if (Small <= 0.f) return; const float H = .4f + .6f * Dim; Add(ECard::Star, P + Dir * .05f, {}, .045f, .20f * Size * Small, {9.f * H, 5.2f * H, 2.f * H}).Drag = 0.f;
		for (int I = 0; I < 3; ++I) { const P3 V = (Ball() * .35f + Dir).Unit(); Puff& Q = Add(ECard::Spark, P + V * .10f, V, .04f, .022f * Size * Small, {11.f * H, 6.2f * H, 2.3f * H}); Q.Drag = 0.f; Q.Fix = .22f * Size * Small * Any(.6f, 1.2f); }
		Smoky O; O.Dir = Dir; O.bDir = true; O.Push = 2.2f; O.Grow = 5.f; O.A = bOutside ? .10f : .16f; O.Spread = .02f; Smoke(P, 3.f * Size, .035f, .8f, O); Sparky S; S.Speed = 9.f; S.Wide = .3f; S.Life = .5f; Sparks(P, 3.f * Size * Small, Dir, S); }
	void Glint(const P3& P, float Lasts, const P3& Look) { const float Far = Look.Length(); // light on the glass of his rifle while he takes aim: it flares twice and then stays until the shot. Far away it is drawn larger, or nobody would see it
		const float H = .45f + .55f * Dim, Wide = std::clamp(Far * .022f, .22f, .9f), T = std::clamp(Lasts, .4f, 1.6f); const auto Put = [&](ECard K, float In, float Life, float Size, float Hot) { Puff& Q = Add(K, P, {}, Life, Size, {Hot * .86f * H, Hot * .95f * H, Hot * H}); Q.Delay = In; Q.Drag = 0.f; };
		Put(ECard::Glow, 0.f, .22f, Wide * .25f, 9.f); Put(ECard::Glow, .20f, T, Wide * .35f, 12.f); Put(ECard::Glow, .20f, T, Wide * 1.2f, .5f); const P3 Side = P3{Look.Y, -Look.X, 0.f}.Unit();
		for (const P3& W : {Side, P3{0.f, 0.f, 1.f}}) { Puff& Q = Add(ECard::Spark, P, W * .001f, T, Wide * .05f, {12.f * H, 13.f * H, 14.f * H}); Q.Delay = .20f; Q.Drag = 0.f; Q.Fix = Wide * (W.Z > .5f ? 1.3f : 2.2f); }
	}
	void Answer(const Touch& H, const P3& Dir, float Power) { // a bullet has arrived: the answer of the material
		const P3 N = H.N, P = H.At, R = Dir - N * (2.f * Dir.Dot(N)), Back = (R * .5f + N * .5f).Unit(); Smoky O; O.Dir = N; O.bDir = true; const auto Put = [&](float Size, int Kind) { if (H.bMark) Hole(P, N, Size, Kind); };
		switch (H.Kind) {
			case EStuff::Metal: { Sparky S; S.Speed = 9.f; Sparks(P, 12.f * Power, Back, S); Put(.022f, 2); Light(P + N * .05f, {3.f, 1.7f, .6f}, .06f, 2.5f); break; }
			case EStuff::Wood: Bits(P, 7.f * Power, Back, {.30f, .20f, .11f}, .018f, false, 3.6f); Put(.034f, 1); O.C = {.42f, .34f, .26f}; O.A = .22f; Smoke(P, 3.f, .05f, .9f, O); break;
			case EStuff::Cloth: O.C = {.5f, .47f, .42f}; O.A = .24f; O.Push = 1.2f; Smoke(P, 5.f, .05f, 1.1f, O); Put(.022f, 0); break;
			case EStuff::Glass: Bits(P, 5.f, N, {}, .012f, true, 2.4f); Put(.16f * Any(.8f, 1.4f), 3); break;
			default: { const bool bStone = H.Kind == EStuff::Stone; O.C = bStone ? Tint{.40f, .35f, .32f} : Tint{.62f, .58f, .50f}; O.A = .30f; O.Push = 1.8f; Smoke(P, 5.f * Power, .07f, 1.3f, O); Bits(P, 5.f * Power, Back, bStone ? Tint{.24f, .20f, .18f} : Tint{.52f, .49f, .43f}); Put(bStone ? .038f : .050f, 0); if (bStone) { Sparky S; S.Speed = 6.f; Sparks(P, 4.f, Back, S); } } } }
	bool Impact(const P3& From, const P3& To, float Power) { const P3 D = To - From; const float L = D.Length(); if (L < .05f) return true; const P3 U = D * (1.f / L); const Touch H = Hits.Ray(From, U, L + 1.2f); if (!H.bHit || H.T < L - .8f) return false; Answer(H, U, Power); return true; } // false: nothing drawn stands there. Far before the end: a model fills more than the rules say, and a mark there would be wrong
	void Wound(const P3& P, const P3& Dir, bool bHeavy) { Smoky O; O.Dir = Dir; O.bDir = true; O.Push = 1.6f; O.Rise = 0.f; O.C = {.20f, .035f, .03f}; O.A = .5f; O.Grow = 2.f; Smoke(P, bHeavy ? 6.f : 4.f, .045f, .5f, O); Drops(P, 3.f, Dir * .6f + P3{0.f, 0.f, .3f}, 2.2f, .006f, {.16f, .012f, .010f}); if (StainT <= 0.f) { StainT = .4f; const float F = FloorAt(P); if (P.Z - F < 2.2f) Hole({P.X + Dir.X * .3f + Any(-.12f, .12f), P.Y + Dir.Y * .3f + Any(-.12f, .12f), F}, {0.f, 0.f, 1.f}, Any(.045f, .085f), 4); } } // kept small on purpose

	bool Burst(const char* Kind, const P3& P, const P3& Way, float Much) { // for the other parts of the game. The names stand in the head of NRFx.cpp; false: no such name. Panes ("Glass") are broken by the town
		const auto Is = [&](const char* N) { return !std::strcmp(Kind, N); }; Smoky O; O.Dir = Way; O.bDir = true; Sparky S;
		if (Is("Glass")) Bits(P, 26.f * Much, Way, {}, .030f, true); else if (Is("Sparks")) Sparks(P, 10.f * Much, Way); else if (Is("Chips")) Bits(P, 7.f * Much, Way, {.30f, .20f, .11f}, .018f); else if (Is("Dust")) { O.C = {.5f, .47f, .42f}; Smoke(P, 5.f * Much, .07f, 1.3f, O); } else if (Is("Smoke")) Smoke(P, 6.f * Much, .20f, 1.6f, O);
		else if (Is("Steam")) { O.C = {.55f, .56f, .60f}; O.A = .12f; O.Rise = .6f; O.Grow = 3.f; Smoke(P, 2.f * Much, .16f, 2.4f, O); } else if (Is("Splash")) Drops(P, 5.f * Much, Way, 1.8f, .005f, Water, .5f); else if (Is("Wound")) Wound(P, Way, Much > 1.f); else if (Is("Flash")) Muzzle(P, Way, Much); else if (Is("Spark")) Sparks(P, 1.f, Way);
		else if (Is("ToolSmoke")) { O = {}; O.Speed = 1.6f; O.C = {.4f, .4f, .42f}; O.A = .4f; Smoke(P, 18.f, .5f, 1.4f, O); } else if (Is("ToolGas")) { O = {}; O.Speed = 1.6f; O.C = {.34f, .42f, .40f}; O.A = .4f; Smoke(P, 18.f, .5f, 1.4f, O); } else if (Is("SleepGas")) { O = {}; O.Speed = .3f; O.C = {.30f, .40f, .37f}; O.A = .42f; Smoke(P, Much, 1.f, 2.6f, O); }
		else if (Is("ToolLands")) { S.Speed = 3.f; Sparks(P, 10.f, {0.f, 0.f, 1.f}, S); } else if (Is("Rattle")) { S.Speed = 2.6f; Sparks(P, 5.f, {0.f, 0.f, 1.f}, S); Light(P + P3{0.f, 0.f, .18f}, {2.4f, 1.3f, .4f}, .09f, 3.f); } else if (Is("Tick")) { S.Speed = 1.4f; Sparks(P, 2.f, {0.f, 0.f, 1.f}, S); Light(P + P3{0.f, 0.f, .18f}, {.5f, .8f, .9f}, .09f, 3.f); } else if (Is("Fuse")) Light(P, {6.f, 8.f, 12.f}, .12f, 6.f);
		else if (Is("SmokeLater")) Held.push_back({P, Much}); else return false;
		return true; }

	// ---- one picture ----
	void Show(const nrg::Moment& M, const Lent& L) {
		const int Q = std::clamp(M.Opt.Quality, 0, 2); if (Cap != Caps[Q]) { Cap = Caps[Q]; for (size_t I = size_t(Cap); I < Puffs.size(); ++I) Puffs[I].T = 0.f; } Share = Shares[Q]; Dim = M.Opt.bFlash ? 1.f : .3f; Town_ = M.World.Town(); Hits.Town = Town_; Hits.bGray = M.S.Gray > 0.f; const float Dt = M.bStill ? 0.f : M.WorldDt;
		Lost.clear(); for (const nrg::Event& E : M.Events) Hear(E, M, L);
		for (const Lost_& W : Lost) for (const nrg::Event& E : M.Events) if (E.Is(nr::EJobCue::HitWall) && std::fabs(E.X - W.To.X) + std::fabs(E.Y - W.To.Y) + std::fabs(E.Z - W.To.Z) < .6f) { Loosely(W, M.S); break; } // the rules say that something solid stands there, the boxes do not: a door, a rail, a car
		if (Dt > 0.f) { Stay(M, L, Dt); Step(Dt); } }
	void Step(float Dt) { for (int I = 0; I < Cap; ++I) { Puff& P = Puffs[size_t(I)]; if (P.T <= 0.f) continue; if (P.Delay > 0.f) { P.Delay -= Dt; continue; } if (P.T < P.Life || P.Kind != ECard::Spark) { const float F = std::exp(-P.Drag * Dt); P.VX *= F; P.VY *= F; P.VZ = P.VZ * F - P.G * Dt; P.X += P.VX * Dt; P.Y += P.VY * Dt; P.Z += P.VZ * Dt; } P.T -= Dt; if (P.G > 0.f && P.Z < P.Floor) { P.Z = P.Floor; if (P.Kind == ECard::Drop) P.T = 0.f; P.VZ *= -.35f; P.VX *= .6f; P.VY *= .6f; } }
		for (Loose& L : Brass) Fall(L, Dt); for (Loose& L : Hull) Fall(L, Dt); for (Loose& L : Chip) Fall(L, Dt); for (Loose& L : Shard) Fall(L, Dt); for (Flash& F : Glows) if (F.T > 0.f) F.T = std::max(0.f, F.T - Dt); StainT -= Dt; }

	// one puff as a picture that looks at the eye. False: nothing to draw
	static bool Draw(const Puff& P, const P3& Eye, const P3& Right, const P3& Up, Card& O) {
		if (P.T <= 0.f || P.Delay > 0.f) return false; const float K = 1.f - P.T / P.Life; O.At = {P.X, P.Y, P.Z}; O.C = P.C; O.Cell = P.Cell; O.Kind = P.Kind; const P3 See = Eye - O.At; const float Far = See.Length(), Size = P.Size + P.Grow * (1.f - (1.f - K) * (1.f - K));
		if (P.Kind == ECard::Spark || P.Kind == ECard::Drop) { const P3 V{P.VX, P.VY, P.VZ}; const float Fast = V.Length(), Long = P.Fix > 0.f ? P.Fix : Fast * P.Len; if (Fast < 1e-4f || Long < 1e-4f) return false; O.Up = V * (1.f / Fast); P3 S = O.Up.Cross(See); if (S.Length() < 1e-5f) return false; S = S.Unit(); O.N = S.Cross(O.Up); O.Wide = std::max(Size, Far * .0006f); O.High = Long * .5f; O.A = P.Kind == ECard::Drop ? P.A * (1.f - K * K) : P.Fix > 0.f ? 1.f : 1.f - K * K; return O.A > .004f; } // never thinner than half a pixel, or it flickers
		const float A = P.Spin + P.Turn * K * 3.f, C = std::cos(A), S = std::sin(A); O.Up = Up * C - Right * S; O.N = Right.Cross(Up) * 1.f; O.Wide = O.High = Size; O.A = P.Kind == ECard::Smoke ? P.A * std::min(1.f, K * 9.f + .25f) * std::pow(1.f - K, 1.3f) * std::clamp((Far - .20f) / .5f, 0.f, 1.f) : 1.f; return O.A > .004f; } // smoke right in front of the eye fades: it would only cost time and hide everything

private:
	struct Lost_ { P3 To, Dir; float Power; }; struct Hold_ { P3 P; float T; }; struct Breath { int Id; float T; }; struct Wheels { int Id; float Skid = 0.f, Pipe = 0.f; bool bSeen = true; };
	std::vector<Lost_> Lost; std::vector<Hold_> Held; std::vector<Breath> Breaths; std::vector<Wheels> Cars; const nr::World* Town_ = nullptr; float Late = -1.f, GasT = 0.f, JamT = 0.f, StainT = 0.f, Own = 2.f; int LateGun = 0, At_ = 0, BrassAt = 0, HullAt = 0, ChipAt = 0, ShardAt = 0; uint32_t Dice = 90210u;
	static constexpr Tint Water{.10f, .11f, .13f};
	uint32_t Next() { Dice = Dice * 1664525u + 1013904223u; return Dice >> 8; } float Any(float A) { return float(Next() & 0xffffu) / 65536.f * A; } float Any(float A, float B) { return A + Any(B - A); } P3 Ball() { return {Any(-1.f, 1.f), Any(-1.f, 1.f), Any(-1.f, 1.f)}; }
	float FloorAt(const P3& P) const { return Town_ ? Town_->Ground({P.X, P.Y}) : 0.f; } void Whirl(Loose& L, float W) { L.Yaw = Any(6.28f); L.Pitch = Any(6.28f); L.Roll = Any(6.28f); L.WY = Any(-W, W); L.WP = Any(-W, W); L.WR = Any(-W, W); }
	static void Fall(Loose& L, float Dt) { if (L.T <= 0.f) return; L.T -= Dt; if (L.bRest) return; L.V.Z -= 9.8f * Dt; L.P = L.P + L.V * Dt; L.Yaw += L.WY * Dt; L.Pitch += L.WP * Dt; L.Roll += L.WR * Dt; if (L.P.Z < L.Floor) { L.P.Z = L.Floor; if (std::fabs(L.V.Z) < .6f) { L.bRest = true; L.Pitch = 0.f; } else { L.V.Z *= -.36f; L.V.X *= .55f; L.V.Y *= .55f; L.WY *= .6f; L.WP *= .6f; L.WR *= .6f; } } }
	void Loosely(const Lost_& W, const nrg::State& S) { Touch H; H.bHit = true; H.At = W.To; H.N = W.Dir * -1.f; H.Kind = S.Inside() || (std::fabs(W.To.X) < 4.4f && W.To.Y > -.3f && W.To.Y < 11.3f && !Hits.bGray) ? EStuff::Wood : EStuff::Stone; for (const nrg::CarPic& C : S.Cars) if (std::hypot(C.X - W.To.X, C.Y - W.To.Y) < 2.9f) H.Kind = EStuff::Metal; Answer(H, W.Dir, W.Power); }

	void Hear(const nrg::Event& E, const nrg::Moment& M, const Lent& L) {
		const P3 At{E.X, E.Y, E.Z}, To{E.ToX, E.ToY, E.ToZ}; const nrt::Sight& V = M.View.Eye; const P3 Eye{V.X, V.Y, V.Z}, Ahead{-std::sin(V.Yaw) * std::cos(V.Pitch), std::cos(V.Yaw) * std::cos(V.Pitch), std::sin(V.Pitch)}; const nrg::State& S = M.S; const float Near = std::hypot(E.X - Eye.X, E.Y - Eye.Y);
		if (E.From == nrg::EFrom::Own) { if (E.Is(nrg::EOwn::Step) && S.Under() == nrg::EUnder::Wet) Foot({S.X, S.Y, 0.f}, E.Value, S.Speed, nr::Heading(S.Yaw)); if (E.Is(nrg::EOwn::StepOther) && S.Gray <= 0.f && S.Under(E.X, E.Y) == nrg::EUnder::Wet) Foot(At, E.Value, 2.f, {0.f, 0.f}); return; }
		if (E.From == nrg::EFrom::Drive) { using enum nr::EDriveCue; if (E.Is(CrashWall) || E.Is(CrashCar)) { if (Near < 40.f) { const P3 P{E.X, E.Y, FloorAt(At) + .83f}; Sparky O; O.Speed = 6.f; Sparks(P, std::ceil(std::clamp(E.Value * 2.f, 4.f, 26.f)), {0.f, 0.f, .5f}, O); Bits(P, std::floor(std::clamp(E.Value, 3.f, 14.f)), {0.f, 0.f, .7f}, {}, .03f, true); } }
			else if (E.Is(OfficerFires) || E.Is(CrewFires)) { const P3 P{E.X, E.Y, 1.35f}; const nrg::CarPic* C = S.Car(); P3 T{C ? C->X : S.X, C ? C->Y : S.Y, 1.35f}; if (E.Is(CrewFires)) { float Best = 60.f; for (const nrg::CarPic& O : S.Cars) if (O.By == nr::EDriver::Police && std::hypot(O.X - P.X, O.Y - P.Y) < Best) { Best = std::hypot(O.X - P.X, O.Y - P.Y); T = {O.X, O.Y, 1.35f}; } } if (Near < 90.f) Muzzle(P, (T - P).Unit(), .9f, 1.f, true); }
			else if (E.Is(CarHit) && Near < 60.f) { Sparky O; O.Speed = 7.f; Sparks({E.X, E.Y, FloorAt(At) + .8f}, 6.f, {0.f, 0.f, .5f}, O); } else if (E.Is(CarDead) && Near < 60.f) { Smoky O; O.C = {.05f, .05f, .055f}; O.A = .4f; O.Rise = 1.2f; O.Spread = .4f; Smoke({E.X, E.Y, 1.f}, 10.f, .5f, 2.2f, O); } return; }
		if (E.From != nrg::EFrom::Job) return;
		switch (nr::EJobCue(E.What)) {
			case nr::EJobCue::Glint: { P3 Mz = At; if (L.Gun) L.Gun(E.Who, Mz); Glint(Mz + (Eye - Mz).Unit() * .25f, E.Value, Eye - Mz); break; }
			case nr::EJobCue::Shot: { const int G = int(nr::GunFrom(int(E.Value))); P3 Mz = At; const bool bOut = !S.Inside();
				if (E.Who == 0) { const bool bUp = L.Muzzle && L.Muzzle(Mz); if (E.bFirst) { if (bUp) { P3 F = Mz; const float Far = (Mz - Eye).Length(), K = std::min(1.f, std::max(.06f, M.View.Ahead - .10f) / std::max(.01f, Far)); if (K < 1.f) F = Eye + (Mz - Eye) * K; const bool bHushed = L.Hushed && L.Hushed(); Muzzle(F, Ahead, Big[G] * K * K * K * (bHushed ? .4f : 1.f), M.View.bScoped ? 0.f : (bHushed ? .25f : 1.f) * (1.f - .72f * M.View.Ads), bOut, bHushed ? .12f : 1.f); } else Light(At + Ahead * .4f, {9.f, 5.4f, 2.2f}, .07f, 12.f); // your own flash stays on this side of the wall in front of the barrel, and small there: it must not blind
						if (LateShell[G] == 0.f) Eject(M, L, G); else if (LateShell[G] > 0.f) { Late = LateShell[G]; LateGun = G; } } if (!bUp) Mz = At + Ahead * .4f + P3{0.f, 0.f, -.08f}; }
				else { if (L.Gun) L.Gun(E.Who, Mz); if (E.bFirst && (Mz - Eye).Length() < 60.f) Muzzle(Mz, (To - Mz).Unit(), Big[G] * .9f, 1.f, bOut, bOut ? .25f : .45f); }
				Tracer(Mz, To, Big[G]); const float P = E.Who == 0 ? Bite[G] : .8f; if (!Impact(Mz, To, P)) Lost.push_back({To, (To - Mz).Unit(), P}); break; }
			case nr::EJobCue::HitBody: case nr::EJobCue::HitHead: case nr::EJobCue::HitPlate: { const bool bPlate = E.Is(nr::EJobCue::HitPlate); if (E.bMine) Wound(At, (At - Eye).Unit(), bPlate); else if (!bPlate) Wound(At, P3{Any(-1.f, 1.f), Any(-1.f, 1.f), 0.f}.Unit(), false); if (bPlate) Sparks(At, 8.f, {0.f, 0.f, .4f}); break; }
			case nr::EJobCue::HelmetOff: Bits(At, 3.f, {0.f, 0.f, 1.f}, {.1f, .1f, .12f}, .05f); break;
			case nr::EJobCue::TankBurst: { Smoky O; O.Speed = 2.6f; O.C = {.5f, .55f, .35f}; Smoke(At, 40.f, 1.f, 2.4f, O); Light(At, {9.f, 8.f, 5.f}, .12f, 9.f); break; }
			case nr::EJobCue::GasBurst: { Smoky O; O.Speed = 1.6f; O.C = {.42f, .46f, .28f}; Smoke({E.X, E.Y, FloorAt(At) + .3f}, 22.f, .8f, 2.f, O); break; }
			case nr::EJobCue::Breach: if (E.Z > 2.5f) { // the skylight: dust while he hammers, then the panes come down
				const P3 P{E.X, E.Y, E.Z - .1f}; Smoky O; O.C = {.2f, .19f, .17f}; O.Rise = -.4f; if (E.Value <= 0.f) { Smoke(P, 6.f, .4f, 1.4f, O); break; } for (int I = 0; I < 4; ++I) Bits(P + P3{Any(-.35f, .35f), Any(-.35f, .35f), 0.f}, 9.f, {0.f, 0.f, -1.f}, {}, .03f, true, 1.6f); Smoke(P, 12.f, .6f, 1.4f, O); break; }
				if (E.Value > 0.f) { const P3 P{E.X, E.Y, FloorAt(At) + 1.2f}; Bits(P, 26.f, {0.f, E.Y > 5.f ? -1.f : 1.f, .3f}, {.12f, .07f, .035f}, .05f); Smoky O; O.C = {.2f, .18f, .15f}; Smoke(P, 16.f, .7f, 1.2f, O); } break;
			default: break; } }
	void Foot(P3 P, float Hard, float Speed, nr::Pt F) { P.Z = FloorAt(P) + .015f; const P3 W{F.X * .4f * std::min(1.f, Speed / 4.f), F.Y * .4f * std::min(1.f, Speed / 4.f), .7f}; Drops(P, 2.f + 4.f * Hard, W, .9f + 1.1f * Hard, .004f, Water, .45f); if (Hard > .5f) { Smoky O; O.C = Water; O.A = .10f; O.Speed = .3f; O.Rise = .3f; O.Spread = .06f; Smoke(P, 1.f, .05f, .35f, O); } }
	void Eject(const nrg::Moment& M, const Lent& L, int G) { P3 P; if (!L.Port || !L.Port(P)) return; const nrt::Sight& V = M.View.Eye; P3 F, R, U; Frame(V, F, R, U); Case(P, (R + U * .7f - F * .15f) * Any(1.5f, 2.3f), G == 1); }

	void Stay(const nrg::Moment& M, const Lent& L, float Dt) { // what goes on by itself
		const nrg::State& S = M.S; const nrt::Sight& V = M.View.Eye; const P3 Eye{V.X, V.Y, V.Z}; if (Late > 0.f && (Late -= Dt) <= 0.f) { Late = -1.f; Eject(M, L, LateGun); } for (size_t I = Held.size(); I--;) if ((Held[I].T -= Dt) <= 0.f) Held.erase(Held.begin() + std::ptrdiff_t(I));
		for (const nrg::Thing& T : S.Things) { const P3 P{T.X, T.Y, T.Z};
			if (T.Kind == nr::EThing::Gas || T.Kind == nr::EThing::Smoke) { bool bWait = false; for (const Hold_& H : Held) if (T.Kind == nr::EThing::Smoke && std::hypot(H.P.X - T.X, H.P.Y - T.Y) < .3f) bWait = true; if (bWait) continue; GasT += Dt; if (GasT > .05f) { GasT = 0.f; Smoky O; O.Speed = .3f; O.A = .5f; O.C = T.Kind == nr::EThing::Gas ? Tint{.36f, .40f, .22f} : Tint{.4f, .4f, .42f}; Smoke({T.X + Any(-1.f, 1.f) * T.Yaw * .7f, T.Y + Any(-1.f, 1.f) * T.Yaw * .7f, FloorAt(P) + .3f}, 1.f, 1.1f, 2.2f, O); } }
			else if (T.Kind == nr::EThing::Drill) { const nr::Pt H = nr::Heading(T.Yaw); const P3 Back{-H.X, -H.Y, .5f}; if (T.State == 1.f) { if (Any(1.f) < Dt * 14.f) { Sparky O; O.Speed = 3.f; Sparks({T.X - H.X * .02f, T.Y - H.Y * .02f, T.Z}, 3.f, Back, O); Light({T.X - H.X * .36f, T.Y - H.Y * .36f, T.Z + .24f}, {.5f, .3f, .1f}, .10f, 3.f); } } else if (T.State > 1.f && int(T.State) == int(nr::EDrill::Jammed)) { if ((JamT -= Dt) <= 0.f) { JamT = .12f; Smoky O; O.C = {.22f, .22f, .23f}; O.A = .26f; O.Rise = .8f; O.Speed = .15f; O.Spread = .04f; O.Grow = 3.f; Smoke({T.X - H.X * .18f, T.Y - H.Y * .18f, T.Z + .12f}, 1.f, .06f, 1.6f, O); } } }
			else if (T.Kind == nr::EThing::Grenade && Any(1.f) < Dt * 60.f) { Smoky O; O.Speed = .1f; O.Spread = .04f; O.A = .5f; O.C = {.46f, .50f, .30f}; Smoke(P, 1.f, .13f, 1.3f, O); } }
		for (Wheels& W : Cars) W.bSeen = false; for (const nrg::CarPic& C : S.Cars) { const float DX = C.X - Eye.X, DY = C.Y - Eye.Y, DD = DX * DX + DY * DY; if (DD > 3600.f) continue; Wheels* W = nullptr; for (Wheels& Q : Cars) if (Q.Id == C.Id) W = &Q; if (!W) { Cars.push_back({C.Id}); W = &Cars.back(); W->Pipe = Any(.3f); } W->bSeen = true; Roll(*W, C, DD, S.Rain > 0.f && !S.Inside(), Dt); } for (size_t I = Cars.size(); I--;) if (!Cars[I].bSeen) { Cars[I] = Cars.back(); Cars.pop_back(); }
		if (S.Rain > 0.f && S.Gray <= 0.f) Breathe(S, M, L, Dt); }
	void Roll(Wheels& W, const nrg::CarPic& C, float DD, bool bWet, float Dt) { // tyres, exhaust, scraping steel: drive.js. The smoke of a damaged motor belongs to the town
		const nr::Pt F = nr::Heading(C.Yaw); const float V = std::hypot(C.VX, C.VY), Skid = std::max(std::fabs(C.Slip), std::fabs(C.FrontSlip)), G = Town_ ? Town_->Ground({C.X, C.Y}) : 0.f; const bool bTip = std::fabs(C.Tip) > .3f; const auto P = [&](float A, float B, float H) { return P3{C.X + F.X * A - F.Y * B, C.Y + F.Y * A + F.X * B, G + H}; }; W.Skid -= Dt; W.Pipe -= Dt; Smoky O;
		if (DD < 2500.f && Skid > .38f && W.Skid <= 0.f && V > 1.5f && !bTip) { W.Skid = .035f; O.C = bWet ? Tint{.10f, .11f, .13f} : Tint{.17f, .17f, .18f}; O.A = .20f + .16f * std::min(1.f, Skid); O.Spread = .15f; O.Speed = .5f; O.Rise = .5f; O.Grow = 1.5f; for (const float B : {-.78f, .78f}) Smoke(P(-1.6f, B, .10f), 1.f, .30f, .8f, O); }
		else if (DD < 1200.f && V > 6.f && W.Skid <= 0.f && bWet && !bTip) { const float K = std::min(1.f, V / 25.f); W.Skid = .09f - .045f * K; O.C = Water; O.A = std::min(.20f, V * .009f); O.Spread = .12f; O.Speed = .5f; O.Rise = .9f; for (const float B : {-.78f, .78f}) Smoke(P(-1.95f, B, .12f), 1.f, .16f, .42f, O); }
		if (bTip && V > 1.5f && W.Skid <= 0.f) { W.Skid = .05f; Sparky K; K.Speed = 3.f; Sparks(P(Any(-1.5f, 1.5f), C.Tip > 0.f ? .8f : -.8f, .08f), 5.f, {-C.VX * .12f, -C.VY * .12f, .5f}, K); }
		if (!bTip && C.By != nr::EDriver::None && !C.Has(nrg::CarDead) && DD < 400.f && V < 9.f && W.Pipe <= 0.f) { W.Pipe = .22f - .10f * std::min(1.f, std::fabs(C.Throttle)); O = {}; O.C = {.24f, .24f, .26f}; O.A = .10f; O.Dir = {-F.X, -F.Y, 0.f}; O.bDir = true; O.Push = .5f; O.Speed = .1f; O.Rise = .15f; O.Spread = .02f; O.Grow = 3.f; Smoke(P(-2.35f, -.45f, .28f), 1.f, .05f, .9f, O); } }
	void Breathe(const nrg::State& S, const nrg::Moment& M, const Lent& L, float Dt) { // cold rain: a little mist before the mouth. The browser has none of it
		Smoky O; O.C = {.40f, .42f, .46f}; O.A = .07f; O.Speed = .04f; O.Rise = .06f; O.Spread = .015f; O.Grow = 3.5f; O.bDir = true; O.Push = .45f; const nrt::Sight& V = M.View.Eye;
		if (!S.Inside() && !S.Driving() && S.InCar <= 0.f && M.View.Mode == nrg::EEye::Foot && !M.View.bScoped && (Own -= Dt) <= 0.f) { Own = S.Breath > 0.f || S.Sprinting > 0.f ? 1.3f : 3.6f; P3 F, R, U; Frame(V, F, R, U); O.Dir = F; Smoke(P3{V.X, V.Y, V.Z} + F * .55f - U * .24f, 1.f, .06f, .9f, O); }
		if (!L.Head) return; for (size_t I = Breaths.size(); I--;) if ((Breaths[I].T -= Dt) <= 0.f) { Breaths[I] = Breaths.back(); Breaths.pop_back(); }
		for (const nrg::Person& P : S.People) { if (std::hypot(P.X - V.X, P.Y - V.Y) > 9.f || P.Health <= 0.f || (std::fabs(P.X) < 4.25f && P.Y > -.05f && P.Y < 11.05f)) continue; bool bHas = false; for (const Breath& B : Breaths) if (B.Id == P.Key()) bHas = true; if (bHas) continue; P3 H; if (!L.Head(P.Key(), H)) continue; Breaths.push_back({P.Key(), Any(2.6f, 4.2f)}); const nr::Pt F = nr::Heading(P.Yaw); O.Dir = {F.X, F.Y, 0.f}; Smoke(H + P3{F.X * .14f, F.Y * .14f, -.04f}, 1.f, .06f, .9f, O); } }
public:
	static void Frame(const nrt::Sight& V, P3& F, P3& R, P3& U) { const float CP = std::cos(V.Pitch), SP = std::sin(V.Pitch), CY = std::cos(V.Yaw), SY = std::sin(V.Yaw), CR = std::cos(V.Roll), SR = std::sin(V.Roll); F = {-SY * CP, CY * CP, SP}; const P3 R0{CY, SY, 0.f}, U0 = R0.Cross(F); R = R0 * CR - U0 * SR; U = U0 * CR + R0 * SR; } // ahead, right, up of the eye. Rolling to the right counts up, as in nrt::Sight
};

} // namespace nrfx
