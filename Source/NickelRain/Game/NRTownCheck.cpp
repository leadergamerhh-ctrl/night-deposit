// Proves NRTownPlan.h without Unreal. Unreal compiles nothing of this file.
//   c++ -std=c++20 -O1 -DNR_TOWN_CHECK -ISource/NickelRain Source/NickelRain/Game/NRTownCheck.cpp -o /tmp/town_check && /tmp/town_check
#ifdef NR_TOWN_CHECK
#include "Game/NRTownPlan.h"
#include "Trial/NRTrialMath.h"
#include <cstdio>
#include <set>

using namespace nrw;
static int Bad = 0;
static void Say(const char* Name, bool bOk, double V = 0.0) { std::printf("%s %s %.4f\n", bOk ? "PASS" : "FAIL", Name, V); Bad += !bOk; }
static V3 Spin(V3 P, V3 A, float W) { const float C = std::cos(W), S = std::sin(W), D = (P.X * A.X + P.Y * A.Y + P.Z * A.Z) * (1.f - C); return {P.X * C + (A.Y * P.Z - A.Z * P.Y) * S + A.X * D, P.Y * C + (A.Z * P.X - A.X * P.Z) * S + A.Y * D, P.Z * C + (A.X * P.Y - A.Y * P.X) * S + A.Z * D}; } // the formula FQuat(axis, angle) uses as well
static V3 Mirror(V3 P) { return {P.X, -P.Y, P.Z}; }

