// The browser plays the same rules as the Unreal game. This file only passes numbers across: the job, the drive and the city's memory.
// Layouts are listed in Web/src/rules.js and in Docs/JOB_SPEC.md section 6.
#include "NRJob.h"
#define YawOf YawOfDrive // both headers bring this helper
#include "NRDrive.h"
#undef YawOf
#include "NRSave.h"
#include <emscripten/emscripten.h>
#include <memory>
#define API extern "C" EMSCRIPTEN_KEEPALIVE
using namespace nr;

static std::unique_ptr<Job> J; static std::unique_ptr<Drive> D;
static GossipNet City; static int Night = 0; static constexpr int Shop = 0, OwnerId = 90, Line = 1;
static float State[256], Folk[4 + 12 * 96], Goods[4 + 7 * 192], Heard[4 + 9 * 420], Road[128], Autos[4 + Drive::CarFields * Drive::MostCars], Strollers[4 + 12 * Drive::MostWalkers], DriveHeard[4 + 5 * 320], Way[2 + 2 * 96];
static JobInput In; static uint32_t Was = 0; static Controls Wheel; static std::string Text;
static bool bRoam = false, bChase = false; static float BangIn = 0.f, HeldFor = 0.f; static uint32_t SeedNow = 1;

static void Settle() { if (!City.Find(OwnerId)) City.Add(OwnerId, Shop, Line); for (int K = 91; K < 95; ++K) if (!City.Find(K)) City.Add(K, K == 91 ? Shop : -1, K < 93 ? Line : -1); }
static bool OnFoot() { return (bRoam || (J && J->Stage == EJobStage::Getaway)) && D && D->Mine < 0; }

API void nj_forget() { City = GossipNet(); Night = 0; Settle(); }
API int nj_counters() { Settle(); int M = 0; for (ECounter C : City.Counters(Shop)) M |= 1 << int(C); return M; } // how the shop has prepared, as bits of ECounter
API float nj_belief(int Fact) { return City.VenueBelief(Shop, EFact(Fact)); }
API int nj_night() { return Night; }
API void nj_rest(int Nights) { Settle(); City.PassTime(24.f * float(Nights)); Night += Nights; }

