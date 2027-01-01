// What is heard when. No Unreal in it. Reads a Moment of the game and plays the desk: every cue of the rules has its sound here or stands in Quiet_ with the reason why it has none.
// Follows the functions on..., driveCue, snd and hear in Web/src/job.js, and the title and board in main.js.
#pragma once

#include "Game/NRGameFlow.h"
#include "Game/NRSoundBand.h"
#include "Game/NRSoundDesk.h"
#include "Game/NRTownCity.h"

namespace nra
{
struct Roof { float X0, Y0, X1, Y1; bool bTin; };
// The places where no rain falls, out of Web/data/district.json as text: under the elevated railway it drums on iron, under an awning on cloth. Empty when there are none.
inline std::vector<Roof> RoofsOf(const char* Text, size_t Size) {
	std::vector<Roof> Out; const std::string_view All(Text, Size); size_t At = All.find("\"dry\""); if (At == std::string_view::npos) return Out; At = All.find('[', At); const size_t End = At == std::string_view::npos ? At : All.find("]]", At); if (End == std::string_view::npos || End - At > 4000) return Out;
	std::string Piece(All.substr(At, End - At + 1)); std::vector<float> V; const char* P = Piece.c_str(); while (*P) { char* Next = nullptr; if ((*P >= '0' && *P <= '9') || *P == '-') { V.push_back(std::strtof(P, &Next)); P = Next > P ? Next : P + 1; } else ++P; }
	for (size_t K = 0; K + 3 < V.size(); K += 4) Out.push_back({V[K], V[K + 1], V[K + 2], V[K + 3], (V[K + 2] - V[K]) * (V[K + 3] - V[K + 1]) > 250.f}); return Out;
}

class Ears {
public:
	Desk Mix; std::vector<Roof> Roofs; std::vector<ESting> Stings;                                       // Stings: for the band, emptied by whoever plays it
	EMusic Tune = EMusic::None; float Heat = 0.f, Wave = 1.f; bool bUrgent = false, bFresh = false; // bFresh: a new night, forget what still rings
	int Shown = -1; bool bSilencer = false; struct { bool bOpen = false; int Gun = 0, Slot = -1; double T = 0.; } Mat;              // told by whoever draws his hands: a gun in place of that of the rules, a silencer on it, and the workbench
	int Unknown = 0;                                                                                      // cues that have neither a sound nor a reason

	void NewNight() { Mix.Reset(); Stings.clear(); Bell = false; Phone = 0.f; PhoneNext = 0.f; Squad.clear(); Flying.clear(); Lying.clear(); MaskFor = 0.f; CopWait = 0.f; RunFor = 0.f; WallWait = 0.f; PumpIn = ReloadIn = -1.f; bFresh = true; }

	// Bolt: 0..1, how bright the lightning of the town is just now; below 0 when nobody makes any.
	void Hear(const nrg::Moment& M, float Bolt) {
		using nrg::EScreen; const nrg::State& S = M.S; const EScreen Sc = M.Game.Screen; const float Dt = M.Dt, W = M.WorldDt; const bool bWorld = Sc == EScreen::Job || Sc == EScreen::Roam; Mix.bHeld = M.bStill && bWorld; Mix.Master = M.Opt.Master; Mix.bMute = M.Opt.bMute; const float V[] = {M.Opt.Music, M.Opt.Effects, M.Opt.Voice, M.Opt.Ambience, M.Opt.Effects}; for (int K = 0; K < 5; ++K) Mix.Volume[K] = V[K];
		if (Sc != Was) { if (Was == EScreen::Job || Was == EScreen::Roam) Leave_(); if (Sc == EScreen::News) Mix.Play(ESound::Paper, nullptr); Was = Sc; OpenAt = -1.f; }
		if (!bWorld) { Cover_(M, Bolt); Mix.Step(M.bStill && Dt <= 0.f ? 1.f / 60.f : Dt); return; } if (Mix.bHeld) { Mix.Step(1.f / 60.f); return; }
		const bool bIn = S.Inside(), bCar = S.Driving(); Mix.Ear = bCar ? Spot{S.Drive.X, S.Drive.Y, 1.3f} : Spot{S.X, S.Y, M.View.Eye.Z}; Mix.EarYaw = M.View.Eye.Yaw; const float Ey = Mix.Ear.Y; Mix.Space = bCar ? ESpace::Car : bIn ? S.Y > 6.7f ? ESpace::Back : ESpace::Shop : S.Garage() ? ESpace::Back : Ey > 11.f && Ey < 18.f && std::fabs(Mix.Ear.X) < 40.f ? ESpace::Alley : ESpace::Street;
		Mix.Walls = [&M](float X, float Y, float X2, float Y2) { return M.World.Walls(X, Y, X2, Y2); }; Mix.Health = S.StageOf() == nr::EJobStage::Loud ? S.Health / 100.f : 1.f;
		for (const nrg::Event& E : M.Events) { const bool bKnown = E.From == nrg::EFrom::Job ? OnJob(M, E) : E.From == nrg::EFrom::Drive ? S.Over() || OnDrive(E) : OnOwn(M, E); Unknown += !bKnown; }
		Later_(M, W); GoOn_(M, Dt, Bolt); for (Slot& Q : Mix.Slots) if (Q.bOn && Q.Follow >= 0) if (const nrg::Person* P = S.Find(Q.Follow)) { Q.At.X = P->X; Q.At.Y = P->Y; } Mix.Step(Dt); Mix.Walls = [](float, float, float, float) { return 0; };
	}

	// A sound of the menus. Knows the names of the contract and every name of a sound.
	bool Click(const char* Name) {
		struct Pair { const char* A; ESound B; }; static constexpr Pair Known[] = {{"click", ESound::Ui}, {"move", ESound::Ui}, {"pick", ESound::Pick2}, {"dud", ESound::Deny}, {"no", ESound::Deny}, {"paper", ESound::Paper}, {"tick", ESound::Tick}, {"buy", ESound::Coins}}; ESound What = ESound::None; for (const Pair& P : Known) if (Same(P.A, Name)) What = P.B; for (int K = 0; What == ESound::None && K < int(ESound::Count); ++K) if (Same(Sounds[K].Name, Name)) What = ESound(K);
		if (What == ESound::None || Sounds[int(What)].bLoop) return false; if (Slot* S = Mix.Play(What, nullptr)) { S->bMenu = true; S->Bus = EBus::Menu; } return true;
	}