int main() {
	// a turn in the rules and then into Unreal must be the same as into Unreal and then the turn there
	float Worst = 0.f;
	for (const char Axis : {'X', 'Y', 'Z'}) for (const float A : {-1.9f, -.4f, .3f, 1.2f}) { const V3 P{.3f, -.7f, .5f}, N{Axis == 'X' ? 1.f : 0.f, Axis == 'Y' ? 1.f : 0.f, Axis == 'Z' ? 1.f : 0.f}, One = Mirror(Spin(P, N, A)), Two = Spin(Mirror(P), N, InUnreal(Axis, A)); Worst = std::max({Worst, std::fabs(One.X - Two.X), std::fabs(One.Y - Two.Y), std::fabs(One.Z - Two.Z)}); }
	Say("turns", Worst < 1e-5f, Worst);
	{ const V3 D{.70710678f, -.70710678f, 0.f}, P{.2f, .5f, -3.f}, One = Mirror(Spin(P, D, .2f)), Two = Spin(Mirror(P), {.70710678f, .70710678f, 0.f}, -.2f); Say("bell_axis", std::fabs(One.X - Two.X) + std::fabs(One.Y - Two.Y) + std::fabs(One.Z - Two.Z) < 1e-5f); }

	// leaves follow the rules, locks are eased, drawers stay shut
	nrg::State S; S.Power = S.PowerBack = 1.f; Mover Door{"door_office", 'Z', -100.f}, Left{"street_door_l", 'Z', 95.f}, Bolt{"safe_bolts", 'X', -.05f, EMove::Slide}, Lever{"fusebox_lever", 'X', 150.f, EMove::Turn}, Drawer{"desk_drawer", 'Y', -.42f, EMove::Slide}, Dial{"safe_dial", 'Y', 360.f, EMove::Turn}, Sash{"skylight_sash", 'Y', -65.f};
	S.Leaf[0] = 1.f; S.Leaf[4] = .5f; S.SafeOpen = 1.f; S.DialAt = 25.f; for (Mover* M : {&Door, &Left, &Bolt, &Lever, &Drawer, &Dial, &Sash}) Swing(*M, S, 1.f / 60.f);
	Say("leaf_opens_its_own_way", Door.Now == -1.f && Left.Now == .5f); Say("bolts_begin", Bolt.Now < 0.f && Bolt.Now > -.02f, Bolt.Now); Say("lever_waits", Lever.Now == 0.f); Say("drawer_shut", Drawer.Now == 0.f); Say("dial_quarter", std::fabs(std::fabs(Dial.Now) - Pi / 2.f) < 1e-4f, Dial.Now);
	S.PowerBack = 0.f; S.Skylight = 1.f; for (int K = 0; K < 240; ++K) for (Mover* M : {&Bolt, &Lever, &Sash}) Swing(*M, S, 1.f / 60.f);
	Say("bolts_drawn", std::fabs(Bolt.Now + .05f) < 1e-5f, Bolt.Now); Say("lever_down", std::fabs(Lever.Now - 150.f / Deg) < 1e-3f, Lever.Now); Say("sash_open", std::fabs(Sash.Now + 65.f / Deg) < 1e-3f, Sash.Now);
	{ Mover Q = Sash; S.Skylight = 0.f; Swing(Q, S, 0.f, true); Say("new_night_at_once", Q.Now == 0.f); } { Mover Cash{"safe_rings", 'Z', 0.f, EMove::Loot}; Say("loot", !Taken(Cash, S)); S.Took[2] = 1.f; Say("loot_taken", Taken(Cash, S)); }
	{ Shutter Q; int N = 0; for (int K = 0; K < Shutter::Slats; ++K) N += Q.Slat(K) < Shutter::Box; Say("shutter_down", N == 23 && Q.Slat(0) < .11f && Q.Slat(22) > 2.29f, N); float T = 0.f; while (Q.Up < 1.f && T < 9.f) { Q.Step(true, .01f); T += .01f; } N = 0; for (int K = 0; K < Shutter::Slats; ++K) N += Q.Slat(K) < Shutter::Box; Say("shutter_up", std::fabs(T - 1.6f) < .03f && N <= 1, T); }

	// glass
	const Glass G{{-.5f, 0.f, .5f}, {.5f, .005f, 1.5f}}; Say("shot_through", Crossed(G, {0.f, -3.f, 1.f}, {.1f, 4.f, 1.2f})); Say("shot_beside", !Crossed(G, {.6f, -3.f, 1.f}, {.6f, 4.f, 1.f})); Say("shot_stops_before", !Crossed(G, {0.f, -3.f, 1.f}, {0.f, -.2f, 1.f})); Say("shot_grazes_edge", Crossed(G, {.55f, -3.f, 1.f}, {.55f, 4.f, 1.f})); Say("shot_along", !Crossed(G, {-2.f, .2f, 1.f}, {2.f, .2f, 1.f})); Say("near", std::fabs(Off(G, {0.f, 1.005f, 1.f}) - 1.f) < 1e-5f);

	// rain: how much, never under a roof, and only new when he has gone on
	std::vector<Rect> Dry{{-4.6f, -.4f, 4.6f, 11.6f}, {48.f, -100.f, 57.6f, 100.f}}; const std::vector<Lamp> Lamps{{-10.f, -5.f, 5.f, 9.f}}; int D0 = 0, D1 = 0, D2 = 0; { Rain R; R.Around(-20.f, -40.f, 0, Dry, Lamps); D0 = R.Drops(); R.Around(-20.f, -40.f, 1, Dry, Lamps); D1 = R.Drops(); R.Around(-20.f, -40.f, 2, Dry, Lamps); D2 = R.Drops(); }
	Say("drops_low", D0 > 2300 && D0 < 3000, D0); Say("drops_middle", D1 > 4800 && D1 < 5800, D1); Say("drops_high", D2 > 7200 && D2 < 8800, D2);
	// every point of a column that the shader lets shine, leaning as it stands in the map
	const auto Drops = [](const Rain& R, const std::vector<Rect>& Roofs, const Cabin& Car, auto Each) { for (const bool bFar : {false, true}) for (const Cell& C : bFar ? R.Far : R.Near) for (int S = 0; S < 3; ++S) for (int U = -4; U <= 4; ++U) for (int V = -6; V <= 6; ++V) {
		const float W = float(U) * .1875f * (bFar ? Rain::FarCell / Rain::NearCell : 1.f), A = C.Yaw + float(S) * Pi / 3.f, H = float(V) * (bFar ? 2.f : 1.f), Z = (bFar ? 8.f : 4.f) + H, X = C.X + W * std::cos(A) - H * .070f, Y = C.Y + W * std::sin(A) - H * .052f; if (Z > 0.f && Z < 3.5f && Rain::Falls(Roofs, Car, X, Y, Z)) Each(X, Y, Z); } };
	{ Rain R; bool bWet = false; int New = 0; float Hot = 0.f; for (int K = 0; K < 2000; ++K) { const float X = -12.f + float(K) * .01f, Y = -3.f + 5.f * std::sin(float(K) * .003f); const bool b = R.Around(X, Y, 1, Dry, Lamps); New += b; for (const auto* L : {&R.Near, &R.Far}) for (const Cell& C : *L) Hot = std::max(Hot, C.Warm); if (b) Drops(R, Dry, {}, [&](float DX, float DY, float) { bWet |= Under(Dry, DX, DY); }); }
		Say("dry_inside", !bWet); Say("columns_new_seldom", New < 60, New); Say("warm_near_a_lamp", Hot > .5f && Hot <= 1.f, Hot); const bool bStill = !R.Around(R.CX * Rain::NearCell, -3.f, 1, Dry, Lamps) || !R.Around(R.CX * Rain::NearCell, -3.f, 1, Dry, Lamps); Say("columns_stay", bStill);
		R.Around(4.f, -3.f, 1, Dry, Lamps); size_t Over = 0; for (const Cell& C : R.Near) Over += C.Y > .75f + .7f; Say("nothing_comes_through_the_roof", !Over, double(Over));
		Cabin Car{true, 0.f, -30.f, 1.f}; R.Around(0.f, -30.f, 1, Dry, Lamps); bool bIn = false; int Close = 0; Drops(R, Dry, Car, [&](float X, float Y, float Z) { bIn |= Z < 1.6f && Car.In(X, Y, 0.f); Close += Z < 1.6f && Car.In(X, Y, .5f); }); Say("dry_in_the_car", !bIn && Close > 20, Close); }
	{ // Bell and Son: on foot in the room, at the gate, and in a car on its way in. Rain right up to the wall outside, none within
		std::vector<Rect> Town{{-4.6f, -.4f, 4.6f, 11.6f}, {47.82f, -118.76f, 57.62f, 98.56f}, {9.f, -1.9f, 17.5f, 1.6f}, {20.9f, -1.3f, 32.5f, 4.7f}, {32.9f, -1.1f, 42.5f, 4.f}, {-85.84f, 17.22f, -73.99f, 31.02f}, {19.75f, -18.62f, 23.45f, -16.22f}, {64.49f, -31.58f, 68.19f, -29.18f}}; const Rect Room = Town[5]; // the roofs of nr_plan.dry
		Rain R; int Wet = 0, Left = 0, Wall = 0; for (float Y = 18.f; Y < 30.6f; Y += .7f) for (float X = Room.X0 - 5.f; X < Room.X1; X += .7f) for (const bool bCar : {false, true}) { if (!R.Around(X, Y, 1, Town, {}) && !bCar) continue; const Cabin Car{bCar, X, Y, Pi / 2.f}; Drops(R, Town, Car, [&](float DX, float DY, float) { Wet += DX > Room.X0 && DX < Room.X1 && DY > Room.Y0 && DY < Room.Y1; Left += DX < Room.X0; Wall += DX < Room.X0 && DX > Room.X0 - .3f && DY > Room.Y0 && DY < Room.Y1; }); }
		Say("no_rain_at_home", !Wet && Left > 1000, Wet); Say("rain_right_up_to_the_gate", Wall > 100, Wall); }
	{ std::vector<Splash> L(260); bool bIn = false; int On = 0, Edge = 0, N = 0; for (int T = 0; T < 300; ++T) for (int K = 0; K < 260; ++K) { Splash& P = L[size_t(K)]; Fall(P, K, float(T) / 60.f, 3.f, -4.f, Dry); if (!P.bOn) continue; ++On; bIn |= Under(Dry, P.X, P.Y); if (P.bNew) { ++N; Edge += Under(Dry, P.X, P.Y, .1f); } } Say("splashes_only_outside", !bIn && On > 300 * 150, On / 300.0); Say("drips_under_edges", Edge > N / 12, double(Edge) / N); }

	{ float V = 1.f, T = 0.f; while (V < 1.45f && T < 9.f) { V = HomeLamp(V, 1.8f, .016f); T += .016f; } const float Up = T; while (V > 1.f && T < 18.f) { V = HomeLamp(V, 3.f, .016f); T += .016f; } Say("lamp_at_his_place_comes_up", V == 1.f && Up > .4f && Up < 2.f, Up); }

	// lightning
	{ Storm Q; float T = 0.f, Last = -1.f, Most = 0.f, Least = 99.f, Peak = 0.f, First = 0.f; int N = 0; for (; T < 1200.f; T += 1.f / 60.f) { const int Was = Q.N; Peak = std::max(Peak, Q.Step(1.f / 60.f, true, true)); if (Q.N != Was) { if (Last > 0.f) { Most = std::max(Most, T - Last); Least = std::min(Least, T - Last); } else First = T; Last = T; ++N; } } Say("bolts_every_16_to_46_s", Least >= 15.9f && Most <= 47.2f && N > 25, N); Say("first_bolt", std::fabs(First - 14.f) < .1f, First); Say("bolt_bright", Peak > 1.4f && Peak <= 1.6f, Peak); }
	{ Storm Q; float P = 0.f; for (int K = 0; K < 9000; ++K) P = std::max(P, Q.Step(1.f / 60.f, true, false)); Say("no_flashes_when_he_wants_none", P == 0.f && Q.N > 2); Storm R; for (int K = 0; K < 9000; ++K) R.Step(1.f / 60.f, false, true); Say("no_bolt_without_rain", R.N == 0); }
	{ float Lo = 9.f; int Dim = 0; for (int K = 0; K < 60 * 300; ++K) { const float V = Current(float(K) / 60.f, true); Lo = std::min(Lo, V); Dim += V < .95f; } Say("neon_flickers", Lo >= .39f && Lo < .6f && Dim < 60 * 60, Lo); Say("neon_steady", Current(3.3f, false) == 1.f); }

	// the train
	{ const Rail R{52.72f, -148.54f, 128.34f, 7.37f, 1.88f}; int Seen = 0, Both = 0; float Far = 0.f; V3 Was; bool bWas = false; for (int K = 0; K < 148 * 30; ++K) { V3 P; float Yaw; const bool b = Train::Car(R, double(K) / 30.0, 0, P, Yaw); Seen += b; Both |= b ? P.X > R.X ? 1 : 2 : 0; if (b && bWas && std::fabs(P.X - Was.X) < .1f) Far = std::max(Far, std::fabs(P.Y - Was.Y)); Was = P; bWas = b; } Say("train_passes", Seen > 30 * 30 && Seen < 60 * 30, Seen / 30.0); Say("both_ways", Both == 3); Say("train_speed", std::fabs(Far * 30.f - 13.5f) < .1f, Far * 30.f);
		Train Q; Q.Step(5.f); Q.Comes(); float T = 0.f; V3 P; float Yaw; bool b = false; while (T < 40.f && !(b = Train::Car(R, Q.Clock(), 0, P, Yaw) && std::fabs(P.Y) < 30.f)) { Q.Step(1.f / 30.f); T += 1.f / 30.f; } Say("the_train_that_is_heard_is_seen", b && T < 12.f, T); V3 P1, P2; Train::Car(R, Q.Clock(), 0, P1, Yaw); Train::Car(R, Q.Clock(), 1, P2, Yaw); Say("cars_coupled", std::fabs(std::fabs(P1.Y - P2.Y) - 12.1f) < .01f); V3 N; Say("no_railway_no_train", !Train::Car(Rail{}, 3.0, 0, N, Yaw)); }
	{ float Top = 0.f, End = 0.f; for (int K = 0; K < 900; ++K) for (int I = 0; I < 9; ++I) { const Puff A = Steam({3.f, 4.f, -.1f}, I, float(K) / 60.f); Top = std::max(Top, A.P.Z); if (A.P.Z > 3.3f) End = std::max(End, A.Much); } Say("steam_rises", Top > 3.2f && Top < 3.5f && End < .02f, Top); }

	// cars
	{ float A = 0.f, B = 0.f; for (int K = 0; K < 600; ++K) { A = std::max(A, Beacon(float(K) / 60.f, 3, true)); B = std::max(B, Beacon(float(K) / 60.f, 3, false)); } Say("beacon", A > 2.9f && B < 1.3f, A); Smoke Q; for (int K = 0; K < 200; ++K) { Q.Add({0.f, 0.f, 1.f}, K % 2 == 0); Q.Step(.06f); } int N = 0; float H = 0.f; for (const SmokeOut& P : Q.All) if (P.Age < Smoke::Life) { ++N; H = std::max(H, P.P.Z); } Say("smoke", N >= 24 && N <= 26 && H > 1.8f && H < 2.6f, N); }

	// the test room
	{ Cone C; C.X = 10.f; nrg::CarPic A; A.X = 0.f; A.Yaw = -Pi / 2.f; A.Speed = 10.f; C.Step(.016f, &A); Say("cone_stands", C.Down == 0.f); A.X = 8.f; C.Step(.016f, &A); for (int K = 0; K < 200; ++K) C.Step(.016f, &A); Say("cone_flies_ahead", C.Down == 1.f && C.X > 12.f && C.X < 13.5f && std::fabs(C.Y) < .01f && !C.bMoves, C.X); A.X = 0.f; Cone N; N.X = 2.f; N.Y = 1.3f; N.Step(.016f, &A); Say("cone_beside", N.Down == 0.f); }
	{ Target Q; Q.Step(.016f, 1.f); Say("target_up", Q.Back() == 0.f); Q.Step(.016f, 0.f); Say("target_hit_once", Q.bHit); Q.Step(.016f, 0.f); Say("target_hit_no_more", !Q.bHit); for (int K = 0; K < 60; ++K) Q.Step(.016f, 0.f); Say("target_down", std::fabs(Q.Back() - 1.45f) < .001f, Q.Back()); for (int K = 0; K < 60; ++K) Q.Step(.016f, 1.f); Say("target_up_again", Q.Back() == 0.f); }
	{ const Slope R = Ramp(2.95f, 0.f, 2.38f, .14f); const float C = std::cos(R.Pitch), Sn = std::sin(R.Pitch); const V3 Hi{R.Mid.X + C * R.Long / 2.f - Sn * .07f, 0.f, R.Mid.Z + Sn * R.Long / 2.f + C * .07f}, Lo{R.Mid.X - C * R.Long / 2.f - Sn * .07f, 0.f, R.Mid.Z - Sn * R.Long / 2.f + C * .07f}; Say("ramp_top_meets_both_ends", std::fabs(Hi.X - 2.95f) < .001f && std::fabs(Hi.Z - 2.38f) < .001f && std::fabs(Lo.X + 2.95f) < .001f && std::fabs(Lo.Z) < .001f, Hi.Z); }

	Say("clock", std::fabs(MinuteHand(0.f) / Turn * 60.f - 39.6f) < .01f && std::fabs(HourHand(0.f) / Turn * 12.f - 11.66f) < .01f, MinuteHand(0.f)); { float M = 0.f; for (int K = 0; K < 600; ++K) M = std::max(M, std::fabs(BellAt(float(K) / 60.f))); Say("bell", std::fabs(M - .24f) < .001f, M); }
	{ std::vector<Close> L; for (int K = 0; K < 50; ++K) L.push_back({float((K * 37) % 50), K}); Nearest(L, 3); Say("nearest", L.size() == 3 && L[0].D == 0.f && L[2].D == 2.f); std::set<int> N; for (int K = 0; K < 1000; ++K) N.insert(int(Dice(K) * 10.f)); Say("dice", N.size() == 10 && *N.rbegin() == 9); }
	std::printf("TOWN PLAN %s\n", Bad ? "FAILED" : "OK"); return Bad != 0;
}
#endif
