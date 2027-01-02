// Night Deposit core: the whole pawnshop job, from looking through the window to getting paid.
// The quiet half is Heist; Job owns one and adds masks, guns, police, crew, bags and the car.
//
//   Job J(Setup);            keep it on the heap or static, it cannot be copied
//   each frame: J.Input(In); J.Tick(Dt);  read the public members, EachBody, EachThing;  read and clear J.Cues
//
// Ids: 0 the player, 1 to 99 watchmen, 100 Dot, 101 Sal, 102 Augie, 200 and up police, 400 and up people, 600 and up things.
#pragma once
#include "NRJobFront.h"
#include "NRJobPlan.h"
#include "NRJobTypes.h"
#include "NRWorld.h"
#include <functional>

namespace nr {

namespace jobmap { // where the work is, in the shop's frame
constexpr Pt BackOut{2.75f, 12.05f}, BackIn{2.75f, 10.1f}, BackDoor{2.75f, 11.1f}, FrontOut{2.2f, -1.1f}, FrontIn{2.2f, 0.75f}, FrontDoor{2.2f, -0.2f};
constexpr Pt AlleyFrom{2.75f, 12.5f}; // where a job may begin from rank 8 on, beside SkyOut
constexpr Pt SkyOut{5.6f, 7.0f}, GrateOut{-3.3f, -1.0f}, ClockStand{1.2f, 10.15f}, Battery{-3.65f, 6.0f};
constexpr Pt PileBack{2.3f, 9.6f}, PileFront{2.3f, 1.5f}, CarAlley{4.9f, 14.8f}, CarStreet{0.4f, -8.0f}, ShopMiddle{1.6f, 3.0f}, ClerkAt{-2.5f, 3.4f}, LoudFrom{2.2f, -3.1f}; // LoudFrom: where the loud plan begins
struct Goods { Pt At, Stand; EBag Kind; };
constexpr Goods Rack{{3.72f, 3.15f}, {3.05f, 3.1f}, EBag::Furs}, Wardrobe{{3.945f, 5.35f}, {3.05f, 5.3f}, EBag::Furs}, Window{{3.65f, 1.15f}, {3.05f, 1.15f}, EBag::Furs}, ShelfFront{{-3.85f, 1.7f}, {-3.3f, 1.7f}, EBag::Furs}, ShelfRear{{-3.85f, 4.6f}, {-3.3f, 4.6f}, EBag::Furs};
constexpr Goods Furs[4][2] = {{Rack, Wardrobe}, {Window, Wardrobe}, {ShelfFront, Rack}, {ShelfRear, Window}}; // where the two bags of furs hang: one pair a night
constexpr Goods Shelf[] = {{{-1.7f, 2.2f}, {-0.95f, 2.2f}, EBag::Jewels}, {{-1.7f, 4.04f}, {-0.95f, 3.9f}, EBag::Jewels}, {{1.15f, 4.75f}, {1.15f, 4.05f}, EBag::Jewels}, {{3.72f, 3.15f}, {3.05f, 3.1f}, EBag::Furs}, {{3.945f, 5.35f}, {3.05f, 5.3f}, EBag::Furs}};
}

class Job {
public:
	JobSetup Setup;
	JobTune T;
	Heist H;                      // doors, power, dial, gadgets, weather, watchmen while it is quiet. H.Wren follows Me.
	World W;
	EJobStage Stage = EJobStage::Look;
	Hero Me;
	Mate Crew[3];                 // 0 Dot, 1 Sal, 2 Augie; ids 100 to 102
	std::vector<Cop> Cops;        // the sergeant on the street, and everybody once it is loud
	std::vector<Civ> Civs;
	std::vector<LootBag> Bags;
	std::vector<Counter> Counters;
	std::vector<ParkedBox> Boxes; // squad cars that have arrived or are rolling in
	std::vector<Puff> Gas;
	std::vector<Thrown> Grenades;
	std::vector<Drop> Drops;
	std::vector<Kit> Kits;
	std::vector<JobCue> Cues;     // the view reads and clears these; never more than 400
	Drill Bit;
	JobPlan Twist;                // what differs from night to night, and the small steps between the big ones: NRJobPlan.h
	Front Siege;                  // the police of the job as the player reads them: NRJobFront.h
	float Clock = 0.f, LoudAt = -1.f;
	EWave Phase = EWave::None;
	int Wave = 0;                 // 0 before the first wave
	float PhaseLeft = 0.f;
	bool bLull = false;            // the short breath between two pushes
	bool bPhone = false;           // the captain is on the shop telephone, or waits outside when the line is cut
	int TradesLeft = 0; bool bLastOffer = false; // bLastOffer: the captain has rung in the last push, because one of them was taken there
	float Nerve() const { return Phase == EWave::Assault && Planned > 0.f ? std::clamp(std::min(Fallen / Planned / T.NerveBreaks, WaveFor / T.NerveLeast), 0.f, 1.f) : 0.f; } // 1: the wave breaks now, not before
	int ViewFrom() const { if (Me.bTaken) for (int I = 0; I < 3; ++I) if (Crew[I].Up()) return I; return -1; } // the crew member to look over while the player is under arrest
	Pt Pile() const { return bCarInAlley ? jobmap::PileBack : jobmap::PileFront; } // bags wait here for the car
	ECarState Car = ECarState::None;
	Pt CarAt; float CarYaw = 0.f, CarIn = 0.f; bool bCarInAlley = true; // CarIn: seconds until it is here, or until it leaves
	static constexpr float CarRoll = 6.f, CarFar = 50.f; // for so many seconds, from so many metres away, it can be seen coming
	static Pt CarLane(Pt Stand, float D) { const float K = std::min(1.f, std::fabs(D) / 9.f); return {Stand.X + D, Stand.Y - (Stand.Y > 0.f ? 0.8f * K * K * (3.f - 2.f * K) : 0.f)}; } // the way in and out: D metres before its place, below 0 behind it. In the alley it keeps to the middle until the last metres
	static float LaneYaw(Pt Stand, float D) { return YawOf(CarLane(Stand, D - 0.8f) - CarLane(Stand, D + 0.8f)); }
	float CarLeft() const { const float K = std::clamp(CarIn / CarRoll, 0.f, 1.f); return Car == ECarState::Coming ? CarFar * K * K : 0.f; } // metres still to go
	struct { Pt At; float Out = -1.f, V = 0.f; } Pull; // the car that pulls out when it gets loud: how far it is, below 0 when there is none
	void Sweep(Pt At, Pt Face, float Fast = 0.f); // whoever of the job stands before a moving car steps aside. Fast: its speed, m/s
	bool bCrewHome = false; void HomeAgain(float D);
	void CrewHome();              // no job on: Dot, Sal and Augie are at their places in the garage
	void HandOver();              // the streets take over every car of the job: at the getaway, and for a walk without a job
	bool bPage = false, bRoadblock = false; // bRoadblock: NRDrive.h must put one on the shortest way home
	bool bOpen = true;            // the shop is still open to customers
	bool bCrewIn = false;         // the crew has been called in while it is quiet
	float ClockDue = 90.f; int PunchesLeft = 3;
	bool ClockIsOurs() const { return Stage == EJobStage::Quiet && !WatchmanUp() && !H.Guards.empty(); } // nobody left to punch it but us
	JobResult Result;

