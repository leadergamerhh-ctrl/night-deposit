// The whole game in Unreal, the part without Unreal in it: it owns the rules and steps them exactly as Web/bridge_job.cpp does for the browser,
// 60 times a second whatever the picture rate. Tests/game_check.cpp holds every number of every step against the real bridge.
//
//   Memory City;  Run R;  R.Begin(Plan, City);
//   each picture:  R.Look(...); R.Hold(...); R.Press(...) for taps; R.Advance(Dt);  read R.Shown() and R.Events()
//
// Shown() lies between the last two steps, so the picture is even at any rate; Latest() is the last step itself, for decisions.
#pragma once
#include "Game/NRGameState.h"
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4244 4267 4305 4456 4457 4458 4459 4701 4703 4996)
#endif
#include "Trial/NRTrialRules.h"
#include "Core/NRSave.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>

namespace nrg {

// What the city knows about the crew. It outlives the jobs and is what the save file keeps.
class Memory {
public:
	static constexpr int Shop = 0, OwnerId = 90, Line = 1, Long = 1000; // Long: the old form of the save counts nights one by one and holds 64; from night 61 on it is one number above this
	Memory() { Settle(); }
	void Forget() { City = nr::GossipNet(); Night_ = 0; Settle(); }
	int Counters() { Settle(); int M = 0; for (nr::ECounter C : City.Counters(Shop)) M |= 1 << int(C); return M; } // how the shop has prepared, bits of nr::ECounter
	float Belief(nr::EFact F) const { return City.VenueBelief(Shop, F); }
	int Night() const { return Night_; }
	void Rest(int Nights) { Settle(); City.PassTime(24.f * float(Nights)); Night_ += Nights; }
	int Finish(nr::Job& J) { Settle(); const int Seen = J.SpreadWord(City, Shop, Night_, OwnerId, Line); ++Night_; return Seen; } // once after a job: the survivors talk. Bits of nr::EFact
	std::string Save(int Cash) const { nr::SaveGame S; S.Cash = Cash; if (Night_ > 60) S.VaultsRobbed.insert(Long + Night_); else for (int K = 0; K < Night_; ++K) S.VaultsRobbed.insert(K); for (const auto& P : City.All()) if (!P.second.Knows.empty()) S.Memory[P.first] = P.second.Knows; return nr::WriteSave(S); }
	int Load(const std::string& Text) { // the cash, or -1 when the text is damaged; then nothing changes
		nr::SaveGame S; if (!nr::ReadSave(Text, S)) return -1; City = nr::GossipNet(); Settle(); Night_ = !S.VaultsRobbed.empty() && *S.VaultsRobbed.rbegin() > Long ? *S.VaultsRobbed.rbegin() - Long : int(S.VaultsRobbed.size());
		for (const auto& P : S.Memory) { if (!City.Find(P.first)) { City.Add(P.first, Shop, Line); City.Silence(P.first); } City.Find(P.first)->Knows = P.second; } return S.Cash;
	}
	int Alarmed(nr::Job& J) { Settle(); return J.SpreadWord(City, Shop, Night_, OwnerId, Line); } // by day somebody was thrown out of the shop: they talk, but no night has passed
	std::set<nr::ECounter> Prepared() { Settle(); return City.Counters(Shop); }
private:
	nr::GossipNet City; int Night_ = 0;
	void Settle() { if (!City.Find(OwnerId)) City.Add(OwnerId, Shop, Line); for (int K = 91; K < 95; ++K) if (!City.Find(K)) City.Add(K, K == 91 ? Shop : -1, K < 93 ? Line : -1); }
};

struct Plan { // how a world begins
	uint32_t Seed = 1; int Level = 1, Gun = 1, Deploy = 0; // Level 0 easy, 1 normal, 2 hard. Gun as nr::EGun, Deploy as nr::EDeploy
	std::vector<int> Bag;          // gadgets as nr::EGadget, at most eight
	uint32_t Tricks = 0;           // bits of nr::ETrick
	float OpenFor = -1.f;          // seconds until the shop closes, 0: closed already, below 0: as usual
	bool bGray = false;            // the plain test room
	bool bVisit = false;           // by day, as a customer
	bool bLoud = false;            // the loud plan: nr::JobSetup::bLoudStart says what that means
	bool bHis = false; nr::Career His; int Gun2 = -1, From = 0; // bHis: the guns, parts, vest, tricks and bonds are those of His (nr::Pack), Gun and Gun2 the two he takes. From: nr::EBeginAt. Without it a world is as it was before phase 4, step 2
	bool bReady = false; std::set<nr::ECounter> Ready; // the same night again: the shop has prepared as it had then, not as it would now
};

class Run {
public:
	static constexpr float StepTime = 1.f / 60.f, Most = 0.1f; // Most: after a longer stop the rules do not run after the clock

