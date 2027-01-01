// Measures how the player moves, in the gray test room and in the shop, and holds every number.
// player_tests            all checks, then the table for PROGRESS.md
// player_tests table      only the table      player_tests compare   four tunings side by side, with traces
#include "NRJob.h"
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
using namespace nr;

static int Passed = 0, Failed = 0;
static void Check(bool b, const std::string& What) { if (b) ++Passed; else { ++Failed; std::printf("FAILED: %s\n", What.c_str()); } }
static std::string Str(const char* F, double A = 0, double B = 0, double C = 0) { char S[200]; std::snprintf(S, sizeof S, F, A, B, C); return S; }
struct Row { std::string Name, Got, Must; };
static std::vector<Row> Table;
static void Hold(const char* Name, float V, float Lo, float Hi, const char* Unit, int Digits = 2) { // a number, the range it must stay in, and a line of the table
	const auto N = [&](float X) { return Str(Digits == 0 ? "%.0f" : Digits == 1 ? "%.1f" : Digits == 2 ? "%.2f" : "%.4f", double(X)); };
	Table.push_back({Name, N(V) + " " + Unit, N(Lo) + " to " + N(Hi)}); Check(V >= Lo - 1e-4f && V <= Hi + 1e-4f, std::string(Name) + ": " + N(V) + ", must be " + N(Lo) + " to " + N(Hi));
}

struct Walker { // a player with a script instead of hands
	std::unique_ptr<Job> J; JobInput In; float Dt = 1.f / 60.f, Clock = 0.f, Far = 0.f, Fastest = 0.f; bool bRoom; std::vector<JobCue> Heard;
	explicit Walker(bool bGray = true, float Fps = 60.f, uint32_t Seed = 1, EGun Gun = EGun::Riveter, uint32_t Tricks = 0) : Dt(1.f / Fps), bRoom(bGray) {
		JobSetup S; S.Seed = Seed; S.bGray = bGray; S.Gun = Gun; S.Tricks = Tricks; if (!bGray) S.OpenFor = 0.f; J = std::make_unique<Job>(S); if (bGray) J->OpenRoom(); else { J->bFree = true; J->Me.bMasked = true; J->Civs.clear(); } }
	Hero& M() { return J->Me; } Pt At() const { return J->Me.At; } float V() const { return Len(J->Me.V); }
	void Put(Pt P, float Yaw = 0.f, float Z = 0.f) { M().At = M().Last = P; M().Z = Z; In = {}; In.Yaw = Yaw; Far = Fastest = 0.f; M().Stamina = 1.f; for (float T = 0.f; T < 1.f; T += 0.1f) Raw(0.1f); }
	void Put(const char* Station) { for (const auto& S : graymap::Stations) if (!std::strcmp(S.Id, Station)) { Put(Pt{S.X, S.Y}, S.Yaw); return; } Check(false, std::string("no station ") + Station); }
	void Raw(float D) { J->Input(In); const Pt Old = At(); J->OnFoot(D); Clock += D; Far += Old.Dist(At()); Fastest = std::max(Fastest, M().Speed); for (const JobCue& C : J->Cues) Heard.push_back(C); J->Cues.clear(); }
	void One(float X, float Y, uint32_t B = 0) { In.MoveX = X; In.MoveY = Y; In.Buttons = B; Raw(Dt); }
	void Go(float Seconds, float X, float Y, uint32_t B = 0) { for (int K = 0, N = int(std::lround(Seconds / Dt)); K < N; ++K) One(X, Y, B); }
	template <class F> float Until(float X, float Y, uint32_t B, F Done, float Most = 5.f) { float T = 0.f; while (T < Most) { One(X, Y, B); T += Dt; if (Done()) return T; } return 99.f; }
	int Count(EJobCue C) const { int N = 0; for (const JobCue& Q : Heard) N += Q.What == C; return N; }
};
constexpr uint32_t Run = BtnSprint, Low = BtnCrouch, Aim = BtnAim;
static const Pt Track{38.2f, 25.f};

