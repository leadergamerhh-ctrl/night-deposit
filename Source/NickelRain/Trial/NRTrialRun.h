// The small Unreal test, without anything of Unreal: it owns the rules, steps them as Web/bridge_job.cpp does for a walk without a job,
// 60 times a second whatever the picture rate, and gives the picture between two steps.
//
//   TrialRun R; R.Begin(Setup);
//   each picture: R.Look(...); R.Hold(Buttons, X, Y) or R.Wheel(...); R.Press(...) for taps; R.Advance(Dt); read R.Shown()
//
// Everything here is in the frame of the rules: metres, radians, x east, y north. NRTrialMath.h turns it into Unreal's.
#pragma once
#include "Trial/NRTrialRules.h"
#include <memory>

namespace nrt {

struct TrialSetup {
	uint32_t Seed = 7;
	int Level = 1;                 // 0 easy, 1 normal, 2 hard: only the traffic feels it here
	int Traffic = 12;
	bool bPeople = false;          // no models for them in this test, and what cannot be seen must not be solid
	bool bPolice = false;
	bool bPlace = true;            // false: start at the hideout, as the browser does
	nr::Pt At{2.2f, -3.f};
	float Yaw = 0.f;
};

struct CarShow { // one car as the picture needs it
	int Id = 0, Model = 0;         // Id 0: this place in the list is empty. Model as nr::EAuto
	bool bMine = false, bDriven = false, bLamps = false, bSiren = false;
	float X = 0.f, Y = 0.f, Yaw = 0.f, Speed = 0.f, Steer = 0.f, Wheels = 0.f, WheelsBack = 0.f, Roll = 0.f, Pitch = 0.f, Heave = 0.f, Front = 0.f, Back = 0.f, Tip = 0.f, Brake = 0.f;
};
struct Picture { // everything the picture shows, at one moment
	float X = 0.f, Y = 0.f, Z = 0.f, Eye = 1.62f, Lean = 0.f, Speed = 0.f, Stride = 0.f, Land = 0.f, Slide = 0.f, Climb = 0.f;
	int Mine = -1;                 // place of the player's car in Cars, or -1
	bool bCam = false;
	float CamX = 0.f, CamY = 0.f, CamZ = 0.f, LookX = 0.f, LookY = 0.f, LookZ = 0.f, Fov = 62.f, CamRoll = 0.f, Shake = 0.f; // the view from behind, as Drive has it
	float Leaf[8] = {};            // radians each door leaf stands open
	std::vector<CarShow> Cars;
};

class TrialRun {
public:
	static constexpr float Step_ = 1.f / 60.f, Most = 0.1f; // Most: after a longer stop the rules do not run after the clock

	void Begin(const TrialSetup& Set) {
		using namespace nr;
		Setup = Set; JobSetup S; S.Seed = Set.Seed; S.Level = EHardness(std::clamp(Set.Level, 0, 2)); S.Gun = EGun::Harbor; S.Deploy = EDeploy::None; S.OpenFor = 0.f;
		D.reset(); J = std::make_unique<Job>(S); D = std::make_unique<Drive>(J->W, Set.Seed + 7u, S.Level);
		D->bRoadblockExpected = false; if (const World::Place* P = J->W.Find("hideout")) { D->Hideout = P->At; D->HideoutFace = P->Face; }
		J->bFree = true; J->HandOver(); J->CrewHome(); D->bDispatch = Set.bPolice;
		Empty(*J, *D, Set); In = JobInput{}; Was = Taps = 0; Drives = Controls{}; HeldFor = Rest = 0.f; BangIn = 0.f;
		if (Set.bPlace) Put(Set.At, Set.Yaw); else Put(D->Hideout + Pt{3.f, 0.f}, -1.57f);
		D->SetFoot(J->Me.At, Heading(J->Me.Yaw), 0.f, false, false); Keep(Now); Before = Now; Mix();
	}
	bool Ready() const { return J && D; }

