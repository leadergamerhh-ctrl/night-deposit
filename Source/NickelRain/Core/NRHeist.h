// Night Deposit core: one whole job at Moreau's Loans, from the rain outside to the getaway.
// Unreal, the browser playtest and the test bot all run this same file.
#pragma once
#include "NRGossip.h"
#include "NRRoom.h"
#include "NRSafe.h"
#include "NRSenses.h"
#include <set>

namespace nr {

enum class EWay : uint8_t { BackDoor, Skylight, Grate };
enum class EHardness : uint8_t { Easy, Normal, Hard };
enum class ETask : uint8_t { Patrol, Look, Search, Chase, Phone, Fuse, Down };
enum class EStage : uint8_t { Outside, Inside, Escaped, Caught };
enum class EAct : uint8_t { None, Enter, Leave, Lever, CutLine, OpenDoor, Safe, Loot, Takedown, StreetDoor };
enum class ECue : uint8_t { // what the player hears and sees; the view turns these into sound, subtitles and animation
	Hum, Huh, GoLook, AllClear, Search, Spotted, Lost, Phoning, LineDead, PoliceCalled, PoliceHere, LightsGone, LightsBack,
	FoundOpen, FoundBody, Waking, WindUp, Hit, Parried, Blocked, Countered, Shoved, GuardDown, PlayerHit, GunShot, Click,
	DialTick, DialGate, DialSlip, SafeOpen, TookLoot, WayOpen, DoorOpen, DoorShut, LeverPulled, WireCut,
	GadgetPlaced, GadgetFired, SmokeUp, GasUp, Coughing, RainStops, RainBack, TrainComes, TrainGone, Blackout, BellRings, BellStops, Escaped, Caught
};
struct Cue { ECue What; int Who = 0; Pt At; };

struct Tuning {
	int Guards = 1;
	float Sight = 1.f, Hearing = 1.f, Walk = 1.3f, Run = 4.1f, WindUp = 0.6f;
	float Linger = 1.f, WakeAfter = 100.f, PoliceAfter = 55.f;
	float BellRinging = 40.f, SharpEyes = 0.4f, CounterWindow = 0.24f; // SharpEyes: chance he notices how you got in
	int GuardToughness = 4, ThiefHealth = 4, Bullets = 3, SafeSlack = 1, Searches = 2; // Searches: hiding places he checks after the first look
	static Tuning For(EHardness H) {
		Tuning T;
		if (H == EHardness::Easy) { T.Sight = 0.75f; T.Hearing = 0.8f; T.WindUp = 0.75f; T.WakeAfter = 160.f; T.PoliceAfter = 85.f; T.Searches = 1; T.ThiefHealth = 5; T.Bullets = 4; T.GuardToughness = 3; T.BellRinging = 25.f; T.SharpEyes = 0.2f; T.CounterWindow = 0.32f; }
		if (H == EHardness::Hard) { T.Guards = 2; T.Run = 4.4f; T.WindUp = 0.5f; T.WakeAfter = 80.f; T.PoliceAfter = 40.f; T.Searches = 4; T.Linger = 1.5f; T.ThiefHealth = 3; T.Bullets = 2; T.SafeSlack = 0; T.BellRinging = 55.f; T.SharpEyes = 0.65f; T.CounterWindow = 0.2f; }
		return T;
	}
};

class Dice { // the same numbers on every machine
public:
	explicit Dice(uint32_t Seed) : S(Seed * 2654435761u + 0x9E3779B9u) { if (!S) S = 1; for (int K = 0; K < 4; ++K) Next(); }
	uint32_t Next() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return S; }
	float Unit() { return float(Next() >> 8) / 16777216.f; }
	float In(float A, float B) { return A + (B - A) * Unit(); }
	int Below(int N) { return int(Next() % uint32_t(N)); }
private:
	uint32_t S;
};

struct Guard {
	int Id = 0;
	Pt At, Face{0.f, -1.f};
	ETask Task = ETask::Patrol;
	Suspicion Mind;
	bool bPolice = false;
	int Toughness = 3;
	int Leg = 0;                 // next patrol stop
	float Wait = 0.f;
	std::vector<Pt> Path;
	Pt Interest;                 // where the trouble seems to be
	int SearchLeft = 0;
	float Unseen = 0.f;          // seconds since the thief was last in view
	float WindUp = 0.f, Recover = 0.f, Stagger = 0.f, Braced = 0.f;
	bool bAiming = false;
	float DownFor = 0.f;
	float SeenFace = 0.f;
	float SeenNow = 0.f;
	float DarkFor = 0.f;
	int FuseTrips = 0;
	bool bCalled = false;
	bool bSawThief = false;
	bool bFound = false;         // a colleague has seen him lying there
	bool bErrand = false;        // answering the telephone, not suspicious
	bool Up() const { return Task != ETask::Down; }
};

struct Thief {
	Pt At, Face{0.f, 1.f};
	bool bCrouched = false, bSprinting = false, bBlocking = false;
	float Speed = 0.f;
	int Health = 4, Bullets = 3, Cash = 0;
	float Stamina = 1.f, BlockAge = 9.f, Recover = 0.f, Stun = 0.f, GunOut = 0.f;
	EAct Busy = EAct::None;
	float BusyLeft = 0.f, BusyTotal = 1.f;
	int BusyWith = 0;
	std::vector<EGadget> Bag;
	int Marks = 0; // entries on the "seen by" sheet, for the results page
};

struct Offer { EAct Act = EAct::None; int With = 0; float Seconds = 0.f; };

class Heist {
public:
	Room Map;
	Tuning T;
	Thief Wren;
	std::vector<Guard> Guards;
	GadgetWorld Tools;
	SafeLock Safe;
	std::vector<bool> Taken;
	std::vector<Cue> Cues;       // cleared by the view after reading
	std::set<ECounter> Counters; // how this shop prepared, from the gossip net
	std::array<bool, 3> WayOpened{{false, false, false}};
	EStage Stage = EStage::Outside;
	EWay Way = EWay::BackDoor;
	bool bLineCut = false, bPoliceCalled = false, bRaining = true, bTrain = false, bSafeOpened = false, bBell = false;
	float Clock = 0.f, PoliceIn = 0.f;
	float DoorAt[3] = {-9.f, -9.f, -9.f}; bool DoorWas[3] = {}; // when each door last moved, whoever moved it
	std::vector<int> Combo;
	std::map<int, std::set<EFact>> Learned; // what each guard will talk about afterwards
	Pt Report; bool bReport = false;        // where somebody last saw or heard the thief; arriving police know this and nothing more
	bool bJob = false, bLoud = false;       // set by Job: it moves the thief and decides what the alarm brings; once loud it runs the people too

	static constexpr float SneakSpeed = 1.65f, WalkSpeed = 3.3f, SprintSpeed = 5.7f, Reach = 1.15f;
	static constexpr float EyeStanding = 1.62f, EyeSneaking = 0.98f;