	// ---- the job ----
	bool OnJob(const nrg::Moment& M, const nrg::Event& E) {
		using C = nr::EJobCue; const nrg::State& S = M.S; const Spot At{E.X, E.Y, E.Z > 0.2f ? E.Z : 1.2f}; const Spot* P = &At; const Spot* Own = E.Who == 0 ? nullptr : &At; const auto Fx = [&](ESound What, const Spot* Where, float Gain = 1.f) { Mix.Play(What, Where, {Gain}); }; const auto Sting_ = [&](ESting What) { Stings.push_back(What); };
		switch (C(E.What)) {
		// guns
		case C::Shot: { if (!E.bFirst) return true; const int G = E.Who == 0 && Shown >= 0 ? Shown : int(E.Value); if (E.Who == 0) { Mix.Gun(G, nullptr, nullptr, S.Inside(), false, 0, bSilencer); if (G == 1) PumpIn = 0.16f; else if (G == 3) PumpIn = 0.24f; else if (G == 2 || G == 4 || G == 5 || G == 7) Mix.Shell(G == 7 ? 3 : 2, S.Inside()); PumpGun = G; } else { const bool bMate = E.Who >= 100 && E.Who < 103; const Spot To{E.ToX, E.ToY, E.ToZ}; Mix.Gun(G, P, &To, E.Y > 0.f && E.Y < 11.f && std::fabs(E.X) < 4.3f, !bMate, E.Who); } return true; }
		case C::HitBody: case C::HitHead: Mix.Impact(ESound::HitFlesh, P, E.bMine ? Clip(E.Value / 60.f, 0.3f, 1.f) : 0.4f); if (E.bMine && C(E.What) == C::HitHead) Fx(ESound::HitMark, nullptr); return true;
		case C::HitPlate: Mix.Impact(ESound::HitArmour, P, E.bMine ? Clip(E.Value / 60.f, 0.3f, 1.f) : 0.4f); return true;
		case C::HitWall: if (WallWait <= 0.f || E.Who == 0) { WallWait = 0.05f; const bool bIn = E.X > -4.3f && E.X < 4.3f && E.Y > 0.f && E.Y < 11.f; Mix.Impact(!bIn ? E.Z < 0.15f ? ESound::HitStone : ESound::HitBrick : E.Z < 1.1f || E.Y < 6.7f ? ESound::HitWood : ESound::HitBrick, P, 0.35f); } return true;
		case C::HitMe: Mix.Impact(S.Armour > 0.f ? ESound::HitArmour : ESound::HitFlesh, nullptr, 0.9f); return true;
		case C::HitMate: Mix.Impact(ESound::HitFlesh, P, 0.4f); return true;
		case C::Reload: { const int G = Gun_(S); if (E.Who == 0) { Mix.Play(Loads[G].Out, nullptr, {1.f, Loads[G].High}); ReloadIn = G == 1 ? -1.f : std::max(0.05f, S.ReloadTime * 0.5f); ReloadGun = G; } return true; }
		case C::ShellIn: Fx(ESound::Rl1Shell, nullptr); return true;
		case C::Reloaded: { if (E.Who == 0) { const Load& L = Loads[Gun_(S)]; Mix.Play(L.Close, nullptr, {1.f, L.High}); ReloadIn = -1.f; } return true; }
		case C::DryFire: Fx(ESound::Dry, nullptr); return true;
		case C::GunSwitch: Fx(ESound::Counter, nullptr, 0.8f); ReloadIn = -1.f; return true;
		case C::Melee: case C::WindUp: Fx(ESound::Swing, Own); return true;
		case C::ArmourGone: Fx(ESound::ArmourBreak, nullptr); return true; case C::ArmourBack: Fx(ESound::ArmourBack, nullptr); return true;
		case C::MaskOn: Sting_(ESting::Mask); Fx(ESound::MaskOn, nullptr); return true; case C::MaskOff: Fx(ESound::MaskOff, nullptr); return true;
		case C::IAmDown: Sting_(ESting::Down); Fx(ESound::Fall, nullptr); ReloadIn = -1.f; return true; case C::IAmUp: Sting_(ESting::Up); Fx(ESound::Revive, nullptr); return true;
		case C::MateDown: Sting_(ESting::Down); Fx(ESound::Fall, P); return true; case C::MateTaken: Fx(ESound::Cuffs, E.Who ? P : nullptr); return true; case C::Reviving: Fx(ESound::Rope, P, 0.6f); return true;
		// the police
		case C::CopDown: if (E.Value == 0.f) Fx(ESound::KillMark, nullptr); Fx(ESound::Fall, P); Fx(ESound::Drop, P, 0.7f); return true;
		case C::CopSees: Cop_(M.S.StageOf() == nr::EJobStage::Loud ? "spot" : "odd_mask", E); return true; /* before the alarm he only wonders */ case C::CopShout: { const nr::EWave Ph = M.S.PhaseOf(); if (M.S.StageOf() == nr::EJobStage::Loud && (Ph == nr::EWave::Pause || Ph == nr::EWave::Warning)) return true; /* they wait in the street and have nothing to shout at him */ Cop_(E.Value <= 0.f && std::hypot(E.X - M.S.X, E.Y - M.S.Y) < 14.f ? "stop" : "spot", E); return true; } /* near him: at him. Else he tells the others what he sees */ case C::CopGivesUp: CopWait = 0.f; Cop_("surrender", E); return true; case C::CopFallsBack: Cop_("fallback", E); return true; case C::CopWhistle: Fx(ESound::PoliceWhistle, P); return true;
		case C::HelmetOff: case C::PlateGone: Mix.Impact(ESound::HitSteel, P); return true; case C::TankBurst: Fx(ESound::GasPop, P); return true;
		case C::SquadCar: Squad.push_back({E.Who, At, 9.f}); return true; case C::CarStops: Fx(ESound::Screech, P); return true;
		case C::WaveWarning: { static constexpr const char* Use[] = {"wave_1", "wave_2", "wave_3", "wave_4", "wave_5"}; const Spot Horn{0.f, -8.f, 1.5f}; Fx(ESound::Click, &Horn); Mix.Speak("sergeant", Use[std::min(4, std::max(0, E.Who - 1))], &Horn); Squad.clear(); return true; }
		case C::Glint: Fx(ESound::Click, P); return true; case C::GasThrown: Fx(ESound::BagThrow, P); return true; case C::GasBurst: Fx(ESound::GasPop, P); return true; case C::Coughing: Fx(ESound::Cough, nullptr); return true;
		case C::PowerCut: case C::LightsGone: case C::Blackout: if (PowerWait <= 0.f) Fx(ESound::PowerOff, C(E.What) == C::Blackout ? nullptr : P); PowerWait = 0.4f; if (C(E.What) == C::LightsGone) Guard_("dark", E); return true;
		case C::LightsBack: Fx(ESound::PowerOn, P); Guard_("light", E); return true; case C::LeverPulled: Fx(ESound::Lever, P); return true; case C::Breach: Fx(E.Value <= 0.f ? ESound::Knock : E.Z > 2.5f ? ESound::WindowSmash : ESound::DoorKick, P); return true; // high up it is the skylight
		// drill, glass, bags, car
		case C::DrillPlaced: Fx(ESound::DrillPlace, P); return true; case C::DrillFixed: Fx(ESound::DrillFix, P); return true; case C::DrillDone: Sting_(ESting::Drill); Fx(ESound::DrillThrough, P); return true; case C::SafeOpen: Fx(ESound::SafeOpen, P); return true;
		case C::GlassSmash: if (E.Z < 2.5f) Fx(ESound::CounterSmash, P); Mix.Hush(0.7f, 0.6f, 1.f, 0.3f); return true; case C::FrontSmashed: Fx(ESound::DoorKick, P); Fx(ESound::WindowSmash, P); Mix.Hush(0.7f, 0.6f, 1.f, 0.3f); return true;
		case C::BagReady: Fx(ESound::BagTake, nullptr); return true; case C::BagUp: Fx(ESound::BagTake, Own); return true; case C::BagThrown: Fx(ESound::BagThrow, Own); return true; case C::BagLands: Fx(ESound::BagLand, P); return true; case C::BagLoaded: Sting_(ESting::Bag); Fx(ESound::BagLoad, P); return true;
		case C::PageFound: Sting_(ESting::Page); Fx(ESound::Paper, nullptr); return true; case C::TookLoot: Fx(ESound::Loot, nullptr); return true; case C::KeyTaken: Fx(ESound::Key, nullptr); return true;
		case C::CarHere: Fx(ESound::CarHorn, P); return true; case C::CarLeaves: Fx(ESound::CarStart, P); return true; case C::OutOfCar: Fx(ESound::CarDoor, nullptr); return true;
		// the shop
		case C::ClockPunched: Fx(ESound::PunchClock, P); return true; case C::ExchangeRings: case C::PhoneRings: Phone = 14.f; PhoneAt = At; PhoneNext = 0.f; return true; case C::PhoneTaken: Phone = 0.f; Fx(ESound::PhoneUp, P); return true;
		case C::CivTied: Fx(ESound::Rope, nullptr); return true; case C::IShout: { bool bNear = false; for (const nrg::Person& Q : S.People) bNear |= !Q.bWalker && (Q.Id < 100 || (Q.Id >= 200 && Q.Id < 400)) && Q.Health > 0.f && std::hypot(Q.X - S.X, Q.Y - S.Y) < 9.f; Mix.Speak("wren", bNear ? "shout_cop" : "shout_civ", nullptr); return true; }
		case C::CivScream: Mix.Speak(Woman(S, E.Who) ? "woman" : "man", "scream", P, E.Who); return true; case C::CivPhones: Mix.Speak("man", "run", P, E.Who); return true; case C::CivHurt: Fx(ESound::Fall, P, 0.8f); return true;
		case C::GoesLoud: Sting_(ESting::Loud); return true; case C::ShopCloses: Fx(ESound::Key, P); return true;
		case C::AmmoTaken: case C::CrateUsed: Fx(ESound::Ammo, nullptr); return true; case C::BagUsed: Fx(ESound::Doctor, nullptr); return true; case C::Deployed: Fx(ESound::Place, P); return true; case C::ShutterUp: { const Spot Q{2.f, 0.f, 1.2f}; Fx(ESound::Shutter, &Q); return true; } case C::BatteryCut: case C::WireCut: Fx(ESound::Snip, nullptr); return true;
		case C::DoorOpen: Fx(ESound::Door, P); return true; case C::DoorShut: Fx(ESound::Shut, P); return true; case C::WayOpen: Fx(ESound::Snap, P); return true;
		case C::BellRings: Bell = true; return true; case C::BellStops: Bell = false; return true; case C::DialTick: Fx(ESound::Tick, nullptr); return true; case C::DialGate: Fx(ESound::Gate, nullptr); return true; case C::DialSlip: Fx(ESound::Slip, nullptr); return true; case C::Click: Fx(ESound::Click, nullptr); return true;
		case C::TrainComes: { const Spot Q{Rail, Mix.Ear.Y + 60.f, 7.f}; Fx(ESound::Whistle, &Q); return true; }
		// the watchman, quiet
		case C::Hum: Guard_("idle", E); return true; case C::Huh: Guard_("huh", E); return true; case C::GoLook: Guard_("look", E); return true; case C::AllClear: Guard_("clear", E); return true; case C::Search: Guard_("search", E); return true; case C::Spotted: Guard_("spot", E); return true; case C::Lost: Guard_("lost", E); return true; case C::Phoning: Fx(ESound::Dialphone, P); Guard_("phone", E); return true;
		case C::LineDead: Guard_("dead", E); return true; case C::FoundOpen: Guard_("open", E); return true; case C::FoundBody: Guard_("body", E); return true; case C::Waking: Guard_("wake", E); return true;
		case C::Hit: Mix.Impact(ESound::HitFlesh, P, 0.8f); Fx(ESound::Punch, P); return true; case C::PlayerHit: Fx(ESound::Hurt, nullptr); return true; case C::Parried: case C::Blocked: Fx(ESound::Block, P); return true; case C::Countered: Fx(ESound::Counter, P); return true; case C::Shoved: Fx(ESound::Punch, P); return true; case C::GuardDown: Fx(ESound::Fall, P); return true;
		// the crew's own talk, gadgets, moving
		case C::CrewSays: Crew_(E); return true;
		case C::GadgetPlaced: { const int K = int(E.Value); const bool bThrow = K == 1 || K == 2 || K == 3 || K == 6; Fx(bThrow ? ESound::BagThrow : ESound::Place, nullptr); const float D = std::hypot(E.X - S.X, E.Y - S.Y); if (bThrow) Flying.push_back({K, At, 0.1f + Clip(D * 0.075f, 0.16f, 0.5f)}); return true; }
		case C::GadgetFired: Works_(int(E.Value), At); return true;
		case C::Land: Foot_(S, nullptr, 1.f, true); return true; case C::Slide: Fx(ESound::Slide, nullptr); Foot_(S, nullptr, 0.6f, true); return true; case C::Climb: Fx(ESound::Vault, nullptr); Foot_(S, nullptr, 0.5f, false); return true;
		// the specialists: each comes with a sound of his own, and for a moment everything else steps back
		case C::SpecialComes: Comes_(nr::EKind(int(E.Value)), At, E.Who); return true;
		case C::SpecialActs: Acts_(nr::EKind(int(E.Value)), At); return true;
		case C::SquadTurns: { static constexpr Spot Front{2.2f, -4.f, 1.6f}, Rear{0.f, 13.f, 1.6f}; const bool bBoth = E.Value >= 1.5f; Mix.Play(ESound::PoliceWhistle, bBoth ? &Front : P, {0.7f, 0.94f, 0.f, 25.f}); if (bBoth) Mix.Play(ESound::PoliceWhistle, &Rear, {0.7f, 1.06f, 0.45f, 25.f}); if (E.Value >= .5f) Mix.Speak("cop", "flank", bBoth ? &Rear : P); return true; } // one whistle, or one answers the other from behind the house
		case C::PoliceCalled: if (E.Who < 200) return true; if (E.Value < .5f) { Fx(ESound::PhoneUp, P); Mix.Play(ESound::Dialphone, P, {1.3f, 1.f, 0.35f}); } else { Fx(ESound::Click, P); Mix.Play(ESound::SirenBlip, P, {0.9f, 0.9f, 0.8f, 40.f}); } return true; // an officer at the call box: he begins, he is through
		case C::MateUp: if (LastOne(S, E.Who)) { Sting_(ESting::Rise); Fx(ESound::Revive, P, 1.5f); } return true; // else they say it themselves
		case C::StaffAlarm: Mix.Play(ESound::Gate, P, {1.2f, 1.7f}); Mix.Play(ESound::Gate, P, {1.2f, 1.7f, 0.16f}); return true; // the bell on the counter, struck twice
		case C::WayBlocked: if (int(E.Value) == 3) { Fx(ESound::SirenBlip, P); Mix.Play(ESound::PoliceWhistle, P, {0.8f, 1.f, 0.5f}); } else Fx(ESound::CarHorn, P); return true; case C::CarFar: Fx(ESound::CarHorn, P); Mix.Play(ESound::CarHorn, P, {0.8f, 1.f, 0.5f}); return true; // Augie at the wheel
		case C::WayClear: if (int(E.Value) == 3) Mix.Play(ESound::CarHorn, P, {0.8f, 1.05f}); else if (int(E.Value) == int(nr::EBar::Van)) Fx(ESound::Bump, P); else Fx(ESound::Snap, P); return true; case C::NotByDay: Fx(ESound::Deny, nullptr); return true;
		default: return Quiet_(C(E.What));
		}
	}
	static bool LastOne(const nrg::State& S, int Who) { if (S.Down <= 0.f) return false; for (int K = 0; K < 3; ++K) if (100 + K != Who && S.Crew[K].Health > 0.f && nr::EMate(int(S.Crew[K].Task)) != nr::EMate::Arrested) return false; return true; } // everybody lay, he is the one who got up
	// Cues that nobody hears, each for a reason.
	static bool Quiet_(nr::EJobCue C_) {
		using C = nr::EJobCue; switch (C_) {
		case C::GunShot: return true;                                                                      // Shot says it better
		case C::NearMiss: return true;                                                                     // the bullet that passes is made in Gun
		case C::PoliceHere: case C::StreetSees: case C::StreetAlarm: case C::StaffOnly: case C::PatrolmanSent: case C::ClockSoon: case C::ClockMissed: case C::EnoughBags: case C::AllBags: case C::CarComing: case C::CarCalled: case C::BoxCar: return true; // words on the screen, or somebody of the crew says it
		case C::SmokeUp: case C::GasUp: return true;                                                       // GadgetFired hisses, the cloud goes on as a loop
		case C::RainStops: case C::RainBack: case C::TrainGone: return true;                               // follows the state
		case C::DrillJams: case C::DrillStops: case C::DrillRuns: return true;                             // the drill changes its own voice
		case C::WaveStart: case C::WaveEnd: case C::WaveBroken: case C::PushStarts: case C::PushLull: case C::JobPaid: case C::JobLost: case C::Escaped: case C::Caught: return true; // the band
		case C::CopTell: return true;                                                                      // a tell for the eye only, as in the browser
		case C::MateBack: case C::Traded: case C::Courage: case C::StoodUp: return true;  // they say it themselves, or steps follow
		case C::CivDown: case C::CivRuns: case C::CivTells: return true;                                   // no voices recorded yet
		case C::BribeWorks: case C::SkillWorks: return true;                                               // step 2: silent until they have a sound
		default: return false; }
	}

