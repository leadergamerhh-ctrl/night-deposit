// The hunt as the player sees it: stages in order, a number that only means one thing, an end (NRHunt.h, NRDriveLaw.h).
#include "NRJob.h"
#define YawOf YawOfDrive // both headers bring this helper
#include "NRDrive.h"
#include <memory>
#include <cstdio>
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
using namespace nr;

struct Town { Heist Hs; World W; std::unique_ptr<Drive> D; explicit Town(uint32_t Seed, EHardness L = EHardness::Normal, bool bEmpty = false) : Hs(Seed, L, {}), W(Hs.Map), D(std::make_unique<Drive>(W, Seed, L)) { if (!bEmpty) return; D->T.Traffic = D->T.People = D->T.Beat = 0; D->bDispatch = false; D->People.clear(); for (Auto& C : D->Cars) C.bGhost = true; } };
static void Unseen() { // wanted, then under a roof where nobody can see him: the stages come in order, Close only grows, and it ends
	Town Q(3); Drive& D = *Q.D; const Pt At = D.Hideout; D.SetFoot(At, {1.f, 0.f}, 0.f, false, false); D.Heat = 3; D.Known = 1.f; D.Unseen = 0.f; D.LastSeen = At + Pt{60.f, 0.f}; int Last = 0, Over = 0, Near = 0; float Close = 0.f, S = 0.f; bool bOrder = true, bGrows = true;
	for (; S < 200.f && !Over; S += Drive::H) { D.Step(); for (const DriveCue& C : D.Cues) { if (C.What == EDriveCue::HuntStage) { bOrder &= C.Who > Last || Last == 0 || C.Who == int(EHunt::Search); Last = C.Who; } Over += C.What == EDriveCue::HuntOver; Near += C.What == EDriveCue::NearlyFree; } D.Cues.clear(); const HuntShow N = D.Trail.Show(D); if (N.Stage > 1.f) { bGrows &= N.Close >= Close - 0.02f; Close = N.Close; } }
	std::printf("nobody sees him: over after %.0f s\n", S); T(Over == 1); T(Near == 1); T(bOrder); T(bGrows); T(S < 60.f); T(D.Heat == 0); T(D.Trail.Show(D).Stage == 0.f);
}
static void Words() { for (int K = 1; K < int(EHunt::Count); ++K) { T(Hunts[K].Head[0]); T(Hunts[K].Say[0]); } }
static void Hiding() { for (const Nook& N : Nooks) { Town Q(5); const Pt P{N.X, N.Y}; T(Q.W.Free(N.bPiece ? Pt{N.DoorX(), N.DoorY()} : P, 0.3f)); T(Q.D->KindOf(P) != 0); T(!Q.W.Path(P, Q.D->Hideout).empty()); T(N.Name[0]); for (const Nook& M : Nooks) T(&M == &N || P.Dist({M.X, M.Y}) > 12.f); } } // every place can be reached, stands off the road and is not a neighbour of another

