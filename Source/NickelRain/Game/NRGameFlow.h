// The whole game in Unreal, the part without Unreal in it: the screens, how a night begins and ends, orders, the dial, buying, and what is saved.
// A copy of Web/src/main.js and of the first part of Web/src/job.js. One call for each picture:
//
//   Flow G;  G.Boot(options text, profile text, "", seed);  each picture:  G.Frame(Device, Dt, bFocus);  show G.Now();  G.Seen();
//
// The menus themselves are drawn by the screen (NRScreen). It reads Keys.Pick and calls the functions under "what a menu may do".
#pragma once
#include "Game/NRGameShop.h"
#include "Game/NRGameView.h"
#include <functional>

namespace nrg {

enum class EScreen : uint8_t { Opening, Title, Board, Job, Roam, News, After }; // After: the page that counts a job, EDesk::After. Then comes News
enum class EStart : uint8_t { Loud, Look, Visit }; // Options::Style, and Visit: by day, as a customer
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
	nr::CityClock Clock; bool bClockRuns = true; // the clock of the city: a day in 24 minutes of the free walk. It stands in a job, in a hunt, in a sequence and in every menu
	nr::FilmPlayer Film; nr::DayShow Day; nr::SceneShow Scene; // Day and Scene: of this picture, for everybody who draws
	PurseShow Purse; DeskShow Desk; Shop Store{Opt, Owned, Purse, Desk}; // phase 4, step 2: money and name for the screen, the open page, and whoever sells and fits
	std::function<void(const Moment&, nrt::Sight&)> Camera; // a cinematic sequence has its eye from NRScenes.h. Whoever draws it may move, tilt or widen it here, never replace the length
	nr::FilmQueue Wish;                // what has happened and waits for a quiet moment to be shown
	int Rehearse = 0; float RehearseIn = 2.f; // -nrscene=: this nr::EScene plays again and again
	uint32_t Tonight = 0; bool bSameNight = false; std::set<nr::ECounter> ThatReady; // the seed of the last job, and whether this one is the same night again

	EScreen Screen = EScreen::Opening; bool bPaused = false, bGray = false; // bGray: the test room, it runs as Roam
	float Time = 0.f;                  // seconds on this screen, or since the job began
	float Fade = 1.f;                  // 1 black, 0 clear
	float ShutTill = 0.f, BedTo = 0.f; // ShutTill: the hour from which it goes, -1: not while the police look for him. BedTo: the hour at which he would wake up
	EStart Style = EStart::Loud; int Night = 1; float DrillTime = 180.f, Armour = 60.f; // of this job, for the screen
	News Paper;                        // valid on the screen News
	ENear Near = ENear::None; const nr::World::Place* HomeAt = nullptr; int WheelAt = -1; float WheelX = 0.f, WheelY = 0.f; bool WheelOpen() const { return WheelFor > 0.28f; } // WheelAt: slice of WheelOrders, -1 none. HomeAt: the place of the garage in reach, for phase 4; EOwn::HomePlace tells when it changes
	bool Playing() const { return (Screen == EScreen::Job || Screen == EScreen::Roam) && !bPaused; } bool Menu() const { return bPaused || Screen == EScreen::Title || Screen == EScreen::Board || Screen == EScreen::News || Screen == EScreen::After || Desk.Still(); }
	bool bLostPad = false;             // the controller went away in the middle of the game: the pause page says so
	bool bRelief = false;              // the pictures come too slowly: fewer people, cars and shadows until it is better. See Pace
	bool Living() const { return !bPaused && Screen != EScreen::Board && Screen != EScreen::News && Screen != EScreen::After; } // the world behind the picture moves
	float OverFor() const { return Over; } bool Visiting() const { return Screen == EScreen::Job && World.Outside(); } bool Sleeping() const { return Bed_ >= 0.f; } // Visiting: in the shop by day, as a customer

	// ---- start and save. The text goes to and comes from the save files; Unreal only carries it ----
	void Boot(const std::string& OptionsText, const std::string& ProfileText, const std::string& Start, uint32_t Seed) { // Start: "" as usual, or title, board, loud, look, roam, gray
		Store.Shut(); Dice = Seed | 1u; Opt = Options(); Opt.Read(OptionsText); bDamaged = bLost = false; if (!ProfileText.empty()) { if (!Owned.Read(ProfileText)) bDamaged = true; else if (!Owned.City.empty() && City.Load(Owned.City) < 0) Owned.City.clear(); } Clock.Set(Owned.Hour, Owned.Days);
		Style = EStart(Opt.Style); Idle(); if (Start == "loud") StartJob(EStart::Loud); else if (Start == "look") StartJob(EStart::Look); else if (Start == "roam") Roam(); else if (Start == "gray" || bOnlyGray) Gray(); else if (Start == "board") ToBoard(); else if (Start == "title" || (Opt.bSeen && Opt.bMotion)) ToTitle(); else { Screen = EScreen::Opening; Time = 0.f; Fade = 0.f; Keys.Drop(); }
	}
	void BootSafe(const std::string& OptionsText, const std::string& ProfileText, const std::string& Before, const std::string& Start, uint32_t Seed) { // as Boot, and when the profile is damaged with the copy before it
		Boot(OptionsText, ProfileText, Start, Seed); if (!bDamaged) return; Owned = Profile(); City.Forget(); Boot(OptionsText, Before, Start, Seed); const bool bGone = bDamaged || Before.empty(); bDamaged = true; bLost = bGone;
	}
	bool bOnlyGray = false;            // set before Boot on the map of the test room: there is no town around it, so every way leads back into the room
	bool bDamaged = false;             // the profile could not be read: the title says so
	bool bLost = false;                // and the copy before it could not be read either: he begins from nothing
	bool bSaveOptions = false, bSaveProfile = false; // the Unreal side writes Opt.Write() or Owned.Write() and clears the mark
	void KeepOptions() { bSaveOptions = true; } void Keep() { Owned.Count(); Owned.City = City.Save(Owned.Cash); Owned.Hour = Clock.Hour; Owned.Days = Clock.Days; bSaveProfile = true; }