	Heist(uint32_t Seed, EHardness H, std::vector<EGadget> Bag, std::set<ECounter> Prepared = {}) : T(Tuning::For(H)), Counters(std::move(Prepared)), Rng(Seed) {
		for (int K = 0; K < 3; ++K) Combo.push_back(Rng.Below(SafeLock::Numbers));
		for (int K = 1; K < 3; ++K) // neighbours too close together would be unfair to dial
			while (std::abs(Combo[size_t(K)] - Combo[size_t(K - 1)]) < 12 || std::abs(Combo[size_t(K)] - Combo[size_t(K - 1)]) > 88) Combo[size_t(K)] = Rng.Below(SafeLock::Numbers);
		if (Has(Bag, EGadget::Magnet)) MagnetSlack = 1;
		Safe = SafeLock(Combo, T.SafeSlack + MagnetSlack);
		Taken.assign(std::size(pawnshop::Loot), false);
		Wren.Bag = std::move(Bag); Wren.Health = T.ThiefHealth; Wren.Bullets = T.Bullets;
		const int N = T.Guards + (Counters.count(ECounter::PairedPatrols) ? 1 : 0);
		for (int K = 0; K < N; ++K) AddGuard(false, (Rng.Below(Stops) + K * (Stops / std::max(1, N))) % Stops);
		Tools.FuseBoxes[1] = Tools.FuseBoxes[2] = Map.Fuse();
		RainStopsAt = Rng.In(50.f, 140.f); TrainAt = Rng.In(15.f, 70.f);
		BlackoutAt = Rng.Unit() < 0.4f ? Rng.In(40.f, 120.f) : 1e9f;
		RingAt = Rng.Unit() < 0.6f ? Rng.In(25.f, 100.f) : 1e9f;
		ChooseWay(EWay::BackDoor);
	}

	// ---- what the thief can do ----
	void ChooseWay(EWay W) { if (Stage == EStage::Outside && Wren.Busy == EAct::None) { Way = W; Wren.At = Map.Nearest(ToPt(pawnshop::Ways[int(W)].Inside)); } }
	void Move(Pt Dir, float Dt, bool bSprint = false) {
		Wren.Speed = 0.f;
		const float L = Len(Dir);
		if (Stage != EStage::Inside || Wren.Stun > 0.f || L < 0.05f) return;
		if (Wren.Busy != EAct::None) Cancel();
		if (bSprint && Wren.Stamina <= 0.02f) bSprint = false;
		Wren.bSprinting = bSprint && !Wren.bBlocking;
		if (Wren.bSprinting) Wren.bCrouched = false;
		const float Top = Wren.bCrouched || Wren.bBlocking ? SneakSpeed : Wren.bSprinting ? SprintSpeed : WalkSpeed;
		const Pt To = Map.Slide(Wren.At, Norm(Dir) * (Top * std::min(1.f, L) * Dt));
		Wren.Speed = Dt > 0.f ? To.Dist(Wren.At) / Dt : 0.f;
		Wren.At = To;
	}
	// Unreal moves the body itself; it reports the result here.
	void SetBody(Pt At, float Speed, bool bCrouched, bool bSprinting) { Wren.At = At; Wren.Speed = Speed; Wren.bCrouched = bCrouched; Wren.bSprinting = bSprinting; if (Speed > 0.3f && Wren.Busy != EAct::None) Cancel(); }

	Offer Nearby() const {
		if (Stage == EStage::Outside) return {EAct::Enter, int(Way), EntrySeconds()};
		if (Stage != EStage::Inside) return {};
		for (const Guard& G : Guards)
			if (G.Up() && G.Task != ETask::Chase && G.At.Dist(Wren.At) < 1.1f && Behind(G) && Map.Walls(G.At, Wren.At) == 0) return {EAct::Takedown, G.Id, G.bPolice ? 2.2f : 1.4f};
		Offer Best; float D = 99.f;
		// Nearest wins, but what you are looking at counts as closer. A closed door must not hide its own handle, so sight is checked to just this side of it.
		auto Try = [&](Pt At, Offer O) {
			const float E = At.Dist(Wren.At); if (E >= Reach) return;
			const Pt To = Norm(At - Wren.At), See = O.Act == EAct::OpenDoor ? (E > 0.3f ? At - To * 0.3f : Wren.At) : At;
			const float Score = E - 0.45f * (To.X * Wren.Face.X + To.Y * Wren.Face.Y);
			if (Score < D && Map.Walls(Wren.At, See) == 0) { D = Score; Best = O; }
		};
		if (!bSafeOpened) Try(ToPt(pawnshop::SafeStand), {EAct::Safe, 0, 0.f});
		for (size_t K = 0; K < Taken.size(); ++K)
			if (!Taken[K] && (!pawnshop::Loot[K].bInSafe || bSafeOpened)) {
				const Pt At = pawnshop::Loot[K].bInSafe ? ToPt(pawnshop::SafeStand) : Pt{pawnshop::Loot[K].At.X, 4.75f};
				Try(At, {EAct::Loot, int(K), 0.7f});
			}
		Try(Map.Fuse(), {EAct::Lever, 0, 0.5f});
		if (!bLineCut) Try(LineBox(), {EAct::CutLine, 0, 2.2f});
		for (int K = 0; K < 3; ++K) if (WayOpened[size_t(K)]) Try(ToPt(pawnshop::Ways[K].Inside), {EAct::Leave, K, K == int(EWay::BackDoor) ? 0.6f : 2.f});
		Try(ToPt(pawnshop::StreetDoor), {EAct::StreetDoor, 0, 1.6f});
		for (size_t K = 0; K < Map.Doors.size(); ++K) Try(Map.Doors[K].At, {EAct::OpenDoor, int(K), 0.f});
		return Best;
	}
	bool Use() { const Offer O = Nearby(); return Start(O); }
	bool Start(Offer O) {
		if (O.Act == EAct::None || Wren.Busy != EAct::None || Wren.Stun > 0.f || O.Act == EAct::Safe) return false;
		if (O.Act == EAct::OpenDoor) {
			Door& D = Map.Doors[size_t(O.With)];
			D.bOpen = !D.bOpen; D.bLeftByThief = D.bOpen;
			Say(D.bOpen ? ECue::DoorOpen : ECue::DoorShut, 0, D.At); Noise(D.At, Wren.bCrouched ? 1.6f : 4.f);
			return true;
		}
		Wren.Busy = O.Act; Wren.BusyWith = O.With; Wren.BusyLeft = Wren.BusyTotal = std::max(0.01f, O.Seconds);
		return true;
	}
	void Cancel() { Wren.Busy = EAct::None; Wren.BusyLeft = 0.f; }

	bool AtSafe() const { return Stage == EStage::Inside && !bSafeOpened && Wren.At.Dist(ToPt(pawnshop::SafeStand)) < Reach && Map.Walls(Wren.At, ToPt(pawnshop::SafeStand)) == 0; }
	// How well the tumblers can be heard: a train muffles them, the alarm bell drowns them.
	float Hush() const { return bBell ? 0.f : bTrain ? 0.4f : 1.f; }
	float Whisper() const { return AtSafe() ? Safe.Whisper() * Hush() : 0.f; }
	// One notch of the dial. Spinning it fast is quicker and louder.
	SafeLock::EEvent Turn(int Dir) {
		if (!AtSafe() || Wren.Stun > 0.f) return SafeLock::EEvent::None;
		SafeLock::EEvent E = Safe.Turn(Dir);
		if (E == SafeLock::EEvent::Gate && Hush() <= 0.f) E = SafeLock::EEvent::Tick;
		const float Gap = Clock - LastNotch; LastNotch = Clock;
		if (Gap < 0.045f) Noise(Wren.At, 3.2f); else if (Gap < 0.5f) Noise(Wren.At, 1.3f);
		if (E == SafeLock::EEvent::Gate) Say(ECue::DialGate, 0, Wren.At);
		else if (E == SafeLock::EEvent::Slip) Say(ECue::DialSlip, 0, Wren.At);
		else Say(ECue::DialTick, 0, Wren.At);
		return E;
	}
	bool PullHandle() {
		if (!AtSafe()) return false;
		if (!Safe.TryHandle()) { Say(ECue::Click, 0, Wren.At); Noise(Wren.At, 2.5f); return false; }
		bSafeOpened = true; Say(ECue::SafeOpen, 0, Wren.At); Noise(Wren.At, 3.f);
		return true;
	}

