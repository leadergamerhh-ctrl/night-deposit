// A thief that plays the whole pawnshop job with only what a player could see or hear.
#pragma once
#include "NRHeist.h"

namespace nr {

struct Plan {
	EWay Way = EWay::BackDoor;
	std::vector<EGadget> Bag;
	bool bCutLine = false, bLightsOut = false, bTakedown = false;
	bool bReckless = false; // walks upright, never waits: a first-time player
	float Skill = 0.8f;     // 0..1: reaction time and care
};

class Bot {
public:
	Bot(Heist& InH, Plan InP, uint32_t Seed) : H(InH), P(std::move(InP)), R(Seed + 77u) { H.ChooseWay(P.Way); bNeedLine = P.bCutLine; bNeedDark = P.bLightsOut; }
	const char* Doing = "waiting outside";

	void Tick(float Dt) {
		if (H.Stage == EStage::Outside) { Outside(Dt); return; }
		if (H.Stage != EStage::Inside) return;
		Age += Dt;
		if ((ThinkIn -= Dt) <= 0.f) { ThinkIn = 0.15f + 0.25f * (1.f - P.Skill); Perceive(); Decide(); }
		Act(Dt);
	}

private:
	Heist& H; Plan P; Dice R;
	bool bNeedLine = false, bNeedDark = false, bHide = false, bFlee = false, bFight = false;
	float ThinkIn = 0.f, Age = 0.f, Waited = 0.f, HideFor = 0.f, NotchIn = 0.f, Block = 0.f, Bored = 0.f;
	Pt Goal, PathTo{99.f, 99.f}; std::vector<Pt> Path;
	int LureId = 0;
	struct Known { Pt At, Face; ETask Task = ETask::Patrol; float Age = 99.f; float Wind = 0.f; bool bPolice = false; };
	std::map<int, Known> Guards;

	static constexpr float NearlySafe = 3.2f;

	void Perceive() {
		for (const Guard& G : H.Guards) {
			Known& K = Guards[G.Id]; K.Age += ThinkIn;
			const float D = G.At.Dist(H.Wren.At);
			const bool bSee = H.Map.Sees(H.Wren.At, H.Wren.bCrouched ? 1.0f : 1.62f, G.At, 1.5f);
			const bool bHear = G.Up() && D < 7.5f / (1.f + 0.35f * float(H.Map.Walls(H.Wren.At, G.At)));
			if (bSee || bHear) K = Known{G.At, G.Face, G.Task, 0.f, G.WindUp, G.bPolice};
		}
	}
	bool Knows(const Known& K) const { return K.Age < 4.f && K.Task != ETask::Down; }
	bool Exposed(Pt At, bool bCrouched) const {
		if (bCrouched && Heist::CoverAt(At) >= 0) { for (const auto& Q : Guards) if (Knows(Q.second) && Q.second.At.Dist(At) < 1.1f) return true; return false; } // would a guard I know about notice me there?
		for (const auto& Q : Guards) {
			const Known& K = Q.second; if (!Knows(K)) continue;
			const Pt D = At - K.At; const float L = Len(D); if (L > 9.f) continue;
			const Pt N = Norm(D); const float Facing = N.X * K.Face.X + N.Y * K.Face.Y;
			if (L < 1.3f) return true;
			if (Facing > 0.35f && H.Map.Sees(K.At, 1.62f, At, bCrouched ? 0.98f : 1.6f)) return true;
		}
		return false;
	}
	// How far he has to walk to reach me: a man behind a wall is no danger until he comes round to the door.
	float Closest() const {
		float D = 99.f;
		for (const auto& Q : Guards) if (Knows(Q.second)) { const float Straight = Q.second.At.Dist(H.Wren.At); if (Straight < D) D = std::min(D, std::max(Straight, Room::Length(Q.second.At, H.Map.Path(Q.second.At, H.Wren.At)))); }
		return D;
	}
	int Slot(EGadget G) const { for (size_t K = 0; K < H.Wren.Bag.size(); ++K) if (H.Wren.Bag[K] == G) return int(K); return -1; }

	void Outside(float Dt) {
		Waited += Dt;
		// The window and the keyhole give a view of the floor; go when the watchman is somewhere else.
		float D = 99.f; for (const Guard& G : H.Guards) D = std::min(D, G.At.Dist(H.Wren.At) + 1.2f * float(H.Map.Walls(G.At, H.Wren.At)));
		const float Want = P.bReckless ? 2.f : 6.f;
		// Through the back door, go once he has left the back rooms; from the front, once he has gone into them.
		if (!P.bReckless) for (const Guard& G : H.Guards) if (P.Way == EWay::BackDoor ? G.At.Y > 5.8f : G.At.Y < 7.2f || G.At.X < 0.5f) D = 0.f;
		if (H.Wren.Busy == EAct::None && (D > Want || Waited > 75.f) && Waited > 1.f) H.Use();
		else if (H.Wren.Busy != EAct::None && D < 2.5f && !P.bReckless && Waited < 90.f) H.Cancel();
	}

