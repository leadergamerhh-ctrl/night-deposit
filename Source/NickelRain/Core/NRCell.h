// Night Deposit core: one night in a cell of the police station, and the window (Docs/PHASE4_STEP4.md, sections 3 and 5).
//   CellRoom R(Ward, Seed mixed with the night, Book.Cell, hard);   hard: 1, after an escape Ward.NewBars.   each step: R.Step(Dt, In), then read R.Done, R.Found(), R.Out(), read and clear R.Cues, draw R.Show() and the eye R.At(), R.EyeZ()
//   R.Done is what he has just finished with E and others must act on: Bunk (he sleeps: serve), Hobb (the sergeant stands before him: bail), Wall (the neighbour). Everything else the room does by itself
//   R.Before() is what E would do now, CellText its words, CellSays what he thinks or hears at a cue. R.Keep() goes into the save
// Frame of Art/cells.py: x along the corridor, y into the cells, floor 0. The town is this plus TownX, TownY. Yaw 0 looks along +y, as in the street. Nothing here knows the town, the career or the calendar.
// One guard on one line, no search for ways. All numbers stand in WardPlan: the big prison is a second table.
#pragma once
#include "NRGadgets.h"
#include <iterator>

namespace nr {

enum class ETool : uint8_t { None, Iron, File, Count };
enum class ECellDo : uint8_t { None, Bunk, Hobb, Brick, Slat, Bucket, Bar, Corner, Climb, Wall, Blanket, Count };
enum class EHobb : uint8_t { Sits, Writes, Dozes, Telephones, StandsUp, Walks, LooksIn, Listens, Runs, Count };   // nr.Hobb 0..8
enum class ECellPose : uint8_t { Stands, Lies, AtBars, GoesUp, Drops, GetsUp, Climbs, Count };                    // Show().Lying
enum class ECellBox : uint8_t { Wall, Bars, Thing };                                                            // only a Wall hides him. Bars stop a man and no look
struct CellBox { float X0, Y0, X1, Y1, Z1; ECellBox Kind; };
struct CellDef { float X0, X1; Pt Stop, Stand, Bed, Side; bool bLoose, bNeighbour; };   // Stop: where Hobb looks in. Stand: on the bunk, at the bars. Bed: his head when he lies. Side: where his feet come down. bLoose: here somebody hid an iron. bNeighbour: somebody behind the left wall
#define NR_CELL_CUES(X) \
	X(Jingle) X(Step) X(LooksIn) X(LooksAway) X(Listens) X(Quiet) X(Sweep) X(Found) X(PhoneRings) X(PhoneDown) X(TrainComes) X(TrainGone) X(BrickOut) X(ToolFound) X(Scrape) X(CutDone) X(CornerBreaks) X(ClimbsOut) X(BedEmpty) X(Knock) X(Whistle) \
	X(SitsDown) X(GetDown) X(Nothing) X(NeedsTool) X(Crumbs) X(Calls) X(CornerOut) X(Seen) X(BedMade)
enum class ECellCue : uint8_t {
#define X(N) N,
	NR_CELL_CUES(X)
#undef X
	Count };
constexpr const char* CellCueNames[] = {
#define X(N) #N,
	NR_CELL_CUES(X)
#undef X
};
struct CellCue { ECellCue What; Pt At; float Value; };   // where it sounds. Value: Scrape and CornerBreaks how loud for Hobb (1: he hears it), CutDone how many, Step 1 when he runs, ToolFound the ETool, Nothing and Crumbs the place (0 to 2), Seen 1 when he sees him climb

namespace ward {
constexpr float TownX = 29.7f, TownY = -43.53f, Front = 2.2f, Back = 5.3f, EyeUp = 1.62f, EyeBed = .80f, EyeBars = 2.20f, Body = .21f;
constexpr CellDef Cell(float X, bool bLoose, bool bNeighbour) { return {X, X + 2.4f, {X + 1.2f, 1.f}, {X + .5f, 5.f}, {X + .35f, 4.75f}, {X + .95f, 4.45f}, bLoose, bNeighbour}; }
constexpr CellBox Bunk(float X) { return {X, 3.25f, X + .69f, 5.18f, .55f, ECellBox::Thing}; }
constexpr CellBox Basin(float X) { return {X + 1.98f, 3.35f, X + 2.4f, 3.75f, 1.08f, ECellBox::Thing}; }
constexpr CellBox Pail(float X) { return {X + 1.98f, 4.03f, X + 2.26f, 4.31f, .29f, ECellBox::Thing}; }
constexpr CellBox Boxes[] = {{-.3f, -.3f, 13.1f, 0.f, 3.1f, ECellBox::Wall}, {-.3f, 5.3f, 13.1f, 5.75f, 3.1f, ECellBox::Wall}, {-.3f, 0.f, 0.f, 5.3f, 3.1f, ECellBox::Wall}, {12.8f, 0.f, 13.1f, 5.3f, 3.1f, ECellBox::Wall},
	{0.f, 2.08f, .3f, 5.3f, 3.1f, ECellBox::Wall}, {2.7f, 2.08f, 3.f, 5.3f, 3.1f, ECellBox::Wall}, {5.4f, 2.08f, 5.7f, 5.3f, 3.1f, ECellBox::Wall}, {8.1f, 2.08f, 8.4f, 5.3f, 3.1f, ECellBox::Wall},
	{.3f, 2.17f, 2.7f, 2.23f, 2.54f, ECellBox::Bars}, {3.f, 2.17f, 5.4f, 2.23f, 2.54f, ECellBox::Bars}, {5.7f, 2.17f, 8.1f, 2.23f, 2.54f, ECellBox::Bars},
	Bunk(.3f), Basin(.3f), Pail(.3f), Bunk(3.f), Basin(3.f), Pail(3.f), Bunk(5.7f), Basin(5.7f), Pail(5.7f),
	{10.23f, 1.44f, 11.09f, 3.96f, 1.31f, ECellBox::Thing}, {5.9f, .03f, 8.f, .41f, .48f, ECellBox::Thing}};
constexpr Pt Round[] = {{11.6f, 2.62f}, {11.5f, 1.05f}, {9.f, 1.f}, {1.5f, 1.f}};   // from his chair round the desk and along the cells
} // namespace ward

struct WardPlan { // every number of section 5. Metres and seconds
	const CellBox* Boxes = ward::Boxes; int BoxCount = int(std::size(ward::Boxes)); const Pt* Round = ward::Round; int RoundCount = int(std::size(ward::Round)); Pt Desk = ward::Round[0];
	CellDef Cells[3] = {ward::Cell(.3f, false, false), ward::Cell(3.f, true, true), ward::Cell(5.7f, false, false)};
	// what he does
	float CutTime = 18.f; int Cuts = 4; float FileTime = .5f, SlowTime = 2.f, NewBars = 1.5f, Break = 5.f, Climb = 3.5f;   // FileTime and NewBars: times CutTime. SlowTime: with C
	float GoUp = 1.f, Drop = .8f, Wipe = 1.5f, GetUp = .5f, Serve = 1.5f, Search = 3.f, Blanket = 3.f, Walk = 1.5f, Slow = .8f;
	// Hobb
	float FirstA = 24.f, FirstB = 34.f, GapA = 35.f, GapB = 60.f, LateA = 55.f, LateB = 85.f, LateFrom = 1.f, LateTo = 4.f;   // from sitting down to standing up; Late: hours in which he dozes
	float Warning = 5.5f, StandUp = .4f, Pace = 1.25f, Look = 2.5f, Listen = 1.5f, Run = 2.4f, RunLook = 4.f, TalkWait = 10.f, Notice = .4f, DustLook = .8f, Soon = 20.f, DogFor = 45.f;   // Warning: from the keys, or from the moment he listens, until he can see a man at the bars of this cell, never less: so long he stands and jingles, or listens. StandUp, Listen: the least of that. Notice: so long he has to see him at the bars
	float EmptyMin = 35.f, AwayLong = 20.f;   // an empty bed is never seen sooner. AwayLong: the player was outside longer than this: Hobb sits at his desk when he comes back
	// what he hears: metres, and what makes them fewer
	float Scrape = 9.f, Quiet = 4.f, Corner = 16.f, Rain = .55f, Train = .3f, Doze = .6f, Phone = .5f, Dog = .4f, Heard = 2.f, HeardCorner = 1.f, Forget = .2f;
	float TrainA = 55.f, TrainB = 90.f, TrainFor = 9.f, PhoneA = 120.f, PhoneB = 500.f, PhoneFor = 25.f, HintFirst = 45.f, HintAgain = 35.f;
};
inline constexpr WardPlan Ward{};

struct CellSave { int Cell = 1, Cuts = 0, Tries = 0, Place = 0; float Work = 0.f; ETool Tool = ETool::None; bool bOpen = false; };   // Cell 0 to 2, he is in 1 or 2. Tries: how often he was found in this stay. Place: where the iron lies, 0 brick, 1 slat, 2 bucket. Work: 0 to 1 of this cut, or of the corner when all cuts are done
constexpr int HidePlace(uint32_t Seed, bool bFirst) { return bFirst ? 0 : int((Seed * 2654435761u >> 16) % 3u); }                     // once for each arrest
struct CellIn { float X = 0.f, Y = 0.f, Yaw = 0.f, Pitch = 0.f; bool bUse = false, bNew = false, bLow = false, bRain = false; float Hour = 21.f; bool bAway = false; };   // X right, Y ahead, -1 to 1. bUse: E held, bNew: pressed in this step. bLow: C held: works slowly; with E let go he drops down. bAway: the player is outside
struct CellShow { float On = 0.f, Cell = 0.f, Cuts = 0.f, Work = 0.f, Loud = 0.f, Hears = 0.f, HobbX = 0.f, HobbY = 0.f, HobbYaw = 0.f, HobbDoes = 0.f, Brick = 0.f, Tool = 0.f, Lying = 0.f, Dust = 0.f, Nights = 0.f, Bail = 0.f, Who = 0.f, Held = 0.f; };
// Loud: at the bars, what E does or would do now: 1 and more: Hobb hears it. Hears: 0 to 1, how near he is to calling or coming. Brick: 0 to 1 how far it is drawn, 1 out and searched. Lying: ECellPose. Dust: 1 on the sill. Nights to Held come from the book of NRJail.h

class CellRoom {
public:
	std::vector<CellCue> Cues; ECellDo Done = ECellDo::None; bool bNeighbour = true, bMates = false;   // bNeighbour: somebody is in cell 1. bMates: partners sit in cell 3. Hobb stops there too