// ---- numbers ----
static void Speeds() {
	Walker W; const auto Top = [&](float X, float Y, uint32_t B) { W.Put(Track, 0.f); W.Go(1.f, 0, 0, B & ~Run); W.Go(1.2f, X, Y, B); return W.M().Speed; };
	Hold("Walking speed", Top(0, 1, 0), 3.45f, 3.55f, "m/s"); Hold("Walking sideways", Top(1, 0, 0), 3.15f, 3.3f, "m/s"); W.Put(Pt{38.2f, 40.f}); W.Go(1.2f, 0, -1); Hold("Walking backwards", W.M().Speed, 2.7f, 2.9f, "m/s");
	Hold("Sprint", Top(0, 1, Run), 5.8f, 6.f, "m/s"); Hold("Crouched", Top(0, 1, Low), 1.65f, 1.75f, "m/s"); Hold("Aiming", Top(0, 1, Aim), 2.1f, 2.3f, "m/s"); Hold("Aiming, crouched", Top(0, 1, Aim | Low), 1.2f, 1.4f, "m/s");
	W.Put(Track); W.M().bDown = true; W.M().DownLeft = 30.f; W.Go(1.f, 0, 1); Hold("Crawling when hit", W.M().Speed, 0.65f, 0.75f, "m/s"); Hold("Eye when hit", W.M().EyeH, 0.45f, 0.55f, "m");
	Check(Top(1, 1, 0) < 3.5f, "walking diagonally is not faster"); Check(Top(0, -1, Run) < 3.f, "nobody sprints backwards");
}
static void Weight() {
	Walker W; W.Put(Track); W.One(0, 1); Hold("First picture after the key (60 a second)", (W.At().Y - Track.Y) * 1000.f, 8.f, 30.f, "mm", 0);
	W.Put(Track); float T = W.Until(0, 1, 0, [&] { return W.V() > 3.49f; }); Hold("Time to full walk", T, 0.1f, 0.2f, "s"); Hold("Distance to full walk", W.At().Dist(Track), 0.2f, 0.45f, "m"); W.Go(0.5f, 0, 1); Pt P = W.At(); T = W.Until(0, 0, 0, [&] { return W.V() == 0.f; }); W.Go(0.1f, 0, 0); Hold("Time to stand, from a walk", T, 0.1f, 0.2f, "s"); Hold("Distance to stand, from a walk", P.Dist(W.At()), 0.2f, 0.35f, "m");
	W.Put(Track); T = W.Until(0, 1, Run, [&] { return W.V() > 5.89f; }); Hold("Time to full sprint", T, 0.5f, 0.75f, "s"); Hold("Distance to full sprint", W.At().Dist(Track), 2.f, 3.2f, "m"); W.Go(0.3f, 0, 1, Run); P = W.At(); T = W.Until(0, 0, 0, [&] { return W.V() == 0.f; }); W.Go(0.1f, 0, 0); Hold("Time to stand, from a sprint", T, 0.25f, 0.4f, "s"); Hold("Distance to stand, from a sprint", P.Dist(W.At()), 0.8f, 1.2f, "m");
	W.Put(Pt{38.2f, 40.f}); W.Go(0.5f, 1, 0); P = W.At(); T = W.Until(-1, 0, 0, [&] { return W.M().V.X < -3.1f; }); Hold("Time to turn round, walking sideways", T, 0.2f, 0.35f, "s"); 
	W.Put(Pt{42.5f, 57.f}, -1.5708f); W.Go(1.f, 0, 1, Run); P = W.At(); W.In.Yaw = 3.14159f; float Wide = 0.f; for (int K = 0; K < 40; ++K) { W.One(0, 1, Run); Wide = std::max(Wide, W.At().X - P.X); } Hold("Drift in a right angle, sprinting", Wide, 0.5f, 1.2f, "m");
	W.Put(Track); W.Go(0.5f, 0, 1); W.In.Yaw = -1.5708f; T = W.Until(0, 1, 0, [&] { return std::fabs(W.M().V.Y) < 0.05f; }); Hold("Time for a right angle, walking", T, 0.08f, 0.18f, "s");
	W.Put(Pt{70.f, 54.f}, -1.5708f); W.Go(1.f, 0, 1, Run); float Least = 9.f; for (int K = 0; K < 60; ++K) { W.In.Yaw += (K / 15 % 2 ? 2.f : -2.f) * W.Dt; W.One(0, 1, Run); Least = std::min(Least, W.V()); } Hold("Sprint in a bend of 115 degrees a second, never below", Least, 5.3f, 5.9f, "m/s");
	// breath
	W.Put(Pt{80.f, 54.f}, -1.5708f); float S = 0.f; while (S < 20.f) { W.One(0, 1, Run); S += W.Dt; if (W.At().X > 108.f) W.M().At.X = 80.f; if (!W.M().bSprinting) break; } Hold("Longest sprint", S, 7.5f, 9.5f, "s", 1); T = W.Until(0, 0, 0, [&] { return !W.M().Go.bWinded; }); Hold("Breath before the next one", T, 1.2f, 2.f, "s", 1);
}
static void Posture() {
	Walker W; W.Put(Track); Hold("Eye, standing", W.M().EyeH, 1.61f, 1.63f, "m"); float T = W.Until(0, 0, Low, [&] { return W.M().EyeH < 1.0f; }); Hold("Time to crouch", T, 0.12f, 0.3f, "s"); W.Go(0.5f, 0, 0, Low); Hold("Eye, crouched", W.M().EyeH, 0.97f, 0.99f, "m"); T = W.Until(0, 0, 0, [&] { return W.M().EyeH > 1.6f; }); Hold("Time to stand up", T, 0.15f, 0.35f, "s");
	Hold("Body width", 2.f * World::Body, 0.5f, 0.56f, "m"); Hold("Height, standing", W.J->ThiefTall(0), 1.75f, 1.8f, "m"); W.Go(0.5f, 0, 0, Low); Hold("Height, crouched", W.J->ThiefTall(0), 1.1f, 1.2f, "m");
	// how narrow, how low
	W.Put("corridor"); W.Go(2.f, 0, 1); Check(W.At().Y > 38.f, "the corridor of 0.9 m is wide enough");
	W.Put("crawl"); W.Go(1.5f, 0, 1); Check(W.At().Y < 34.f, "standing he does not fit under 1.25 m"); W.Go(1.2f, 0, 1, Low); const float In = W.At().Y; Check(In > 34.1f, "crouched he does"); W.Go(0.3f, 0, 1, 0); Check(W.M().bCrouched && W.M().EyeH < 1.05f, "the key is up but there is no room: he stays down"); W.Go(2.f, 0, 1, 0); Check(!W.M().bCrouched && W.M().EyeH > 1.6f && W.At().Y > 37.2f, "behind it he stands up by himself"); Check(W.Count(EJobCue::StoodUp) == 1, "and says so once");
	W.Put("crawl"); W.Go(0.6f, 0, 1, Low); W.Go(1.f, 0, 1, Low | Run); W.Go(0.2f, 0, 1, Run); Check(W.M().EyeH < 1.05f, "no sprint under a low roof");
}
static void Slides() {
	Walker W; const auto Slide = [&](Pt From, float Yaw) { W.Put(From, Yaw); W.Go(0.8f, 0, 1, Run); const Pt P = W.At(); W.One(0, 1, Run | Low); Check(W.M().Slide > 0.f, "a crouch in the sprint starts the slide in the same picture"); W.Until(0, 1, Run | Low, [&] { return W.M().Slide == 0.f; }); return P.Dist(W.At()); };
	const float Dry = Slide(Track, 0.f); Hold("Slide, length", Dry, 2.7f, 3.2f, "m"); W.Fastest = 0.f; W.Put(Track); W.Go(0.8f, 0, 1, Run); W.One(0, 1, Run | Low); float T = W.Until(0, 1, Run | Low, [&] { return W.M().Slide == 0.f; }), Eye = 9.f; Hold("Slide, time", T, 0.6f, 0.7f, "s"); Hold("Slide, top speed", W.Fastest, 6.2f, 6.6f, "m/s");
	W.Put(Track); W.Go(0.8f, 0, 1, Run); for (int K = 0; K < 30; ++K) { W.One(0, 1, Run | Low); Eye = std::min(Eye, W.M().EyeH); } Hold("Slide, eye", Eye, 0.88f, 0.92f, "m");
	const float Wet = Slide(Pt{85.f, 43.f}, -1.5708f); Hold("Slide on wet ground, longer by", (Wet / Dry - 1.f) * 100.f, 20.f, 30.f, "%", 0);
	W.Put(Track); W.Go(0.8f, 0, 1, Run); W.Go(0.7f, 0, 1, Run | Low); W.Go(0.25f, 0, 1, 0); const int N = W.Count(EJobCue::Slide); W.Go(0.3f, 0, 1, Run); W.Go(0.1f, 0, 1, Run | Low); Check(W.Count(EJobCue::Slide) == N, "the next slide has to wait");
	W.Put(Track); W.Go(0.5f, 0, 1, 0); W.Go(0.2f, 0, 1, Low); Check(W.M().Slide == 0.f && W.M().bCrouched, "walking, crouch is only a crouch");
	W.Put(Track); W.Go(0.8f, 0, 1, Run); W.Go(0.05f, 0, 1, 0); W.One(0, 1, Low); Check(W.M().Slide > 0.f, "sprint let go 0.05 s too early: he still slides"); W.Put(Track); W.Go(0.2f, 0, 1, Run); W.Go(0.2f, 0, 1, Run | Low); Check(W.M().Slide > 0.f, "crouch 0.1 s before he is fast enough: he slides when he is");
	W.Put(Track); W.Go(0.8f, 0, 1, Run); W.One(0, 1, Run | Low); W.Go(1.2f, 0, 1, Run); Check(W.M().bSprinting && W.V() > 4.5f, "a tap slides, then he runs on");
	{ Walker C(false); constexpr Pt From{18.f, -10.1f}; C.Put(From, 1.5708f); C.J->W.Rolls(1, {{From - Pt{6.5f, 0.f}, {0.f, 1.f}, 0, true}}); C.Go(0.8f, 0, 1, Run); int On = 0, Slid = 0; Pt P = C.At();
		for (int K = 0; K < 90; ++K) { C.One(0, 1, Run | Low); if (C.M().Slide > 0.f) { ++Slid; On += C.At().Dist(P) < 0.4f / 60.f; } P = C.At(); }
		Check(Slid > 5 && From.Dist(P) > 5.f && On <= 3, Str("a slide against a car ends there: %.0f pictures of sliding, %.0f of them on the spot, %.2f m on", Slid, On, double(From.Dist(P)))); }
	W.Put(Pt{48.6f, 41.5f}, 3.14159f); W.Go(0.6f, 0, 1, Run); W.Go(0.7f, 0, 1, Run | Low); Check(W.At().Y < 36.8f && W.M().bCrouched, Str("he can slide under a low roof, to y %.2f", double(W.At().Y)));
}
static float Vault(Walker& W, float X, uint32_t B, float& High, Pt& End) { W.Put(Pt{X, 46.4f}); High = 0.f; float T = 0.f; int N = 0; for (int K = 0; K < 200; ++K) { W.One(0, 1, B); High = std::max(High, W.M().Z); if (W.M().Climb > 0.f) { T += W.Dt; ++N; End = W.At(); } else if (N) break; } End = W.At(); return N ? T : 0.f; }
static void Climbs() {
	Walker W; float High; Pt End; const float Walls[][2] = {{54.4f, 0.6f}, {56.2f, 0.9f}, {58.f, 1.1f}}; float Best = 0.f;
	for (const auto& Q : Walls) { const float T = Vault(W, Q[0], Run, High, End); Check(T > 0.f && End.Y > 48.9f && W.M().Z < 0.05f, Str("over the wall of %.1f m", double(Q[1]))); Check(std::fabs(High - Q[1]) < 0.02f, "his feet pass over its top"); if (T > 0.f) Best = Q[1]; if (Q[1] == 0.9f) { Hold("Climb over 0.9 m, time", T, 0.4f, 0.5f, "s"); Hold("Climb, how far it carries a runner", End.Y - 48.18f, 0.9f, 1.6f, "m"); Hold("Speed after it", W.V(), 3.f, 4.5f, "m/s"); } }
	Hold("Highest thing he climbs over", Best, 1.1f, 1.1f, "m", 1); Check(Vault(W, 59.8f, Run, High, End) == 0.f && End.Y < 48.3f, "1.2 m is too high"); Check(Vault(W, 56.2f, 0, High, End) == 0.f, "without sprint he stays behind his cover");
	W.Put(Pt{graymap::Bags[0].At.X, graymap::Bags[0].At.Y - 0.8f}); W.Go(1.f, 0, 0, BtnUse); Check(W.M().Bag != 0, "he picks up the bag of the test room");
	if (W.M().Bag) { Hold("Climb with a bag, time", Vault(W, 56.2f, Run, High, End), 0.85f, 1.f, "s"); }
	Walker L; const float Tops[] = {0.3f, 0.5f, 0.7f, 0.9f, 1.1f}; float Onto = 0.f; for (int K = 0; K < 5; ++K) { L.Put(Pt{42.2f + 1.6f * float(K), 46.8f}); L.Until(0, 1, K ? Run : 0, [&] { return L.M().Z > Tops[K] - 0.01f && L.M().Climb == 0.f; }, 3.f); if (std::fabs(L.M().Z - Tops[K]) < 0.01f) Onto = Tops[K]; else Check(false, Str("onto the block of %.1f m", double(Tops[K]))); }
	Hold("Highest block he gets onto", Onto, 1.1f, 1.1f, "m", 1); for (float X : {50.2f, 51.8f}) { L.Put(Pt{X, 46.8f}); L.Go(1.5f, 0, 1, Run); Check(L.M().Z < 0.1f, "1.3 m and more is a wall"); }
	L.Put("climb"); L.Go(3.f, 0, 1, Run); Check(L.Count(EJobCue::Climb) >= 3, "three blocks of 0.9 m, one after the other"); L.Put(Pt{56.98f, 46.4f}); L.Go(1.5f, 0, 1, Run); L.Put(Pt{57.05f, 46.6f}); L.Go(1.5f, 0, 1, Run); Check(L.At().Y > 48.6f, "half beside the wall: he finds his way");
	Walker S(false); S.Put(Pt{1.15f, 3.3f}, 0.f); S.Go(1.5f, 0, 1, Run); Check(S.At().Y > 5.2f, Str("over the shop's counter, ended at y %.2f", double(S.At().Y)));
}
static void Falls() {
	Walker W; W.Put("steps"); float T = W.Until(0, 1, 0, [&] { return W.M().Z > 2.37f; }); Check(T < 3.f, "up the stairs without a stop"); Hold("Highest step", World::StepUp, 0.3f, 0.3f, "m"); W.Until(0, 1, 0, [&] { return W.At().X > 61.4f; }); Check(W.M().Z < 0.1f && W.Count(EJobCue::Land) == 0, "down the slope with his feet on it"); W.Put("slope"); W.Go(0.6f, 0, 1); Hold("Walking up a slope of 22 degrees", W.M().Speed, 2.8f, 3.3f, "m/s"); T = W.Until(0, 1, 0, [&] { return W.M().Z > 2.37f; }); Check(T < 3.f, "up the slope");
	W.Until(0, 1, 0, [&] { return W.At().X < 47.f; }); Check(W.M().Z < 0.01f && W.Count(EJobCue::Land) == 0, "down the stairs with his feet on them");
	W.Put(Pt{53.55f, 43.f}, 0.f, 2.38f); W.Until(0, 1, 0, [&] { return W.M().bAir; }); T = W.Until(0, 1, 0, [&] { return !W.M().bAir; }); Hold("Falling 2.38 m takes", T, 0.45f, 0.6f, "s"); Hold("Speed left after it", W.V(), 0.f, 2.f, "m/s"); Check(W.Count(EJobCue::Land) == 1, "one landing");
	W.Heard.clear(); W.Put(Pt{45.4f, 48.9f}, 3.14159f, 0.7f); W.Go(0.8f, 0, 1, Run); Check(W.Count(EJobCue::Land) == 1 && W.V() > 3.5f, Str("a small drop does not break his run: %.2f m/s", double(W.V())));
	W.Put(Pt{53.55f, 43.f}, 0.f, 2.38f); W.Go(3.f, 0, 1, Low); Check(W.M().Z > 2.3f, "crouched he does not walk off a high edge"); W.Go(1.f, 0, 1); Check(W.M().Z < 0.1f, "standing he does");
	W.Put(Pt{61.f, 43.8f}, 1.5708f); W.Until(0, 1, Run, [&] { return W.At().X < 56.f; }); W.In.Yaw = 3.14159f; W.Until(0, 1, Run, [&] { return W.M().bAir; }); W.Go(0.1f, 0, 1, Run); W.One(0, 1, Run | Low); const bool bAir = W.M().bAir; W.Until(0, 1, Run | Low, [&] { return !W.M().bAir; }); Check(bAir && W.M().bCrouched, "crouch in the air is kept for the landing");
}
static void Leans() {
	Walker W; W.Put("corner"); W.One(0, 0, Aim); W.One(0, 0, Aim); Check(W.M().Lean != 0.f || W.M().Go.Aim > 0.f, "aiming answers in the next picture"); W.Go(0.4f, 0, 0, Aim); Hold("Lean", std::fabs(W.M().Lean), 0.3f, 0.36f, "m"); Check(W.M().Lean > 0.f, "to the open side, right"); Check(W.J->ThiefAt(0).Dist(EyeOf(W.M())) < 1e-4f && W.J->ThiefAt(0).Dist(W.At()) > 0.3f, "police see and shoot at the leaned point"); Check(W.J->W.Sees(EyeOf(W.M()), 1.6f, Pt{53.9f, 57.f}, 1.6f), "he sees past the corner"); W.Go(0.3f, 0, 0); Check(W.M().Lean == 0.f, "and comes back");
	W.Put(Pt{51.28f, 52.6f}); W.Go(0.4f, 0, 0, Aim); Check(W.M().Lean < -0.3f, Str("to the left at the other end: %.2f", double(W.M().Lean))); W.Put(Track); W.Go(0.4f, 0, 0, Aim); Check(W.M().Lean == 0.f, "no lean in the open");
	W.Put("cover"); W.Go(0.5f, 0, 0, Low); Check(!W.J->W.Sees(W.At(), W.J->EyeOfMe(), Pt{57.5f, 58.f}, 0.6f), "crouched he is hidden"); W.Go(0.5f, 0, 0, Low | Aim); Hold("Eye over low cover, aiming", W.M().EyeH, 1.23f, 1.27f, "m"); Check(W.J->W.Sees(W.At(), W.J->EyeOfMe(), Pt{57.5f, 58.f}, 1.2f), "aiming he looks over it");
}
static void Bags() {
	const char* N[] = {"", "cash", "silver", "jewellery", "furs"}; const float Must[] = {1.f, 0.85f, 0.6f, 0.85f, 0.8f};
	for (int K = 1; K < 5; ++K) { Walker W; W.Put(Track); LootBag B; B.Id = 7000; B.Kind = EBag(K); B.By = -1; B.At = W.At(); W.J->Bags.push_back(B); W.M().Bag = 7000; W.Go(1.2f, 0, 1, Run); Check(!W.M().bSprinting, "no sprint with a bag"); const Pt P = W.At(); Hold((std::string("Walking with ") + N[K]).c_str(), W.M().Speed, 3.5f * Must[K] - 0.06f, 3.5f * Must[K] + 0.06f, "m/s"); W.Until(0, 0, 0, [&] { return W.V() == 0.f; }); W.Go(0.1f, 0, 0); if (K == 2) Hold("Distance to stand with silver", P.Dist(W.At()), 0.08f, 0.3f, "m"); const Pt Q = W.At(); W.One(0, 0, BtnThrow); Pt Seen = Q; float Leap = 0.f; for (int I = 0; I < 72; ++I) { W.One(0, 0); W.J->EachThing([&](int Id, EThing, Pt O, float, float, float) { if (Id == 7000) { Leap = std::max(Leap, Seen.Dist(O)); Seen = O; } }); } if (K == 1) Hold("Longest step of a flying bag", Leap, 0.05f, 0.3f, "m"); // it flies, it does not appear where it lands
		 if (K == 1) { const LootBag* L = nullptr; for (const LootBag& O : W.J->Bags) if (O.Id == 7000) L = &O; Hold("Throwing a bag", L ? L->At.Dist(Q) : 0.f, 5.5f, 6.2f, "m"); } }
}
static void Corners() { // never caught on a frame, never slower along a wall than he should be
	int In = 0, All = 0; float Slowest = 9.f; for (float Off = -0.45f; Off <= 0.451f; Off += 0.05f) { Walker W; W.Put(Pt{45.5f + Off, 30.f}); W.Go(1.f, 0, 1, Run); ++All; const bool b = W.At().Y > 33.f; In += b; if (std::fabs(Off) < 0.47f && b) Slowest = std::min(Slowest, W.V()); }
	Hold("Sprints through a 0.9 m doorway, aimed up to 0.45 m beside its middle", float(In) / float(All) * 100.f, 95.f, 100.f, "%", 0);
	In = All = 0; for (float A = -0.6f; A <= 0.61f; A += 0.1f) for (float Off = -0.1f; Off <= 0.11f; Off += 0.1f) { Walker W; W.Put(Pt{45.5f + Off + std::sin(A) * 1.4f, 31.95f - std::cos(A) * 1.4f}, A); W.Go(1.2f, 0, 1); ++All; In += W.At().Y > 32.4f; } Hold("Walks through it at up to 34 degrees", float(In) / float(All) * 100.f, 95.f, 100.f, "%", 0);
	Walker W; W.Put(Pt{36.45f, 30.f}, 0.5236f); W.Go(0.8f, 0, 1); Hold("Along a wall, looking 30 degrees into it", W.M().Speed, 2.9f, 3.5f, "m/s"); W.In.Yaw = 1.5708f; W.Go(0.5f, 0, 1); Check(W.V() < 0.1f, "straight into a wall he stands still");
}
static void Reach() {
	float Far = 0.f; for (float D = 0.4f; D < 2.f; D += 0.02f) { Walker W; W.Put(Pt{graymap::Bags[0].At.X, graymap::Bags[0].At.Y - D}); if (W.J->Nearby().Do == EDo::PickBag) Far = D; } Hold("Reach to a bag", Far, 1.2f, 1.35f, "m");
	Far = 0.f; for (float D = 0.4f; D < 2.f; D += 0.02f) { Walker W(false); const Door& Q = W.J->H.Map.Doors[1]; W.Put(Pt{Q.At.X, Q.At.Y - D}); if (W.J->Nearby().Do == EDo::None && W.J->bFree) W.J->bFree = false; if (W.J->Nearby().Do == EDo::OpenDoor) Far = D; } Hold("Reach to a door", Far, 1.05f, 1.2f, "m");
}
static void Hands() {
	const char* N[] = {"revolver", "pump gun", "submachine gun", "rifle", "pocket pistol", "army pistol", "double barrel", "carbine"}; static_assert(std::size(N) == size_t(EGun::Count));
	for (int G = 0; G < int(EGun::Count); ++G) { Walker W(true, 60.f, 1, EGun(G)); if (G == 0) W.J->SwitchGun(1); W.Put(Track); W.Go(0.6f, 0, 0); W.Heard.clear(); W.Go(0.2f, 0, 0, BtnFire); int Right = 0, Wrong = 0; for (const JobCue& C : W.Heard) if (C.What == EJobCue::Shot && C.Who == 0) ++(int(C.Value) == G ? Right : Wrong); Check(Right >= Guns[G].Pellets && Wrong == 0 && int(W.M().Gun[W.M().Slot]) == G, std::string("the shot names the ") + N[G]); Check(&Def(EGun(G)) == &Guns[G] && GunFrom(G) == EGun(G) && Fitted(EGun(G), Fit{}).Magazine == Guns[G].Magazine, std::string("the table finds the ") + N[G]); }
	for (int G = 0; G < int(EGun::Count); ++G) { const auto Mk = [&](float Fps, uint32_t Seed) { auto W = std::make_unique<Walker>(true, Fps, Seed, EGun(G)); if (G == 0) W->J->SwitchGun(1); W->Put(Track); return W; }; const GunDef& D = Guns[G];
		auto W = Mk(60, 1); W->Go(1.f, 0, 0); const float Hip = W->M().Spread; W->Go(0.6f, 0, 1); const float Walk = W->M().Spread; W->Go(0.6f, 0, 0, Aim); const float Sharp = W->M().Spread; W->Go(0.6f, 0, 1, Aim); const float Both = W->M().Spread; Hold((std::string("Spread of the ") + N[G] + ", standing").c_str(), Hip * 57.3f, D.Spread * 57.3f - 0.02f, D.Spread * 57.3f + 0.02f, "degrees"); Hold("  aiming", Sharp * 57.3f, D.SpreadAim * 57.3f - 0.02f, D.SpreadAim * 57.3f + 0.02f, "degrees"); Check(Walk > Hip && Both > Sharp && Both < Walk, "walking opens it, aiming closes it");
		W->Go(0.6f, 0, 0); const float T = W->Until(0, 0, Aim, [&] { return W->M().Go.Aim >= 1.f; }); Hold("  time to the eye", T, D.AimIn - 0.01f, D.AimIn + 0.03f, "s"); W->Go(0.8f, 0, 1, Run); W->Heard.clear(); const float R = W->Until(0, 1, Run | BtnFire, [&] { return W->Count(EJobCue::Shot) > 0; }, 1.f); Hold("  from the sprint to the shot", R, 0.f, D.Ready + 0.04f, "s");
		// recoil: two seeds, aiming, a whole burst; the same path within a fifth
		const int Shots = std::min(12, D.Magazine); float Path[2][12][2] = {}; for (int S = 0; S < 2; ++S) { auto Q = Mk(60, 10 + uint32_t(S)); Q->Go(0.5f, 0, 0, Aim); Q->Heard.clear(); int K = 0; float Pi = 0.f, Ya = 0.f; for (int I = 0; I < 900 && K < Shots; ++I) { const float P0 = Q->M().RecoilPitch, Y0 = Q->M().RecoilYaw, Back = std::exp(-Q->J->T.RecoilFall * Q->Dt); const int Before = Q->Count(EJobCue::Shot); Q->One(0, 0, Aim | (D.bAuto || I % 2 ? BtnFire : 0u)); if (Q->Count(EJobCue::Shot) > Before) { Pi += Q->M().RecoilPitch - P0 * Back; Ya += Q->M().RecoilYaw - Y0 * Back; Path[S][K][0] = Pi; Path[S][K][1] = Ya; ++K; } } Check(K == Shots, "the whole burst was fired"); }
		float Off = 0.f; for (int K = 0; K < Shots; ++K) Off = std::max(Off, std::hypot(Path[0][K][0] - Path[1][K][0], Path[0][K][1] - Path[1][K][1])); Hold((std::string("  climb of ") + std::to_string(Shots) + " aimed shots, held down by nobody").c_str(), Path[0][Shots - 1][0] * 57.3f, 0.5f, 25.f, "degrees", 1); Check(Off < 0.25f * Path[0][Shots - 1][0], Str("the kick is a path to learn: two bursts differ by %.0f %%", double(100.f * Off / Path[0][Shots - 1][0])));
		float Rate[3]; int I = 0; for (float Fps : {30.f, 60.f, 144.f}) { auto Q = Mk(Fps, 3); Q->J->Me.Mag[Q->J->Me.Slot] = 40; Q->Heard.clear(); float First = -1.f, Last = 0.f; int K = 0; for (int S = 0; S < int(3.f * Fps); ++S) { const int B4 = Q->Count(EJobCue::Shot); Q->One(0, 0, D.bAuto || S % 2 ? BtnFire : 0u); if (Q->Count(EJobCue::Shot) > B4) { if (First < 0.f) First = Q->Clock; else ++K; Last = Q->Clock; } } Rate[I++] = float(K) / std::max(0.01f, Last - First); } Hold("  shots a second", Rate[1], D.Rate * 0.96f, D.Rate * 1.02f, "", 2); Check(std::fabs(Rate[0] - Rate[2]) < 0.05f * D.Rate, Str("the same rate at 30 and 144 pictures: %.2f and %.2f", double(Rate[0]), double(Rate[2]))); }
	Walker W; W.Put(Track); W.Go(0.4f, 0, 0); W.Heard.clear(); W.Go(0.1f, 0, 0, BtnFire); W.Go(1.f, 0, 0); W.J->SwitchGun(1); W.Go(0.8f, 0, 0); W.Heard.clear(); W.One(0, 0, BtnFire); W.Go(0.25f, 0, 0); W.One(0, 0, BtnFire); W.Go(0.4f, 0, 0); Check(W.Count(EJobCue::Shot) == 2, "a click 0.12 s too early is kept");
	Walker S(false); S.J->bFree = false; const Door& Q = S.J->H.Map.Doors[0]; S.Put(Pt{Q.At.X, Q.At.Y - 1.55f}); S.J->bFree = false; S.In.MoveY = 1.f; S.In.Buttons = BtnUse; const auto T1 = [&](uint32_t B) { S.In.Buttons = B; S.J->Input(S.In); S.J->Tick(S.Dt); }; S.In.MoveY = 1.f; for (int K = 0; K < 5; ++K) T1(0); T1(BtnUse); for (int K = 0; K < 12; ++K) T1(0); Check(S.J->H.Map.Doors[0].bOpen, "use pressed a step before the door still opens it");
}
// ---- the same walk at every number of pictures ----
struct Bit { float For, X, Y, Turn; uint32_t B; };
static void Pictures() {
	const Bit Script[] = {{0.5f, 0, 1, 0, 0}, {0.5f, 1, 0, 0, 0}, {0.5f, -1, 1, 0, 0}, {1.f, 0, 1, 0, Run}, {0.5f, 0, 1, 0, Run | Low}, {0.5f, 0, 1, 0, Low}, {0.5f, 0, 0, 0, 0}, {0.5f, 0, 1, -1.5708f, Aim}, {1.f, 0, 1, 1.5708f, Run}, {0.5f, 1, -1, 0, 0}, {0.5f, 0, 0, 0, 0}};
	const struct { const char* Name; Pt At; float Yaw, Z; } From[] = {{"track", Track, 0.f, 0.f}, {"wall", {56.2f, 44.2f}, 0.f, 0.f}, {"doorway", {45.2f, 29.2f}, 0.f, 0.f}, {"platform", {53.55f, 42.f}, 0.f, 2.38f}, {"blocks", {40.f, 54.f}, -1.5708f, 0.f}}; float Worst = 0.f; std::string Where;
	for (const auto& F : From) { std::vector<Pt> Was; for (float Fps : {144.f, 60.f, 30.f}) { Walker W(true, Fps); W.Put(F.At, F.Yaw, F.Z); std::vector<Pt> Now; for (const Bit& Q : Script) { W.In.Yaw += Q.Turn; W.Go(Q.For, Q.X, Q.Y, Q.B); Now.push_back(W.At()); } if (Was.empty()) Was = Now; for (size_t K = 0; K < Now.size(); ++K) if (const float D = Now[K].Dist(Was[K]); D > Worst) { Worst = D; Where = std::string(F.Name) + Str(", part %.0f at %.0f pictures", double(K), double(Fps)); } } }
	Hold("30, 60 and 144 pictures a second: largest difference in place, 6.5 s, five scripts", Worst * 1000.f, 0.f, 20.f, "mm", 1); if (Worst > 0.02f) std::printf("  worst: %s\n", Where.c_str());
}
// ---- a door that stands open is solid: he meets it, slides round its edge, and is never held by it ----
static void Leaves() {
	int Met = 0, Through = 0, Held = 0; for (int K = 0; K < 6; ++K) for (float Side : {-1.f, 1.f}) for (float On : {0.35f, 0.7f}) {
		Walker W(false, 60.f); W.J->W.bShutterOpen = W.J->W.bBackOpen = true; for (Door& D : W.J->H.Map.Doors) D.bOpen = true; W.J->W.Settle(); const Leaf& L = OpenLeaf[K]; const Pt N = Pt{-L.Dir.Y, L.Dir.X} * Side, From = L.At + L.Dir * (L.Long * On) + N * 0.5f; if (!W.J->W.Free(From)) continue;
		W.Put(From, std::atan2(N.X, -N.Y)); float Near = 9.f; for (int T = 0; T < 60; ++T) { W.One(0.f, 1.f, 0); Near = std::min(Near, SegmentDistance(W.At(), L.At, L.At + L.Dir * L.Long)); } ++Met; Through += Near < 0.2f;
		const Pt P = W.At(); bool bOut = false; for (float A = 0.f; A < 6.3f && !bOut; A += 0.5f) { W.In.Yaw = A; W.Go(0.5f, 0, 1); bOut = P.Dist(W.At()) > 0.5f; } Held += !bOut; }
	Check(Met >= 8, "open doors tried from both sides"); Check(Through == 0, "no walking through a door that stands open"); Check(Held == 0, "never held by an open door"); if (Met < 8 || Through || Held) std::printf("  open doors: %d tried, %d walked through, %d held\n", Met, Through, Held);
}
// ---- doors that move: a leaf never passes through him, never throws him or itself about, and opens for him from both sides ----
static void Swinging() {
	int Slow = 0, Hit = 0, Jumps = 0, Shut = 0; float Near = 9.f, Turn = 0.f;
	for (int K = 0; K < 4; ++K) for (float Side : {-1.f, 1.f}) { // he opens it and walks on at once: the way must be clear
		Walker W(false, 60.f); World& Q = W.J->W; const Hinge& H = Hinges[K]; const Leaf& L = OpenLeaf[K]; const Pt N = Pt{-H.Shut.Y, H.Shut.X} * Side, Mid = L.At + H.Shut * (L.Long * 0.52f); Q.Settle(); W.Put(Q.Nearest(Mid + N * 0.6f), std::atan2(N.X, -N.Y)); if (K < 3) Q.Shop.Doors[size_t(K)].bOpen = true; else Q.bBackOpen = true;
		const Pt From = W.At(); W.Go(0.75f, 0, 1); if ((W.At() - From).X * N.X + (W.At() - From).Y * N.Y > -1.3f) { ++Slow; std::printf("  door %d side %.0f: he came only %.2f m\n", K, double(Side), double(-((W.At() - From).X * N.X + (W.At() - From).Y * N.Y))); } W.Go(1.5f, 0, 1); if (std::fabs(Q.Shop.Ajar[size_t(K)]) < 0.8f * H.Back) ++Shut; }
	for (uint32_t Seed = 1; Seed <= 6; ++Seed) { // wild feet round every door while the doors open and shut
		Walker W(false, 60.f, Seed); World& Q = W.J->W; Q.bShutterOpen = Q.bBackOpen = true; Q.Settle(); Dice R(Seed * 31u); const Pt Place[] = {{-3.2f, 6.f}, {3.2f, 7.6f}, {-.5f, 7.8f}, {2.75f, 10.2f}, {2.2f, .8f}, {2.75f, 11.9f}}; float Left = 0.f, X = 0.f, Y = 0.f, Yaw = 0.f; int Flip = 20;
		for (int T = 0; T < 60 * 50; ++T) { if (T % 500 == 0) W.Put(Q.Nearest(Place[(size_t(T / 500) + Seed) % 6])); if ((Left -= W.Dt) < 0.f) { Left = R.In(0.05f, 0.7f); X = R.In(-1.f, 1.f); Y = R.In(-0.4f, 1.4f); Yaw = R.In(-5.f, 5.f); if (R.Unit() < 0.2f) X = Y = 0.f; }
			if (--Flip < 0) { Flip = int(R.In(8.f, 70.f)); const int K = R.Below(5); bool& B = K < 3 ? Q.Shop.Doors[size_t(K)].bOpen : K == 3 ? Q.bBackOpen : Q.bShutterOpen; B = !B; }
			const auto Was = Q.Shop.Ajar; const Pt Old = W.At(); W.In.Yaw += Yaw * W.Dt; W.One(X, Y, R.Unit() < 0.3f ? Run : 0u); const float Way = Old.Dist(W.At());
			for (int K = 0; K < 6; ++K) { const float A = Q.Shop.Ajar[size_t(K)]; const Leaf& L = OpenLeaf[K]; const Pt D = Room::LeafDir(K, A), P = W.At(); const float G = SegmentDistance(P, L.At, L.At + D * L.Long), Moved = std::fabs(A - Was[size_t(K)]); if (P.Dist(L.At) > 0.34f && (A != 0.f || Moved > 0.f)) { Near = std::min(Near, G); Hit += G < 0.12f; } Turn = std::max(Turn, Moved); if (Moved > 0.20f + Way / std::max(0.25f, P.Dist(L.At)) * 1.6f) std::printf("  leaf %d from %.2f to %.2f, he at %.2f %.2f moved %.3f, open %d\n", K, double(Was[size_t(K)]), double(A), double(P.X), double(P.Y), double(Way), int(Q.Wants(K))); Jumps += Moved > 0.20f + Way / std::max(0.25f, P.Dist(L.At)) * 1.6f; }
		} }
	Check(Slow == 0, "a door that he opens is out of his way when he walks on"); Check(Shut == 0, "a door that he walks through stays open"); Check(Hit == 0, Str("no leaf swings through him: %.0f pictures, nearest %.3f m", double(Hit), double(Near))); Check(Jumps == 0, Str("no leaf jumps: %.0f times, most %.2f rad in a picture", double(Jumps), double(Turn)));
}
// ---- wild hands: never in a wall, never stuck, never broken ----
static void Wild() {
	long Steps = 0; int Bad = 0, Stuck = 0; float Jump = 0.f; for (int Place = 0; Place < 3; ++Place) for (uint32_t Seed = 1; Seed <= 4; ++Seed) {
		Walker W(Place == 0, 60.f, Seed); if (Place) { W.J->W.bShutterOpen = W.J->W.bBackOpen = true; for (Door& D : W.J->H.Map.Doors) D.bOpen = true; W.J->W.Settle(); } const Pt Start = Place == 0 ? Pt{38.2f + float(Seed) * 4.f, 30.f} : Place == 1 ? Pt{2.2f, 1.5f} : Pt{12.f, -2.2f}; W.Put(W.J->W.Nearest(Start)); Dice R(Seed * 77u + uint32_t(Place)); float Left = 0.f, X = 0.f, Y = 0.f, Turn = 0.f; uint32_t B = 0;
		for (int K = 0; K < 60 * 60; ++K, ++Steps) { if ((Left -= W.Dt) < 0.f) { Left = R.In(0.05f, 1.2f); X = R.In(-1.3f, 1.3f); Y = R.In(-0.6f, 1.6f); X = std::fabs(X) < 0.4f ? 0.f : X; Turn = R.In(-3.f, 3.f); B = (R.Unit() < 0.6f ? Run : 0u) | (R.Unit() < 0.25f ? Low : 0u) | (R.Unit() < 0.15f ? Aim : 0u); }
			W.In.Yaw += Turn * W.Dt; W.Dt = K % 400 < 200 ? 1.f / 60.f : R.In(0.002f, 0.05f); const Pt Old = W.At(); W.One(X, Y, B); const Hero& M = W.M(); Jump = std::max(Jump, Old.Dist(W.At()) / W.Dt);
			if (!std::isfinite(M.At.X + M.At.Y + M.Z + M.EyeH + M.V.X) || (M.Climb == 0.f && !W.J->W.Fits(M.Go.Pos, M.Z, 1.f, World::Body - 0.03f))) { if (++Bad < 4) std::printf("  in a wall at %.2f %.2f z %.2f place %d seed %u\n", double(M.At.X), double(M.At.Y), double(M.Z), Place, Seed); } }
		bool bOut = false; for (float A = 0.f; A < 6.3f && !bOut; A += 0.4f) { const Pt P = W.At(); W.Dt = 1.f / 60.f; W.In.Yaw = A; W.Go(0.5f, 0, 1); bOut = P.Dist(W.At()) > 0.5f; } Stuck += !bOut; }
	Check(Bad == 0, "never inside a wall"); Check(Stuck == 0, "never stuck"); Hold("Fastest he ever gets with wild hands, 12 minutes", Jump, 5.f, 9.f, "m/s"); (void)Steps;
}
// ---- tunings ----
static void Compare() {
	struct Tuning { const char* Name; MoveTune T; }; std::vector<Tuning> All; MoveTune T; All.push_back({"thief (chosen)", T});
	T = MoveTune{}; T.Push = T.PushRun = T.Stop = T.StopRun = 20.f; T.Turn = T.TurnRun = 20.f; T.Ease = T.Kick = 0.f; T.CornerRun = T.Corner = 0.f; T.Gravity = 9.8f; All.push_back({"even", T});
	T = MoveTune{}; T.Push = T.PushRun = T.Stop = T.StopRun = 90.f; T.Turn = T.TurnRun = 200.f; T.Ease = 0.f; All.push_back({"snap", T}); T = MoveTune{}; T.Push = 11.f; T.PushRun = 4.5f; T.Stop = 10.f; T.StopRun = 8.f; T.Turn = 13.f; T.TurnRun = 9.f; T.Kick = 0.3f; All.push_back({"heavy", T});
	std::vector<std::vector<std::string>> Out; std::vector<std::string> Head{"Measured", "", "", "", ""}; const char* Names[] = {"First picture, mm", "Time to full walk, s", "Time to full sprint, s", "Stops from a walk after, m", "Stops from a sprint after, m", "Peek out 0.8 m and back, s", "Drift in a right angle at a sprint, m", "Slalom round six posts 2.5 m apart, best clean run, s", "  clean runs of 63, %", "Hardest push on the eye while walking, m/s2", "Hardest push on the eye while sprinting, m/s2"}; for (const char* N : Names) Out.push_back({N});
	std::string Trace = "| s | "; std::vector<std::string> Lines(17); 
	for (size_t I = 0; I < All.size(); ++I) { Walker W; W.J->T.Move = All[I].T; std::vector<float> V; Head[I + 1] = All[I].Name; Trace += std::string(All[I].Name) + " | ";
		W.Put(Track); W.One(0, 1); V.push_back((W.At().Y - Track.Y) * 1000.f); W.Put(Track); V.push_back(W.Until(0, 1, 0, [&] { return W.V() > 3.49f; })); W.Put(Track); V.push_back(W.Until(0, 1, Run, [&] { return W.V() > 5.89f; }));
		W.Put(Track); W.Go(1.f, 0, 1); Pt P = W.At(); W.Go(0.8f, 0, 0); V.push_back(P.Dist(W.At())); W.Put(Track); W.Go(1.5f, 0, 1, Run); P = W.At(); W.Go(1.f, 0, 0); V.push_back(P.Dist(W.At()));
		{ W.Put(Pt{38.2f, 40.f}); float S = 0.f; int Part = 0; const float X0 = W.At().X; while (S < 3.f && Part < 3) { const float X = W.At().X - X0, Vx = W.M().V.X, Brake = Vx * Vx / (2.f * All[I].T.Stop); W.One(Part == 0 ? 1.f : Part == 1 ? -1.f : 0.f, 0); S += W.Dt; if (Part == 0 && X + Brake > 0.8f) Part = 1; if (Part == 1 && X - Brake < 0.f && Vx < 0.f) Part = 2; if (Part == 2 && W.V() == 0.f) Part = 3; } V.push_back(S); }
		{ W.Put(Pt{42.5f, 57.f}, -1.5708f); W.Go(1.f, 0, 1, Run); P = W.At(); W.In.Yaw = 3.14159f; float Wide = 0.f; for (int K = 0; K < 50; ++K) { W.One(0, 1, Run); Wide = std::max(Wide, W.At().X - P.X); } V.push_back(Wide); }
		{ float Best = 99.f; int Clean = 0, N = 0; for (float Early = 0.f; Early < 1.7f; Early += 0.2f) for (float Side = 0.5f; Side < 1.15f; Side += 0.1f) { W.Put(Pt{70.f, 54.f}, -1.5708f); float S = 0.f; int Post = 0; bool bHit = false; // somebody who knows the course: aims beside each post and turns to the next one early
			while (S < 8.f && W.At().X < 87.f) { const float X = 74.f + 2.5f * float(std::min(Post, 5)); const Pt Q = Post < 6 ? Pt{X, 54.f + (Post % 2 ? -Side : Side)} : Pt{90.f, 54.f}; W.In.Yaw += std::clamp(WrapAngle(YawOf(Q - W.At()) - W.In.Yaw), -6.f * W.Dt, 6.f * W.Dt); W.One(0, 1, Run); S += W.Dt; for (int K = 0; K < 6; ++K) { const Pt C{74.f + 2.5f * float(K), 54.f}; const Pt D = W.At() - C; bHit |= Len(D) < 0.4f || (std::fabs(D.X) < 0.06f && (D.Y > 0.f) == (K % 2 == 1)); } if (Post < 6 && W.At().X > X - Early) ++Post; } ++N; if (!bHit && S < 8.f) { ++Clean; Best = std::min(Best, S); } } V.push_back(Best); V.push_back(100.f * float(Clean) / float(N)); }
		for (uint32_t B : {0u, Run}) { W.Put(Track); float Most = 0.f; Pt Old = W.M().V; const auto Feel = [&] { Most = std::max(Most, Len(W.M().V - Old) / W.Dt); Old = W.M().V; }; for (int K = 0; K < 90; ++K) { W.One(0, 1, B); if (K) Feel(); else Old = W.M().V; } for (int K = 0; K < 40; ++K) { W.One(0, 0); Feel(); } V.push_back(Most); }
		for (size_t K = 0; K < V.size(); ++K) Out[K].push_back(Str(K == 0 || K >= 8 ? "%.0f" : "%.2f", double(V[K])));
		W.Put(Track); for (size_t K = 0; K < Lines.size(); ++K) { if (Lines[K].empty()) Lines[K] = Str("| %.1f | ", double(K) * 0.1); Lines[K] += Str("%.2f | ", double(W.At().Y - Track.Y)); W.Go(0.1f, 0, K < 8 ? 1.f : 0.f, K < 8 ? Run : 0u); } }
	std::printf("\n| %s | %s | %s | %s | %s |\n|---|---|---|---|---|\n", Head[0].c_str(), Head[1].c_str(), Head[2].c_str(), Head[3].c_str(), Head[4].c_str()); for (auto& L : Out) { for (auto& S : L) if (S == "99.00") S = "none"; std::printf("| %s | %s | %s | %s | %s |\n", L[0].c_str(), L[1].c_str(), L[2].c_str(), L[3].c_str(), L[4].c_str()); }
	std::printf("\nPlace in metres, sprint held for 0.8 s, then nothing:\n\n%s\n|---|---|---|---|---|\n", Trace.c_str()); for (const std::string& L : Lines) std::printf("%s\n", L.c_str());
}