struct Scene : Town { // an empty town: he and those who are put into it
	int Said[int(EDriveCue::Count)] = {}; int Last = -1; float Value = 0.f, Clock_ = 0.f; explicit Scene(uint32_t Seed, EHardness L = EHardness::Normal) : Town(Seed, L, true) {}
	void Officer(Pt P, int N = 0, EWant Want = EWant::Hunt) { Walker O; O.Id = 900 + N; O.Kind = 1; O.At = O.Was = O.Last = P; O.Want = Want; O.Face = Norm(D->Spot() - P); D->People.push_back(O); }
	int Squad(Pt P, float Yaw = 1.5708f) { return D->AddCar(EAuto::Squad, P, Yaw, EDriver::Police); }
	void Wanted(int Heat, Pt At) { D->Heat = Heat; D->Known = 1.f; D->Unseen = 0.f; D->LastSeen = At; if (D->Mine < 0) D->Getaway = EGetaway::OnFoot; }
	void Foot(Pt P, float V = 0.f, bool bUse = false) { D->SetFoot(P, {1.f, 0.f}, V, true, false, bUse); }
	void Go() { D->Step(); Clock_ += Drive::H; for (const DriveCue& C : D->Cues) { ++Said[int(C.What)]; Last = C.Who; Value = C.Value; } D->Cues.clear(); D->Meets.clear(); }
	int Heard(EDriveCue C) const { return Said[int(C)]; } bool Taken() const { return D->Getaway == EGetaway::Arrested; }
};
static const Pt Yard{-40.f, 31.f}, Lane{20.f, -10.f};
static void InAndOut() { // every piece: in from the street, out at the open end, and from there he can walk home
	for (int K = 0; K < NookCount; ++K) { const Nook& N = Nooks[K]; if (!N.bPiece) continue; Scene Q(80); Drive& D = *Q.D; D.bDispatch = false; Pt At{N.DoorX(), N.DoorY()}; const Pt Far = At + Pt{60.f, 0.f}; bool bIn = false, bOut = false; for (int I = 0; I < 60 * 8 && !bOut; ++I) { D.Heat = 2; D.Unseen = 9.f; D.Cool = 0.f; D.LastSeen = Far; const bool bUse = I < 90 || I > 200; D.SetFoot(D.Leaving > 0.f || bIn ? D.Me.At : At, {1.f, 0.f}, 0.f, true, false, bUse); Q.Go(); bIn |= D.Trail.Hidden(); bOut = bIn && Q.Heard(EDriveCue::HideOut) > 0; }
		T(bIn); T(bOut); T(D.Me.At.Dist({N.DoorX(), N.DoorY()}) < 0.6f); Pt P = D.Me.At; std::vector<Pt> Way = Q.W.Path(P, D.Hideout); for (int I = 0; I < 60 * 12 && !Way.empty(); ++I) { if (Way.front().Dist(P) < 0.4f) { Way.erase(Way.begin()); continue; } P = Q.W.Slide(P, Norm(Way.front() - P) * (3.3f / 60.f)); } T(P.Dist(At) > 12.f); }
}
static void Fury() { // whoever shoots at them is shot at: more often, and it hurts more. Whoever does not attack is left as he was
	float Hurt[2] = {}; int Fires[2] = {}; for (int K = 0; K < 2; ++K) for (uint32_t Seed = 60; Seed < 72; ++Seed) { Scene Q(Seed); Drive& D = *Q.D; D.bDispatch = false; Q.Officer(Lane + Pt{14.f, 0.f}); Q.Wanted(2, Lane); for (int I = 0; I < 60 * 6 && !Q.Taken(); ++I) { D.People.back().At = Lane + Pt{14.f, 0.f}; if (K && I % 120 == 0) D.Trail.Attack(); T(D.Trail.Furious() == (K == 1)); D.SetFoot(Lane, {1.f, 0.f}, 0.f, true, true); Q.Go(); Hurt[K] += D.Me.Hurt; D.Me.Hurt = 0.f; } Fires[K] += Q.Heard(EDriveCue::OfficerFires); }
	std::printf("an officer 14 m away, 72 s: %d shots and %.0f points at one with a gun in his hand, %d and %.0f at one who attacks\n", Fires[0], double(Hurt[0]), Fires[1], double(Hurt[1])); T(Fires[1] > Fires[0]); T(Hurt[1] > Hurt[0] * 2.f);
	Scene Q(73); Q.D->Heat = 2; Q.D->Trail.Attack(); for (int I = 0; I < 60 * 11; ++I) { Q.D->Heat = 2; Q.D->Unseen = 0.f; Q.Foot(Lane); Q.Go(); } T(!Q.D->Trail.Furious()); // it passes
	Scene S(74); Drive& D = *S.D; S.Officer(Lane + Pt{8.f, 0.f}); S.Wanted(2, Lane); S.Foot(Lane); D.ShootAt(Lane, {1.f, 0.f}, 34.f, 30.f); T(D.People.back().Want != EWant::Down); D.ShootAt(Lane, {1.f, 0.f}, 34.f, 30.f); T(D.People.back().Want == EWant::Down); // two hits for a policeman
}
static void Bar() { // how long it lasts: one bar, longer with the level and with the heat
	const float Want[3] = {26.f, 34.f, 44.f}; for (int L = 0; L < 3; ++L) for (int Heat = 1; Heat < 4; ++Heat) {
		Scene Q(3, EHardness(L)); Q.Foot(Lane); Q.Wanted(Heat, Lane); int Old = Heat, Falls = 0; bool bStep = true; while (Q.D->Heat > 0 && Q.Clock_ < 90.f) { Q.Go(); if (Q.D->Heat != Old) { bStep &= Q.D->Heat == Old - 1; ++Falls; Old = Q.D->Heat; } }
		T(std::fabs(Q.Clock_ - Want[L] - 6.f * float(Heat - 1)) < 1.5f); T(bStep && Falls == Heat); T(Q.Heard(EDriveCue::HuntOver) == 1); T(std::fabs(Q.Value - Q.Clock_) < 0.2f || Q.Value == 0.f); }
}
static void Glimpse() { // seen for a second: a third is gone. Seen for two: everything
	for (const bool bLong : {false, true}) { Scene Q(4); Q.Foot(Lane); Q.Wanted(2, Lane); while (Q.D->Cool < 15.f) Q.Go(); const float Had = Q.D->Cool; float Least = 99.f; const float Till = Q.Clock_ + (bLong ? 2.f : 1.f); Q.Officer(Lane + Pt{16.f, 0.f}, 0, EWant::Hunt); bool bAway = false; for (int K = 0; K < 60 * 5; ++K) { if (Q.Clock_ > Till && !bAway) { bAway = true; Q.D->People.clear(); } Q.Go(); Least = std::min(Least, Q.D->Cool); }
		if (bLong) T(Least < 0.1f); else T(Least > Had * 0.6f && Least < Had * 0.75f); }
}
static void Weary() { // the clock that tires them, and what sets it back
	Scene Q(5); Q.Foot(Lane); Q.Wanted(2, Lane); Pursuit& P = Q.D->Trail; Q.Go(); P.Length = 241.f; T(P.Tired() && !P.Spent()); P.Length = 301.f; T(P.Spent()); Q.D->Unseen = 0.f; Q.Officer(Lane + Pt{12.f, 0.f}); Q.D->Crime(ECrime::Gunfire, Lane); Q.Go(); T(P.Attacks == 1); T(P.Length < 121.f); T(!P.Tired());
	Q.D->Crime(ECrime::Gunfire, Lane + Pt{300.f, 0.f}); T(Q.D->Trail.Attacks <= 2); // nobody is there to see it
}
static Pt Open(const Drive& D, Pt P, float Room) { Pt Best = P; float Near = 1e9f; for (float X = P.X - 12.f; X <= P.X + 12.f; X += 0.5f) for (float Y = P.Y - 12.f; Y <= P.Y + 12.f; Y += 0.5f) if (D.Flat.At({X, Y}) > Room && P.Dist({X, Y}) < Near) { Near = P.Dist({X, Y}); Best = {X, Y}; } return Best; } // the nearest place with so much room round it
static void Stands() { // beside the police it comes to an end every time: standing, rocking to and fro, walking round a car, sitting in one
	const Pt Spots[] = {{-70.f, 68.f}, {4.f, -20.f}, {89.f, 36.f}, {36.f, 14.f}, {-40.f, -11.f}, {60.f, -30.f}}; float Most[4] = {}; int Free[4] = {}, Called = 0, Runs = 0;
	for (int How = 0; How < 4; ++How) for (int S = 0; S < 6; ++S) for (int L = 0; L < 3; ++L) { Scene Q(uint32_t(20 + S), EHardness(L)); Drive& D = *Q.D; const Pt At = How < 2 ? Q.W.Nearest(Spots[S]) : Open(D, Spots[S], How == 2 ? 1.9f + 0.4f * float(L) : 1.9f); if (How == 2) D.AddCar(EAuto::Sedan, At, 1.5708f, EDriver::None); if (How == 3) { D.SeatIn(D.AddCar(EAuto::Sedan, At, 1.5708f, EDriver::None)); } else Q.Foot(How == 2 ? Q.W.Nearest(At + Pt{0.f, 1.5f}) : At); Q.Wanted(3, At); Q.Officer(Q.W.Nearest(At + Pt{9.f, 3.f}), 0); Q.Officer(Q.W.Nearest(At + Pt{-8.f, 4.f}), 1); float Way = 0.f; ++Runs;
			while (!Q.Taken() && Q.Clock_ < 60.f && !(How == 3 && D.Mine < 0)) { Way += Drive::H; if (How == 0) Q.Foot(D.Me.At); if (How == 1) { const Pt To = Q.W.Slide(D.Me.At, Pt{(std::fmod(Way, 2.f) < 1.f ? 3.f : -3.f) * Drive::H, 0.f}); Q.Foot(To, 3.f); } if (How == 2) { const Pt To = At + Ahead(Way * 0.95f) * 3.4f, G = To - D.Me.At; const Pt N = Q.W.Slide(D.Me.At, Norm(G) * (std::min(3.5f * Drive::H, Len(G)))); Q.Foot(N, 3.3f); } if (How == 3) D.Wheel = {}; D.Heat = 3; Q.Go(); }
			Free[How] += Q.Clock_ >= 60.f; Most[How] = std::max(Most[How], Q.Clock_); Called += Q.Heard(EDriveCue::Surrounded) > 0; T(Q.Clock_ > 1.5f); }
	std::printf("beside two officers, the longest until it ended: standing %.0f s, to and fro %.0f s, round a car %.0f s, in the car %.0f s\n", double(Most[0]), double(Most[1]), double(Most[2]), double(Most[3])); for (int K = 0; K < 4; ++K) { T(Free[K] == 0); T(Most[K] < 25.f); } T(Called >= Runs * 9 / 10);
}
static void ThrownOut() { // thrown out of the car with three squad cars near, and he stands there: it does not go on
	for (int L = 0; L < 3; ++L) { Scene Q(9, EHardness(L)); Drive& D = *Q.D; const Pt At = Q.W.Nearest({-70.f, 68.f}); D.SeatIn(D.AddCar(EAuto::Sedan, At, 1.5708f, EDriver::None)); for (const Pt P : {Pt{12.f, 0.f}, Pt{-14.f, 1.f}, Pt{20.f, 2.f}}) Q.Squad(D.W.Nearest(At + P)); Q.Wanted(3, At); D.Boxed = 60.f; while (!Q.Taken() && Q.Clock_ < 90.f) { D.Heat = 3; if (D.Mine < 0 && D.Leaving <= 0.f) Q.Foot(D.Me.At); Q.Go(); } std::printf("thrown out with three squad cars near, level %d: taken after %.0f s\n", L, double(Q.Clock_)); T(Q.Taken()); T(Q.Clock_ < 40.f); }
}
static void Grip() { // three officers beside him do not take him within a second and a half, and he hears it when the first has him
	for (int L = 0; L < 3; ++L) { Scene Q(11, EHardness(L)); Q.Foot(Lane); Q.Wanted(3, Lane); for (int K = 0; K < 3; ++K) Q.Officer(Lane + Ahead(float(K) * 2.1f) * 1.2f, K); float Cue = -1.f; while (!Q.Taken() && Q.Clock_ < 20.f) { Q.Foot(Lane); Q.Go(); if (Cue < 0.f && Q.Heard(EDriveCue::Surrounded)) Cue = Q.Clock_; } T(Q.Taken()); T(Cue >= 0.f); T(Q.Clock_ - Cue >= 1.5f); T(Q.Clock_ < 4.f); }
}
static void Shots() { // shooting out of the ring wins three seconds, once
	float End[2]; for (const bool bShoot : {false, true}) { Scene Q(12); Q.Foot(Lane); Q.Wanted(3, Lane); const int Sq = Q.Squad(Lane + Pt{12.f, 1.f}); auto& Sc = Q.D->Cars[size_t(Sq)]; float Until = 0.f; while (Q.D->Trail.Ring < 0.99f && !Q.Taken() && Q.Clock_ < 60.f) { Q.D->Heat = 3; Q.D->Unseen = 0.f; Q.D->LastSeen = Lane; Q.Foot(Lane); for (Walker& O : Q.D->People) O.bUsed = false; Sc.Crew = 1; Sc.At = Sc.Was = Lane + Pt{12.f, 1.f}; if (bShoot && Q.Clock_ > 5.f && std::fmod(Q.Clock_, 1.f) < 0.017f) Q.D->Gunshot(Lane, true); Q.Go(); Until = Q.Clock_; } End[bShoot] = Until; }
	std::printf("surrounded without a shot %.1f s, with shots %.1f s\n", double(End[0]), double(End[1])); T(End[0] > 8.f && End[0] < 12.f); T(End[1] - End[0] > 2.f && End[1] - End[0] < 4.f);
}
static void Nook_() { // into a hiding place, out again, not while they look, and found when an officer takes his time
	Scene Q(13); Drive& D = *Q.D; const Pt P{Nooks[12].X, Nooks[12].Y}; Q.Foot(P); Q.Wanted(2, P); D.Unseen = 0.f; for (int K = 0; K < 60; ++K) { D.Unseen = 0.5f; Q.Foot(P, 0.f, true); Q.Go(); } T(!D.Trail.Hidden()); T(Q.Heard(EDriveCue::NotWhileSeen) == 1); // they have just seen him
	Q.Foot(P); D.Unseen = 3.f; Q.Go(); T(D.Trail.Show(D).Hide == float(int(EHide::Near))); T(D.Trail.Show(D).HideX == P.X); for (int K = 0; K < 40; ++K) { Q.Foot(P, 0.f, true); Q.Go(); } T(!D.Trail.Hidden()); T(D.Trail.Show(D).HideIn > 0.5f); for (int K = 0; K < 20; ++K) { Q.Foot(D.Me.At, 0.f, true); Q.Go(); } T(D.Trail.Hidden()); T(Q.Heard(EDriveCue::HideIn) == 1); T(D.Me.At.Dist(P) < 0.05f);
	for (int K = 0; K < 60; ++K) { Q.Foot(D.Me.At, 0.f, true); Q.Go(); } T(D.Trail.Hidden()); // he still holds the key: that does not put him out
	Q.Officer(P + Pt{8.f, 0.f}, 0, EWant::Walk); D.People.back().Left = 99.f; for (int K = 0; K < 60; ++K) { D.People.back().At = P + Pt{6.f, 0.f}; D.People.back().V = {}; D.People.back().Face = {-1.f, 0.f}; Q.Foot(D.Me.At); Q.Go(); } T(D.Unseen > 3.f); // looks straight at the place from six metres: nothing
	const auto Look = [&](float S) { for (float X = 0.f; X < S && D.Trail.Hidden(); X += Drive::H) { D.People.back().At = P + Pt{0.f, 1.7f}; D.People.back().V = {}; Q.Foot(D.Me.At); Q.Go(); } }; Look(2.f); T(D.Trail.Hidden()); T(Q.Heard(EDriveCue::HideChecked) == 1); T(D.Trail.Show(D).HideCheck > 0.5f); D.People.back().bUsed = false; for (int K = 0; K < 120; ++K) { Q.Foot(D.Me.At); Q.Go(); } T(D.Trail.Show(D).HideCheck == 0.f); T(D.Trail.Hide == EHide::In); D.People.back().bUsed = true; Look(3.3f); T(!D.Trail.Hidden()); T(Q.Heard(EDriveCue::HideFound) == 1); T(D.Unseen < 1.f);
	Scene R(14); R.Foot(P); R.Wanted(2, P); R.D->Unseen = 3.f; for (int K = 0; K < 60; ++K) { R.Foot(R.D->Me.At, 0.f, true); R.Go(); } T(R.D->Trail.Hidden()); for (int K = 0; K < 5; ++K) { R.Foot(R.D->Me.At); R.Go(); } R.Foot(R.D->Me.At, 0.f, true); R.Go(); T(!R.D->Trail.Hidden()); T(R.Heard(EDriveCue::HideOut) == 1);
	Scene U(15); U.Foot(P); U.Wanted(2, P); U.D->Unseen = 3.f; for (int K = 0; K < 60 * 60 && U.D->Heat > 0; ++K) { U.Foot(U.D->Me.At, 0.f, K < 60); U.Go(); } T(U.D->Heat == 0); T(!U.D->Trail.Hidden()); T(U.Heard(EDriveCue::HideOut) == 1); T(U.Heard(EDriveCue::HuntOver) == 1); // the hunt is over: he comes out by himself
}
static void OtherCar() { // a car nobody saw him take: a squad car passes at twenty metres and does not know him, an officer at eight does. The bags wait in the old one
	Scene Q(16); Drive& D = *Q.D; const Pt At{-26.f, -10.f}; D.StartGetaway(Q.W.Nearest({20.f, -10.f}), 0.f, 6, 2); const int Old = D.Mine; T(D.Cars[size_t(Old)].bKnown); D.Unseen = 3.f; D.Leave(); for (int K = 0; K < 60; ++K) Q.Go(); const int Own = D.Cars[size_t(Old)].Bags; T(Own > 0); D.SetFoot(At, {1.f, 0.f}, 0.f, true, false); D.Unseen = 5.f; const int New = D.AddCar(EAuto::Taxi, At, 1.5708f, EDriver::None); D.SeatIn(New); Q.Go(); T(Q.Heard(EDriveCue::CarForgotten) == 1); T(!D.Cars[size_t(New)].bKnown); T(D.Trail.Show(D).KnowsCar == 0.f); T(D.Cars[size_t(Old)].Bags == Own);
	D.Cars[size_t(New)].bLamps = true; Q.Officer(At + Pt{20.f, 0.f}); const auto Hold = [&](float Off, float S) { for (float X = 0.f; X < S; X += Drive::H) { Walker& O = D.People.back(); O.At = O.Was = At + Pt{Off, 0.f}; O.V = {}; O.Face = {-1.f, 0.f}; D.Wheel = {}; Q.Go(); } }; T(Q.W.Sees(At + Pt{20.f, 0.f}, 1.6f, At, 1.2f)); Hold(20.f, 4.f); T(D.Unseen > 3.f); T(D.Trail.bOther); Hold(8.f, 6.f); T(D.Unseen < 1.f); T(Q.Heard(EDriveCue::CarKnown) == 1); T(D.Cars[size_t(New)].bKnown);
	Scene R(17); R.Foot(At); R.Wanted(2, At); const int C = R.D->AddCar(EAuto::Taxi, At, 1.5708f, EDriver::None); R.D->Unseen = 0.5f; R.D->SeatIn(C); T(R.D->Cars[size_t(C)].bKnown); T(R.Heard(EDriveCue::CarForgotten) == 0); // they saw it
}
static void Dark() { // foot off the gas in an alley: lamps and engine go off, the gas brings them back
	Scene Q(18); Drive& D = *Q.D; Pt At{-40.f, 31.f}; for (float X = -100.f; X < 100.f; X += 2.f) for (float Y = -70.f; Y < 70.f; Y += 2.f) if (D.KindOf({X, Y}) == 2 && D.Flat.At({X, Y}) > 2.6f && !Q.W.Home({X, Y})) At = {X, Y}; D.SeatIn(D.AddCar(EAuto::Sedan, At, 1.5708f, EDriver::None)); Q.Wanted(2, At + Pt{50.f, 0.f}); D.Unseen = 4.f; for (int K = 0; K < 90; ++K) { D.Wheel = {}; Q.Go(); } T(!D.Cars[size_t(D.Mine)].bLamps); T(Q.Heard(EDriveCue::EngineStop) == 1); D.Wheel.Throttle = 1.f; Q.Go(); Q.Go(); T(D.Cars[size_t(D.Mine)].bLamps); T(D.Trail.Dark == 0.f);
}
static void Searching() { // officers get out inside the circle, not more than the level allows, look only inside it, and turn away one after the other
	for (int L = 0; L < 3; ++L) { Scene Q(uint32_t(30 + L), EHardness(L)); Drive& D = *Q.D; const Pt At = Lane; D.SetFoot(Q.W.Nearest({-98.f, -60.f}), {1.f, 0.f}, 0.f, true, false); for (const Pt P : {Pt{12.f, 0.f}, Pt{-14.f, 1.f}, Pt{24.f, 1.f}}) Q.Squad(At + P); D.bDispatch = false; Q.Wanted(4, At); int Most = 0, Goals = 0, Out = 0; bool bStage = true; int Was = 0; float First = 99.f, Gone = 0.f; const int Feet = HuntTune::For(EHardness(L)).Feet;
		while (D.Heat > 0 && Q.Clock_ < 90.f) { Q.Go(); if (D.Heat == 0) break; const HuntShow H = D.Trail.Show(D); if (H.Stage == float(int(EHunt::Search))) { Most = std::max(Most, int(H.Searchers)); if (H.Searchers > 0.f) First = std::min(First, Q.Clock_); } for (const Walker& O : D.People) if (O.bUsed && O.bSeek) { ++Goals; Out += O.Goal.Dist(D.LastSeen) > D.Trail.Circle(D) + 4.f; } bStage &= int(H.Stage) >= Was; Was = int(H.Stage); int N = 0; for (const Auto& C : D.Cars) N += !C.bGhost && C.By == EDriver::Police && C.Role != ERole::None; if (N == 1 && Gone == 0.f && H.Stage == float(int(EHunt::GiveUp))) Gone = Q.Clock_; }
		std::printf("search, level %d: %d officers on foot, the first after %.0f s, over after %.0f s\n", L, Most, double(First), double(Q.Clock_)); T(Most >= 2 && Most <= Feet); T(Goals > 200); T(Out == 0); T(bStage); T(First < 20.f); T(D.Heat == 0); }
}
static void Tear() { // out of breath he walks, and a walk does not shake off a hand: two on his heels have him. A run does
	for (const float V : {3.3f, 5.6f}) { Scene Q(40); Drive& D = *Q.D; const Pt A = Lane, B = Lane + Pt{-60.f, 0.f}; const auto Way = Q.W.Path(A, B); size_t K = 0; Pt At = A; Q.Foot(A); Q.Wanted(2, A); D.bDispatch = false; Q.Officer(Q.W.Nearest(A + Pt{2.5f, 0.f}), 0); Q.Officer(Q.W.Nearest(A + Pt{3.f, 1.f}), 1);
		while (!Q.Taken() && Q.Clock_ < 9.f && K < Way.size()) { if (At.Dist(Way[K]) < 0.4f) { ++K; continue; } const Pt N = Q.W.Slide(At, Norm(Way[K] - At) * (V * Drive::H)); D.SetFoot(N, Norm(Way[K] - At), V, true, false); At = N; Q.Go(); } T(Q.Taken() == (V < 4.f)); if (V < 4.f) T(Q.Heard(EDriveCue::Surrounded) == 1); }
}
static void Bullets() { // the street police hit him on foot: it costs what a bullet costs in the job, and without health he is taken. Who gets behind a wall while they aim is not hit
	JobSetup S; S.Seed = 5; Job J(S); Scene Q(41); Drive& D = *Q.D; Q.Foot(Lane); Q.Wanted(3, Lane); D.bDispatch = false; float All = 0.f; for (int K = 0; K < 60 * 40 && All < 60.f; ++K) { D.People.clear(); Q.Officer(Lane + Pt{9.f, 0.f}); Walker& O = D.People.back(); O.Fear = 0.4f; O.Want = EWant::Aim; O.Left = 0.f; D.Heat = 3; Q.Foot(Lane); Q.Go(); All += D.Me.Hurt; const float Was = J.Me.Health + J.Me.Armour, Hit = D.Me.Hurt; J.StreetShots(D); T(D.Me.Hurt == 0.f); T(Hit > 0.f ? J.Me.Health + J.Me.Armour < Was : J.Me.Health + J.Me.Armour == Was); } T(All >= 60.f); T(!Q.Taken());
	J.Me.Armour = 0.f; J.Me.Health = 10.f; D.Me.Hurt = 16.f; J.StreetShots(D); T(Q.Taken()); T(!J.Me.bDown); T(J.Me.Health > 0.f); T(D.Heat == 0);
	Scene R(42); R.Foot(Lane); R.Wanted(3, Lane); int Shots = 0; for (int K = 0; K < 300; ++K) { R.D->People.clear(); R.Officer(Lane + Pt{9.f, 0.f}); Walker& O = R.D->People.back(); O.Fear = 0.f; O.Face = {1.f, 0.f}; O.Want = EWant::Aim; O.Left = 0.f; R.D->Heat = 3; R.D->Unseen = 2.f; R.Foot(Lane); const int Had = R.Heard(EDriveCue::OfficerFires); R.Go(); Shots += R.Heard(EDriveCue::OfficerFires) - Had; } T(Shots > 50); T(R.D->Me.Hurt == 0.f);
}
static void Theft() { // taking a car while no policeman looks is a clean change of cars, also when a squad car stands near with its back to him; before its eyes it is not
	const Pt At{-26.f, -10.f}; for (const bool bLooks : {false, true}) { Scene Q(43); Drive& D = *Q.D; Q.Foot(At + Pt{0.f, 1.6f}); Q.Wanted(2, At + Pt{60.f, 0.f}); D.Unseen = 9.f; D.bDispatch = false; const int C = D.AddCar(EAuto::Taxi, At, 1.5708f, EDriver::None); const float Yaw = bLooks ? YawOf(Pt{-1.f, 0.f}) : YawOf(Pt{1.f, 0.f}); const int Sq = Q.Squad(At + Pt{22.f, 0.f}, Yaw); D.Cars[size_t(Sq)].Crew = 2; T(Q.W.Sees(D.Cars[size_t(Sq)].At, 1.4f, At, 1.2f));
		for (int K = 0; K < 200 && D.Mine < 0; ++K) { D.Unseen = 9.f; D.Enter(Drive::H); } T(D.Mine == C); Q.Said[0] = 0; for (const DriveCue& X : D.Cues) ++Q.Said[int(X.What)]; D.Cues.clear(); T(Q.Heard(EDriveCue::CarTaken) == 1); T(Q.Heard(EDriveCue::CarForgotten) == 1); T((Q.Heard(EDriveCue::CarKnown) == 1) == bLooks); T(D.Trail.bOther == !bLooks); }
}
static void Eye() { // the camera behind the car goes over a van that stands there, not through it, and does not jump
	Scene Q(44); Drive& D = *Q.D; const Pt At = Open(D, {-40.f, -11.f}, 2.2f); D.SeatIn(D.AddCar(EAuto::Sedan, At, 1.5708f, EDriver::None)); const int V = D.AddCar(EAuto::Truck, At + Pt{20.f, 0.f}, 1.5708f, EDriver::None); float Low = 9.f, Jump = 0.f, Was = 0.f; bool bOver = false;
	for (int K = 0; K < 600; ++K) { auto& C = D.Cars[size_t(V)]; C.At = C.Was = At + Pt{20.f - 0.04f * float(std::min(K, 340)), 0.f}; D.Cars[size_t(D.Mine)].At = At; D.Cars[size_t(D.Mine)].V = {}; D.Wheel = {}; Was = D.Cam.EyeZ; Q.Go(); if (K > 60) Jump = std::max(Jump, std::fabs(D.Cam.EyeZ - Was)); if (D.Gap(C, D.Cam.Eye) < 0.05f) { bOver = true; Low = std::min(Low, D.Cam.EyeZ); } }
	T(bOver); T(Low > 2.7f); T(Jump < 0.06f);
}
int main() { Words(); Hiding(); Unseen(); Bar(); Glimpse(); Weary(); Stands(); ThrownOut(); Grip(); Shots(); Nook_(); OtherCar(); Dark(); Searching(); Tear(); Bullets(); InAndOut(); Fury(); Theft(); Eye(); std::printf("hunt_tests: %d passed, %d failed\n", Pass, Fail); return Fail != 0; }
