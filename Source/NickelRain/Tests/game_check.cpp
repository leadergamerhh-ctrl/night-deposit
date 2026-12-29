// Proves the part of the whole game in Unreal that has no Unreal in it. Unreal reads this file too, but finds nothing in it: NR_GAME_CHECK is only set here.
// From the project folder:
//   g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Wno-misleading-indentation -DNR_GAME_CHECK -ISource/NickelRain -ISource/NickelRain/Core -ISource/NickelRain/Tests/plain -IWeb -ITests Source/NickelRain/Tests/game_check.cpp -o game_check && ./game_check
// Against another set of rules, for example those of phase 3 in the folder P: make a folder L with a link L/Core to P/Source/NickelRain/Core, then use -IL -IL/Core -IP/Web -IP/Tests -ISource/NickelRain -ISource/NickelRain/Tests/plain (only the rules, the bridge and the test player come from there).
//   ./game_check 0     only keys, screens and pictures, 10 s;   ./game_check 3     three times as many nights
#ifdef NR_GAME_CHECK
#include "Game/NRGameFlow.h"
#include <cstring>
#include <iostream>
#include <bridge_job.cpp> // the real bridge of the browser, compiled as plain C++, is what every number is held against
#define private public   // the test player hands over what it presses
#include <job_bot.h>
#undef private

static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; if (Fail < 40) std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
struct Dice_ { uint32_t S; uint32_t Next() { S = S * 1664525u + 1013904223u; return S >> 8; } float Unit() { return float(Next() & 0xffff) / 65535.f; } bool Now(float P) { return Unit() < P; } int Below(int N) { return int(Next() % uint32_t(N)); } };
static bool Bits(float A, float B) { return A == B || (std::isnan(A) && std::isnan(B)); }

struct Tally_ { long Steps = 0, People = 0, Cars = 0, Things = 0, Cues = 0, DriveCues = 0; int Stage[6] = {}, Bad = 0, Worlds = 0, Arrests = 0, Ends[2] = {}; bool Seen[int(EJobCue::Count)] = {}, SeenD[int(EDriveCue::Count)] = {}; };
static Tally_ All;
static bool Tell(const char* What, int K, float Mine_, float Theirs, int Step, const char* Name) { if (All.Bad < 12) std::printf("  %s: %s %d in step %d is %.9g, the browser has %.9g\n", Name, What, K, Step, double(Mine_), double(Theirs)); ++All.Bad; return false; }

