// The screen, the part without Unreal in it: how a cinematic sequence looks. The shots, how long they last and when they stop are rules (Core/NRScenes.h); here are only the last touch on the eye, the bars, the words, the key to skip, and where light and sharpness go.
// NRScreen.cpp gives light and lens to Unreal.
#pragma once
#include "Game/NRScreenDraw.h"
#include "Game/NRGameFlow.h"

namespace nrs {

struct FilmLamp { float X = 0.f, Y = 0.f, Z = 0.f, ToX = 0.f, ToY = 0.f, ToZ = 0.f, Candela = 0.f, Cone = 40.f, Reach = 5.f, Soft = 9.f; Colour C; bool bShadow = false; }; // colours linear
struct FilmLook { FilmLamp Lamps[2]; float Focus = 0.f, Stop = 0.f; }; // Focus: metres to what is sharp. Stop: the opening of the lens, small is soft behind; 0 everything is sharp

class Cinema {
public:
	static bool On(const nrg::Flow& G) { return G.Scene.Id > 0.f; }
	static nr::EScene Which(const nrg::Flow& G) { return nr::EScene(std::clamp(int(G.Scene.Id), 0, int(nr::EScene::Count) - 1)); }
	static const nr::FilmShot& Shot(const nrg::Flow& G) { return nr::ScenePlans[size_t(Which(G))].Shots[size_t(std::clamp(int(G.Scene.Shot), 0, 3))]; }

	/** His car in a shot. While the last door shuts it is still a thing of the job and not yet the car he drives. */
	static const nrg::CarPic* Ride(const nrg::Flow& G, const nrg::State& S) { if (S.Car() || Which(G) != nr::EScene::LastDoor) return S.Car(); for (const nrg::CarPic& C : S.Cars) if (C.Id == 10599) return &C; return nullptr; }

