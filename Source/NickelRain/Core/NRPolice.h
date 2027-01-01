// Night Deposit core: the six kinds of police, the sergeant, and what each of them knows.
#pragma once
#include "NRGuns.h"

namespace nr {

enum class EKind : uint8_t { Watchman, Patrolman, Riot, Bulldog, Gasser, Lineman, Marksman, Man, Woman, Dot, Sal, Augie, Sergeant, Count };
enum class EPose : uint8_t { Stand, Walk, Run, Aim, Fire, Reload, Crouch, CrouchAim, HandsUp, Knees, Tied, Hurt, Downed, Dead, Revive, Use, CarryWalk, Throw, Phone, Punch, Cower, Drive, Count };
enum EBodyFlag : int { FlagMasked = 1, FlagBag = 2, FlagSeen = 4, FlagBroken = 8, FlagSpeaking = 16, FlagTorch = 32 };

// Everyone in the job except the player. The view needs nothing else to draw a person.
struct Body {
	int Id = 0;
	EKind Kind = EKind::Patrolman;
	Pt At, Face{0.f, 1.f};
	float Z = 0.f, Speed = 0.f, AimPitch = 0.f;
	EPose Pose = EPose::Stand;
	float PoseTime = 0.f;
	float Health = 100.f;
	int Gun = -1, Flags = 0;
	float Tall() const { return Pose == EPose::Crouch || Pose == EPose::CrouchAim || Pose == EPose::Revive || Pose == EPose::Cower ? 1.2f : Pose == EPose::Knees || Pose == EPose::Tied ? 1.25f : Pose == EPose::Downed || Pose == EPose::Dead ? 0.35f : 1.78f; }
};

struct CopDef { float Health, Speed, Reaction, Error, Damage, BurstGap; int Gun, Burst; float Near, Far; int Threat; };
//                                   health speed react  error  damage gap  gun shots near  far  threat
constexpr CopDef CopDefs[] = {
	/* watchman  */ {60.f, 3.4f, 0.75f, 0.075f, 12.f, 1.5f, 0, 1, 4.f, 14.f, 1},
	/* patrolman */ {75.f, 3.6f, 0.70f, 0.046f, 16.f, 1.3f, 0, 2, 5.f, 18.f, 1},
	/* riot      */ {125.f, 3.7f, 0.60f, 0.055f, 7.f, 1.5f, 1, 1, 2.5f, 8.f, 2},
	/* bulldog   */ {260.f, 2.5f, 0.75f, 0.062f, 10.f, 1.7f, 2, 6, 4.f, 15.f, 4},
	/* gasser    */ {100.f, 3.4f, 0.80f, 0.075f, 13.f, 1.8f, 0, 1, 6.f, 14.f, 2},
	/* lineman   */ {80.f, 4.0f, 0.80f, 0.080f, 13.f, 1.8f, 0, 1, 5.f, 14.f, 2},
	/* marksman  */ {60.f, 2.5f, 1.60f, 0.012f, 42.f, 3.6f, 3, 1, 15.f, 60.f, 3},
	{}, {}, {}, {}, {},
	/* sergeant  */ {150.f, 3.5f, 0.55f, 0.050f, 18.f, 1.2f, 0, 2, 6.f, 20.f, 3},
};

enum class ECop : uint8_t { Arrive, Advance, Hold, Peek, Flank, Breach, Errand, Fallback, Surrender, Search, Leave };
enum class EDuty : uint8_t { None, CallBox, WatchCar, Roof, Cordon }; // CallBox: he runs to telephone for more men. WatchCar: he has seen the getaway car and waits there. Roof: over the roof and through the skylight. Cordon: before the first wave he keeps outside, behind cover, and guards the door
constexpr int CrewSize = 4; // 0 the player, 1 Dot, 2 Sal, 3 Augie

struct Trace { Pt At; float Age = 99.f; bool bSure = false; }; // where a thief was last known to be

struct Cop : Body {
	ECop Task = ECop::Arrive;
	Trace Knows[CrewSize];       // only what he saw, heard or was told
	int Target = -1, Pair = -1;  // Pair: id of the man he works with
	int Spot = -1;               // cover he has claimed
	float Tell = 0.f, FireIn = 0.f, Recover = 0.f, SeenFor = 0.f, NextThink = 0.f, NextShout = 0.f, Wait = 0.f, Life = 0.f, Pin = 0.f, Stuck = 0.f, NextPath = 0.f, Lost = 0.f, HitSum = 0.f, HitAgo = 9.f, Steady = 0.f, Throw = 0.f; // HitSum: damage in the last 0.3 s. Steady: cannot be staggered. Throw: until the grenade leaves his hand
	int Shots = 0, Gas = 0, Side = 0, Ammo = 6;
	bool bUp = true, bTied = false, bLeft = false, bHelmet = false, bOut = false; // bOut: a watchman who was struck down before it got loud. He lives, and can still be tied up
	float Plate = 0.f;           // steel breastplate
	float Notice[CrewSize] = {}; // 0..1: how sure he is of what he sees there; at 1 he has seen him
	Trace Lead;                  // where he looked last and found nobody: the search begins there
	EDuty Duty = EDuty::None; float DutyFor = 0.f, Work = 0.f; // Work: how long he has been at it, 0 while he is on his way
	float Told = 0.f;            // seconds before a specialist may do what he came for
	float Angry = 0.f; int Foe = -1; // he was shot at, and by whom: in a pause he answers only that
	float Close = 0.f;           // how long somebody has stood in his face
	int Blind = 0, Via = -1;     // Blind: shots left at the place where he lost him. Via: the inner door of his way round
	bool bActed = false, bMet = false; Pt LostAt, ViaAt;
	Pt Goal, Last;
	std::vector<Pt> Path;
};

} // namespace nr