// every number of this step against the real bridge
static bool Same(nrg::Run& R, int Step, const char* Name) {
	const nrg::State& S = R.Latest(); const float* Q = nj_state(); const float* M = &S.Stage;
	for (size_t K = 0; K < nrg::NumbersCount; ++K) if (!Bits(M[K], Q[K])) return Tell("number", int(K), M[K], Q[K], Step, Name);
	Q = nj_drive(); M = &S.Drive.In; for (size_t K = 0; K < nrg::RoadCount; ++K) if (!Bits(M[K], Q[K])) return Tell("drive number", int(K), M[K], Q[K], Step, Name);
	size_t N = 0; for (int Which = 0; Which < 2; ++Which) { D->Alpha = 1.f; Q = Which ? nj_walkers() : nj_people(); for (int I = 0; I < int(Q[0]); ++I, ++N) { const float* P = Q + 1 + 12 * I; if (N >= S.People.size()) return Tell("people", I, float(S.People.size()), Q[0], Step, Name); const nrg::Person& X = S.People[N];
		const float V[12] = {float(X.Id), float(int(X.Kind)), X.X, X.Y, X.Yaw, X.Speed, float(int(X.Pose)), X.PoseTime, X.Health, float(X.Gun), float(X.Flags | X.Look << 8), X.Aim}; for (int K = 0; K < 12; ++K) if (Which && (K == 2 || K == 3) ? std::fabs(V[K] - P[K]) > 1e-4f : !Bits(V[K], P[K])) return Tell("person", I * 100 + K, V[K], P[K], Step, Name); if (X.bWalker != (Which == 1)) return Tell("walker", I, 0, 1, Step, Name); } }
	if (N != S.People.size()) return Tell("number of people", 0, float(S.People.size()), float(N), Step, Name); All.People += long(N);
	Q = nj_cars(); size_t C = 0; for (; C < size_t(Q[0]); ++C) { const float* P = Q + 1 + Drive::CarFields * C; if (C >= S.Cars.size()) return Tell("cars", int(C), float(S.Cars.size()), Q[0], Step, Name); const nrg::CarPic& X = S.Cars[C];
		const float V[34] = {float(X.Id), P[1], float(int(X.Model)), X.X, X.Y, X.Yaw, X.Speed, X.Steer, X.WheelTurn, X.Roll, X.Pitch, X.Heave, X.Slip, X.FrontSlip, X.Throttle, float(X.Gear), X.Rpm, X.Impact, X.FromX, X.FromY, X.Braking, float(X.Flags), X.Health, float(X.Surface), float(X.Bags), float(int(X.By)), X.Front, X.Back, X.Tip, X.WheelTurnBack, float(X.bHand), X.VX, X.VY, X.Spin};
		static_assert(Drive::CarFields == 34, "the browser sends another number of numbers for a car"); for (int K = 0; K < 34; ++K) { const bool bMixed = (K >= 3 && K <= 5) || (K >= 7 && K <= 11) || (K >= 26 && K <= 29); if (bMixed ? std::fabs(V[K] - P[K]) > 1e-4f && std::fabs(std::fabs(V[K] - P[K]) - 6.2831853f) > 1e-4f : !Bits(V[K], P[K])) return Tell("car", int(C) * 100 + K, V[K], P[K], Step, Name); } if ((S.Mine == int(C)) != X.Has(nrg::CarMine)) return Tell("own car", int(C), float(S.Mine), 0, Step, Name); }
	All.Cars += long(C); Q = nj_things(); size_t G = 0; for (int I = 0; I < int(Q[0]); ++I) { const float* P = Q + 1 + 7 * I; const EThing K = EThing(int(P[1]));
		if (K == EThing::SquadCar || K == EThing::GetawayCar) { if (C >= S.Cars.size()) return Tell("cars of the job", I, 0, 0, Step, Name); const nrg::CarPic& X = S.Cars[C++]; if (!X.bJob || X.Id != 10000 + int(P[0]) || !Bits(X.X, P[2]) || !Bits(X.Y, P[3]) || !Bits(X.Yaw, P[5])) return Tell("car of the job", I, X.X, P[2], Step, Name); continue; }
		if (G >= S.Things.size()) return Tell("things", I, float(S.Things.size()), Q[0], Step, Name); const nrg::Thing& X = S.Things[G++]; if (X.Id != int(P[0]) || X.Kind != K || !Bits(X.X, P[2]) || !Bits(X.Y, P[3]) || std::fabs(X.Z - P[4] - (J->W.bGray ? 0.f : J->W.Ground(Pt{P[2], P[3]}))) > 1e-5f || !Bits(X.Yaw, P[5]) || !Bits(X.State, P[6])) return Tell("thing", I, X.X, P[2], Step, Name); }
	if (G != S.Things.size() || C != S.Cars.size()) return Tell("number of things", 0, float(S.Things.size()), float(G), Step, Name); All.Things += long(G);
	// what happened: the same cues in the same order
	std::vector<const nrg::Event*> Job_, Drive_; for (const nrg::Event& E : R.Events()) { if (E.From == nrg::EFrom::Job) Job_.push_back(&E); if (E.From == nrg::EFrom::Drive) Drive_.push_back(&E); }
	Q = nj_cues(); if (int(Q[0]) != int(Job_.size())) return Tell("number of cues", 0, float(Job_.size()), Q[0], Step, Name); for (size_t I = 0; I < Job_.size(); ++I) { const float* P = Q + 1 + 9 * I; const nrg::Event& E = *Job_[I]; const float V[9] = {float(E.What), float(E.Who), E.X, E.Y, E.Z, E.ToX, E.ToY, E.ToZ, E.Value}; for (int K = 0; K < 9; ++K) if (!Bits(V[K], P[K])) return Tell("cue", int(I) * 10 + K, V[K], P[K], Step, Name); All.Seen[E.What] = true; }
	All.Cues += long(Job_.size()); Q = nj_drive_cues(); if (int(Q[0]) != int(Drive_.size())) return Tell("number of drive cues", 0, float(Drive_.size()), Q[0], Step, Name); for (size_t I = 0; I < Drive_.size(); ++I) { const float* P = Q + 1 + 5 * I; const nrg::Event& E = *Drive_[I]; const float V[5] = {float(E.What), float(E.Who), E.X, E.Y, E.Value}; for (int K = 0; K < 5; ++K) if (!Bits(V[K], P[K])) return Tell("drive cue", int(I) * 10 + K, V[K], P[K], Step, Name); All.SeenD[E.What] = true; }
	All.DriveCues += long(Drive_.size()); ++All.Steps; ++All.Stage[int(S.Stage)]; R.Clear(); return true;
}