	// ---- the streets ----
	bool OnDrive(const nrg::Event& E) {
		using C = nr::EDriveCue; const Spot At{E.X, E.Y, 1.f}; const Spot* P = &At; const float D = Mix.Dist(At); if (D > 70.f) return true; const auto Fx = [&](ESound What, float Gain = 1.f) { Mix.Play(What, P, {Gain}); };
		switch (C(E.What)) {
		case C::GearShift: Fx(ESound::Gear); return true; case C::Skid: Fx(ESound::Screech); return true; case C::Kerb: Fx(ESound::Bump); return true; case C::Horn: Fx(ESound::CarHorn, 0.6f); return true; case C::Honk: Fx(ESound::CarHorn); return true; case C::CarDoor: Fx(ESound::CarDoor); return true; case C::EngineStart: Fx(ESound::CarStart); return true; case C::Whistle: Fx(ESound::PoliceWhistle); return true;
		// the hunt
		case C::HuntStage: case C::NearlyFree: case C::CarForgotten: return true; // the band and the words on the screen
		case C::HuntOver: Mix.Play(ESound::Objective, nullptr); return true; case C::HideIn: Mix.Play(ESound::Door, nullptr, {0.5f, 0.8f}); return true; case C::HideOut: Mix.Play(ESound::Door, nullptr, {0.5f, 0.95f}); return true;
		case C::HideChecked: Fx(ESound::BootStone, 2.f); Mix.Play(ESound::BootStone, P, {2.f, 1.f, 0.5f}); return true; case C::HideFound: Fx(ESound::PoliceWhistle); return true;
		case C::CarKnown: Fx(ESound::SirenBlip); return true; case C::Surrounded: if (E.Value < 3.f) { Fx(ESound::Rope, 1.6f); Mix.Play(ESound::Hurt, nullptr, {0.7f}); } else { Fx(ESound::PoliceWhistle); Mix.Play(ESound::CarDoor, P, {1.f, 1.f, 0.35f}); } return true; // a hand on his coat, or a ring of them round him
		case C::PhoneRings: Fx(ESound::Ring); return true; case C::PhoneAnswered: Fx(ESound::PhoneUp); return true; case C::SawhorseBreaks: Fx(ESound::HitWood); Fx(ESound::Drop); return true; case C::TwoKnocks: Fx(ESound::Knock); return true; case C::ClockChimes: Fx(ESound::Gate); return true; case C::SignalChange: Fx(ESound::Click); return true;
		case C::CrashWall: case C::CrashCar: if (D < 40.f) { Fx(ESound::Crash, Clip(E.Value / 10.f, 0.2f, 1.2f)); if (D < 12.f) Mix.Hush(0.7f, 0.6f, 1.f, 0.3f); } return true; case C::CarHit: if (D < 25.f) Mix.Impact(ESound::HitSteel, P); return true; case C::CarDead: Fx(ESound::PowerOff, 0.6f); return true; case C::SquadWrecked: Fx(ESound::Crash, 0.7f); return true; case C::CarSmokes: Fx(ESound::Smoke, 0.7f); return true;
		case C::OfficerFires: case C::CrewFires: { const Spot Q{E.X, E.Y, 1.3f}, To = Mix.Ear; Mix.Gun(0, &Q, &To, false, C(E.What) == C::OfficerFires, 3000 + E.Who); return true; }
		case C::PersonHit: case C::RunOver: Fx(ESound::Bump); Fx(ESound::Fall); return true; case C::SirenOn: Fx(ESound::SirenBlip); return true; case C::Arrested: Fx(ESound::Cuffs); return true; case C::CallBox: Fx(ESound::PhoneUp); return true;
		case C::ScoreTake: Fx(ESound::Coins); return true; case C::ScoreDone: Fx(ESound::Loot); return true; case C::MysteryStep: Fx(ESound::Pick); return true; case C::MysteryWrong: Mix.Play(ESound::Deny, nullptr); return true; case C::SecretFound: Mix.Play(ESound::Objective, nullptr); return true; case C::TruckStops: Fx(ESound::Screech, 0.4f); return true; case C::TruckLeaves: Fx(ESound::CarStart); return true;
		case C::CrewRuns: RunWho = std::clamp(E.Who, 0, 3); RunFor = RunWho ? 4.2f : 0.f; RunAt = At; RunFoot = 0; RunIn = 0.3f; if (RunWho) { Fx(ESound::CarDoor); if (!(RunWho > 1 && Mix.Speak("sal", "go", &At, 101))) Mix.Speak("dot", "go", &At, 100); } return true; // doors, a shout, then their feet
		case C::PocketFull: Mix.Play(ESound::Coins, nullptr, {0.5f, 0.86f}); Mix.Play(ESound::BagTake, nullptr, {0.35f, 1.3f, 0.12f}); return true; // into the coat
		case C::PocketEmpty: Mix.Play(ESound::BagTake, nullptr, {0.35f, 1.1f}); Mix.Play(ESound::Coins, nullptr, {0.55f, 0.72f, 0.18f}); return true; // out of it again, a tone lower
		default: return Silent_(C(E.What));
		}
	}
	static bool Silent_(nr::EDriveCue C_) {
		using C = nr::EDriveCue; switch (C_) {
		case C::EngineStop: case C::SirenOff: return true;                                                 // the loops end by themselves
		case C::CarTaken: case C::OfficerOut: case C::ForcedOut: return true;                              // the door is heard
		case C::PersonDives: case C::PersonScreams: case C::PersonGreets: case C::PersonCalls: case C::CallDone: case C::CallStopped: return true; // no voices recorded yet
		case C::HeatUp: case C::HeatDown: case C::OutOfSight: case C::SeenAgain: case C::Tip: case C::SquadJoins: case C::RoadblockSet: case C::OfficerAims: case C::BoxedIn: case C::NotWhileSeen: case C::Delivered: case C::ScoreStart: case C::EyesAway: case C::EyesBack: case C::ScoreFailed: return true; // words on the screen; sirens and the band say the rest
		default: return false; }
	}
	bool OnOwn(const nrg::Moment& M, const nrg::Event& E) {
		using C = nrg::EOwn; const nrg::State& S = M.S; const Spot At{E.X, E.Y, E.Z + 0.1f};
		switch (C(E.What)) {
		case C::Begin: NewNight(); return true; case C::Step: Foot_(S, nullptr, E.Value, false); return true; case C::StepOther: { const nrg::Person* P = S.Find(E.Who); Foot_(S, &At, E.Value, P && P->Kind == nr::EKind::Bulldog); return true; }
		case C::Ordered: { static constexpr struct { nr::EOrder A; const char* B; } Use[] = {{nr::EOrder::Follow, "order_follow"}, {nr::EOrder::Hold, "order_hold"}, {nr::EOrder::TakeBag, "order_bag"}, {nr::EOrder::Revive, "order_revive"}, {nr::EOrder::Car, "order_car"}}; for (const auto& U : Use) if (int(U.A) == int(E.Value)) Mix.Speak("wren", U.B, nullptr); Mix.Play(ESound::Click, nullptr); return true; }
		case C::NoTool: Mix.Play(ESound::Deny, nullptr); return true; case C::Wait: Mix.Play(ESound::Click, nullptr, {0.5f}); return true; case C::Horn: Mix.Play(ESound::CarHorn, nullptr); return true;
		case C::Stage: case C::MyKill: case C::LetGo: case C::PadReady: case C::HomePlace: return true;   // the band; CopDown; the picture; words on the screen; phase 4 gives the places of the garage a voice
		case C::SceneStarts: case C::SceneEnds: case C::DayPart: case C::StoreOpens: return true; // the picture says it: the bars, the light, the card in the door
		case C::Slept: Mix.Play(ESound::Gate, nullptr, {0.5f, 0.8f}); Mix.Play(ESound::Gate, nullptr, {0.4f, 0.8f, 1.1f}); return true; case C::NotNow: Mix.Play(ESound::Deny, nullptr); return true;
		// money and the climb, made of what there is
		case C::MoneyIn: if (E.Who) Mix.Play(ESound::Coins, nullptr, {0.6f}); else for (int K = 0; K < 3; ++K) Mix.Play(ESound::Paper, nullptr, {0.55f - 0.1f * float(K), 1.15f + 0.1f * float(K), 0.11f * float(K)}); return true; // notes counted out, or coins
		case C::MoneyLost: case C::TinTaken: Mix.Play(ESound::Paper, nullptr, {0.5f, 0.75f}); Mix.Play(ESound::Drop, nullptr, {0.35f, 0.8f, 0.16f}); return true; case C::Costs: Mix.Play(ESound::Stamp, nullptr, {0.5f, 0.85f}); return true;
		case C::Cleaned: Mix.Play(ESound::Stamp, nullptr, {0.5f}); Mix.Play(ESound::Coins, nullptr, {0.5f, 1.f, 0.22f}); return true; case C::Bought: Mix.Play(ESound::Paper, nullptr, {0.5f, 1.15f}); Mix.Play(ESound::Coins, nullptr, {0.55f, 1.f, 0.14f}); return true;
		case C::TooDear: case C::Locked: Mix.Play(ESound::Knock, nullptr, {0.4f, 0.75f}); return true; case C::PartOff: case C::Fitted: return true; // the workbench is heard by the moment of the move
		case C::RankUp: Stings.push_back(ESting::Name); Mix.Play(ESound::Objective, nullptr, {0.6f}); return true; case C::HalfRank: case C::BondUp: Mix.Play(ESound::Objective, nullptr, {0.45f}); return true; case C::GoalDone: Mix.Play(ESound::Stamp, nullptr, {0.55f, 1.1f}); return true;
		case C::BondLow: Mix.Play(ESound::Back, nullptr, {0.6f, 0.8f}); return true; case C::HomeGrows: Mix.Play(ESound::Gate, nullptr, {0.6f, 0.9f}); return true; case C::GunGone: Mix.Play(ESound::Cuffs, nullptr, {0.6f}); return true; case C::GunBack: Mix.Play(ESound::Mech0, nullptr, {1.6f}); return true;
		case C::ShopFound: Mix.Play(ESound::Type, nullptr, {0.5f}); Mix.Play(ESound::Type, nullptr, {0.5f, 1.05f, 0.1f}); return true; case C::Gift: Mix.Play(ESound::Place, nullptr, {0.5f}); return true;
		case C::DeskOpen: case C::DeskShut: { const nrg::EDesk D = nrg::EDesk(int(E.Value)); const bool bIn = C(E.What) == C::DeskOpen; if (D == nrg::EDesk::Hardware) { Mix.Play(ESound::Plink, nullptr, {0.5f, 1.6f}); Mix.Play(ESound::Plink, nullptr, {0.35f, 1.9f, 0.09f}); } /* the bell of the door */ else if (D == nrg::EDesk::GunSeller && bIn) for (int K = 0; K < 2; ++K) Mix.Play(ESound::Knock, nullptr, {0.5f, 1.1f, 0.16f * float(K)}); else if (D == nrg::EDesk::Scrapyard) Mix.Play(ESound::HitSteel, nullptr, {0.25f, 0.7f}); else if (D == nrg::EDesk::Safe) Mix.Play(bIn ? ESound::SafeOpen : ESound::Shut, nullptr, {0.5f}); else Mix.Play(ESound::Paper, nullptr, {bIn ? 0.5f : 0.35f, bIn ? 1.f : 0.85f}); return true; }
		case C::RangeHit: Mix.Play(ESound::HitSteel, nullptr, {1.f, 1.25f, 0.03f}); return true;
		default: return false; }
	}

private:
	struct Rolling { int Id; Spot At; float Left; }; struct Tool { int Kind; Spot At; float Left; float Tick = 0.f; };
	nrg::EScreen Was = nrg::EScreen::Opening; bool Bell = false; float RunFor = 0.f, RunIn = 0.f; int RunWho = 0, RunFoot = 0; Spot RunAt{}; float OpenAt = -1.f, Phone = 0.f, PhoneNext = 0.f, CopWait = 0.f, WallWait = 0.f, PowerWait = 0.f, PumpIn = -1.f, ReloadIn = -1.f, Time = 0.f, BoltWas = 0.f, BoltIn = -1.f, NoBolt = 0.f, SceneIn = 9.f, Rail = 53.f; int PumpGun = 0, ReloadGun = 0; bool bMatWas = false; double MatT = 0.; Spot PhoneAt; std::vector<Rolling> Squad; std::vector<Tool> Flying, Lying; float MaskFor = 0.f; int MaskWho = -1; Spot MaskAt;
	static bool Same(const char* A, const char* B) { return std::strcmp(A, B) == 0; } static bool Woman(const nrg::State& S, int Id) { const nrg::Person* P = S.Find(Id); return P && P->Kind == nr::EKind::Woman; }

