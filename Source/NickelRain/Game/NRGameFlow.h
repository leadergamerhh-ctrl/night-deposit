// The whole game in Unreal, the part without Unreal in it: the screens, how a night begins and ends, orders, the dial, buying, and what is saved.
// A copy of Web/src/main.js and of the first part of Web/src/job.js. One call for each picture:
//
//   Flow G;  G.Boot(options text, profile text, "", seed);  each picture:  G.Frame(Device, Dt, bFocus);  show G.Now();  G.Seen();
//
// The menus themselves are drawn by the screen (NRScreen). It reads Keys.Pick and calls the functions under "what a menu may do".
#pragma once
#include "Game/NRGameHome.h"
#include "Game/NRGameView.h"
#include <functional>

namespace nrg {

enum class EScreen : uint8_t { Opening, Title, Board, Job, Roam, News };
enum class ENear : uint8_t { None, Shop, Home, Bed, Store }; // Bed: he can sleep. Store: Moreau's by day, he may go in as a customer. // where the free walk offers more: Moreau's shop, the crew's garage
enum class EStart : uint8_t { Loud, Look, Visit }; // Options::Style, and Visit: by day, as a customer
constexpr int GunPrice[4] = {0, 0, 350, 500}, TrickPrice[8] = {150, 300, 250, 250, 350, 150, 300, 400}; // words.js
constexpr nr::EOrder WheelOrders[5] = {nr::EOrder::Follow, nr::EOrder::Hold, nr::EOrder::TakeBag, nr::EOrder::Car, nr::EOrder::Revive}; // the slices of the wheel, from the top to the right

struct News { // the front page after a job
	nr::JobResult R; int Seen = 0, Night = 1; bool bPaid = false; // Seen: bits of nr::EFact
	bool Knows(nr::EFact F) const { return (Seen >> int(F)) & 1; }
};

class Flow;
struct Moment { // what every part gets, once in each picture. All of it is read only
	const State& S;                    // between two steps: for the picture
	const Run& World;                  // questions to the walls and streets; World.Latest() for decisions; World.Rules() for what is not in S
	const std::vector<Event>& Events;  // since the last picture, oldest first
	const Sees& View;                  // the eye, the sights, whether the hands are drawn
	const Options& Opt; const Flow& Game;
	float Dt = 0.f;                    // time of the picture, seconds. 0 while the game is paused
	float WorldDt = 0.f;               // the same for the world: slower for an instant after a kill
	bool bStill = false;               // paused or a page covers the picture: nothing moves
	const std::vector<Person>& Extras; // people who are not in the rules: the four in the opening. While there are any, S.People is not drawn
	bool bPhoto = false;               // this picture is a good one for the newspaper
};

class Flow {
public:
	Options Opt; Profile Owned; Memory City; Run World; Rig View; Input Keys;
	nr::CityClock Clock; bool bClockRuns = false; // phase 4: the clock of the city. bClockRuns: until CITY switches it on it stands at ten in the evening
	nr::FilmPlayer Film; nr::DayShow Day; nr::SceneShow Scene; // Day and Scene: of this picture, for everybody who draws
	std::function<void(const Moment&, nrt::Sight&)> Camera; // a cinematic sequence has its eye from NRScenes.h. Whoever draws it may move, tilt or widen it here, never replace the length
	int Rehearse = 0; float RehearseIn = 2.f; // -nrscene=: this nr::EScene plays again and again
	uint32_t Tonight = 0; bool bSameNight = false; // the seed of the last job, and whether this one is the same night again

	EScreen Screen = EScreen::Opening; bool bPaused = false, bGray = false; // bGray: the test room, it runs as Roam
	float Time = 0.f;                  // seconds on this screen, or since the job began
	float Fade = 1.f;                  // 1 black, 0 clear
	EStart Style = EStart::Loud; int Night = 1; float DrillTime = 150.f, Armour = 60.f; // of this job, for the screen
	News Paper;                        // valid on the screen News
	ENear Near = ENear::None; const nr::World::Place* HomeAt = nullptr; int WheelAt = -1; float WheelX = 0.f, WheelY = 0.f; bool WheelOpen() const { return WheelFor > 0.28f; } // WheelAt: slice of WheelOrders, -1 none. HomeAt: the place of the garage in reach, for phase 4; EOwn::HomePlace tells when it changes
	bool Playing() const { return (Screen == EScreen::Job || Screen == EScreen::Roam) && !bPaused; } bool Menu() const { return bPaused || Screen == EScreen::Title || Screen == EScreen::Board || Screen == EScreen::News; }
	bool bLostPad = false;             // the controller went away in the middle of the game: the pause page says so
	bool bRelief = false;              // the pictures come too slowly: fewer people, cars and shadows until it is better. See Pace
	bool Living() const { return !bPaused && Screen != EScreen::Board && Screen != EScreen::News; } // the world behind the picture moves
	float OverFor() const { return Over; }