// ---- a whole night, played by the test player: in, the safe, the bags, the car, the way home ----
static void Evening(uint32_t Seed, int Level, int Skill_, EStyle Style, nrg::Memory& Town, const char* Name) {
	Dice_ G{Seed * 91u + 3u}; nrg::Plan P; P.Seed = Seed; P.Level = Level; P.Gun = G.Below(4); P.Deploy = G.Below(3); P.Bag = {G.Below(8), G.Below(8), G.Below(8)}; P.Tricks = Seed % 2 ? uint32_t(G.Below(256)) : 0u; P.OpenFor = Style == EStyle::Loud || Seed % 3 == 0 ? 0.f : -1.f;
	int Bag = 0; for (size_t K = 0; K < P.Bag.size(); ++K) Bag |= (P.Bag[K] + 1) << (4 * K); nj_begin(int(P.Seed), P.Level, P.Gun, P.Deploy, Bag, int(P.Tricks), P.OpenFor); nrg::Run R; R.Begin(P, Town); if (P.OpenFor == 0.f) { nj_place(2.2f, -3.1f, 0.f); R.Place(2.2f, -3.1f, 0.f); } R.Clear();
	JobBot A(*J, Style, Skill_, Seed), B(*R.Rules(), Style, Skill_, Seed); constexpr float Dt = 1.f / 60.f; ++All.Worlds; int OnWay = 0; bool bOk = true;
	for (int N = 0; N < 60 * 60 * 25 && bOk && !J->Over(); ++N) {
		if (J->Stage == EJobStage::Getaway) { ++OnWay; const float* W = nj_pilot(Dt, Seed % 3 ? 17.f : 24.f, 1.f); const bool bOut = OnWay % 1900 > 1800; const int B_ = D->Mine < 0 || (bOut && OnWay % 1900 < 1810) ? int(BtnUse) : 0; const float Th = bOut ? 0.f : W[0], St = W[1]; const bool bH = W[3] > 0.f; const float X = D->Mine < 0 ? 0.2f : 0.f;
			nj_wheel(Th, St, bH, 0); R.Wheel({Th, St, bH, false}); nj_input(X, 0.f, J->Me.Yaw, 0.f, B_); R.Look(R.Latest().Yaw, 0.f); R.Hold(uint32_t(B_), X, 0.f); if (OnWay > 60 * 60 * 5) break; }
		else { A.Tick(Dt); B.Tick(Dt); nj_input(A.In.MoveX, A.In.MoveY, A.In.Yaw, A.In.Pitch, int(A.In.Buttons)); R.Look(B.In.Yaw, B.In.Pitch); R.Hold(B.In.Buttons, B.In.MoveX, B.In.MoveY);
			if (G.Now(0.0008f)) { const int K = G.Below(5); const float X = J->Me.At.X + G.Unit() * 4.f, Y = J->Me.At.Y; nj_order(K, X, Y); R.Order(EOrder(K), X, Y); } if (G.Now(0.0005f)) { const int K = G.Below(3); T(bool(nj_pick(K)) == R.Pick(K)); } if (G.Now(0.0004f)) { const int K = G.Below(2); T(bool(nj_gun(K)) == R.SwitchGun(K)); } if (G.Now(0.01f)) { const int K = G.Below(3) - 1; T(nj_dial(K) == R.Dial(K)); } }
		nj_tick(Dt); R.Step(Dt); bOk = Same(R, N, Name);
	}
	T(bOk); if (J->Over()) { ++All.Ends[J->Stage == EJobStage::Paid]; T(std::string(nj_result()) == R.Rules()->ResultJson()); T(nj_finish() == Town.Finish(*R.Rules())); T(nj_night() == Town.Night() && nj_counters() == Town.Counters()); }
}
// ---- walking about: people, police, cars, arrests ----
static void Stroll(uint32_t Seed, bool bMask, bool bGray) {
	static nrg::Memory None; nj_forget(); None.Forget(); nrg::Plan P; P.Seed = Seed; P.Level = int(Seed % 3); P.Deploy = 2; P.OpenFor = 0.f; P.bGray = bGray; nj_begin(int(Seed), P.Level, P.Gun, 2, bGray ? -9 : 0, 0, 0.f); nrg::Run R; R.Begin(P, None); ++All.Worlds; float Yaw = bGray ? J->Me.Yaw : -1.57f;
	if (!bGray) { const float X = D->Hideout.X + 3.f, Y = D->Hideout.Y; nj_roam(1, X, Y, Yaw); R.Roam(true, X, Y, Yaw); } R.Clear(); Dice_ G{Seed * 13u + 1u}; float YawV = 0.f, MX = 0.f, MY = 1.f, Gas = 1.f, Steer = 0.f; uint32_t B = BtnSprint; int UseFor = 0; bool bOk = true, bWas = false; constexpr float Dt = 1.f / 60.f;
	for (int N = 0; N < 60 * 120 && bOk; ++N) {
		if (G.Now(0.02f)) { MX = G.Unit() * 2.f - 1.f; MY = G.Now(0.8f) ? 1.f : -G.Unit(); } if (G.Now(0.03f)) YawV = G.Now(0.5f) ? 0.f : (G.Unit() - 0.5f) * 0.12f; Yaw = nr::Turned(Yaw + YawV); if (G.Now(0.05f)) { B = G.Now(0.6f) ? uint32_t(BtnSprint) : 0u; if (G.Now(0.2f)) B |= BtnCrouch; if (bMask && G.Now(0.5f)) B |= BtnFire; if (G.Now(0.2f)) B |= BtnAim; if (G.Now(0.1f)) B |= BtnReload; if (G.Now(0.1f)) B |= BtnMelee; if (bMask && !J->Me.bMasked) B |= BtnMask; }
		if (G.Now(0.02f)) { Gas = G.Now(0.8f) ? 1.f : -1.f; Steer = G.Now(0.4f) ? 0.f : G.Unit() * 2.f - 1.f; } if (UseFor > 0) --UseFor; else if (D->Mine >= 0 ? G.Now(0.001f) : D->CarNear(J->Me.At) >= 0 && G.Now(0.05f)) UseFor = D->Mine >= 0 ? 3 : 80; if (G.Now(0.003f)) { nj_horn(); R.Horn(); } if (G.Now(0.002f)) { const int K = G.Below(2); T(bool(nj_gun(K)) == R.SwitchGun(K)); }
		const uint32_t Now = B | (UseFor > 0 ? uint32_t(BtnUse) : 0u); nj_input(MX, MY, Yaw, 0.05f, int(Now)); R.Look(Yaw, 0.05f); R.Hold(Now, MX, MY); const Controls W{Gas, Steer, G.Now(0.05f), false}; nj_wheel(W.Throttle, W.Steer, W.bHand, 0); R.Wheel(W); nj_tick(Dt); R.Step(Dt); const bool bHeld = D->Getaway == EGetaway::Arrested; All.Arrests += bHeld && !bWas; bWas = bHeld; bOk = Same(R, N, bGray ? "gray room" : "stroll");
	}
	T(bOk);
}
// ---- what the city remembers, and the save ----
static void Remember() {
	nrg::Memory M; nj_forget(); T(nj_counters() == M.Counters()); for (int K = 0; K < 3; ++K) { nj_rest(1); M.Rest(1); } T(nj_night() == M.Night()); const std::string A = nj_save(1234), B = M.Save(1234); T(A == B); nrg::Memory N; T(N.Load(B) == 1234 && N.Night() == 3 && N.Save(1234) == B); T(N.Load("nonsense") == -1 && N.Night() == 3); T(nj_load(A.c_str()) == 1234);
}