	void Leave_() { Mix.Reset(); Squad.clear(); Flying.clear(); Lying.clear(); MaskFor = 0.f; Bell = false; Phone = 0.f; PumpIn = ReloadIn = -1.f; }
	void Foot_(const nrg::State& S, const Spot* P, float Loud, bool bHeavy) { const nrg::EUnder U = P ? S.Under(P->X, P->Y) : S.Under(); static constexpr ESound Bare[] = {ESound::StepStone, ESound::StepWet, ESound::StepWood, ESound::StepTile}; Mix.Foot(P, Loud, Bare[int(U)], bHeavy); }
	void Cop_(const char* Use, const nrg::Event& E) { if (CopWait > 0.f) return; const Spot At{E.X, E.Y, 1.6f}; CopWait = 5.f + 4.f * Mix.Roll(); Mix.Speak("cop", Use, &At, E.Who); }
	void Guard_(const char* Use, const nrg::Event& E) { if (E.Who < 1 || E.Who > 99) return; const Spot At{E.X, E.Y, 1.6f}; if (E.Who % 2 == 0 && Mix.Speak("dobbs", Use, &At, E.Who)) return; Mix.Speak("sully", Use, &At, E.Who); }
	void Crew_(const nrg::Event& E) {
		using L = nr::ELine; const char* Use = nullptr; switch (L(int(E.Value))) {
		case L::Following: Use = "ack_follow"; break; case L::Holding: Use = "ack_hold"; break; case L::GotBag: Use = "bag_take"; break; case L::BagIn: Use = "bag_loaded"; break; case L::ComingForYou: Use = "wren_down"; break; case L::YouAreUp: Use = "up"; break; case L::NeedHelp: Use = "down"; break; case L::DrillJammed: Use = "drill_jam"; break; case L::DrillFixed: Use = "drill_fixed"; break; case L::NoPower: Use = "power_cut"; break; case L::HalfWay: Use = "drill_half"; break; case L::AlmostThere: Use = "drill_near"; break; case L::SafeIsOpen: Use = "drill_done"; break;
		case L::SeeRiot: Use = "riot"; break; case L::SeeBulldog: Use = "bulldog"; break; case L::SeeGasser: Use = "gasser"; break; case L::SeeLineman: Use = "lineman"; break; case L::SeeMarksman: Use = "marksman"; break; case L::TheyCome: Use = "wave_start"; break; case L::TheyRest: Use = "wave_end"; break; case L::Gas: Use = "gas"; break; case L::CarSoon: Use = "car_call"; break; case L::CarHere: Use = "car_here"; break; case L::LetsGo: Use = "go"; break; case L::EnoughToGo: Use = "bag_last"; break; case L::TheyHurtYou: Use = "hurt"; break; case L::Behind: Use = "squad"; break;
		case L::MasksOn: Use = "mask"; break; case L::GoingLoud: Use = "loud"; break; case L::ClockSoon: Use = "clock"; break; case L::NiceShot: Use = "kill"; break; case L::TakeTheHostage: Use = "hostage"; break; case L::OneTaken: Use = "trade"; break; case L::BackAgain: Use = "revived"; break; default: break; } // the others have no lines in lines.json
		static constexpr const char* Who[] = {"dot", "sal", "augie"}; const int K = E.Who - 100; const Spot At{E.X, E.Y, 1.6f}; if (Use && K >= 0 && K < 3) Mix.Speak(Who[K], Use, &At, E.Who);
	}
	void Works_(int K, const Spot& At) { if (K == 2 || K == 6) Mix.Play(ESound::Smoke, &At); else if (K == 7) Mix.Play(ESound::Trap, &At); else Mix.Play(ESound::Place, &At); if (K < 2) Mix.Impact(ESound::HitSteel, &At, 0.6f); static constexpr float Stay[] = {1.5f, 5.f, 11.f, 9.f, 1.5f, 0.8f, 8.f, 1.5f}; if (K == 1 || K == 3) Lying.push_back({K, At, Stay[K]}); }

