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
static float State[192], Folk[4 + 12 * 96], Goods[4 + 7 * 192], Heard[4 + 9 * 420], Road[96], Autos[4 + Drive::CarFields * Drive::MostCars], Strollers[4 + 12 * Drive::MostWalkers], DriveHeard[4 + 5 * 320], Way[2 + 2 * 96];
static JobInput In; static uint32_t Was = 0; static Controls Wheel; static std::string Text;
static bool bRoam = false, bChase = false; static float FootSpeed = 0.f, FireIn = 0.f, BangIn = 0.f; static Pt FootAt; static uint32_t SeedNow = 1;

static void Settle() { if (!City.Find(OwnerId)) City.Add(OwnerId, Shop, Line); for (int K = 91; K < 95; ++K) if (!City.Find(K)) City.Add(K, K == 91 ? Shop : -1, K < 93 ? Line : -1); }
static bool OnFoot() { return (bRoam || (J && J->Stage == EJobStage::Getaway)) && D && D->Mine < 0; }

API void nj_forget() { City = GossipNet(); Night = 0; Settle(); }
API int nj_counters() { Settle(); int M = 0; for (ECounter C : City.Counters(Shop)) M |= 1 << int(C); return M; } // how the shop has prepared, as bits of ECounter
API float nj_belief(int Fact) { return City.VenueBelief(Shop, EFact(Fact)); }
API int nj_night() { return Night; }
API void nj_rest(int Nights) { Settle(); City.PassTime(24.f * float(Nights)); Night += Nights; }

// Bag: one hex digit for each gadget, counted from 1. OpenFor: seconds until the shop closes, 0 when it is closed already, below 0 for the usual time.
API void nj_begin(int Seed, int Level, int Gun, int Deploy, int Bag, int Tricks, float OpenFor) {
	Settle(); JobSetup S; S.Seed = SeedNow = uint32_t(Seed); S.Level = EHardness(std::clamp(Level, 0, 2)); S.Gun = EGun(Gun & 3); S.Deploy = EDeploy(std::clamp(Deploy, 0, 2)); S.Tricks = uint32_t(Tricks); S.Counters = City.Counters(Shop);
	for (unsigned B = unsigned(Bag); B; B >>= 4) S.Bag.push_back(EGadget((B & 15) - 1));
	if (OpenFor >= 0.f) S.OpenFor = OpenFor;
	D.reset(); J = std::make_unique<Job>(S); D = std::make_unique<Drive>(J->W, SeedNow + 7, S.Level); D->bDispatch = false; D->bRoadblockExpected = S.Counters.count(ECounter::Roadblock) > 0;
	if (const World::Place* P = J->W.Find("hideout")) { D->Hideout = P->At; D->HideoutFace = P->Face; }
	bRoam = bChase = false; In = {}; Was = 0; Wheel = {};
}
API void nj_start(int Seed, int Level, int Gun, int Deploy, int Bag, int Tricks) { nj_begin(Seed, Level, Gun, Deploy, Bag, Tricks, -1.f); }
API void nj_roam(int On, float X, float Y, float Yaw) { bRoam = On != 0; if (bRoam) { FootAt = J->W.Nearest(Pt{X, Y}); In.Yaw = Yaw; D->bDispatch = true; D->SetFoot(FootAt, Heading(Yaw), 0.f, false, false); } else D->bDispatch = false; } // walking about in the district, no job
API void nj_place(float X, float Y, float Yaw) { J->Me.At = J->Me.Last = J->W.Nearest(Pt{X, Y}); J->Me.Yaw = In.Yaw = Yaw; } // where the player starts: the front door when the job begins loud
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

