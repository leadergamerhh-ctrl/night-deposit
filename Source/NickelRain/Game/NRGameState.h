// The whole game in Unreal, the part without Unreal in it: what one moment looks like, and what happened in it.
// Everything here is in the frame of the rules: metres, radians, x east, y north, z up. Trial/NRTrialMath.h turns it into Unreal's.
// Classes made for Unreal's header tool only name `namespace nrg` types in advance and include this file in their .cpp.
#pragma once
#include "Trial/NRTrialRules.h"
#include <cstddef>
#include <vector>

namespace nrg {

struct Crewman { float Health = 1.f, Armour = 1.f, Task = 0.f, DownLeft = 0.f, Bag = 0.f, Order = 0.f; }; // Health and Armour 0..1, Task as nr::EMate, Order as nr::EOrder

// The numbers of the job in the order of nj_state in Web/bridge_job.cpp, under the names of Web/src/rules.js. s.aimIn there is S.AimIn here.
// All are float so that the check can hold the whole block against the browser's. Below are readable forms of those that count things.
struct Numbers {
	float Stage, Clock, X, Y, Yaw, Health, Armour, Down, Masked, Gun, Mag, Reserve, Spread, KickP, KickY, BusyKind, Busy, Offer, OfferWith, BagKind; // Down: 1 to 0 while he bleeds, 0 when he stands
	float Wave, Phase, PhaseLeft, Police, Hostages, Ropes, Drill, DrillState, Power, Loaded, Needed, Left, Cash, ClockDue, Heat, CarState, CarX, CarY, CarYaw, Rain;
	float Train, Goal, GoalX, GoalY, Speed, Crouched, Aiming, Hidden, Suspicion, Noise, OfferTime, OfferX, OfferY, Dial, DialAt, DialDone, SafeOpen, Whisper, Door0, Door1;
	float Door2, Back, Shutter, PowerBack, Mag2, Reserve2, Slot, Kits, Deploy, ReloadLeft, Switch, Stamina, Tear, HurtAgo, Stun, Mask, DownLeft, ReviveFor, Sprinting, Taken;
	float InCar, Key, CarIn, Punches, LoudFor, Page, CrewIn, OurClock, Tools, Tool[4], Took[4], Shelf[5], Bell, Called, ReloadTime, MeleeIn, Gun2, Downs, ShopOpen, LineCut, Watchman, Light;
	float Roam, Foot, Entering, Armoured, Skylight, Grate, Loud;
	Crewman Crew[3]; // Dot, Sal, Augie
	float EyeH, Floor, VelX, VelY, Slide, Climb, ClimbH, Lean, Air, Rise, Wet, Gray, Corner, AimIn, Stride, Landing, Breath, LookUp, Leaf[8], Wait; nr::HeistShow Plan; nr::FrontShow Front; float Fit[5], Vest, Skill, Slot2; /* step 2: nr::GearShow in NRParts.h */ // phase 4: what differs tonight and the small steps, NRJobPlan.h; the police as he reads them, NRJobFront.h. Leaf: door_office door_stock door_connecting back_door street_door_l street_door_r fusebox_door safe_door, radians
};
struct ScoreShow { float State = 0.f, T = 0.f, Got = 0.f, Need = 6.f, Eyes = 1.f, X = 0.f, Y = 0.f, Paid = 0.f; }; // the four small robberies of the town: café till, hotel desk, newsstand, delivery truck
struct Road { // nj_drive, same rule. For the car he drives, the chase and the way home
	float In, Speed, Rpm, Gear, Shift, Slip, Health, Heat, Known, Seen, Unseen, Getaway, HomeX, HomeY, Boxed, Entering, Leaving, EyeX, EyeY, EyeZ, LookX, LookY, LookZ, Fov, Roll, Shake, Near, Bags, Surface, Impact; // Near: number of the car he could take, or -1
	float AtHome, Pursuers, Block, BlockX, BlockY, LoseAfter, Lost, CanLeave, Throttle, Id, X, Y, ChaseFor, LastX, LastY, ForceOut, Steer, Booth, Indoors;
	ScoreShow Scores[4];
	nr::HuntShow Hunt; // phase 4: NRHunt.h
	float CarParts, Carried; // step 2: bits of nr::ECarPart on his own car; dollars in his pocket
};
constexpr size_t NumbersCount = 196, RoadCount = 99; // floats in each block
static_assert(sizeof(Numbers) == NumbersCount * sizeof(float) && sizeof(Road) == RoadCount * sizeof(float), "the blocks must stay as long as the browser's");
static_assert(offsetof(Numbers, Crew) == 119 * sizeof(float) && offsetof(Numbers, EyeH) == 137 * sizeof(float) && offsetof(Road, Scores) == 49 * sizeof(float) && offsetof(Numbers, Plan) == 164 * sizeof(float) && offsetof(Numbers, Front) == 179 * sizeof(float) && offsetof(Road, Hunt) == 81 * sizeof(float) && offsetof(Numbers, Fit) == 188 * sizeof(float) && offsetof(Road, CarParts) == 97 * sizeof(float) && sizeof(nr::GearShow) == 8 * sizeof(float), "a number is missing or too many");

struct Person { // everybody but the player: watchmen, police, crew, people in the shop and on the street
	int Id = 0;                    // 1 to 99 watchmen, 100 Dot, 101 Sal, 102 Augie, 200 and up police, 400 and up people, 600 and up those of the street (bWalker)
	bool bWalker = false;          // a street number can be the same as a number of the job: use Key()
	nr::EKind Kind = nr::EKind::Man;
	float X = 0.f, Y = 0.f, Z = 0.f, Yaw = 0.f, Speed = 0.f; // Z: what the feet stand on; a marksman's window or roof is high
	nr::EPose Pose = nr::EPose::Stand; float PoseTime = 0.f;
	float Health = 1.f, Aim = 0.f; // Health in points for the job, 0..1 for the street. Aim: how far the gun points up
	int Gun = -1, Flags = 0, Look = 0; // Gun as nr::EGun or -1. Flags as nr::EBodyFlag, and 64 for an umbrella. Look: which clothes
	int Key() const { return bWalker ? 10000 + Id : Id; }
	bool Crew() const { return !bWalker && Id >= 100 && Id < 103; }
	bool Police() const { return (Kind >= nr::EKind::Patrolman && Kind <= nr::EKind::Marksman) || Kind == nr::EKind::Sergeant; }
	bool Masked() const { return Flags & nr::FlagMasked; } bool Carries() const { return Flags & nr::FlagBag; } bool Talks() const { return Flags & nr::FlagSpeaking; } bool Torch() const { return Flags & nr::FlagTorch; } bool Umbrella() const { return Flags & 64; }
};
enum ECarFlag : int { CarLamps = 1, CarSiren = 2, CarSmokes = 4, CarDead = 8, CarMine = 16, CarTells = 32, CarBlocks = 64, CarDucks = 128 };
struct CarPic { // one car, driven, parked or of the job; the numbers of Drive::PutCars
	int Id = 0;                    // cars of the job have 10000 added: the squad cars that roll up, and the getaway car while it waits (10599) or leaves (10598)
	bool bJob = false; nr::EAuto Model = nr::EAuto::Sedan; nr::EDriver By = nr::EDriver::None;
	float X = 0.f, Y = 0.f, Yaw = 0.f, Speed = 0.f, Steer = 0.f, WheelTurn = 0.f, WheelTurnBack = 0.f, Roll = 0.f, Pitch = 0.f, Heave = 0.f, Front = 0.f, Back = 0.f, Tip = 0.f; // Front, Back: ground under the wheels
	float Slip = 0.f, FrontSlip = 0.f, Throttle = 0.f, Rpm = 0.f, Impact = 0.f, FromX = 0.f, FromY = 0.f, Braking = 0.f, Health = 1.f, VX = 0.f, VY = 0.f, Spin = 0.f;
	int Gear = 1, Surface = 0, Bags = 0, Flags = 0; bool bHand = false, bOwn = false; /* bOwn: his own sedan, which alone shows the bought parts; HOME sets it */ // Surface: 0 road, 1 pavement, 2 alley or yard
	bool Has(ECarFlag F) const { return (Flags & F) != 0; }
	bool Lit(float Lamps) const { return Has(CarLamps) && !Has(CarDead) && Lamps > .15f + .5f * float(((Id % 97) * 37 + 11) % 97) / 97.f; } // are its headlamps on at this hour? Lamps: DayShow::Lamps. At dusk one driver after the other switches them on, by day none
};
struct Thing { int Id = 0; nr::EThing Kind = nr::EThing::Bag; float X = 0.f, Y = 0.f, Z = 0.f, Yaw = 0.f, State = 0.f; }; // as Job::EachThing says it, Z with the ground added. Gas and Smoke: Yaw is the radius, State the seconds left. SquadCar and GetawayCar are in Cars instead
struct Horse { float X = 0.f, Y = 0.f, Yaw = 0.f; bool bBroken = false; }; // a sawhorse of a roadblock

enum class EUnder : uint8_t { Stone, Wet, Wood, Tile }; // what a foot comes down on
struct State : Numbers { // S.Speed is his own, S.Drive.Speed that of the car he sits in
	Road Drive{};
	std::vector<Person> People; std::vector<CarPic> Cars; std::vector<Thing> Things; std::vector<Horse> Horses;
	int Mine = -1;                 // place of the player's car in Cars, or -1
	double Time = 0.0;             // seconds the rules have run since Begin
	State() : Numbers{} {}