	/** The eye of a shot as the rules place it, made human: it is held by hand, and it never stands behind a wall. Asked more than once in a picture, so it only goes by the time of the shot. */
	static void Aim(const nrg::Moment& M, nrt::Sight& E) {
		const nrg::Flow& G = M.Game; if (!On(G)) return; if (Which(G) == nr::EScene::HomeGrows) { Grows(M, E); return; } const nr::FilmShot& H = Shot(G); const nr::EMark At = H.From.What; const nrg::State& S = M.S; const nr::Pt Of = Target(H, E);
		if (At == nr::EMark::Me || (At == nr::EMark::Safe && std::hypot(S.X - nr::pawnshop::SafeStand.X, S.Y - nr::pawnshop::SafeStand.Y) < 2.5f) || At == nr::EMark::Car) { // from the middle of what matters to the eye nothing may stand
			const bool bCar = At == nr::EMark::Car; const float HX = bCar ? Of.X : S.X, HY = bCar ? Of.Y : S.Y, HZ = bCar ? 1.9f : S.Floor + 1.6f; const nr::Pt F = nr::Heading(bCar && Ride(G, S) ? Ride(G, S)->Yaw : G.View.Yaw); const float VX = E.X - HX, VY = E.Y - HY, VZ = E.Z - HZ, Long = std::sqrt(VX * VX + VY * VY + VZ * VZ);
			const auto Free = [&](float X, float Y) { const float K = M.World.Free({HX, HY}, HZ, {HX + X, HY + Y}, E.Z); return K >= .999f ? 1.f : std::max(0.f, K - .18f / std::max(Long, .2f)); };
			const float K = Free(VX, VY); if (K < 1.f && Long > .1f) { // the same shot from his other side, if that is freer
				const float R = VX * F.Y - VY * F.X, MX = VX - 2.f * R * F.Y, MY = VY + 2.f * R * F.X, K2 = Free(MX, MY); const bool bOther = K2 > K + .15f; const float U = bOther ? K2 : K, X = bOther ? MX : VX, Y = bOther ? MY : VY; const nr::Pt L = nr::Heading(E.Yaw); const float Flat = std::cos(E.Pitch), D = Away(H), TX = E.X + L.X * Flat * D, TY = E.Y + L.Y * Flat * D, TZ = E.Z + std::sin(E.Pitch) * D;
				E.X = HX + X * U; E.Y = HY + Y * U; E.Z = HZ + VZ * U; const float DX = TX - E.X, DY = TY - E.Y; if (std::hypot(DX, DY) > .05f) { E.Yaw = std::atan2(-DX, DY); E.Pitch = std::atan2(TZ - E.Z, std::hypot(DX, DY)); } }
		}
		if (At == nr::EMark::Car || At == nr::EMark::Squad) { // no other car around the eye or before it: else from the other side, else from above over their roofs
			const auto Blocked = [&](float X, float Y) { if (Which(G) == nr::EScene::LastDoor) { const float DX = X - Of.X, DY = Y - Of.Y, D = std::max(.1f, std::hypot(DX, DY)); if (M.World.Free({Of.X + DX / D * 1.25f, Of.Y + DY / D * 1.25f}, 1.f, {X, Y}, E.Z) < .97f) return true; } /* a trash container before the doors */ for (const nrg::CarPic& C : S.Cars) { if (std::hypot(C.X - Of.X, C.Y - Of.Y) < 1.5f) continue; const nr::Pt F = nr::Heading(C.Yaw); for (int K = 0; K < 8; ++K) { const float U = float(K) / 10.f, DX = X + (Of.X - X) * U - C.X, DY = Y + (Of.Y - Y) * U - C.Y; if (std::fabs(DX * F.X + DY * F.Y) < 3.f && std::fabs(DX * F.Y - DY * F.X) < 1.35f) return true; } } return false; };
			static int For = -1, Way = 0; static float Last = 0.f; const int Now = int(G.Scene.Id) * 8 + int(G.Scene.Shot); const bool bNew = Now != For || G.Scene.Time < Last; For = Now; Last = G.Scene.Time; if (bNew) Way = Blocked(E.X, E.Y) ? -1 : 0; // chosen once for a shot, so that the picture never jumps in the middle of it
			if (Way) { float Yaw = E.Yaw; for (const nrg::CarPic& C : S.Cars) if (std::hypot(C.X - Of.X, C.Y - Of.Y) < 1.5f) Yaw = C.Yaw; const nr::Pt F = nr::Heading(Yaw); const float VX = E.X - Of.X, VY = E.Y - Of.Y, R = VX * F.Y - VY * F.X, X = Of.X + VX - 2.f * R * F.Y, Y = Of.Y + VY + 2.f * R * F.X; if (Way < 0) Way = !Blocked(X, Y) && M.World.Free(Of, 1.9f, {X, Y}, E.Z) > .99f ? 1 : 2; if (Way == 1) { E.X = X; E.Y = Y; } else E.Z += Which(G) == nr::EScene::LastDoor ? .7f : 2.f; const float DX = Of.X - E.X, DY = Of.Y - E.Y; E.Yaw = std::atan2(-DX, DY); E.Pitch = std::atan2(.9f - E.Z, std::hypot(DX, DY)); } }
		if (const nrg::CarPic* C = Ride(G, S); C && Which(G) == nr::EScene::LastDoor) { // over the sill of the door, at whoever sits inside
			const nr::Pt W = nr::Heading(C->Yaw); const float TX = C->X + W.X * .1f, TY = C->Y + W.Y * .1f; E.Yaw = std::atan2(-(TX - E.X), TY - E.Y); E.Pitch = std::atan2(1.16f - E.Z, std::hypot(TX - E.X, TY - E.Y)); }
		if (S.Car() && G.Scene.Blend < 1.f) E.Z += 8.f * (1.f - G.Scene.Blend) * std::clamp(G.Scene.Blend * 4.f, 0.f, 1.f); // on the way between the two eyes it goes over the roof of his car, not through it
		if (!M.Opt.bMotion) { const float T = G.Scene.Time + G.Scene.Shot * 7.f; E.Yaw += .0032f * std::sin(T * 1.13f) + .0014f * std::sin(T * 2.71f); E.Pitch += .0026f * std::sin(T * .91f + 1.f) + .0012f * std::sin(T * 2.23f); E.Roll += .0040f * std::sin(T * .67f + 2.f); }
	}
	/** The garage has a new step: first the whole room, then what came with this step. In the frame of the house (Art/hideout.py): x to the right of whoever looks in through the front, y into the house. */
	struct GrowShot { float From[3], End[3], To[3], Fov; };
	static const GrowShot& GrowNow(const nrg::Moment& M) {
		static constexpr GrowShot Room{{5.7f, 2.0f, 2.35f}, {4.9f, 2.5f, 2.2f}, {-3.f, 8.2f, 1.7f}, 52.f}, New[4] = {{{-3.5f, 3.7f, 1.55f}, {-4.1f, 3.1f, 1.5f}, {-6.35f, .9f, 1.15f}, 40.f}, {{-2.3f, 4.6f, 1.6f}, {-2.6f, 5.5f, 1.75f}, {-6.6f, 8.7f, 2.3f}, 44.f}, {{-3.3f, 4.9f, 1.75f}, {-4.0f, 5.4f, 1.9f}, {-6.7f, 6.12f, 2.1f}, 40.f}, {{-2.8f, 4.3f, 1.6f}, {-1.9f, 3.9f, 1.7f}, {6.6f, 3.7f, 2.35f}, 50.f}};
		if (M.Game.Scene.Shot < .5f) return Room; return New[std::clamp(int((Lent ? Lent : &M.Game.Purse)->Home + .5f) - 2, 0, 3)];
	}
	static inline const nrg::PurseShow* Lent = nullptr; // a tester's numbers
	static constexpr float HomeX = -85.94f, HomeY = 24.12f;
	static void Grows(const nrg::Moment& M, nrt::Sight& E) {
		const GrowShot& Q = GrowNow(M); const float U = std::clamp(M.Game.Scene.Along, 0.f, 1.f), K = M.Opt.bMotion ? 0.f : U * U * (3.f - 2.f * U); float P[3]; for (int I = 0; I < 3; ++I) P[I] = Q.From[I] + (Q.End[I] - Q.From[I]) * K;
		E.X = HomeX + P[1]; E.Y = HomeY - P[0]; E.Z = P[2]; const float TX = HomeX + Q.To[1] - E.X, TY = HomeY - Q.To[0] - E.Y; E.Yaw = std::atan2(-TX, TY); E.Pitch = std::atan2(Q.To[2] - E.Z, std::hypot(TX, TY)); E.Roll = 0.f; E.Up = Q.Fov;
		if (!M.Opt.bMotion) { const float T = M.Game.Scene.Time + M.Game.Scene.Shot * 7.f; E.Yaw += .0028f * std::sin(T * 1.13f); E.Pitch += .0022f * std::sin(T * .91f + 1.f); }
	}
	/** Metres from the eye of the shot to what it looks at. */
	static float Away(const nr::FilmShot& H) { const auto D = [](float A, float B) { return A - B; }; const float X = D(H.From.Right, H.To.Right), Y = D(H.From.Ahead, H.To.Ahead), Z = D(H.From.Up, H.To.Up); return std::sqrt(X * X + Y * Y + Z * Z); }

