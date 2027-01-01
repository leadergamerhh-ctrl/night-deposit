// The test driver of drive_sim, and the man on the run of hunt_sim and job_sim.
#pragma once
#include "NRDrive.h"
#include <cstdlib>
using namespace nr;

inline uint32_t OwnParts() { static const uint32_t Bits = [] { const char* E = std::getenv("CAR"); return E ? uint32_t(std::atoi(E)) & 15u : 0u; }(); return Bits; } // CAR=15: the same chases with parts on his car, bits of ECarPart

// A driver who looks, decides a few times each second and is not perfect. Skill 0 is new to it, 1 is decent, 2 knows the streets.
class Driver {
public:
	Drive& D; int Skill; Dice R; Flow Way; float Think = 0.f, Slack = 0.f, Err = 0.f; Pt To; bool bHome = false; std::vector<Pt> Spots; Pt StuckAt{1e6f, 0.f}; float BackedTo = 0.f; Controls Late[24]; int Head = 0;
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
		const bool bWasBack = C.Back > 0.f; Controls O = D.Pilot(C, bHome && D.Home.Ready() ? D.Home : Way.Ready() ? Way : D.Home, bHome && C.At.Dist(D.Hideout) < 14.f ? std::max(0.f, (C.At.Dist(D.Hideout) - 1.f) * 1.2f) : Cap[Skill], Bend[Skill], Dt); C.At = Now_; C.Yaw = Yaw;
		if (C.Back > 0.f && !bWasBack) { if (C.At.Dist(StuckAt) < 8.f && C.BackSteer == BackedTo) C.BackSteer = -BackedTo; BackedTo = C.BackSteer; StuckAt = C.At; C.Back = 1.9f; } // stuck: back with the wheel the other way, far enough to get round, and in the same place not to the same side twice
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
// ---- the whole man: in the car, on foot, into another car, into a hiding place, and home. He knows what the screen tells him: the stage of the hunt, how long they have not seen him, where a hiding place is, and the police he can see.
enum class EFlee : uint8_t { Drives, Runs, Swaps, Hides, Fights, Clever, Count }; // Drives: stays in the car. Runs: leaves it early and goes on foot. Swaps: takes another car. Hides: goes into a hiding place. Fights: rams and shoots. Clever: does what lies nearest
constexpr const char* FleeNames[] = {"keeps driving", "runs on foot", "changes the car", "hides", "fights", "clever"};
class Fugitive {
	friend struct Homer; // night_sim.cpp: the same man, moved by the keys of the game
public:
	Drive& D; World& W; EFlee How; int Skill; Dice R; Driver Hands; bool bHome = false, bTaken = false, bWalks = false; float Health = 100.f, Armour = 60.f, HurtAgo = 9.f; float Bled = 0.f; int Outs = 0, Shot = 0, Swaps = 0, Hidden = 0, Found = 0, Shots = 0; const char* Doing = "";
	Fugitive(Drive& In, World& InW, EFlee InHow, int InSkill, uint32_t Seed) : D(In), W(InW), How(InHow), Skill(InSkill), R(Seed * 13u + 1u), Hands(In, InSkill, Seed) { At0 = D.Spot(); }
	bool Done() const { return bHome || bTaken; }
	void Step() { // before it: nothing. It steps the streets too; the caller reads and clears the cues
		if (D.Mine >= 0) InCar(); else OnFoot(); D.Step(); Bleed(); for (const DriveCue& C : D.Cues) { Outs += C.What == EDriveCue::ForcedOut; Swaps += C.What == EDriveCue::CarTaken; Hidden += C.What == EDriveCue::HideIn; Found += C.What == EDriveCue::HideFound; }
		bTaken = D.Getaway == EGetaway::Arrested; bHome = bHome || D.Getaway == EGetaway::Delivered || (D.Mine < 0 && D.Heat == 0 && W.Home(D.Me.At));
	}
private:
	void Bleed() { // the health of the player in the streets, as the game takes it from the rules
		HurtAgo += Drive::H; if (const float Q = D.Me.Hurt; Q > 0.f) { D.Me.Hurt = 0.f; HurtAgo = 0.f; Bled += Q; const float A = std::min(Armour, Q); Health -= (Q - A) * (Armour > 0.f ? 0.5f : 1.f); Armour -= A; if (Health <= 0.f) { ++Shot; Health = 1.f; D.ShotDown(); } }
		if (HurtAgo > 3.f) Armour = std::min(60.f, Armour + 30.f * Drive::H); if (HurtAgo > 7.f && Health < 40.f) Health = std::min(40.f, Health + 3.f * Drive::H);
	}
	Pt At0, To, Slow; std::vector<Pt> Path; float Think = 0.f, Held = 0.f, Pick = 0.f, Trigger = 0.f, Rest = 0.f, Brave = 0.f, Breath = 1.f; bool Winded_ = false; int Want = -1, Hole = -1; bool bWas = false; float Barred[16] = {};
	bool Eye(Pt P) const { return W.Sees(D.Spot(), 1.6f, P, 1.4f); }
	bool Free(const Auto& C) const { return C.Id != Lost && !C.bGhost && !C.bGuest && C.By == EDriver::None && C.Health > 0.2f && Len(C.V) < 0.3f && C.Model != EAuto::Squad && C.Model != EAuto::Getaway; }
	int NearCar(float Far) const { int B = -1; const Pt P = D.Spot(); for (size_t K = 0; K < D.Cars.size(); ++K) if (const Auto& C = D.Cars[K]; int(K) != D.Mine && Free(C) && C.At.Dist(P) < Far) { Far = C.At.Dist(P); B = int(K); } return B; }
	int NearHole(float Far) const { int B = -1; const Pt P = D.Spot(); for (size_t K = 0; K < std::size(Nooks); ++K) if (const float L = P.Dist({Nooks[K].X, Nooks[K].Y}); L < Far && Barred[K] <= 0.f) { Far = L; B = int(K); } return B; }
	void InCar() {
		D.Wheel = Hands.Step(Drive::H); Auto& C = D.Cars[size_t(D.Mine)]; Want = Hole = -1; Path.clear(); Pick -= Drive::H; const float Out = D.Unseen; const bool bOwn = C.Bags > 0; Doing = "driving"; if (How == EFlee::Fights) Ram(C);
		if (D.Heat == 0 || W.Home(C.At) || How == EFlee::Drives || How == EFlee::Fights) return; const float React = 2.6f - 0.8f * float(Skill); if (Out < React + (How == EFlee::Clever ? 1.5f : 0.f) || Out > 90.f) { bWalks = false; return; }
		if (!bWalks && Pick <= 0.f) { Pick = 1.f; const bool bHide = How == EFlee::Hides || How == EFlee::Clever, bSwap = How == EFlee::Swaps || (How == EFlee::Clever && !bOwn); const float Far = How == EFlee::Clever ? 12.f + 4.f * float(Skill) : 30.f; if (bHide) Hole = NearHole(Far); if (bSwap && Hole < 0 && Swaps < 3) Want = NearCar(Far); bWalks = Hole >= 0 || Want >= 0 || (How == EFlee::Runs && C.At.Dist(At0) > 60.f && D.KindOf(C.At) != 1); if (bWalks) HoleWant = Hole, CarWant = Want; }
		if (bWalks) { Doing = "getting out"; D.Wheel = {Len(C.V) > 1.f ? -C.Speed() * 0.2f : 0.f, 0.f, true, false}; if (Len(C.V) < 2.f && D.CanLeave() && D.Leave()) { Hole = HoleWant; Want = CarWant; } }
	}
	int HoleWant = -1, CarWant = -1;
	void Ram(Auto& C) { // straight at the nearest police car he can see
		const Auto* B = nullptr; float Far = 32.f; for (const Auto& O : D.Cars) if (!O.bGhost && O.By == EDriver::Police && O.Health > 0.f && O.At.Dist(C.At) < Far && Eye(O.At)) { Far = O.At.Dist(C.At); B = &O; } Brave = B ? Brave + Drive::H : 0.f; if (!B || std::fmod(Brave, 9.f) > 5.f) return;
		Doing = "ramming"; const float A = Turned(YawOf(B->At + B->V * 0.4f - C.At) - C.Yaw); D.Wheel = {std::fabs(A) > 2.f ? -0.8f : 1.f, std::clamp(A * (std::fabs(A) > 2.f ? -2.f : 2.f), -1.f, 1.f), false, false};
	}
	void OnFoot() {
		const Pt At = D.Me.At; for (float& B : Barred) B = std::max(0.f, B - Drive::H); if ((LostFor -= Drive::H) <= 0.f) Lost = -1; bool bUse = false; float Fast = Winded_ || D.Heat == 0 ? 3.3f : 5.6f; Rest -= Drive::H; Breath = std::clamp(Breath + Drive::H * (D.Me.Speed > 3.6f ? -0.12f : 0.15f), 0.f, 1.f); Winded_ = Breath <= 0.f || (Winded_ && Breath < 0.25f); // the breath of the player
		if (D.Leaving > 0.f) { D.SetFoot(At, D.Me.Face, 0.f, true, false); return; }
		if (D.Trail.Hidden()) { Doing = "hidden"; const bool bGo = D.Heat == 0; bWas = true; D.SetFoot(At, D.Me.Face, 0.f, true, false, bGo && (Rest <= 0.f)); if (bGo && Rest <= 0.f) Rest = 0.3f; Hole = -1; return; }
		if (bWas) { bWas = false; if (D.Heat > 0) for (size_t K = 0; K < std::size(Nooks); ++K) if (At.Dist({Nooks[K].X, Nooks[K].Y}) < 4.f) Barred[K] = 60.f; Think = 0.f; }
		const float Out = D.Heat > 0 ? D.Unseen : 99.f; if ((Think -= Drive::H) <= 0.f || Path.empty()) { Think = R.In(2.f, 3.4f); Plan(Out); }
		if (How == EFlee::Fights && (Trigger -= Drive::H) <= 0.f && D.Heat > 0) Shoot();
		if (Hole >= 0) { const Pt N{Nooks[Hole].X, Nooks[Hole].Y}; if (Out < 2.f && D.Heat > 0) { if (At.Dist(N) < 6.f) { Hole = -1; Think = 0.f; } } else if (At.Dist(N) < 1.f || D.Trail.Hide == EHide::Near || D.Trail.Hide == EHide::GoingIn) { bUse = true; Fast = 0.f; if ((Held += Drive::H) > 4.f) { Barred[Hole] = 30.f; Hole = -1; Held = 0.f; } } }
		else if (Want >= 0) { if (Want >= int(D.Cars.size()) || (!Free(D.Cars[size_t(Want)]) && D.Cars[size_t(Want)].Id != D.HisCar && D.Cars[size_t(Want)].Bags == 0)) Want = -1; else if (const int Other = D.CarNear(At); Other == Want) { bUse = true; Fast = 0.f; } else if (Path.empty() && Other >= 0 && At.Dist(D.Cars[size_t(Want)].At) < 5.f) { Want = Other; bUse = true; Fast = 0.f; } }
		while (!Path.empty() && Path.front().Dist(At) < 0.4f) Path.erase(Path.begin()); Pt New = At, F = D.Me.Face; if (!Path.empty() && Fast > 0.f) { F = Norm(Path.front() - At); New = W.Slide(At, F * (Fast * Drive::H)); if (New.Dist(Slow) > 1.f) { Slow = New; Held = 0.f; } else if ((Held += Drive::H) > 1.2f) { Path.clear(); Held = 0.f; New = W.Slide(At, Ahead(R.In(-3.14f, 3.14f)) * 0.3f); } }
		if (Path.empty() && Want >= 0 && !bUse && Fast > 0.f) if (const Pt C = D.Cars[size_t(Want)].At; At.Dist(C) < 4.f) { F = Norm(C - At); New = W.Slide(At, F * (2.f * Drive::H)); if (New.Dist(At) < 0.005f && (Held += Drive::H) > 2.f) { Lost = D.Cars[size_t(Want)].Id; LostFor = 60.f; Want = -1; Held = 0.f; } } // the last step to the door
		D.SetFoot(New, F, New.Dist(At) / Drive::H, D.Heat > 0, How == EFlee::Fights, bUse); if (bUse && Want >= 0) D.Enter(Drive::H); else D.Entering = 0.f;
	}
	Pt Beside(int Car) { // the nearest place round it that a way leads to; if there is none he forgets this car for a minute
		const Pt C = D.Cars[size_t(Car)].At, At = D.Me.At; Pt B = At; float Low = 1e9f; for (int K = 0; K < 8; ++K) { const Pt P = W.Nearest(C + Ahead(float(K) * 0.785f) * 2.4f); if (const float L = P.Dist(At) + (D.CarNear(P) == Car ? 0.f : 20.f); L < Low && P.Dist(C) < 3.4f && (P.Dist(At) < 0.5f || !W.Path(At, P).empty())) { Low = L; B = P; } }
		if (Low < 1e8f) return B; Lost = D.Cars[size_t(Car)].Id; LostFor = 60.f; Want = -1; return D.Hideout;
	}
	int Lost = -1; float LostFor = 0.f;
	void Plan(float Out) {
		const Pt At = D.Me.At; Want = Want >= 0 && Out > 0.8f ? Want : -1; if (Out < 1.5f || D.Heat == 0) Hole = -1; const bool bHide = How == EFlee::Hides || How == EFlee::Clever, bCar = How != EFlee::Runs && How != EFlee::Hides;
		if (D.Heat > 0 && bHide && Out > 1.5f && Hole < 0) Hole = NearHole(How == EFlee::Hides ? 70.f : 38.f);
		if (Hole < 0 && Want < 0 && bCar && Out > (Skill ? 1.f : 2.f)) Want = NearCar(D.Heat > 0 ? 34.f : 22.f);
		if (D.Heat == 0) for (size_t K = 0; K < D.Cars.size(); ++K) if (const Auto& C = D.Cars[K]; !C.bGhost && C.Id != Lost && C.Bags > 0 && C.By == EDriver::None && C.Health > 0.f && !W.Home(C.At)) { Want = int(K); break; } // back to the car with the bags
		if (Hole >= 0) { To = {Nooks[Hole].X, Nooks[Hole].Y}; Doing = "to a hiding place"; } else if (Want >= 0) { To = Beside(Want); Doing = "to a car"; } else if (Out > 3.f) { To = D.Hideout; Doing = "home on foot"; } else {
			Doing = "running"; float Top = -1e9f; for (int K = 0; K < 10 + 4 * Skill; ++K) { const Pt P = W.Nearest(At + Ahead(R.In(-3.14f, 3.14f)) * R.In(16.f, 45.f)); float Near = 60.f; for (const Auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f) Near = std::min(Near, C.At.Dist(P)); for (const Walker& O : D.People) if (O.bUsed && O.Police() && O.Want == EWant::Hunt) Near = std::min(Near, O.At.Dist(P)); const float V = Near + (D.KindOf(P) == 2 ? 14.f : 0.f) + (Eye(P) ? 0.f : 10.f) - P.Dist(D.Hideout) * 0.08f + R.In(0.f, 12.f); if (V > Top) { Top = V; To = P; } } }
		Path = W.Path(W.Nearest(At), To); if (Path.empty() && Want >= 0) Want = -1;
	}
	void Shoot() {
		static constexpr float Off[3] = {0.09f, 0.045f, 0.02f}; Pt B; float Far = 24.f; for (const Walker& O : D.People) if (O.bUsed && O.Police() && O.Want != EWant::Down && O.At.Dist(D.Me.At) < Far && Eye(O.At)) { Far = O.At.Dist(D.Me.At); B = O.At; } if (Far > 23.f) for (const Auto& C : D.Cars) if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f && C.At.Dist(D.Me.At) < Far && Eye(C.At)) { Far = C.At.Dist(D.Me.At); B = C.At; } Trigger = 0.5f; if (Far > 23.f) return;
		Doing = "shooting"; ++Shots; const Pt Dir = Ahead(YawOf(B - D.Me.At) + R.In(-Off[Skill], Off[Skill])); D.Gunshot(D.Me.At); D.ShootAt(D.Me.At, Dir, 45.f, 34.f);
	}
};
