// The whole game in Unreal, the part without Unreal in it: where the eye is, how it is shaken, and what the hand on the controller feels.
// On foot, at the dial and in the waiting car this is a copy of Web/src/camera.js; at the wheel it is the view that was proven in Trial/NRTrialView.h.
// The middle of the picture is always the line the rules shoot along: steps, sway, shake and hits move the eye by centimetres and tilt it, they never turn it.
#pragma once
#include "Game/NRGameControls.h"
#include "Game/NRGameRun.h"
#include "Game/NRShopBoxes.h"
#include "Trial/NRTrialView.h"
#include <span>

namespace nrg {

inline float Soft(float K) { K = std::clamp(K, 0.f, 1.f); return K * K * (3.f - 2.f * K); }
inline float Bell(float T, float A, float B) { return Soft(T / A) * (1.f - Soft((T - B) / (1.f - B))); }
inline float Ease(float Rate, float Dt) { return 1.f - std::exp(-Rate * Dt); }
struct Spring { float K = 180.f, D = 18.f, X = 0.f, V = 0.f; float Step(float Dt, float To = 0.f) { const int N = int(std::ceil(Dt / 0.012f)); const float H = N ? Dt / float(N) : 0.f; for (int I = 0; I < N; ++I) { V += ((To - X) * K - V * D) * H; X += V * H; } return X; } }; // settles without swinging for ever
struct GunFeel { float Fov, Kick; bool bScope; }; constexpr GunFeel GunFeels[] = {{60.f, 0.30f, false}, {62.f, 0.52f, false}, {62.f, 0.10f, false}, {58.f, 0.46f, true}, {62.f, 0.18f, false}, {60.f, 0.26f, false}, {63.f, 0.66f, false}, {59.f, 0.22f, false}}; // in the order of nr::EGun. Fov: height of the view over the sights. The last four are first values
static_assert(std::size(GunFeels) == size_t(nr::EGun::Count)); inline int FeelOf(float Gun) { return std::clamp(int(Gun), 0, int(nr::EGun::Count) - 1); }
inline float AdsOf(const State& S) { const float A = 1.f - std::clamp(S.AimIn, 0.f, 1.f); return S.Masked > 0.f && S.Climb <= 0.f ? 1.f - A * A : 0.f; } // how far the sights are up. The hands and the view take the same number

inline nrt::CarShow ShowOf(const CarPic& C) { nrt::CarShow Q; Q.Id = C.Id; Q.Model = int(C.Model); Q.bMine = C.Has(CarMine); Q.bDriven = C.By != nr::EDriver::None; Q.bLamps = C.Has(CarLamps); Q.bSiren = C.Has(CarSiren); Q.X = C.X; Q.Y = C.Y; Q.Yaw = C.Yaw; Q.Speed = C.Speed; Q.Steer = C.Steer; Q.Wheels = C.WheelTurn; Q.WheelsBack = C.WheelTurnBack; Q.Roll = C.Roll; Q.Pitch = C.Pitch; Q.Heave = C.Heave; Q.Front = C.Front; Q.Back = C.Back; Q.Tip = C.Tip; Q.Brake = C.Braking; return Q; } // for ANRTrialCar, which draws the cars here too

// The head goes from where the rules have it towards where the picture wants it, and stops 21.5 cm before anything the rules know: sills, window bars and cornices stand out up to 18 cm from their walls. Where it is narrower from the start it comes no nearer. Tests/solid_check.cpp moves heads with it too.
template <class SolidT> void HeadTo(nrt::Sight& E, float ToX, float ToY, float ToZ, const SolidT& Solid) {
	const float DX = ToX - E.X, DY = ToY - E.Y, DZ = ToZ - E.Z, Room = std::clamp(Solid(E.X, E.Y, E.Z) - .002f, .03f, .215f); const int N = std::max(1, int(std::ceil(std::sqrt(DX * DX + DY * DY + DZ * DZ) / .05f))); const auto Fits = [&](float K) { return Solid(E.X + DX * K, E.Y + DY * K, E.Z + DZ * K) >= Room; };
	float Good = 0.f, Bad = -1.f; for (int I = 1; I <= N; ++I) { const float K = float(I) / float(N); if (!Fits(K)) { Bad = K; break; } Good = K; } if (Bad > 0.f) for (int I = 0; I < 5; ++I) { const float K = (Good + Bad) * .5f; (Fits(K) ? Good : Bad) = K; } E.X += DX * Good; E.Y += DY * Good; E.Z += DZ * Good;
}

// The cars as they are drawn, his own too, for the way in and out and for the view behind the car. While he drives the rules keep only those that have a place of their own among the standing cars; one that was pushed or has only just stopped is not there, and a van is as high as the eye.
struct CarBox { float X0, X1, Y, Z; }; constexpr CarBox VanBoxes[] = {{-3.2f, 2.85f, 1.08f, 1.45f}, {-3.1f, 0.f, 1.06f, 2.53f}, {0.f, 0.8f, 0.72f, 2.15f}}, SedanBoxes[] = {{-2.7f, 2.65f, 0.97f, 1.0f}, {-2.3f, 1.25f, 0.8f, 1.3f}, {-2.f, 1.2f, 0.7f, 1.73f}, {-0.5f, 0.2f, 0.4f, 2.02f}}; // from the back to the front, to the side, up
inline std::span<const CarBox> BoxesOf(const CarPic& C) { return C.Model == nr::EAuto::Truck ? std::span<const CarBox>(VanBoxes) : std::span<const CarBox>(SedanBoxes).first(C.Model == nr::EAuto::Taxi || C.Model == nr::EAuto::Squad ? 4 : 3); } // the last one: the lamp on the roof
inline float CarGap(const State& S, float X, float Y, float Z, float Most) { // metres to the nearest of them, 0 inside one
	float D = Most; for (const CarPic& C : S.Cars) { const float DX = X - C.X, DY = Y - C.Y; if (std::fabs(DX) > 3.4f + Most || std::fabs(DY) > 3.4f + Most) continue; const nr::Pt F = nr::Heading(C.Yaw); const float A = DX * F.X + DY * F.Y, B = std::fabs(DY * F.X - DX * F.Y); for (const CarBox& Q : BoxesOf(C)) D = std::min(D, std::hypot(std::max({Q.X0 - A, 0.f, A - Q.X1}), std::max(0.f, B - Q.Y), std::max(0.f, Z - C.Heave - Q.Z))); } return D;
}
inline float PastVans(const State& S, nr::Pt P, float ZP, nr::Pt E, float ZE) { // how far of the way from P to E no standing van is, 0..1
	float Best = 1.f; for (const CarPic& C : S.Cars) { if (C.Model != nr::EAuto::Truck || C.By != nr::EDriver::None || C.Has(CarMine) || std::fabs(P.X - C.X) > 14.f || std::fabs(P.Y - C.Y) > 14.f) continue; const nr::Pt F = nr::Heading(C.Yaw), D = E - P, O = P - nr::Pt{C.X, C.Y}; const float From[3] = {O.X * F.X + O.Y * F.Y, O.Y * F.X - O.X * F.Y, ZP - C.Heave}, Go[3] = {D.X * F.X + D.Y * F.Y, D.Y * F.X - D.X * F.Y, ZE - ZP};
		for (const CarBox& Q : VanBoxes) { const float Lo[3] = {Q.X0, -Q.Y, 0.f}, Hi[3] = {Q.X1, Q.Y, Q.Z}; float T0 = 0.f, T1 = Best; for (int K = 0; K < 3 && T0 < T1; ++K) { if (std::fabs(Go[K]) < 1e-6f) { if (From[K] < Lo[K] || From[K] > Hi[K]) T1 = -1.f; continue; } const float U = (Lo[K] - From[K]) / Go[K], V = (Hi[K] - From[K]) / Go[K]; T0 = std::max(T0, std::min(U, V)); T1 = std::min(T1, std::max(U, V)); } if (T0 < T1 && T0 > 0.f) Best = T0; } }
	return Best;
}

enum class EEye : uint8_t { None, Foot, Dial, Seat, Drive };
struct Rumble { float Strong = 0.f, Weak = 0.f, Seconds = 0.f; };
struct Sees { // what the view hands to every part
	nrt::Sight Eye;                // in the frame of the rules; Eye.Up is how high the picture reaches
	EEye Mode = EEye::None;
	float Ads = 0.f; bool bScoped = false; // bScoped: only the glass is seen, no hands, no gun
	float Ahead = 9.f;             // metres to the wall in front, 9 for none: the gun is drawn in
	bool bHands = true;            // the own hands are drawn
	bool bCabin = false;           // sits inside a car: its own shell is seen from within
	bool bSwitch = false;          // the eye jumped in this picture: no trails, no smoothing over it
	float Into = 1.f;              // 0..1 while the eye moves into or out of a car
};

class Rig {
public:
	float Yaw = 0.f, Pitch = 0.f;  // where he looks on foot. The run hears it from here
	void Face(float To, float High = 0.f) { Yaw = To; Pitch = High; }
	void Reset() { const float A = Yaw, B = Pitch; const uint32_t D = Dice; *this = Rig(); Yaw = A; Pitch = B; Dice = D; }
	const Sees& Last() const { return Out; }
	Rumble Felt() { const Rumble R = Rumble_; Rumble_ = {}; return R; } // once, for the controller