	// ---- start and save. The text goes to and comes from the save files; Unreal only carries it ----
	void Boot(const std::string& OptionsText, const std::string& ProfileText, const std::string& Start, uint32_t Seed) { // Start: "" as usual, or title, board, loud, look, roam, gray
		Dice = Seed | 1u; Opt = Options(); Opt.Read(OptionsText); bDamaged = bLost = false; if (!ProfileText.empty()) { if (!Owned.Read(ProfileText)) bDamaged = true; else if (!Owned.City.empty() && City.Load(Owned.City) < 0) Owned.City.clear(); } Clock.Set(Owned.Hour, Owned.Days);
		Style = EStart(Opt.Style); Idle(); if (Start == "loud") StartJob(EStart::Loud); else if (Start == "look") StartJob(EStart::Look); else if (Start == "roam") Roam(); else if (Start == "gray" || bOnlyGray) Gray(); else if (Start == "board") ToBoard(); else if (Start == "title" || (Opt.bSeen && Opt.bMotion)) ToTitle(); else { Screen = EScreen::Opening; Time = 0.f; Fade = 0.f; Keys.Drop(); }
	}
	void BootSafe(const std::string& OptionsText, const std::string& ProfileText, const std::string& Before, const std::string& Start, uint32_t Seed) { // as Boot, and when the profile is damaged with the copy before it
		Boot(OptionsText, ProfileText, Start, Seed); if (!bDamaged) return; Owned = Profile(); City.Forget(); Boot(OptionsText, Before, Start, Seed); const bool bGone = bDamaged || Before.empty(); bDamaged = true; bLost = bGone;
	}
	bool bOnlyGray = false;            // set before Boot on the map of the test room: there is no town around it, so every way leads back into the room
	bool bDamaged = false;             // the profile could not be read: the title says so
	bool bLost = false;                // and the copy before it could not be read either: he begins from nothing
	bool bSaveOptions = false, bSaveProfile = false; // the Unreal side writes Opt.Write() or Owned.Write() and clears the mark
	void KeepOptions() { bSaveOptions = true; } void Keep() { Owned.City = City.Save(Owned.Cash); Owned.Hour = Clock.Hour; Owned.Days = Clock.Days; bSaveProfile = true; }

