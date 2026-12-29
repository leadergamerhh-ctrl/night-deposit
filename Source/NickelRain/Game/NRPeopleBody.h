// People in Unreal, the part without Unreal in it: the skeleton, how a pose becomes bones, and the coat.
// A copy of the figure in Art/kit/characters.py (JOINTS, solve, Coat). Game/NRPeopleCheck.cpp holds both together.
//
// Frame of a figure, the one it was modelled in: metres, +x to his left, -y ahead, +z up, the feet stand on z 0.
// A bone is never described by its own axes, only by how far it is turned away from the rest pose. So it does not matter how an importer lays its axes.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace nrp {

constexpr float Pi = 3.14159265f, Deg = Pi / 180.f;
inline float Clamp(float A, float Lo, float Hi) { return std::min(Hi, std::max(Lo, A)); }
inline float Clamp1(float A) { return Clamp(A, 0.f, 1.f); }
inline float Mix(float A, float B, float K) { return A + (B - A) * K; }
inline float Smooth(float A, float B, float T) { T = Clamp1((T - A) / (B - A)); return T * T * (3.f - 2.f * T); }
inline float Ease(float Rate, float Dt) { return 1.f - std::exp(-Rate * Dt); }
inline float Round(float A) { return std::remainder(A, 2.f * Pi); } // an angle between -pi and pi

