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
	float DownTime = 30.f, ReviveTime = 3.6f, ReviveHealth = 60.f; int DownsAllowed = 3;
	float MaskTime = 1.2f, MeleeDamage = 55.f, Shout = 12.f, TieTime = 1.5f; int Ropes = 6;
	float BagSpeed[5] = {1.f, 0.85f, 0.60f, 0.85f, 0.80f}; float ThrowFar = 6.f;
	float SpreadFall = 0.11f, RecoilFall = 7.f;
	// getting in
	float PryTime = 3.5f, SkylightTime = 6.f, GrateTime = 4.f, FrontTime = 2.4f, CrankTime = 7.f, CounterExtra = 7.f;
	float StreetNotice[2] = {3.f, 6.f};
	// watchman's clock
	float ClockEvery = 90.f, ClockWarn = 20.f, ClockAlarm = 20.f, ClockWork = 6.f; int CrewPunches = 3;
	// safe, bags, pay
	float DrillPlace = 4.f, DrillTime = 240.f, SafePlate = 1.06f, FixTime = 5.f; int Jams = 2; // SafePlate: so many times longer when the shop has put a plate on the safe
	float SmashTime = 0.6f, BagTime = 2.f, LoadReach = 3.2f; int BagsNeeded = 3;
	int BagPay[5] = {0, 900, 1300, 380, 280}; float PayScale = 1.f, NoPage = 0.5f, WavePay = 1000.f, WavePayMost = 3.f, QuietPay = 1000.f, CivPenalty = 0.25f, LeftPenalty = 0.1f; float LateEach = 12.f; // QuietPay: what silence is worth, times PayScale, for a job nobody heard from the first step to the garage, with the page. WavePay: danger money in dollars, times PayScale, for every wave he has beaten back, for at most WavePayMost of them. LateEach: for every wave he has beaten back the second police car comes so many seconds later on the way home
	// car
	float CarAfter = 100.f, CarWait = 8.f, CallAt = 0.5f; // CallAt: how far the drill is when Augie calls
	// police clock
	// SquadCars has to lie well before FirstWave: once the wave is called no police car comes any more
	float Patrolmen = 16.f, SquadCars = 35.f, LineCutDelay = 16.f, FirstWave = 41.f, Warning = 8.f, Assault = 50.f, Pause = 17.5f, HostagePause = 2.f; int HostagesCount = 4;
	int MaxAlive = 15, WaveBase = 15, WaveStep = 1, LateStep = 1; // men in wave N = WaveBase + WaveStep * (N - 1) up to wave 4, then LateStep
	int FirstExtra = 11;                    // so many plain men more in the first wave only: it must catch whoever only grabs and runs. After it the specialists make the waves harder
	float SpawnGap = 1.9f, WaveGap = 5.f, FirstGap = 3.4f, CopDamage = 1.38f, CopError = 1.f, CopHealth = 0.85f, CopReact = 1.f;
	float NerveBreaks = 0.8f, NerveLeast = 14.f, NerveCiv = 0.25f; // share of the wave that must fall, and the earliest moment
	int Specials = 1; float LinemanAfter = 10.f, LinemanUntil = 0.85f;                   // specialists at once, one more from wave 4
	int GasWave = 2; bool bPushNoPage = false; float PushDrill = 0.92f, Push = 60.f, PushLull = 10.f, PushGap = 2.2f; int PushMore = 1, PushMost = 16;
	float Stagger = 40.f, StaggerFor = 0.5f, SteadyFor = 1.2f, ThrowTime = 1.2f;
	float PhoneAfter = 3.f, PhoneFirst = 40.f, TradeTime = 1.f, TradePause = 10.f, PauseMost = 60.f; int TradesEach = 2; // the captain telephones
	float TakenWait = 20.f, TakenAlone = 10.f;                                          // the player under arrest: earliest trade, and how long with nobody to trade
	float AmmoShare = 0.1f, AmmoLow = 0.25f, AmmoReach = 1.2f, Courage = 15.f, CourageNear = 6.f, CourageEvery = 2.f;
	float TellLeast = 0.35f, FarHit = 1.f, BreachTime = 2.6f, GasEvery = 16.f, GasRadius = 2.6f, GasTime = 11.f, GasHurt = 5.f, CampRadius = 3.f, CampTime = 4.f, CampLost = 40.f, GasKnows = 10.f, GasFar = 15.f, PowerCutTime = 6.f;
	float LoudHead = 30.f; /* who comes through the front has surprised them: so much later comes the first wave once his drill runs */ float WaveFirst = 0.72f, WaveRise = 0.14f, WaveFaster = 1.5f, MarkIn = 1.4f, MarkWaits = 6.f, BeatComes = 5.f, PushCar = 15.f;      // WaveFirst, WaveRise: how good they are in the first wave, and so much better each wave after it, up to the fourth, in aim and damage. WaveFaster: so many seconds less between two arrivals with every wave after the second. MarkIn: the marksman needs so long to settle. MarkWaits: so long he waits for somebody to show himself before he shoots through the window. PushCar: the last push may begin when the car is so many seconds away
	float ShareDelay = 0.8f, VoiceFar = 16.f, Forget = 14.f, PressAfter = 3.f, GiveUpHealth = 0.35f;
	float UpBreath = 2.5f, DownBreath = 3.f, DownNear = 16.f;                     // when one of the crew falls, the policemen round him do not fire for so long
	float LastWait = 2.6f, LastBreath = 3.f;                    // all four on the ground: so long until one of them, once in a job, gets up again by himself, and so long the policemen near him hold their fire
	int LiveShooters = 4;                                       // how many may fire at the player in the same moment
	// crew
	float MateHealth = 135.f, MateArmour = 60.f, MateReact = 0.55f, MateError = 0.065f, MateDamage = 0.43f, MateBurst = 1.2f, MateTaken = 0.55f, MateDownTime = 45.f; int MateDowns = 4;
	// people
	float CivStay[2] = {20.f, 40.f}; int CivInside = 3, CivStreet = 4; float DoorWait = 4.f, GuestTime = 25.f; // closing time: how long he may stand in the door, and how long somebody inside without a mask is only a late customer

	static JobTune For(EHardness H) {
		JobTune T;
		if (H == EHardness::Easy) { T.bPushNoPage = true; T.PushMore = 3; T.PushGap = 1.8f; T.PushDrill = 0.93f; T.DrillTime = 180.f; T.LoudHead = 0.f; T.CarAfter = 86.f; T.CopDamage = 1.27f; T.CopHealth = 1.f; T.FirstWave = 46.f; T.MaxAlive = 14; T.WaveBase = 14; T.FirstExtra = 6; T.MateHealth = 116.f; T.CopError = 1.1f; T.CopReact = 1.2f; T.LiveShooters = 3; T.PayScale = 0.7f; T.CivInside = 2; T.CivStreet = 3; T.SpawnGap = 2.2f; }
		if (H == EHardness::Hard) { T.DrillTime = 250.f; T.LoudHead = 6.f; T.Jams = 3; T.WaveBase = 14; T.CarAfter = 108.f; T.CopDamage = 0.91f; T.CopHealth = 1.f; T.FirstExtra = 14; T.CopError = 0.85f; T.CopReact = 0.85f; T.LiveShooters = 6; T.PayScale = 1.5f; T.NoPage = 0.4f; T.CivInside = 4; T.CivStreet = 5; T.SpawnGap = 2.f; T.Specials = 2; T.MateDamage = 0.52f; T.Assault = 55.f; T.FirstWave = 44.f; T.LastWait = 0.f; T.Pause = 17.f; T.WaveFirst = 0.7f; T.WaveRise = 0.14f; }
		return T;
	}
	// ---- the police grow with him (phase 4, step 2) ----
	// Easy, normal and hard above are made for a man with a long gun and a revolver. Who has less meets easier policemen, who has more meets better ones; his name adds a little. Each thing he buys is worth more than what it brings against him; a better drill, quiet soles and ropes bring nothing against him.
	// Begin: how hard they hit a man with the revolver alone, times CopDamage. Full: so many times as hard again at Force 1 (everything there is comes to 0.77). Name: for each rank above the first
	static constexpr float Begin[3] = {0.80f, 1.02f, 0.92f}, Full[3] = {1.85f, 2.15f, 2.7f}, Name = 0.005f;
	static constexpr float TrickForce[8] = {0.f, 0.10f, 0.06f, 0.01f, 0.01f, 0.f, 0.03f, 0.10f}, VestForce[4] = {0.f, 0.06f, 0.10f, 0.15f}, SecondForce = 0.07f, LongForce = 0.06f, PartForce = 0.013f, SkillForce = 0.008f; // ETrick by bits, EVest, a second gun, a gun for two hands, each piece on them, each step of a partner's skill
	template <class Setup> static float Force(const Setup& S) { // 0: the revolver alone, about 0.77: everything there is
		const bool bTwo = S.Gun2 != S.Gun; float F = bTwo ? SecondForce : 0.f; if (S.Gun != EGun::Alderman && S.Gun != EGun::Sparrow && S.Gun != EGun::Courier) F += LongForce; for (int G = 0; G < (bTwo ? 2 : 1); ++G) for (int K : S.Fits[G].Kind) F += K ? PartForce : 0.f;
		for (int K = 0; K < 8; ++K) if (S.Tricks >> K & 1u) F += TrickForce[K]; for (int K = 0; K < 3; ++K) F += SkillForce * float(S.Skill[K]); return std::min(1.f, F + VestForce[int(S.Vest) & 3]);
	}
	template <class Setup> static JobTune ForSetup(const Setup& S) { // what a job runs with. Rank 0: as For, for tests and the plain room
		JobTune T = For(S.Level); if (S.Rank > 0) T.CopDamage *= Begin[int(S.Level)] * (1.f + (Full[int(S.Level)] - 1.f) * Force(S)) * (1.f + Name * float(S.Rank - 1)); return T;
	}
};

} // namespace nr