// ---- pictures between the steps ----
static void Pictures() {
	nrg::Memory M; nrg::Plan P; P.Seed = 5; P.OpenFor = 0.f; const auto Go = [&](float Dt, float For) { nrg::Run R; R.Begin(P, M); R.Roam(true, 2.2f, -3.f, -1.57f); for (int K = 0; K < int(For / Dt + 0.5f); ++K) { R.Look(-1.57f, 0.f); R.Hold(BtnSprint, 0.f, 1.f); R.Advance(Dt); } return Pt{R.Shown().X, R.Shown().Y}; };
	const Pt A = Go(1.f / 60.f, 3.f); for (const float Dt : {1.f / 240.f, 1.f / 144.f, 1.f / 30.f, 1.f / 25.f}) T(Go(Dt, 3.f).Dist(A) < 0.12f);
	nrg::Run R; R.Begin(P, M); R.Roam(true, R.Latest().Drive.HomeX + 3.f, R.Latest().Drive.HomeY, -1.57f); std::unordered_map<int, Pt> Old, OldCar; double Worst = 0, WorstCar = 0; long N = 0; const float Dt = 1.f / 144.f; Pt Me{R.Shown().X, R.Shown().Y}; float WorstMe = 0.f; int Feet_ = 0, Others = 0;
	for (int K = 0; K < 144 * 40; ++K) { R.Look(-1.57f + std::sin(float(K) * 0.004f), 0.f); R.Hold(K % 900 < 500 ? uint32_t(BtnSprint) : 0u, 0.f, 1.f); R.Advance(Dt); const nrg::State& S = R.Shown(); const Pt Q{S.X, S.Y}; WorstMe = std::max(WorstMe, Q.Dist(Me)); Me = Q; for (const nrg::Event& E : R.Events()) { Feet_ += E.Is(nrg::EOwn::Step); Others += E.Is(nrg::EOwn::StepOther); } R.Clear();
		for (const nrg::Person& X : S.People) { const auto I = Old.find(X.Key()); if (I != Old.end()) { const float D_ = I->second.Dist({X.X, X.Y}); if (D_ < 0.8f) { Worst = std::max(Worst, double(D_ / Dt)); ++N; } } Old[X.Key()] = {X.X, X.Y}; } for (const nrg::CarPic& X : S.Cars) { const auto I = OldCar.find(X.Id); if (I != OldCar.end()) { const float D_ = I->second.Dist({X.X, X.Y}); if (D_ < 1.f) WorstCar = std::max(WorstCar, double(D_ / Dt)); } OldCar[X.Id] = {X.X, X.Y}; } }
	std::printf("pictures: 40 s at 144 a second, nobody faster than %.1f m/s, no car faster than %.1f m/s, the player at most %.1f mm from picture to picture, %d own steps, %d of others\n", Worst, WorstCar, double(WorstMe) * 1000.0, Feet_, Others); T(WorstMe < 0.06f && Worst < 9.0 && WorstCar < 45.0 && Feet_ > 25 && N > 1000);
	T(R.Advance(5.f) <= 6); const int W0 = R.World(); R.Begin(P, M); T(R.World() == W0 + 1 && !R.Events().empty() && R.Events().back().Is(nrg::EOwn::Begin)); // a long stop does not make the rules run after the clock
	int S1 = 0, S2 = 0; for (int K = 0; K < 60; ++K) S1 += R.Advance(1.f / 60.f); for (int K = 0; K < 60; ++K) S2 += R.Advance(1.f / 60.f, 0.12f); T(S1 >= 59 && S2 >= 6 && S2 <= 8);
}