	// Place at a spot within reach, or throw up to six metres when you can see where it lands.
	int PlaceGadget(size_t Slot, Pt At, int LinkTo = 0) {
		if (Stage != EStage::Inside || Slot >= Wren.Bag.size() || Wren.Stun > 0.f) return 0;
		const EGadget G = Wren.Bag[Slot];
		const bool bThrown = G == EGadget::NoiseMaker || G == EGadget::Decoy || G == EGadget::Smoke || G == EGadget::SleepGas;
		if (At.Dist(Wren.At) > (bThrown ? 6.f : 1.6f) || !Map.Lands(At) || !Map.Sees(Wren.At, 1.4f, At, 0.3f)) return 0;
		if (G == EGadget::FuseJumper && Map.Fuse().Dist(Wren.At) > 1.6f) return 0;
		Wren.Bag.erase(Wren.Bag.begin() + long(Slot));
		const int Id = Tools.Place(G, At, LinkTo, 1);
		Say(ECue::GadgetPlaced, int(G), At);
		return Id;
	}
	void TriggerGadget(int Id) { SyncFoes(); Tools.Trigger(Id); ReadTools(); }

	void SetBlock(bool bOn) { if (bOn && !Wren.bBlocking) Wren.BlockAge = 0.f; Wren.bBlocking = bOn && Wren.Stamina > 0.05f; }
	bool Punch() {
		if (Stage != EStage::Inside || Wren.Recover > 0.f || Wren.Stun > 0.f) return false;
		Cancel(); Wren.Recover = 0.42f; Wren.bBlocking = false;
		Guard* G = InFront(1.5f); if (!G) return false;
		Wren.Stamina = std::max(0.f, Wren.Stamina - 0.1f); Noise(Wren.At, 5.f);
		const bool bReeling = G->Stagger > 0.3f; // countered or shoved: wide open
		if (!bReeling && G->Task == ETask::Chase && Rng.Unit() < (Wren.Stamina < 0.2f ? 0.85f : 0.6f)) { Say(ECue::Parried, G->Id, G->At); return false; }
		Hurt(*G, bReeling ? 2 : 1);
		return true;
	}
	bool Shove() {
		if (Stage != EStage::Inside || Wren.Recover > 0.f || Wren.Stamina < 0.25f) return false;
		Cancel(); Wren.Recover = 0.5f; Wren.Stamina -= 0.25f;
		Guard* G = InFront(1.5f); if (!G) return false;
		if (G->Braced > 0.f) { G->Braced = 4.f; Say(ECue::Parried, G->Id, G->At); Noise(Wren.At, 5.f); return false; } // he has planted his feet; the same trick twice is wasted breath
		G->Braced = 4.f; Interrupt(*G); G->Stagger = 1.f; G->At = Map.Slide(G->At, Norm(G->At - Wren.At) * 0.9f);
		Say(ECue::Shoved, G->Id, G->At); Noise(Wren.At, 5.f);
		return true;
	}
	bool Shoot() {
		if (Stage != EStage::Inside || Wren.Recover > 0.f) return false;
		Wren.Recover = 0.7f;
		if (Wren.Bullets <= 0) { Say(ECue::Click, 0, Wren.At); return false; }
		--Wren.Bullets; Wren.GunOut = 2.f; Cancel();
		Say(ECue::GunShot, 0, Wren.At); Noise(Wren.At, 60.f);
		Tell(Wren.At); CallPolice(T.PoliceAfter * 0.7f); // the whole street heard that
		Guard* Best = nullptr;
		for (Guard& G : Guards) {
			const Pt D = Norm(G.At - Wren.At);
			if (G.Up() && D.X * Wren.Face.X + D.Y * Wren.Face.Y > 0.985f && Map.Sees(Wren.At, 1.4f, G.At, 1.2f) && (!Best || G.At.Dist(Wren.At) < Best->At.Dist(Wren.At))) Best = &G;
		}
		if (Best) Knock(*Best, false);
		for (Guard& G : Guards) Learn(G, EFact::HeardGunfire); // nobody sleeps through that
		return Best != nullptr;
	}

	void MakeNoise(Pt At, float Loud) { if (Stage == EStage::Inside) Noise(At, Loud); } // things in the room the player can switch on

	// ---- time ----
	void Tick(float Dt) {
		for (Dt = std::min(Dt, 1.f); Dt > 1e-6f && !Over(); Dt -= 0.05f) Step(std::min(Dt, 0.05f));
	}
	bool Over() const { return Stage == EStage::Escaped || Stage == EStage::Caught; }

	// ---- for the view ----
	// Tucked in behind furniture, crouched and still. Only someone standing over you or searching that spot will find you.
	static int CoverAt(Pt P) { for (int K = 0; K < int(std::size(pawnshop::Cover)); ++K) if (ToPt(pawnshop::Cover[K]).Dist(P) < 0.45f) return K; return -1; }
	bool Hidden() const { return Stage == EStage::Inside && Wren.bCrouched && StillFor > 0.4f && Wren.Busy == EAct::None && CoverAt(Wren.At) >= 0; }
	bool Wanted(const Door& Dr, const Guard& G) const { for (const Guard& O : Guards) if (O.Id != G.Id && O.Up()) { const float R = Dr.At.Dist(O.At); if (R < 1.3f || (R < 3.f && !O.Path.empty() && Room::Crosses(Dr, O.At, O.Path.front()))) return true; } return false; } // another one stands in it or is on his way through: nobody shuts it in his face
	float LightOnThief() const { return Map.LightAt(Wren.At); }
	float Loudness() const { return Stage != EStage::Inside ? 0.f : Wren.Speed * (Wren.bCrouched ? 0.8f : Wren.bSprinting ? 2.6f : 1.8f); }
	// 0 unseen .. 1 caught: the most suspicious guard's opinion of you.
	float Heat() const { float H = 0.f; for (const Guard& G : Guards) if (G.Up()) H = std::max(H, G.Mind.Level); return H; }
	Pt LineBox() const { return Pt{3.55f, 10.35f}; }
	int LootLeft() const { int N = 0; for (bool B : Taken) N += B ? 0 : 1; return N; }
	// Seconds until a watchman on his round next comes within sight of a spot; -1 when nobody is walking it.
	float DueAt(Pt At) const {
		float Best = -1.f;
		for (const Guard& G : Guards) if (G.Task == ETask::Patrol) {
			Pt From = G.At; float S = std::max(0.f, G.Wait);
			for (int K = 0; K < Stops; ++K) {
				const pawnshop::Stop& P = pawnshop::Patrol[size_t(G.Leg + K) % size_t(Stops)]; const Pt To = ToPt(P.At);
				S += From.Dist(To) / T.Walk; From = To;
				if (To.Dist(At) < 3.f && Map.Walls(To, At) == 0) { if (Best < 0.f || S < Best) Best = S; break; }
				S += P.Wait * T.Linger;
			}
		}
		return Best;
	}
	const Guard* Find(int Id) const { for (const Guard& G : Guards) if (G.Id == Id) return &G; return nullptr; }

