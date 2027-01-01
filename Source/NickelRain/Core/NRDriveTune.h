// Night Deposit core: every number of the streets and the hunt that balance depends on, for easy, normal and hard. BOTS sets them from what the test drivers do.
#pragma once
#include "NRHeist.h"

namespace nr {

struct DriveTune {
	int Traffic = 12, People = 24, Beat = 2, FirstCars = 2, GateHeat = 2, Squads = 3; // GateHeat: the garage opens at this heat or less. Squads: police cars after you at the same time
	float CrewPause[3] = {1.5f, 0.75f, 0.5f}; // one, two or three partners in the car: so many times longer between two shots from its windows
	float CrewHurt = 0.15f, CrewHits = 0.42f; // what one hit of theirs takes from a police car, and how often they hit from close by
	float HurtAt = 5.f; // m/s: a slower bumper throws an officer down but is no attack on him
	float Pace = 1.f, Room = 4.f, BoxNear = 9.f, Dispatch = 6.f, Sight = 50.f, Ram = 1.f, AimTell = 0.7f, HitChance = 0.34f, CarHurt = 1.f, LoseAfter = 15.f, OutBefore = 5.f, ForceOut = 8.f, Away = 90.f, ShutAfter = 8.f, BlockEvery = 38.f, Corner = 7.3f, React = 0.35f, Shock = 1.1f, Slips = 0.25f, Top = 20.5f;
	static DriveTune For(EHardness H) {
		DriveTune T;
		if (H == EHardness::Easy) { T.Pace = 0.9f; T.Dispatch = 9.f; T.Sight = 42.f; T.Ram = 0.6f; T.AimTell = 1.f; T.HitChance = 0.22f; T.CarHurt = 0.7f; T.LoseAfter = 13.f; T.Away = 70.f; T.OutBefore = 3.f; T.ForceOut = 10.f; T.Squads = 2; T.Room = 5.f; T.BlockEvery = 60.f; T.Corner = 6.8f; T.React = 0.5f; T.Shock = 1.6f; T.Slips = 0.35f; T.Top = 18.5f; T.FirstCars = 1; }
		if (H == EHardness::Hard) { T.Pace = 1.06f; T.Dispatch = 4.f; T.Sight = 60.f; T.Ram = 1.35f; T.AimTell = 0.55f; T.HitChance = 0.42f; T.CarHurt = 1.25f; T.LoseAfter = 17.f; T.Away = 110.f; T.GateHeat = 1; T.OutBefore = 6.f; T.ForceOut = 6.5f; T.Room = 3.5f; T.BlockEvery = 26.f; T.Corner = 8.2f; T.React = 0.22f; T.Shock = 0.7f; T.Slips = 0.12f; T.Top = 23.5f; }
		return T;
	}
};

} // namespace nr