// ---- settings, keys, the eye and the screens ----
struct Hand_ : nrg::Device { std::set<std::string> Held, Pressed; bool Down(const std::string& K) const override { return Held.count(K) > 0; } bool Hit(const std::string& K) const override { return Pressed.count(K) > 0; }
	void Hold(const std::string& K, bool bOn = true) { if (bOn) { if (Held.insert(K).second) Pressed.insert(K); } else Held.erase(K); } void After() { Pressed.clear(); MouseX = MouseY = 0.f; Turned = 0; } };
static void Settings() {
	nrg::Options A; A.Fov = 91.f; A.bNoir = true; A.Bag = {3, 7}; A.Level = 2; A.Shake = 0.3f; nrg::Bind(A, nrg::EAct::Use, 0, "T"); nrg::Options B; B.Read(A.Write()); T(B.Write() == A.Write() && B.Fov == 91.f && B.bNoir && B.Bag == A.Bag && nrg::KeysOf(B, nrg::EAct::Use).Key == "T"); B.Read("fov=nonsense\nfov=900\nunknown=3\nmaster=-4"); T(B.Fov == 105.f && B.Master == 0.f && B.bNoir);
	T(nrg::Clashes(A, nrg::EAct::Use, 0, "T").size() == 1 && nrg::Clashes(A, nrg::EAct::Use, 0, "T")[0].Act == nrg::EAct::Bag && nrg::Clashes(A, nrg::EAct::Gas, 0, "W").empty()); nrg::FirstKeys(A, nrg::ESet::Foot); T(nrg::KeysOf(A, nrg::EAct::Use).Key == "E");
	{ const nrg::Options Usual; for (size_t K = 0; K < size_t(nrg::EAct::Count); ++K) { const nrg::Options::Keys Q = nrg::KeysOf(Usual, nrg::EAct(K)); T(nrg::Clashes(Usual, nrg::EAct(K), 0, Q.Key).empty() && nrg::Clashes(Usual, nrg::EAct(K), 1, Q.Also).empty() && nrg::Clashes(Usual, nrg::EAct(K), 2, Q.Pad).empty()); } } // no key does two things from the start
	nrg::Profile P; P.Cash = 1234; P.Guns = {0, 1, 3}; P.Tricks = {4}; P.City = nrg::Memory().Save(1234); nrg::Profile Q; T(Q.Read(P.Write()) && Q.Cash == 1234 && Q.Owns(3) && !Q.Owns(2) && Q.Knows(4) && Q.City == P.City); std::string Hurt = P.Write(); Hurt[20] = '9'; nrg::Profile R; T(!R.Read(Hurt) && R.Cash == 0 && !R.Read("") && !R.Read(P.Write().substr(0, 40)));
}
static void Keys() {
	nrg::Options O; nrg::Input I; Hand_ Dv; nrg::Sighting S; const auto Go = [&](bool bCar = false, float Slide = 0.f) { I.Read(Dv, O, 1.f / 60.f, bCar, Slide, S); Dv.After(); }; using enum nrg::EAct;
	Dv.Hold("W"); Go(); T(I.Forward == 1.f && I.Hit(Forward)); Dv.Hold("S"); Go(); T(I.Forward == -1.f); Dv.Hold("S", false); Go(); T(I.Forward == 1.f); Dv.Hold("D"); Go(); T(std::fabs(std::hypot(I.Right, I.Forward) - 1.f) < 1e-5f); Dv.Hold("D", false); // the later key wins, and slanting is not faster
	Dv.Hold("C"); Go(); Dv.Hold("C", false); Go(); T(I.Is(Crouch)); Dv.Hold("LeftShift"); for (int K = 0; K < 60; ++K) Go(); T(!I.Is(Crouch) && I.Is(Sprint)); Dv.Hold("LeftShift", false); Go(); T(!I.Is(Sprint)); // running stands him up
	Dv.Pressed.insert("LeftMouseButton"); Go(); T((I.Taps() & nr::BtnFire) && I.Hit(Fire)); Go(); T(!I.Is(Fire)); Dv.Hold("RightMouseButton"); Go(); T(I.Buttons() & nr::BtnAim); I.Drop(); Go(); T(!I.Is(Aim) && I.Forward == 1.f); Dv.Hold("RightMouseButton", false); Go(); Dv.Hold("RightMouseButton"); Go(); T(I.Is(Aim)); Dv.Hold("RightMouseButton", false); Go(); // after a menu a held key must be let go first, but he walks on
	Dv.MouseX = 100.f; Dv.MouseY = 50.f; Go(); T(I.Left < -0.15f && I.Up > 0.05f && !I.bPad); O.bInvert = true; Dv.MouseY = 50.f; Go(); T(I.Up < 0.f); O.bInvert = false; S.Fov = 17.f; Dv.MouseX = 100.f; Go(); T(std::fabs(I.Left) < 0.06f); S.Fov = 78.f; // through the scope the hand turns as fast on the screen
	Go(true); T(I.Gas == 1.f && !I.Is(Forward)); Dv.Hold("A"); Go(true); T(I.Steer == -1.f); Dv.Hold("A", false); Dv.Hold("W", false); Dv.RT = 0.6f; Dv.Hold("Gamepad_RightTrigger"); Dv.LX = 0.8f; Go(true); T(I.bPad && std::fabs(I.Gas - 0.6f) < 0.01f && I.Steer > 0.5f); Dv.RT = 0.f; Dv.LX = 0.f; Dv.Hold("Gamepad_RightTrigger", false); Go();
	Dv.RX = 1.f; float First = 0.f; for (int K = 0; K < 60; ++K) { Go(); if (!K) First = I.Left; } T(First < 0.f && I.Left < First * 1.3f); Dv.RX = 0.f; Go(); T(I.Left == 0.f && I.Up == 0.f); Dv.LY = 0.05f; Go(); T(I.Forward == 0.f); Dv.LY = 0.f; Dv.Turned = -1; Go(); T(I.Hit(Swap) && I.Turned == -1); Go(); T(!I.Is(Swap)); Dv.Hold("Escape"); Go(); T(I.Hit(Pause)); Dv.Hold("Escape", false); Go();
	Dv.LY = 1.f; int Up = 0; for (int K = 0; K < 60; ++K) { Go(); Up += I.Pick.bUp; } T(Up >= 4 && Up <= 7); Dv.LY = 0.f; Go(); // aim help never turns a resting view
	std::vector<nrg::Foe> F{{7, 0.4f, 9.f, 1.25f}}; S.Z = 1.6f; Dv.RX = 0.f; Dv.Hold("Gamepad_DPad_Right"); I.Read(Dv, O, 1.f / 60.f, false, 0.f, S, &F); T(I.bPad && I.Left == 0.f && I.Up == 0.f); Dv.After(); Dv.RX = 0.4f; I.Read(Dv, O, 1.f / 60.f, false, 0.f, S, &F); const float With = I.Left; O.AimHelp = 0.f; I.Read(Dv, O, 1.f / 60.f, false, 0.f, S, &F); T(With > I.Left);
	T(nrg::KeyName("Gamepad_FaceButton_Bottom", 1) == "Cross" && nrg::KeyName("LeftMouseButton") == "Left click");
}
static void Lend_(nrg::Flow& G) { (void)J.release(); (void)D.release(); J.reset(G.World.Rules()); D.reset(G.World.Streets()); } static void Back_(Job* A, Drive* B) { (void)J.release(); (void)D.release(); J.reset(A); D.reset(B); } // the test driver of the bridge looks at our street for a moment
static bool Sound_(const nrt::Sight& E) { for (float V : {E.X, E.Y, E.Z, E.Yaw, E.Pitch, E.Roll, E.Up}) if (!std::isfinite(V)) return false; return E.Up > 10.f && E.Up < 130.f && std::fabs(E.Pitch) < 1.6f && E.Z > -2.f && E.Z < 30.f; }
static void Screens() { // a whole night through the keys: menu, job, order, way home, newspaper
	nrg::Flow G; Hand_ K; constexpr float Dt = 1.f / 60.f; const auto Go = [&](int N = 1) { for (int I = 0; I < N; ++I) { G.Frame(K, Dt); const nrg::Moment M = G.Now(); T(Sound_(M.View.Eye)); G.Seen(); K.After(); } }; G.Boot("", "", "", 99); T(G.Screen == nrg::EScreen::Opening && G.Now().Extras.empty()); Go(60 * 8); T(G.Now().Extras.size() == 4 && !G.Now().View.bHands); Go(60 * 5); T(G.Now().View.Eye.Up == 40.f); Go(60 * 3); T(G.Screen == nrg::EScreen::Title && G.bSaveOptions && G.Opt.bSeen); Go(120); T(G.World.Latest().People.size() > 3 && G.World.Latest().Cars.size() > 3);
	{ nrg::Flow Q; Hand_ L; Q.Boot("", "", "", 3); Q.Frame(L, Dt); L.Hold("SpaceBar"); Q.Frame(L, Dt); T(Q.Screen == nrg::EScreen::Title && !Q.Keys.Pick.bTake && !Q.Keys.Any()); } // the key that skips the opening does not choose on the title
	G.ToBoard(); Go(5); T(!G.BuyGun(3) && !G.BuyTrick(0)); G.Owned.Cash = 900; T(G.BuyGun(3) && G.Owned.Cash == 400 && G.Opt.Gun == 3 && G.BuyTrick(1) && G.Owned.Cash == 100 && G.bSaveProfile && !G.BuyTrick(1)); G.ToggleGadget(2); T(G.Opt.Bag == (std::vector<int>{4, 2})); G.StartJob(nrg::EStart::Loud); T(G.Screen == nrg::EScreen::Job && G.Armour == 80.f && G.Fade == 1.f && int(G.World.Latest().Gun) == 3); Go(60); T(G.Fade == 0.f && G.View.Last().bHands && G.View.Last().Mode == nrg::EEye::Foot);
	K.Hold("RightMouseButton"); G.Frame(K, Dt); { bool b = false; for (const nrg::Event& E : G.World.Events()) b |= E.Is(nrg::EOwn::Wait) && E.Value == 1.f; T(b); } G.Seen(); K.After(); K.Hold("RightMouseButton", false); K.Hold("G"); Go(110); K.Hold("G", false); Go(40); T(G.World.Latest().Masked > 0.f);
	K.Hold("RightMouseButton"); Go(60); T(G.View.Last().bScoped && !G.View.Last().bHands && G.View.Last().Eye.Up < 25.f); K.Hold("RightMouseButton", false); Go(60); T(!G.View.Last().bScoped && G.View.Last().Eye.Up > 75.f);
	K.Hold("P"); Go(); K.Hold("P", false); T(G.bPaused); const float Clock_ = G.World.Latest().Clock; Go(30); T(G.World.Latest().Clock == Clock_ && G.Now().bStill); G.Pause(false); Go(2); T(!G.bPaused && G.World.Latest().Clock > Clock_); G.Frame(K, Dt, false); T(G.bPaused); G.Pause(false);
	K.Hold("Z"); Go(24); T(G.WheelOpen()); K.MouseX = 200.f; Go(); T(G.WheelAt == 1); K.Hold("Z", false); G.Frame(K, Dt); { bool b = false; for (const nrg::Event& E : G.World.Events()) b |= E.Is(nrg::EOwn::Ordered) && int(E.Value) == int(EOrder::Hold); T(b); } G.Seen(); K.After();
	// now the test player sits at the keys: what it wants is pressed, and the mouse turns to where it looks
	Job* const OldJ = J.get(); Drive* const OldD = D.get(); int Won = 0, Nights = 0, Photos = 0, WayHome = 0; float Worst = 0.f; G.Opt.bHoldCrouch = true; G.Opt.AimHelp = 0.f; G.Opt.Level = 0; const std::pair<uint32_t, const char*> Map[] = {{BtnFire, "LeftMouseButton"}, {BtnAim, "RightMouseButton"}, {BtnSprint, "LeftShift"}, {BtnCrouch, "C"}, {BtnUse, "E"}, {BtnReload, "R"}, {BtnShout, "V"}, {BtnThrow, "T"}, {BtnMask, "G"}, {BtnMelee, "F"}, {BtnDeploy, "X"}, {BtnGadget, "H"}};
	for (; Nights < 3; ++Nights) {
		G.Opt.Gun = 1; G.ToBoard(); G.StartJob(Nights == 2 ? nrg::EStart::Look : nrg::EStart::Loud); K = Hand_(); JobBot A(*G.World.Rules(), Nights == 2 ? EStyle::Quiet : EStyle::Loud, 2, uint32_t(5 + Nights)); nrt::Sight Was_ = G.View.Last().Eye; const int Before = G.Owned.Jobs; int WasWorld = G.World.World();
		for (int N = 0; N < 60 * 60 * 25 && G.Screen == nrg::EScreen::Job; ++N) {
			const nrg::State& S = G.World.Latest(); if (S.Driving()) { Lend_(G); const float* W = nj_pilot(Dt, 15.f, 1.f); Back_(OldJ, OldD); K.Hold("E", false); K.LX = K.LY = 0.f; K.RT = std::max(0.f, W[0]); K.LT = std::max(0.f, -W[0]); K.Hold("Gamepad_RightTrigger", K.RT > 0.12f); K.Hold("Gamepad_LeftTrigger", K.LT > 0.12f); K.LX = -(W[1] > 0.f ? 1.f : -1.f) * std::pow(std::fabs(W[1]), 0.62f); K.Hold("SpaceBar", W[3] > 0.f); for (const auto& Q : Map) K.Hold(Q.second, false); ++WayHome; }
			else { K.RT = K.LT = 0.f; K.Hold("Gamepad_RightTrigger", false); K.Hold("Gamepad_LeftTrigger", false); if (S.Stage == 3.f) { K.LX = K.LY = 0.f; for (const auto& Q : Map) K.Hold(Q.second, Q.first == BtnUse); } else { A.Tick(Dt); for (const auto& Q : Map) K.Hold(Q.second, (A.In.Buttons & Q.first) != 0); const float L = std::hypot(A.In.MoveX, A.In.MoveY); K.LX = K.LY = 0.f; if (L > 0.05f) { const float M = 0.12f + 0.88f * std::min(1.f, std::pow(L, 1.f / 1.15f)); K.LX = A.In.MoveX / L * M; K.LY = A.In.MoveY / L * M; } const float Z = std::min(1.f, std::tan(G.View.Last().Eye.Up * 0.00872665f) / std::tan(G.Opt.Fov * 0.00872665f)) * 0.0021f * (S.Aiming > 0.f ? 0.9f : 1.f); K.MouseX = -nr::Turned(A.In.Yaw - G.View.Yaw) / Z; K.MouseY = (A.In.Pitch - G.View.Pitch) / Z; } }
			G.Frame(K, Dt); const nrg::Moment M = G.Now(); Photos += M.bPhoto; const nrt::Sight& E = M.View.Eye; if (!Sound_(E)) { T(false); break; } if (!M.View.bSwitch && G.World.World() == WasWorld && G.Screen == nrg::EScreen::Job) { const float Far = std::sqrt((E.X - Was_.X) * (E.X - Was_.X) + (E.Y - Was_.Y) * (E.Y - Was_.Y) + (E.Z - Was_.Z) * (E.Z - Was_.Z)); Worst = std::max(Worst, Far); } Was_ = E; WasWorld = G.World.World(); G.Seen(); K.After();
		}
		T(G.Screen == nrg::EScreen::News && G.Owned.Jobs == Before + 1); Won += G.Paper.bPaid; std::printf("through the keys: night %d %s, $%d, %.0f s\n", Nights + 1, G.Paper.bPaid ? "paid" : "lost", G.Paper.R.Share, double(G.Paper.R.Seconds)); if (G.Paper.bPaid) T(G.Owned.Cash >= G.Paper.R.Share && G.Owned.Best > 0);
	}
	std::printf("through the keys: %d of %d nights paid, %d s at the wheel, %d pictures for the paper, the eye moved at most %.2f m from picture to picture\n", Won, Nights, WayHome / 60, Photos, double(Worst)); T(Won >= 1 && WayHome > 600 && Photos > 0 && Worst < 1.f);
	const std::string Kept = G.Owned.Write(); nrg::Flow H; H.Boot(G.Opt.Write(), Kept, "board", 5); T(H.Screen == nrg::EScreen::Board && H.Owned.Write() == Kept && H.City.Night() == G.City.Night() && H.City.Counters() == G.City.Counters() && !H.bDamaged); nrg::Flow X; X.Boot("", "rubbish", "title", 5); T(X.bDamaged && X.Screen == nrg::EScreen::Title && X.Owned.Cash == 0);
	// the free walk: in front of Moreau's, a car, the garage, the gray room
	H.Roam(); T(H.Screen == nrg::EScreen::Roam); K = Hand_(); H.World.Roam(true, 2.2f, -2.f, 0.f); H.Frame(K, Dt); H.Seen(); T(H.Near == nrg::ENear::Shop || H.World.Latest().Drive.Near >= 0.f); H.World.Roam(true, H.World.Latest().Drive.HomeX + 3.f, H.World.Latest().Drive.HomeY, 0.f); H.Frame(K, Dt); H.Seen(); T(H.Near == nrg::ENear::Home || H.World.Latest().Drive.Near >= 0.f); H.Gray(); for (int N = 0; N < 120; ++N) { H.Frame(K, Dt); T(Sound_(H.Now().View.Eye)); H.Seen(); } T(H.bGray && H.World.Latest().Gray > 0.f && H.Near == nrg::ENear::None);
}