	CellRoom(const WardPlan& Plan, uint32_t Seed, const CellSave& From, float Hard_ = 1.f) : W(Plan), K(From), Hard(std::clamp(Hard_, 1.f, 3.f)), R(Seed * 2654435761u + 0x9E3779B9u) {
		if (!R) R = 1u; for (int N = 0; N < 4; ++N) Dice();
		K.Cell = K.Cell == 2 ? 2 : 1; K.Cuts = std::clamp(K.Cuts, 0, W.Cuts); K.Tries = std::clamp(K.Tries, 0, 9); K.Place = K.Place < 0 || K.Place > 2 ? 0 : K.Place; K.Work = K.Work >= 0.f && K.Work < 1.f ? K.Work : 0.f; if (K.Tool >= ETool::Count) K.Tool = ETool::None; if (K.bOpen) { K.Cuts = W.Cuts; K.Work = 0.f; } if (K.Cuts > 0 && !W.Cells[K.Cell].bLoose && K.Tries == 0) K.Tries = 1;
		for (int N = 1; N < W.RoundCount; ++N) Length += W.Round[N - 1].Dist(W.Round[N]); Me = Mine().Side; for (int C = 0; C < 3; ++C) for (Along = 0.f; Along < Length && !CanSee(W.Cells[C].Stand); Along += .05f) SightAt[C] = Along; Along = 0.f; Next = In(W.FirstA, W.FirstB); TrainAt = In(10.f, W.TrainB); PhoneAt = In(W.PhoneA, W.PhoneB); HintAt = W.HintFirst; }

