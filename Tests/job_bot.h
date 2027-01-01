// Plays the whole pawnshop job through the same input a player has, with human limits: he reacts late, aims with a shaking hand,
// turns at a finite speed and knows only what he has seen or heard.
#pragma once
#include "NRDay.h"
#include "NRJob.h"

namespace nr {

enum class EStyle : uint8_t { Quiet, Loud, Mixed, Camp, Rush, NoDrill, Greedy, Count }; // Greedy: loud, and he goes only with everything or when he has to
constexpr const char* StyleNames[] = {"quiet", "loud", "mixed", "camp in back", "run at once", "never drill", "greedy"};

// How a job of this plan begins: one place for every test, and the same flag that the game sets (nrg::Flow::StartJob). Who looks first comes at closing time, as from the table in the hideout, or at night from the street, when the shop is shut and empty.
inline JobSetup StartOf(EStyle S, uint32_t Seed, int Level) { JobSetup P; P.Seed = Seed; P.Level = EHardness(Level); P.bLoudStart = S != EStyle::Quiet && S != EStyle::Mixed; P.OpenFor = P.bLoudStart || Seed % 2 == 0 ? 0.f : CityClock::LastGuests; return P; }

// What he brings. Nothing: the revolver alone, a name nobody knows; this is the player for whom the targets of the balance are made. Half: rank 5 with a long gun and some parts. All: rank 10 with everything. Which long gun and which parts a seed has is chance, as people differ.
enum class EOwned : uint8_t { Nothing, Half, All, Old, Count }; // Old: a long gun and no rank, as the jobs were measured before phase 4, step 2
constexpr const char* OwnedNames[] = {"nothing", "half", "everything", "a long gun, no rank"};
inline void Equip(JobSetup& S, EOwned O, uint32_t Seed) {
	constexpr EGun Long[] = {EGun::Riveter, EGun::Harbor, EGun::Canal, EGun::Longshore}; const uint32_t Q = Seed * 2654435761u >> 8; S.Rank = O == EOwned::Nothing ? 1 : O == EOwned::Half ? 5 : O == EOwned::All ? 10 : 0; S.Gun2 = EGun::Alderman; S.Gun = EGun::Alderman; if (O == EOwned::Nothing) return;
	if (O == EOwned::Old) { S.Gun = Seed % 5 == 0 ? EGun::Harbor : Seed % 5 == 1 ? EGun::Longshore : EGun::Riveter; return; }
	const bool bAll = O == EOwned::All; S.Gun = Long[Q % (bAll ? 4 : 2)]; S.Gun2 = bAll || Q / 4 % 2 ? EGun::Courier : EGun::Alderman; for (int K = 0; K < 2; ++K) for (int I = 0; I < FitSlots; ++I) if (bAll || (Q >> (4 + I + 5 * K)) % 3 == 0) S.Fits[K].Kind[I] = uint8_t(bAll ? 1 + (Q >> (4 + I + 5 * K)) % 2 : 1);
	S.Vest = bAll ? EVest(1 + Q / 7 % 3) : Q % 2 ? EVest::Coat : EVest::None; S.DrillParts = bAll ? 7u : 2u; S.bBigBag = bAll; S.Tricks = bAll ? 255u : uint32_t(SoftSoles | QuickHands | MuleStraps | SpareRope); for (int& K : S.Skill) K = bAll ? 2 : 1;
}

enum class EWayIn : uint8_t { Own, Front, Back, Skylight, Grate }; // Own: what the style does by itself

struct Skill { float React, AimError, Turn, LeadHead, Think, Calm; }; // Calm: how early he takes cover, 0..1
constexpr Skill Skills[] = {{0.45f, 0.045f, 4.5f, 0.05f, 0.30f, 0.20f}, {0.35f, 0.022f, 7.5f, 0.2f, 0.18f, 0.65f}, {0.25f, 0.011f, 11.f, 0.45f, 0.1f, 0.85f}};

template <class Q> const GunDef& InHand(const Q& J, int S) { if constexpr (requires { J.GunIn(S); }) return J.GunIn(S); else return Def(J.Me.Gun[S]); } // his gun with its parts

class JobBot {
public:
	const char* Doing = "looking"; EWayIn WayIn = EWayIn::Own; bool bFollow = false; // bFollow: once it is loud he knows nothing of his own, he does only what the words and the marker on the screen say
	const JobInput& Keys() const { return In; } // what his hands do, for a game that takes keys
	JobBot(Job& InJ, EStyle InS, int InSkill, uint32_t Seed) : J(InJ), Style(InS), K(Skills[InSkill]), Level(InSkill), R(Seed * 31u + 7u) { Want = Style == EStyle::Greedy ? 8 : Style == EStyle::Rush ? 3 : Level == 0 ? 3 + R.Below(3) : 4 + R.Below(5); Face = J.Me.Yaw; bDialPlan = Style == EStyle::Quiet && R.Unit() < 0.5f;
		bLooks = J.Setup.bVisit || (J.Setup.OpenFor > 25.f && (Style == EStyle::Quiet || Style == EStyle::Mixed)); bCurious = R.Unit() < (J.Setup.bVisit ? 0.5f : 0.35f - 0.1f * float(Level)); bDeaf = Level == 0 && R.Unit() < 0.3f; }
	bool Left() const { return !bLooks; } // a customer has seen enough and is outside again

	void Tick(float Dt) {
		In = JobInput{}; In.Yaw = Face; In.Pitch = Pitch; if (J.Over() || J.Stage == EJobStage::Getaway) { J.Input(In); return; }
		Age += Dt; Hands = std::max(0.f, Hands - Dt); bBusyNow = false; LookFor = std::max(0.f, LookFor - Dt); LookYaw = 99.f;
		if ((ThinkIn -= Dt) <= 0.f) { ThinkIn = 0.1f; See(0.1f); Marker(0.1f); }
		if (J.Me.bDown) Down(Dt); else if (J.Stage == EJobStage::Loud) { if (bFollow && !J.Me.bInCar && J.Me.bMasked) Follow(Dt); else Loudly(Dt); } else Quietly(Dt);
		Look(Dt); J.Input(In);
	}

private:
	Job& J; EStyle Style; Skill K; int Level; Dice R; JobInput In;
	struct Known { Pt At; float Z = 0.f, First = 0.f, Last = -99.f, Tall = 1.7f; EKind Kind = EKind::Patrolman; bool bNow = false; Pt Face; };
	std::map<int, Known> Seen; int Want = 3, Target = 0; bool bDialPlan = false, bBusyNow = false, bWent = false, bFighting = false, bHiding = false, bLastUse = false, bLastFire = false; Pt HideAt;
	float Age = 0.f, ThinkIn = 0.f, Face = 0.f, Pitch = 0.f, ErrA = 0.f, ErrB = 0.f, Hands = 0.f, LookYaw = 99.f, LookPitch = 0.f, LookFor = 0.f, PathAge = 9.f, OrderIn = 0.f, ShoutIn = 0.f, Strafe = 1.f, StrafeFor = 0.f, NotchIn = 0.f, Waited = 0.f, StuckFor = 0.f, HideFor = 0.f, MaskGap = 0.f; Pt PathTo{99.f, 99.f}, LastAt; std::vector<Pt> Path; size_t CueRead = 0; bool bPile = false;
	bool bLooks = false, bCurious = false, bDeaf = false, bTriedMask = false; int LookAt_ = 0; float LooksFor = 0.f, StepFor = 0.f, SentFor = 0.f, PhoneFor = 0.f, MateFor[3] = {}; EStep Step_ = EStep::None;

