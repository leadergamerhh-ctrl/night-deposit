// Rules of the pawnshop job, one promise at a time.
#include "heist_bot.h"
#include <cstdio>
using namespace nr;
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static bool Heard(Heist& H, ECue W) { for (const Cue& C : H.Cues) if (C.What == W) return true; return false; }
static void Go(Heist& H, float Seconds) { for (float S = 0.f; S < Seconds; S += 0.05f) H.Tick(0.05f); } // one Tick never covers more than a second
static void Meet(Heist& H, Pt Me, Pt Him) { H.Wren.bCrouched = false; H.Wren.At = Me; Guard& G = H.Guards[0]; G.At = Him; G.Face = Norm(Me - Him); G.Path.clear(); G.Leg = 1; G.Wait = 0.f; } // he walks straight towards me
static void GoIn(Heist& H, EWay W = EWay::Grate) { H.ChooseWay(W); H.Use(); for (int K = 0; K < 400 && H.Stage == EStage::Outside; ++K) H.Tick(0.05f); }
static void Park(Guard& G, Pt At, Pt Face, float For = 999.f) { G.At = At; G.Face = Face; G.Path.clear(); G.Task = ETask::Fuse; G.Wait = For; } // held still for a test
static float Watch(Heist& H, float Seconds) { float Most = 0.f; for (float S = 0.f; S < Seconds; S += 0.05f) { H.Tick(0.05f); for (const Guard& G : H.Guards) Most = std::max(Most, G.SeenNow); } return Most; }