	void Step(float Dt, const CellIn& I) { Done = ECellDo::None; bFound = false; bool bNew = I.bNew; for (Dt = std::isfinite(Dt) ? std::min(Dt, 1.f) : 0.f; Dt > 1e-6f && !bOut; Dt -= .05f) { Part(std::min(Dt, .05f), I, bNew); bNew = false; } }

	ECellDo Before() const { // what E does now
		if (Pose == ECellPose::AtBars || Pose == ECellPose::GoesUp) return AtWindow(); if (Pose != ECellPose::Stands && Pose != ECellPose::Lies) return ECellDo::None;
		ECellDo Best = Pose == ECellPose::Lies ? ECellDo::Bunk : ECellDo::None; float Most = Pose == ECellPose::Lies ? .75f : .80f; const float Fx = -std::sin(Yaw) * std::cos(Pitch), Fy = std::cos(Yaw) * std::cos(Pitch), Fz = std::sin(Pitch);
		const auto Try = [&](ECellDo D, float X0, float X1, float Y, float Z, float Reach) { const float X = std::clamp(Me.X, X0, X1), Dx = X - Me.X, Dy = Y - Me.Y, Dz = Z - EyeZ(), Flat = std::hypot(Dx, Dy); if (Flat > Reach) return; const float C = (Dx * Fx + Dy * Fy + Dz * Fz) / std::max(.01f, std::hypot(Flat, Dz)); if (C > Most) { Most = C; Best = D; } };
		const float X = Mine().X0; Try(AtWindow(), X + .7f, X + 1.7f, ward::Back, 2.35f, 1.9f); if (Pose == ECellPose::Lies) return Best;
		Try(ECellDo::Bunk, X + .1f, X + .5f, 4.55f, .55f, 1.6f); Try(ECellDo::Hobb, X + .1f, X + 2.3f, ward::Front, 1.5f, .9f); if (Mine().bNeighbour) Try(ECellDo::Wall, X, X, 2.75f, 1.45f, 1.1f);
		if (Mine().bLoose && K.Tool == ETool::None) { if (!(Looked & 1)) Try(ECellDo::Brick, X + 1.7f, X + 1.85f, ward::Back, .68f, 1.3f); if (!(Looked & 2)) Try(ECellDo::Slat, X + .6f, X + .69f, 3.55f, .42f, 1.3f); if (!(Looked & 4)) Try(ECellDo::Bucket, X + 2.12f, X + 2.12f, 4.17f, .25f, 1.3f); }
		if (K.Cuts >= W.Cuts && !bBlanket) Try(ECellDo::Blanket, X + .2f, X + .5f, 3.5f, .62f, 1.4f); return Best; }