	void Turn(float Left, float High, const State& S) {
		if (S.Driving()) { Car.Turn(Left, High, true); return; } if (S.Dial > 0.f) return;
		Yaw = nr::Turned(Yaw + Left); Pitch = std::clamp(Pitch + High, -1.36f, 1.36f);
		if (High * KickP < 0.f) PullP = std::clamp(PullP + High, -std::fabs(KickP), std::fabs(KickP)); if (Left * KickY < 0.f) PullY = std::clamp(PullY + Left, -std::fabs(KickY), std::fabs(KickY)); // the gun climbs and the hand pulls against it: what the hand has taken back must not be taken back a second time when the gun settles
	}
	void Shake(float A) { Trauma = std::min(1.f, std::sqrt(Trauma * Trauma + A * 9.f)); }
	void Hear(const Event& E, const State& S) { // everything that moves the head or the controller
		using enum nr::EJobCue; const float Far = std::hypot(E.X - S.X, E.Y - S.Y);
		if (E.From == EFrom::Job) switch (nr::EJobCue(E.What)) {
			case Shot: if (E.Who == 0 && E.bFirst) { const int G = FeelOf(E.Value); Kz.V = std::min(Kz.V + GunFeels[G].Kick, 1.1f); Kr.V += Any() * GunFeels[G].Kick * 0.22f; constexpr Rumble L[] = {{.6f, .5f, .09f}, {.9f, .7f, .13f}, {.25f, .35f, .045f}, {.8f, .6f, .12f}, {.35f, .4f, .06f}, {.5f, .5f, .08f}, {1.f, .8f, .15f}, {.5f, .45f, .07f}}; static_assert(std::size(L) == size_t(nr::EGun::Count)); Feel(L[G]); } break;
			case HitMe: { const float A = std::atan2(-(E.ToX - S.X), E.ToY - S.Y) - Yaw, K = std::clamp(E.Value / 26.f, 0.35f, 1.2f), Sin = std::sin(A); Kx.V = std::clamp(Kx.V + Sin * K * 0.8f, -1.2f, 1.2f); Kz.V = std::clamp(Kz.V + std::cos(A) * K * 0.7f, -1.2f, 1.2f); Kr.V = std::clamp(Kr.V - (Sin == 0.f ? 0.3f : Sin) * K * 0.85f, -1.2f, 1.2f); Ky.V = std::clamp(Ky.V - K * 0.35f, -1.5f, 1.5f); Feel({.8f, .6f, .16f}); break; }
			case Land: Ky.V = std::clamp(Ky.V - std::sqrt(34.f * std::max(0.f, E.Value)) * 0.48f, -4.4f, 1.5f); break;
			case NearMiss: Shake(.004f); break; case ArmourGone: case TankBurst: Shake(.02f); break; case GoesLoud: Shake(.02f); break; case Melee: case GlassSmash: Shake(.008f); break; case WaveStart: Shake(.01f); break; case WayBlocked: Feel({.25f, .2f, .12f}); break; case WayClear: Feel({.5f, .3f, .2f}); break; case StaffAlarm: Feel({.4f, .5f, .2f}); break; case SquadTurns: if (Far < 30.f) Feel({.3f, .4f, .15f}); break; case SpecialComes: case SpecialActs: if (Far < 25.f) Feel({.35f, .5f, .18f}); break; case FrontSmashed: Shake(.03f); break; case Breach: if (E.Value > 0.f) Shake(.05f / (1.f + Far * .2f)); break;
			case IAmDown: Shake(.06f); Feel({1.f, 1.f, .4f}); break; case IShout: if (S.Masked <= 0.f) Ky.V += .5f; break; case TrainComes: Train = 11.f; break; case DialTick: Feel({0.f, .12f, .018f}); break; case DialGate: Feel({.4f, .3f, .06f}); break; default: break;
		} else if (E.Is(nr::EDriveCue::CrashWall) || E.Is(nr::EDriveCue::CrashCar)) { if (Far < 4.f) { Shake(std::clamp(E.Value * .004f, 0.f, .05f)); Feel({std::clamp(E.Value / 9.f, .2f, 1.f), .6f, .2f}); } } else if (E.Is(nr::EDriveCue::CarHit)) { if (Far < 4.f) Shake(.01f); } else if (E.Is(nr::EDriveCue::HideIn)) Feel({0.f, .25f, .12f}); else if (E.Is(nr::EDriveCue::HideFound)) { Shake(.012f); Feel({.9f, .8f, .35f}); } else if (E.Is(nr::EDriveCue::Surrounded)) { Shake(.015f); Feel({1.f, .8f, .45f}); } else if (E.Is(EOwn::NotNow)) Feel({0.f, .25f, .06f}); else if (E.Is(EOwn::MyKill)) Feel({.5f, .8f, .09f}); else if (E.Is(EOwn::Wait) && E.Value == 2.f) Shake(.016f);
	}

