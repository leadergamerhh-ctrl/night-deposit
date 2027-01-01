// Night Deposit core: names, cues, offers, set-up and every tuning number of the whole job.
#pragma once
#include "NRCrew.h"
#include "NRHeist.h"
#include "NRJobTune.h"
#include "NRMoney.h"
#include <string>

namespace nr {

enum class EJobStage : uint8_t { Look, Quiet, Loud, Getaway, Paid, Lost };
enum class EWave : uint8_t { None, First, Warning, Assault, Pause, Push };     // First: patrolmen and squad cars before the waves. Push: you can leave, and they know it
enum class EDrill : uint8_t { None, Running, Jammed, NoPower, Done };
enum class ECarState : uint8_t { None, Coming, Here, Driving, Safe, Wrecked };
enum class EDeploy : uint8_t { DoctorsBag, AmmoCrate, None };
enum class EThing : uint8_t { Bag, Drill, Gas, Smoke, Ammo, DoctorsBag, AmmoCrate, Gadget, Counter, SquadCar, GetawayCar, TrafficCar, ParkedCar, Roadblock, Grenade, Target };
enum class EGoal : uint8_t { None, Look, GetIn, Safe, Drill, FixDrill, Power, Loot, Bags, Hold, Car, Revive, Drive, Clock, Phone, Count };
enum class EDo : uint8_t { None, MaskOn, MaskOff, PryBack, Skylight, Grate, SmashFront, CrankShutter, OpenDoor, Lever, CutLine, PunchClock, Takedown, KnockOver, PlaceDrill, FixDrill, Dial, TakeSafe, Smash, BagGoods, PickBag, LoadBag, Tie, Trade, Revive, EnterCar, UseDoctor, UseCrate, CutBattery, ReturnGadget, RollVan, CutGate, SetDown, Count };
enum ETrick : uint32_t { SoftSoles = 1, SteelLining = 2, QuickHands = 4, MuleStraps = 8, OiledBit = 16, SpareRope = 32, OldFriend = 64, SecondWind = 128 };
constexpr const char* TrickNames[] = {"Soft soles", "Steel lining", "Quick hands", "Mule straps", "Oiled bit", "Spare rope", "Old friend", "Second wind"};
constexpr const char* TrickNotes[] = {"Your steps are a third quieter.", "20 more armour.", "Reload and switch guns a quarter faster.", "Bags slow you down half as much.", "The drill is 15 % faster and jams once less.", "Four more ropes, and tying takes a second.", "Augie brings the car 25 seconds sooner.", "Once in each job you get back up by yourself."};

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
	X(PhoneRings) X(PhoneTaken) X(SpecialComes) X(WaveBroken) X(PushStarts) X(PushLull) X(Courage) X(CarCalled) X(OutOfCar) X(Slide) X(Climb) X(Land) X(StoodUp) \
	X(StaffAlarm) X(WayBlocked) X(WayClear) X(CarFar) X(SquadTurns) X(SpecialActs) X(NotByDay) \
	X(BribeWorks) X(SkillWorks)
#define X(N) N,
enum class EJobCue : int { NR_JOB_CUES(X) Count };
#undef X
static_assert(int(EJobCue::Caught) == int(ECue::Caught) && int(EJobCue::BellRings) == int(ECue::BellRings), "the quiet cues must keep their numbers");

// What a crew member says. Value of the CrewSays cue; who says it is in Who (100 Dot, 101 Sal, 102 Augie).
#define NR_LINES(X) \
	X(Following) X(Holding) X(GotBag) X(BagIn) X(ComingForYou) X(YouAreUp) X(NeedHelp) X(DrillJammed) X(DrillFixed) X(NoPower) X(HalfWay) X(AlmostThere) X(SafeIsOpen) \
	X(SeeRiot) X(SeeBulldog) X(SeeGasser) X(SeeLineman) X(SeeMarksman) X(TheyCome) X(TheyRest) X(Gas) X(CarSoon) X(CarHere) X(LetsGo) X(EnoughToGo) X(TheyHurtYou) X(Behind) \
	X(MasksOn) X(GoingLoud) X(ClockSoon) X(NiceShot) X(NotTheCivilians) X(TakeTheHostage) X(OneTaken) X(BackAgain) X(StayBack) X(CallingCar) X(PhoneRings) X(TheyBreak) X(LastPush) X(PutItThere) X(FromFront) X(FromAlley) \
	X(VanInWay) X(GateInWay) X(WayIsFree) X(TwoSides)
#define X(N) N,
enum class ELine : int { NR_LINES(X) Count };
#undef X

struct JobCue { EJobCue What; int Who = 0; Pt At; float Z = 0.f; Pt To; float ZTo = 0.f; float Value = 0.f; };

struct JobInput { float MoveX = 0.f, MoveY = 0.f, Yaw = 0.f, Pitch = 0.f; uint32_t Buttons = 0; }; // MoveX right, MoveY forward, -1..1; see Heading() for yaw
struct JobOffer { EDo Do = EDo::None; int With = 0; float Seconds = 0.f; Pt At; };              // hold use for Seconds; 0 means at once

enum class EBeginAt : uint8_t { Usual, Skylight, Alley }; // where a job begins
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
	bool bVisit = false;           // by day: he comes as a customer. No mask, no gun, nothing to rob
	bool bKeepStreetEmpty = false; // true when NRDrive.h supplies the passers-by
	bool bLoudStart = false;       // the loud plan: he stands in front of the shut shop, and behind the door the clerk still serves the last customers. OpenFor does not count. Whoever starts a loud job, the game or a test, sets this and nothing else
	// phase 4, step 2
	EGun Gun2 = EGun::Alderman; Fit Fits[2]; // the second hand, and what is on both guns. Gun2 equal to Gun: that hand is empty, as on the first nights. A gun that he may not have there yet (TakesSecond) becomes the Alderman
	int Rank = 0;                  // his rank 1 to 10 for JobTune::ForSetup, 0: as if there were none
	EVest Vest = EVest::None; uint32_t DrillParts = 0; bool bBigBag = false; // what he wears, bits of EDrillPart, the bigger doctor's bag
	int Skill[3] = {}; EBribe Bribe = EBribe::None; EBeginAt From = EBeginAt::Usual; // Skill: Dot, Sal, Augie, 0 none, 1 from bond 30, 2 from bond 70
};