	Pt Exit() const { return ToPt(pawnshop::Ways[int(P.Way)].Inside); }
	void Decide() {
		const bool bChased = [&] { for (const Guard& G : H.Guards) if (G.Task == ETask::Chase && G.Unseen < 2.f) return true; return false; }();
		bFlee = bChased || (H.bPoliceCalled && H.PoliceIn < 9.f && H.PoliceIn > 0.f);
		if (H.bPoliceCalled && H.PoliceIn <= 0.f) bFlee = true;
		bFight = false;
		if (bChased) for (const auto& Q : Guards) if (Knows(Q.second) && Q.second.Task == ETask::Chase && Q.second.At.Dist(H.Wren.At) < 1.8f) bFight = true;
		if (bFlee) { bHide = false; Goal = Exit(); Doing = "running for it"; UseWhenChased(); return; }
		if (P.bReckless) { PickGoal(); return; }
		const float C = Closest();
		const bool bDanger = Exposed(H.Wren.At, true) || (C < (H.AtSafe() ? 5.2f : NearlySafe) && !bStalking() && Heist::CoverAt(H.Wren.At) < 0);
		if (bHide) {
			HideFor += ThinkIn;
			const bool bSafeHere = !Exposed(H.Wren.At, true);
			if ((C > NearlySafe + 1.f || HideFor > 14.f) && bSafeHere) { bHide = false; Bored += HideFor; }
			else if (!bSafeHere && H.Wren.At.Dist(Goal) < 0.4f) Goal = Shelter();
		} else if (bDanger) {
			if (!Distract()) { bHide = true; HideFor = 0.f; Goal = Shelter(); Doing = "hiding"; }
		}
		if (!bHide) PickGoal();
		// Never walk into a room he is standing in: wait behind something until he has moved on.
		if (!bHide && !bStalking() && Goal.Dist(H.Wren.At) > 1.f)
			for (const auto& Q : Guards) if (Knows(Q.second) && Q.second.At.Dist(Goal) < 3.f && H.Map.Walls(Q.second.At, Goal) == 0 && Patience < 60.f) { Goal = Shelter(); Doing = "letting him pass"; Patience += ThinkIn; break; }
	}
	float Patience = 0.f;
	bool bStalking() const {
		if (!P.bTakedown) return false;
		for (const auto& Q : Guards) if (Knows(Q.second) && Q.second.Task == ETask::Patrol) { const Pt D = Norm(H.Wren.At - Q.second.At); if (D.X * Q.second.Face.X + D.Y * Q.second.Face.Y < 0.2f && Q.second.At.Dist(H.Wren.At) < 3.f) return true; }
		return false;
	}
	void PickGoal() {
		if (bStalking()) { Known Best; float D = 99.f; for (const auto& Q : Guards) if (Knows(Q.second) && Q.second.At.Dist(H.Wren.At) < D) { D = Q.second.At.Dist(H.Wren.At); Best = Q.second; } Goal = Best.At - Best.Face * 0.7f; Doing = "creeping up behind him"; return; }
		if (bNeedLine && !H.bLineCut) { Goal = H.LineBox(); Doing = "going for the phone line"; return; }
		if (bNeedDark && H.Map.Power[1]) { Goal = ToPt(pawnshop::FuseStand); Doing = "going for the fuse box"; return; }
		if (!H.bSafeOpened) { Goal = ToPt(pawnshop::SafeStand); Doing = H.AtSafe() ? "cracking the safe" : "crossing to the safe"; LayTrap(); LayGas(); return; }
		for (size_t K = 0; K < H.Taken.size(); ++K) if (pawnshop::Loot[K].bInSafe && !H.Taken[K]) { Goal = ToPt(pawnshop::SafeStand); Doing = "emptying the safe"; return; }
		Goal = Exit(); Doing = "slipping away";
	}
	void LayTrap() { // guard the way behind me while the door is still open
		if (Slot(EGadget::SpringTrap) < 0) return;
		const Pt Way1{-0.9f, 7.85f}, Way2{-3.1f, 7.6f};
		const Pt Spot = H.Wren.At.Dist(Way1) < 1.4f ? Way1 : Way2;
		if (H.Wren.At.X > -0.4f || H.Wren.At.Y < 7.2f || H.Wren.At.Dist(Spot) > 1.4f) return;
		const int Trap = Slot(EGadget::SpringTrap);
		if (Trap >= 0 && !(Laid && Spot.Dist(LaidAt) < 0.5f)) { if (H.PlaceGadget(size_t(Trap), Spot)) { Laid = true; LaidAt = Spot; } }
	}
	void LayGas() { // on this side of the door I am about to close behind me, so the gas stays out of the office
		if (Slot(EGadget::Tripwire) < 0 || Slot(EGadget::SleepGas) < 0) return;
		for (const Pt Spot : {Pt{0.75f, 7.85f}, Pt{-3.1f, 5.95f}}) if (H.Wren.At.Dist(Spot) < 0.35f) {
			const int Id = H.PlaceGadget(size_t(Slot(EGadget::SleepGas)), H.Wren.At);
			if (Id) H.PlaceGadget(size_t(Slot(EGadget::Tripwire)), Spot, Id);
		}
	}
	bool Laid = false; Pt LaidAt;
	bool Distract() {
		if (H.Clock < NextTrick) return false;
		for (EGadget G : {EGadget::Decoy, EGadget::NoiseMaker}) {
			const int S = Slot(G); if (S < 0) continue;
			for (const Pt Off : {Pt{4.5f, -1.f}, Pt{3.f, -4.f}, Pt{-4.f, -3.f}, Pt{2.5f, 1.f}}) {
				const Pt At = H.Map.Nearest(H.Wren.At + Off);
				if (At.Dist(H.Wren.At) < 3.f) continue;
				const int Id = H.PlaceGadget(size_t(S), At);
				if (Id) { H.TriggerGadget(Id); NextTrick = H.Clock + 8.f; Doing = "sending him the wrong way"; return true; }
			}
		}
		return false;
	}
	float NextTrick = 0.f;
	void UseWhenChased() {
		if (H.Clock < NextTrick) return;
		const int S = Slot(EGadget::Smoke); if (S < 0) return;
		const int Id = H.PlaceGadget(size_t(S), H.Map.Nearest(H.Wren.At)); if (Id) { H.TriggerGadget(Id); NextTrick = H.Clock + 6.f; }
	}
	Pt Shelter() const { // nearest corner no known guard can look into
		Pt Best = H.Wren.At; float Low = 1e9f;
		auto Try = [&](Pt C, float Extra) {
			float V = C.Dist(H.Wren.At) + Extra + (Exposed(C, true) ? 8.f : 0.f);
			for (const auto& Q : Guards) if (Knows(Q.second)) V += std::max(0.f, 3.f - Q.second.At.Dist(C)) * 1.5f;
			if (V < Low) { Low = V; Best = C; }
		};
		for (const auto& C : pawnshop::Cover) Try(ToPt(C), -2.5f + 1.5f * float(H.Map.Walls(H.Wren.At, ToPt(C))));
		Try(H.Wren.At, 0.3f);
		return Best;
	}