	// ---- what a menu may do ----
	uint32_t Coming() { while (!Owned.Coming) Owned.Coming = Roll() % 1000000u; return Owned.Coming; } // the seed of the coming night. Who comes by day, and who plans at the table, sees the shop of this very night
	void ToTitle() { if (bOnlyGray) { Gray(); return; } Leave(); Screen = EScreen::Title; Idle(); if (!Opt.bSeen) { Opt.bSeen = true; KeepOptions(); } }
	void ToBoard() { if (bOnlyGray) { Gray(); return; } Leave(); Screen = EScreen::Board; }
	Plan Take(uint32_t Seed) const { Plan P; P.Seed = Seed; P.Level = Opt.Level; P.bHis = true; P.His = Owned; P.Gun = Store.First(); P.Gun2 = Store.Second(); P.From = nr::RankOpen(nr::EOpen::StartPlaces, Owned.Rank()) ? Opt.From : 0; P.Deploy = Opt.Kit; P.Bag = Opt.Bag; if (P.Bag.size() > Store.Gadgets()) P.Bag.resize(Store.Gadgets()); return P; } // everything he takes along
	void StartJob(EStart How, bool bHere = false) { // bHere: he stands in front of the shop at night. From a menu a job is planned: by day it begins at eight this evening, and who wants to look first comes just before the shop shuts
		if (bOnlyGray) { Gray(); return; } if (How == EStart::Visit) How = EStart::Look;
		const float X = World.Latest().X, Y = World.Latest().Y, Yaw = View.Yaw; if (bSameNight) Clock.Set(ThatHour, ThatDay); else { ThatOpen = Clock.Begin(How == EStart::Look, bHere); ThatHour = Clock.Hour; ThatDay = Clock.Days; Tonight = Coming(); Owned.Coming = 0; ThatReady = City.Prepared(); }
		Leave(); Style = How; Plan P = Take(Tonight); if (bHere) P.From = 0; P.bReady = true; P.Ready = ThatReady; bSameNight = false; P.bLoud = How == EStart::Loud; P.OpenFor = P.bLoud ? 0.f : ThatOpen;
		Night = City.Night() + 1; World.Begin(P, City); Armour = World.Rules()->T.Armour; Streets_(false); DrillTime = World.Rules()->Bit.Seconds;
		if (How == EStart::Loud) { const nr::Hero& M = World.Rules()->Me; World.Place(M.At.X, M.At.Y, M.Yaw); View.Face(M.Yaw); } else if (P.From > 0 && !bHere) { const nr::Hero& M = World.Rules()->Me; View.Face(M.Yaw); } else if (bHere) { World.Place(X, Y, Yaw); View.Face(Yaw); } else View.Face(1.2f); Enter(EScreen::Job);
	}
	void Visit() { // through the front door by day, two steps in, so that others can pass. The rules know the hour he has: they show him out at eight. He leaves on foot, and the street is as he left it
		if (Screen != EScreen::Roam || bGray || !Clock.Visits()) return; Plan P = Take(Coming()); P.bVisit = true; P.OpenFor = Clock.Until(nr::StoreHours[0].Shut); Leave(); Style = EStart::Visit; Night = City.Night() + 1; bAlarm = false; World.Visit(P, City); World.Place(1.8f, 1.8f, 0.f); View.Face(0.f); Weather(true); Enter(EScreen::Job); Keep();
	}
	void Roam() { if (bOnlyGray) { Gray(); return; } Leave(); Plan P = Take(Roll() % 1000000u); P.Bag.clear(); P.From = 0; P.Deploy = 2; P.OpenFor = 0.f; World.Begin(P, City); Armour = World.Rules()->T.Armour; Knows_(); Streets_(true); const Road& D = World.Latest().Drive; World.Roam(true, D.HomeX + 3.f, D.HomeY, -1.57f); View.Face(1.57f); Weather(true); Enter(EScreen::Roam); }
	void Gray() { Leave(); Plan P; P.Seed = 7; P.Level = 1; P.Gun = 0; P.Deploy = 0; P.bGray = true; World.Begin(P, City); bGray = true; View.Face(World.Latest().Yaw); Enter(EScreen::Roam); Fade = 0.f; }
	void Pause(bool bOn = true) { if ((Screen != EScreen::Job && Screen != EScreen::Roam) || bPaused == bOn) return; bPaused = bOn; bLostPad = false; Keys.Drop(!bOn ? false : true); if (bOn && Screen == EScreen::Roam && !bGray) Keep(); /* the hour, before he quits */ WheelFor = 0.f; WheelAt = -1; }
	void PadGone() { if (!Keys.bPad) return; Keys.bPad = false; if (Playing()) { Pause(); bLostPad = true; } } // the controller he plays with was unplugged or its battery is empty
	void PadBack() { bLostPad = false; if (Playing()) World.Own(EOwn::PadReady); }
	void Skip() { if (Screen == EScreen::Opening) ToTitle(); }
	bool BuyGun(int Gun) { return Kept(Store.BuyGun(Gun)); } bool BuyTrick(int Trick) { return Kept(Store.BuyTrick(Trick)); } void ToggleGadget(int G) { Store.ToggleGadget(G); Kept(true); } // NRGameShop.h
	// The open page, for the mouse: point at a row, take it, leaf on, leave. Keys and controller come here by themselves. Every one may end with another screen
	void DeskPoint(int Row) { Store.Point(Row); } void DeskPick(int Row) { Store.Pick(Row); Did(); } void DeskTurn(int By) { Store.Turn(By); Did(); } void DeskShut() { if (Screen == EScreen::After) { ToPaper(); return; } if (World.InLane()) World.ShutLane(); const bool b = Desk.Open(); Store.Shut(); Kept(true); if (b) Keys.Drop(); }
	void DeskOpen(EDesk Kind, int Who = 0) { // from the use key, or for a test
		if (!Playing() || Screen != EScreen::Roam || bGray || Desk.Open()) return; Store.Clock = &Clock; Store.Coming = Coming(); Store.bBare = false; Store.Open(Kind, Who); if (Kind == EDesk::Range) { World.OpenLane(Store.LaneGun, Store.LaneFit()); View.Face(World.Latest().Yaw); Hits = 0; } Kept(true); Keys.Drop(); WheelFor = 0.f; WheelAt = -1;
	}
	void ToPaper() { if (Screen != EScreen::After) return; Store.Shut(); Kept(true); Keys.Drop(); Screen = EScreen::News; Time = 0.f; } // the newspaper comes in the morning
	struct Says { std::string Do, Note; bool bKey = false; }; // Do: what the use key does here. Note: a sign below it. bKey: the key does something
	Says NearSays() const { // the words for what stands before him, also for doors and for what is shut. Empty: nothing is there
		const auto Hour = [](float H) { const int A = int(H) % 24; return std::to_string(A % 12 ? A % 12 : 12) + (A < 12 ? " in the morning" : A < 18 ? " in the afternoon" : " in the evening"); }; const HomeSays* W = HomeAt ? HomeWords(HomeAt->Id) : nullptr;
		switch (Near) { case ENear::None: return {}; case ENear::Shop: return {"Rob Moreau's", "Shut for the night", true}; case ENear::Store: return {"Go in and look around", "Moreau's is open", true}; case ENear::Bed: return {"Sleep until " + Hour(BedTo), "Saves the game", true}; case ENear::Shut: return ShutTill < 0.f ? Says{"Not while the police look for you", "", false} : Says{"Comes back at " + Hour(ShutTill), "Shut", false};
			case ENear::Hardware: return {"Look at the tools", "Hardware shop", true}; case ENear::GunSeller: return {"Talk to the gun seller", "He takes dirty money only", true}; case ENear::Scrapyard: return {"See what they have", "Scrapyard", true}; case ENear::Wash: return {"Look after your car wash", "It is yours", true}; case ENear::Door: return {"", W ? W->Where : "", false}; default: return W ? Says{W->Prompt, W->Where, true} : Says{}; }
	}
	bool CanAgain() const { return Tonight != 0; } void Again() { if (!Tonight) return; bSameNight = true; StartJob(Style); } // "Try again": the same night, with everything where it was. CanAgain says whether there is one
	void Sleep(bool bToEvening) { if (!bToEvening) NightOver(); Clock.Sleep(bToEvening); Fade = 1.f; if (nr::Job* J = World.Rules(); J && Screen == EScreen::Roam) { J->Me.Health = J->T.Health; Weather(true); Streets_(true); } Tell(Clock.Show()); Keep(); World.Own(EOwn::Slept, 0, Clock.Hour); } // in the hideout's bed. He wakes up rested
	bool Play(nr::EScene E, bool bAlways = false) { // a cinematic sequence. false: not now, not wanted, or no place for the eye. bAlways: whatever the settings say, and with any car that is there when the right one is not
		if (!Playing() || Film.On() || (E == nr::EScene::LastDoor && Screen != EScreen::Job && !bAlways) /* his own sedan stands at home now */ || E == nr::EScene::None || E >= nr::EScene::Count || (bGray && E != nr::EScene::MasksOn)) return false; const bool bOld = (Owned.Films >> int(E)) & 1u; if (!bAlways && (Opt.Films == 0 || (Opt.Films == 1 && bOld))) return false;
		bAny = bAlways; if (!Film.Play(E, bOld, Fit(E))) return false; Owned.Films |= 1u << int(E); World.Film(true); View.Shake(0.f); Scene = Film.Show(); World.Own(EOwn::SceneStarts, 0, float(int(E))); return true;
	}
	void LieLow() { City.Rest(1); NightOver(); Clock.Set(Clock.Hour, Clock.Days + 2); Keep(); }
	void BeginAgain() { const int Most = Owned.Best; Owned = Profile(); Owned.Best = Most; Store.Last = {}; bSameNight = false; City.Forget(); Clock.Set(Owned.Hour, Owned.Days); Keep(); } // forgets money, guns and what the city knows; the settings stay
	void Found(int What) { if (std::find(Owned.Finds.begin(), Owned.Finds.end(), What) == Owned.Finds.end()) { Owned.Finds.push_back(What); Keep(); } } // a secret of the shop, FINDS in words.js

