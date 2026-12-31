// Night Deposit core: cars with weight, the living street, heat, pursuit, small scores and secrets.
//
//   Drive D(World, Seed, Level);         keep it on the heap or static, it cannot be copied
//   each frame: D.SetFoot(...) or D.Wheel = {...};  D.Tick(Dt);  read the public members or PutCars, PutPeople;  read and clear D.Cues
//
// Metres, seconds, radians. Yaw as in Heading(): 0 looks along +y and it grows counterclockwise. The art has its nose at +x, so its turn is Yaw + 90 degrees.
// Steer +1 turns counterclockwise. The rules run in fixed steps of 1/60 s (tyres and walls 1/120 s); Shown() blends between steps for the view.
#pragma once
#include "NRHeist.h"
#include "NRWorld.h"
#include <cstring>

namespace nr {

inline float Dot(Pt A, Pt B) { return A.X * B.X + A.Y * B.Y; }
inline float Cross(Pt A, Pt B) { return A.X * B.Y - A.Y * B.X; }
inline Pt LeftOf(Pt A) { return Pt{-A.Y, A.X}; }
inline Pt Ahead(float Yaw) { return Pt{-std::sin(Yaw), std::cos(Yaw)}; }
inline float YawOf(Pt D) { return std::atan2(-D.X, D.Y); }
inline float Turned(float A) { while (A > 3.14159265f) A -= 6.2831853f; while (A < -3.14159265f) A += 6.2831853f; return A; }
inline float Toward(float A, float B, float Step) { return A < B ? std::min(B, A + Step) : std::max(B, A - Step); }
inline Pt Blend(Pt A, Pt B, float T) { return A + (B - A) * T; }

// ---------------------------------------------------------------- names
#define NR_DRIVE_CUES(X) \
	X(EngineStart) X(EngineStop) X(GearShift) X(Skid) X(CrashWall) X(CrashCar) X(Kerb) X(Horn) X(CarDoor) X(CarTaken) X(CarSmokes) X(CarDead) X(CarHit) \
	X(PersonHit) X(PersonDives) X(PersonScreams) X(PersonGreets) X(PersonCalls) X(CallDone) X(CallStopped) X(RunOver) \
	X(Whistle) X(CallBox) X(HeatUp) X(HeatDown) X(OutOfSight) X(SeenAgain) X(Tip) X(SirenOn) X(SirenOff) X(SquadJoins) X(SquadWrecked) X(RoadblockSet) X(SawhorseBreaks) \
	X(OfficerAims) X(OfficerFires) X(CrewFires) X(OfficerOut) X(BoxedIn) X(ForcedOut) X(Arrested) X(NotWhileSeen) X(Delivered) X(SignalChange) \
	X(ScoreStart) X(EyesAway) X(EyesBack) X(ScoreTake) X(ScoreDone) X(ScoreFailed) X(TruckStops) X(TruckLeaves) \
	X(PhoneRings) X(PhoneAnswered) X(Honk) X(TwoKnocks) X(ClockChimes) X(MysteryStep) X(MysteryWrong) X(SecretFound)
#define X(N) N,
enum class EDriveCue : int { NR_DRIVE_CUES(X) Count };
#undef X
#define X(N) #N,
constexpr const char* DriveCueNames[] = {NR_DRIVE_CUES(X)};
#undef X
struct DriveCue { EDriveCue What; int Who = 0; Pt At; float Value = 0.f; };

enum class EAuto : uint8_t { Sedan, Maroon, Taxi, Squad, Truck, Getaway, Count }; // the first five as in the district map
enum class EDriver : uint8_t { None, Traffic, Police, Player };
enum class ERole : uint8_t { None, Chase, Pass, Flank, Block, Sweep };           // Block: standing across the road
enum class EMood : uint8_t { Calm, Panic, Duck };
enum class EWant : uint8_t { Walk, Wait, Shelter, Window, Greet, Cross, Dive, Flee, Cower, Call, Down, CheckIn, Hunt, Aim, Carry };
enum class ECrime : uint8_t { Mask, CarTheft, RanOver, Gunfire, RamPolice, Robbery, OfficerHurt, BigJob };
enum class EGetaway : uint8_t { None, Running, OnFoot, Delivered, Arrested };
enum class EScore : uint8_t { CafeTill, HotelDesk, Newsstand, Truck };
enum class EScoreState : uint8_t { Ready, Running, Done, Spoiled };
enum class ESecret : uint8_t { Place, Interaction, Story, Joke, Mystery };

inline constexpr int MostMoves = 16; // so many pulls, back and forth, a driver plans at most
struct AutoDef { const char* Name; float Long, Wide, Mass, Pull, Top, Brake, Grip, Tough, Soft; }; // half sizes in m, kg, m/s2, m/s, m/s2; Soft: how much the body leans
constexpr AutoDef AutoDefs[] = {
	{"Black sedan", 2.66f, 0.96f, 1720.f, 4.9f, 27.f, 8.6f, 1.f, 1.f, 1.f},
	{"Maroon sedan", 2.66f, 0.96f, 1700.f, 5.1f, 28.f, 8.6f, 1.f, 1.f, 1.f},
	{"Taxi", 2.66f, 0.96f, 1780.f, 4.7f, 26.f, 8.4f, 0.98f, 1.1f, 1.1f},
	{"Squad car", 2.66f, 0.96f, 1850.f, 5.5f, 29.f, 9.f, 1.02f, 1.2f, 0.9f},
	{"Delivery truck", 3.f, 1.08f, 2700.f, 3.3f, 20.f, 7.f, 0.88f, 1.7f, 1.35f},
	{"Getaway sedan", 2.66f, 0.96f, 1760.f, 5.9f, 30.f, 9.2f, 1.05f, 1.5f, 0.95f}};

// what lies under the tyres: road, pavement, alley stone. Sideways and braking grip in m/s2, and how high the bumps are in m
struct Paving { float Dry, Wet, Rough; };
constexpr Paving Pavings[] = {{11.2f, 9.2f, 0.008f}, {11.f, 9.f, 0.006f}, {10.6f, 8.4f, 0.022f}};
struct Track { Pt A, B; };                       // one pair of tram rails, by its middle line

struct Controls { float Throttle = 0.f, Steer = 0.f; bool bHand = false, bHorn = false; };

struct Auto {
	int Id = 0;
	EAuto Model = EAuto::Sedan;
	EDriver By = EDriver::None;
	ERole Role = ERole::None;
	EMood Mood = EMood::Calm;
	Pt At, V, Was;
	float Yaw = 0.f, Spin = 0.f, YawWas = 0.f;
	Controls In;
	float Health = 1.f;                          // 0: the engine is dead for good
	int Bags = 0;
	float Shoved = 0.f;                          // somebody pushes it with his engine: off the brake, it rolls out of the way
	bool bWarrant = false;                       // taken by the player: hot goods
	// for the view and the ear
	float Steer = 0.f, WheelTurn = 0.f;          // front wheel angle, rolled angle of the wheels
	float Roll = 0.f, Pitch = 0.f, Heave = 0.f;  // of the body on its springs: Roll > 0 leans to its right, Pitch > 0 nose up, Heave is its height in m (road -0.13, pavement 0)
	float ZF = 0.f, ZR = 0.f, TurnR = 0.f;       // height under the front and the back wheels, rolled angle of the back wheels (they lock under the handbrake)
	float Tip = 0.f, TipV = 0.f, Upset = 0.f;    // the whole car on two wheels, on its side (1.57) or on its roof (3.14); > 0 over its right side. Upset: how long it has lain there
	float Slip = 0.f, FrontSlip = 0.f;           // 0 grips, 1 slides fully
	float Throttle = 0.f, Rpm = 0.15f; int Gear = 1; float Shift = 0.f; // Gear -1 reverse
	float Impact = 0.f; Pt ImpactFrom;           // m/s of the last hit, fading; where it came from, in the car's frame (x right, y forward)
	float Braking = 0.f; bool bLamps = true, bSiren = false, bSleep = false, bGhost = false, bGuest = false; // bGhost: this place in the list is free. bGuest: a standing car of the job, which shows it and drives it away itself; here it is only something hard in the road
	int Surface = 0;                             // 0 road, 1 pavement, 2 alley or yard
	// thinking
	int Leg = -1, NextLeg = -1, Granted = -1; float S = 0.f, Off = 0.f, OffTo = 0.f, Pace = 1.f, Blocked = 0.f, Halt = 0.f, MoodLeft = 0.f, NextHorn = 0.f, Waited = 0.f, Still = 0.f, Back = 0.f, BackSteer = 0.f, OnRole = 0.f, NextFire = 3.f, Tell = 0.f, Dodge = 0.f, SkidFor = 0.f, Jam = 0.f, Sees = 0.f, Age = 0.f, StopIn = 30.f, Crash = 0.f, Astray = 0.f;
	int BlockedBy = -1, Crew = 0, Stand = -1;    // Crew: officers still inside. Stand: number of its place in World::Cars() while it stands
	Pt StoodAt; float StoodYaw = 0.f; bool bStamped = false;
	float Made = 0.f, Most = 0.f, Idle = 0.f, Sat = 0.f, NextPlan = 0.f, Move[MostMoves] = {}, MoveSteer[MostMoves] = {}, MoveFor = 0.f, Shy = 0.f, Rest = 0.f; int Hid = 0, Tries = 0; bool bPass = false, bFine = false; Pt IdleAt, SatAt; // traffic. bFine: its last search found nothing, the next one goes in small steps and may nudge a parked car. Sat: seconds within three metres of one place, NextPlan: until it thinks hard again. Made: metres gained along its lanes, Most: the most so far, Idle: seconds since it gained two more. Move: the metres still to go of a shunt (below 0 backwards), first the last one. bPass: it goes round something that stands in its lane, until Dodge. Shy: seconds in which it will not overtake again, Rest: in which it leaves the room it has just made to others. Hid: how often in a row he could not see it
	float RollV = 0.f, PitchV = 0.f, HeaveV = 0.f, Along = 0.f, HF = 0.f, HR = 0.f, GripF = 1.f, GripR = 1.f, Graze = 0.f, Turnabout = 0.f; // HF, HR: ground the wheels climb to. Graze: the nose scrapes along something
	Pt Anchor, FreeTo, FreeFrom; float AnchorYaw = 0.f, Stuck = 0.f, Freeing = 0.f, FreeFor = 0.6f, FreeYaw = 0.f, FreeWas = 0.f; // getting unstuck: seconds left of this move, how long it takes, from where to where
	struct Pose { float Roll = 0.f, Pitch = 0.f, Heave = 0.f, ZF = 0.f, ZR = 0.f, Tip = 0.f, Steer = 0.f; } Bent; // how it stood one step ago, for the view
	float Speed() const { return Dot(V, Ahead(Yaw)); }
};

struct Walker {
	int Id = 0, Look = 0, Kind = 7;              // Kind as in the bridge: 7 man, 8 woman, 1 patrolman. Look: which clothes
	Pt At, Was, V, Face{0.f, -1.f};
	EWant Want = EWant::Walk;
	float Left = 0.f, Pace = 1.35f, Side = 0.f, NextIdea = 10.f, Age = 0.f, WantAge = 0.f, Stuck = 0.f, Notice = 0.f, NextCheck = 60.f, NextPath = 0.f, Fear = 0.f;
	float Real = 1.f, Held = 0.f, Slow = 0.f; Pt SlowAt;  Pt Last;       // how fast he really gets on, whatever his legs do; how long he has waited for a car
	int From = 0, To = 0, Way = -1, Pal = -1, Car = -1; // Way: pavement; Car: the squad car or truck he belongs to
	bool bUmbrella = false, bUsed = true, bWitness = false, bCarrying = false;
	Pt Goal, Danger; std::vector<Pt> Path; ECrime Saw = ECrime::Mask;
	std::vector<Pt> Turn; Pt TurnTo; float NextTurn = 0.f; bool bShutIn = false; // bShutIn: cars stand all round him, nobody gets in or out
	// an officer on the hunt: his way round the cars that stand between him and TurnTo, and when he may think it over again
	bool Police() const { return Kind == 1; }
	int Pose() const {                           // numbers of the bridge
		const float Go = Len(V);
		switch (Want) {
		case EWant::Down: return Left > 3.f ? 12 : 11;
		case EWant::Cower: return 20; case EWant::Call: case EWant::CheckIn: return Path.empty() && Go < 0.2f ? 18 : 1; case EWant::Aim: return 3; case EWant::Carry: return Go > 0.2f ? 16 : 15;
		default: return Go > 2.4f ? 2 : Go > 0.2f ? 1 : 0;
		}
	}
};

struct Sawhorse { Pt At, V; float Yaw = 0.f, Spin = 0.f; bool bBroken = false; };
struct Roadblock { bool bUp = false; Pt At, Across; float Left = 0.f; int Car = -1, N = 0; Sawhorse Horse[4]; };
struct Score { EScore Kind; const char* Name; const char* Idea; Pt At; EScoreState State = EScoreState::Ready; float T = 0.f, Got = 0.f, Need = 6.f; int Pay = 40, Paid = 0; bool bEyes = true, bWarned = false; float Turn = 4.f, Caught = 0.f; int Who = -1; };
struct Secret { ESecret Kind; const char* Name; const char* Text; Pt At; bool bFound = false; int Step = 0; float T = 0.f; };
struct Foot { Pt At, Face{0.f, 1.f}; float Speed = 0.f; bool bMasked = false, bGun = false, bUse = false; };
struct ChaseCam { Pt Eye, Look; float EyeZ = 1.9f, LookZ = 1.1f, Fov = 62.f, Roll = 0.f, Shake = 0.f; bool bSet = false; };

struct DriveTune {
	int Traffic = 12, People = 24, Beat = 2, FirstCars = 2, GateHeat = 2, Squads = 3; // GateHeat: the garage opens at this heat or less. Squads: police cars after you at the same time
	float Pace = 1.f, Room = 4.f, BoxNear = 9.f, Dispatch = 6.f, Sight = 50.f, Ram = 1.f, AimTell = 0.7f, HitChance = 0.34f, CarHurt = 1.f, LoseAfter = 15.f, OutBefore = 5.f, ForceOut = 8.f, Away = 90.f, ShutAfter = 8.f, BlockEvery = 38.f, Corner = 7.3f, React = 0.35f, Shock = 1.1f, Slips = 0.25f, Top = 20.5f;
	static DriveTune For(EHardness H) {
		DriveTune T;
		if (H == EHardness::Easy) { T.Pace = 0.9f; T.Dispatch = 9.f; T.Sight = 42.f; T.Ram = 0.6f; T.AimTell = 1.f; T.HitChance = 0.22f; T.CarHurt = 0.7f; T.LoseAfter = 13.f; T.Away = 70.f; T.OutBefore = 3.f; T.ForceOut = 10.f; T.Squads = 2; T.Room = 5.f; T.BlockEvery = 60.f; T.Corner = 6.8f; T.React = 0.5f; T.Shock = 1.6f; T.Slips = 0.35f; T.Top = 18.5f; T.FirstCars = 1; }
		if (H == EHardness::Hard) { T.Pace = 1.06f; T.Dispatch = 4.f; T.Sight = 60.f; T.Ram = 1.35f; T.AimTell = 0.55f; T.HitChance = 0.42f; T.CarHurt = 1.25f; T.LoseAfter = 17.f; T.Away = 110.f; T.GateHeat = 1; T.OutBefore = 6.f; T.ForceOut = 6.5f; T.Room = 3.5f; T.BlockEvery = 26.f; T.Corner = 8.2f; T.React = 0.22f; T.Shock = 0.7f; T.Slips = 0.12f; T.Top = 23.5f; }
		return T;
	}
};

// ---------------------------------------------------------------- the ground: how far it is to the nearest wall
class Ground {
public:
	static constexpr float Cell = 0.25f;
	float X0 = 0.f, Y0 = 0.f; int NX = 0, NY = 0;

	template <class F> void Bake(float MinX, float MinY, float MaxX, float MaxY, F&& Free) {
		X0 = MinX; Y0 = MinY; NX = int((MaxX - MinX) / Cell) + 1; NY = int((MaxY - MinY) / Cell) + 1;
		const size_t N = size_t(NX) * size_t(NY); std::vector<uint8_t> Wall(N); std::vector<float> In(N), Out(N);
		for (int Y = 0; Y < NY; ++Y) for (int X = 0; X < NX; ++X) Wall[I(X, Y)] = X < 1 || Y < 1 || X >= NX - 1 || Y >= NY - 1 || !Free(Mid(X, Y));
		for (size_t K = 0; K < N; ++K) { Out[K] = Wall[K] ? 0.f : 1e9f; In[K] = Wall[K] ? 1e9f : 0.f; }
		Spread(Out); Spread(In); D.resize(N);
		for (size_t K = 0; K < N; ++K) D[K] = int16_t(std::clamp((std::sqrt(Out[K]) - std::sqrt(In[K]) + (Wall[K] ? 0.5f : -0.5f)) * Cell * 100.f, -3000.f, 3000.f));
	}
	float At(Pt P) const { // metres to the nearest wall, negative inside one
		const float X = std::clamp((P.X - X0) / Cell - 0.5f, 0.f, float(NX) - 1.01f), Y = std::clamp((P.Y - Y0) / Cell - 0.5f, 0.f, float(NY) - 1.01f);
		const int A = int(X), B = int(Y); const float U = X - float(A), W = Y - float(B); const int16_t* Q = &D[I(A, B)];
		return ((float(Q[0]) * (1.f - U) + float(Q[1]) * U) * (1.f - W) + (float(Q[NX]) * (1.f - U) + float(Q[NX + 1]) * U) * W) * 0.01f;
	}
	Pt Normal(Pt P) const { const float H = 0.3f; return Norm(Pt{At(P + Pt{H, 0.f}) - At(P - Pt{H, 0.f}), At(P + Pt{0.f, H}) - At(P - Pt{0.f, H})}); }
	bool Clear(Pt A, Pt B, float R) const { // may something of this radius go straight from A to B?
		const float L = A.Dist(B); const Pt S = L > 1e-4f ? (B - A) * (1.f / L) : Pt{};
		for (float T = 0.f;;) { const float Q = At(A + S * T); if (Q < R) return false; if (T >= L) return true; T = std::min(L, T + std::max(0.2f, Q - R)); }
	}
	float Reach(Pt A, Pt Dir, float R, float Max) const { for (float T = 0.f; T < Max;) { const float Q = At(A + Dir * T); if (Q < R) return T; T += std::max(0.2f, Q - R); } return Max; }

private:
	std::vector<int16_t> D;
	size_t I(int X, int Y) const { return size_t(Y) * size_t(NX) + size_t(X); }
	Pt Mid(int X, int Y) const { return Pt{X0 + (float(X) + 0.5f) * Cell, Y0 + (float(Y) + 0.5f) * Cell}; }
	void Spread(std::vector<float>& G) const { // exact squared distance, in cells
		const int M = std::max(NX, NY); std::vector<float> F(static_cast<size_t>(M)), Z(static_cast<size_t>(M) + 1), R(static_cast<size_t>(M)); std::vector<int> V(static_cast<size_t>(M));
		const auto Line = [&](int N) {
			int K = 0; V[0] = 0; Z[0] = -1e9f; Z[1] = 1e9f;
			for (int Q = 1; Q < N; ++Q) {
				float S;
				for (;;) { const int P = V[size_t(K)]; S = ((F[size_t(Q)] + float(Q) * float(Q)) - (F[size_t(P)] + float(P) * float(P))) / float(2 * Q - 2 * P); if (S > Z[size_t(K)] || K == 0) break; --K; }
				if (S <= Z[size_t(K)]) { V[size_t(K)] = Q; Z[size_t(K) + 1] = 1e9f; continue; }
				++K; V[size_t(K)] = Q; Z[size_t(K)] = S; Z[size_t(K) + 1] = 1e9f;
			}
			K = 0; for (int Q = 0; Q < N; ++Q) { while (Z[size_t(K) + 1] < float(Q)) ++K; const float E = float(Q - V[size_t(K)]); R[size_t(Q)] = E * E + F[size_t(V[size_t(K)])]; }
		};
		for (int X = 0; X < NX; ++X) { for (int Y = 0; Y < NY; ++Y) F[size_t(Y)] = G[I(X, Y)]; Line(NY); for (int Y = 0; Y < NY; ++Y) G[I(X, Y)] = R[size_t(Y)]; }
		for (int Y = 0; Y < NY; ++Y) { for (int X = 0; X < NX; ++X) F[size_t(X)] = G[I(X, Y)]; Line(NX); for (int X = 0; X < NX; ++X) G[I(X, Y)] = R[size_t(X)]; }
	}
};

// ---------------------------------------------------------------- where a car can go: 2 m squares, each with its roomiest point
class Streets {
public:
	static constexpr float Cell = 2.f;
	float X0 = 0.f, Y0 = 0.f; int NX = 0, NY = 0;
	std::vector<Pt> Best; std::vector<uint8_t> Kind, Shut; std::vector<std::array<float, 8>> Cost; // Kind 255: no car fits; Shut: behind a roadblock
	static constexpr int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1}, DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};

	template <class F> void Build(const Ground& G, F&& KindOf) {
		X0 = G.X0; Y0 = G.Y0; NX = int(float(G.NX) * Ground::Cell / Cell); NY = int(float(G.NY) * Ground::Cell / Cell);
		const size_t N = size_t(NX * NY); Best.resize(N); Kind.assign(N, 255); Shut.assign(N, 0); Cost.assign(N, {}); std::vector<float> Room(N);
		for (int Y = 0; Y < NY; ++Y) for (int X = 0; X < NX; ++X) {
			float Top = -9.f; Pt P;
			for (int B = 0; B < 5; ++B) for (int A = 0; A < 5; ++A) { const Pt Q{X0 + (float(X) + (float(A) + 0.5f) / 5.f) * Cell, Y0 + (float(Y) + (float(B) + 0.5f) / 5.f) * Cell}; const float M = std::min(2.6f, G.At(Q)) - 0.02f * (std::fabs(float(A) - 2.f) + std::fabs(float(B) - 2.f)); if (M > Top) { Top = M; P = Q; } }
			const size_t K = size_t(Y * NX + X); Best[K] = P; Room[K] = Top; if (Top > 1.25f) Kind[K] = uint8_t(KindOf(P));
		}
		for (int Y = 0; Y < NY; ++Y) for (int X = 0; X < NX; ++X) for (int D = 0; D < 8; ++D) {
			const size_t K = size_t(Y * NX + X); Cost[K][size_t(D)] = 0.f; const int U = X + DX[D], W = Y + DY[D]; if (U < 0 || W < 0 || U >= NX || W >= NY) continue;
			const size_t O = size_t(W * NX + U); if (Kind[K] == 255 || Kind[O] == 255 || !G.Clear(Best[K], Best[O], 1.12f)) continue;
			Cost[K][size_t(D)] = Best[K].Dist(Best[O]) * (1.f + 0.35f * std::max(0.f, 2.4f - Room[O]) + (Kind[O] == 1 ? 1.5f : Kind[O] == 2 ? 0.55f : 0.f));
		}
	}
	// standing cars, 0.5 m squares, widened by half a car
	std::vector<uint8_t> Stood; int SX = 0, SY = 0;
	int At(Pt P) const { const int X = int((P.X - X0) * 2.f), Y = int((P.Y - Y0) * 2.f); return X < 0 || Y < 0 || X >= SX || Y >= SY ? -1 : Y * SX + X; }
	bool Taken(Pt P) const { const int K = At(P); return K >= 0 && Stood[size_t(K)] > 0; }
	bool Clear(Pt A, Pt B) const { const float L = A.Dist(B); const int N = std::max(1, int(L / 0.6f)); for (int K = 0; K <= N; ++K) if (Taken(A + (B - A) * (float(K) / float(N)))) return false; return true; }
	template <class F> void Stamp(Pt Mid, float R, int By, F&& Gap) { if (Stood.empty()) { SX = NX * 4; SY = NY * 4; Stood.assign(size_t(SX * SY), 0); } for (float Y = -R; Y <= R; Y += 0.5f) for (float X = -R; X <= R; X += 0.5f) { const int K = At(Mid + Pt{X, Y}); if (K < 0) continue; const Pt P{X0 + (float(K % SX) + 0.5f) * 0.5f, Y0 + (float(K / SX) + 0.5f) * 0.5f}; if (Gap(P) < 1.12f) Stood[size_t(K)] = uint8_t(int(Stood[size_t(K)]) + By); } }
	int Of(Pt P) const { // the square of a point, or the nearest one a car can stand on
		const int X = std::clamp(int((P.X - X0) / Cell), 0, NX - 1), Y = std::clamp(int((P.Y - Y0) / Cell), 0, NY - 1);
		if (Kind[size_t(Y * NX + X)] != 255) return Y * NX + X;
		int Top = Y * NX + X; float D = 1e9f;
		for (int R = 1; R < 9 && D > 1e8f; ++R) for (int B = std::max(0, Y - R); B <= std::min(NY - 1, Y + R); ++B) for (int A = std::max(0, X - R); A <= std::min(NX - 1, X + R); ++A) if (Kind[size_t(B * NX + A)] != 255) { const float Q = Best[size_t(B * NX + A)].Dist(P); if (Q < D) { D = Q; Top = B * NX + A; } }
		return Top;
	}
};

class Flow { // the way to one goal from everywhere, worked out a little in each step
public:
	void Aim(const Streets& M, Pt To_) { if (Work.empty()) { Work.assign(M.Best.size(), {1e9f, -1}); Live = Work; Open.reserve(4096); } if (bBusy) return; Start(M, To_); }
	void Start(const Streets& M, Pt To_) { Work.assign(M.Best.size(), {1e9f, -1}); Open.clear(); const int G = M.Of(To_); Work[size_t(G)] = {0.f, G}; Open.push_back({0.f, G}); Next = To_; bBusy = true; }
	void Step(const Streets& M, int Budget) {
		if (!bBusy) return;
		for (; Budget > 0 && !Open.empty(); --Budget) {
			std::pop_heap(Open.begin(), Open.end(), Later); const auto [C, K] = Open.back(); Open.pop_back(); if (C > Work[size_t(K)].Cost) continue;
			for (int D = 0; D < 8; ++D) { const float W = M.Cost[size_t(K)][size_t(D)]; if (W <= 0.f) continue; const int O = K + Streets::DX[D] + Streets::DY[D] * M.NX; if (M.Shut[size_t(O)] || M.Taken(M.Best[size_t(O)])) continue; if (C + W < Work[size_t(O)].Cost) { Work[size_t(O)] = {C + W, K}; Open.push_back({C + W, O}); std::push_heap(Open.begin(), Open.end(), Later); } }
		}
		if (Open.empty() || (Most > 0.f && Open.front().first > Most)) { Open.clear(); std::swap(Work, Live); Goal = Next; bBusy = false; bReady = true; }
	}
	void Finish(const Streets& M) { while (bBusy) Step(M, 1 << 20); }
	bool Ready() const { return bReady; }
	bool Busy() const { return bBusy; }
	float Far(int K) const { return Live[size_t(K)].Cost; }
	int To(int K) const { return Live[size_t(K)].Next; }
	Pt Goal; float Most = 0.f;                   // Most: how far from the goal it is worth knowing the way; 0: everywhere
private:
	struct Node { float Cost; int Next; };
	static bool Later(const std::pair<float, int>& A, const std::pair<float, int>& B) { return A.first > B.first || (A.first == B.first && A.second > B.second); }
	std::vector<Node> Work, Live; std::vector<std::pair<float, int>> Open; bool bBusy = false, bReady = false; Pt Next;
};

// ----------------------------------------------------------------
class Drive {
public:
	static constexpr float H = 1.f / 60.f, Reach = 1.35f, EnterTime = 1.2f, LeaveTime = 0.6f, Wheelbase = 3.2f;
	static constexpr size_t MostWalkers = 44, MostCars = 120;
	struct Leg { Pt P[9]; float S[9]; int N = 0; float Long = 0.f, Speed = 10.f; int From = -1, To = -1, J = -1; bool bNorthSouth = false, bTurn = false, bLeft = false, bRoad = false, bShut = false; int Turn[3] = {-1, -1, -1}; std::vector<int> Hits; };
	struct Corner { Pt At; std::vector<int> To; }; // walking graph
	struct Pavement { int A, B, J; bool bNorthSouth, bCross; };

	World& W; DriveTune T; EHardness Level; Ground Flat; Streets Map; Flow Hunt, Cut, Home;
	std::vector<Auto> Cars; std::vector<Walker> People; std::vector<DriveCue> Cues; // the view clears Cues; never more than 300
	std::vector<Leg> Legs; std::vector<int> RoadLegs; std::vector<Corner> Corners; std::vector<Pavement> Paths;
	std::vector<std::pair<int, int>> Meets;      // who greeted whom since the last clear, for the city's memory
	Roadblock Block; ChaseCam Cam; Score Scores[4]; Secret Secrets[5];
	Foot Me; Controls Wheel; int Mine = -1, HisCar = -1;      // the car the player sits in, or -1; the id of the one he drove last: it waits for him
	bool bRain = true, bTrain = false, bCrewAboard = false, bDispatch = true, bRoadblockExpected = false; // bDispatch off: no squad cars, and neither patrol cars nor patrolmen join in: NRJob.h sends its own police
	float Clock = 0.f, Alpha = 1.f, Wet = 1.f;
	int Heat = 0; float Known = 0.f, Unseen = 99.f, Cool = 0.f; bool bSeen = false, bNewFace = false; Pt LastSeen, LastV;
	EGetaway Getaway = EGetaway::None; Pt Hideout{-90.f, 24.f}, HideoutFace{1.f, 0.f}; float Boxed = 0.f, AtHome = 0.f, Entering = 0.f, Leaving = 0.f, ChaseFor = 0.f, Indoors = 0.f; int EnterCar = -1, LostBags = 0, Carried = 0;
	std::vector<Track> Rails;                    // tram rails; none in the district so far
	int Everywhere = -1;                         // for tests: the same ground (0 road, 1 pavement, 2 alley) all over
	int Recycled = 0;                            // traffic taken away unseen because it was stuck or wrecked
	Pt Booth, CallBoxes[2], LeaveFrom;            // LeaveFrom: where he sat, for the view's glide while Leaving > 0
	 float BoothRings = 0.f, NextRing = 60.f;

	Drive(World& InWorld, uint32_t Seed, EHardness L);
	Drive(const Drive&) = delete;
	Drive& operator=(const Drive&) = delete;

	// ---- the player ----
	void SetFoot(Pt At, Pt Face, float Speed, bool bMasked, bool bGun, bool bUse = false) { if (Mine < 0) { Me.At = At; Me.Face = Face; Me.Speed = Speed; } Me.bMasked = bMasked; Me.bGun = bGun; Me.bUse = bUse; bStillHeld = bStillHeld && bUse; } // bStillHeld: the press that got him out is not yet let go, it does not put him in again
	int CarNear(Pt P) const;                     // the car whose door is within reach, or -1
	bool Settled() const { return Clock - SeatedAt > 0.5f; } // a key pressed in the moment he sits down does not get him out again
	float Enter(float Dt);                       // hold: 0..1; at 1 the player sits in the car
	bool Lifting() const { return Mine >= 0 && Nook.bOver && Cars[size_t(Mine)].Freeing > 0.f; } // the player's car is being lifted over a post, the last way out of a place that is shut all round
	bool CanLeave() const { return Mine >= 0 && Len(Cars[size_t(Mine)].V) < 8.f && Cars[size_t(Mine)].Freeing <= 0.f && Leaving <= 0.f; } // not at speed and not while the car is still sliding out of a wall
	bool Away(Pt P) const;
	bool Leave();                                // Me.At glides to the pavement side within LeaveTime
	int StartGetaway(Pt At, float Yaw, int Bags, int FirstHeat); // makes the crew's car, seats the player, returns its index
	void SeatIn(int Car);
	void Gunshot(Pt At, bool bMine = true);      // people panic, police hear it
	int ShootAt(Pt From, Pt Dir, float Range, float Damage, bool bMine = true); // hits cars and people outside; returns id of the car (+1000: a person), -1 for nothing
	void Crime(ECrime C, Pt At);                 // only counts when somebody sees or hears it
	void Horn();                                 // one press; rhythm matters to one neighbour
	void MaskChanged(bool bOn) { Me.bMasked = bOn; if (!bOn && Unseen > 3.f && Known > 0.f) Fresh(); }
	void Release();                              // after an arrest: free again, nobody looks for the player any more. Put him down somewhere first
	void Tick(float Dt) { Know(); Acc += std::min(Dt, 0.1f); while (Acc >= H) { Step(); Acc -= H; } Alpha = Acc / H; }
	void Step(); void KeepOut(); int KindOf(Pt P) const;         // 0 road, 1 pavement, 2 yards and alleys

