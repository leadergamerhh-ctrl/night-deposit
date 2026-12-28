// Nickel Rain core: guns, where a bullet goes and what it does. Metres, seconds, radians.
#pragma once
#include "NRRoom.h"
#include <cstdint>

namespace nr {

enum class EGun : uint8_t { Alderman, Harbor, Riveter, Longshore, Count };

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
};
constexpr GunDef Guns[] = {
	{"Alderman revolver", 6, 36, 45.f, 110.f, 2.6f, 18.f, 40.f, 0.45f, 2.2f, 1, false, false, 0.022f, 0.004f, 0.020f, 0.016f, 0.07f, 0.030f, 0.008f, 45.f},
	{"Harbor pump gun", 6, 30, 16.f, 26.f, 1.1f, 9.f, 26.f, 0.12f, 0.55f, 8, true, false, 0.050f, 0.036f, 0.012f, 0.010f, 0.09f, 0.055f, 0.012f, 55.f},
	{"Riveter submachine gun", 40, 160, 19.f, 40.f, 10.5f, 14.f, 34.f, 0.45f, 2.8f, 1, false, true, 0.026f, 0.010f, 0.022f, 0.005f, 0.065f, 0.0085f, 0.006f, 45.f},
	{"Longshore rifle", 5, 35, 80.f, 220.f, 1.3f, 50.f, 80.f, 0.7f, 2.6f, 1, false, false, 0.040f, 0.0008f, 0.040f, 0.020f, 0.09f, 0.048f, 0.010f, 60.f},
};
inline const GunDef& Def(EGun G) { return Guns[int(G) & 3]; }
inline float Falloff(const GunDef& G, float D) { return D <= G.Near ? 1.f : std::max(G.Least, 1.f - (1.f - G.Least) * (D - G.Near) / (G.Far - G.Near)); }

// Yaw 0 looks along +y (into the shop), positive turns left. Pitch is up.
inline Pt Heading(float Yaw) { return Pt{-std::sin(Yaw), std::cos(Yaw)}; }
inline float YawOf(Pt Face) { return std::atan2(-Face.X, Face.Y); }
inline float WrapAngle(float A) { return std::remainder(A, 6.2831853f); }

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

} // namespace nr
