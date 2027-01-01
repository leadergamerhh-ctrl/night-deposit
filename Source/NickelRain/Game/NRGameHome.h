// Bell and Son, the crew's garage: at which of its places the player stands. The room is drawn by the town and its bodies are in the rules; here is what phase 4 hangs its work on.
// The same as Web/src/hideout.js; reach in metres as in Art/hideout.py.
//   const nr::World::Place* P = HomeNear(World, X, Y, Yaw);   the place in reach, or null. P->Id is home_bench, home_table ...
#pragma once
#include "Trial/NRTrialRules.h"
#include <cmath>
#include <cstring>

namespace nrg {

inline float HomeReach(const char* Id) {
	static const struct { const char* Id; float M; } L[] = {{"home_lift", 1.4f}, {"home_table", 1.3f}, {"home_safe", 1.f}, {"home_radio", 1.f}, {"home_bed", 1.f}, {"home_dot", 1.5f}, {"home_sal", 1.5f}, {"home_augie", 1.5f}, {"home_gate", 1.5f}, {"home_yard", 1.5f}, {"home_front", 1.f}, {"home_side", 1.f}, {"home_back", 1.f}};
	for (const auto& Q : L) if (!std::strcmp(Q.Id, Id)) return Q.M;
	return 1.2f;
}
inline const nr::World::Place* HomeNear(const nr::World& W, float X, float Y, float Yaw) { // the closest one; what he looks at counts more
	if (!W.Home({X, Y})) return nullptr;
	const nr::World::Place* Best = nullptr; float Least = 9.f; const nr::Pt F{-std::sin(Yaw), std::cos(Yaw)};
	for (const nr::World::Place& P : W.Places()) if (P.Kind == 8) { const float D = std::hypot(P.At.X - X, P.At.Y - Y); if (D > HomeReach(P.Id)) continue; const float K = D - .5f * (F.X * P.Face.X + F.Y * P.Face.Y); if (K < Least) { Least = K; Best = &P; } }
	return Best;
}

// ---- what each of the 17 places is for (phase 4, step 2) ----
struct HomeSays { const char* Id; const char* Prompt; const char* Where; }; // Prompt: what the use key does, "" when the key does nothing. Where: where a door leads, or what the place is good for; a sign, always shown
inline const HomeSays* HomeWords(const char* Id) {
	static constexpr HomeSays L[] = {
		{"home_bench", "Work on your guns", "Bought parts go on here, and nowhere else"}, {"home_range", "Step up to the line", "Three boards at 6, 9 and 12 metres"}, {"home_lift", "Work on your car", "Bought car parts, and its colour"}, {"home_shelves", "Pack for the job", "Vest, kit and gadgets"}, {"home_masks", "Choose a mask", "Masks and gloves. Only for the looks"},
		{"home_table", "Plan a job", "Tonight, goals, the garage, business"}, {"home_safe", "Open the safe", "Dirty money, clean money and the tin of Bell and Son"}, {"home_radio", "Listen to the radio", "Last night's news, and music"}, {"home_bed", "Sleep", "Saves the game"}, {"home_dot", "Talk to Dot", "She sees and hears everything"}, {"home_sal", "Talk to Sal", "He carries, and he drives"}, {"home_augie", "Talk to Augie", "He drills, and he mends"},
		{"home_gate", "", "The gate for your car, out to Quay Road"}, {"home_yard", "", "To the yard, where your car stands, and to the car wash"}, {"home_front", "", "Out to Quay Road"}, {"home_side", "", "Out to the alley, and south to Canal Street"}, {"home_back", "", "Out to the lane behind the yard"}};
	for (const HomeSays& Q : L) if (!std::strcmp(Q.Id, Id)) return &Q;
	return nullptr;
}

} // namespace nrg
