// Night Deposit core: every number of the pawnshop job that balance depends on, for easy, normal and hard. BOTS sets them from what the test players do.
#pragma once
#include "NRHeist.h"
#include "NRGuns.h"

namespace nr {

struct JobTune {
	// player
	MoveTune Move;                          // speeds, weight, slide, climb, lean: NRGuns.h
	float Walk = 3.3f, Sneak = 1.65f, Sprint = 5.6f, AimWalk = 2.0f, Crawl = 0.7f;
	float Health = 100.f, Armour = 60.f, ArmourWait = 3.f, ArmourFill = 30.f, HealTo = 40.f, HealRate = 3.f, HealWait = 7.f;
	float DownTime = 30.f, ReviveTime = 4.f, ReviveHealth = 60.f; int DownsAllowed = 3;
	float MaskTime = 1.2f, MeleeDamage = 55.f, Shout = 12.f, TieTime = 1.5f; int Ropes = 6;
	float BagSpeed[5] = {1.f, 0.85f, 0.60f, 0.85f, 0.80f}; float ThrowFar = 6.f;
	float SpreadFall = 0.11f, RecoilFall = 7.f;
	// getting in
	float PryTime = 3.5f, SkylightTime = 6.f, GrateTime = 4.f, FrontTime = 2.4f, CrankTime = 9.f, CounterExtra = 7.f;
	float StreetNotice[2] = {3.f, 6.f};
	// watchman's clock
	float ClockEvery = 90.f, ClockWarn = 20.f, ClockAlarm = 20.f, ClockWork = 6.f; int CrewPunches = 3;
	// safe, bags, pay
	float DrillPlace = 4.f, DrillTime = 240.f, FixTime = 5.f; int Jams = 2;
	float SmashTime = 0.6f, BagTime = 2.f, LoadReach = 3.2f; int BagsNeeded = 3;
	int BagPay[5] = {0, 900, 1300, 380, 280}; float PayScale = 1.f, NoPage = 0.5f, WavePay = 0.05f, WavePayMost = 0.2f, CivPenalty = 0.25f, LeftPenalty = 0.1f;
	// car
	float CarAfter = 75.f, CarWait = 8.f, CallAt = 0.5f; // CallAt: how far the drill is when Augie calls
	// police clock
	float Patrolmen = 25.f, SquadCars = 55.f, LineCutDelay = 30.f, FirstWave = 85.f, Warning = 8.f, Assault = 70.f, Pause = 22.f, HostagePause = 6.f; int HostagesCount = 4;
	int MaxAlive = 9, WaveBase = 8, WaveStep = 3, LateStep = 1; // men in wave N = WaveBase + WaveStep * (N - 1) up to wave 4, then LateStep
	float SpawnGap = 3.2f, CopDamage = 1.f, CopError = 1.f, CopHealth = 1.f, CopReact = 1.f;
	float NerveBreaks = 0.75f, NerveLeast = 30.f, NervePause = 8.f, NerveCiv = 0.25f; // share of the wave that must fall, the earliest moment, the longer pause
	int Specials = 1; float LinemanAfter = 20.f, LinemanUntil = 0.85f;                   // specialists at once, one more from wave 4
	float Push = 60.f, PushLull = 10.f, PushGap = 0.85f; int PushMore = 2, PushMost = 13;
	float Stagger = 40.f, StaggerFor = 0.5f, SteadyFor = 1.2f, ThrowTime = 1.2f;
	float PhoneAfter = 3.f, PhoneFirst = 65.f, TradeTime = 1.f, TradePause = 15.f, PauseMost = 70.f; int TradesEach = 2; // the captain telephones
	float TakenWait = 20.f, TakenAlone = 10.f;                                          // the player under arrest: earliest trade, and how long with nobody to trade
	float AmmoShare = 0.1f, AmmoLow = 0.25f, AmmoReach = 1.2f, Courage = 15.f, CourageNear = 6.f, CourageEvery = 2.f;
	float TellLeast = 0.35f, FarHit = 1.f, BreachTime = 2.6f, GasEvery = 16.f, GasRadius = 2.6f, GasTime = 11.f, GasHurt = 5.f, CampRadius = 3.f, CampTime = 22.f, PowerCutTime = 6.f;
	float ShareDelay = 0.8f, VoiceFar = 16.f, Forget = 14.f, PressAfter = 3.f, GiveUpHealth = 0.35f;
	int LiveShooters = 4;                                       // how many may fire at the player in the same moment
	// crew
	float MateHealth = 130.f, MateArmour = 60.f, MateReact = 0.55f, MateError = 0.065f, MateDamage = 0.5f, MateBurst = 1.2f, MateTaken = 0.55f, MateDownTime = 45.f; int MateDowns = 4;
	// people
	float CivStay[2] = {20.f, 40.f}; int CivInside = 3, CivStreet = 4; float DoorWait = 4.f, GuestTime = 25.f; // closing time: how long he may stand in the door, and how long somebody inside without a mask is only a late customer

	static JobTune For(EHardness H) {
		JobTune T;
		if (H == EHardness::Easy) { T.DrillTime = 180.f; T.CopDamage = 0.65f; T.MaxAlive = 6; T.WaveBase = 7; T.WaveStep = 3; T.CopError = 1.1f; T.CopReact = 1.2f; T.LiveShooters = 3; T.PayScale = 0.7f; T.CivInside = 2; T.CivStreet = 3; T.SpawnGap = 3.4f; }
		if (H == EHardness::Hard) { T.DrillTime = 290.f; T.Jams = 3; T.CopDamage = 1.35f; T.MaxAlive = 13; T.WaveBase = 10; T.WaveStep = 4; T.CopError = 0.85f; T.CopReact = 0.85f; T.LiveShooters = 6; T.PayScale = 1.5f; T.CivInside = 4; T.CivStreet = 5; T.SpawnGap = 2.4f; T.Specials = 2; }
		return T;
	}
};

} // namespace nr