	// The rules put people, crew and guards into every town. Those nobody draws in this test go before the first step.
	static void Empty(nr::Job& J, nr::Drive& D, const TrialSetup& Set) {
		D.T.Traffic = std::clamp(Set.Traffic, 0, 40); if (Set.Traffic <= 0) for (nr::Auto& C : D.Cars) if (C.By == nr::EDriver::Traffic) C.bGhost = true;
		if (Set.bPeople) return;
		J.Civs.clear(); J.Cops.clear(); J.H.Guards.clear(); for (nr::Mate& M : J.Crew) M.Task = nr::EMate::Arrested;
		D.T.People = D.T.Beat = 0; for (nr::Walker& P : D.People) P.bUsed = false;
	}

	// ---- what the player wants ----
	void Look(float Yaw, float Pitch) { In.Yaw = Yaw; In.Pitch = Pitch; }       // radians; the picture turns at once, the rules hear it with the next step
	void Hold(uint32_t Buttons, float Right, float Forward) { In.Buttons = Buttons; In.MoveX = Right; In.MoveY = Forward; }
	void Press(uint32_t Buttons) { Taps |= Buttons; }                            // a tap shorter than a step still counts, once
	void Wheel(const nr::Controls& C) { Drives = C; }
	void Move(nr::Pt At, float Yaw) { Put(At, Yaw); Keep(Now); Before = Now; Mix(); }

	int Advance(float Dt) { // returns how many steps were run
		if (!Ready()) return 0;
		int N = 0; for (Rest += std::clamp(Dt, 0.f, Most); Rest >= Step_; Rest -= Step_) { Step(); ++N; }
		Mix(); return N;
	}
	void Step() { std::swap(Before, Now); const uint32_t Held_ = In.Buttons; In.Buttons |= Taps; Taps = 0; Tick(Step_); In.Buttons = Held_; J->Cues.clear(); D->Cues.clear(); Keep(Now); }

	// ---- for the picture ----
	const Picture& Shown() const { return Out; }   // between the last two steps
	const Picture& Latest() const { return Now; }  // the last step itself
	bool InCar() const { return D && D->Mine >= 0; }
	bool NearCar() const { return D && D->Mine < 0 && D->Leaving <= 0.f && D->CarNear(J->Me.At) >= 0; }
	float Entering() const { return D ? D->Entering : 0.f; } // 0..1
	bool Winded() const { return J && J->Me.Go.bWinded; }
	float Breath() const { return J ? J->Me.Stamina : 1.f; }
	int Lamp(int Junction, bool bNorthSouth) const { return nr::World::Signal(Junction, bNorthSouth, D ? D->Clock : 0.f); } // 0 red, 1 amber, 2 green
	float Free(nr::Pt A, float ZA, nr::Pt B, float ZB) const { return J ? J->W.Reach(A, ZA, B, ZB) : 1.f; } // how far of the way from A to B nothing stands, 0..1
	bool Raining() const { return J && J->H.bRaining; }
	const nr::Job* Rules() const { return J.get(); }
	const nr::Drive* Streets() const { return D.get(); }
	nr::Drive* Streets() { return D.get(); }

private:
	TrialSetup Setup; std::unique_ptr<nr::Job> J; std::unique_ptr<nr::Drive> D;
	nr::JobInput In; nr::Controls Drives; uint32_t Was = 0, Taps = 0; float BangIn = 0.f, HeldFor = 0.f, Rest = 0.f;
	Picture Before, Now, Out;