	void Begin(const Plan& P, Memory& City) { // nj_begin
		using namespace nr; JobSetup S; S.Seed = P.Seed; S.Level = EHardness(std::clamp(P.Level, 0, 2)); S.Gun = GunFrom(P.Gun); S.Deploy = EDeploy(std::clamp(P.Deploy, 0, 2)); S.Tricks = P.Tricks; S.bVisit = P.bVisit; S.bLoudStart = P.bLoud; S.Counters = P.bReady ? P.Ready : City.Prepared(); float Open = P.OpenFor;
		S.bGray = P.bGray; if (S.bGray) { S.Counters.clear(); S.bKeepStreetEmpty = true; Open = 0.f; } else for (int B : P.Bag) S.Bag.push_back(EGadget(B));
		if (Open >= 0.f) S.OpenFor = Open; if (P.bHis) { Pack(S, P.His, P.Gun, P.Gun2); if (!P.bLoud && !P.bVisit) S.From = EBeginAt(std::clamp(P.From, 0, 2)); }
		KeptD.reset(); KeptJ.reset(); D.reset(); J = std::make_unique<Job>(S); bFilm = false; FilmAge = 0.f; D = std::make_unique<nr::Drive>(J->W, P.Seed + 7u, S.Level); bServes = false; D->bDispatch = false; D->bRoadblockExpected = S.Counters.count(ECounter::Roadblock) > 0;
		if (const World::Place* H = J->W.Find("hideout")) { D->Hideout = H->At; D->HideoutFace = H->Face; }
		bRoam = S.bGray; bChase = false; HeldFor = BangIn = 0.f; In = {}; Was = Taps = 0; Wheel_ = {};
		if (S.bGray) { J->OpenRoom(); In.Yaw = J->Me.Yaw; D->T.Traffic = D->T.People = 0; D->bRain = false; D->SetFoot(J->Me.At, Heading(J->Me.Yaw), 0.f, false, false); }
		Rest = 0.f; Steps = 0; Heard.clear(); Feet.clear(); Turned_.clear(); FootWas = -1; ++Worlds; Fresh(); Own(EOwn::Begin); StageWas = J->Stage;
	}
	void Roam(bool bOn, float X, float Y, float Yaw) { bRoam = J->bFree = bOn; D->bDispatch = bRoam && !J->W.bGray; HeldFor = 0.f; if (bRoam) { J->HandOver(); J->CrewHome(); Put({X, Y}, Yaw); D->SetFoot(J->Me.At, nr::Heading(Yaw), 0.f, false, false); } Fresh(); } // walking about without a job
	// The lane at home and another gun in the hand, both of the rules. In the lane nobody in the street hears a shot
	bool Chased() const { return bChase; } // the getaway has begun in this job
	bool InLane() const { return J && J->Lane.bOn; } void OpenLane(int Gun, const nr::Fit& F) { J->OpenLane(nr::GunFrom(Gun), F); In.Yaw = J->Me.Yaw; Fresh(); } void LaneGun(int Gun, const nr::Fit& F) { J->LaneGun(nr::GunFrom(Gun), F); } void ShutLane() { if (InLane()) J->ShutLane(); }
	bool Refit(const Plan& P) { if (!Ready() || !bRoam || J->W.bGray || InLane()) return false; nr::JobSetup S = J->Setup; nr::Pack(S, P.His, P.Gun, P.Gun2); return J->Refit(S); } // he has fitted, bought or chosen something in the free walk
	void Place(float X, float Y, float Yaw) { Put({X, Y}, Yaw); Fresh(); }  // the front door when the job begins loud
	bool Ready() const { return J && D; }
	void Visit(const Plan& P, Memory& City) { auto OldJ = std::move(J); auto OldD = std::move(D); Begin(P, City); KeptJ = std::move(OldJ); KeptD = std::move(OldD); } // he steps into the shop by day. The street outside waits with his car in it
	bool Outside() const { return bool(KeptD); }
	bool Back(float X, float Y, float Yaw) { if (!KeptD) return false; D = std::move(KeptD); J = std::move(KeptJ); Put({X, Y}, Yaw); D->SetFoot(J->Me.At, nr::Heading(Yaw), 0.f, false, false); In = {}; In.Yaw = Yaw; Was = Taps = 0; Rest = 0.f; bRoam = true; bChase = bFilm = false; Heard.clear(); Feet.clear(); Turned_.clear(); FootWas = -1; ++Worlds; Fresh(); Own(EOwn::Begin); StageWas = J->Stage; return true; } // and out again
	// The hour of the city in the free walk: how many are about (1 the full street, below 0 as it is), whether it rains, and which small stores serve customers now, bits of nr::EScore: those cannot be robbed. bMoreau: Moreau's is open
	void City_(float Folk, bool bRain, uint32_t Serving, bool bMoreau = false) { bServes = bMoreau; if (!Ready() || J->W.bGray) return; J->H.bRaining = bRain; Shut_(*D, Serving); if (Folk < 0.f) return; const nr::DriveTune Full; D->T.Traffic = int(std::lround(float(Full.Traffic) * Folk)); D->T.People = int(std::lround(float(Full.People) * Folk)); if (D->Heat > 0) return;
		const nr::Pt Eye = D->Spot(); const auto Seen = [&](nr::Pt P) { return J->W.Sees(Eye, 1.7f, P, 1.4f); }; int Folk_ = 0, Cars_ = 0; for (const nr::Walker& P : D->People) Folk_ += P.bUsed && !P.Police(); for (const nr::Auto& C : D->Cars) Cars_ += !C.bGhost && C.By == nr::EDriver::Traffic; // it grows late: one after the other goes home, out of his sight
		if (Folk_ > D->T.People) for (nr::Walker& P : D->People) if (P.bUsed && !P.Police() && P.At.Dist(Eye) > 45.f && !Seen(P.At)) { P.bUsed = false; break; }
		if (Cars_ > D->T.Traffic) for (nr::Auto& C : D->Cars) if (!C.bGhost && C.By == nr::EDriver::Traffic && C.Model != nr::EAuto::Truck && C.At.Dist(Eye) > 70.f && !Seen(C.At)) { C.bGhost = true; break; } }
	void Film(bool bOn) { bFilm = bOn; if (!bOn) FilmAge = 0.f; } bool Filming() const { return bFilm; } // a cinematic sequence is on: in a job every clock of the rules stands
	bool bFilms = false;                                             // sequences may come: Advance stops at the step in which the job goes on, so that nothing has moved when one begins
	int World() const { return Worlds; }   // counts the worlds: another number means that everything shown is of the past

	// ---- what the player wants ----
	void Look(float Yaw, float Pitch) { In.Yaw = Yaw; In.Pitch = Pitch; }
	void Hold(uint32_t Buttons, float Right, float Forward) { In.Buttons = Buttons; In.MoveX = Right; In.MoveY = Forward; } // bits of nr::EButton
	void Press(uint32_t Buttons) { Taps |= Buttons; }                // a tap shorter than a step still counts, once
	void Wheel(const nr::Controls& C) { Wheel_ = C; }                // left is above 0
	bool SwitchGun(int Slot) { return J->SwitchGun(Slot); }
	void Order(nr::EOrder O, float X, float Y) { J->Order(O, {X, Y}); Own(EOwn::Ordered, 0, float(int(O)), X, Y); }
	bool Pick(int Slot) { return J->PickGadget(Slot); }              // which gadget of the bag BtnGadget uses
	int Dial(int Dir) { return int(J->Dial(Dir)); } bool Handle() { return J->Handle(); } void LeaveDial() { J->LeaveDial(); }
	bool LeaveCar() { return D->Leave(); } void Horn() { D->Horn(); Own(EOwn::Horn); }