	const Sees& See(const Run& R, const Options& O, const Input& I, float Dt) {
		const State& S = R.Shown(); Time += Dt; Out.bSwitch = false; Out.Ahead = 9.f; const float M = O.bMotion ? 0.f : 1.f; bool bCut = false;
		if (bPlaced) { const float DX = S.X - X, DY = S.Y - Y, L = std::hypot(DX, DY); Nook_ = (S.Drive.Hunt.Hide >= 3.f) != bHid ? .3f : Nook_ - Dt; if (Nook_ > 0.f && L > .05f && L < 2.6f && Mode == EEye::Foot && (nr::NookStands(S.X, S.Y) || nr::NookStands(X, Y))) bCut = true; else if (Nook_ > 0.f && L > .05f && L < 2.6f && Mode == EEye::Foot) { SlipX -= DX; SlipY -= DY; } else if (L > 1.2f && S.Climb <= 0.f && Mode == EEye::Foot && S.InCar <= 0.f) bCut = true; else if (L > std::max(S.Speed, 1.5f) * Dt * 1.6f + 0.03f && Mode == EEye::Foot && S.Climb <= 0.f && L > 0.f) { const float K = 1.f - std::max(S.Speed, 1.5f) * Dt / L; SlipX -= DX * K; SlipY -= DY * K; } } X = S.X; Y = S.Y; bPlaced = true; bHid = S.Drive.Hunt.Hide >= 3.f; Low_ += ((bHid && std::hypot(SlipX, SlipY) < .3f ? nr::NookStands(S.X, S.Y) ? .08f : 1.f : 0.f) - Low_) * Ease(6.f, Dt); // over the crates first, then down: a small push by the rules is spread over a moment, and so is the step into a hiding place
		if (S.Drive.Hunt.Hide == 4.f && (Beat_ -= Dt) <= 0.f) { const float A = std::clamp(S.Drive.Hunt.HideCheck, 0.f, 1.f); Beat_ = .95f - .5f * A; Feel({.2f + .35f * A, .1f, .09f}); } // an officer looks at his hiding place: his heart, faster and faster
		if (bCut) { SlipX = SlipY = Rise = 0.f; bFloor = false; Mode = EEye::None; K_ = 1.f; Out.bSwitch = true; }
		const float Q = M * O.Shake; Trauma = std::max(0.f, Trauma - Dt * 1.5f); const float N = Trauma * Trauma * Q; Side = Kx.Step(Dt) * Q + N * .035f * std::sin(Time * 47.f + 1.f); Up = Ky.Step(Dt) * M + N * .035f * std::sin(Time * 59.f); Back = Kz.Step(Dt) * Q; Tilt = Kr.Step(Dt) * Q + N * .030f * std::sin(Time * 41.f + 2.f); if (Train > 0.f) { Train -= Dt; const float K = std::min(1.f, Train) * Q; Up += std::sin(Time * 61.f) * .0035f * K; Tilt += std::sin(Time * 37.f) * .0012f * K; }
		Settle(S); Out.Ads = AdsOf(S); Out.bScoped = GunFeels[FeelOf(S.Gun)].bScope && Out.Ads > 0.93f && !S.Driving() && S.InCar <= 0.f;
		if (S.Driving()) Wheel(R, O, I, Dt); else if (S.InCar > 0.f) Sit(S, O, Dt, M); else if (S.Dial > 0.f) Dialling(Dt); else Walk(R, O, I, Dt, M);
		if (!Fine(Out.Eye)) { const nrt::Sight Kept = Good; Reset(); Good = Kept; if (!std::isfinite(Yaw + Pitch)) { Yaw = Kept.Yaw; Pitch = Kept.Pitch; } Out.Eye = Now = Good; Out.bSwitch = true; } else Good = Out.Eye; // one place that is no number must not stay in what the eye remembers
		Out.Mode = Mode; Out.Into = Mode == EEye::Drive || Mode == EEye::Seat || bDoor ? K_ : 1.f; Out.bCabin = Mode == EEye::Seat || (Mode == EEye::Drive && O.bSeat);
		Out.bHands = !Out.bScoped && S.Dial <= 0.f && S.Stage < 4.f && (Mode == EEye::Foot ? !(bDoor && K_ < 0.55f) : Mode == EEye::Drive && O.bSeat && K_ >= 0.6f); return Out;
	}