	// Afterwards the guards talk. Citizens use the same ids as guards here.
	void SpreadWord(GossipNet& Net, int Venue, int HeistId, int PhoneLine) const {
		if (bLineCut) Net.CutLine(PhoneLine); // dead until the telephone company comes the next day
		for (const auto& L : Learned) {
			if (!Net.Find(L.first)) Net.Add(L.first, Venue, PhoneLine);
			for (EFact F : L.second) Net.Witness(L.first, F, HeistId);
		}
	}

private:
	static constexpr int Stops = int(std::size(pawnshop::Patrol));
	Dice Rng;
	int MagnetSlack = 0, NextGuard = 1;
	size_t LogRead = 0;
	float StillFor = 0.f, LastNotch = -9.f, RainStopsAt, RainBackAt = 1e9f, TrainAt, TrainGoneAt = 0.f, BlackoutAt, PowerBackAt = 1e9f, RingAt = 1e9f;
	struct Sound { Pt At; float Loud; };
	std::vector<Sound> Sounds;
	bool bGuardSawSafe = false, bBellUsed = false, bOwnPower = false;
	float BellIn = 0.f, BellFor = 0.f;
	int BellBy = 0;
	std::array<bool, 3> WayNoticed{{false, false, false}};

	static bool Has(const std::vector<EGadget>& B, EGadget G) { return std::find(B.begin(), B.end(), G) != B.end(); }
	void Say(ECue W, int Who, Pt At) { Cues.push_back(Cue{W, Who, At}); }
	void Noise(Pt At, float Loud) { if (Sounds.size() < 64) Sounds.push_back({At, Loud}); }
	void Tell(Pt At) { Report = At; bReport = true; }
	void Learn(Guard& G, EFact F) { Learned[G.Id].insert(F); }
	void AddGuard(bool bPolice, int Leg) {
		Guard G; G.Id = NextGuard++; G.bPolice = bPolice; G.Leg = Leg; G.Toughness = T.GuardToughness + (bPolice ? 1 : 0);
		G.At = bPolice ? Map.Nearest(ToPt(pawnshop::StreetDoor)) : ToPt(pawnshop::Patrol[Leg].At);
		Guards.push_back(G);
		Foe F; F.Id = G.Id; F.Circuit = 1; F.At = G.At;
		F.bMask = Counters.count(ECounter::GasMasks) > 0; F.bChecksWires = Counters.count(ECounter::WireChecks) > 0; F.bIgnoresNoise = Counters.count(ECounter::IgnoresNoise) > 0;
		Tools.Foes[G.Id] = F;
	}
	float EntrySeconds() const {
		static const float Base[] = {3.5f, 1.5f, 2.5f};
		static const ECounter Hard[] = {ECounter::GuardedDoors, ECounter::LockedSkylights, ECounter::WeldedGrates};
		return WayOpened[size_t(Way)] ? 0.8f : Base[int(Way)] + (Counters.count(Hard[int(Way)]) ? 7.f : 0.f);
	}
	bool Behind(const Guard& G) const { const Pt D = Norm(Wren.At - G.At); return D.X * G.Face.X + D.Y * G.Face.Y < 0.1f || G.Stagger > 0.f; }
	Guard* InFront(float R) {
		Guard* Best = nullptr;
		for (Guard& G : Guards) {
			const Pt D = Norm(G.At - Wren.At); const float L = G.At.Dist(Wren.At);
			if (G.Up() && L < R && (L < 0.5f || D.X * Wren.Face.X + D.Y * Wren.Face.Y > 0.5f) && (!Best || L < Best->At.Dist(Wren.At))) Best = &G;
		}
		return Best;
	}
	void Interrupt(Guard& G) { G.WindUp = 0.f; G.bAiming = false; G.Recover = 0.3f; }
	void Hurt(Guard& G, int By) {
		G.Toughness -= By; Say(ECue::Hit, G.Id, G.At); G.Stagger = std::max(G.Stagger, 0.25f);
		Alarm(G); if (G.Toughness <= 0) Knock(G, true);
	}
	void Knock(Guard& G, bool bCue) {
		(void)bCue;
		Learned[G.Id].clear(); G.bSawThief = false; G.SeenFace = 0.f; // a sore head remembers nothing: stop a witness and the city never hears
		G.Task = ETask::Down; G.DownFor = 0.f; G.bFound = false; G.WindUp = 0.f; G.bAiming = false; G.Path.clear(); G.Stagger = 0.f; G.SeenNow = 0.f;
		Tools.Foes[G.Id].bDown = true; Say(ECue::GuardDown, G.Id, G.At); Noise(G.At, 3.5f);
	}
	void Alarm(Guard& G) {
		if (!G.Up()) return;
		if (G.Task != ETask::Chase) { Say(ECue::Spotted, G.Id, G.At); Noise(G.At, 14.f); }
		G.Mind.Alarm(); G.Task = ETask::Chase; G.Unseen = 0.f; G.Interest = Wren.At; Tell(Wren.At); G.Path.clear(); G.Wait = 0.f;
		if (!bBell && !bBellUsed && BellIn <= 0.f && !G.bPolice) { BellIn = 1.3f; BellBy = G.Id; } // his hand is on the button
	}
	void CallPolice(float In) {
		if (bPoliceCalled && PoliceIn <= In) return;
		if (!bPoliceCalled) Say(ECue::PoliceCalled, 0, Wren.At);
		bPoliceCalled = true; PoliceIn = In;
	}
	void GoTo(Guard& G, Pt To) { G.Path = Map.Path(G.At, To); if (G.Path.empty()) G.Path.push_back(Map.Nearest(G.At)); }