	Pt Me() const { return J.Me.At; }
	void See(float Dt) {
		const Pt F = Heading(J.Me.Yaw); for (auto& P : Seen) P.second.bNow = false;
		J.EachBody([&](const Body& B) {
			const bool bLaw = B.Kind <= EKind::Marksman || B.Kind == EKind::Sergeant; if (!bLaw || B.Pose == EPose::Dead || B.Pose == EPose::Downed || B.Pose == EPose::Tied || B.Pose == EPose::HandsUp) { Seen.erase(B.Id); return; }
			const Pt D = B.At - Me(); const float L = Len(D); const Pt N = Norm(D); const bool bHear = L < 7.f && B.Speed > 0.8f && J.W.Walls(Me(), B.At) < 2; const bool bSee = L < 60.f && N.X * F.X + N.Y * F.Y > 0.55f && J.W.Sees(Me(), J.EyeOfMe(), B.At, B.Z + B.Tall() - 0.2f);
			if (!bSee && !bHear) return; Known& Q = Seen[B.Id]; if (Age - Q.Last > 1.5f) Q.First = Age; Q.At = B.At; Q.Z = B.Z; Q.Last = Age; Q.Tall = B.Tall(); Q.Kind = B.Kind; Q.bNow = bSee; Q.Face = B.Face; });
		for (auto It = Seen.begin(); It != Seen.end();) if (Age - It->second.Last > 8.f) It = Seen.erase(It); else ++It;
		if (J.Cues.size() < CueRead) CueRead = 0; // somebody shooting at me: I turn towards it, roughly
		for (; CueRead < J.Cues.size(); ++CueRead) { const JobCue& C = J.Cues[CueRead]; if (C.What == EJobCue::HitMe && C.To.Dist(Me()) > 0.5f) { LookFor = 0.6f; HitFrom = YawOf(C.To - Me()) + R.In(-0.25f, 0.25f); } }
		(void)Dt; if ((StrafeFor -= 0.1f) <= 0.f) { StrafeFor = R.In(0.5f, 1.4f); Strafe = R.Unit() < 0.5f ? -1.f : 1.f; }
		if (Me().Dist(LastAt) < 0.05f && (std::fabs(In.MoveX) + std::fabs(In.MoveY)) > 0.f) StuckFor += 0.1f; else StuckFor = 0.f; LastAt = Me();
	}
	float HitFrom = 0.f;
	void Marker(float Dt) { // what the marker, the words beside it and the row of partners show him
		if (J.Twist.Task != Step_) { Step_ = J.Twist.Task; StepFor = 0.f; } StepFor += Dt; for (int I = 0; I < 3; ++I) MateFor[I] = J.Crew[I].Down() ? MateFor[I] + Dt : 0.f;
	}
	void Look(float Dt) {
		float Y = LookYaw < 90.f ? LookYaw : Face, P = LookPitch; ErrA += (-ErrA * 2.5f * Dt) + K.AimError * 2.2f * std::sqrt(Dt) * (R.Unit() + R.Unit() - 1.f) * 1.7f; ErrB += (-ErrB * 2.5f * Dt) + K.AimError * 2.2f * std::sqrt(Dt) * (R.Unit() + R.Unit() - 1.f) * 1.7f;
		const float D = WrapAngle(Y - Face), S = std::min(1.f, Dt * K.Turn * 1.3f); Face = WrapAngle(Face + std::clamp(D * S, -K.Turn * Dt, K.Turn * Dt)); Pitch += std::clamp((P - Pitch) * S, -K.Turn * Dt, K.Turn * Dt); In.Yaw = Face + ErrA; In.Pitch = Pitch + ErrB;
	}
	void LookAt(Pt At, float Z) { const float L = std::max(0.4f, At.Dist(Me())); LookYaw = YawOf(At - Me()); LookPitch = std::atan2(Z - J.EyeOfMe(), L); }
	void Move(Pt Dir, float Sp = 1.f) { const Pt F = Heading(In.Yaw), Rt{F.Y, -F.X}; In.MoveX = (Dir.X * Rt.X + Dir.Y * Rt.Y) * Sp; In.MoveY = (Dir.X * F.X + Dir.Y * F.Y) * Sp; }
	bool Press() { if (!bLastUse) { bLastUse = true; In.Buttons |= BtnUse; return true; } bLastUse = false; return false; }
	bool GoTo(Pt To, float Dt, float Near = 0.35f, bool bRun = false) { // true when there
		if (Me().Dist(To) < Near) return true; PathAge += Dt;
		if (PathTo.Dist(To) > 0.4f || PathAge > 1.4f || StuckFor > 0.8f) { Path = J.W.Path(Me(), To); PathTo = To; PathAge = StuckFor > 0.8f ? 0.6f : 0.f; StuckFor = 0.f; if (Path.empty()) Path.push_back(To); }
		while (Path.size() > 1 && Me().Dist(Path.front()) < 0.12f) Path.erase(Path.begin());
		const Pt D = Path.front() - Me(), N = Norm(D);
		// a shut door in the way: look at the handle and press
		const Pt Ahead = Me() + N * 1.0f; Pt Door{99.f, 0.f}; for (const nr::Door& Q : J.H.Map.Doors) if (!Q.bOpen && Room::Crosses(Q, Me(), Ahead)) Door = Q.At;
		if (!J.W.bShutterOpen && Me().Dist(jobmap::FrontDoor) < 1.35f && J.W.Inside(Path.back()) != J.W.Inside(Me())) Door = jobmap::FrontDoor; if (!J.W.bBackOpen && Me().Dist(jobmap::BackDoor) < 1.35f && J.W.Inside(Path.back()) != J.W.Inside(Me())) Door = jobmap::BackDoor;
		if (Door.X < 90.f && J.Me.Busy.Do == EDo::None) { LookAt(Door, 1.1f); const JobOffer O = J.Nearby(); if (O.Do == EDo::OpenDoor) Press(); else if (O.Do == EDo::SmashFront || O.Do == EDo::PryBack || O.Do == EDo::CrankShutter) In.Buttons |= BtnUse; else if (Me().Dist(Door) > 0.7f) Move(N, 0.5f); return false; }
		if (J.Me.Busy.Do == EDo::SmashFront || J.Me.Busy.Do == EDo::PryBack || J.Me.Busy.Do == EDo::CrankShutter) { In.Buttons |= BtnUse; return false; }
		if (LookYaw > 90.f) { LookYaw = YawOf(N); LookPitch = 0.f; } Move(N, std::min(1.f, Len(D) / 0.12f)); if (bRun && Path.front().Dist(Me()) > 1.5f) In.Buttons |= BtnSprint; return false;
	}
	// Walk to a place, look at a thing and hold the key until it is done.
	bool Work(EDo Do, Pt Stand, Pt At, float Dt, float Near = 0.45f) {
		if (J.Me.Busy.Do == Do) { In.Buttons |= BtnUse; LookAt(At, 0.9f); bBusyNow = true; Doing = DoNames[int(Do)]; return true; }
		const JobOffer O = J.Nearby(); if (O.Do == Do) { LookAt(O.At, 0.9f); if (bLastUse && !(J.Me.Busy.Do != EDo::None)) bLastUse = false; else { In.Buttons |= BtnUse; bLastUse = true; } bBusyNow = true; return true; }
		bLastUse = false; if (GoTo(Stand, Dt, Near)) { LookAt(At, 0.6f); if (Me().Dist(Stand) > 0.15f) Move(Norm(Stand - Me()), 0.4f); } return false;
	}