	// ---- one picture ----
	void Frame(const Device& D, float Dt, bool bFocus = true) {
		Purse = Store.Show(); Pace(Dt, bFocus); Dt = std::clamp(Dt, 0.f, 0.1f); Dt_ = WorldDt_ = 0.f; bPhoto_ = false; Extras_.clear(); const State& S = World.Shown(); const bool bCar = Screen == EScreen::Job || Screen == EScreen::Roam ? S.Driving() : false;
		Sighting Q; const nrt::Sight& E = View.Last().Eye; Q.X = E.X; Q.Y = E.Y; Q.Z = E.Z; Q.Yaw = View.Yaw; Q.Pitch = View.Pitch; Q.Fov = E.Up; Q.bAiming = S.Aiming > 0.f; Foes.clear(); if (Playing() && S.Masked > 0.f && S.Down <= 0.f) for (const Person& P : S.People) if (P.Police() && P.Health > 0.f && !Lies(P.Pose)) Foes.push_back({P.Key(), P.X, P.Y, P.Z + (P.Pose == nr::EPose::Crouch ? .8f : 1.25f)});
		Keys.Read(D, Opt, Dt, bCar, S.Slide, Q, &Foes, [this, &S](const Foe& F) { return World.Walls(S.X, S.Y, F.X, F.Y) == 0; });
		if (Playing() && !bFocus) { Pause(); return; } if (bPaused || Screen == EScreen::Board || Screen == EScreen::News) return; // the screen has the keys now
		if (Screen == EScreen::After) { Time += Dt; Dt_ = Dt; Fade = 0.f; AtDesk(Dt); return; }
		Time += Dt; Dt_ = WorldDt_ = Dt; Fade = std::max(0.f, Fade - Dt * 1.8f);
		if (Screen == EScreen::Opening) { if (Keys.Any() || Time >= Rig::InsideEnds) { Skip(); return; } World.Hold(0, 0.f, 0.f); World.Advance(Dt); Rig::OpeningCrew(Time, Extras_); return; }
		if (Screen == EScreen::Title) { World.Hold(0, 0.f, 0.f); World.Advance(Dt); return; }
		if (Desk.Still()) { Counter(Dt); return; } if (Desk.Open() && InLane(Dt)) return;
		if (Keys.Hit(EAct::Pause)) { Pause(); return; } if (Screen == EScreen::Roam && !bGray && !Film.On() && Bed_ < 0.f && !Desk.Open() && Keys.Hit(EAct::Use)) { if (Near == ENear::Shop) { StartJob(EStart::Look, true); return; } if (Near == ENear::Store) { Visit(); return; } if (Near == ENear::Bed) Bed_ = 0.f; if (Near == ENear::Shut) World.Own(EOwn::NotNow, 0, ShutTill); if (const EDesk K = Shop::PageOf(Near); K != EDesk::None) { DeskOpen(K, Who_()); if (K != EDesk::Range) { Counter(0.f); return; } } }
		Time_(Dt); if (Bed_ >= 0.f && Asleep(Dt)) return; if (Film.On()) { if (Watch(Dt)) return; }
		const bool bWanted = Control(Dt); const float Slow = Stop > 0.f ? .12f : 1.f; Stop = std::max(0.f, Stop - Dt); WorldDt_ = Dt * Slow; const int Steps_ = World.Advance(Dt, Slow); Loading(Steps_); Board_(); Hear(bWanted); View.See(World, Opt, Keys, Dt * (Slow < 1.f ? .5f : 1.f)); if (View.Last().bSwitch && Time > .2f && View.Last().Mode == EEye::Foot) Fade = std::max(Fade, .6f); Look(); if (Visiting() && Leaves()) return; Direct(Dt);
		const State& L = World.Latest(); if (L.Stage >= 4.f && Screen == EScreen::Job && !Film.On()) { Over += Dt; if (Over > (L.Stage == 4.f ? 1.6f : 2.6f)) Finish(); } // a moment to see how it ended
	}
	bool Rolling() const { return Film.On(); } // a cinematic sequence is on: no hands, no marks, no goal, only its words and the key to skip
	Moment Now() const { return {World.Shown(), World, World.Events(), Seen_(), Opt, *this, Dt_, WorldDt_, !Living(), Extras_, bPhoto_}; }
	void Seen() { World.Clear(); } // after every part has seen it

private:
	float ThatHour = 22.f, ThatOpen = 0.f, Bed_ = -1.f, HitAgo = 99.f, CityIn = 0.f, MeYaw = 0.f; int ThatDay = 1, SquadCar_ = -1, SquadPic_ = -1; bool bAlarm = false, bAny = false, bFar = false, bFlyIn = true, bFlyOut = true; nr::FilmSpot Spots[4];
	uint32_t Dice = 1; bool bPushed = false, bLoad = false; float SlowFor = 0.f, FastFor = 0.f, Smooth_ = 1.f / 60.f; int Reliefs = 0; float WheelFor = 0.f, DialIn = 0.f, Stop = 0.f, Over = 0.f, Dt_ = 0.f, WorldDt_ = 0.f, Best = -1.f; int DialX = 0, Kills = 0; bool bPhoto_ = false; std::vector<Person> Extras_; std::vector<Foe> Foes; mutable Sees Stage_;
	bool Kept(bool bDone) { if (Store.bKeep) Keep(); if (Store.bGear) { Store.bGear = false; Gear_(); } if (Store.bKeepOptions) KeepOptions(); Store.bKeep = Store.bKeepOptions = false; for (const Shop::News_& N : Store.Said) World.Own(N.What, N.Who, N.Value); Store.Said.clear(); return bDone; } // what the shop has changed is saved, what it has to say is told
	int Hits = 0;
	void Did() { // what the page cannot do itself
		Kept(true); const Shop::EAsk A = Store.Ask; Store.Ask = Shop::EAsk::None; switch (A) { case Shop::EAsk::Board: DeskShut(); ToBoard(); break; case Shop::EAsk::Loud: DeskShut(); StartJob(EStart::Loud); break; case Shop::EAsk::Look: DeskShut(); StartJob(EStart::Look); break; case Shop::EAsk::Grow: DeskShut(); Play(nr::EScene::HomeGrows); break; case Shop::EAsk::Paper: ToPaper(); break; case Shop::EAsk::Mend: if (nr::Drive* D = World.Streets()) { for (auto& C : D->Cars) if (!C.bGhost && nr::Drive::His(C)) C.Health = 1.f; D->BringOwnCar(); } break; case Shop::EAsk::Lane: if (World.InLane()) { World.LaneGun(Store.LaneGun, Store.LaneFit()); Hits = 0; Board_(); } break; default: break; }
	}
	void AtDesk(float Dt) { // the keys and the controller at an open page. One press does one thing, and nobody behind hears it again: the screen only brings the mouse (DeskPoint, DeskPick, DeskTurn, DeskShut)
		Store.Step(Dt); const auto P = Keys.Pick; Keys.Pick = {}; if (P.bBack || Keys.Hit(EAct::Pause)) { DeskShut(); return; } if (P.bTake || (Screen != EScreen::After && Keys.Hit(EAct::Use))) { Store.Pick(Desk.Row); Did(); return; }
		if (P.bUp) Store.Move(-1); if (P.bDown) Store.Move(1); if (P.bNext || P.bRight) Store.Turn(1); else if (P.bLast || P.bLeft) Store.Turn(-1); Did();
	}
	void Counter(float Dt) { // he stands at a counter: his hands are there, the clock of the city stands, the street goes on. Police after him, and the page is shut
		if (World.Latest().Drive.Heat > 0.f || World.Latest().Drive.Getaway == float(int(nr::EGetaway::Arrested))) DeskShut(); else if (Dt > 0.f) AtDesk(Dt); if (Screen != EScreen::Roam) return; World.Wheel({}); World.Look(View.Yaw, View.Pitch); World.Hold(0, 0.f, 0.f); World.Advance(Dt); Hear(false); View.See(World, Opt, Keys, Dt); Look();
	}
	bool InLane(float Dt) { // at the line he looks and shoots as always. True: the lane took this picture's press
		if (!World.InLane()) { DeskShut(); return false; } Store.Step(Dt); if (World.Latest().Drive.Heat > 0.f || Keys.Hit(EAct::Pause) || Keys.Hit(EAct::Use)) { DeskShut(); return true; } const auto& P = Keys.Pick; if (P.bNext || P.bLast) { Store.Turn(P.bNext ? 1 : -1); Did(); } else if (Keys.Hit(EAct::Swap)) { Store.Pick(0); Did(); } return false;
	}
	void Board_() { // the slate beside the lane, and every new hole
		if (!World.InLane() || Desk.Kind != EDesk::Range) return; const auto& L = World.Rules()->Lane; for (int K = 0; K < 2; ++K) { SlateShow& S = Desk.Slates[K]; const auto& Q = L.Slates[K]; S.Gun = Q.Shots > 0 || K ? int(Q.Gun) : -1; S.Shots = Q.Shots; S.Hits = Q.Hits; S.Heads = Q.Heads; S.Rate = Q.Rate; S.Group = Q.Group; S.Fits = Q.F; }
		if (Desk.Slates[1].Hits > Hits) World.Own(EOwn::RangeHit, std::max(0, int(L.Hit)), L.Beside); Hits = Desk.Slates[1].Hits; Store.Fill();
	}
	int Who_() const { return !HomeAt ? 0 : !std::strcmp(HomeAt->Id, "home_sal") ? 1 : !std::strcmp(HomeAt->Id, "home_augie") ? 2 : 0; }
	void Streets_(bool bRoam) { // what the streets must know of him after every beginning: his car and its parts, his pocket, what he has robbed tonight
		nr::Drive* D = World.Streets(); if (!D) return; D->CarParts = Owned.CarOn; D->Pocket = float(Owned.Carried); D->bCafe = Owned.Business & nr::CafeShare; D->Tonight(Owned.RobbedNight == City.Night() ? Owned.Robbed : 0u); if (bRoam) D->BringOwnCar();
	}
	void Gear_() { if (Screen != EScreen::Roam || bGray || !World.Ready()) return; World.Refit(Take(0)); if (nr::Drive* D = World.Streets()) { D->CarParts = Owned.CarOn; D->Pocket = float(Owned.Carried); D->bCafe = Owned.Business & nr::CafeShare; } Armour = World.Rules()->T.Armour; } // he has bought, fitted or chosen something: it is in his hands at once
	void Knows_() { Store.Found(nr::EStore::Hardware); if (Owned.Jobs > 0) Store.Found(nr::EStore::GunSeller); if (nr::RankOpen(nr::ESite::Scrapyard, Owned.Rank())) Store.Found(nr::EStore::Scrapyard); Kept(true); } // the hardware shop has a sign, of the gun seller he hears after the first job, and the scrapyard sends for him
	uint32_t Roll() { Dice ^= Dice << 13; Dice ^= Dice >> 17; Dice ^= Dice << 5; return Dice; }
	static bool Lies(nr::EPose P) { return P == nr::EPose::Downed || P == nr::EPose::Dead || P == nr::EPose::Tied; }
	const Sees& Seen_() const { if (Film.On() && Playing()) return Screened(); if (Screen == EScreen::Opening || Screen == EScreen::Title) { Stage_ = Sees(); Stage_.bHands = false; Stage_.Eye = Screen == EScreen::Title ? Rig::TitleEye(Time, Opt.bMotion) : Rig::OpeningEye(Time); return Stage_; } if (Screen == EScreen::Board) { Stage_ = Sees(); Stage_.bHands = false; Stage_.Eye = Rig::PhotoEye(); return Stage_; } return View.Last(); }
	void Tell(const nr::DayShow& New) { // what everybody reads of the hour. In the shop its own rules say whether it is open
		const nr::DayShow Was = Day; Day = New; if (Screen == EScreen::Job && World.Rules()) Day.Open = World.Latest().ShopOpen; if (Day.Part != Was.Part) World.Own(EOwn::DayPart, 0, Day.Part); if (Day.Open != Was.Open) World.Own(EOwn::StoreOpens, int(nr::EStore::Moreau), Day.Open);
	}
	void Time_(float Dt) { // the clock of the city. It runs in the free walk and while he is a customer; it stands in a job, in a hunt and in a cinematic sequence
		if (Rehearse > 0 && !Film.On() && (RehearseIn -= Dt) <= 0.f) { RehearseIn = 4.f; Owned.Films &= ~(1u << (Rehearse & 31)); Play(nr::EScene(Rehearse), true); }
		const float Was = Clock.Hour; Clock.Step(Dt, !bClockRuns || (Screen != EScreen::Roam && !Visiting()) || bGray || Film.On() || Bed_ >= 0.f || World.Latest().Drive.Heat > 0.f); if (Was < nr::CityClock::RobTo && Clock.Hour >= nr::CityClock::RobTo) { NightOver(); Keep(); } Tell(Clock.Show()); if (!bGray && (Screen == EScreen::Roam || Visiting()) && (CityIn -= Dt) <= 0.f) Weather(false);
	}
	void Weather(bool bNow) { CityIn = .5f; uint32_t Serving = 0; for (int K = 1; K <= int(nr::EStore::Newsstand); ++K) if (!Clock.MayRob(nr::EStore(K))) Serving |= 1u << (K - 1); const nr::DayShow Q = Clock.Show(); World.City_(bClockRuns || bNow ? Q.Folk : -1.f, Clock.Rains(), Serving, Clock.Open(nr::EStore::Moreau)); if (bNow && World.Streets()) World.Streets()->Wet = Clock.Rains() ? 1.f : 0.f; } // rain and crowd by the hour, twice a second. EStore and nr::EScore: cafe, hotel, newsstand in the same order
	void NightOver() { City.Rest(1); Owned.Coming = 0; nr::NightBegins(Owned, Coming()); if (Screen == EScreen::Roam && World.Streets()) World.Streets()->Tonight(0); } // a night without a job is a night of rest: people forget, and the next one is another
	bool Asleep(float Dt) { // it grows dark, the hour jumps, and it grows light again. Police in the garage wake him
		if (World.Latest().Drive.Heat > 0.f) { Bed_ = -1.f; return false; } const float Was = Bed_; Bed_ += Dt; if (Was < 1.2f && Bed_ >= 1.2f) Sleep(Clock.Bright()); if (Bed_ >= 2.f) { Bed_ = -1.f; Look(); return false; } Fade = Bed_ < 1.2f ? std::max(Fade, Soft(Bed_ / 1.1f)) : 1.f; World.Wheel({}); World.Look(View.Yaw, View.Pitch); World.Hold(0, 0.f, 0.f); World.Advance(Dt); Hear(false); View.See(World, Opt, Keys, Dt); return true;
	}
	bool Leaves() { // the customer has stepped out of a door, or was thrown out: back to the street, to the same place. True: he is there
		const State& L = World.Latest(); for (const Event& E : World.Events()) bAlarm |= E.Is(nr::EJobCue::StaffAlarm); const nr::Pt P{L.X, L.Y}; const bool bStep = P.Dist(nr::jobmap::FrontDoor) < .95f || P.Dist(nr::jobmap::BackDoor) < .95f, bOut = !World.Town()->Inside(P) && (!bStep || L.ShopOpen <= 0.f); if (!bOut && L.Stage < 4.f) return false;
		if (bAlarm) City.Alarmed(*World.Rules()); const float Yaw = View.Yaw, High = View.Pitch, Was = Fade; const nr::Pt At = bOut && !bStep ? P : P.Y > 5.f && bOut ? nr::jobmap::BackOut : nr::jobmap::FrontOut; Leave(); World.Back(At.X, At.Y, Yaw); View.Face(Yaw, High); Enter(EScreen::Roam); Fade = std::max(Was, bOut ? .35f : 1.f); Weather(true); Look(); Keep(); return true;
	}

