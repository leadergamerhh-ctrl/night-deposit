// Four people in a cell (NRCell.h). They press keys and turn their heads like a player, and know only what he hears and what the ring and the ear show.
#pragma once
#include "NRCell.h"
#include <random>

namespace nr {

enum class EInmate { Careful, Usual, First, Hasty, Count };
struct InmateDef { const char* Name; float React, Late, Forget, Look; bool bQuiet, bWaits, bBlanket; }; // React: seconds from the jingle until he lets go. Late: how often he goes on too long. Forget: gets up before the dust is wiped. Look: seconds he spends looking round before he pulls at anything
constexpr InmateDef Inmates[] = {{"careful", .6f, 0.f, .03f, 20.f, true, true, true}, {"usual", 1.2f, .15f, .20f, 35.f, true, true, false}, {"the first time", 2.4f, .20f, .35f, 95.f, false, true, false}, {"hasty", 1.4f, .30f, .25f, 6.f, false, false, false}};

class CellBot {
public:
	int Drops = 0, Close = 0, Scares = 0; float Spare = 99.f, WorkTime = 0.f, WaitTime = 0.f, FirstTool = -1.f; // Close: he lay down less than a second before he could be seen. Spare: the least of it
	CellBot(EInmate Who, uint32_t Seed) : D(Inmates[int(Who)]), G(Seed), bQuiet(D.bQuiet) { LookFor = D.Look * U(.7f, 1.3f); }
	CellIn Think(float Dt, const CellRoom& R, bool bRain, float Hour) { // before the step; reads the cues of the step before
		Clock += Dt; CellIn I; I.bRain = bRain; I.Hour = Hour; const CellSave K = R.Keep(); const ECellPose P = R.Posture(); const CellDef& C = Ward.Cells[K.Cell]; TrainFor += Dt;
		for (const CellCue& Q : R.Cues) switch (Q.What) {
			case ECellCue::Jingle: case ECellCue::Listens: Fear(); break;
			case ECellCue::Quiet: bQuiet = bQuiet || D.Look > 50.f || U(0.f, 1.f) < .25f; if (R.Hobb() == EHobb::Listens) Fear(); break;
			case ECellCue::SitsDown: bFear = false; Pause = D.React * U(.5f, 1.5f); break;
			case ECellCue::LooksAway: if (!D.bWaits && U(0.f, 1.f) < .5f) { bFear = false; Pause = 1.f; } break;
			case ECellCue::TrainComes: TrainFor = 0.f; break;
			case ECellCue::TrainGone: TrainFor = 99.f; break;
			case ECellCue::Crumbs: Heard = int(Q.Value); break;
			case ECellCue::Found: bFear = false; Pause = 5.f; break;
			case ECellCue::ToolFound: if (FirstTool < 0.f) FirstTool = Clock; break;
			default: break; }
		if (bFear) ReactIn -= Dt; else Pause -= Dt; const bool bMustHide = bFear && ReactIn <= 0.f;
		const bool bSight = R.Hobb() == EHobb::Walks || R.Hobb() == EHobb::Runs ? R.CanSee(C.Stand) : R.Hobb() == EHobb::LooksIn; if (bSight && !bSaw) { if (DownAt > 0.f) { const float S = Clock - DownAt; Spare = std::min(Spare, S); Close += S < 1.f; } DownAt = -1.f; } bSaw = bSight;
		if (P == ECellPose::AtBars) { // at the bars
			if (bMustHide && !(K.bOpen || (K.Cuts >= Ward.Cuts && K.Work > .05f))) { I.bLow = true; if (!bWasDown) { ++Drops; DownAt = Clock + Ward.Drop; bWasDown = true; bForget = U(0.f, 1.f) < D.Forget; } Press(I, false); return I; }
			bWasDown = false; if (K.Tool == ETool::None && !K.bOpen) { if (!bTried) { Press(I, true); bTried = bUse; } else { I.bLow = true; Press(I, false); } return I; }
			if (K.bOpen) { Press(I, Clock - Flip > .25f && !(Cuts == K.Cuts && !bOpenSeen)); if (!bOpenSeen) { bOpenSeen = true; Flip = Clock; Press(I, false); } return I; }
			if (Cuts != K.Cuts) { Cuts = K.Cuts; if (K.Cuts >= Ward.Cuts) { Flip = Clock; if (D.bBlanket && !bFear) bWantBed = true; } Press(I, false); return I; }
			if (K.Cuts >= Ward.Cuts) { if (bWantBed && !R.Blanket()) { I.bLow = true; Press(I, false); return I; } const float L = R.Loudness(false); const bool bGood = L < .95f && (TrainFor > Ward.TrainFor || TrainFor < 3.f); const bool bGo = (!D.bWaits && !bFear) || K.Work > .05f || (bGood && !bFear) || (Clock > 600.f && !bFear); WaitTime += bGo ? 0.f : Dt; Press(I, bGo && Clock - Flip > .25f); return I; }
			if ((Judge -= Dt) <= 0.f) { Judge = D.React * .4f; bLow = bQuiet && R.Loudness(false) > .95f; bStop = bQuiet && R.Loudness(true) > .95f; } const bool bGo = !bStop; if (bGo) WorkTime += Dt; else WaitTime += Dt; I.bLow = bLow && bGo; Press(I, bGo); return I; }
		if (P == ECellPose::Lies) { // he lies
			bWasDown = false; if (bFear && !bForget) { Press(I, false); return I; } if (bForget) { bForget = false; I.Y = 1.f; Press(I, false); return I; } if (Pause > 0.f || (Cuts < Ward.Cuts && R.Show().Dust > 0.f)) { Press(I, false); return I; }
			if (K.Tool == ETool::None || (bWantBed && !R.Blanket())) { I.Y = 1.f; Press(I, false); return I; } Look(I, R, {C.X0 + 1.f, 5.3f}, 2.35f, Dt); if (R.Before() >= ECellDo::Bar && R.Before() <= ECellDo::Climb) Tap(I, Dt); else Press(I, false); return I; }
		if (P != ECellPose::Stands) { if (P == ECellPose::GoesUp && K.Tool != ETool::None && K.Cuts < Ward.Cuts && !bFear) Press(I, bUse); else Press(I, false); return I; }
		const float X = C.X0; if (LookFor > 0.f) { LookFor -= Dt; const Pt Spots[] = {{X + 1.3f, 2.7f}, {X + 1.1f, 4.4f}, {X + 1.6f, 4.6f}}; const int N = int(Clock / 9.f) % 3; Go(I, R, Spots[N], Spots[N].Y < 3.f ? Pt{X + 1.2f, 1.f} : Pt{X + .4f, 5.3f}, 1.5f, Dt); return I; }
		if (K.Tool == ETool::None) {
			if (!C.bLoose) { Go(I, R, {X + 1.3f, 4.4f}, {X + .4f, 4.5f}, .5f, Dt); return I; } if (!bTried && D.Look > 50.f) { if (Go(I, R, {X + 1.1f, 4.4f}, {X + 1.f, 5.3f}, 2.35f, Dt) && R.Before() == ECellDo::Bar) Tap(I, Dt); return I; }
			Want = bUse ? Want : Heard >= 0 && !(Done & 1 << Heard) ? Heard : !(Done & 1) ? 0 : !(Done & 2) ? 1 : 2; const Pt From[] = {{X + 1.55f, 4.72f}, {X + 1.15f, 3.7f}, {X + 1.5f, 4.3f}}, At[] = {{X + 1.77f, 5.3f}, {X + .65f, 3.55f}, {X + 2.12f, 4.17f}}; const float Z[] = {.68f, .42f, .25f};
			if (Go(I, R, From[Want], At[Want], Z[Want], Dt) && (bUse || R.Before() == ECellDo(int(ECellDo::Brick) + Want))) { Press(I, true); if (R.Done == ECellDo(int(ECellDo::Brick) + Want)) { Done |= 1 << Want; Press(I, false); } } else Press(I, false); return I; }
		if (bFear) { Press(I, false); Go(I, R, {X + 1.3f, 3.2f}, {X + 1.3f, 2.2f}, 1.5f, Dt); return I; } if (Pause > 0.f) return I;
		if (bWantBed && !R.Blanket()) { if (Go(I, R, {X + 1.15f, 3.7f}, {X + .4f, 3.5f}, .62f, Dt) && (bUse || R.Before() == ECellDo::Blanket)) Press(I, true); return I; } bWantBed = false;
		if (Go(I, R, {X + 1.1f, 4.4f}, {X + 1.f, 5.3f}, 2.35f, Dt) && R.Before() >= ECellDo::Bar && R.Before() <= ECellDo::Climb) Tap(I, Dt); else Press(I, false); return I; }
private:
	const InmateDef& D; std::mt19937 G; float Clock = 0.f, LookFor = 0.f, ReactIn = 0.f, Pause = 0.f, TrainFor = 99.f, Judge = 0.f, Yaw = 0.f, Pitch = 0.f, Flip = 0.f, TapFor = 0.f, DownAt = -1.f; int Heard = -1, Done = 0, Cuts = 0, Want = 0; bool bQuiet, bFear = false, bForget = false, bUse = false, bLow = false, bStop = false, bWasDown = false, bTried = false, bOpenSeen = false, bWantBed = false, bSaw = false;
	float U(float A, float B) { return std::uniform_real_distribution<float>(A, B)(G); }
	void Fear() { if (bFear) return; bFear = true; ++Scares; ReactIn = U(0.f, 1.f) < D.Late ? U(D.React, 8.f) : D.React * U(.7f, 1.4f); }
	void Press(CellIn& I, bool bOn) { I.bNew = bOn && !bUse; I.bUse = bUse = bOn; I.Yaw = Yaw; I.Pitch = Pitch; }
	void Tap(CellIn& I, float Dt) { TapFor += Dt; Press(I, TapFor > .1f); if (TapFor > .1f) TapFor = 0.f; }
	static float Near(float A) { while (A > 3.14159f) A -= 6.28318f; while (A < -3.14159f) A += 6.28318f; return A; }
	bool Look(CellIn& I, const CellRoom& R, Pt P, float Z, float Dt) { const Pt M = R.At(); const float Yw = std::atan2(-(P.X - M.X), P.Y - M.Y), Pw = std::atan2(Z - R.EyeZ(), P.Dist(M)), T = 3.5f * Dt; const float Dy = Near(Yw - Yaw), Dp = Pw - Pitch; Yaw += std::clamp(Dy, -T, T); Pitch += std::clamp(Dp, -T, T); I.Yaw = Yaw; I.Pitch = Pitch; return std::fabs(Dy) < .15f && std::fabs(Dp) < .15f; }
	bool Go(CellIn& I, const CellRoom& R, Pt P, Pt At, float Z, float Dt) { const Pt M = R.At(); I.Yaw = Yaw; I.Pitch = Pitch; if (M.Dist(P) < .12f || bUse) return Look(I, R, At, Z, Dt) || bUse; Look(I, R, At, Z, Dt); Pt T = P; if (std::fabs(M.Y - P.Y) > .25f) T = {std::clamp(M.X, Ward.Cells[R.Keep().Cell].X0 + 1.f, Ward.Cells[R.Keep().Cell].X0 + 1.7f), std::fabs(M.X - std::clamp(M.X, Ward.Cells[R.Keep().Cell].X0 + 1.f, Ward.Cells[R.Keep().Cell].X0 + 1.7f)) > .05f ? M.Y : P.Y};
		const float L = std::max(.01f, M.Dist(T)), Dx = (T.X - M.X) / L, Dy = (T.Y - M.Y) / L, C = std::cos(I.Yaw), S = std::sin(I.Yaw), V = std::min(1.f, L * 4.f + .2f); I.X = (Dx * C + Dy * S) * V; I.Y = (-Dx * S + Dy * C) * V; return false; }
};

struct CellNight { int How = 3; float Time = 0.f, Alarm = 0.f, FirstTool = 0.f, Spare = 99.f, Work = 0.f, Wait = 0.f; int Warned = 0, Drops = 0, Close = 0, Scares = 0, Rounds = 0, Sweeps = 0; }; // How: 0 out unseen, 1 out but heard, 2 found, 3 morning
struct NightPlan { bool bRain = true, bFile = false, bDog = false; float Hard = 1.f; int Place = 0, Cell = 1; float Start = 21.f; };
inline CellNight PlayNight(EInmate Who, uint32_t Seed, const NightPlan& P, const WardPlan& W = Ward, bool bTell = false) {
	constexpr float Dt = .05f; CellSave K; K.Place = P.Place; K.Cell = P.Cell; K.Tries = P.Cell == 2; CellRoom R(W, Seed, K, P.Hard); CellBot B(Who, Seed * 7u + 11u); CellNight N; bool bGiven = !P.bFile, bDogged = !P.bDog; const float End = (P.Start < 12.f ? 6.f - P.Start : 30.f - P.Start) * 80.f;
	for (float T = 0.f; T < End; T += Dt) { const float H = std::fmod(P.Start + T / 80.f, 24.f); const CellIn I = B.Think(Dt, R, P.bRain, H); R.Cues.clear(); if (!bGiven && T > 60.f) bGiven = R.Give(ETool::File); if (!bDogged && R.Keep().Work > 0.f) { R.Dog(W.DogFor); bDogged = true; } R.Step(Dt, I);
		for (const CellCue& Q : R.Cues) { N.Warned += Q.What == ECellCue::Quiet || Q.What == ECellCue::Listens; N.Rounds += Q.What == ECellCue::LooksIn; N.Sweeps += Q.What == ECellCue::Sweep; if (bTell && Q.What != ECellCue::Step && Q.What != ECellCue::Scrape) std::printf("%6.1f  %-12s %.2f   x %.2f y %.2f pose %d, %d cuts\n", double(T), CellCueNames[int(Q.What)], double(Q.Value), double(R.At().X), double(R.At().Y), int(R.Posture()), R.Keep().Cuts); }
		N.Time = T; if (R.Found()) { N.How = 2; break; } if (R.Out()) { N.How = R.Heard(); N.Alarm = R.Alarm(); break; } }
	N.FirstTool = B.FirstTool; N.Spare = B.Spare; N.Drops = B.Drops; N.Close = B.Close; N.Scares = B.Scares; N.Work = B.WorkTime; N.Wait = B.WaitTime; return N; }

} // namespace nr