	// ---- views of the opening, the title and the picture of the shop ----
	static nrt::Sight At(float X, float Y, float Z, float ToX, float ToY, float ToZ, float Fov) { nrt::Sight E; E.X = X; E.Y = Y; E.Z = Z; E.Yaw = std::atan2(-(ToX - X), ToY - Y); E.Pitch = std::atan2(ToZ - Z, std::hypot(ToX - X, ToY - Y)); E.Roll = 0.f; E.Up = Fov; return E; }
	static nrt::Sight TitleEye(float T, bool bStill) { const float K = bStill ? 0.f : std::sin(T * .05f) * .5f + .5f; return At(-7.6f + 2.2f * K, -13.9f + .7f * K, 1.5f, 1.6f + .8f * K, -2.5f, 2.9f, 58.f); }
	static nrt::Sight PhotoEye() { return At(-5.4f, -13.8f, 1.7f, .6f, 0.f, 2.7f, 52.f); }
	static constexpr float CoinEnds = 6.4f, WalkEnds = 11.2f, InsideEnds = 15.6f, CoinLands = 3.3f; // seconds of the opening
	static nrt::Sight OpeningEye(float T) { if (T < WalkEnds) { const float Q = Soft((T - CoinEnds) / (WalkEnds - CoinEnds)); return At(-7.5f + 2.5f * Q, -15.5f + .7f * Q, .42f + .2f * Q, 2.2f - Q, -3.4f, 1.8f - .3f * Q, 48.f); } const float K = std::clamp((T - WalkEnds) / (InsideEnds - WalkEnds), 0.f, 1.f); return At(-.9f + .45f * Soft(K), 4.6f - .5f * K, 1.42f, .7f, -2.f, 1.38f, 40.f); }
	static void OpeningCrew(float T, std::vector<Person>& L) { // the four who walk up to the shop
		L.clear(); if (T < CoinEnds || T >= InsideEnds) return; const bool bIn = T >= WalkEnds; const float K = bIn ? std::min(1.f, (T - WalkEnds) / (InsideEnds - WalkEnds) * 1.5f) : (T - CoinEnds) / (WalkEnds - CoinEnds), Gap = bIn ? .74f : .85f, Y0 = bIn ? -6.8f : -14.f, Y1 = bIn ? -1.9f : -6.8f;
		for (int I = 0; I < 4; ++I) { Person P; P.Id = I == 3 ? 990 : 100 + I; P.Kind = I == 3 ? nr::EKind::Dot : nr::EKind(int(nr::EKind::Dot) + I); P.X = .55f + (float(I) - 1.5f) * Gap; P.Y = Y0 + (Y1 - Y0) * K + float(I % 2) * .5f - (I == 1 ? .35f : 0.f); P.Z = P.Y < -4.1f && P.Y > -16.1f ? -.13f : 0.f; P.Speed = K < 1.f ? 1.32f : 0.f; P.Pose = K < 1.f ? nr::EPose::Walk : nr::EPose::Stand; P.PoseTime = T; P.Flags = nr::FlagMasked; L.push_back(P); }
	}

private:
	static bool Fine(const nrt::Sight& E) { return std::isfinite(E.X + E.Y + E.Z + E.Yaw + E.Pitch + E.Roll + E.Up); }
	Sees Out; nrt::Sight From, Now, Good; float Bend[3]{}, Goal[3]{}; nrt::Viewer Car; EEye Mode = EEye::None; float K_ = 1.f, T_ = 0.f, Time = 0.f; bool bHid = false; float Low_ = 0.f, Beat_ = 0.f, Nook_ = 0.f; bool bDoor = false, bPlaced = false, bFloor = false; float X = 0.f, Y = 0.f, SideIn = 1.f, SeatX = 0.f, SeatY = 0.f, SeatYaw = 0.f; bool bTruck = false;
	float Near_ = 0.f, SlipX = 0.f, SlipY = 0.f, Rise = 0.f, Floor_ = 0.f, Amp = 0.f, Roll = 0.f, Add = 0.f, Scope = 0.f, Trauma = 0.f, Train = 0.f, Side = 0.f, Up = 0.f, Back = 0.f, Tilt = 0.f, KickP = 0.f, KickY = 0.f, PullP = 0.f, PullY = 0.f; float Tight = 0.f, Wide_[8] = {1.6f, 1.6f, 1.6f, 1.6f, 1.6f, 1.6f, 1.6f, 1.6f}; int Turn_ = 0; Spring Kx{230.f, 22.f}, Ky{130.f, 16.f}, Kz{260.f, 24.f}, Kr{190.f, 18.f}; Rumble Rumble_; uint32_t Dice = 77;
	float Any() { Dice = Dice * 1664525u + 1013904223u; return float(Dice >> 16) / 32768.f - 1.f; }
	void Feel(Rumble R) { if (R.Strong + R.Weak >= Rumble_.Strong + Rumble_.Weak) Rumble_ = R; }
	bool Go(EEye To, float T) { if (To == Mode) return false; if (Mode != EEye::None && T > 0.f) { From = Now; K_ = 0.f; T_ = T; } else { K_ = 1.f; Out.bSwitch = true; } Mode = To; bDoor = false; return true; }
	void Settle(const State& S) { const auto One = [](float Was, float To, float& Pull) { const float Fell = std::fabs(To) < std::fabs(Was) ? Was - To : 0.f; if (Pull == 0.f || Pull * Was >= 0.f) { Pull = 0.f; return 0.f; } const float B = (Fell > 0.f ? 1.f : -1.f) * std::min(std::fabs(Fell), std::fabs(Pull)); Pull = std::fabs(To) < 1e-4f ? 0.f : Pull + B; return B; }; Pitch = std::clamp(Pitch + One(KickP, S.KickP, PullP), -1.36f, 1.36f); Yaw = nr::Turned(Yaw + One(KickY, S.KickY, PullY)); KickP = S.KickP; KickY = S.KickY; }
	// Between the car and his feet the eye flies free, past lamps, posts and signs: a straight line where nothing stands in it, otherwise bent to the side or up. Room: metres to the nearest thing on what is left of the way.
	void Spot(const nrt::Sight& To, const float* B, float K, float* P) const { const float W = 4.f * K * (1.f - K); P[0] = From.X + (To.X - From.X) * K + B[0] * W; P[1] = From.Y + (To.Y - From.Y) * K + B[1] * W; P[2] = From.Z + (To.Z - From.Z) * K + B[2] * W; }
	float Room(const Run& R, const nrt::Sight& To, const float* B, float K0, float Want, bool bWhole = false) const { // bWhole: the least of the whole way, to compare ways of which none is clear
		const int N = std::max(4, int(std::ceil(((1.f - K0) * std::hypot(To.X - From.X, To.Y - From.Y, To.Z - From.Z) + std::hypot(B[0], B[1], B[2]) * 2.f) / .09f))); float P[3], Q[3], G = .15f; const bool bTown = R.Latest().Gray <= 0.f; Spot(To, B, K0, Q);
		for (int I = 1; I <= N; ++I) { Spot(To, B, K0 + (1.f - K0) * float(I) / float(N), P); G = std::min(G, Clear(R, P[0], P[1], P[2])); if (G < (bWhole ? .001f : Want)) return G; if ((I % 3 == 0 || I == N) && bTown) { if (nrt::Hanging({Q[0], Q[1]}, Q[2], {P[0], P[1]}, P[2]) < 1.f) return 0.f; std::copy(P, P + 3, Q); } } return G;
	}
	void Fly(const Run& R, const nrt::Sight& To, float K, float Dt) {
		Near_ = std::max(0.f, .13f - std::min(CarGap(R.Shown(), From.X, From.Y, From.Z, .13f), CarGap(R.Shown(), To.X, To.Y, To.Z, .13f))); const float Want = std::min({.12f, Clear(R, From.X, From.Y, From.Z) - .01f, Clear(R, To.X, To.Y, To.Z) - .01f}); const bool bFirst = K_ - Dt / T_ <= 0.f; if (bFirst) for (int I = 0; I < 3; ++I) Bend[I] = Goal[I] = 0.f;
		if (Room(R, To, Goal, K, Want) < Want) { const float DX = To.X - From.X, DY = To.Y - From.Y, L = std::max(.01f, std::hypot(DX, DY)); float Best = -1.f, Pick[3]{}; // the smallest bend that goes clear, or the clearest
			for (const float By : {0.f, .25f, .5f, .9f, 1.4f}) for (int I = 0; I < 5 && Best < Want; ++I) { constexpr float A[5] = {1.f, -1.f, 0.f, .7f, -.7f}, U[5] = {0.f, 0.f, 1.f, .7f, .7f}; const float B[3] = {-DY / L * A[I] * By, DX / L * A[I] * By, U[I] * By}; if (const float G = Room(R, To, B, K, Want, true); G > Best) { Best = G; std::copy(B, B + 3, Pick); } if (By == 0.f) break; } std::copy(Pick, Pick + 3, Goal); }
		for (int I = 0; I < 3; ++I) Bend[I] += (Goal[I] - Bend[I]) * (bFirst ? 1.f : Ease(14.f, Dt)); float P[3]; Spot(To, Bend, K, P);
		for (int N = 0; N < 3; ++N) { const float G = Clear(R, P[0], P[1], P[2]); if (G >= std::min(.09f, Want)) break; float D[3]; for (int I = 0; I < 3; ++I) { float A[3] = {P[0], P[1], P[2]}, C[3] = {P[0], P[1], P[2]}; A[I] += .02f; C[I] -= .02f; D[I] = Clear(R, A[0], A[1], A[2]) - Clear(R, C[0], C[1], C[2]); } const float L = std::hypot(D[0], D[1], D[2]); if (L < 1e-5f) break; for (int I = 0; I < 3; ++I) P[I] += D[I] / L * (std::min(.09f, Want) - G + .003f); } // something came into the way: aside
		Now.X = P[0]; Now.Y = P[1]; Now.Z = P[2];
	}
	void Put(const nrt::Sight& To, float Dt, const Run* R = nullptr) { // the last step for everybody: mix with where the eye came from. R: the way there must go clear of everything
		Now = To; if (K_ < 1.f) { K_ = std::min(1.f, K_ + Dt / T_); const float K = Soft(K_), I = 1.f - K; const auto L = [K](float A, float B) { return A + (B - A) * K; }; Now.Yaw = nr::Turned(From.Yaw + nr::Turned(To.Yaw - From.Yaw) * K); Now.Pitch = L(From.Pitch, To.Pitch); Now.Roll = L(From.Roll, To.Roll); Now.Up = L(From.Up, To.Up);
			if (bDoor) { const float A = bTruck ? .27f : -.02f, B = (bTruck ? .86f : .84f) * SideIn, H = bTruck ? 1.715f : 1.37f; const nr::Pt F = nr::Heading(SeatYaw); const float WX = SeatX + F.X * A - F.Y * B, WY = SeatY + F.Y * A + F.X * B, WZ = -.13f + H; const auto C = [&](float P, float W, float Q) { return P * I * I + (2.f * W - .5f * P - .5f * Q) * 2.f * K * I + Q * K * K; }; Now.X = C(From.X, WX, To.X); Now.Y = C(From.Y, WY, To.Y); Now.Z = C(From.Z, WZ, To.Z); } // in and out through the open window
			else if (R) Fly(*R, To, K, Dt); else { Now.X = L(From.X, To.X); Now.Y = L(From.Y, To.Y); Now.Z = L(From.Z, To.Z); } }
		Out.Eye = Now;
	}
	float SideOf(float PX, float PY) const { const nr::Pt F = nr::Heading(SeatYaw); return (PY - SeatY) * F.X - (PX - SeatX) * F.Y >= 0.f ? 1.f : -1.f; }
	void Walk(const Run& R, const Options& O, const Input& I, float Dt, float M) {
		const State& S = R.Shown(); const EEye Old = Mode; if (Go(EEye::Foot, Old == EEye::Seat || Old == EEye::Drive ? (Old == EEye::Seat || O.bSeat ? .75f : .6f) : .32f)) { bDoor = Old == EEye::Seat || (Old == EEye::Drive && O.bSeat); if (bDoor) SideIn = SideOf(S.X, S.Y); if (Old == EEye::Drive) { Yaw = S.Yaw; Pitch = 0.f; } bFloor = false; Rise = 0.f; }
		const float Down = S.Down > 0.f ? 1.f : 0.f, Slide = std::max(0.f, S.Slide), Climb = std::max(0.f, S.Climb), Ads = Soft(Out.Ads), RunK = S.Sprinting > 0.f && S.Speed > 3.6f ? 1.f : 0.f; const bool bAir = S.Air > 0.f;
		if (!bFloor) Floor_ = S.Floor; bFloor = true; const float Jump = S.Floor - Floor_, Own = std::max(S.Speed, .5f) * Dt * .25f; if (std::fabs(Jump) > Own && Climb <= 0.f && !bAir) Rise -= (Jump > 0.f ? 1.f : -1.f) * (std::fabs(Jump) - Own); Rise *= 1.f - Ease(9.5f, Dt); Floor_ = S.Floor; // the rules bend the knees and swing the legs over things; here only a step of the floor is softened
		const float B0 = O.bBob ? M : 0.f, Calm = 1.f - .5f * Tight, A = std::clamp(S.Speed / 3.3f, 0.f, 1.55f) * B0 * Calm * (1.f - .92f * Ads) * (Slide > 0.f || Climb > 0.f || Down > 0.f || bAir ? 0.f : 1.f) * (S.Crouched > 0.f ? .8f : 1.f); Amp += (A - Amp) * Ease(A > Amp ? 9.f : 7.f, Dt); // lowest when a foot comes down. Distance drives it, so feet and eye agree at any speed
		const float B = S.Stride * 6.2831853f, BX = std::sin(B) * .015f * Amp, BY = -(.5f + .5f * std::cos(2.f * B)) * .030f * Amp, Idle = std::sin(Time * 1.55f) * .0022f * B0 * (1.f - .8f * Ads) + (S.Breath > 0.f ? std::sin(Time * 5.4f) * .006f * B0 * (1.f - .7f * Ads) : 0.f), Reach = S.Entering > 0.f ? Soft(S.Entering) : 0.f;
		const float To = Down * .40f - I.Right * .011f * M * Calm * (S.Speed > 1.f ? 1.f : 0.f) * (1.f - Ads) - S.Lean * .16f * (M > 0.f ? 1.f : .3f) + (Slide > 0.f ? .045f * Bell(Slide, .2f, .7f) * M : 0.f) + (Climb > 0.f ? .06f * Bell(Climb, .4f, .6f) * M : 0.f); Roll += (To - Roll) * Ease(Down > 0.f ? 6.f : 9.f, Dt); // here leaning to the left counts up, as in the browser
		const GunFeel& G = GunFeels[FeelOf(S.Gun)]; const float More = M * (RunK * 5.f * (1.f - .6f * Tight) + (Slide > 0.f ? 7.f * Bell(Slide, .12f, .55f) : 0.f)); Add += (More - Add) * Ease(More > Add ? 8.f : 6.f, Dt); Scope += ((Out.bScoped ? 1.f : 0.f) - Scope) * Ease(38.f, Dt); if (Scope < .002f) Scope = 0.f; const float Wide = O.Fov + Add, Fov = Wide + (std::min(O.Fov, G.Fov) - Wide) * Ads; SlipX *= 1.f - Ease(11.f, Dt); SlipY *= 1.f - Ease(11.f, Dt);
		const nr::Pt F = nr::Heading(Yaw), Rt{F.Y, -F.X}; const float SideBy = S.Lean + BX + Side, H = S.Floor + Rise + S.EyeH - Low_ * std::max(0.f, S.EyeH - 1.05f); nrt::Sight E; // he crouches in a hiding place
		 E.X = S.X; E.Y = S.Y; E.Z = H; Guard(R, E, S.X + Rt.X * SideBy - F.X * Back + SlipX, S.Y + Rt.Y * SideBy - F.Y * Back + SlipY, std::max(H + BY + Idle + Up - Reach * .16f, S.Floor + .2f));
		E.Yaw = nr::Turned(Yaw + S.KickY); E.Pitch = std::clamp(Pitch + S.KickP, -1.5f, 1.5f); E.Roll = -(Roll + Tilt + std::sin(B) * .0035f * Amp * RunK); E.Up = Fov + (17.f - Fov) * Scope; Put(E, Dt, &R);
		const float C = std::cos(Now.Pitch); const nr::Pt L = nr::Heading(Now.Yaw); const float Free = R.Free({Now.X, Now.Y}, Now.Z, {Now.X + L.X * C * 1.4f, Now.Y + L.Y * C * 1.4f}, Now.Z + std::sin(Now.Pitch) * 1.4f); Out.Ahead = Free < .999f ? Free * 1.4f : 9.f; Narrow(R, Dt);
	}
	static float Solid(const Run& R, float PX, float PY, float PZ) { constexpr float Far = .3f; const float G = R.Gap(PX, PY, PZ, Far); return R.Latest().Gray > 0.f ? G : std::min({G, nrfx::ShopGap(PX, PY, PZ, Far), nrt::RailGap(PX, PY, PZ, Far)}); } // the rules know walls, doors where they stand, furniture and cars; the boxes of the models know the rims and tops the rules have made plain
	float Clear(const Run& R, float PX, float PY, float PZ) const { return std::min(Solid(R, PX, PY, PZ), CarGap(R.Shown(), PX, PY, PZ, .3f) + Near_); } // the eye that flies also asks for the cars as they are drawn. Near_: how much closer it may come to them, because it begins or ends that close
	static void Guard(const Run& R, nrt::Sight& E, float ToX, float ToY, float ToZ) {
		if (R.Latest().Gray <= 0.f) for (int N = 0; N < 2; ++N) { constexpr float Off = .12f, H = .01f; const float G = nrt::RailGap(E.X, E.Y, E.Z, Off); if (G >= Off - .001f) break; const float DX = nrt::RailGap(E.X + H, E.Y, E.Z, Off) - nrt::RailGap(E.X - H, E.Y, E.Z, Off), DY = nrt::RailGap(E.X, E.Y + H, E.Z, Off) - nrt::RailGap(E.X, E.Y - H, E.Z, Off), L = std::hypot(DX, DY); if (L < 1e-5f) break; const float K = (Off - G) / L; if (Solid(R, E.X + DX * K, E.Y + DY * K, E.Z) < G) break; E.X += DX * K; ToX += DX * K; E.Y += DY * K; ToY += DY * K; } // the rules let his body closer to what they do not know: the head keeps away
		HeadTo(E, ToX, ToY, ToZ, [&R](float PX, float PY, float PZ) { return Solid(R, PX, PY, PZ); }); }
	void Narrow(const Run& R, float Dt) { // how close the walls stand around him: one look in each picture, eight make a round. In narrow places the head swings less
		const int I = Turn_ = (Turn_ + 1) % 8; const float A = float(I) * .7854f; Wide_[I] = 1.6f * R.Free({Now.X, Now.Y}, std::max(Now.Z - .35f, .3f), {Now.X + std::sin(A) * 1.6f, Now.Y + std::cos(A) * 1.6f}, std::max(Now.Z - .35f, .3f)); float M = 0.f; for (const float W : Wide_) M += W; Tight += (1.f - Soft((M / 8.f - .55f) / .75f) - Tight) * Ease(3.f, Dt);
	}
	void Dialling(float Dt) { Go(EEye::Dial, .38f); bFloor = false; bPlaced = false; nrt::Sight E; E.X = -3.10f; E.Y = 9.53f; E.Z = 1.075f + Up; E.Yaw = .11f; E.Pitch = -.17f; E.Roll = -Tilt; E.Up = 46.f; Put(E, Dt); Pitch += (-.2f - Pitch) * Ease(7.f, Dt); }
	void Sit(const State& S, const Options& O, float Dt, float M) { // the front seat of the car that waits
		SeatX = S.CarX; SeatY = S.CarY; SeatYaw = S.CarYaw; bTruck = false; if (Go(EEye::Seat, .75f)) { bDoor = true; SideIn = SideOf(From.X, From.Y); Yaw = S.CarYaw; Pitch = -.04f; } const nr::Pt F = nr::Heading(SeatYaw), L = nr::Heading(Yaw); constexpr float A = -.08f, B = .36f, H = 1.28f, Neck = .05f;
		nrt::Sight E; E.X = SeatX + F.X * A - F.Y * B + L.X * Neck; E.Y = SeatY + F.Y * A + F.X * B + L.Y * Neck; E.Z = -.13f + H + std::sin(Time * 23.f) * .0006f * M + Up; E.Yaw = nr::Turned(Yaw + S.KickY); E.Pitch = std::clamp(Pitch + S.KickP, -.9f, .7f); E.Roll = -Tilt; E.Up = std::min(O.Fov, 70.f); bFloor = false; Put(E, Dt);
	}
	struct Lend { nrt::Picture P; const Run& R; const nrt::Picture& Shown() const { return P; } float Free(nr::Pt A, float ZA, nr::Pt B, float ZB) const { return std::min(R.Free(A, ZA, B, ZB), PastVans(R.Shown(), A, ZA, B, ZB)); } }; // the view from the car wants a picture of the small test
	void Wheel(const Run& R, const Options& O, const Input& I, float Dt) {
		const State& S = R.Shown(); const CarPic* C = S.Car(); if (!C) return; SeatX = C->X; SeatY = C->Y; SeatYaw = C->Yaw; bTruck = C->Model == nr::EAuto::Truck; const EEye Old = Mode; if (Go(EEye::Drive, Old == EEye::Foot ? (O.bSeat ? .75f : .6f) : Old == EEye::Seat && O.bSeat ? .3f : 0.f)) { Car = nrt::Viewer(); bDoor = Old == EEye::Foot && O.bSeat; if (bDoor) SideIn = SideOf(From.X, From.Y); }
		if (Car.bSeat != O.bSeat) Out.bSwitch = true; Car.bSeat = O.bSeat; Lend L{{}, R}; L.P.Cars.push_back(ShowOf(*C)); L.P.Mine = 0;
		const Road& D = S.Drive; L.P.bCam = R.Streets() && R.Streets()->Cam.bSet; L.P.CamX = D.EyeX; L.P.CamY = D.EyeY; L.P.CamZ = D.EyeZ; L.P.LookX = D.LookX; L.P.LookY = D.LookY; L.P.LookZ = D.LookZ; L.P.Fov = D.Fov; L.P.CamRoll = D.Roll; L.P.Shake = D.Shake * O.Shake; nrt::ViewWishes W; W.FootUp = O.Fov; W.bMotion = !O.bMotion; nrt::Sight E = Car.See(L, Dt, W, I.Is(EAct::Behind)); E.Z += Up * .5f; E.Roll -= Tilt; Yaw = C->Yaw; Pitch = 0.f; bFloor = false; bPlaced = false; Put(E, Dt, &R);
	}
};

} // namespace nrg