	// ---- cinematic sequences: when one begins, from where it is seen, and how it runs ----
	void Direct(float Dt) { // what has just happened, and whether this is a moment to show it
		HitAgo += Dt; const State& L = World.Latest(); const bool bJob = Screen == EScreen::Job && !Visiting(); using enum nr::EScene; if (Film.On() || bGray) return;
		for (const Event& E : World.Events()) { if (E.Is(nr::EJobCue::HitMe) || E.Is(nr::EJobCue::NearMiss)) HitAgo = 0.f; if (!bJob) continue; if (E.Is(nr::EJobCue::MaskOn) && E.Who == 0 && L.Loud <= 0.f) Wish.Ask(MasksOn); if (E.Is(nr::EJobCue::SafeOpen)) Wish.Ask(SafeOpens); if (E.Is(nr::EJobCue::SquadCar) && !bFar) { bFar = true; Wish.Ask(FirstSquad); } if (E.Is(EOwn::Stage) && E.Value == float(int(nr::EJobStage::Getaway))) Wish.Ask(LastDoor); if (E.Is(EOwn::Stage) && E.Value == float(int(nr::EJobStage::Paid))) Wish.Ask(HomeWithLoot); }
		if (Screen == EScreen::Roam && !bFar && std::hypot(L.X - nr::jobmap::FrontDoor.X, L.Y - nr::jobmap::FrontDoor.Y) < 25.f && !L.Driving() && World.Free({L.X, L.Y}, L.Floor + L.EyeH, {nr::jobmap::FrontDoor.X, -.75f}, 1.6f) > .99f) { const int Now_ = City.Counters(); if (Owned.Prepared == Now_ && ((Owned.Films >> int(BigTarget)) & 1u)) bFar = true; else if (Clock.MayRob(nr::EStore::Moreau)) Wish.Ask(BigTarget); } // the first time, and again when the shop has changed
		if (Wish.Next == None) return; nr::FilmMoment M; M.bFoot = !L.Driving() && L.InCar <= 0.f; M.bNight = Clock.MayRob(nr::EStore::Moreau); M.bWanted = Screen == EScreen::Roam && L.Drive.Heat > 0.f; M.bSuspicious = L.Loud <= 0.f && L.Suspicion > 0.f; M.bHurt = L.Down > 0.f || L.Taken > 0.f; M.HitAgo = HitAgo;
		for (const Person& P : L.People) if (const float Far = std::hypot(P.X - L.X, P.Y - L.Y); P.Police() && P.Health > 0.f && !Lies(P.Pose) && ((Wish.Next == SafeOpens && L.Loud > 0.f && Far < 15.f) || (Far < nr::FilmMoment::Near && World.Town()->Sees({P.X, P.Y}, P.Z + 1.6f, {L.X, L.Y}, L.Floor + L.EyeH)))) { M.bSeenNear = true; break; } // the safe opens: nobody may be near him, not even behind a wall
		const nr::EScene E = Wish.Step(Dt, M); if (E != None && Play(E) && E == BigTarget) { bFar = true; Owned.Prepared = City.Counters(); Keep(); } else if (E == BigTarget) bFar = true;
	}
	bool Watch(float Dt) { // one picture of a cinematic sequence. In a job every clock stands, in the free walk the street goes on; whoever shoots at him ends it. False: it is over, he plays on
		const nr::EScene E = Film.Now; bool bDanger = Closing(); for (const Event& Q : World.Events()) bDanger |= Q.Is(nr::EJobCue::HitMe) || Q.Is(nr::EJobCue::NearMiss); Film.Step(Dt, Keys.Is(EAct::Use), bDanger); Scene = Film.Show(); if (!Film.On()) { Scene = {}; World.Film(false); Wish = {}; World.Own(EOwn::SceneEnds, 0, float(int(E))); if (Screen == EScreen::Job && World.Latest().Stage >= 4.f) { Over = 9.f; Fade = 1.f; } return false; }
		if (!(Early() ? bFlyIn : bFlyOut)) Fade = std::max(Fade, 1.f - std::fabs(2.f * Scene.Blend - 1.f)); World.Wheel({}); World.Look(View.Yaw, View.Pitch); World.Hold(0, 0.f, 0.f); World.Advance(Dt); Hear(false); View.See(World, Opt, Keys, Dt); Cast(); return true;
	}
	bool Closing() const { // on foot in the city a hunt ends every sequence; in the getaway only police who see him and are close, or who have him surrounded
		const nr::Drive* D = World.Streets(); if (!D || D->Heat <= 0) return false; if (Screen == EScreen::Roam || D->Trail.Ring > 0.f) return true; if (!D->bSeen) return false; const nr::Pt P = D->Spot();
		for (const auto& C : D->Cars) if (!C.bGhost && C.By == nr::EDriver::Police && C.Health > 0.f && C.At.Dist(P) < D->Trail.T.Near) return true; for (const nr::Walker& O : D->People) if (O.bUsed && O.Police() && O.Want != nr::EWant::Down && O.At.Dist(P) < D->Trail.T.Near) return true; return false;
	}
	bool Early() const { return !Film.bEnding && Film.Time < nr::FilmPlayer::In + .1f; } // on the way in
	void Cast() { // the four of the crew are people of the rules, he himself is not: in his own film he is seen from outside, masked or not as he is
		const State& S = World.Shown(); Extras_ = S.People; if (S.InCar > 0.f || S.Driving()) return; Person P; P.Id = 990; P.Kind = nr::EKind::Dot; P.X = S.X; P.Y = S.Y; P.Z = S.Floor; P.Yaw = MeYaw; P.PoseTime = Time; P.Flags = S.Masked > 0.f ? nr::FlagMasked : 0; Extras_.push_back(P);
	}
	bool MarkOf(nr::EMark M, nr::MarkFrame& F) const { // where a mark of NRScenes.h is now. False: there is no such thing here
		const State& S = World.Shown(); const auto Of = [&](const CarPic& C) { F = {C.X, C.Y, C.Front, C.Yaw}; return true; }; using enum nr::EMark;
		switch (M) {
			case Me: F = {S.X, S.Y, S.Floor, MeYaw}; return true;
			case Shop: F = {nr::jobmap::FrontDoor.X, nr::jobmap::FrontDoor.Y, 0.f, 3.1416f}; return true;
			case Safe: F = {nr::pawnshop::SafeStand.X - .05f, nr::pawnshop::SafeStand.Y + .65f, 0.f, 3.1416f}; return true;
			case Garage: if (!World.Streets()) return false; F = {World.Streets()->Hideout.X, World.Streets()->Hideout.Y, 0.f, nr::YawOf(World.Streets()->HideoutFace)}; return true;
			case Stop: if (World.Rules()) for (const nr::ParkedBox& B : World.Rules()->Boxes) if (B.Id == SquadCar_) { F = {B.At.X, B.At.Y, World.Ground(B.At.X, B.At.Y), B.Yaw}; return true; } if (!bAny) return false; M = Squad; break;
			default: break;
		}
		if (M == Car && S.Car()) return Of(*S.Car()); const CarPic* Next = nullptr; float Least = 1e9f; for (const bool bLoose : {false, true}) if (!Next && (!bLoose || bAny)) for (const CarPic& C : S.Cars) if (bLoose || (M == Squad ? (SquadPic_ >= 0 ? C.Id == SquadPic_ : C.Model == nr::EAuto::Squad) : C.Model == nr::EAuto::Getaway)) if (const float D = std::hypot(C.X - S.X, C.Y - S.Y) + (C.By == nr::EDriver::None ? 0.f : 200.f); D < Least) { Least = D; Next = &C; } return Next && Of(*Next);
	}
	uint32_t Fit(nr::EScene E) { // a place for the eye in every shot, before the first picture. Bits of the shots that have none
		MeYaw = View.Yaw; const State& S = World.Shown(); SquadCar_ = -1; float Least = 1e9f; if (World.Rules()) for (const nr::ParkedBox& B : World.Rules()->Boxes) if (const float D = B.At.Dist({S.X, S.Y}); B.Coming > 0.f && D < Least) { Least = D; SquadCar_ = B.Id; } SquadPic_ = SquadCar_ >= 0 ? 10000 + SquadCar_ : -1; if (SquadPic_ < 0) for (const CarPic& C : S.Cars) if (const float D = std::hypot(C.X - S.X, C.Y - S.Y); C.Id && C.Model == nr::EAuto::Squad && D < Least) { Least = D; SquadPic_ = C.Id; } // one police car for the whole sequence
		const nr::ScenePlan& P = nr::ScenePlans[size_t(E)]; uint32_t Out_ = 0; const bool bTown = S.Gray <= 0.f; const auto Of = [&](nr::EMark M) { nr::MarkFrame F; MarkOf(M, F); return F; }; const auto Room = [&](const float* A) { const float G = std::min(World.Gap(A[0], A[1], A[2], .3f), CarGap(S, A[0], A[1], A[2], .3f)); return bTown ? std::min({G, nrfx::ShopGap(A[0], A[1], A[2], .3f), nrt::RailGap(A[0], A[1], A[2], .3f)}) : G; };
		const auto Free = [&](const float* A, const float* B) { const float K = World.Free({A[0], A[1]}, A[2], {B[0], B[1]}, B[2]); return bTown && E != nr::EScene::BigTarget ? std::min(K, nrt::Hanging({A[0], A[1]}, A[2], {B[0], B[1]}, B[2])) : K; };
		int First = -1, Last = -1; for (int K = 0; K < P.N; ++K) { nr::MarkFrame F; const nr::FilmShot& Q = P.Shots[K]; Spots[K] = {}; if (MarkOf(Q.From.What, F) && MarkOf(Q.To.What, F)) Spots[K] = nr::FitShot(Q, Of, Free, Room); if (!Spots[K].bGood) { Out_ |= 1u << K; continue; } if (First < 0) First = K; Last = K; }
		const nrt::Sight& I = View.Last().Eye; const auto Fly = [&](const float* A) { const float From[3] = {I.X, I.Y, I.Z}; return !Opt.bMotion && std::hypot(A[0] - I.X, A[1] - I.Y, A[2] - I.Z) < 5.f && Free(From, A) > .999f; }; bFlyIn = First >= 0 && Fly(Spots[First].From); bFlyOut = Last >= 0 && Fly(Spots[Last].End); return Out_; // through a wall, or far, he does not fly: a short black instead
	}
	const Sees& Screened() const { // the eye of the shot, blended from his own and back to it
		Stage_ = View.Last(); Stage_.bHands = false; Stage_.bScoped = false; Stage_.bCabin = false; const nr::SceneShow Q = Film.Show(); const size_t N = size_t(Q.Shot); const nr::FilmShot& H = nr::ScenePlans[size_t(Q.Id)].Shots[N]; const float *A = Spots[N].From, *B = Spots[N].End; float C[3]; nr::MarkFrame F; MarkOf(H.To.What, F); F.At(H.To.Right, H.To.Ahead, H.To.Up, C); const float K = Soft(Q.Along);
		nrt::Sight E = Rig::At(A[0] + (B[0] - A[0]) * K, A[1] + (B[1] - A[1]) * K, A[2] + (B[2] - A[2]) * K, C[0], C[1], C[2], H.Fov); Stage_.Eye = E; if (Camera) Camera({World.Shown(), World, World.Events(), Stage_, Opt, *this, Dt_, WorldDt_, false, Extras_, false}, E);
		const bool bFly = Early() ? bFlyIn : bFlyOut; const nrt::Sight& O = View.Last().Eye; const float W = bFly ? Q.Blend : Q.Blend > .5f ? 1.f : 0.f; E.X = O.X + (E.X - O.X) * W; E.Y = O.Y + (E.Y - O.Y) * W; E.Z = O.Z + (E.Z - O.Z) * W; E.Yaw = O.Yaw + nr::Turned(E.Yaw - O.Yaw) * W; E.Pitch = O.Pitch + (E.Pitch - O.Pitch) * W; E.Roll = O.Roll + (E.Roll - O.Roll) * W; E.Up = O.Up + (E.Up - O.Up) * W; Stage_.Eye = E; return Stage_;
	}
	void Idle() { Plan P; P.Seed = 7; P.Level = 1; P.Gun = 2; P.Deploy = 0; P.OpenFor = 0.f; World.Begin(P, City); World.Roam(true, 60.f, -2.2f, 0.f); World.Clear(); World.Own(EOwn::Begin); bGray = false; } // the living street behind the title
	void Leave() { if (Desk.Open()) { if (World.InLane()) World.ShutLane(); Store.Shut(); Kept(true); } bPaused = bGray = bLostPad = bPushed = bLoad = false; Keys.Drop(); WheelFor = DialIn = Stop = Over = 0.f; WheelAt = -1; DialX = Kills = 0; Best = -1.f; Near = ENear::None; HomeAt = nullptr; Time = 0.f; Fade = 0.f; Film = {}; Scene = {}; Wish = {}; World.Film(false); World.bFilms = false; Bed_ = -1.f; HitAgo = 99.f; bFar = false; Day = Clock.Show(); }
	void Enter(EScreen To) { Screen = To; World.bFilms = Opt.Films > 0; Fade = 1.f; if (To == EScreen::Job) Day.Open = World.Latest().ShopOpen; View.Reset(); View.See(World, Opt, Keys, 0.f); }
	void Finish() {
		nr::Job& J = *World.Rules(); Paper = News(); Paper.R = J.Result; Paper.R.Stage = J.Stage; Paper.bPaid = J.Stage == nr::EJobStage::Paid; Paper.Night = Night; Paper.Seen = City.Finish(J); Owned.Best = std::max(Owned.Best, J.Result.Share); ++Owned.Jobs; if (J.Result.bPage) Owned.bPage = true;
		nr::JobFacts F = nr::FactsOf(J.Result, J.Setup, Paper.bPaid); if (const nr::Drive* D = World.Streets(); D && World.Chased()) { F.Hunt = D->ShakenIn > 0.f ? D->ShakenIn : -1.f; F.bWrecked = D->Wrecked(); F.bKnown |= D->bPlatesKnown; F.bArrested |= D->Getaway == nr::EGetaway::Arrested; }
		Owned.Coming = 0; Store.Settle(F, J.Result, Paper.bPaid, Coming()); Clock.Over(); Knows_(); Keep(); Leave(); Screen = EScreen::After; Store.OpenAfter(); Kept(true); // saved already: the page only counts it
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
			if (E.Is(nr::EDriveCue::ScoreDone)) { const int Was = Owned.Carried, D = int(std::lround(E.Value)); nr::StreetPay(Owned, D, E.Who, City.Night()); Owned.Carried = Was + D; Save_(); } // into his pocket. The street has already said how much of the full pay it is
			if (Screen == EScreen::Roam && E.Is(nr::EDriveCue::PocketEmpty)) { if (E.Who == 0) { if (const int D = nr::PocketHome(Owned)) World.Own(EOwn::MoneyIn, 0, float(D)); } else if (const int D = nr::EmptyPocket(Owned)) World.Own(EOwn::MoneyLost, 0, float(D)); Save_(); } // home: into the safe. Arrested: gone. In a job the page after it does this
			if (Screen == EScreen::Roam && E.Is(EOwn::LetGo)) { if (const int Gun = nr::TakeGun(Owned, Store.First(), Store.Second()); Gun > 0) { World.Own(EOwn::GunGone, 0, float(Gun)); Gear_(); } Save_(); }
			if (E.Is(nr::EDriveCue::SecretFound)) { const int Code = 40 + E.Who; if (std::find(Owned.Finds.begin(), Owned.Finds.end(), Code) == Owned.Finds.end()) { Owned.Finds.push_back(Code); nr::SecretCounts(Owned); Save_(); } } }
		if (bWanted && !bTool) World.Own(EOwn::NoTool, 0, S.Inside() ? 1.f : 0.f);
	}
	void Save_() { if (Screen == EScreen::Roam) Keep(); } // never in the middle of a job
	void Photo(float Worth) { if (Worth > Best) { Best = Worth; bPhoto_ = true; } }
	void Look() { // what the free walk offers here
		const State& S = World.Latest(); Near = ENear::None; ShutTill = 0.f; const nr::World::Place* H = !bGray && !S.Driving() && World.Town() ? HomeNear(*World.Town(), S.X, S.Y, S.Yaw) : nullptr; if (H != HomeAt) { HomeAt = H; World.Own(EOwn::HomePlace, 0, H ? float(H - World.Town()->Places().data()) : -1.f, S.X, S.Y); }
		if (Screen != EScreen::Roam || bGray || S.Driving()) return; const nr::StoreFront F = World.Streets() ? World.Streets()->ShopNear(Clock) : nr::StoreFront(); if (F.Store >= 0) { const nr::EStore K = nr::EStore(F.Store); if (Store.Found(K)) Kept(true); if (F.bWanted || !F.bOpen) { Near = ENear::Shut; ShutTill = F.bWanted ? -1.f : F.OpensAt; } else Near = K == nr::EStore::Hardware ? ENear::Hardware : K == nr::EStore::GunSeller ? ENear::GunSeller : ENear::Scrapyard; return; } // a counter counts more than a car beside it
		const ENear At = Shop::At(H); const bool bFaces = S.Drive.Heat <= 0.f && Shop::PageOf(At) != EDesk::None && std::hypot(S.X - H->At.X, S.Y - H->At.Y) < .7f && std::fabs(nr::Turned(nr::YawOf(H->Face) - S.Yaw)) < .7f; if (S.Drive.Near >= 0.f && !bFaces) return; /* a car parked close by has the key, unless he stands right before the lift or the bench and looks at it */ if (F.bWash && Owned.Business & nr::CarWash) { Near = F.bWanted ? ENear::Shut : ENear::Wash; if (F.bWanted) ShutTill = -1.f; return; } const ENear Here = At; if (Here == ENear::Door) { Near = Here; return; } const bool bDoor = std::hypot(S.X - 2.2f, S.Y + 1.4f) < 3.f; if (Here == ENear::None && !bDoor) return; // a job is planned at the table, not anywhere in the garage
		Near = ENear::Shut; if (S.Drive.Heat > 0.f) { ShutTill = -1.f; return; } if (Here != ENear::None) { Near = Here; if (Here == ENear::Bed) BedTo = Clock.Bed(); } else if (Clock.MayRob(nr::EStore::Moreau)) Near = ENear::Shop; else if (Clock.Visits()) Near = ENear::Store; else ShutTill = nr::CityClock::RobFrom;
	}
};

} // namespace nrg