	int Advance(float Dt, float Slow = 1.f) { // once for each picture. Slow: below 1 in the moment after a kill. Returns how many steps were run
		if (!Ready()) return 0;
		int N = 0; for (Rest += std::clamp(Dt, 0.f, Most) * Slow; Rest >= StepTime; Rest -= StepTime) { const nr::EJobStage Old = J->Stage; Step(StepTime); ++N; if (bFilms && J->Stage != Old) { Rest = std::fmod(Rest, StepTime); break; } }
		Mix(); return N;
	}
	void Step(float Dt) {
		std::swap(Before, Now); const uint32_t Held_ = In.Buttons; In.Buttons |= Taps; Taps = 0; if (bFilm && !bRoam) Still(Dt); else Tick(Dt); ++Steps; In.Buttons = Held_; Gather(); Keep(Now, Dt); Listen(Dt);
	}

	// ---- for the picture ----
	const State& Shown() const { return Out; }
	const State& Latest() const { return Now; }
	const std::vector<Event>& Events() const { return Heard; }       // since the last Clear()
	void Clear() { Heard.clear(); }                                  // after every part has seen the picture
	void Own(EOwn What, int Who = 0, float Value = 0.f, float X = 0.f, float Y = 0.f, float Z = 0.f) { Event E; E.What = int(What); E.Who = Who; E.Value = Value; E.X = X; E.Y = Y; E.Z = Z; E.Step = Steps; Heard.push_back(E); }

	int Lamp(int Junction, bool bNorthSouth) const { return nr::World::Signal(Junction, bNorthSouth, D ? D->Clock : 0.f); } // traffic lights: 0 red, 1 amber, 2 green
	float Free(nr::Pt A, float ZA, nr::Pt B, float ZB) const { return J ? J->W.Reach(A, ZA, B, ZB) : 1.f; } // how far of the way from A to B nothing stands, 0..1. Windows count as solid until they are broken
	float Gap(float X, float Y, float Z, float Far = 0.5f) const { return J ? J->W.Gap({X, Y}, Z, Far) : Far; } // metres to the nearest solid thing, 0 inside one
	int Walls(float X, float Y, float X2, float Y2) const { return J ? J->W.Walls({X, Y}, {X2, Y2}) : 0; }     // how many walls a sound goes through
	float Ground(float X, float Y) const { return J ? J->W.Ground({X, Y}) : 0.f; }
	int Route(float* XY, int MostPoints) const { nr::Pt R[96]; const int N = D ? D->Route(R, std::min(96, MostPoints), D->Spot()) : 0; for (int K = 0; K < N; ++K) { XY[K * 2] = R[K].X; XY[K * 2 + 1] = R[K].Y; } return N; } // the way home for the map
	int Combo(int K) const { return J->H.Combo[size_t(K)]; }
	const nr::Job* Rules() const { return J.get(); } nr::Job* Rules() { return J.get(); }
	const nr::Drive* Streets() const { return D.get(); } nr::Drive* Streets() { return D.get(); }
	const nr::World* Town() const { return J ? &J->W : nullptr; }    // doors, roads, walls, places by name

private:
	std::unique_ptr<nr::Job> J, KeptJ; std::unique_ptr<nr::Drive> D, KeptD; bool bServes = false, bFilm = false; float FilmAge = 0.f; // D holds on to the world inside J: it goes first. Kept: the street while he is in the shop by day
	nr::JobInput In; nr::Controls Wheel_; uint32_t Was = 0, Taps = 0; bool bRoam = false, bChase = false; float BangIn = 0.f, HeldFor = 0.f, Rest = 0.f;
	int Steps = 0, Worlds = 0, FootWas = -1; nr::EJobStage StageWas = nr::EJobStage::Look; bool bHeldWas = false;
	State Before, Now, Out; std::vector<Event> Heard; std::unordered_map<int, float> Feet; std::unordered_map<int, float> Turned_;
	void Fresh() { Keep(Now, 0.f); Before = Now; Mix(); }
	template <class DriveT> static void Shut_(DriveT& Dr, uint32_t Serving) { if constexpr (requires { Dr.bShutScore[0]; }) for (size_t K = 0; K < 4; ++K) Dr.bShutScore[K] = (Serving >> K) & 1u; }
	void Still(float Dt) { // a step of a cinematic sequence in a job. No clock of the job runs, nobody shoots or bleeds; doors turn, the street lives, police cars roll up to their places
		using namespace nr; FilmAge += Dt; D->bRain = J->H.bRaining; J->W.bSafeOpen = J->H.bSafeOpened; J->W.Swing(Dt, J->Me.bInCar ? nullptr : &J->Me.At); for (ParkedBox& B : J->Boxes) if (B.Coming > 0.05f) B.Coming = std::max(0.05f, B.Coming - Dt);
		D->Wheel = {}; D->Wheel.Throttle = D->Mine >= 0 && D->Cars[size_t(D->Mine)].Speed() > 0.3f ? -1.f : 0.f; if (D->Mine < 0) D->SetFoot(J->Me.At, Heading(J->Me.Yaw), 0.f, J->Me.bMasked, J->Me.bMasked); D->Tick(Dt); Was = In.Buttons; Taps = 0;
	}