	// ---- the specialists. Made of sounds that are there; twice as loud, because everything else is half as loud for a moment ----
	static constexpr float Heard_ = 14.f; // metres from which one of them is as loud as beside him, less behind walls
	void Comes_(nr::EKind K, const Spot& At, int Who) {
		const auto S = [&](ESound What, float Gain, float Pitch, float In) { Mix.Play(What, &At, {Gain * 2.f, Pitch, In, Heard_, 0.5f, 8.f}); }; if (K != nr::EKind::Gasser && K != nr::EKind::Lineman && K != nr::EKind::Marksman && K != nr::EKind::Bulldog) return; Mix.Hush(0.5f, 0.5f, 0.5f, 0.6f);
		if (K == nr::EKind::Gasser) { S(ESound::HitGlass, 0.55f, 1.55f, 0.f); S(ESound::HitGlass, 0.45f, 1.8f, 0.17f); MaskFor = 2.9f; MaskWho = Who; MaskAt = At; } // two bottles touch, then his breath in the mask
		else if (K == nr::EKind::Lineman) { S(ESound::Key, 1.f, 0.72f, 0.f); S(ESound::HitSteel, 0.35f, 1.5f, 0.14f); S(ESound::Cuffs, 0.8f, 0.85f, 0.30f); S(ESound::HitSteel, 0.30f, 1.8f, 0.52f); } // pliers and hooks on his belt
		else if (K == nr::EKind::Marksman) { S(ESound::Rl3Bolt, 1.25f, 0.9f, 0.1f); } // one bolt, and nothing else
		else for (int N = 0; N < 4; ++N) { const float T = 0.52f * float(N); S(ESound::BootMetal, 1.3f, 0.58f, T); S(ESound::HitArmour, 0.4f, 0.55f, T + 0.07f); S(ESound::Fall, 0.35f, 0.6f, T); } // plates on a man who is in no hurry
	}
	void Acts_(nr::EKind K, const Spot& At) {
		const auto S = [&](ESound What, float Gain, float Pitch, float In) { Mix.Play(What, &At, {Gain, Pitch, In, Heard_, 0.4f, 7.f}); };
		if (K == nr::EKind::Gasser) { S(ESound::Snap, 0.8f, 1.2f, 0.f); S(ESound::Swing, 0.9f, 0.7f, 0.25f); } else if (K == nr::EKind::Lineman) { S(ESound::Snip, 1.4f, 0.8f, 0.f); S(ESound::Snip, 1.2f, 0.85f, 0.4f); } else if (K == nr::EKind::Marksman) { S(ESound::Tick, 1.6f, 1.9f, 0.f); } else if (K == nr::EKind::Bulldog) { S(ESound::Rl2Close, 1.5f, 0.7f, 0.f); S(ESound::HitArmour, 0.5f, 0.5f, 0.2f); }
	}
	// ---- the guns: what loading sounds like, and the workbench ----
	struct Load { ESound Out, In, Close; float High; };
	static constexpr Load Loads[] = {{ESound::Rl0Out, ESound::Rl0In, ESound::Rl0Close, 1.f}, {ESound::Rl1Shell, ESound::Rl1Shell, ESound::Rl1Pump, 1.f}, {ESound::Rl2Out, ESound::Rl2In, ESound::Rl2Close, 1.f}, {ESound::Rl3Bolt, ESound::Rl3In, ESound::Rl3Bolt, 1.f},
		{ESound::Rl2Out, ESound::Rl2In, ESound::Rl2Close, 1.28f}, {ESound::Rl2Out, ESound::Rl2In, ESound::Rl2Close, 1.1f}, {ESound::Rl0Out, ESound::Rl1Shell, ESound::Rl0Close, 0.82f}, {ESound::Rl3In, ESound::Rl2In, ESound::Rl2Close, 0.95f}};
	int Gun_(const nrg::State& S) const { return std::clamp(Shown >= 0 ? Shown : int(S.Gun), 0, int(std::size(Loads)) - 1); }
	// One piece of a gun is changed: loosened, laid on the mat, the new one taken, put on, pressed home. The moments are those of the hands (nrh::Bench). Everything is made of sounds that are there.
	void Bench_() {
		const Spot At{-74.8f, 21.3f, 1.f}; const auto S = [&](ESound What, float Gain, float High) { Mix.Play(What, &At, {Gain, High, 0.f, 4.f, 0.5f, 4.f}); };
		if (Mat.bOpen != bMatWas) { bMatWas = Mat.bOpen; S(ESound::Counter, Mat.bOpen ? 0.6f : 0.7f, Mat.bOpen ? 0.9f : 1.05f); MatT = 0.; }
		if (!Mat.bOpen || Mat.Slot < 0) { MatT = 0.; return; } if (Mat.T < MatT) MatT = Mat.T; const double From = Mat.T - MatT > 0.25 ? Mat.T - 0.01 : MatT; MatT = Mat.T; const auto Now = [&](double T) { return From < T && Mat.T >= T; }; // cut short: only the end is heard
		const Load& L = Loads[std::clamp(Mat.Gun, 0, int(std::size(Loads)) - 1)]; const bool bOne = Mat.Gun == 0 || Mat.Gun == 6; // these two break open
		if (Now(1.08)) { S(ESound::Place, Mat.Slot == 1 ? 0.5f : 0.9f, Mat.Slot == 1 ? 1.5f : Mat.Slot == 3 ? 0.8f : 1.1f); } if (Now(1.40)) S(ESound::Click, 0.35f, 0.8f); // laid aside, the new one taken
		switch (Mat.Slot) {
		case 0: if (Now(0.32)) S(ESound::DrillFix, 0.55f, 0.95f); if (Now(1.84)) S(ESound::DrillFix, 0.5f, 1.1f); if (Now(2.22)) S(ESound::Rl0Close, 0.8f, 0.8f); break; // barrel: a thread
		case 1: for (double T : {0.32, 0.44, 0.56}) if (Now(T)) S(ESound::Tick, 1.3f, 0.8f); for (double T : {1.92, 2.04, 2.14}) if (Now(T)) S(ESound::Tick, 1.3f, 0.95f); if (Now(2.24)) S(ESound::Click, 1.1f, 1.15f); break; // sight: a small screw
		case 2: if (Now(0.34)) S(bOne ? ESound::Rl0Close : L.Out, 0.9f, L.High); if (Now(2.10)) S(bOne ? ESound::Rl1Shell : L.In, 1.f, L.High); if (Now(2.24)) S(bOne ? ESound::Rl0Close : ESound::Click, 0.9f, L.High); break; // magazine
		case 3: if (Now(0.34)) S(ESound::HitWood, 0.22f, 1.35f); if (Now(2.20)) S(ESound::HitWood, 0.3f, 0.95f); if (Now(2.30)) S(ESound::Click, 0.8f, 0.85f); break; // grip or stock: wood
		default: if (Now(0.34)) S(ESound::Rl2Close, 0.6f, 1.2f * L.High); if (Now(1.92)) S(ESound::Rl3In, 0.6f, 1.1f); if (Now(2.24)) S(ESound::Rl2Close, 0.75f, L.High); if (Now(2.62)) S(ESound::Dry, 0.8f, 1.f); break; // action: he tries it
		}
		if (Now(2.44)) Mix.Play(ESound::Pick2, nullptr, {0.6f}); // the paper card says: done
	}
	void Later_(const nrg::Moment& M, float W) { // what comes a moment after its cause
		if (MaskFor > 0.f) { MaskFor -= W; if (const nrg::Person* P = M.S.Find(MaskWho)) MaskAt = {P->X, P->Y, P->Z + 1.6f}; const float T = 2.9f - MaskFor - 0.35f, Beat = std::fmod(std::max(0.f, T), 1.25f) / 1.25f, Air = T < 0.f ? 0.f : Beat < 0.42f ? std::sin(Beat / 0.42f * 3.1416f) : Beat > 0.5f && Beat < 0.95f ? 0.7f * std::sin((Beat - 0.5f) / 0.45f * 3.1416f) : 0.f; if (MaskFor > 0.f) Mix.Loop(31, ESound::LGas, &MaskAt, 3.2f * Air + 0.004f, Beat < 0.46f ? 0.62f : 0.48f, 0.05f, 0.04f, Beat < 0.46f ? 1300.f : 800.f, 7.f, 0.3f); else Mix.Off(31, 0.2f); } // in, out, in, out
		if (PumpIn >= 0.f && (PumpIn -= W) < 0.f) { PumpIn = -1.f; if (M.S.ReloadLeft <= 0.f) Mix.Play(PumpGun == 1 ? ESound::Rl1Pump : ESound::Rl3Bolt, nullptr); Mix.Shell(PumpGun, M.S.Inside()); }
		if (ReloadIn >= 0.f && (ReloadIn -= W) < 0.f) { ReloadIn = -1.f; if (M.S.ReloadLeft > 0.f) Mix.Play(Loads[ReloadGun].In, nullptr, {1.f, Loads[ReloadGun].High}); }
		if (RunFor > 0.f) { RunFor -= W; if ((RunIn -= W) < 0.f) { const int K = RunFoot++ % RunWho; const float Gone = 4.2f - RunFor, A = 2.1f * float(K); RunIn += 0.27f / float(RunWho); const Spot At{RunAt.X + 5.5f * Gone * std::cos(A), RunAt.Y + 5.5f * Gone * std::sin(A), 0.1f}; Foot_(M.S, &At, 0.95f, false); } } // his partners run off on three sides
		Bench_();
		for (float* T : {&CopWait, &WallWait, &PowerWait}) *T = std::max(-0.01f, *T - W); for (Tool& T : Flying) if ((T.Left -= W) <= 0.f) { Mix.Play(ESound::Drop, &T.At, {0.5f}); } Flying.erase(std::remove_if(Flying.begin(), Flying.end(), [](const Tool& T) { return T.Left <= 0.f; }), Flying.end());
		for (Tool& T : Lying) { T.Left -= W; if ((T.Tick -= W) <= 0.f) { T.Tick = T.Kind == 1 ? 0.22f : 0.5f; Mix.Play(T.Kind == 1 ? ESound::Gate : ESound::Tick, &T.At); } } Lying.erase(std::remove_if(Lying.begin(), Lying.end(), [](const Tool& T) { return T.Left <= 0.f; }), Lying.end());
	}

