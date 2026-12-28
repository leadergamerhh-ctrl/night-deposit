// Plays the pawnshop job over and over and reports what happened. Usage: heist_sim [runs per row] [level 0-2] [way 0-2]  or  heist_sim 1 --trace seed style way level
#include "heist_bot.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
using namespace nr;

struct Tally { int Placed = 0, Fired = 0, Downed = 0, Runs = 0, Clean = 0, Out = 0, Caught = 0, Stuck = 0, Rich = 0, Seen = 0; float Time = 0.f, Cash = 0.f; };
static const char* TaskName[] = {"patrol", "look", "search", "chase", "phone", "fuse", "down"};

static std::map<std::string, int> Spots; // what the thief was doing when first seen
static bool Finite(const Heist& H) { for (const Guard& G : H.Guards) if (!std::isfinite(G.At.X + G.At.Y + G.Face.X)) return false; return std::isfinite(H.Wren.At.X + H.Wren.At.Y); }

static void Play(uint32_t Seed, EHardness D, const Plan& P, Tally& T, bool bTrace = false) {
	Heist H(Seed, D, P.Bag); Bot B(H, P, Seed);
	const float Dt = 0.05f; float Next = 0.f; bool bSpotted = false;
	while (!H.Over() && H.Clock < 900.f) {
		B.Tick(Dt); H.Tick(Dt);
		for (const Cue& C : H.Cues) { if (C.What == ECue::Spotted) { if (!bSpotted) ++Spots[std::string(B.Doing) + (H.Wren.Busy == EAct::None ? "" : " (busy)")]; bSpotted = true; } T.Placed += C.What == ECue::GadgetPlaced; T.Fired += C.What == ECue::GadgetFired; T.Downed += C.What == ECue::GuardDown; }
		if (bTrace) for (const Cue& C : H.Cues) if (C.What != ECue::DialTick && C.What != ECue::Hum) printf("   %.1f cue %d who %d\n", H.Clock, int(C.What), C.Who);
		H.Cues.clear();
		if (!Finite(H)) { printf("BROKEN NUMBERS seed %u\n", Seed); std::exit(1); }
		if (bTrace && H.Clock > Next) { Next = H.Clock + 2.f; const Guard& G = H.Guards[0]; printf("%5.1f me %.1f,%.1f %-26s guard %.1f,%.1f %s sus %.2f light %.2f safe %d\n", H.Clock, H.Wren.At.X, H.Wren.At.Y, B.Doing, G.At.X, G.At.Y, TaskName[int(G.Task)], G.Mind.Level, H.LightOnThief(), H.Safe.Progress()); }
	}
	++T.Runs; T.Time += H.Clock; T.Cash += H.Stage == EStage::Escaped ? float(H.Wren.Cash) : 0.f;
	if (H.Stage == EStage::Escaped) ++T.Out;
	if (H.Stage == EStage::Escaped && H.bSafeOpened && H.Wren.Cash > 0) ++T.Rich;
	if (H.Stage == EStage::Caught) ++T.Caught;
	if (bSpotted) ++T.Seen;
	if (!H.Over()) { ++T.Stuck; printf("DEAD END seed %u difficulty %d way %d at %.1f,%.1f doing %s\n", Seed, int(D), int(P.Way), H.Wren.At.X, H.Wren.At.Y, B.Doing); }
}

int main(int Argc, char** Argv) {
	const int N = Argc > 1 ? std::max(1, atoi(Argv[1])) : 40;
	const EGadget W = EGadget::Tripwire, G = EGadget::SleepGas, S = EGadget::SpringTrap, O = EGadget::NoiseMaker, D = EGadget::Decoy, K = EGadget::Smoke, M = EGadget::Magnet;
	struct Style { const char* Name; Plan P; };
	const Style Styles[] = {
		{"no gadgets", {EWay::BackDoor, {}, false, false, false, false, 0.8f}},
		{"noise + decoy", {EWay::BackDoor, {O, D, O}, false, false, false, false, 0.8f}},
		{"tripwire + gas", {EWay::BackDoor, {W, G}, false, false, false, false, 0.8f}},
		{"spring traps", {EWay::BackDoor, {S, S}, false, false, false, false, 0.8f}},
		{"smoke + magnet", {EWay::BackDoor, {K, K, M}, false, false, false, false, 0.8f}},
		{"cut line, dark", {EWay::BackDoor, {D}, true, true, false, false, 0.8f}},
		{"takedowns", {EWay::BackDoor, {O}, true, false, true, false, 0.8f}},
		{"reckless", {EWay::BackDoor, {}, false, false, false, true, 0.5f}},
	};
	if (Argc > 3 && !strcmp(Argv[2], "--trace")) { Tally T; Plan P = Styles[Argc > 4 ? atoi(Argv[4]) : 0].P; P.Way = EWay(Argc > 5 ? atoi(Argv[5]) : 0); Play(uint32_t(atoi(Argv[3])), EHardness(Argc > 6 ? atoi(Argv[6]) : 1), P, T, true); return 0; }
	static const char* Hard[] = {"easy", "normal", "hard"}; static const char* WayName[] = {"back door", "skylight", "grate"};
	int Stuck = 0, Total = 0;
	printf("%-8s %-16s %-10s %6s %6s %6s %6s %6s %6s %6s\n", "level", "style", "way in", "robbed", "caught", "seen", "time", "placed", "fired", "downed");
	const int Only = Argc > 2 ? atoi(Argv[2]) : -1;
	for (int H = 0; H < 3; ++H) if (Only < 0 || Only == H) for (const Style& St : Styles) for (int V = 0; V < 3; ++V) if (Argc < 4 || atoi(Argv[3]) == V) {
		Tally T; Plan P = St.P; P.Way = EWay(V);
		for (int R = 0; R < N; ++R) Play(uint32_t(1 + R + 1000 * V), EHardness(H), P, T);
		Stuck += T.Stuck; Total += T.Runs; const float Q = 100.f / float(T.Runs);
		printf("%-8s %-16s %-10s %5.0f%% %5.0f%% %5.0f%% %5.0fs %6.1f %6.1f %6.1f\n", Hard[H], St.Name, WayName[V], float(T.Rich) * Q, float(T.Caught) * Q, float(T.Seen) * Q, T.Time / float(T.Runs), float(T.Placed) / float(T.Runs), float(T.Fired) / float(T.Runs), float(T.Downed) / float(T.Runs));
	}
	for (const auto& Q : Spots) printf("first seen while %s: %d\n", Q.first.c_str(), Q.second);
	printf("%d heists, %d dead ends\n", Total, Stuck);
	return Stuck ? 1 : 0;
}