	// ---- what a menu may do ----
	void ToTitle() { if (bOnlyGray) { Gray(); return; } Leave(); Screen = EScreen::Title; Idle(); if (!Opt.bSeen) { Opt.bSeen = true; KeepOptions(); } }
	void ToBoard() { if (bOnlyGray) { Gray(); return; } Leave(); Screen = EScreen::Board; }
	void StartJob(EStart How) {
		if (bOnlyGray) { Gray(); return; }
		Leave(); Style = How; Plan P; P.Seed = bSameNight ? Tonight : Roll() % 1000000u; Tonight = P.Seed; bSameNight = false; P.Level = Opt.Level; P.Gun = Owned.Owns(Opt.Gun) ? Opt.Gun : 1; P.Deploy = Opt.Kit; P.Bag = Opt.Bag; for (int T : Owned.Tricks) P.Tricks |= 1u << T; P.OpenFor = How == EStart::Loud ? 0.f : -1.f;
		Night = City.Night() + 1; Armour = Owned.Knows(1) ? 80.f : 60.f; constexpr float L[3] = {110.f, 150.f, 190.f}; DrillTime = L[std::clamp(Opt.Level, 0, 2)] * (Owned.Knows(4) ? .85f : 1.f) * ((City.Counters() >> 15) & 1 ? 1.3f : 1.f);
		World.Begin(P, City); if (How == EStart::Loud) { World.Place(2.2f, -3.1f, 0.f); View.Face(0.f); } else View.Face(1.2f); Enter(EScreen::Job);
	}
	void Roam() { if (bOnlyGray) { Gray(); return; } Leave(); Plan P; P.Seed = Roll() % 1000000u; P.Level = Opt.Level; P.Gun = Owned.Owns(Opt.Gun) ? Opt.Gun : 1; P.Deploy = 2; P.OpenFor = 0.f; World.Begin(P, City); const Road& D = World.Latest().Drive; World.Roam(true, D.HomeX + 3.f, D.HomeY, -1.57f); View.Face(1.57f); Enter(EScreen::Roam); }
	void Gray() { Leave(); Plan P; P.Seed = 7; P.Level = 1; P.Gun = 0; P.Deploy = 0; P.bGray = true; World.Begin(P, City); bGray = true; View.Face(World.Latest().Yaw); Enter(EScreen::Roam); Fade = 0.f; }
	void Pause(bool bOn = true) { if ((Screen != EScreen::Job && Screen != EScreen::Roam) || bPaused == bOn) return; bPaused = bOn; bLostPad = false; Keys.Drop(!bOn ? false : true); WheelFor = 0.f; WheelAt = -1; }
	void PadGone() { if (!Keys.bPad) return; Keys.bPad = false; if (Playing()) { Pause(); bLostPad = true; } } // the controller he plays with was unplugged or its battery is empty
	void PadBack() { bLostPad = false; if (Playing()) World.Own(EOwn::PadReady); }
	void Skip() { if (Screen == EScreen::Opening) ToTitle(); }
	bool BuyGun(int Gun) { if (Gun < 0 || Gun > 3) return false; if (!Owned.Owns(Gun)) { if (Owned.Cash < GunPrice[Gun]) return false; Owned.Cash -= GunPrice[Gun]; Owned.Guns.push_back(Gun); Keep(); } if (Gun > 0) { Opt.Gun = Gun; KeepOptions(); } return true; } // also chooses it. false: too little money
	bool BuyTrick(int Trick) { if (Trick < 0 || Trick > 7 || Owned.Knows(Trick)) return false; if (Owned.Cash < TrickPrice[Trick]) return false; Owned.Cash -= TrickPrice[Trick]; Owned.Tricks.push_back(Trick); Keep(); return true; }
	void ToggleGadget(int G) { const auto I = std::find(Opt.Bag.begin(), Opt.Bag.end(), G); if (I != Opt.Bag.end()) Opt.Bag.erase(I); else { Opt.Bag.push_back(G); if (Opt.Bag.size() > 2) Opt.Bag.erase(Opt.Bag.begin()); } KeepOptions(); }
	void Again() { if (!Tonight) return; bSameNight = true; StartJob(Style); } // "Try again": the same night, with everything where it was
	void Sleep(bool bToEvening) { Clock.Sleep(bToEvening); Fade = 1.f; Keep(); World.Own(EOwn::Slept, 0, Clock.Hour); } // in the hideout's bed
	bool Play(nr::EScene E) { if (!Playing() || !Film.Play(E, (Owned.Films >> int(E)) & 1u)) return false; Owned.Films |= 1u << int(E); View.Shake(0.f); World.Own(EOwn::SceneStarts, 0, float(int(E))); return true; } // a cinematic sequence. false: not now
	void LieLow() { City.Rest(2); Keep(); }
	void BeginAgain() { const int Most = Owned.Best; Owned = Profile(); Owned.Best = Most; City.Forget(); Keep(); } // forgets money, guns and what the city knows; the settings stay
	void Found(int What) { if (std::find(Owned.Finds.begin(), Owned.Finds.end(), What) == Owned.Finds.end()) { Owned.Finds.push_back(What); Keep(); } } // a secret of the shop, FINDS in words.js