	// Rain by what is above one's head, the city, the train, the lamps.
	void Air_(float Rain, float Train, float Traffic, bool bIn, float Power, float Sky, int Cover) { // Cover: 0 open, 1 tin, 2 cloth, 3 behind a window, 4 a hall under a tin roof
		const auto A = [&](int Key, ESound What, float G, float Pitch = 1.f, float Glide = 0.5f, float Dull = 20000.f) { if (G > 0.003f) Mix.Loop(Key, What, nullptr, G, Pitch, Glide, 0.06f, Dull, -1.f, 1.f); else Mix.Off(Key, 1.2f); }; const float R = Clip(Rain), Sk = Clip(Sky); const bool bShut = bIn || Cover >= 3;
		A(10, ESound::LRainRoad, R * (bShut ? 0.2f + Sk * 0.14f : Cover ? 0.55f : 0.8f) + 0.02f, 1.f, 0.5f, bShut ? 900.f + Sk * 1200.f : 12000.f); A(11, ESound::LRainTin, R * (Cover == 1 ? 0.85f : Cover == 4 ? 0.6f : bIn ? 0.3f : 0.f)); A(12, ESound::LRainGlass, R * (Cover == 3 ? 0.5f : bIn ? 0.1f + Sk * 0.75f : 0.f)); A(13, ESound::LRainCloth, Cover == 2 ? R * 0.85f : 0.f);
		A(14, ESound::LTrain, Clip(Train) * (bShut ? 0.75f : 1.f), bShut ? 0.97f : 1.f, 1.3f); A(15, ESound::LCity, Traffic * (bShut ? 0.35f : 1.f)); A(16, ESound::LHum, Power > 0.f && bIn ? 1.f : 0.f, 1.f, 0.05f);
	}
	void Thunder_(float Dt, float Bolt, bool bMay, float Gain) { // some moments after the light. If the town makes no lightning, it still thunders now and then
		if (Bolt > 0.35f && BoltWas <= 0.35f && BoltIn < 0.f && NoBolt > 4.f) { BoltIn = 0.4f + 1.4f * Mix.Roll(); NoBolt = 0.f; } BoltWas = Bolt; NoBolt += Dt; if (NoBolt > 50.f && bMay) { BoltIn = 0.f; NoBolt = 10.f * Mix.Roll(); } if (BoltIn >= 0.f && (BoltIn -= Dt) < 0.f) { BoltIn = -1.f; if (bMay) Mix.Play(ESound::Thunder, nullptr, {Gain}); }
	}

