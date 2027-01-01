// The small Unreal test: where the eye is. On foot, behind the car and in the driver's seat; in the frame of the rules, without engine code.
#pragma once
#include "Trial/NRTrialMath.h"
#include "Trial/NRTrialRun.h"
#include "Trial/NRViewShapes.h"

namespace nrt {

struct Sight { float X = 0.f, Y = 0.f, Z = 1.62f, Yaw = 0.f, Pitch = 0.f, Roll = 0.f, Up = 63.f; }; // Up: how high the picture reaches, degrees. Roll: leaning right counts up
struct ViewWishes { float FootUp = 63.f; bool bMotion = true; };

// where the parts of a car model are, metres: x to the nose, y to the left, z up from the road
struct CarParts { const char* Name; const char* Body; const char* Whole; const char* FrontWheel; const char* BackWheel; float FrontX, BackX, FrontY, BackY, Hub; }; // Body: without wheels, "" when there is none. From Art/kit/vehicles.py
constexpr CarParts Models[] = { // in the order of nr::EAuto
	{"Black sedan", "SM_Sedan_Body", "SM_Sedan", "SM_Wheel_Sedan", "SM_Wheel_Sedan", 1.62f, -1.62f, 0.805f, 0.805f, 0.35f},
	{"Maroon sedan", "", "SM_Sedan_Maroon", "", "", 1.62f, -1.62f, 0.805f, 0.805f, 0.35f},
	{"Taxi", "SM_Taxi_Body", "SM_Taxi", "SM_Wheel_Sedan", "SM_Wheel_Sedan", 1.62f, -1.62f, 0.805f, 0.805f, 0.35f},
	{"Squad car", "SM_PoliceCar_Body", "SM_PoliceCar", "SM_Wheel_Sedan", "SM_Wheel_Sedan", 1.62f, -1.62f, 0.805f, 0.805f, 0.35f},
	{"Delivery truck", "SM_DeliveryTruck_Body", "SM_DeliveryTruck", "SM_Wheel_Truck", "SM_Wheel_TruckDual", 1.80f, -1.72f, 0.80f, 0.88f, 0.40f},
	{"Getaway sedan", "SM_Sedan_Body", "SM_Sedan", "SM_Wheel_Sedan", "SM_Wheel_Sedan", 1.62f, -1.62f, 0.805f, 0.805f, 0.35f}};
static_assert(sizeof(Models) / sizeof(Models[0]) == size_t(nr::EAuto::Count), "one for every car of the rules");
constexpr float LeanAt = 0.42f, TipAt = 0.62f; // the body leans about a point this high; a car on its side turns about this one

inline float TipLift(float A) { // how high the middle of a car on its side or roof lies above the ground
	constexpr float Edge[3][2] = {{0.78f, 0.f}, {0.96f, 0.5f}, {0.62f, 1.66f}}; float Z = 9.f;
	for (const auto& E : Edge) for (const float S : {-1.f, 1.f}) Z = std::min(Z, S * E[0] * std::sin(A) + (E[1] - 0.62f) * std::cos(A));
	return -Z;
}

class Viewer { // RunT: whatever has Shown() and Free() as TrialRun does. The whole game uses the two views from the car as well
public:
	float Yaw = 0.f, Pitch = 0.f;                 // where he looks on foot
	bool bSeat = false;