	nr::EJobStage StageOf() const { return nr::EJobStage(int(Stage)); } nr::EWave PhaseOf() const { return nr::EWave(int(Phase)); } nr::EDrill DrillOf() const { return nr::EDrill(int(DrillState)); } nr::ECarState CarOf() const { return nr::ECarState(int(CarState)); }
	nr::EGun GunOf() const { return nr::EGun(int(Gun)); } nr::EGun OtherGun() const { return nr::EGun(int(Gun2)); } nr::EGoal GoalOf() const { return nr::EGoal(int(Goal)); } nr::EDo BusyOf() const { return nr::EDo(int(BusyKind)); } nr::EDo OfferOf() const { return nr::EDo(int(Offer)); }
	nr::EGetaway WayOf() const { return nr::EGetaway(int(Drive.Getaway)); }
	bool Over() const { return Stage >= 4.f; }                   // paid or lost
	bool Driving() const { return Drive.In > 0.f; }              // at the wheel. InCar is also true while he sits in the car that waits
	bool Inside() const { return std::fabs(X) < 4.25f && Y > -0.05f && Y < 11.05f && Gray <= 0.f; } // in Moreau's shop
	EUnder Under() const { return Under(X, Y); }
	EUnder Under(float PX, float PY) const { if (std::fabs(PX) < 4.3f && PY > -0.05f && PY < 11.05f && Gray <= 0.f) return PY > 6.7f ? EUnder::Tile : EUnder::Wood; const bool bRoom = Gray <= 0.f && nr::World::Roofed({PX, PY}); return bRoom ? PX > 0.f ? EUnder::Tile : EUnder::Stone : Rain > 0.f ? EUnder::Wet : EUnder::Stone; } // hotel and café are tiled, the garage has a bare floor
	bool Garage() const { return Gray <= 0.f && InBox(nr::district::Home[0], Driving() ? Drive.X : X, Driving() ? Drive.Y : Y); } bool AtHome() const { return Garage() || (Gray <= 0.f && InBox(nr::district::Home[1], X, Y)); } // under the roof of Bell and Son; the second also in its yard with the shooting lane
	static bool InBox(const float* R, float PX, float PY) { return PX > R[0] && PX < R[2] && PY > R[1] && PY < R[3]; }
	const CarPic* Car() const { return Mine >= 0 && size_t(Mine) < Cars.size() ? &Cars[size_t(Mine)] : nullptr; }
	const Person* Find(int Who) const { for (const Person& P : People) if (P.Key() == Who) return &P; return nullptr; }
};

// ---- what happened ----
enum class EFrom : uint8_t { Job, Drive, Own }; // the rules of the job, the rules of the streets, or the run and the flow of the game itself
enum class EOwn : int {
	Begin,      // a new world: forget everything of the last one
	Step,       // the player's own foot comes down. Value: how hard, 0..1. What: see Under in the state
	StepOther,  // somebody's foot within 13 m. Who: Person::Key(). Value: how hard
	Stage,      // the job goes on. Value: the new nr::EJobStage
	MyKill,     // the player put an officer down: hit mark and hit stop. Who: his id
	LetGo,      // after an arrest in the free walk: back at the garage
	Ordered,    // the player gave an order. Value: nr::EOrder, X Y: the place
	NoTool,     // he wanted a gadget and it cannot be used here
	Wait,       // a press that cannot be done yet. Value 0: the hands are busy, 1: the mask comes first, 2: he stands at the dial
	Horn,       // the horn key went down
	PadReady,   // a controller was plugged in while he plays
	HomePlace,  // another place of the garage comes into reach. Value: its number in World.Town()->Places(), -1 none
	SceneStarts, // a cinematic sequence begins. Value: nr::EScene
	SceneEnds,  // and is over, played out or skipped. Value: nr::EScene
	DayPart,    // morning, day, dusk or night begins. Value: nr::EDayPart
	StoreOpens, // a store opens or shuts. Who: nr::EStore, Value: 1 open, 0 shut
	Slept,      // he slept in the hideout. Value: the hour it is now
	NotNow,     // the shop cannot be robbed at this hour. Value: the hour it can
	// phase 4, step 2: money, shops, the bench and the climb. Nobody sends them yet
	MoneyIn,    // Value: dollars, Who: 0 dirty, 1 clean
	MoneyLost,  // the same, gone
	Cleaned,    // Bell and Son has turned dirty money into clean. Value: dollars that came back
	TinTaken,   // what was over the edge of the tin is gone. Value: dollars
	Costs,      // doctor, car and plates after a bad job. Value: dollars
	Bought,     // Who: nr::EGoods, Value: which one, see there
	TooDear,    // he wanted something and has too little. Value: dollars that are missing
	Locked,     // not open to him yet. Value: the rank that opens it
	PartOff,    // a piece comes off the gun. Who: nr::EGun, Value: slot * 10 + kind
	Fitted,     // and another is on. Who: nr::EGun, Value: slot * 10 + kind
	RankUp,     // Value: the new rank, 2 to 10
	HalfRank,   // half way to the next one. Value: the rank he has
	GoalDone,   // Who: nr::EFeat, Value: the grade, 1 to 3
	BondUp,     // Who: 0 Dot, 1 Sal, 2 Augie. Value: the bond now
	BondLow,    // the same, and he says so
	HomeGrows,  // the garage has a new step. Value: 2 to 5
	GunGone,    // the police have his gun. Value: nr::EGun
	GunBack,    // he has it again. Value: nr::EGun
	ShopFound,  // he knows now where it is. Who: nr::EStore
	Gift,       // a partner has left something on the shelf. Who: 0 to 2, Value: nr::PartCode, or -1 for scrap
	DeskOpen,   // a page opens. Value: EDesk
	DeskShut,   // and shuts. Value: EDesk
	RangeHit,   // a hit in the lane. Who: target 0 to 2, Value: metres beside its middle
	Count };
struct Event { // To: the other end, where there is one
	EFrom From = EFrom::Own; int What = 0, Who = 0; float X = 0.f, Y = 0.f, Z = 0.f, ToX = 0.f, ToY = 0.f, ToZ = 0.f, Value = 0.f;
	bool bFirst = true;            // Shot: the first ray of this shot. A shotgun sends eight: one bang, one flash, eight tracers
	bool bMine = false;            // HitBody, HitHead, HitPlate: the player did it
	int Step = 0;                  // number of the step since Begin
	bool Is(nr::EJobCue C) const { return From == EFrom::Job && What == int(C); } bool Is(nr::EDriveCue C) const { return From == EFrom::Drive && What == int(C); } bool Is(EOwn C) const { return From == EFrom::Own && What == int(C); }
};

} // namespace nrg