struct V {
	float X = 0.f, Y = 0.f, Z = 0.f;
	V operator+(V B) const { return {X + B.X, Y + B.Y, Z + B.Z}; }
	V operator-(V B) const { return {X - B.X, Y - B.Y, Z - B.Z}; }
	V operator*(float K) const { return {X * K, Y * K, Z * K}; }
	V& operator+=(V B) { X += B.X; Y += B.Y; Z += B.Z; return *this; }
};
inline float Dot(V A, V B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
inline V Cross(V A, V B) { return {A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X}; }
inline float Len(V A) { return std::sqrt(Dot(A, A)); }
inline V Unit(V A) { const float L = Len(A); return L > 1e-9f ? A * (1.f / L) : V{0.f, 0.f, 1.f}; }
inline V Mix(V A, V B, float K) { return A + (B - A) * K; }

struct Q { // a turn
	float W = 1.f, X = 0.f, Y = 0.f, Z = 0.f;
	Q operator*(Q B) const { return {W * B.W - X * B.X - Y * B.Y - Z * B.Z, W * B.X + X * B.W + Y * B.Z - Z * B.Y, W * B.Y - X * B.Z + Y * B.W + Z * B.X, W * B.Z + X * B.Y - Y * B.X + Z * B.W}; } // first B, then this
	V operator*(V A) const { const V U{X, Y, Z}, T = Cross(U, A) * 2.f; return A + T * W + Cross(U, T); }
	Q Back() const { return {W, -X, -Y, -Z}; }
};
inline float Dot(Q A, Q B) { return A.W * B.W + A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
inline Q Unit(Q A) { const float L = std::sqrt(Dot(A, A)); return L > 1e-9f ? Q{A.W / L, A.X / L, A.Y / L, A.Z / L} : Q{}; }
inline Q About(V Axis, float A) { const float S = std::sin(A * .5f); return {std::cos(A * .5f), Axis.X * S, Axis.Y * S, Axis.Z * S}; }
inline Q Rx(float A) { return About({1.f, 0.f, 0.f}, A); }
inline Q Ry(float A) { return About({0.f, 1.f, 0.f}, A); }
inline Q Rz(float A) { return About({0.f, 0.f, 1.f}, A); }
inline Q Slerp(Q A, Q B, float T) {
	float C = Dot(A, B); if (C < 0.f) { B = {-B.W, -B.X, -B.Y, -B.Z}; C = -C; }
	float P = 1.f - T, R = T; if (C < .9995f) { const float O = std::acos(C), S = 1.f / std::sin(O); P = std::sin((1.f - T) * O) * S; R = std::sin(T * O) * S; }
	return Unit(Q{A.W * P + B.W * R, A.X * P + B.X * R, A.Y * P + B.Y * R, A.Z * P + B.Z * R});
}
inline Q Arc(V A, V B) { // the shortest way from one direction to another
	A = Unit(A); B = Unit(B); const float C = Dot(A, B); if (C < -.9999f) return About(Unit(Cross(A, std::fabs(A.X) < .8f ? V{1.f, 0.f, 0.f} : V{0.f, 1.f, 0.f})), Pi);
	const V N = Cross(A, B); return Unit(Q{1.f + C, N.X, N.Y, N.Z});
}
inline Q Axes(V A, V B, V C) { // the turn whose columns these are
	const float T = A.X + B.Y + C.Z; Q R;
	if (T > 0.f) { const float S = std::sqrt(T + 1.f) * 2.f; R = {S * .25f, (B.Z - C.Y) / S, (C.X - A.Z) / S, (A.Y - B.X) / S}; }
	else if (A.X > B.Y && A.X > C.Z) { const float S = std::sqrt(1.f + A.X - B.Y - C.Z) * 2.f; R = {(B.Z - C.Y) / S, S * .25f, (B.X + A.Y) / S, (C.X + A.Z) / S}; }
	else if (B.Y > C.Z) { const float S = std::sqrt(1.f + B.Y - A.X - C.Z) * 2.f; R = {(C.X - A.Z) / S, (B.X + A.Y) / S, S * .25f, (C.Y + B.Z) / S}; }
	else { const float S = std::sqrt(1.f + C.Z - A.X - B.Y) * 2.f; R = {(A.Y - B.X) / S, (C.X + A.Z) / S, (C.Y + B.Z) / S, S * .25f}; }
	return Unit(R);
}
inline Q Frame(V D, V F) { D = Unit(D); F = Unit(F - D * Dot(F, D)); return Axes(D, F, Cross(D, F)); } // along D, with F on its side
struct Spot { V At; Q Turn; V operator*(V A) const { return At + Turn * A; } Spot operator*(const Spot& B) const { return {*this * B.At, Turn * B.Turn}; } }; // a place and a turn

// ---------------------------------------------------------------- the skeleton

enum EBone : int {
	Root, Pelvis, Spine1, Spine2, Spine3, Neck, Head, Hat,
	ClavicleL, UpperArmL, LowerArmL, HandL, Index1L, Index2L, Middle1L, Middle2L, Ring1L, Ring2L, Pinky1L, Pinky2L, Thumb1L, Thumb2L,
	ClavicleR, UpperArmR, LowerArmR, HandR, Index1R, Index2R, Middle1R, Middle2R, Ring1R, Ring2R, Pinky1R, Pinky2R, Thumb1R, Thumb2R,
	ThighL, CalfL, FootL, BallL, ThighR, CalfR, FootR, BallR,
	CoatA, CoatB, Bones = CoatA + 16 }; // the coat: eight strips of two bones, clockwise from the front over the left: f fl l bl b br r fr
constexpr int Side = ClavicleR - ClavicleL, LegSide = ThighR - ThighL; // from a bone on the left to the same on the right
constexpr const char* BoneNames[Bones] = {"root", "pelvis", "spine_01", "spine_02", "spine_03", "neck_01", "head", "hat",
	"clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "index_01_l", "index_02_l", "middle_01_l", "middle_02_l", "ring_01_l", "ring_02_l", "pinky_01_l", "pinky_02_l", "thumb_01_l", "thumb_02_l",
	"clavicle_r", "upperarm_r", "lowerarm_r", "hand_r", "index_01_r", "index_02_r", "middle_01_r", "middle_02_r", "ring_01_r", "ring_02_r", "pinky_01_r", "pinky_02_r", "thumb_01_r", "thumb_02_r",
	"thigh_l", "calf_l", "foot_l", "ball_l", "thigh_r", "calf_r", "foot_r", "ball_r",
	"coat_f_01", "coat_f_02", "coat_fl_01", "coat_fl_02", "coat_l_01", "coat_l_02", "coat_bl_01", "coat_bl_02", "coat_b_01", "coat_b_02", "coat_br_01", "coat_br_02", "coat_r_01", "coat_r_02", "coat_fr_01", "coat_fr_02"};
constexpr int Parent[Bones] = {-1, Root, Pelvis, Spine1, Spine2, Spine3, Neck, Head,
	Spine3, ClavicleL, UpperArmL, LowerArmL, HandL, Index1L, HandL, Middle1L, HandL, Ring1L, HandL, Pinky1L, HandL, Thumb1L,
	Spine3, ClavicleR, UpperArmR, LowerArmR, HandR, Index1R, HandR, Middle1R, HandR, Ring1R, HandR, Pinky1R, HandR, Thumb1R,
	Pelvis, ThighL, CalfL, FootL, Pelvis, ThighR, CalfR, FootR,
	Pelvis, CoatA, Pelvis, CoatA + 2, Pelvis, CoatA + 4, Pelvis, CoatA + 6, Pelvis, CoatA + 8, Pelvis, CoatA + 10, Pelvis, CoatA + 12, Pelvis, CoatA + 14};

struct Skeleton {
	V At[Bones];                       // rest pose of a man 1.84 m tall. A woman is the same at .935
	V CoatEnd[8];
	V Fingers, Thumbs, Knuckles;       // axes of the left hand: along it, to the thumb, out of its back
	Q HangUpper, HangFore;             // from the rest pose to an arm that hangs straight down, left
	Skeleton() {
		const V Elbow{.366f, .034f, 1.238f}, Wrist{.530f, .006f, 1.044f};
		At[Root] = {}; At[Pelvis] = {0.f, .012f, .965f}; At[Spine1] = {0.f, .012f, 1.055f}; At[Spine2] = {0.f, .018f, 1.185f}; At[Spine3] = {0.f, .024f, 1.325f}; At[Neck] = {0.f, .024f, 1.505f}; At[Head] = {0.f, .012f, 1.610f}; At[Hat] = {0.f, .010f, 1.738f};
		At[ClavicleL] = {.028f, .010f, 1.462f}; At[UpperArmL] = {.186f, .020f, 1.448f}; At[LowerArmL] = Elbow; At[HandL] = Wrist; At[ThighL] = {.092f, .012f, .925f}; At[CalfL] = {.100f, 0.f, .500f}; At[FootL] = {.106f, .024f, .092f}; At[BallL] = {.116f, -.104f, .022f};
		Fingers = Unit(Wrist - Elbow); Thumbs = V{0.f, -1.f, 0.f}; Thumbs = Unit(Thumbs - Fingers * Dot(Thumbs, Fingers)); Knuckles = Cross(Thumbs, Fingers);
		const auto InHand = [&](V P) { return Wrist + Fingers * P.X + Thumbs * P.Y + Knuckles * P.Z; };
		constexpr float F[4][5] = {{.092f, .031f, .002f, .078f, .10f}, {.097f, .0085f, .004f, .087f, .02f}, {.092f, -.0140f, .003f, .080f, -.06f}, {.083f, -.0350f, 0.f, .062f, -.15f}};
		for (int K = 0; K < 4; ++K) { const V A{F[K][0], F[K][1], F[K][2]}; At[Index1L + K * 2] = InHand(A); At[Index2L + K * 2] = InHand(A + V{std::cos(.16f) * std::cos(F[K][4]), std::cos(.16f) * std::sin(F[K][4]), -std::sin(.16f)} * (F[K][3] * .46f)); }
		At[Thumb1L] = InHand({.022f, .026f, -.008f}); At[Thumb2L] = InHand({.055f, .052f, -.016f});
		for (int B = ClavicleL; B < ClavicleR; ++B) At[B + Side] = {-At[B].X, At[B].Y, At[B].Z};
		for (int B = ThighL; B < ThighR; ++B) At[B + LegSide] = {-At[B].X, At[B].Y, At[B].Z};
		for (int K = 0; K < 8; ++K) { const float C = std::cos(float(K) * Pi / 4.f), S = std::sin(float(K) * Pi / 4.f); At[CoatA + K * 2] = {.180f * S, .012f - .135f * C, .940f}; At[CoatA + K * 2 + 1] = {.215f * S, .012f - .175f * C, .680f}; CoatEnd[K] = {.245f * S, .012f - .21f * C, .400f}; }
		HangUpper = Arc(Elbow - At[UpperArmL], {0.f, 0.f, -1.f}); HangFore = Arc(Wrist - Elbow, {0.f, 0.f, -1.f});
	}
};
inline const Skeleton& Rest() { static const Skeleton S; return S; }
inline V Other(V A) { return {-A.X, A.Y, A.Z}; } // the same on the right
inline Q Other(Q A) { return {A.W, A.X, -A.Y, -A.Z}; }
constexpr float Sole = .092f; // height of the ankle

// ---------------------------------------------------------------- a pose

struct Arm { float Flex = 2.f, Away = 13.f, In = 6.f, Elbow = 14.f, Roll = 0.f, Bend = 0.f, Lift = 0.f, Reach = 0.f, Curl = 30.f, Thumb = 12.f, Knee = 4.f; }; // degrees. Flex: the upper arm ahead. Knee: how far the knee of this side points outward
struct Pose { // what a body does, in metres and degrees; arm 0 is the left one. Only floats, so that two can be mixed number by number
	float X = 0.f, Y = 0.f, Z = 0.f, Yaw = 0.f, Pitch = 0.f, Roll = 0.f;  // the hips, away from where they are when he stands
	float ChestYaw = 0.f, ChestPitch = 0.f, ChestRoll = 0.f, HeadYaw = 0.f, HeadPitch = 0.f, HeadRoll = 0.f; // in the frame of the figure, not one on top of the other
	Arm A[2];
	float* Data() { return &X; } const float* Data() const { return &X; }
};
constexpr int PoseCount = 12 + 22;
static_assert(sizeof(Pose) == PoseCount * sizeof(float));
inline Pose Mix(const Pose& A, const Pose& B, float K) { Pose R; for (int I = 0; I < PoseCount; ++I) R.Data()[I] = nrp::Mix(A.Data()[I], B.Data()[I], K); return R; }

struct Foot { V At; float Pitch = 0.f, Yaw = 0.f, Toe = 0.f, Free = 0.f; V Knee{0.f, -1.f, 0.f}; }; // At: the ankle. Free: how far Knee says where the knee points, instead of the foot
struct Grip { float K = 0.f; V At; Q Turn; V Elbow{0.f, .3f, -1.f}; float Turned = 1.f; };             // a hand that holds on to something: K how far, the wrist, how the hand is turned away from rest, where the elbow points, and how far Turned counts
struct Body { Q D[Bones]; V P[Bones]; Spot Of(int B) const { return {P[B], D[B]}; } V On(int B, V AtRest) const { return P[B] + D[B] * (AtRest - Rest().At[B]); } Spot Worn(int B) const { return {P[B] - D[B] * Rest().At[B], D[B]}; } }; // On: where a point of the rest pose is now that belongs to a bone. Worn: for a model that was built around the figure at rest

inline Foot Flat(int S, float Out = 0.f, float Back = 0.f, float Yaw = 0.f) { const V A = Rest().At[FootL]; Foot F; F.At = {(S ? -1.f : 1.f) * (A.X + Out), A.Y + Back, Sole}; F.Yaw = Yaw; return F; }
inline Foot Rolled(int S, Foot F, float Pitch) { // a foot that stays where it is: below 0 on its heel, above 0 on its ball
	const V Ball = Rest().At[BallL] - Rest().At[FootL], P = Pitch > 0.f ? S ? Other(Ball) : Ball : V{0.f, .071f, -Sole}; const Q Y = Rz(F.Yaw);
	F.At = F.At + Y * P - Y * Rx(Pitch) * P; F.Pitch = Pitch; F.Toe = Pitch > 0.f ? -Pitch : 0.f; return F;
}

inline void Follow(Body& B, int First, int Last) { const V* A = Rest().At; for (int I = First; I <= Last; ++I) B.P[I] = B.P[Parent[I]] + B.D[Parent[I]] * (A[I] - A[Parent[I]]); }

inline void Hand(Body& B, int S, const Arm& A) { // the fingers
	const Skeleton& R = Rest(); const int O = S * Side; const Q H = B.D[HandL + O]; const V X = S ? Other(R.Fingers) : R.Fingers, Y = S ? Other(R.Thumbs) : R.Thumbs, Z = S ? Other(R.Knuckles) : R.Knuckles, Bend = Cross(X, Z * -1.f);
	constexpr float M[4] = {.90f, 1.f, 1.06f, 1.12f}; for (int K = 0; K < 4; ++K) { const float C = A.Curl * Deg * M[K]; B.D[Index1L + O + K * 2] = H * About(Bend, C * .95f); B.D[Index2L + O + K * 2] = H * About(Bend, C * 2.15f); }
	const V T = Unit(Cross(X * .64f + Y * .6f - Z * .2f, X * .7f - Y * .25f - Z * .7f)); B.D[Thumb1L + O] = H * About(T, A.Thumb * Deg * .75f); B.D[Thumb2L + O] = H * About(T, A.Thumb * Deg * 1.7f); Follow(B, Index1L + O, Thumb2L + O);
}

inline void Hold(Body& B, int S, const Grip& G) { // an arm that reaches for a place, elbow where it is told
	if (G.K <= .001f) return; const Skeleton& R = Rest(); const int O = S * Side; const V Sh = B.P[UpperArmL + O]; const float L1 = Len(R.At[LowerArmL] - R.At[UpperArmL]), L2 = Len(R.At[HandL] - R.At[LowerArmL]);
	const V Way = G.At - Sh, U = Unit(Way); const float L = Clamp(Len(Way), .12f, (L1 + L2) * .997f), C = Clamp((L1 * L1 + L * L - L2 * L2) / (2.f * L1 * L), -1.f, 1.f); const V Out = Unit(G.Elbow - U * Dot(G.Elbow, U)), E = Sh + U * (L1 * C) + Out * (L1 * std::sqrt(std::max(0.f, 1.f - C * C))), W = Sh + U * L;
	const Q Down = Frame({0.f, 0.f, -1.f}, {0.f, 1.f, 0.f}).Back(), Hu = S ? Other(R.HangUpper) : R.HangUpper, Hf = S ? Other(R.HangFore) : R.HangFore; const Q Du = Frame(E - Sh, Out) * Down * Hu; Q Df = Frame(W - E, Out) * Down * Hf;
	const Q Dh = Slerp(Df, G.Turn, G.Turned); const Q In = Df.Back() * Dh; const V Along = Unit(R.At[HandL + O] - R.At[LowerArmL + O]); // half of what the hand turns about the arm is done by the forearm
	const float Tw = Dot({In.X, In.Y, In.Z}, Along); Df = Df * About(Along, Round(2.f * std::atan2(Tw, In.W)) * .5f);
	B.D[UpperArmL + O] = Slerp(B.D[UpperArmL + O], Du, G.K); B.D[LowerArmL + O] = Slerp(B.D[LowerArmL + O], Df, G.K); B.D[HandL + O] = Slerp(B.D[HandL + O], Dh, G.K); Follow(B, LowerArmL + O, HandL + O);
}

inline void Stand(Body& B, const Pose& C, const Foot F[2]) { // hips, back, head, arms and legs; the hands' fingers, Hold and the coat come after
	const Skeleton& R = Rest(); const V* H = R.At; Q* D = B.D; D[Root] = {}; B.P[Root] = {};
	D[Pelvis] = Rz(C.Yaw * Deg) * Rx(C.Pitch * Deg) * Ry(C.Roll * Deg); B.P[Pelvis] = H[Pelvis] + V{C.X, C.Y, C.Z}; const Q Ch = Rz(C.ChestYaw * Deg) * Rx(C.ChestPitch * Deg) * Ry(C.ChestRoll * Deg), Hd = Rz(C.HeadYaw * Deg) * Rx(C.HeadPitch * Deg) * Ry(C.HeadRoll * Deg);
	D[Spine1] = Slerp(D[Pelvis], Ch, .30f); D[Spine2] = Slerp(D[Pelvis], Ch, .65f); D[Spine3] = Ch; D[Neck] = Slerp(Ch, Hd, .45f); D[Head] = D[Hat] = Hd;
	for (int S = 0; S < 2; ++S) {
		const float K = S ? -1.f : 1.f; const int O = S * Side; const Arm& A = C.A[S]; const Q Hu = S ? Other(R.HangUpper) : R.HangUpper, Hf = S ? Other(R.HangFore) : R.HangFore; D[ClavicleL + O] = Ch * Rz(-K * A.Reach * Deg) * Ry(-K * A.Lift * Deg);
		const Q U = Ch * Rx(-A.Flex * Deg) * Ry(-K * A.Away * Deg) * Rz(-K * A.In * Deg), E = U * Rx(-A.Elbow * Deg); D[UpperArmL + O] = U * Hu; D[LowerArmL + O] = E * Hf; D[HandL + O] = E * Rz(-K * A.Bend * Deg) * Ry(K * A.Roll * Deg) * Hf;
		const int L = S * LegSide; const Foot& T = F[S]; const V Hip = B.P[Pelvis] + D[Pelvis] * (H[ThighL + L] - H[Pelvis]), W = T.At - Hip, U1 = Unit(W); const float L1 = Len(H[CalfL] - H[ThighL]), L2 = Len(H[FootL] - H[CalfL]), Lg = Clamp(Len(W), .22f, (L1 + L2) * .9995f);
		const float Y = T.Yaw * .7f + C.Yaw * Deg * .3f + K * A.Knee * Deg; V Po{std::sin(Y), -std::cos(Y), 0.f}; Po = nrp::Mix(Po, T.Knee, T.Free); Po = Unit(Po - U1 * Dot(Po, U1));
		const float Ca = Clamp((L1 * L1 + Lg * Lg - L2 * L2) / (2.f * L1 * Lg), -1.f, 1.f); const V Kn = Hip + U1 * (L1 * Ca) + Po * (L1 * std::sqrt(std::max(0.f, 1.f - Ca * Ca))), An = Hip + U1 * Lg, Fw{0.f, -1.f, 0.f};
		D[ThighL + L] = Frame(Kn - Hip, Po) * Frame(H[CalfL + L] - H[ThighL + L], Fw).Back(); D[CalfL + L] = Frame(An - Kn, Po) * Frame(H[FootL + L] - H[CalfL + L], Fw).Back(); D[FootL + L] = Rz(T.Yaw) * Rx(T.Pitch); D[BallL + L] = D[FootL + L] * Rx(T.Toe);
	}
	for (int I = Index1L; I <= Thumb2L; ++I) { D[I] = D[HandL]; D[I + Side] = D[HandR]; } Follow(B, Spine1, BallR);
}

// ---------------------------------------------------------------- the coat: eight strips that hang from the hips, pushed out by the legs, dragged by the air

class Coat {
public:
	bool bSet = false;
	void Reset() { bSet = false; }
	void Hang(Body& B, float Wind, float Floor, int Rounds, float Dt = 1.f / 60.f) { // Rounds: how often it is put right, 14 as in Blender, 3 near the eye, 0: it only follows the hips
		const Table& T = Tab(); const Skeleton& R = Rest(); const Q Hips = B.D[Pelvis]; const V Fwd = Hips * V{0.f, -1.f, 0.f}; const float Up = (Hips * V{0.f, 0.f, 1.f}).Z, Lie = 1.f - Clamp1((Up - .55f) / .35f); const Q G = Slerp(Rz(std::atan2(Fwd.X, -Fwd.Y)), Hips, .25f + .75f * Lie);
		V A[8], Aim[16], Start[16], R1[8], R2[8]; float L1[8], L2[8];
		for (int K = 0; K < 8; ++K) { const V M = R.At[CoatA + K * 2]; const float Fr = Clamp1(-(M.Y - .012f) / .135f) * Lie; A[K] = B.P[Pelvis] + Hips * (M - R.At[Pelvis]); const V S1 = R.At[CoatA + K * 2 + 1] - M, S2 = R.CoatEnd[K] - R.At[CoatA + K * 2 + 1]; L1[K] = Len(S1); L2[K] = Len(S2); R1[K] = G * (S1 + V{0.f, Fr * .09f, 0.f}); R2[K] = G * (S2 + V{0.f, Fr * .10f, 0.f}); Aim[K] = A[K] + R1[K]; Aim[8 + K] = Aim[K] + R2[K]; }
		for (int K = 0; K < 16; ++K) Start[K] = Aim[K]; if (!bSet || Rounds == 0) { for (int K = 0; K < 16; ++K) P[K] = Was[K] = Aim[K]; bSet = Rounds > 0; }
		if (Rounds > 0) {
			V N[16]; for (int K = 0; K < 16; ++K) { N[K] = P[K] + (P[K] - Was[K]) * .90f + V{0.f, Wind * 2.6f, -9.8f * .55f} * (Dt * Dt); Was[K] = P[K]; }
			for (int K = 0; K < 8; ++K) Aim[8 + K] = Aim[8 + K] * .35f + (N[K] + R2[K]) * .65f; for (int K = 0; K < 16; ++K) { const float F = (K < 8 ? .16f : .11f) * (1.f - Lie) + .5f * Lie; P[K] = N[K] + (Aim[K] - N[K]) * F; }
			struct { V A, B; float Ra, Rb; } Leg[4]; for (int S = 0; S < 2; ++S) { const int L = S * LegSide; Leg[S] = {B.P[ThighL + L], B.P[CalfL + L], .088f, .110f}; Leg[2 + S] = {B.P[CalfL + L], B.P[FootL + L], .110f, .095f}; }
			for (int Go = 0; Go < Rounds; ++Go) {
				for (int Lo = 0; Lo < 16; Lo += 8) { V C[8]; for (int K = 0; K < 8; ++K) C[K] = P[Lo + K] - Start[Lo + K]; for (int K = 0; K < 8; ++K) P[Lo + K] += ((C[(K + 7) & 7] + C[(K + 1) & 7]) * .5f - C[K]) * .10f; }
				for (const auto& L : Leg) {
					V Sum[16]; float Wt[16] = {}; bool bAny = false; const V Ab = L.B - L.A; const float Ab2 = 1.f / std::max(1e-6f, Dot(Ab, Ab));
					for (const Point& S : T.S) {
						if (S.Bb <= .05f) continue; const V C = S.In(P, A) + G * S.Bulge; const float U = Clamp1(Dot(C - L.A, Ab) * Ab2), Rad = L.Ra + (L.Rb - L.Ra) * U; const V N1 = C - L.A - Ab * U; const float D2 = Dot(N1, N1); V Push;
						if (Lie > 0.f) { const float D = std::sqrt(D2), Ho = std::hypot(N1.X, N1.Y * .4f), Ri = Ho < Rad ? std::max(std::sqrt(std::max(Rad * Rad - Ho * Ho, 0.f)) - N1.Z, 0.f) : 0.f, F = Lie * S.Front; Push = N1 * (std::max(Rad - D, 0.f) / std::max(D, 1e-5f) * (1.f - F)) + V{0.f, 0.f, Ri * F}; if (Dot(Push, Push) < 1e-12f) continue; }
						else { if (D2 >= Rad * Rad) continue; const float D = std::sqrt(D2); Push = N1 * ((Rad - D) / std::max(D, 1e-5f)); }
						bAny = true; Push = Push * (1.f / std::max(S.Bb, .2f)); for (int J = 0; J < 4; ++J) if (S.W[J] != 0.f) { Sum[S.I[J]] += Push * S.W[J]; Wt[S.I[J]] += S.W[J]; }
					}
					if (bAny) for (int K = 0; K < 16; ++K) P[K] += Sum[K] * (1.f / std::max(Wt[K], 1.f));
				}
				for (V& X : P) X.Z = std::max(X.Z, Floor); for (int K = 0; K < 8; ++K) { P[K] = A[K] + Unit(P[K] - A[K]) * L1[K]; P[8 + K] = P[K] + Unit(P[8 + K] - P[K]) * L2[K]; }
			}
		}
		for (int K = 0; K < 8; ++K) { const V S1 = G * (R.At[CoatA + K * 2 + 1] - R.At[CoatA + K * 2]), S2 = G * (R.CoatEnd[K] - R.At[CoatA + K * 2 + 1]); B.D[CoatA + K * 2] = Arc(S1, P[K] - A[K]) * G; B.D[CoatA + K * 2 + 1] = Arc(S2, P[8 + K] - P[K]) * G; } Follow(B, CoatA, Bones - 1);
	}
private:
	V P[16], Was[16];
	struct Point { int I[4]; float W[4], A[2]; int J[2]; float Bb = 0.f, Front = 0.f; V Bulge; V In(const V* At, const V* An) const { return At[I[0]] * W[0] + At[I[1]] * W[1] + At[I[2]] * W[2] + At[I[3]] * W[3] + An[J[0]] * A[0] + An[J[1]] * A[1]; } }; // a place on the cloth between two strips
	struct Table { std::array<Point, 8 * 4 * 6> S; Table() { constexpr float Us[4] = {0.f, .25f, .5f, .75f}, Ws[6] = {.55f, .80f, 1.f, 1.35f, 1.7f, 2.f}; int N = 0; for (int I = 0; I < 8; ++I) for (float U : Us) for (float W : Ws) { Point& Q_ = S[size_t(N++)]; const float Lo = std::min(W, 1.f), Hi = std::max(W - 1.f, 0.f); for (int C = 0; C < 2; ++C) { const int J = C ? (I + 1) % 8 : I; const float T = C ? U : 1.f - U; Q_.J[C] = J; Q_.A[C] = T * (1.f - Lo); Q_.I[C] = J; Q_.W[C] = T * (Lo - Hi); Q_.I[2 + C] = 8 + J; Q_.W[2 + C] = T * Hi; } for (float X : Q_.W) Q_.Bb += X * X; const float An = (float(I) + U) * Pi / 4.f; Q_.Front = Clamp1((std::cos(An) + .1f) / .5f); Q_.Bulge = V{std::sin(An), -std::cos(An), 0.f} * (.018f * std::sin(Pi * U) * std::min(W, 1.f)); } } };
	static const Table& Tab() { static const Table T; return T; }
};

} // namespace nrp