	void Step(float Dt) {
		Clock += Dt; for (size_t K = 0; K < Map.Doors.size() && K < 3; ++K) if (Map.Doors[K].bOpen != DoorWas[K]) { DoorWas[K] = Map.Doors[K].bOpen; DoorAt[K] = Clock; }
		Weather(Dt);
		StepThief(Dt);
		if (Over()) return;
		if (Stage == EStage::Inside && Loudness() > 0.1f) Noise(Wren.At, Loudness());
		if (bLoud) { Sounds.clear(); ReadTools(); StepBell(Dt); return; }
		const std::vector<Sound> Heard = std::move(Sounds); Sounds.clear();
		// Guards may be added by the police arriving, so walk by index.
		for (size_t K = 0; K < Guards.size() && !Over(); ++K) StepGuard(Guards[K], Heard, Dt);
		ReadTools();
		StepBell(Dt);
		if (bPoliceCalled && PoliceIn > 0.f && !Over() && !bJob) {
			PoliceIn -= Dt;
			if (PoliceIn <= 0.f) {
				Say(ECue::PoliceHere, 0, ToPt(pawnshop::StreetDoor));
				for (int K = 0; K < 2; ++K) { AddGuard(true, 0); Guard& G = Guards.back(); G.Mind.Level = 0.9f; G.Mind.Mind = EMind::Searching; G.Interest = bReport ? Report : ToPt(pawnshop::StreetDoor); G.Task = ETask::Look; GoTo(G, G.Interest); }
			}
		}
	}
	// The alarm is wired to the police station along the phone line and runs on the shop's own power.
	void StepBell(float Dt) {
		if (BellIn > 0.f && !bLoud) {
			const Guard* G = Find(BellBy);
			if (!G || !G->Up()) BellIn = 0.f; // stopped in time
			else if (G->Stagger > 0.3f || (bJob && (G->WindUp > 0.f || G->Recover > 0.f) && !G->bAiming)) return; // delayed, no more than that. In a job he cannot strike and press the button with the same hand
			else if ((BellIn -= Dt) <= 0.f && Map.Power[1]) {
				bBell = bBellUsed = true; BellFor = T.BellRinging; Say(ECue::BellRings, G->Id, G->At);
				CallPolice(bLineCut ? T.PoliceAfter * 2.2f : T.PoliceAfter);
			}
		}
		if (bBell && ((BellFor -= Dt) <= 0.f || (!Map.Power[1] && !bOwnPower))) { bBell = false; Say(ECue::BellStops, 0, Wren.At); }
	}
	void Weather(float Dt) {
		for (Cloud& C : Map.Smoke) C.Left -= Dt;
		Map.Smoke.erase(std::remove_if(Map.Smoke.begin(), Map.Smoke.end(), [](const Cloud& C) { return C.Left <= 0.f; }), Map.Smoke.end());
		const Pt Street = ToPt(pawnshop::StreetDoor);
		if (bRaining && Clock > RainStopsAt) { bRaining = false; RainBackAt = Clock + Rng.In(22.f, 40.f); RainStopsAt = 1e9f; Say(ECue::RainStops, 0, Street); }
		if (!bRaining && Clock > RainBackAt) { bRaining = true; RainBackAt = 1e9f; RainStopsAt = Clock + Rng.In(70.f, 130.f); Say(ECue::RainBack, 0, Street); }
		if (!bTrain && Clock > TrainAt) { bTrain = true; TrainGoneAt = Clock + 9.f; Say(ECue::TrainComes, 0, Street); }
		if (bTrain && Clock > TrainGoneAt) { bTrain = false; TrainAt = Clock + Rng.In(55.f, 90.f); Say(ECue::TrainGone, 0, Street); }
		if (Clock > BlackoutAt) { BlackoutAt = 1e9f; if (Map.Power[1]) { Map.Power[1] = Map.Power[2] = false; PowerBackAt = Clock + 16.f; Say(ECue::Blackout, 0, Street); } }
		if (Clock > RingAt) { // someone rings the shop: the nearest calm watchman goes to answer, unless the line is cut
			RingAt = 1e9f; Guard* Best = nullptr;
			for (Guard& G : Guards) if (G.Up() && !G.bPolice && G.Task == ETask::Patrol && G.Mind.Mind == EMind::Calm && (!Best || G.At.Dist(PhoneAt(0)) < Best->At.Dist(PhoneAt(0)))) Best = &G;
			if (Best && !bLineCut && !bBell) { Say(ECue::Phoning, 0, ToPt(pawnshop::ShopPhone)); Best->Task = ETask::Look; Best->bErrand = true; Best->Interest = PhoneAt(0); Best->Wait = 8.f; GoTo(*Best, PhoneAt(0)); }
		}
		if (Clock > PowerBackAt) { PowerBackAt = 1e9f; if (!Map.Power[1]) { Map.Power[1] = Map.Power[2] = true; Say(ECue::LightsBack, 0, Street); } }
	}
	void StepThief(float Dt) {
		Thief& W = Wren; StillFor = W.Speed < 0.1f ? StillFor + Dt : 0.f;
		W.Recover = std::max(0.f, W.Recover - Dt); W.Stun = std::max(0.f, W.Stun - Dt); W.GunOut = std::max(0.f, W.GunOut - Dt); W.BlockAge += Dt;
		const bool bSpending = W.bSprinting && W.Speed > 4.f;
		W.Stamina = std::clamp(W.Stamina + Dt * (bSpending ? -0.14f : W.bBlocking ? -0.03f : 0.16f), 0.f, 1.f);
		if (W.bBlocking && W.Stamina <= 0.f) W.bBlocking = false;
		if (W.Busy == EAct::None) return;
		if (W.Busy == EAct::Enter) Noise(ToPt(pawnshop::Ways[int(Way)].Inside), EntryLoud() * 0.45f);
		if (W.Busy == EAct::Takedown) {
			Guard* G = Mutable(W.BusyWith);
			if (!G || !G->Up() || G->At.Dist(W.At) > 1.8f) { Cancel(); return; }
			G->Stagger = std::max(G->Stagger, 0.15f); G->WindUp = 0.f; // held
		}
		W.BusyLeft -= Dt;
		if (W.BusyLeft > 0.f) return;
		const EAct A = W.Busy; const int With = W.BusyWith; W.Busy = EAct::None; Finish(A, With);
	}
public:
	// What an action does once it is done. Job times its own actions and calls this directly.
	void Finish(EAct A, int With) {
		Thief& W = Wren;
		switch (A) {
		case EAct::Enter: {
			const bool bFirst = !WayOpened[size_t(Way)];
			WayOpened[size_t(Way)] = true; Stage = EStage::Inside; W.bCrouched = true; Say(ECue::WayOpen, int(Way), W.At); Noise(W.At, bFirst ? EntryLoud() : 2.f);
			if (bFirst && Rng.Unit() > T.SharpEyes) WayNoticed[size_t(Way)] = true; // shut behind you, no puddle on the floor
			break;
		}
		case EAct::Leave: Stage = EStage::Escaped; Say(ECue::Escaped, With, W.At); break;
		case EAct::StreetDoor: // always possible, never discreet
			for (Guard& G : Guards) if (G.Up() && G.bSawThief) Learn(G, EFact::EntryDoor);
			Stage = EStage::Escaped; Say(ECue::Escaped, 3, W.At); break;
		case EAct::Lever:
			Map.Power[1] = Map.Power[2] = !Map.Power[1]; PowerBackAt = 1e9f; Say(ECue::LeverPulled, 0, W.At); Noise(W.At, 3.f);
			Say(Map.Power[1] ? ECue::LightsBack : ECue::LightsGone, 0, W.At); break;
		case EAct::CutLine: bLineCut = true; Say(ECue::WireCut, 0, W.At); break;
		case EAct::Loot: Taken[size_t(With)] = true; W.Cash += pawnshop::Loot[With].Value; Say(ECue::TookLoot, With, W.At); break;
		case EAct::Takedown: if (Guard* G = Mutable(With)) Knock(*G, true); break;
		default: break;
		}
	}
	// ---- for Job ----
	void AddNoise(Pt At, float Loud) { Noise(At, Loud); }
	void RingBell(bool bBattery = false) { if (bBell || (!Map.Power[1] && !bBattery)) return; bBell = bBellUsed = true; bOwnPower = bBattery; BellFor = T.BellRinging; Say(ECue::BellRings, 0, ToPt(pawnshop::ShopPhone)); } // bBattery: a bell that needs no shop power
	Guard* SendTo(Pt At, float Stay) { // the nearest calm watchman walks somewhere on business
		Guard* Best = nullptr; for (Guard& G : Guards) if (G.Up() && !G.bPolice && G.Task == ETask::Patrol && G.Mind.Mind == EMind::Calm && (!Best || G.At.Dist(At) < Best->At.Dist(At))) Best = &G;
		if (Best) { Best->Task = ETask::Look; Best->bErrand = true; Best->Interest = At; Best->Wait = Stay; GoTo(*Best, At); }
		return Best;
	}
	void SendPatrolman(Pt Where) { AddGuard(true, 0); Guard& G = Guards.back(); G.Mind.Level = 0.5f; G.Mind.Mind = EMind::Curious; G.Interest = Where; G.Task = ETask::Look; G.Wait = 6.f; GoTo(G, Where); Say(ECue::PoliceHere, G.Id, G.At); }
	void Raise(int Id) { if (Guard* G = Mutable(Id)) Alarm(*G); }
	void KnockOut(int Id) { if (Guard* G = Mutable(Id)) if (G->Up()) Knock(*G, true); }
private:
	float EntryLoud() const { static const float L[] = {3.f, 5.f, 3.5f}; return L[int(Way)] + (EntrySeconds() > 6.f ? 3.f : 0.f); }
	Guard* Mutable(int Id) { for (Guard& G : Guards) if (G.Id == Id) return &G; return nullptr; }