	explicit Job(const JobSetup& S);
	Job(const Job&) = delete;
	Job& operator=(const Job&) = delete;

	// ---- what the player does ----
	void Input(const JobInput& I) { In = I; }
	bool SwitchGun(int Slot);
	void Order(EOrder O, Pt At = {});             // Hold and TakeBag use At. While it is quiet, Follow calls the crew in
	bool PickGadget(int Slot) { GadgetSlot = std::max(0, Slot); return GadgetSlot < int(H.Wren.Bag.size()); } // BtnGadget uses H.Wren.Bag[Slot]
	SafeLock::EEvent Dial(int Dir);               // one notch; only while AtDial()
	bool Handle();
	void LeaveDial() { bDialling = false; }
	bool AtDial() const { return bDialling; }
	void Tick(float Dt);

	// ---- for NRDrive.h and the bridge while Stage is Getaway ----
	void SetGetaway(Pt CarNow, float Yaw) { CarAt = CarNow; CarYaw = Yaw; if (Me.bInCar) Me.At = CarNow; for (Mate& M : Crew) if (M.Task == EMate::InCar) M.At = CarNow; }
	void ReachHideout(float LootKept = 1.f);      // pays out
	int ChaseHeat() const { return !Result.bLoud ? 0 : Result.Broken > 0 ? 2 : 3; } // how hot the way home begins: who has beaten back a wave has fewer of them behind him
	float LateCars() const { return T.LateEach * float(std::min(3, Result.Broken)); } // the first police car is there at once, the second so many seconds after it: the men he has beaten are not back on their feet yet
	void GetawayLost(float Kept = 0.f) { if (Stage == EJobStage::Getaway) Lose(ELoss::OnTheWay, Kept); } // caught on the way. Kept: the part of the loot that his partners brought home without him
	float Silence() const { return !Result.bLoud && bPage && Stage == EJobStage::Paid ? T.PayScale * T.QuietPay : 0.f; } // nobody heard it: the same as one wave beaten back, so that a quiet hand earns as well
	float Fined() const { return std::min(0.9f, T.CivPenalty * float(Result.CivHurt) + T.LeftPenalty * float(Result.Left)); } // the part of the pay that is taken off for hurt customers and partners left behind
	float Danger() const { return T.PayScale * T.WavePay * std::min(T.WavePayMost, float(Result.Broken)); } // danger money: a sum for every wave beaten back, paid with the loot, and like the loot a quarter of it is his
	int Aboard() const { int N = 0; for (const Mate& M : Crew) N += M.Task == EMate::InCar; return N; } // partners who sit in the car