	bool Give(ETool T) { if (T <= ETool::None || T >= ETool::Count || K.Tries >= 2 || bOut) return false; if (T > K.Tool) { K.Tool = T; Say(ECellCue::ToolFound, Window(), float(int(T))); } return true; }   // through the window. False: Hobb takes whatever comes to this window now
	void Dog(float Seconds = Ward.DogFor) { Busy = Seconds > 0.f ? std::min(Seconds, W.DogFor) : 0.f; }   // Dot talks to him at the front door: no round so long, and he hears less. Never longer than DogFor: with 90 s even one who never listens was always out. Counts while the player is inside
	void Chain() { if (bOut || Pose == ECellPose::Climbs) return; K.Cuts = W.Cuts; K.Work = 0.f; K.bOpen = true; bHeard = true; Say(ECellCue::CornerOut, Window(), 1.f); StartClimb(); }   // the whole grille is gone. He climbs at once
	bool Out() const { return bOut; }
	bool Heard() const { return bHeard; }       // with Out: they know it already, heat 2
	bool Found() const { return bFound; }       // in this step Hobb found him at the bars. He is in cell 3 now
	float Alarm() const { return !bOut || bBlanket ? -1.f : bHeard ? 0.f : EmptyIn; }   // with Out: seconds until the empty bed is seen, below 0: at six in the morning
	float Loudness(bool bLow) const { return Reach(AtWindow() == ECellDo::Corner ? W.Corner : bLow ? W.Quiet : W.Scrape) / std::max(.5f, Window().Dist(HobbAt())); }   // 1 and more: he hears it
	bool CanSee(Pt P) const { const Pt H = HobbAt(); for (int N = 0; N < W.BoxCount; ++N) if (W.Boxes[N].Kind == ECellBox::Wall && Cuts(W.Boxes[N], H, P)) return false; return true; }
	bool MayChange() const { return (Pose == ECellPose::Stands || Pose == ECellPose::Lies) && Does != EHobb::LooksIn && Does != EHobb::Runs && Does != EHobb::Listens; }   // to Dot, Sal or Augie: not from the window, not while Hobb looks in or comes because of a noise
	Pt At() const { return Me; }
	Pt Window() const { return {Mine().X0 + .85f, 5.1f}; }
	Pt HobbAt() const { float S = Along; for (int N = 1; N < W.RoundCount; ++N) { const Pt A = W.Round[N - 1], B = W.Round[N]; const float L = A.Dist(B); if (S <= L || N + 1 == W.RoundCount) { const float T = std::clamp(S / L, 0.f, 1.f); return {A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T}; } S -= L; } return W.Desk; }
	float EyeZ() const { const float T = PoseLeft; switch (Pose) { case ECellPose::Lies: return ward::EyeBed; case ECellPose::AtBars: return ward::EyeBars; case ECellPose::GoesUp: return ward::EyeBars + (EyeFrom - ward::EyeBars) * T / W.GoUp; case ECellPose::Drops: return ward::EyeBed + (EyeFrom - ward::EyeBed) * T / W.Drop; case ECellPose::GetsUp: return ward::EyeUp + (ward::EyeBed - ward::EyeUp) * T / W.GetUp; case ECellPose::Climbs: return ward::EyeBars + .3f; default: return ward::EyeUp; } }
	ECellPose Posture() const { return Pose; }
	EHobb Hobb() const { return Does; }
	float Hold() const { return std::clamp(HandNeeds > 0.f ? HandFor / HandNeeds : 0.f, 0.f, 1.f); }   // 0 to 1, the ring at the key. The cuts have their own
	bool Blanket() const { return bBlanket; }
	bool MustDrop() const { return !bKnows && Pose == ECellPose::AtBars && Does >= EHobb::StandsUp && !K.bOpen; }   // he comes, and the player has never got down by himself yet: the screen says how, once
	bool Free(Pt P) const { if (P.X < Mine().X0 + ward::Body || P.X > Mine().X1 - ward::Body || P.Y < ward::Front + ward::Body || P.Y > ward::Back - ward::Body) return false; for (int N = 0; N < W.BoxCount; ++N) { const CellBox& B = W.Boxes[N]; if (P.X > B.X0 - ward::Body && P.X < B.X1 + ward::Body && P.Y > B.Y0 - ward::Body && P.Y < B.Y1 + ward::Body) return false; } return true; }
	CellSave Keep() const { return K; }
	CellShow Show() const { CellShow S; const Pt H = HobbAt(); S.On = 1.f; S.Cell = float(K.Cell); S.Cuts = float(K.Cuts); S.Work = K.Work; S.Loud = Pose == ECellPose::AtBars && K.Tool != ETool::None && !K.bOpen ? std::min(9.f, Loudness(bLowNow)) : 0.f; S.Hears = std::min(1.f, HeardFor / Limit()); S.HobbX = H.X; S.HobbY = H.Y; S.HobbYaw = HobbYaw; S.HobbDoes = float(int(Does)); S.Brick = (Looked & 1) || K.Tool != ETool::None ? 1.f : Hand == ECellDo::Brick ? Hold() : 0.f; S.Tool = float(int(K.Tool)); S.Lying = float(int(Pose)); S.Dust = bDust ? 1.f : 0.f; return S; }

private:
	const WardPlan& W; CellSave K; float Hard; uint32_t R; Pt Me; float Yaw = 0.f, Pitch = 0.f, PoseLeft = 0.f, EyeFrom = ward::EyeUp, HandFor = 0.f, HandNeeds = 0.f, WipeFor = 0.f, LetGo = 0.f, Making = 0.f, ScrapeIn = 0.f;
	ECellPose Pose = ECellPose::Stands; ECellDo Hand = ECellDo::None; Pt MeFrom; int Looked = 0, Warned = 0; bool bArmed = false, bStick = false, bLowNow = false, bDust = false, bSwept = false, bBlanket = false, bOut = false, bHeard = false, bFound = false, bRaining = false, bKnows = false;
	float Clock = 0.f, AwayFor = 0.f, Hour = 21.f, TrainAt = 0.f, TrainLeft = 0.f, PhoneAt = 0.f, PhoneLeft = 0.f, Busy = 0.f, HintAt = 0.f, HeardFor = 0.f, EmptyIn = 0.f;
	EHobb Does = EHobb::Sits; float Length = 0.f, Along = 0.f, StepIn = 0.f, Next = 0.f, Wait = 0.f, SeenFor = 0.f, LookFor = 0.f, HobbYaw = 1.57f; int Stops[6] = {}, StopCount = 0, StopAt = 0; bool bRun = false, bCalled = false, bTalked = false; float SightAt[3] = {};

