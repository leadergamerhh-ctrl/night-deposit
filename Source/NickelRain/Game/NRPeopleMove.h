// People in Unreal, the part without Unreal in it: what a body does. From the numbers of the rules (nrg::Person) to a pose, picture after picture.
// Walk, run, idle, look around, alert, punch, hit and the fall are the movements of Art/kit/characters.py. The browser played them as clips; here they are worked out while playing,
// so the feet can stay where they have come down whatever the speed, and every state of nr::EPose has its own pose. Aiming, holding and kneeling follow Web/src/people.js.
#pragma once
#include "Game/NRGameState.h"
#include "Game/NRPeopleBody.h"

namespace nrp {

constexpr float ClipRate = 30.f; // the clips count in pictures of a thirtieth of a second
inline float Wave(float T, float Lag = 0.f) { return std::cos(2.f * Pi * (T - Lag)); }
inline float Swing(float T) { return std::sin(2.f * Pi * T); }

struct At1 { float T, V; };
template <int N> inline float Curve(float T, const At1 (&K)[N]) { // a smooth curve through the points that never swings past them
	T = Clamp(T, K[0].T, K[N - 1].T); int I = 0; while (I < N - 2 && T >= K[I + 1].T) ++I;
	const auto Rise = [&](int A) { return (K[A + 1].V - K[A].V) / (K[A + 1].T - K[A].T); };
	const auto Tilt = [&](int A) { if (A == 0) return Rise(0); if (A == N - 1) return Rise(N - 2); const float P = Rise(A - 1), R = Rise(A); return P * R > 0.f ? 2.f * P * R / (P + R) : 0.f; };
	const float H = K[I + 1].T - K[I].T, S = (T - K[I].T) / H, O = 1.f - S; return (1.f + 2.f * S) * O * O * K[I].V + S * O * O * H * Tilt(I) + S * S * (3.f - 2.f * S) * K[I + 1].V - S * S * O * H * Tilt(I + 1);
}
struct Key { float T; Pose P; };
template <int N> inline Pose Play(float T, const Key (&K)[N]) { Pose R; for (int C = 0; C < PoseCount; ++C) { At1 L[N]; for (int I = 0; I < N; ++I) L[I] = {K[I].T, K[I].P.Data()[C]}; R.Data()[C] = Curve(T, L); } return R; }

// ---------------------------------------------------------------- walking and running

struct Gait { // one way to go, on a treadmill: the foot lands on its heel, stands, rolls over its ball and swings
	float Speed, Frames, Stance, Width, Lead, Strike, Flat_, Rise, Off, Clear, Yaw, Heel; // Speed in m/s for Frames a cycle; the angles in degrees
	float Way() const { return Speed * Frames / ClipRate; } // metres of a whole cycle
	Foot On(int S, float U, float K, V Dir) const { // U: cycles since the heel came down. K: longer or shorter steps. Dir: where he goes, a flat direction in his own frame
		const float B = Lead * K + Way() * K * U; Foot F = Flat(S, Width, 0.f, (S ? -1.f : 1.f) * Yaw); F.At += V{-Dir.X, -Dir.Y, 0.f} * B;
		const float A = U < Flat_ ? -Strike * Deg * (1.f - Smooth(0.f, Flat_, U)) : Off * Deg * std::pow(std::max(0.f, (U - Rise) / (Stance - Rise)), 1.7f); return Rolled(S, F, A * std::min(K, 1.1f));
	}
	Foot At(int S, float U, float K, V Dir) const {
		U -= std::floor(U); if (U <= Stance) return On(S, U, K, Dir);
		constexpr float E = .004f; const Foot A = On(S, Stance, K, Dir), B = On(S, 0.f, K, Dir); const float W = 1.f - Stance, T = (U - Stance) / W, O = 1.f - T; const V Va = (A.At - On(S, Stance - E, K, Dir).At) * (W / E), Vb = (On(S, E, K, Dir).At - B.At) * (W / E);
		Foot F = A; F.At = A.At * ((1.f + 2.f * T) * O * O) + Va * (T * O * O) + B.At * (T * T * (3.f - 2.f * T)) - Vb * (T * T * O); const float S1 = std::sin(Pi * T), S2 = std::sin(Pi * std::min(1.f, T * 1.35f)); F.At.Z += (Clear * S1 * S1 + Heel * S2 * S2) * std::min(K, 1.1f);
		F.Pitch = Curve(T, {{0.f, A.Pitch}, {.10f, A.Pitch * 1.06f}, {.62f, A.Pitch * .06f + B.Pitch * .3f}, {.88f, B.Pitch}, {1.f, B.Pitch}}); F.Toe = -std::max(F.Pitch, 0.f) * (1.f - .4f * Smooth(0.f, .45f, T)); return F;
	}
};
constexpr Gait WalkOf[2] = {{1.35f, 32.f, .61f, -.018f, -.347f, 16.f, .10f, .27f, 54.f, .050f, .05f, .018f}, {1.20f, 32.f, .61f, -.050f, -.325f, 11.f, .09f, .27f, 52.f, .045f, .02f, .018f}}; // men, women
constexpr Gait RunOf[2] = {{3.40f, 22.f, .335f, -.045f, -.278f, 6.f, .06f, .12f, 60.f, .060f, .02f, .14f}, {3.10f, 22.f, .35f, -.065f, -.270f, 4.f, .06f, .12f, 54.f, .055f, .01f, .14f}};
inline constexpr V Ahead_{0.f, -1.f, 0.f};

inline Pose WalkPose(float U, bool bShe) {
	Pose C; const float Sw = bShe ? 1.5f : 1.f, Ar = bShe ? -2.5f : 0.f, W = Wave(U), Sd = Swing(U - .06f), Two = Wave(2.f * U, .66f);
	C.X = .020f * Sd * (bShe ? .7f : 1.f); C.Z = -.042f + .020f * Two; C.Yaw = -6.f * W * (bShe ? 1.2f : 1.f); C.Roll = -2.4f * Swing(U - .03f) * Sw; C.Pitch = 2.f; C.ChestYaw = 6.5f * Wave(U, .02f); C.ChestPitch = 3.4f + .8f * Wave(2.f * U, .2f); C.ChestRoll = .8f * Sd * Sw; C.HeadYaw = .6f * W; C.HeadPitch = 2.f - .6f * Wave(2.f * U, .1f); C.HeadRoll = .2f * Sd;
	for (int S = 0; S < 2; ++S) { const float G = S ? 1.f : -1.f, A = G * Wave(U, .03f), E = G * Wave(U, .09f); Arm& M = C.A[S]; M.Flex = 3.f + 21.f * A; M.Elbow = 17.f + 10.f * E; M.Away = 11.f + Ar + std::fabs(A); M.In = 9.f; M.Roll = -2.f + 3.f * G * Wave(U, .16f); M.Reach = 3.f * A; M.Lift = -4.5f + .6f * Wave(2.f * U, .2f); } return C;
}
inline Pose RunPose(float U, bool bShe) {
	Pose C; const float Sw = bShe ? 1.5f : 1.f, Ar = bShe ? -2.5f : 0.f, W = Wave(U, .02f);
	C.X = .012f * Swing(U - .02f); C.Z = -.093f - .030f * Wave(2.f * U, .34f); C.Yaw = -9.f * W; C.Roll = -3.2f * Swing(U + .01f) * Sw; C.Pitch = 7.f; C.ChestYaw = 12.f * Wave(U, .04f); C.ChestPitch = 12.f + 1.5f * Wave(2.f * U, .22f); C.HeadYaw = W; C.HeadPitch = 4.f + Wave(2.f * U, .25f); C.ChestRoll = Swing(U);
	for (int S = 0; S < 2; ++S) { const float G = S ? 1.f : -1.f, A = G * Wave(U, .04f); Arm& M = C.A[S]; M.Flex = 4.f + 36.f * A; M.Elbow = 86.f + 14.f * G * Wave(U, .08f); M.Away = 15.f + Ar + 3.f * A; M.In = 16.f; M.Curl = 48.f; M.Thumb = 18.f; M.Reach = 5.f * A; M.Lift = -2.f; M.Roll = 4.f; } return C;
}

// ---------------------------------------------------------------- standing, and the clips that play once. T in pictures of ClipRate

inline Pose Relaxed(float U, bool bShe, float K = 1.f) { // U: rounds of four seconds
	Pose C; const float Sw = bShe ? 1.5f : 1.f, Ar = bShe ? -2.5f : 0.f, W = Wave(U), Br = Wave(2.f * U, .1f);
	C.X = .012f * W * K; C.Z = -.010f - .002f * W * W; C.Roll = -W * Sw; C.Yaw = .8f * W; C.ChestPitch = 1.6f - .9f * Br; C.ChestRoll = .9f * W; C.ChestYaw = -.6f * W; C.HeadPitch = 1.5f + .6f * Br; C.HeadYaw = 1.5f * Wave(U, .2f); C.HeadRoll = .3f * W;
	for (int S = 0; S < 2; ++S) { const float G = S ? -1.f : 1.f; Arm& M = C.A[S]; M.Lift = -5.f + 1.3f * Br; M.Flex = 3.f + .8f * Wave(U, .15f * G); M.Away = 10.5f + Ar + .5f * Br; M.Elbow = 15.f + 1.2f * Wave(U, .3f); M.Curl = 30.f + 2.f * W * G; } return C;
}
inline Pose LookAround(float T, bool bShe) {
	Pose C = Relaxed(T / 150.f, bShe, 0.f); const float A = Curve(T, {{0.f, 0.f}, {10.f, 0.f}, {30.f, 46.f}, {58.f, 50.f}, {92.f, -46.f}, {122.f, -50.f}, {143.f, 0.f}, {150.f, 0.f}}), L = Curve(std::max(0.f, T - 4.f), {{0.f, 0.f}, {10.f, 0.f}, {32.f, 46.f}, {60.f, 50.f}, {94.f, -46.f}, {124.f, -50.f}, {144.f, 0.f}, {150.f, 0.f}}), S = std::sin(A * Deg);
	C.HeadYaw = A * 1.25f; C.HeadPitch += 3.f * S * S; C.HeadRoll = -A * .06f; C.ChestYaw = L * .36f; C.Yaw = L * .12f; C.X = .020f * L / 50.f; C.ChestRoll = L * .03f; C.Roll = -L * .03f * (bShe ? 1.5f : 1.f); C.A[0].Flex = 3.f - L * .10f; C.A[1].Flex = 3.f + L * .10f; return C;
}
inline Pose Alert(float U) { // U: rounds of two seconds. Ready for a fight, the hands up in front of him
	Pose C; const float B = Wave(2.f * U); C.Z = -.048f + .006f * B; C.Y = -.010f; C.X = .010f * Wave(U, .1f); C.Yaw = -14.f; C.Pitch = 5.f; C.ChestYaw = -16.f + 2.f * Swing(U - .05f); C.ChestPitch = 11.f + .9f * B; C.ChestRoll = .7f * Wave(U, .1f); C.HeadPitch = 5.f; C.HeadYaw = -2.f + 9.f * Swing(U);
	Arm& L = C.A[0]; Arm& R = C.A[1]; L.Flex = 46.f + 1.8f * Wave(2.f * U, .1f); L.Elbow = 80.f + 2.f * Wave(2.f * U, .2f); L.Away = 13.f; L.In = 7.f; L.Lift = 3.f + 1.6f * B; L.Reach = 6.f; L.Roll = 4.f; L.Thumb = 10.f; R.Flex = 20.f + 1.5f * Wave(2.f * U, .16f); R.Elbow = 98.f + 2.f * Wave(2.f * U, .24f); R.Away = 16.f; R.In = 9.f; R.Lift = 3.f + 1.6f * B; R.Reach = 2.f; R.Roll = 4.f; R.Curl = 34.f; return C;
}
inline void Home(Foot F[2], bool bShe) { for (int S = 0; S < 2; ++S) F[S] = Flat(S, .018f - (bShe ? .028f : 0.f), S ? -.0144f : .012f, S ? -.03f : .03f); }
inline void Guarded(Foot F[2]) { F[0] = Flat(0, .045f, -.150f, .06f); F[1] = Flat(1, .045f, .120f, -.42f); }

inline void Punch(float T, bool bShe, Pose& C, Foot F[2]) {
	static const auto Make = [](bool bW) { const Pose I = Relaxed(0.f, bW); std::array<Pose, 5> L; for (Pose& P : L) P = I; Pose &A = L[1], &S = L[2], &K = L[3], &B = L[4];
		A.Z = -.045f; A.Y = .020f; A.X = -.020f; A.Yaw = -16.f; A.ChestYaw = -34.f; A.ChestPitch = 4.f; A.ChestRoll = -3.f; A.Pitch = 2.f; A.HeadYaw = -4.f; A.HeadPitch = 6.f; A.A[1] = {12.f, 26.f, 10.f, 122.f, 0.f, I.A[1].Bend, 2.f, -8.f, 82.f, 52.f, 4.f}; A.A[1].Bend = 0.f; A.A[0] = {52.f, 12.f, 20.f, 104.f, I.A[0].Roll, I.A[0].Bend, 4.f, 6.f, 74.f, 46.f, 4.f};
		S.Z = -.055f; S.Y = -.105f; S.X = .018f; S.Yaw = 26.f; S.ChestYaw = 48.f; S.ChestPitch = 15.f; S.ChestRoll = 4.f; S.Pitch = 6.f; S.HeadYaw = 6.f; S.HeadPitch = 6.f; S.A[1] = {84.f, -9.f, 62.f, 7.f, I.A[1].Roll, 0.f, 9.f, 20.f, 86.f, 56.f, 4.f}; S.A[0] = {36.f, 16.f, 20.f, 118.f, I.A[0].Roll, I.A[0].Bend, 3.f, -6.f, 78.f, 46.f, 4.f};
		K = S; K.A[1].Elbow = 24.f; K.A[1].Flex = 80.f; K.Y = -.092f; K.ChestYaw = 42.f; B.Z = -.036f; B.Y = -.02f; B.Yaw = 2.f; B.ChestYaw = 0.f; B.ChestPitch = 6.f; B.A[1].Flex = 34.f; B.A[1].Elbow = 88.f; B.A[1].Away = 16.f; B.A[1].In = 18.f; B.A[1].Curl = 52.f; B.A[1].Thumb = 26.f; B.A[0].Flex = 26.f; B.A[0].Elbow = 66.f; B.A[0].Away = 14.f; B.A[0].In = 14.f; B.A[0].Curl = 44.f; B.A[0].Thumb = 22.f; return L; };
	static const std::array<Pose, 5> M[2] = {Make(false), Make(true)}; const auto& L = M[bShe]; C = Play(T, {Key{0.f, L[0]}, Key{7.f, L[1]}, Key{11.f, L[2]}, Key{13.f, L[2]}, Key{17.f, L[3]}, Key{24.f, L[4]}, Key{34.f, L[0]}, Key{36.f, L[0]}}); Home(F, bShe); F[1] = Rolled(1, F[1], Deg * Curve(T, {{0.f, 0.f}, {6.f, 0.f}, {11.f, 34.f}, {15.f, 34.f}, {25.f, 0.f}, {36.f, 0.f}}));
}
inline void Struck(float T, bool bShe, Pose& C, Foot F[2]) {
	static const auto Make = [](bool bW) { const Pose I = Relaxed(0.f, bW); std::array<Pose, 3> L; for (Pose& P : L) P = I; Pose &A = L[1], &B = L[2];
		A.Y = .050f; A.Z = -.040f; A.X = .020f; A.Yaw = 8.f; A.Pitch = -4.f; A.ChestYaw = 20.f; A.ChestPitch = -13.f; A.ChestRoll = 7.f; A.HeadYaw = 44.f; A.HeadPitch = -20.f; A.HeadRoll = 13.f; A.A[1].Flex = 16.f; A.A[1].Elbow = 46.f; A.A[1].Away = 24.f; A.A[0].Flex = 16.f; A.A[0].Elbow = 48.f; A.A[0].Away = 32.f; A.A[0].Curl = A.A[1].Curl = 40.f; A.A[0].Lift = 7.f; A.A[1].Lift = 8.f;
		B.Y = .030f; B.Z = -.060f; B.X = .010f; B.Yaw = 3.f; B.Pitch = 3.f; B.ChestYaw = 9.f; B.ChestPitch = 9.f; B.ChestRoll = 3.f; B.HeadYaw = 20.f; B.HeadPitch = 16.f; B.HeadRoll = 5.f; B.A[1].Flex = 46.f; B.A[1].Elbow = 96.f; B.A[1].Away = 14.f; B.A[1].In = 30.f; B.A[0].Flex = 14.f; B.A[0].Elbow = 40.f; B.A[0].Away = 20.f; B.A[0].Curl = 34.f; B.A[1].Curl = 30.f; B.A[0].Lift = 4.f; B.A[1].Lift = 5.f; return L; };
	static const std::array<Pose, 3> M[2] = {Make(false), Make(true)}; const auto& L = M[bShe]; C = Play(T, {Key{0.f, L[0]}, Key{4.f, L[1]}, Key{6.f, L[1]}, Key{14.f, L[2]}, Key{18.f, L[2]}, Key{30.f, L[0]}, Key{32.f, L[0]}}); Home(F, bShe);
}
struct Arms { float Af, Aa, At, El; };
inline void FallBack(float T, bool bShe, Pose& C, Foot F[2]) { // on his back; he lies after a second and a half
	static const auto Make = [](bool bW) { const Pose I = Relaxed(0.f, bW); std::array<Pose, 8> L; for (Pose& P : L) P = I;
		const auto Set = [&](int N, float Y, float Z, float Pit, float CPit, float CYaw, float HPit, float HYaw, float HRoll) -> Pose& { Pose& P = L[size_t(N)]; P.Y = Y; P.Z = Z; P.Pitch = Pit; P.ChestPitch = CPit; P.ChestYaw = CYaw; P.HeadPitch = HPit; P.HeadYaw = HYaw; P.HeadRoll = HRoll; return P; };
		const auto Arm_ = [](Pose& P, Arms A, Arms B, float Kl, float Kr) { P.A[0].Flex = A.Af; P.A[0].Away = A.Aa; P.A[0].In = A.At; P.A[0].Elbow = A.El; P.A[1].Flex = B.Af; P.A[1].Away = B.Aa; P.A[1].In = B.At; P.A[1].Elbow = B.El; P.A[0].Knee = Kl; P.A[1].Knee = Kr; }; const float In = I.A[0].In;
		Arm_(Set(1, .02f, -.02f, I.Pitch, -10.f, 14.f, -30.f, 36.f, 10.f), {10.f, 20.f, In, I.A[0].Elbow}, {12.f, 22.f, In, I.A[1].Elbow}, 4.f, 4.f);
		{ Pose& P = Set(2, .13f, -.10f, -7.f, -17.f, 12.f, -22.f, 26.f, 12.f); P.Yaw = 5.f; Arm_(P, {30.f, 34.f, In, 40.f}, {36.f, 30.f, In, 48.f}, 8.f, 10.f); }
		{ Pose& P = Set(3, .34f, -.40f, -22.f, -20.f, 9.f, -4.f, 16.f, 10.f); P.Yaw = 5.f; Arm_(P, {52.f, 34.f, In, 44.f}, {58.f, 30.f, In, 50.f}, 12.f, 18.f); }
		{ Pose& P = Set(4, .610f, -.808f, -48.f, -42.f, 6.f, -12.f, 12.f, 8.f); P.Yaw = 5.f; Arm_(P, {58.f, 40.f, -20.f, 40.f}, {56.f, 36.f, -20.f, 44.f}, 15.f, 24.f); }
		{ Pose& P = Set(5, .690f, -.816f, -80.f, -78.f, 4.f, -52.f, 13.f, 12.f); P.Yaw = 4.f; Arm_(P, {30.f, 54.f, -52.f, 34.f}, {34.f, 40.f, -56.f, 42.f}, 16.f, 26.f); }
		const auto Lie = [&](int N) -> Pose& { Pose& P = Set(N, .700f, -.824f, -90.f, -91.f, 3.f, -84.f, 20.f, 20.f); P.X = .02f; P.Yaw = 4.f; P.Roll = 0.f; P.ChestRoll = 0.f; Arm_(P, {-9.f, 58.f, -74.f, 26.f}, {-9.f, 38.f, -78.f, 38.f}, 16.f, 26.f); P.A[0].Curl = 34.f; P.A[1].Curl = 38.f; P.A[0].Lift = 2.f; P.A[1].Lift = 4.f; return P; };
		{ Pose& P = Lie(6); P.HeadPitch = -86.f; P.A[0].Flex = -4.f; P.A[1].Flex = 2.f; P.A[0].Elbow = 30.f; P.A[1].Elbow = 44.f; P.A[0].In = -68.f; P.A[1].In = -70.f; } Lie(7); return L; };
	static const std::array<Pose, 8> M[2] = {Make(false), Make(true)}; const auto& L = M[bShe]; Pose L39 = L[7]; L39.HeadPitch = -78.f; L39.HeadYaw = 21.f; L39.A[0].Flex = -7.f;
	C = Play(T, {Key{0.f, L[0]}, Key{4.f, L[1]}, Key{12.f, L[2]}, Key{19.f, L[3]}, Key{26.f, L[4]}, Key{32.f, L[5]}, Key{36.f, L[6]}, Key{39.f, L39}, Key{43.f, L[7]}, Key{60.f, L[7]}}); Home(F, bShe);
	for (int S = 0; S < 2; ++S) {
		const float G = S ? -1.f : 1.f, A = S ? Curve(T, {{0.f, 0.f}, {10.f, 0.f}, {19.f, -8.f}, {27.f, -26.f}, {34.f, -40.f}, {42.f, -44.f}, {60.f, -44.f}}) : Curve(T, {{0.f, 0.f}, {10.f, 0.f}, {19.f, -8.f}, {27.f, -26.f}, {34.f, -62.f}, {42.f, -70.f}, {60.f, -70.f}});
		const float Y = S ? Curve(T, {{0.f, 0.f}, {18.f, 0.f}, {30.f, -.02f}, {40.f, -.06f}, {60.f, -.06f}}) : Curve(T, {{0.f, 0.f}, {18.f, 0.f}, {30.f, -.10f}, {40.f, -.13f}, {60.f, -.13f}}), W = Curve(T, {{0.f, 0.f}, {18.f, 0.f}, {40.f, S ? 14.f : 26.f}, {60.f, S ? 14.f : 26.f}}) * Deg * G;
		F[S].At += V{G * .02f * std::min(1.f, T / 40.f), Y, 0.f}; F[S].Yaw += W; const float Yaw = F[S].Yaw * .7f + (C.Yaw * .3f + G * C.A[S].Knee) * Deg, B = Curve(T, {{0.f, 0.f}, {16.f, 0.f}, {30.f, 1.f}, {60.f, 1.f}}); F[S] = Rolled(S, F[S], A * Deg); F[S].Free = 1.f; F[S].Knee = V{std::sin(Yaw), -std::cos(Yaw), 0.f} * (1.f - B) + V{G * (S ? .80f : .62f), 0.f, .60f} * B;
	}
}
inline Spot HatFlies(float T, bool bShe) { // where the hat is while he falls on his back: it comes off in the sixth picture, turns over and lies behind him
	static const auto Start = [](bool bW) { Pose C; Foot F[2]; Body B; FallBack(5.f, bW, C, F); Stand(B, C, F); return B.Of(Hat); }; static const Spot S0[2] = {Start(false), Start(true)}; const Spot& A = S0[bShe];
	const float U = Clamp1((T - 5.f) / 22.f), R = Curve(T, {{5.f, 0.f}, {27.f, 1.f}, {34.f, 1.f}, {60.f, 1.f}}), W = T > 27.f ? std::exp(-(T - 27.f) / 4.5f) * std::cos((T - 27.f) * .9f) * 9.f * Deg : 0.f; V P = Mix(A.At, V{.62f, 1.42f, .036f}, U); P.Z = A.At.Z + (.036f - A.At.Z) * U * U + .30f * U * (1.f - U) + std::fabs(W) * .13f;
	return {P, Rz(R * 2.1f) * Rx(-std::sin(Pi * U) * 1.25f + W) * Ry(std::sin(Pi * U) * .5f) * Slerp(A.Turn, Rx(-.07f), std::min(1.f, U * 1.5f))};
}
inline void FallAhead(float T, bool bShe, Pose& C, Foot F[2]) { // shot in the back or while running: the knees give way, then he lies on his face
	const Pose I = Relaxed(0.f, bShe); Pose A = I, K = I, D = I, L = I;
	A.Z = -.10f; A.Y = -.04f; A.Pitch = -6.f; A.ChestPitch = -14.f; A.HeadPitch = -26.f; A.A[0].Flex = 22.f; A.A[1].Flex = 34.f; A.A[0].Away = 34.f; A.A[1].Away = 26.f; A.A[0].Elbow = 40.f; A.A[1].Elbow = 60.f;
	K.Z = -.46f; K.Y = -.16f; K.Pitch = 8.f; K.ChestPitch = 26.f; K.HeadPitch = 40.f; K.ChestYaw = -10.f; K.A[0].Flex = 40.f; K.A[1].Flex = 30.f; K.A[0].Away = 24.f; K.A[1].Away = 20.f; K.A[0].Elbow = 46.f; K.A[1].Elbow = 40.f;
	D.Z = -.72f; D.Y = -.42f; D.Pitch = 58.f; D.ChestPitch = 72.f; D.HeadPitch = 48.f; D.ChestYaw = -6.f; D.HeadYaw = 20.f; D.A[0].Flex = 70.f; D.A[1].Flex = 64.f; D.A[0].Away = 40.f; D.A[1].Away = 34.f; D.A[0].Elbow = 76.f; D.A[1].Elbow = 60.f;
	L.Z = -.845f; L.Y = -.50f; L.Pitch = 91.f; L.ChestPitch = 88.f; L.HeadPitch = 80.f; L.HeadRoll = -58.f; L.HeadYaw = 6.f; L.Roll = 3.f; L.ChestRoll = 2.f; L.A[0].Flex = 8.f; L.A[0].Away = 128.f; L.A[0].Elbow = 62.f; L.A[0].In = 20.f; L.A[1].Flex = 0.f; L.A[1].Away = 26.f; L.A[1].Elbow = 24.f; L.A[1].In = 4.f; L.A[0].Curl = 36.f; L.A[1].Curl = 42.f;
	C = Play(T, {Key{0.f, I}, Key{4.f, A}, Key{14.f, K}, Key{22.f, D}, Key{29.f, L}, Key{60.f, L}}); Home(F, bShe); const float B = Smooth(3.f, 14.f, T), E = Smooth(14.f, 29.f, T);
	for (int S = 0; S < 2; ++S) { const float G = S ? -1.f : 1.f; F[S].At = Mix(F[S].At, V{G * .13f, .22f, .13f}, B); F[S].At = Mix(F[S].At, V{G * (S ? .17f : .12f), S ? .25f : .33f, .105f}, E); F[S].Pitch = Mix(Mix(0.f, 78.f, B), 128.f, E) * Deg; F[S].Yaw = G * Mix(.03f, S ? .50f : .22f, E); F[S].Toe = Mix(-40.f, 0.f, E) * B * Deg; F[S].Free = B; F[S].Knee = Mix(V{G * .2f, -1.f, 0.f}, V{G * (S ? .7f : .25f), -.4f, -1.f}, E); }
}

// ---------------------------------------------------------------- poses of one's own. The feet are given in his frame, the hands by their channels; hands that hold something come later

inline Foot KneelFoot(int S, float X, float Y, float Pitch) { Foot F; F.At = {(S ? -1.f : 1.f) * X, Y, .135f}; F.Pitch = Pitch * Deg; F.Toe = -std::min(Pitch, 62.f) * Deg; F.Free = 1.f; F.Knee = {(S ? -1.f : 1.f) * .22f, -1.f, -.25f}; return F; }
inline void OnKnees(float T, bool bTied, Pose& C, Foot F[2]) { // both knees on the floor, sitting back a little; the shoulders hang when the hands are tied
	const float B = Wave(T / 3.4f); C = Pose(); C.Z = -.455f; C.Y = .06f; C.Pitch = 4.f; C.ChestPitch = (bTied ? 13.f : 5.f) + 1.1f * B; C.HeadPitch = bTied ? 24.f + 3.f * Wave(T / 7.f) : 6.f; C.HeadYaw = 8.f * Swing(T / 6.3f); C.ChestRoll = 1.2f * Swing(T / 5.f); for (int S = 0; S < 2; ++S) { C.A[S].Knee = 14.f; F[S] = KneelFoot(S, .13f, .43f, 74.f); }
}
inline void OneKnee(float Lean, float T, Pose& C, Foot F[2]) { // the right knee on the floor
	C = Pose(); const float B = Wave(T / 3.f); C.Z = -.445f; C.Y = .03f; C.Yaw = -10.f; C.Pitch = 4.f + Lean * .35f; C.ChestPitch = 6.f + Lean + .8f * B; C.HeadPitch = 6.f + Lean * .5f; F[0] = Flat(0, .035f, -.27f, .10f); F[0].Free = 0.f; C.A[0].Knee = 10.f; F[1] = KneelFoot(1, .13f, .42f, 70.f);
}
inline void Squat(float T, Pose& C, Foot F[2]) { // low behind cover, on the balls of the feet
	C = Pose(); const float B = Wave(T / 2.6f); C.Z = -.40f + .006f * B; C.Y = .10f; C.Pitch = 16.f; C.ChestPitch = 30.f + B; C.HeadPitch = 2.f; C.Yaw = -8.f; C.ChestYaw = -12.f; F[0] = Flat(0, .05f, -.13f, .16f); F[1] = Rolled(1, Flat(1, .05f, .17f, -.30f), 34.f * Deg); C.A[0].Knee = 12.f; C.A[1].Knee = 14.f;
}
inline void Wounded(float T, Pose& C, Foot F[2]) { // he sits, one hand behind him on the floor, the other on the wound, and waits for help
	const float B = Wave(T / 1.9f), W = Wave(T / 5.3f); C = Pose(); C.Z = -.845f; C.Y = .22f; C.Pitch = -16.f; C.Yaw = 6.f; C.Roll = 4.f; C.ChestPitch = -26.f + 2.2f * B + 2.f * W; C.ChestRoll = 7.f + 1.5f * W; C.ChestYaw = 10.f; C.HeadPitch = 6.f + 9.f * W + 3.f * B; C.HeadRoll = 10.f; C.HeadYaw = 4.f - 8.f * W;
	F[0] = Flat(0, .06f, -.60f, .28f); F[0].At.Z = .10f; F[0].Pitch = -26.f * Deg; F[0].Free = 1.f; F[0].Knee = {.45f, -.2f, 1.f}; F[1] = Flat(1, .03f, -.30f + .02f * W, -.10f); F[1].Free = 1.f; F[1].Knee = {-.25f, -.35f, 1.f};
}
inline void Cowering(float T, Pose& C, Foot F[2]) { // small, on knees and toes, arms over the head
	const float B = std::sin(T * 17.f) * .25f + Wave(T / 1.3f); C = Pose(); C.Z = -.52f; C.Y = .16f; C.Pitch = 34.f; C.ChestPitch = 62.f + 1.6f * B; C.HeadPitch = 72.f + 2.f * B; C.HeadYaw = 5.f * Swing(T / 4.1f); for (int S = 0; S < 2; ++S) { C.A[S].Knee = 12.f; C.A[S].Lift = 9.f; F[S] = KneelFoot(S, .11f, .40f, 66.f); }
}
inline void Seated(float Turn, float T, Pose& C, Foot F[2]) { // in a car. The hips of the figure stand over its own zero; the seat is put there by the car
	C = Pose(); C.Z = -.50f; C.Pitch = -14.f; C.ChestPitch = -9.f + .5f * Wave(T / 3.7f); C.HeadPitch = 0.f; C.ChestRoll = -3.f * Turn; C.HeadYaw = 16.f * Turn; for (int S = 0; S < 2; ++S) { F[S] = Flat(S, .03f, -.70f + (S ? -.03f : .03f), S ? -.10f : .10f); F[S].At.Z = .17f; F[S].Pitch = -34.f * Deg; F[S].Free = 1.f; F[S].Knee = {(S ? -1.f : 1.f) * .22f, -.4f, 1.f}; C.A[S].Curl = 55.f; C.A[S].Thumb = 34.f; }
}

// ---------------------------------------------------------------- guns, as Web/data/arsenal.json has them. x to the right, y up, z back, metres from the middle of the gun

struct Grab { V At; Q Turn; }; // a wrist on the gun, in the frame of a figure at rest
constexpr V FromGun(float X, float Y, float Z) { return {-X, Z, Y}; }
inline Q HandRest(int S) { const Skeleton& R = Rest(); return S ? Axes(Other(R.Fingers), Other(R.Thumbs), Other(R.Knuckles)) : Axes(R.Fingers, R.Thumbs * -1.f, R.Knuckles); }
inline Q HandTo(int S, V Fingers, V Knuckles) { static const Q L = HandRest(0).Back(), R = HandRest(1).Back(); const V X = Unit(Fingers), Z = Unit(Knuckles - X * Dot(Knuckles, X)); return Axes(X, Cross(Z, X), Z) * (S ? R : L); } // which way the fingers point, and where the back of the hand looks
inline Grab GrabOf(int S, V P, Q T) { const auto M = [&](V A) { const V B = T * A; return FromGun(B.X, B.Y, B.Z); }; return {FromGun(P.X, P.Y, P.Z), HandTo(S, M({1.f, 0.f, 0.f}), M({0.f, 0.f, 1.f}))}; }
struct GunShape { V Muzzle, Rear, Feed; Grab R, L; float Relief, Low; bool bLong; }; // Rear: the sight near the eye. Feed: where the left hand brings what is loaded. Relief: from the eye to it
inline const GunShape& ShapeOf(int Gun) {
	static const GunShape G[] = { // by nr::EGun
		{FromGun(0.f, 0.f, -.1415f), FromGun(0.f, .0186f, .006f), FromGun(-.03f, -.01f, .0f), GrabOf(1, {.00182f, -.03736f, .10784f}, {.816977f, -.158534f, .552484f, -.04666f}), {FromGun(-.055f, -.085f, .085f), HandTo(0, {-.80f, -.52f, .10f}, {.25f, -.75f, -.55f})}, .50f, 0.f, false},
		{FromGun(0.f, 0.f, -.64f), FromGun(0.f, .0345f, .021f), FromGun(0.f, -.05f, -.05f), GrabOf(1, {.0268f, -.01161f, .14765f}, {.718652f, -.245247f, .650255f, -.023722f}), GrabOf(0, {-.0483f, -.06688f, -.29558f}, {.596221f, .702449f, .242956f, -.303409f}), .22f, 0.f, true},
		{FromGun(0.f, 0.f, -.372f), FromGun(0.f, .031f, .086f), FromGun(0.f, -.13f, -.07f), GrabOf(1, {.00049f, -.09085f, .14355f}, {.829599f, -.058498f, .555274f, .003779f}), GrabOf(0, {-.04813f, -.04491f, -.17122f}, {.514024f, .715349f, .163337f, -.444271f}), .16f, 0.f, true},
		{FromGun(0.f, 0.f, -.699f), FromGun(0.f, .045f, .138f), FromGun(0.f, -.08f, -.03f), GrabOf(1, {.02953f, -.01092f, .17792f}, {.696391f, -.279496f, .660573f, -.023779f}), GrabOf(0, {-.03774f, -.0712f, -.16672f}, {.583294f, .686387f, .345596f, -.26307f}), .075f, 0.f, true},
		{FromGun(0.f, 0.f, -.06f), FromGun(0.f, .0125f, .045f), FromGun(-.03f, -.05f, .05f), GrabOf(1, {-.0122f, -.0525f, .1314f}, {.853725f, -.008911f, .514969f, -.076632f}), {FromGun(-.069f, -.100f, .109f), HandTo(0, {-.80f, -.52f, .10f}, {.25f, -.75f, -.55f})}, .50f, 0.f, false}, // from here on measured on the hands of the first-person view
		{FromGun(0.f, 0.f, -.139f), FromGun(0.f, .0185f, .075f), FromGun(-.03f, -.08f, .07f), GrabOf(1, {-.0041f, -.0764f, .1466f}, {.838954f, -.067049f, .539323f, .027558f}), {FromGun(-.061f, -.124f, .124f), HandTo(0, {-.80f, -.52f, .10f}, {.25f, -.75f, -.55f})}, .50f, 0.f, false},
		{FromGun(0.f, 0.f, -.292f), FromGun(0.f, .0235f, .030f), FromGun(0.f, -.01f, .01f), GrabOf(1, {.0052f, -.0298f, .1680f}, {.778954f, -.240089f, .578997f, -.019013f}), GrabOf(0, {-.0313f, -.0717f, -.0686f}, {.632893f, .638783f, .395123f, -.187841f}), .24f, 0.f, true},
		{FromGun(0.f, 0.f, -.494f), FromGun(0.f, .040f, .110f), FromGun(0.f, -.10f, -.02f), GrabOf(1, {.0282f, -.0108f, .1808f}, {.702782f, -.276376f, .655478f, .008362f}), GrabOf(0, {-.0447f, -.0708f, -.1714f}, {.589833f, .702751f, .327648f, -.225654f}), .10f, 0.f, true}};
	static_assert(std::size(G) == size_t(nr::EGun::Count)); return G[int(nr::GunFrom(Gun))];
}
inline Q GunTo(V Dir, V Up = {0.f, 0.f, 1.f}) { const V Y = Unit(Dir) * -1.f, Z = Unit(Up - Y * Dot(Up, Y)); return Axes(Cross(Y, Z), Y, Z); } // a gun lies like a figure at rest: it points to -y

} // namespace nrp