constexpr bool TakesSecond(EGun G, int Rank) { return Rank <= 0 || FitsSecond(G, Rank); } // what goes into the second hand: something small, from rank 9 on anything. Rank 0: nobody asks

struct LootBag { int Id = 0; EBag Kind = EBag::Cash; Pt At, To; float Z = 0.f, Fly = 0.f, FlyTotal = 1.f, Yaw = 0.f; int By = -2; bool bLoaded = false; }; // By: -2 on the floor, -1 the player, 0 to 2 a crew member
struct Counter { Pt At, Stand; EBag Kind = EBag::Jewels; int State = 0; };                                                                         // 0 whole, 1 smashed, 2 empty
struct Puff { int Id = 0; Pt At; float Radius = 0.f, Left = 0.f; };
struct Thrown { int Id = 0; Pt From, To; float Left = 0.f, Total = 1.f; };
struct Drop { int Id = 0; Pt At; float Left = 40.f; };
struct Kit { int Id = 0; EDeploy Kind = EDeploy::DoctorsBag; Pt At; int Left = BagUses[0]; };
struct ParkedBox { int Id = 0; Pt At; float Yaw = 0.f, HalfLong = 2.5f, HalfWide = 0.95f; EThing Kind = EThing::SquadCar; float Coming = 0.f; Pt From; int Slot = -1; bool bOut = false; float Held = 0.f; Pt At_(float C) const { const float K = std::clamp(C / 5.f, 0.f, 1.f), X = (From.X - At.X) * K * K, U = std::min(1.f, std::fabs(X) / 16.f); return {At.X + X, At.Y + (From.Y - At.Y) * U * U * (3.f - 2.f * U)}; } Pt Now() const { return At_(Coming); } // it keeps to its own lane and swings across the road at the end
	float Turn() const { if (Coming <= 0.f) return Yaw; const Pt D = At_(Coming - 0.05f) - At_(Coming + 0.05f); return Len(D) > 0.02f ? YawOf(D) : Yaw; } }; // Coming: seconds until it stands; then it is one of World::Cars()