// Bag: one hex digit for each gadget, counted from 1. OpenFor: seconds until the shop closes, 0 when it is closed already, below 0 for the usual time.
// Bag -9 opens the plain gray test room instead of the city: the same body, guns and car, five targets, three bags, no people.
API void nj_begin(int Seed, int Level, int Gun, int Deploy, int Bag, int Tricks, float OpenFor) {
	Settle(); JobSetup S; S.Seed = SeedNow = uint32_t(Seed); S.Level = EHardness(std::clamp(Level, 0, 2)); S.Gun = GunFrom(Gun); S.Deploy = EDeploy(std::clamp(Deploy, 0, 2)); S.Tricks = uint32_t(Tricks); S.Counters = City.Counters(Shop);
	S.bGray = Bag == -9; if (S.bGray) { S.Counters.clear(); S.bKeepStreetEmpty = true; OpenFor = 0.f; } else for (unsigned B = unsigned(Bag); B; B >>= 4) S.Bag.push_back(EGadget((B & 15) - 1));
	if (OpenFor >= 0.f) S.OpenFor = OpenFor;
	D.reset(); J = std::make_unique<Job>(S); D = std::make_unique<Drive>(J->W, SeedNow + 7, S.Level); D->bDispatch = false; D->bRoadblockExpected = S.Counters.count(ECounter::Roadblock) > 0;
	if (const World::Place* P = J->W.Find("hideout")) { D->Hideout = P->At; D->HideoutFace = P->Face; }
	bRoam = S.bGray; bChase = false; HeldFor = 0.f; In = {}; Was = 0; Wheel = {};
	if (S.bGray) { J->OpenRoom(); In.Yaw = J->Me.Yaw; D->T.Traffic = D->T.People = 0; D->bRain = false; D->SetFoot(J->Me.At, Heading(J->Me.Yaw), 0.f, false, false); }
}
API void nj_start(int Seed, int Level, int Gun, int Deploy, int Bag, int Tricks) { nj_begin(Seed, Level, Gun, Deploy, Bag, Tricks, -1.f); }
static void Put(Pt P, float Yaw) { Hero& M = J->Me; const float High = J->W.bGray ? J->W.Floor(P, 9.f) : 0.f; M.At = M.Last = J->W.bGray && J->W.Fits(P, High, 1.15f) ? P : J->W.Nearest(P); M.Z = J->W.Floor(M.At, High); M.V = {}; M.Up = 0.f; M.Yaw = In.Yaw = Yaw; }
API void nj_roam(int On, float X, float Y, float Yaw) { bRoam = J->bFree = On != 0; D->bDispatch = bRoam && !J->W.bGray; HeldFor = 0.f; if (bRoam) { J->HandOver(); J->CrewHome(); Put(Pt{X, Y}, Yaw); D->SetFoot(J->Me.At, Heading(Yaw), 0.f, false, false); } } // walking about in the district, no job
API void nj_place(float X, float Y, float Yaw) { Put(Pt{X, Y}, Yaw); } // where the player starts: the front door when the job begins loud. In the test room on top of whatever is there
API void nj_input(float MoveX, float MoveY, float Yaw, float Pitch, int Buttons) { In = JobInput{MoveX, MoveY, Yaw, Pitch, uint32_t(Buttons)}; }
API void nj_wheel(float Throttle, float Steer, int Hand, int Horn) { Wheel = Controls{Throttle, Steer, Hand != 0, Horn != 0}; }
API int nj_gun(int Slot) { return J->SwitchGun(Slot); }
API void nj_order(int Kind, float X, float Y) { J->Order(EOrder(Kind), Pt{X, Y}); }
API int nj_pick(int Slot) { return J->PickGadget(Slot); }
API int nj_dial(int Dir) { return int(J->Dial(Dir)); }
API int nj_handle() { return J->Handle(); }
API void nj_leave_dial() { J->LeaveDial(); }
API int nj_leave_car() { return D->Leave(); }
API void nj_horn() { D->Horn(); }
API float nj_enter_car(float Dt) { return D->Enter(Dt); }
API int nj_combo(int K) { return J->H.Combo[size_t(K)]; }
API int nj_walls(float X, float Y, float Z, float W) { return J ? J->W.Walls(Pt{X, Y}, Pt{Z, W}) : 0; }
API int nj_kind(float X, float Y) { return J ? J->W.Inside(Pt{X, Y}) ? 2 : J->W.OnRoad(Pt{X, Y}) ? 1 : 0 : 0; } // 0 pavement, 1 road, 2 in the shop
API int nj_path(float X, float Y, float Z, float W, float* Out, int Max) { const auto P = J->W.Path(J->W.Nearest(Pt{X, Y}), J->W.Nearest(Pt{Z, W})); int N = 0; for (const Pt& Q : P) if (N < Max) { Out[N * 2] = Q.X; Out[N * 2 + 1] = Q.Y; ++N; } return N; } // for the test player