	// ---- for the view ----
	Pt ShownAt(const Auto& C) const { return Blend(C.Was, C.At, Alpha); }
	float ShownYaw(const Auto& C) const { return C.YawWas + Turned(C.Yaw - C.YawWas) * Alpha; }
	Pt ShownAt(const Walker& P) const { return Blend(P.Was, P.At, Alpha); }
	int Route(Pt* Out, int Max, Pt From) const;  // the way to the hideout, for the map
	int PutCars(float* Out, int Max) const;      // CarFields numbers for each car
	int PutPeople(float* Out, int Max) const;    // 12 numbers for each person, as in nj_people
	bool Smooth(Pt A, Pt B) const { if (!Flat.Clear(A, B, 1.32f) || !Map.Clear(A, B)) return false; if (KindOf(A) == 1) return true; for (float K : {0.25f, 0.5f, 0.75f}) if (KindOf(Blend(A, B, K)) == 1) return KindOf(B) == 1; return true; } // a straight line that keeps off the pavement
	static constexpr int CarFields = 34; static constexpr float Limp = 0.06f; // the player's car is never hurt below this
	static const AutoDef& Def(const Auto& C) { return AutoDefs[size_t(C.Model)]; }

	// ---- shared with bots and tests ----
	bool Fits(const Auto& C, Pt At, float Yaw, float Slack = 0.06f) const;
	Controls Pilot(Auto& C, const Flow& F, float Cap, float Corner, float Dt) const; // drives along a Flow, round corners and other cars
	int AddCar(EAuto M, Pt At, float Yaw, EDriver By);
	bool SeenFrom(Pt Eye, float Range) const { const Pt P = Spot(); return Eye.Dist(P) < Range && W.Sees(Eye, 1.4f, P, 1.3f); }
	Pt Spot() const { return Mine >= 0 ? Cars[size_t(Mine)].At : Me.At; }
	Pt Pace() const { return Mine >= 0 ? Cars[size_t(Mine)].V : Me.Face * Me.Speed; }
	static float Gap(EAuto M, Pt At, Pt Ahead_, Pt P); static float Gap(const Auto& C, Pt P) { return Gap(C.Model, C.At, Ahead(C.Yaw), P); } // metres from a point to the car's body
	float Into(const Auto& C) const { float D = 0.f, Z; Pt N, P; for (const Auto& O : Cars) if (&O != &C && !O.bGhost && O.At.Dist(C.At) < 6.4f && Overlap(C, O, N, Z, P)) D = std::max(D, Z); return D; } // metres it stands in another car
	void Say(EDriveCue C, int Who, Pt At, float V = 0.f) { if (Cues.size() < 300) Cues.push_back({C, Who, At, V}); }
	bool Quiet() const { return Heat == 0 || (Heat <= T.GateHeat && Unseen >= T.OutBefore); } // the garage door only opens when the street is cool
	int BagsHome() const { int N = Mine >= 0 ? Cars[size_t(Mine)].Bags : Carried; for (size_t K = 0; K < Cars.size(); ++K) if (int(K) != Mine && !Cars[K].bGhost && Cars[K].Bags > 0 && W.Home(Cars[K].At)) N += Cars[K].Bags; return N; } // what has come home with him: in the car he sits in, or carried, and what lies in a car that already stands in the garage
	int Pursuers() const { int N = 0; for (const Auto& C : Cars) N += !C.bGhost && C.By == EDriver::Police && C.Health > 0.f; return N; }

private:
	Dice Rng; float Acc = 0.f, NextDispatch = 0.f, NextRole = 0.f, NextHunt = 0.f, NextBlock = 20.f, NextFill = 0.f, NextCrew = 2.f, NextCall = 0.f, HeatAge = 99.f; int NextId = 1, Calls = 0; float SeenHold = 0.f, TooEarly = 0.f; float RanOverAgo = 9.f, BoxMissed = 0.f, EnterHeld = 0.f, NoticeIn = 0.f; bool bHornWas = false, bStillHeld = false; float SeatedAt = -9.f; int LampWas[2] = {-1, -1}; size_t NextWalker = 0; int FirstCars = 0; float NextTip = 0.f; int Thrown = 0; Pt ThrownAt; // Thrown: how often they have pulled him out of a car at one spot. After the fourth time he does not get in again: the arrest is quicker
	float HornAt[8] = {}; int Horns = 0; float KnockIn = 0.f; int Order[4] = {0, 1, 2, 3}, ChimesLeft = 0; float NextChime = 0.f; int ChimeStep = 0; float AtClock = 0.f; int TruckCar = -1, LastStation = -1;

	void Roll(Auto& C, float Dt); void Topple(Auto& C, float Dt); void Feel(Auto& C); void Unstick(Auto& C); bool Search(Auto& C, float Dir); void NextMove(Auto& C); float GroundAt(Pt P) const { return W.bGray ? W.Floor(P, 0.f) : KindOf(P) == 0 ? -0.13f : 0.f; } float OnRails(const Auto& C, Pt Axle) const; bool bPathed = false, bTurned = false; void Walls(Auto& C); void Pairs(const Pt* Old, const float* OldYaw); void Look(Auto& C); void Hurt(Auto& C, float Dv, Pt From);
	static bool Overlap(const Auto& A, const Auto& B, Pt& N, float& Deep, Pt& At);
	struct Pose3 { Pt At; float Yaw; };
	static float MoveTime(const Pose3& A, const Pose3& B) { return std::max(0.25f, std::max(A.At.Dist(B.At) / 4.f, std::fabs(Turned(B.Yaw - A.Yaw)) / 2.6f)); }
	struct Wayout { static constexpr int N = 57, Mid = 28; int A = 24; float Cell = 0.32f; int Phase = 0, Top = -1, Near = -1, Tries = 0; bool bOver = false; float NearS = 1e9f; Pt Since; float Best = 1e9f, Slack = 0.07f, Tightest = 0.07f, Free = 1.3f, Dir = 1.f, Way = 1.f, Haste = 1.f, Wait = 0.f; Pose3 O; std::vector<float> G; std::vector<int> From; std::vector<std::pair<float, int>> Open; std::vector<Pose3> Moves; } Nook; // the search for a way out of a tight place: every pose within 9 m of the player's car. Phase 1: round everything, 2: standing cars may be pushed aside, 3: in smaller steps and closer to the stone, 4: over a post, only for one that already stands in a wall or, with nobody after it, is penned in and has found no other way three times
	void Push(Auto& C, Pt At, Pt J) const { const AutoDef& D = Def(C); C.V = C.V + J * (1.f / D.Mass); C.Spin += Cross(At - C.At, J) / Turning(D); C.bSleep = false; }
	static float Turning(const AutoDef& D) { return D.Mass * (D.Long * D.Long + D.Wide * D.Wide) * 0.36f; }
	Pt On(int L, float S) const; Pt Along(int L, float S) const; Pt Rail(const Auto& C, float More) const;
	 int Pick(const Auto& C); bool Jammed(int L) const { for (const Auto& O : Cars) if (!O.bGhost && O.By == EDriver::Traffic && O.Leg == L && O.Idle > 22.f) return true; return false; } bool MayGo(Auto& C); bool Waits(const Auto& O, const Auto& C) const; void Traffic(Auto& C); void Police(Auto& C); void Cruise(Auto& C, float Cap, bool bLaw); float GapAhead(const Auto& C, float Far, float& Lead, int& Who, bool& bStill) const;
	void SteerTo(Auto& C, Pt Aim, float Want) const; Pt AroundCars(const Auto& C, Pt Aim, float& Free) const;
	bool Shunt(Auto& C, float Far = 8.f); bool PassBy(Auto& C, int Who, float Free); bool TurnBack(Auto& C, int Other = -1); // Other: the lane it wants to end in, -1: the one that goes the other way
	struct Wits { bool bFine = false; int Car = -1, Id = 0, Popped = 0; Pose3 O; std::vector<float> G; std::vector<int> From; std::vector<signed char> Act; std::vector<Pose3> P; std::vector<std::pair<float, int>> Open; } Wit; void Think(Auto& C); bool Thought(Auto& C); bool Away(const Auto& C, const Pose3& Q, int L, float& S) const; // a driver whose tricks have all failed looks for any row of pulls that leads out, one driver at a time and a little in every step
	 bool Yield(Auto& C); float Behind(const Auto& C) const; static void Creep(Auto& C, float Steer, float Go) { const float Yaw = C.Yaw + std::tan(Steer * 0.6f) / Wheelbase * Go; C.At = C.At + Ahead(C.Yaw) * (Go - Wheelbase * 0.5f) + Ahead(Yaw) * (Wheelbase * 0.5f); C.Yaw = Yaw; } // as it rolls at walking pace
	 float Run(Auto C, float Far) const; bool Roomy(const Auto& C, Pt At, float Yaw) const; bool Shown(const Auto& C) const; bool Shown(Pt P) const { const Pt You = Spot(), S = LeftOf(Norm(P - You)) * 0.6f; for (const float K : {0.f, -1.f, 1.f}) if (W.Sees(You + S * K, 1.6f, P, 1.3f)) return true; return false; }
	void Person(Walker& P); Pt Round(const Walker& P, Pt To, bool& bWait) const; Pt Beside(Pt From, Pt To) const; Pt Past(Walker& P, Pt To); void Detour(Walker& P, Pt To) const; void Stroll(Walker& P, Pt To, float Speed); int Hire(int Kind, Pt At); void Idea(Walker& P); void NextCorner(Walker& P); void Guard(Walker& P, Pt You); bool PlaceWalker(Walker& P, bool bUnseen); void Alarm(Pt At, float Radius); void Solid(); void Touch();
	void Law(); void Dispatch(); void Roles(); bool AwaitsCrew(const Auto& C) const { for (const Walker& P : People) if (P.bUsed && P.Police() && P.Car == int(&C - Cars.data()) && P.Want != EWant::Down) return true; return false; } void PlanBlock(); void Report(int Level, Pt At); void Fresh() { Known = 0.f; bNewFace = true; } void StandDown(); bool Fill(Auto& C, bool bUnseen); void OutOfCar(bool bForced);
	void SmallScores(); void Spoil(Score& S); void Hidden(); void Found(int K); void Camera(); void Deliver(); void Stands(); void Rescue(); void Know();
	static int Level_(ECrime C) { switch (C) { case ECrime::Mask: case ECrime::CarTheft: return 1; case ECrime::RanOver: case ECrime::Robbery: case ECrime::Gunfire: return 2; case ECrime::RamPolice: case ECrime::OfficerHurt: return 3; default: return 3; } }
};

// ---------------------------------------------------------------- physics
inline float Drive::Gap(EAuto M, Pt At, Pt F, Pt P) { const Pt D = P - At; const AutoDef& Q = AutoDefs[size_t(M)]; return std::hypot(std::max(0.f, std::fabs(Dot(D, F)) - Q.Long), std::max(0.f, std::fabs(Cross(F, D)) - Q.Wide)); }
inline bool Drive::Fits(const Auto& C, Pt At, float Yaw, float Slack) const {
	const AutoDef& D = Def(C); const Pt F = Ahead(Yaw), L = LeftOf(F); const float R = D.Wide, E = D.Long - R; constexpr float Q = 0.22f;
	if (Flat.At(At) > D.Long + 0.5f) return true;
	for (int K = 0; K < 4; ++K) if (Flat.At(At + F * (E * (float(K) / 1.5f - 1.f))) < R - Slack) return false;
	for (int K = 0; K < 4; ++K) if (Flat.At(At + F * ((D.Long - Q) * (K & 1 ? 1.f : -1.f)) + L * ((D.Wide - Q) * (K & 2 ? 1.f : -1.f))) < Q - Slack) return false;
	return true;
}
// One tyre step. Each axle pushes sideways the harder the more it slips, up to what stone, rain and the weight on it allow; beyond that it slides.
inline void Drive::Roll(Auto& C, float Dt) {
	const AutoDef& D = Def(C); const float M = D.Mass, I = Turning(D); const bool bMe = C.By == EDriver::Player;
	if (C.bSleep) { if (Len(C.V) < 0.05f && std::fabs(C.Spin) < 0.03f) { C.V = {}; C.Spin = 0.f; return; } C.bSleep = false; }
	if (C.Tip != 0.f || C.TipV != 0.f) { Topple(C, Dt); if (std::fabs(C.Tip) > 0.86f) return; }
	const Pt F = Ahead(C.Yaw), L = LeftOf(F); const float U = Dot(C.V, F), Side = Dot(C.V, L), Fast = Len(C.V);
	const Paving& G = Pavings[C.Surface]; const float Damp = W.bGray ? float(W.Wet(C.At)) : Wet, Mu = D.Grip * (bMe ? G.Dry + (G.Wet - G.Dry) * Damp : (11.2f - 2.4f * Damp) * (C.Surface == 2 ? 0.94f : 1.f)) * (C.Tip != 0.f ? 0.6f : 1.f), Drift = Fast > 3.f ? std::atan2(Side, std::max(1.f, std::fabs(U))) : 0.f;
	const bool bAlive = (C.Health > 0.f || bMe) && C.By != EDriver::None; const Controls In = bAlive ? C.In : Controls{0.f, 0.f, C.By == EDriver::None, false};
	// steering: less lock at speed, and in a real slide the wheels turn into it a little by themselves
	const float Lock = 0.6f / (1.f + U * U / 150.f), Loose = bMe ? Drift - std::clamp(Drift, -0.05f, 0.05f) : Drift; float Want = std::clamp(In.Steer, -1.f, 1.f) * Lock; if (U > 5.f && !(bMe && In.bHand)) Want += std::clamp(Loose * 0.62f, -0.42f, 0.42f);
	C.Steer = Toward(C.Steer, std::clamp(Want, -0.62f, 0.62f), (std::fabs(Want) < std::fabs(C.Steer) ? 4.2f : 2.9f) * Dt * (1.f + std::fabs(Want - C.Steer) * 2.f));
	// engine: three gears, each pulling best in its middle; it loses power when hurt but never all of it
	static constexpr float Top[4] = {0.f, 0.32f, 0.6f, 1.f}, Ratio[4] = {0.f, 1.26f, 0.91f, 0.76f};
	const float Weak = C.Health > 0.35f ? 1.f : 0.62f + 0.38f * C.Health / 0.35f, Load = 1.f / (1.f + 0.018f * float(C.Bags)), Full = D.Top * Weak; const int Gr = std::clamp(C.Gear, 1, 3); float Pull = 0.f, Brake = 0.f;
	const auto Engine = [&] { if (!bMe) { const float V = U / Full; return D.Pull * Load * std::max(0.f, 1.f - V * V) * (C.Shift > 0.f ? 0.25f : 1.f) * (U < 6.f ? 1.12f : 1.f); } const float R = U / (D.Top * Top[Gr]), Q = U / (Full * 1.02f), E = R - 0.55f; return D.Pull * Ratio[Gr] * Weak * Load * std::clamp(1.f - 0.9f * E * E, 0.f, 1.f) * std::max(0.f, 1.f - Q * Q * Q * Q) * (C.Shift > 0.f ? 0.12f : 1.f); };
	const float Stop = D.Brake * (bMe ? 1.14f - 0.14f * Damp : 1.f); C.Turnabout = In.Throttle < -0.02f && (U > 0.6f || !bMe) ? 0.f : C.Turnabout + Dt; // he comes to rest before the car backs up
	if (In.Throttle > 0.02f) { if (U < -0.6f) Brake = In.Throttle * Stop; else Pull = Engine() * In.Throttle; }
	else if (In.Throttle < -0.02f) { if (U > 0.6f || (bMe && C.Turnabout < 0.05f)) Brake = -In.Throttle * Stop; else if (U > -8.f) Pull = 3.6f * In.Throttle; }
	else Brake = bMe && U > 1.f ? (Gr == 1 ? 0.7f : Gr == 2 ? 0.55f : 0.45f) : 0.45f;
	Brake += 0.12f + 0.0011f * U * U + (C.Health <= 0.f && !bMe ? 2.2f : 0.f); Brake = std::min(Brake, Mu * (bMe ? 0.92f : 0.95f));
	// weight goes to the back when it pulls and to the front when it brakes
	const float Move = std::clamp(C.Along / 9.8f * 0.19f, -0.17f, 0.15f), Rear = 0.5f + Move, Front = 0.5f - Move, Bite = Mu * Rear * C.GripR * 1.1f; float Spun = 0.f; if (bMe && std::fabs(Pull) > Bite) { Spun = std::min(1.f, (std::fabs(Pull) - Bite) / 2.f + 0.3f); Pull = Pull > 0.f ? Bite * 0.94f : -Bite * 0.94f; }
	const float Before = U; C.V = C.V + F * (Pull * Dt); { const float V = Dot(C.V, F), B = std::min(std::fabs(V), Brake * Dt); C.V = C.V - F * (V > 0.f ? B : -B); }
	const float BrakeShare = std::min(0.96f, Brake / Mu), Drivetrain = std::min(0.85f, std::fabs(Pull) / (Mu * Rear)), Half = Wheelbase * 0.5f;
	const float RearCap = Mu * Rear * M * C.GripR * std::sqrt(std::max(0.12f, 1.f - 0.55f * BrakeShare * BrakeShare - 0.6f * Drivetrain * Drivetrain)), FrontCap = Mu * 1.02f * Front * M * C.GripF * (C.Graze > 0.f ? 0.4f : 1.f) * std::sqrt(std::max(0.2f, 1.f - 0.62f * BrakeShare * BrakeShare));
	constexpr float Give = 0.05f; // slip angle of the strongest push. Police and traffic keep the plain tyres their drivers were made for
	const auto Axle = [&](float A, float Yaw, float Cap) {
		const Pt W_ = Ahead(Yaw), N = LeftOf(W_); const float Arm = A * Dot(L, N), Vl = Dot(C.V, N) + C.Spin * Arm, K = 1.f / M + Arm * Arm / I, Need = std::fabs(Vl) / K * 0.42f, X = std::atan2(std::fabs(Vl), std::max(2.5f, std::fabs(Dot(C.V, W_)))) / Give;
		const float Most = Cap * Dt * (!bMe ? 1.f - 0.2f * std::clamp((std::fabs(Vl) - 1.f) / 5.f, 0.f, 1.f) : X < 1.f ? X * (2.f - X) : 1.f - 0.2f * std::min(1.f, (X - 1.f) * Give / 0.3f)), J = std::min(Need, Most) * (Vl > 0.f ? -1.f : 1.f);
		C.V = C.V + N * (J / M); C.Spin += Arm * J / I; return std::clamp(std::fabs(Vl) / 3.2f, 0.f, 1.f) * ((!bMe || X > 1.6f) && Need > Most ? 1.f : 0.25f);
	};
	const float SF = Axle(Half, C.Yaw + C.Steer, FrontCap); float SR;
	const bool bAi = C.By == EDriver::Police || C.By == EDriver::Traffic; if (In.bHand && bAi) { const float V = Dot(C.V, F), B = std::min(std::fabs(V), 3.6f * Dt); C.V = C.V - F * (V > 0.f ? B : -B); }
	if (In.bHand && Fast > 1.f && !bAi) { // locked wheels rub against the way they really move, so they no longer hold the tail
		const Pt V = C.V + LeftOf(F * -Half) * C.Spin; const float Q = Len(V), Cap = Mu * Rear * M * C.GripR * (C.By == EDriver::None ? 0.9f : 0.72f), J = std::min(Cap * Dt, Q * M * 0.4f); if (Q > 0.01f) { const Pt P = V * (-J / Q); C.V = C.V + P * (1.f / M); C.Spin += Cross(F * -Half, P) / I; }
		if (bMe && std::fabs(In.Steer) > 0.25f && Fast > 3.f) { const float To = In.Steer * 2.7f; if (To * (To - C.Spin) > 0.f) C.Spin += std::clamp(To - C.Spin, -1.f, 1.f) * 2.1f * Dt; } SR = std::min(1.f, 0.35f + Q * 0.06f);
	} else SR = Axle(-Half, C.Yaw, In.bHand ? RearCap * (bAi ? 0.36f : 0.4f) : RearCap);
	C.Spin *= 1.f - 0.55f * Dt;
	const float Slide = std::max(std::max(SR, Spun), Drivetrain > 0.8f && U < 5.f && In.Throttle > 0.95f ? 0.35f : 0.f); C.Slip += (Slide - C.Slip) * std::min(1.f, 10.f * Dt); C.FrontSlip += (SF - C.FrontSlip) * std::min(1.f, 10.f * Dt);
	const float Now = Dot(C.V, F); C.Along += ((Now - Before) / Dt - C.Along) * std::min(1.f, 7.f * Dt);
	// body on its springs, over the ground under both axles
	const float Lat = std::clamp(C.Spin * U, -11.f, 11.f), Rate = (2.f + 3.2f * Fast) * Dt; C.ZF = Toward(C.ZF, C.HF, Rate * 0.3f); C.ZR = Toward(C.ZR, C.HR, Rate * 0.3f);
	const float RollTo = Lat * 0.0115f * D.Soft, Slope = (C.ZF - C.ZR) / Wheelbase, PitchTo = C.Along * 0.0066f * D.Soft + Slope, Mid = (C.ZF + C.ZR) * 0.5f;
	C.RollV += ((RollTo - C.Roll) * 70.f - C.RollV * 7.f) * Dt; C.Roll += C.RollV * Dt; C.PitchV += ((PitchTo - C.Pitch) * 85.f - C.PitchV * 6.5f) * Dt; C.Pitch += C.PitchV * Dt;
	C.HeaveV += ((Mid - C.Heave) * 130.f - C.HeaveV * 8.f) * Dt; C.Heave = std::clamp(C.Heave + C.HeaveV * Dt, Mid - 0.09f, Mid + 0.13f);
	C.WheelTurn = std::fmod(C.WheelTurn + Now / 0.35f * Dt, 6.2831853f); C.TurnR = In.bHand ? C.TurnR : std::fmod(C.TurnR + (Now + Spun * 9.f * (Pull < 0.f ? -1.f : 1.f)) / 0.35f * Dt, 6.2831853f);
	C.At = C.At + C.V * Dt; C.Yaw = Turned(C.Yaw + C.Spin * Dt); C.Graze = std::max(0.f, C.Graze - Dt);
	C.Throttle = std::max(0.f, U < -0.3f ? -In.Throttle : In.Throttle); C.Braking = Brake > 1.4f && Fast > 0.3f ? std::min(1.f, Brake / D.Brake) : 0.f;
	if (C.By == EDriver::None && C.Tip == 0.f && Len(C.V) < 0.04f && std::fabs(C.Spin) < 0.03f && std::fabs(C.Roll) + std::fabs(C.Pitch - Slope) + std::fabs(C.Heave - Mid) < 0.004f) { C.bSleep = true; C.V = {}; C.Spin = C.Roll = 0.f; C.Pitch = Slope; C.Heave = Mid; }
}
// The car leaves its wheels: gravity brings it back before 50 degrees and lays it down beyond. On its side or roof it scrapes to a stop, then the player rocks it back.
inline void Drive::Topple(Auto& C, float Dt) {
	const float S = C.Tip == 0.f ? (C.TipV > 0.f ? 1.f : -1.f) : C.Tip > 0.f ? 1.f : -1.f; float A = std::fabs(C.Tip), V = C.TipV * S; const float Was = A; constexpr float Flat_ = 1.5708f, Over = 0.86f, Roof = 2.3f;
	if (A > 1.2f && Len(C.V) < 1.4f) { C.Upset += Dt; if (C.Upset > 2.2f || (C.Upset > 0.7f && C.By == EDriver::Player && (std::fabs(C.In.Throttle) > 0.3f || std::fabs(C.In.Steer) > 0.3f))) { V = -2.7f; C.Health = std::max(C.Health, 0.25f); C.Upset = 5.f; } } else if (A < Over) C.Upset = 0.f;
	if (C.Upset < 5.f || A < Over) V += 7.f * Dt * std::sin(A < Flat_ ? A - Over : A - Roof);
	A += V * Dt; const bool bUp = C.Upset >= 5.f;
	if (!bUp && Was < Flat_ && A >= Flat_) { Say(EDriveCue::CrashWall, C.Id, C.At, 3.f + V); if (V < 2.4f) { A = Flat_; V = 0.f; } else V *= 0.75f; }
	if (!bUp && Was > Flat_ && A <= Flat_) { A = Flat_; V = 0.f; }
	if (A >= 3.1416f) { if (V > 0.3f) Say(EDriveCue::CrashWall, C.Id, C.At, 3.f + V); A = 3.1416f; V = 0.f; }
	if (A <= 0.f) { C.Tip = C.TipV = C.Upset = 0.f; C.HeaveV -= std::min(1.f, -V * 0.35f); C.RollV -= S * V * 0.25f; if (V < -1.f) Say(EDriveCue::Kerb, C.Id, C.At, -V * 4.f); return; }
	C.Tip = A * S; C.TipV = V * S; if (A <= Over) return;
	const float Q = Len(C.V), B = std::min(Q, 5.2f * Dt); if (Q > 1e-4f) C.V = C.V * ((Q - B) / Q); C.Spin *= 1.f - 1.6f * Dt; C.At = C.At + C.V * Dt; C.Yaw = Turned(C.Yaw + C.Spin * Dt); C.Slip = std::min(1.f, Q * 0.2f); C.FrontSlip = C.Throttle = C.Braking = 0.f; C.Along = 0.f; C.Steer *= 1.f - Dt;
	const float Mid = (C.ZF + C.ZR) * 0.5f; C.Heave += (Mid - C.Heave) * std::min(1.f, 8.f * Dt); C.Roll *= 1.f - 6.f * Dt; C.Pitch *= 1.f - 6.f * Dt;
}
inline float Drive::OnRails(const Auto& C, Pt Axle) const { // how much of the grip is left when a wheel stands on a rail
	const Pt L = LeftOf(Ahead(C.Yaw)); int On_ = 0; for (float S : {-0.74f, 0.74f}) for (const Track& R : Rails) { const Pt P = Axle + L * S, D = R.B - R.A; const float Long = Len(D), A = Dot(P - R.A, D) / Long, B = std::fabs(std::fabs(Cross(D, P - R.A) / Long) - 0.72f); if (A > 0.f && A < Long && B < 0.075f) { ++On_; break; } }
	return 1.f - float(On_) * 0.5f * (0.25f + 0.4f * Wet);
}
// The ground under both axles, 60 times a second: kerbs, bumps, stone and rails.
inline void Drive::Feel(Auto& C) {
	const Pt F = Ahead(C.Yaw) * (Wheelbase * 0.5f), L = LeftOf(Ahead(C.Yaw)); const float Fast = Len(C.V); const bool bNear = C.By == EDriver::Player || C.At.Dist(Spot()) < 45.f;
	if (!bNear) { C.HF = C.HR = C.Surface == 0 ? -0.13f : 0.f; C.GripF = C.GripR = 1.f; return; }
	const auto Axle = [&](Pt P, float& Hold, float& Grip) {
		if (W.bGray) { Hold = W.Floor(P, Hold); Grip = 1.f; return; }
		const int K = KindOf(P); const float Kerb = K == 0 ? -0.13f : 0.f, Was = Hold > -0.065f ? 0.f : -0.13f;
		if (Kerb != Was && Fast > 1.5f) { const float Side = Dot(C.V, L); C.V = C.V * (1.f - std::min(0.035f, 0.002f * Fast)); if (Kerb > Was && std::fabs(Side) > 5.f && C.By == EDriver::Player && C.Tip == 0.f) C.TipV += (Side > 0.f ? -1.f : 1.f) * std::min(2.6f, (std::fabs(Side) - 4.f) * 0.2f); } // sideways over a kerb: up on two wheels
		const float X = P.X, Y = P.Y, R = Pavings[K].Rough; Hold = Kerb + R * (std::sin(X * 1.9f + 1.3f * std::sin(Y * 0.7f)) * std::sin(Y * 1.7f + 1.1f * std::sin(X * 0.9f)) + (K == 2 ? 0.55f * std::sin(X * 7.3f) * std::sin(Y * 6.7f) : 0.f)); Grip = Rails.empty() ? 1.f : OnRails(C, P);
	};
	Axle(C.At + F, C.HF, C.GripF); Axle(C.At - F, C.HR, C.GripR);
}
// Wedged in: after some honest tries the car is walked to the nearest place it can drive away from, the way the driver would shunt it: back and forth and turning.
inline void Drive::Unstick(Auto& C) {
	const float Dir = C.In.Throttle < 0.f ? -1.f : 1.f; const bool bPush = std::fabs(C.In.Throttle) > 0.3f && !C.In.bHand;
	if (C.Freeing > 0.f) {
		const float Left = std::max(0.f, C.Freeing - H), Q = 1.f - Left / C.FreeFor, S = Q * Q * (3.f - 2.f * Q); Auto Next; Next.Model = C.Model; Next.At = Blend(C.FreeFrom, C.FreeTo, S); Next.Yaw = Turned(C.FreeWas + Turned(C.FreeYaw - C.FreeWas) * S); C.V = {}; C.Spin = 0.f;
		bool bWait = false; for (const auto& O : Cars) if (float A, B; &O != &C && !O.bGhost && O.At.Dist(C.At) < 6.6f) if (Pt X, Y; Overlap(Next, O, X, A, Y) && A > 0.1f) bWait = bWait || !Overlap(C, O, X, B, Y) || A > B; // it shoves a car aside and waits until that one has made room; one that cannot give way ends the attempt
		if (bWait) { if ((Nook.Wait += H) > 0.4f) { C.Freeing = 0.f; Nook.Moves.clear(); C.Anchor = C.At; C.AnchorYaw = C.Yaw; C.Stuck = 1.f; } return; }
		Nook.Wait = 0.f; C.WheelTurn += Dot(Next.At - C.At, Ahead(Next.Yaw)) / 0.35f; C.Freeing = Left; C.At = Next.At; C.Yaw = Next.Yaw;
		if (C.Freeing <= 0.f) { C.Stuck = 0.f; C.Anchor = C.At; C.AnchorYaw = C.Yaw; if (bPush && Dir != Nook.Dir) Nook.Moves.clear(); else NextMove(C); } return; }
	if (C.At.Dist(C.Anchor) > 1.1f || std::fabs(Turned(C.Yaw - C.AnchorYaw)) > 0.45f || C.Tip != 0.f) { C.Anchor = C.At; C.AnchorYaw = C.Yaw; C.Stuck = 0.f; Nook.Phase = 0; return; }
	if (bPush) C.Stuck += H; if (!bPush) return; if (Nook.Phase && (Dir != Nook.Dir || C.At.Dist(Nook.O.At) > 0.25f || std::fabs(Turned(C.Yaw - Nook.O.Yaw)) > 0.12f)) Nook.Phase = 0; if (!Nook.Phase) { bool bLaw = false; for (const auto& O : Cars) bLaw |= !O.bGhost && O.By == EDriver::Police && O.Health > 0.f && O.At.Dist(C.At) < 14.f; if (C.Stuck < (bLaw ? 3.6f : 1.4f)) return; } // with the police on him he has no calm to shunt, else every chase would get easier
	if (Search(C, Dir)) NextMove(C);
}
inline bool Drive::Search(Auto& C, float Dir) { // a share of the work in each step; true when Nook.Moves holds a way out
	constexpr int N = Wayout::N; Wayout& L = Nook; int A_ = L.A; float Cell = L.Cell, Bin = 6.2831853f / float(A_);
	const Auto* By[24]; int N_ = 0; bool bLaw = false; for (const auto& O : Cars) if (&O != &C && !O.bGhost && O.At.Dist(C.At) < 17.f && N_ < 24) { By[N_++] = &O; bLaw |= O.By == EDriver::Police && O.Health > 0.f && O.At.Dist(C.At) < 9.f; }
	const auto Deep = [&](Pt P, float Q) { Auto Try; Try.Model = C.Model; Try.At = P; Try.Yaw = Q; float D = 0.f, Z; Pt X, Y; for (int K = 0; K < N_; ++K) if (By[K]->At.Dist(P) < 6.4f && Overlap(Try, *By[K], X, Z, Y)) D = std::max(D, Z > 0.06f && (L.Phase < 2 || bLaw || By[K]->bGuest || By[K]->By == EDriver::Police) ? Z + 9.f : Z); return D; }; // how far it would stand in another car; over 9: in one that will not move
	const auto Room = [&](Pt P, float Q) { const Pt F = Ahead(Q) * (Dir * 0.4f); float Go = 0.f; for (Pt R = P + F; Go < 5.f && Fits(C, R, Q, L.Phase > 2 ? 0.05f : 0.02f) && Deep(R, Q) <= 0.f; R = R + F) Go += 0.4f; return Go; }; // how far it could drive straight on from there
	const auto At = [&](int K) { const int X = K / (N * A_) - L.Mid, Y = K / A_ % N - L.Mid; const Pt F = Ahead(L.O.Yaw); return Pose3{L.O.At + F * (float(X) * Cell) + LeftOf(F) * (float(Y) * Cell), Turned(L.O.Yaw + float(K % A_) * Bin)}; };
	const auto Start = [&](int Phase) { L.Phase = Phase; L.A = A_ = Phase == 3 ? 48 : 24; L.Cell = Cell = Phase == 3 ? 0.16f : 0.32f; Bin = 6.2831853f / float(A_); L.Best = L.NearS = 1e9f; L.Top = L.Near = -1; L.O = {C.At, C.Yaw}; L.Dir = Dir; L.G.assign(size_t(N * N * A_), 1e9f); L.From.assign(size_t(N * N * A_), -1); L.Open.clear(); const int K = (L.Mid * N + L.Mid) * A_; L.G[size_t(K)] = 0.f; L.Open.push_back({0.f, K}); L.Slack = L.Tightest = Phase > 3 ? (Fits(C, C.At, C.Yaw, 0.2f) ? 0.6f : 1.25f) : Phase > 2 ? 0.115f : 0.07f; while (L.Slack < 3.f && !Fits(C, C.At, C.Yaw, L.Slack)) L.Slack += 0.03f; L.Free = std::max(1.3f, 1.f + 2.f * L.Slack); L.Way = Deep(C.At, C.Yaw); };
	const auto Stone = [&](const Pose3& P) { float S = 0.12f; while (S < L.Slack && !Fits(C, P.At, P.Yaw, S)) S += 0.06f; return S - 0.12f; }; // how deep it stands in a post or a wall, beyond what is allowed anyway
	const auto Later = [](const std::pair<float, int>& P, const std::pair<float, int>& Q) { return P.first > Q.first; };
	const auto Cost = [&](const Pose3& P, float Went) { if (!Fits(C, P.At, P.Yaw, Went < L.Free ? L.Slack : L.Tightest)) return 1e9f; const float D = Deep(P.At, P.Yaw); return (L.Phase > 3 ? Stone(P) * 20.f : 0.f) + (D > 9.f ? (Went < L.Free && D <= L.Way + 0.01f ? 0.f : 1e9f) : D > 0.06f ? 0.4f + D * 5.f : 0.f); }; // a car already pressed into something may slide out of it, never into it
	if (!L.Phase) { if (Room(C.At, C.Yaw) > 2.5f && C.Impact < 0.1f && Len(C.V) > 0.4f) { C.Stuck = 0.7f; return false; } if (C.At.Dist(L.Since) > 4.f) { L.Since = C.At; L.Tries = 0; } else ++L.Tries; Start(1); } // the same corner again: this time further away from it
	for (int Left = 140; Left > 0 && !L.Open.empty() && L.Open.front().first < L.Best; --Left) {
		std::pop_heap(L.Open.begin(), L.Open.end(), Later); const float G = L.Open.back().first; const int K = L.Open.back().second; L.Open.pop_back(); if (G > L.G[size_t(K)]) continue; const Pose3 P = At(K); const int X = K / (N * A_), Y = K / A_ % N, A = K % A_;
		if (const bool bFar = G > 0.6f + 0.9f * float(std::min(L.Tries, 4)); (bFar || (G > 0.6f && L.Near < 0)) && G + 0.1f < L.Best && Fits(C, P.At, P.Yaw, L.Phase > 2 ? 0.03f : -0.12f) && Deep(P.At, P.Yaw) <= 0.f) if (const float R = Room(P.At, P.Yaw), S = G + (5.2f - R) * 0.4f + ((P.At + Ahead(P.Yaw) * (Dir * R)).Dist(L.Since) < 4.5f ? 30.f : 0.f); R >= 3.2f) { if (!bFar) { L.Near = K; L.NearS = S; } else if (S < L.Best) { L.Best = S; L.Top = K; } } // not straight back into the same corner
		const auto Go = [&](int U, int V, int B, float Pay) { if (U < 0 || V < 0 || U >= N || V >= N) return; B = (B + A_) % A_; const int O = (U * N + V) * A_ + B; if (G + Pay >= L.G[size_t(O)]) return; const Pose3 Q = At(O); const float M = Cost(Q, G + Pay); if (M > 1e8f || G + Pay + M >= L.G[size_t(O)] || Cost({Blend(P.At, Q.At, 0.5f), P.Yaw + Turned(Q.Yaw - P.Yaw) * 0.5f}, G + Pay) > 1e8f || (B != A && (Cost({Blend(P.At, Q.At, 0.25f), P.Yaw + Turned(Q.Yaw - P.Yaw) * 0.25f}, G + Pay) > 1e8f || Cost({Blend(P.At, Q.At, 0.75f), P.Yaw + Turned(Q.Yaw - P.Yaw) * 0.75f}, G + Pay) > 1e8f))) return; L.G[size_t(O)] = G + Pay + M; L.From[size_t(O)] = K; L.Open.push_back({G + Pay + M, O}); std::push_heap(L.Open.begin(), L.Open.end(), Later); };
		for (int M = 0; M < 8; ++M) { static constexpr int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1}, DY[8] = {0, 1, 1, 1, 0, -1, -1, -1}; const float S = std::sin(float(M) * 0.7853982f - float(A) * Bin), Pay = (M & 1 ? 1.4142f : 1.f) * Cell * (1.f + 1.6f * S * S); for (int T_ = S * S < 0.2f ? -1 : 0; T_ <= (S * S < 0.2f ? 1 : 0); ++T_) Go(X + DX[M], Y + DY[M], A + T_, Pay + (T_ ? 0.46f * Bin : 0.f)); } // along its own length it rolls easily, sideways it has to be shoved
		Go(X, Y, A + 1, 1.5f * Bin); Go(X, Y, A - 1, 1.5f * Bin);
	}
	if (!L.Open.empty() && L.Open.front().first < L.Best) return false;
	if (L.Top < 0 && L.Near >= 0 && L.Phase == 3 && L.Tries < 6) { L.Top = L.Near; L.Best = L.NearS; } // nothing further away, but the way of the last time is still there: no reason to go over a post
	if (L.Best > 25.f && L.Phase < (Fits(C, C.At, C.Yaw, 0.2f) && (L.Top >= 0 || Heat > 0 || L.Tries < 2) ? 3 : 4)) { const int Next = L.Phase == 1 && (bLaw || !N_) ? 3 : L.Phase + 1; if (Next == 2 || L.Top < 0) { Start(Next); return false; } }
	if (L.Top < 0) { L.Phase = 0; C.Stuck = 0.f; return false; } // boxed in by the police is their good right
	std::vector<Pose3> Path; float Worst = L.Phase > 3 ? 0.f : 1e9f; for (int K = L.Top; K >= 0; K = L.From[size_t(K)]) { Path.push_back(At(K)); if (L.Phase > 3 && Path.size() > 1) { const Pose3 &A = Path.back(), &B = Path[Path.size() - 2]; for (float S : {0.f, 0.25f, 0.5f, 0.75f}) Worst = std::max(Worst, Cost({Blend(A.At, B.At, S), A.Yaw + Turned(B.Yaw - A.Yaw) * S}, 0.f)); } } L.Moves.clear(); // from the end to the start, in as few moves as fit
	const auto Straight = [&](const Pose3& P, const Pose3& Q, float Went) { const int M = 1 + int(std::max(P.At.Dist(Q.At) / 0.08f, std::fabs(Turned(Q.Yaw - P.Yaw)) / 0.05f)); const Pt F = Ahead(P.Yaw), D = Q.At - P.At; if (std::fabs(Cross(F, D)) > 0.5f + 0.45f * std::fabs(Dot(F, D))) return false; float Most = 0.f; for (int K = 1; K < M; ++K) { const float S = float(K) / float(M), Bad = Cost({Blend(P.At, Q.At, S), P.Yaw + Turned(Q.Yaw - P.Yaw) * S}, Went + S * D.Dist({})); if (Bad > 1e8f) return false; Most = std::max(Most, Bad); } return Most < 0.01f || (L.Phase >= 2 && Most <= Worst + 0.01f); };
	float Went = 0.f; for (size_t K = Path.size() - 1; K > 0;) { size_t J = 0; while (J + 1 < K && !Straight(Path[K], Path[J], Went)) ++J; Went += Path[K].At.Dist(Path[J].At) + 0.1f; L.Moves.push_back(Path[J]); K = J; } std::reverse(L.Moves.begin(), L.Moves.end()); if (C.At.Dist(L.O.At) > 0.01f || std::fabs(Turned(C.Yaw - L.O.Yaw)) > 0.005f) L.Moves.push_back(L.O); // it may have rocked a little meanwhile
	float All = 0.f; Pose3 Last{C.At, C.Yaw}; for (size_t K = L.Moves.size(); K-- > 0;) { All += MoveTime(Last, L.Moves[K]); Last = L.Moves[K]; } L.Haste = std::max(1.f, All / 1.9f); L.Wait = 0.f; // never longer than two seconds
	L.bOver = L.Phase > 3; L.Phase = 0; C.HeaveV += 0.4f; Say(EDriveCue::Kerb, C.Id, C.At, 3.f); return true;
}
inline void Drive::NextMove(Auto& C) { if (Nook.Moves.empty()) return; const Pose3 P = Nook.Moves.back(); Nook.Moves.pop_back(); C.FreeFor = C.Freeing = MoveTime({C.At, C.Yaw}, P) / Nook.Haste; C.FreeFrom = C.At; C.FreeTo = P.At; C.FreeWas = C.Yaw; C.FreeYaw = P.Yaw; C.V = {}; C.Spin = 0.f; }
inline void Drive::Hurt(Auto& C, float Dv, Pt From) {
	if (Dv < 1.2f) return;
	const float Share = C.By == EDriver::Player ? T.CarHurt : 1.f, Was = C.Health;
	if (Dv > 3.f) C.Health = std::max(C.By == EDriver::Player ? std::min(C.Health, Limp) : 0.f, C.Health - (Dv - 3.f) * 0.0165f * Share / Def(C).Tough); // an engine that coughs still runs: damage never strands the player
	if (Dv > C.Impact) { C.Impact = Dv; const Pt F = Ahead(C.Yaw), D = Norm(From - C.At); C.ImpactFrom = Pt{-Cross(F, D), Dot(F, D)}; }
	C.HeaveV += std::min(1.2f, Dv * 0.1f); C.RollV += C.ImpactFrom.X * Dv * 0.045f; C.PitchV -= C.ImpactFrom.Y * Dv * 0.03f;
	if (Was > 0.35f && C.Health <= 0.35f) Say(EDriveCue::CarSmokes, C.Id, C.At); if (Was > 0.f && C.Health <= 0.f) Say(EDriveCue::CarDead, C.Id, C.At);
	if (C.By == EDriver::Traffic && Dv > 2.f) { C.Halt = std::max(C.Halt, Rng.In(1.5f, 4.f)); C.NextHorn = 0.3f; }
}
inline void Drive::Walls(Auto& C) {
	const AutoDef& D = Def(C); const float R = D.Wide, E = D.Long - R; constexpr float Q = 0.22f; const float Rub = C.By == EDriver::Player ? 0.16f : 0.22f;
	if (Flat.At(C.At) > D.Long + 0.6f) return;
	for (int Try = 0; Try < 4; ++Try) {
		const Pt F = Ahead(C.Yaw), L = LeftOf(F); float Deep = 0.004f, Rad = 0.f; Pt Mid;
		for (int K = 0; K < 8; ++K) { const bool bBig = K < 4; const Pt P = bBig ? C.At + F * (E * (float(K) / 1.5f - 1.f)) : C.At + F * ((D.Long - Q) * (K & 1 ? 1.f : -1.f)) + L * ((D.Wide - Q) * (K & 2 ? 1.f : -1.f)); const float In = (bBig ? R : Q) - Flat.At(P); if (In > Deep) { Deep = In; Mid = P; Rad = bBig ? R : Q; } }
		if (Rad <= 0.f) return;
		const Pt N = Flat.Normal(Mid), Hit = Mid - N * (Rad - Deep), Arm = Hit - C.At; if (N.X == 0.f && N.Y == 0.f) return;
		C.At = C.At + N * (Deep + 0.002f);
		const Pt V = C.V + LeftOf(Arm) * C.Spin; const float Vn = Dot(V, N); if (Vn >= 0.f) continue;
		const float I = Turning(D), Rn = Cross(Arm, N), J = -(Vn < -2.f ? 1.2f : 1.f) * Vn / (1.f / D.Mass + Rn * Rn / I); Push(C, Hit, N * J);
		const Pt G = LeftOf(N); const float Vt = Dot(C.V + LeftOf(Arm) * C.Spin, G), Rt = Cross(Arm, G); Push(C, Hit, G * std::clamp(-Vt / (1.f / D.Mass + Rt * Rt / I), -Rub * J, Rub * J)); if (C.By == EDriver::Player && Dot(Arm, F) > 0.f) C.Graze = 0.25f; // paint and chrome slide along stone
		const float Dv = J / D.Mass; if (Dv > 1.2f && C.Crash <= 0.f) { C.Crash = 0.25f; Say(EDriveCue::CrashWall, C.Id, Hit, Dv); if (C.By == EDriver::Player) Alarm(Hit, 7.f); } Hurt(C, Dv, Hit);
	}
}
inline bool Drive::Overlap(const Auto& A, const Auto& B, Pt& N, float& Deep, Pt& At) {
	const AutoDef &P = Def(A), &Q = Def(B); const Pt FA = Ahead(A.Yaw), LA = LeftOf(FA), FB = Ahead(B.Yaw), LB = LeftOf(FB), D = B.At - A.At; const Pt Ax[4] = {FA, LA, FB, LB}; Deep = 1e9f;
	for (int K = 0; K < 4; ++K) { const Pt X = Ax[K]; const float O = P.Long * std::fabs(Dot(FA, X)) + P.Wide * std::fabs(Dot(LA, X)) + Q.Long * std::fabs(Dot(FB, X)) + Q.Wide * std::fabs(Dot(LB, X)) - std::fabs(Dot(D, X)); if (O <= 0.f) return false; if (O < Deep) { Deep = O; N = Dot(D, X) < 0.f ? X * -1.f : X; } }
	Pt Sum; int Count = 0;
	for (int K = 0; K < 4; ++K) { const float I = K & 1 ? 1.f : -1.f, J = K & 2 ? 1.f : -1.f; const Pt a = A.At + FA * (P.Long * I) + LA * (P.Wide * J), b = B.At + FB * (Q.Long * I) + LB * (Q.Wide * J); if (Gap(B, a) < 0.03f) { Sum = Sum + a; ++Count; } if (Gap(A, b) < 0.03f) { Sum = Sum + b; ++Count; } }
	At = Count ? Sum * (1.f / float(Count)) : A.At + N * (std::fabs(Dot(D, N)) * 0.5f); return true;
}
inline void Drive::Pairs(const Pt* Old, const float* OldYaw) { // Old: where everybody was before this half step
	int Awake[MostCars], N_ = 0; Pt Place[MostCars]; bool Up[MostCars] = {}; for (size_t K = 0; K < Cars.size(); ++K) { Place[K] = Cars[K].bGhost ? Pt{1e4f, 1e4f} : Cars[K].At; if (!Cars[K].bGhost && !Cars[K].bSleep) { Awake[N_++] = int(K); Up[K] = true; } } // who was awake when it began: a car woken on the way through has not had its own turn
	for (int Q_ = 0; Q_ < N_; ++Q_) for (size_t K = 0; K < Cars.size(); ++K) {
		const size_t I = size_t(Awake[Q_]); const float Px = Place[I].X - Place[K].X, Py = Place[I].Y - Place[K].Y; if (K == I || Px * Px + Py * Py > 46.f) continue; auto &A = Cars[I], &B = Cars[K]; if (B.bGhost || (Up[K] && K < I)) continue;
		const float Dx = A.At.X - B.At.X, Dy = A.At.Y - B.At.Y; if (Dx * Dx + Dy * Dy > 41.f) continue; // two trucks touch corner to corner at 6.4 m
		Pt N, P; float Deep; if (!Overlap(A, B, N, Deep, P)) continue;
		for (Auto* O : {&A, &B}) if (const Auto& X = O == &A ? B : A; X.By == EDriver::Player && std::fabs(X.In.Throttle) > 0.6f && O->Role != ERole::Block) O->Shoved = 0.35f;
		const float Hold_ = B.bGuest ? 1e3f : 1.f; const AutoDef &Q = Def(A), &R = Def(B); const Pt Ra = P - A.At, Rb = P - B.At; const Pt V = B.V + LeftOf(Rb) * B.Spin - A.V - LeftOf(Ra) * A.Spin; const float Vn = Dot(V, N);
		if (Vn < 0.f) {
			const float Ca = Cross(Ra, N), Cb = Cross(Rb, N), Km = 1.f / Q.Mass + 1.f / (R.Mass * Hold_) + Ca * Ca / Turning(Q) + Cb * Cb / (Turning(R) * Hold_), J = -(Vn < -2.5f ? 1.18f : 1.f) * Vn / Km; Push(A, P, N * -J); if (!B.bGuest) Push(B, P, N * J);
			const Pt G = LeftOf(N); const float Vt = Dot(B.V + LeftOf(Rb) * B.Spin - A.V - LeftOf(Ra) * A.Spin, G), Jt = std::clamp(-Vt / Km, -0.18f * J, 0.18f * J); Push(A, P, G * -Jt); if (!B.bGuest) Push(B, P, G * Jt);
			const float Da = J / Q.Mass, Db = J / R.Mass, Dv = std::max(Da, Db);
			if (Dv > 1.2f && std::max(A.Crash, B.Crash) <= 0.f) {
				A.Crash = B.Crash = 0.25f; Say(EDriveCue::CrashCar, A.Id, P, Dv); const bool bMe = A.By == EDriver::Player || B.By == EDriver::Player, bLaw = A.By == EDriver::Police || B.By == EDriver::Police || (A.By != EDriver::None && A.Model == EAuto::Squad) || (B.By != EDriver::None && B.Model == EAuto::Squad);
				if (bMe) for (Auto* O : {&A, &B}) if (O->By == EDriver::Police && O->Role != ERole::Block) O->Halt = std::max(O->Halt, Dv > 2.f ? T.Shock : 0.4f * T.Shock); // he needs a moment too
				if (bMe) Alarm(P, 9.f); if (bMe && bLaw && Heat == 0 && Dv > 2.f) Crime(ECrime::RamPolice, P);
			}
			Hurt(A, Da * (B.By == EDriver::Police && A.By == EDriver::Player ? 0.6f : 1.f), P); Hurt(B, Db * (A.By == EDriver::Police && B.By == EDriver::Player ? 0.6f : 1.f), P);
		}
		const float Fix = std::max(0.f, Deep - 0.01f) * 0.6f, Wa = B.bGuest ? 1.f : R.Mass / (Q.Mass + R.Mass); Pt Na = A.At - N * (Fix * Wa), Nb = B.At + N * (Fix * (1.f - Wa)); const bool bA = Fits(A, Na, A.Yaw), bB = !B.bGuest && Fits(B, Nb, B.Yaw);
		if (!bA && bB) Nb = B.At + N * Fix; if (!bB && bA) Na = A.At - N * Fix;
		if (bA && Fits(A, Na, A.Yaw)) A.At = Na; if (bB && Fits(B, Nb, B.Yaw)) B.At = Nb; A.bSleep = false; if (!B.bGuest) B.bSleep = false;
		if (Deep < 0.06f || !Overlap(A, B, N, Deep, P) || Deep < 0.06f) continue; Auto OldA, OldB; OldA.Model = A.Model; OldA.At = Old[I]; OldA.Yaw = OldYaw[I]; OldB.Model = B.Model; OldB.At = Old[K]; OldB.Yaw = OldYaw[K]; float Before, Now; if (!Overlap(OldA, OldB, N, Before, P)) Before = 0.f; // walls hold them both and they cannot part: then nobody gets any deeper
		if (A.Freeing <= 0.f && Overlap(A, OldB, N, Now, P) && Now > Before) { A.At = Old[I]; A.Yaw = OldYaw[I]; A.V = A.V * 0.6f; A.Spin *= 0.6f; } if (!B.bGuest && B.Freeing <= 0.f && Overlap(OldA, B, N, Now, P) && Now > Before) { B.At = Old[K]; B.Yaw = OldYaw[K]; B.V = B.V * 0.6f; B.Spin *= 0.6f; }
	}
}
inline void Drive::Look(Auto& C) { // slow things about a car, once a step
	const float U = std::fabs(C.Speed()), Fast = Len(C.V); C.Impact = std::max(0.f, C.Impact - (2.f + C.Impact * 3.f) * H); C.Crash = std::max(0.f, C.Crash - H); C.Age += H;
	if (C.bSleep) { C.Rpm = 0.f; C.Slip = C.FrontSlip = 0.f; return; }
	const int G = KindOf(C.At); if (G != C.Surface) { if ((G == 0) != (C.Surface == 0) && Fast > 1.5f && C.By == EDriver::Player) Say(EDriveCue::Kerb, C.Id, C.At, Fast); C.Surface = G; } Feel(C); if (C.By == EDriver::Player) Unstick(C);
	C.Shift = std::max(0.f, C.Shift - H);
	if (C.By == EDriver::None || (C.Health <= 0.f && C.By != EDriver::Player)) { C.Rpm = 0.f; return; }
	static constexpr float Top[4] = {0.f, 0.32f, 0.6f, 1.f}; const float Full = Def(C).Top; int Now = C.Speed() < -0.5f ? -1 : std::max(1, C.Gear);
	if (Now > 0 && C.Shift <= 0.f) { if (Now < 3 && C.Slip < 0.6f && U > Full * Top[Now] * (0.66f + 0.3f * C.Throttle)) ++Now; else if (Now > 1 && U < Full * Top[Now - 1] * (0.5f + 0.32f * C.Throttle)) --Now; }
	if (Now != C.Gear) { C.Shift = Now > C.Gear ? 0.24f : 0.12f; C.Gear = Now; if (C.By == EDriver::Player) Say(EDriveCue::GearShift, C.Id, C.At, float(Now)); }
	const float Spin = std::clamp(0.17f + 0.8f * U / (Full * (Now < 0 ? 0.3f : Top[Now])) + (C.Slip > 0.3f ? 0.14f * C.Throttle : 0.f), 0.15f, 1.f); C.Rpm += (Spin - C.Rpm) * std::min(1.f, 9.f * H);
	C.SkidFor = Fast > 4.f && std::max(C.Slip, C.FrontSlip) > 0.55f ? C.SkidFor + H : 0.f; if (C.SkidFor > 0.08f && C.SkidFor < 0.08f + H * 1.01f) Say(EDriveCue::Skid, C.Id, C.At, std::max(C.Slip, C.FrontSlip));
}

