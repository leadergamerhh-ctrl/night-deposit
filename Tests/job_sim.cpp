// Plays the whole job many times and reports what happened.
// job_sim [runs] [level 0-2] [skill 0-2] [style 0-5, -1 all]      job_sim trace seed level skill style
#include "job_bot.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <string>
using namespace nr;

struct Tally { int Runs = 0, Won = 0, Loud = 0, Dead = 0, Taken = 0, Civ = 0; float Time = 0.f, LoudTime = 0.f, Bags = 0.f, Downs = 0.f, Crew = 0.f, CrewN = 0.f, Gap = 0.f, Worst = 0.f, Waves = 0.f, Pay = 0.f, Kills = 0.f, Hit = 0.f, Hurt = 0.f, Idle = 0.f, Broken = 0.f, Half = 0.f; };
static double Spent = 0.0, Slow = 0.0; static long Steps = 0, Over2 = 0;

static double Cpu() { timespec T; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &T); return double(T.tv_sec) * 1e3 + double(T.tv_nsec) * 1e-6; } // our own time, whatever else the machine is doing
static bool Matters(EJobCue C) { switch (C) { case EJobCue::Hum: case EJobCue::DoorOpen: case EJobCue::DoorShut: case EJobCue::RainStops: case EJobCue::RainBack: case EJobCue::TrainComes: case EJobCue::TrainGone: case EJobCue::DialTick: case EJobCue::CrewSays: case EJobCue::CopShout: case EJobCue::HitWall: return false; default: return true; } }
// NR_SET="CopError=0.8 WaveBase=9" tries other numbers without building again. After the name, @0 to @2 limits it to one level.
static void Try(JobTune& T, int Level) {
	const char* E = std::getenv("NR_SET"); if (!E) return; std::string S = E; size_t P = 0; while (P < S.size()) { const size_t Q = std::min(S.find(' ', P), S.size()); std::string W = S.substr(P, Q - P); P = Q + 1; const size_t I = W.find('='); if (I == std::string::npos) continue; const float V = float(std::atof(W.c_str() + I + 1)); W = W.substr(0, I); if (const size_t A = W.find('@'); A != std::string::npos) { if (std::atoi(W.c_str() + A + 1) != Level) continue; W = W.substr(0, A); } bool b = false;
#define TRY(N) if (W == #N) { T.N = decltype(T.N)(V); b = true; }
		TRY(CopDamage) TRY(CopError) TRY(CopReact) TRY(MaxAlive) TRY(WaveBase) TRY(WaveStep) TRY(LateStep) TRY(SpawnGap) TRY(LiveShooters) TRY(Assault) TRY(Pause) TRY(CarAfter) TRY(GasHurt) TRY(NerveBreaks) TRY(ArmourWait) TRY(ArmourFill) TRY(HealTo) TRY(HealRate) TRY(FirstWave) TRY(SquadCars) TRY(Patrolmen) TRY(Specials) TRY(PushMore) TRY(DownTime) TRY(ReviveTime)
		TRY(MateHealth) TRY(MateArmour) TRY(MateReact) TRY(MateError) TRY(MateDamage) TRY(MateBurst) TRY(MateTaken) TRY(MateDownTime) TRY(MateDowns) TRY(DownsAllowed) TRY(CampTime) TRY(PressAfter) TRY(Forget) TRY(ReviveHealth)
#undef TRY
		if (!b) std::printf("unknown number %s\n", W.c_str()); }
}
static void Play(uint32_t Seed, int Level, int Skill, EStyle Style, Tally& T, bool bTrace) {
	JobSetup S; S.Seed = Seed; S.Level = EHardness(Level); S.OpenFor = Style == EStyle::Loud && Seed % 2 ? 40.f : 0.f; S.Gun = Seed % 5 == 0 ? EGun::Harbor : Seed % 5 == 1 ? EGun::Longshore : EGun::Riveter; S.Deploy = Seed % 3 ? EDeploy::DoctorsBag : EDeploy::AmmoCrate;
	if (Seed % 4 == 3) for (int K = 0; K < 11; ++K) if ((Seed >> K) & 1) S.Counters.insert(ECounter(5 + K));
	auto J = std::make_unique<Job>(S); Try(J->T, Level); if (const char* D = std::getenv("NR_DRILL")) J->Bit.Seconds *= float(std::atof(D)); JobBot B(*J, Style, Skill, Seed); constexpr float Dt = 1.f / 30.f; float Last = 0.f, Gap = 0.f, Next = 0.f, Hurt = 0.f, Idle = 0.f, IdleMost = 0.f; bool bLeftEarly = false; (void)bLeftEarly;
	while (!J->Over() && J->Stage != EJobStage::Getaway && J->Clock < 1500.f) {
		B.Tick(Dt); const double A = Cpu(); J->Tick(Dt); const double Ms = Cpu() - A; Spent += Ms; Slow = std::max(Slow, Ms); Over2 += Ms > 2.0; ++Steps;
		for (const JobCue& C : J->Cues) { if (Matters(C.What)) { Gap = std::max(Gap, J->Clock - Last); Last = J->Clock; } if (bTrace && C.What != EJobCue::Shot && C.What != EJobCue::HitWall && C.What != EJobCue::DialTick && C.What != EJobCue::NearMiss && C.What != EJobCue::HitBody && C.What != EJobCue::HitMe && C.What != EJobCue::HitMate && C.What != EJobCue::CopTell && C.What != EJobCue::CopShout && C.What != EJobCue::CopSees) { static const char* N[] = {
#define X(Q) #Q,
			NR_JOB_CUES(X)
#undef X
			}; std::printf("      %.1f %s who %d v %.2f\n", J->Clock, N[int(C.What)], C.Who, C.Value); } }
		if (J->Loud()) { Pt G; const EGoal Do = J->Goal(G); bool bClose = false; for (const Cop& C : J->Cops) bClose |= Job::Fights(C) && C.At.Dist(J->Me.At) < 25.f; Idle = (Do == EGoal::Drill || Do == EGoal::Hold) && !bClose ? Idle + Dt : 0.f; IdleMost = std::max(IdleMost, Idle); }
		for (const JobCue& C : J->Cues) if (C.What == EJobCue::HitMe) Hurt += C.Value;
		J->Cues.clear();
		if (bTrace && J->Clock > Next) { Next = J->Clock + 3.f; std::printf("%6.1f st%d me %.1f,%.1f hp%.0f/%.0f %-18s wave %d/%d left %.0f cops %d drill %d %.2f bags %d loaded %d crew %.0f %.0f %.0f mag %d/%d busy %d\n", J->Clock, int(J->Stage), J->Me.At.X, J->Me.At.Y, J->Me.Health, J->Me.Armour, B.Doing, J->Wave, int(J->Phase), J->PhaseLeft, J->PoliceAlive(), int(J->Bit.State), J->Bit.Done, int(J->Bags.size()), J->BagsLoaded(), J->Crew[0].Health, J->Crew[1].Health, J->Crew[2].Health, J->Me.Mag[0], J->Me.Reserve[0], int(J->Me.Busy.Do)); }
		if (!std::isfinite(J->Me.At.X + J->Me.At.Y + J->Me.Health)) { std::printf("BROKEN NUMBERS seed %u\n", Seed); std::exit(1); }
	}
	const bool bWon = J->Stage == EJobStage::Getaway, bStuck = !J->Over() && !bWon; if (bWon) J->ReachHideout(); const JobResult& Q = J->Result; ++T.Runs; T.Won += bWon; T.Loud += Q.bLoud; T.Dead += bStuck; T.Time += J->Clock; T.LoudTime += float(J->SecondsLoud()); T.Bags += bWon ? float(J->BagsLoaded()) : 0.f; T.Downs += float(Q.Downs); T.Waves += float(J->Wave); T.Civ += Q.CivHurt; T.Pay += float(Q.Share); T.Kills += float(Q.CopsDown); if (Q.bLoud) T.Hurt += Hurt / std::max(0.5f, float(J->SecondsLoud()) / 60.f); T.Idle += IdleMost; T.Broken += float(Q.Broken); T.Half += bWon && !J->bPage;
	if (Q.bLoud && J->DamageMine + J->DamageCrew > 200.f) { T.Crew += J->DamageCrew / (J->DamageMine + J->DamageCrew); T.CrewN += 1.f; } if (Q.Shots) T.Hit += float(Q.Hits) / float(Q.Shots); T.Gap += Gap; T.Worst = std::max(T.Worst, Gap);
	if (bStuck) std::printf("DEAD END seed %u level %d skill %d style %s: %s at %.1f,%.1f bags %d loaded %d stage %d\n", Seed, Level, Skill, StyleNames[int(Style)], B.Doing, J->Me.At.X, J->Me.At.Y, int(J->Bags.size()), J->BagsLoaded(), int(J->Stage));
	if (bTrace) std::printf("%s\n", J->ResultJson().c_str());
}
int main(int C, char** V) {
	if (C > 5 && !std::strcmp(V[1], "trace")) { Tally T; Play(uint32_t(std::atoi(V[2])), std::atoi(V[3]), std::atoi(V[4]), EStyle(std::atoi(V[5])), T, true); return 0; }
	const int N = C > 1 ? std::atoi(V[1]) : 10, L0 = C > 2 ? std::atoi(V[2]) : -1, S0 = C > 3 ? std::atoi(V[3]) : -1, Y0 = C > 4 ? std::atoi(V[4]) : -1; int Bad = 0; static const char* Ln[] = {"easy", "normal", "hard"}; static const char* Sn[] = {"clumsy", "decent", "expert"};
	std::printf("%-7s %-7s %-13s %5s %5s %6s %6s %5s %5s %5s %6s %6s %6s %6s %6s %6s %6s %6s %5s\n", "level", "player", "style", "won", "loud", "time", "loud s", "bags", "downs", "waves", "crew", "gap", "worst", "police", "share", "hurt/m", "idle", "broken", "aim");
	for (int L = 0; L < 3; ++L) if (L0 < 0 || L == L0) for (int S = 0; S < 3; ++S) if (S0 < 0 || S == S0) { Tally All; for (int Y = 0; Y < 6; ++Y) if (Y0 < 0 || Y == Y0) {
		Tally T; for (int K = 0; K < N; ++K) Play(uint32_t(1 + K + 100 * Y), L, S, EStyle(Y), T, false); Bad += T.Dead; const float Q = 1.f / float(T.Runs);
		std::printf("%-7s %-7s %-13s %4.0f%% %4.0f%% %5.0fs %5.0fs %5.1f %5.1f %5.1f %5.0f%% %5.0fs %5.0fs %6.1f %5.0f$ %6.0f %5.0fs %6.1f %4.0f%%\n", Ln[L], Sn[S], StyleNames[Y], 100.f * float(T.Won) * Q, 100.f * float(T.Loud) * Q, T.Time * Q, T.LoudTime * Q, T.Won ? T.Bags / float(T.Won) : 0.f, T.Downs * Q, T.Waves * Q, T.CrewN > 0.f ? 100.f * T.Crew / T.CrewN : 0.f, T.Gap * Q, T.Worst, T.Kills * Q, T.Pay * Q, T.Hurt / float(std::max(1, T.Loud)), T.Idle * Q, T.Broken * Q, 100.f * T.Hit * Q);
		if (Y < 3) { All.Runs += T.Runs; All.Won += T.Won; All.Crew += T.Crew; All.CrewN += T.CrewN; } std::fflush(stdout); }
		if (All.Runs) std::printf("%-7s %-7s %-13s %4.0f%%   crew %.0f%%\n", Ln[L], Sn[S], "THREE STYLES", 100.f * float(All.Won) / float(All.Runs), All.CrewN > 0.f ? 100.f * All.Crew / All.CrewN : 0.f); }
	std::printf("%ld steps, %.3f ms on average, %.2f ms worst, %ld over 2 ms, %d dead ends\n", Steps, Spent / double(std::max(1L, Steps)), Slow, Over2, Bad); return Bad != 0;
}