	static nr::Pt Target(const nr::FilmShot& H, const nrt::Sight& E) { const nr::Pt L = nr::Heading(E.Yaw); const float D = Away(H) * std::cos(E.Pitch); return {E.X + L.X * D, E.Y + L.Y * D}; }
	/** Somebody stands so near before the eye that he hides the shot: he is left out. At the safe that goes for the player too, who kneels right before it. */
	static bool InTheWay(const nrg::Moment& M, float X, float Y, bool bHimself) {
		const nrg::Flow& G = M.Game; if (!On(G) || G.Scene.Blend < .5f) return false; const nr::EScene Q = Which(G); const nrt::Sight& E = M.View.Eye; if (bHimself && Q == nr::EScene::MasksOn) return false; if (std::hypot(X - E.X, Y - E.Y) < 1.3f) return true;
		if (Q != nr::EScene::SafeOpens) return false; const nr::Pt T = Target(Shot(G), E); const float DX = T.X - E.X, DY = T.Y - E.Y, K = std::clamp(((X - E.X) * DX + (Y - E.Y) * DY) / std::max(.01f, DX * DX + DY * DY), 0.f, 1.f); return std::hypot(X - E.X - DX * K, Y - E.Y - DY * K) < .75f;
	}

	static FilmLook Look(const nrg::Moment& M) {
		FilmLook L; const nrg::Flow& G = M.Game; if (!On(G)) return L; const nrt::Sight& E = M.View.Eye; const nrg::State& S = M.S; const nr::Pt F = nr::Heading(E.Yaw), R{F.Y, -F.X}; const float B = G.Scene.Blend; const nr::EScene Q = Which(G); const int Shot_ = int(G.Scene.Shot);
		const auto Lamp = [&](int I, float X, float Y, float Z, float Side, float Ahead, float Up, float Cd, Colour C, float Cone, bool bShadow) { FilmLamp& O = L.Lamps[I]; O.X = X + R.X * Side + F.X * Ahead; O.Y = Y + R.Y * Side + F.Y * Ahead; O.Z = Z + Up; O.ToX = X; O.ToY = Y; O.ToZ = Z; O.Candela = Cd * B; O.C = C; O.Cone = Cone; O.bShadow = bShadow; const bool bBig = Cd > 12.f; O.Reach = bBig ? 11.f : 5.f; O.Soft = bBig ? 45.f : 9.f; /* big ones draw broad soft lines on paint */ }; const nr::Pt T = Target(Shot(G), E);
		const float HZ = S.Floor + 1.58f; constexpr Colour Warm_{1.f, .66f, .36f}, Cold{.42f, .60f, 1.f};
		if (Q == nr::EScene::MasksOn) { if (Shot_ == 0) { Lamp(0, S.X, S.Y, HZ, .85f, -.75f, .55f, 3.2f, Warm_, 34.f, true); Lamp(1, S.X, S.Y, HZ, -.75f, .85f, .70f, 5.5f, Cold, 40.f, false); L.Focus = std::hypot(S.X - E.X, S.Y - E.Y) - .08f; L.Stop = 1.6f; } else { Lamp(1, S.X, S.Y, HZ, -.6f, 1.2f, .9f, 5.f, Cold, 40.f, false); L.Focus = std::hypot(S.X - E.X, S.Y - E.Y); L.Stop = 2.4f; } }
		else if (Q == nr::EScene::SafeOpens) { const float X = nr::pawnshop::SafeStand.X - .05f, Y = nr::pawnshop::SafeStand.Y + .65f; Lamp(0, X, Y, .95f, .45f, -.95f, .80f, 9.f, Warm_, 36.f, true); Lamp(1, X, Y, .95f, -.9f, -.6f, .5f, 2.2f, Cold, 40.f, false); L.Focus = std::hypot(X - E.X, Y - E.Y); L.Stop = 2.f; }
		else if (Q == nr::EScene::LastDoor && Ride(G, S)) { const nrg::CarPic& C = *Ride(G, S); const nr::Pt W = nr::Heading(C.Yaw); const float Dash = (C.Front + C.Back) * .5f, HX = C.X - W.X * .12f - W.Y * .36f, HY = C.Y - W.Y * .12f + W.X * .36f; Lamp(1, HX, HY, Dash + 1.24f, 0.f, 0.f, 0.f, 1.1f, Warm_, 60.f, false); FilmLamp& O = L.Lamps[1]; O.X = HX + W.X * .55f + W.Y * .30f; O.Y = HY + W.Y * .55f - W.X * .30f; O.Z = Dash + 1.12f; O.Reach = 1.6f; O.Soft = 4.f; /* the dials shine on him */ Lamp(0, T.X, T.Y, .9f, -2.2f, 1.6f, 2.6f, 40.f, Cold, 46.f, false); L.Focus = Away(Shot(G)) - .4f; L.Stop = 2.8f; }
		else if (Q == nr::EScene::FirstSquad || Q == nr::EScene::LastDoor) { Lamp(0, T.X, T.Y, .9f, -2.2f, 1.6f, 2.6f, 40.f, Cold, 46.f, false); Lamp(1, T.X, T.Y, .8f, 2.f, -2.2f, 1.2f, 16.f, Warm_, 46.f, false); L.Focus = Away(Shot(G)); L.Stop = 2.8f; }
		else if (Q == nr::EScene::HomeWithLoot) { Lamp(0, T.X, T.Y, .8f, .6f, .4f, 3.f, Shot_ == 0 ? 90.f : 38.f, Warm_, 58.f, false); Lamp(1, T.X, T.Y, .9f, -2.4f, -1.4f, 1.6f, Shot_ == 0 ? 26.f : 14.f, Cold, 46.f, false); L.Focus = Away(Shot(G)); L.Stop = 2.8f; }
		else if (Q == nr::EScene::HomeGrows) { const GrowShot& W = GrowNow(M); const float TX = HomeX + W.To[1], TY = HomeY - W.To[0]; if (Shot_ == 1) Lamp(0, TX, TY, W.To[2], .9f, -2.0f, 1.1f, 7.f, Warm_, 44.f, true); L.Focus = std::hypot(TX - E.X, TY - E.Y); L.Stop = Shot_ == 1 ? 2.8f : 5.6f; } // a lamp on what is new
		else if (Q == nr::EScene::BigTarget) { L.Focus = Away(Shot(G)); L.Stop = 4.f; }
		if (L.Stop > 0.f) L.Stop /= std::max(.04f, B * B); return L;
	}

