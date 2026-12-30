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
	if (std::fabs(X) > 4.8f || Y < -.9f || Y > 11.9f || Z > 4.f) return Most;
	float D = Most; for (const ShopBox& B : Shop) { if (B.Kind == EStuff::Glass) continue; const float RX = X - B.X, RY = Y - B.Y; if (std::fabs(RX) + std::fabs(RY) > 8.f) continue; const float A = B.Yaw * .01745329f, C = std::cos(A), S = std::sin(A), U = RX * C + RY * S, V = RY * C - RX * S; const float DX = std::max({B.X0 - U, 0.f, U - B.X1}), DY = std::max({B.Y0 - V, 0.f, V - B.Y1}), DZ = std::max({B.Z0 - Z, 0.f, Z - B.Z1}); D = std::min(D, std::sqrt(DX * DX + DY * DY + DZ * DZ)); }
	const auto Try = [&](float X0, float X1, float Y0, float Y1, float Z0, float Z1) { D = std::min(D, std::hypot(std::max({X0 - X, 0.f, X - X1}), std::max({Y0 - Y, 0.f, Y - Y1}), std::max({Z0 - Z, 0.f, Z - Z1}))); };
	Try(-3.73f, 1.13f, -.086f, -.009f, .75f, 3.1f); // the scissor gate before the window. Shots go through it, so it is not in the list
	for (const float X0 : {-4.5f, 4.2f}) Try(X0, X0 + .3f, -.43f, 11.2f, 0.f, 4.f); Try(3.88f, 4.5f, 11.f, 11.2f, 0.f, 4.f); // the walls of the house around the shop
	Try(1.16f, 1.46f, -.43f, 0.f, 0.f, 3.4f); Try(2.94f, 3.24f, -.43f, 0.f, 0.f, 3.4f); for (const float X0 : {-3.78f, 1.14f}) Try(X0, X0 + .04f, -.62f, -.1f, .75f, 3.1f); Try(3.24f, 4.2f, -.33f, 0.f, .4f, 2.7f); // the pillars of its door, the ends of the window, the lattice
	return D;
}

} // namespace nrfx
