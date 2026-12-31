// The hunt as the player sees it: stages in order, a number that only means one thing, an end (NRHunt.h, NRDriveLaw.h).
#include "NRDrive.h"
#include <memory>
#include <cstdio>
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
using namespace nr;

struct Town { Heist Hs; World W; std::unique_ptr<Drive> D; explicit Town(uint32_t Seed) : Hs(Seed, EHardness::Normal, {}), W(Hs.Map), D(std::make_unique<Drive>(W, Seed, EHardness::Normal)) {} };
static void Unseen() { // wanted, then under a roof where nobody can see him: the stages come in order, Close only grows, and it ends
	Town Q(3); Drive& D = *Q.D; const Pt At = D.Hideout; D.SetFoot(At, {1.f, 0.f}, 0.f, false, false); D.Heat = 3; D.Known = 1.f; D.Unseen = 0.f; D.LastSeen = At + Pt{60.f, 0.f}; int Last = 0, Over = 0, Near = 0; float Close = 0.f, S = 0.f; bool bOrder = true, bGrows = true;
	for (; S < 200.f && !Over; S += Drive::H) { D.Step(); for (const DriveCue& C : D.Cues) { if (C.What == EDriveCue::HuntStage) { bOrder &= C.Who > Last || Last == 0 || C.Who == int(EHunt::Search); Last = C.Who; } Over += C.What == EDriveCue::HuntOver; Near += C.What == EDriveCue::NearlyFree; } D.Cues.clear(); const HuntShow N = D.Trail.Show(D); if (N.Stage > 1.f) { bGrows &= N.Close >= Close - 0.02f; Close = N.Close; } }
	std::printf("nobody sees him: over after %.0f s\n", S); T(Over == 1); T(Near == 1); T(bOrder); T(bGrows); T(S < 60.f); T(D.Heat == 0); T(D.Trail.Show(D).Stage == 0.f);
}
static void Words() { for (int K = 1; K < int(EHunt::Count); ++K) { T(Hunts[K].Head[0]); T(Hunts[K].Say[0]); } }
static void Hiding() { for (const Nook& N : Nooks) { Town Q(5); const Pt P{N.X, N.Y}; T(Q.W.Free(P, 0.3f)); T(Q.D->KindOf(P) != 0); T(!Q.W.Path(P, Q.D->Hideout).empty()); T(N.Name[0]); for (const Nook& M : Nooks) T(&M == &N || P.Dist({M.X, M.Y}) > 12.f); } } // every place can be reached, stands off the road and is not a neighbour of another
int main() { Words(); Hiding(); Unseen(); std::printf("hunt_tests: %d passed, %d failed\n", Pass, Fail); return Fail != 0; }