	uint32_t Dice() { R ^= R << 13; R ^= R >> 17; R ^= R << 5; return R; }
	float In(float A, float B) { return A + (B - A) * float(Dice() >> 8) / 16777216.f; }
	const CellDef& Mine() const { return W.Cells[K.Cell]; }
	void Say(ECellCue C, Pt P, float V = 0.f) { Cues.push_back({C, P, V}); }
	float Jingles() const { return std::max(W.StandUp, W.Warning - SightAt[K.Cell] / W.Pace); }
	float Listening() const { return std::max(W.Listen, W.Warning - std::max(0.f, SightAt[K.Cell] - Along) / W.Run); }
	bool Late() const { return Hour >= W.LateFrom && Hour < W.LateTo; }
	bool AtDesk() const { return Does <= EHobb::Telephones || (Does == EHobb::Listens && Along <= 0.f); }
	float Limit() const { return AtWindow() == ECellDo::Corner ? W.HeardCorner : W.Heard; }
	ECellDo AtWindow() const { return K.bOpen ? ECellDo::Climb : K.Cuts >= W.Cuts ? ECellDo::Corner : ECellDo::Bar; }
	float Reach(float Metres) const { float D = Metres * (bRaining ? W.Rain : 1.f) * (TrainLeft > 0.f ? W.Train : 1.f); if (Does <= EHobb::Telephones) D *= (Late() ? W.Doze : 1.f) * (PhoneLeft > 0.f ? W.Phone : 1.f) * (Busy > 0.f ? W.Dog : 1.f); return D; }
	static bool Cuts(const CellBox& B, Pt P, Pt Q) { float T0 = 0.f, T1 = 1.f; const float D[2] = {Q.X - P.X, Q.Y - P.Y}, O[2] = {P.X, P.Y}, L[2] = {B.X0, B.Y0}, H[2] = {B.X1, B.Y1}; for (int N = 0; N < 2; ++N) { if (std::fabs(D[N]) < 1e-6f) { if (O[N] < L[N] || O[N] > H[N]) return false; continue; } float A = (L[N] - O[N]) / D[N], Z = (H[N] - O[N]) / D[N]; if (A > Z) std::swap(A, Z); T0 = std::max(T0, A); T1 = std::min(T1, Z); if (T0 > T1) return false; } return true; }
	float StopOf(int Cell) const { float S = 0.f, Best = 0.f, Near = 1e9f; for (int N = 1; N < W.RoundCount; ++N) { const Pt A = W.Round[N - 1], B = W.Round[N], P = W.Cells[Cell].Stop; const float L = A.Dist(B), T = std::clamp(((P.X - A.X) * (B.X - A.X) + (P.Y - A.Y) * (B.Y - A.Y)) / (L * L), 0.f, 1.f), D = P.Dist({A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T}); if (D < Near - 1e-4f) { Near = D; Best = S + L * T; } S += L; } return Best; }

	void Part(float Dt, const CellIn& I, bool bNew) {
		Hour = std::isfinite(I.Hour) ? I.Hour : Hour; bRaining = I.bRain; if (std::isfinite(I.Yaw)) Yaw = I.Yaw; if (std::isfinite(I.Pitch)) Pitch = std::clamp(I.Pitch, -1.5f, 1.5f);
		if (I.bAway && Pose != ECellPose::Climbs) { if (Pose != ECellPose::Lies) { Pose = ECellPose::Lies; Me = Mine().Bed; PoseLeft = 0.f; } Hand = ECellDo::None; HandFor = HandNeeds = Making = 0.f; if ((AwayFor += Dt) > W.AwayLong && Does > EHobb::Telephones) Sit(false); return; } // the whole cell stands still, so that changing over is no way round Hobb
		AwayFor = 0.f; Clock += Dt;
		if (TrainLeft > 0.f) { if ((TrainLeft -= Dt) <= 0.f) { TrainAt = Clock + In(W.TrainA, W.TrainB); Say(ECellCue::TrainGone, Window()); } } else if (Clock >= TrainAt) { TrainLeft = W.TrainFor; Say(ECellCue::TrainComes, Window()); }
		if (Clock >= HintAt && Mine().bLoose && K.Tool == ETool::None && !(Looked >> K.Place & 1)) { HintAt = Clock + W.HintAgain; Say(ECellCue::Crumbs, Hidden(), float(K.Place)); }
		Making = 0.f; Man(Dt, I, bNew); Ear(Dt); Guard(Dt); Eyes(Dt);
	}

