#include "../Source/NickelRain/Core/NRSave.h"
#include "../Source/NickelRain/Core/NRSafe.h"
#include "../Source/NickelRain/Core/NRSenses.h"
#include <cstdio>
using namespace nr;
static int Pass, Fail;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static void Gossip() {
	GossipNet N; N.Add(1, 0, 10); N.Add(2, -1, -1); N.Add(3, 1, 11); N.Add(4, 1, -1);
	N.Witness(1, EFact::EntrySkylight, 7);
	T(N.Counters(0).count(ECounter::LockedSkylights)); T(N.Counters(1).empty());
	T(N.Phone(1, 2) == 0); T(N.Meet(1, 2) == 1); T(N.Meet(1, 2) == 0); T(N.Counters(1).empty());
	T(N.Meet(2, 4) == 1); T(N.Counters(1).count(ECounter::LockedSkylights)); T(N.Find(4)->Knows[EFact::EntrySkylight].Hops == 2);
	T(N.Find(4)->Knows[EFact::EntrySkylight].HeistId == 7);
	N.Witness(1, EFact::UsedGas, 7); N.CutLine(11); T(N.Phone(1, 3) == 0); N.RepairLine(11); T(N.Phone(1, 3) == 2);
	N.Witness(2, EFact::SawFace, 8); N.Silence(2); T(N.Meet(2, 3) == 0); T(!N.Find(3)->Knows.count(EFact::SawFace));
	T(N.Meet(3, 3) == 0); T(N.Meet(3, 99) == 0);
	N.PassTime(72); T(std::fabs(N.Find(1)->Knows[EFact::UsedGas].Confidence - .5f) < .001f);
	N.PassTime(500); T(N.Find(1)->Knows.empty());
	GossipNet C; for (int i = 0; i < 12; ++i) C.Add(i); C.Witness(0, EFact::SawFace, 1);
	for (int i = 0; i < 11; ++i) C.Meet(i, i + 1);
	T(C.Find(7)->Knows.size() == 1); T(C.Find(11)->Knows.empty()); // stories die out
}
static void Senses() {
	Sight S; S.Distance = 8; float Lit = Visibility(S); S.Light = 0; T(Visibility(S) < Lit * .2f);
	S.bBlocked = true; T(Visibility(S) == 0); S = {}; S.Distance = 1; S.Light = 0; T(Visibility(S) >= .8f);
	S.AngleDeg = 170; T(Visibility(S) == 0); S = {}; S.Distance = 30; T(Visibility(S) == 0);
	T(Audibility(10, 5, 0, 0) > Audibility(10, 5, 0, 1)); T(Audibility(10, 5, 2, 0) == 0); T(Audibility(0, 0, 0, 0) == 0);
	Suspicion G; for (int i = 0; i < 600; ++i) G.Tick(1 / 60.f, 0, 1); T(G.Mind == EMind::Searching);
	for (int i = 0; i < 60; ++i) G.Tick(1 / 60.f, .8f, 0); T(G.Mind == EMind::Alarmed);
	for (int i = 0; i < 60 * 5; ++i) G.Tick(1 / 60.f, 0, 0); T(G.Mind == EMind::Alarmed);
	for (int i = 0; i < 60 * 60; ++i) G.Tick(1 / 60.f, 0, 0); T(G.Mind == EMind::Calm); T(G.Level == 0);
}
static void To(SafeLock& L, int N, int D) { do L.Turn(D); while (L.At() != N); }
static void Safe() {
	SafeLock L({30, 80, 15}); To(L, 30, 1); To(L, 80, -1); T(L.Progress() == 1); To(L, 15, 1); T(L.Progress() == 2); T(L.TryHandle());
	SafeLock B({30, 80, 15}); To(B, 31, 1); To(B, 80, -1); To(B, 15, 1); T(!B.TryHandle()); T(B.Progress() == 0);
	SafeLock W({30, 80}); To(W, 24, 1); float A = W.Whisper(); To(W, 29, 1); T(W.Whisper() > A); To(W, 28, -1); T(W.Whisper() == 0);
	SafeLock H({30, 80}); To(H, 29, 1); T(H.Turn(1) == SafeLock::EEvent::Gate);
	SafeLock E; T(E.Turn(1) == SafeLock::EEvent::None); T(!E.TryHandle()); T(E.Whisper() == 0);
	// every combination can be opened purely by ear
	int Opened = 0, Tried = 0;
	for (int a = 3; a < 100; a += 7) for (int b = 1; b < 100; b += 9) { if (a == b) continue; ++Tried;
		SafeLock S({a, b}); for (int Dir : {1, -1}) { int G = 0; do S.Turn(Dir); while (S.Whisper() < 1.f && G++ < 300); } Opened += S.TryHandle(); }
	T(Opened == Tried); if (Opened != Tried) std::printf("by ear %d/%d\n", Opened, Tried);
}
static GadgetWorld Room() { GadgetWorld W; W.FuseBoxes[1] = {10, 0}; Foe F; F.Id = 1; F.Circuit = 1; W.Foes[1] = F; return W; }
static void Run(GadgetWorld& W) { for (int i = 0; i < 1200; ++i) W.Step(1 / 60.f); }
static void Gadgets() {
	GadgetWorld W = Room(); int Gas = W.Place(EGadget::SleepGas, {6, 1}); W.Place(EGadget::Tripwire, {5, 0}, Gas);
	int J = W.Place(EGadget::FuseJumper, {10, 0}, 0, 1); W.Trigger(J); T(W.DarkCircuits[1]); T(!W.Foes[1].bDown); Run(W); T(W.Foes[1].bDown);
	T(W.Foes[1].At.X < 6); // stopped by the wire, not at the box
	W = Room(); W.Foes[1].bMask = true; Gas = W.Place(EGadget::SleepGas, {6, 1}); W.Place(EGadget::Tripwire, {5, 0}, Gas);
	W.Trigger(W.Place(EGadget::FuseJumper, {10, 0}, 0, 1)); Run(W); T(!W.Foes[1].bDown);
	W = Room(); W.Foes[1].bChecksWires = true; W.Place(EGadget::SpringTrap, {5, 0}); W.Trigger(W.Place(EGadget::NoiseMaker, {9, 0})); Run(W);
	T(!W.Foes[1].bDown); T(std::fabs(W.Foes[1].At.X - 9) < .01f);
	W = Room(); W.Foes[1].bIgnoresNoise = true; W.Trigger(W.Place(EGadget::Decoy, {5, 0})); T(W.Log.back().What == EHappening::Wasted);
	W = Room(); int A = W.Place(EGadget::Tripwire, {50, 0}); int B = W.Place(EGadget::Tripwire, {51, 0}, A); W.Gadgets[A].LinkedTo = B; W.Trigger(A); T(W.Log.size() == 2);
	W = Room(); W.Place(EGadget::SpringTrap, {.5f, 0}); W.Trigger(W.Place(EGadget::Magnet, {2, 0})); T(W.Foes[1].bDown);
	W = Room(); W.Place(EGadget::Tripwire, {5, 0}); W.Trigger(W.Place(EGadget::NoiseMaker, {9, 0})); W.Step(10.f); T(W.Foes[1].bDown); // huge frame cannot skip a wire
	W.Trigger(999);
}
static void Saves() {
	SaveGame G; G.Cash = 1250; G.Heat = .3f; G.VaultsRobbed = {0, 3}; G.Stock[2] = 4; G.Level[7] = 2; G.Memory[5][EFact::SawFace] = Rumour{EFact::SawFace, .64f, 2, 3};
	std::string S = WriteSave(G); SaveGame R; T(ReadSave(S, R)); T(WriteSave(R) == S); T(R.Memory[5][EFact::SawFace].Hops == 2);
	SaveGame K; K.Cash = 77; int Bad = 0;
	for (size_t i = 0; i < S.size(); ++i) { std::string X = S; X[i] = X[i] == '9' ? '1' : '9'; Bad += ReadSave(X, K) && X != S; } T(Bad == 0); T(K.Cash == 77);
	for (size_t i = 0; i < S.size(); ++i) Bad += ReadSave(S.substr(0, i), K); T(Bad == 0); T(!ReadSave("", K));
}
int main() { Gossip(); Senses(); Safe(); Gadgets(); Saves(); std::printf("core: %d passed, %d failed\n", Pass, Fail); return Fail != 0; }
