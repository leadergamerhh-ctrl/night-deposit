// The town in Unreal, the part without Unreal in it: how leaves, locks, bell and hands turn, where rain falls, when lightning comes, where the train is.
// Everything in metres and radians of the rules; turns say themselves how they look in Unreal. The numbers are those of Web/src/street.js, shop.js, drive.js, room.js and ways.js.
// Game/NRTownCheck.cpp proves it.
#pragma once
#include "Game/NRGameState.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace nrw {

constexpr float Pi = 3.14159265f, Turn = 6.2831853f, Deg = 57.2957795f;
struct V3 { float X = 0.f, Y = 0.f, Z = 0.f; };
inline float Fract(float A) { return A - std::floor(A); }
inline float Soft(float K) { K = std::clamp(K, 0.f, 1.f); return K * K * (3.f - 2.f * K); }
inline float Ease(float Rate, float Dt) { return 1.f - std::exp(-Rate * Dt); }
inline float Dice(int A, int B = 0, int C = 0) { // 0 up to 1, always the same for the same numbers
	uint32_t H = uint32_t(A) * 0x9E3779B1u ^ uint32_t(B) * 0x85EBCA77u ^ uint32_t(C) * 0xC2B2AE3Du; H ^= H >> 15; H *= 0x2C1B3C6Du; H ^= H >> 12; H *= 0x297A2D39u; H ^= H >> 15; return float(H >> 8) / 16777216.f;
}
// A turn of a piece about its own axis, as FQuat(axis, angle) in Unreal wants it. There y is turned round, so turns about x and z go the other way and those about y stay
inline float InUnreal(char Axis, float A) { return Axis == 'Y' ? A : -A; }

// ---------------------------------------------------------------- the shop: what moves

enum class EMove : uint8_t { Hinge, Slide, Turn, Loot };
struct Mover { std::string Id; char Axis = 'Z'; float Open = 0.f; EMove Kind = EMove::Hinge; float K = 0.f, Now = 0.f; }; // Open: degrees, or metres of a slide. K: 0 shut to 1 open. Now: radians or metres of this moment
constexpr const char* Leaves[8] = {"door_office", "door_stock", "door_connecting", "back_door", "street_door_l", "street_door_r", "fusebox_door", "safe_door"};
constexpr const char* Loot[4] = {"safe_cash_0", "safe_cash_1", "safe_rings", "cage_cash"};

inline bool Taken(const Mover& M, const nrg::Numbers& S) { for (int K = 0; K < 4; ++K) if (M.Id == Loot[K]) return S.Took[K] > 0.f; return false; }
inline void Swing(Mover& M, const nrg::Numbers& S, float Dt, bool bAtOnce = false) {
	for (int K = 0; K < 8; ++K) if (M.Id == Leaves[K]) { M.Now = S.Leaf[K] * (M.Open < 0.f ? -1.f : 1.f); return; } // a door stands exactly where the rules have it
	if (M.Id == "safe_dial") { M.Now = -S.DialAt * Pi / 50.f; return; } // a hundred marks round
	float To = 0.f, Rate = 5.f;
	if (M.Id == "skylight_sash") To = S.Skylight; else if (M.Id == "grate_cover") To = S.Grate; else if (M.Id == "safe_bolts" || M.Id == "safe_handle") { To = S.SafeOpen; Rate = 9.f; }
	else if (M.Id == "fusebox_lever") To = S.Power < 1.f || S.PowerBack < 1.f ? 1.f : 0.f; else return; // drawers and the gate of the cage: the rules never open them, nor does the browser
	To = std::clamp(To, 0.f, 1.f); M.K = bAtOnce ? To : M.K + (To - M.K) * Ease(Rate, Dt); if (std::fabs(To - M.K) < 1e-4f) M.K = To;
	M.Now = M.K * M.Open / (M.Kind == EMove::Slide ? 1.f : Deg);
}

