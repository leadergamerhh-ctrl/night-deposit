// The player on foot among things that move: traffic, arriving cars, people. And taps that come while the other gun is still on its way up.
#include "NRJob.h"
#define YawOf YawOfDrive // both headers bring this helper
#include "NRDrive.h"
#undef YawOf
#include <cstdio>
#include <map>
#include <memory>
using namespace nr;
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
constexpr float Dt = 1.f / 60.f;

// The town without a job, put together as the browser does it.
struct Town {
	std::unique_ptr<Job> J; std::unique_ptr<Drive> D; JobInput In;
	explicit Town(uint32_t Seed) { JobSetup S; S.Seed = Seed; S.OpenFor = 0.f; J = std::make_unique<Job>(S); D = std::make_unique<Drive>(J->W, Seed + 7, EHardness::Normal); D->bDispatch = false; J->bFree = true; J->Civs.clear(); }
	void Put(Pt P, float Yaw) { Hero& M = J->Me; M.At = M.Last = J->W.Nearest(P); M.Z = J->W.Floor(M.At, 0.f); M.V = {}; In = {}; In.Yaw = M.Yaw = Yaw; }
	void Step(float Y, uint32_t B = 0) { In.MoveY = Y; In.Buttons = B; Hero& M = J->Me; J->Input(In); J->OnFoot(Dt); D->SetFoot(M.At, Heading(M.Yaw), M.Speed, false, false); D->Tick(Dt); J->Cues.clear(); D->Cues.clear(); }
	float Car() const { float G = 9.f; for (const Auto& C : D->Cars) if (!C.bGhost && C.At.Dist(J->Me.At) < 6.f) G = std::min(G, Drive::Gap(C, J->Me.At)); return G; } // from his middle to the nearest car body, 0 inside
	float Man() const { float G = 9.f; for (const Walker& P : D->People) if (P.bUsed && P.Want != EWant::Down) G = std::min(G, P.At.Dist(J->Me.At)); return G; }
};

