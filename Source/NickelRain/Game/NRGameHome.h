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

} // namespace nrg