	void Face(float To) { Yaw = To; Pitch = 0.f; Glide = 0.f; bFirst = true; }
	void Turn(float Left, float Up, bool bCar) {
		if (!bCar) { Yaw = nr::Turned(Yaw + Left); Pitch = std::clamp(Pitch + Up, -1.36f, 1.36f); return; }
		if (std::fabs(Left) + std::fabs(Up) > 1e-4f) { Idle = 0.f; Round = std::clamp(Round + Left, -2.6f, 2.6f); Rise = std::clamp(Rise + Up, -0.7f, 0.6f); }
	}
	template <class RunT> Sight See(const RunT& R, float Dt, const ViewWishes& W, bool bBehind) {
		const Picture& P = R.Shown(); const bool bCar = P.Mine >= 0 && size_t(P.Mine) < P.Cars.size(); Clock += Dt;
		if (bCar != bWasCar && !bFirst) { From = Last; Glide = 1.f; if (!bCar) { Yaw = CarYaw; Pitch = 0.f; } Round = Rise = 0.f; Idle = 9.f; bCut = true; }
		if (bSeat != bWasSeat || bBehind != bWasBehind) bCut = true;
		bWasCar = bCar; bWasSeat = bSeat; bWasBehind = bBehind;
		Sight S; if (!bCar) S = Foot(P, W); else { const CarShow& C = P.Cars[size_t(P.Mine)]; CarYaw = C.Yaw; if ((Idle += Dt) > (std::fabs(C.Speed) > 3.f ? 0.8f : 2.5f)) { const float K = std::exp(-3.2f * Dt); Round *= K; Rise *= K; } S = bSeat ? Seat(C, Dt, W, bBehind) : Chase(R, P, C, Dt, W, bBehind); }
		bCut = bFirst = false;
		if (Glide > 0.f) { // getting in and out: one movement from the old view to the new one
			Glide = std::max(0.f, Glide - Dt / 0.4f); const float K = Glide * Glide * (3.f - 2.f * Glide); const auto L = [K](float A, float B) { return A + (B - A) * K; };
			S.X = L(S.X, From.X); S.Y = L(S.Y, From.Y); S.Z = L(S.Z, From.Z); S.Yaw = nr::Turned(S.Yaw + nr::Turned(From.Yaw - S.Yaw) * K); S.Pitch = L(S.Pitch, From.Pitch); S.Roll = L(S.Roll, From.Roll); S.Up = L(S.Up, From.Up);
		}
		return Last = S;
	}

private:
	Sight Last, From; float CarYaw = 0.f, Round = 0.f, Rise = 0.f, Idle = 9.f, Glide = 0.f, Far = 6.f, Lead = 0.f, Clock = 0.f; nr::Pt MidWas, OutWas; bool bWasCar = false, bWasSeat = false, bWasBehind = false, bCut = true, bFirst = true;