	// ---- for the view ----
	JobOffer Nearby() const;
	bool Over() const { return Stage == EJobStage::Paid || Stage == EJobStage::Lost; }
	bool Loud() const { return Stage == EJobStage::Loud; }
	float Busy() const { return Me.Busy.Do == EDo::None ? 0.f : std::min(1.f, Me.BusyFor / std::max(0.01f, Me.Busy.Seconds)); }
	float Suspicion() const { return Stage == EJobStage::Quiet || Stage == EJobStage::Look ? std::max(H.Stage == EStage::Inside ? H.Heat() : 0.f, StreetHeat) : 0.f; }
	bool Hidden() const { return H.Hidden(); }
	float Noise() const { return H.Loudness(); }
	int BagsLoaded() const { int N = 0; for (const LootBag& B : Bags) N += B.bLoaded; return N; }
	int BagsLeft() const;                         // still in the shop or on the ground
	int Helpers() const { int N = 0; for (const Mate& M : Crew) N += M.Up() && M.Task != EMate::InCar; return N; } // partners who can still help him up
	const char* DownSay() const;                  // the line under "You are down"
	int PoliceAlive() const { int N = 0; for (const Cop& C : Cops) N += Fights(C); return N; }
	int Hostages() const { int N = 0; for (const Civ& C : Civs) N += C.Task == ECiv::Tied; for (const Cop& C : Cops) N += C.bTied; return N; }
	bool OneTaken() const { for (const Mate& M : Crew) if (M.Task == EMate::Arrested) return true; return Me.bTaken; }
	bool CanTrade() const;                        // the captain would get somebody for it: one is tied up, or somebody in the shop can still be
	bool TradeNow() const { return bPhone && TradesLeft > 0 && HomeIn < 0.f && !bCivHurt && Hostages() > (OneTaken() ? 0 : 1); } // worth the walk: a partner comes back, or there are enough of them to give one away for time
	bool Someone(Pt From) const;                  // a policeman who can fight is to be seen from there
	bool NearlyOpen() const { return Bit.State != EDrill::None && Bit.Done >= T.PushDrill; } // the last push may begin: they know how far the drill is
	Pt GuardPost() const;                         // where he guards the drill from
	float Harder() const { const float V = T.WaveFirst + T.WaveRise * float(std::clamp(Wave - 1, 0, 3)); return Phase == EWave::Push ? std::min(V, 1.f) : V; } // they get better from wave to wave. The last push is hard by its length and its numbers
	bool Fighting() const { return (Phase == EWave::Assault || (Phase == EWave::Push && !bLull)) && PoliceAlive() > 2; }
	EGoal Goal(Pt& At) const;                     // what to do next and where, as the sign says it: in a fight a line stays long enough to be read
	EGoal Want(Pt& At) const;                     // the same without that: what is right at this very moment
	bool Still(EGoal G) const;                    // that can still be done
	EGoal SignIs = EGoal::None; Pt SignAt; float SignFrom = -99.f;
	const GunDef& Gun() const { return Arms[Me.Slot & 1]; }                        // the gun in his hands with everything that is on it. Which gun it is: Me.Gun[Me.Slot]
	const GunDef& GunIn(int Slot) const { return Arms[Slot & 1]; }
	bool HasSecond() const { return !Lane.bOn && Me.Gun[1] != Me.Gun[0]; }       // one gun and an empty hand: so he begins
	int LowSlot() const { return HasSecond() && (IsPistol(Me.Gun[1]) || !IsPistol(Me.Gun[0])) ? 1 : 0; }                           // what he shoots with when he lies on the ground
	GearShow ShowGear() const { GearShow S; for (int K = 0; K < FitSlots; ++K) S.Fit[K] = float(Lane.bOn ? Lane.Slates[1].F.Kind[K] : Setup.Fits[Me.Slot & 1].Kind[K]); S.Vest = float(int(Setup.Vest)); S.Slot2 = HasSecond(); S.Skill = float(int(SkillNow(0)) | int(SkillNow(1)) << 1 | int(SkillNow(2)) << 2); return S; }
	int SkillOf(int I) const { return std::clamp(Setup.Skill[I], 0, 2); }
	bool SkillNow(int I) const { return SkillOf(I) > 0 && Crew[I].Up() && !bFree && !Over() && (I < 2 || (Mended < SkillJams[SkillOf(2)] && Bit.State != EDrill::Done)); } // he is on his feet, and there is still something in it
	// ---- what he carries. In the free walk it may change: at the bench, at the shelves and in the shooting lane
	bool Refit(const JobSetup& S);                // Gun, Gun2, Fits, Vest, Tricks and Rank of S, full magazines. Only in the free walk
	struct Range { // the shooting lane behind the garage: no mask, no alarm, rounds for nothing. Whoever runs the streets tells them nothing of these shots
		static constexpr Pt From{-71.99f, 19.72f}, Boards[3] = {{-65.99f, 19.17f}, {-62.99f, 18.37f}, {-59.99f, 19.77f}}; static constexpr float Yaw = -1.5708f, Step = 1.f, Low = 0.65f, High = 1.85f, Wide = 0.3f, Neck = 1.48f, Head = 0.13f, Again = 1.3f; // 6, 9 and 12 m. Step: so far he may walk. Again: then the target stands again
		bool bOn = false; Slate Slates[2]; int Hit = -1; float Beside = 0.f, Age = 9.f, Down[3] = {}, Left[3] = {}; // Slates: 0 the fit before, 1 this one. Hit: the target hit last, Beside: metres from its middle, Age: seconds ago. Down: seconds until it stands again
		int Up() const { return (Down[0] <= 0.f) | (Down[1] <= 0.f) << 1 | (Down[2] <= 0.f) << 2; } // bits of those that stand
		float First = 0.f, Last = -9.f; int Row = 0; bool bHit = false, bHead = false, bVoid = false; std::vector<Pt> Holes; EGun Gun = EGun::Alderman, Second = EGun::Alderman; int Mag[2] = {}, Reserve[2] = {}, Slot = 0; // his own things while he is here
	} Lane;
	bool OpenLane(EGun G, const Fit& F);          // he steps to the line with this gun. false: not in the free walk
	void LaneGun(EGun G, const Fit& F);           // another gun or another fit; the slate so far stays to compare
	void ShutLane();