// ---------------------------------------------------------------- building the district for cars
inline int Drive::KindOf(Pt P) const {
	if (Everywhere >= 0) return Everywhere;
	if (W.bGray) return 1;
	if (W.OnRoad(P)) return 0;
	for (const auto& R : district::Roads) if (P.X > R[0].X - 4.3f && P.X < R[1].X + 4.3f && P.Y > R[0].Y - 4.3f && P.Y < R[1].Y + 4.3f) return 1;
	return 2;
}
inline Drive::Drive(World& InWorld, uint32_t Seed, EHardness L) : W(InWorld), T(DriveTune::For(L)), Level(L), Rng(Seed * 7u + 11u) {
	if (W.bGray) { T.Traffic = T.People = T.Beat = 0; bDispatch = false; } // the test room has no streets
	Cars.reserve(MostCars); People.reserve(MostWalkers); Cues.reserve(300); Meets.reserve(64);
	{ World Bare(W); for (size_t K = 0; K < Bare.Cars().size(); ++K) Bare.Leave(int(K)); Flat.Bake(district::MinX, district::MinY, district::MaxX, district::MaxY, [&](Pt P) { return !(std::fabs(P.X) < 4.4f && P.Y > -0.3f && P.Y < 11.3f) && Bare.Free(P, 0.05f); }); }
	Map.Build(Flat, [&](Pt P) { return KindOf(P); });
	// roads: every street lane is one leg, and every way over a junction is one more
	const auto& Ln = W.Lanes(); Legs.resize(Ln.size());
	const auto Measure = [](Leg& G) { G.S[0] = 0.f; for (int K = 1; K < G.N; ++K) G.S[K] = G.S[K - 1] + G.P[K].Dist(G.P[K - 1]); G.Long = G.S[G.N - 1]; };
	for (size_t K = 0; K < Ln.size(); ++K) if (!Ln[K].bWalk && Ln[K].Kind == 0) { Leg& G = Legs[K]; G.bRoad = true; G.N = 2; G.P[0] = Ln[K].A; G.P[1] = Ln[K].B; G.Speed = Ln[K].Speed; G.J = Ln[K].Junction; G.bNorthSouth = Ln[K].bNorthSouth; Measure(G); }
	for (size_t K = 0; K < Ln.size(); ++K) if (Legs[K].bRoad) for (int Q = 0; Q < 3; ++Q) {
		int At = Ln[K].Next[Q]; if (At < 0) continue;
		Leg G; G.bTurn = true; G.From = int(K); G.J = Legs[K].J; G.bNorthSouth = Legs[K].bNorthSouth; G.bLeft = Q == 1; G.P[G.N++] = Ln[K].B; G.Speed = Ln[size_t(At)].Speed;
		while (At >= 0 && Ln[size_t(At)].Kind == 1 && G.N < 8) { G.P[G.N++] = Ln[size_t(At)].B; At = Ln[size_t(At)].Next[0]; }
		if (At < 0 || !Legs[size_t(At)].bRoad) continue;
		if (G.P[G.N - 1].Dist(Ln[size_t(At)].A) > 0.3f) G.P[G.N++] = Ln[size_t(At)].A;
		G.To = At; Measure(G); Legs[K].Turn[Q] = int(Legs.size()); Legs.push_back(G);
	}
	for (size_t K = 0; K < Ln.size(); ++K) if (Legs[K].bRoad && Legs[K].Turn[0] + Legs[K].Turn[1] + Legs[K].Turn[2] > -3) RoadLegs.push_back(int(K));
	for (size_t A = 0; A < Legs.size(); ++A) for (size_t B = A + 1; B < Legs.size(); ++B) if (Legs[A].bTurn && Legs[B].bTurn && Legs[A].J == Legs[B].J && Legs[A].From != Legs[B].From) {
		bool bHit = Legs[A].To == Legs[B].To; for (float S = 0.f; !bHit && S <= Legs[A].Long; S += 1.f) for (float U = 0.f; !bHit && U <= Legs[B].Long; U += 1.f) bHit = On(int(A), S).Dist(On(int(B), U)) < 2.5f;
		if (bHit) { Legs[A].Hits.push_back(int(B)); Legs[B].Hits.push_back(int(A)); }
	}
	// pavements
	const auto CornerAt = [&](Pt P) { for (size_t K = 0; K < Corners.size(); ++K) if (Corners[K].At.Dist(P) < 1.2f) return int(K); Corners.push_back({P, {}}); return int(Corners.size()) - 1; };
	for (const auto& Q : Ln) if (Q.bWalk) {
		const int A = CornerAt(Q.A), B = CornerAt(Q.B); bool bNew = A != B; for (const Pavement& P : Paths) if ((P.A == A && P.B == B) || (P.A == B && P.B == A)) bNew = false;
		if (bNew) { Corners[size_t(A)].To.push_back(int(Paths.size())); Corners[size_t(B)].To.push_back(int(Paths.size())); Paths.push_back({A, B, Q.Junction, Q.bNorthSouth, Q.Kind == 1}); }
	}
	// named places; until the map has one of its own, a sensible corner stands in for it
	const auto Seek = [&](std::initializer_list<const char*> Ids, Pt Else) { for (const char* I : Ids) for (const auto& P : W.Places()) if (std::strstr(P.Id, I)) return P.At; return Else; };
	if (const auto* P = W.Find("hideout")) { Hideout = P->At; HideoutFace = P->Face; }
	Booth = Seek({"phone", "booth"}, W.Nearest(Pt{5.7f, -4.6f})); int Box = 0; for (const auto& P : W.Places()) if (P.Kind == 3 && Box < 2) CallBoxes[Box++] = P.At;
	for (; Box < 2; ++Box) CallBoxes[Box] = Corners.empty() ? Pt{} : W.Nearest(Corners[size_t(Box) * 7u % Corners.size()].At);
	Scores[0] = {EScore::CafeTill, "Cafe till", "Empty the till while the waitress is at the urn. Stop when she turns round.", Seek({"cafe"}, Pt{37.7f, -1.f})};
	Scores[1] = {EScore::HotelDesk, "Hotel desk", "Ring the desk from the phone booth. The clerk goes looking for the guest.", Seek({"hotel"}, Pt{26.7f, -1.f})};
	Scores[2] = {EScore::Newsstand, "Newsstand", "Take the money box while he serves somebody else.", Seek({"news"}, Pt{11.1f, -17.5f})};
	Scores[3] = {EScore::Truck, "Delivery truck", "Follow the truck. When it stops, the back is open until the driver returns. Or take the truck.", Pt{}};
	Scores[1].Need = 12.f; Scores[1].Pay = 90; Scores[2].Need = 5.f; Scores[2].Pay = 30; Scores[3].Need = 9.f; Scores[3].Pay = 120; Scores[0].Pay = 55;
	Pt Hid[5]; int NHid = 0; for (const auto& P : W.Places()) if (P.Kind == 4 && NHid < 5) Hid[NHid++] = P.At;
	const Pt Else[5] = {{-14.f, 14.f}, Booth, {-2.3f, -2.6f}, {20.f, -3.4f}, {60.f, 0.f}}; for (; NHid < 5; ++NHid) Hid[NHid] = W.Nearest(Else[NHid]);
	Secrets[0] = {ESecret::Place, "The empty chair", "A chair, a lamp and a flask of coffee, still warm. Somebody has been watching Moreau's back door for weeks. It was not you.", Hid[0]};
	Secrets[1] = {ESecret::Interaction, "Wrong number", "A woman's voice: \"Tell Wren the ledger was never in the bank.\" The line goes dead.", Hid[1]};
	Secrets[2] = {ESecret::Story, "The unsent letter", "\"Dear Mother, I signed what they put in front of me. The Heron did not do it. I saw who did.\" There is no name and no stamp.", Hid[2]};
	Secrets[3] = {ESecret::Joke, "Two bits", "You play the first five notes on the horn. From a dark window somebody knocks the last two, and then throws a shoe.", Hid[3]};
	Secrets[4] = {ESecret::Mystery, "The clock that owes five minutes", "The clock opens. Inside lie a tin mask with no name on it, and a key to a vault that nobody has built yet.", Hid[4]};
	for (int K = 3; K > 0; --K) std::swap(Order[K], Order[Rng.Below(K + 1)]);
	// cars at the kerb, traffic and people
	Know();
	for (int K = 0; K < T.Traffic; ++K) { const EAuto M = K == 0 ? EAuto::Truck : K == 1 ? EAuto::Squad : K % 4 == 2 ? EAuto::Taxi : K % 3 == 0 ? EAuto::Maroon : EAuto::Sedan; const int I = AddCar(M, {}, 0.f, EDriver::Traffic); if (I < 0) break; if (K == 0) TruckCar = I; bool bOn = false; for (int Q = 0; Q < 20 && !bOn; ++Q) bOn = Fill(Cars[size_t(I)], false); if (!bOn) Cars[size_t(I)].bGhost = true; }
	for (int K = 0; K < T.People + T.Beat; ++K) { const int I = Hire(K < T.Beat ? 1 : Rng.Below(2) ? 7 : 8, {}); if (I >= 0) for (int Q = 0; Q < 20 && !PlaceWalker(People[size_t(I)], false); ++Q) {} }
	Stands(); Home.Start(Map, Hideout); Home.Finish(Map); Hunt.Start(Map, Hideout); Hunt.Finish(Map); Cut.Start(Map, Hideout); Cut.Finish(Map); NextFill = 1.f; Hunt.Most = 230.f; Cut.Most = 200.f;
}
inline int Drive::AddCar(EAuto M, Pt At, float Yaw, EDriver By) {
	size_t I = 0; while (I < Cars.size() && !Cars[I].bGhost) ++I;
	if (I == Cars.size()) { if (I >= MostCars) return -1; Cars.emplace_back(); }
	if (I < Cars.size() && Cars[I].bGhost) { const Auto Old = Cars[I]; if (Old.Stand >= 0 || Old.bStamped) Stands(); }
	Auto C; C.Id = NextId++; C.Model = M; C.At = C.Was = At; C.Yaw = C.YawWas = Yaw; C.ZF = C.ZR = C.HF = C.HR = C.Heave = GroundAt(At); C.By = By; C.Pace = Rng.In(0.86f, 1.1f); C.NextFire = Rng.In(2.f, 4.f); C.Crew = M == EAuto::Squad ? 2 : 0; C.StopIn = Rng.In(15.f, 35.f); Cars[I] = C; return int(I);
}
inline void Drive::Know() { // World::Cars() is the one list of what stands. Whatever the job parks, takes away or hands over is the same here at once, so no car can be only seen or only felt
	const auto& L = W.Cars(); bool bOwned[256] = {}, bNew = false;
	for (Auto& C : Cars) if (C.Stand >= 0) { const auto& Q = L[size_t(C.Stand)]; if (C.bGuest && (!Q.bHere || Q.At.Dist(C.At) > 0.01f)) { C.bGhost = bNew = true; C.bGuest = false; C.Stand = -1; continue; } if (C.bGuest && Q.Who != 0) { bNew = true; C.bGuest = false; C.bSiren = C.Model == EAuto::Squad; } if (C.Stand < 256) bOwned[C.Stand] = true; }
	for (size_t K = 0; K < L.size() && K < 256; ++K) if (const auto Q = L[K]; Q.bHere && !bOwned[K]) if (const int I = AddCar(EAuto(std::clamp(Q.Model, 0, 4)), Q.At, YawOf(Q.Face), EDriver::None); I >= 0) { Auto& C = Cars[size_t(I)]; C.Stand = int(K); C.bSleep = true; C.bLamps = false; C.bGuest = Q.Who == 0; bNew |= C.bGuest; C.Crew = C.bGuest ? 0 : C.Crew; }
	if (bNew) for (Leg& G : Legs) if (G.bRoad) { G.bShut = false; const Pt D = Norm(G.P[1] - G.P[0]); for (const Auto& C : Cars) if (C.bGuest) { const Pt R = C.At - G.P[0]; const float S = Dot(R, D); G.bShut |= S > -3.f && S < G.Long + 3.f && std::fabs(Cross(D, R)) < 2.4f; } } // where the job's cars stand in the road nobody new drives in
}
inline void Drive::Rescue() { // a car whose middle has been outside the town or deep in a wall for a while: traffic is taken away, the player's comes back to the nearest piece of road
	if (W.bGray) return; for (Auto& C : Cars) { const bool bIn = std::isfinite(C.At.X + C.At.Y) && C.At.X > Flat.X0 && C.At.Y > Flat.Y0 && C.At.X < Flat.X0 + float(Flat.NX) * Ground::Cell && C.At.Y < Flat.Y0 + float(Flat.NY) * Ground::Cell && Flat.At(C.At) > -0.6f; C.Astray = (bIn && Flat.At(C.At) > 0.f) || C.bGhost || C.Freeing > 0.f ? 0.f : C.Astray + H; if (C.Astray < (bIn ? 8.f : 1.5f)) continue; C.Astray = 0.f; // just inside a wall it mostly frees itself before that
		if (&C != (Mine >= 0 ? &Cars[size_t(Mine)] : nullptr)) { if (C.By != EDriver::None || C.Stand < 0) { C.bGhost = true; ++Recycled; } continue; }
		const Pt P = std::isfinite(C.At.X + C.At.Y) ? C.At : Hideout; float Low = 1e9f; Pt To = P; float Yaw = C.Yaw; for (const Leg& L : Legs) if (L.bRoad) for (float S = 4.f; S < L.Long - 4.f; S += 3.f) { const Pt Q = Blend(L.P[0], L.P[size_t(L.N) - 1], S / L.Long); if (const float D = Q.Dist(P); D < Low) { Auto Try = C; Try.At = Q; Try.Yaw = YawOf(L.P[size_t(L.N) - 1] - L.P[0]); if (Fits(C, Q, Try.Yaw) && Into(Try) < 0.05f) { Low = D; To = Q; Yaw = Try.Yaw; } } }
		C.At = C.Was = C.Anchor = To; C.Yaw = C.YawWas = C.AnchorYaw = Yaw; C.V = {}; C.Spin = C.Stuck = 0.f; Nook.Phase = 0; Nook.Moves.clear(); Cam.bSet = false; } }
