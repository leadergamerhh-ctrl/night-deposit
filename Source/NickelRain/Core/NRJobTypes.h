// Night Deposit core: names, cues, offers, set-up and every tuning number of the whole job.
#pragma once
#include "NRCrew.h"
#include "NRHeist.h"
#include <string>

namespace nr {

enum class EJobStage : uint8_t { Look, Quiet, Loud, Getaway, Paid, Lost };
enum class EWave : uint8_t { None, First, Warning, Assault, Pause, Push };     // First: patrolmen and squad cars before the waves. Push: you can leave, and they know it
enum class EDrill : uint8_t { None, Running, Jammed, NoPower, Done };
enum class ECarState : uint8_t { None, Coming, Here, Driving, Safe, Wrecked };
enum class EDeploy : uint8_t { DoctorsBag, AmmoCrate, None };
enum class EThing : uint8_t { Bag, Drill, Gas, Smoke, Ammo, DoctorsBag, AmmoCrate, Gadget, Counter, SquadCar, GetawayCar, TrafficCar, ParkedCar, Roadblock, Grenade, Target };
enum class EGoal : uint8_t { None, Look, GetIn, Safe, Drill, FixDrill, Power, Loot, Bags, Hold, Car, Revive, Drive, Clock, Phone, Count };
enum class EDo : uint8_t { None, MaskOn, MaskOff, PryBack, Skylight, Grate, SmashFront, CrankShutter, OpenDoor, Lever, CutLine, PunchClock, Takedown, KnockOver, PlaceDrill, FixDrill, Dial, TakeSafe, Smash, BagGoods, PickBag, LoadBag, Tie, Trade, Revive, EnterCar, UseDoctor, UseCrate, CutBattery, ReturnGadget, Count };
enum ETrick : uint32_t { SoftSoles = 1, SteelLining = 2, QuickHands = 4, MuleStraps = 8, OiledBit = 16, SpareRope = 32, OldFriend = 64, SecondWind = 128 };
constexpr const char* TrickNames[] = {"Soft soles", "Steel lining", "Quick hands", "Mule straps", "Oiled bit", "Spare rope", "Old friend", "Second wind"};
constexpr const char* TrickNotes[] = {"Your steps are a third quieter.", "20 more armour.", "Reload and switch guns a quarter faster.", "Bags slow you down half as much.", "The drill is 15 % faster and jams once less.", "Four more ropes, and tying takes a second.", "Augie brings the car 25 seconds sooner.", "Once in each job you get back up by yourself."};
constexpr int TrickPrices[] = {150, 300, 250, 250, 350, 150, 300, 400};
constexpr int GunPrices[] = {0, 0, 350, 500};

enum EButton : uint32_t { BtnFire = 1, BtnAim = 2, BtnSprint = 4, BtnCrouch = 8, BtnUse = 16, BtnReload = 32, BtnShout = 64, BtnThrow = 128, BtnMask = 256, BtnMelee = 512, BtnDeploy = 1024, BtnGadget = 2048 };

// Every cue in the game. The first part repeats ECue of the quiet half in the same order, so both share one list of numbers.
#define NR_JOB_CUES(X) \
	X(Hum) X(Huh) X(GoLook) X(AllClear) X(Search) X(Spotted) X(Lost) X(Phoning) X(LineDead) X(PoliceCalled) X(PoliceHere) X(LightsGone) X(LightsBack) \
	X(FoundOpen) X(FoundBody) X(Waking) X(WindUp) X(Hit) X(Parried) X(Blocked) X(Countered) X(Shoved) X(GuardDown) X(PlayerHit) X(GunShot) X(Click) \
	X(DialTick) X(DialGate) X(DialSlip) X(SafeOpen) X(TookLoot) X(WayOpen) X(DoorOpen) X(DoorShut) X(LeverPulled) X(WireCut) \
	X(GadgetPlaced) X(GadgetFired) X(SmokeUp) X(GasUp) X(Coughing) X(RainStops) X(RainBack) X(TrainComes) X(TrainGone) X(Blackout) X(BellRings) X(BellStops) X(Escaped) X(Caught) \
	X(Shot) X(HitBody) X(HitHead) X(HitPlate) X(HitWall) X(HitMe) X(HitMate) X(NearMiss) X(Reload) X(ShellIn) X(Reloaded) X(DryFire) X(GunSwitch) X(Melee) \
	X(MaskOn) X(MaskOff) X(ArmourGone) X(ArmourBack) X(IAmDown) X(IAmUp) X(MateDown) X(MateUp) X(MateTaken) X(MateBack) X(Reviving) \
	X(CopDown) X(CopTell) X(CopShout) X(CopWhistle) X(CopSees) X(CopGivesUp) X(CopFallsBack) X(HelmetOff) X(PlateGone) \
	X(SquadCar) X(WaveWarning) X(WaveStart) X(WaveEnd) X(Glint) X(GasThrown) X(GasBurst) X(TankBurst) X(PowerCut) X(Breach) X(BoxCar) \
	X(DrillPlaced) X(DrillJams) X(DrillFixed) X(DrillStops) X(DrillRuns) X(DrillDone) \
	X(GlassSmash) X(BagReady) X(BagUp) X(BagThrown) X(BagLands) X(BagLoaded) X(PageFound) X(EnoughBags) X(AllBags) \
	X(CarComing) X(CarHere) X(CarLeaves) X(CarStops) X(ClockSoon) X(ClockPunched) X(ClockMissed) X(ExchangeRings) X(KeyTaken) X(PatrolmanSent) \
	X(IShout) X(CivDown) X(CivTied) X(CivRuns) X(CivHurt) X(CivScream) X(CivPhones) X(CivTells) X(Traded) \
	X(StreetSees) X(StreetAlarm) X(GoesLoud) X(ShopCloses) X(StaffOnly) X(CrewSays) \
	X(AmmoTaken) X(BagUsed) X(CrateUsed) X(Deployed) X(ShutterUp) X(BatteryCut) X(FrontSmashed) X(JobPaid) X(JobLost) \
	X(PhoneRings) X(PhoneTaken) X(SpecialComes) X(WaveBroken) X(PushStarts) X(PushLull) X(Courage) X(CarCalled) X(OutOfCar) X(Slide) X(Climb) X(Land) X(StoodUp)
#define X(N) N,
enum class EJobCue : int { NR_JOB_CUES(X) Count };
#undef X
static_assert(int(EJobCue::Caught) == int(ECue::Caught) && int(EJobCue::BellRings) == int(ECue::BellRings), "the quiet cues must keep their numbers");

// What a crew member says. Value of the CrewSays cue; who says it is in Who (100 Dot, 101 Sal, 102 Augie).
#define NR_LINES(X) \
	X(Following) X(Holding) X(GotBag) X(BagIn) X(ComingForYou) X(YouAreUp) X(NeedHelp) X(DrillJammed) X(DrillFixed) X(NoPower) X(HalfWay) X(AlmostThere) X(SafeIsOpen) \
	X(SeeRiot) X(SeeBulldog) X(SeeGasser) X(SeeLineman) X(SeeMarksman) X(TheyCome) X(TheyRest) X(Gas) X(CarSoon) X(CarHere) X(LetsGo) X(EnoughToGo) X(TheyHurtYou) X(Behind) \
	X(MasksOn) X(GoingLoud) X(ClockSoon) X(NiceShot) X(NotTheCivilians) X(TakeTheHostage) X(OneTaken) X(BackAgain) X(StayBack) X(CallingCar) X(PhoneRings) X(TheyBreak) X(LastPush) X(PutItThere) X(FromFront) X(FromAlley)
#define X(N) N,
enum class ELine : int { NR_LINES(X) Count };
#undef X

struct JobCue { EJobCue What; int Who = 0; Pt At; float Z = 0.f; Pt To; float ZTo = 0.f; float Value = 0.f; };

struct JobInput { float MoveX = 0.f, MoveY = 0.f, Yaw = 0.f, Pitch = 0.f; uint32_t Buttons = 0; }; // MoveX right, MoveY forward, -1..1; see Heading() for yaw
struct JobOffer { EDo Do = EDo::None; int With = 0; float Seconds = 0.f; Pt At; };              // hold use for Seconds; 0 means at once

struct JobSetup {
	uint32_t Seed = 1;
	EHardness Level = EHardness::Normal;
	EGun Gun = EGun::Riveter;
	EDeploy Deploy = EDeploy::DoctorsBag;
	std::vector<EGadget> Bag;
	uint32_t Tricks = 0;
	float OpenFor = 45.f; // seconds until the shop closes for the night. 0: already closed
	std::set<ECounter> Counters;
	bool bGray = false;            // the plain test room: see graymap in NRWorld.h
	bool bKeepStreetEmpty = false; // true when NRDrive.h supplies the passers-by
};

struct LootBag { int Id = 0; EBag Kind = EBag::Cash; Pt At, To; float Z = 0.f, Fly = 0.f, FlyTotal = 1.f, Yaw = 0.f; int By = -2; bool bLoaded = false; }; // By: -2 on the floor, -1 the player, 0 to 2 a crew member
struct Counter { Pt At, Stand; EBag Kind = EBag::Jewels; int State = 0; };                                                                         // 0 whole, 1 smashed, 2 empty
struct Puff { int Id = 0; Pt At; float Radius = 0.f, Left = 0.f; };
struct Thrown { int Id = 0; Pt From, To; float Left = 0.f, Total = 1.f; };
struct Drop { int Id = 0; Pt At; float Left = 40.f; };
struct Kit { int Id = 0; EDeploy Kind = EDeploy::DoctorsBag; Pt At; int Left = 3; };
struct ParkedBox { int Id = 0; Pt At; float Yaw = 0.f, HalfLong = 2.5f, HalfWide = 0.95f; EThing Kind = EThing::SquadCar; float Coming = 0.f; Pt From; int Slot = -1; bool bOut = false; float Held = 0.f; Pt At_(float C) const { const float K = std::clamp(C / 5.f, 0.f, 1.f), X = (From.X - At.X) * K * K, U = std::min(1.f, std::fabs(X) / 16.f); return {At.X + X, At.Y + (From.Y - At.Y) * U * U * (3.f - 2.f * U)}; } Pt Now() const { return At_(Coming); } // it keeps to its own lane and swings across the road at the end
	float Turn() const { if (Coming <= 0.f) return Yaw; const Pt D = At_(Coming - 0.05f) - At_(Coming + 0.05f); return Len(D) > 0.02f ? YawOf(D) : Yaw; } }; // Coming: seconds until it stands; then it is one of World::Cars()

struct Drill { EDrill State = EDrill::None; float Done = 0.f, Seconds = 150.f, Fixed = 0.f; float JamAt[3] = {2.f, 2.f, 2.f}; int NextJam = 0; bool bPlaced = false; }; // bPlaced: somebody set it up. The dial opens the safe without one

struct Hero {
	Pt At, Last;
	float Yaw = 0.f, Pitch = 0.f, Speed = 0.f;
	bool bCrouched = false, bAiming = false, bSprinting = false, bMasked = false, bDown = false, bTaken = false, bKey = false, bInCar = false;
	float Health = 100.f, Armour = 60.f, HurtAgo = 9.f, Mask = 0.f, DownLeft = 0.f, ReviveFor = 0.f, Stamina = 1.f, Tear = 0.f; // Tear 0..1: gas in the eyes
	int Downs = 0, Bag = 0, Ropes = 6, Kits = 1, Slot = 0;                 // Bag: id of the bag on his back, 0 for none
	EGun Gun[2] = {EGun::Riveter, EGun::Alderman};
	int Mag[2] = {0, 0}, Reserve[2] = {0, 0};
	float Spread = 0.02f, RecoilPitch = 0.f, RecoilYaw = 0.f, FireIn = 0.f, ReloadLeft = 0.f, Switch = 0.f, MeleeIn = 0.f, Stun = 0.f;
	JobOffer Busy; float BusyFor = 0.f;
	Pt V;                                   // m/s
	float Z = 0.f, Up = 0.f;                // height of the feet, and how fast they rise
	float EyeH = 0.f;                       // eye over the feet
	float Slide = 0.f, Climb = 0.f, ClimbH = 0.f, Lean = 0.f; // Slide and Climb: how much is done, 0 for not at all. Lean: metres to his right
	bool bAir = false;
	Motion Go;                              // working space of the movement, NRGuns.h
};

struct JobResult {
	EJobStage Stage = EJobStage::Look;
	bool bLoud = false, bPage = false, bAllHome = true;
	int Bags = 0, Gross = 0, Penalty = 0, Share = 0, Left = 0; int Lost = 0; // Bags: those that came home, on a lost job those in the car. Lost: loaded, but left in another car or thrown away on the way. Share: the player's part in dollars. Left: crew members left behind
	int Broken = 0, CopsDown = 0, ByCrew = 0, Downs = 0, CivHurt = 0, Hostages = 0, Waves = 0, Shots = 0, Hits = 0, Heads = 0;
	float Seconds = 0.f, CrewDamage = 0.f;                     // CrewDamage: their part of all damage done to the police, 0..1
	std::set<EFact> Seen;                                       // what the survivors will tell
};

// Every number that balance depends on.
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

constexpr const char* BagNames[] = {"", "Cash", "Silver", "Jewellery", "Furs and instruments"};
constexpr const char* DoNames[] = {"", "Put the mask on", "Take the mask off", "Pry open the back door", "Climb to the skylight", "Lift the cellar grate", "Smash the front door", "Crank the shutter up", "Door", "Throw the fuse lever", "Cut the phone line", "Punch the watchman's clock", "Take him down quietly", "Knock him over", "Set up the drill", "Fix the drill", "Work the dial", "Empty the safe", "Smash the glass", "Fill a bag", "Pick up the bag", "Load the bag", "Tie the hands", "Trade the hostage", "Help up", "Get in the car", "Patch up", "Take ammunition", "Cut the bell battery", "Take the gadget back"};
constexpr const char* GoalNames[] = {"", "Look the shop over, then put the mask on", "Get into the shop", "Open the safe", "Guard the drill", "Fix the drill", "Bring the power back", "Take the loot", "Carry the bags to the car", "Hold out until the car comes", "Get in the car", "Help your partner up", "Drive to the garage", "Punch the watchman's clock", "Answer the telephone"};
constexpr const char* KindNames[] = {"Watchman", "Patrolman", "Riot officer", "Bulldog", "Gasser", "Lineman", "Marksman", "Man", "Woman", "Dot", "Sal", "Augie", "Sergeant"};

} // namespace nr