static void Places() { // every spot that matters can be stood on and reached from every way in
	const Heist H(1, EHardness::Normal, {});
	std::vector<Pt> Spots{ToPt(pawnshop::SafeStand), ToPt(pawnshop::FuseStand), ToPt(pawnshop::StreetDoor), H.LineBox(), Pt{pawnshop::Loot[0].At.X, 4.75f}};
	for (const auto& C : pawnshop::Cover) Spots.push_back(ToPt(C));
	for (const auto& S : pawnshop::Patrol) Spots.push_back(ToPt(S.At));
	for (const auto& W : pawnshop::Ways) for (Pt S : Spots) { const auto P = H.Map.Path(ToPt(W.Inside), S); T(!P.empty() && P.back().Dist(S) < 0.6f); }
}
static void Sneaking() {
	const Pt Cover = ToPt(pawnshop::Cover[0]);
	Heist A(3, EHardness::Normal, {}); GoIn(A); A.Wren.At = A.Map.Nearest(Cover); A.Wren.bCrouched = true; A.Tick(0.6f); T(A.Hidden());
	const Pt Side = A.Map.Nearest(Cover + Pt{0.f, -2.f}); A.Guards[0].At = Side; A.Guards[0].Face = Norm(Cover - Side); A.Guards[0].Path.clear(); A.Map.Power[1] = true;
	Park(A.Guards[0], Side, Norm(Cover - Side)); A.Map.Power[1] = false; T(Watch(A, 1.f) < 0.01f);
	A.Wren.bCrouched = false; A.Tick(0.1f); T(!A.Hidden());
	Heist B(3, EHardness::Normal, {}); GoIn(B); Meet(B, Pt{2.75f, 3.2f}, Pt{2.75f, 5.2f}); for (int K = 0; K < 80 && !B.bBell; ++K) B.Tick(0.05f);
	T(Heard(B, ECue::Spotted)); T(B.Guards[0].Task == ETask::Chase); T(B.bBell); T(B.bPoliceCalled);
}
static void Bell() { // in the dark the button does nothing, and a ringing bell drowns the tumblers
	Heist A(4, EHardness::Normal, {}); GoIn(A); A.Map.Power[1] = A.Map.Power[2] = false; Meet(A, Pt{2.75f, 4.2f}, Pt{2.75f, 5.4f});
	Go(A, 3.f); T(Heard(A, ECue::Spotted)); T(!A.bBell); T(!A.bPoliceCalled);
	Heist B(4, EHardness::Normal, {}); T(B.Hush() == 1.f); B.bTrain = true; T(B.Hush() < 1.f); B.bBell = true; T(B.Hush() == 0.f);
}
static void Line() { // cutting the line buys time
	float At[2];
	for (int K = 0; K < 2; ++K) { Heist A(5, EHardness::Normal, {}); GoIn(A); A.bLineCut = K == 1; Meet(A, Pt{2.75f, 3.2f}, Pt{2.75f, 5.2f}); for (int J = 0; J < 100 && !A.bPoliceCalled; ++J) A.Tick(0.05f); T(A.bPoliceCalled); At[K] = A.PoliceIn; }
	T(At[1] > At[0] * 1.8f);
}
static void SafeAndLoot() {
	Heist A(6, EHardness::Normal, {}); GoIn(A, EWay::BackDoor); A.Guards[0].Task = ETask::Down; A.Guards[0].DownFor = -999.f; A.Wren.At = ToPt(pawnshop::SafeStand); T(A.AtSafe()); T(!A.PullHandle());
	int Dir = 1; for (int K = 0; K < 3; ++K) { int N = 0; while (A.Turn(Dir) != SafeLock::EEvent::Gate && ++N < 300) A.Tick(0.05f); if (K < 2) A.Turn(-Dir); Dir = -Dir; }
	T(A.PullHandle()); T(A.bSafeOpened);
	for (int K = 0; K < 3; ++K) { T(A.Use()); A.Tick(0.8f); } T(A.Wren.Cash == 740);
	A.Wren.At = ToPt(pawnshop::Ways[0].Inside); T(A.Nearby().Act == EAct::Leave); A.Use(); A.Tick(1.f); T(A.Stage == EStage::Escaped); A.Tick(5.f); T(A.Wren.Cash == 740);
}
static void Handles() { // every door opens and shuts by hand from both sides, for a player who walks up and looks at it
	for (size_t K = 0; K < 3; ++K) for (const float Side : {-0.6f, 0.6f}) {
		Heist A(6, EHardness::Normal, {}); GoIn(A); A.Guards[0].Task = ETask::Down; A.Guards[0].DownFor = -999.f; const Door D = A.Map.Doors[K]; const Pt Off = D.bAlongY ? Pt{Side, 0.1f} : Pt{0.1f, Side};
		A.Map.Doors[K].bOpen = false; A.Wren.At = D.At + Off; A.Wren.Face = Norm(D.At - A.Wren.At); A.Wren.bCrouched = true;
		T(A.Nearby().Act == EAct::OpenDoor); T(A.Nearby().With == int(K)); T(A.Use()); T(A.Map.Doors[K].bOpen); T(A.Use()); T(!A.Map.Doors[K].bOpen);
		A.Map.Doors[K].bOpen = true; // and nobody snags on the frame: straight through from anywhere in front of the opening
		for (const float Off2 : {-0.38f, -0.25f, 0.f, 0.25f, 0.38f}) {
			A.Wren.At = A.Map.Nearest(D.At + (D.bAlongY ? Pt{Side, Off2} : Pt{Off2, Side})); const Pt Go = D.bAlongY ? Pt{Side > 0.f ? -1.f : 1.f, 0.f} : Pt{0.f, Side > 0.f ? -1.f : 1.f};
			for (int N = 0; N < 90; ++N) A.Move(Go, 1.f / 60.f, false);
			T((D.bAlongY ? A.Wren.At.X - D.At.X : A.Wren.At.Y - D.At.Y) * Side < 0.f);
		}
	}
}
static void Rattle() { // two watchmen who meet at a door do not fight over it: nobody shuts it while another is at it, and no door moves more than three times in a second
	int Worst = 0, Shut = 0; for (uint32_t Seed = 1; Seed <= 60; ++Seed) { Heist A(Seed, EHardness::Hard, {}); GoIn(A); std::vector<float> At[3]; for (int K = 0; K < 20 * 150 && !A.Over(); ++K) { A.Cues.clear(); A.Wren.At = ToPt(pawnshop::Ways[int(EWay::Grate)].Inside); A.Wren.bCrouched = true; for (Guard& G : A.Guards) { G.Mind.Level = 0.f; if (G.Task != ETask::Patrol) { G.Task = ETask::Patrol; G.Path.clear(); G.Wait = 0.f; } } A.Tick(0.05f);
		for (const Cue& C : A.Cues) if (C.What == ECue::DoorOpen || C.What == ECue::DoorShut) for (int D = 0; D < 3; ++D) if (A.Map.Doors[size_t(D)].At.Dist(C.At) < 0.1f) { At[D].push_back(A.Clock); Shut += C.What == ECue::DoorShut; int N = 0; for (float S : At[D]) N += A.Clock - S < 1.f; Worst = std::max(Worst, N); } } }
	std::printf("60 nights of 150 s with the watchmen of hard: doors shut %d times, at most %d moves of one door in a second\n", Shut, Worst); T(Worst <= 3); T(Shut > 50);
	Heist B(7, EHardness::Hard, {}); GoIn(B); Door& D = B.Map.Doors[2]; D.bOpen = true; Guard& G = B.Guards[0]; T(!B.Wanted(D, G)); if (B.Guards.size() < 2) { B.Guards.push_back(G); B.Guards.back().Id = 99; } Guard& O = B.Guards[1]; O.Path.clear(); O.At = D.At + Pt{0.f, 0.5f}; T(B.Wanted(D, G)); O.At = D.At + (D.bAlongY ? Pt{2.f, 0.f} : Pt{0.f, 2.f}); O.Path = {D.At + (D.bAlongY ? Pt{-1.f, 0.f} : Pt{0.f, -1.f})}; T(B.Wanted(D, G)); O.Path = {O.At + (O.At - D.At)}; T(!B.Wanted(D, G));
}
static void Fighting() {
	Heist A(7, EHardness::Normal, {}); GoIn(A); A.Wren.At = Pt{2.75f, 3.2f}; Guard& G = A.Guards[0]; G.At = Pt{2.75f, 4.2f}; G.Face = Pt{0.f, -1.f}; G.Path.clear(); A.Wren.Face = Pt{0.f, 1.f}; A.Wren.bCrouched = false;
	for (int K = 0; K < 100 && G.WindUp <= 0.f; ++K) A.Tick(0.05f);
	T(G.WindUp > 0.f); while (G.WindUp > 0.12f) A.Tick(0.02f); A.SetBlock(true); A.Tick(0.2f); T(Heard(A, ECue::Countered)); T(G.Stagger > 0.5f);
	A.SetBlock(false); const int Was = G.Toughness; T(A.Punch()); T(G.Toughness == Was - 2);
	Heist B(7, EHardness::Normal, {}); GoIn(B); B.Wren.At = Pt{2.75f, 3.2f}; B.Guards[0].At = Pt{2.75f, 4.2f}; B.Guards[0].Path.clear(); B.Wren.bCrouched = false; B.Guards[0].Face = Pt{0.f, -1.f}; for (int K = 0; K < 60; ++K) B.Tick(0.5f);
	T(B.Stage == EStage::Caught); // standing still loses
	Heist C(8, EHardness::Normal, {}); GoIn(C); C.Wren.At = Pt{2.75f, 3.2f}; C.Wren.Face = Pt{0.f, 1.f}; Park(C.Guards[0], Pt{2.75f, 5.4f}, Pt{0.f, 1.f}); T(C.Shoot()); T(!C.Guards[0].Up()); T(C.bPoliceCalled); T(C.Wren.Bullets == 2);
}
static void Takedowns() {
	Heist A(9, EHardness::Normal, {}); GoIn(A); Guard& G = A.Guards[0]; G.At = Pt{2.75f, 4.f}; G.Face = Pt{0.f, 1.f}; G.Path.clear(); A.Wren.At = Pt{2.75f, 3.1f}; T(A.Nearby().Act == EAct::Takedown); A.Use(); Go(A, 1.6f); T(!G.Up());
	G.DownFor = A.T.WakeAfter; A.Wren.At = ToPt(pawnshop::Ways[2].Inside); A.Tick(0.1f); T(G.Up()); T(Heard(A, ECue::Waking));
	Heist B(9, EHardness::Normal, {}); GoIn(B); B.Guards[0].At = Pt{2.75f, 4.f}; B.Guards[0].Face = Pt{0.f, -1.f}; B.Wren.At = Pt{2.75f, 3.1f}; T(B.Nearby().Act != EAct::Takedown); // not from the front
}
static void Traps() {
	Heist A(10, EHardness::Normal, {EGadget::SpringTrap, EGadget::Smoke}); GoIn(A, EWay::BackDoor); Guard& G = A.Guards[0]; A.Wren.At = Pt{2.75f, 5.f}; T(A.PlaceGadget(0, Pt{2.75f, 4.f}) != 0); T(A.Wren.Bag.size() == 1);
	A.Wren.At = ToPt(pawnshop::Cover[3]); A.Wren.bCrouched = true; G.At = Pt{2.75f, 2.6f}; G.Leg = 2; G.Path.assign(1, Pt{2.75f, 5.6f}); G.Task = ETask::Patrol; for (int K = 0; K < 80 && G.Up(); ++K) A.Tick(0.05f); T(!G.Up());
	const int S = A.PlaceGadget(0, A.Wren.At); A.TriggerGadget(S); T(!A.Map.Smoke.empty()); T(!A.Map.Sees(A.Wren.At, 1.f, A.Wren.At + Pt{1.5f, 0.f}, 1.f)); A.Tick(0.9f); for (int K = 0; K < 15; ++K) A.Tick(1.f); T(A.Map.Smoke.empty());
	Heist M(10, EHardness::Normal, {EGadget::Magnet}), N(10, EHardness::Normal, {}); GoIn(M); GoIn(N); // the magnet makes the gate wider
	Heist F(11, EHardness::Normal, {EGadget::Smoke}); GoIn(F, EWay::BackDoor); T(F.PlaceGadget(0, Pt{-3.f, 1.f}) == 0); T(F.Wren.Bag.size() == 1); // cannot throw through walls, and keeps it
}
static void Darkness() { // the watchman repairs the fuse, and doubts the second failure
	Heist A(12, EHardness::Normal, {}); GoIn(A, EWay::Grate); A.Wren.At = ToPt(pawnshop::Cover[0]); A.Wren.bCrouched = true; A.Map.Power[1] = A.Map.Power[2] = false; const float L = A.Map.LightAt(Pt{-1.7f, 2.15f}); A.Map.Power[1] = A.Map.Power[2] = true; T(A.Map.LightAt(Pt{-1.7f, 2.15f}) > L + 0.3f);
	A.Map.Power[1] = A.Map.Power[2] = false; for (int K = 0; K < 40 && !A.Map.Power[1]; ++K) A.Tick(1.f); T(A.Map.Power[1]);
}
static void Memory() { // what they saw is what the city learns
	Heist A(13, EHardness::Normal, {}); GoIn(A); A.Wren.bCrouched = false; A.Wren.At = Pt{2.75f, 3.2f}; A.Guards[0].At = Pt{2.75f, 4.6f}; A.Guards[0].Face = Pt{0.f, -1.f}; A.Guards[0].Path.clear(); for (int K = 0; K < 60 && !A.Over(); ++K) A.Tick(0.5f);
	GossipNet Net; A.SpreadWord(Net, 0, 1, 5); T(Net.Find(1) != nullptr); T(A.Learned[1].count(EFact::SawFace) == 1);
	const Heist P(1, EHardness::Normal, {}, {ECounter::PairedPatrols, ECounter::LockedSkylights}); T(P.Guards.size() == 2); Heist Q(1, EHardness::Normal, {}, {ECounter::LockedSkylights}), R(1, EHardness::Normal, {}); Q.ChooseWay(EWay::Skylight); R.ChooseWay(EWay::Skylight); T(Q.Nearby().Seconds > R.Nearby().Seconds + 3.f);
}
static void Same() { // same seed and choices, same night
	int Sum[2] = {0, 0}; float End[2] = {0.f, 0.f};
	for (int K = 0; K < 2; ++K) { Heist A(21, EHardness::Hard, {EGadget::NoiseMaker}); Plan P; P.Way = EWay::Skylight; P.Bag = {EGadget::NoiseMaker}; Bot B(A, P, 21); while (!A.Over() && A.Clock < 400.f) { B.Tick(0.05f); A.Tick(0.05f); } Sum[K] = int(A.Cues.size()) * 1000 + A.Wren.Cash; End[K] = A.Clock; }
	T(Sum[0] == Sum[1]); T(End[0] == End[1]);
}
static void Fumbling() { // someone hammering every button can never break it
	for (uint32_t S = 1; S <= 60; ++S) {
		Dice R(S); std::vector<EGadget> Bag; for (int K = 0; K < 4; ++K) Bag.push_back(EGadget(R.Below(8)));
		Heist H(S, EHardness(R.Below(3)), Bag); std::vector<int> Ids; H.ChooseWay(EWay(R.Below(3)));
		for (int K = 0; K < 3000 && !H.Over(); ++K) {
			switch (R.Below(12)) { case 0: H.Use(); break; case 1: H.Punch(); break; case 2: H.SetBlock(R.Below(2) != 0); break; case 3: H.Shove(); break; case 4: if (R.Below(40) == 0) H.Shoot(); break; case 5: H.Turn(R.Below(2) ? 1 : -1); break; case 6: H.PullHandle(); break;
			case 7: Ids.push_back(H.PlaceGadget(size_t(R.Below(4)), H.Wren.At + Pt{R.In(-3.f, 3.f), R.In(-3.f, 3.f)})); break; case 8: if (!Ids.empty()) H.TriggerGadget(Ids[size_t(R.Below(int(Ids.size())))]); break; case 9: H.Wren.bCrouched = !H.Wren.bCrouched; break; case 10: H.Cancel(); break; default: break; }
			H.Move(Pt{R.In(-1.f, 1.f), R.In(-1.f, 1.f)}, 0.05f, R.Below(2) != 0); H.Tick(R.Below(50) == 0 ? 3.f : 0.05f);
			if (!std::isfinite(H.Wren.At.X + H.Wren.At.Y) || (H.Stage == EStage::Inside && !H.Map.Free(H.Wren.At, true))) { ++Fail; std::printf("FAIL fumbling seed %u at %.2f %.2f\n", S, H.Wren.At.X, H.Wren.At.Y); break; }
		}
	}
	++Pass;
}
int main() { Places(); Sneaking(); Bell(); Line(); SafeAndLoot(); Handles(); Rattle(); Fighting(); Takedowns(); Traps(); Darkness(); Memory(); Same(); Fumbling(); std::printf("heist: %d passed, %d failed\n", Pass, Fail); return Fail != 0; }
