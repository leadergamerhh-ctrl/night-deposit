// Night Deposit core: guns, where a bullet goes and what it does, and the weight of the man who carries them. Metres, seconds, radians.
#pragma once
#include "NRRoom.h"
#include <cstdint>

namespace nr {

enum class EGun : uint8_t { Alderman, Harbor, Riveter, Longshore, Sparrow, Courier, Doorman, Canal, Count }; // the order of nrh::GunNames, add at the end

struct GunDef {
	const char* Name;
	int Magazine, Reserve;
	float Body, Head;      // damage; for the pump gun each pellet
	float Rate;            // shots a second
	float Near, Far;       // full damage up to Near, falls to Least at Far
	float Least;
	float Reload;          // whole magazine, or one shell
	int Pellets;
	bool bShells, bAuto;
	float Spread, SpreadAim, SpreadMove, SpreadShot, SpreadMax; // half angle
	float KickPitch, KickYaw, Loud;
	float AimIn, Ready;    // seconds to bring it to the eye, and to have it up again after a sprint or a climb
};
constexpr GunDef Guns[] = {
	{"Alderman revolver", 6, 48, 58.f, 135.f, 2.8f, 22.f, 44.f, 0.45f, 1.9f, 1, false, false, 0.022f, 0.004f, 0.020f, 0.016f, 0.07f, 0.030f, 0.008f, 45.f, 0.15f, 0.12f},
	{"Harbor pump gun", 6, 30, 16.f, 26.f, 1.1f, 9.f, 26.f, 0.12f, 0.55f, 8, true, false, 0.050f, 0.036f, 0.012f, 0.010f, 0.09f, 0.055f, 0.012f, 55.f, 0.20f, 0.18f},
	{"Riveter submachine gun", 40, 160, 19.f, 40.f, 10.5f, 14.f, 34.f, 0.45f, 2.8f, 1, false, true, 0.026f, 0.010f, 0.022f, 0.005f, 0.065f, 0.0085f, 0.006f, 45.f, 0.18f, 0.15f},
	{"Longshore rifle", 5, 40, 105.f, 240.f, 1.7f, 50.f, 80.f, 0.7f, 2.3f, 1, false, false, 0.040f, 0.0008f, 0.040f, 0.020f, 0.09f, 0.048f, 0.010f, 60.f, 0.26f, 0.22f},
	{"Sparrow pocket pistol", 7, 63, 34.f, 88.f, 5.f, 14.f, 32.f, 0.40f, 1.5f, 1, false, false, 0.024f, 0.007f, 0.012f, 0.012f, 0.06f, 0.016f, 0.006f, 30.f, 0.10f, 0.08f},
	{"Courier army pistol", 8, 64, 48.f, 118.f, 4.2f, 22.f, 44.f, 0.45f, 1.75f, 1, false, false, 0.023f, 0.005f, 0.018f, 0.014f, 0.07f, 0.024f, 0.008f, 45.f, 0.14f, 0.11f},
	{"Doorman double barrel", 2, 40, 34.f, 50.f, 3.f, 8.f, 22.f, 0.10f, 2.f, 9, false, false, 0.085f, 0.070f, 0.010f, 0.010f, 0.12f, 0.085f, 0.020f, 60.f, 0.13f, 0.11f},
	{"Canal carbine", 15, 105, 38.f, 98.f, 5.2f, 28.f, 60.f, 0.55f, 2.1f, 1, false, false, 0.028f, 0.003f, 0.026f, 0.010f, 0.07f, 0.017f, 0.007f, 48.f, 0.20f, 0.17f},
};
static_assert(sizeof(Guns) / sizeof(Guns[0]) == size_t(EGun::Count));
constexpr bool IsPistol(EGun G) { return G == EGun::Alderman || G == EGun::Sparrow || G == EGun::Courier; }
constexpr bool FitsSecond(EGun G, int Rank) { return Rank >= 9 || IsPistol(G) || G == EGun::Doorman; } // what goes into the second hand
constexpr EGun GunFrom(int K) { return K >= 0 && K < int(EGun::Count) ? EGun(K) : EGun::Alderman; } // a number from a file or a screen
inline const GunDef& Def(EGun G) { return Guns[int(GunFrom(int(G)))]; }
inline float Falloff(const GunDef& G, float D) { return D <= G.Near ? 1.f : std::max(G.Least, 1.f - (1.f - G.Least) * (D - G.Near) / (G.Far - G.Near)); }

// Yaw 0 looks along +y (into the shop), positive turns left. Pitch is up.
inline Pt Heading(float Yaw) { return Pt{-std::sin(Yaw), std::cos(Yaw)}; }
inline float YawOf(Pt Face) { return std::atan2(-Face.X, Face.Y); }
inline float WrapAngle(float A) { return std::remainder(A, 6.2831853f); }

// Recoil is a path you can learn: four fifths follow this list by the number of the shot, one fifth is chance.
// It starts again when the gun was quiet for 0.4 s. Pitch is a factor on KickPitch, Yaw on twice KickYaw.
constexpr float KickPath[][2] = {{1.f, 0.1f}, {1.25f, 0.25f}, {1.3f, 0.35f}, {1.15f, 0.2f}, {1.f, -0.15f}, {0.9f, -0.5f}, {0.85f, -0.8f}, {0.8f, -0.6f}, {0.8f, -0.1f}, {0.8f, 0.45f}, {0.8f, 0.85f}, {0.8f, 0.7f}, {0.8f, 0.2f}, {0.8f, -0.4f}, {0.8f, -0.7f}, {0.8f, -0.3f}};

// ---- how the player moves ----
// Every number of the walk. Speeds in m/s, weight as m/s2. PROGRESS.md lists what Tests/player_tests.cpp measures from them.
struct MoveTune {
	float Walk = 3.5f, Sneak = 1.7f, Sprint = 5.9f, AimWalk = 2.2f, AimSneak = 1.3f, Crawl = 0.7f, Side = 0.92f, Back = 0.8f;
	float Ease = 0.5f;                                          // how much of the push is gone at full speed: 0 is a machine, 0.8 a tired man
	float Kick = 0.8f;                                          // the first step has this speed at once: a key is answered in the next picture
	float Push = 24.f, PushRun = 7.5f, Stop = 22.f, StopRun = 15.f, Turn = 30.f, TurnRun = 25.f; // Run: the part above walking speed
	float Air = 4.f, Gravity = 17.f, FallMost = 22.f, Coyote = 0.12f, Buffer = 0.2f;            // Buffer: a key pressed this much too early still counts
	float StepDown = 0.32f, EdgeSafe = 0.6f;                    // lower than StepDown he falls; a crouched man does not walk off an edge higher than EdgeSafe
	float Eye = 1.62f, EyeLow = 0.98f, EyeSlide = 0.9f, EyePop = 1.25f, EyeClimb = 0.82f, EyeDown = 0.5f, Crown = 0.16f, EyeFall = 13.f, EyeRise = 12.f; // Crown: from the eye to the top of the hat. EyeFall, EyeRise: how quickly he crouches and stands, 1/s
	float SlideMin = 4.5f, SlideFrom = 6.5f, SlideTo = 2.5f, SlideTime = 0.65f, SlideWait = 0.8f, SlideWet = 1.25f, SlideTurn = 0.7f; // SlideTurn: radians a second
	float ClimbHold = 0.15f, ClimbTime = 0.45f, ClimbBag = 2.f, ClimbReach = 0.45f, ClimbMost = 1.12f, ClimbOut = 3.2f, ClimbFar = 1.45f, EyeLand = 1.3f; // ClimbOut: least speed on the far side. ClimbFar: how far a runner is carried
	float Lean = 0.35f, LeanTime = 0.14f;
	float Corner = 0.16f, CornerRun = 0.3f, CornerPush = 2.4f;  // a shoulder that overlaps a door frame by this much is steered past it, with this speed
	float Tire = 0.12f, Rest = 0.15f, Winded = 0.25f;           // breath: spent and won back in a second; after the last of it he must have Winded again to sprint
	float LandSoft = 0.45f, LandHard = 2.2f;                    // metres fallen: from LandSoft the knees give, at LandHard he is stopped
};
// Working space of the walk. It runs in fixed steps, so the number of pictures a second changes nothing; what is shown lies between two steps.
struct Motion {
	static constexpr float Step = 1.f / 240.f;
	enum { Slid = 1, Climbed = 2, Landed = 4, StoodUp = 8 };             // Did: what happened in this tick
	Pt Pos, Was, Shown, SlideDir, From, To;                              // Was: one step ago. Shown: what Hero::At was set to
	float Z = 0.f, ZWas = 0.f, Eye = 1.62f, EyeWas = 1.62f, Side = 0.f, SideWas = 0.f, Rest = 0.f, Real = 0.f, Grade = 0.f; // Real: speed after walls, m/s
	float SlideLeft = 0.f, SlideAll = 1.f, SlideV = 0.f, SlideWait = 0.f, ClimbFor = 0.f, ClimbAll = 1.f, Z0 = 0.f, Z1 = 0.f, Top = 0.f, In = 0.f, Out = 0.f, Eye0 = 0.f, Nudge = 0.f;
	float PushFor = 0.f, AirFor = 0.f, Peak = 0.f, Held = 0.f, Thin = 0.f, Slow = 0.f, LeanTo = 0.f, LeanKeep = 0.f, RanAgo = 9.f, NoRun = 0.f;
	float CrouchSoon = 0.f, UseSoon = 0.f, FireSoon = 0.f, ReloadSoon = 0.f, Ready = 0.f, Aim = 0.f, Land = 0.f, Fell = 0.f, Stride = 0.f, ShotAgo = 9.f;
	int Did = 0, Ticks = 0, Shot = 0;                                    // Shot: number in the recoil path
	bool bSeated = false, bWinded = false, bRun = false, bLow = false, bLowWins = false, bPop = false, bWaits = false; // bWaits: he wants to stand up but there is no room
	bool Climbing() const { return ClimbFor > 0.f; }
	bool Sliding() const { return SlideLeft > 0.f; }
	float Posture(float High, float Down) const { return std::clamp((High - Eye) / (High - Down), 0.f, 1.f); } // 0 upright, 1 crouched
};

struct Ray { Pt From; float Z = 1.5f; Pt Dir; float Rise = 0.f; }; // Dir is a unit vector on the ground, Rise is metres up for each metre along
inline Ray RayAt(Pt From, float Z, float Yaw, float Pitch) { return Ray{From, Z, Heading(Yaw), std::tan(std::clamp(Pitch, -1.4f, 1.4f))}; }

enum class EPart : uint8_t { None, Body, Head, Tank };
struct RayHit { EPart Part = EPart::None; float Along = 1e9f; };
// A person is an upright cylinder with a ball for a head. Tall is the height of the crown.
inline RayHit HitPerson(const Ray& R, Pt At, float Floor, float Tall, float Wide = 0.26f) {
	const Pt D = At - R.From; const float Along = D.X * R.Dir.X + D.Y * R.Dir.Y;
	if (Along < 0.15f) return {};
	const float Side = std::fabs(D.X * R.Dir.Y - D.Y * R.Dir.X), Z = R.Z + R.Rise * Along - Floor, Head = Tall - 0.14f;
	if (std::hypot(Side, Z - Head) < 0.14f) return {EPart::Head, Along};
	if (Side < Wide && Z > 0.05f && Z < Tall - 0.24f) return {EPart::Body, Along};
	return {};
}
// The two bottles on the back of a gasser reach up to 1.66 m, beside and behind his neck: only asked for a shot from behind.
inline RayHit HitTank(const Ray& R, Pt At, float Floor) {
	const Pt D = At - R.From; const float Along = D.X * R.Dir.X + D.Y * R.Dir.Y, Side = std::fabs(D.X * R.Dir.Y - D.Y * R.Dir.X), Z = R.Z + R.Rise * Along - Floor; return Along > 0.15f && Side < 0.2f && Z > 1.f && Z < 1.66f ? RayHit{EPart::Tank, Along} : RayHit{};
}

} // namespace nr