inline void Drive::Stands() { // keep the map's standing cars and ours the same. Changing the map of the walkers takes a while: one car in each step
	bool bDone = false;
	for (Auto& C : Cars) {
		if (C.At.X < district::MinX + 4.f || C.At.Y < district::MinY + 4.f || C.At.X > district::MaxX - 4.f || C.At.Y > district::MaxY - 4.f) continue; const bool bWreck = C.Health <= 0.f && C.By != EDriver::Player && Len(C.V) < 0.05f, bStill = !C.bGhost && ((C.bSleep && C.By == EDriver::None) || bWreck); if (C.bStamped && (!bStill || C.StoodAt.Dist(C.At) > 0.2f)) { Map.Stamp(C.StoodAt, 4.4f, -1, [&](Pt P) { return Gap(C.Model, C.StoodAt, Ahead(C.StoodYaw), P); }); C.bStamped = false; }
		if (bStill && !C.bStamped) { C.StoodAt = C.At; C.StoodYaw = C.Yaw; C.bStamped = true; Map.Stamp(C.At, 4.4f, 1, [&](Pt P) { return Gap(C, P); }); } if (C.bGuest) continue;
		if (C.Stand >= 0 && (C.bGhost || (C.By != EDriver::None && C.Health > 0.f) || W.Cars()[size_t(C.Stand)].At.Dist(C.At) > 0.25f)) { if (bDone) continue; bDone = true; W.Leave(C.Stand); C.Stand = -1; }
		if (!bDone && C.Stand < 0 && bStill) bDone = true, C.Stand = W.Park(C.At, Ahead(C.Yaw), C.Model == EAuto::Getaway ? 0 : int(C.Model));
	}
}

// ---------------------------------------------------------------- the rail that traffic follows
inline Pt Drive::On(int L, float S) const { const Leg& G = Legs[size_t(L)]; int K = 1; while (K < G.N - 1 && S > G.S[K]) ++K; const float D = G.S[K] - G.S[K - 1]; return Blend(G.P[K - 1], G.P[K], D > 0.f ? (S - G.S[K - 1]) / D : 0.f); }
inline Pt Drive::Along(int L, float S) const { const Leg& G = Legs[size_t(L)]; int K = 1; while (K < G.N - 1 && S > G.S[K]) ++K; return Norm(G.P[K] - G.P[K - 1]); }
inline Pt Drive::Rail(const Auto& C, float More) const {
	int L = C.Leg; float S = C.S + More; if (S > Legs[size_t(L)].Long && C.NextLeg >= 0) { S -= Legs[size_t(L)].Long; L = C.NextLeg; if (S > Legs[size_t(L)].Long && Legs[size_t(L)].bTurn) { S -= Legs[size_t(L)].Long; L = Legs[size_t(L)].To; } }
	return On(L, S) + LeftOf(Along(L, S)) * C.Off;
}
inline int Drive::Pick(const Auto& C) {
	const Leg& L = Legs[size_t(C.Leg)]; if (L.bTurn) return L.To;
	int Way[3], N = 0; for (bool bAny : {false, true}) if (!N) for (int K : L.Turn) if (K >= 0 && (bAny || !(Legs[size_t(Legs[size_t(K)].To)].bShut || Jammed(Legs[size_t(K)].To)))) Way[N++] = K; if (!N) return -1;
	if (C.By == EDriver::Police && Heat > 0) { int Best = Way[0]; float D = 1e9f; for (int K = 0; K < N; ++K) { const float Q = On(Legs[size_t(Way[K])].To, 25.f).Dist(LastSeen + LastV * std::min(4.f, Unseen)) + Rng.In(0.f, 45.f); if (Q < D) { D = Q; Best = Way[K]; } } return Best; }
	return Way[Rng.Below(N)];
}
inline bool Drive::Shown(const Auto& C) const { // may he see any part of it, also when he leans or takes a step, and from behind his car?
	const Pt You = Spot(), F = Ahead(C.Yaw) * Def(C).Long, L = LeftOf(Ahead(C.Yaw)) * Def(C).Wide, S = LeftOf(Norm(C.At - You)) * 0.6f; const Pt At[9] = {C.At, C.At + F + L, C.At + F - L, C.At - F + L, C.At - F - L, C.At + F, C.At - F, C.At + L, C.At - L};
	for (const Pt P : At) for (const float Z : {1.2f, 0.5f}) { for (const float K : {0.f, -1.f, 1.f, -0.5f, 0.5f}) if (W.Sees(You + S * K, 1.65f, P, Z)) return true; if (Mine >= 0 && Cam.bSet && W.Sees(Cam.Eye, Cam.EyeZ, P, Z)) return true; }
	return false;
}
inline bool Drive::Fill(Auto& C, bool bUnseen) { // put a car on some lane where nobody sees it appear
	if (RoadLegs.empty()) return false; const int L = RoadLegs[size_t(Rng.Below(int(RoadLegs.size())))];
	const float S = Rng.In(4.f, std::max(5.f, Legs[size_t(L)].Long - 14.f)); if (Legs[size_t(L)].bShut) return false; const Pt P = On(L, S), Me_ = Spot(); const float Yaw = YawOf(Along(L, S));
	if (bUnseen && (P.Dist(Me_) < 38.f || W.Sees(Me_, 1.6f, P, 1.2f))) return false;
	for (const Auto& O : Cars) if (&O != &C && !O.bGhost && O.At.Dist(P) < 9.f) return false;
	if (!Fits(C, P, Yaw)) return false; if (bUnseen) { Auto Try; Try.Model = C.Model; Try.At = P; Try.Yaw = Yaw; if (Shown(Try)) return false; }
	const Auto Old = C; C = Auto{}; C.Id = Old.Id; C.Model = Old.Model; C.By = Old.By; C.Pace = Rng.In(0.86f, 1.1f); C.Crew = Old.Crew; C.StopIn = Rng.In(12.f, 30.f); C.NextFire = Rng.In(2.f, 4.f);
	C.At = C.Was = P; C.Yaw = C.YawWas = Yaw; C.Leg = L; C.S = S; C.V = Ahead(Yaw) * (Legs[size_t(L)].Speed * 0.6f); C.NextLeg = Pick(C); return true;
}
// How far the way ahead is free, along the rail. Lead: how fast the thing in the way moves off.
inline float Drive::GapAhead(const Auto& C, float Far, float& Lead, int& Who, bool& bStill) const {
	const float Mine_ = Def(C).Long, Side = Def(C).Wide + (C.bPass ? 0.14f : 0.32f); float Best = Far; Lead = 99.f; Who = -1; bStill = false; Pt P[20], D[20]; float S[20]; int N = 0;
	for (float X = 0.8f; X < Far + Mine_ && N < 20; X += X < 12.f ? 1.5f : 2.4f) { P[N] = Rail(C, X); S[N] = X; D[N] = N ? Norm(P[N] - P[N - 1]) : Ahead(C.Yaw); ++N; }
	const auto Try = [&](int Id, Pt At, Pt V, auto&& Off) {
		for (int K = 0; K < N; ++K) if (Off(P[K]) < Side) { const float G = S[K] - Mine_; const float Go = Dot(V, D[K]); if (K == 0 && Dot(At - C.At, Ahead(C.Yaw)) < 0.f) return; if (G < Best) { Best = G; Lead = Go; Who = Id; bStill = Len(V) < 0.5f; } return; }
	};
	const auto Off_ = [&](Pt At, float R) { const float X = At.X - C.At.X, Y = At.Y - C.At.Y, L = Far + Mine_ + R; return X * X + Y * Y > L * L; };
	for (size_t K = 0; K < Cars.size(); ++K) { const Auto& O = Cars[K]; if (O.bGhost || Off_(O.At, 3.f) || O.Id == C.Id) continue; Try(int(K), O.At, O.V, [&](Pt Q) { return Gap(O, Q); }); }
	for (const Walker& O : People) if (O.bUsed && !Off_(O.At, 0.4f) && KindOf(O.At) == 0) { const Pt R = O.At - C.At; if (C.By == EDriver::Traffic && Dot(R, Ahead(C.Yaw)) < Mine_ && std::fabs(Cross(Ahead(C.Yaw), R)) > Def(C).Wide + 0.27f) continue; Try(1000 + O.Id, O.At, O.V, [&](Pt Q) { return Q.Dist(O.At) - 0.35f; }); } // who stands beside it is not in its way
	for (size_t K = 0; K < W.Rolls(0).size(); ++K) { const auto& O = W.Rolls(0)[K]; if (!Off_(O.At, 3.f)) Try(4000 + int(K), O.At, Pt{}, [&](Pt Q) { return Gap(EAuto(O.Model), O.At, O.Face, Q); }); } // the job's cars on their way
	if (Mine < 0 && KindOf(Me.At) == 0 && !Off_(Me.At, 0.4f)) Try(2000, Me.At, Me.Face * Me.Speed, [&](Pt Q) { return Q.Dist(Me.At) - 0.35f; });
	if (Block.bUp) for (int K = 0; K < Block.N; ++K) if (!Block.Horse[K].bBroken && !Off_(Block.Horse[K].At, 0.9f)) Try(3000 + K, Block.Horse[K].At, Pt{}, [&](Pt Q) { return Q.Dist(Block.Horse[K].At) - 0.9f; });
	return Best;
}
inline bool Drive::Waits(const Auto& O, const Auto& C) const { // O stands in the crossing and cannot leave it before C has gone
	const int To = int(&C - Cars.data()); if (O.Blocked < 3.f) return false; int K = O.BlockedBy; for (int N = 0; N < 6 && K >= 0 && K < int(Cars.size()); ++N) { if (K == To) return true; K = Cars[size_t(K)].BlockedBy; } return false;
}
inline bool Drive::MayGo(Auto& C) {
	const Leg &L = Legs[size_t(C.Leg)], &G = Legs[size_t(C.NextLeg)]; const int Lamp = World::Signal(L.J, L.bNorthSouth, Clock); const float U = C.Speed(), D = L.Long - C.S - Def(C).Long;
	if (Lamp == 0) return false; if (Lamp == 1 && !(D < U * U / 9.f) && !(G.bLeft && C.Waited > 3.f)) return false;
	int Going = 0; float Tail = 99.f;
	for (const Auto& O : Cars) {
		if (&O == &C || O.bGhost || O.By == EDriver::None) continue;
		if (O.Granted >= 0) { if (O.Granted != C.NextLeg) for (int K : G.Hits) if (K == O.Granted && !Waits(O, C)) return false; if (Legs[size_t(O.Granted)].To == G.To) ++Going; }
		if (O.Leg == G.To && O.S < 26.f && O.Speed() < 3.f) Tail = std::min(Tail, O.S - Def(O).Long); else if (O.Leg != G.To && O.Speed() < 1.f) { const Pt R = O.At - G.P[G.N - 1], Way = Along(G.To, 0.f); const float X = Dot(R, Way); if (X > 0.f && X < 14.f && std::fabs(Cross(Way, R)) < 2.4f) Tail = std::min(Tail, X - Def(O).Long); } // somebody stands across the way out of the junction
		if (G.bLeft && !(Lamp == 1 && C.Waited > 3.f) && O.Leg >= 0 && O.Leg != C.Leg && Legs[size_t(O.Leg)].bRoad && Legs[size_t(O.Leg)].J == L.J && Legs[size_t(O.Leg)].bNorthSouth == L.bNorthSouth && O.NextLeg >= 0 && !Legs[size_t(O.NextLeg)].bLeft && Legs[size_t(O.Leg)].Long - O.S < 20.f && O.Speed() > 1.f) return false;
	}
	return Tail > 6.5f * float(Going + 1) + 0.5f;
}
inline void Drive::SteerTo(Auto& C, Pt Aim, float Want) const {
	const Pt D = Aim - C.At, F = Ahead(C.Yaw); const float A = std::atan2(Cross(F, D), Dot(F, D)), U = C.Speed(), Lock = 0.6f / (1.f + U * U / 150.f);
	C.In.Steer = std::clamp(std::fabs(A) > 1.9f ? (A > 0.f ? 1.f : -1.f) : std::atan(2.f * Wheelbase * std::sin(A) / std::max(2.5f, Len(D))) / Lock, -1.f, 1.f); C.In.bHand = false;
	const float E = Want - U; C.In.Throttle = Want < 0.05f ? (U > 0.6f ? std::clamp(-0.25f - U * 0.12f, -1.f, 0.f) : 0.f) : E > 0.f ? std::min(1.f, 0.1f + E * 0.5f) : E < -0.5f ? std::clamp(E * 0.3f, -1.f, 0.f) : 0.f;
	if (C.In.Throttle < 0.f && U < 0.65f) C.In.Throttle = 0.f; if (Want < 0.05f && U < 0.65f) C.In.bHand = true;
}
inline void Drive::Cruise(Auto& C, float Cap, bool bLaw) {
	if (C.Leg < 0) { // find a lane that goes our way
		float Best = 1e9f; const Pt F = Ahead(C.Yaw);
		for (size_t K = 0; K < Legs.size(); ++K) if (Legs[K].bRoad) { const Leg& L = Legs[K]; const Pt D = Along(int(K), 0.f); const float S = std::clamp(Dot(C.At - L.P[0], D), 0.f, L.Long - 6.f), Q = On(int(K), S).Dist(C.At) + 7.f * (1.f - Dot(D, F)); if (Q < Best) { Best = Q; C.Leg = int(K); C.S = S; } }
		C.NextLeg = Pick(C); C.Granted = -1; C.Off = C.OffTo = 0.f;
	}
	{ const Pt D = Along(C.Leg, C.S), E = C.At - On(C.Leg, C.S); const float Was = C.S; C.S += Dot(C.V, D) * H + std::clamp(Dot(E, D), -2.f, 2.f) * 0.12f; C.S = std::max(0.f, C.S); C.Made += C.S - Was; if (Len(E) > 16.f) { C.Leg = -1; return; } }
	if (C.S >= Legs[size_t(C.Leg)].Long && C.NextLeg >= 0) { const bool bWasTurn = Legs[size_t(C.Leg)].bTurn; C.S -= Legs[size_t(C.Leg)].Long; C.Leg = C.NextLeg; C.NextLeg = Pick(C); C.Waited = 0.f; if (bWasTurn) C.Granted = -1; }
	if (C.S >= Legs[size_t(C.Leg)].Long) { C.S = Legs[size_t(C.Leg)].Long; C.Halt = 1.f; C.Still += 1.f; }
	const Leg& L = Legs[size_t(C.Leg)]; const float U = C.Speed(); const bool bWild = C.Mood == EMood::Panic;
	float Want = std::min(Cap, L.Speed * C.Pace * (bWild ? 1.55f : bLaw ? 1.35f : 1.f)); C.Off = Toward(C.Off, C.OffTo, 1.7f * H * std::min(1.f, U / 2.f));
	if (!L.bTurn && C.NextLeg >= 0) {
		const Leg& N = Legs[size_t(C.NextLeg)]; const float D = L.Long - C.S, Line = D - Def(C).Long - 0.4f; Want = std::min(Want, std::sqrt(N.Speed * N.Speed * (bLaw || bWild ? 1.4f : 1.f) + 2.f * 2.4f * D));
		if (C.Granted != C.NextLeg && Line < 16.f) { if (bWild || bLaw || Line < -1.6f || MayGo(C)) C.Granted = C.NextLeg; else { Want = std::min(Want, std::sqrt(std::max(0.f, 2.f * 2.6f * (Line - 0.3f)))); if (Line < 0.5f) Want = 0.f; if (U < 0.5f) { C.Waited += H; if (C.By == EDriver::Traffic && C.Waited > 4.f && Jammed(N.To)) { C.NextLeg = Pick(C); C.Waited = 0.f; } } } }
		else if (C.Granted == C.NextLeg && U < 0.4f && Line > -0.5f) { C.Waited += H; if (C.Waited > 6.f) { C.Granted = -1; C.Waited = 0.f; } }
	}
	if (C.By == EDriver::Traffic && !L.bTurn) { // one at a time past the narrow place: who meets a car that is passing something waits until it is back in its lane
		for (const Auto& O : Cars) if (&O != &C && !O.bGhost && O.At.Dist(C.At) < 13.f && std::any_of(O.Move + 2, O.Move + 9, [](float M) { return M != 0.f; }) && Dot(O.At - C.At, Ahead(C.Yaw)) > -2.f) Want = 0.f; // it turns round there: leave it the room
		if (C.bPass) Want = std::min(Want, 4.5f); else for (const Auto& O : Cars) if (O.bPass && !O.bGhost && O.Leg >= 0 && O.OffTo > 0.8f && &O != &C && O.At.Dist(C.At) < 60.f) { const Pt D = Along(C.Leg, C.S); if (Dot(Along(O.Leg, O.S), D) > -0.9f || Dot(O.At - C.At, D) < 0.f) continue; const Pt R = On(O.Leg, std::min(O.Dodge + 6.f, Legs[size_t(O.Leg)].Long)) - C.At; if (const float A = Dot(R, D) - Def(C).Long; A > -1.f && std::fabs(Cross(D, R)) < 6.f) Want = std::min(Want, std::sqrt(2.f * 2.6f * std::max(0.f, A - 1.f))); }
	}
	float Lead; int Who; bool bStill; const float Free = GapAhead(C, 7.f + U * 1.5f + U * U * 0.13f, Lead, Who, bStill);
	if (Who >= 0) { const float Safe = Who >= 1000 ? 2.4f : C.By == EDriver::Traffic && !C.bPass && bStill && !L.bTurn && Cars[size_t(Who)].By == EDriver::None ? 4.2f : 1.7f, Room = std::max(0.f, Free - Safe); const float V = std::sqrt(2.f * 3.4f * Room + std::max(0.f, Lead) * std::max(0.f, Lead)); Want = std::min(Want, Free < Safe * 0.7f && Lead < 1.f ? 0.f : V); }
	const bool bHeld = Who >= 0 && U < 0.6f && Want < 1.f && Free < 5.f; C.Blocked = bHeld ? C.Blocked + H : std::max(0.f, C.Blocked - 2.f * H); C.BlockedBy = Who; C.NextHorn -= H; C.Jam = bHeld ? C.Jam + H : U > 2.5f ? 0.f : C.Jam;
	if (C.By == EDriver::Traffic && bHeld && !L.bTurn && bStill && C.Sat > 12.f && C.Shy <= 0.f && L.Long - C.S < 9.f && C.NextLeg >= 0) for (const int K : L.Turn) if (K >= 0 && K != C.NextLeg && !Legs[size_t(Legs[size_t(K)].To)].bShut) { auto T_ = C; T_.NextLeg = K; T_.Granted = -1; T_.Off = T_.OffTo = 0.f; float Lead_; int Who_; bool bStill_; if (GapAhead(T_, 13.f, Lead_, Who_, bStill_) > 12.f && MayGo(T_)) { C.NextLeg = K; C.Granted = -1; C.Off = C.OffTo = C.Blocked = 0.f; C.bPass = false; return; } } // the way it wanted is blocked: then it goes another way
	if (C.By == EDriver::Traffic && bHeld && Who < 1000 && C.Sat > 32.f && C.NextPlan <= 0.f && Cars[size_t(Who)].By == EDriver::Traffic && Cars[size_t(Who)].Sat > 32.f && (Wit.Car < 0 || Wit.Car == Who)) if (const float Mine_ = std::min(4.5f, Behind(C)); Mine_ > 1.2f) { std::fill(C.Move, C.Move + MostMoves, 0.f); C.Move[1] = -Mine_ + 0.2f; C.MoveSteer[1] = 0.f; C.MoveFor = 0.f; C.Rest = 12.f; C.NextPlan = 25.f; return; } // he in front has been stuck for long: make room for him
	const bool bAstray = C.By == EDriver::Traffic && !L.bTurn && On(C.Leg, C.S).Dist(C.At) > 3.f && KindOf(C.At) != 0; // wedged on the pavement, mostly a patrol car after a hunt
	if (bAstray && C.Sat > 8.f && Wit.Car < 0) { if (C.NextPlan > 0.f) { SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); return; } if (std::fabs(U) < 0.4f) { Think(C); return; } C.In = {}; C.In.bHand = true; return; } // it looks for a way out; if there is none it stays parked where it is, out of everybody's way, and tries again later
	if (C.By == EDriver::Traffic && C.Sat > 28.f && C.NextPlan <= 0.f && Wit.Car < 0 && std::fabs(U) < 0.4f && ((bHeld && bStill && C.Blocked > 1.f && (Who >= 2000 || (Who < 1000 && (Cars[size_t(Who)].By != EDriver::Traffic || C.Sat > 70.f)))) || (Want > 1.f && C.Still > 0.5f))) { Think(C); return; }
	if (bHeld && C.Blocked > 2.2f && C.NextHorn <= 0.f && (Who >= 1000 || (Cars[size_t(Who)].By != EDriver::Traffic || Cars[size_t(Who)].Halt > 0.f))) { C.NextHorn = Rng.In(2.5f, 6.f); Say(EDriveCue::Horn, C.Id, C.At); }
	if (C.By == EDriver::Traffic && bHeld && Who < 1000 && C.Blocked > 2.f && (C.bPass || std::max(C.Off, C.OffTo) > 1.5f)) { C.bPass = false; C.Off = C.OffTo = C.Blocked = 0.f; C.Shy = 4.f; Shunt(C); return; } // overtaking has failed: back behind the one it wanted to pass
	if (C.By == EDriver::Traffic && bHeld && L.bTurn && bStill && C.Blocked > 2.f && Who < 1000 && Cars[size_t(Who)].By != EDriver::Traffic && L.Long - C.S < 9.f && C.NextLeg >= 0) { C.S = 0.f; C.Leg = C.NextLeg; C.NextLeg = Pick(C); C.Waited = 0.f; C.Granted = -1; C.Blocked = 4.f; return; } // left standing at the way out of the crossing: it counts as out, and passes it from there
	if (bHeld && !L.bTurn && bStill && C.Shy <= 0.f && C.Blocked > 3.5f && std::fabs(C.OffTo) < 0.1f && ((Who < 1000 && (Cars[size_t(Who)].By != EDriver::Traffic || Cars[size_t(Who)].Halt > 1.f || Cars[size_t(Who)].Health <= 0.f)) || Who >= 2000)) {
		if (C.By == EDriver::Traffic) { if (!PassBy(C, Who, Free)) { C.Shy = 1.2f; if (C.Idle > 18.f && TurnBack(C)) return; } }
		else { bool bOk = true; const Pt D = Along(C.Leg, C.S); for (const Auto& O : Cars) if (&O != &C && !O.bGhost) { const Pt R = O.At - C.At; const float A = Dot(R, D), B = Cross(D, R); if (A > -4.f && A < (Dot(O.V, D) < -1.f ? 42.f : 15.f) && B > 1.9f && B < 5.4f) bOk = false; }
			if (bOk && L.Long - C.S > 14.f && Flat.Clear(C.At + LeftOf(D) * 3.7f, C.At + LeftOf(D) * 3.7f + D * 14.f, 1.1f)) { C.OffTo = 3.7f; C.Back = Free < 2.6f ? 0.9f : 0.f; C.BackSteer = 0.f; C.Dodge = C.S + 9.f + Free; } }
	}
	if (std::fabs(C.OffTo) > 0.1f && (C.S > C.Dodge || L.bTurn)) { C.OffTo = 0.f; C.bPass = false; }
	if (C.By == EDriver::Traffic) { if (C.Blocked > 7.f && bStill && Who < 1000 && (Cars[size_t(Who)].By != EDriver::Traffic || Cars[size_t(Who)].Health <= 0.f)) { C.Blocked = 3.6f; if (C.Tries < 3) Shunt(C); } else if (C.Blocked > 7.f && Who < 1000) { C.Blocked = 5.f; Yield(C); } } else if (C.Blocked > 12.f && C.Back <= 0.f && bStill) { C.Back = 1.6f; C.BackSteer = Rng.In(-0.6f, 0.6f); C.Blocked = 6.f; C.OffTo = 0.f; }
	if (C.By == EDriver::Traffic && bHeld && !L.bTurn && !C.bPass && C.Idle > 28.f && Who < 1000 && C.Shy <= 0.f) { C.Shy = 2.5f; if (TurnBack(C)) return; }
	SteerTo(C, Rail(C, 3.4f + 0.42f * std::fabs(U)), Want);
	if (U < 0.3f && Want > 1.f) { C.Still += H; if (C.Still > 1.6f) { if (C.By != EDriver::Traffic || !((C.Idle > 15.f && !L.bTurn && (TurnBack(C, C.Leg) || (C.Idle > 25.f && TurnBack(C)))) || Shunt(C))) { C.Back = 1.3f; C.BackSteer = -C.In.Steer; } C.Still = 0.f; } } else if (U > 1.f) C.Still = 0.f;
}
// Caught on something: which short shunt, back and forward or forward and back, lets it drive on along its lane? It is tried in the head first, so it never repeats what cannot work.
inline bool Drive::Roomy(const Auto& C, Pt At, float Yaw) const {
	if (!Fits(C, At, Yaw, 0.02f)) return false; Auto Try; Try.Model = C.Model; Try.At = At; Try.Yaw = Yaw; Pt N, P; float Deep, Now;
	for (const Auto& O : Cars) if (O.Id != C.Id && !O.bGhost && std::fabs(O.At.X - At.X) < 6.4f && std::fabs(O.At.Y - At.Y) < 6.4f && Overlap(Try, O, N, Deep, P) && !(Overlap(C, O, N, Now, P) && Deep < Now + 0.01f)) return false;
	return true;
}
inline float Drive::Run(Auto C, float Far) const { // how far it gets from here along its lane, as SteerTo drives
	for (float S = 0.f; S < Far; S += 0.4f) {
		const Pt D = Rail(C, 3.8f) - C.At, F = Ahead(C.Yaw); const float A = std::atan2(Cross(F, D), Dot(F, D)), W_ = std::clamp(std::fabs(A) > 1.9f ? (A > 0.f ? 1.f : -1.f) : std::atan(2.f * Wheelbase * std::sin(A) / std::max(2.5f, Len(D))) / 0.6f, -1.f, 1.f); const Pt Was = C.At; Auto Next = C; Creep(Next, W_, 0.4f); if (!Roomy(C, Next.At, Next.Yaw)) return S; C = Next; C.S = std::min(C.S + std::max(0.f, Dot(C.At - Was, Along(C.Leg, C.S))), Legs[size_t(C.Leg)].Long + 8.f); if (C.OffTo > 0.1f && C.S > C.Dodge) C.OffTo = 0.f; C.Off = Toward(C.Off, C.OffTo, 0.14f);
	}
	return Far;
}
inline bool Drive::Shunt(Auto& C, float Far) {
	if (C.Leg < 0) return false; ++C.Tries; float Best = Run(C, Far) - (C.Tries > 1 ? 4.f : 1.f); C.Move[0] = C.Move[1] = C.MoveFor = 0.f; if (Best > Far - 1.5f) return false;
	const auto Arc = [&](Auto& T_, float Dir, float Steer_, float Long_) { for (float S = 0.f; S < Long_ - 0.01f; S += 0.4f) { Creep(T_, Steer_, 0.4f * Dir); if (!Roomy(C, T_.At, T_.Yaw)) return false; } return true; };
	for (const float Dir : {-1.f, 1.f}) for (const float A : {-1.f, 0.f, 1.f}) { Auto One = C; for (const float Go : {0.8f, 1.6f, 2.8f}) { if (!Arc(One, Dir, A, Go - (Go > 2.f ? 1.6f : Go > 1.f ? 0.8f : 0.f))) break;
		const float V = Run(One, Far) - Go * 0.3f + Rng.In(0.f, 0.5f * float(std::min(C.Tries, 6))); if (V > Best) { Best = V; C.Move[1] = Go * Dir; C.MoveSteer[1] = A; C.Move[0] = 0.f; } if (V > Far - 1.f) continue;
		for (const float B : {-1.f, 0.f, 1.f}) if (B != A) { Auto Two = One; for (const float Off : {0.8f, 1.6f, 2.8f}) { if (!Arc(Two, -Dir, B, Off - (Off > 2.f ? 1.6f : Off > 1.f ? 0.8f : 0.f))) break; const float W_ = Run(Two, Far) - (Go + Off) * 0.3f + Rng.In(0.f, 0.5f * float(std::min(C.Tries, 6))); if (W_ > Best) { Best = W_; C.Move[1] = Go * Dir; C.MoveSteer[1] = A; C.Move[0] = -Off * Dir; C.MoveSteer[0] = B; } } }
	} }
	return C.Move[0] != 0.f || C.Move[1] != 0.f;
}
// Something stands in its lane and does not move off. Past it, on the right if there is room, else over the other lane when nobody comes, all of it tried in the head first
inline bool Drive::PassBy(Auto& C, int Who, float Free) {
	const Leg& L = Legs[size_t(C.Leg)]; const Pt D = Along(C.Leg, C.S), N = LeftOf(D), Rail_ = On(C.Leg, C.S); const float Wide = Def(C).Wide, Long = Def(C).Long; float Lo = 0.f, Hi = 0.f, End = Free + Long + 1.f;
	if (Who < 1000) { const Auto& O = Cars[size_t(Who)]; const Pt F = Ahead(O.Yaw); const float A = std::fabs(Dot(F, D)), B = std::fabs(Cross(F, D)), Y = Dot(O.At - Rail_, N), Half = B * Def(O).Long + A * Def(O).Wide; Lo = Y - Half; Hi = Y + Half; End = Dot(O.At - C.At, D) + A * Def(O).Long + B * Def(O).Wide; }
	else if (Who == 2000) { const float Y = Dot(Me.At - Rail_, N); Lo = Y - 0.5f; Hi = Y + 0.5f; } else { Lo = -1.6f; Hi = 1.6f; End += 2.f; }
	const float Past_ = End + Long + 0.7f, Left_ = L.Long - C.S - Past_; if (Left_ < -5.f || C.NextLeg < 0) return false; if (Left_ < 9.f && !MayGo(C)) return false; // so near the junction it goes only when it can go on
	const float Try[6] = {Lo - Wide - 0.3f, Lo - Wide - 0.65f, Hi + Wide + 0.3f, Hi + Wide + 0.7f, 3.7f, Hi + Wide + 1.2f}; bool bMeets = false; float Room = 99.f; int Facing = -1;
	for (const Auto& O : Cars) if (&O != &C && !O.bGhost) { const Pt R = O.At - C.At; const float A = Dot(R, D), B = Dot(O.At - Rail_, N); if (A < -5.f || B < 1.9f || B > 6.f || int(&O - Cars.data()) == Who) continue; if (Dot(O.V, D) < -0.5f && A < 42.f) bMeets = true; else if (Dot(O.V, D) > 0.5f && A < 15.f) bMeets = true; else if (O.By == EDriver::Traffic && Dot(Ahead(O.Yaw), D) < -0.5f && A > 0.f && A - Def(O).Long < Room) { Room = A - Def(O).Long; Facing = int(&O - Cars.data()); } if (O.bPass && A < 42.f) bMeets = true; }
	const int First = C.Tries % 6; ++C.Tries; Auto Best; bool bOk = false;
	for (int K = 0; K < 6 && !bOk; ++K) { const float Off = Try[K]; if (std::fabs(Off) < 0.05f || Off < -3.3f || Off > 6.6f || (Off + Wide > 1.9f && (bMeets || Room < Past_ + 4.f))) continue; Auto T_ = C; T_.Off = T_.OffTo = Off; T_.Dodge = C.S + Past_; T_.Tries = 0; T_.bPass = true; const float Far = Past_ + 6.f; std::fill(T_.Move, T_.Move + MostMoves, 0.f);
		if (Run(T_, Far) >= Far) bOk = true; else if (K == First && Shunt(T_, Far)) { Auto E = T_; for (int J = 1; J >= 0; --J) for (float S = 0.f, Go = std::fabs(T_.Move[J]); S < Go - 0.01f; S += 0.4f) Creep(E, T_.MoveSteer[J], T_.Move[J] > 0.f ? 0.4f : -0.4f); bOk = Run(E, Far) >= Far - 1.f; } if (bOk) Best = T_; }
	if (!bOk) { // nose to nose with one that wants to come the other way: who has more room behind backs off and lets him through
		if (const float Mine_ = Facing >= 0 && Room < Past_ + 4.f && !bMeets ? Behind(C) : 0.f; Mine_ > 3.f) { const float His = Behind(Cars[size_t(Facing)]); if (Mine_ > His + 0.1f || (Mine_ > His - 0.1f && int(&C - Cars.data()) > Facing)) { std::fill(C.Move, C.Move + MostMoves, 0.f); C.Move[1] = -Mine_ + 0.2f; C.MoveSteer[1] = 0.f; C.MoveFor = 0.f; C.Rest = 9.f; return true; } }
		return false; }
	C.Off = C.OffTo = Best.Off; C.Dodge = Best.Dodge; C.bPass = true; C.Blocked = 0.f; std::copy(Best.Move, Best.Move + MostMoves, C.Move); std::copy(Best.MoveSteer, Best.MoveSteer + MostMoves, C.MoveSteer); C.MoveFor = 0.f; if (Left_ < 9.f) C.Granted = C.NextLeg; return true;
}
// It has stood for long and nothing moves: back a little if there is room behind, about in three pulls, and away on the other lane
inline bool Drive::TurnBack(Auto& C, int Other) {
	const Leg& L = Legs[size_t(C.Leg)]; if (Other < 0) for (const int K : RoadLegs) if (Legs[size_t(K)].P[0].Dist(L.P[L.N - 1]) < 6.f && Legs[size_t(K)].P[Legs[size_t(K)].N - 1].Dist(L.P[0]) < 6.f) Other = K; if (Other < 0 || C.S < 3.f || L.Long - C.S < 5.f) return false;
	const Leg& G = Legs[size_t(Other)]; Auto T_ = C; T_.Leg = Other; T_.NextLeg = -1; T_.Off = T_.OffTo = 0.f; T_.bPass = false; const auto Put = [&](Auto& Q) { Q.S = std::clamp(Dot(Q.At - G.P[0], Norm(G.P[1] - G.P[0])), 0.f, G.Long); };
	for (const Auto& O : Cars) if (&O != &C && !O.bGhost && std::fabs(O.Speed()) > 1.f && O.At.Dist(C.At) < 24.f && Dot(C.At - O.At, O.V) > 0.f) return false; // somebody comes
	const auto Pull = [&](Auto& Q, float Steer_, float Dir, float Most, auto&& Done) { float S = 0.f; while (S < Most - 0.01f) { Auto E = Q; Creep(E, Steer_, 0.4f * Dir); if (!Roomy(C, E.At, E.Yaw)) break; Q = E; S += 0.4f; if (Done(Q)) break; } return S; };
	const auto Out = [&](Auto& Q) { Put(Q); if (Dot(Ahead(Q.Yaw), Norm(G.P[1] - G.P[0])) < 0.2f) return false; const float Far = std::min(10.f, G.Long - Q.S); return Far > 3.f && Run(Q, Far) >= Far - 0.1f; }; float Low = 1e9f;
	for (const float Back_ : {0.f, 2.f, 4.f, 6.f}) for (const float First : {1.f, -1.f}) if (Low > 1e8f || First < 0.f) { // forward to the left as far as it goes, back to the right as far as it goes, and again
		Auto Q = T_; float M[9] = {}, W_[9] = {}, Sum = Back_; if (Back_ > 0.f && Pull(Q, 0.f, -1.f, Back_, [](Auto&) { return false; }) < Back_ - 0.1f) break; M[8] = -Back_; bool bOk = false;
		for (int K = 7; K >= 0 && !bOk; --K) { const float Dir = K & 1 ? First : -First, Go = Pull(Q, Dir, Dir, 8.f, [&](Auto& E) { return bOk = Out(E); }); M[K] = Go * Dir; W_[K] = Dir; Sum += Go + 1.f; if (Sum > Low) break; } if (bOk && Sum < Low) { Low = Sum; std::copy(M, M + 9, C.Move); std::copy(W_, W_ + 9, C.MoveSteer); } }
	if (Low > 1e8f) return false; std::fill(C.Move + 9, C.Move + MostMoves, 0.f); C.Leg = Other; Put(C); C.NextLeg = Pick(C); C.Granted = -1; C.Off = C.OffTo = C.Blocked = C.Waited = C.MoveFor = C.Still = 0.f; C.bPass = false; C.Shy = 3.f; C.Idle = std::min(C.Idle, 10.f); return true;
}
// Where the tricks above fail: every place and heading within 14 m it can roll to, the shortest way first, until its own lane, the other one or the way over the crossing lies free ahead of it
inline void Drive::Think(Auto& C) {
	auto& T_ = Wit; T_.bFine = C.bFine; T_.Car = int(&C - Cars.data()); T_.Id = C.Id; T_.Popped = 0; T_.O = {C.At, C.Yaw}; constexpr size_t All = 57 * 57 * 24; T_.G.assign(All, 1e9f); T_.From.assign(All, -1); T_.Act.assign(All, 0); T_.P.resize(All); T_.Open.clear(); const size_t K = 28 + 57 * 28; T_.G[K] = 0.f; T_.P[K] = T_.O; T_.Open.push_back({0.f, int(K)});
}
inline bool Drive::Away(const Auto& C, const Pose3& Q, int L, float& S) const { // could it drive on along that lane from there?
	if (L < 0) return false; const Leg& G = Legs[size_t(L)]; float D = 1e9f; S = 0.f; if (!G.bTurn) { S = std::clamp(Dot(Q.At - G.P[0], Norm(G.P[G.N - 1] - G.P[0])), 0.f, G.Long); D = On(L, S).Dist(Q.At); } else for (float X = 0.f; X <= G.Long; X += 0.5f) if (const float E = On(L, X).Dist(Q.At); E < D) { D = E; S = X; }
	if (D > 1.3f || S > G.Long - 0.5f || Dot(Ahead(Q.Yaw), Along(L, S)) < 0.75f) return false; Auto T_ = C; if (L != C.Leg) T_.NextLeg = G.bTurn ? G.To : -1; T_.At = Q.At; T_.Yaw = Q.Yaw; T_.Leg = L; T_.S = S; T_.Off = T_.OffTo = 0.f; T_.bPass = false; const float Far = L == C.Leg || G.bTurn ? 11.f : std::min(11.f, G.Long - S); return Far > 3.f && Run(T_, Far) >= Far - 0.1f;
}
inline bool Drive::Thought(Auto& C) { // true: it has made up its mind, one way or the other
	auto& T_ = Wit; const auto Worse = [](const std::pair<float, int>& A, const std::pair<float, int>& B) { return A.first > B.first; }; const auto Done = [&](float Again) { T_.Car = -1; C.NextPlan = Again; if (Again > 11.f) C.bFine = Again > 19.f ? false : !C.bFine; if (Again == 12.f && C.bFine) C.NextPlan = 0.5f; return true; }; const float Step_ = T_.bFine ? 0.2f : 0.4f, Per = T_.bFine ? 4.f : 2.f;
	const auto Room = [&](Pt At, float Yaw) { if (!T_.bFine) return Roomy(C, At, Yaw); if (!Fits(C, At, Yaw, 0.045f)) return false; Auto Try; Try.Model = C.Model; Try.At = At; Try.Yaw = Yaw; Pt N, P; float Deep, Now; for (const Auto& O : Cars) if (O.Id != C.Id && !O.bGhost && std::fabs(O.At.X - At.X) < 6.4f && std::fabs(O.At.Y - At.Y) < 6.4f && Overlap(Try, O, N, Deep, P) && !(O.By == EDriver::None && !O.bGuest && Deep < 0.35f) && !(Overlap(C, O, N, Now, P) && Deep < Now + 0.01f)) return false; return true; };
	if (T_.O.At.Dist(C.At) > 0.4f || std::fabs(Turned(C.Yaw - T_.O.Yaw)) > 0.1f) return Done(2.f); int Other = -1; { const Leg& L = Legs[size_t(C.Leg)]; for (const int K : RoadLegs) if (Legs[size_t(K)].P[0].Dist(L.P[L.N - 1]) < 6.f && Legs[size_t(K)].P[Legs[size_t(K)].N - 1].Dist(L.P[0]) < 6.f) Other = K; }
	for (int N = 0; N < 40; ++N) {
		if (T_.Open.empty() || T_.Popped > 24000) return Done(12.f); std::pop_heap(T_.Open.begin(), T_.Open.end(), Worse); const auto [Cost, K] = T_.Open.back(); T_.Open.pop_back(); if (Cost > T_.G[size_t(K)] + 0.001f) continue; ++T_.Popped; const Pose3 Q = T_.P[size_t(K)]; const int Last = T_.Act[size_t(K)];
		if (Cost > 0.f) for (const int L : {C.Leg, Other, C.NextLeg}) { float S; if (!Away(C, Q, L, S)) continue; if (L == C.NextLeg && !MayGo(C)) continue;
			for (const Auto& O : Cars) if (&O != &C && !O.bGhost && std::fabs(O.Speed()) > 1.f && O.At.Dist(C.At) < 24.f && Dot(C.At - O.At, O.V) > 0.f) return Done(1.5f); // somebody comes
			float M[MostMoves] = {}, W_[MostMoves] = {}; int I = -1, Was = 99; for (int J = K; T_.From[size_t(J)] >= 0; J = T_.From[size_t(J)]) { const int A = T_.Act[size_t(J)]; if (A != Was) { if (++I >= MostMoves) return Done(12.f); Was = A; W_[I] = float((A - 1) % 3 - 1); } M[I] += A > 3 ? -2.f * Step_ : 2.f * Step_; }
			std::copy(M, M + MostMoves, C.Move); std::copy(W_, W_ + MostMoves, C.MoveSteer); if (L != C.Leg) { C.Leg = L; C.NextLeg = Pick(C); C.Granted = L == C.NextLeg ? L : -1; } C.S = S; C.Off = C.OffTo = C.Blocked = C.Waited = C.MoveFor = C.Still = 0.f; C.bPass = false; C.Shy = 3.f; C.Idle = std::min(C.Idle, 10.f); C.Sat = 0.f; return Done(20.f); }
		for (int A = 1; A <= 6; ++A) { const float Dir = A > 3 ? -1.f : 1.f, Steer_ = float((A - 1) % 3 - 1); Auto E = C; E.At = Q.At; E.Yaw = Q.Yaw; bool bOk = true; for (int J = 0; J < 2 && bOk; ++J) { Creep(E, Steer_, Step_ * Dir); bOk = Room(E.At, E.Yaw); } if (!bOk) continue;
			const Pt R = E.At - T_.O.At; const int X = int(std::lround(R.X * Per)) + 28, Y = int(std::lround(R.Y * Per)) + 28; if (X < 0 || Y < 0 || X > 56 || Y > 56) continue; const int Z = ((int(std::lround(Turned(E.Yaw - T_.O.Yaw) * 24.f / 6.2831853f)) % 24) + 24) % 24, To = X + 57 * (Y + 57 * Z);
			const float New = Cost + (Dir < 0.f ? 2.5f : 2.f) * Step_ + (Last && (Last > 3) != (A > 3) ? 1.4f : 0.f) + (Last && Last != A ? 0.3f : 0.f); if (To == K || New >= T_.G[size_t(To)] - 0.001f) continue; T_.G[size_t(To)] = New; T_.From[size_t(To)] = K; T_.Act[size_t(To)] = static_cast<signed char>(A); T_.P[size_t(To)] = {E.At, E.Yaw}; T_.Open.push_back({New, To}); std::push_heap(T_.Open.begin(), T_.Open.end(), Worse); }
	}
	return false;
}
inline float Drive::Behind(const Auto& C) const { Auto T_ = C; for (float S = 0.f; S < 6.f; S += 0.4f) { Creep(T_, 0.f, -0.4f); if (!Roomy(C, T_.At, T_.Yaw)) return S; } return 6.f; }
inline bool Drive::Yield(Auto& C) { // every one of them waits for the next, in a ring: the one with the most room behind it backs out
	const int Me_ = int(&C - Cars.data()); int K = C.BlockedBy, N = 0; float Most = 0.f; for (; N < 10 && K != Me_; ++N) { if (K < 0 || K >= int(Cars.size()) || Cars[size_t(K)].By != EDriver::Traffic) return false; const Auto& O = Cars[size_t(K)]; Most = std::max(Most, Behind(O)); K = O.BlockedBy; }
	const float Mine_ = K == Me_ ? Behind(C) : 0.f; if (Mine_ < 1.5f || Mine_ < Most) return false; C.Move[0] = 0.f; C.Move[1] = -Mine_; C.MoveSteer[1] = 0.f; C.MoveFor = 0.f; C.Rest = 3.5f; return true;
}
inline void Drive::Traffic(Auto& C) {
	C.Shy -= H; C.NextPlan -= H; C.Sat += H; if (C.At.Dist(C.SatAt) > 3.f) { C.Sat = 0.f; C.SatAt = C.At; } C.Idle += H; if (C.Made > C.Most + 2.f || C.At.Dist(C.IdleAt) > 9.f) { C.Most = C.Made; C.Idle = 0.f; C.Tries = 0; C.IdleAt = C.At; }
	C.MoodLeft -= H; if (C.MoodLeft <= 0.f) C.Mood = EMood::Calm;
	if (C.Shoved > 0.f) { C.Shoved -= H; C.In = {}; return; }
	if (C.Halt > 0.f || C.Mood == EMood::Duck) { C.Halt -= H; C.NextHorn -= H; if (C.NextHorn <= 0.f && C.Crash > 0.f) { C.NextHorn = 9.f; Say(EDriveCue::Horn, C.Id, C.At); } SteerTo(C, C.At + Ahead(C.Yaw) * 6.f, 0.f); return; }
	if (int K = MostMoves - 1; [&] { while (K > 0 && C.Move[K] == 0.f) --K; return C.Move[K] != 0.f; }()) { // a shunt, metre by metre
		const float Dir = C.Move[K] > 0.f ? 1.f : -1.f, U = C.Speed(); const Pt B = C.At + Ahead(C.Yaw) * (Dir * (Def(C).Long + 0.5f)); bool bFolk = Mine < 0 && Me.At.Dist(B) < 1.3f; for (const Auto& O : Cars) bFolk |= &O != &C && !O.bGhost && Len(O.V) > 0.5f && O.At.Dist(B) < 6.f && Gap(O, B) < 1.f; for (const Walker& P : People) bFolk |= P.bUsed && P.At.Dist(B) < 1.2f;
		C.Move[K] -= U * H; C.MoveFor += H; if (C.Move[K] * Dir <= 0.05f || C.MoveFor > 10.f) { C.Move[K] = 0.f; C.MoveFor = 0.f; }
		const float Lock = 0.6f / (1.f + U * U / 150.f); C.In = {bFolk || std::fabs(C.Steer - C.MoveSteer[K] * Lock) > 0.15f ? 0.f : std::fabs(U) < 1.3f ? 0.55f * Dir : 0.f, C.MoveSteer[K], bFolk, false}; return; }
	if (Wit.Car >= 0 && &C == &Cars[size_t(Wit.Car)]) { SteerTo(C, C.At + Ahead(C.Yaw) * 6.f, 0.f); if (Wit.Id != C.Id || C.Leg < 0) Wit.Car = -1; else if (std::fabs(C.Speed()) < 0.3f) Thought(C); return; }
	if (C.Rest > 0.f) { C.Rest -= H; SteerTo(C, C.At + Ahead(C.Yaw) * 6.f, 0.f); return; }
	if (C.Back > 0.f) { C.Back -= H; bool bRoom = true; const Pt B = C.At - Ahead(C.Yaw) * (Def(C).Long + 1.6f); for (const Auto& O : Cars) if (&O != &C && !O.bGhost && Gap(O, B) < 1.2f) bRoom = false; if (bRoom && Flat.At(B) > 0.8f) { C.In = {-0.6f, C.BackSteer, false, false}; return; } C.Back = 0.f; }
	if (KindOf(C.At) == 2 && Home.Ready() && C.At.Dist(Hideout) > 30.f) { C.Leg = -1; C.In = Pilot(C, Home, 7.f, 5.f, H); return; } // somebody pushed it into an alley: out at the other end
	// make way for a siren
	bool bWay = false; for (const Auto& O : Cars) if ((O.bSiren || (O.By == EDriver::Player && (O.In.bHorn || Len(O.V) > 11.f))) && !O.bGhost && &O != &C && O.At.Dist(C.At) < 30.f && Len(O.V) > 4.f && Dot(C.At - O.At, O.V) > 0.f) bWay = true;
	if (C.Leg >= 0 && !Legs[size_t(C.Leg)].bTurn && !C.bPass && std::fabs(C.OffTo) < 1.5f) C.OffTo = bWay && C.S > 6.f && C.S < Legs[size_t(C.Leg)].Long - 16.f ? -0.9f : 0.f;
	Cruise(C, bWay && C.Granted < 0 ? 3.5f : 40.f, false);
}