	// ---- he ----
	Pt Hidden() const { const float X = Mine().X0; return K.Place == 0 ? Pt{X + 1.77f, 5.3f} : K.Place == 1 ? Pt{X + .65f, 3.55f} : Pt{X + 2.12f, 4.17f}; }
	void To(ECellPose P, float For) { EyeFrom = EyeZ(); MeFrom = Me; Pose = P; PoseLeft = For; Hand = ECellDo::None; HandFor = HandNeeds = LetGo = WipeFor = 0.f; }
	void StartClimb() { To(ECellPose::Climbs, W.Climb); Me = Mine().Stand; Say(ECellCue::ClimbsOut, Window()); }
	void Man(float Dt, const CellIn& I, bool bNew) {
		const float Sx = std::isfinite(I.X) ? std::clamp(I.X, -1.f, 1.f) : 0.f, Sy = std::isfinite(I.Y) ? std::clamp(I.Y, -1.f, 1.f) : 0.f, Push = std::min(1.f, std::hypot(Sx, Sy)); const bool bStickNew = Push > .4f && !bStick; bStick = Push > .4f; bLowNow = I.bLow; if (bNew) bArmed = true; if (!I.bUse) bArmed = false;
		if (PoseLeft > 0.f) { PoseLeft = std::max(0.f, PoseLeft - Dt); const Pt To_ = Pose == ECellPose::GetsUp ? Mine().Side : Pose == ECellPose::Drops ? Mine().Bed : Mine().Stand; const float All = Pose == ECellPose::GetsUp ? W.GetUp : Pose == ECellPose::Drops ? W.Drop : Pose == ECellPose::GoesUp ? W.GoUp : W.Climb, T = 1.f - PoseLeft / All; Me = {MeFrom.X + (To_.X - MeFrom.X) * T, MeFrom.Y + (To_.Y - MeFrom.Y) * T}; }
		switch (Pose) {
		case ECellPose::Stands: {
			if (bNew) { Hand = Before(); HandFor = 0.f; HandNeeds = 0.f; Press(); if (Pose != ECellPose::Stands) return; }
			if (!I.bUse || bStickNew || (Hand != ECellDo::None && Before() != Hand)) { Hand = ECellDo::None; HandFor = HandNeeds = 0.f; }
			if (Hand != ECellDo::None && HandNeeds > 0.f) { if (!Watched()) HandFor += Dt; if (HandFor >= HandNeeds) Finish(); return; }
			if (Push > .05f) { const float V = (I.bLow ? W.Slow : W.Walk) * Dt, C = std::cos(Yaw), S = std::sin(Yaw), Dx = (Sx * C - Sy * S) * V, Dy = (Sx * S + Sy * C) * V; if (Free({Me.X + Dx, Me.Y})) Me.X += Dx; if (Free({Me.X, Me.Y + Dy})) Me.Y += Dy; }
			break; }
		case ECellPose::GoesUp: if (Leaves(I, bStickNew, Dt)) return; if (PoseLeft <= 0.f) { Pose = ECellPose::AtBars; } break;
		case ECellPose::AtBars:
			if (Leaves(I, bStickNew, Dt)) return; if (!I.bUse || !bArmed) return;
			if (K.bOpen) { StartClimb(); return; }
			if (K.Tool == ETool::None) { bArmed = false; Say(ECellCue::NeedsTool, Window()); return; }
			bDust = true; if (K.Cuts < W.Cuts) { Making = I.bLow ? W.Quiet : W.Scrape; K.Work += Dt / (W.CutTime * Hard * (K.Tool == ETool::File ? W.FileTime : 1.f) * (I.bLow ? W.SlowTime : 1.f)); if ((ScrapeIn -= Dt) <= 0.f) { ScrapeIn = I.bLow ? 1.5f : .8f; Say(ECellCue::Scrape, Window(), Loudness(I.bLow)); } if (K.Work >= 1.f) { K.Work = 0.f; ++K.Cuts; Say(ECellCue::CutDone, Window(), float(K.Cuts)); if (K.Cuts >= W.Cuts) { bArmed = false; HeardFor = 0.f; } } }
			else { Making = W.Corner; if ((ScrapeIn -= Dt) <= 0.f) { ScrapeIn = 1.f; Say(ECellCue::CornerBreaks, Window(), Loudness(false)); } if ((K.Work += Dt / W.Break) >= 1.f) { K.Work = 0.f; K.bOpen = true; bArmed = false; Say(ECellCue::CornerOut, Window()); } }
			break;
		case ECellPose::Drops: if (Hand == ECellDo::Bunk) { if (I.bUse) HandFor += Dt; else { Hand = ECellDo::None; HandFor = HandNeeds = 0.f; } } if (PoseLeft <= 0.f) Pose = ECellPose::Lies; break;
		case ECellPose::Lies:
			if (bDust && (WipeFor += Dt) >= W.Wipe) { bDust = false; WipeFor = 0.f; }
			if (bStickNew) { To(ECellPose::GetsUp, W.GetUp); return; }
			if (bNew) { Hand = Before(); HandFor = 0.f; HandNeeds = 0.f; Press(); } if (!I.bUse) { Hand = ECellDo::None; HandFor = HandNeeds = 0.f; } else if (Hand == ECellDo::Bunk && HandNeeds > 0.f && (HandFor += Dt) >= HandNeeds) { Done = ECellDo::Bunk; Hand = ECellDo::None; HandFor = HandNeeds = 0.f; }
			break;
		case ECellPose::GetsUp: if (PoseLeft <= 0.f) { Pose = ECellPose::Stands; } break;
		case ECellPose::Climbs: if (PoseLeft <= 0.f) Leave(); break;
		default: break; }
	}
	bool Leaves(const CellIn& I, bool bStickNew, float Dt) { LetGo = !I.bUse && I.bLow ? LetGo + Dt : 0.f; if (!bStickNew && LetGo < .18f) return false; bKnows = true; To(ECellPose::Drops, W.Drop); return true; }   // C alone, or any step: down on the bunk
	bool Watched() const { return Does == EHobb::LooksIn && std::fabs(Along - StopOf(K.Cell)) < .05f; }
	void Press() {
		switch (Hand) {
		case ECellDo::Bunk: if (Pose == ECellPose::Stands) To(ECellPose::Drops, W.Drop); Hand = ECellDo::Bunk; HandNeeds = W.Serve; break;
		case ECellDo::Bar: case ECellDo::Corner: case ECellDo::Climb: To(ECellPose::GoesUp, W.GoUp); break;
		case ECellDo::Hobb: if (Watched()) { Done = ECellDo::Hobb; bTalked = true; } else { Say(ECellCue::Calls, Me); if (AtDesk() && Busy <= 0.f && PhoneLeft <= 0.f && Does != EHobb::Listens) bCalled = true; } Hand = ECellDo::None; break;
		case ECellDo::Wall: Say(ECellCue::Knock, Me); Done = ECellDo::Wall; Hand = ECellDo::None; break;
		case ECellDo::Brick: case ECellDo::Slat: case ECellDo::Bucket: HandNeeds = W.Search; break;
		case ECellDo::Blanket: HandNeeds = W.Blanket; break;
		default: break; }
	}
	void Finish() {
		if (Hand == ECellDo::Blanket) { bBlanket = true; Say(ECellCue::BedMade, Mine().Bed); }
		else { const int P = int(Hand) - int(ECellDo::Brick); Looked |= 1 << P; if (P == 0) Say(ECellCue::BrickOut, Me); if (P == K.Place) { K.Tool = ETool::Iron; Say(ECellCue::ToolFound, Me, 1.f); } else Say(ECellCue::Nothing, Me, float(P)); }
		Done = Hand; Hand = ECellDo::None; HandFor = HandNeeds = 0.f;
	}
	void Leave() { bOut = true; const float My = StopOf(K.Cell); float T = PhoneLeft + Busy; if (AtDesk()) T += Next + Jingles() + My / W.Pace; else if (Does == EHobb::StandsUp) T = Wait + My / W.Pace; else if (StopAt < StopCount && Stops[StopAt] >= 0 && Along < My) T = (My - Along) / W.Pace; else T += Along / W.Pace + W.GapA + My / W.Pace; EmptyIn = std::max(W.EmptyMin, T); }