	// ---- fighting ----
	float Reach() const { const GunDef& G = J.Gun(); return G.Pellets > 1 ? G.Near * 1.78f : std::clamp(G.Near * 1.4f, 38.f, 70.f); } // from so far he fires at all
	float Worth(int S, float L) const { const Hero& M = J.Me; if (M.Mag[S] <= 0) return 0.f; const GunDef& G = InHand(J, S); return G.Body * (G.Pellets > 1 ? float(G.Pellets) * std::clamp(2.f - L / G.Near, 0.15f, 1.f) : 1.f) * Falloff(G, L) * std::min(G.Rate, 4.5f); } // roughly what he knows of his two guns at this distance
	const Known* Pick() {
		const Known* B = nullptr; float Low = 1e9f; for (const auto& P : Seen) { const Known& Q = P.second; if (!Q.bNow || Age - Q.First < K.React) continue; const float L = Q.At.Dist(Me()); if (L > Reach()) continue; float V = L - (P.first == Target ? 4.f : 0.f) - (Q.Kind == EKind::Marksman ? 15.f : 0.f); if (Q.Kind == EKind::Bulldog) V += 3.f; if (V < Low) { Low = V; B = &Q; Target = P.first; } }
		return B;
	}
	bool Danger(Pt P) const { for (const auto& Q : Seen) if (Age - Q.second.Last < 3.f && J.W.Sees(Q.second.At, Q.second.Z + 1.5f, P, 1.1f)) return true; return false; }
	Pt Shelter() { Pt Best = Me(); float Low = 1e9f; int N = 0; const auto Try = [&](Pt P) { const float D = P.Dist(Me()); if (D > 9.f || D < 0.4f || N > 24) return; ++N; const float V = D + (Danger(P) ? 12.f : 0.f) + (J.W.Walls(Me(), P) ? 1.5f : 0.f); if (V < Low) { Low = V; Best = P; } }; for (const auto& C : pawnshop::Cover) Try(ToPt(C)); for (const Spot& S : J.W.Cover()) if (S.At.Dist(Me()) < 7.f) Try(S.At); return Best; }
	bool Clear(Pt To) const { const Pt N = Norm(To - Me()); const float L = To.Dist(Me()); for (const Civ& C : J.Civs) if (C.Health > 0.f && C.Task != ECiv::Floor && C.Task != ECiv::Gone) { const Pt D = C.At - Me(); const float A = D.X * N.X + D.Y * N.Y; if (A > 0.f && A < L + 1.f && std::fabs(D.X * N.Y - D.Y * N.X) < 0.5f) return false; } return true; } // nobody of the shop stands in the line of fire: a player sees that
	bool Fight(float Dt, bool bStay) {
		for (const Puff& G : J.Gas) if (G.At.Dist(Me()) < G.Radius + 0.3f) { Doing = "out of the gas"; Pt Best = Me(); float D = 1e9f; for (const auto& C : pawnshop::Cover) { const Pt P = ToPt(C); if (P.Dist(G.At) > G.Radius + 1.f && P.Dist(Me()) < D) { D = P.Dist(Me()); Best = P; } } GoTo(Best, Dt); return true; }
		Hero& M = J.Me; const Known* T = Pick(); const GunDef& G = J.Gun(); const bool bWeak = M.Armour < 8.f && (M.Health < 45.f + 40.f * K.Calm || M.HurtAgo < 1.f);
		if (bHiding) { HideFor += Dt; if ((M.Armour > J.T.Armour * 0.8f && HideFor > 1.f) || HideFor > 9.f) bHiding = false; }
		else if (bWeak && R.Unit() < Dt * 6.f * K.Calm) { bHiding = true; HideFor = 0.f; HideAt = Shelter(); }
		if (M.Mag[M.Slot] == 0 && M.Reserve[M.Slot] == 0) J.SwitchGun(1 - M.Slot); else if (M.Slot == 1 && M.Mag[0] + M.Reserve[0] > 0 && !T) J.SwitchGun(0); else if (T && Level > 0 && M.Switch <= 0.f && T->At.Dist(Me()) < (M.Mag[M.Slot] ? 12.f : 20.f) && Worth(1 - M.Slot, T->At.Dist(Me())) > (M.Mag[M.Slot] ? 2.2f * Worth(M.Slot, T->At.Dist(Me())) : 0.f) && (M.ReloadLeft <= 0.f || T->At.Dist(Me()) < 8.f)) J.SwitchGun(1 - M.Slot);
		if (T) {
			const float L = T->At.Dist(Me()), Z = T->Z + T->Tall - (R.Unit() < K.LeadHead ? 0.14f : 0.55f); LookAt(T->At, bHead ? T->Z + T->Tall - 0.14f : Z); if (R.Unit() < Dt) bHead = R.Unit() < K.LeadHead; LookYaw -= M.RecoilYaw * K.Calm; LookPitch -= M.RecoilPitch * K.Calm;
			const float Off = std::fabs(WrapAngle(YawOf(T->At - Me()) - In.Yaw)); if (L > 5.f) In.Buttons |= BtnAim; const float Need = std::max(0.02f, 0.3f / L) + K.AimError;
			if (Off < Need && M.ReloadLeft <= 0.f && (bDeaf || Clear(T->At))) { if (G.bAuto ? (M.Spread < G.Spread * 2.f || L < 7.f) : !bLastFire) In.Buttons |= BtnFire; bLastFire = !bLastFire; } else bLastFire = false;
			if (M.Mag[M.Slot] == 0) In.Buttons |= BtnReload;
			if (L < 9.f && ShoutIn <= 0.f && Level > 0 && R.Unit() < 0.02f) { In.Buttons |= BtnShout; ShoutIn = 4.f; }
			Doing = "shooting"; if (bHiding) { GoTo(HideAt, Dt); In.Buttons |= BtnCrouch; } else if (!bStay) { const Pt N = Norm(T->At - Me()); if (Level > 0) Move(Pt{N.Y, -N.X} * Strafe, 0.5f); else if (StrafeFor > 0.9f) Move(Pt{N.Y, -N.X} * Strafe, 0.7f); } return true;
		}
		bLastFire = false; if (bHiding) { GoTo(HideAt, Dt); In.Buttons |= BtnCrouch; if (M.Mag[M.Slot] < G.Magazine) In.Buttons |= BtnReload; if (LookFor > 0.f) { LookYaw = HitFrom; LookPitch = 0.f; } Doing = "catching breath"; return true; }
		if (LookFor > 0.f && !bBusyNow) { LookYaw = HitFrom; LookPitch = 0.f; }
		if (M.Mag[M.Slot] < G.Magazine / 2 && M.ReloadLeft <= 0.f) In.Buttons |= BtnReload;
		return false;
	}
	bool bHead = false;
	void Down(float) { Doing = "down"; const Known* T = Pick(); if (T) { LookAt(T->At, 1.2f); if (std::fabs(WrapAngle(YawOf(T->At - Me()) - In.Yaw)) < 0.08f && !bLastFire) In.Buttons |= BtnFire; bLastFire = !bLastFire; } else if (J.Me.Mag[J.Me.Slot] == 0) In.Buttons |= BtnReload; }