// The steel shutter before the street door: slats of a tenth of a metre that roll up into the box
struct Shutter {
	static constexpr int Slats = 23; static constexpr float X = 2.2f, Y = -.205f, Box = 2.40f; float Up = 0.f;
	void Step(bool bOpen, float Dt) { Up = std::clamp(Up + (bOpen ? Dt / 1.6f : -Dt / 1.2f), 0.f, 1.f); }
	float Foot() const { return Soft(Up) * 2.28f; }
	float Slat(int K) const { return Foot() + .1f + .1f * float(K); }      // lower edge. Above Box it is rolled up and not drawn
};

// ---------------------------------------------------------------- glass

struct Glass { V3 Lo, Hi; }; // a sheet in its own frame
inline bool Crossed(const Glass& G, V3 A, V3 B, float Room = .06f) { // does the line from A to B go through the sheet, or closer than Room to its edge?
	float T0 = 0.f, T1 = 1.f; const float P[3] = {A.X, A.Y, A.Z}, D[3] = {B.X - A.X, B.Y - A.Y, B.Z - A.Z}, L[3] = {G.Lo.X, G.Lo.Y, G.Lo.Z}, H[3] = {G.Hi.X, G.Hi.Y, G.Hi.Z};
	for (int K = 0; K < 3; ++K) { const float Lo = L[K] - Room, Hi = H[K] + Room; if (std::fabs(D[K]) < 1e-7f) { if (P[K] < Lo || P[K] > Hi) return false; continue; } float A0 = (Lo - P[K]) / D[K], A1 = (Hi - P[K]) / D[K]; if (A0 > A1) std::swap(A0, A1); T0 = std::max(T0, A0); T1 = std::min(T1, A1); if (T0 > T1) return false; }
	return true;
}
inline float Off(const Glass& G, V3 P) { const auto D = [](float V, float L, float H) { return std::max({L - V, 0.f, V - H}); }; return std::hypot(D(P.X, G.Lo.X, G.Hi.X), D(P.Y, G.Lo.Y, G.Hi.Y), D(P.Z, G.Lo.Z, G.Hi.Z)); }

// ---------------------------------------------------------------- rain