	// ---- one picture ----
	void Frame(const Device& D, float Dt, bool bFocus = true) {
		Pace(Dt, bFocus); Dt = std::clamp(Dt, 0.f, 0.1f); Dt_ = WorldDt_ = 0.f; bPhoto_ = false; Extras_.clear(); const State& S = World.Shown(); const bool bCar = Screen == EScreen::Job || Screen == EScreen::Roam ? S.Driving() : false;
		Sighting Q; const nrt::Sight& E = View.Last().Eye; Q.X = E.X; Q.Y = E.Y; Q.Z = E.Z; Q.Yaw = View.Yaw; Q.Pitch = View.Pitch; Q.Fov = E.Up; Q.bAiming = S.Aiming > 0.f; Foes.clear(); if (Playing() && S.Masked > 0.f && S.Down <= 0.f) for (const Person& P : S.People) if (P.Police() && P.Health > 0.f && !Lies(P.Pose)) Foes.push_back({P.Key(), P.X, P.Y, P.Z + (P.Pose == nr::EPose::Crouch ? .8f : 1.25f)});
		Keys.Read(D, Opt, Dt, bCar, S.Slide, Q, &Foes, [this, &S](const Foe& F) { return World.Walls(S.X, S.Y, F.X, F.Y) == 0; });
		if (Playing() && !bFocus) { Pause(); return; } if (bPaused || Screen == EScreen::Board || Screen == EScreen::News) return; // the screen has the keys now
		Time += Dt; Dt_ = WorldDt_ = Dt; Fade = std::max(0.f, Fade - Dt * 1.8f);
		if (Screen == EScreen::Opening) { if (Keys.Any() || Time >= Rig::InsideEnds) { Skip(); return; } World.Hold(0, 0.f, 0.f); World.Advance(Dt); Rig::OpeningCrew(Time, Extras_); return; }
		if (Screen == EScreen::Title) { World.Hold(0, 0.f, 0.f); World.Advance(Dt); return; }
		if (Keys.Hit(EAct::Pause)) { Pause(); return; } if (Screen == EScreen::Roam && !bGray && Keys.Hit(EAct::Use)) { if (Near == ENear::Shop) { StartJob(EStart::Look); return; } if (Near == ENear::Home) { ToBoard(); return; } }
		Time_(Dt); if (Film.On()) { if (Watch(Dt)) return; }
		const bool bWanted = Control(Dt); const float Slow = Stop > 0.f ? .12f : 1.f; Stop = std::max(0.f, Stop - Dt); WorldDt_ = Dt * Slow; const int Steps_ = World.Advance(Dt, Slow); Loading(Steps_); Hear(bWanted); View.See(World, Opt, Keys, Dt * (Slow < 1.f ? .5f : 1.f)); if (View.Last().bSwitch && Time > .2f && View.Last().Mode == EEye::Foot) Fade = std::max(Fade, .6f); Look();
		const State& L = World.Latest(); if (L.Stage >= 4.f && Screen == EScreen::Job) { Over += Dt; if (Over > (L.Stage == 4.f ? 1.6f : 2.6f)) Finish(); } // a moment to see how it ended
	}
	bool Rolling() const { return Film.On(); } // a cinematic sequence is on: no hands, no marks, no goal, only its words and the key to skip
	Moment Now() const { return {World.Shown(), World, World.Events(), Seen_(), Opt, *this, Dt_, WorldDt_, !Living(), Extras_, bPhoto_}; }
	void Seen() { World.Clear(); } // after every part has seen it

private:
	uint32_t Dice = 1; bool bPushed = false, bLoad = false; float SlowFor = 0.f, FastFor = 0.f, Smooth_ = 1.f / 60.f; int Reliefs = 0; float WheelFor = 0.f, DialIn = 0.f, Stop = 0.f, Over = 0.f, Dt_ = 0.f, WorldDt_ = 0.f, Best = -1.f; int DialX = 0, Kills = 0; bool bPhoto_ = false; std::vector<Person> Extras_; std::vector<Foe> Foes; mutable Sees Stage_;
	uint32_t Roll() { Dice ^= Dice << 13; Dice ^= Dice >> 17; Dice ^= Dice << 5; return Dice; }
	static bool Lies(nr::EPose P) { return P == nr::EPose::Downed || P == nr::EPose::Dead || P == nr::EPose::Tied; }
	const Sees& Seen_() const { if (Film.On() && Playing()) return Screened(); if (Screen == EScreen::Opening || Screen == EScreen::Title) { Stage_ = Sees(); Stage_.bHands = false; Stage_.Eye = Screen == EScreen::Title ? Rig::TitleEye(Time, Opt.bMotion) : Rig::OpeningEye(Time); return Stage_; } if (Screen == EScreen::Board) { Stage_ = Sees(); Stage_.bHands = false; Stage_.Eye = Rig::PhotoEye(); return Stage_; } return View.Last(); }
	void Time_(float Dt) { // the clock of the city, and what everybody reads of it. It stands in a job, in a hunt and in a cinematic sequence
		if (Rehearse > 0 && !Film.On() && (RehearseIn -= Dt) <= 0.f) { RehearseIn = 4.f; Owned.Films &= ~(1u << (Rehearse & 31)); Play(nr::EScene(Rehearse)); }
		const nr::DayShow Was = Day; Clock.Step(Dt, !bClockRuns || Screen != EScreen::Roam || bGray || Film.On() || World.Latest().Drive.Heat > 0.f); Day = Clock.Show(); if (Day.Part != Was.Part) World.Own(EOwn::DayPart, 0, Day.Part); if (Day.Open != Was.Open) World.Own(EOwn::StoreOpens, int(nr::EStore::Moreau), Day.Open);
	}
	bool Watch(float Dt) { // one picture of a cinematic sequence. The world goes on, he stands still; whoever shoots at him ends it. False: it is over, he plays on
		const nr::EScene E = Film.Now; bool bDanger = false; for (const Event& Q : World.Events()) bDanger |= Q.Is(nr::EJobCue::HitMe) || Q.Is(nr::EJobCue::NearMiss); Film.Step(Dt, Keys.Is(EAct::Use), bDanger); Scene = Film.Show(); if (!Film.On()) { Scene = {}; World.Own(EOwn::SceneEnds, 0, float(int(E))); return false; }
		World.Wheel({}); World.Look(View.Yaw, View.Pitch); World.Hold(0, 0.f, 0.f); World.Advance(Dt); Hear(false); View.See(World, Opt, Keys, Dt); return true;
	}
	nr::Pt MarkAt(nr::EMark M, float& Yaw, float& Z) const { // where a mark of NRScenes.h is now
		const State& S = World.Shown(); Z = S.Floor; Yaw = View.Yaw; const auto Of = [&](const CarPic& C) { Yaw = C.Yaw; Z = C.Front; return nr::Pt{C.X, C.Y}; }; const CarPic* Next = nullptr; float Least = 1e9f;
		if (M == nr::EMark::Shop) { Yaw = 3.1416f; Z = 0.f; return nr::jobmap::FrontDoor; } if (M == nr::EMark::Safe && World.Rules()) { Yaw = 3.1416f; Z = 0.f; return {nr::pawnshop::SafeStand.X - .05f, nr::pawnshop::SafeStand.Y + .65f}; } if (M == nr::EMark::Garage) { Yaw = nr::YawOf(World.Streets()->HideoutFace); Z = 0.f; return World.Streets()->Hideout; }
		if (M != nr::EMark::Me) { if (M == nr::EMark::Car && S.Car()) return Of(*S.Car()); for (const CarPic& C : S.Cars) if (M == nr::EMark::Squad ? C.Model == nr::EAuto::Squad : C.Model == nr::EAuto::Getaway) if (const float D = std::hypot(C.X - S.X, C.Y - S.Y); D < Least) { Least = D; Next = &C; } if (Next) return Of(*Next); } return {S.X, S.Y};
	}
	const Sees& Screened() const { // the eye of the shot, blended from his own and back to it
		Stage_ = View.Last(); Stage_.bHands = false; Stage_.bScoped = false; Stage_.bCabin = false; const nr::SceneShow Q = Film.Show(); const nr::FilmShot& H = nr::ScenePlans[size_t(Q.Id)].Shots[size_t(Q.Shot)]; const auto Put = [&](const nr::SceneMark& K, float* P) { float Yaw = 0.f, Z = 0.f; const nr::Pt A = MarkAt(K.What, Yaw, Z), F = nr::Heading(Yaw); P[0] = A.X + F.X * K.Ahead + F.Y * K.Right; P[1] = A.Y + F.Y * K.Ahead - F.X * K.Right; P[2] = Z + K.Up; };
		float A[3], B[3], C[3]; Put(H.From, A); Put(H.FromEnd, B); Put(H.To, C); const float K = Soft(Q.Along); nrt::Sight E = Rig::At(A[0] + (B[0] - A[0]) * K, A[1] + (B[1] - A[1]) * K, A[2] + (B[2] - A[2]) * K, C[0], C[1], C[2], H.Fov); Stage_.Eye = E; if (Camera) Camera({World.Shown(), World, World.Events(), Stage_, Opt, *this, Dt_, WorldDt_, false, Extras_, false}, E);
		const nrt::Sight& O = View.Last().Eye; const float W = Q.Blend; E.X = O.X + (E.X - O.X) * W; E.Y = O.Y + (E.Y - O.Y) * W; E.Z = O.Z + (E.Z - O.Z) * W; E.Yaw = O.Yaw + nr::Turned(E.Yaw - O.Yaw) * W; E.Pitch = O.Pitch + (E.Pitch - O.Pitch) * W; E.Roll = O.Roll + (E.Roll - O.Roll) * W; E.Up = O.Up + (E.Up - O.Up) * W; Stage_.Eye = E; return Stage_;
	}
	void Idle() { Plan P; P.Seed = 7; P.Level = 1; P.Gun = 2; P.Deploy = 0; P.OpenFor = 0.f; World.Begin(P, City); World.Roam(true, 60.f, -2.2f, 0.f); World.Clear(); World.Own(EOwn::Begin); bGray = false; } // the living street behind the title
	void Leave() { bPaused = bGray = bLostPad = bPushed = bLoad = false; Keys.Drop(); WheelFor = DialIn = Stop = Over = 0.f; WheelAt = -1; DialX = Kills = 0; Best = -1.f; Near = ENear::None; HomeAt = nullptr; Time = 0.f; Fade = 0.f; Film = {}; Scene = {}; Day = Clock.Show(); }
	void Enter(EScreen To) { Screen = To; Fade = 1.f; View.Reset(); View.See(World, Opt, Keys, 0.f); }
	void Finish() {
		nr::Job& J = *World.Rules(); Paper = News(); Paper.R = J.Result; Paper.R.Stage = J.Stage; Paper.bPaid = J.Stage == nr::EJobStage::Paid; Paper.Night = Night; Paper.Seen = City.Finish(J); if (Paper.bPaid) { Owned.Cash += J.Result.Share; Owned.Best = std::max(Owned.Best, J.Result.Share); } ++Owned.Jobs; if (J.Result.bPage) Owned.bPage = true; Keep(); Leave(); Screen = EScreen::News;
	}
	bool Control(float Dt) { // what the player wants of the rules. True: he wants a gadget
		const State& S = World.Latest(); if (S.Driving()) { nr::Controls W; W.Throttle = Keys.Gas - Keys.Brake; W.Steer = -Keys.Steer; W.bHand = Keys.Is(EAct::Handbrake); World.Wheel(W); if (Keys.Hit(EAct::Horn)) World.Horn(); if (Keys.Hit(EAct::View)) { Opt.bSeat = !Opt.bSeat; KeepOptions(); } View.Turn(Keys.Left, Keys.Up, S); World.Hold(Keys.Is(EAct::Leave) ? uint32_t(nr::BtnUse) : 0u, 0.f, 0.f); if (Keys.Hit(EAct::Leave)) World.Press(nr::BtnUse); return false; }
		World.Wheel({}); if (S.Dial > 0.f) { Dialling(Dt); World.Look(View.Yaw, View.Pitch); World.Hold(0, 0.f, 0.f); Waiting(S); return false; }
		float L = Keys.Left, U = Keys.Up; if (WheelOpen()) { if (Keys.bPad) { WheelX = Keys.RawX; WheelY = -Keys.RawY; } else { WheelX = std::clamp(WheelX - L * 3.f, -1.f, 1.f); WheelY = std::clamp(WheelY - U * 3.f, -1.f, 1.f); } L = U = 0.f; }
		View.Turn(L, U, S); World.Look(View.Yaw, View.Pitch); const uint32_t No = WheelOpen() ? uint32_t(nr::BtnFire | nr::BtnAim) : 0u; World.Hold(Keys.Buttons() & ~No, Keys.Right, Keys.Forward); World.Press(Keys.Taps() & ~No); const bool bUp = S.Masked > 0.f && S.Down <= 0.f; if (Keys.Hit(EAct::Swap) && bUp) World.SwitchGun(1 - int(S.Slot));
		if (Keys.Is(EAct::Order) || Keys.Hit(EAct::Order)) { if (WheelFor <= 0.f) WheelX = WheelY = 0.f; WheelFor += std::max(Dt, .001f); } else if (WheelFor > 0.f) { if (WheelOpen()) { if (WheelAt >= 0) Order(int(WheelOrders[WheelAt])); } else Order(-1); WheelFor = 0.f; WheelAt = -1; }
		if (WheelOpen()) WheelAt = std::hypot(WheelX, WheelY) > .35f ? int(std::lround((std::atan2(WheelY, WheelX) + 1.571f + 6.283f) / 6.283f * 5.f)) % 5 : -1; Waiting(S); return Keys.Hit(EAct::Gadget) && bUp && S.Tools > 0.f;
	}
	void Dialling(float Dt) { // left and right turn the wheel click by click, first slowly
		const int X = std::fabs(Keys.Right) > .35f ? (Keys.Right > 0.f ? 1 : -1) : 0; DialIn -= Dt; if (X && DialIn <= 0.f) { DialIn = DialX == X ? (Keys.Is(EAct::Sprint) ? .26f : .105f) : .22f; DialX = X; World.Dial(X); } if (!X) { DialX = 0; DialIn = 0.f; } if (Keys.Turned) World.Dial(Keys.Turned > 0 ? 1 : -1); if (Keys.Hit(EAct::Use)) World.Handle(); if (Keys.Forward < -.6f || Keys.Hit(EAct::Crouch) || Keys.Hit(EAct::Melee)) World.LeaveDial();
	}
	void Waiting(const State& S) { // a press that cannot be done now is answered, not swallowed
		const bool bPush = std::hypot(Keys.Right, Keys.Forward) > .4f, bStep = bPush && !bPushed; bPushed = bPush; if (bStep && S.BusyKind > 0.f && S.Masked > 0.f && S.Down <= 0.f && S.Taken <= 0.f && S.Stun <= 0.f && S.Dial <= 0.f && S.Stage <= 3.f) World.Own(EOwn::Wait, 0, 0.f);
		bLoad |= Keys.Hit(EAct::Reload) && S.Masked > 0.f && S.Down <= 0.f && S.Taken <= 0.f && S.InCar <= 0.f && S.Dial <= 0.f && S.BusyKind <= 0.f && S.Stun <= 0.f && S.Switch <= 0.f && S.Climb <= 0.f && S.Stage <= 3.f; if (Keys.Hit(EAct::Crouch) && S.Climb > 0.f && S.Masked > 0.f && S.Down <= 0.f && S.BusyKind <= 0.f) World.Own(EOwn::Wait, 0, 0.f);
		using enum EAct; const bool bGun = Keys.Hit(Fire) || Keys.Hit(Aim) || Keys.Hit(Reload), bOther = Keys.Hit(Swap) || Keys.Hit(Melee) || Keys.Hit(Bag) || Keys.Hit(Kit); if ((!bGun && !bOther && !Keys.Hit(Shout)) || S.InCar > 0.f || S.Down > 0.f || S.Taken > 0.f || S.Stage > 3.f) return;
		if (S.Dial > 0.f) { if (!Keys.Hit(Melee)) World.Own(EOwn::Wait, 0, 2.f); } else if (S.Masked <= 0.f) { if ((bGun || bOther) && S.Mask <= 0.f) World.Own(EOwn::Wait, 0, 1.f); } else if (S.BusyKind > 0.f || S.Stun > 0.f ? bGun || bOther : S.Switch > 0.f || S.Climb > 0.f ? bGun || Keys.Hit(Melee) : S.ReloadLeft > 0.f && (Keys.Hit(Fire) || Keys.Hit(Aim))) World.Own(EOwn::Wait, 0, 0.f);
	}
	void Loading(int StepsRun) { // a reload that does not begin, because the gun is full or nothing is left, is answered too. The rules hear the key in their next step
		if (!bLoad || StepsRun <= 0) return; bLoad = false; for (const Event& E : World.Events()) if (E.Is(nr::EJobCue::Reload)) return; World.Own(EOwn::Wait, 0, 0.f);
	}
	void Pace(float Dt, bool bFocus) { // under 27 pictures a second for four seconds of play: some relief. Given back after 20 good seconds, but not a third time
		if (!Playing() || !bFocus || Dt > .5f || Time < 5.f) { SlowFor = FastFor = 0.f; return; } Smooth_ += (Dt - Smooth_) * Ease(2.f, Dt); SlowFor = Smooth_ > 1.f / 27.f ? SlowFor + Dt : 0.f; FastFor = Smooth_ < 1.f / 50.f ? FastFor + Dt : 0.f;
		if (!bRelief && SlowFor > 4.f) { bRelief = true; ++Reliefs; FastFor = 0.f; } else if (bRelief && FastFor > 20.f && Reliefs < 2) { bRelief = false; SlowFor = 0.f; }
	}
	void Order(int K) { // below 0: what fits the place he looks at
		const State& S = World.Latest(); if (S.Masked <= 0.f) return; const nrt::Sight& E = View.Last().Eye; const nr::Pt F = nr::Heading(View.Yaw); const float C = std::cos(View.Pitch), Sin = std::sin(View.Pitch); constexpr float Far = 45.f; float To = Far; bool bHit = false, bFloor = false;
		if (Sin < -.01f) { const float T = (E.Z - S.Floor) / -Sin; if (T < To) { To = T; bHit = bFloor = true; } } const float K1 = World.Free({E.X, E.Y}, E.Z, {E.X + F.X * C * To, E.Y + F.Y * C * To}, E.Z + Sin * To); if (K1 < .999f) { To *= K1; bHit = true; bFloor = false; }
		float X = S.X + F.X * 3.f, Y = S.Y + F.Y * 3.f; if (bHit) { const float B = std::max(0.f, To * C - (bFloor ? 0.f : .5f)); X = E.X + F.X * B; Y = E.Y + F.Y * B; }
		if (K < 0) { bool bMate = false, bBag = false; for (const Person& P : S.People) { if (!P.Crew()) continue; const float DX = P.X - S.X, DY = P.Y - S.Y, D = std::hypot(DX, DY); bMate |= D < 14.f && D > .01f && std::fabs(nr::Turned(std::atan2(-DX, DY) - View.Yaw)) < .5f / D + .04f; } for (const Thing& T : S.Things) bBag |= T.Kind == nr::EThing::Bag && std::hypot(T.X - X, T.Y - Y) < 1.7f;
			K = int(bBag ? nr::EOrder::TakeBag : S.CarState >= 1.f && std::hypot(S.CarX - X, S.CarY - Y) < 4.f ? nr::EOrder::Car : bMate || std::hypot(X - S.X, Y - S.Y) < 1.6f || View.Pitch > .5f ? nr::EOrder::Follow : nr::EOrder::Hold); }
		World.Order(nr::EOrder(K), X, Y);
	}
	void Hear(bool bWanted) {
		const State& S = World.Shown(); bool bTool = false; const size_t N = World.Events().size(); for (size_t I = 0; I < N; ++I) { const Event E = World.Events()[I]; View.Hear(E, S);
			if (E.Is(EOwn::MyKill)) { if (!Opt.bMotion) Stop = .045f; ++Kills; if (Time > 2.f) Photo(1.f + float(Kills) * .1f); } if (E.Is(nr::EJobCue::GoesLoud)) Photo(2.f); if (E.Is(nr::EJobCue::GadgetPlaced) || E.Is(nr::EJobCue::GadgetFired)) bTool = true; if (E.Is(EOwn::LetGo)) { View.Face(S.Yaw); Fade = 1.f; }
			if (E.Is(nr::EDriveCue::ScoreDone)) { Owned.Cash += int(std::lround(E.Value)); Keep(); } } // small jobs in the street pay at once
		if (bWanted && !bTool) World.Own(EOwn::NoTool, 0, S.Inside() ? 1.f : 0.f);
	}
	void Photo(float Worth) { if (Worth > Best) { Best = Worth; bPhoto_ = true; } }
	void Look() { // what the free walk offers here
		const State& S = World.Latest(); Near = ENear::None; const nr::World::Place* H = !bGray && !S.Driving() && World.Town() ? HomeNear(*World.Town(), S.X, S.Y, S.Yaw) : nullptr; if (H != HomeAt) { HomeAt = H; World.Own(EOwn::HomePlace, 0, H ? float(H - World.Town()->Places().data()) : -1.f, S.X, S.Y); }
		if (Screen != EScreen::Roam || bGray || S.Driving() || S.Drive.Near >= 0.f) return; if (std::hypot(S.X - 2.2f, S.Y + 1.4f) < 3.f) Near = ENear::Shop; else if (H && !std::strcmp(H->Id, "home_table")) Near = ENear::Home; // a job is planned at the table, not anywhere in the garage
	}
};

} // namespace nrg