	// ---- from here to the next line: Put, Walk, Held and nj_tick of Web/bridge_job.cpp for a walk without a job. Change them together; Tests/trial_check.cpp compares ----
	void Put(nr::Pt P, float Yaw) { nr::Hero& M = J->Me; M.At = M.Last = J->W.Nearest(P); M.Z = J->W.Floor(M.At, 0.f); M.V = {}; M.Up = 0.f; M.Yaw = In.Yaw = Yaw; }
	void Walk(float Dt) {
		using namespace nr; Hero& M = J->Me; if (D->Leaving > 0.f) { M.At = M.Last = D->Me.At; M.Z = J->W.Floor(M.At, 0.3f); }
		const bool bWas = M.bMasked; M.bInCar = false; const size_t Old = J->Cues.size(); J->Input(In); J->OnFoot(Dt); if (M.bMasked != bWas) D->MaskChanged(M.bMasked);
		for (size_t K = Old; K < J->Cues.size(); ++K) if (const JobCue& C = J->Cues[K]; C.What == EJobCue::Shot && C.Who == 0) { const Pt L = C.To - C.At; D->ShootAt(C.At, Norm(L), Len(L), J->Gun().Body, true); if (BangIn <= 0.f) { D->Gunshot(C.At, true); BangIn = 0.1f; } }
		const bool bUse = (In.Buttons & BtnUse) != 0; D->SetFoot(M.At, Heading(M.Yaw), M.Speed, M.bMasked, M.bMasked, bUse);
		if (bUse && M.Busy.Do == EDo::None && J->Nearby().Do == EDo::None && D->CarNear(M.At) >= 0) D->Enter(Dt); else D->Entering = 0.f;
	}
	void Held(float Dt) {
		using namespace nr; Hero& M = J->Me; if (HeldFor == 0.f) { M.bMasked = false; M.Mask = 0.f; D->MaskChanged(false); } In.MoveX = In.MoveY = 0.f; In.Buttons = 0;
		if ((HeldFor += Dt) < 2.4f) return; HeldFor = 0.f; const Pt R{D->HideoutFace.Y, -D->HideoutFace.X}; Put(D->Hideout + R * 3.f, nr::YawOf(D->HideoutFace)); M.Health = J->T.Health; D->SetFoot(M.At, Heading(M.Yaw), 0.f, false, false); D->Release();
	}
	void Tick(float Dt) {
		using namespace nr; BangIn -= Dt; D->bRain = J->H.bRaining; D->bTrain = J->H.bTrain; J->W.bRain = J->H.bRaining;
		if (D->Getaway == EGetaway::Arrested) Held(Dt);
		D->Wheel = Drives; if (D->Mine < 0) Walk(Dt); else { D->Me.bUse = (In.Buttons & BtnUse) != 0; if ((In.Buttons & ~Was & BtnUse) && D->Settled() && D->CanLeave()) D->Leave(); } D->Tick(Dt);
		if (D->Mine >= 0) { const Auto& C = D->Cars[size_t(D->Mine)]; Hero& M = J->Me; M.bInCar = true; M.At = M.Last = C.At; M.Z = J->W.Ground(C.At); M.V = C.V; M.Yaw = C.Yaw; M.Speed = C.Speed(); if (std::fabs(M.Speed) > 0.5f) J->Sweep(C.At, Ahead(C.Yaw) * (M.Speed < 0.f ? -1.f : 1.f), std::fabs(M.Speed)); }
		else if (D->Leaving > 0.f || J->Me.bInCar) { J->Me.At = J->Me.Last = D->Me.At; J->Me.bInCar = false; }
		Was = In.Buttons;
	}
	// ----