struct Rect { float X0, Y0, X1, Y1; };
inline bool Under(const std::vector<Rect>& L, float X, float Y, float R = 0.f) { for (const Rect& Q : L) if (X + R > Q.X0 && X - R < Q.X1 && Y + R > Q.Y0 && Y - R < Q.Y1) return true; return false; }
struct Lamp { float X, Y, Z, Reach; };
struct Cell { float X, Y, Yaw, Much, Warm; };
struct Cabin { bool bOn = false; float X = 0.f, Y = 0.f, Yaw = 0.f; bool In(float PX, float PY, float R) const { if (!bOn) return false; const nr::Pt F = nr::Heading(Yaw); const float DX = PX - X, DY = PY - Y, A = DX * F.X + DY * F.Y, B = DX * F.Y - DY * F.X; return A > -1.75f - R && A < .95f + R && std::fabs(B) < .80f + R; } };
// Columns of drops on a grid that stays where it is; only the cells around the eye are filled. A column has 80 drops near and 40 far, about 5400 at the middle quality
struct Rain {
	static constexpr float NearCell = 1.5f, FarCell = 2.75f; static constexpr int NearSide = 6, FarSide = 8;
	std::vector<Cell> Near, Far; int CX = 1 << 30, CY = 0, FX = 0, FY = 0, Q = -1; static constexpr size_t Roofs = 4; // so many of the nearest roofs, and the car he sits in, the material M_TwnRain knows by their edges
	static float Warmth(const std::vector<Lamp>& L, float X, float Y) { float W = 0.f; for (const Lamp& A : L) { const float DX = A.X - X, DY = A.Y - Y, D = DX * DX + DY * DY; if (D < A.Reach * A.Reach) W += 3.2f / (1.6f + D) * (1.f - std::sqrt(D) / A.Reach); } return std::min(1.f, W); }
	static void Fill(std::vector<Cell>& Out, int X, int Y, int Side, float Wide, int Quality, const std::vector<Rect>& Dry, const std::vector<Lamp>& Lamps, size_t Clean = 0) { // under the first Clean roofs the picture itself is cut off at the edge, so only what lies wholly beneath them is left out
		Out.clear(); const float Lean = .7f + Wide * .5f;
		for (int I = X - Side / 2; I < X + Side - Side / 2; ++I) for (int J = Y - Side / 2; J < Y + Side - Side / 2; ++J) {
			const bool bOdd = ((I + J) & 1) != 0; const int N = Quality <= 0 ? (bOdd ? 0 : 1) : Quality == 1 ? 1 : bOdd ? 1 : 2; const float MX = (float(I) + .5f) * Wide, MY = (float(J) + .5f) * Wide;
			bool bDry = false; for (size_t K = 0; K < Dry.size() && !bDry; ++K) { const Rect& R = Dry[K]; const float M = K < Clean ? -Lean : Wide * .42f; bDry = MX + M > R.X0 && MX - M < R.X1 && MY + M > R.Y0 && MY - M < R.Y1; } if (bDry) continue;
			for (int K = 0; K < N; ++K) Out.push_back({MX, MY, Dice(I, J, K) * Turn, .75f + .5f * Dice(J, I, K + 7), Warmth(Lamps, MX, MY)});
		}
	}
	bool Around(float EX, float EY, int Quality, std::vector<Rect>& Dry, const std::vector<Lamp>& Lamps) { // true when the columns have changed
		const int A = int(std::floor(EX / NearCell + .5f)), B = int(std::floor(EY / NearCell + .5f)), C = int(std::floor(EX / FarCell + .5f)), D = int(std::floor(EY / FarCell + .5f));
		if (A == CX && B == CY && C == FX && D == FY && Q == Quality) return false;
		CX = A; CY = B; FX = C; FY = D; Q = Quality; const auto Off_ = [&](const Rect& R) { return std::hypot(std::max({R.X0 - EX, EX - R.X1, 0.f}), std::max({R.Y0 - EY, EY - R.Y1, 0.f})); };
		std::sort(Dry.begin(), Dry.end(), [&](const Rect& L, const Rect& R) { return Off_(L) < Off_(R); }); Fill(Near, A, B, NearSide, NearCell, Quality, Dry, Lamps, Roofs); Fill(Far, C, D, FarSide, FarCell, Quality, Dry, Lamps, Roofs); return true;
	}
	static bool Falls(const std::vector<Rect>& Dry, const Cabin& Car, float X, float Y, float Z) { for (size_t K = 0; K < std::min(Dry.size(), Roofs); ++K) if (X > Dry[K].X0 && X < Dry[K].X1 && Y > Dry[K].Y0 && Y < Dry[K].Y1) return false; return Z > 1.6f || !Car.In(X, Y, 0.f); } // what the shader does in every picture point
	int Drops() const { return int(Near.size()) * 80 + int(Far.size()) * 40; }
};
struct Splash { int Round = -1; float X = 0.f, Y = 0.f, Size = 0.f, Age = 0.f; bool bOn = false, bNew = false; };
inline void Fall(Splash& P, int I, float T, float EX, float EY, const std::vector<Rect>& Dry) { // one place where drops hit, again and again. Each sixth one lies below the edge of a roof, where it drips
	const float A = T * (2.6f + Dice(I, 3)) + Dice(I, 5) * 9.f; const int N = int(std::floor(A)); P.Age = A - float(N); P.bNew = N != P.Round; if (!P.bNew) return; P.Round = N; P.Size = .05f + .05f * Dice(I, N, 4);
	if (I % 6 == 0) for (size_t K = 0; K < Dry.size(); ++K) { // the first roof edge that comes near him
		const Rect& R = Dry[(K + size_t(I / 6)) % Dry.size()]; const float X = std::clamp(EX + 16.f * (Dice(I, N, 1) - .5f), R.X0, R.X1), Y = std::clamp(EY + 16.f * (Dice(I, N, 2) - .5f), R.Y0, R.Y1), L[4] = {X - R.X0, R.X1 - X, Y - R.Y0, R.Y1 - Y}; const int S = int(std::min_element(L, L + 4) - L);
		P.X = S == 0 ? R.X0 - .06f : S == 1 ? R.X1 + .06f : X; P.Y = S == 2 ? R.Y0 - .06f : S == 3 ? R.Y1 + .06f : Y; if (std::hypot(P.X - EX, P.Y - EY) < 12.f) { P.bOn = !Under(Dry, P.X, P.Y); P.Size = .10f; return; }
	}
	const float R = 20.f * std::sqrt(Dice(I, N, 1)), W = Turn * Dice(I, N, 2); P.X = EX + R * std::cos(W); P.Y = EY + R * std::sin(W); P.bOn = !Under(Dry, P.X, P.Y);
}