static void Shut() { // four cars in the road stand round him. He gets out where a man can squeeze through, and through no car
	constexpr Pt Mid{18.f, -10.1f};
	for (const float Gap : {0.56f, 0.42f, 0.2f}) for (const float X : {0.f, 1.6f}) {
		Walker W(false); W.Put(Mid + Pt{X, 0.f}); const float Y = 0.32f + 0.96f, Q = 2.66f + Gap + 0.96f; W.J->W.Rolls(1, {{Mid + Pt{0.f, Y}, {1.f, 0.f}, 0, true}, {Mid - Pt{0.f, Y}, {1.f, 0.f}, 0, true}, {Mid + Pt{Q, 0.f}, {0.f, 1.f}, 0, true}, {Mid - Pt{Q, 0.f}, {0.f, 1.f}, 0, true}});
		W.Go(4.f, 1, 0); W.Go(5.f, 0.15f, 1); const float Far = std::fabs(W.At().Y - Mid.Y); Check((Far > 2.f) == (Gap > 0.3f), Str("shut in by four cars, gaps of %.2f m: gets %.2f m away", double(Gap), double(Far))); Check(!W.J->W.Rolled(W.At(), 0.f, 1.7f, 0.11f), "he is in no car");
	}
	Walker W(false); W.Put(Mid); W.J->W.Rolls(1, {{Mid + Pt{0.f, 2.f}, {1.f, 0.f}, 0, true}}); W.Go(5.f, 0, 1); Check(W.At().Y > Mid.Y + 0.6f && !W.J->W.Rolled(W.At(), 0.f, 1.7f, World::Body - 0.005f), "leaning on one car he keeps his distance");
}
int main(int C, char** A) {
	const bool bTable = C > 1 && !std::strcmp(A[1], "table"); if (C > 1 && !std::strcmp(A[1], "compare")) { Compare(); return 0; }
	Speeds(); Weight(); Posture(); Slides(); Climbs(); Falls(); Leans(); Bags(); Corners(); Reach(); Hands(); Pictures(); Leaves(); Swinging(); Shut(); Wild();
	if (!bTable) std::printf("player_tests: %d passed, %d failed\n\n", Passed, Failed);
	std::printf("| Player | Measured | Must stay in |\n|---|---|---|\n"); for (const Row& R : Table) std::printf("| %s | %s | %s |\n", R.Name.c_str(), R.Got.c_str(), R.Must.c_str());
	return Failed != 0;
}
