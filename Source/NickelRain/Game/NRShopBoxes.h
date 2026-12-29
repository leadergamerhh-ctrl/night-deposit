// Everything that stands in the shop as the models have it, as plain boxes: walls, counters, cases, shelves, safe. Finer than the boxes of the rules.
// For what a bullet touches (NRFxSums.h) and for how near the eye may come (NRGameView.h). Leaves that swing are not in it; those the rules know.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace nrfx {

enum class EStuff : uint8_t { Plaster, Stone, Wood, Metal, Cloth, Glass };
struct ShopBox { float X, Y, Yaw, X0, X1, Y0, Y1, Z0, Z1; EStuff Kind; bool bFlat; };
#include "Game/NRFxShop.inl"

/** Metres from a point to the nearest thing of the shop, 0 inside one, never more than Most. Panes do not count: they can be broken. */
inline float ShopGap(float X, float Y, float Z, float Most) {
	if (std::fabs(X) > 4.7f || Y < -.6f || Y > 11.6f || Z > 4.f) return Most;
	float D = Most; for (const ShopBox& B : Shop) { if (B.Kind == EStuff::Glass) continue; const float RX = X - B.X, RY = Y - B.Y; if (std::fabs(RX) + std::fabs(RY) > 8.f) continue; const float A = B.Yaw * .01745329f, C = std::cos(A), S = std::sin(A), U = RX * C + RY * S, V = RY * C - RX * S; const float DX = std::max({B.X0 - U, 0.f, U - B.X1}), DY = std::max({B.Y0 - V, 0.f, V - B.Y1}), DZ = std::max({B.Z0 - Z, 0.f, Z - B.Z1}); D = std::min(D, std::sqrt(DX * DX + DY * DY + DZ * DZ)); }
	return D;
}

} // namespace nrfx