	Sight Foot(const Picture& P, const ViewWishes& W) const { // the head moves by a centimetre with the steps, it never turns
		const nr::Pt F = nr::Heading(Yaw), Side{F.Y, -F.X}; const float M = W.bMotion ? std::min(1.f, P.Speed / 5.9f) : 0.f, A = P.Stride * 6.2831853f; // Stride: two steps
		const float Sway = std::sin(A) * 0.010f * M + P.Lean, Bob = std::sin(A * 2.f) * 0.014f * M - (W.bMotion ? 0.06f * P.Land : 0.f);
		return {P.X + Side.X * Sway, P.Y + Side.Y * Sway, P.Z + P.Eye + Bob, Yaw, Pitch, W.bMotion ? P.Lean * 0.12f : 0.f, W.FootUp};
	}
	Sight Seat(const CarShow& C, float Dt, const ViewWishes& W, bool bBehind) {
		const bool bTruck = C.Model == int(nr::EAuto::Truck), bTip = C.Tip != 0.f; const float Tall = bTruck ? 0.262f : 0.f, On = bTruck ? 0.07f : 0.f, Turns = bTip ? TipAt : LeanAt;
		Lead += (C.Steer * 0.42f - Lead) * (bCut ? 1.f : 1.f - std::exp(-4.f * Dt)); const float Roll = C.Roll + C.Tip;
		const float A = -0.12f + On + (bBehind ? 0.06f : 0.f), B = (bTruck ? -0.42f : -0.36f) + (bBehind ? 0.16f : 0.f), H = 1.30f + Tall - Turns; // ahead, to the right, up from the point the body turns about
		const float B2 = B * std::cos(Roll) + H * std::sin(Roll), H1 = H * std::cos(Roll) - B * std::sin(Roll), A2 = A * std::cos(C.Pitch) - H1 * std::sin(C.Pitch), H2 = H1 * std::cos(C.Pitch) + A * std::sin(C.Pitch); // lean first, then nose up
		const nr::Pt F = nr::Ahead(C.Yaw), Side{F.Y, -F.X}; const float Z = bTip ? (C.Front + C.Back) * 0.5f + TipLift(C.Tip) : C.Heave + LeanAt, N = W.bMotion ? 0.75f : 0.35f, Fast = std::clamp((std::fabs(C.Speed) - 9.f) / 20.f, 0.f, 1.f);
		return {C.X + F.X * A2 + Side.X * B2, C.Y + F.Y * A2 + Side.Y * B2, Z + H2, nr::Turned(C.Yaw + (bBehind ? 2.72f : Round + Lead)), C.Pitch * N * (bBehind ? -1.f : 1.f) - 0.045f + Rise, (C.Roll * N + C.Tip) * (bBehind ? -1.f : 1.f), 66.f + 7.f * Fast * (W.bMotion ? 1.f : 0.f)};
	}
	template <class RunT> Sight Chase(const RunT& R, const Picture& P, const CarShow& C, float Dt, const ViewWishes& W, bool bBehind) { // the view of Drive, turned by the mouse and taken in before a wall
		const bool bTruck = C.Model == int(nr::EAuto::Truck); const float Tall = bTruck ? 0.75f : 0.f, Top = C.Heave + 1.45f + Tall, A = Round + (bBehind ? 3.1415927f : 0.f), Cos = std::cos(A), Sin = std::sin(A);
		const nr::Pt Mid{C.X, C.Y}, F = nr::Ahead(C.Yaw); nr::Pt Eye = P.bCam ? nr::Pt{P.CamX, P.CamY} - Mid : F * -5.6f, To = P.bCam ? nr::Pt{P.LookX, P.LookY} - Mid : F * 3.f; float EyeZ = (P.bCam ? P.CamZ : 1.95f) + Tall, ToZ = (P.bCam ? P.LookZ : 1.1f) + Tall * 0.7f;
		const auto Spin = [&](nr::Pt V) { return nr::Pt{V.X * Cos - V.Y * Sin, V.X * Sin + V.Y * Cos}; }; Eye = Spin(Eye); To = Spin(To);
		const float Want = std::max(0.5f, nr::Len(Eye)); EyeZ = std::max(C.Heave + 0.5f, EyeZ - Rise * Want * 0.8f); ToZ += std::max(0.f, Rise) * 1.5f;
		// three lines from the roof to the eye: a wall and what hangs from it take it in, a single post at the side does not. A wall does it at once, what hangs there within a few pictures.
		// The same is asked for where car and eye will be in an eighth of a second, so that a corner takes the eye in gently before it stands in the way.
		const nr::Pt Out = Eye * (1.f / Want); const auto Reach = [&](nr::Pt M, nr::Pt To2, float& Stone) { const nr::Pt Side{To2.Y, -To2.X}; float Got = Want; Stone = Want; int Hits = 0;
			for (const float S : {0.f, -0.34f, 0.34f}) { const nr::Pt O = M + Side * S, E = O + To2 * (Want + 0.3f); const float Ez = Top + (EyeZ - Top) * (Want + 0.3f) / Want, Hard = R.Free(O, Top, E, Ez), K = std::min(Hard, Hanging(O, Top, E, Ez)); if (Hard < 0.999f) Stone = std::min(Stone, Hard * (Want + 0.3f) - 0.3f); if (K < 0.999f) { Hits += S == 0.f ? 2 : 1; Got = std::min(Got, K * (Want + 0.3f) - 0.3f); } }
			if (Hits < 2) Got = Stone = Want; return std::max(0.6f, Got); };
		float Stone, Any; const float Got = Reach(Mid, Out, Stone); float Soon = Got;
		if (!bCut && Mid.Dist(MidWas) < 1.f) for (const float Ahead : {0.04f, 0.08f, 0.125f}) { const float N = Ahead / std::max(Dt, 0.001f); nr::Pt Next = Mid + (Mid - MidWas) * N; if (R.Free(Mid, Top, Next, Top) < 0.999f) Next = Mid; Soon = std::min(Soon, Reach(Next, nr::Norm(Out + (Out - OutWas) * N), Any)); }
		MidWas = Mid; OutWas = Out;
		if (bCut) Far = Got; else { float To_ = Soon < Far ? std::max(Soon, Far - 30.f * Dt) : Far + (Soon - Far) * (1.f - std::exp(-2.6f * Dt)); if (Got < Far) To_ = std::min(To_, std::max(Got, std::min(Stone, Far - 55.f * Dt))); Far = To_; }
		const float Share = std::min(1.f, Far / Want); EyeZ = Top + (EyeZ - Top) * Share; if (const float Up = C.Heave + (bTruck ? 2.75f : 1.85f); Far < 3.1f && EyeZ < Up && Hanging(Mid, Top, Mid + Out * (Far + 0.15f), Up + 0.15f) >= 1.f) EyeZ = Up; // close by it looks over the roof, unless something hangs there
		const float Q = W.bMotion ? P.Shake * 0.05f : 0.f; const nr::Pt At = Mid + Out * Far, D = Mid + To - At; const float Z = EyeZ + std::sin(Clock * 53.f) * Q;
		return {At.X + std::sin(Clock * 41.f) * Q, At.Y, Z, nr::YawOfDrive(D), std::atan2(ToZ - Z, std::max(0.3f, nr::Len(D))), W.bMotion ? -P.CamRoll : 0.f, W.bMotion ? P.Fov : 60.f + (P.Fov - 60.f) * 0.3f};
	}
};

} // namespace nrt