	static constexpr float Bar = .095f; // each of the two black bars, of the height of the picture
	static void Draw(Sheet& P, const nrg::Moment& M) {
		const nrg::Flow& G = M.Game; if (!On(G)) return; const float B = G.Scene.Blend, H = P.H * Bar * B; P.Rect(0.f, 0.f, P.W, H, Black); P.Rect(0.f, P.H - H, P.W, H, Black);
		const nr::ScenePlan& S = nr::ScenePlans[size_t(Which(G))]; if (*S.Words) { const float Age = G.Scene.Time + (G.Scene.Shot > 0.f ? 9.f : 0.f), A = std::clamp((Age - .3f) / .4f, 0.f, 1.f) * std::clamp(G.Scene.Left / .4f, 0.f, 1.f) * B; if (A > 0.f) { Sheet::Style Q = P.Plain(P.Em(1.5f), Fade(Cream, A), 1.28f, .9f); const float Most = std::min(900.f * std::max(1.f, P.T), P.W * .7f), Tall = P.Tall(Most, S.Words, Q); P.Say((P.W - Most) * .5f, P.H * (1.f - Bar) - Tall - 14.f, Most, S.Words, Q, EAt::Middle); } }
		// the key to skip, from the first second: a ring that fills
		const float A = std::clamp(G.Scene.Time * 4.f + G.Scene.Shot, 0.f, 1.f) * B * (.62f + .38f * std::min(1.f, G.Scene.Skip * 4.f)), F = P.Em(1.f), Mid = P.H - P.H * Bar * .5f; const std::string Key = "use"; const float CW = P.CapWide(Key, F), Ring = std::max(CW, F * 1.62f) + 12.f, TW = P.Width(EFont::Body, F, "Hold to skip"), X = P.W - P.Side - TW - 12.f - Ring, R = Ring * .5f - 2.f, CX = X + Ring * .5f; if (A <= 0.f) return;
		P.Circle(CX, Mid, R, 3.f, Fade(Rgb(0x4d5463), A)); if (G.Scene.Skip > .01f) P.Line(Sheet::Arc(CX, Mid, R, R, -1.5708f, -1.5708f + 6.28318f * std::min(1.f, G.Scene.Skip), 40), 4.f, Fade(Amber, A)); P.CapOf(Key, CX - CW * .5f, Mid, F, A); P.Word(EFont::Body, F, X + Ring + 12.f, Mid + F * .335f, Fade(Cream, A), "Hold to skip", EAt::Left, .9f);
	}
};

} // namespace nrs