	void Keep(Picture& P) const { // the state after a step
		const nr::Hero& M = J->Me; P.X = M.At.X; P.Y = M.At.Y; P.Z = M.Z; P.Eye = J->EyeOfMe() - M.Z; P.Lean = M.Lean; P.Speed = M.Speed; P.Stride = M.Go.Stride; P.Land = M.Go.Land; P.Slide = M.Slide; P.Climb = M.Climb; P.Mine = D->Mine;
		for (size_t K = 0; K < 8; ++K) P.Leaf[K] = J->H.Map.Ajar[K];
		const nr::ChaseCam& V = D->Cam; P.bCam = D->Mine >= 0 && V.bSet; P.CamX = V.Eye.X; P.CamY = V.Eye.Y; P.CamZ = V.EyeZ; P.LookX = V.Look.X; P.LookY = V.Look.Y; P.LookZ = V.LookZ; P.Fov = V.Fov; P.CamRoll = V.Roll; P.Shake = V.Shake;
		P.Cars.resize(D->Cars.size());
		for (size_t K = 0; K < D->Cars.size(); ++K) {
			const nr::Auto& C = D->Cars[K]; CarShow& S = P.Cars[K]; if (C.bGhost || C.bGuest) { S = CarShow{}; continue; }
			S = CarShow{C.Id, int(C.Model), int(K) == D->Mine, C.By != nr::EDriver::None, C.bLamps && C.Health > 0.f, C.bSiren, C.At.X, C.At.Y, C.Yaw, C.Speed(), C.Steer, C.WheelTurn, C.TurnR, C.Roll, C.Pitch, C.Heave, C.ZF, C.ZR, C.Tip, C.Braking};
		}
	}
	void Mix() { // the picture between Before and Now. What jumped is shown where it is, never on the way
		const float K = std::clamp(Rest / Step_, 0.f, 1.f); const auto L = [K](float A, float B) { return A + (B - A) * K; }; const auto Turn_ = [K](float A, float B) { return A + nr::Turned(B - A) * K; };
		const Picture& A = Before; const Picture& B = Now; Out = B; // the list of cars keeps its memory, so nothing is allocated while playing
		if (A.Mine == B.Mine && std::hypot(A.X - B.X, A.Y - B.Y) < 1.5f && std::fabs(A.Z - B.Z) < 1.f) { Out.X = L(A.X, B.X); Out.Y = L(A.Y, B.Y); Out.Z = L(A.Z, B.Z); Out.Eye = L(A.Eye, B.Eye); Out.Lean = L(A.Lean, B.Lean); Out.Speed = L(A.Speed, B.Speed); Out.Land = L(A.Land, B.Land); Out.Climb = B.Climb > A.Climb ? L(A.Climb, B.Climb) : B.Climb; float S = B.Stride - A.Stride; if (S < -0.5f) S += 1.f; Out.Stride = A.Stride + S * K; }
		if (A.bCam && B.bCam && A.Mine == B.Mine && std::hypot(A.CamX - B.CamX, A.CamY - B.CamY) < 2.f) { Out.CamX = L(A.CamX, B.CamX); Out.CamY = L(A.CamY, B.CamY); Out.CamZ = L(A.CamZ, B.CamZ); Out.LookX = L(A.LookX, B.LookX); Out.LookY = L(A.LookY, B.LookY); Out.LookZ = L(A.LookZ, B.LookZ); Out.Fov = L(A.Fov, B.Fov); Out.CamRoll = L(A.CamRoll, B.CamRoll); Out.Shake = L(A.Shake, B.Shake); }
		for (size_t I = 0; I < 8; ++I) Out.Leaf[I] = L(A.Leaf[I], B.Leaf[I]);
		for (size_t I = 0; I < std::min(A.Cars.size(), B.Cars.size()); ++I) {
			const CarShow& P = A.Cars[I]; const CarShow& Q = B.Cars[I]; if (!Q.Id || P.Id != Q.Id || std::hypot(P.X - Q.X, P.Y - Q.Y) > 1.5f || std::fabs(P.Tip - Q.Tip) > 0.5f) continue;
			CarShow& S = Out.Cars[I]; S.X = L(P.X, Q.X); S.Y = L(P.Y, Q.Y); S.Yaw = Turn_(P.Yaw, Q.Yaw); S.Speed = L(P.Speed, Q.Speed); S.Steer = L(P.Steer, Q.Steer); S.Wheels = Turn_(P.Wheels, Q.Wheels); S.WheelsBack = Turn_(P.WheelsBack, Q.WheelsBack); S.Roll = L(P.Roll, Q.Roll); S.Pitch = L(P.Pitch, Q.Pitch); S.Heave = L(P.Heave, Q.Heave); S.Front = L(P.Front, Q.Front); S.Back = L(P.Back, Q.Back); S.Tip = L(P.Tip, Q.Tip); S.Brake = L(P.Brake, Q.Brake);
		}
	}
};

} // namespace nrt