int main(int Argc, char** Argv) {
	const int Many = Argc > 1 ? std::atoi(Argv[1]) : 1; Remember(); Settings(); Keys(); Pictures(); Screens(); if (Many == 0) { std::printf("%d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0; }
	nrg::Memory Town; nj_forget(); static const char* Names[] = {"quiet night", "loud night", "mixed night", "camping", "rush", "without the drill"};
	for (int K = 0; K < 9 * Many; ++K) Evening(uint32_t(11 + K), K % 3, 2 - K / 3 % 3, EStyle(K % 6), Town, Names[K % 6]); // one after another, so that the shop prepares itself for later nights
	T(Town.Save(7) == std::string(nj_save(7)));
	for (int K = 0; K < 5 * Many; ++K) Stroll(uint32_t(40 + K), K % 2 == 1, false);
	for (int K = 0; K < 2 * Many; ++K) Stroll(uint32_t(70 + K), true, true);
	int Kinds = 0, KindsD = 0; for (bool b : All.Seen) Kinds += b; for (bool b : All.SeenD) KindsD += b;
	std::printf("same as Web/bridge_job.cpp: %ld steps in %d worlds (look %d, quiet %d, loud %d, way home %d), %d nights paid and %d lost, %d arrests while walking about\n", All.Steps, All.Worlds, All.Stage[0], All.Stage[1], All.Stage[2], All.Stage[3], All.Ends[1], All.Ends[0], All.Arrests);
	std::printf("compared: %ld people, %ld cars, %ld things, %ld cues of %d kinds out of %d, %ld drive cues of %d kinds out of %d; %d differences\n", All.People, All.Cars, All.Things, All.Cues, Kinds, int(EJobCue::Count), All.DriveCues, KindsD, int(EDriveCue::Count), All.Bad); T(All.Bad == 0 && All.Stage[3] > 1000 && All.Stage[2] > 10000);
	std::printf("%d passed, %d failed\n", Pass, Fail); return Fail ? 1 : 0;
}
#endif
