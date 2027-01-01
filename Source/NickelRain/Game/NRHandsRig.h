// The player's hands without Unreal in them: which clip runs, how clips blend, how the arms bend, and what the body adds (steps, turns, landings, walls).
// This is Web/data/crew_kit.js (FirstPerson) and Web/src/hands.js (Hands) once more, sum by sum, together with the part of the browser's animation mixer that they use. Tests: Game/NRHandsCheck.cpp, held against the browser itself.
// Frame: that of the browser's hand camera. Metres, x right, y up, the gaze along -z, the eye at 0. NRHands.cpp turns it into Unreal's.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iterator>
#include <vector>

namespace nrh {

struct V3 { double X = 0, Y = 0, Z = 0; V3() = default; constexpr V3(double A, double B, double C) : X(A), Y(B), Z(C) {} constexpr explicit V3(const double* P) : X(P[0]), Y(P[1]), Z(P[2]) {} V3 operator+(const V3& O) const { return {X + O.X, Y + O.Y, Z + O.Z}; } V3 operator-(const V3& O) const { return {X - O.X, Y - O.Y, Z - O.Z}; } V3 operator*(double K) const { return {X * K, Y * K, Z * K}; } double Dot(const V3& O) const { return X * O.X + Y * O.Y + Z * O.Z; } V3 Cross(const V3& O) const { return {Y * O.Z - Z * O.Y, Z * O.X - X * O.Z, X * O.Y - Y * O.X}; } double Length() const { return std::sqrt(Dot(*this)); } V3 Unit() const { const double L = Length(); return L > 0 ? *this * (1 / L) : *this; } };
struct Quat { double X = 0, Y = 0, Z = 0, W = 1;
	Quat operator*(const Quat& B) const { return {X * B.W + W * B.X + Y * B.Z - Z * B.Y, Y * B.W + W * B.Y + Z * B.X - X * B.Z, Z * B.W + W * B.Z + X * B.Y - Y * B.X, W * B.W - X * B.X - Y * B.Y - Z * B.Z}; }
	V3 operator*(const V3& V) const { const V3 U{X, Y, Z}, T = U.Cross(V) * 2.0; return V + T * W + U.Cross(T); }
	Quat Back() const { return {-X, -Y, -Z, W}; }
	static Quat About(const V3& Axis, double A) { const double S = std::sin(A / 2); return {Axis.X * S, Axis.Y * S, Axis.Z * S, std::cos(A / 2)}; }
	static Quat Turned(double RX, double RY, double RZ) { return About({0, 1, 0}, RY) * About({1, 0, 0}, RX) * About({0, 0, 1}, RZ); } // the order 'YXZ'
	static Quat Axes(const V3& A, const V3& B, const V3& C) { // from three columns
		const double T = A.X + B.Y + C.Z; if (T > 0) { const double S = 0.5 / std::sqrt(T + 1); return {(B.Z - C.Y) * S, (C.X - A.Z) * S, (A.Y - B.X) * S, 0.25 / S}; }
		if (A.X > B.Y && A.X > C.Z) { const double S = 2 * std::sqrt(1 + A.X - B.Y - C.Z); return {0.25 * S, (B.X + A.Y) / S, (C.X + A.Z) / S, (B.Z - C.Y) / S}; }
		if (B.Y > C.Z) { const double S = 2 * std::sqrt(1 + B.Y - A.X - C.Z); return {(B.X + A.Y) / S, 0.25 * S, (C.Y + B.Z) / S, (C.X - A.Z) / S}; }
		const double S = 2 * std::sqrt(1 + C.Z - A.X - B.Y); return {(C.X + A.Z) / S, (C.Y + B.Z) / S, 0.25 * S, (A.Y - B.X) / S}; }
};
inline Quat Between(const Quat& A, Quat B, double T) { // the short way round, as the browser's slerpFlat
	if (T == 0) return A; if (T == 1) return B; if (A.X == B.X && A.Y == B.Y && A.Z == B.Z && A.W == B.W) return A;
	double S = 1 - T; const double Cos = A.X * B.X + A.Y * B.Y + A.Z * B.Z + A.W * B.W, Dir = Cos >= 0 ? 1 : -1, Sq = 1 - Cos * Cos; const double T0 = T, S0 = S; if (Sq > 2.220446049250313e-16) { const double Sin = std::sqrt(Sq), Len = std::atan2(Sin, Cos * Dir); S = std::sin(S * Len) / Sin; T = std::sin(T * Len) / Sin; }
	const double D = T * Dir; Quat Q{A.X * S + B.X * D, A.Y * S + B.Y * D, A.Z * S + B.Z * D, A.W * S + B.W * D}; if (S == S0 && T == T0) { const double F = 1 / std::sqrt(Q.X * Q.X + Q.Y * Q.Y + Q.Z * Q.Z + Q.W * Q.W); Q = {Q.X * F, Q.Y * F, Q.Z * F, Q.W * F}; } return Q; }
inline V3 Mix(const V3& A, const V3& B, double T) { return A * (1 - T) + B * T; }
struct Pose { V3 P; Quat Q; Pose operator*(const Pose& B) const { return {Q * B.P + P, Q * B.Q}; } Pose Back() const { const Quat I = Q.Back(); return {I * (P * -1.0), I}; } V3 operator*(const V3& V) const { return Q * V + P; } };

struct NodeDef { const char* Name; int Over; double P[3], Q[4]; };
struct Track { uint16_t Node, Turns, Keys; uint32_t At; }; // Turns: 1 a turn, 0 a place. At: first word, the times first
struct ClipDef { const char* Name; int First, Count; double Length, Long; bool bLoop; double Hit, Release; int Items; }; // Items: one bit each in the order of Items[], then shell, loader, spent
struct GunDef { const char* Name; double Muzzle[3], Port[3], HipP[3], HipQ[4], AimP[3], AimQ[4]; };
struct BoneDef { const char* Name; double P[3], Q[4]; };
using ViewDef = const char*;
extern const uint64_t Words[]; extern const Track Tracks[];
#include "Game/NRHandsData.inl"

constexpr bool Same(const char* A, const char* B) { while (*A && *A == *B) { ++A; ++B; } return *A == *B; }
constexpr int NodeOf(const char* Name) { for (int K = 0; K < NodeCount; ++K) if (Same(Nodes[K].Name, Name)) return K; return -1; }
constexpr int GunNode = NodeOf("gun"), HandR = NodeOf("hand_r"), HandL = NodeOf("hand_l"), WheelNode = NodeOf("item_wheel"), JemmyNode = NodeOf("item_jemmy"), CordNode = NodeOf("item_cord");
static_assert(GunNode >= 0 && HandR >= 0 && HandL >= 0 && WheelNode >= 0 && JemmyNode >= 0 && CordNode >= 0, "make_hands.py wrote other nodes");
enum EItem : int { IMask = 1, IDrill = 2, IJemmy = 4, ICord = 8, IBag = 16, IWheel = 32, IKey = 64, IShell = 128, ILoader = 256, ISpent = 512 };
constexpr double Pi = 3.141592653589793;
inline double Smooth(double K) { K = std::clamp(K, 0.0, 1.0); return K * K * (3 - 2 * K); }
inline double EaseOf(double R, double Dt) { return 1 - std::exp(-R * Dt); }
inline double Lerp(double A, double B, double K) { return A + (B - A) * K; }

// ---- clips ----
class Mixer { // runs any number of clips at once and lays them over each other by weight
public:
	struct Act { bool bOn = false, bEnabled = true, bPaused = false, bFade = false, bOnce = false; double Time = 0, Speed = 1, Long = 0, FadeAt = 0, FadeFor = 0, FadeFrom = 0, FadeTo = 0; int Loops = -1; };
	Act Acts[ClipCount]; Pose At[NodeCount];
	Mixer() { for (int K = 0; K < NodeCount; ++K) Rest[K] = At[K] = {V3(Nodes[K].P), {Nodes[K].Q[0], Nodes[K].Q[1], Nodes[K].Q[2], Nodes[K].Q[3]}}; for (int K = 0; K < ClipCount; ++K) { Acts[K].bOnce = !Clips[K].bLoop; Acts[K].Long = Clips[K].Long; } }
	void Start(int I, double Time, double Speed) { Act& A = Acts[I]; A.bPaused = false; A.bEnabled = true; A.Time = Time; A.Loops = -1; A.bFade = false; A.Speed = Speed; if (!A.bOn) { A.bOn = true; Order.push_back(I); Use(I, 1); } }
	void Fade(int I, double From, double To, double For) { Act& A = Acts[I]; A.bFade = true; A.FadeAt = Now; A.FadeFor = For; A.FadeFrom = From; A.FadeTo = To; }
	void Stop(int I) { Act& A = Acts[I]; if (!A.bOn) return; A.bOn = false; A.bFade = A.bPaused = false; A.bEnabled = true; A.Time = 0; A.Loops = -1; const auto P = std::find(Order.begin(), Order.end(), I); *P = Order.back(); Order.pop_back(); Use(I, -1); }
	void Step(double Dt) {
		Now += Dt; std::fill(std::begin(Sum), std::end(Sum), 0.0);
		for (size_t K = 0; K < Order.size(); ++K) { const int I = Order[K]; Act& A = Acts[I]; if (!A.bEnabled) { Weigh(A); continue; } const double T = Tick(A, A.bPaused ? 0 : Dt * A.Speed), W = Weigh(A); if (W > 0) Lay(I, T, W); }
		for (int K = 0; K < NodeCount; ++K) for (int R = 0; R < 2; ++R) { const double W = Sum[K * 2 + R]; if (!Uses[K * 2 + R]) { if (Held[K * 2 + R]) { if (K != GunNode) Put(K, R, Rest[K]); Held[K * 2 + R] = false; } continue; } Held[K * 2 + R] = true; if (W < 1) { if (W <= 0) New[K * 2 + R] = Rest[K]; else if (R) New[K * 2 + 1].Q = Between(New[K * 2 + 1].Q, Rest[K].Q, 1 - W); else New[K * 2].P = Mix(New[K * 2].P, Rest[K].P, 1 - W); } Put(K, R, New[K * 2 + R]); }
	}
	int Running() const { return int(Order.size()); }
private:
	std::vector<int> Order; Pose Rest[NodeCount], New[NodeCount * 2]; double Sum[NodeCount * 2] = {}, Now = 0; bool Held[NodeCount * 2] = {}; int Uses[NodeCount * 2] = {};
	void Put(int K, int R, const Pose& P) { if (R) At[K].Q = P.Q; else At[K].P = P.P; }
	void Use(int I, int N) { for (int T = 0; T < Clips[I].Count; ++T) { const Track& Q = Tracks[Clips[I].First + T]; Uses[Q.Node * 2 + Q.Turns] += N; } }
	double Weigh(Act& A) const { if (!A.bEnabled) return 0; if (!A.bFade) return 1; double V; if (Now >= A.FadeAt + A.FadeFor) V = A.FadeTo; else { const double K = (Now - A.FadeAt) / A.FadeFor; V = A.FadeFrom * (1 - K) + A.FadeTo * K; } if (Now > A.FadeAt + A.FadeFor) { A.bFade = false; if (V == 0) A.bEnabled = false; } return V; }
	static double Tick(Act& A, double Dt) {
		double T = A.Time + Dt; if (Dt == 0) return T;
		if (A.bOnce) { A.Loops = std::max(A.Loops, 0); if (T >= A.Long) { T = A.Long; A.bPaused = true; } else if (T < 0) { T = 0; A.bPaused = true; } A.Time = T; return T; }
		if (T >= A.Long || T < 0) T -= A.Long * std::floor(T / A.Long); A.Time = T; return T; }
	static uint16_t Word(size_t I) { return uint16_t(Words[I >> 2] >> (16 * (I & 3))); }
	static double Turn(size_t I) { return int16_t(Word(I)) / 32767.0; } static double Place(size_t I) { return int16_t(Word(I)) * 1e-4; }
	void Lay(int I, double T, double W) {
		for (int C = 0; C < Clips[I].Count; ++C) { const Track& Q = Tracks[Clips[I].First + C]; const size_t N = Q.Keys, V = size_t(Q.At) + N; size_t A = 0, B = N; const auto When = [&](size_t K) { return Word(size_t(Q.At) + K) / 15000.0; }; while (A < B) { const size_t M = (A + B) / 2; if (When(M) <= T) A = M + 1; else B = M; } // A: first key after T
			size_t K0 = A ? A - 1 : 0, K1 = K0; double F = 0; if (A && A < N) { K1 = A; F = (T - When(K0)) / (When(K1) - When(K0)); } const size_t S = size_t(Q.Node) * 2 + Q.Turns; const double Was = Sum[S], All = Was + W;
			if (Q.Turns) { const auto At_ = [&](size_t K) { return Quat{Turn(V + K * 4), Turn(V + K * 4 + 1), Turn(V + K * 4 + 2), Turn(V + K * 4 + 3)}; }; const Quat X = K0 == K1 ? At_(K0) : Between(At_(K0), At_(K1), F); New[S].Q = Was == 0 ? X : Between(New[S].Q, X, W / All); }
			else { const auto At_ = [&](size_t K) { return V3{Place(V + K * 3), Place(V + K * 3 + 1), Place(V + K * 3 + 2)}; }; const V3 X = K0 == K1 ? At_(K0) : Mix(At_(K0), At_(K1), F); New[S].P = Was == 0 ? X : Mix(New[S].P, X, W / All); }
			Sum[S] = All; }
	}
};

// ---- arms, guns and held things: FirstPerson of crew_kit.js ----
constexpr const char* GunNames[14] = {"alderman", "harbor", "riveter", "longshore", "sparrow", "courier", "doorman", "canal", "nightowl", "magistrate", "typist", "stevedore", "ridgeback", "foundry"}; // the rules know the first four
static_assert(std::size(Guns) == std::size(GunNames), "make_hands.py wrote other guns");
constexpr bool OneHanded(int G) { return G == 0 || G == 4 || G == 5 || G == 8 || G == 9; }
class Arms {
public:
	Mixer M; int G = -1, Cur = -1, Shown = 0; double Aim = 0; const char* Base = "idle"; const char* Key = ""; V3 SwayP; Quat SwayQ; double SwayEye = 1, Lever = -1, Strain = 0, Wind = -1, Rung = -1, Takes = 0; bool bGun = false; // Key: the short name of the clip that runs. Shown: EItem. bGun: the gun itself is drawn
	Pose Out[NodeCount]; Pose Limb[2][3]; // Out: every node under the eye. Limb: right and left, upper arm, lower arm, wrist
	static int Find(const char* A, const char* B) { char N[48]; size_t L = 0; for (const char* C = A; *C && L < 40; ++C) N[L++] = *C; if (L) N[L++] = '_'; for (const char* C = B; *C && L < 47; ++C) N[L++] = *C; N[L] = 0; for (int K = 0; K < ClipCount; ++K) if (!std::strcmp(Clips[K].Name, N)) return K; return -1; }
	int ClipOf(const char* K) const { const int I = G >= 0 ? Find(GunNames[G], K) : -1; return I >= 0 ? I : Find("", K); }
	bool Has(const char* K) const { return ClipOf(K) >= 0; } double Length(const char* K) const { const int I = ClipOf(K); return I < 0 ? 1.0 : Clips[I].Length; }
	bool Is(const char* K) const { return Cur >= 0 && !std::strcmp(Key, K); } bool Busy() const { return Cur >= 0 && !Clips[Cur].bLoop; }
	double Time() const { return Cur < 0 ? 0 : M.Acts[Cur].Time; } void SetTime(double T) { if (Cur >= 0) M.Acts[Cur].Time = T; }
	void Gun(int I) { G = I; bGun = I >= 0; Shown &= ~(IShell | ISpent | ILoader); if (I >= 0) Play("idle", 0); }
	void Play(const char* K, double Fade = 0.10, double Seconds = 0, double At_ = 0, const char* Next = nullptr) {
		const int I = ClipOf(K); if (I < 0) return; const ClipDef& C = Clips[I]; const int Old = Cur; const double Speed = Seconds > 0 ? C.Length / Seconds : 1.0; if (Old == I && C.bLoop) { M.Acts[I].Speed = Speed; return; }
		if (!std::strncmp(C.Name, "free_", 5)) bGun = false; else if (G >= 0) bGun = true; Shown = C.Items;
		M.Start(I, At_, Speed); if (Old >= 0 && Old != I) { if (Fade > 0) { M.Fade(I, 0, 1, Fade); M.Fade(Old, 1, 0, Fade); } else M.Stop(Old); } Cur = I; Key = K; Then = Next; }
	void Scrub(const char* K, double T, double Fade = 0.10) { if (!Is(K)) Play(K, Fade); if (Cur < 0) return; M.Acts[Cur].bPaused = true; M.Acts[Cur].Time = std::min(Clips[Cur].Length - 1e-4, std::max(0.0, T)); }
	void Update(double Dt, double Aim_) {
		Aim = Aim_; M.At[GunNode] = Raw; M.Step(Dt); Raw = M.At[GunNode]; if (Lever >= 0) Pry(); Lever = Wind = Rung = -1; if (Cur >= 0) { const char* N = Clips[Cur].Name; const double At_ = M.Acts[Cur].Time; if (Same(N, "free_drill_place")) Uncross(At_); else if (Same(N, "free_rope")) Bind(At_); else if (Same(N, "free_bag_lift") || Same(N, "free_bag_hold")) Strap(0); else if (Same(N, "free_bag_throw")) Strap(At_); }
		if (Cur >= 0 && !Clips[Cur].bLoop && M.Acts[Cur].Time >= Clips[Cur].Length - 1e-5) { const char* N = Then ? Then : G >= 0 ? Base : Key; Play(N, .12); }
		Pose W = Raw; const double K = Aim * Aim * (3 - 2 * Aim);
		if (G >= 0 && K > 0) { // keep the movement of the clip, move its rest pose from hip to eye
			const GunDef& D = Guns[G]; const Pose Hip{V3(D.HipP), {D.HipQ[0], D.HipQ[1], D.HipQ[2], D.HipQ[3]}}; Pose R = Hip.Back() * W; const double Hush = (Cur < 0 || Clips[Cur].bLoop ? .94 : .6) * K; R.P = R.P * (1 - Hush); R.Q = Between(R.Q, Quat{}, Hush); // breath must not carry the sights off the mark
			const V3 B = V3(D.HipP) + (V3(D.AimP) - V3(D.HipP)) * K; const Quat Q = Between(Hip.Q, {D.AimQ[0], D.AimQ[1], D.AimQ[2], D.AimQ[3]}, K); W = {Q * R.P + B, Q * R.Q}; }
		const V3 E = SwayQ * (W.P * SwayEye); W.P = W.P * (1 - SwayEye) + E + SwayP; W.Q = SwayQ * W.Q; Gun_ = W; Bend(false); Bend(true); Chain(); }
	V3 World(const double* P) const { return Gun_ * V3(P); }
	/** Both hands at a place of their own, without a clip: right and left wrist under the eye, and how far fingers and thumb are bent, 0..1. For the workbench. */
	void Lay(const Pose (&Wrist)[2], const double (&Bent)[2][2]) {
		Gun_ = {}; for (int K = 0; K < NodeCount; ++K) M.At[K] = {V3(Nodes[K].P), {Nodes[K].Q[0], Nodes[K].Q[1], Nodes[K].Q[2], Nodes[K].Q[3]}}; M.At[HandR] = Wrist[0]; M.At[HandL] = Wrist[1];
		for (int K = 0; K < NodeCount; ++K) { const char* N = Nodes[K].Name; const size_t L = std::strlen(N); if (L < 9 || N[L - 2] != '_' || N[L - 4] != '_' || (N[L - 1] != 'r' && N[L - 1] != 'l')) continue; const int J = N[L - 3] - '1', S = N[L - 1] == 'l'; if (J < 0 || J > 2) continue; const bool bThumb = !std::strncmp(N, "thumb", 5); if (!bThumb && std::strncmp(N, "index", 5) && std::strncmp(N, "middle", 6) && std::strncmp(N, "ring", 4) && std::strncmp(N, "pinky", 5)) continue;
			static constexpr double Far[2][3] = {{.95, 1.05, .70}, {.35, .55, .50}}; M.At[K].Q = M.At[K].Q * Quat::About({0, 1, 0}, Far[bThumb][J] * Bent[S][bThumb]); }
		Aim = 0; Bend(false); Bend(true); Chain(); }
	const Pose& GunPose() const { return Gun_; }
	bool Emptied() const { return Cur >= 0 && !std::strncmp(Key, "reload", 6) && M.Acts[Cur].Time < 1.2; } // a revolver throws out cases without bullets; the new rounds are in later than that
	const Pose& Bone(int K) const { // where a bone of SK_Arms is. The arm itself is bent, not played: its nodes of the same name only hold the rest
		const char* N = Bones[K].Name; const int S = N[std::strlen(N) - 1] == 'l'; for (int L = 0; L < 3; ++L) if (!std::strncmp(N, L == 0 ? "upperarm" : L == 1 ? "lowerarm" : "twist", L == 2 ? 5 : 8)) return Limb[S][L]; return Out[NodeOf(N)]; }
	bool Sees(int View) const { // is this model of the first-person view drawn?
		const char* N = Views[View]; for (int K = 0; K < int(std::size(GunNames)); ++K) { const size_t L = std::strlen(GunNames[K]); if (std::strncmp(N, GunNames[K], L)) continue; const char* T = N + L; return G == K && bGun && (!std::strcmp(T, "_shell") ? (Shown & IShell) != 0 : !std::strcmp(T, "_loader") ? (Shown & ILoader) != 0 : !std::strcmp(T, "_spent") ? (Shown & ISpent) != 0 : !std::strcmp(T, "_tips") ? !Emptied() : true); }
		for (int K = 0; K < 7; ++K) if (!std::strncmp(N, "item_", 5) && !std::strncmp(N + 5, Items[K], std::strlen(Items[K]))) return (Shown >> K & 1) != 0; return false; }
private:
	const char* Then = nullptr; Pose Raw, Gun_;
	void Uncross(double At_) { // the clip of the drill was made with crossed arms: the right hand did the work of the left one and hid everything behind its sleeve. They change places until both let go, 3.35 s in
		const double K = Smooth((At_ - 3.35) / .3); if (K >= 1) return; const Pose R = M.At[HandR], L = M.At[HandL]; M.At[HandR] = {Mix(L.P, R.P, K), Between(L.Q, R.Q, K)}; M.At[HandL] = {Mix(R.P, L.P, K), Between(R.Q, L.Q, K)};
		for (int A = 0; A < NodeCount; ++A) if (const int B = Twin(A); B >= 0) { const Quat FR = M.At[B].Q, FL = M.At[A].Q; M.At[B].Q = Between(Flip(FL), FR, K); M.At[A].Q = Between(Flip(FR), FL, K); } }
	void Strap(double At_) { // the clips of the bag were made for a bag turned round: the right hand held the strap with its fingers toward his own chest. It is turned about its back, so the strap stays where it is; while he throws, it joins the clip again as the bag leaves the hand
		const double K = Smooth((At_ - .20) / .15); if (K >= 1) return; Pose& R = M.At[HandR]; Pose& L = M.At[HandL]; const Pose Was = R; R.P = Mix(Was.P + Was.Q * V3{.15, 0, 0}, Was.P, K); R.Q = Between(Was.Q * Quat::About({0, 0, 1}, Pi), Let, K); L.P.X = Mix({-.24, 0, 0}, L.P, K).X; } // the left one belongs on the left side
	static constexpr Quat Let{.251, -.581, -.514, -.579}; // the right hand of that clip at .36 s
	void Bind(double At_) { // tying: the coil lies between both hands and goes with them. In the clip it stood still in the air between two empty fists
		const double K = Smooth(At_ / .28) * (1 - Smooth((At_ - 1.27) / .2)); if (K <= 0) return; const double A = .42 * std::sin((At_ - .28) * 2 * Pi / .5) * Smooth((At_ - .2) / .2), Pull = .012 * std::fabs(std::sin((At_ - .28) * 2 * Pi / .5));
		const Pose Coil{{0, M.At[CordNode].P.Y + .03, -.43 + Pull}, Quat::About({0, 0, 1}, A)}; M.At[CordNode] = Coil * Pose{{}, Quat::Axes({0, 0, 1}, {-1, 0, 0}, {0, -1, 0})};
		for (const int H : {HandR, HandL}) { Pose& W = M.At[H]; const double Side = H == HandR ? 1 : -1; const Pose On = Coil * Pose{{.116 * Side, .010, .065}, W.Q}; W = {Mix(W.P, On.P, K), Between(W.Q, On.Q, K)}; } }
	static Quat Flip(const Quat& F) { return {-F.X, F.Y, -F.Z, F.W}; } // a finger of one hand on the other
	static int Twin(int K) { // the right finger for a left one, else -1
		static const std::vector<int> Of = [] { std::vector<int> V(NodeCount, -1); for (int A = 0; A < NodeCount; ++A) { const char* N = Nodes[A].Name; const size_t L = std::strlen(N); if (Nodes[A].Over < 0 || L < 9 || N[L - 1] != 'l' || N[L - 2] != '_' || N[L - 4] != '_') continue; for (int B = 0; B < NodeCount; ++B) if (std::strlen(Nodes[B].Name) == L && !std::strncmp(Nodes[B].Name, N, L - 1) && Nodes[B].Name[L - 1] == 'r') V[size_t(A)] = B; } return V; }();
		return Of[size_t(K)]; }
	void Pry() { // both hands on the bar, its claw in the crack: no clip does that, so the grip of the blow (right hand) is laid along the bar and mirrored for the left. Lever: 0 the claw sits, 1 pulled as far as it goes. Set anew for every picture
		V3 Tip{-.150 + .012 * Lever, -.045, -.64}, Z = (V3{.26, -.36, .89} * (1 - Lever) + V3{.66, -.42, .62} * Lever).Unit(), Y{-.75, .6, 0};
		if (Wind >= 0) { const double C = std::cos(Wind), E = std::sin(Wind); Tip = {-.06, -.07, -.66}; Z = V3{.20 + .22 * C, -.36 - .22 * E, .89}.Unit(); Y = {C, -E, 0}; } /* the shutter: the same bar as a crank, its end goes round */ Y = (Y - Z * Y.Dot(Z)).Unit(); Pose Bar; Bar.Q = Quat::Axes(Y.Cross(Z), Y, Z); Bar.P = Tip - Bar.Q * V3{0, .07, -.24}; Bar.P.Y += Strain;
		const V3 Up = V3{0, 1, 0} - Z * Z.Y; const V3 Side = Up.Unit().Cross(Z); const Pose Flat{Bar.P, Quat::Axes(Side, Up.Unit(), Z)}; // the hands lie on it from above, however the claw is turned
		const Quat Half = Quat::About({0, 1, 0}, Pi), Grip{-.701, -.056, -.126, .700}; const Quat Q = Half * Grip; const auto Turn = [&](double A, double At_) { return Flat * Pose{{0, 0, At_}, Quat::About({0, 0, 1}, A)}; };
		if (Rung >= 0 && Takes < 1) Bar.P.Y -= .7 * (1 - Smooth(Takes)); // up the ladder first, hand over hand; then the bar comes up
		M.At[JemmyNode] = Bar; M.At[HandR] = Turn(-.35, .165) * Pose{{.067, .030, -.045}, Q}; M.At[HandL] = Turn(.35, .045) * Pose{{-.067, .030, -.045}, {-Q.Y, -Q.X, Q.W, Q.Z}}; // mirrored across the bar
		if (Rung >= 0 && Takes < 1) for (const int H : {HandR, HandL}) { const double E = H == HandR ? 1 : -1, U = std::fmod(Rung + (H == HandR ? 0 : .5), 1.0), High = U < .58 ? 1 - U / .58 : Smooth((U - .58) / .42), Off = U < .58 ? 0 : std::sin((U - .58) / .42 * Pi);
			const V3 Zr{-E, 0, 0}; const Pose Step{{.075 * E, -.33 + .30 * High, -.60 + .08 * Off}, Quat::Axes(V3{0, 1, 0}.Cross(Zr), {0, 1, 0}, Zr)}; const Pose On = H == HandR ? Step * Pose{{.067, .030, -.045}, Q} : Step * Pose{{-.067, .030, -.045}, {-Q.Y, -Q.X, Q.W, Q.Z}};
			Pose& W = M.At[H]; const double K = Smooth(Takes); W = {Mix(On.P, W.P, K), Between(On.Q, W.Q, K)}; }
		for (int K = 0; K < NodeCount; ++K) if (const int R = Twin(K); R >= 0) M.At[K].Q = Flip(M.At[R].Q); }
	void Bend(bool bLeft) { // the same rule as limb() in Art/kit/arsenal.py; while aiming the right elbow hangs lower, so the sleeve stays out of the sights
		const Pose W = Gun_ * M.At[bLeft ? HandL : HandR]; const V3 H = W.P, HX = W.Q * V3{1, 0, 0}, HY0 = W.Q * V3{0, 1, 0}; const double K = bLeft ? 0 : Aim, Reach = (Upper + Fore) * .975; V3 S(Shoulder[bLeft]); S.Y -= .34 * K; V3 D = H - S; if (D.Length() > Reach) { S = H - D.Unit() * Reach; D = H - S; }
		const double L = std::max(D.Length(), .12); const V3 U = D.Unit(); V3 P = V3(Pole[bLeft]) * (.45 + 1.4 * K) + (H - HX * Fore - S) * (1 / Upper); P = (P - U * P.Dot(U)).Unit(); const double Ca = std::clamp((Upper * Upper + L * L - Fore * Fore) / (2 * Upper * L), -1.0, 1.0); const V3 E = S + U * (Upper * Ca) + P * (Upper * std::sqrt(1 - Ca * Ca));
		const V3 X = (H - E).Unit(); V3 Y = P * (bLeft ? 1 : -1); Y = (Y - X * Y.Dot(X)).Unit(); const V3 Z = X.Cross(Y), HY = HY0 - X * HY0.Dot(X); const double A = HY.Length() > .15 ? std::atan2(HY.Dot(Z), HY.Dot(Y)) : 0; const Quat Q = Quat::Axes(X, Y, Z); const V3 XU = (E - S).Unit(), YU = (Y - XU * Y.Dot(XU)).Unit();
		Limb[bLeft][0] = {S, Quat::Axes(XU, YU, XU.Cross(YU))}; Limb[bLeft][1] = {E, Q * Quat::About({1, 0, 0}, A * .35)}; Limb[bLeft][2] = {H, Q * Quat::About({1, 0, 0}, A * .85)}; }
	void Chain() { for (int K = 0; K < NodeCount; ++K) Out[K] = Nodes[K].Over < 0 ? M.At[K] : K == GunNode ? Gun_ : Out[Nodes[K].Over] * M.At[K]; }
};

inline const char* TryClip = nullptr; inline double TryAt = 0; // nr.Gun of the tester: a move held still at one moment, 0..1

// ---- the whole player: Hands of hands.js ----
struct Body { // what the hands have to know in one picture
	double Masked = 0, Mask = 0, Roam = 0, Gray = 0, Aiming = 0, AimIn = 0, Climb = 0, Slide = 0, Down = 0, InCar = 0, Dial = 0, Stage = 1, Taken = 0, Stun = 0, Crouched = 0, BagKind = 0, Wait = 0, Air = 0, Speed = 0, VelX = 0, VelY = 0, EyeH = 1.62, Floor = 0, Lean = 0, Stride = 0, Sprinting = 0, Busy = 0, ReloadLeft = 0, ReloadTime = 1, Mag = 1;
	int Gun = 0, BusyKind = 0; double LookX = 0, LookY = 0, Ahead = 9, MaskOver = 0, Yaw = 0, Pitch = 0, Roll = 0; // Look: what the mouse turned in this picture, radians. MaskOver: 0..1 how far the mask still slides over the eyes. Yaw Pitch Roll: of the eye
	double Entering = 0, Into = 1, Steer = 0, WheelX = 0, WheelY = 0, WheelZ = 0, WheelYaw = 0, WheelPitch = 0, WheelRoll = 0, EyeX = 0, EyeY = 0, EyeZ = 0; bool bDrives = false, bSeat = true; // Wheel: the driver's head at rest, bolted to the car, in the world of the browser (y up, z south); Eye the same for the camera
	bool bLess = false, bBob = true, bHid = false; };
struct Feel { double Kick[3], Weight, Low; }; // Kick: back, up and roll that a shot adds to its clip. Weight: how far the gun trails behind the body. Low: length that has to fit in front of a wall, metres
constexpr Feel Feels[14] = {{{.020, .060, .05}, .8, .62}, {{.034, .050, .035}, 1.15, .98}, {{.009, .013, .012}, 1.2, .92}, {{.030, .045, .03}, 1.25, 1.0}, {{.012, .030, .03}, .6, .50}, {{.018, .050, .04}, .85, .64}, {{.038, .070, .05}, 1.0, .72}, {{.018, .026, .02}, 1.05, .92}, {{.007, .015, .015}, .75, .72}, {{.032, .095, .07}, 1.1, .68}, {{.010, .016, .020}, .8, .62}, {{.030, .055, .040}, 1.35, 1.0}, {{.040, .060, .035}, 1.2, 1.0}, {{.013, .019, .016}, 1.5, 1.0}};
struct Job { const char* Clip; double How, Up; }; // How: 0 the clip repeats, 1 it follows the job from end to end, over 1 that many blows, the last one lands as the job ends, below 0 the job is the part of the clip from a quarter to there. What is left of the clip then plays out by itself. Up: how far up they are held
inline const Job* JobOf(int Kind) { // by the number of the job (nr::EDo)
	static constexpr Job Use{"use", 0, .035}, Pry{"smash", 0, 0}, Crank{"smash", 0, 0}, J6{"smash", 4, .01}, J11{"key", -.8, .03}, J12{"revive", 0, .14}, J14{"drill_place", 1, 0}, J18{"smash", 1.01, .01}, J20{"bag_lift", -.7, .10}, J21{"bag_throw", -.45, .01}, J22{"rope", -.84, .07}, J24{"revive", 0, .11};
	switch (Kind) { case 3: case 4: case 5: return &Pry; /* back door, skylight, grate: the bar. See Arms::Pry */ case 7: return &Crank; case 6: return &J6; case 11: return &J11; case 12: case 13: return &J12; case 14: return &J14; case 18: return &J18; case 20: return &J20; case 21: return &J21; case 22: return &J22; case 24: return &J24; default: return Kind >= 3 && Kind <= 29 ? &Use : nullptr; } }

class Rig {
public:
	Arms A; int I = -1, Next = -1; const char* Mode = ""; double Ads = 0, Gate = 0, Kick = 0, Helm = 0; bool bVisible = false, bCar = false; Pose Root; // Root: where the frame of the hands stands under the camera; only the driver's is not zero
	std::function<double()> Dice = [] { return 0.5; }; // 0..1
	struct Spring { double K, D, X = 0, V = 0; void Step(double Dt) { const int N = int(std::ceil(Dt / .012)); const double H = N ? Dt / N : 0; for (int J = 0; J < N; ++J) { V += (-X * K - V * D) * H; X += V * H; } } } Lx{110, 17}, Ly{110, 17}, Kz{260, 20}, Kp{210, 17}, Kr{160, 14}, Kx{160, 14}, Drop{130, 15};
	bool Holds() const { return Is("gun"); } bool Is(const char* M) const { return !std::strcmp(Mode, M); } bool Scoped() const { return Holds() && I == 3 && Ads > .93; }
	void Reset() { Mode = ""; Gate = Near = Low = Brace = Ping = Crouch = Bag = T = Amp = StepAt = Vx = Vf = Ve = Wx = Wf = MaskP = Helm = Out = Rest = Door = 0; bWaited = bEye = bRel = bShot = bVault = false; Doing = nullptr; At = 0; Root = {}; bCar = false; Next = -1; Ads = 0; SinceShot = 9; for (Spring* S : {&Lx, &Ly, &Kz, &Kp, &Kr, &Kx, &Drop}) S->X = S->V = 0; }
	void Take(int G, bool bQuick) { if (Next == G || (I == G && Next < 0)) return; if (I == G) { Next = -1; if (Holds()) A.Play("draw", .05, .36, .05); return; } Next = G; const double Swap = bQuick ? .10 : .17; if (Holds()) { bRel = false; A.Play("away", .05, Swap); } Out = Swap; }
	void Shoot(int G) { // called before Update, so the gun moves in the same picture as the flash
		const double* K = Feels[G].Kick; const double S = Ads > .5 ? .55 : 1; if (!(I == G && A.G == G && Holds())) { I = G; A.Gun(G); Mode = "gun"; bRel = false; } Next = -1; Gate = 1; Rest = 0; A.Play("fire", A.Cur < 0 || A.Is("fire") || A.Is("idle") ? 0 : .05, 0, .012); A.SetTime(.012); bRel = false; bShot = true; Low = 0;
		Kz.V += K[0] * 26 * S; Kp.V += K[1] * 16 * S; Kr.V += Any() * K[2] * 16 * S; Kx.V += Any() * K[1] * 5 * S; SinceShot = 0; }
	void Heard(bool bLess) { Ping = .13; const double M = bLess ? .35 : 1; Kp.V += .5 * M; Kz.V += .35 * M; } // a press that has to wait for the hands: a short jolt says that it arrived
	void Dry() { if (Holds() && !bRel) A.Play("dry", .02); }
	void Strike() { if (Holds()) { bRel = false; A.Play("melee", .05); } }
	void Land(double V) { Drop.V -= V * 1.1; }
	void Toss(bool bFar) { static constexpr Job Far{"toss", -1, 0}, Down{"use", -1, .035}; Doing = bFar ? &Far : &Down; Mode = Doing->Clip; Gate = .6; Next = -1; At = bFar ? .09 : .1; Rest = bFar ? .5 : .55; bRel = false; Low = 0; } // throws a tool, or sets it down: the hands move in the very next picture
	void Point(bool bLess) { if (Holds() && !bRel && !bShot && Next < 0 && Ads < .3 && A.Has("point")) A.Play("point", .04, 0, .05); else Heard(bLess); }
	void ThrowBag() { if (Holds() && !bRel && !bShot) A.Play("carry_throw", .05, 0, .15); Bag = 0; }
	void Update(double Dt, const Body& S) {
		const double M = S.bLess ? .35 : 1, B = S.bBob ? M : 0; T += Dt; if (SinceShot == 0 && !bShot) Dry(); SinceShot += Dt;
		// one thing at a time: what is in the hands goes down before the next comes up, except for a shot, a mask and the wheel
		Door = Smooth(S.Entering * 1.6); const char* To = Want(S); const bool bGun = !std::strcmp(To, "gun"), bTo = *To != 0;
		if (!Is(To)) { const bool bFast = !*Mode || !std::strcmp(To, "steer") || Is("steer") || !std::strcmp(To, "vault"); Gate = bFast ? 0 : std::max(0.0, Gate - Dt / (S.BusyKind == 18 || S.BusyKind == 20 || S.BusyKind == 21 ? .06 : .13));
			if (Gate <= 0) { Mode = To; bRel = false; if (bGun) { I = Next >= 0 ? Next : S.Gun; Next = -1; A.Gun(I); A.Play("draw", 0, Feels[I].Low > .7 ? .42 : .34); Gate = 1; } else if (bTo) Gate = !std::strcmp(To, "mask_on") || !std::strcmp(To, "vault") || !std::strcmp(To, "steer") ? 1 : .01; } }
		else if (bTo && !bGun) Gate = std::min(1.0, Gate + Dt / .14);
		if (bGun && Holds() && Next < 0 && S.Gun != I && !bShot) Take(S.Gun, S.Down > 0);
		if (Next >= 0 && Holds() && (Out -= Dt) <= 0) { I = Next; Next = -1; A.Gun(I); A.Play("draw", 0, S.Down > 0 ? .24 : .36); }
		bVisible = *Mode != 0; if (!bVisible) { Settle(Dt, S); bShot = false; Ads = 0; return; }
		if (Is("steer")) { Drive(Dt, S); return; } Root = {}; bCar = false;
		Settle(Dt, S); if (Holds()) GunClips(Dt, S); else FreeClips(Dt, S); Posture(S, M, B); A.Update(Dt, Ads); bShot = false; }
	double Reached() const { return Gate; }
private:
	double Near = 0, Low = 0, Brace = 0, Ping = 0, Crouch = 0, Bag = 0, T = 0, Amp = 0, StepAt = 0, Vx = 0, Vf = 0, Ve = 0, Wx = 0, Wf = 0, Eye = 0, MaskP = 0, Out = 0, Rest = 0, At = 0, Door = 0, SinceShot = 9; bool bWaited = false, bEye = false, bRel = false, bShot = false, bVault = false, bEmpty = false; const Job* Doing = nullptr;
	double Any() { return Dice() * 2 - 1; }
	static double Swing(double U) { return U < .25 ? .20 * Smooth(U * 4) : U < .85 ? Lerp(.20, -.12, Smooth((U - .25) / .6)) : -.12 * (1 - (U - .85) / .15); } // between two blows: through, back up, down again
	static double Bump(double T_, double A_, double B_) { return T_ > 0 && T_ < 1 ? Smooth(T_ / A_) * (1 - Smooth((T_ - B_) / (1 - B_))) : 0; }
	const char* Want(const Body& S) const { if (S.bHid) return ""; /* in a hiding place the gun would stand in the gap he looks out of */ // what the hands should be doing: "gun", a free clip, or nothing
		if (S.bDrives && S.bSeat) return "steer"; if (S.bDrives || S.InCar > 0 || S.Dial > 0 || S.Stage > 3 || S.Taken > 0) return ""; const bool bM = S.Masked > 0; const double V = S.MaskOver;
		if (S.Mask > 0 && (!bM || S.Roam > 0 || S.Gray > 0)) return bM ? "mask_off" : "mask_on"; if ((V > 0 && V < .5 && !(bM && S.Aiming > 0)) || (!bM && MaskP > .02)) return bM || Is("mask_on") ? "mask_on" : "";
		if (S.Entering > .04 && !(S.Climb > 0) && !(S.Aiming > 0)) return "use"; const Job* J = S.BusyKind > 2 ? JobOf(S.BusyKind) : nullptr;
		if (Rest > 0 && Doing && Is(Doing->Clip) && (!(S.Aiming > 0) || Doing->How == -1) && !(S.Climb > 0) && !(S.Down > 0)) return Mode; if (S.Climb > 0) return bM ? "gun" : "vault"; return J ? J->Clip : bM ? "gun" : ""; }
	void GunClips(double, const Body& S) {
		if (TryClip && A.Has(TryClip)) { A.Scrub(TryClip, TryAt * A.Length(TryClip), 0); return; }
		const bool bClimb = S.Climb > 0, bBag = S.BagKind > 0, bFree = !A.Busy() || A.Is("carry_in") || A.Is("carry_out"), bQuiet = Next < 0 && !A.Is("draw") && !A.Is("away"); const bool bAim = S.Aiming > 0, bLoad = S.ReloadLeft > 0;
		if (S.Gun == I && bQuiet) { const double K = 1 - std::clamp(S.AimIn, 0.0, 1.0); Ads = 1 - K * K; } else Ads = Lerp(Ads, bAim && !bLoad && !bClimb && bQuiet ? 1 : 0, EaseOf(bAim && !bLoad && !bClimb && bQuiet ? 19 : 15, Dt_)); if (Ads < .001) Ads = 0; if (Ads > .999) Ads = 1;
		const bool bBusy = bAim || bLoad || SinceShot < .9 || S.Down > 0, bCarry = bBag && !bBusy && !bClimb, bRun = S.Sprinting > 0 && S.Speed > 3.8 && !bBusy && !bClimb && !(S.Slide > 0) && !bCarry; A.Base = bCarry ? "carry" : bRun ? "sprint" : "idle";
		if (bClimb) { A.Scrub("vault", S.Climb, .07); bVault = true; return; } if (bVault) { bVault = false; if (A.Is("vault")) A.Play(A.Base, .12); }
		if (bLoad && S.Gun == I && bQuiet) { // the clock of the rules drives the clip, so hands and magazine agree at any speed
			const double Long = std::max(.1, S.ReloadTime); const bool bFresh = !bRel, bShell = I == 1; if (bFresh) { bRel = true; bEmpty = S.Mag < 1; } const char* Id = bShell ? "reload_shell" : bEmpty ? "reload_empty" : "reload"; if (bFresh || !A.Is(Id)) A.Play(Id, bShell ? .17 : .10); A.Scrub(Id, (1 - S.ReloadLeft / Long) * A.Length(Id)); return; }
		if (bRel) { bRel = false; if (!bShot && !std::strncmp(A.Key, "reload", 6)) { if (I == 1) A.Play(bEmpty ? "reload_out_empty" : "reload_out", .08); else A.Play(A.Base, .14); } }
		if (bFree && bQuiet && !bShot) { if (bCarry && !A.Is("carry") && !A.Is("carry_in")) A.Play("carry_in", .05, 0, 0, "carry"); else if (!bCarry && (A.Is("carry") || A.Is("carry_in"))) A.Play("carry_out", .05); else if (!A.Busy() && !A.Is(A.Base)) A.Play(A.Base, !std::strcmp(A.Base, "sprint") ? .20 : .11); }
		if (A.Is("sprint")) A.Scrub("sprint", std::fmod(S.Stride, 1.0) * A.Length("sprint")); }
	void FreeClips(double Dt, const Body& S) {
		const double P = std::clamp(S.Busy, 0.0, 1.0), Hold = std::clamp(S.Mask / 1.2, 0.0, 1.0); Ads = 0; // 1.2: seconds the mask key is held, MaskTime in the rules
		if (Is("mask_on")) { if (S.Masked > 0) A.Scrub("free_mask_on", .92 + std::clamp(S.MaskOver / .5, 0.0, 1.0) * .28); else { MaskP = S.Mask > 0 ? Hold : std::max(0.0, MaskP - Dt * 3.2); A.Scrub("free_mask_on", MaskP * .92, 0); } if (S.Masked > 0) MaskP = 0; return; } MaskP = 0;
		if (Is("mask_off")) { A.Scrub("free_mask_off", Hold * A.Length("free_mask_off"), 0); return; } if (Is("vault")) { A.Scrub("free_vault", S.Climb, 0); return; }
		static constexpr const char* Free[] = {"free_use", "free_smash", "free_key", "free_revive", "free_drill_place", "free_bag_lift", "free_bag_throw", "free_rope", "free_toss"}; const char* Id = Free[0]; for (const char* F : Free) if (!std::strcmp(F + 5, Mode)) Id = F;
		const Job* J = JobOf(S.BusyKind); const double L = A.Length(Id), N = J ? J->How : 0; if (J && Is(J->Clip) && !(Rest > 0 && J != Doing)) { Doing = J; const double Hit = Clips[A.ClipOf(Id)].Hit, U = P * std::floor(N), K = std::min(std::floor(U), std::floor(N) - 1);
			At = N == 0 ? 0 : N == 1 ? P * L : N < 0 ? Lerp(.25, -N, P) * L : K < 1 ? U * Hit : Hit + Swing(U - K) * L; Rest = N != 0 && N != 1 && P > .4 ? L - At : 0; } else if (Rest > 0) { Rest -= Dt; At += Dt; }
		if (Doing && Doing->How == 0 && !std::strcmp(Doing->Clip, "smash") && Is("smash")) { // heaves: lean in slowly, hold, let go
			A.Scrub(Id, .245, 0); At = T - PryAt > .2 ? 0 : PryFor + Dt; PryAt = T; PryFor = At; const double C = 1.15, U = std::fmod(At, C) / C, Pull = U < .5 ? Smooth(U * 2) : U < .68 ? 1 : 1 - Smooth((U - .68) / .32); A.Lever = Pull * (.62 + .38 * P); if (S.BusyKind > 2) bWinds = S.BusyKind == 7; if (bWinds) A.Wind = PryFor * 6.2 + .35 * std::sin(PryFor * 6.2); if (S.BusyKind == 4) { A.Rung = PryFor / 1.35; A.Takes = std::clamp((P - .62) / .1, 0.0, 1.0); } A.Strain = Pull * std::sin(T * 52) * .0011; return; }
		if (Doing && Doing->How != 0 && Is(Doing->Clip)) A.Scrub(Id, At, 0); else if (!A.Is(Id)) A.Play(Id, 0); }
	void Drive(double Dt, const Body& S) { // the eye of the clips is the driver's head at rest, bolted to the car; the real camera leans away from it
		const double Turn = -S.Steer * 7, Hold = 1.05 * std::tanh(Turn / 1.05); Ads = 0; Helm = Hold; bCar = true; A.Scrub("free_steer", 1 + std::clamp(Hold / 1.2566, -1.0, 1.0) * .995, 0); A.SwayP = {}; A.SwayQ = {}; A.Update(Dt, 0);
		const Pose Spin{{}, Quat::About({0, 0, 1}, -(Turn - Hold))}; for (int K = 0; K < NodeCount; ++K) if (K == WheelNode || Nodes[K].Over == WheelNode) A.Out[K] = K == WheelNode ? A.Out[K] * Spin : A.Out[WheelNode] * A.M.At[K];
		const Pose Car{{S.WheelX, S.WheelY, S.WheelZ}, Quat::Turned(S.WheelPitch, S.WheelYaw, S.WheelRoll)}, Cam{{S.EyeX, S.EyeY, S.EyeZ}, Quat::Turned(S.Pitch, S.Yaw, S.Roll)}; Root = Cam.Back() * Car; bShot = false; }
	void Settle(double Dt, const Body& S) { // slow states of the body
		const double M = S.bLess ? .35 : 1, Cap = .06, Room = Feels[std::max(0, I)].Low; const auto L = [Dt](double& X, double To, double R) { X = Lerp(X, To, EaseOf(R, Dt)); }; Dt_ = Dt;
		L(Near, std::clamp((Room - S.Ahead) / .45, 0.0, 1.0), S.Ahead < Room ? 16 : 9); L(Low, S.Stun > 0 || (S.BusyKind > 2 && Holds()) ? 1 : 0, 12); L(Crouch, S.Crouched > 0 ? 1 : 0, 11); L(Bag, S.BagKind > 0 ? 1 : 0, 7); Ping = std::max(0.0, Ping - Dt); const bool bWait = S.Wait > 0; L(Brace, bWait || Ping > 0 ? 1 : 0, bWait || Ping > 0 ? 26 : 8); if (bWait && !bWaited) { Kp.V += .5 * M; Kz.V += .35 * M; } bWaited = bWait; L(Amp, S.Climb > 0 || S.Slide > 0 || S.Air > 0 ? 0 : std::clamp(S.Speed / 3.3, 0.0, 1.5), 9); StepAt = std::fmod(S.Stride, 1.0);
		Lx.V += std::clamp(S.LookX * 1.5, -Cap, Cap) * 9 * M; Ly.V += std::clamp(S.LookY * 1.5, -Cap, Cap) * 9 * M; for (Spring* Q : {&Lx, &Ly, &Kz, &Kp, &Kr, &Kx, &Drop}) Q->Step(Dt); Kick = Kp.X;
		const V3 R = Quat::Turned(S.Pitch, S.Yaw, S.Roll) * V3{1, 0, 0}; double N = std::hypot(R.X, R.Z); if (N == 0) N = 1; Vx = std::clamp((S.VelX * R.X - S.VelY * R.Z) / N, -7.0, 7.0); Vf = std::clamp((S.VelX * R.Z + S.VelY * R.X) / N, -7.0, 7.0); L(Wx, Vx, 10); L(Wf, Vf, 10);
		const double E = S.EyeH + S.Floor, U = !bEye || Dt <= 0 ? 0 : std::clamp((E - Eye) / Dt, -4.0, 4.0); Eye = E; bEye = true; L(Ve, std::fabs(U) > 3.9 && !(S.Air > 0) && !(S.Climb > 0) ? 0 : U, 16); }
	void Posture(const Body& S, double M, double B) { // everything the body adds; each part fades out toward the sights
		const double K = Smooth(Ads), F = 1 - K, W = Feels[std::max(0, I)].Weight, w = Amp * B * (A.Is("sprint") ? .35 : 1) * (1 - K * .93) * (1 + Bag * .25), b = StepAt * 2 * Pi, Lag = F * .94 + .06, N = Near * F, R = 1 - Smooth(Gate), Lean = S.Lean * F, Br = Brace * F, Sl = Bump(S.Slide, .2, .7) * F * (1 - Br), Breath = std::sin(T * 1.7) * .0014 * M * F, Dn = S.Down > 0 ? 1 : 0, Dx = std::clamp((Wx - Vx) * .0075, -.028, .028) * M * F * W, Dz = std::clamp((Vf - Wf) * .006, -.022, .022) * M * F * W;
		const double C = b - .55, X = -std::sin(C) * .0075 * w + Lx.X * .16 * Lag + Dx + N * .03 - Lean * .03, Y = -(.5 + .5 * std::cos(2 * C)) * .0095 * w + .004 * w + Breath - Ly.X * .13 * Lag + Drop.X * .022 * F - std::clamp(Ve * .0075, -.026, .026) * M * F - N * .050 - Low * .24 - R * .26 + Crouch * .006 * F - Bag * .006 * F + Sl * .012 + Br * .014, Z = Kz.X * .5 + Dz + N * .06 + Crouch * .012 * F + R * .05;
		const double RX = Kp.X * .34 * (1 - K * .6) + Drop.X * .05 * F + N * .80 - Low * .7 - R * .75 - Ly.X * .5 * F + std::cos(2 * C) * .006 * w + std::clamp(Ve, -3.0, 3.0) * .010 * M * F + Sl * .06 - Dn * .02 * F, RY = Lx.X * .55 * F + Kx.X * .5 * F - N * .10 - std::sin(C) * .009 * w, RZ = Kr.X * .5 * (1 - K * .7) - Lx.X * .9 * F - Wx * .0085 * M * F + Crouch * .055 * F - Lean * .30 + Sl * .20 - N * .06 - std::sin(C) * .010 * w;
		const double U = bRel && I == 0 ? 1 - S.ReloadLeft / std::max(.1, S.ReloadTime) : 0, Tip = Smooth(std::clamp((U - .06) / .10, 0.0, 1.0)) * (1 - Smooth(std::clamp((U - .30) / .09, 0.0, 1.0))); // the revolver: the arm that empties it stays under the crosshair
		A.SwayEye = K; A.SwayP = {X + Tip * .04, Y - Tip * .125, Z}; A.SwayQ = Quat::Turned(RX, RY, RZ);
		if (!Holds()) { const double Up = Doing && Is(Doing->Clip) ? Doing->Up : Is("use") ? .035 : 0; A.SwayP = {X * .5, Drop.X * .02 - R * .30 + Up + Door * .05 + Brace * .022, -Door * .13 + Kz.X * .5}; A.SwayQ = Quat::Turned(-R * .3 + Kp.X * .34, 0, 0); A.SwayEye = 0; } }
	double Dt_ = 0, PryAt = -9, PryFor = 0; bool bWinds = false;
};

// Where a point of the hands' own picture lies in the world: it is drawn with another lens (Fov, tangent of half the height), so the same spot of the screen is looked up through the eye's lens and pushed out to the distance Far.
inline V3 Through(const V3& P, double HandTan, double EyeTan, double Far) { const double Z = std::max(1e-4, -P.Z), K = EyeTan / HandTan; return V3{P.X / Z * K, P.Y / Z * K, -1}.Unit() * Far; }

} // namespace nrh