	// ---- what Hobb hears ----
	void Ear(float Dt) {
		if (Making <= 0.f || Reach(Making) < Window().Dist(HobbAt())) { HeardFor = std::max(0.f, HeardFor - W.Forget * Dt); return; }
		if ((HeardFor += Dt) < Limit() || Does == EHobb::Listens || Does == EHobb::Runs) return; const bool bCorner = K.Cuts >= W.Cuts; HeardFor = 0.f; ++Warned; if (bCorner) bHeard = true;
		if (!bCorner && Warned < 2 && AtDesk()) { Say(ECellCue::Quiet, HobbAt(), float(Warned)); Next = std::min(Next, In(W.Soon * .5f, W.Soon) - Jingles()); return; }
		Say(AtDesk() ? ECellCue::Listens : ECellCue::Quiet, HobbAt(), float(Warned)); Does = EHobb::Listens; Wait = Listening(); }

	// ---- Hobb ----
	void Plan(bool bOnlyMine) { StopCount = StopAt = 0; if (bOnlyMine) { Stops[StopCount++] = K.Cell; return; } int List[3], N = 0; for (int C = 2; C >= 0; --C) if (C == K.Cell || (C == 0 && bNeighbour) || (C == 2 && bMates)) List[N++] = C; for (int C = 0; C < N; ++C) Stops[StopCount++] = List[C]; for (int C = N - 2; C >= 0; --C) Stops[StopCount++] = List[C]; }
	void Sit(bool bSay) { if (bSay) Say(ECellCue::SitsDown, W.Desk); Does = EHobb::Sits; Along = 0.f; StopCount = StopAt = 0; bRun = bCalled = bTalked = false; if (Pose != ECellPose::Climbs) bHeard = false; HobbYaw = 1.57f; Next = Late() ? In(W.LateA, W.LateB) : In(W.GapA, W.GapB); }
	void Guard(float Dt) {
		if (Does == EHobb::Listens) { if ((Wait -= Dt) > 0.f) return; Plan(true); bRun = true; Does = EHobb::Runs; StepIn = 0.f; return; }
		if (AtDesk()) {
			if (Busy > 0.f) { Busy -= Dt; Does = EHobb::Writes; Next = std::max(Next, 10.f); return; }
			if (PhoneLeft > 0.f) { if ((PhoneLeft -= Dt) <= 0.f) { Say(ECellCue::PhoneDown, W.Desk); Does = EHobb::Sits; } return; }
			if (Clock >= PhoneAt) { PhoneAt = 1e9f; PhoneLeft = W.PhoneFor; Does = EHobb::Telephones; Say(ECellCue::PhoneRings, W.Desk); return; }
			Does = Late() ? EHobb::Dozes : std::fmod(Clock, 31.f) < 19.f ? EHobb::Writes : EHobb::Sits; if ((Next -= Dt) > 0.f && !bCalled) return;
			Does = EHobb::StandsUp; Wait = Jingles(); Say(ECellCue::Jingle, W.Desk); return; }
		if (Does == EHobb::StandsUp) { if ((Wait -= Dt) > 0.f) return; Plan(bCalled); Does = EHobb::Walks; StepIn = 0.f; return; }
		if (Does == EHobb::LooksIn) { if (Stops[StopAt] == K.Cell && bTalked) { bTalked = false; Wait = std::max(Wait, 3.f); } if ((Wait -= Dt) > 0.f) return; if (Stops[StopAt] == K.Cell) Say(ECellCue::LooksAway, HobbAt()); ++StopAt; Does = EHobb::Walks; bRun = bCalled = false; return; }
		const float To_ = StopAt < StopCount ? StopOf(Stops[StopAt]) : 0.f, V = (Does == EHobb::Runs ? W.Run : W.Pace) * Dt, Dir = To_ >= Along ? 1.f : -1.f; const Pt Was = HobbAt(); if ((StepIn -= V) <= 0.f) { StepIn += Does == EHobb::Runs ? .95f : .62f; Say(ECellCue::Step, Was, Does == EHobb::Runs ? 1.f : 0.f); }
		if (std::fabs(To_ - Along) > V) { Along += Dir * V; const Pt Is = HobbAt(); if (Is.Dist(Was) > 1e-4f) HobbYaw = std::atan2(-(Is.X - Was.X), Is.Y - Was.Y); return; }
		Along = To_; if (StopAt >= StopCount) { Sit(true); return; } HobbYaw = 0.f; Wait = bRun ? W.RunLook : bCalled ? W.TalkWait : W.Look; Does = EHobb::LooksIn; LookFor = 0.f; if (Stops[StopAt] == K.Cell) Say(ECellCue::LooksIn, HobbAt());
	}