static void Walk(float Dt) { // on foot without a job: the player's own body from NRJobPlayer.h, and Drive gets the noise
	Hero& M = J->Me; if (D->Leaving > 0.f) { M.At = M.Last = D->Me.At; M.Z = J->W.Floor(M.At, 0.3f); }
	const bool bWas = M.bMasked; M.bInCar = false; const size_t Old = J->Cues.size(); if (D->Trail.Hidden()) { In.MoveX = In.MoveY = 0.f; In.Buttons &= BtnUse; } J->Input(In); J->OnFoot(Dt); if (D->Trail.Hidden()) M.At = M.Last = D->Me.At; if (M.bMasked != bWas) D->MaskChanged(M.bMasked);
	for (size_t K = Old; K < J->Cues.size(); ++K) if (const JobCue& C = J->Cues[K]; C.What == EJobCue::Shot && C.Who == 0) { const Pt L = C.To - C.At; D->ShootAt(C.At, Norm(L), Len(L), J->Gun().Body, true); if (BangIn <= 0.f) { D->Gunshot(C.At, true); BangIn = 0.1f; } }
	const bool bUse = (In.Buttons & BtnUse) != 0; D->SetFoot(M.At, Heading(M.Yaw), M.Speed, M.bMasked, M.bMasked, bUse);
	if (bUse && M.Busy.Do == EDo::None && J->Nearby().Do == EDo::None && D->CarNear(M.At) >= 0) D->Enter(Dt); else D->Entering = 0.f;
	J->StreetShots(*D);
}
static void Held(float Dt) { // under arrest in the free walk: the town goes on, and after a moment he is let go in front of the hideout
	Hero& M = J->Me; if (HeldFor == 0.f) { M.bMasked = false; M.Mask = 0.f; D->MaskChanged(false); } In.MoveX = In.MoveY = 0.f; In.Buttons = 0;
	if ((HeldFor += Dt) < 2.4f) return; HeldFor = 0.f; const Pt R{D->HideoutFace.Y, -D->HideoutFace.X}; Put(D->Hideout + R * 3.f, nr::YawOf(D->HideoutFace)); M.Health = J->T.Health; D->SetFoot(M.At, Heading(M.Yaw), 0.f, false, false); D->Release();
}
API void nj_tick(float Dt) {
	if (!J || !D) return; BangIn -= Dt; const bool bWay = J->Stage == EJobStage::Getaway; D->bRain = J->H.bRaining; D->bTrain = J->H.bTrain; J->W.bRain = J->H.bRaining;
	if (bWay && !bChase) { bChase = true; D->bDispatch = true; D->Mates = J->Aboard(); D->Late = J->LateCars(); D->StartGetaway(J->CarAt, J->CarYaw, J->BagsLoaded(), J->ChaseHeat()); }
	if (bRoam || bWay) {
		if (bRoam && !bWay && D->Getaway == EGetaway::Arrested) Held(Dt);
		D->Wheel = Wheel; if (D->Mine < 0) Walk(Dt); else { D->Me.bUse = (In.Buttons & BtnUse) != 0; if ((In.Buttons & ~Was & BtnUse) && D->Settled() && D->CanLeave()) D->Leave(); } D->Tick(Dt);
		if (D->Mine >= 0) { const Auto& C = D->Cars[size_t(D->Mine)]; Hero& M = J->Me; M.bInCar = true; M.At = M.Last = C.At; M.Z = J->W.Ground(C.At); M.V = C.V; M.Yaw = C.Yaw; M.Speed = C.Speed(); if (std::fabs(M.Speed) > 0.5f && !J->W.bGray) J->Sweep(C.At, Ahead(C.Yaw) * (M.Speed < 0.f ? -1.f : 1.f), std::fabs(M.Speed)); } else if (D->Leaving > 0.f || J->Me.bInCar) { J->Me.At = J->Me.Last = D->Me.At; J->Me.bInCar = false; }
		if (bWay) { J->SetGetaway(D->Mine >= 0 ? D->Cars[size_t(D->Mine)].At : J->CarAt, D->Mine >= 0 ? D->Cars[size_t(D->Mine)].Yaw : J->CarYaw); J->Tick(Dt); const int All = std::max(1, J->BagsLoaded());
			if (D->Getaway == EGetaway::Delivered) J->ReachHideout(float(std::min(D->BagsHome(), All)) / float(All)); else if (D->Getaway == EGetaway::Arrested) J->GetawayLost(float(std::min(D->Sent, All)) / float(All));
			else if (D->Mine < 0 && J->HomeOnFoot(D->Hideout, D->Quiet(), Dt)) { J->ReachHideout(float(std::min(D->BagsHome(), All)) / float(All)); D->Release(); } } // without a car: what he and the crew carry comes home
		Was = In.Buttons; return;
	}
	J->Input(In); J->Tick(Dt); D->SetFoot(J->Me.At, Heading(J->Me.Yaw), J->Me.Speed, J->Me.bMasked, J->Me.bMasked); D->Tick(Dt); Was = In.Buttons;
	if (BangIn <= 0.f) for (const JobCue& C : J->Cues) if (C.What == EJobCue::Shot) { D->Gunshot(C.At, C.Who == 0); BangIn = 0.4f; break; }
}
API float* nj_state() {
	float* P = State; const auto Put = [&](float V) { *P++ = V; }; const auto PutAll = [&](const auto& B) { std::memcpy(P, &B, sizeof(B)); P += sizeof(B) / sizeof(float); }; const Hero& M = J->Me; const Heist& H = J->H; const bool bWalk = OnFoot() || bRoam; const JobOffer O = bWalk && !J->W.bGray ? JobOffer{} : J->Nearby(); Pt G; const EGoal Goal = bRoam ? EGoal::None : J->Goal(G); const int S = M.Slot & 1;
	Put(float(int(J->Stage))); Put(J->Clock); Put(M.At.X); Put(M.At.Y); Put(M.Yaw); Put(M.Health); Put(M.Armour); Put(M.bDown ? std::max(0.001f, M.DownLeft / J->T.DownTime) : 0.f); Put(M.bMasked); Put(float(int(M.Gun[S]))); // 0
	Put(float(M.Mag[S])); Put(float(M.Reserve[S])); Put(M.Spread); Put(M.RecoilPitch); Put(M.RecoilYaw); Put(float(int(M.Busy.Do))); Put(J->Busy()); Put(float(int(O.Do))); Put(float(O.With)); int Kind = 0; for (const LootBag& B : J->Bags) if (B.Id == M.Bag && M.Bag) Kind = int(B.Kind); Put(float(Kind)); // 10
	Put(float(J->Wave)); Put(float(int(J->Phase))); Put(J->PhaseLeft); Put(float(J->PoliceAlive())); Put(float(J->Hostages())); Put(float(M.Ropes)); Put(J->Bit.Done); Put(float(int(J->Bit.State))); Put(H.Map.Power[1]); Put(float(J->BagsLoaded())); // 20
	Put(float(J->T.BagsNeeded)); Put(float(J->BagsLeft())); Put(float(J->Result.Share)); Put(J->ClockDue); Put(float(D->Heat)); Put(float(int(J->Car))); Put(J->CarAt.X); Put(J->CarAt.Y); Put(J->CarYaw); Put(H.bRaining); // 30
	Put(H.bTrain); Put(float(int(Goal))); Put(G.X); Put(G.Y); Put(M.Speed); Put(M.bCrouched); Put(M.bAiming); Put(J->Hidden()); Put(J->Suspicion()); Put(J->Noise()); // 40
	Put(O.Seconds); Put(O.At.X); Put(O.At.Y); Put(J->AtDial()); Put(float(H.Safe.At())); Put(float(H.Safe.Progress())); Put(H.bSafeOpened); Put(H.Whisper()); Put(H.Map.Doors[0].bOpen); Put(H.Map.Doors[1].bOpen); // 50
	Put(H.Map.Doors[2].bOpen); Put(J->W.bBackOpen); Put(J->W.bShutterOpen); Put(H.Map.Power[2]); Put(float(M.Mag[1 - S])); Put(float(M.Reserve[1 - S])); Put(float(S)); Put(float(M.Kits)); Put(float(int(J->Setup.Deploy))); Put(M.ReloadLeft); // 60
	Put(M.Switch); Put(M.Stamina); Put(M.Tear); Put(M.HurtAgo); Put(M.Stun); Put(M.Mask); Put(M.DownLeft); Put(M.ReviveFor); Put(M.bSprinting); Put(M.bTaken); // 70
	Put(M.bInCar); Put(M.bKey); Put(J->CarIn); Put(float(J->PunchesLeft)); Put(float(J->SecondsLoud())); Put(J->bPage); Put(J->bCrewIn); Put(J->ClockIsOurs()); Put(float(H.Wren.Bag.size())); // 80..88
	for (size_t K = 0; K < 4; ++K) Put(K < H.Wren.Bag.size() ? float(int(H.Wren.Bag[K])) : -1.f); for (size_t K = 0; K < 4; ++K) Put(K < H.Taken.size() && H.Taken[K]); for (size_t K = 0; K < 5; ++K) Put(K < J->Counters.size() ? float(J->Counters[K].State) : 2.f); // 89, 93, 97..101
	Put(H.bBell); Put(H.bPoliceCalled); Put(J->Gun().Reload); Put(M.MeleeIn); Put(float(int(M.Gun[1 - S]))); Put(float(M.Downs)); Put(J->bOpen); Put(H.bLineCut); Put(J->WatchmanUp()); Put(H.LightOnThief()); // 102..111
	Put(bRoam); Put(OnFoot()); Put(D->Entering); Put(M.Armour > 0.f || J->T.Armour <= 0.f); Put(H.WayOpened[1]); Put(H.WayOpened[2]); Put(J->Result.bLoud); // 112..118
	for (int K = 0; K < 3; ++K) { const Mate& C = J->Crew[K]; Put(std::max(0.f, C.Health / J->T.MateHealth)); Put(C.Armour / J->T.MateArmour); Put(float(int(C.Task))); Put(C.DownLeft); Put(C.Bag != 0); Put(float(int(C.Order))); } // 119, 6 numbers each
	Put(J->EyeOfMe() - M.Z); Put(M.Z); Put(M.V.X); Put(M.V.Y); Put(M.Slide); Put(M.Climb); Put(M.ClimbH); Put(M.Lean); Put(M.bAir); Put(M.Up); // 137
	Put(J->W.Wet(M.At)); Put(J->W.bGray); Put(float(J->W.Corner(M.At, Heading(M.Yaw), M.Z))); Put(M.Go.Aim); Put(M.Go.Stride); Put(M.Go.Land); Put(M.Go.bWinded); Put(M.Pitch); // 147..154
	for (float A : H.Map.Ajar) Put(A); Put(M.Go.FireSoon > 0.f && M.Go.Ready > 0.f); PutAll(J->Twist.Show(*J)); PutAll(J->Siege.Show(*J)); PutAll(J->ShowGear()); // 164..195 for Unreal, phase 4. 155..161. The last: he wants to fire and the gun is still on its way up from a run
	return State;
}
API float* nj_people() {
	int N = 0; J->EachBody([&](const Body& B) { if (N >= 96 || (J->W.bGray && B.Id >= 900)) return; float* P = Folk + 1 + 12 * N++; P[0] = float(B.Id); P[1] = float(int(B.Kind)); P[2] = B.At.X; P[3] = B.At.Y; P[4] = YawOf(B.Face); P[5] = B.Speed; P[6] = float(int(B.Pose)); P[7] = B.PoseTime; P[8] = B.Health; P[9] = float(B.Gun); P[10] = float(B.Flags); P[11] = B.AimPitch; }); Folk[0] = float(N); return Folk;
}
API float* nj_things() { int N = 0; const auto Put = [&](int Id, EThing K, Pt At, float Z, float Yaw, float S) { if (N >= 192) return; float* P = Goods + 1 + 7 * N++; P[0] = float(Id); P[1] = float(int(K)); P[2] = At.X; P[3] = At.Y; P[4] = Z; P[5] = Yaw; P[6] = S; };
	J->EachThing(Put); if (J->W.bGray) for (const Cop& C : J->Cops) Put(C.Id, EThing::Target, C.At, 0.f, YawOf(C.Face), C.bUp ? C.Health / 75.f : 0.f); Goods[0] = float(N); return Goods; } // a target's state: 1 fresh, 0 down