	// ---- what a player does who knows only the screen: the small step first, then the goal; he walks to the marker, looks at it and holds use when something is offered there; he shoots whom he sees ----
	void Follow(float Dt) {
		Hero& M = J.Me; if (J.AtDial()) J.LeaveDial(); if (M.Busy.Do != EDo::None && (M.BusyFor > M.Busy.Seconds * 0.5f || M.Busy.Do == EDo::EnterCar || M.Busy.Do == EDo::Revive || M.Busy.Do == EDo::PlaceDrill) && M.Health > 40.f) { In.Buttons |= BtnUse; LookAt(M.Busy.At, 0.9f); Doing = DoNames[int(M.Busy.Do)]; return; } if (Fight(Dt, false)) return;
		if (M.Mag[M.Slot] < J.Gun().Magazine * 3 / 4 && M.Reserve[M.Slot] > 0 && M.ReloadLeft <= 0.f && M.Busy.Do == EDo::None) In.Buttons |= BtnReload; Pt At; const EGoal G = J.Goal(At); const EStep S = J.Twist.Task; if (S != EStep::None) At = J.Twist.TaskAt; else if (G == EGoal::GetIn && (J.W.bShutterOpen || J.W.bBackOpen)) At = J.W.bShutterOpen ? jobmap::FrontIn : jobmap::BackIn;
		if (S == EStep::Shout) { ShoutIn -= Dt; if (StepFor > K.React + 0.5f && ShoutIn <= 0.f) { In.Buttons |= BtnShout; ShoutIn = 3.f; } LookAt(At, 1.2f); Doing = "shouting"; return; }
		Doing = "follows the marker"; if (M.Busy.Do != EDo::None) { In.Buttons |= BtnUse; LookAt(M.Busy.At, 0.9f); return; } const float D = At.Dist(Me()); if (S == EStep::Patch && M.Kits > 0 && std::none_of(J.Kits.begin(), J.Kits.end(), [](const Kit& Q) { return Q.Left > 0; })) { In.Buttons |= BtnDeploy; return; } if (S == EStep::Scout) { if (GoTo(J.W.Nearest(At), Dt, 0.7f)) LookAt(At + Pt{0.f, At.Y < 7.f ? -6.f : 6.f}, 1.5f); return; }
		const bool bWait = S == EStep::None && (G == EGoal::Drill || G == EGoal::Hold); const JobOffer O = J.Nearby(); const bool bNot = O.Do == EDo::None || O.Do == EDo::OpenDoor || O.Do == EDo::Dial || (O.Do == EDo::UseDoctor && M.Health > 60.f && M.Downs == 0) || O.Do == EDo::UseCrate || (O.Do == EDo::EnterCar && G != EGoal::Car) || (O.Do == EDo::PickBag && (bWait || G == EGoal::Car)) || (O.Do == EDo::Lever && J.H.Map.Power[2]);
		if (!bNot && O.At.Dist(Me()) < 3.3f) { LookAt(O.At, 0.9f); if (!bLastUse) In.Buttons |= BtnUse; bLastUse = !bLastUse; return; } if (M.Bag && S == EStep::None && !J.CarHere() && D < 2.2f) { LookAt(At, 0.2f); In.Buttons |= BtnThrow; return; }
		const bool bThere = GoTo(J.CarHere() && At.Dist(J.CarAt) < 0.1f ? At + Norm(Me() - At) * 1.8f : J.W.Nearest(At), Dt, 0.45f); if (!bThere) return; LookAt(At, 0.9f); if (!bWait) { if (D > 0.2f && D < 2.f) Move(Norm(At - Me()), 0.4f); return; }
		if ((Waited -= Dt) <= 0.f) { Waited = R.In(0.8f, 1.8f); WatchK = R.Below(4); if (R.Unit() < 0.7f) WatchK = J.Siege.Show(J).Side == 1.f ? 2 : R.Below(2); } const Pt W_[] = {{2.2f, 0.f}, {-1.f, 0.f}, {2.75f, 11.f}, {0.f, 7.85f}}; LookYaw = YawOf(W_[WatchK] - Me()); LookPitch = 0.f; // the side they come from is called out and shown
	}
	// ---- the loud job ----
	void Loudly(float Dt) {
		ShoutIn -= Dt; OrderIn -= Dt; Hero& M = J.Me; const Pt Safe = ToPt(pawnshop::SafeStand);
		if (M.bInCar) { const Known* Q = Pick(); Doing = "in the car"; if (Q) { LookAt(Q->At, Q->Z + 1.2f); if (std::fabs(WrapAngle(YawOf(Q->At - Me()) - In.Yaw)) < 0.1f) In.Buttons |= BtnFire; } return; }
		if (!M.bMasked) { In.Buttons |= BtnMask; Doing = "mask"; return; }
		if (J.AtDial()) J.LeaveDial();
		const bool bHot = std::any_of(Seen.begin(), Seen.end(), [&](const auto& P) { return P.second.bNow && P.second.At.Dist(Me()) < 25.f; });
		const bool bMust = M.Busy.Do != EDo::None && M.Busy.Do != EDo::Smash && (M.BusyFor > M.Busy.Seconds * 0.5f || M.Busy.Do == EDo::EnterCar || M.Busy.Do == EDo::Revive || M.Busy.Do == EDo::PlaceDrill) && M.Health > 40.f;
		if (!bMust && Fight(Dt, false)) return; if (bMust) { In.Buttons |= BtnUse; LookAt(M.Busy.At, 0.9f); Doing = DoNames[int(M.Busy.Do)]; return; }
		const bool bIn = J.W.Inside(Me()); const int Loaded = J.BagsLoaded(), Lying = LooseBags();
		for (int I = 0; I < 3; ++I) if (J.Crew[I].Down() && MateFor[I] > 6.f - 2.f * float(Level) && !MateHelped(I) && (!bHot || J.Crew[I].At.Dist(Me()) < 4.f || J.Crew[I].DownLeft < 25.f)) { Doing = "helping up"; Work(EDo::Revive, J.Crew[I].At, J.Crew[I].At, Dt, 1.f); return; }
		if (M.Kits > 0 && bIn && J.H.bSafeOpened == false && Me().Dist(Safe) < 3.f) In.Buttons |= BtnDeploy;
		for (const Kit& Q : J.Kits) if (Q.Left > 0 && !bHot && ((Q.Kind == EDeploy::DoctorsBag && (M.Health < 60.f || M.Downs > 1) ) || (Q.Kind == EDeploy::AmmoCrate && M.Reserve[0] < InHand(J, 0).Magazine)) && !M.Bag) { Work(Q.Kind == EDeploy::DoctorsBag ? EDo::UseDoctor : EDo::UseCrate, Q.At, Q.At, Dt, 1.f); Doing = "patching up"; return; }
		if (Step_ == EStep::Drops && !bHot && StepFor > 6.f - 2.f * float(Level)) { Doing = "ammunition"; GoTo(J.W.Nearest(J.Twist.TaskAt), Dt, 0.4f); return; }
		if (Step_ == EStep::Scout && !bHot && !M.Bag && StepFor > 9.f - 4.f * float(Level)) { Doing = "looking out"; if (GoTo(J.W.Nearest(J.Twist.TaskAt), Dt, 0.7f)) LookAt(J.Twist.TaskAt + Pt{0.f, J.Twist.TaskAt.Y < 7.f ? -6.f : 6.f}, 1.5f); return; }
		if (Step_ == EStep::TieUp && !bHot && !M.Bag && StepFor > 6.f - 2.f * float(Level)) { Doing = "tying"; Work(EDo::Tie, J.W.Nearest(J.Twist.TaskAt), J.Twist.TaskAt, Dt, 0.9f); return; }
		if ((Step_ == EStep::RollVan || Step_ == EStep::CutGate) && !M.Bag && !bHot && StepFor > 12.f - 5.f * float(Level) && !Holding()) { Doing = "clearing the way"; Work(Step_ == EStep::RollVan ? EDo::RollVan : EDo::CutGate, J.W.Nearest(J.Twist.TaskAt), J.Twist.TaskAt, Dt, 0.8f); return; }
		if (!bHot && !M.Bag && M.Reserve[0] < InHand(J, 0).Magazine * 2) { const Drop* B = nullptr; for (const Drop& Q : J.Drops) if (Q.At.Dist(Me()) < 9.f && J.W.Inside(Q.At) == bIn && (!B || Q.At.Dist(Me()) < B->At.Dist(Me()))) B = &Q; if (B) { Doing = "ammunition"; if (!GoTo(B->At, Dt, 0.5f)) return; } }
		if (!bHot && M.ReloadLeft <= 0.f && M.Mag[M.Slot] < J.Gun().Magazine * 3 / 4 && M.Reserve[M.Slot] > 0) In.Buttons |= BtnReload;
		// time to go?
		const bool bGreed = Style == EStyle::Greedy, bSafeSoon = !J.bPage && J.Bit.Done > (M.Downs < 2 ? 0.5f : 0.8f) && Style != EStyle::Rush && Style != EStyle::NoDrill, // whoever has bored so far does not leave the safe behind
			bEnough = !bSafeSoon && (Loaded >= std::min(8, Want) || (Loaded >= 3 && (M.Downs >= 2 || (!bGreed && J.Wave >= 3 + Level) || Style == EStyle::Rush)) || (Loaded >= 3 && Lying == 0 && Nothing()));
		if (J.CarHere() && bEnough && !M.Bag && !(J.bLastOffer && J.TradeNow() && !J.H.bLineCut && bIn && M.Downs < 2)) { if (OrderIn <= 0.f && J.Crew[0].Order != EOrder::Car) { OrderIn = 5.f; J.Order(EOrder::Car, J.CarAt); } Doing = "to the car"; Work(EDo::EnterCar, J.CarAt + Norm(Me() - J.CarAt) * 1.7f, J.CarAt, Dt, 0.5f); return; }
		if (!bIn && !M.Bag && Style != EStyle::Rush && !J.H.bSafeOpened && J.Bit.State == EDrill::None && Lying == 0) { Doing = "going in"; GoTo(J.W.bShutterOpen || !J.W.bBackOpen ? jobmap::FrontIn : jobmap::BackIn, Dt, 0.4f, true); return; }
		if (Step_ == EStep::Shout && StepFor > K.React + 0.8f * float(2 - Level) && ShoutIn <= 0.f) { In.Buttons |= BtnShout; ShoutIn = 3.f; }
		if (ShoutIn <= 0.f) for (const Civ& C : J.Civs) if (C.Task == ECiv::Frozen && C.At.Dist(Me()) < 9.f) { In.Buttons |= BtnShout; ShoutIn = 6.f; break; }
		if (Level > 0 && M.Ropes > 0 && !bHot && !M.Bag && J.Phase != EWave::Assault) for (const Civ& C : J.Civs) if (C.Task == ECiv::Floor && C.At.Dist(Me()) < 7.f && J.W.Inside(C.At) == bIn) { Work(EDo::Tie, C.At, C.At, Dt, 0.9f); Doing = "tying"; return; }
		if (Style != EStyle::Rush && Style != EStyle::NoDrill && J.Bit.State == EDrill::None && !J.H.bSafeOpened && !M.Bag) { Doing = "drill"; Work(EDo::PlaceDrill, Safe, Safe + Pt{0.f, 0.5f}, Dt); if (J.Nearby().Do == EDo::Dial) { In.Buttons &= ~uint32_t(BtnUse); In.Buttons &= ~uint32_t(BtnCrouch); LookAt(Safe + Pt{0.f, 0.5f}, 0.9f); } return; }
		if (J.Bit.State == EDrill::NoPower && !M.Bag && (J.Bit.Fixed < -3.f || Me().Dist(J.H.Map.Fuse()) < 4.f)) { const Pt Box = J.H.Map.Fuse(); Doing = "power"; Work(EDo::Lever, Box, Box + Norm(Box - Pt{0.f, 9.f}) * 0.4f, Dt); return; }
		if (J.Bit.State == EDrill::Jammed && !J.Crew[2].Up() && !M.Bag) { Doing = "fixing"; Work(EDo::FixDrill, Safe, Safe + Pt{0.f, 0.5f}, Dt); return; }
		if (M.Bag) { Carry(Dt); return; }
		PhoneFor = J.bPhone ? PhoneFor + Dt : 0.f; if (Step_ == EStep::Swap && (!bHot || (J.OneTaken() && bIn)) && StepFor > (Level ? 0.5f : 2.f)) { Doing = "trading"; Work(EDo::Trade, J.W.Nearest(J.Twist.TaskAt), J.Twist.TaskAt, Dt, 0.9f); return; }
		if (J.TradeNow() && !J.H.bLineCut && (!bHot || (J.OneTaken() && bIn)) && PhoneFor > (Level ? 0.5f : 4.f)) { Doing = "telephone"; Work(EDo::Trade, J.W.Nearest(ToPt(pawnshop::ShopPhone) + Pt{-0.75f, -0.35f}), ToPt(pawnshop::ShopPhone), Dt); return; }
		if ((Style == EStyle::Rush || Style == EStyle::NoDrill || J.SecondsLoud() > 900) && J.Car == ECarState::None && OrderIn <= 0.f) { OrderIn = 5.f; J.Order(EOrder::Car); }
		if (J.H.bSafeOpened && J.BagsLeft() > 0 && SafeLeft()) { Doing = "emptying the safe"; Work(EDo::TakeSafe, Safe, Safe + Pt{0.f, 0.5f}, Dt); return; }
		if (Lying > 0 && J.CarHere()) { if (OrderIn <= 0.f) { OrderIn = Level == 0 ? 6.f : 3.f; const LootBag* B = Loose(); if (B) J.Order(EOrder::TakeBag, B->At); } if (const LootBag* B = Loose(true)) if (!Holding() || Me().Dist(B->At) < 5.f) { Doing = "bag"; Work(EDo::PickBag, B->At, B->At, Dt, 1.f); return; } }
		if (!J.H.bSafeOpened && Style != EStyle::Rush && Style != EStyle::NoDrill && J.Bags.size() >= (Style == EStyle::Greedy ? 8u : Level == 0 ? 2u : 3u) && Level < 2) { Hold(Dt); return; } // the safe pays better, leave hands for it
		if (Style != EStyle::Camp || J.SecondsLoud() > 400) if (!Holding() || Level == 2) if (Shelf(Dt)) return;
		Hold(Dt);
	}
	bool MateHelped(int I) const { for (int L = 0; L < 3; ++L) if (L != I && J.Crew[L].Up() && J.Crew[L].Task == EMate::Revive && J.Crew[L].Target == 100 + I) return true; return false; }
	bool Holding() const { return J.Phase == EWave::Assault && J.PoliceAlive() > 2 && Style != EStyle::Rush && Style != EStyle::NoDrill; } // sit the wave out in the back room
	bool SafeLeft() const { int N = 0; for (const LootBag& B : J.Bags) N += B.Kind == EBag::Cash || B.Kind == EBag::Silver; return N < 3; }
	bool Nothing() const { return !SafeLeft() || Style == EStyle::Rush || Style == EStyle::NoDrill ? std::all_of(J.Counters.begin(), J.Counters.end(), [](const Counter& C) { return C.State > 1; }) : false; }
	int LooseBags() const { int N = 0; for (const LootBag& B : J.Bags) N += B.By == -2 && !B.bLoaded; return N; }
	const LootBag* Loose(bool bFree = false) const { const LootBag* B = nullptr; for (const LootBag& Q : J.Bags) if (Q.By == -2 && !Q.bLoaded && Q.Fly <= 0.f) { if (bFree) { bool bT = false; for (const Mate& M : J.Crew) bT |= M.Up() && M.Order == EOrder::TakeBag && M.Target == Q.Id; if (bT) continue; } if (!B || Q.At.Dist(J.CarAt) < B->At.Dist(J.CarAt)) B = &Q; } return B; }
	bool Shelf(float Dt) {
		const Counter* B = nullptr; int Id = 0; for (size_t I = 0; I < J.Counters.size(); ++I) { const Counter& C = J.Counters[I]; if (C.State < 2 && (!B || C.Stand.Dist(Me()) < B->Stand.Dist(Me()))) { B = &C; Id = int(I); } } if (!B || J.Bags.size() >= 8u || int(J.Bags.size()) >= Want + (SafeLeft() ? 0 : 1)) return false; (void)Id;
		Doing = "shop floor"; Work(B->State ? EDo::BagGoods : EDo::Smash, B->Stand, B->At, Dt, 0.4f); return true;
	}
	void Carry(float Dt) {
		const bool bIn = J.W.Inside(Me()); Doing = "carrying"; if (J.CarHere()) { if (Me().Dist(J.CarAt) < 6.f && J.W.Reach(Me(), 1.5f, J.CarAt, 1.5f) > 0.55f && Me().Dist(J.CarAt) > 3.2f) { LookAt(J.CarAt, 1.5f); if (std::fabs(WrapAngle(YawOf(J.CarAt - Me()) - In.Yaw)) < 0.12f) In.Buttons |= BtnThrow; } else if (Work(EDo::LoadBag, J.CarAt + Norm(Me() - J.CarAt) * 1.9f, J.CarAt, Dt, 0.4f)) return; return; }
		const Pt Pile = J.Pile(); if (bIn && Me().Dist(Pile) < 2.2f) { LookAt(Pile, 0.2f); In.Buttons |= BtnThrow; return; } GoTo(Pile, Dt, 0.5f);
	}
	void Hold(float Dt) { // guard the drill or wait for the car, watching the doors
		if (Style != EStyle::Camp && Me().Dist(jobmap::ShopMiddle) < 14.f && J.Me.Health > 30.f && J.Me.Armour > J.T.Armour * 0.6f) { // go and meet them
			const Known* B = nullptr; for (const auto& P : Seen) if (Age - P.second.Last < 6.f && P.second.Z < 1.f && P.second.At.Dist(Me()) < 18.f && (!B || P.second.At.Dist(Me()) < B->At.Dist(Me()))) B = &P.second;
			if (B && J.W.Inside(B->At)) { Doing = "meeting them"; GoTo(J.W.Nearest(B->At), Dt, 2.5f); LookYaw = YawOf(Path.empty() ? B->At - Me() : Path.front() - Me()); LookPitch = 0.f; return; }
			if (J.Phase == EWave::Assault || J.Phase == EWave::Push || J.PoliceAlive() > 0) { const Pt Posts_[] = {{-0.6f, 5.9f}, {2.6f, 6.0f}, {-3.0f, 5.6f}}; const Pt P = J.W.Nearest(Posts_[(int(Age / 25.f) + Level) % 3]); Doing = "holding the shop"; if (GoTo(P, Dt, 0.4f)) { if ((Waited -= Dt) <= 0.f) { Waited = R.In(0.8f, 1.8f); WatchK = R.Below(4); if (Level > 0 && R.Unit() < 0.7f) WatchK = J.Siege.Show(J).Side == 1.f ? 2 : 3 * R.Below(2); } const Pt D[] = {{2.2f, 0.f}, {-1.f, 0.f}, {2.75f, 11.f}, {2.2f, 0.f}}; LookYaw = YawOf(D[WatchK] - Me()); LookPitch = 0.f; if (Level > 0) In.Buttons |= BtnCrouch; } return; } }
		const Pt At = Style == EStyle::Rush || !J.H.bSafeOpened || Style == EStyle::Camp ? (Style == EStyle::Rush || Style == EStyle::NoDrill ? Pt{1.9f, 9.3f} : Pt{-1.98f, 9.88f}) : Pt{1.95f, 9.3f}; Doing = "holding"; const Pt Watch[] = {{-3.15f, 6.7f}, {0.f, 7.85f}, {3.15f, 6.7f}, {2.75f, 11.f}};
		if (GoTo(J.W.Nearest(At), Dt, 0.4f)) { if ((Waited -= Dt) <= 0.f) { Waited = R.In(1.f, 2.2f); WatchK = R.Below(4); } const Pt D = Watch[WatchK]; LookYaw = YawOf(D - Me()); LookPitch = 0.f; if (Level > 0) In.Buttons |= BtnCrouch; }
	}
	int WatchK = 0;

