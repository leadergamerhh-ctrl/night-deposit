// The player on foot among things that move: traffic, arriving cars, people. And taps that come while the other gun is still on its way up.
#include "NRJob.h"
#define YawOf YawOfDrive // both headers bring this helper
#include "NRDrive.h"
#undef YawOf
#include <cstdio>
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
			const float G = W.Car(); if (K % 900 > 20) Least = std::min(Least, G); Met += G < 0.35f; In += G < 0.12f && K % 900 > 20; if (Best && G < 0.35f) Moving += Len(Best->V) > 0.5f; Jump = std::max(Jump, Old.Dist(M.At)); Old = M.At; }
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
			for (const ParkedBox& B : J->Boxes) See(B.Now(), B.Yaw); if (J->Car == ECarState::Here || (J->Car == ECarState::Coming && J->CarIn < 3.f)) See(J->CarAt, J->CarYaw); }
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
	JobSetup S; S.bGray = true; Job J(S); J.OpenRoom(); JobInput In; int Shots = 0; const auto Go = [&](int N, uint32_t B) { for (int I = 0; I < N; ++I) { In.Buttons = B; J.Input(In); J.OnFoot(Dt); } for (const JobCue& C : J.Cues) Shots += C.What == EJobCue::Shot; J.Cues.clear(); }; Go(5, 0); J.SwitchGun(-1); Go(3, BtnFire); Go(60, 0); T(Shots == 1); // one tap, one shot
	J.SwitchGun(-1); Go(3, BtnFire); J.Me.Switch = 0.f; J.SwitchGun(-1); Shots = 0; Go(60, 0); T(Shots == 0); // the tap was meant for the gun he has put away
}
static void Slides() { // a slide beside and into plain walls: only a low roof brings the head down faster
	float Open = 0.f, Wall = 0.f; const auto Fall = [&](Pt P, float Yaw) { JobSetup S; S.bGray = true; Job J(S); J.OpenRoom(); J.Me.At = J.Me.Last = P; JobInput In; In.Yaw = Yaw; float Most = 0.f; bool bSlid = false; for (int K = 0; K < 120; ++K) { In.MoveY = 1.f; In.Buttons = BtnSprint | (K >= 55 && K < 70 ? BtnCrouch : 0u); const float Was = J.Me.EyeH; J.Input(In); J.OnFoot(Dt); J.Cues.clear(); bSlid |= J.Me.Slide > 0.f; if (J.Me.Climb == 0.f) Most = std::max(Most, Was - J.Me.EyeH); } T(bSlid); return Most; };
	Open = Fall({38.2f, 25.f}, 0.f); for (float D : {5.2f, 5.6f, 6.f, 6.4f, 7.f}) for (float A : {0.f, 0.3f, 0.8f, -0.5f}) Wall = std::max(Wall, Fall(Pt{40.f, 60.f} - Heading(A) * D, A)); std::printf("the eye in a slide falls %.0f mm in a picture in the open, %.0f mm near a wall\n", double(Open * 1000.f), double(Wall * 1000.f)); T(Wall < Open + 0.01f);
}
static void Fronts() { // what sticks out of the houses on the far side of the outer streets
	Room Shop{Heist(1, EHardness::Easy, {}).Map}; World W(Shop); for (const Pt P : {Pt{65.9f, 68.2f}, Pt{-106.f, 22.4f}, Pt{-106.f, 30.4f}, Pt{-106.f, 36.6f}, Pt{-106.f, 44.4f}}) { const Pt In = P.Y > 60.f ? Pt{P.X, 65.8f} : Pt{-103.6f, P.Y}; T(!W.Free(P)); T(W.Free(In)); const Pt End = W.Walk(In, P - In, 0.f, 1.78f); T(End.Dist(P) > 0.3f); T(W.Gap(End, 1.6f) > 0.2f); }
	W.bShutterOpen = true; T(!W.Free({1.17f, -0.62f})); T(!W.Free({-2.f, -0.8f})); T(W.Free({1.17f, -0.93f})); for (float X = 1.9f; X < 2.45f; X += 0.1f) T(W.Walk({X, -1.4f}, {0.f, 2.4f}, 0.f, 1.78f).Y > 0.6f); // the show window of the shop, and the way in beside it
}
int main() {
	Traffic(); Crossing(); Arrivals(); BackDoor(); People(); Friends(); Taps(); Slides(); Fronts();
	std::printf("foot_tests: %d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0;
}