// ---------------------------------------------------------------- lightning, the city's current, the railway

struct Storm {
	float Wait = 14.f, Left = 0.f, Dir = .6f; int N = 0; static constexpr float Long = .55f;
	float Step(float Dt, bool bRain, bool bFlash) { // 0 dark up to 1.6
		if (Left > 0.f) Left = std::max(0.f, Left - Dt); else if (bRain && (Wait -= Dt) <= 0.f) { Left = Long; ++N; Wait = 16.f + 30.f * Dice(N, 11); Dir = Turn * Dice(N, 13); }
		const float B = Left / Long; return bFlash ? B * (std::sin(B * 60.f) > -.2f ? 1.6f : .2f) : 0.f;
	}
};
inline float Current(float T, bool bFlash) { return bFlash ? 1.f - (std::sin(T * 47.f) > .93f ? .10f : 0.f) - (std::sin(T * .83f) + std::sin(T * 2.17f) > 1.72f && std::sin(T * 61.f) > 0.f ? .5f : 0.f) : 1.f; } // what the neon of the whole town gets
// A lamp of the garage: the one above the place he stands at comes up a little, so he sees what he can use. By: how far it hangs from what the place faces
inline float HomeLamp(float On, float By, float Dt) { const float To = By < 2.2f ? 1.45f : 1.f, V = On + (To - On) * std::min(1.f, Dt * 5.f); return std::fabs(To - V) < .002f ? To : V; }
struct Rail { float X = 0.f, Y0 = 0.f, Y1 = 0.f, Z = 0.f, Gap = 0.f; };
struct Train { // the train the rules hear is the train one sees
	bool bCalled = false; double At = 0.0; int Rides = 0;
	void Comes() { bCalled = true; At = 9.0; Rides = 1 - Rides; } void Step(float Dt) { At += Dt; }
	double Clock() const { return bCalled ? At + 22.0 + 74.0 * Rides : At; }
	static bool Car(const Rail& R, double Clock, int I, V3& P, float& Yaw) { // Yaw: turn of the model about z, counted from east
		const double C = Clock + 52.0; const float T = float(std::fmod(C, 74.0)), S = T * 13.5f - 30.f - 12.1f * float(I); const bool bUp = (int64_t(std::floor(C / 74.0)) & 1) != 0;
		P = {R.X + (bUp ? R.Gap : -R.Gap), bUp ? R.Y0 + S : R.Y1 - S, R.Z - .17f}; Yaw = bUp ? Pi * .5f : -Pi * .5f; return R.Gap > 0.f && P.Y > R.Y0 - 6.f && P.Y < R.Y1 + 6.f;
	}
};
struct Puff { V3 P; float Size, Much; };
inline Puff Steam(V3 Vent, int I, float T) { const float L = Fract(T * .16f + float(I) / 9.f), S = Dice(I, int(Vent.X * 10.f), int(Vent.Y * 10.f)) * 9.f; return {{Vent.X + std::sin(T * .6f + S) * .30f * L + .45f * L, Vent.Y + std::cos(T * .5f + S * 2.f) * .25f * L, Vent.Z + .1f + 3.4f * L}, .32f + 1.25f * L, Soft(L * 5.f) * (1.f - L) * (1.f - L)}; }

// ---------------------------------------------------------------- cars