// ---------------------------------------------------------------- driving by eye: along a flow, round corners, past other cars
inline Pt Drive::AroundCars(const Auto& C, Pt Aim, float& Free) const {
	const float U = std::max(0.f, C.Speed()), Look_ = std::clamp(U * 0.7f + U * U / 12.f, 6.f, 44.f); const Pt F = Ahead(C.Yaw), D = Norm(Aim - C.At), From = C.At + F * (Def(C).Long * 0.4f);
	static constexpr float Turn[9] = {0.f, 0.14f, -0.14f, 0.3f, -0.3f, 0.52f, -0.52f, 0.85f, -0.85f}; float Best = 1e9f; Pt Out = Aim; Free = Look_; Pt Ob[12], Ov[12], Of[12]; EAuto Om[12]; bool bLaw[12]; int N = 0; const bool bRun = C.By == EDriver::Player;
	for (const Auto& O : Cars) if (N < 12 && &O != &C && !O.bGhost && !O.bSleep && O.Id != C.Id) { const Pt R = O.At - C.At; if (Len(R) < Look_ + 6.f && Dot(R, F) > -2.f && !(C.By == EDriver::Police && O.By == EDriver::Player)) { Ob[N] = O.At; Ov[N] = O.V; Of[N] = Ahead(O.Yaw); bLaw[N] = O.By == EDriver::Police; Om[N++] = O.Model; } }
	Pt Hs[4]; int NH = 0; if (Block.bUp && C.By == EDriver::Police) for (int K = 0; K < Block.N; ++K) if (!Block.Horse[K].bBroken) Hs[NH++] = Block.Horse[K].At;
	for (float A : Turn) {
		const Pt X{D.X * std::cos(A) - D.Y * std::sin(A), D.X * std::sin(A) + D.Y * std::cos(A)}; float Go = Flat.Reach(From, X, 1.05f, Look_), Soft = 99.f;
		const int Steps = 3 + int(Look_ / 4.f); for (int S = 1; S <= Steps; ++S) { const float L = Look_ * float(S) / float(Steps); if (L > Go) break; if (L > 2.f && Map.Taken(From + X * L)) { Go = L; break; } const float When = L / std::max(4.f, U); const Pt P = From + X * L; for (int K = 0; K < N; ++K) if (Gap(Om[K], Ob[K] + Ov[K] * std::min(When, 1.2f), Of[K], P) < (bRun && bLaw[K] ? 1.05f : 1.2f)) { if (bRun && bLaw[K]) Soft = std::min(Soft, L); else { Go = L; break; } } for (int K = 0; K < NH; ++K) if (Hs[K].Dist(P) < 1.7f) Go = std::min(Go, L); }
		const float Bad = std::fabs(A) * 1.1f + (1.f - Go / Look_) * 3.2f + (Soft < Go ? (1.f - Soft / Look_) * 2.2f : 0.f);  if (Bad < Best) { Best = Bad; Free = Go >= Look_ * 0.98f ? 99.f : Go; Out = C.At + X * Aim.Dist(C.At); }
	}
	return Out;
}
inline Controls Drive::Pilot(Auto& C, const Flow& F, float Cap, float Bend, float Dt) const {
	const Controls Old = C.In; const float U = C.Speed(); Controls R;
	if (C.Back > 0.f) { C.Back -= Dt; R.Throttle = -0.9f; R.Steer = C.BackSteer; return R; }
	int K = Map.Of(C.At); Pt P[40]; int N = 0; for (; N < 40; ++N) { P[N] = Map.Best[size_t(K)]; const int Q = F.To(K); if (Q < 0) { if (!N) P[N++] = F.Goal; break; } if (Q == K) { P[N++] = F.Goal; break; } K = Q; }
	const float Far = 9.f + std::max(0.f, U) * 1.15f; int A = 0; for (int I = std::min(N - 1, 1); I < N; ++I) { if (P[I].Dist(C.At) > Far + 6.f) break; if (Smooth(C.At, P[I])) A = I; }
	if (!A) for (int I = 1; I < std::min(N, 8); ++I) if (Flat.Clear(C.At, P[I], 1.08f) && Map.Clear(C.At + (P[I] - C.At) * std::min(1.f, 2.f / P[I].Dist(C.At)), P[I])) A = I;
	if (!A) A = std::min(1, N - 1); Pt Aim = P[A]; float Want = Cap; const Pt D1 = Norm(Aim - C.At), Fw = Ahead(C.Yaw); const float Dist = Aim.Dist(C.At);
	{ // corners to come
		Pt From = Aim; float Run = Dist; Pt Dir = D1; int I = A; for (int Q = 0; Q < 3 && I + 1 < N; ++Q) { int B = I + 1; for (int J = I + 1; J < std::min(N, I + 14); ++J) if (Smooth(From, P[J])) B = J; const Pt D2 = Norm(P[B] - From); const float Turn = std::acos(std::clamp(Dot(Dir, D2), -1.f, 1.f)); if (Turn > 0.25f) { const float V = Bend * std::sqrt(1.5708f / std::max(0.4f, Turn)); Want = std::min(Want, std::sqrt(V * V + 2.f * 5.6f * std::max(0.f, Run - 5.f))); } Run += From.Dist(P[B]); Dir = D2; From = P[B]; I = B; }
	}
	const float Off = std::fabs(std::atan2(Cross(Fw, D1), Dot(Fw, D1))); if (Off > 0.35f) Want = std::min(Want, Bend * 1.25f / (0.6f + Off));
	float Free; Aim = AroundCars(C, Aim, Free); Want = std::min(Want, std::sqrt(2.f * 5.6f * std::max(0.f, Free - 1.4f)) + 1.5f);
	SteerTo(C, Aim, Want); R = C.In; C.In = Old; if (Off > 1.5f && U > 6.f) R.bHand = true;
	if (std::fabs(U) < 0.7f) { C.Still += Dt * (Want > 2.f ? 1.f : 0.3f); if (C.Still > 0.9f) { C.Still = 0.f; C.Back = 1.25f; C.BackSteer = R.Steer > 0.f ? -1.f : 1.f; } } else if (std::fabs(U) > 1.5f) C.Still = 0.f;
	return R;
}