static void Walk(float Dt) { // on foot in the district
	Hero& M = J->Me; const uint32_t B = In.Buttons, New = B & ~Was; const float L = std::min(1.f, std::hypot(In.MoveX, In.MoveY)); const bool bLow = (B & BtnCrouch) != 0, bRun = (B & BtnSprint) != 0 && !bLow && In.MoveY > 0.2f;
	const Pt F = Heading(In.Yaw), R{F.Y, -F.X}, Go = R * In.MoveX + F * In.MoveY; const float Top = L * (bLow ? J->T.Sneak : bRun ? J->T.Sprint : J->T.Walk);
	const Pt Was_ = FootAt; if (D->Leaving > 0.f) FootAt = D->Me.At; else if (L > 0.02f) FootAt = J->W.Slide(FootAt, Norm(Go) * (Top * Dt)); FootSpeed = Dt > 0.f ? FootAt.Dist(Was_) / Dt : 0.f;
	M.Yaw = In.Yaw; M.Pitch = In.Pitch; M.At = FootAt; M.Speed = FootSpeed; M.bCrouched = bLow; M.bSprinting = bRun && FootSpeed > 4.f; M.bAiming = (B & BtnAim) != 0 && M.bMasked; M.bInCar = false;
	if (New & BtnMask) { M.bMasked = !M.bMasked; D->MaskChanged(M.bMasked); J->Cues.push_back(JobCue{M.bMasked ? EJobCue::MaskOn : EJobCue::MaskOff, 0, FootAt, 1.6f}); }
	FireIn -= Dt; const GunDef& G = J->Gun(); M.RecoilPitch *= std::exp(-J->T.RecoilFall * Dt); M.RecoilYaw *= std::exp(-J->T.RecoilFall * Dt);
	if (M.bMasked && (B & BtnFire) && FireIn <= 0.f && (G.bAuto || (New & BtnFire)) && M.Mag[M.Slot] > 0) {
		FireIn = 1.f / G.Rate; --M.Mag[M.Slot]; const Ray S = RayAt(FootAt, J->EyeOfMe(), In.Yaw, In.Pitch); const float T = J->W.Reach(FootAt, S.Z, FootAt + S.Dir * 60.f, S.Z + S.Rise * 60.f) * 60.f;
		D->ShootAt(FootAt, S.Dir, T, G.Body, true); D->Gunshot(FootAt, true); M.RecoilPitch += G.KickPitch; J->Cues.push_back(JobCue{EJobCue::Shot, 0, FootAt, S.Z, FootAt + S.Dir * T, S.Z + S.Rise * T, float(int(M.Gun[M.Slot]))});
	}
	if ((New & BtnReload) && M.Reserve[M.Slot] > 0 && M.Mag[M.Slot] < G.Magazine) { const int N = std::min(G.Magazine - M.Mag[M.Slot], M.Reserve[M.Slot]); M.Mag[M.Slot] += N; M.Reserve[M.Slot] -= N; J->Cues.push_back(JobCue{EJobCue::Reload, 0, FootAt, 1.2f}); }
	D->SetFoot(FootAt, F, FootSpeed, M.bMasked, M.bMasked, (B & BtnUse) != 0);
	if ((B & BtnUse) && D->CarNear(FootAt) >= 0) D->Enter(Dt); else D->Entering = 0.f;
}
API void nj_tick(float Dt) {
	if (!J || !D) return; BangIn -= Dt; const bool bWay = J->Stage == EJobStage::Getaway; D->bRain = J->H.bRaining; D->bTrain = J->H.bTrain;
	if (bWay && !bChase) { bChase = true; D->bDispatch = true; D->bCrewAboard = true; D->StartGetaway(J->CarAt, J->CarYaw, J->BagsLoaded(), J->Result.bLoud ? 3 : 0); FootAt = J->CarAt; }
	if (bRoam || bWay) {
		D->Wheel = Wheel; if (D->Mine < 0) Walk(Dt); else { D->Me.bUse = (In.Buttons & BtnUse) != 0; if ((In.Buttons & ~Was & BtnUse) && D->CanLeave()) { D->Leave(); FootAt = D->Me.At; } } D->Tick(Dt);
		if (D->Mine >= 0) { const Auto& C = D->Cars[size_t(D->Mine)]; J->Me.bInCar = true; J->Me.At = FootAt = C.At; J->Me.Yaw = C.Yaw; J->Me.Speed = C.Speed(); } else if (D->Leaving > 0.f || J->Me.bInCar) { FootAt = D->Me.At; J->Me.bInCar = false; }
		if (bWay) { J->SetGetaway(D->Mine >= 0 ? D->Cars[size_t(D->Mine)].At : J->CarAt, D->Mine >= 0 ? D->Cars[size_t(D->Mine)].Yaw : J->CarYaw); J->Tick(Dt); const int All = std::max(1, J->BagsLoaded());
			if (D->Getaway == EGetaway::Delivered) J->ReachHideout(1.f - float(std::min(D->LostBags, All)) / float(All)); else if (D->Getaway == EGetaway::Arrested) J->GetawayLost(); }
		Was = In.Buttons; return;
	}
	J->Input(In); J->Tick(Dt); D->SetFoot(J->Me.At, Heading(J->Me.Yaw), J->Me.Speed, J->Me.bMasked, J->Me.bMasked); D->Tick(Dt); Was = In.Buttons;
	if (BangIn <= 0.f) for (const JobCue& C : J->Cues) if (C.What == EJobCue::Shot) { D->Gunshot(C.At, C.Who == 0); BangIn = 0.4f; break; }
}
API float* nj_state() {
	float* P = State; const auto Put = [&](float V) { *P++ = V; }; const Hero& M = J->Me; const Heist& H = J->H; const bool bWalk = OnFoot() || bRoam; const JobOffer O = bWalk ? JobOffer{} : J->Nearby(); Pt G; const EGoal Goal = bRoam ? EGoal::None : J->Goal(G); const int S = M.Slot & 1;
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
	return State;
}
API float* nj_people() {
	int N = 0; J->EachBody([&](const Body& B) { if (N >= 96) return; float* P = Folk + 1 + 12 * N++; P[0] = float(B.Id); P[1] = float(int(B.Kind)); P[2] = B.At.X; P[3] = B.At.Y; P[4] = YawOf(B.Face); P[5] = B.Speed; P[6] = float(int(B.Pose)); P[7] = B.PoseTime; P[8] = B.Health; P[9] = float(B.Gun); P[10] = float(B.Flags); P[11] = B.AimPitch; }); Folk[0] = float(N); return Folk;
}
API float* nj_things() { int N = 0; J->EachThing([&](int Id, EThing K, Pt At, float Z, float Yaw, float S) { if (N >= 192) return; float* P = Goods + 1 + 7 * N++; P[0] = float(Id); P[1] = float(int(K)); P[2] = At.X; P[3] = At.Y; P[4] = Z; P[5] = Yaw; P[6] = S; }); Goods[0] = float(N); return Goods; }
API float* nj_cues() { int N = 0; for (const JobCue& C : J->Cues) { if (N >= 420) break; float* P = Heard + 1 + 9 * N++; P[0] = float(int(C.What)); P[1] = float(C.Who); P[2] = C.At.X; P[3] = C.At.Y; P[4] = C.Z; P[5] = C.To.X; P[6] = C.To.Y; P[7] = C.ZTo; P[8] = C.Value; } J->Cues.clear(); Heard[0] = float(N); return Heard; }
// ---- the drive ----
API float* nj_drive() {
	float* P = Road; const auto Put = [&](float V) { *P++ = V; }; const bool bIn = D->Mine >= 0; static const Auto None; const Auto& C = bIn ? D->Cars[size_t(D->Mine)] : None; const ChaseCam& V = D->Cam;
	Put(bIn); Put(C.Speed()); Put(C.Rpm); Put(float(C.Gear)); Put(C.Shift); Put(C.Slip); Put(C.Health); Put(float(D->Heat)); Put(D->Known); Put(D->bSeen); // 0
	Put(D->Unseen); Put(float(int(D->Getaway))); Put(D->Hideout.X); Put(D->Hideout.Y); Put(D->Boxed); Put(D->Entering); Put(D->Leaving); Put(V.Eye.X); Put(V.Eye.Y); Put(V.EyeZ); // 10
	Put(V.Look.X); Put(V.Look.Y); Put(V.LookZ); Put(V.Fov); Put(V.Roll); Put(V.Shake); Put(float(D->CarNear(FootAt))); Put(float(C.Bags)); Put(float(C.Surface)); Put(C.Impact); // 20
	Put(D->AtHome); Put(float(D->Pursuers())); Put(D->Block.bUp); Put(D->Block.At.X); Put(D->Block.At.Y); Put(D->T.LoseAfter); Put(float(D->LostBags)); Put(D->CanLeave()); Put(C.Throttle); Put(float(C.Id)); // 30
	Put(D->Spot().X); Put(D->Spot().Y); Put(D->ChaseFor); Put(D->LastSeen.X); Put(D->LastSeen.Y); Put(D->T.ForceOut); Put(C.Steer); Put(D->BoothRings); // 40..47
	for (const Score& S : D->Scores) { Put(float(int(S.State))); Put(S.T); Put(S.Got); Put(S.Need); Put(S.bEyes); Put(S.At.X); Put(S.At.Y); Put(float(S.Paid)); } // 48, 8 numbers each
	return Road;
}
API float* nj_cars() { Autos[0] = float(D->PutCars(Autos + 1, int(Drive::MostCars))); return Autos; }
API float* nj_walkers() { Strollers[0] = float(D->PutPeople(Strollers + 1, int(Drive::MostWalkers))); return Strollers; }
API float* nj_drive_cues() { int N = 0; for (const DriveCue& C : D->Cues) { if (N >= 300) break; float* P = DriveHeard + 1 + 5 * N++; P[0] = float(int(C.What)); P[1] = float(C.Who); P[2] = C.At.X; P[3] = C.At.Y; P[4] = C.Value; } D->Cues.clear(); DriveHeard[0] = float(N); return DriveHeard; }
API float* nj_route() { static Pt R[96]; const int N = D->Route(R, 96, D->Spot()); for (int K = 0; K < N; ++K) { Way[1 + K * 2] = R[K].X; Way[2 + K * 2] = R[K].Y; } Way[0] = float(N); return Way; }
API float* nj_map() { // for the drawn map: roads as two corners, then buildings as place, turn and half sizes
	static float M[2 + 4 * 32 + 5 * 640]; int R = 0, B = 0; float* P = M + 2; for (const auto& Q : district::Roads) if (R < 32) { P[0] = Q[0].X; P[1] = Q[0].Y; P[2] = Q[1].X; P[3] = Q[1].Y; P += 4; ++R; }
	for (const auto& Q : district::Boxes) if (B < 640 && Q.Z1 > 3.f && Q.HX > 1.f && Q.HY > 1.f) { P[0] = Q.X; P[1] = Q.Y; P[2] = Q.Yaw; P[3] = Q.HX; P[4] = Q.HY; P += 5; ++B; } M[0] = float(R); M[1] = float(B); return M;
}
API float* nj_boxes() { static float M[1 + 8 * 1200]; int N = 0; for (const auto& Q : district::Boxes) if (N < 1200) { float* P = M + 1 + 8 * N++; P[0] = Q.X; P[1] = Q.Y; P[2] = Q.Yaw * 0.0174533f; P[3] = Q.HX; P[4] = Q.HY; P[5] = Q.Z0; P[6] = Q.Z1; P[7] = float(Q.Kind); } M[0] = float(N); return M; }
API float* nj_stand() { // the clock of the traffic lights, then for every parked car of the plan: number of the car that stands there now, or -1
	static float M[2 + 256]; const auto& C = J->W.Cars(); const int N = std::min(int(C.size()), 256); M[0] = D->Clock; M[1] = float(N); for (int K = 0; K < N; ++K) M[2 + K] = C[size_t(K)].bHere ? 0.f : -1.f; for (const Auto& A : D->Cars) if (A.Stand >= 0 && A.Stand < N && M[2 + A.Stand] == 0.f) M[2 + A.Stand] = float(A.Id); return M;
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