	bool CarHere() const { return Car == ECarState::Here && CarIn <= 0.f; }
	void EachBody(const std::function<void(const Body&)>& F) const; // watchmen, police, crew, people; not the player
	void EachThing(const std::function<void(int Id, EThing Kind, Pt At, float Z, float Yaw, float State)>& F) const;
	std::string ResultJson() const;
	static std::string NamesJson();
	int SpreadWord(GossipNet& City, int Venue, int Night, int Owner, int PhoneLine) const; // run once after the job; returns the facts seen as bits
	float EyeOfMe() const { return Me.Z + (Me.EyeH > 0.f ? Me.EyeH : Me.bDown ? 0.5f : Me.bCrouched ? 0.98f : 1.62f); } // height above the pavement
	// ---- free walking: the open city, on foot in the getaway, and the gray test room. The same body and the same guns as in the job, without its rules.
	bool bFree = false;                           // no offers, no alarm; the mask goes on and off at will
	void OnFoot(float Dt);                        // instead of Tick, or before it while Stage is Getaway
	void OpenRoom();                              // right after the constructor, with Setup.bGray

	// ---- everything below is the machinery; tests may look ----
	static bool Fights(const Cop& C) { return C.bUp && !C.bLeft && C.Task != ECop::Surrender && C.Task != ECop::Leave; }
	static bool CanTie(const Cop& C) { return !C.bTied && !C.bLeft && (C.bUp ? C.Task == ECop::Surrender : C.bOut); } // he has given up, or lies there since the quiet part
	bool WatchmanUp() const { for (const Guard& G : H.Guards) if (G.Up()) return true; return false; }
	bool ThiefUp(int I) const { return I == 0 ? !Me.bDown && !Me.bTaken : Crew[I - 1].Up() && Crew[I - 1].Task != EMate::InCar && (Loud() || bCrewIn); }
	Pt ThiefAt(int I) const { return I == 0 ? Me.At + Pt{std::cos(Me.Yaw), std::sin(Me.Yaw)} * Me.Lean : Crew[I - 1].At; }
	float ThiefTall(int I) const { return I == 0 ? (Me.bDown ? 0.5f : Me.EyeH > 0.f ? Me.EyeH + 0.16f : Me.bCrouched ? 1.15f : 1.78f) : Crew[I - 1].Tall(); }
	void GoLoud(int Why = 0);     // 0 seen, 1 a shot, 2 the clock, 3 the front door, 4 the street
	void HurtMe(float Damage, int By, Pt From);
	template <class Streets> void StreetShots(Streets& D);        // on foot in the city: what the police there hit costs health and armour as in the job. Without health he is not down but taken
	void HurtMate(int I, float Damage, int By);
	void HurtCop(Cop& C, float Damage, EPart Part, Pt From, int By);
	Cop& AddCop(EKind K, Pt At, int Side);
	int SecondsLoud() const { return LoudAt < 0.f ? 0 : int(Clock - LoudAt); }
	float CampFor = 0.f;          // how long the player has stayed in one place while it is loud
	float DamageMine = 0.f, DamageCrew = 0.f, StreetHeat = 0.f;
	bool Reachable(Pt P) const { return W.Free(P, 0.15f) && (W.bGray || !W.Path(P, jobmap::FrontOut).empty()); } // somebody can stand there and walk from there to the shop
	bool HomeOnFoot(Pt Hideout, bool bQuiet, float Dt) { AtHome = Stage == EJobStage::Getaway && !Me.bDown && bQuiet && Me.At.Dist(Hideout) < 6.f ? AtHome + Dt : 0.f; return AtHome >= 1.f; } // who lost the car can still walk in with what he carries, once nobody is after him

private:
	friend struct JobPlan; friend struct Front;
	JobInput In; uint32_t Was = 0;
	Dice Rng;
	bool bDialling = false, bClosing = false, bStaff = false, bBattery = false, bCivHurt = false, bHalf = false, bNear = false, bAsked = false, bLeverUsed = false, bOffered = false, bWind = false, bLineman = false, bBulldogSeen = false, bTradedMe = false, bFirstCall = false;
	GunDef Arms[2];               // both guns as they are fitted
	static constexpr float OneGun = 1.6f, LendWait = 1.5f, LendAgain = 12.f; float LendIn = 0.f; // OneGun: who has only one finds so much more for it. Lend: he has nothing left, and a partner helps out
	int Mended = 0, KitMost = BagUses[0]; bool bSeenHim = false, bBribed = false; float Stood = 0.f; // Mended: jams Augie has mended from afar. bSeenHim: the watchman or the street has seen him before the safe was open
	void Dress();                 // vest, tricks and fitted guns from Setup
	void Arm();
	void StepLane(float Dt);
	int LaneHit(const Ray& R, float& Far, bool& bHead) const;
	int GadgetSlot = 0, NextId = 600, NextCop = 200, PathsLeft = 2, SafeTaken = 0, Misses = 0, SideTurn = 0, SquadLeft = 0, SquadSide = 0, Turn = 0, LateSpawns = 0;
	size_t ToolsRead = 0;
	float MissLeft = -1.f, SpawnIn = 0.f, StepNoise = 0.f, DrillNoise = 0.f, HomeIn = -1.f, GasIn = 0.f, SayIn = 0.f, WhistleIn = 0.f, SirenAt = -1.f, PhoneIn = -1.f, TakenFor = 0.f, InDoor = 0.f, Guest = 0.f, CourageIn = 0.f, Planned = 0.f, Fallen = 0.f, WaveFor = 0.f, PauseLong = 0.f, FirstMore = 0.f, JamFor = 0.f, BeatIn = -1.f;
	Pt CampAt, Rush; int CarSlot = -1;
	std::vector<float> WayIn[2];  // metres on foot from each arrival point to the street door and the alley door
	std::vector<EKind> Queue;     // still to come in this wave
	struct Word { float In; int By, Who; Trace What; };
	std::vector<Word> Words;      // shouts on their way
	std::set<EFact> Facts;