struct Drill { EDrill State = EDrill::None; float Done = 0.f, Seconds = 150.f, Fixed = 0.f; float JamAt[4] = {2.f, 2.f, 2.f, 2.f}; int NextJam = 0; bool bPlaced = false; }; // bPlaced: somebody set it up. The dial opens the safe without one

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

enum class ELoss : uint8_t { None, NobodyUp, NoHostage, CivilianHurt, SecondArrest, OnTheWay, Gassed, ToBulldog, ToMarksman, AloneOutside, PartnersDown, PartnersTaken, NoWatchman, HeldOut, AllTraded, Unanswered, Count }; // why a job was lost: JobResult::Why, and the Value of the JobLost cue
struct LossWords { const char* Head; const char* Hint; const char* Paper; };                                // Head: the banner of the last seconds. Hint: one thing to do better. Paper: the first line of the newspaper
constexpr LossWords Losses[] = {{"", "", ""},
	{"Nobody is left standing", "Stay close to your partners, so that one of you can always help the others up.", "All four went down at Moreau's Loans on Canal Street, and nobody was left to help the others up."},
	{"Arrested, and nobody to trade", "Tie up a customer early. The police give one of you back for a hostage.", "One of the four was led out of Moreau's Loans in handcuffs. The gang had no hostage to offer for him."},
	{"The captain would not trade", "Nobody trades with people who hurt customers. Keep them out of the fire.", "After a customer was hurt at Moreau's Loans, the captain hung up the telephone and sent his men in."},
	{"Arrested a second time", "They trade for you only once in a night. Take cover before your armour is gone.", "The captain let one of them go for a hostage, once. The second time he kept him."},
	{"Caught on the way home", "Get out of their sight first. Then drive to the garage.", "They got away from Moreau's Loans, but not across the city. A patrol stopped them before they were home."},
	{"The gas got you", "They throw it at whoever stays in one place. Move to the other side of the shop when you hear the hiss.", "Gas filled Moreau's Loans on Canal Street. When it cleared, the four lay on the floor."},
	{"The Bulldog got you", "His plate stops bullets from the front. Keep a counter between you, aim at his head or at his back.", "The man in the steel plate walked through the door of Moreau's Loans, and nobody stopped him."},
	{"The marksman got you", "His rifle glints before it fires. Step away from the window when you see it.", "A single shot from across the street ended the robbery of Moreau's Loans."},
	{"Alone in the street", "Nobody could reach you out there. Go out in a pause, or order your partners to come along.", "One of the robbers ran out into Canal Street alone. His friends could not get to him."},
	{"Your partners fell first", "Help them up as soon as they call. One of you on the floor is a small thing, three are the end.", "One after the other went down in Moreau's Loans, and the last of the four stood alone."},
	{"Your partners were in handcuffs", "Tie up two people at the start. The captain gives you a partner back for each of them.", "The police led the gang out of Moreau's Loans one by one, until only one was left to fight."},
	{"Nobody to trade for you", "Strike the watchman down and tie him up. The captain gives you one of yours back for him.", "The gang came quietly to Moreau's Loans and left in handcuffs. They had nobody to offer the captain."},
	{"Your partners were in handcuffs", "You still had a hostage. The captain trades in every pause and in the last charge. Be in the shop then.", "The captain did not have to trade. He only had to wait for the last of them at Moreau's Loans."},
	{"Your partners were in handcuffs", "You had given every hostage away. Keep one of them for the end.", "When the last hostage had left Moreau's Loans, the captain had no reason to wait any longer."},
	{"The captain was waiting for you", "He would have given a partner back for your hostage. Answer the telephone, or go to the one you have tied.", "The captain offered one of the gang for a hostage. Nobody in Moreau's Loans gave him an answer."}};
