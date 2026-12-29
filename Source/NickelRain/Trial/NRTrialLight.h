// The small Unreal test: how bright the night is. No engine code, so that trial_check.cpp can prove it.
// The map (EXPOSURE, SKY and MIST in Content/Python/nr_street.py) is lit for simple lighting: a dark blue night, as the owner asked after two tries on the PC. There the game changes nothing.
#pragma once
#include <algorithm>

namespace nrt {

struct LightPlan {
	float Stops; // exposure of the camera. One more is twice as bright, lamps and neon too
	float Sky;   // light from the clouds, from everywhere above; also what puddles mirror
	float Mist;  // glow of the mist, times what the map has
	bool operator==(const LightPlan&) const = default;
};

// THE NUMBERS TO TURN for full lighting. NEVER SEEN ON A SCREEN, only reckoned: the map makes up for things that full lighting has by itself.
// Sky and mist stay below those of the map (1.4, and six tenths of the glow), because then the real mist shines around the lamps. The exposure goes back by half a stop only, because
// our surfaces throw back about 4 % of the light, so that Lumen adds little but what windows and neon give.
constexpr LightPlan FullLight{.95f, 1.4f, .6f};

// What the player adds in the pause menu, in stops. 0 is exactly the plan
constexpr float Darkest = -2.f, Brightest = 2.f, BrightStep = .25f;

// Quality: sg.GlobalIlluminationQuality, 0 low to 3 epic. Lumen: r.Lumen.DiffuseIndirect.Allow. -1: Unreal does not know the name.
// Lumen alone does not tell: newer engines keep a cheap form of it at quality 1, where the owner chose the light. In doubt it counts as simple, so that the approved picture stays.
constexpr bool IsFull(int Quality, int Lumen) { return Quality >= 2 && Lumen != 0; }

// Numbers typed into the console win over the plan. NotAsked: nothing was typed
constexpr float NotAsked = -99.f;
constexpr float Or(float Asked, float Plan) { return Asked > NotAsked + 1.f ? Asked : Plan; }
constexpr LightPlan Chosen(bool bFull, const LightPlan& Map, const LightPlan& Asked) {
	const LightPlan P = bFull ? FullLight : Map;
	return {Or(Asked.Stops, P.Stops), std::max(0.f, Or(Asked.Sky, P.Sky)), std::max(0.f, Or(Asked.Mist, P.Mist))};
}
constexpr float Exposure(const LightPlan& P, float Brightness) { return P.Stops + std::clamp(Brightness, Darkest, Brightest); }

} // namespace nrt