	void Say(EJobCue C, int Who, Pt At, float Z = 1.2f, float Value = 0.f, Pt To = {}, float ZTo = 0.f) { if (Cues.size() < 400) Cues.push_back(JobCue{C, Who, At, Z, To, ZTo, Value}); }
	void Line(int I, ELine L, float Gap = 2.5f);  // crew member I speaks, unless somebody just did
	int NewId() { return NextId++; }
	static void SetPose(Body& B, EPose P) { if (B.Pose != P) { B.Pose = P; B.PoseTime = 0.f; } }
	bool GetPath(Pt A, Pt B, std::vector<Pt>& Out);
	bool WalkOn(Body& B, std::vector<Pt>& Path, float Speed, float Dt);
	void LetGo(Cop& C, float Dt);
	void Apart(float Dt);
	void Rescue(float D); Pt Way(Pt P) const; Pt LastGood; float LostFor = 0.f, AtHome = 0.f, LookIn = 0.f; size_t Asked = 0; bool WasOpen[3] = {}; float OpenedAt[3] = {-9.f, -9.f, -9.f}; // LastGood: where the player last stood well. OpenedAt: when somebody else opened an inner door
	void Around(float D); float Press = 0.f; // how long he has leaned on a friend or a customer who stands in his way
	static void TurnTo(Body& B, Pt Dir, float Step);
	bool Quietly() const { return Stage == EJobStage::Quiet || Stage == EJobStage::Look; }
	void Lose(ELoss Why, float Kept = 0.f); ELoss Reason() const; ELoss NoTrade(ELoss Never) const; int MostHeld = 0; ELoss FellTo = ELoss::NobodyUp; int HitBy = 0; // Reason: why nobody can go on. FellTo: what brought him down last. HitBy: who hit him last, -2 the gas
	void Ears(Pt At, float Loud, int Who);
	// player, NRJobPlayer.h
	void StepMe(float Dt);
	void StepUse(float Dt);
	void Finish(JobOffer O);
	void Shoot();
	void StepGuns(float Dt, bool bCan);
	void Melee();
	void Shout();
	void ThrowBag();
	void UseGadget();
	void DropMe();
	void RaiseMe(float Health);
	Pt Landing(float Far) const;
	LootBag* FindBag(int Id) { for (LootBag& B : Bags) if (B.Id == Id) return &B; return nullptr; }
	int NewBag(EBag K, Pt At);
	float FireRay(const Ray& R, int Who, float Damage, float HeadDamage, const GunDef& G, EGun Kind); // Kind: which gun it is, for the Shot cue. G may be a fitted copy
	// police, NRJobPolice.h
	void StepPolice(float Dt);
	void StepWaves(float Dt);
	void Compose();
	void EndWave(bool bBroken);
	void Fell(const Cop& C, int By);
	void Trade(int With);
	void CallCar();
	static bool Special(EKind K) { return K == EKind::Gasser || K == EKind::Lineman || K == EKind::Marksman || K == EKind::Bulldog; }
	void Spawn(float Dt);
	int BestPost(); int SpawnSpot(int Side, bool bNext = false) const;
	void StepCop(Cop& C, float Dt);
	void LookRound(Cop& C, float Passed);
	void Think(Cop& C);
	void SendTo(Cop& C, Pt To);
	int PickCover(const Cop& C, Pt Where, bool bAway) const;
	void CopFire(Cop& C, float Dt);
	void StepGas(float Dt);
	void ToolsOnCops();
	// crew, NRJobCrew.h
	void StepMate(int I, float Dt);
	void ThinkMate(int I);
	void MateFire(int I, float Dt);
	Pt FollowSpot(int I) const;
	bool Doorway(Pt P) const;
	void DropMate(int I);
	bool Standing() const; bool LastOne(float Dt); float LastFor = 0.f, Breath = 0.f; bool bLastOne = false; /* Breath: he has just got up, so nobody fires at him yet */ // all four on the ground: once in a job one of them gets up again by himself
	// people, clock, drill, car, NRJobPeople.h
	void StepPeople(float Dt);
	void StepClock(float Dt);
	void StepDrill(float Dt);
	void Hinged(float Dt);
	void StepCar(float Dt);
	float Brake(Pt At, Pt Face, float Fast, bool* bMe = nullptr) const;
	float CarHeld = 0.f;
	void StepBags(float Dt);
	void HurtCiv(Civ& C, int By);
	void OpenSafe();
	void Pay(float Kept);
	std::vector<float> Fallen_;   // seconds until a target of the test room stands up again
};

inline void Job::Hinged(float Dt) { // doors, the safe, the fuse box and the grate, and he steps out of their way
	W.bSafeOpen = H.bSafeOpened; W.bGrateOpen = H.WayOpened[size_t(EWay::Grate)]; W.bDrill = Bit.bPlaced; const bool bMe = !Me.bInCar && !Me.bTaken; W.Swing(Dt, bMe ? &Me.At : nullptr);
	if (const Pt By = bMe && Me.Climb <= 0.f ? W.Aside(Me.At, Dt) : Pt{}; By.X != 0.f || By.Y != 0.f) Me.At = W.Walk(Me.At, By, Me.Z, 1.15f);
}
inline void Job::OnFoot(float Dt) {
	bFree = true; if (W.bGray) { W.Rolls(0, {}); W.Stands(0, {}); } // people and cars of the job who only stand there are still solid
	for (Dt = std::clamp(Dt, 0.f, 0.5f); Dt > 1e-6f; Dt -= 0.05f) {
		const float D = std::min(Dt, 0.05f); if (Stage != EJobStage::Getaway) Clock += D; ++Turn; if (!W.bGray) Around(D); StepMe(D); if (Lane.bOn) StepLane(D); Hinged(D); StepBags(D);
		if (!W.bGray) { Apart(D); Rescue(D); if (bCrewHome) HomeAgain(D); continue; }
		for (int K = 0; K <= LowSlot(); ++K) Me.Reserve[K] = Arms[K].Reserve;
		for (size_t K = 0; K < Cops.size(); ++K) { Cop& C = Cops[K]; C.PoseTime += D; C.HitAgo += D; if (C.bUp) { Fallen_[K] = 2.f; continue; } if ((Fallen_[K] -= D) <= 0.f) { C.bUp = true; C.Health = 75.f; C.Pose = EPose::Stand; C.PoseTime = 0.f; } }
		Drops.clear();
	}
}
inline void Job::OpenRoom() { // targets are police who never move: the guns, the hits and the marks are those of the game
	Civs.clear(); Cops.clear(); H.Guards.clear(); H.bRaining = H.bTrain = false; Counters.clear(); Boxes.clear(); for (Mate& M : Crew) M.Task = EMate::Arrested; bFree = true; bOpen = false; Me.bMasked = true; Stage = EJobStage::Quiet;
	for (const auto& Q : graymap::Targets) { Cop& C = AddCop(EKind::Patrolman, Pt{Q.X, Q.Y}, 0); C.Id = 900 + int(Cops.size()) - 1; C.Face = Pt{0.f, -1.f}; C.Pose = EPose::Stand; C.Gun = -1; } Fallen_.assign(Cops.size(), 0.f); HandOver();
	for (const auto& B : graymap::Bags) NewBag(EBag(B.Kind), Pt{B.At.X, B.At.Y});
	const auto& S = graymap::Stations[0]; Me.At = Me.Last = Pt{S.X, S.Y}; Me.Z = 0.f; Me.Yaw = S.Yaw;
}

} // namespace nr
#include "NRJobPlayer.h"
#include "NRJobPolice.h"
#include "NRJobCrew.h"
#include "NRJobPeople.h"