	// ---- guards ----
	void StepGuard(Guard& G, const std::vector<Sound>& Heard, float Dt) {
		if (!G.Up()) {
			G.DownFor += Dt;
			if (G.DownFor > T.WakeAfter) {
				G.Task = ETask::Search; G.SearchLeft = 3; G.Toughness = std::max(1, T.GuardToughness - 1); Tools.Foes[G.Id].bDown = false;
				G.Mind.Level = 0.9f; G.Mind.Mind = EMind::Searching; G.Interest = G.At; Say(ECue::Waking, G.Id, G.At);
			}
			return;
		}
		G.Recover = std::max(0.f, G.Recover - Dt); G.Braced = std::max(0.f, G.Braced - Dt);
		if (G.Stagger > 0.f) { G.Stagger -= Dt; return; }
		const float Seen = Look(G), Noisy = Listen(G, Heard);
		G.SeenNow = Seen;
		if (Seen > 0.02f) {
			G.Unseen = 0.f; G.Interest = Wren.At; G.bSawThief = true; Tell(Wren.At);
			if (Seen > 0.25f && Map.LightAt(Wren.At) > 0.35f && G.At.Dist(Wren.At) < 6.f) { G.SeenFace += Dt; if (G.SeenFace > 1.2f) Learn(G, EFact::SawFace); }
		} else G.Unseen += Dt;
		const EMind Was = G.Mind.Mind;
		G.Mind.Tick(Dt, Seen, Noisy);
		if (G.Mind.Mind == EMind::Alarmed && Was != EMind::Alarmed) Alarm(G);
		Notice(G);
		if (G.Task != ETask::Chase && G.Task != ETask::Phone && !Map.Power[1]) {
			G.DarkFor += Dt;
			if (G.DarkFor > 2.2f && G.Task == ETask::Patrol && PowerBackAt > 1e8f) {
				G.Task = ETask::Fuse; Say(ECue::Huh, G.Id, G.At); GoTo(G, Map.Fuse()); G.Wait = Counters.count(ECounter::SpareFuses) ? 1.2f : 3.5f;
				if (++G.FuseTrips > 1) G.Mind.Level = std::max(G.Mind.Level, 0.62f);
			}
		} else G.DarkFor = 0.f;
		Think(G, Was, Dt);
		StuckCheck(G, Dt);
	}
	float Look(const Guard& G) const {
		if (Stage != EStage::Inside) return 0.f;
		Sight S; const Pt D = Wren.At - G.At; S.Distance = Len(D);
		const Pt N = Norm(D); S.AngleDeg = std::acos(std::clamp(N.X * G.Face.X + N.Y * G.Face.Y, -1.f, 1.f)) * 57.2958f;
		const bool bHunting = G.Task == ETask::Chase;
		if (S.Distance > 14.f || S.AngleDeg > (bHunting ? 95.f : 62.f)) return 0.f;
		if (!Map.Sees(G.At, EyeStanding, Wren.At, Wren.bCrouched ? EyeSneaking : 1.6f)) return 0.f;
		if (Hidden() && !(bHunting && G.Unseen < 1.f)) return S.Distance < (G.Task == ETask::Search ? 0.8f : 0.4f) ? 0.9f : 0.f; // his round passes some hiding places closely; those must still work
		S.Light = std::max(Map.LightAt(Wren.At), bHunting || G.Mind.Mind == EMind::Searching ? 0.4f : 0.f); // a searching guard switches on a torch
		S.bCrouched = Wren.bCrouched; S.bMoving = Wren.Speed > 0.3f; if (bHunting) S.AngleDeg = std::min(S.AngleDeg, 55.f);
		const float V = Visibility(S, 14.f, 62.f);
		const float Poster = Counters.count(ECounter::WantedPosters) && S.Light > 0.35f && S.Distance < 8.f ? 1.6f : 1.f; // he has your picture on the wall; stay out of the light
		return V < 0.045f ? 0.f : std::min(1.f, V * T.Sight * 1.15f * Poster);
	}
	float Listen(Guard& G, const std::vector<Sound>& Heard) {
		float Best = 0.f;
		for (const Sound& S : Heard) {
			const float D = S.At.Dist(G.At); if (D < 0.05f) continue; // his own noise
			const float Rain = (bRaining ? 0.55f : 0.f) + (bTrain ? 0.45f : 0.f);
			float A = Audibility(S.Loud * T.Hearing, D, Map.Walls(S.At, G.At), Rain);
			if (bTrain) A *= 0.5f;
			if (A > Best) { Best = A; if (A > 0.12f && G.SeenNow <= 0.02f && G.Task != ETask::Phone) { G.Interest = S.At; if (A > 0.3f && G.Mind.Mind >= EMind::Searching) Tell(S.At); } }
		}
		return Best * 2.4f;
	}
	void Notice(Guard& G) { // evidence: open ways in, an open safe, a colleague on the floor, a door left ajar
		if (G.Task == ETask::Phone) return;
		auto InView = [&](Pt P, float R) { const Pt D = P - G.At; const Pt N = Norm(D); return Len(D) < R && N.X * G.Face.X + N.Y * G.Face.Y > 0.3f && Map.Sees(G.At, EyeStanding, P, 0.7f); };
		static const EFact Entry[] = {EFact::EntryDoor, EFact::EntrySkylight, EFact::EntrySewer};
		for (int K = 0; K < 3; ++K)
			if (WayOpened[size_t(K)] && !WayNoticed[size_t(K)] && InView(ToPt(pawnshop::Ways[K].Inside), K == int(EWay::Skylight) ? 1.6f : 2.1f)) {
				WayNoticed[size_t(K)] = true; Learn(G, Entry[K]); Say(ECue::FoundOpen, G.Id, G.At); Worry(G, 0.65f, ToPt(pawnshop::Ways[K].Inside));
			}
		if (bSafeOpened && !bGuardSawSafe && InView(ToPt(pawnshop::SafeStand), 3.f)) { bGuardSawSafe = true; Say(ECue::FoundOpen, G.Id, G.At); Worry(G, 0.8f, ToPt(pawnshop::SafeStand)); G.bCalled = false; StartCall(G); }
		for (Guard& B : Guards) if (!B.Up() && !B.bFound && B.Id != G.Id && G.Task != ETask::Chase && B.DownFor >= 0.f && InView(B.At, 4.5f)) {
			Say(ECue::FoundBody, G.Id, B.At); B.bFound = true; B.DownFor = std::max(B.DownFor, T.WakeAfter - 6.f); // shaken awake, but not at once
			Worry(G, 0.9f, B.At);
		}
		for (Door& D : Map.Doors) if (D.bOpen && D.bLeftByThief && G.Task == ETask::Patrol && InView(D.At, 2.5f)) { D.bLeftByThief = false; Say(ECue::Huh, G.Id, G.At); Worry(G, 0.3f, D.At); }
	}
	void Worry(Guard& G, float Level, Pt Where) { G.Mind.Tick(0.f, 0.f, 1.f); G.Mind.Level = std::max(G.Mind.Level, Level); G.Interest = Where; }
	void StartCall(Guard& G) {
		if (G.bCalled || bPoliceCalled || G.bPolice) return;
		G.bCalled = true; G.Task = ETask::Phone; G.Wait = 4.f; Say(ECue::Phoning, G.Id, G.At);
		const Pt A = PhoneAt(0), B = PhoneAt(1);
		GoTo(G, Room::Length(G.At, Map.Path(G.At, A)) < Room::Length(G.At, Map.Path(G.At, B)) ? A : B);
	}
	Pt PhoneAt(int K) const { return Map.Nearest(K ? Pt{pawnshop::OfficePhone.X + 0.1f, 8.35f} : Pt{pawnshop::ShopPhone.X - 0.75f, pawnshop::ShopPhone.Y - 0.35f}); }