	// Opening, title, board and newspaper.
	void Cover_(const nrg::Moment& M, float Bolt) {
		using nrg::EScreen; const EScreen Sc = M.Game.Screen; const float T = M.Game.Time; Mix.Ear = {M.View.Eye.X, M.View.Eye.Y, M.View.Eye.Z}; Mix.EarYaw = M.View.Eye.Yaw; Mix.Space = ESpace::Street; Mix.Health = 1.f; const bool bPage = Sc == EScreen::Board || Sc == EScreen::News;
		if (Sc == EScreen::Opening) { const auto At = [&](float When) { return OpenAt < When && T >= When; }; if (At(nrg::Rig::CoinLands)) { Mix.Play(ESound::Plink, nullptr); Mix.Play(ESound::Coin1, nullptr); } if (At(nrg::Rig::CoinLands + 0.55f)) { Mix.Play(ESound::Neon, nullptr); Mix.Play(ESound::Thunder, nullptr, {0.8f}); } if (At(13.49f)) Mix.Play(ESound::Thunder, nullptr); OpenAt = T; } else Thunder_(M.Dt > 0.f ? M.Dt : 1.f / 60.f, Bolt, true, bPage ? 0.35f : 0.8f);
		Air_(1.f, 0.f, 0.7f, false, 0.f, 0.f, bPage ? 3 : 0); Heat = 0.f; Wave = 1.f; bUrgent = false; Tune = Sc == EScreen::Opening ? T > nrg::Rig::CoinEnds ? EMusic::Title : EMusic::None : Sc == EScreen::Title ? EMusic::Title : Sc == EScreen::Board ? EMusic::Calm : M.Game.Paper.bPaid ? EMusic::Paid : EMusic::Lost;
	}