	void Act(float Dt) {
		Thief& W = H.Wren;
		if (bFight) { Fight(Dt); return; }
		H.SetBlock(false);
		if (W.Busy != EAct::None) return;
		const Offer O = H.Nearby();
		const bool bAt = W.At.Dist(Goal) < 0.35f;
		if (O.Act == EAct::Takedown && P.bTakedown) { H.Start(O); return; }
		if (bFlee) {
			if (O.Act == EAct::Leave || O.Act == EAct::StreetDoor) { H.Start(O); return; }
			Go(Goal, Dt, false, true); return;
		}
		if (bHide) { W.bCrouched = true; Go(Goal, Dt, true, false); return; }
		if (H.AtSafe() && !H.bSafeOpened && W.At.Dist(ToPt(pawnshop::SafeStand)) < 0.5f && Goal.Dist(ToPt(pawnshop::SafeStand)) < 0.1f) { W.bCrouched = true; Crack(Dt); return; }
		if (bAt) {
			if (O.Act == EAct::Loot || O.Act == EAct::Leave || (O.Act == EAct::Lever && bNeedDark) || (O.Act == EAct::CutLine && bNeedLine)) { H.Start(O); if (O.Act == EAct::Lever) bNeedDark = false; if (O.Act == EAct::CutLine) bNeedLine = false; return; }
		}
		// Look before stepping out: wait when the next stretch is watched.
		if (!P.bReckless && !Path.empty() && Exposed(W.At + Norm(Path.front() - W.At) * 0.7f, true) && !bStalking() && Pause < 6.f) { Pause += Dt; W.bCrouched = true; H.Move(Pt{}, Dt); return; }
		Pause = std::max(0.f, Pause - 0.5f * Dt);
		Go(Goal, Dt, !P.bReckless, false);
	}
	float Pause = 0.f;
	void Go(Pt To, float Dt, bool bCrouch, bool bRun) {
		Thief& W = H.Wren;
		if (W.At.Dist(To) < 0.12f) { H.Move(Pt{}, Dt); return; }
		if (PathTo.Dist(To) > 0.2f || Path.empty() || (RePath -= Dt) < 0.f) { Path = H.Map.Path(W.At, To); PathTo = To; RePath = 1.5f; }
		while (Path.size() > 1 && W.At.Dist(Path.front()) < 0.04f) Path.erase(Path.begin());
		if (Path.empty()) { H.Move(Pt{}, Dt); return; }
		for (size_t K = 0; K < H.Map.Doors.size(); ++K) {
			const Door& D = H.Map.Doors[K];
			if (!D.bOpen && D.At.Dist(W.At) < 1.f && Room::Crosses(D, W.At, W.At + Norm(Path.front() - W.At) * 1.2f)) { H.Start({EAct::OpenDoor, int(K), 0.f}); Opened = int(K); OpenedSide = D.bAlongY ? W.At.X - D.At.X : W.At.Y - D.At.Y; return; }
			const float Side = D.bAlongY ? W.At.X - D.At.X : W.At.Y - D.At.Y;
			if (D.bOpen && Opened == int(K) && !bRun && !P.bReckless && Side * OpenedSide < 0.f && std::fabs(Side) > 0.45f) { if (D.bLeftByThief) H.Start({EAct::OpenDoor, int(K), 0.f}); Opened = -1; return; }
		}
		W.bCrouched = bCrouch && !bRun; W.Face = Norm(Path.front() - W.At);
		const float Step = std::min(1.f, W.At.Dist(Path.front()) / (Dt * (W.bCrouched ? Heist::SneakSpeed : bRun ? Heist::SprintSpeed : Heist::WalkSpeed)));
		H.Move(Norm(Path.front() - W.At) * Step, Dt, bRun);
	}
	float RePath = 0.f, OpenedSide = 0.f;
	int Opened = -1;