	// ---- without a mask: he looks the shop over as a customer, sometimes where he should not, and goes when he is told to
	void Looks(float Dt) {
		const bool bIn = J.W.Inside(Me()); const Pt Walk[] = {{-0.6f, 2.4f}, {1.6f, 3.6f}, {0.2f, 5.6f}}; if (Step_ == EStep::WalkOut && StepFor > K.React + (bDeaf ? 9.f : 1.2f)) { SentFor = 3.f; bCurious = false; } SentFor -= Dt;
		if (!J.Setup.bVisit && (!J.bOpen || J.Clock > J.Setup.OpenFor - 6.f)) LookAt_ = 9; if (LookAt_ >= 3 && !bIn) { bLooks = false; return; }
		if (SentFor > 0.f && bIn) { Doing = "sent out"; GoTo(jobmap::ShopMiddle, Dt, 0.4f); return; } if (LookAt_ >= 3) { Doing = "leaving the shop"; GoTo(jobmap::FrontOut + Pt{-1.4f, -0.4f}, Dt, 0.3f); return; }
		if (LookAt_ == 2 && bCurious) { Doing = "a look behind"; if (GoTo(Pt{0.f, 8.3f}, Dt, 0.4f) && (LooksFor += Dt) > 2.f) { bCurious = false; LooksFor = 0.f; } return; }
		Doing = "looking round"; if (!GoTo(J.W.Nearest(Walk[LookAt_]), Dt, 0.35f)) return; LookYaw = Face + std::sin(Age * 0.9f) * 0.8f; LookPitch = -0.2f; if (J.Setup.bVisit && LookAt_ == 1 && !bTriedMask) { In.Buttons |= BtnMask; if ((LooksFor += Dt) > 1.6f) { bTriedMask = true; LooksFor = 0.f; } return; } if ((LooksFor += Dt) > 2.5f) { LooksFor = 0.f; ++LookAt_; }
	}

