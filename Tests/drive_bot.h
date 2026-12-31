// The test driver of drive_sim and hunt_sim.
#pragma once
#include "NRDrive.h"
using namespace nr;

// A driver who looks, decides a few times each second and is not perfect. Skill 0 is new to it, 1 is decent, 2 knows the streets.
class Driver {
public:
	Drive& D; int Skill; Dice R; Flow Way; float Think = 0.f, Slack = 0.f, Err = 0.f; Pt To; bool bHome = false; std::vector<Pt> Spots; Controls Late[24]; int Head = 0;
	Driver(Drive& In, int InSkill, uint32_t Seed) : D(In), Skill(InSkill), R(Seed * 31u + 5u) {
		for (const auto& L : D.Legs) if (L.bRoad) Spots.push_back(Blend(L.P[0], L.P[1], 0.5f));
	}
	Controls Step(float Dt) {
		static const float Cap[3] = {16.f, 21.5f, 26.f}, Bend[3] = {6.6f, 8.f, 9.4f}, Sway[3] = {0.16f, 0.07f, 0.03f}, Pause[3] = {1.6f, 0.8f, 0.45f}; static const int Lag[3] = {17, 11, 7};
		Auto& C = D.Cars[size_t(D.Mine)]; Think -= Dt; Slack -= Dt;
		if (Think <= 0.f) {
			Think = Pause[Skill] * R.In(0.7f, 1.4f); Err = R.In(-Sway[Skill], Sway[Skill]); const bool bCan = D.Heat <= D.T.GateHeat && (D.Heat == 0 || D.Unseen > 2.f);
			if (bCan != bHome || (!bCan && (Slack <= 0.f || C.At.Dist(To) < 16.f || !Way.Ready()))) { bHome = bCan; Slack = Skill > 1 ? R.In(8.f, 13.f) : R.In(5.f, 9.f); if (!bHome) { To = Choose(C); Way.Start(D.Map, To); Way.Finish(D.Map); } }
		}
		const Pt Now_ = C.At; const float Yaw = C.Yaw, Late_ = float(Lag[Skill]) * Dt * 0.85f; const Pt Then = C.At + C.V * Late_; if (D.Flat.At(Then) > 1.2f) { C.At = Then; C.Yaw += C.Spin * Late_; } // he steers for where the car will be
		Controls O = D.Pilot(C, bHome && D.Home.Ready() ? D.Home : Way.Ready() ? Way : D.Home, bHome && C.At.Dist(D.Hideout) < 14.f ? std::max(0.f, (C.At.Dist(D.Hideout) - 1.f) * 1.2f) : Cap[Skill], Bend[Skill], Dt); C.At = Now_; C.Yaw = Yaw;
		if (C.Back <= 0.f) O.Steer = std::clamp(O.Steer + Err, -1.f, 1.f);
		Late[Head] = O; const Controls Now = Late[(Head + 24 - Lag[Skill]) % 24]; Head = (Head + 1) % 24; return Now; // hands are slower than eyes
	}
private:
	Pt Choose(const Auto& C) { // away from the sirens; who knows the streets thinks further, keeps to his plan longer and does not turn back
		Pt Best = D.Hideout; float Top = -1e9f; for (Pt P : Spots) {
			const float L = P.Dist(C.At); if (L < 28.f) continue; float Near = 90.f, Side = 0.f; for (const Auto& O : D.Cars) if (!O.bGhost && O.By == EDriver::Police && O.Health > 0.f) { Near = std::min(Near, O.At.Dist(P)); const Pt A = Norm(P - C.At), B = O.At - C.At; if (Len(B) < 40.f) Side = std::max(Side, Dot(A, Norm(B))); }
			const float V = Near * (0.2f + 0.3f * (Skill ? 1.f : 0.f)) - std::fabs(L - (Skill > 1 ? 110.f : 65.f)) * 0.4f - Side * 14.f * float(Skill) + Dot(Norm(P - C.At), Ahead(C.Yaw)) * (Skill > 1 ? 45.f : 22.f) - P.Dist(D.Hideout) * 0.12f + R.In(0.f, 26.f); if (V > Top) { Top = V; Best = P; } }
		return Best;
	}
};