	// ---- from here to the next line: the bridge. Change it together with Web/bridge_job.cpp; Tests/game_check.cpp compares ----
	void Put(nr::Pt P, float Yaw) { nr::Hero& M = J->Me; const float High = J->W.bGray ? J->W.Floor(P, 9.f) : 0.f; M.At = M.Last = J->W.bGray && J->W.Fits(P, High, 1.15f) ? P : J->W.Nearest(P); M.Z = J->W.Floor(M.At, High); M.V = {}; M.Up = 0.f; M.Yaw = In.Yaw = Yaw; }
	void Walk(float Dt) {
		using namespace nr; Hero& M = J->Me; if (D->Leaving > 0.f) { M.At = M.Last = D->Me.At; M.Z = J->W.Floor(M.At, 0.3f); }
		const bool bWas = M.bMasked; M.bInCar = false; const size_t Old = J->Cues.size(); if (D->Trail.Hidden()) { In.MoveX = In.MoveY = 0.f; In.Buttons &= BtnUse; } J->Input(In); J->OnFoot(Dt); if (D->Trail.Hidden()) M.At = M.Last = D->Me.At; if (M.bMasked != bWas) D->MaskChanged(M.bMasked);
		for (size_t K = Old; K < J->Cues.size(); ++K) if (const JobCue& C = J->Cues[K]; C.What == EJobCue::Shot && C.Who == 0 && !J->Lane.bOn) { const Pt L = C.To - C.At; D->ShootAt(C.At, Norm(L), Len(L), J->Gun().Body, true); if (BangIn <= 0.f) { D->Gunshot(C.At, true); BangIn = 0.1f; } }
		const bool bUse = (In.Buttons & BtnUse) != 0; D->SetFoot(M.At, Heading(M.Yaw), M.Speed, M.bMasked, M.bMasked, bUse);
		if (bUse && M.Busy.Do == EDo::None && J->Nearby().Do == EDo::None && D->CarNear(M.At) >= 0) D->Enter(Dt); else D->Entering = 0.f;
		J->StreetShots(*D);
	}
	void Held(float Dt) {
		using namespace nr; Hero& M = J->Me; if (HeldFor == 0.f) { M.bMasked = false; M.Mask = 0.f; D->MaskChanged(false); } In.MoveX = In.MoveY = 0.f; In.Buttons = 0;
		if ((HeldFor += Dt) < 2.4f) return; HeldFor = 0.f; const Pt R{D->HideoutFace.Y, -D->HideoutFace.X}; Put(D->Hideout + R * 3.f, nr::YawOf(D->HideoutFace)); M.Health = J->T.Health; D->SetFoot(M.At, Heading(M.Yaw), 0.f, false, false); D->Release();
	}
	template <class JobT, class DriveT> static bool HomeWithoutCar(JobT& Jo, DriveT& Dr, float Dt, int All) { // rules of phase 3: without a car, what he and the crew carry comes home. Older rules do not know it
		if constexpr (requires { Jo.HomeOnFoot(Dr.Hideout, Dr.Quiet(), Dt); }) { if (Dr.Mine < 0 && Jo.HomeOnFoot(Dr.Hideout, Dr.Quiet(), Dt)) { Jo.ReachHideout(float(std::min(Dr.BagsHome(), All)) / float(All)); Dr.Release(); return true; } }
		return false;
	}
	void Tick(float Dt) {
		using namespace nr; BangIn -= Dt; const bool bWay = J->Stage == EJobStage::Getaway; D->bRain = J->H.bRaining; D->bTrain = J->H.bTrain; J->W.bRain = J->H.bRaining;
		if (bWay && !bChase) { bChase = true; D->bDispatch = true; D->Mates = J->Aboard(); D->Late = J->LateCars(); D->StartGetaway(J->CarAt, J->CarYaw, J->BagsLoaded(), J->ChaseHeat()); }
		if (bRoam || bWay) {
			if (bRoam && !bWay && D->Getaway == EGetaway::Arrested) Held(Dt);
			D->Wheel = Wheel_; if (D->Mine < 0) Walk(Dt); else { D->Me.bUse = (In.Buttons & BtnUse) != 0; if ((In.Buttons & ~Was & BtnUse) && D->Settled() && D->CanLeave()) D->Leave(); } D->Tick(Dt);
			if (D->Mine >= 0) { const Auto& C = D->Cars[size_t(D->Mine)]; Hero& M = J->Me; M.bInCar = true; M.At = M.Last = C.At; M.Z = J->W.Ground(C.At); M.V = C.V; M.Yaw = C.Yaw; M.Speed = C.Speed(); if (std::fabs(M.Speed) > 0.5f && !J->W.bGray) J->Sweep(C.At, Ahead(C.Yaw) * (M.Speed < 0.f ? -1.f : 1.f), std::fabs(M.Speed)); }
			else if (D->Leaving > 0.f || J->Me.bInCar) { J->Me.At = J->Me.Last = D->Me.At; J->Me.bInCar = false; }
			if (bWay) {
				J->SetGetaway(D->Mine >= 0 ? D->Cars[size_t(D->Mine)].At : J->CarAt, D->Mine >= 0 ? D->Cars[size_t(D->Mine)].Yaw : J->CarYaw); J->Tick(Dt); const int All = std::max(1, J->BagsLoaded());
				if (D->Getaway == EGetaway::Delivered) J->ReachHideout(float(std::min(D->BagsHome(), All)) / float(All)); else if (D->Getaway == EGetaway::Arrested) J->GetawayLost(float(std::min(D->Sent, All)) / float(All)); else HomeWithoutCar(*J, *D, Dt, All);
			}
			Was = In.Buttons; return;
		}
		J->Input(In); J->Tick(Dt); D->SetFoot(J->Me.At, Heading(J->Me.Yaw), J->Me.Speed, J->Me.bMasked, J->Me.bMasked); D->Tick(Dt); Was = In.Buttons;
		if (BangIn <= 0.f) for (const JobCue& C : J->Cues) if (C.What == EJobCue::Shot) { D->Gunshot(C.At, C.Who == 0); BangIn = 0.4f; break; }
	}
	void Count(State& S) const { // nj_state and nj_drive
		using namespace nr; const Hero& M = J->Me; const Heist& H = J->H; const bool bFoot = (bRoam || J->Stage == EJobStage::Getaway) && D->Mine < 0, bWalk = bFoot || bRoam; const JobOffer O = bWalk && !J->W.bGray ? JobOffer{} : J->Nearby(); Pt G; const EGoal Goal_ = bRoam ? EGoal::None : J->Goal(G); const size_t K1 = size_t(M.Slot & 1), K2 = 1 - K1;
		const auto F = [](auto V) { return float(V); };
		S.Stage = F(int(J->Stage)); S.Clock = J->Clock; S.X = M.At.X; S.Y = M.At.Y; S.Yaw = M.Yaw; S.Health = M.Health; S.Armour = M.Armour; S.Down = M.bDown ? std::max(0.001f, M.DownLeft / J->T.DownTime) : 0.f; S.Masked = F(M.bMasked || J->Lane.bOn); /* at the line of the shooting lane the gun is in his hands without a mask */ S.Gun = F(int(M.Gun[K1]));
		S.Mag = F(M.Mag[K1]); S.Reserve = F(M.Reserve[K1]); S.Spread = M.Spread; S.KickP = M.RecoilPitch; S.KickY = M.RecoilYaw; S.BusyKind = F(int(M.Busy.Do)); S.Busy = J->Busy(); S.Offer = F(int(O.Do)); S.OfferWith = F(O.With); int Kind = 0; for (const LootBag& B : J->Bags) if (B.Id == M.Bag && M.Bag) Kind = int(B.Kind); S.BagKind = F(Kind);
		S.Wave = F(J->Wave); S.Phase = F(int(J->Phase)); S.PhaseLeft = J->PhaseLeft; S.Police = F(J->PoliceAlive()); S.Hostages = F(J->Hostages()); S.Ropes = F(M.Ropes); S.Drill = J->Bit.Done; S.DrillState = F(int(J->Bit.State)); S.Power = F(H.Map.Power[1]); S.Loaded = F(J->BagsLoaded());
		S.Needed = F(J->T.BagsNeeded); S.Left = F(J->BagsLeft()); S.Cash = F(J->Result.Share); S.ClockDue = J->ClockDue; S.Heat = F(D->Heat); S.CarState = F(int(J->Car)); S.CarX = J->CarAt.X; S.CarY = J->CarAt.Y; S.CarYaw = J->CarYaw; S.Rain = F(H.bRaining);
		S.Train = F(H.bTrain); S.Goal = F(int(Goal_)); S.GoalX = G.X; S.GoalY = G.Y; S.Speed = M.Speed; S.Crouched = F(M.bCrouched); S.Aiming = F(M.bAiming); S.Hidden = F(J->Hidden()); S.Suspicion = F(J->Suspicion()); S.Noise = F(J->Noise());
		S.OfferTime = O.Seconds; S.OfferX = O.At.X; S.OfferY = O.At.Y; S.Dial = F(J->AtDial()); S.DialAt = F(H.Safe.At()); S.DialDone = F(H.Safe.Progress()); S.SafeOpen = F(H.bSafeOpened); S.Whisper = F(H.Whisper()); S.Door0 = F(H.Map.Doors[0].bOpen); S.Door1 = F(H.Map.Doors[1].bOpen);
		S.Door2 = F(H.Map.Doors[2].bOpen); S.Back = F(J->W.bBackOpen); S.Shutter = F(J->W.bShutterOpen); S.PowerBack = F(H.Map.Power[2]); S.Mag2 = F(M.Mag[K2]); S.Reserve2 = F(M.Reserve[K2]); S.Slot = F(K1); S.Kits = F(M.Kits); S.Deploy = F(int(J->Setup.Deploy)); S.ReloadLeft = M.ReloadLeft;
		S.Switch = M.Switch; S.Stamina = M.Stamina; S.Tear = M.Tear; S.HurtAgo = M.HurtAgo; S.Stun = M.Stun; S.Mask = M.Mask; S.DownLeft = M.DownLeft; S.ReviveFor = M.ReviveFor; S.Sprinting = F(M.bSprinting); S.Taken = F(M.bTaken);
		S.InCar = F(M.bInCar); S.Key = F(M.bKey); S.CarIn = J->CarIn; S.Punches = F(J->PunchesLeft); S.LoudFor = F(J->SecondsLoud()); S.Page = F(J->bPage); S.CrewIn = F(J->bCrewIn); S.OurClock = F(J->ClockIsOurs()); S.Tools = F(H.Wren.Bag.size());
		for (size_t K = 0; K < 4; ++K) { S.Tool[K] = K < H.Wren.Bag.size() ? F(int(H.Wren.Bag[K])) : -1.f; S.Took[K] = F(K < H.Taken.size() && H.Taken[K]); } for (size_t K = 0; K < 5; ++K) S.Shelf[K] = K < J->Counters.size() ? F(J->Counters[K].State) : 2.f;
		S.Bell = F(H.bBell); S.Called = F(H.bPoliceCalled); S.ReloadTime = J->Gun().Reload; S.MeleeIn = M.MeleeIn; S.Gun2 = F(int(M.Gun[K2])); S.Downs = F(M.Downs); S.ShopOpen = F(J->bOpen); S.LineCut = F(H.bLineCut); S.Watchman = F(J->WatchmanUp()); S.Light = F(H.LightOnThief());
		S.Roam = F(bRoam); S.Foot = F(bFoot); S.Entering = D->Entering; S.Armoured = F(M.Armour > 0.f || J->T.Armour <= 0.f); S.Skylight = F(H.WayOpened[1]); S.Grate = F(H.WayOpened[2]); S.Loud = F(J->Result.bLoud);
		for (size_t K = 0; K < 3; ++K) { const Mate& C = J->Crew[K]; S.Crew[K] = {std::max(0.f, C.Health / J->T.MateHealth), C.Armour / J->T.MateArmour, F(int(C.Task)), C.DownLeft, F(C.Bag != 0), F(int(C.Order))}; }
		S.EyeH = J->EyeOfMe() - M.Z; S.Floor = M.Z; S.VelX = M.V.X; S.VelY = M.V.Y; S.Slide = M.Slide; S.Climb = M.Climb; S.ClimbH = M.ClimbH; S.Lean = M.Lean; S.Air = F(M.bAir); S.Rise = M.Up;
		S.Wet = F(J->W.Wet(M.At)); S.Gray = F(J->W.bGray); S.Corner = F(J->W.Corner(M.At, Heading(M.Yaw), M.Z)); S.AimIn = M.Go.Aim; S.Stride = M.Go.Stride; S.Landing = M.Go.Land; S.Breath = F(M.Go.bWinded); S.LookUp = M.Pitch; for (size_t K = 0; K < 8; ++K) S.Leaf[K] = H.Map.Ajar[K]; S.Wait = F(M.Go.FireSoon > 0.f && M.Go.Ready > 0.f); S.Plan = J->Twist.Show(*J); S.Front = J->Siege.Show(*J); { const GearShow Q = J->ShowGear(); for (int K = 0; K < FitSlots; ++K) S.Fit[K] = Q.Fit[K]; S.Vest = Q.Vest; S.Skill = Q.Skill; S.Slot2 = Q.Slot2; }

		Road& R = S.Drive; const bool bIn = D->Mine >= 0; static const Auto None; const Auto& C = bIn ? D->Cars[size_t(D->Mine)] : None; const ChaseCam& V = D->Cam;
		R.In = F(bIn); R.Speed = C.Speed(); R.Rpm = C.Rpm; R.Gear = F(C.Gear); R.Shift = C.Shift; R.Slip = C.Slip; R.Health = C.Health; R.Heat = F(D->Heat); R.Known = F(D->Known); R.Seen = F(D->bSeen); R.Unseen = D->Unseen; R.Getaway = F(int(D->Getaway)); R.HomeX = D->Hideout.X; R.HomeY = D->Hideout.Y; R.Boxed = D->Boxed; R.Entering = D->Entering; R.Leaving = D->Leaving;
		R.EyeX = V.Eye.X; R.EyeY = V.Eye.Y; R.EyeZ = V.EyeZ; R.LookX = V.Look.X; R.LookY = V.Look.Y; R.LookZ = V.LookZ; R.Fov = V.Fov; R.Roll = V.Roll; R.Shake = V.Shake; R.Near = F(D->CarNear(M.At)); R.Bags = F(C.Bags); R.Surface = F(C.Surface); R.Impact = C.Impact;
		R.AtHome = D->AtHome; R.Pursuers = F(D->Pursuers()); R.Block = F(D->Block.bUp); R.BlockX = D->Block.At.X; R.BlockY = D->Block.At.Y; R.LoseAfter = D->T.LoseAfter; R.Lost = F(D->LostBags); R.CanLeave = F(D->CanLeave()); R.Throttle = C.Throttle; R.Id = F(C.Id); const Pt At = D->Spot(); R.X = At.X; R.Y = At.Y; R.ChaseFor = D->ChaseFor; R.LastX = D->LastSeen.X; R.LastY = D->LastSeen.Y; R.ForceOut = D->T.ForceOut; R.Steer = C.Steer; R.Booth = F(D->BoothRings); R.Indoors = D->Indoors;
		for (size_t K = 0; K < 4; ++K) { const Score& Q = D->Scores[K]; R.Scores[K] = {F(int(Q.State)), Q.T, Q.Got, Q.Need, F(Q.bEyes), Q.At.X, Q.At.Y, F(Q.Paid)}; } R.Hunt = D->Trail.Show(*D); R.CarParts = F(D->CarParts); R.Carried = D->Pocket;
	}
	// ----