	// Turns the dial by ear: slow when the whisper grows, the way a player does.
	void Crack(float Dt) {
		if (H.Wren.Speed > 0.f) H.Move(Pt{}, Dt);
		if ((NotchIn -= Dt) > 0.f) return;
		const int Dir = H.Safe.Progress() % 2 == 0 ? 1 : -1;
		if (LastProgress != H.Safe.Progress()) LastProgress = H.Safe.Progress();
		const SafeLock::EEvent E = H.Turn(Dir);
		const float Near = H.Whisper();
		NotchIn = Near > 0.f ? 0.16f : 0.07f;
		if (E == SafeLock::EEvent::Gate) {
			NotchIn = 0.35f;
			if (R.Unit() < 0.12f * (1.f - P.Skill)) return; // missed it
			if (H.Safe.Progress() == 2) H.PullHandle(); else H.Turn(-Dir);
		}
	}
	int LastProgress = 0;

	float SwingError = 0.f;
	void Fight(float Dt) {
		Thief& W = H.Wren; const Guard* G = nullptr;
		for (const Guard& Q : H.Guards) if (Q.Up() && Q.Task == ETask::Chase && (!G || Q.At.Dist(W.At) < G->At.Dist(W.At))) G = &Q;
		if (!G) return;
		W.Face = Norm(G->At - W.At); Doing = "fighting";
		H.Move(Pt{}, Dt);
		if (W.Health <= 2 && W.Bullets > 0 && W.Recover <= 0.f && R.Unit() < 0.05f) { H.Shoot(); return; }
		if (G->WindUp <= 0.f) SwingError = (R.Unit() - 0.5f) * (0.62f - 0.4f * P.Skill); // decided once per swing, like a person
		if (G->WindUp > 0.f && !G->bAiming) { // a human reads the swing late
			if (G->WindUp < 0.16f + SwingError) H.SetBlock(true);
			return;
		}
		H.SetBlock(false);
		if (G->At.Dist(W.At) < 1.45f && R.Unit() < 0.12f * (0.4f + P.Skill)) H.Punch();
		else if (G->At.Dist(W.At) > 1.4f) H.Move(Norm(G->At - W.At), Dt);
	}
};

} // namespace nr