static void Traffic() { // he runs at the nearest car that drives, again and again
	int Met = 0, In = 0, Moving = 0; float Least = 9.f, Jump = 0.f; for (uint32_t Seed = 1; Seed <= 6; ++Seed) {
		Town W(Seed); W.Put(Seed & 1 ? Pt{20.f, -8.f} : Pt{-40.f, -11.f}, 0.f); Pt Old = W.J->Me.At;
		for (int K = 0; K < 60 * 60; ++K) {
			const Hero& M = W.J->Me; const Auto* Best = nullptr; for (const Auto& C : W.D->Cars) if (!C.bGhost && C.Stand < 0 && (!Best || C.At.Dist(M.At) < Best->At.Dist(M.At))) Best = &C;
			if (K % 900 == 0 && Best) { W.Put(Best->At + Ahead(Best->Yaw) * 9.f, 0.f); Old = M.At; } if (Best) W.In.Yaw = YawOf(Best->At - M.At); W.Step(1.f, K / 300 % 2 ? uint32_t(BtnSprint) : 0u);
			const float G = W.Car(); const bool bOver = M.Climb > 0.f; if (K % 900 > 20 && !bOver) Least = std::min(Least, G); Met += G < 0.35f; In += G < 0.12f && K % 900 > 20 && !bOver; /* bOver: he vaults over a bonnet, a metre above it */ if (Best && G < 0.35f) Moving += Len(Best->V) > 0.5f; Jump = std::max(Jump, Old.Dist(M.At)); Old = M.At; }
	} std::printf("running at traffic: %d pictures against a car, %d of them moving, nearest %.2f m from his middle, inside %d, longest step %.2f m\n", Met, Moving, double(Least), In, double(Jump));
	T(Met > 1000); T(Moving > 50); T(In == 0); T(Jump < 0.27f);
}
static void Crossing() { // he runs over the roads without looking
	int In = 0, Near = 0; float Jump = 0.f; for (uint32_t Seed = 1; Seed <= 4; ++Seed) for (float X : {-60.f, -8.f, 30.f, 80.f}) {
		Town W(Seed * 3); W.Put({X, -3.f}, 3.14159f); for (int K = 0; K < 60 * 8; ++K) W.Step(0.f); Pt Old = W.J->Me.At;
		for (int Lap = 0; Lap < 8; ++Lap) { W.In.Yaw = Lap % 2 ? 0.f : 3.14159f; for (int K = 0; K < 150; ++K) { W.Step(1.f, BtnSprint); const float G = W.Car(); In += G < 0.12f; Near += G < 0.6f; Jump = std::max(Jump, Old.Dist(W.J->Me.At)); Old = W.J->Me.At; } }
	} std::printf("crossing the street: %d pictures beside a car, inside %d, longest step %.2f m\n", Near, In, double(Jump)); T(In == 0); T(Jump < 0.27f);
}
static void Arrivals() { // police cars and the getaway car come to a place where he stands
	for (const Pt P : {Pt{-12.5f, -8.2f}, Pt{-20.f, -8.2f}, Pt{15.5f, -11.8f}, Pt{24.f, -11.4f}, Pt{4.9f, 14.8f}, Pt{0.4f, -8.f}}) {
		JobSetup S; S.Seed = 5; S.OpenFor = 0.f; auto J = std::make_unique<Job>(S); J->GoLoud(1); J->Me.bMasked = true; Pt Old; float Least = 9.f, Jump = 0.f; int Cars = 0; bool bSeen = false;
		for (int K = 0; K < 60 * 75; ++K) { J->Me.Health = 100.f; J->Me.bDown = false; if (K == 0) { J->Me.At = J->Me.Last = J->W.Nearest(P); Old = J->Me.At; if (P.Y > 0.f || P.X == 0.4f) { J->bCarInAlley = P.Y > 0.f; J->Car = ECarState::Coming; J->CarIn = 20.f; J->CarAt = P.Y > 0.f ? jobmap::CarAlley : jobmap::CarStreet; J->CarYaw = 1.5708f; } } J->Input({}); J->Tick(Dt); J->Cues.clear();
			const Pt A = J->Me.At; Jump = std::max(Jump, Old.Dist(A)); Old = A; const auto See = [&](Pt C, float Yaw) { const Pt D = A - C, F = Heading(Yaw); const float X = std::fabs(D.X * F.X + D.Y * F.Y) - 2.66f, Y = std::fabs(D.Y * F.X - D.X * F.Y) - 0.96f, G = std::hypot(std::max(0.f, X), std::max(0.f, Y)); if (K > 60) Least = std::min(Least, G); bSeen |= G < 3.f; };
			for (const ParkedBox& B : J->Boxes) See(B.Now(), B.Turn()); J->EachThing([&](int, EThing What, Pt C, float, float Yaw, float) { if (What == EThing::GetawayCar) See(C, Yaw); }); }
		for (const ParkedBox& B : J->Boxes) Cars += B.Slot >= 0; std::printf("a car comes to %.1f %.1f: nearest %.2f m, longest step %.2f m, %d police cars stand\n", double(P.X), double(P.Y), double(Least), double(Jump), Cars); T(bSeen); T(Least > 0.12f); T(Jump < 0.27f); T(Cars == 2);
	}
}
static void BackDoor() { // shots in the shop for two minutes: the job has its own police, so nobody of the streets may come and stand before the way out
	float Near = 99.f; int Hunts = 0; for (uint32_t Seed = 1; Seed <= 8; ++Seed) { JobSetup S; S.Seed = Seed * 5; S.OpenFor = 0.f; Job J(S); Drive D(J.W, S.Seed + 7, EHardness::Easy); D.bDispatch = false; for (int K = 0; K < 60 * 120; ++K) { D.SetFoot({2.6f, 9.f}, {0.f, 1.f}, 0.f, true, true); if (K % 24 == 0) D.Gunshot({2.6f, 9.f}, K % 48 == 0); D.Tick(Dt); D.Cues.clear(); } for (const Auto& C : D.Cars) if (!C.bGhost && C.Stand < 0) { Near = std::min(Near, Drive::Gap(C, {2.7f, 12.3f})); Hunts += C.By == EDriver::Police; } for (const Walker& Q : D.People) if (Q.bUsed && Q.Police()) { Hunts += Q.Want == EWant::Hunt || Q.Want == EWant::Aim; Near = std::min(Near, Q.At.Dist({2.7f, 12.3f})); } }
	std::printf("two minutes of shots, eight times: %d patrol cars and patrolmen of the streets join in, nearest to the back door %.1f m\n", Hunts, double(Near)); T(Hunts == 0); T(Near > 3.f);
}
static void People() { // he walks at passers-by, and they walk at him
	float Least = 9.f; int Met = 0; for (uint32_t Seed = 1; Seed <= 4; ++Seed) { Town W(Seed); W.Put({10.f, -2.2f}, 0.f); for (int K = 0; K < 60 * 50; ++K) { const Pt A = W.J->Me.At; const Walker* Best = nullptr; for (const Walker& P : W.D->People) if (P.bUsed && P.Want != EWant::Down && (!Best || P.At.Dist(A) < Best->At.Dist(A))) Best = &P; if (Best) W.In.Yaw = YawOf(Best->At - A); W.Step(K / 600 % 2 ? 0.f : 1.f); if (K > 60) { Least = std::min(Least, W.Man()); Met += W.Man() < 0.6f; } } }
	std::printf("walking at people: %d pictures close to one, nearest %.2f m between the middles\n", Met, double(Least)); T(Met > 200); T(Least > 0.33f);
	JobSetup S; S.Seed = 3; S.OpenFor = 0.f; Job J(S); J.Me.bMasked = false; J.W.bBackOpen = true; Guard& G = J.H.Guards[0]; J.Me.At = J.Me.Last = J.W.Nearest({2.2f, 3.f}); float Close = 9.f; int Touch = 0;
	for (int K = 0; K < 60 * 40; ++K) { JobInput In; In.Yaw = YawOf(G.At - J.Me.At); In.MoveY = 1.f; J.Input(In); J.Tick(Dt); J.Cues.clear(); if (J.H.Guards.empty() || !G.Up() || J.Me.bDown) break; Close = std::min(Close, G.At.Dist(J.Me.At)); Touch += G.At.Dist(J.Me.At) < 0.6f; } std::printf("walking at the watchman: nearest %.2f m, %d pictures close\n", double(Close), Touch); T(Touch > 20); T(Close > 0.33f);
}
static void Friends() { // one of the crew stands in the doorway and does not move: he may hold the player up for a moment, never shut him in
	for (const Pt P : {Pt{2.7f, 11.25f}, Pt{0.f, -5.f}}) { JobSetup S; S.Seed = 3; S.OpenFor = 0.f; Job J(S); J.GoLoud(1); J.W.bBackOpen = true; J.Me.At = J.Me.Last = P - Pt{0.f, 1.6f}; float T_ = 0.f; bool bHeld = false; JobInput In; In.MoveY = 1.f;
		for (; T_ < 6.f && J.Me.At.Y < P.Y + 0.9f; T_ += Dt) { J.Me.Health = 100.f; for (Mate& M : J.Crew) M.At = M.Last = &M == &J.Crew[0] ? P : Pt{-3.f, 9.f}; J.Input(In); J.Tick(Dt); J.Cues.clear(); bHeld |= J.Me.Speed < 0.5f && T_ > 0.3f; } std::printf("past a friend in the way: %.1f s%s\n", double(T_), bHeld ? ", held up" : ""); T(T_ < 2.5f); T(bHeld); }
}
static void Taps() { // Q, and a moment later a tap on the trigger or on R
	int Lost = 0, LostR = 0, Early = 0; for (int Tricks : {0, int(QuickHands)}) for (int Slot = 0; Slot < 2; ++Slot) for (int K = 1; K < 45; K += 2) for (int R = 0; R < 2; ++R) {
		JobSetup S; S.bGray = true; S.Tricks = uint32_t(Tricks); Job J(S); J.OpenRoom(); JobInput In; const auto Go = [&](int N, uint32_t B) { for (int I = 0; I < N; ++I) { In.Buttons = B; J.Input(In); J.OnFoot(Dt); } }; Go(5, 0); if (Slot) { J.SwitchGun(-1); Go(60, 0); }
		J.Me.Mag[0] = J.Me.Mag[1] = 2; J.Cues.clear(); J.SwitchGun(-1); Go(K, 0); Go(2, R ? BtnReload : BtnFire); int Wait = 0; const auto Did = [&] { for (const JobCue& C : J.Cues) if (C.What == (R ? EJobCue::Reload : EJobCue::Shot)) return true; return false; }; if (J.Me.Switch > 0.f) Early += Did(); while (!Did() && Wait < 60) Go(1, 0), ++Wait; (R ? LostR : Lost) += !Did(); }
	std::printf("taps while the other gun comes up: %d shots and %d reloads lost\n", Lost, LostR); T(Lost == 0); T(LostR == 0); T(Early == 0);
	int Over[2] = {0, 0}, Tries = 0; for (int K = 1; K < 22; ++K) for (int R = 0; R < 2; ++R) { // and while he climbs over a wall
		JobSetup S; S.bGray = true; Job J(S); J.OpenRoom(); J.Me.At = J.Me.Last = Pt{56.2f, 46.4f}; J.Me.Mag[0] = J.Me.Mag[1] = 2; JobInput In; const auto Go = [&](uint32_t B) { In.MoveY = 1.f; In.Buttons = BtnSprint | B; J.Input(In); J.OnFoot(Dt); }; int N = 0; while (J.Me.Climb <= 0.f && ++N < 200) Go(0); for (int I = 1; I < K; ++I) Go(0); if (J.Me.Climb <= 0.f) continue;
		++Tries; J.Cues.clear(); Go(R ? BtnReload : BtnFire); bool bDid = false; for (N = 0; N < 70 && !bDid; ++N) { Go(0); for (const JobCue& C : J.Cues) bDid |= C.What == (R ? EJobCue::Reload : EJobCue::Shot); } Over[R] += !bDid; }
	std::printf("taps in a climb: %d of %d lost on the trigger, %d on R\n", Over[0], Tries, Over[1]); T(Tries > 30); T(Over[0] == 0); T(Over[1] == 0);
	JobSetup S; S.bGray = true; Job J(S); J.OpenRoom(); JobInput In; int Shots = 0; const auto Go = [&](int N, uint32_t B) { for (int I = 0; I < N; ++I) { In.Buttons = B; J.Input(In); J.OnFoot(Dt); } for (const JobCue& C : J.Cues) Shots += C.What == EJobCue::Shot; J.Cues.clear(); }; Go(5, 0); J.SwitchGun(-1); Go(3, BtnFire); Go(60, 0); T(Shots == 1); // one tap, one shot
	J.SwitchGun(-1); Go(3, BtnFire); J.Me.Switch = 0.f; J.SwitchGun(-1); Shots = 0; Go(60, 0); T(Shots == 0); // the tap was meant for the gun he has put away
}
static void Shells() { // the pump gun: a tap on the trigger at any moment after R ends the loading, fires once and leaves the gun ready
	int Tries = 0, Lost = 0, Twice = 0, Again = 0; float Late = 0.f; for (int Left : {0, 1, 3}) for (int Hold : {1, 3, 12, 200}) for (int K = 1; K < 60; K += 2) for (int Fresh = 0; Fresh < 2; ++Fresh) { // Hold: how long R stays down. Fresh: the last shot was just before R
		JobSetup S; S.bGray = true; S.Gun = EGun::Harbor; Job J(S); J.OpenRoom(); JobInput In; int Shots = 0; const auto Go = [&](uint32_t B) { In.Buttons = B; J.Input(In); J.OnFoot(Dt); Shots += J.Result.Shots; J.Result.Shots = 0; J.Cues.clear(); }; for (int I = 0; I < 5; ++I) Go(0);
		if (Fresh) { J.Me.Mag[0] = Left + 1; Go(BtnFire); if (Shots != 1) { T(false); continue; } Shots = 0; } else J.Me.Mag[0] = Left;
		int N = 0; const auto R = [&] { return N++ < Hold ? uint32_t(BtnReload) : 0u; }; for (int I = 0; I < K; ++I) Go(R()); if (J.Me.ReloadLeft <= 0.f) continue;
		++Tries; int Wait = 0; for (int I = 0; I < 3; ++I, Wait += !Shots) Go(R() | BtnFire); while (!Shots && Wait < 90) Go(R()), ++Wait; Lost += !Shots; if (Left || K > 40) Late = std::max(Late, float(Wait) * Dt); for (int I = 0; I < 90; ++I) { Go(R()); Again += J.Me.ReloadLeft > 0.f; } Twice += Shots > 1; }
	std::printf("a tap on the pump gun while shells go in: %d tries, %d lost, %d fired twice, %d ticks of loading afterwards, the shot at most %.2f s later\n", Tries, Lost, Twice, Again, double(Late)); T(Tries > 500); T(Lost == 0); T(Twice == 0); T(Again == 0); T(Late < 0.95f);
	JobSetup S; S.bGray = true; S.Gun = EGun::Harbor; Job J(S); J.OpenRoom(); JobInput In; J.Me.Mag[0] = 0; for (int K = 0; K < 300; ++K) { In.Buttons = K > 5 && K < 9 ? BtnFire : 0u; J.Input(In); J.OnFoot(Dt); J.Cues.clear(); } T(J.Result.Shots == 0); T(J.Me.Mag[0] == 6); // the click on the empty gun loads it, it does not fire later
}
static void Slides() { // a slide beside and into plain walls: only a low roof brings the head down faster
	float Open = 0.f, Wall = 0.f; const auto Fall = [&](Pt P, float Yaw) { JobSetup S; S.bGray = true; Job J(S); J.OpenRoom(); J.Me.At = J.Me.Last = P; JobInput In; In.Yaw = Yaw; float Most = 0.f; bool bSlid = false; for (int K = 0; K < 120; ++K) { In.MoveY = 1.f; In.Buttons = BtnSprint | (K >= 55 && K < 70 ? BtnCrouch : 0u); const float Was = J.Me.EyeH; J.Input(In); J.OnFoot(Dt); J.Cues.clear(); bSlid |= J.Me.Slide > 0.f; if (J.Me.Climb == 0.f) Most = std::max(Most, Was - J.Me.EyeH); } T(bSlid); return Most; };
	Open = Fall({38.2f, 25.f}, 0.f); for (float D : {5.2f, 5.6f, 6.f, 6.4f, 7.f}) for (float A : {0.f, 0.3f, 0.8f, -0.5f}) Wall = std::max(Wall, Fall(Pt{40.f, 60.f} - Heading(A) * D, A)); std::printf("the eye in a slide falls %.0f mm in a picture in the open, %.0f mm near a wall\n", double(Open * 1000.f), double(Wall * 1000.f)); T(Wall < Open + 0.01f);
}
static void Fronts() { // what sticks out of the houses on the far side of the outer streets
	Room Shop{Heist(1, EHardness::Easy, {}).Map}; World W(Shop); for (const Pt P : {Pt{69.42f, 67.84f}, Pt{-105.66f, 28.4f}, Pt{-105.76f, 33.09f}}) { const Pt In = P.Y > 60.f ? Pt{P.X, 65.8f} : Pt{-103.6f, P.Y}; T(!W.Free(P)); T(W.Free(In)); const Pt End = W.Walk(In, P - In, 0.f, 1.78f); T(End.Dist(P) > 0.3f); T(W.Gap(End, 1.6f) > 0.2f); }
	W.bShutterOpen = true; T(!W.Free({1.17f, -0.62f})); T(!W.Free({-2.f, -0.8f})); T(W.Free({1.17f, -0.93f})); for (float X = 1.9f; X < 2.45f; X += 0.1f) T(W.Walk({X, -1.4f}, {0.f, 2.4f}, 0.f, 1.78f).Y > 0.6f); // the show window of the shop, and the way in beside it
}
static void Pockets() { // places one can only climb into, as among the armchairs of the hotel: with run held against something low he comes out again, by the player's own rules
	JobSetup S; S.OpenFor = 0.f; Job J(S); J.bFree = true; J.Civs.clear(); World& W = J.W; int N = 0, Shut = 0, Most = 0; Pt Was{1e3f, 1e3f}; uint32_t R = 7;
	for (float Y = district::MinY + 0.1f; Y < district::MaxY; Y += 0.2f) for (float X = district::MinX + 0.1f; X < district::MaxX; X += 0.2f) { const Pt P{X, Y}; if (!W.Free(P) || W.Inside(P) || W.Linked(P) || P.Dist(Was) < 0.7f) continue; Was = P; ++N;
		Hero& M = J.Me; M.At = M.Last = P; M.Z = W.Floor(P, 0.f); M.V = {}; int Tries = 0; bool bOut = false; for (; Tries < 80 && !bOut; ++Tries) { R = R * 1664525u + 1013904223u; JobInput I; I.Yaw = float(R >> 16) / 65536.f * 6.2832f; for (int K = 0; K < 60 && !bOut; ++K) { I.MoveY = 1.f; I.Buttons = BtnSprint; J.Input(I); J.OnFoot(Dt); J.Cues.clear(); bOut = M.Climb <= 0.f && W.Linked(M.At); } }
		Most = std::max(Most, Tries); if (!bOut) { ++Shut; std::printf("  no way out at %.1f %.1f\n", double(X), double(Y)); } }
	std::printf("%d places in pockets, %d without a way out, at most %d tries\n", N, Shut, Most); T(N > 0); T(Shut == 0);
}
// Every car has one place in one list. Whatever the job shows, the streets know, and the other way round.
static float Apart(const Auto& C, Pt At, float Yaw) { float G = 9.f; for (float K = -2.2f; K < 2.3f; K += 1.1f) G = std::min(G, Drive::Gap(C, At + Ahead(Yaw) * K)); return G; }
static void OneTown() {
	int In = 0, Lost = 0, Ghosts = 0, Touch = 0, Moving = 0; float Least = 9.f, Out = 0.f, Jump = 0.f; for (uint32_t Seed = 1; Seed <= 5; ++Seed) {
		JobSetup S; S.Seed = Seed; S.OpenFor = 0.f; Job J(S); Drive D(J.W, Seed + 7, EHardness::Normal); D.bDispatch = false; JobInput I; Hero& M = J.Me; M.bMasked = true; M.At = M.Last = J.W.Nearest({4.9f, 12.7f}); for (int K = 0; K < 60; ++K) { J.Tick(Dt); D.Tick(Dt); } J.GoLoud(1); std::map<int, Pt> Was;
		for (int K = 0; K < 60 * 120; ++K) { M.Health = 100.f; M.bDown = false; std::vector<std::pair<Pt, float>> Shown; const float Late = float(K) / 60.f;
			J.EachThing([&](int Id, EThing What, Pt C, float, float Yaw, float) { if (What != EThing::GetawayCar && What != EThing::SquadCar) return; Shown.push_back({C, Yaw}); if (Was.count(Id)) Jump = std::max(Jump, Was[Id].Dist(C)); Was[Id] = C; if (Id == 598) { Out = std::max(Out, C.Dist(jobmap::CarAlley)); I.Yaw = YawOf(C - M.At); } }); if (Late < 8.f && Shown.empty()) I.Yaw = YawOf(jobmap::CarAlley - M.At); I.MoveY = Late < 8.f ? 1.f : 0.f;
			if (K == 60 * 9) M.At = M.Last = J.W.Nearest({-3.3f, 9.2f}); J.Input(I); J.Tick(Dt); D.SetFoot(M.At, Heading(M.Yaw), M.Speed, true, true); D.Tick(Dt); J.Cues.clear(); D.Cues.clear();
			for (const auto& [C, Yaw] : Shown) { const Pt R = M.At - C, F = Heading(Yaw); const float G = std::hypot(std::max(0.f, std::fabs(R.X * F.X + R.Y * F.Y) - 2.66f), std::max(0.f, std::fabs(R.Y * F.X - R.X * F.Y) - 0.96f)); Least = std::min(Least, G); Touch += G < 0.5f; Moving += Len(D.Cars[0].V) > 0.f; for (const Auto& O : D.Cars) if (!O.bGhost && !O.bGuest && O.At.Dist(C) < 7.f && Apart(O, C, Yaw) < -0.05f) ++In; }
			if (K % 20 == 0) for (const auto& Q : J.W.Cars()) if (Q.bHere && Q.Who == 0 && Q.Model != 4) { int N = 0; for (const auto& [C, Yaw] : Shown) N += C.Dist(Q.At) < 0.2f; Ghosts += N != 1; N = 0; for (const Auto& O : D.Cars) N += !O.bGhost && O.bGuest && O.At.Dist(Q.At) < 0.2f; Lost += N != 1; } }
	} std::printf("the job's cars in the traffic: %d pictures of one car in another, %d not seen, %d unknown to the streets; the car leaves by %.0f m, nearest to his middle %.2f m, %d pictures close, longest step %.2f m\n", In, Ghosts, Lost, double(Out), double(Least), Touch, double(Jump)); T(In == 0); T(Ghosts == 0); T(Lost == 0); T(Out > 20.f); T(Least > 0.12f); T(Touch > 100); T(Jump < 0.5f);
	Town W(4); int Things = 0; W.J->EachThing([&](int, EThing What, Pt, float, float, float) { Things += What == EThing::GetawayCar; }); T(Things == 1); W.J->HandOver(); W.Step(0.f); Things = 0; W.J->EachThing([&](int, EThing What, Pt, float, float, float) { Things += What == EThing::GetawayCar; }); T(Things == 0); // a walk without a job: now it is a car like any other
	W.Put({4.9f, 13.2f}, 0.f); W.Step(0.f); const int C = W.D->CarNear(W.J->Me.At); T(C >= 0); if (C < 0) return; T(!W.D->Cars[size_t(C)].bGuest); float Buf[Drive::CarFields * Drive::MostCars]; const int N = W.D->PutCars(Buf, Drive::MostCars); bool bPut = false; for (int K = 0; K < N; ++K) bPut |= std::hypot(Buf[K * Drive::CarFields + 3] - 4.9f, Buf[K * Drive::CarFields + 4] - 14.8f) < 0.2f; T(bPut);
}
static void Standers() { // a walk without a job: the people who only stand there are solid too
	float Least = 9.f; int Met = 0; Town W(3); W.J->HandOver(); std::vector<Pt> L; for (const Mate& M : W.J->Crew) L.push_back(M.At); for (const Guard& G : W.J->H.Guards) L.push_back(G.At);
	for (const Pt P : L) for (float A : {0.f, 1.57f, 3.14f, 4.71f}) { const Pt From = P + Heading(A) * 1.6f; bool bTaken = !W.J->W.Free(From); W.J->EachBody([&](const Body& B) { bTaken |= B.At.Dist(From) < 0.7f; }); if (bTaken) continue; W.Put(From, 0.f); W.In.Yaw = YawOf(P - From); for (int K = 0; K < 90; ++K) { W.Step(1.f); float D = 9.f; W.J->EachBody([&](const Body& B) { D = std::min(D, B.At.Dist(W.J->Me.At)); }); Least = std::min(Least, D); Met += D < 0.7f; } } std::printf("walking at people who stand: %d pictures close, nearest %.2f m\n", Met, double(Least)); T(Met > 200); T(Least > 0.33f);
}
static void BackAgain() { // Q in the middle of a change turns the change round
	int Dead = 0; float Most = 0.f; for (int Tricks : {0, int(QuickHands)}) for (int K = 0; K < 40; ++K) { JobSetup S; S.bGray = true; S.Tricks = uint32_t(Tricks); Job J(S); J.OpenRoom(); const auto Go = [&](int N) { for (int I = 0; I < N; ++I) { J.Input({}); J.OnFoot(Dt); } }; Go(5); T(J.SwitchGun(-1)); Go(K); J.Cues.clear(); const bool b = J.SwitchGun(-1); bool bSaid = false; for (const JobCue& C : J.Cues) bSaid |= C.What == EJobCue::GunSwitch; Dead += !b || !bSaid || J.Me.Slot != 0; int N = 0; while (J.Me.Switch > 0.f && N < 90) Go(1), ++N; Most = std::max(Most, float(N) / 60.f); }
	std::printf("Q again during a change: %d of 80 not heard, the first gun is ready after at most %.2f s\n", Dead, double(Most)); T(Dead == 0); T(Most < 0.58f);
}
static void LetGo() { // arrested while he only walks about: the town goes on, and he can go on
	Town W(2); W.J->HandOver(); W.Put({10.f, -2.2f}, 0.f); for (int K = 0; K < 60; ++K) W.Step(0.f); Drive& D = *W.D; D.Heat = 2; D.Getaway = EGetaway::Arrested; const auto Way = [&](float Sec) { std::vector<Pt> Old; for (const Auto& C : D.Cars) Old.push_back(C.At); for (float T_ = 0.f; T_ < Sec; T_ += Dt) W.Step(0.f); int N = 0; for (size_t K = 0; K < Old.size(); ++K) N += !D.Cars[K].bGhost && D.Cars[K].Stand < 0 && Old[K].Dist(D.Cars[K].At) > 0.5f; return N; };
	const int During = Way(3.f); T(During > 2); T(D.Enter(9.f) == 0.f); W.Put(D.Hideout + Pt{0.f, -3.f}, 0.f); D.SetFoot(W.J->Me.At, {1.f, 0.f}, 0.f, false, false); D.Release(); T(D.Getaway == EGetaway::None); T(D.Heat == 0); const int After = Way(3.f); T(After > 2); W.Put({4.9f, 13.2f}, 0.f); W.Step(0.f); for (int K = 0; K < 200 && D.Mine < 0; ++K) { W.Step(0.f, BtnUse); D.Enter(Dt); } T(D.Mine >= 0); if (D.Mine < 0) return; D.Wheel.Throttle = 1.f; for (int K = 0; K < 90; ++K) D.Tick(Dt); T(D.Cars[size_t(D.Mine)].Speed() > 2.f); std::printf("arrested in a walk: %d cars drive on meanwhile, %d afterwards, his own car %.1f m/s\n", During, After, double(D.Cars[size_t(D.Mine)].Speed()));
}
// What stands open in the shop is there: the fuse box, the safe, the hole of the cellar grate. It never passes through him, opens fully in front of him, and never holds him.
static void Openings() {
	const auto Off = [](const Job& J, int K, Pt P) { return K < Hangs ? Room::Beside(K, J.H.Map.Ajar[size_t(K)], P) : std::hypot(std::max(0.f, std::fabs(P.X - Room::GrateAt.X) - Room::GrateX), std::max(0.f, std::fabs(P.Y - Room::GrateAt.Y) - Room::GrateY)); };
	const auto Set = [](Job& J, int K, bool b) { if (K == 6) J.H.Map.Power[1] = J.H.Map.Power[2] = !b; else if (K == 7) J.H.bSafeOpened = b; else J.H.WayOpened[2] = b; };
	const Pt Stand[] = {ToPt(pawnshop::FuseStand), ToPt(pawnshop::SafeStand), {-2.95f, 0.62f}}; int In = 0, Late = 0, Held = 0, Met = 0; float Least = 9.f, Rest = 9.f, Jump = 0.f; const auto Still = [&](const Job& J, int K) { return K == 8 || J.H.Map.Ajar[size_t(K)] > Hinges[K].Far - 0.02f; };
	for (int K = 6; K < 9; ++K) {
		for (float X = -0.4f; X < 0.5f; X += 0.2f) for (float Y = -0.3f; Y < 0.4f; Y += 0.2f) { Town W(3); W.J->H.Map.Lever = 0; W.Put(Stand[K - 6] + Pt{X, Y}, 0.f); W.Step(0.f); if (K == 8 && Off(*W.J, K, W.J->Me.At) < 0.22f) continue; Set(*W.J, K, true); Pt Old = W.J->Me.At; float Near = 9.f; for (int N = 0; N < 150; ++N) { W.Step(0.f); Near = std::min(Near, Off(*W.J, K, W.J->Me.At)); Jump = std::max(Jump, Old.Dist(W.J->Me.At)); Old = W.J->Me.At; } In += Near < 0.12f; Least = std::min(Least, Near); if (K < 8) Late += W.J->H.Map.Ajar[size_t(K)] < Hinges[K].Far - 0.02f; T(W.J->W.Fits(W.J->Me.At, 0.f, 1.78f)); }
		for (uint32_t Seed = 1; Seed <= 5; ++Seed) { // wild feet round it, and the fuse box also shuts
			Town W(Seed); W.J->H.Map.Lever = 0; W.Put(Stand[K - 6], 0.f); W.Step(0.f); Set(*W.J, K, true); Dice R(Seed * 17u); float X = 0.f, Y = 0.f, Yaw = 0.f, Left = 0.f; Pt Old = W.J->Me.At, Mark = Old; float Near = 9.f; bool bOpen = true, Was = false;
			for (int N = 0; N < 60 * 40; ++N) { if ((Left -= Dt) < 0.f) { Left = R.In(0.1f, 0.8f); X = R.In(-1.f, 1.f); Y = R.In(-0.3f, 1.3f); Yaw = R.In(-4.f, 4.f); if (N % 5 == 0) W.In.Yaw = YawOf(Stand[K - 6] + Pt{R.In(-0.8f, 0.8f), R.In(-0.6f, 0.8f)} - W.J->Me.At); if (K == 6 && R.Unit() < 0.15f) Set(*W.J, K, bOpen = !bOpen); } if (N % 400 == 399) { Held += Mark.Dist(W.J->Me.At) < 0.02f && Old.Dist(Mark) < 0.02f; W.Put(Stand[K - 6] + Pt{0.f, K == 8 ? 0.9f : -0.7f}, 0.f); Old = Mark = W.J->Me.At; }
				W.In.Yaw += Yaw * Dt; W.In.MoveX = X; W.Step(Y, R.Unit() < 0.3f ? uint32_t(BtnSprint) : 0u); const float G = Off(*W.J, K, W.J->Me.At); if (K == 8 || W.J->H.Map.Ajar[size_t(K)] > 0.f) { Near = std::min(Near, G); Met += G < 0.3f; if (Still(*W.J, K) && Was) Rest = std::min(Rest, G); Was = Still(*W.J, K); } Jump = std::max(Jump, Old.Dist(W.J->Me.At)); Old = W.J->Me.At; }
			In += Near < 0.12f; Least = std::min(Least, Near); }
		Town W(1); W.J->H.Map.Lever = 0; W.Step(0.f); Set(*W.J, K, true); for (int N = 0; N < 150; ++N) W.Step(0.f); const Pt To = K == 8 ? Pt{-3.9f, 2.2f} : K == 7 ? Pt{-3.9f, 9.0f} : Pt{3.8f, 10.5f}; Pt At = Stand[K - 6]; float Near = 9.f; for (const Pt& P : W.J->W.Path(At, To)) { for (float Q = 0.f; Q < 1.f; Q += 0.05f) Near = std::min(Near, Off(*W.J, K, At + (P - At) * Q)); At = P; } T(At.Dist(W.J->W.Nearest(To)) < 0.1f); if (Near < 0.17f) std::printf("  the walk past %d comes to %.2f m\n", K, double(Near)); T(Near > 0.17f); } // the others walk round it
	std::printf("round what stands open in the shop: %d pictures close, nearest %.2f m while it swings and %.2f m when it stands, %d times inside, %d not fully open, %d times held, longest step %.2f m\n", Met, double(Least), double(Rest), In, Late, Held, double(Jump)); T(Met > 500); T(In == 0); T(Rest > 0.17f); T(Late == 0); T(Held == 0); T(Jump < 0.27f);
	Town W(1); W.J->H.bSafeOpened = true; for (int N = 0; N < 150; ++N) W.Step(0.f); const World& Q = W.J->W; T(Q.Ajar({-2.4f, 9.5f}, 1.2f, {-4.15f, 9.5f}, 1.2f) < 0.9f); T(Q.Ajar({-2.4f, 9.5f}, 1.6f, {-4.15f, 9.5f}, 1.6f) > 1.f); T(Q.Ajar({-2.4f, 8.5f}, 1.2f, {-4.15f, 8.5f}, 1.2f) > 1.f); // its door stops a shot, the air above it does not
}
static void DrillShown() { // the dial opens the safe without a drill; a drill is there when somebody set it up, and it stays on the door
	const auto Drills = [](const Job& J, Pt& At) { int N = 0; J.EachThing([&](int, EThing What, Pt P, float, float, float) { if (What == EThing::Drill) { ++N; At = P; } }); return N; };
	for (int b = 0; b < 2; ++b) { JobSetup S; S.Seed = 4; S.OpenFor = 0.f; Job J(S); J.Civs.clear(); J.H.Guards.clear(); J.Me.bMasked = true; J.Stage = EJobStage::Quiet; JobInput In; Pt At{}; const auto Go = [&](int N, uint32_t B) { for (int K = 0; K < N; ++K) { J.Me.Health = 100.f; In.Buttons = B; J.Input(In); J.Tick(Dt); } }; J.Me.At = J.Me.Last = ToPt(pawnshop::SafeStand); In.Yaw = 0.f; Go(5, 0); T(Drills(J, At) == 0);
		if (b) { Go(int(J.T.DrillPlace * 60.f) + 30, BtnUse); T(J.Bit.State != EDrill::None); T(Drills(J, At) == 1); T(At.Dist({-3.15f, 9.955f}) < 0.01f); In.MoveY = 1.f; Go(60, 0); T(J.Me.At.Y < 9.5f); In.MoveY = 0.f; }
		J.H.bSafeOpened = true; Go(180, 0); T(J.Bit.State == EDrill::Done); T(Drills(J, At) == b); if (b) T(Room::Beside(7, J.H.Map.Ajar[7], At) < 0.05f); T(J.H.Map.Ajar[7] > Hinges[7].Far - 0.02f); }
}
static void Besieged() { // two officers and a squad car stand in the yard gate and look in: the night must end all the same, on foot and in the car, but not at once
	for (EHardness Hard : {EHardness::Easy, EHardness::Normal, EHardness::Hard}) for (int Heat : {1, 3}) for (bool bCar : {false, true}) {
		Heist Hs{7, EHardness::Normal, {}}; World W{Hs.Map}; auto D = std::make_unique<Drive>(W, 115, Hard); D->T.Traffic = D->T.People = D->T.Beat = 0; D->bDispatch = false; for (Walker& P : D->People) P.bUsed = false; for (Auto& C : D->Cars) C.bGhost = true;
		const Pt In = D->Hideout, Post[2] = {{-73.7f, 26.4f}, {-73.7f, 28.6f}}; const int Law = D->AddCar(EAuto::Squad, {-68.f, 27.1f}, 1.5708f, EDriver::Police); T(Law >= 0); JobSetup Set; Set.OpenFor = 0.f; Job J(Set); J.Stage = EJobStage::Getaway; J.Me.At = In; D->StartGetaway(bCar ? In : Pt{-70.f, -8.f}, bCar ? 1.5708f : 0.f, 6, Heat);
		if (!bCar) { D->Cars[size_t(D->Mine)].bGhost = true; D->Mine = -1; D->Getaway = EGetaway::OnFoot; } for (Pt P : Post) { Walker O; O.Id = 900 + int(D->People.size()); O.Kind = 1; O.At = O.Was = P; O.Want = EWant::Hunt; D->People.push_back(O); }
		float S = 0.f, Seen = 0.f; bool bHome = false, bCaught = false; for (; S < 240.f && !bHome && !bCaught; S += Drive::H) {
			int K = 0; for (Walker& O : D->People) if (O.bUsed && O.Kind == 1 && K < 2) { O.At = O.Was = Post[K++]; O.Face = Norm(In - O.At); O.V = {}; } { Auto& C = D->Cars[size_t(Law)]; C.At = C.Was = {-68.f, 27.1f}; C.Yaw = C.YawWas = 1.5708f; C.V = {}; }
			if (!bCar) D->SetFoot(In, {1.f, 0.f}, 0.f, false, false); D->Wheel = {}; D->Step(); D->Cues.clear(); Seen += D->bSeen ? Drive::H : 0.f; bCaught = D->Getaway == EGetaway::Arrested || (bCar && D->Mine < 0);
			bHome = bCar ? D->Getaway == EGetaway::Delivered : J.HomeOnFoot(D->Hideout, D->Quiet(), Drive::H);
		}
		std::printf("besieged at home, hardness %d, heat %d, %s: over after %.0f s, seen for %.0f s\n", int(Hard), Heat, bCar ? "in the car" : "on foot", double(S), double(Seen)); T(bHome); T(!bCaught); T(S > 8.f); T(S < 70.f); T(Seen > 5.f);
	}
}
static void Dragged() { // his car is stuck and an officer stands beside it. Thrown out, he gets in again and again: three times he may, but it does not go on for ever
	for (const EHardness Hard : {EHardness::Easy, EHardness::Normal, EHardness::Hard}) {
		JobSetup S; S.Seed = 5; Job J(S); Drive D(J.W, 12, Hard); D.bDispatch = false; const Pt At{-10.4f, 14.8f}; D.StartGetaway(At, 0.f, 8, 3); for (const Pt P : {Pt{-1.4f, -1.9f}, Pt{1.2f, -1.9f}}) { Walker O; O.Id = 900 + int(D.People.size()); O.Kind = 1; O.At = O.Was = At + P; O.Want = EWant::Hunt; D.People.push_back(O); }
		int Out = 0, In = 0; float T_ = 0.f; for (; T_ < 180.f && D.Getaway != EGetaway::Arrested; T_ += Drive::H) { D.Heat = 3; D.Known = 1.f; D.Unseen = 0.f; D.Wheel = {}; if (D.Mine < 0) { if (D.Leaving <= 0.f) D.SetFoot(D.Me.At, {1.f, 0.f}, 0.f, true, true, true); const bool b = D.Mine >= 0; D.Enter(Drive::H); In += !b && D.Mine >= 0; } D.Step(); for (const auto& C : D.Cues) Out += C.What == EDriveCue::ForcedOut; D.Cues.clear(); D.Meets.clear(); }
		std::printf("thrown out of the same car, hardness %d: %d times out, %d times in again, %s after %.0f s\n", int(Hard), Out, In, D.Getaway == EGetaway::Arrested ? "arrested" : "still going on", double(T_)); T(D.Getaway == EGetaway::Arrested); T(In == 3); T(Out == 4); }
}
static void Bags() { // eight bags in the car and two hands for each man: paid, and named in the paper, is what comes home with him or with a partner
	int Full = 0; for (int How = 0; How < 6; ++How) {
		JobSetup S; S.Seed = 77; S.Level = EHardness::Easy; Job J(S); Drive D(J.W, 84, EHardness::Easy); D.bDispatch = false; D.Mates = How == 5 ? 1 : 3; for (int B = 0; B < 8; ++B) { LootBag L; L.Id = 900 + B; L.bLoaded = true; J.Bags.push_back(L); } J.bPage = true; J.Stage = EJobStage::Getaway;
		const int Old = D.StartGetaway({-20.f, -8.2f}, 0.f, 8, 0); const auto Calm = [&](int N) { for (int K = 0; K < N; ++K) { D.Heat = 0; D.Unseen = 99.f; D.Step(); D.Cues.clear(); } }; const auto Home = [&] { Auto& C = D.Cars[size_t(D.Mine)]; C.At = C.Was = D.Hideout; C.V = {}; };
		if (How == 1 || How == 2 || How == 5) { T(D.Leave()); T(D.Carried == (How == 5 ? 4 : 8)); Calm(60); D.SeatIn(How == 2 ? Old : D.AddCar(EAuto::Sedan, {-50.f, -8.2f}, 0.f, EDriver::None)); } // 1 another car, 2 out and in again
		if (How == 3 || How == 4) { D.Cars[size_t(Old)].Health = 0.f; Calm(120); T(D.Mine < 0 && D.LostBags == 0 && D.Carried == 2 && D.Sent == 6 && D.Mates == 0); if (How == 4) D.SeatIn(D.AddCar(EAuto::Sedan, {-50.f, -8.2f}, 0.f, EDriver::None)); } // the car dies: 3 he walks, 4 he takes another one. Either way his partners are off with six
		if (How == 5) { T(D.Leave()); Calm(60); D.SeatIn(Old); } // 5: only one partner, so another car with four, out of it with them, back to the first: all eight
		if (D.Mine >= 0) Home(); const int Got = D.BagsHome(); J.ReachHideout(float(Got) / 8.f); const JobResult& R = J.Result; if (!How) Full = R.Gross;
		std::printf("bags home, way %d: %d came home, %d lost, $%d of $%d\n", How, R.Bags, R.Lost, R.Gross, Full); T(Got == 8 && R.Bags == Got && R.Lost == 8 - Got && std::abs(R.Gross - Full * Got / 8) <= 1); }
	{ JobSetup S; Job J(S); LootBag L; L.Id = 900; L.bLoaded = true; J.Bags.push_back(L); J.Stage = EJobStage::Getaway; J.GetawayLost(); T(J.Result.Bags == 1 && J.Result.Lost == 1 && J.Result.Share == 0); } // caught: the paper names what was in the car
	for (int Mates = 0; Mates < 4; ++Mates) for (const int All : {3, 5, 8}) { // thrown out with so many partners, then caught: every partner runs with two at most, the rest stays in the car, and he is paid for what they bring, at half the price, because the page was on him
		JobSetup S; S.Seed = 77; Job J(S); Drive D(J.W, 84, EHardness::Normal); D.bDispatch = false; D.Mates = Mates; for (int B = 0; B < All; ++B) { LootBag L; L.Id = 900 + B; L.Kind = EBag::Cash; L.bLoaded = true; J.Bags.push_back(L); } J.bPage = true; J.Stage = EJobStage::Getaway;
		D.StartGetaway({-20.f, -8.2f}, 0.f, All, 2); T(D.Sent == 0); D.Cars[size_t(D.Mine)].Health = 0.f; int Ran = 0; for (int K = 0; K < 60; ++K) { D.Step(); for (const DriveCue& C : D.Cues) if (C.What == EDriveCue::CrewRuns) { ++Ran; T(C.Who == Mates && int(C.Value) == D.Sent); } D.Cues.clear(); }
		const int Out = std::min(All, 2 * (1 + Mates)), His = D.Carried; T(Ran == (Mates > 0)); T(D.Mates == 0 && His + D.Sent == Out && D.LostBags == All - Out && His <= 2 && (His > 0) && D.Sent <= 2 * Mates); D.ShotDown(); T(D.Getaway == EGetaway::Arrested);
		J.Result.Broken = Mates; J.GetawayLost(float(D.Sent) / float(All)); const float Part = J.Danger() * float(D.Sent) / float(All); const int Due = int(900.f * float(D.Sent) * J.T.PayScale * J.T.NoPage + Part); T(std::fabs(J.Result.Danger - Part / 4.f) < 0.5f); // and the same part of the danger money
		 T(J.Stage == EJobStage::Lost && J.Result.Sent == D.Sent && std::abs(J.Result.Gross - Due) <= 1 && J.Result.Share == J.Result.Gross / 4 && !J.Result.bPage); }
}
static void Windows() { // whoever still sits in the car fires from its windows, more of them more often, and an empty seat never does. Nobody in it: nobody fires
	int Shots[4] = {}; for (int Mates = 0; Mates < 4; ++Mates) for (uint32_t Seed = 1; Seed < 5; ++Seed) { JobSetup S; S.Seed = Seed; Job J(S); for (int K = 0; K < 3; ++K) J.Crew[size_t(K)].Task = K < Mates ? EMate::InCar : EMate::Hold; T(J.Aboard() == Mates);
		Drive D(J.W, Seed, EHardness::Normal); D.bDispatch = false; D.Mates = J.Aboard(); const Pt At{-20.f, -8.2f}; D.StartGetaway(At, 0.f, 4, 2); const int Law = D.AddCar(EAuto::Squad, At + Pt{-9.f, 0.f}, 0.f, EDriver::Police); T(Law >= 0);
		for (int K = 0; K < 60 * 8; ++K) { D.Heat = 2; D.Known = 1.f; D.Cars[size_t(Law)].Health = 1.f; D.Cars[size_t(Law)].At = At + Pt{-9.f, 0.f}; D.Cars[size_t(Law)].V = {}; D.Wheel = {}; D.Step(); for (const DriveCue& C : D.Cues) Shots[Mates] += C.What == EDriveCue::CrewFires; D.Cues.clear(); if (D.Mine < 0) break; } }
	std::printf("shots from the windows in four times 8 s with 0, 1, 2, 3 partners in the car: %d, %d, %d, %d\n", Shots[0], Shots[1], Shots[2], Shots[3]); T(Shots[0] == 0); T(Shots[1] > 3 && Shots[2] > Shots[1] && Shots[3] > Shots[2]);
}
static void RoundCars() { // his car stands between him and two officers on foot: they run round it, from both sides, and no faster than before. Whoever runs away in time still gets away
	int N_ = 0, Taken = 0, Both = 0, Away_ = 0, Runs = 0; float Most = 0.f, Fast = 0.f, Near_ = 9.f; int Inside = 0, Close_ = 0; const Pt Spots[] = {{-29.8f, 8.f}, {-26.f, 30.f}, {0.f, -10.f}, {20.f, -10.f}, {-94.f, -30.f}, {51.f, -40.f}, {80.f, -10.f}, {-60.f, 58.f}, {109.f, 20.f}, {30.f, -78.f}};
	for (int S = 0; S < 10; ++S) for (int K = 0; K < 4; ++K) for (const bool bFlees : {false, true}) {
		if (bFlees && K) continue; Room Rm; World W(Rm); auto O = std::make_unique<Drive>(W, uint32_t(900 + S * 10 + K), EHardness::Normal); Drive& D = *O; D.T.Traffic = D.T.People = D.T.Beat = 0; D.bDispatch = false; Dice R(uint32_t(77 + S * 10 + K)); const float Yaw = R.In(-3.1f, 3.1f); const Pt F = Ahead(Yaw), L = LeftOf(F), At = Spots[S]; Pt Me = At - L * 1.45f + F * R.In(-1.2f, 1.2f);
		if (D.Flat.At(Me) < 0.6f || D.Flat.At(At) < 2.6f) continue; for (Auto& C : D.Cars) if (C.By == EDriver::Traffic || C.At.Dist(At) < 8.f) C.bGhost = true; D.People.clear(); D.AddCar(EAuto(K % 4), At, Yaw, EDriver::None); D.SetFoot(Me, F, 0.f, true, false); D.Step(); 
		for (int Q = 0; Q < 2; ++Q) { Walker P; P.Id = 900 + Q; P.Kind = 1; P.At = P.Was = P.Last = At + L * (4.5f + float(Q)) + F * (float(Q) - 0.5f); P.Want = EWant::Hunt; D.People.push_back(P); } D.Heat = 3; D.LastSeen = Me; D.Unseen = 0.f; D.Getaway = EGetaway::OnFoot; float T_ = 0.f, Hand[2] = {};
		std::vector<Pt> Way = bFlees ? W.Path(Me, D.Hideout.Dist(Me) > 60.f ? D.Hideout : Pt{100.f, 0.f}) : std::vector<Pt>{}; const float End = bFlees ? 6.f : 60.f;
		for (; T_ < End && D.Getaway != EGetaway::Arrested; T_ += Drive::H) { float Go = 0.f; if (T_ > 0.5f) while (!Way.empty()) { const Pt To = Way[0] - Me; const float G = Len(To); if (G < 0.12f) { Way.erase(Way.begin()); continue; } Me = Me + To * (std::min(G, 5.6f * Drive::H) / G); Go = 5.6f; break; }
			D.SetFoot(Me, F, Go, true, false); D.Heat = 3; Pt Was[2]; for (int Q = 0; Q < 2; ++Q) Was[Q] = D.People[size_t(Q)].At; D.Step(); D.Cues.clear(); D.Meets.clear(); for (int Q = 0; Q < 2; ++Q) { const Walker& P = D.People[size_t(Q)]; Fast = std::max(Fast, Len(P.V)); if (!bFlees) Near_ = std::min(Near_, P.At.Dist(Me)); if (std::fabs(Dot(P.At - At, L)) < 1.2f && !Hand[Q]) Hand[Q] = Dot(P.At - At, F); } }
		if (bFlees) { ++Runs; Away_ += D.Getaway != EGetaway::Arrested; continue; } ++N_; for (int K_ = 0; K_ < 120; ++K_) { D.SetFoot(Me, F, 0.f, true, false); D.Step(); D.Cues.clear(); D.Meets.clear(); for (int Q = 0; Q < 2; ++Q) if (D.People[size_t(Q)].bUsed) Near_ = std::min(Near_, D.People[size_t(Q)].At.Dist(Me)); } for (int Q = 0; Q < 2; ++Q) Close_ += D.People[size_t(Q)].bUsed && D.People[size_t(Q)].At.Dist(Me) < 0.88f; Inside += D.People[0].bUsed && D.People[1].bUsed && D.People[0].At.Dist(D.People[1].At) < 0.6f; Taken += D.Getaway == EGetaway::Arrested; Most = std::max(Most, T_); Both += Hand[0] * Hand[1] < 0.f;
	}
	std::printf("a car between him and two officers: %d of %d times taken, after %.1f s at most, %d times from both sides, top speed %.1f m/s; he runs: %d of %d times free after 6 s; they come no nearer than %.2f m, %d times they stand in each other, %d times too near him\n", Taken, N_, double(Most), Both, double(Fast), Away_, Runs, double(Near_), Inside, Close_); T(Near_ > 0.65f); T(Inside <= 2); T(Close_ <= 4); T(N_ > 25); T(Taken == N_); T(Most < 15.f); T(Both * 2 > N_); T(Fast < 4.9f); T(Away_ == Runs);
}
static void OutAndIn() { // the press that gets him out does not put him in again; the next one does
	Room Rm; World W(Rm); auto O = std::make_unique<Drive>(W, 41u, EHardness::Normal); Drive& D = *O; D.T.Traffic = D.T.People = D.T.Beat = 0; const Pt At{20.f, -10.f}; for (Auto& C : D.Cars) if (C.By == EDriver::Traffic || C.At.Dist(At) < 12.f) C.bGhost = true; D.People.clear(); D.SetFoot(At + Pt{0.f, 2.f}, {0.f, 1.f}, 0.f, false, false); D.SeatIn(D.AddCar(EAuto::Sedan, At, 1.5708f, EDriver::None)); T(D.Mine >= 0); T(D.Leave());
	const auto Press = [&](bool bUse) { D.SetFoot(D.Me.At, D.Me.Face, 0.f, false, false, bUse); if (bUse) D.Enter(Drive::H); D.Step(); D.Cues.clear(); D.Meets.clear(); }; T(D.CarNear(D.Me.At) >= 0);
	for (int K = 0; K < 300; ++K) Press(true); T(D.Mine < 0); for (int K = 0; K < 3; ++K) Press(false); for (int K = 0; K < 300 && D.Mine < 0; ++K) Press(true); T(D.Mine >= 0);
}
static void Ring() { // four cars stand so close round him that nobody gets in or out: he gives up, and the chase does not go on for ever
	for (const bool bOpen : {false, true}) { Room Rm; World W(Rm); auto O = std::make_unique<Drive>(W, 31u, EHardness::Normal); Drive& D = *O; D.T.Traffic = D.T.People = D.T.Beat = 0; D.bDispatch = false; const Pt At{20.f, -10.f}; for (Auto& C : D.Cars) if (C.By == EDriver::Traffic || C.At.Dist(At) < 12.f) C.bGhost = true; D.People.clear(); D.SetFoot(At, {0.f, 1.f}, 0.f, true, false);
		for (int K = 0; K < (bOpen ? 3 : 4); ++K) { const Pt F = Ahead(float(K) * 1.5708f); D.AddCar(EAuto::Sedan, At + F * 1.9f + LeftOf(F) * 1.75f, float(K) * 1.5708f + 1.5708f, EDriver::None); } D.Step(); for (int Q = 0; Q < 2; ++Q) { Walker P; P.Id = 900 + Q; P.Kind = 1; P.At = P.Was = P.Last = At + Pt{float(Q) - 0.5f, 7.f}; P.Want = EWant::Hunt; D.People.push_back(P); }
		D.LastSeen = At; D.Unseen = 0.f; D.Getaway = EGetaway::OnFoot; float T_ = 0.f; for (; T_ < 60.f && D.Getaway != EGetaway::Arrested; T_ += Drive::H) { D.SetFoot(At, {0.f, 1.f}, 0.f, true, false); D.Heat = 3; D.Step(); D.Cues.clear(); }
		std::printf("a ring of cars round him%s: %s after %.1f s\n", bOpen ? ", open on one side" : "", D.Getaway == EGetaway::Arrested ? "arrested" : "still going on", double(T_)); T(D.Getaway == EGetaway::Arrested); T(T_ < 20.f); }
}
int main() { Bags(); Windows(); Dragged(); RoundCars(); OutAndIn(); Ring();
	OneTown(); Standers(); BackAgain(); LetGo(); Traffic(); Crossing(); Arrivals(); BackDoor(); People(); Friends(); Taps(); Shells(); Slides(); Fronts(); Pockets(); Openings(); DrillShown(); Besieged();
	std::printf("foot_tests: %d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0;
}