// ---------------------------------------------------------------- squad cars
inline void Drive::Police(Auto& C) {
	C.OnRole += H; C.NextFire -= H; const Pt P = Spot(), V = Pace(); const float D = C.At.Dist(P), PV = Len(V); const bool bCar = Mine >= 0, bEye = C.Sees > 0.f;
	if (C.Health <= 0.f) { if (C.bSiren) { C.bSiren = false; Say(EDriveCue::SquadWrecked, C.Id, C.At); } C.In = {}; return; }
	if (C.Crew <= 0 || C.Role == ERole::Block) { C.In = {0.f, C.Role == ERole::Block ? 0.5f : 0.f, true, false}; if (C.Role != ERole::Block) return; }
	if (C.Shoved > 0.f) { C.Shoved -= H; C.In = {}; return; }
	if (C.Halt > 0.f) { C.Halt -= H; SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); return; }
	if (Heat > 0 && !W.Home(P) && Known >= 1.f && bEye && D > 5.f && D < 25.f && Heat >= 2 && C.Crew > 0) { // the officer beside the driver leans out, and only then shoots
		if (C.Tell > 0.f) { C.Tell -= H; if (C.Tell <= 0.f) { const bool bHit = Rng.Unit() < T.HitChance * (1.15f - D / 30.f) * (C.Role == ERole::Block ? 1.35f : 1.f) * (PV > 14.f ? 0.7f : 1.f); Say(EDriveCue::OfficerFires, C.Id, C.At, bHit ? 1.f : 0.f); if (bHit && bCar) { Auto& M = Cars[size_t(Mine)]; const float Was = M.Health; M.Health = std::max(std::min(Was, Limp), M.Health - 0.02f * T.CarHurt / Def(M).Tough); Say(EDriveCue::CarHit, M.Id, M.At, 0.02f); if (Was > 0.35f && M.Health <= 0.35f) Say(EDriveCue::CarSmokes, M.Id, M.At); if (Was > 0.f && M.Health <= 0.f) Say(EDriveCue::CarDead, M.Id, M.At); } C.NextFire = Rng.In(2.4f, 4.6f); } }
		else if (C.NextFire <= 0.f) { C.Tell = T.AimTell; Say(EDriveCue::OfficerAims, C.Id, C.At, T.AimTell); }
	} else C.Tell = 0.f;
	if (C.Role == ERole::Block) return;
	const float Top = std::min(Def(C).Top, T.Top);
	if (C.Role == ERole::None) { if (Heat == 0 && (C.Crew <= 0 || AwaitsCrew(C))) SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); else Cruise(C, 9.f, false); return; } // it waits for its officers; an empty one stays where it is
	if (!bCar && bEye && D < 13.f) { SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); if (Len(C.V) < 1.f && C.Crew > 0) { C.Dodge -= H; if (C.Dodge <= 0.f) { const Pt S = LeftOf(Ahead(C.Yaw)) * (C.Crew == 2 ? 1.5f : -1.5f); if (const int I = Hire(1, W.Nearest(C.At + S)); I >= 0) { Walker& O = People[size_t(I)]; O.Want = EWant::Hunt; O.Car = int(&C - Cars.data()); --C.Crew; Say(EDriveCue::OfficerOut, O.Id, O.At); } C.Dodge = 0.7f; } } return; }
	if (C.Role == ERole::Sweep) { if (C.OnRole < 14.f && C.At.Dist(Hunt.Goal) > 13.f && Hunt.Ready()) { C.In = Pilot(C, Hunt, Top * 0.85f, T.Corner, H); C.Leg = -1; } else if (C.Back > 0.f) { C.Back -= H; C.In = {-0.7f, C.BackSteer, false, false}; } else { C.OnRole = 99.f; Cruise(C, 13.f, true); } return; }
	C.Leg = -1; const Pt Way = PV > 1.f ? V * (1.f / PV) : Ahead(bCar ? Cars[size_t(Mine)].Yaw : 0.f), Rel = C.At - P; const float Front = Dot(Rel, Way), Aside = Cross(Way, Rel);
	const bool bStraight = bEye && D < 30.f && Flat.Clear(C.At, P, 1.15f);
	if (C.Back > 0.f) { C.Back -= H; C.In = {-0.9f, C.BackSteer, false, false}; return; }
	if (bStraight && PV < 2.f && D < 13.f) { float Free; const Pt A = AroundCars(C, P + Norm(Rel) * T.Room, Free); SteerTo(C, A, D > 5.f + T.Room ? 4.f : 0.f); return; } // he has stopped: stand round him, Room metres from his bumper
	if (C.Role == ERole::Pass && bStraight) {
		if (Front > 3.f && std::fabs(Aside) < 6.f) { // in front of him: get across his line and slow down
			const Pt A = C.At + Way * 9.f - LeftOf(Way) * std::clamp(Aside, -2.4f, 2.4f); SteerTo(C, A, Front > 13.f ? PV * 0.7f : PV < 5.f ? 0.f : PV - 2.6f * T.Ram); return;
		}
		const float Pick_ = Aside > 0.f ? 1.f : -1.f; float Free; const Pt A = AroundCars(C, P + LeftOf(Way) * (Pick_ * 2.9f) + Way * (Front > -6.f ? 9.f : 3.f), Free); if (Flat.Clear(C.At, A, 1.05f)) { SteerTo(C, A, std::min(Top, PV + 6.f)); return; }
	}
	if ((C.Role == ERole::Chase || C.Role == ERole::Pass || D < 12.f) && bStraight) {
		const bool bRam = std::fmod(C.OnRole, 8.f) > 8.f - 2.1f * T.Ram; const Pt Lead = P + V * (std::min(0.45f, D / 30.f) - T.React * 0.6f) + (bRam ? LeftOf(Way) * (Aside > 0.f ? 0.9f : -0.9f) : Pt{});
		float Free; const Pt A = AroundCars(C, Lead, Free); SteerTo(C, A, std::min(Top, std::max(3.f, PV + (bRam ? 4.f : (D - 8.5f) * 0.6f)))); if (Free < 4.f && D > 8.f) C.In.Throttle = std::min(C.In.Throttle, -0.3f);
		if (std::fabs(C.Speed()) < 0.6f && PV > 3.f) { C.Still += H; if (C.Still > 0.8f) { C.Still = 0.f; C.Back = 1.2f; C.BackSteer = C.In.Steer > 0.f ? -1.f : 1.f; } } return;
	}
	const bool bCut = C.Role != ERole::Chase && Cut.Ready() && D > 18.f; if (bCut && C.At.Dist(Cut.Goal) < 9.f) { SteerTo(C, C.At + Ahead(C.Yaw) * 5.f, 0.f); return; }
	const float Nerve = std::fmod(float(C.Id) * 0.37f + std::floor(C.Age / 6.f) * 0.618f, 1.f); C.In = Pilot(C, bCut ? Cut : Hunt, Top, T.Corner * (Nerve < T.Slips ? 1.5f : 1.f), H); // now and then he takes a corner too fast
}
inline void Drive::Roles() {
	int Near[20], N = 0; const Pt P = Spot(); for (size_t K = 0; K < Cars.size(); ++K) { const Auto& C = Cars[K]; if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f && C.Role != ERole::Block && N < 20) Near[N++] = int(K); }
	std::sort(Near, Near + N, [&](int A, int B) { const float X = Cars[size_t(A)].At.Dist(P) - (Cars[size_t(A)].Role == ERole::Chase ? 6.f : 0.f), Y = Cars[size_t(B)].At.Dist(P) - (Cars[size_t(B)].Role == ERole::Chase ? 6.f : 0.f); return X < Y || (X == Y && A < B); });
	const bool bHot = Unseen < 2.5f && Known >= 1.f;
	for (int K = 0; K < N; ++K) { Auto& C = Cars[size_t(Near[K])]; const ERole R = Heat == 0 ? ERole::None : !bHot ? ERole::Sweep : K == 0 ? ERole::Chase : K == 1 ? ERole::Pass : K == 2 ? ERole::Flank : ERole::Chase; if (R != C.Role) { C.Role = R; C.OnRole = 0.f; } const bool bOn = R != ERole::None; if (bOn != C.bSiren) { C.bSiren = bOn; Say(bOn ? EDriveCue::SirenOn : EDriveCue::SirenOff, C.Id, C.At); }
		if (Heat == 0 && R == ERole::None && C.OnRole > 1.5f && C.Crew > 0 && !AwaitsCrew(C)) { C.By = EDriver::Traffic; C.Leg = -1; C.Halt = 0.6f; C.Back = C.Tell = C.Idle = C.Sat = C.Blocked = 0.f; C.SatAt = C.IdleAt = C.At; C.Most = C.Made; C.Tries = 0; C.Mood = EMood::Calm; C.bPass = false; std::fill(std::begin(C.Move), std::end(C.Move), 0.f); } } // the hunt is over: back on patrol, with everything a driver knows about getting out of a jam
}
inline void Drive::Dispatch() {
	NextDispatch -= H; int N = 0; for (Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Police) { if (C.Health > 0.f) ++N; const float D = C.At.Dist(Spot());
		if ((C.Health <= 0.f && D > 45.f && C.Age > 8.f && !W.Sees(Spot(), 1.6f, C.At, 1.2f)) || (Heat == 0 && D > 40.f && C.Role == ERole::None && !W.Sees(Spot(), 1.6f, C.At, 1.2f))) { C.bGhost = true; C.bSiren = false; } }
	if (Heat == 0 || !bDispatch || NextDispatch > 0.f) return; if (N >= std::min(Heat, T.Squads)) return; NextDispatch = 0.5f;
	for (Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.Model == EAuto::Squad && C.Health > 0.f && C.At.Dist(LastSeen) < 60.f) { C.By = EDriver::Police; C.Crew = 2; C.Halt = 0.f; Say(EDriveCue::SquadJoins, C.Id, C.At); NextDispatch = T.Dispatch; NextRole = 0.f; return; }
	const Pt P = LastSeen, V = Norm(LastV); float Best = -1e9f; int Bl = -1; float Bs = 0.f; const Pt Eye = Spot();
	for (int Q = 0; Q < 12; ++Q) { const int L = RoadLegs[size_t(Rng.Below(int(RoadLegs.size())))]; const float S = Rng.In(3.f, Legs[size_t(L)].Long - 8.f); const Pt A = On(L, S); const float D = A.Dist(P); const float Least = FirstCars > 0 ? 30.f : 48.f; if (D < Least || D > 125.f || A.Dist(Eye) < Least || W.Sees(Eye, 1.6f, A, 1.3f)) continue; bool bOk = true; for (const Auto& O : Cars) if (!O.bGhost && O.At.Dist(A) < 9.f) bOk = false; if (!bOk) continue; const float G = -std::fabs(D - (FirstCars > 0 ? 40.f : 68.f)) + (N & 1 ? 22.f : 6.f) * Dot(Norm(A - P), V) + 14.f * Dot(Along(L, S), Norm(P - A)); if (G > Best) { Best = G; Bl = L; Bs = S; } }
	if (Bl < 0) return;
	const Pt A = On(Bl, Bs); float Yaw = YawOf(Along(Bl, Bs)); if (Dot(Along(Bl, Bs), P - A) < 0.f) Yaw = Turned(Yaw + 3.14159f);
	Auto Try; Try.Model = EAuto::Squad; if (!Fits(Try, A, Yaw)) return; const int I = AddCar(EAuto::Squad, A, Yaw, EDriver::Police); if (I < 0) return;
	Auto& C = Cars[size_t(I)]; C.V = Ahead(Yaw) * 8.f; C.bSiren = true; C.Role = ERole::Sweep; Say(EDriveCue::SquadJoins, C.Id, A); Say(EDriveCue::SirenOn, C.Id, A); NextDispatch = FirstCars > 0 ? 0.8f : T.Dispatch * Rng.In(0.8f, 1.3f); FirstCars = std::max(0, FirstCars - 1); NextRole = 0.f;
}
// A roadblock goes up out of sight on the shortest way home, and only when another way is left that is not much longer.
inline void Drive::PlanBlock() {
	const Pt P = Spot();
	if (Block.bUp) {
		Block.Left -= H; const float D = Block.At.Dist(P);
		if (Block.Left <= 0.f && (D > 40.f || !W.Sees(P, 1.6f, Block.At, 1.2f))) { Block.bUp = false; std::fill(Map.Shut.begin(), Map.Shut.end(), uint8_t(0)); if (Block.Car >= 0 && Cars[size_t(Block.Car)].Role == ERole::Block) Cars[size_t(Block.Car)].Role = ERole::Sweep; Home.Start(Map, Hideout); }
		for (int K = 0; K < Block.N; ++K) { Sawhorse& S = Block.Horse[K]; if (!S.bBroken) continue; S.At = S.At + S.V * H; S.V = S.V * (1.f - 2.2f * H); S.Yaw += S.Spin * H; S.Spin *= 1.f - 2.f * H; }
		return;
	}
	NextBlock -= H; if (NextBlock > 0.f || Mine < 0 || Getaway != EGetaway::Running || !(Heat >= 3 || bRoadblockExpected) || !Home.Ready() || Home.Busy()) return; NextBlock = 2.f;
	int K = Map.Of(P); float Run = 0.f; const float Direct = Home.Far(K); const int Start = K;
	for (int Q = 0; Q < 90; ++Q) {
		const int O = Home.To(K); if (O < 0 || O == K) return; const Pt A = Map.Best[size_t(K)], B = Map.Best[size_t(O)]; Run += A.Dist(B); K = O; if (Run < 42.f) continue; if (Run > 120.f) return; if (Map.Kind[size_t(K)] != 0 || B.Dist(Hideout) < 34.f || W.Sees(P, 1.6f, B, 1.3f)) continue;
		int L = -1; float S = 0.f; for (size_t G = 0; G < Legs.size(); ++G) if (Legs[G].bRoad) { const Pt D = Along(int(G), 0.f); const float U = Dot(B - Legs[G].P[0], D); if (U > 11.f && U < Legs[G].Long - 11.f && On(int(G), U).Dist(B) < 3.f) { L = int(G); S = U; } } if (L < 0) continue;
		const Pt Dir = Along(L, S), Mid = On(L, S) + LeftOf(Dir) * 1.9f, X = LeftOf(Dir); bool bClear = true; for (const Auto& C : Cars) if (!C.bGhost && !C.bSleep && std::fabs(Dot(C.At - Mid, Dir)) < 7.f && std::fabs(Dot(C.At - Mid, X)) < 6.f) bClear = false; if (!bClear) return;
		for (int Y = 0; Y < Map.NY; ++Y) for (int Z = 0; Z < Map.NX; ++Z) { const Pt R = Map.Best[size_t(Y * Map.NX + Z)] - Mid; if (std::fabs(Dot(R, Dir)) < 2.2f && std::fabs(Dot(R, X)) < 10.5f) Map.Shut[size_t(Y * Map.NX + Z)] = 1; }
		Flow Other; Other.Start(Map, Hideout); Other.Finish(Map); const float Round = Other.Far(Start); if (Map.Shut[size_t(Start)] || Round > Direct * 2.2f + 60.f) { std::fill(Map.Shut.begin(), Map.Shut.end(), uint8_t(0)); return; }
		// one squad car across the street and sawhorses beside it
		Auto Try; Try.Model = EAuto::Squad; const float Yaw = YawOf(X) + Rng.In(-0.2f, 0.2f), Place_ = Rng.Below(2) ? 1.2f : -1.2f; int I = Pursuers() < 4 && Fits(Try, Mid + X * Place_, Yaw) ? AddCar(EAuto::Squad, Mid + X * Place_, Yaw, EDriver::Police) : -1; if (I < 0) { std::fill(Map.Shut.begin(), Map.Shut.end(), uint8_t(0)); return; }
		Cars[size_t(I)].Role = ERole::Block; Cars[size_t(I)].bSiren = true; Home = Other; Block = Roadblock{}; Block.bUp = true; Block.At = Mid; Block.Across = X; Block.Left = 45.f; Block.Car = I;
		for (int H_ = 0; H_ < 3; ++H_) { const float U = Place_ > 0.f ? -2.4f - 1.7f * float(H_) : 2.4f + 1.7f * float(H_); Sawhorse& O2 = Block.Horse[Block.N++]; O2.At = Mid + X * U + Dir * Rng.In(-0.3f, 0.3f); O2.Yaw = YawOf(Dir) + Rng.In(-0.12f, 0.12f); }
		Say(EDriveCue::RoadblockSet, Cars[size_t(I)].Id, Mid); NextBlock = T.BlockEvery + 45.f; bRoadblockExpected = false; return;
	}
}

// ---------------------------------------------------------------- the law: who saw what, and how much they care
inline void Drive::Report(int L, Pt At) {
	if (Heat == 0) { NextDispatch = T.Dispatch * 0.4f; if (Mine < 0 || Cars[size_t(Mine)].By == EDriver::Player) { Known = std::max(Known, 0.7f); } }
	const int Was = Heat; Heat = std::min(4, std::max(L, Heat + (HeatAge > 10.f && L >= 2 ? 1 : 0))); if (Heat > Was) { HeatAge = 0.f; Say(EDriveCue::HeatUp, 0, At, float(Heat)); }
	Cool = 0.f; LastSeen = At; LastV = Pace(); NextHunt = 0.f; bNewFace = false;
}
inline void Drive::Crime(ECrime C, Pt At) {
	const int L = Level_(C); const float Loud = C == ECrime::Gunfire ? 70.f : C == ECrime::RanOver || C == ECrime::RamPolice ? 22.f : 0.f; bool bLaw = C == ECrime::BigJob;
	for (Auto& O : Cars) if (!O.bGhost && O.Model == EAuto::Squad && O.By != EDriver::None && O.By != EDriver::Player && O.Health > 0.f && (O.At.Dist(At) < Loud * 0.7f || (O.At.Dist(At) < T.Sight * 0.7f && W.Sees(O.At, 1.4f, At, 1.2f)))) { bLaw = true; if (O.By == EDriver::Traffic && bDispatch) { O.By = EDriver::Police; O.Halt = 0.f; Say(EDriveCue::SquadJoins, O.Id, O.At); } }
	int Seen = 0;
	for (Walker& P : People) {
		if (!P.bUsed || P.Want == EWant::Down || P.Want == EWant::Dive) continue; const float D = P.At.Dist(At); if (D > std::max(30.f, Loud)) continue;
		const bool bSaw = D < 30.f && (D < 5.f || Dot(P.Face, Norm(At - P.At)) > -0.2f) && W.Sees(P.At, 1.6f, At, 1.2f); if (!bSaw && D > Loud * (bRain ? 0.6f : 0.85f)) continue;
		if (P.Police()) { if (P.Want != EWant::Hunt && bDispatch) { P.Want = EWant::Hunt; P.Left = 20.f; P.WantAge = 0.f; Say(EDriveCue::Whistle, P.Id, P.At); } bLaw = true; continue; }
		P.bWitness = bSaw; P.Saw = C; P.Danger = At; ++Seen; const float R = Rng.Unit(); P.WantAge = 0.f; P.Pal = -1;
		if (bSaw && Calls < 2 && P.At.Dist(Booth) < 75.f && R < 0.45f) { P.Want = EWant::Call; P.Goal = Booth; P.Path = W.Path(P.At, Booth); P.Left = 7.f; ++Calls; Say(EDriveCue::PersonCalls, P.Id, P.At); }
		else if (L >= 2 || R > 0.8f) { P.Want = R < 0.75f ? EWant::Flee : EWant::Cower; P.Left = Rng.In(7.f, 13.f); if (Rng.Unit() < 0.4f) Say(EDriveCue::PersonScreams, P.Id, P.At); }
	}
	if (bLaw) { Known = 1.f; Unseen = 0.f; Report(L, At); }
}
inline void Drive::Gunshot(Pt At, bool bMine) {
	Alarm(At, 38.f); for (Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.At.Dist(At) < 42.f && C.Mood == EMood::Calm) { const float R = Rng.Unit(); if (R < 0.6f) { C.Mood = EMood::Panic; C.MoodLeft = Rng.In(6.f, 12.f); C.Halt = 0.f; } else if (R < 0.85f) { C.Mood = EMood::Duck; C.MoodLeft = Rng.In(5.f, 10.f); } else if (Len(C.V) < 4.f && int(&C - Cars.data()) != TruckCar && C.Model != EAuto::Squad) { C.By = EDriver::None; if (const int I = Hire(Rng.Below(2) ? 7 : 8, W.Nearest(C.At + LeftOf(Ahead(C.Yaw)) * 1.5f)); I >= 0) { People[size_t(I)].Want = EWant::Flee; People[size_t(I)].Danger = At; People[size_t(I)].Left = 14.f; } Say(EDriveCue::CarDoor, C.Id, C.At); } }
	if (bMine) Crime(ECrime::Gunfire, At);
}
inline int Drive::ShootAt(Pt From, Pt Dir, float Range, float Damage, bool bMine) {
	Dir = Norm(Dir); float Best = Range; int Hit = -1, Kind = 0;
	for (size_t K = 0; K < Cars.size(); ++K) { const Auto& C = Cars[K]; if (C.bGhost || int(K) == Mine) continue; const Pt F = Ahead(C.Yaw), R = From - C.At, O{Dot(R, F), Cross(F, R)}, D{Dot(Dir, F), Cross(F, Dir)}; float T0 = 0.f, T1 = Best; const float Lo[2] = {Def(C).Long, Def(C).Wide}, P[2] = {O.X, O.Y}, Q[2] = {D.X, D.Y}; bool bOk = true; for (int A = 0; A < 2; ++A) { if (std::fabs(Q[A]) < 1e-5f) { if (std::fabs(P[A]) > Lo[A]) bOk = false; continue; } float X = (-Lo[A] - P[A]) / Q[A], Y = (Lo[A] - P[A]) / Q[A]; if (X > Y) std::swap(X, Y); T0 = std::max(T0, X); T1 = std::min(T1, Y); } if (bOk && T0 < T1 && T0 < Best) { Best = T0; Hit = int(K); Kind = 1; } }
	for (size_t K = 0; K < People.size(); ++K) { const Walker& P = People[K]; if (!P.bUsed || P.Want == EWant::Down) continue; const Pt R = P.At - From; const float S = Dot(R, Dir); if (S > 0.f && S < Best && std::fabs(Cross(Dir, R)) < 0.28f) { Best = S; Hit = int(K); Kind = 2; } }
	if (Hit < 0 || W.Reach(From, 1.4f, From + Dir * Best, 1.1f) < 0.98f) return -1;
	if (Kind == 1) { Auto& C = Cars[size_t(Hit)]; const float Was = C.Health; C.Health = std::max(0.f, C.Health - Damage * 0.0011f / Def(C).Tough); Say(EDriveCue::CarHit, C.Id, From + Dir * Best, Damage); if (Was > 0.35f && C.Health <= 0.35f) Say(EDriveCue::CarSmokes, C.Id, C.At); if (Was > 0.f && C.Health <= 0.f) Say(EDriveCue::CarDead, C.Id, C.At); if (C.By == EDriver::Traffic) { C.Mood = EMood::Panic; C.MoodLeft = 10.f; } return C.Id; }
	Walker& P = People[size_t(Hit)]; P.Want = EWant::Down; P.Left = 25.f; P.V = Dir * 1.2f; Say(EDriveCue::PersonHit, P.Id, P.At, Damage); if (bMine) Crime(P.Police() ? ECrime::OfficerHurt : ECrime::RanOver, P.At); return 1000 + P.Id;
}
inline void Drive::StandDown() { Known = 0.f; bNewFace = false; Cool = 0.f; for (Walker& P : People) if (P.bUsed && P.Police() && (P.Want == EWant::Hunt || P.Want == EWant::Aim)) { const bool bCar = P.Car >= 0 && !Cars[size_t(P.Car)].bGhost && Cars[size_t(P.Car)].By == EDriver::Police && Cars[size_t(P.Car)].Health > 0.f; P.Want = bCar || (Getaway == EGetaway::Arrested && P.At.Dist(Spot()) < 4.f) ? EWant::Hunt : EWant::Walk; P.WantAge = 0.f; P.Path.clear(); if (!bCar) P.Car = -1; } } // whoever came by car goes back to it
inline void Drive::Release() { Getaway = EGetaway::None; Heat = 0; Unseen = 99.f; TooEarly = Boxed = Entering = 0.f; Thrown = 0; Carried = 0; StandDown(); }
// He is safe in the garage. Whoever stands in the gate sees him go in, but after ShutAfter he is out of their sight, or the night would never end.
inline void Drive::Law() {
	HeatAge += H; const int Tick_ = int(Clock * 60.f + 0.5f); const Pt P = Spot(); const float Fast = Len(Pace()), Dark = bRain ? 0.86f : 1.f; bool bNow = false; float Close = 99.f; Indoors = W.Home(P) ? Indoors + H : 0.f;
	const bool bHiding = Mine >= 0 && Fast < 0.6f && !Cars[size_t(Mine)].bLamps; const float Far = Indoors > T.ShutAfter ? 0.f : bHiding ? 13.f : T.Sight * Dark * (Mine >= 0 ? 1.f : 0.7f);
	if (Heat > 0) for (size_t K = 0; K < Cars.size(); ++K) { Auto& C = Cars[K]; if (C.bGhost || C.By != EDriver::Police || C.Health <= 0.f) continue; if ((Tick_ + int(K) * 5) % 12 == 0) { const Pt R = P - C.At; const float D = Len(R), Reach_ = Dot(R, Ahead(C.Yaw)) > -0.3f * D ? Far : Far * 0.45f; C.Sees = D < Reach_ && W.Sees(C.At, 1.4f, P, 1.3f) ? 0.42f : 0.f; } C.Sees = std::max(0.f, C.Sees - H); if (C.Sees > 0.f) { bNow = true; Close = std::min(Close, C.At.Dist(P)); } }
	for (Walker& O : People) if (O.bUsed && O.Police() && O.Want != EWant::Down) {
		O.Notice = std::max(0.f, O.Notice - 0.25f * H); if ((Tick_ + O.Id * 7) % 12 != 0) continue; const Pt R = P - O.At; const float D = Len(R); if (D > 32.f || Far <= 0.f || (D > 4.f && Dot(Norm(R), O.Face) < 0.1f) || !W.Sees(O.At, 1.6f, P, 1.2f)) continue;
		if (Heat > 0) { O.Fear = 0.5f; bNow = true; Close = std::min(Close, D); } else if (Mine < 0 && (Me.bMasked || Me.bGun) && bDispatch) { O.Notice += 0.2f * (Me.bMasked ? 2.2f : 1.2f) * (1.3f - D / 32.f); if (O.Notice > 1.f) { O.Notice = 0.f; Crime(ECrime::Mask, P); } }
	}
	if (bNow != bSeen) SeenHold += H; else SeenHold = 0.f; if (bNow || SeenHold > 0.45f) bSeen = bNow;
	if (Heat == 0) { bSeen = false; Unseen = 99.f; NextRole -= H; if (NextRole <= 0.f) { NextRole = 0.5f; Roles(); } return; } // however it ended: nobody hunts any more
	if (bNow && Known < 1.f) { Known += H / (0.5f + Close * 0.09f) * (Fast > 13.f || (Mine >= 0 && Cars[size_t(Mine)].Impact > 1.f) || Me.bMasked ? 2.6f : 1.f) * (bNewFace ? 0.5f : 1.f); if (Known >= 1.f) { Known = 1.f; bNewFace = false; Say(EDriveCue::SeenAgain, 0, P); NextRole = 0.f; } }
	else if (Known < 1.f) Known = std::max(0.f, Known - 0.06f * H);
	const float Was = Unseen; if (bNow && Known >= 1.f) { if (Unseen > 3.f) { Say(EDriveCue::SeenAgain, 0, P); NextRole = 0.f; } Unseen = 0.f; Cool = 0.f; LastSeen = P; LastV = Pace(); } else { Unseen += H; Cool += H * (bNewFace ? 2.f : 1.f) * (P.Dist(LastSeen) > T.Away ? 2.f : 1.f); } // the further from where they saw you last, the less they know: speed pays
	if (Was <= 3.f && Unseen > 3.f) Say(EDriveCue::OutOfSight, 0, P);
	if (Cool >= T.LoseAfter) { Cool = 0.f; --Heat; HeatAge = 0.f; Say(EDriveCue::HeatDown, 0, P, float(Heat)); if (Heat == 0) StandDown(); NextRole = 0.f; }
	NextTip -= H; if (Unseen > 4.f && NextTip <= 0.f && Heat >= 2 && Known >= 1.f && !bHiding && Far > 0.f) { NextTip = 0.7f; for (const Walker& O : People) if (O.bUsed && !O.Police() && O.Want != EWant::Flee && O.Want != EWant::Down && O.At.Dist(P) < 20.f && W.Sees(O.At, 1.6f, P, 1.2f)) { NextTip = Rng.In(6.f, 10.f); LastSeen = P; LastV = Pace(); NextHunt = 0.f; for (Auto& C : Cars) if (C.By == EDriver::Police && C.Role == ERole::Sweep) C.OnRole = 0.f; Say(EDriveCue::Tip, O.Id, O.At); break; } } // passers-by point the way
	NextHunt -= H; if (NextHunt <= 0.f && !Hunt.Busy() && !Cut.Busy()) { NextHunt = Unseen < 1.f ? 0.6f : 1.5f; const float Q = std::min(3.f, Unseen); Hunt.Aim(Map, LastSeen + LastV * Q); const Pt D = Norm(LastV); Pt G = LastSeen; const float Run = std::clamp(18.f + Len(LastV) * 2.6f, 20.f, 62.f); for (float S = Run; S > 6.f; S -= 6.f) { G = LastSeen + D * S; if (KindOf(G) == 0 && Flat.At(G) > 1.6f) break; } Cut.Aim(Map, G); }
	NextRole -= H; if (NextRole <= 0.f) { NextRole = 0.5f; Roles(); }
	// the crew leans out and answers
	NextCrew -= H; if (Mine >= 0 && bCrewAboard && NextCrew <= 0.f && Known >= 1.f) { NextCrew = 0.4f; float D = 26.f; Auto* O = nullptr; for (Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f && C.At.Dist(P) < D && W.Sees(P, 1.4f, C.At, 1.2f)) { D = C.At.Dist(P); O = &C; } if (O) { NextCrew = Rng.In(1.2f, 2.1f); const bool bHit = Rng.Unit() < 0.42f - D * 0.006f; Say(EDriveCue::CrewFires, O->Id, O->At, bHit ? 1.f : 0.f); if (bHit) { const float Hp = O->Health; O->Health = std::max(0.f, O->Health - 0.095f); Say(EDriveCue::CarHit, O->Id, O->At, 0.095f); if (Hp > 0.f && O->Health <= 0.f) { Say(EDriveCue::CarDead, O->Id, O->At); O->Spin += Rng.In(-1.4f, 1.4f); NextDispatch = std::max(NextDispatch, T.Dispatch * 2.f); } } } }
	// stopped with a squad car beside us
	bool bBy = false; for (const Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Police && C.Health > 0.f && C.At.Dist(P) < T.BoxNear && Len(C.V) < 5.f) bBy = true; for (const Walker& O : People) if (O.bUsed && O.Police() && O.Want == EWant::Hunt && O.At.Dist(P) < 4.f) bBy = true;
	const float Old = Boxed; if (Mine >= 0 && !W.Home(P) && Known >= 1.f && bBy && Fast < 1.3f) Boxed += H; else if (Mine >= 0 || !bBy || Known < 1.f) Boxed = std::max(0.f, Boxed - H * (Fast > 3.f ? 6.f : 1.5f)); if (Old < 1.5f && Boxed >= 1.5f) Say(EDriveCue::BoxedIn, 0, P, T.ForceOut - Boxed); if (Mine >= 0 && Boxed >= T.ForceOut) OutOfCar(true); // on foot beside them the clock waits: getting out and in again wins no time
}

