// What the hands hear from the rules, and everything loose in the world, still without Unreal in it. NRHands.cpp puts the models there. Tests: Game/NRHandsCheck.cpp.
#pragma once
#include "Game/NRGameFlow.h"
#include "Game/NRHandsRig.h"
#include <functional>
#include <vector>

namespace nrh {

inline const char* ToolNames[8] = {"SM_Gadget_Tripwire", "SM_Gadget_NoiseMaker", "SM_Gadget_Smoke", "SM_Gadget_Decoy", "SM_Gadget_Magnet", "SM_Gadget_FuseJumper", "SM_Gadget_SleepGas", "SM_Gadget_SpringTrap"}; // in the order of nr::EGadget
constexpr bool ToolFlies[8] = {false, true, true, true, false, false, true, false}; // thrown, not set down: `k: 'throw'` in Web/src/story.js
constexpr double ToolStays[8] = {1.5, 5, 11, 9, 1.5, .8, 8, 1.5}; // seconds it is seen after it went off

inline int TryWork = 0; inline double TryBusy = 0; // nr.Work of the tester: he does this job (number in nr::EDo), held still at this part of it
inline int TryGun = -1; // nr.Gun of the tester: this one is shown in place of the gun of the rules
inline int HeldGun(int G) { return TryGun >= 0 ? TryGun : std::clamp(G, 0, 3); }

inline Quat EyeTurn(const nrt::Sight& E) { return Quat::Turned(E.Pitch, E.Yaw, -E.Roll); } // of the browser's world: x east, y up, z south

inline Body BodyOf(const nrg::Moment& M, double MaskOver, double LookX, double LookY) {
	const nrg::State& S = M.S; const nrg::Sees& V = M.View; Body B; B.Masked = S.Masked; B.Mask = S.Mask; B.Roam = S.Roam; B.Gray = S.Gray; B.Aiming = S.Aiming; B.AimIn = S.AimIn; B.Climb = S.Climb; B.Slide = S.Slide; B.Down = S.Down; B.InCar = S.InCar; B.Dial = S.Dial; B.Stage = S.Stage; B.Taken = S.Taken; B.Stun = S.Stun; B.Crouched = S.Crouched; B.BagKind = S.BagKind; B.Wait = S.Wait; B.Air = S.Air; B.Speed = S.Speed; B.VelX = S.VelX; B.VelY = S.VelY; B.EyeH = S.EyeH; B.Floor = S.Floor; B.Lean = S.Lean; B.Stride = S.Stride; B.Sprinting = S.Sprinting; B.Busy = S.Busy; B.ReloadLeft = S.ReloadLeft; B.ReloadTime = S.ReloadTime; B.Mag = S.Mag; B.Gun = HeldGun(int(S.Gun)); B.BusyKind = int(S.BusyKind);
	B.LookX = LookX; B.LookY = LookY; B.Ahead = V.Ahead; B.MaskOver = MaskOver; B.Yaw = V.Eye.Yaw; B.Pitch = V.Eye.Pitch; B.Roll = -V.Eye.Roll; B.EyeX = V.Eye.X; B.EyeY = V.Eye.Z; B.EyeZ = -V.Eye.Y; B.Entering = S.Drive.Entering; B.Into = V.Into; B.bLess = M.Opt.bMotion; B.bBob = M.Opt.bBob; B.bSeat = M.Opt.bSeat; B.bDrives = S.Driving(); B.bHid = S.Drive.Hunt.Hide >= float(int(nr::EHide::In));
	if (const nrg::CarPic* C = S.Car()) { // the driver's head at rest, bolted to the car: the point of nrt::Viewer::Seat without its wishes
		const bool bTruck = C->Model == nr::EAuto::Truck, bTip = C->Tip != 0.f; const double A = bTruck ? -.05 : -.12, H = (bTruck ? 1.562 : 1.30) - (bTip ? nrt::TipAt : nrt::LeanAt), Z = bTip ? (C->Front + C->Back) * .5 + nrt::TipLift(C->Tip) : C->Heave + nrt::LeanAt; B.Steer = C->Steer; B.WheelYaw = C->Yaw; B.WheelPitch = C->Pitch; B.WheelRoll = -(double(C->Roll) + C->Tip);
		const V3 P = Quat::Turned(B.WheelPitch, B.WheelYaw, B.WheelRoll) * V3{bTruck ? -.42 : -.36, H, -A}; B.WheelX = C->X + P.X; B.WheelY = Z + P.Y; B.WheelZ = -C->Y + P.Z; }
	if (TryWork > 0) { B.BusyKind = TryWork; B.Busy = TryBusy; B.Masked = 1; B.Roam = B.Mask = B.Entering = B.Aiming = 0; }
	return B; }

// ---- a gadget on its way, on the floor, at work and gone ----
struct Tool { int Kind = 0; V3 From, To; double T = 0, Fly = 0, Next = 0, Face = 0; bool bFired = false, bOn = false; /* seen: */ bool bShown = false; V3 At; double RX = 0, RY = 0, RZ = 0, Size = 1; }; // places in the frame of the rules, turns as the browser has them, order XYZ
using Say = std::function<void(const char*, const V3&, double)>; // an effect by name: see ANRFx::Burst

class Tools {
public:
	std::vector<Tool> All; std::function<double()> Dice = [] { return .5; };
	void Placed(int K, const V3& Hand, const V3& To, const Say& Do) { if (!ToolFlies[K & 7]) return; Tool Q; Q.Kind = K & 7; Q.From = Hand; Q.To = To; Q.T = -.10; Q.Fly = std::clamp((To - Hand).Length() * .075, .16, .5); All.push_back(Q); if (K == 2) Do("SmokeLater", To, Q.Fly + .10); } // the hand opens a tenth of a second later
	void Fired(int K, const V3& At, const Say&) { for (Tool& Q : All) if (Q.Kind == (K & 7) && !Q.bFired && std::hypot(Q.To.X - At.X, Q.To.Y - At.Y) < .3) { Q.bFired = true; return; } Tool Q; Q.Kind = K & 7; Q.From = Q.To = At; Q.bFired = true; All.push_back(Q); }
	void Step(double Dt, const Say& Do) {
		for (size_t I = All.size(); I--;) { Tool& Q = All[I]; const double Was = Q.T; Q.T += Dt; const double K = Q.Fly > 0 ? std::clamp(Q.T / Q.Fly, 0.0, 1.0) : 1; Q.bShown = Q.T >= 0; Q.At = Q.From + (Q.To - Q.From) * K; Q.At.Z += std::sin(K * Pi) * .35 * (Q.Fly > 0 ? 1 : 0); Q.Size = 1; if (K < 1) { Q.RX = Q.T * 11; Q.RY = Q.T * 7; Q.RZ = 0; continue; }
			const double T = Q.T - Q.Fly; const bool bNow = Was < Q.Fly || !Q.bOn; Q.bOn = true; if (!Q.bFired) { All.erase(All.begin() + std::ptrdiff_t(I)); continue; } // only set down for later: from here the rules show it
			const auto Over = [&](double H) { return V3{Q.To.X, Q.To.Y, Q.To.Z - .02 + H}; }; const double Stay = ToolStays[Q.Kind];
			if (bNow) { Q.RX = Q.RZ = 0; Q.RY = Q.Face = Dice() * 6; Q.Next = 0; if (Q.Kind == 2) Do("ToolSmoke", Over(.25), 1); else if (Q.Kind == 6) Do("ToolGas", Over(.25), 1); else Do("ToolLands", Over(.1), 1); if (Q.Kind == 5) Do("Fuse", Over(1.2), 1); }
			if (T < Stay) { if (Q.Kind == 1 || Q.Kind == 3) { const bool bBell = Q.Kind == 1; Q.RY = Q.Face + (bBell ? std::sin(T * 47) * .25 : T * 2.6); Q.At.Z = Q.To.Z + std::fabs(std::sin(T * (bBell ? 31 : 12))) * (bBell ? .05 : .02); if (bBell) Q.RZ = std::sin(T * 39) * .2; if ((Q.Next -= Dt) <= 0) { Q.Next = bBell ? .22 : .5; Do(bBell ? "Rattle" : "Tick", Over(.12), 1); } } // it rattles and throws sparks, or walks about on its spring
				if (Q.Kind == 6 && T < 5) for (Q.Next -= Dt; Q.Next <= 0;) { Q.Next += .055; const double A = Dice() * 2 * Pi, R = std::sqrt(Dice()) * std::min(3.2, .6 + T * 3); Do("SleepGas", Over(.35) + V3{std::cos(A) * R, std::sin(A) * R, 0}, 1); } }
			else if (T < Stay + .4) Q.Size = std::max(.01, 1 - (T - Stay) / .4); else All.erase(All.begin() + std::ptrdiff_t(I)); } }
};

// ---- the flex of the drill, over the floor to the outlet of the shop ----
inline std::vector<V3> Cord(double X, double Y, double Z, double Yaw, int Pieces) { // points in the frame of the rules
	const double C = std::cos(Yaw), S = std::sin(Yaw), LX = -.0835, LZ = .2755; const double GX = X + LX * C + LZ * S, GY = Z - .436, GZ = -Y - LX * S + LZ * C; // where it leaves the drill
	const V3 P[9] = {{GX, GY, GZ}, {GX + .015, .30, GZ + .015}, {GX - .02, .05, GZ + .05}, {GX - .14, .008, GZ + .10}, {-3.72, .007, -9.40}, {-3.98, .008, -9.52}, {-4.12, .05, -9.76}, {-4.14, .24, -9.89}, {-4.165, .372, -9.90}}; // the outlet is part of the wall of the shop, as in Web/src/props.js
	std::vector<V3> O; for (int K = 0; K <= Pieces; ++K) { const double U = double(K) / Pieces * 8; const int I = std::min(7, int(U)); const double W = U - I; const V3 B = P[I], D = P[I + 1], A = I > 0 ? P[I - 1] : B * 2 - D, E = I < 7 ? P[I + 2] : D * 2 - B; // a centripetal curve through all of them
		const auto Gap = [](const V3& M, const V3& N) { const double L = std::sqrt((N - M).Length()); return L < 1e-4 ? 1.0 : L; }; const double T0 = Gap(A, B), T1 = Gap(B, D), T2 = Gap(D, E); const V3 M1 = ((B - A) * (1 / T0) - (D - A) * (1 / (T0 + T1)) + (D - B) * (1 / T1)) * T1, M2 = ((D - B) * (1 / T1) - (E - B) * (1 / (T1 + T2)) + (E - D) * (1 / T2)) * T1; const V3 Q = B + M1 * W + ((D - B) * 3 - M1 * 2 - M2) * (W * W) + ((B - D) * 2 + M1 + M2) * (W * W * W); O.push_back({Q.X, -Q.Z, Q.Y}); }
	return O; }

// ---- from one picture to the next ----
class Worker {
public:
	Rig R; Tools T; double MaskT = 9;
	Worker() { R.Dice = [this] { return Roll(); }; T.Dice = [this] { return Roll(); }; }
	Worker(const Worker&) = delete; Worker& operator=(const Worker&) = delete;
	void Clear() { R.Reset(); R.I = -1; R.A.G = -1; R.A.bGun = false; T.All.clear(); MaskT = 9; bEye = false; }
	void Show(const nrg::Moment& M, const Say& Do) {
		const nrg::Sees& V = M.View; bool bTold = false; for (const nrg::Event& E : M.Events) { Hear(E, M, Do); bTold |= E.Is(nrg::EOwn::Wait); } if (!bTold && !M.bStill) Asked(M); const double Dt = M.bStill ? 0 : M.Dt; if (Dt <= 0) return; MaskT += Dt;
		double LX = 0, LY = 0; if (bEye && !V.bSwitch) { LX = nr::Turned(M.Game.View.Yaw - Yaw); LY = M.Game.View.Pitch - Pitch; } Yaw = M.Game.View.Yaw; Pitch = M.Game.View.Pitch; // what the hand turned, without the kick of the gun
		 bEye = true;
		R.Update(Dt, BodyOf(M, MaskT < 1.1 ? MaskT / 1.1 : 0, LX, LY)); T.Step(M.WorldDt, Do); }
private:
	uint32_t Seed = 4711; float Yaw = 0.f, Pitch = 0.f; bool bEye = false; double Roll() { Seed = Seed * 1664525u + 1013904223u; return (Seed >> 8) / 16777216.0; }
	void Asked(const nrg::Moment& M) { // the hands are at something of their own, a throw or a tool, which the rules do not wait for: a press is answered all the same
		const nrg::State& S = M.S; const nrg::Input& K = M.Game.Keys; using enum nrg::EAct; if (!M.Game.Playing() || S.Masked <= 0.f || S.InCar > 0.f || S.Down > 0.f || S.Taken > 0.f || S.Dial > 0.f || S.Stage > 3.f || !R.bVisible || !std::strcmp(R.Mode, "gun")) return; for (const nrg::EAct A : {Fire, Aim, Reload, Swap, Melee, Bag, Kit}) if (K.Hit(A)) { R.Heard(M.Opt.bMotion); return; }
	}
	void Hear(const nrg::Event& E, const nrg::Moment& M, const Say& Do) {
		const nrg::State& S = M.S; const bool bLess = M.Opt.bMotion; if (E.Is(nrg::EOwn::Wait)) R.Heard(bLess); if (E.From != nrg::EFrom::Job) return; const int V = int(E.Value); const double G = M.World.Ground(E.X, E.Y) + .02;
		switch (nr::EJobCue(E.What)) {
			case nr::EJobCue::Shot: if (E.Who == 0 && E.bFirst) R.Shoot(HeldGun(V)); break;
			case nr::EJobCue::DryFire: R.Dry(); break; case nr::EJobCue::GunSwitch: R.Take(HeldGun(V), S.Down > 0.f); break; case nr::EJobCue::Melee: case nr::EJobCue::GlassSmash: R.Strike(); break;
			case nr::EJobCue::MaskOn: MaskT = 0; break; case nr::EJobCue::IAmDown: R.Take(0, true); break; case nr::EJobCue::IAmUp: R.Take(HeldGun(int(S.Gun)), false); break; case nr::EJobCue::BagThrown: R.ThrowBag(); break; case nr::EJobCue::Deployed: R.Toss(false); break;
			case nr::EJobCue::IShout: if (S.Masked > 0.f) R.Point(bLess); break; case nr::EJobCue::Land: R.Land(std::clamp(.5 + double(E.Value) * .6, .5, 1.6)); break;
			case nr::EJobCue::GadgetPlaced: { const int K = E.Who & 7; R.Toss(ToolFlies[K]); const nrt::Sight& Y = M.View.Eye; const V3 H = EyeTurn(Y) * V3{-.24, -.20, -.55}; T.Placed(K, {Y.X + H.X, Y.Y - H.Z, Y.Z + H.Y}, {E.X, E.Y, G}, Do); break; }
			case nr::EJobCue::GadgetFired: T.Fired(E.Who & 7, {E.X, E.Y, G}, Do); break; default: break; } }
};

} // namespace nrh