	void Keep(State& S, float Dt) { // the whole picture after a step
		using namespace nr; Count(S); S.Time = double(Steps) * double(StepTime);
		S.People.clear();
		J->EachBody([&](const Body& B) { if (J->W.bGray && B.Id >= 900) return; Person P; P.Id = B.Id; P.Kind = B.Kind; P.X = B.At.X; P.Y = B.At.Y; P.Z = B.Kind == EKind::Marksman ? B.Z : J->W.Ground(B.At); P.Yaw = nr::YawOf(B.Face); P.Speed = B.Speed; P.Pose = B.Pose; P.PoseTime = B.PoseTime; P.Health = B.Health; P.Gun = B.Gun; P.Flags = B.Flags; P.Aim = B.AimPitch; S.People.push_back(P); });
		for (const Walker& Q : D->People) { if (!Q.bUsed) continue; Person P; P.Id = 600 + Q.Id; P.bWalker = true; P.Kind = EKind(Q.Kind); P.X = Q.At.X; P.Y = Q.At.Y; P.Z = J->W.Ground(Q.At); P.Yaw = nr::YawOf(Q.Face); P.Speed = Len(Q.V); P.Pose = EPose(Q.Pose()); P.PoseTime = Q.Want == EWant::Walk ? Q.Age : Q.WantAge; P.Health = Q.Want == EWant::Down ? 0.2f : 1.f; P.Gun = Q.Want == EWant::Aim ? 0 : -1; P.Flags = (Q.Want == EWant::Greet || Q.Want == EWant::Call ? 16 : 0) | (Q.bUmbrella && D->bRain && Q.Want == EWant::Walk ? 64 : 0) | (Q.bCarrying ? 2 : 0); P.Look = Q.Look; S.People.push_back(P); }
		if (bServes && bRoam && !J->W.bGray && std::hypot(S.X - jobmap::FrontDoor.X, S.Y - jobmap::FrontDoor.Y) < 60.f) { // Moreau's by day, through the window: the clerk behind his counter and two who look around. A picture only; who goes in meets the real ones
			constexpr struct { float X, Y, Yaw; EKind Kind; int Id; } L[] = {{jobmap::ClerkAt.X, jobmap::ClerkAt.Y, -1.5708f, EKind::Man, 480}, {.2f, 2.6f, 1.2f, EKind::Woman, 481}, {2.6f, 5.7f, 2.6f, EKind::Man, 482}};
			for (const auto& Q : L) { if (Q.Id > 480 && int(S.Time / 45.0 + double(Q.Id) * .37) % 3 == 0) continue; Person P; P.Id = Q.Id; P.Kind = Q.Kind; P.X = Q.X; P.Y = Q.Y; P.Z = J->W.Ground({Q.X, Q.Y}); P.Yaw = Q.Yaw + .35f * std::sin(float(std::fmod(S.Time, 600.0)) * .21f + float(Q.Id)); P.PoseTime = float(std::fmod(S.Time, 600.0)); S.People.push_back(P); }
		}
		S.Cars.clear(); S.Mine = -1;
		for (size_t K = 0; K < D->Cars.size(); ++K) {
			const Auto& C = D->Cars[K]; if (C.bGhost || C.bGuest) continue; const bool bMe = int(K) == D->Mine; if (bMe) S.Mine = int(S.Cars.size()); CarPic P; P.Id = C.Id; P.Model = C.Model; P.By = C.By; P.X = C.At.X; P.Y = C.At.Y; P.Yaw = C.Yaw; P.Speed = C.Speed(); P.Steer = C.Steer; P.WheelTurn = C.WheelTurn; P.WheelTurnBack = C.TurnR; P.Roll = C.Roll; P.Pitch = C.Pitch; P.Heave = C.Heave; P.Front = C.ZF; P.Back = C.ZR; P.Tip = C.Tip;
			P.Slip = C.Slip; P.FrontSlip = C.FrontSlip; P.Throttle = C.Throttle; P.Rpm = C.Rpm; P.Impact = C.Impact; P.FromX = C.ImpactFrom.X; P.FromY = C.ImpactFrom.Y; P.Braking = C.Braking; P.Health = C.Health; P.VX = C.V.X; P.VY = C.V.Y; P.Spin = C.Spin; P.Gear = C.Gear; P.Surface = C.Surface; P.Bags = C.Bags; P.bHand = C.In.bHand && C.By == EDriver::Player; P.bOwn = nr::Drive::His(C);
			P.Flags = (C.bLamps && C.Health > 0.f ? CarLamps : 0) | (C.bSiren ? CarSiren : 0) | (C.Health < 0.35f ? CarSmokes : 0) | (C.Health <= 0.f ? CarDead : 0) | (bMe ? CarMine : 0) | (C.Tell > 0.f ? CarTells : 0) | (C.Role == ERole::Block ? CarBlocks : 0) | (C.Mood == EMood::Duck ? CarDucks : 0); S.Cars.push_back(P);
		}
		if (S.Plan.Bar == float(int(EBar::Van))) { // the van that stands in the way of the crew's car: a car like the others until the street takes it over
			CarPic P; P.Id = 10600; P.bJob = true; P.Model = EAuto::Truck; P.X = S.Plan.BarX; P.Y = S.Plan.BarY; P.Yaw = 1.5708f; P.Heave = P.Front = P.Back = J->W.Ground({P.X, P.Y}); if (Dt > 0.f) for (const CarPic& Q : (&S == &Now ? Before : Now).Cars) if (Q.Id == P.Id) { const Pt Go{P.X - Q.X, P.Y - Q.Y}; P.VX = Go.X / Dt; P.VY = Go.Y / Dt; P.Speed = Dot(Go, Ahead(P.Yaw)) / Dt; }
			float& A = Turned_[P.Id]; A = std::remainder(A + P.Speed * Dt / 0.42f, 6.2831853f); P.WheelTurn = P.WheelTurnBack = A; S.Cars.push_back(P);
		}
		S.Things.clear();
		J->EachThing([&](int Id, EThing K, Pt At, float Z, float Yaw, float V) {
			if (K == EThing::SquadCar || K == EThing::GetawayCar) { // they drive up as things of the job. Here they are cars like all the others, with wheels that turn
				CarPic P; P.Id = 10000 + Id; P.bJob = true; P.Model = K == EThing::SquadCar ? EAuto::Squad : EAuto::Getaway; P.bOwn = K == EThing::GetawayCar; P.X = At.X; P.Y = At.Y; P.Yaw = Yaw; P.Heave = P.Front = P.Back = -0.13f; P.Flags = CarLamps | (K == EThing::SquadCar ? CarSiren : 0);
				if (Dt > 0.f) for (const CarPic& Q : (&S == &Now ? Before : Now).Cars) if (Q.Id == P.Id) { const Pt Go{At.X - Q.X, At.Y - Q.Y}; if (Len(Go) < 1.5f) { P.VX = Go.X / Dt; P.VY = Go.Y / Dt; P.Speed = Dot(Go, Ahead(Yaw)) / Dt; } }
				float& A = Turned_[P.Id]; A = std::remainder(A + P.Speed * Dt / 0.35f, 6.2831853f); P.WheelTurn = P.WheelTurnBack = A; S.Cars.push_back(P); return;
			}
			S.Things.push_back({Id, K, At.X, At.Y, Z + J->W.Ground(At), Yaw, V}); });
		if (bFilm && !bRoam) for (Person& P : S.People) if (!P.bWalker) { P.PoseTime += FilmAge; P.Speed = 0.f; if (P.Pose == EPose::Walk || P.Pose == EPose::Run) P.Pose = EPose::Stand; } // they stand where they are
		if (J->Stage == EJobStage::Getaway && !bChase) { // the job has let go of the car and the street does not have it yet: one step, or until the last door is shut. Without this he would sit on nothing
			for (const CarPic& C : (&S == &Now ? Before : Now).Cars) if (C.bJob && C.Model == EAuto::Getaway) { S.Cars.push_back(C); S.Cars.back().Speed = S.Cars.back().VX = S.Cars.back().VY = 0.f; break; }
		}
		if (J->W.bGray) for (const Cop& C : J->Cops) S.Things.push_back({C.Id, EThing::Target, C.At.X, C.At.Y, 0.f, nr::YawOf(C.Face), C.bUp ? C.Health / 75.f : 0.f}); // 1 fresh, 0 down
		S.Horses.clear(); if (D->Block.bUp) for (int K = 0; K < D->Block.N; ++K) { const Sawhorse& Q = D->Block.Horse[K]; S.Horses.push_back({Q.At.X, Q.At.Y, Q.Yaw, Q.bBroken}); }
	}
	void Gather() { // the cues of this step
		using namespace nr; bool bShot = false, bHit = false; for (const JobCue& C : J->Cues) { bShot |= C.What == EJobCue::Shot && C.Who == 0; bHit |= C.What == EJobCue::Melee; }
		std::vector<int>& Shooters = Shooters_; Shooters.clear();
		for (const JobCue& C : J->Cues) {
			Event E; E.From = EFrom::Job; E.What = int(C.What); E.Who = C.Who; E.X = C.At.X; E.Y = C.At.Y; E.Z = C.Z; E.ToX = C.To.X; E.ToY = C.To.Y; E.ToZ = C.ZTo; E.Value = C.Value; E.Step = Steps;
			if (C.What == EJobCue::Shot) { E.bFirst = std::find(Shooters.begin(), Shooters.end(), C.Who) == Shooters.end(); if (E.bFirst) Shooters.push_back(C.Who); }
			if (C.What == EJobCue::HitBody || C.What == EJobCue::HitHead || C.What == EJobCue::HitPlate) E.bMine = bShot || bHit;
			Heard.push_back(E); if (C.What == EJobCue::CopDown && C.Value == 0.f) Own(EOwn::MyKill, C.Who, 0.f, C.At.X, C.At.Y, C.Z);
		}
		for (const DriveCue& C : D->Cues) { Event E; E.From = EFrom::Drive; E.What = int(C.What); E.Who = C.Who; E.X = C.At.X; E.Y = C.At.Y; E.Value = C.Value; E.Step = Steps; Heard.push_back(E); }
		J->Cues.clear(); D->Cues.clear();
	}
	void Listen(float Dt) { // what the rules do not say because they do not need it
		const State& S = Now; if (J->Stage != StageWas) { StageWas = J->Stage; Own(EOwn::Stage, 0, S.Stage, S.X, S.Y); }
		const bool bHeld_ = D->Getaway == nr::EGetaway::Arrested && bRoam; if (bHeldWas && !bHeld_) Own(EOwn::LetGo, 0, 0.f, S.X, S.Y); bHeldWas = bHeld_;
		const int Foot = int(std::floor(S.Stride * 2.f)) % 2; if (Foot != FootWas) { if (FootWas >= 0 && !S.Driving() && S.InCar <= 0.f && S.Speed > 0.4f && S.Slide <= 0.f && S.Climb <= 0.f && S.Air <= 0.f) Own(EOwn::Step, 0, std::clamp(S.Speed / 5.6f, 0.12f, 1.f) * (S.Crouched > 0.f ? 0.5f : 1.f), S.X, S.Y, S.Floor); FootWas = Foot; }
		for (const Person& P : S.People) if (P.Speed > 0.6f && std::hypot(P.X - S.X, P.Y - S.Y) < 13.f) { float& K = Feet[P.Key()]; if ((K += P.Speed * Dt) > 1.5f) { K = 0.f; Own(EOwn::StepOther, P.Key(), P.Speed > 2.5f ? 0.5f : 0.25f, P.X, P.Y, P.Z); } }
	}
	std::vector<int> Shooters_;