// ---------------------------------------------------------------- people
inline int Drive::Hire(int Kind, Pt At) {
	size_t I = 0; while (I < People.size() && People[I].bUsed) ++I; if (I == People.size()) { if (I >= MostWalkers) return -1; People.emplace_back(); }
	Walker P; P.Id = NextId++; P.Kind = Kind; P.At = P.Was = At; P.Look = Rng.Below(6); P.Pace = Kind == 1 ? 1.15f : Rng.In(1.15f, 1.6f); P.Side = Rng.In(-0.75f, 0.75f); P.NextIdea = Rng.In(4.f, 22.f); P.NextCheck = Rng.In(35.f, 80.f); P.bUmbrella = Kind != 1 && Rng.Unit() < 0.45f; P.Age = Rng.In(0.f, 9.f); People[I] = P; return int(I);
}
inline bool Drive::PlaceWalker(Walker& P, bool bUnseen) {
	if (Paths.empty()) return false; const int K = Rng.Below(int(Paths.size())); const Pavement& Q = Paths[size_t(K)]; if (Q.bCross) return false;
	const Pt A = Corners[size_t(Q.A)].At, B = Corners[size_t(Q.B)].At, D = Norm(B - A), At = Blend(A, B, Rng.In(0.05f, 0.95f)) + LeftOf(D) * P.Side; if (Flat.At(At) < 0.4f) return false;
	if (bUnseen) { const float Far = At.Dist(Spot()); if (Far < 28.f || Far > 78.f || Shown(At)) return false; } else if (Rng.Unit() < 0.5f && At.Dist(Spot()) > 80.f) return false;
	P.At = P.Was = At; P.V = {}; P.Way = K; const bool bBack = Rng.Below(2) != 0; P.From = bBack ? Q.B : Q.A; P.To = bBack ? Q.A : Q.B; P.Face = D * (bBack ? -1.f : 1.f); P.Want = EWant::Walk; P.Path.clear(); P.Pal = P.Car = -1; return true;
}
inline Pt Drive::Beside(Pt From, Pt To) const { // a step of somebody else: past the player, never into him, not even in a panic
	if (Mine >= 0) return To; const Pt R = To - Me.At; const float M = Len(R), Least = std::min(0.48f, From.Dist(Me.At)); return M < Least && M > 1e-3f ? Me.At + R * (Least / M) : To;
}
// Somebody on foot goes round a standing car, by the shorter side that is free, and lets one that drives pass. bWait: neither side is free, or it drives by just now
inline Pt Drive::Round(const Walker& P, Pt To, bool& bWait) const {
	for (const Auto& C : Cars) {
		const float Dx = P.At.X - C.At.X, Dy = P.At.Y - C.At.Y; if (C.bGhost || Dx * Dx + Dy * Dy > 36.f) continue; const Pt F = Ahead(C.Yaw), L = LeftOf(F), D = Norm(To - P.At); const AutoDef& Q = Def(C); const float Fast = Len(C.V);
		if (Fast > 0.8f) { const Pt X = P.At - C.At, Go = C.V * (1.f / Fast); const bool bBefore = Dot(X, Go) > 0.f && std::fabs(Cross(Go, X)) < Q.Wide + 0.45f; if (!bBefore && Gap(C, P.At) > 0.3f && (Gap(C, P.At + D * 0.9f) < 0.5f || Gap(C.Model, C.At + C.V * 0.5f, F, P.At + D * 0.9f) < 0.5f)) bWait = true; continue; }
		constexpr float Wide_ = 0.42f; const float Hx = Q.Long + Wide_, Hy = Q.Wide + Wide_; const auto In = [&](Pt W_) { const Pt X = W_ - C.At; return Pt{Dot(X, F), Dot(X, L)}; };
		Pt A = In(P.At), B = In(To); const Pt G = B - A; const float Long_ = Len(G); if (Long_ < 0.05f) continue; if (std::fabs(B.X) < Hx && std::fabs(B.Y) < Hy) { const Pt U = G * (1.f / Long_); if (Gap(C, To) > 0.3f && Long_ < 1.f) continue; for (int K = 0; K < 40 && std::fabs(B.X) < Hx + 0.3f && std::fabs(B.Y) < Hy + 0.3f; ++K) B = B + U * 0.2f; }
		const auto Cuts = [&](Pt U, Pt V, float Most) { const Pt S = V - U; const float Hx_ = Hx - 0.02f, Hy_ = Hy - 0.02f; float T0 = 0.f, T1 = Most; for (int K = 0; K < 2; ++K) { const float O = K ? U.Y : U.X, E = K ? S.Y : S.X, H_ = K ? Hy_ : Hx_; if (std::fabs(E) < 1e-5f) { if (std::fabs(O) >= H_) return false; continue; } float X = (-H_ - O) / E, Y = (H_ - O) / E; if (X > Y) std::swap(X, Y); T0 = std::max(T0, X); T1 = std::min(T1, Y); } return T0 < T1; };
		if (!Cuts(A, B, std::min(1.f, 1.8f / std::max(0.1f, Len(B - A))))) continue;
		if (std::fabs(A.X) < Hx && std::fabs(A.Y) < Hy) { if (Hx - std::fabs(A.X) < Hy - std::fabs(A.Y)) A.X = A.X < 0.f ? -Hx : Hx; else A.Y = A.Y < 0.f ? -Hy : Hy; } // he already leans on it
		const Pt Corner_[4] = {{Hx, Hy}, {-Hx, Hy}, {-Hx, -Hy}, {Hx, -Hy}}; bool bShut[4]; for (int K = 0; K < 4; ++K) { const Pt W_ = C.At + F * Corner_[K].X + L * Corner_[K].Y; bShut[K] = Flat.At(W_) < 0.3f; for (const Auto& O : Cars) if (&O != &C && !O.bGhost && !bShut[K] && O.At.Dist(W_) < 3.6f && Gap(O, W_) < 0.29f) bShut[K] = true; }
		float Best = 1e9f; Pt Next = A; for (int K = 0; K < 4; ++K) if (!bShut[K] && !Cuts(A, Corner_[K], 1.f)) { const float One = A.Dist(Corner_[K]); const bool bThere = One < 0.2f; if (!Cuts(Corner_[K], B, 1.f)) { const float V = One + Corner_[K].Dist(B); if (V < Best) { Best = V; Next = bThere ? B : Corner_[K]; } } for (const int J : {(K + 1) % 4, (K + 3) % 4}) if (!bShut[J] && !Cuts(Corner_[J], B, 1.f)) { const float V = One + Corner_[K].Dist(Corner_[J]) + Corner_[J].Dist(B); if (V < Best) { Best = V; Next = bThere ? Corner_[J] : Corner_[K]; } } }
		if (Best > 1e8f) { bWait = true; return To; } return C.At + F * Next.X + L * Next.Y;
	}
	return To;
}
// An officer on the hunt does not lean on a car that stands between him and where he wants to be: he runs round it, by the way that is free. Cars that drive he leaves to his luck
inline Pt Drive::Past(Walker& P, Pt To) {
	P.NextTurn -= H; bool bCuts = false; const Pt R = To - P.At; const float Long_ = Len(R), Far = std::min(1.f, 7.f / std::max(0.1f, Long_));
	for (const Auto& C : Cars) { if (C.bGhost || std::fabs(C.At.X - P.At.X) > 10.f || std::fabs(C.At.Y - P.At.Y) > 10.f || Len(C.V) > 0.8f) continue; const Pt F = Ahead(C.Yaw), A = P.At - C.At; const float O[2] = {Dot(A, F), Cross(F, A)}, E[2] = {Dot(R, F), Cross(F, R)}, Half[2] = {Def(C).Long + 0.24f, Def(C).Wide + 0.24f}; float T0 = 0.f, T1 = Far; for (int K = 0; K < 2; ++K) { if (std::fabs(E[K]) < 1e-5f) { if (std::fabs(O[K]) >= Half[K]) T1 = -1.f; continue; } float X = (-Half[K] - O[K]) / E[K], Y = (Half[K] - O[K]) / E[K]; if (X > Y) std::swap(X, Y); T0 = std::max(T0, X); T1 = std::min(T1, Y); } if (T0 < T1) { bCuts = true; break; } }
	if (!bCuts) { P.Turn.clear(); P.bShutIn = false; return To; }
	if (!bTurned && (P.NextTurn <= 0.f || (P.NextTurn < 0.6f && P.TurnTo.Dist(To) > 1.f))) { bTurned = true; P.NextTurn = 0.9f; P.TurnTo = To; Detour(P, To); }
	while (!P.Turn.empty() && P.At.Dist(P.Turn.front()) < 0.3f) P.Turn.erase(P.Turn.begin()); return P.Turn.empty() ? To : P.Turn.front();
}
inline void Drive::Detour(Walker& P, Pt To) const { // the ground within 8 m of him in squares of a quarter metre. Where another officer already runs it counts double, so that several come from both sides
	constexpr int N = 65, Mid = N / 2; constexpr float Cell = 0.25f; uint8_t Shut[N * N] = {}; float Cost[N * N]; int From[N * N]; P.Turn.clear(); const Pt O = P.At - Pt{Mid * Cell, Mid * Cell}; const auto At = [&](int K) { return O + Pt{float(K % N) * Cell, float(K / N) * Cell}; };
	const auto Near = [&](Pt Q, float R, auto&& Do) { const int X0 = std::max(0, int((Q.X - R - O.X) / Cell)), X1 = std::min(N - 1, int((Q.X + R - O.X) / Cell) + 1), Y0 = std::max(0, int((Q.Y - R - O.Y) / Cell)), Y1 = std::min(N - 1, int((Q.Y + R - O.Y) / Cell) + 1); for (int Y = Y0; Y <= Y1; ++Y) for (int X = X0; X <= X1; ++X) Do(Y * N + X); };
	for (int K = 0; K < N * N; ++K) { Shut[K] = Flat.At(At(K)) < 0.27f; Cost[K] = 1e9f; From[K] = -1; } for (const Auto& C : Cars) if (!C.bGhost && Len(C.V) < 0.8f && C.At.Dist(P.At) < 15.f) Near(C.At, Def(C).Long + 1.f, [&](int K) { if (Gap(C, At(K)) < 0.3f) Shut[K] = 1; });
	for (const Walker& Q : People) if (&Q < &P && Q.bUsed && Q.Want == EWant::Hunt && !Q.Turn.empty() && Q.At.Dist(P.At) < 12.f) { Pt A = Q.At; for (const Pt B : Q.Turn) { const int M = 1 + int(A.Dist(B)); for (int I = 0; I <= M; ++I) Near(Blend(A, B, float(I) / float(M)), 0.7f, [&](int K) { if (!Shut[K] && At(K).Dist(To) > 1.6f && At(K).Dist(P.At) > 1.2f) Shut[K] = 2; }); A = B; } }
	std::vector<std::pair<float, int>> Open{{0.f, Mid * N + Mid}}; Cost[Mid * N + Mid] = 0.f; int End = -1; float Best = 1e9f; const auto Later = [](const auto& A, const auto& B) { return A.first > B.first; };
	while (!Open.empty()) {
		std::pop_heap(Open.begin(), Open.end(), Later); const auto [C, K] = Open.back(); Open.pop_back(); if (C > Best) break; if (C > Cost[K]) continue; const int X = K % N, Y = K / N; const float D = At(K).Dist(To); if ((D < 0.6f || X == 0 || Y == 0 || X == N - 1 || Y == N - 1) && Shut[K] != 1) { if (C + D * 1.2f < Best) { Best = C + D * 1.2f; End = K; } continue; }
		for (int I = 0; I < 8; ++I) { const int U = X + Streets::DX[I], V = Y + Streets::DY[I]; if (U < 0 || V < 0 || U >= N || V >= N) continue; const int J = V * N + U; const bool bShut = Shut[J] == 1; if (bShut && !(Shut[K] == 1 && At(J).Dist(P.At) < 0.7f)) continue; const float G = C + (I & 1 ? 1.4142f : 1.f) * Cell * (bShut ? 3.f : Shut[J] == 2 ? 2.f : 1.f); if (G < Cost[J]) { Cost[J] = G; From[J] = K; Open.push_back({G, J}); std::push_heap(Open.begin(), Open.end(), Later); } }
	}
	P.bShutIn = false; if (End < 0 || At(End).Dist(To) >= 0.6f) if (const Pt Q = To - O; To.Dist(Spot()) < 0.3f && std::min(Q.X, Q.Y) > 0.5f && std::max(Q.X, Q.Y) < float(N - 3) * Cell) { // is there no way because he stands in a ring of cars? Then every way out from him ends at one
		std::vector<int> Out{int(Q.Y / Cell + 0.5f) * N + int(Q.X / Cell + 0.5f)}; std::vector<uint8_t> Was(size_t(N * N)); Was[size_t(Out[0])] = 1; P.bShutIn = true; while (!Out.empty() && P.bShutIn) { const int K = Out.back(), X = K % N, Y = K / N; Out.pop_back(); if (X == 0 || Y == 0 || X == N - 1 || Y == N - 1) { P.bShutIn = false; break; } for (const int J : {K - 1, K + 1, K - N, K + N}) if (!Was[size_t(J)] && (Shut[J] != 1 || (Shut[K] == 1 && At(J).Dist(To) < 0.5f))) { Was[size_t(J)] = 1; Out.push_back(J); } }
		if (P.bShutIn) return; }
	if (End < 0) return; std::vector<int> Way; for (int K = End; K >= 0; K = From[K]) Way.push_back(K); std::reverse(Way.begin(), Way.end());
	const auto Free = [&](Pt A, Pt B) { const int M = 1 + int(A.Dist(B) / 0.12f); for (int I = 0; I <= M; ++I) { const Pt Q = Blend(A, B, float(I) / float(M)) - O; const int K = int(Q.Y / Cell + 0.5f) * N + int(Q.X / Cell + 0.5f); if (Shut[size_t(std::clamp(K, 0, N * N - 1))] == 1) return false; } return true; };
	for (size_t A = 0; A + 1 < Way.size();) { size_t B = A + 1; while (B + 1 < Way.size() && Free(At(Way[A]), At(Way[B + 1]))) ++B; P.Turn.push_back(At(Way[B])); A = B; }
}
inline void Drive::Stroll(Walker& P, Pt To, float Speed) { // one step on foot: towards To, round walls, standing cars and each other
	P.Real += (std::min(3.f, P.At.Dist(P.Last) / H) - P.Real) * 3.f * H; P.Last = P.At; if (Speed > 0.f && P.Want != EWant::Hunt && P.Want != EWant::Aim) { bool bWait = false; To = Round(P, To, bWait); if (bWait) Speed = 0.f; P.Held = bWait ? P.Held + H : 0.f; }
	Pt D = To - P.At; const float L = Len(D); D = L > 0.05f ? D * (1.f / L) : Pt{}; const float Near = Flat.At(P.At + D * 0.55f);
	if (Near < 0.34f) { const Pt N = Flat.Normal(P.At + D * 0.55f); Pt G = LeftOf(N); if (std::fabs(Dot(G, D)) < 0.25f) G = G * (P.Id & 1 ? 1.f : -1.f); else if (Dot(G, D) < 0.f) G = G * -1.f; D = Norm(G + N * 0.35f); }
	if (Speed > 0.f) for (const Walker& O : People) if (&O != &P && O.bUsed) { const Pt R = P.At - O.At; const float Q = R.X * R.X + R.Y * R.Y; if (Q < 0.64f && Q > 1e-6f) { const float S = std::sqrt(Q); D = D + (R * (1.f / S) + LeftOf(R) * (-0.7f / S)) * (0.8f - S); } }
	if (Speed > 0.f && Mine < 0 && !P.Police()) { const Pt R = P.At - Me.At; const float Q = Len(R); if (Q < 1.3f && Q > 1e-3f && Dot(R, D) < 0.3f * Q) D = D + (R * (1.f / Q) + LeftOf(R) * (-1.2f / Q)) * (1.3f - Q); } // round the player, not through him
	if (P.Want == EWant::Hunt && Len(D) > 1.f) D = Norm(D); // two who run side by side do not push each other faster
	const Pt Want = L < 0.12f ? Pt{} : D * std::min(Speed, L * 4.f); P.V = P.V + (Want - P.V) * std::min(1.f, 9.f * H); Pt At = Beside(P.At, P.At + P.V * H); const float Q = Flat.At(At); if (Q < 0.26f) { At = At + Flat.Normal(At) * std::min(0.05f, 0.26f - Q); }
	if (Flat.At(At) > 0.1f || Flat.At(At) > Flat.At(P.At)) P.At = At; if (Len(P.V) > 0.3f) { const Pt F = Norm(P.V); P.Face = Norm(P.Face + (F - P.Face) * std::min(1.f, 8.f * H)); }
	P.Stuck = Speed > 0.5f && L > 0.5f && std::min(Len(P.V), P.Real) < 0.25f ? P.Stuck + H : std::max(0.f, P.Stuck - H); if (P.Held > 8.f) { P.Held = 0.f; P.Stuck = 2.f; } // no way past: he turns back
}
// He stands before the one he is arresting. A second officer does not stand inside the first: he steps round to his side.
inline void Drive::Guard(Walker& P, Pt You) {
	const Walker* O = nullptr; for (const Walker& Q : People) if (&Q != &P && Q.bUsed && Q.Police() && Q.Id < P.Id && (Q.Want == EWant::Hunt || Q.Want == EWant::Aim) && Q.At.Dist(P.At) < 0.85f) O = &Q;
	if (O) for (const float K : {P.Id & 1 ? 1.f : -1.f, P.Id & 1 ? -1.f : 1.f}) { const Pt R = Norm(O->At - You), To = You + (R * 0.35f + LeftOf(R) * (0.94f * K)) * 1.1f; bool bFree = Flat.At(To) > 0.35f; for (const Auto& C : Cars) bFree &= C.bGhost || C.At.Dist(To) > 4.f || Gap(C, To) > 0.35f; if (!bFree) continue; Stroll(P, To, 1.8f); P.Face = Norm(P.Face + (Norm(You - P.At) - P.Face) * 0.2f); return; }
	if (const float D = P.At.Dist(You); D < 0.95f && D > 0.05f) { const Pt To = You + Norm(P.At - You) * 1.12f; if (Flat.At(To) > 0.35f) { Stroll(P, To, 0.9f); P.Face = Norm(You - P.At); return; } } // too near: a step back
	P.V = {}; P.Face = Norm(You - P.At);
}
inline void Drive::NextCorner(Walker& P) {
	const Corner& C = Corners[size_t(P.To)]; int Pick_ = -1; float Best = -1.f; for (int K : C.To) { const float V = Rng.Unit() * (K == P.Way ? 0.05f : Paths[size_t(K)].bCross ? 0.7f : 1.f); if (V > Best) { Best = V; Pick_ = K; } }
	if (Pick_ < 0) return; const Pavement& Q = Paths[size_t(Pick_)]; P.Way = Pick_; P.From = P.To; P.To = Q.A == P.From ? Q.B : Q.A; P.Want = Q.bCross ? EWant::Cross : EWant::Walk; P.WantAge = 0.f;
}
inline void Drive::Idea(Walker& P) { // a small reason to stop
	P.NextIdea = Rng.In(9.f, 26.f); if (P.Police() || (P.Way >= 0 && Paths[size_t(P.Way)].bCross) || KindOf(P.At) != 1) return;
	const float R = Rng.Unit(), Wall = Flat.At(P.At); const Pt N = Flat.Normal(P.At); const auto Go = [&](EWant K, float For, Pt To) { P.Want = K; P.Left = For; P.Goal = To; P.WantAge = 0.f; }; P.Danger = N;
	for (Walker& O : People) if (&O != &P && O.bUsed && !O.Police() && O.Want == EWant::Walk && O.At.Dist(P.At) < 5.f && R < 0.45f && KindOf(O.At) == 1) { P.Pal = int(&O - People.data()); O.Pal = int(&P - People.data()); const float For = Rng.In(4.f, 9.f); const Pt M = Blend(P.At, O.At, 0.5f), D = Norm(P.At - O.At); Go(EWant::Greet, For, M + D * 0.55f); O.Want = EWant::Greet; O.Left = For; O.Goal = M - D * 0.55f; O.WantAge = 0.f; Say(EDriveCue::PersonGreets, P.Id, P.At, float(O.Id)); if (Meets.size() < 64) Meets.push_back({P.Id, O.Id}); return; }
	if (bRain && !P.bUmbrella && Wall < 3.4f && R < 0.75f) Go(EWant::Shelter, Rng.In(8.f, 22.f), P.At - N * (Wall - 0.5f)); else if (Wall < 3.4f && R < 0.7f) Go(EWant::Window, Rng.In(4.f, 10.f), P.At - N * (Wall - 0.8f)); else if (R < 0.9f) Go(EWant::Wait, Rng.In(4.f, 12.f), P.At);
}
inline void Drive::Person(Walker& P) {
	if (P.Car >= 0 && P.Want == EWant::Walk && P.Police()) { P.Want = EWant::Hunt; P.WantAge = 0.f; } // jumped aside, looked at something: his car still waits for him
	P.Age += H; P.WantAge += H; P.Left -= H; P.Fear = std::max(0.f, P.Fear - H); const Pt You = Spot(); const auto Back = [&] { P.Want = EWant::Walk; P.WantAge = 0.f; P.Pal = -1; P.Path.clear(); P.NextIdea = std::max(P.NextIdea, 6.f); if (P.Way < 0 || P.At.Dist(Corners[size_t(P.To)].At) > 80.f) { float D = 1e9f; for (size_t K = 0; K < Corners.size(); ++K) if (const float Q = Corners[K].At.Dist(P.At); Q < D) { D = Q; P.From = P.To = int(K); } P.Way = -1; } };
	const auto Follow = [&](float Speed) { while (!P.Path.empty() && P.At.Dist(P.Path.front()) < 0.6f) P.Path.erase(P.Path.begin()); if (!P.Path.empty()) Stroll(P, P.Want == EWant::Hunt ? Past(P, P.Path.front()) : P.Path.front(), Speed); };
	switch (P.Want) {
	case EWant::Walk: {
		P.Slow += H; if (P.At.Dist(P.SlowAt) > 1.2f) { P.Slow = 0.f; P.SlowAt = P.At; } if (P.Held > 15.f || P.Slow > 15.f) { P.Held = P.Slow = 0.f; P.Side = -P.Side; std::swap(P.From, P.To); } // he waits for a car that waits for him: he turns back
		const Pt A = Corners[size_t(P.From)].At, B = Corners[size_t(P.To)].At, D = Norm(B - A); const bool bCross = P.Way >= 0 && Paths[size_t(P.Way)].bCross; Pt To = B;
		if (P.Way >= 0) { const float S = Dot(P.At - A, D), L = A.Dist(B); if (S > L - 0.9f) { NextCorner(P); break; } To = A + D * std::min(L, S + 2.6f) + LeftOf(D) * P.Side; } else if (P.At.Dist(B) < 1.4f) { NextCorner(P); break; }
		Stroll(P, To, bCross && KindOf(P.At) == 0 ? 2.15f : P.Pace * (bRain && !P.bUmbrella && !P.Police() ? 1.25f : 1.f)); P.NextIdea -= H; if (P.NextIdea <= 0.f) Idea(P); if (P.Stuck > 1.5f) { P.Stuck = 0.f; P.Side = -P.Side; std::swap(P.From, P.To); }
		if (P.Police()) { P.NextCheck -= H; if (P.NextCheck <= 0.f) { const Pt C = CallBoxes[P.At.Dist(CallBoxes[0]) < P.At.Dist(CallBoxes[1]) ? 0 : 1]; P.Want = EWant::CheckIn; P.Goal = C; P.Path = W.Path(P.At, C); P.Left = 1e6f; P.WantAge = 0.f; } } break; }
	case EWant::Cross: { const Pavement& Q = Paths[size_t(P.Way)]; P.V = P.V * 0.8f; P.Face = Norm(P.Face + (Norm(Corners[size_t(P.To)].At - P.At) - P.Face) * 0.1f); bool bSafe = World::Signal(Q.J, Q.bNorthSouth, Clock) == 2 && World::Signal(Q.J, Q.bNorthSouth, Clock + 5.f) == 2;
		if (bSafe) for (const Auto& C : Cars) if (!C.bGhost && Len(C.V) > 9.f && C.At.Dist(P.At) < 26.f && Dot(P.At - C.At, C.V) > 0.f && C.By != EDriver::Traffic) bSafe = false; if (bSafe || P.WantAge > 60.f) { P.Want = EWant::Walk; P.WantAge = 0.f; } break; }
	case EWant::Wait: P.V = P.V * 0.85f; if (P.Left <= 0.f) Back(); break;
	case EWant::Shelter: case EWant::Window: Stroll(P, P.Goal, 1.2f); if (P.At.Dist(P.Goal) < 0.35f) P.Face = Norm(P.Face + ((P.Want == EWant::Window ? P.Danger * -1.f : P.Danger) - P.Face) * 0.12f); if (P.Left <= 0.f || P.Stuck > 1.f || (P.Want == EWant::Shelter && !bRain)) Back(); break;
	case EWant::Greet: Stroll(P, P.Goal, 1.f); if (P.Pal >= 0 && size_t(P.Pal) < People.size()) { const Walker& O = People[size_t(P.Pal)]; P.Face = Norm(P.Face + (Norm(O.At - P.At) - P.Face) * 0.12f); if (O.Want != EWant::Greet) P.Left = 0.f; } if (P.Left <= 0.f) Back(); break;
	case EWant::Dive: if (const Pt To = Beside(P.At, P.At + P.V * H); Flat.At(To) > 0.26f) P.At = To; P.V = P.V * (1.f - 1.5f * H); if (P.Left <= 0.f) { P.Want = P.Police() ? P.Car >= 0 && Heat > 0 ? EWant::Hunt : EWant::Walk : Rng.Unit() < 0.5f ? EWant::Flee : EWant::Cower; P.Left = Rng.In(3.f, 7.f); P.WantAge = 0.f; } break;
	case EWant::Flee: { Pt D = Norm(P.At - P.Danger); if (D.X == 0.f && D.Y == 0.f) D = P.Face; if (P.Stuck > 0.4f) { D = LeftOf(D) * (P.Id & 1 ? 1.f : -1.f); } if (KindOf(P.At + D * 1.5f) == 0 && KindOf(P.At) != 0) { const Pt N = LeftOf(D) * (P.Id & 1 ? 1.f : -1.f); if (KindOf(P.At + N * 1.5f) != 0) D = N; else if (KindOf(P.At - N * 1.5f) != 0) D = N * -1.f; } Stroll(P, P.At + D * 4.f, 4.3f); if (P.Left <= 0.f) Back(); break; }
	case EWant::Cower: P.V = P.V * 0.8f; if (P.Left <= 0.f) Back(); break;
	case EWant::Call: {
		if (P.At.Dist(P.Goal) > 1.1f && !P.Path.empty()) { P.Left = 7.f; Follow(3.6f); if (P.WantAge > 40.f) Back(); break; } P.Path.clear(); P.V = {}; const Pt R = You - P.At;
		if (P.WantAge > 1.f && Len(R) < 5.f && (Me.bMasked || Me.bGun || (Mine >= 0 && Len(R) < 3.5f))) { Say(EDriveCue::CallStopped, P.Id, P.At); P.Want = EWant::Flee; P.Danger = You; P.Left = 10.f; break; }
		if (P.Left <= 0.f) { Say(EDriveCue::CallDone, P.Id, P.At, float(Level_(P.Saw))); Report(Level_(P.Saw), P.Danger); if (P.bWitness) Known = std::max(Known, 0.6f); Back(); } break; }
	case EWant::Down: P.V = P.V * (1.f - 3.f * H); if (Flat.At(P.At + P.V * H) > 0.26f) P.At = P.At + P.V * H; if (P.Left <= 0.f) { P.Danger = You; P.Want = P.Police() ? EWant::Walk : EWant::Flee; P.Left = 6.f; P.WantAge = 0.f; } break;
	case EWant::CheckIn: P.Slow = P.At.Dist(P.Goal) > 1.f ? P.Slow + H : 0.f; if (P.At.Dist(P.SlowAt) > 1.2f) { P.Slow = 0.f; P.SlowAt = P.At; } if (P.Slow > 12.f) { P.Slow = P.Held = 0.f; P.NextCheck = 40.f; Back(); break; } // a car keeps him from getting there: he goes on with his round
		if (P.At.Dist(P.Goal) > 1.f && !P.Path.empty()) { Follow(1.3f); if (P.At.Dist(P.Goal) <= 1.f || P.Path.empty()) { P.Path.clear(); P.Left = 5.f; Say(EDriveCue::CallBox, P.Id, P.At); } } else { P.V = {}; if (P.Left > 5.f) P.Left = 5.f; if (P.Left <= 0.f) { P.NextCheck = Rng.In(55.f, 95.f); BoxMissed = 0.f; Back(); } } break;
	case EWant::Hunt: case EWant::Aim: {
		if (Getaway == EGetaway::Arrested && Heat == 0 && P.At.Dist(You) < 4.f) { Guard(P, You); P.WantAge = 0.f; break; } // they stay with him until he is taken away
		if (P.Car >= 0 && (Heat == 0 || (Mine >= 0 && P.At.Dist(You) > 9.f))) { Auto& C = Cars[size_t(P.Car)]; if (C.bGhost || C.By != EDriver::Police || C.Health <= 0.f) { P.Car = -1; break; } const Pt Door = C.At + LeftOf(Ahead(C.Yaw)) * 1.5f; if (Heat > 0 || Flat.Clear(P.At, Door, 0.3f)) { P.Path.clear(); Stroll(P, Past(P, Door), Heat > 0 ? 4.8f : 2.4f); } else { P.NextPath = std::min(P.NextPath - H, P.Path.empty() ? 0.35f : 9.f); if (P.NextPath <= 0.f && !bPathed) { bPathed = true; P.NextPath = 1.6f; P.Path = W.Path(P.At, Door); if (P.Path.empty()) P.Path = {P.At}; } Follow(2.4f); } if (P.At.Dist(C.At) < 2.6f || (P.WantAge > 25.f && (Heat > 0 || P.WantAge > 90.f || !Shown(P.At)))) { P.bUsed = false; ++C.Crew; Say(EDriveCue::CarDoor, C.Id, C.At); } break; }
		if (Heat == 0) { Back(); break; } if (P.Car < 0 && P.WantAge > 45.f && P.At.Dist(You) > 40.f) { Back(); break; }
		const Pt Goal = Unseen < 1.f ? You : LastSeen; const float D = P.At.Dist(You); const bool bEye = P.Fear > 0.f && D < 30.f;
		if (W.Home(You) && P.Want == EWant::Aim) { P.Want = EWant::Hunt; P.WantAge = 0.f; break; } // nobody is shot or taken at home
		if (P.Want == EWant::Aim) { P.V = P.V * 0.8f; P.Face = Norm(You - P.At); if (P.Left <= 0.f) { Say(EDriveCue::OfficerFires, P.Id, P.At, Rng.Unit() < T.HitChance * (1.2f - D / 24.f) ? 16.f : 0.f); P.Want = EWant::Hunt; P.Notice = 0.f; P.NextCheck = Rng.In(1.4f, 2.6f); } break; }
		P.NextCheck -= H; if (Mine < 0 && !W.Home(You) && bEye && D < 18.f && D > 3.f && P.NextCheck <= 0.f && (Me.bGun || Me.bMasked || Heat >= 3)) { P.Want = EWant::Aim; P.Left = T.AimTell; Say(EDriveCue::OfficerAims, P.Id, P.At, T.AimTell); break; }
		if (Mine >= 0 && Gap(Cars[size_t(Mine)], P.At) < 0.9f) { P.V = {}; P.Face = Norm(You - P.At); break; } // at arm's length from the car he stands and shouts
		if (Mine < 0 && bEye && D < 1.15f && Me.Speed < 3.f) { P.Path.clear(); Guard(P, You); } // he has him: he stops an arm's length away and does not shove him along
		else if (Flat.Clear(P.At, Goal, 0.3f)) { P.Path.clear(); Stroll(P, Past(P, Goal), 4.7f * T.Pace); } else { P.NextPath = std::min(P.NextPath - H, P.Path.empty() ? 0.35f : 9.f); if (P.NextPath <= 0.f && !bPathed) { bPathed = true; P.NextPath = 1.1f; P.Path = W.Path(P.At, Goal); if (P.Path.empty()) P.Path = {P.At}; } Follow(4.5f * T.Pace); }
		if (Mine < 0 && !W.Home(You) && (D < 1.5f || (P.bShutIn && bEye && D < 7.f)) && Me.Speed < 3.f) { P.Stuck = 0.f; TooEarly += H; if (TooEarly > (Thrown > 3 ? 0.5f : 2.2f) && Getaway != EGetaway::Arrested) { Getaway = EGetaway::Arrested; Say(EDriveCue::Arrested, P.Id, P.At); Heat = 0; StandDown(); } } break; }
	case EWant::Carry: { Stroll(P, P.Goal, 1.4f); if (P.Car >= 0 && P.At.Dist(P.Goal) < 0.6f) { Auto& C = Cars[size_t(P.Car)]; if (P.bCarrying) { P.V = {}; if (P.Left <= 0.f) { P.bCarrying = false; P.Goal = C.At + LeftOf(Ahead(C.Yaw)) * -1.7f; } } else { P.bUsed = false; if (C.By == EDriver::Traffic) C.Halt = 0.8f; } } if (P.WantAge > 40.f || (P.Car >= 0 && Cars[size_t(P.Car)].By == EDriver::Player)) { P.Want = EWant::Flee; P.Danger = You; P.Left = 9.f; } break; }
	}
}
inline void Drive::Alarm(Pt At, float Radius) {
	for (Walker& P : People) if (P.bUsed && !P.Police() && P.At.Dist(At) < Radius && P.Want != EWant::Down && P.Want != EWant::Dive && P.Want != EWant::Call && P.Want != EWant::Flee && P.Want != EWant::Carry) { P.Danger = At; P.WantAge = 0.f; P.Pal = -1; P.Want = Rng.Unit() < 0.7f ? EWant::Flee : EWant::Cower; P.Left = Rng.In(5.f, 11.f); if (Rng.Unit() < 0.3f) Say(EDriveCue::PersonScreams, P.Id, P.At); }
}
inline void Drive::Solid() { // what the player on foot cannot walk through, for World::Past
	std::vector<World::Car> L; std::vector<Pt> Up; const Pt P = Spot();
	if (Mine < 0) { for (const Auto& C : Cars) if (!C.bGhost && C.Stand < 0 && C.At.Dist(P) < 90.f) L.push_back({C.At, Ahead(C.Yaw), C.Model == EAuto::Getaway ? 0 : int(C.Model), true}); for (const Walker& Q : People) if (Q.bUsed && Q.Want != EWant::Down && Q.At.Dist(P) < 3.f) Up.push_back(Q.At); }
	W.Rolls(1, L); W.Stands(1, std::move(Up));
}
inline void Drive::Touch() { // cars against people and sawhorses
	RanOverAgo += H;
	for (Auto& C : Cars) {
		if (C.bGhost) continue; const float Fast = Len(C.V); const Pt Dir = Fast > 0.1f ? C.V * (1.f / Fast) : Ahead(C.Yaw);
		for (Walker& P : People) {
			if (!P.bUsed) continue; const Pt R = P.At - C.At; const float Q = R.X * R.X + R.Y * R.Y; if (Q > 400.f) continue;
			if (Fast > 3.6f && P.Want != EWant::Dive && P.Want != EWant::Down) { const float A = Dot(R, Dir), B = Cross(Dir, R); if (A > 0.f && (A - 2.7f) / Fast < 0.62f && std::fabs(B) < 1.45f && Rng.Unit() < 0.2f) { P.Want = EWant::Dive; P.Left = 0.5f; P.WantAge = 0.f; P.Danger = C.At; P.V = LeftOf(Dir) * (B >= 0.f ? 4.9f : -4.9f); P.Face = Norm(P.V); Say(EDriveCue::PersonDives, P.Id, P.At); } }
			if (Q > 12.f || P.Want == EWant::Down) continue; const float G = Gap(C, P.At); if (G > 0.27f) continue; const Pt F = Ahead(C.Yaw); const float X = Dot(R, F), Y = Cross(F, R); const AutoDef& D = Def(C); const Pt N = std::fabs(X) - D.Long > std::fabs(Y) - D.Wide ? F * (X > 0.f ? 1.f : -1.f) : LeftOf(F) * (Y > 0.f ? 1.f : -1.f); const float In = Dot(C.V, N);
			if (In > 2.4f) { P.Want = EWant::Down; P.Left = Rng.In(14.f, 22.f); P.WantAge = 0.f; P.V = C.V * 0.75f + N * 1.5f; C.V = C.V * 0.955f; C.Impact = std::max(C.Impact, 2.f); Say(EDriveCue::PersonHit, P.Id, P.At, In); if (C.By == EDriver::Player) { const bool bLaw = P.Police(); Crime(bLaw ? ECrime::OfficerHurt : ECrime::RanOver, P.At); } }
			else { const Pt To = P.At + N * (0.28f - G); if (Flat.At(To) > 0.2f) P.At = To; }
		}
		if (Mine < 0 && Fast > 2.5f && RanOverAgo > 0.8f && Gap(C, Me.At) < 0.3f && Dot(C.V, Me.At - C.At) > 0.f) { RanOverAgo = 0.f; Say(EDriveCue::RunOver, C.Id, Me.At, Fast); C.V = C.V * 0.5f; }
		if (Mine < 0 && Fast > 0.05f && Gap(C, Me.At) < World::Body - 0.04f && Dot(C.V, Me.At - C.At) > 0.f) C.V = C.V * 0.8f; // he is against the bumper
		if (Block.bUp && Fast > 1.f) for (int K = 0; K < Block.N; ++K) { Sawhorse& S = Block.Horse[K]; if (S.bBroken || Gap(C, S.At) > 0.55f) continue; S.bBroken = true; S.V = C.V * 0.9f + LeftOf(Dir) * Rng.In(-2.f, 2.f); S.Spin = Rng.In(-7.f, 7.f); C.V = C.V * 0.9f; C.Impact = std::max(C.Impact, 2.6f); if (C.By == EDriver::Player) C.Health = std::max(0.05f, C.Health - 0.02f * T.CarHurt); Say(EDriveCue::SawhorseBreaks, C.Id, S.At, Fast); }
	}
}