	// ---- the quiet job ----
	void Quietly(float Dt) {
		if (bLooks) { Looks(Dt); return; } if (J.Setup.bVisit) { Doing = "outside again"; return; }
		Hero& M = J.Me; ShoutIn -= Dt; OrderIn -= Dt; const bool bIn = J.W.Inside(Me()); const Pt Safe = ToPt(pawnshop::SafeStand); const bool bLoudly = Style != EStyle::Quiet && Style != EStyle::Mixed, bSide = WayIn > EWayIn::Front;
		if (bLoudly && bSide && bIn && M.bMasked) { Doing = "first shot"; LookAt(jobmap::ShopMiddle + Pt{0.f, 3.f}, 2.6f); if (!bLastFire) In.Buttons |= BtnFire; bLastFire = !bLastFire; return; }
		if (bLoudly && !bSide) { // straight in through the front
			if (!M.bMasked) { Doing = "to the front"; if (GoTo(jobmap::FrontOut, Dt, 0.8f)) In.Buttons |= BtnMask; else if (M.Mask > 0.f) In.Buttons |= BtnMask; return; }
			Doing = "through the front"; if (ShoutIn <= 0.f && bIn) { In.Buttons |= BtnShout; ShoutIn = 5.f; } if (GoTo(jobmap::FrontIn + Pt{0.f, 1.5f}, Dt, 0.4f)) { LookAt(jobmap::ShopMiddle + Pt{0.f, 3.f}, 2.6f); if (!bLastFire) In.Buttons |= BtnFire; bLastFire = !bLastFire; } return; }
		if (WayIn > EWayIn::Back && !bIn && !bWent) { // over the roof or through the cellar
			const bool bSky = WayIn == EWayIn::Skylight; const EDo Do = bSky ? EDo::Skylight : EDo::Grate; const Pt At = bSky ? jobmap::SkyOut : jobmap::GrateOut; if (M.Busy.Do == Do) { In.Buttons |= BtnUse; LookAt(At, 1.f); return; } Doing = bSky ? "to the skylight" : "to the grate"; const Pt Side = J.W.Nearest(At); if (Me().Dist(At) > 1.1f && !GoTo(Side, Dt, 0.3f)) return; LookAt(At, 0.2f);
			if (!M.bMasked) { if (!J.bOpen) In.Buttons |= BtnMask; return; } if (J.Nearby().Do == Do) { In.Buttons |= BtnUse; } else if (Me().Dist(Side) > 0.15f) Move(Norm(Side - Me()), 0.4f); return; }
		if (!M.bMasked) { Doing = "round the back"; if (!GoTo(jobmap::BackOut, Dt, 0.5f)) return; if (J.bOpen || M.Mask > 0.f || true) In.Buttons |= J.bOpen ? 0u : uint32_t(BtnMask); return; }
		const Guard* G = nullptr; bool bUp = false; for (const Guard& Q : J.H.Guards) { if (Q.Up()) { bUp = true; const auto It = Seen.find(Q.Id); if (It != Seen.end() && (!G || Q.At.Dist(Me()) < G->At.Dist(Me()))) G = &Q; } }
		if (G && G->Task == ETask::Chase) { // caught: fight with the fists, or draw when that goes wrong
			LookAt(G->At, 1.4f); Doing = "fist fight"; if (M.Health < 55.f || Level == 0) { if (std::fabs(WrapAngle(YawOf(G->At - Me()) - In.Yaw)) < 0.12f && !bLastFire) In.Buttons |= BtnFire; bLastFire = !bLastFire; return; }
			if (G->WindUp > 0.f && G->WindUp < 0.2f && !G->bAiming) In.Buttons |= BtnAim; else if (G->At.Dist(Me()) < 1.4f && R.Unit() < 0.08f) In.Buttons |= BtnMelee; else if (G->At.Dist(Me()) > 1.3f) Move(Norm(G->At - Me())); return; }
		if (!bIn && !bWent) { // wait until his steps are far away
			Doing = "at the back door"; const JobOffer O = J.Nearby(); if (M.Busy.Do == EDo::PryBack) { In.Buttons |= BtnUse; LookAt(jobmap::BackDoor, 1.f); return; }
			Waited += Dt; if (O.Do == EDo::PryBack && (!G || G->At.Dist(Me()) > 5.f || Waited > 40.f)) { LookAt(jobmap::BackDoor, 1.f); In.Buttons |= BtnUse; return; } if (J.W.bBackOpen) { bWent = true; return; } GoTo(jobmap::BackOut + Pt{0.f, -0.3f}, Dt, 0.25f); LookAt(jobmap::BackDoor, 1.f); return; }
		bWent = true; In.Buttons |= BtnCrouch;
		if (bUp) { // take the watchman from behind, or keep away from his eyes
			if (M.Busy.Do == EDo::Takedown) { In.Buttons |= BtnUse; if (G) LookAt(G->At, 1.3f); Doing = "taking him down"; return; }
			if (G) { const Pt To = Me() - G->At; const float L = Len(To); const Pt N = Norm(To); const float Facing = N.X * G->Face.X + N.Y * G->Face.Y; if (J.Nearby().Do == EDo::Takedown) { In.Buttons |= BtnUse; LookAt(G->At, 1.3f); return; }
				if (Facing > 0.2f && L < 7.f && J.W.Walls(Me(), G->At) == 0) { Doing = "hiding"; for (const auto& C : pawnshop::Cover) if (ToPt(C).Dist(Me()) < 0.4f && L > 1.2f && J.H.Heat() < 0.75f) { LookYaw = YawOf(G->At - Me()); LookPitch = 0.f; return; } Pt B = Me(); float D = 1e9f; for (const auto& C : pawnshop::Cover) { const Pt P = ToPt(C); const float V = P.Dist(Me()) + (P.Dist(G->At) < 1.5f ? 8.f : 0.f); if (V < D) { D = V; B = P; } } GoTo(B, Dt, 0.2f); return; }
				if (Facing > -0.3f || (L > 3.2f && G->At.Dist(jobmap::ClockStand) > 1.2f)) { Doing = "lurking"; Lurk(Dt); return; }
				Doing = "creeping up"; GoTo(L < 4.f ? J.W.Nearest(G->At - G->Face * 0.8f) : G->At, Dt, 0.3f); if (L > 5.f && !J.H.Map.Power[1]) In.Buttons &= ~uint32_t(BtnCrouch); return; }
			Doing = "waiting for him"; Lurk(Dt); return; }
		In.Buttons &= ~uint32_t(BtnCrouch);
		for (const Guard& Q : J.H.Guards) if (!Q.Up() && Q.DownFor > -100.f && M.Ropes > 0) { Doing = "tying him"; Work(EDo::Tie, Q.At, Q.At, Dt, 0.7f); return; }
		if (Step_ == EStep::Watch && StepFor > K.React + 0.7f * float(2 - Level) && !(Level == 0 && bDeaf)) { Doing = "out of the light"; if (Me().Y < 7.2f && GoTo(Pt{-0.6f, 8.2f}, Dt, 0.4f)) {} else if (Me().Y >= 7.2f) In.Buttons |= BtnCrouch; if (M.Bag || Me().Y < 7.2f) return; }
		if (Style == EStyle::Mixed && int(J.Bags.size()) + J.BagsLoaded() > 2 && Level > 0 && !M.Bag && R.Unit() < Dt * 0.05f) { In.Buttons |= BtnFire; return; }
		if (OrderIn <= 0.f && !J.bCrewIn) { OrderIn = 4.f; J.Order(EOrder::Follow, Me()); }
		if (J.ClockDue < 22.f && J.PunchesLeft > 0 && M.bKey) { if (J.AtDial()) J.LeaveDial(); if (!M.Bag) { Doing = "the clock"; Work(EDo::PunchClock, jobmap::ClockStand, jobmap::ClockStand + Pt{0.f, 0.5f}, Dt); return; } }
		if (!J.H.bLineCut && Level > 0 && !M.Bag) { Doing = "phone line"; Work(EDo::CutLine, J.H.LineBox(), J.H.LineBox() + Pt{0.4f, 0.3f}, Dt); return; }
		if (M.Bag) { Carry(Dt); return; }
		const int Loaded = J.BagsLoaded(); if (Loaded >= Want || (Loaded >= 3 && (J.PunchesLeft == 0 && J.ClockDue < 30.f)) || (Loaded >= 3 && Nothing() && LooseBags() == 0)) { Doing = "slipping away"; Work(EDo::EnterCar, J.CarAt + Norm(Me() - J.CarAt) * 1.7f, J.CarAt, Dt, 0.5f); return; }
		if (!J.H.bSafeOpened && Style == EStyle::Quiet && bDialPlan) { Doing = "the dial"; if (J.AtDial()) { Crack(Dt); return; } In.Buttons |= BtnCrouch; Work(EDo::Dial, Safe, Safe + Pt{0.f, 0.5f}, Dt, 0.25f); return; }
		if (!J.H.bSafeOpened && J.Bit.State == EDrill::None) { Doing = "drill"; Work(EDo::PlaceDrill, Safe, Safe + Pt{0.f, 0.5f}, Dt); if (J.Nearby().Do == EDo::Dial) In.Buttons &= ~uint32_t(BtnUse); return; }
		if (J.H.bSafeOpened && SafeLeft()) { Doing = "emptying the safe"; Work(EDo::TakeSafe, Safe, Safe + Pt{0.f, 0.5f}, Dt); return; }
		if (LooseBags() > 0) { if (OrderIn <= 0.f && J.bCrewIn) { OrderIn = 2.f; if (const LootBag* B = Loose()) J.Order(EOrder::TakeBag, B->At); } if (const LootBag* B = Loose(true)) { Work(EDo::PickBag, B->At, B->At, Dt, 1.f); return; } }
		if (Shelf(Dt)) { In.Buttons |= M.Busy.Do == EDo::None ? 0u : uint32_t(BtnUse); return; } Doing = "waiting"; GoTo(Pt{-0.8f, 8.f}, Dt, 0.5f);
	}
	void Lurk(float Dt) { // out of sight of the doors, near the clock he has to punch
		if (LurkAt.X > 90.f) { float Low = 1e9f; for (const auto& C : pawnshop::Cover) { const Pt P = ToPt(C); if (P.Y < 8.1f || !J.W.Free(P)) continue; const float V = std::fabs(P.Dist(jobmap::ClockStand) - 2.f) + (J.W.Sees(Pt{0.f, 7.6f}, 1.6f, P, 1.f) ? 3.f : 0.f) + (J.W.Sees(Pt{3.15f, 6.4f}, 1.6f, P, 1.f) ? 3.f : 0.f) + R.In(0.f, 0.6f); if (V < Low) { Low = V; LurkAt = P; } } }
		if (GoTo(LurkAt, Dt, 0.2f)) { LookYaw = YawOf(jobmap::ClockStand + Pt{0.f, -1.5f} - Me()); LookPitch = 0.f; }
	}
	Pt LurkAt{99.f, 0.f};
	void Crack(float Dt) { // by ear, as a player does
		LookAt(ToPt(pawnshop::SafeStand) + Pt{0.f, 0.5f}, 1.f); if ((NotchIn -= Dt) > 0.f) return; const int Dir = J.H.Safe.Progress() % 2 == 0 ? 1 : -1; const SafeLock::EEvent E = J.Dial(Dir); NotchIn = J.H.Whisper() > 0.f ? 0.34f : 0.2f;
		if (E == SafeLock::EEvent::Gate) { NotchIn = 0.35f; if (R.Unit() < 0.15f - 0.05f * float(Level)) return; if (J.H.Safe.Progress() == 2) J.Handle(); else J.Dial(-Dir); }
	}
};

} // namespace nr