	// Everything that goes on while one plays.
	void GoOn_(const nrg::Moment& M, float Dt, float Bolt) {
		const nrg::State& S = M.S; Time += Dt; const bool bIn = S.Inside(), bCar = S.Driving(), bGray = S.Gray > 0.f, bHome = S.Garage(), bRoom = bIn || bHome; int Cover = bHome ? 4 : bCar ? 1 : 0; if (!Cover && !bIn) for (const Roof& R : Roofs) if (S.X > R.X0 && S.X < R.X1 && S.Y > R.Y0 && S.Y < R.Y1) { Cover = R.bTin ? 1 : 2; break; } for (const Roof& R : Roofs) if (R.bTin) { Rail = (R.X0 + R.X1) / 2.f; break; }
		if (bGray) Air_(0.f, 0.f, 0.1f, false, 0.f, 0.f, 0); else { Air_(S.Rain, S.Train, bRoom ? 0.2f : 0.7f, bIn, S.Power, S.Skylight, Cover); Thunder_(Dt, Bolt, S.Rain > 0.5f, bRoom ? 0.45f : bCar ? 0.6f : 0.8f);
			if ((SceneIn -= Dt) < 0.f) { SceneIn = 14.f + 26.f * Mix.Roll(); const float A = Mix.Roll() * 6.2831853f, X = Mix.Roll(), G = bRoom ? 0.45f : 1.f; const Spot P{Mix.Ear.X + std::cos(A) * 60.f, Mix.Ear.Y + std::sin(A) * 60.f, 4.f}; if (X < 0.3f) Mix.Play(ESound::Foghorn, &P, {G}); else if (X < 0.55f) Mix.Play(ESound::CarHorn, &P, {G * 0.5f, 0.9f + 0.2f * Mix.Roll(), 0.f, 14.f}); else if (X < 0.75f) Mix.Play(ESound::Dog, &P, {G}); } }
		// bell, telephone, drill, gas
		if (Bell) { const Spot P{0.f, 5.f, 2.6f}; Mix.Loop(4, ESound::LBell, &P, 1.f, 1.f, 0.01f); } else Mix.Off(4, 0.3f); if (nrt::Chanced.Is(nr::EChance::BoothRings) && nrt::Chanced.Choice < 0) { if (Phone <= 0.f) PhoneNext = 0.f; Phone = 1.f; PhoneAt = {8.9f, -2.95f, 1.5f}; } /* the booth, by chance */ if (Phone > 0.f) { Phone -= Dt; if ((PhoneNext -= Dt) <= 0.f) { PhoneNext = 5.f; if (Slot* R = Mix.Play(ESound::Ring, &PhoneAt)) R->Key = 5; } } else if (PhoneNext > 0.f) { PhoneNext = 0.f; Mix.Off(5, 0.08f); }
		Spot Drill{-2.9f, 10.05f, 1.f}; int Clouds = 0; for (const nrg::Thing& T : S.Things) { if (T.Kind == nr::EThing::Drill) Drill = {T.X, T.Y, T.Z}; if (T.Kind == nr::EThing::Gas && Clouds < 3) { const Spot P{T.X, T.Y, T.Z + 0.3f}; ++Clouds; Mix.Loop(20 + T.Id % 40, ESound::LGas, &P, 1.f, 1.f, 0.3f); } } const nr::EDrill Dr = S.DrillOf(); Mix.Drill(S.Over() ? 0 : Dr == nr::EDrill::Running ? 1 : Dr == nr::EDrill::Jammed ? 2 : Dr == nr::EDrill::NoPower ? 3 : 0, Drill, 0.6f + 0.4f * std::sin(Time));
		// sirens: the squad cars that roll up for nine seconds, and the nearest that hunts him
		for (Rolling& R : Squad) { R.Left -= Dt; for (const nrg::CarPic& C : S.Cars) if (C.Id == 10000 + R.Id) R.At = {C.X, C.Y, 1.5f}; if (R.Left > 0.f && &R - Squad.data() < 2) Mix.Siren(R.Id, R.At); } Squad.erase(std::remove_if(Squad.begin(), Squad.end(), [](const Rolling& R) { return R.Left <= 0.f; }), Squad.end());
		const nrg::CarPic* Near_[6] = {}; float Far[6] = {}; int N = 0; const nrg::CarPic* Hunt = nullptr; float HuntAt = 160.f * 160.f; for (const nrg::CarPic& C : S.Cars) { const float D = (C.X - Mix.Ear.X) * (C.X - Mix.Ear.X) + (C.Y - Mix.Ear.Y) * (C.Y - Mix.Ear.Y); if (!C.bJob && C.Has(nrg::CarSiren) && D < HuntAt) { Hunt = &C; HuntAt = D; } if (C.By == nr::EDriver::None || D > 2500.f) continue; int K = N < 6 ? N++ : 5; if (K == 5 && N == 6 && Near_[5] && D >= Far[5]) continue; while (K > 0 && Far[K - 1] > D) { Near_[K] = Near_[K - 1]; Far[K] = Far[K - 1]; --K; } Near_[K] = &C; Far[K] = D; }
		if (Hunt && !S.Over()) Mix.Siren(999, {Hunt->X, Hunt->Y, 1.5f}); int Full = 0; for (int K = 0; K < N; ++K) { const nrg::CarPic& C = *Near_[K]; const bool bOwn = bCar && C.Has(nrg::CarMine); const Spot P{C.X, C.Y, 0.6f}; Mix.Engine(C.Id, bOwn ? nullptr : &P, C.Rpm, std::fabs(C.Throttle), std::max(C.Slip, C.FrontSlip), std::fabs(C.Speed), bOwn, bOwn || Full++ < (bCar ? 1 : 2)); }
		// the band
		const nr::EWave Ph = S.PhaseOf(); const nr::EJobStage St = S.StageOf(); if (bGray) { Tune = EMusic::None; return; } using W = nr::EWave; using J = nr::EJobStage;
		Tune = St == J::Loud ? Ph == W::Assault || Ph == W::Push ? EMusic::Assault : Ph == W::Pause ? EMusic::Pause : EMusic::Warning : St == J::Getaway ? EMusic::Chase : St == J::Paid ? EMusic::Paid : St == J::Lost ? EMusic::Lost : S.Suspicion > 0.4f || (S.Watchman > 0.f && bIn) ? EMusic::Tense : EMusic::Calm;
		if (M.Game.Screen == nrg::EScreen::Roam && S.Drive.Heat > 0.f && St != J::Loud) { Tune = S.Drive.Heat >= 2.f ? EMusic::Chase : EMusic::Tense; } Heat = St == J::Getaway || M.Game.Screen == nrg::EScreen::Roam ? S.Drive.Heat / 4.f : Clip(S.Police / 8.f); Wave = std::max(1.f, S.Wave); bUrgent = (S.CarOf() == nr::ECarState::Here && S.Loaded >= S.Needed) || Ph == W::Push;
	}
};
} // namespace nra