// ---------------------------------------------------------------- the player and his cars
inline int Drive::CarNear(Pt P) const { int Best = -1; float D = Reach; for (size_t K = 0; K < Cars.size(); ++K) { const Auto& C = Cars[K]; if (C.bGhost || C.bGuest || C.Health <= 0.f || Len(C.V) > 1.6f || (C.By == EDriver::Police && C.Crew > 0)) continue; const float G = Gap(C, P); if (G < D) { D = G; Best = int(K); } } return Best; }
inline float Drive::Enter(float Dt) {
	if (Mine >= 0 || bStillHeld || Getaway == EGetaway::Arrested) return 0.f; const int C = CarNear(Me.At); if (C < 0) { Entering = 0.f; EnterCar = -1; return 0.f; } if (C != EnterCar) { EnterCar = C; Entering = 0.f; } if (Entering <= 0.f) Say(EDriveCue::CarDoor, Cars[size_t(C)].Id, Cars[size_t(C)].At);
	Entering += Dt; EnterHeld = 0.1f; if (Entering < EnterTime) return Entering / EnterTime;
	Auto& A = Cars[size_t(C)]; const bool bDriver = A.By == EDriver::Traffic, bLaw = A.Model == EAuto::Squad, bOwn = A.Model == EAuto::Getaway || A.bWarrant;
	if (bDriver) if (const int I = Hire(Rng.Below(2) ? 7 : 8, W.Nearest(A.At + LeftOf(Ahead(A.Yaw)) * 1.7f)); I >= 0) { People[size_t(I)].Want = EWant::Flee; People[size_t(I)].Danger = A.At; People[size_t(I)].Left = 12.f; People[size_t(I)].Face = Norm(A.At - People[size_t(I)].At); }
	SeatIn(C); if (!bOwn) { A.bWarrant = true; Say(EDriveCue::CarTaken, A.Id, A.At); Crime(bLaw ? ECrime::RamPolice : ECrime::CarTheft, A.At); } return 1.f;
}
inline void Drive::SeatIn(int C) { SeatedAt = Clock;
	Auto& A = Cars[size_t(C)]; if (A.Stand >= 0) { W.Leave(A.Stand); A.Stand = -1; } Nook.Phase = 0; Nook.Moves.clear(); A.Freeing = A.Stuck = 0.f; A.Anchor = A.At; A.AnchorYaw = A.Yaw; A.By = EDriver::Player; A.bSleep = false; A.bSiren = false; A.bLamps = true; A.In = {}; A.Leg = -1; A.Halt = 0.f; Mine = C; HisCar = A.Id; Me.At = A.At; Me.Speed = 0.f; Entering = 0.f; Leaving = 0.f; EnterCar = -1; Wheel = {}; Cam.bSet = false;
	Say(EDriveCue::EngineStart, A.Id, A.At); if (Unseen > 3.f && Heat > 0) Fresh(); if (Getaway == EGetaway::OnFoot) { Getaway = EGetaway::Running; A.Bags += Carried; Carried = 0; }
}
// Whether somebody on foot gets six metres away from here, past walls and standing cars.
inline bool Drive::Away(Pt P) const {
	constexpr int N = 41; constexpr float S = 0.3f; std::array<uint8_t, size_t(N * N)> Was{}; std::vector<int> Open{N * N / 2}; Was[size_t(N * N / 2)] = 1; std::vector<const Auto*> Near; for (const Auto& O : Cars) if (!O.bGhost && O.At.Dist(P) < 10.f) Near.push_back(&O);
	for (size_t K = 0; K < Open.size(); ++K) { const int X = Open[K] % N, Y = Open[K] / N; if (X == 0 || Y == 0 || X == N - 1 || Y == N - 1) return true; for (int I = 0; I < 4; ++I) { const int A = X + (I == 0) - (I == 1), B = Y + (I == 2) - (I == 3); uint8_t& T_ = Was[size_t(B * N + A)]; if (T_) continue; T_ = 1; const Pt Q = P + Pt{float(A - N / 2), float(B - N / 2)} * S; if (W.Free(Q) && std::none_of(Near.begin(), Near.end(), [&](const Auto* O) { return Gap(*O, Q) < World::Body; })) Open.push_back(B * N + A); } }
	return false;
}
inline bool Drive::Leave() {
	if (!CanLeave()) return false; Auto& C = Cars[size_t(Mine)]; const Pt F = Ahead(C.Yaw), L = LeftOf(F); const float Wide = Def(C).Wide + 0.45f, Long = Def(C).Long + 0.5f, Fast = Len(C.V); const Pt Out[6] = {C.At + L * Wide, C.At - L * Wide, C.At + L * Wide - F * 1.6f, C.At - L * Wide - F * 1.6f, C.At - F * Long, C.At + F * Long}; Pt To = W.Nearest(Out[0]); bool bOk = false;
	const auto Good = [&](Pt P, float Clear) { if (!W.Free(P, 0.2f) || !Flat.Clear(C.At, P, Clear)) return false; for (const Auto& O : Cars) if (&O != &C && !O.bGhost && Gap(O, P) < 0.3f) return false; return true; };
	for (const bool bWay : {true, false}) { // first a place he can walk away from, not a corner between the car and a wall
		for (const Pt P : Out) if (!bOk && Flat.At(P) > 0.32f && Good(P, 0.1f) && (!bWay || Away(P))) { To = P; bOk = true; }
		for (int K = 0; !bOk && K < 16 * 14; ++K) { const Pt P = C.At + Ahead(float(K % 16) * 0.3927f) * (Wide + float(K / 16) * 0.3f); if (Good(P, 0.05f) && (!bWay || Away(P))) { To = P; bOk = true; } } // tight between posts: the nearest free place in sight
	}
	if (!bOk && To.Dist(C.At) > 5.f) To = C.At + L * Wide;
	C.By = EDriver::None; C.In = {}; Nook.Moves.clear(); Mine = -1; Me.At = To; Me.Face = F; Me.Speed = 0.f; bStillHeld = true; LeaveFrom = C.At; Leaving = LeaveTime; C.bLamps = false; Say(EDriveCue::EngineStop, C.Id, C.At); Say(EDriveCue::CarDoor, C.Id, C.At); if (Fast > 3.5f) Say(EDriveCue::RunOver, C.Id, To, Fast * 0.6f);
	if (Getaway == EGetaway::Running) { Getaway = EGetaway::OnFoot; Carried = std::min(4, C.Bags); C.Bags -= Carried; } return true;
}
inline void Drive::OutOfCar(bool bForced) {
	if (Mine < 0) return; Auto& C = Cars[size_t(Mine)]; if (bForced) { Thrown = Thrown && C.At.Dist(ThrownAt) < 12.f ? Thrown + 1 : 1; ThrownAt = C.At; } C.V = C.V * 0.2f; C.Freeing = 0.f; const int Had = C.Bags; Leaving = 0.f; Boxed = 0.f; if (!Leave()) return; bStillHeld = false; if (C.Bags > 0) { LostBags += C.Bags; C.Bags = 0; } if (bForced) { C.Health = std::min(C.Health, 0.3f); } Say(EDriveCue::ForcedOut, C.Id, C.At, float(Had - Carried)); TooEarly = 0.f;
}
inline int Drive::StartGetaway(Pt At, float Yaw, int Bags, int FirstHeat) {
	Know();
	Auto Try; Try.Model = EAuto::Getaway; if (!Fits(Try, At, Yaw)) { const Pt Q = Map.Best[size_t(Map.Of(At))]; At = Q; if (!Fits(Try, At, Yaw)) Yaw = Fits(Try, At, 0.f) ? 0.f : 1.5708f; }
	for (Auto& C : Cars) if (!C.bGhost && C.At.Dist(At) < 5.6f) C.bGhost = true; Stands();
	int I = AddCar(EAuto::Getaway, At, Yaw, EDriver::None); if (I < 0) { for (size_t K = 0; K < Cars.size() && I < 0; ++K) if (Cars[K].By == EDriver::None) { Cars[K].bGhost = true; Stands(); I = AddCar(EAuto::Getaway, At, Yaw, EDriver::None); } } if (I < 0) return -1;
	Cars[size_t(I)].Bags = Bags; Getaway = EGetaway::Running; SeatIn(I); Boxed = 0.f; Thrown = 0; LostBags = Carried = 0; ChaseFor = 0.f; Heat = 0; bNewFace = false; if (FirstHeat > 0) { Heat = std::min(4, FirstHeat); Known = 1.f; Unseen = 0.f; Cool = 0.f; LastSeen = At; LastV = Ahead(Yaw) * 6.f; NextDispatch = 0.f; FirstCars = FirstHeat >= 3 ? T.FirstCars : FirstHeat >= 2 ? 1 : 0; HeatAge = 0.f; NextBlock = bRoadblockExpected ? 4.f : 18.f; } return I;
}
inline void Drive::Deliver() {
	if (Getaway == EGetaway::Running) ChaseFor += H; if (Mine < 0) { AtHome = 0.f; return; } const Auto& C = Cars[size_t(Mine)]; if (C.Health <= 0.f && Len(C.V) < 1.2f) { OutOfCar(false); return; }
	const bool bGoods = Getaway == EGetaway::Running || (Mine == TruckCar && Scores[3].State == EScoreState::Running); if (!bGoods || C.At.Dist(Hideout) > 6.f || Len(C.V) > 4.f) { AtHome = 0.f; NoticeIn = std::max(0.f, NoticeIn - H); return; }
	if (!Quiet()) { NoticeIn -= H; if (NoticeIn <= 0.f) { NoticeIn = 5.f; Say(EDriveCue::NotWhileSeen, C.Id, C.At, Heat > T.GateHeat ? float(Heat - T.GateHeat) * T.LoseAfter - Cool : T.OutBefore - Unseen + std::max(0.f, T.ShutAfter - Indoors) * float(bSeen)); } AtHome = 0.f; return; }
	const Pt Half = Ahead(C.Yaw) * (Def(C).Long - 0.3f); if (!W.Home(C.At + Half) || !W.Home(C.At - Half)) { AtHome = 0.f; return; } // the whole car, so that nothing stands in the gate
	AtHome += H; if (AtHome < 1.f) return; AtHome = 0.f; Heat = 0; StandDown(); if (Mine == TruckCar && Scores[3].State == EScoreState::Running) { Scores[3].State = EScoreState::Done; Scores[3].Paid = 150; Say(EDriveCue::ScoreDone, 3, C.At, 150.f); } if (Getaway == EGetaway::Running) { Getaway = EGetaway::Delivered; Say(EDriveCue::Delivered, C.Id, C.At, float(C.Bags)); }
}
inline void Drive::Horn() {
	if (Mine < 0) return; const Pt P = Spot(); Say(EDriveCue::Honk, Cars[size_t(Mine)].Id, P); for (int K = 0; K < 7; ++K) HornAt[K] = HornAt[K + 1]; HornAt[7] = Clock; Horns = std::min(8, Horns + 1);
	if (Horns >= 5 && !Secrets[3].bFound && P.Dist(Secrets[3].At) < 24.f) { const float A = HornAt[4] - HornAt[3], B = HornAt[5] - HornAt[4], C = HornAt[6] - HornAt[5], D = HornAt[7] - HornAt[6], U = (A + B + C + D) / 3.f; if (U > 0.22f && U < 0.95f && std::fabs(A / U - 1.f) < 0.36f && std::fabs(B / U - 0.5f) < 0.24f && std::fabs(C / U - 0.5f) < 0.24f && std::fabs(D / U - 1.f) < 0.36f) { KnockIn = U; Horns = 0; } }
	for (Walker& Q : People) if (Q.bUsed && !Q.Police() && KindOf(Q.At) == 0 && Q.At.Dist(P) < 14.f && Q.Want == EWant::Walk) { Q.Want = EWant::Flee; Q.Danger = P; Q.Left = 1.6f; }
}

// ---------------------------------------------------------------- small scores: one idea each
inline void Drive::Spoil(Score& S) { S.State = EScoreState::Spoiled; S.T = 0.f; Say(EDriveCue::ScoreFailed, int(S.Kind), S.At); Crime(ECrime::Robbery, S.At); if (Heat == 0 && Calls < 2) Report(1, S.At); }
inline void Drive::SmallScores() {
	const bool bFoot = Mine < 0; const Pt P = Me.At;
	for (int K = 0; K < 4; ++K) {
		Score& S = Scores[K]; S.T += H; if (S.State == EScoreState::Done) { if (S.T > 420.f) S = Score{S.Kind, S.Name, S.Idea, S.At, EScoreState::Ready, 0.f, 0.f, S.Need, S.Pay}; continue; } if (S.State == EScoreState::Spoiled) { if (S.T > 240.f) { S.State = EScoreState::Ready; S.Got = 0.f; } continue; }
		if (K == 3) { // the truck drives its round and stops at doors; while the driver carries, its back is open
			if (TruckCar < 0) continue; Auto& C = Cars[size_t(TruckCar)]; if (C.bGhost) { TruckCar = -1; continue; } S.At = C.At - Ahead(C.Yaw) * (Def(C).Long + 0.7f);
			if (C.By == EDriver::Player) { if (S.State == EScoreState::Ready) { S.State = EScoreState::Running; Say(EDriveCue::ScoreStart, K, S.At); } continue; } if (C.By != EDriver::Traffic) continue;
			C.StopIn -= H; const Leg* L = C.Leg >= 0 ? &Legs[size_t(C.Leg)] : nullptr;
			if (C.StopIn <= 0.f && L && L->bRoad && C.S > 12.f && C.S < L->Long - 16.f && C.Mood == EMood::Calm && C.Halt <= 0.f && std::fabs(C.OffTo) < 0.1f) { C.StopIn = Rng.In(34.f, 55.f); C.Halt = 24.f; Say(EDriveCue::TruckStops, C.Id, C.At); const Pt R = LeftOf(Ahead(C.Yaw)) * -1.f; if (const int I = Hire(7, W.Nearest(C.At + R * 1.8f)); I >= 0) { Walker& Q = People[size_t(I)]; Q.Want = EWant::Carry; Q.Car = TruckCar; Q.bCarrying = true; Q.Left = 9.f; const float Out = Flat.Reach(Q.At, R, 0.5f, 12.f); Q.Goal = Q.At + R * std::max(1.f, Out - 0.3f); S.Who = Q.Id; } }
			const bool bAway = C.Halt > 1.f; if (S.bEyes == bAway) { S.bEyes = !bAway; Say(bAway ? EDriveCue::EyesAway : EDriveCue::EyesBack, K, S.At); if (!bAway) Say(EDriveCue::TruckLeaves, C.Id, C.At); }
			if (bFoot && Me.bUse && bAway && P.Dist(S.At) < 1.9f) { if (S.State == EScoreState::Ready) { S.State = EScoreState::Running; Say(EDriveCue::ScoreStart, K, S.At); } const int Was = int(S.Got / 3.f); S.Got += H; if (int(S.Got / 3.f) > Was) Say(EDriveCue::ScoreTake, K, S.At, float(S.Pay) / 3.f); const Walker* D = nullptr; for (const Walker& Q : People) if (Q.bUsed && Q.Id == S.Who) D = &Q; if (D && !D->bCarrying && D->At.Dist(P) < 6.f && Dot(D->Face, P - D->At) > 0.f) { Spoil(S); continue; } if (S.Got >= S.Need) { S.State = EScoreState::Done; S.T = 0.f; S.Paid = S.Pay; Say(EDriveCue::ScoreDone, K, S.At, float(S.Pay)); } }
			continue;
		}
		const float D = P.Dist(S.At); if (!bFoot || D > 14.f) { if (S.State == EScoreState::Running && D > 20.f) { S.State = S.Got > 0.f ? EScoreState::Done : EScoreState::Ready; S.Paid = int(float(S.Pay) * S.Got / S.Need); if (S.Got > 0.f) Say(EDriveCue::ScoreDone, K, S.At, float(S.Paid)); S.T = 0.f; } if (K != 1) continue; }
		// whose eyes are where
		S.Turn -= H; const bool bWas = S.bEyes;
		if (K == 0) { if (S.bEyes ? S.Turn <= 0.f : S.Turn <= 0.7f && !S.bWarned) { if (S.bEyes) { S.bEyes = false; S.bWarned = false; S.Turn = Rng.In(3.6f, 5.4f); } else { S.bWarned = true; Say(EDriveCue::EyesBack, K, S.At, 0.7f); } } else if (!S.bEyes && S.Turn <= 0.f) { S.bEyes = true; S.Turn = Rng.In(3.2f, 5.f); } }
		if (K == 1) { if (S.bEyes && bFoot && Me.bUse && P.Dist(Booth) < 1.7f && BoothRings <= 0.f) { S.Caught += H; if (S.Caught > 1.6f) { S.Caught = 0.f; S.bEyes = false; S.bWarned = false; S.Turn = 38.f; Say(EDriveCue::PhoneAnswered, K, Booth); } } if (!S.bEyes && S.Turn < 4.f && !S.bWarned) { S.bWarned = true; Say(EDriveCue::EyesBack, K, S.At, 4.f); } if (!S.bEyes && S.Turn <= 0.f) S.bEyes = true; }
		if (K == 2) { if (S.bEyes && S.Turn <= 0.f) { for (Walker& Q : People) if (Q.bUsed && !Q.Police() && Q.Want == EWant::Walk && Q.At.Dist(S.At) < 24.f && KindOf(Q.At) == 1) { Q.Want = EWant::Window; Q.Goal = W.Nearest(S.At + Norm(Q.At - S.At) * 1.2f); Q.Danger = Norm(Q.At - S.At); Q.Left = Q.At.Dist(S.At) / 1.1f + 6.f; Q.WantAge = 0.f; S.Who = Q.Id; break; } S.Turn = 6.f; } const Walker* Q = nullptr; for (const Walker& O : People) if (O.bUsed && O.Id == S.Who && O.Want == EWant::Window) Q = &O; const bool bBusy = Q && Q->At.Dist(S.At) < 2.f && Q->Left > 0.6f; if (S.bEyes && bBusy) { S.bEyes = false; S.bWarned = false; } if (!S.bEyes && !bBusy) { S.bEyes = true; S.Turn = Rng.In(4.f, 9.f); } if (!S.bEyes && Q && Q->Left < 1.4f && !S.bWarned) { S.bWarned = true; Say(EDriveCue::EyesBack, K, S.At, 0.8f); } }
		if (bWas && !S.bEyes) Say(EDriveCue::EyesAway, K, S.At);
		if (!Me.bUse || D > 1.8f) { S.Caught = K == 1 ? S.Caught : 0.f; continue; }
		if (S.State == EScoreState::Ready) { S.State = EScoreState::Running; Say(EDriveCue::ScoreStart, K, S.At); }
		if (Me.bMasked && Me.bGun) { S.Got += H * 1.4f; if (S.T > 1.f) { S.T = 0.f; Crime(ECrime::Robbery, S.At); if (Heat == 0) Report(1, S.At); } } // the loud way: quick, and everybody knows
		else if (S.bEyes) { S.Caught += H; if (S.Caught > 0.45f) { Spoil(S); continue; } } else { S.Caught = 0.f; const int Was = int(S.Got / 1.5f); S.Got += H; if (int(S.Got / 1.5f) > Was) Say(EDriveCue::ScoreTake, K, S.At, float(S.Pay) * 1.5f / S.Need); }
		if (S.Got >= S.Need) { S.State = EScoreState::Done; S.T = 0.f; S.Paid = S.Pay; Say(EDriveCue::ScoreDone, K, S.At, float(S.Pay)); }
	}
}
inline void Drive::Found(int K) { if (Secrets[K].bFound) return; Secrets[K].bFound = true; Say(EDriveCue::SecretFound, K, Secrets[K].At); }
inline void Drive::Hidden() {
	const bool bFoot = Mine < 0; const Pt P = Me.At;
	if (bFoot && P.Dist(Secrets[0].At) < 1.6f && (Secrets[0].T += H) > 0.6f) Found(0);
	NextRing -= H; if (!Secrets[1].bFound && NextRing <= 0.f && BoothRings <= 0.f) { NextRing = Rng.In(40.f, 80.f); if (P.Dist(Secrets[1].At) < 45.f) BoothRings = 16.f; }
	if (BoothRings > 0.f) { const float Was = BoothRings; BoothRings -= H; if (int(Was / 2.f) != int(BoothRings / 2.f)) Say(EDriveCue::PhoneRings, 1, Secrets[1].At); if (bFoot && Me.bUse && P.Dist(Secrets[1].At) < 1.7f && (Secrets[1].T += H) > 0.35f) { BoothRings = 0.f; Say(EDriveCue::PhoneAnswered, 1, Secrets[1].At); Found(1); } }
	if (bFoot && Me.bUse && P.Dist(Secrets[2].At) < 1.7f) { if ((Secrets[2].T += H) > 1.f) Found(2); } else Secrets[2].T = 0.f;
	if (KnockIn > 0.f) { KnockIn -= H; if (KnockIn <= 0.f) { Say(EDriveCue::TwoKnocks, 3, Secrets[3].At); Found(3); } }
	// the clock strikes 1 to 4: cafe, hotel, newsstand, phone booth. Walk to them in that order, and be back under it when a train goes over
	Secret& M = Secrets[4]; if (M.bFound) return; const bool bAt = bFoot && P.Dist(M.At) < 5.f;
	if (ChimesLeft > 0) { NextChime -= H; if (NextChime <= 0.f) { NextChime = 0.8f; --ChimesLeft; Say(EDriveCue::ClockChimes, 4, M.At, float(Order[ChimeStep] + 1)); if (!ChimesLeft) { ChimeStep = (ChimeStep + 1) % 4; NextChime = ChimeStep ? 3.5f : 9.f; } } } else if (bAt) { NextChime -= H; if (NextChime <= 0.f) { ChimesLeft = Order[ChimeStep] + 1; NextChime = 0.f; } } else { ChimeStep = 0; NextChime = 1.5f; }
	if (bFoot && M.Step < 4) { const Pt St[4] = {Scores[0].At, Scores[1].At, Scores[2].At, Booth}; int Now = -1; for (int K = 0; K < 4; ++K) if (P.Dist(St[K]) < 2.2f) Now = K; M.T = Now >= 0 ? M.T + H : 0.f; if (Now >= 0 && Now != LastStation && M.T > 1.f) { LastStation = Now; if (Now == Order[M.Step]) { ++M.Step; Say(EDriveCue::MysteryStep, 4, P, float(M.Step)); } else { if (M.Step) Say(EDriveCue::MysteryWrong, 4, P); M.Step = Now == Order[0] ? 1 : 0; } } }
	if (M.Step == 4 && bTrain && bFoot && P.Dist(M.At) < 2.4f) Found(4);
}

// ---------------------------------------------------------------- the camera behind the car
inline void Drive::Camera() {
	if (Mine < 0) { Cam.bSet = false; return; } const Auto& C = Cars[size_t(Mine)]; const Pt F = Ahead(C.Yaw); const float U = C.Speed(), Fast = Len(C.V); const Pt Go = Fast > 3.f && U > 0.f ? Norm(F * 1.f + C.V * (0.9f / Fast)) : F;
	const float Back = 5.7f + std::min(2.f, Fast * 0.075f); Pt Want = C.At - Go * Back; const Pt D = Norm(Want - C.At); const float Free = Flat.Reach(C.At + D * 0.2f, D, 0.3f, Back) ; Want = C.At + D * std::max(1.9f, std::min(Back, Free - 0.1f));
	if (!Cam.bSet) { Cam.Eye = Want; Cam.Look = C.At + F * 3.f; Cam.bSet = true; } const Pt Move = C.V * H; Cam.Eye = Cam.Eye + Move; Cam.Look = Cam.Look + Move;
	Cam.Eye = Cam.Eye + (Want - Cam.Eye) * (1.f - std::exp(-5.2f * H)); if (Flat.At(Cam.Eye) < 0.25f) Cam.Eye = Cam.Eye + Flat.Normal(Cam.Eye) * (0.25f - Flat.At(Cam.Eye)); Cam.Look = Cam.Look + (C.At + F * (2.6f + Fast * 0.12f) + C.V * 0.12f - Cam.Look) * (1.f - std::exp(-9.f * H));
	const float Tight = std::clamp(1.f - Cam.Eye.Dist(C.At) / Back, 0.f, 1.f); Cam.EyeZ += (1.95f + 0.03f * Fast + Tight * 1.5f - Cam.EyeZ) * 4.f * H; Cam.LookZ = 1.1f + C.Heave * 0.4f; Cam.Fov += (60.f + std::min(17.f, Fast * 0.62f) - Cam.Fov) * 3.f * H; Cam.Roll += (-C.Spin * std::min(Fast, 20.f) * 0.0022f - Cam.Roll) * 5.f * H; Cam.Shake = std::min(1.f, C.Impact * 0.09f + (C.Surface == 1 ? 0.0035f * Fast : 0.f));
}

// ---------------------------------------------------------------- one step of 1/60 s
inline void Drive::KeepOut() { // the garage is the crew's: no stranger and no police car gets in, however it was pushed
	for (Walker& P : People) if (P.bUsed && P.At.Dist(Hideout) < 32.f && W.Home(P.At) && !W.Home(P.Was)) { P.At = P.Was; P.V = {}; }
	const auto In = [&](Pt At, float Yaw) { const Pt F = Ahead(Yaw) * 2.7f, L = LeftOf(Ahead(Yaw)) * 0.95f; return W.Home(At + F + L) || W.Home(At + F - L) || W.Home(At - F + L) || W.Home(At - F - L); };
	for (Auto& C : Cars) if (!C.bGhost && (C.By == EDriver::Police || C.By == EDriver::Traffic) && C.At.Dist(Hideout) < 36.f && In(C.At, C.Yaw) && !In(C.Was, C.YawWas)) { C.At = C.Was; C.Yaw = C.YawWas; C.V = C.V * -0.15f; C.Spin = 0.f; }
}
inline void Drive::Step() {
	Clock += H; Wet += ((bRain ? 1.f : 0.f) - Wet) * H * (bRain ? 0.2f : 0.02f); Leaving = std::max(0.f, Leaving - H);
	if ((EnterHeld -= H) <= 0.f) Entering = 0.f; Calls = 0; for (Walker& P : People) { P.Was = P.At; Calls += P.bUsed && P.Want == EWant::Call; } for (Auto& C : Cars) { C.Was = C.At; C.YawWas = C.Yaw; C.Bent = {C.Roll, C.Pitch, C.Heave, C.ZF, C.ZR, C.Tip, C.Steer}; }
	bPathed = bTurned = false; Law(); Dispatch(); PlanBlock(); const int Share = 450; Hunt.Step(Map, Share); if (!Hunt.Busy()) Cut.Step(Map, Share); if (!Cut.Busy()) Home.Step(Map, Share);
	for (size_t K = 0; K < Cars.size(); ++K) { Auto& C = Cars[K]; if (C.bGhost || C.By == EDriver::None) continue; if (C.By == EDriver::Player) { C.In = Wheel; if (Wheel.bHorn && !bHornWas) Horn(); bHornWas = Wheel.bHorn; } else if (C.By == EDriver::Police) Police(C); else Traffic(C); }
	for (int Half = 0; Half < 2; ++Half) { Pt Old[MostCars]; float OldYaw[MostCars]; for (size_t K = 0; K < Cars.size(); ++K) { Old[K] = Cars[K].At; OldYaw[K] = Cars[K].Yaw; } for (Auto& C : Cars) { if (C.bGhost || C.Freeing > 0.f) continue; const Pt At = C.At; const float Yaw = C.Yaw; const bool bSlept = C.bSleep; Roll(C, H * 0.5f); if (C.bSleep && bSlept) continue; Walls(C); if (!Fits(C, C.At, C.Yaw)) { if (Fits(C, At, C.Yaw)) C.At = At; else if (Fits(C, C.At, Yaw)) { C.Yaw = Yaw; C.Spin *= -0.2f; } else { C.At = At; C.Yaw = Yaw; const Pt N = Flat.Normal(At); C.V = C.By == EDriver::Player ? (C.V - N * std::min(0.f, Dot(C.V, N))) * 0.6f : C.V * -0.15f; C.Spin *= -0.2f; } } } Pairs(Old, OldYaw); }
	for (Auto& C : Cars) if (!C.bGhost) Look(C); Rescue(); Stands(); for (size_t K = 0; K < People.size(); ++K) if (People[K].bUsed) Person(People[K]); Touch(); KeepOut(); if (Mine >= 0) { Me.At = Cars[size_t(Mine)].At; Me.Face = Ahead(Cars[size_t(Mine)].Yaw); Me.Speed = std::fabs(Cars[size_t(Mine)].Speed()); }
	Solid(); TooEarly = std::max(0.f, TooEarly - 0.5f * H); Deliver(); SmallScores(); Hidden(); Camera();
	for (int K = 0; K < 2; ++K) { const int N = World::Signal(5 + K, false, Clock); if (N != LampWas[K]) { LampWas[K] = N; Say(EDriveCue::SignalChange, 5 + K, Pt{}, float(N)); } }
	// a beat policeman who does not ring in is missed
	for (const Walker& P : People) if (P.bUsed && P.Police() && P.Want == EWant::Down && Heat == 0) { BoxMissed += H; if (BoxMissed > 40.f) { BoxMissed = 0.f; Report(1, P.At); } break; }
	// keep the street full around the player, out of his sight
	NextFill -= H; if (NextFill > 0.f) return; NextFill = 0.25f; const Pt Eye = Spot(); int Moving = 0, Folk = 0, Beat = 0; for (const Auto& C : Cars) Moving += !C.bGhost && C.By == EDriver::Traffic; for (const Walker& P : People) if (P.bUsed) { if (P.Police()) Beat += P.Car < 0; else ++Folk; }
	// the last resort for traffic: it has not gained two metres of its lane in 40 s, however much it rocked
	for (Auto& C : Cars) { if (C.bGhost || &C == &Cars[size_t(std::max(0, Mine))] || C.By == EDriver::Player) continue; const bool bBad = C.By == EDriver::Traffic ? C.Idle > 40.f || C.Health <= 0.f || (KindOf(C.At) != 0 && Len(C.V) < 1.f) : C.By == EDriver::None && !C.bGuest && C.Stand >= int(std::size(district::Cars)) && C.Bags == 0 && C.Model != EAuto::Getaway && C.Age > 60.f && (C.Id != HisCar || C.Health <= 0.f); if (!bBad || C.At.Dist(Eye) < (Mine < 0 && C.Idle > 40.f ? 22.f : 40.f) || Shown(C)) { C.Hid = 0; continue; } if (++C.Hid < 4) continue; if (C.By == EDriver::Traffic) { if (Fill(C, true)) { ++Recycled; C.Health = 1.f; } } else { if (int(&C - Cars.data()) == TruckCar) TruckCar = -1; C.bGhost = true; } break; }
	if (Heat == 0 && Moving > T.Traffic) for (Auto& C : Cars) if (!C.bGhost && C.By == EDriver::Traffic && C.Model == EAuto::Squad && C.At.Dist(Eye) > 60.f && !Shown(C)) { C.bGhost = true; break; } // after a chase one patrol car after the other goes home, out of his sight
	if (Moving < T.Traffic) { const EAuto M = TruckCar < 0 ? EAuto::Truck : Rng.Below(5) == 0 ? EAuto::Squad : EAuto(Rng.Below(3)); Auto New; New.Model = M; const int I = AddCar(M, {}, 0.f, EDriver::Traffic); if (I >= 0) { if (!Fill(Cars[size_t(I)], true)) Cars[size_t(I)].bGhost = true; else if (M == EAuto::Truck) TruckCar = I; } }
	if (Folk < T.People || Beat < T.Beat) { const int I = Hire(Beat < T.Beat ? 1 : Rng.Below(2) ? 7 : 8, {}); if (I >= 0 && !PlaceWalker(People[size_t(I)], true)) People[size_t(I)].bUsed = false; }
	else if (!People.empty()) { Walker& P = People[NextWalker++ % People.size()]; if (P.bUsed && P.Want != EWant::Call && P.Want != EWant::Hunt && P.Want != EWant::Carry && P.At.Dist(Eye) > 82.f && !Shown(P.At)) PlaceWalker(P, true); }
}

// ---------------------------------------------------------------- for the view
inline int Drive::Route(Pt* Out, int Max, Pt From) const { int N = 0, K = Map.Of(From); Pt Last = From; while (N < Max) { const Pt P = Map.Best[size_t(K)]; const int O = Home.To(K); if (P.Dist(Last) > 5.f || O == K || O < 0) { Out[N++] = P; Last = P; } if (O < 0 || O == K) break; K = O; } return N; }
inline int Drive::PutCars(float* Out, int Max) const {
	int N = 0; for (size_t K = 0; K < Cars.size() && N < Max; ++K) { const Auto& C = Cars[K]; if (C.bGhost || C.bGuest) continue; const Pt P = ShownAt(C); const bool bMe = int(K) == Mine; const int Kind = C.Model == EAuto::Getaway ? 10 : C.Model == EAuto::Squad ? 9 : C.By == EDriver::None ? 12 : 11;
		const int Flags = (C.bLamps && C.Health > 0.f ? 1 : 0) | (C.bSiren ? 2 : 0) | (C.Health < 0.35f ? 4 : 0) | (C.Health <= 0.f ? 8 : 0) | (bMe ? 16 : 0) | (C.Tell > 0.f ? 32 : 0) | (C.Role == ERole::Block ? 64 : 0) | (C.Mood == EMood::Duck ? 128 : 0);
		const auto Mix = [&](float A, float B) { return A + (B - A) * Alpha; }; const float Back = (1.f - Alpha) * H / 0.35f;
		const float Row[CarFields] = {float(C.Id), float(Kind), float(int(C.Model)), P.X, P.Y, ShownYaw(C), C.Speed(), Mix(C.Bent.Steer, C.Steer), C.WheelTurn - C.Speed() * Back, Mix(C.Bent.Roll, C.Roll), Mix(C.Bent.Pitch, C.Pitch), Mix(C.Bent.Heave, C.Heave), C.Slip, C.FrontSlip, C.Throttle, float(C.Gear), C.Rpm, C.Impact, C.ImpactFrom.X, C.ImpactFrom.Y, C.Braking, float(Flags), C.Health, float(C.Surface), float(C.Bags), float(int(C.By)), Mix(C.Bent.ZF, C.ZF), Mix(C.Bent.ZR, C.ZR), C.Bent.Tip * C.Tip > 0.f ? Mix(C.Bent.Tip, C.Tip) : C.Tip, C.TurnR - (C.In.bHand ? 0.f : C.Speed() * Back), C.In.bHand && C.By == EDriver::Player ? 1.f : 0.f, C.V.X, C.V.Y, C.Spin}; std::copy(Row, Row + CarFields, Out + N * CarFields); ++N; }
	return N;
}
inline int Drive::PutPeople(float* Out, int Max) const {
	int N = 0; for (const Walker& Q : People) if (Q.bUsed && N < Max) { const Pt P = ShownAt(Q); const float Row[12] = {float(600 + Q.Id), float(Q.Kind), P.X, P.Y, YawOf(Q.Face), Len(Q.V), float(Q.Pose()), Q.Want == EWant::Walk ? Q.Age : Q.WantAge, Q.Want == EWant::Down ? 0.2f : 1.f, Q.Want == EWant::Aim ? 0.f : -1.f, float((Q.Want == EWant::Greet || Q.Want == EWant::Call ? 16 : 0) | (Q.bUmbrella && bRain && Q.Want == EWant::Walk ? 64 : 0) | (Q.bCarrying ? 2 : 0) | (Q.Look << 8)), 0.f}; std::copy(Row, Row + 12, Out + N * 12); ++N; }
	return N;
}

} // namespace nr