	bool Walk(Guard& G, float Speed, float Dt) { // true on arrival
		if (G.Path.empty()) return true;
		const Pt From = G.At, To = G.Path.front(); const float D = From.Dist(To), M = Speed * Dt;
		if (D > 0.02f) Turn(G, Norm(To - From), Dt * (Speed > 2.f ? 9.f : 5.f));
		for (Door& Dr : Map.Doors) {
			if (!Dr.bOpen && Dr.At.Dist(G.At) < 0.75f && Room::Crosses(Dr, From, To)) { Dr.bOpen = true; DoorAt[&Dr - Map.Doors.data()] = Clock; Say(ECue::DoorOpen, G.Id, Dr.At); }
			else if (Dr.bOpen && !Dr.bLeftByThief && G.Task == ETask::Patrol && Dr.At.Dist(G.At) > 1.f && Dr.At.Dist(G.At) < 1.2f && !Room::Crosses(Dr, From, To) && Dr.At.Dist(Wren.At) > 0.7f && Clock - DoorAt[&Dr - Map.Doors.data()] > 1.5f && !Wanted(Dr, G)) { Dr.bOpen = false; DoorAt[&Dr - Map.Doors.data()] = Clock; Say(ECue::DoorShut, G.Id, Dr.At); }
		}
		const Pt Next = D <= M ? To : From + Norm(To - From) * M;
		if (D <= M) G.Path.erase(G.Path.begin());
		MoveFoe(G, Next, Dt);
		return G.Path.empty();
	}
	// Gadgets in the way spring as he passes.
	void MoveFoe(Guard& G, Pt Next, float Dt) {
		(void)Dt;
		for (auto& P : Tools.Foes) P.second.bHasTarget = false;
		Foe& F = Tools.Foes[G.Id]; F.At = G.At; F.Target = Next; F.bHasTarget = true; F.bDown = false;
		Tools.Step(0.05f, 1000.f); // far enough to arrive in this one short step
		G.At = Next; ReadTools();
	}
	void SyncFoes() { for (Guard& G : Guards) { Foe& F = Tools.Foes[G.Id]; F.At = G.At; F.bDown = !G.Up(); F.bHasTarget = false; } }
	void ReadTools() {
		for (; LogRead < Tools.Log.size(); ++LogRead) {
			const Happening H = Tools.Log[LogRead]; const Placed& P = Tools.Gadgets[H.Gadget]; Guard* G = H.Foe ? Mutable(H.Foe) : nullptr;
			static const EFact Used[] = {EFact::UsedTripwire, EFact::UsedNoise, EFact::UsedSmoke, EFact::UsedDecoy, EFact::UsedMagnet, EFact::UsedFuse, EFact::UsedGas, EFact::UsedSpring};
			switch (H.What) {
			case EHappening::Fired:
				Say(ECue::GadgetFired, int(P.Type), P.At);
				if (P.Type == EGadget::NoiseMaker || P.Type == EGadget::Decoy) Noise(P.At, 0.5f);
				if (P.Type == EGadget::SleepGas) {
					Say(ECue::GasUp, 0, P.At);
					if (Stage == EStage::Inside && Wren.At.Dist(P.At) < 3.5f && Map.Walls(P.At, Wren.At) == 0) { Wren.Stun = 1.6f; Wren.Health = std::max(1, Wren.Health - 1); Cancel(); Say(ECue::Coughing, 0, Wren.At); }
				}
				for (Guard& W : Guards) if (W.Up() && W.At.Dist(P.At) < 5.f && Map.Sees(W.At, EyeStanding, P.At, 0.3f)) Learn(W, Used[int(P.Type)]);
				break;
			case EHappening::SmokeUp: Map.Smoke.push_back(Cloud{P.At, 1.7f, 11.f}); Say(ECue::SmokeUp, 0, P.At); break;
			case EHappening::LightsOut: Map.Power[1] = Map.Power[2] = false; PowerBackAt = 1e9f; Say(ECue::LightsGone, 0, P.At); break;
			case EHappening::Lured:
				if (G && G->Up() && G->Task != ETask::Chase && G->Task != ETask::Phone && Map.Walls(P.At, G->At) < 3) {
					if (P.Type == EGadget::FuseJumper) break; // he will notice the dark himself
					G->Interest = P.At; G->Mind.Level = std::max(G->Mind.Level, 0.32f); if (G->Mind.Mind == EMind::Calm) G->Mind.Mind = EMind::Curious;
					if (G->Task != ETask::Search) { G->Task = ETask::Look; GoTo(*G, P.At); G->Wait = P.Type == EGadget::Decoy ? 9.f : 5.f; Say(ECue::Huh, G->Id, G->At); }
				}
				break;
			case EHappening::FoeDown: if (G && G->Up()) { Knock(*G, true); Learn(*G, Used[int(P.Type)]); } break; // but the thing that felled him is still on the floor
			case EHappening::WireFound: if (G) { Learn(*G, Used[int(P.Type)]); Say(ECue::FoundOpen, G->Id, G->At); Worry(*G, 0.62f, P.At); } break;
			default: break;
			}
		}
	}
	static void Turn(Guard& G, Pt To, float K) {
		if (Len(To) < 0.01f) return;
		const float A = std::atan2(G.Face.Y, G.Face.X), B = std::atan2(To.Y, To.X);
		float D = std::remainder(B - A, 6.2831853f); D = std::clamp(D, -K, K);
		G.Face = Pt{std::cos(A + D), std::sin(A + D)};
	}
	void Think(Guard& G, EMind Was, float Dt) {
		if (!G.Up()) return;
		const EMind M = G.Mind.Mind;
		switch (G.Task) {
		case ETask::Patrol: {
			if (M == EMind::Curious) {
				if (Was == EMind::Calm) { Say(ECue::Huh, G.Id, G.At); G.Wait = 0.9f; }
				Turn(G, Norm(G.Interest - G.At), Dt * 4.f);
				if ((G.Wait -= Dt) <= 0.f) { G.Task = ETask::Look; GoTo(G, G.Interest); G.Wait = 3.f; Say(ECue::GoLook, G.Id, G.At); }
				return;
			}
			if (M == EMind::Searching) { BeginSearch(G); return; }
			const pawnshop::Stop& S = pawnshop::Patrol[G.Leg];
			if (G.Path.empty() && G.At.Dist(ToPt(S.At)) > 0.3f) GoTo(G, ToPt(S.At));
			if (Walk(G, T.Walk, Dt)) {
				if (G.Wait <= 0.f && S.Wait > 0.f) { G.Wait = S.Wait * T.Linger * Rng.In(0.7f, 1.4f); if (Rng.Unit() < 0.35f) Say(ECue::Hum, G.Id, G.At); }
				if (S.LookYaw >= 0.f && G.Wait > 0.f) { const float A = S.LookYaw / 57.2958f + 0.5f * std::sin(Clock * 0.9f); Turn(G, Pt{std::sin(A), -std::cos(A)}, Dt * 3.f); }
				if ((G.Wait -= Dt) <= 0.f) { G.Wait = 0.f; G.Leg = (G.Leg + 1) % Stops; G.Path.assign(1, ToPt(pawnshop::Patrol[G.Leg].At)); }
			}
			return;
		}
		case ETask::Look:
			if (M == EMind::Searching && Was != EMind::Searching) { BeginSearch(G); return; }
			if (G.bErrand && M == EMind::Curious) { G.bErrand = false; G.Wait = 3.f; GoTo(G, G.Interest); Say(ECue::GoLook, G.Id, G.At); return; }
			if (G.Interest.Dist(G.Path.empty() ? G.At : G.Path.back()) > 1.5f && G.SeenNow > 0.02f) GoTo(G, G.Interest);
			if (StopsShort(G) || Walk(G, G.bPolice ? 2.6f : T.Walk * 1.15f, Dt)) {
				if (!G.bErrand) Sweep(G, Dt);
				if ((G.Wait -= Dt) <= 0.f) { if (M >= EMind::Searching) BeginSearch(G); else Resume(G); }
			}
			return;
		case ETask::Search:
			if (Walk(G, T.Walk * 1.35f, Dt)) {
				Sweep(G, Dt);
				if ((G.Wait -= Dt) <= 0.f) {
					if (G.SearchLeft-- <= 0) { if (G.bPolice && !bJob) { G.SearchLeft = 6; } else { if (G.Mind.Level > 0.5f && !G.bCalled && G.bSawThief) { StartCall(G); return; } Resume(G); return; } }
					GoTo(G, NextHidingPlace(G)); G.Wait = Rng.In(1.2f, 2.4f);
				}
			}
			return;
		case ETask::Chase: Chase(G, Dt); return;
		case ETask::Phone:
			if (G.SeenNow > 0.3f && G.At.Dist(Wren.At) < 2.2f) { Alarm(G); return; }
			if (Walk(G, T.Run * 0.8f, Dt) && (G.Wait -= Dt) <= 0.f) {
				if (bLineCut) { Say(ECue::LineDead, G.Id, G.At); CallPolice(T.PoliceAfter * 2.2f); } // he shouts into the street instead
				else CallPolice(T.PoliceAfter);
				BeginSearch(G);
			}
			return;
		case ETask::Fuse:
			if (M == EMind::Searching && G.FuseTrips < 2 && Was != EMind::Searching) { BeginSearch(G); return; }
			if (Map.Power[1]) { Resume(G); return; }
			if (Walk(G, T.Walk * 1.1f, Dt) && (G.Wait -= Dt) <= 0.f) { Map.Power[1] = Map.Power[2] = true; Say(ECue::LightsBack, G.Id, G.At); Noise(G.At, 0.4f); if (M >= EMind::Searching) BeginSearch(G); else Resume(G); }
			return;
		default: return;
		}
	}
	// A man who only wonders looks a place over from two steps away. Someone tucked in properly is not trodden on.
	bool StopsShort(const Guard& G) const { return !G.bErrand && !G.bPolice && G.At.Dist(G.Interest) < 1.5f && Map.Walls(G.At, G.Interest) == 0; }
	void Sweep(Guard& G, float Dt) { const float A = std::atan2(G.Interest.Y - G.At.Y, G.Interest.X - G.At.X) + 1.3f * std::sin(Clock * 1.6f + float(G.Id)); Turn(G, Pt{std::cos(A), std::sin(A)}, Dt * 3.5f); }
	void Resume(Guard& G) {
		G.Task = ETask::Patrol; G.Path.clear(); G.Wait = 0.f; if (!G.bErrand) Say(ECue::AllClear, G.Id, G.At);
		G.bErrand = false;
		if (G.Mind.Level > 0.2f) { G.Mind.Level = 0.1f; G.Mind.Mind = EMind::Calm; }
		float D = 1e9f; for (int K = 0; K < Stops; ++K) { const float E = ToPt(pawnshop::Patrol[K].At).Dist(G.At) + float(Map.Walls(G.At, ToPt(pawnshop::Patrol[K].At))) * 4.f; if (E < D) { D = E; G.Leg = K; } }
	}
	void BeginSearch(Guard& G) { G.Task = ETask::Search; G.bErrand = false; G.SearchLeft = T.Searches; G.Wait = 1.5f; GoTo(G, G.Interest); if (!G.bPolice && G.Path.size() > 1 && G.Path[G.Path.size() - 2].Dist(G.Path.back()) < 1.5f) G.Path.pop_back(); Say(ECue::Search, G.Id, G.At); }
	Pt NextHidingPlace(Guard& G) { // the likeliest places first: near the last trace, with room for a wrong guess
		Pt Best = G.At; float Low = 1e9f;
		for (const auto& C : pawnshop::Cover) {
			const Pt P = ToPt(C); if (P.Dist(G.At) < 0.8f) continue;
			const float V = P.Dist(G.Interest) + Rng.In(0.f, 5.f); if (V < Low) { Low = V; Best = P; }
		}
		return Best;
	}
	void Chase(Guard& G, float Dt) {
		const float D = G.At.Dist(Wren.At); const bool bSeen = G.SeenNow > 0.02f;
		if (Stage != EStage::Inside) { BeginSearch(G); return; }
		if (G.WindUp > 0.f) { // committed: the blow or shot is coming
			Turn(G, Norm(Wren.At - G.At), Dt * (G.bAiming ? 2.5f : 1.5f));
			if ((G.WindUp -= Dt) > 0.f) return;
			if (G.bAiming) {
				G.bAiming = false; G.Recover = 2.f; Say(ECue::GunShot, G.Id, G.At); Noise(G.At, 40.f);
				const bool bHits = bSeen && Rng.Unit() < (Wren.Speed > 3.f ? 0.35f : 0.7f); if (bHits) HitThief(G);
			} else {
				G.Recover = 0.75f;
				if (D > 1.65f) return; // stepped out of reach
				if (Wren.bBlocking && Wren.BlockAge < T.CounterWindow) { G.Stagger = 1.3f; Say(ECue::Countered, G.Id, G.At); }
				else if (Wren.bBlocking) { Wren.Stamina = std::max(0.f, Wren.Stamina - 0.3f); Say(ECue::Blocked, G.Id, Wren.At); }
				else HitThief(G);
			}
			return;
		}
		if (bSeen && D < 1.3f && G.Recover <= 0.f) { G.WindUp = T.WindUp; Say(ECue::WindUp, G.Id, G.At); return; }
		const bool bArmed = G.bPolice || Counters.count(ECounter::ArmedGuards);
		if (bArmed && bSeen && D > 2.5f && G.Recover <= 0.f) { G.bAiming = true; G.WindUp = 1.1f; Say(ECue::WindUp, G.Id, G.At); return; }
		if (bSeen) { if (G.Path.empty() || G.Path.back().Dist(Wren.At) > 0.6f) GoTo(G, Wren.At); if (D > 1.f) Walk(G, G.Recover > 0.f ? T.Run * 0.5f : T.Run, Dt); else Turn(G, Norm(Wren.At - G.At), Dt * 6.f); return; }
		if (G.Path.empty() && G.At.Dist(G.Interest) > 0.8f && G.Unseen < 3.f) GoTo(G, G.Interest);
		Walk(G, T.Run, Dt);
		if (G.Unseen > 3.f) { Say(ECue::Lost, G.Id, G.At); G.Mind.Level = 0.85f; G.Mind.Mind = EMind::Searching; if (!G.bPolice && !bPoliceCalled && !G.bCalled) StartCall(G); else BeginSearch(G); }
	}
	void HitThief(Guard& G) {
		Cancel(); --Wren.Health; Wren.Stun = 0.25f; ++Wren.Marks; Say(ECue::PlayerHit, G.Id, Wren.At);
		if (Wren.Health > 0) return;
		Stage = EStage::Caught; Learn(G, EFact::SawFace); Say(ECue::Caught, G.Id, Wren.At);
	}
	std::map<int, std::pair<Pt, float>> Last;
	void StuckCheck(Guard& G, float Dt) { // recover from anything that stops a walking guard
		auto& L = Last[G.Id];
		if (G.Path.empty() || G.WindUp > 0.f || G.At.Dist(L.first) > 0.15f) { L = {G.At, 0.f}; return; }
		if ((L.second += Dt) > 2.5f) { G.At = Map.Nearest(G.At); const Pt To = G.Path.back(); GoTo(G, To); L.second = 0.f; }
	}
};

} // namespace nr