API float* nj_cues() { int N = 0; for (const JobCue& C : J->Cues) { if (N >= 420) break; float* P = Heard + 1 + 9 * N++; P[0] = float(int(C.What)); P[1] = float(C.Who); P[2] = C.At.X; P[3] = C.At.Y; P[4] = C.Z; P[5] = C.To.X; P[6] = C.To.Y; P[7] = C.ZTo; P[8] = C.Value; } J->Cues.clear(); Heard[0] = float(N); return Heard; }
// ---- the drive ----
API float* nj_drive() {
	float* P = Road; const auto Put = [&](float V) { *P++ = V; }; const auto PutAll = [&](const auto& B) { std::memcpy(P, &B, sizeof(B)); P += sizeof(B) / sizeof(float); }; const bool bIn = D->Mine >= 0; static const Auto None; const Auto& C = bIn ? D->Cars[size_t(D->Mine)] : None; const ChaseCam& V = D->Cam;
	Put(bIn); Put(C.Speed()); Put(C.Rpm); Put(float(C.Gear)); Put(C.Shift); Put(C.Slip); Put(C.Health); Put(float(D->Heat)); Put(D->Known); Put(D->bSeen); // 0
	Put(D->Unseen); Put(float(int(D->Getaway))); Put(D->Hideout.X); Put(D->Hideout.Y); Put(D->Boxed); Put(D->Entering); Put(D->Leaving); Put(V.Eye.X); Put(V.Eye.Y); Put(V.EyeZ); // 10
	Put(V.Look.X); Put(V.Look.Y); Put(V.LookZ); Put(V.Fov); Put(V.Roll); Put(V.Shake); Put(float(D->CarNear(J->Me.At))); Put(float(C.Bags)); Put(float(C.Surface)); Put(C.Impact); // 20
	Put(D->AtHome); Put(float(D->Pursuers())); Put(D->Block.bUp); Put(D->Block.At.X); Put(D->Block.At.Y); Put(D->T.LoseAfter); Put(float(D->LostBags)); Put(D->CanLeave()); Put(C.Throttle); Put(float(C.Id)); // 30
	Put(D->Spot().X); Put(D->Spot().Y); Put(D->ChaseFor); Put(D->LastSeen.X); Put(D->LastSeen.Y); Put(D->T.ForceOut); Put(C.Steer); Put(D->BoothRings); Put(D->Indoors); // 40..48
	for (const Score& S : D->Scores) { Put(float(int(S.State))); Put(S.T); Put(S.Got); Put(S.Need); Put(S.bEyes); Put(S.At.X); Put(S.At.Y); Put(float(S.Paid)); } PutAll(D->Trail.Show(*D)); Put(float(D->CarParts)); Put(D->Pocket); // 48, 8 numbers each, then 81..98 for Unreal, phase 4
	return Road;
}
API float* nj_cars() { Autos[0] = float(D->PutCars(Autos + 1, int(Drive::MostCars))); return Autos; }
API float* nj_walkers() { Strollers[0] = float(D->PutPeople(Strollers + 1, int(Drive::MostWalkers))); return Strollers; }
API float* nj_drive_cues() { int N = 0; for (const DriveCue& C : D->Cues) { if (N >= 300) break; float* P = DriveHeard + 1 + 5 * N++; P[0] = float(int(C.What)); P[1] = float(C.Who); P[2] = C.At.X; P[3] = C.At.Y; P[4] = C.Value; } D->Cues.clear(); DriveHeard[0] = float(N); return DriveHeard; }
API float* nj_route() { static Pt R[96]; const int N = D->Route(R, 96, D->Spot()); for (int K = 0; K < N; ++K) { Way[1 + K * 2] = R[K].X; Way[2 + K * 2] = R[K].Y; } Way[0] = float(N); return Way; }
API float* nj_pilot(float Dt, float Top, float Bend) { // for tests: what a decent driver would do now, throttle and steering from -1 to 1. It drives nothing: the test presses the keys
	static float Out[4]; static Flow F; static Pt To; static float Slack = 0.f; static const Drive* For = nullptr; std::fill(Out, Out + 4, 0.f); if (!D || D->Mine < 0) return Out; auto& C = D->Cars[size_t(D->Mine)]; const bool bCan = D->Heat == 0 || (D->Heat <= D->T.GateHeat && (D->Unseen > 2.f || C.At.Dist(D->Hideout) > 45.f)); Slack -= Dt;
	if (For != D.get()) { For = D.get(); F = Flow{}; Slack = 0.f; }
	if (!bCan && (Slack <= 0.f || C.At.Dist(To) < 16.f || !F.Ready())) { Slack = 7.f; float Most = -1e9f; for (const auto& L : D->Legs) { if (!L.bRoad) continue; const Pt P = Blend(L.P[0], L.P[1], 0.5f); const float Way_ = P.Dist(C.At); if (Way_ < 28.f) continue; float Near = 90.f, Side = 0.f; for (const auto& O : D->Cars) if (!O.bGhost && O.By == EDriver::Police && O.Health > 0.f) { Near = std::min(Near, O.At.Dist(P)); const Pt B = O.At - C.At; if (Len(B) < 40.f) Side = std::max(Side, Dot(Norm(P - C.At), Norm(B))); } const float V = Near * 0.7f - std::fabs(Way_ - 65.f) * 0.4f - Side * 26.f + Dot(Norm(P - C.At), Ahead(C.Yaw)) * 22.f; if (V > Most) { Most = V; To = P; } } F.Start(D->Map, To); F.Finish(D->Map); }
	const float Gap = C.At.Dist(D->Hideout); const Controls O = D->Pilot(C, bCan || !F.Ready() ? D->Home : F, bCan && Gap < 14.f ? std::max(0.f, (Gap - 1.f) * 1.2f) : Top, Bend, Dt); Out[0] = O.Throttle; Out[1] = O.Steer; Out[2] = bCan ? 1.f : 0.f; Out[3] = O.bHand ? 1.f : 0.f; return Out;
}
API float* nj_map() { // for the drawn map: roads as two corners, then buildings as place, turn and half sizes
	static float M[2 + 4 * 32 + 5 * 640]; int R = 0, B = 0; float* P = M + 2; for (const auto& Q : district::Roads) if (R < 32) { P[0] = Q[0].X; P[1] = Q[0].Y; P[2] = Q[1].X; P[3] = Q[1].Y; P += 4; ++R; }
	for (const auto& Q : district::Boxes) if (B < 640 && Q.Z1 > 3.f && Q.HX > 1.f && Q.HY > 1.f) { P[0] = Q.X; P[1] = Q.Y; P[2] = Q.Yaw; P[3] = Q.HX; P[4] = Q.HY; P += 5; ++B; } M[0] = float(R); M[1] = float(B); return M;
}
API float* nj_boxes() { static float M[1 + 8 * 1200]; int N = 0; const auto Put = [&](const district::BoxDef& Q) { if (N >= 1200) return; float* P = M + 1 + 8 * N++; P[0] = Q.X; P[1] = Q.Y; P[2] = Q.Yaw * 0.0174533f; P[3] = Q.HX; P[4] = Q.HY; P[5] = Q.Z0; P[6] = Q.Z1; P[7] = float(Q.Kind); }; if (J && J->W.bGray) for (const auto& Q : graymap::Boxes) Put(Q); else for (const auto& Q : district::Boxes) Put(Q); M[0] = float(N); return M; }
API float* nj_stand() { // the clock of the traffic lights, then for every parked car of the plan: number of the car that stands there now, or -1
	static float M[2 + 256]; const auto& C = J->W.Cars(); const int N = std::min(int(C.size()), 256); M[0] = D->Clock; M[1] = float(N); for (int K = 0; K < N; ++K) M[2 + K] = C[size_t(K)].bHere ? 0.f : -1.f; for (const Auto& A : D->Cars) if (A.Stand >= 0 && A.Stand < N && M[2 + A.Stand] == 0.f) M[2 + A.Stand] = float(A.Id); return M;
}
// ---- the gray room and the tests ----
API float nj_gap(float X, float Y, float Z) { return J->W.Gap(Pt{X, Y}, Z, 0.5f); } // metres from a point to the nearest solid thing, 0 inside one, at most 0.5
API void nj_car(float X, float Y, float Yaw) { if (D && D->Mine >= 0) { Auto& C = D->Cars[size_t(D->Mine)]; const Pt Off = Pt{X, Y} - C.At; C.At = C.Was = C.At + Off; C.Yaw = C.YawWas = Yaw; C.V = {}; C.Spin = C.Impact = C.Tip = C.TipV = C.Upset = C.Stuck = C.Freeing = 0.f; C.Bent = {}; C.bGhost = C.bSleep = false; } } // the player's car, standing, for the tests of the yard
API int nj_solid(float X, float Y, float Z) { return J->W.Gap(Pt{X, Y}, Z, 0.05f) <= 0.001f; }
API int nj_sees(float X, float Y, float Z, float X2, float Y2, float Z2) { return J->W.Reach(Pt{X, Y}, Z, Pt{X2, Y2}, Z2) >= 0.999f; } // nothing solid in between; glass counts as solid where the rules say so
API int nj_free(float X, float Y, float Z, float Tall) { return J->W.Fits(Pt{X, Y}, Z, Tall); }
API float nj_floor(float X, float Y, float Z) { return J->W.Floor(Pt{X, Y}, Z); }
API const char* nj_room() { // what the gray room is made of, so that the picture and the tests ask the same source
	using namespace graymap; Text = "{"; const auto N = [](float V) { char B[24]; std::snprintf(B, sizeof B, "%.4g", double(V)); return std::string(B); };
	const auto List = [&](const char* Name, const auto& L, const auto& One) { if (Text.size() > 1) Text += ','; Text += '"'; Text += Name; Text += "\":["; bool b = false; for (const auto& Q : L) { if (b) Text += ','; b = true; Text += '['; One(Q); Text += ']'; } Text += ']'; };
	List("marks", Marks, [&](const Mark& Q) { Text += N(Q.X) + "," + N(Q.Y) + "," + N(Q.Z) + "," + N(Q.Yaw) + "," + N(Q.Size) + ",\"" + Q.Text + "\""; });
	List("stations", Stations, [&](const Station& Q) { Text += "\"" + std::string(Q.Id) + "\"," + N(Q.X) + "," + N(Q.Y) + "," + N(Q.Yaw); });
	List("cones", Cones, [&](const district::XY& Q) { Text += N(Q.X) + "," + N(Q.Y); }); List("targets", Targets, [&](const district::XY& Q) { Text += N(Q.X) + "," + N(Q.Y); });
	Text += ",\"wet\":["; for (int K = 0; K < 4; ++K) Text += (K ? "," : "") + N(WetPatch[K]); Text += "]}"; return Text.c_str();
}
// ---- words ----
API const char* nj_names() {
	Text = "{\"job\":" + Job::NamesJson() + ",\"carFields\":" + std::to_string(Drive::CarFields) + ",\"drive\":["; for (const char* N : DriveCueNames) { Text += '"'; Text += N; Text += "\","; } Text.back() = ']'; Text += ",\"autos\":["; for (const AutoDef& A : AutoDefs) { Text += '"'; Text += A.Name; Text += "\","; } Text.back() = ']';
	Text += ",\"guns\":["; for (const GunDef& G : Guns) { Text += "{\"name\":\""; Text += G.Name; Text += "\",\"mag\":" + std::to_string(G.Magazine) + ",\"reserve\":" + std::to_string(G.Reserve) + ",\"body\":" + std::to_string(G.Body) + ",\"head\":" + std::to_string(G.Head) + ",\"rate\":" + std::to_string(G.Rate) + ",\"reload\":" + std::to_string(G.Reload) + ",\"shells\":" + (G.bShells ? "1" : "0") + ",\"pellets\":" + std::to_string(G.Pellets) + "},"; } Text.back() = ']'; Text += '}'; return Text.c_str();
}
API const char* nj_result() { Text = J->ResultJson(); return Text.c_str(); }
API int nj_finish() { Settle(); const int Seen = J->SpreadWord(City, Shop, Night, OwnerId, Line); ++Night; return Seen; } // once after a job: the survivors talk
API const char* nj_save(int Cash) { SaveGame S; S.Cash = Cash; for (int K = 0; K < std::min(Night, 60); ++K) S.VaultsRobbed.insert(K); for (const auto& P : City.All()) if (!P.second.Knows.empty()) S.Memory[P.first] = P.second.Knows; Text = WriteSave(S); return Text.c_str(); }
API int nj_load(const char* Saved) { // the cash, or -1 when the text is damaged
	SaveGame S; if (!ReadSave(Saved, S)) return -1; City = GossipNet(); Settle(); Night = int(S.VaultsRobbed.size());
	for (const auto& P : S.Memory) { if (!City.Find(P.first)) { City.Add(P.first, Shop, Line); City.Silence(P.first); } City.Find(P.first)->Knows = P.second; } return S.Cash;
}