	// ---- what Hobb sees ----
	void Eyes(float Dt) {
		const bool bUp = Pose == ECellPose::AtBars || Pose == ECellPose::Climbs || (Pose == ECellPose::GoesUp && PoseLeft < W.GoUp * .5f), bAbout = Does >= EHobb::Walks && Does != EHobb::Listens && !bOut;
		SeenFor = bUp && bAbout && CanSee(Me) ? SeenFor + Dt : 0.f;
		if (SeenFor >= W.Notice) { SeenFor = 0.f; if (Pose == ECellPose::Climbs) { if (!bHeard) Say(ECellCue::Seen, HobbAt(), 1.f); bHeard = true; return; } if (K.Cuts == 0 && K.Work <= 0.f) { Say(ECellCue::GetDown, HobbAt()); To(ECellPose::Drops, W.Drop); return; } Take(); return; }
		if (!Watched()) { LookFor = 0.f; return; } if ((LookFor += Dt) < W.DustLook || !bDust || bUp) return; if (bSwept || K.bOpen) { Take(); return; } bSwept = true; bDust = false; Say(ECellCue::Sweep, HobbAt()); }
	void Take() { Say(ECellCue::Found, Window()); bFound = true; ++K.Tries; K.Cell = 2; K.Cuts = 0; K.Work = 0.f; K.Tool = ETool::None; K.bOpen = bDust = bHeard = bBlanket = false; Warned = 0; HeardFor = 0.f; Sit(false); Pose = ECellPose::Stands; PoseLeft = 0.f; Hand = ECellDo::None; HandFor = HandNeeds = 0.f; Me = Mine().Side; bArmed = false; }
};

// ---- words ----
constexpr const char* CellDoTexts[] = {"", "Lie down. Hold: sleep till morning", "Call the sergeant", "Pull at the loose brick", "Feel under the bunk", "Look at the handle of the bucket", "Scrape at the bar. Crouch: slow and quiet", "Break the corner out. Loud!", "Climb out", "Knock on the wall", "Make a man of the blanket"};
static_assert(std::size(CellDoTexts) == size_t(ECellDo::Count) && std::size(CellCueNames) == size_t(ECellCue::Count));
inline const char* CellText(const CellRoom& C) { // at the key
	const ECellDo D = C.Before(); const ECellPose P = C.Posture(); if (C.MustDrop()) return "He is coming. Let go and crouch: down!"; if (D == ECellDo::Hobb && C.Hobb() == EHobb::LooksIn) return "Talk to him"; if (D == ECellDo::Bunk && P == ECellPose::Lies) return "Hold: sleep till morning"; if (D == ECellDo::Bar && C.Keep().Tool == ETool::None) return P == ECellPose::AtBars ? "Feel the bars" : "Climb up to the window"; if (P != ECellPose::AtBars && D >= ECellDo::Bar && D <= ECellDo::Climb) return "Up to the window"; return CellDoTexts[int(D)]; }
inline const char* CellSays(const CellCue& Q) { // his own thoughts, one line. What Hobb says stands in NRJail.h
	constexpr const char* Cut[] = {"One.", "Two.", "Three.", "Four. Now it only needs a push, and a noise to hide it."}; constexpr const char* Empty[] = {"Only dust behind it.", "Nothing under here but rust.", "A handle. Just a handle."};
	switch (Q.What) { case ECellCue::ToolFound: return Q.Value > 1.5f ? "A file. Bless her." : "A flat iron. Thank you, Tommy."; case ECellCue::Nothing: return Empty[std::clamp(int(Q.Value), 0, 2)]; case ECellCue::NeedsTool: return "Somebody began to cut here. He had iron."; case ECellCue::CutDone: return Cut[std::clamp(int(Q.Value) - 1, 0, 3)]; case ECellCue::CornerOut: return "It is open."; case ECellCue::BedMade: return "He sleeps better than I do."; default: return ""; } }

} // namespace nr