inline float Beacon(float T, int Id, bool bFlash) { return bFlash ? 3.f * std::pow(std::max(0.f, std::sin(T * 9.f + float(Id))), 6.f) : 1.2f; } // glow of the red lamp on the roof
inline float BeaconLight(float T, int Id, bool bFlash) { return bFlash ? .5f + .5f * std::fabs(std::sin(T * 9.f + float(Id))) : .6f; }
struct SmokeOut { V3 P; float Age = 9.f, Tone = 0.f; };
struct Smoke { // what comes out of a damaged motor
	static constexpr int Many = 96; static constexpr float Life = 1.5f; SmokeOut All[Many]; int Next = 0, Count = 0;
	void Add(V3 P, bool bDark) { P.X += .3f * (Dice(Count, 1) - .5f); P.Y += .3f * (Dice(Count, 2) - .5f); All[Next] = {P, 0.f, bDark ? .03f : .20f}; Next = (Next + 1) % Many; ++Count; }
	void Step(float Dt) { for (SmokeOut& Q : All) if (Q.Age < Life) { Q.Age += Dt; Q.P.Z += Dt * (1.f - .4f * Q.Age / Life); } }
	static float Size(const SmokeOut& Q) { return .48f * (1.f + 1.8f * Q.Age / Life); } static float Much(const SmokeOut& Q) { return Q.Age < Life ? .34f * (1.f - Q.Age / Life) * Soft(Q.Age * 8.f) : 0.f; }
	void Clear() { for (SmokeOut& Q : All) Q.Age = 9.f; }
};

// ---------------------------------------------------------------- the test room

struct Cone { float X = 0.f, Y = 0.f, Down = 0.f, VX = 0.f, VY = 0.f; bool bMoves = false;
	void Step(float Dt, const nrg::CarPic* C) {
		if (C && Down <= 0.f) { const nr::Pt F = nr::Ahead(C->Yaw); const float DX = X - C->X, DY = Y - C->Y; if (std::fabs(DX * F.X + DY * F.Y) < 2.75f && std::fabs(DX * F.Y - DY * F.X) < 1.12f) { Down = .01f; VX = F.X * C->Speed * .7f; VY = F.Y * C->Speed * .7f; } }
		bMoves = Down > 0.f && (Down < 1.f || std::hypot(VX, VY) > .01f); if (Down <= 0.f) return; Down = std::min(1.f, Down + 5.f * Dt); const float K = std::exp(-2.4f * Dt); VX *= K; VY *= K; X += VX * Dt; Y += VY * Dt;
	}
	float Tip() const { return 1.45f * Down; } float Lift() const { return .16f * Down; } };
struct Target { float State = 1.f, K = 0.f, Jolt = 0.f; bool bHit = false;
	void Step(float Dt, float Now) { bHit = Now <= 0.f && State > 0.f; if (Now < State) Jolt = 1.f; State = Now; Jolt = std::max(0.f, Jolt - 7.f * Dt); K = std::clamp(K + (Now > 0.f ? -3.f : 5.f) * Dt, 0.f, 1.f); }
	float Back() const { return 1.45f * K * K + .07f * Jolt; } };
struct Slope { V3 Mid; float Long, Pitch; }; // the plate of a ramp: its top goes from the low edge to the high one
inline Slope Ramp(float HX, float Z0, float Z1, float Thick) { const float L = std::hypot(2.f * HX, Z1 - Z0), A = std::atan2(Z1 - Z0, 2.f * HX); return {{std::sin(A) * Thick * .5f, 0.f, (Z0 + Z1) * .5f - std::cos(A) * Thick * .5f}, L, A}; }
constexpr float RoomLampsX[] = {36.f, 47.f, 57.f, 70.f, 84.f, 98.f, 108.f}, RoomLampsY[] = {28.f, 41.f, 54.f};

// ---------------------------------------------------------------- signs that lead the way

inline float BellAt(float T) { return .24f * std::sin(1.25f * T); }
inline float WheelAt(float T) { return .45f * T; }
inline float HourHand(float T) { return Turn * Fract((23.66f + T / 3600.f) / 12.f); } // clockwise
inline float MinuteHand(float T) { return Turn * Fract(23.66f + T / 3600.f); }

// the nearest few of many, for the lamps that may throw shadows and those that shine at all
struct Close { float D; int I; };
inline void Nearest(std::vector<Close>& L, size_t N) { if (L.size() > N) { std::partial_sort(L.begin(), L.begin() + std::ptrdiff_t(N), L.end(), [](const Close& A, const Close& B) { return A.D < B.D; }); L.resize(N); } else std::sort(L.begin(), L.end(), [](const Close& A, const Close& B) { return A.D < B.D; }); }

} // namespace nrw