static_assert(sizeof(Losses) / sizeof(Losses[0]) == size_t(ELoss::Count));

struct JobResult {
	EJobStage Stage = EJobStage::Look; ELoss Why = ELoss::None;
	bool bLoud = false, bPage = false, bAllHome = true;
	int Bags = 0, Gross = 0, Penalty = 0, Share = 0, Left = 0; int Lost = 0, Sent = 0; // Sent: he was caught on the way, but his partners brought so many bags home; he gets his share of them. The page was on him. Bags: those that came home, on a lost job those in the car. Lost: loaded, but left in another car or thrown away on the way. Share: the player's part in dollars. Left: crew members left behind
	int Broken = 0, CopsDown = 0, ByCrew = 0, Downs = 0, CivHurt = 0, Hostages = 0, Tied = 0, Waves = 0, Shots = 0, Hits = 0, Heads = 0;
	float Seconds = 0.f, CrewDamage = 0.f, Danger = 0.f; // Tied: how many of the hostages are police or the watchman. Danger: how many dollars of his share are danger money for the waves he has beaten back, or after a job without a shot the pay for silence. CrewDamage: their part of all damage done to the police, 0..1
	std::set<EFact> Seen;                                       // what the survivors will tell
	// what the goals, the bond, the use of a gun and the buyers ask for
	int ByGun[GunCount] = {}, LongShots = 0, Kinds[int(EBag::Count)] = {}, KindPay[int(EBag::Count)] = {}; // ByGun: fell to his guns, blows do not count. LongShots: his shots with anything but a pistol. Kinds: bags that came home. KindPay: their dollars for all four before penalties; the sum is Gross without the danger money
	int MateDowns = 0, Helped[3] = {}; bool Through[3] = {};   // MateDowns: falls of the crew. Helped: how often he helped Dot, Sal and Augie up himself. Through: neither he nor this partner was under arrest at the end
	bool bDrill = false, bUnseen = false; float DrillStood = 0.f; // bDrill: one was set up. DrillStood: its longest stand in seconds. bUnseen: nobody had seen him until the safe was open, and it was quiet
};
struct Slate { EGun Gun = EGun::Alderman; Fit F; int Shots = 0, Hits = 0, Heads = 0, Falls = 0; float Rate = 0.f, Group = 0.f; }; // the board beside the shooting lane. Rate: rounds a minute. Group: how wide the holes lie, in cm. Falls: how often a target went down; each takes as much as a patrolman

constexpr const char* BagNames[] = {"", "Cash", "Silver", "Jewellery", "Furs and instruments"};
constexpr const char* DoNames[] = {"", "Put the mask on", "Take the mask off", "Pry open the back door", "Climb to the skylight", "Lift the cellar grate", "Smash the front door", "Crank the shutter up", "Door", "Throw the fuse lever", "Cut the phone line", "Punch the watchman's clock", "Take him down quietly", "Knock him over", "Set up the drill", "Fix the drill", "Work the dial", "Empty the safe", "Smash the glass", "Fill a bag", "Pick up the bag", "Load the bag", "Tie the hands", "Trade the hostage", "Help up", "Get in the car", "Patch up", "Take ammunition", "Cut the bell battery", "Take the gadget back", "Let the van roll away", "Cut the chain of the gate", "Put the bag down"};
constexpr const char* GoalNames[] = {"", "Look the shop over, then put the mask on", "Get into the shop", "Open the safe", "Guard the drill", "Fix the drill", "Bring the power back", "Take the loot", "Carry the bags to the car", "Hold out until the car comes", "Get in the car", "Help your partner up", "Drive to the garage", "Punch the watchman's clock", "Answer the telephone"};
constexpr const char* KindNames[] = {"Watchman", "Patrolman", "Riot officer", "Bulldog", "Gasser", "Lineman", "Marksman", "Man", "Woman", "Dot", "Sal", "Augie", "Sergeant"};

} // namespace nr