	void Mix() { // the picture between Before and Now. What jumped is shown where it is, never on the way; what counts down is not shown going up
		const float K = std::clamp(Rest / StepTime, 0.f, 1.f); const State& A = Before; const State& B = Now; Out = B; // the lists keep their memory, so nothing is allocated while playing
		const auto L = [K](float P, float Q) { return P + (Q - P) * K; }; const auto Round = [K](float P, float Q) { return P + nr::Turned(Q - P) * K; };
		if (A.Driving() == B.Driving() && std::hypot(A.X - B.X, A.Y - B.Y) < 1.5f && std::fabs(A.Floor - B.Floor) < 1.f) {
			for (float Numbers::* F : {&Numbers::X, &Numbers::Y, &Numbers::Floor, &Numbers::EyeH, &Numbers::Lean, &Numbers::Speed, &Numbers::Landing, &Numbers::VelX, &Numbers::VelY, &Numbers::Rise, &Numbers::AimIn, &Numbers::Spread, &Numbers::KickP, &Numbers::KickY, &Numbers::Stamina, &Numbers::Tear}) Out.*F = L(A.*F, B.*F);
			for (float Numbers::* F : {&Numbers::Climb, &Numbers::Slide, &Numbers::Busy, &Numbers::Mask, &Numbers::Entering, &Numbers::Drill}) if (B.*F > A.*F) Out.*F = L(A.*F, B.*F);
			for (float Numbers::* F : {&Numbers::ReloadLeft, &Numbers::Switch, &Numbers::MeleeIn, &Numbers::DownLeft, &Numbers::Down, &Numbers::Stun, &Numbers::PhaseLeft, &Numbers::CarIn}) if (B.*F < A.*F) Out.*F = L(A.*F, B.*F);
			Out.Yaw = Round(A.Yaw, B.Yaw); float S = B.Stride - A.Stride; if (S < -0.5f) S += 1.f; Out.Stride = A.Stride + S * K; if (Out.Stride >= 1.f) Out.Stride -= 1.f;
		}
		for (size_t I = 0; I < 8; ++I) Out.Leaf[I] = L(A.Leaf[I], B.Leaf[I]);
		if (A.Driving() && B.Driving() && A.Drive.Id == B.Drive.Id && std::hypot(A.Drive.EyeX - B.Drive.EyeX, A.Drive.EyeY - B.Drive.EyeY) < 2.f) for (float Road::* F : {&Road::X, &Road::Y, &Road::Speed, &Road::Rpm, &Road::EyeX, &Road::EyeY, &Road::EyeZ, &Road::LookX, &Road::LookY, &Road::LookZ, &Road::Fov, &Road::Roll, &Road::Shake, &Road::Steer, &Road::Throttle, &Road::Slip}) Out.Drive.*F = L(A.Drive.*F, B.Drive.*F);
		const auto Pair = [](const auto& Old, const auto& Q, size_t I, const auto& Same) -> const auto* { if (I < Old.size() && Same(Old[I], Q)) return &Old[I]; for (const auto& P : Old) if (Same(P, Q)) return &P; return static_cast<decltype(&Old[0])>(nullptr); };
		for (size_t I = 0; I < B.People.size(); ++I) { const Person& Q = B.People[I]; const Person* P = Pair(A.People, Q, I, [](const Person& X, const Person& Y) { return X.Key() == Y.Key(); }); if (!P || std::hypot(P->X - Q.X, P->Y - Q.Y) > 0.8f) continue; Person& S = Out.People[I]; S.X = L(P->X, Q.X); S.Y = L(P->Y, Q.Y); S.Z = L(P->Z, Q.Z); S.Yaw = Round(P->Yaw, Q.Yaw); S.Speed = L(P->Speed, Q.Speed); S.Aim = L(P->Aim, Q.Aim); if (Q.PoseTime > P->PoseTime) S.PoseTime = L(P->PoseTime, Q.PoseTime); }
		for (size_t I = 0; I < B.Cars.size(); ++I) {
			const CarPic& Q = B.Cars[I]; const CarPic* P = Pair(A.Cars, Q, I, [](const CarPic& X, const CarPic& Y) { return X.Id == Y.Id; }); if (!P || std::hypot(P->X - Q.X, P->Y - Q.Y) > 1.5f || std::fabs(P->Tip - Q.Tip) > 0.5f) continue;
			CarPic& S = Out.Cars[I]; for (float CarPic::* F : {&CarPic::X, &CarPic::Y, &CarPic::Speed, &CarPic::Steer, &CarPic::Roll, &CarPic::Pitch, &CarPic::Heave, &CarPic::Front, &CarPic::Back, &CarPic::Tip, &CarPic::Braking, &CarPic::Slip, &CarPic::Rpm}) S.*F = L((*P).*F, Q.*F); S.Yaw = Round(P->Yaw, Q.Yaw); S.WheelTurn = Round(P->WheelTurn, Q.WheelTurn); S.WheelTurnBack = Round(P->WheelTurnBack, Q.WheelTurnBack);
		}
		for (size_t I = 0; I < B.Things.size(); ++I) { const Thing& Q = B.Things[I]; const Thing* P = Pair(A.Things, Q, I, [](const Thing& X, const Thing& Y) { return X.Id == Y.Id && X.Kind == Y.Kind; }); if (!P || std::hypot(P->X - Q.X, P->Y - Q.Y) > 1.5f) continue; Thing& S = Out.Things[I]; S.X = L(P->X, Q.X); S.Y = L(P->Y, Q.Y); S.Z = L(P->Z, Q.Z); }
		for (size_t I = 0; I < std::min(A.Horses.size(), B.Horses.size()); ++I) { Horse& S = Out.Horses[I]; S.X = L(A.Horses[I].X, B.Horses[I].X); S.Y = L(A.Horses[I].Y, B.Horses[I].Y); S.Yaw = Round(A.Horses[I].Yaw, B.Horses[I].Yaw); }
	}
};

} // namespace nrg
