// Plays the whole job many times and reports what happened.
//   job_sim [runs] [level 0-2, -1 all] [skill 0-2, -1 all] [style 0-6, -1 all] [first seed]
//   job_sim --limits level [runs] [first seed]    the aims of Docs/PHASE4_STEP1.md for one level with the player who belongs to it, all plans; ends with 1 when one is missed (60 runs: about a minute)
//   job_sim --night [runs] [level] [first seed]   the job and the way home by a driver as good as the player: what he really earns
//   job_sim --visit [runs]                        by day: a customer who looks round, goes where he should not, tries the mask and leaves. Nothing may come of it
//   job_sim trace seed level skill style          one job, a line every three seconds
#include "job_bot.h"
#define YawOf YawOfDrive // both headers bring this helper
#include "drive_bot.h"
#undef YawOf
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <string>
using namespace nr;

struct Tally { int Runs = 0, Won = 0, Loud = 0, Dead = 0, Taken = 0, Civ = 0; float Time = 0.f, LoudTime = 0.f, Bags = 0.f, Downs = 0.f, Crew = 0.f, CrewN = 0.f, Gap = 0.f, Worst = 0.f, Waves = 0.f, Pay = 0.f, Kills = 0.f, Hit = 0.f, Hurt = 0.f, Broken = 0.f, Half = 0.f, Dull = 0.f, First = 0.f; int Blow = 0, Lost = 0, Cars = 0, Loud60 = 0, Why[5] = {}; std::vector<float> Fall, Wave, Push; int GasWaves = 0, Gassed = 0, LoudOut = 0, Third = 0, ThirdCame = 0, ThirdAimed = 0; float Rest = 0.f, Fight = 0.f; uint32_t DullSeed = 0, WorstSeed = 0; };
struct Played { bool bWon = false, bLoud = false; float Pay = 0.f, Time = 0.f; std::unique_ptr<Job> J; };
static double Spent = 0.0, Slow = 0.0; static long Steps = 0, Over2 = 0;

static double Cpu() { timespec T; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &T); return double(T.tv_sec) * 1e3 + double(T.tv_nsec) * 1e-6; } // our own time, whatever else the machine is doing
static bool Matters(EJobCue C) { switch (C) { case EJobCue::Hum: case EJobCue::DoorOpen: case EJobCue::DoorShut: case EJobCue::RainStops: case EJobCue::RainBack: case EJobCue::TrainComes: case EJobCue::TrainGone: case EJobCue::DialTick: case EJobCue::CrewSays: case EJobCue::CopShout: case EJobCue::HitWall: return false; default: return true; } }
// NR_SET="CopError=0.8 WaveBase=9" tries other numbers without building again. After the name, @0 to @2 limits it to one level.
static void Try(JobTune& T, int Level) {
	const char* E = std::getenv("NR_SET"); if (!E) return; std::string S = E; size_t P = 0; while (P < S.size()) { const size_t Q = std::min(S.find(' ', P), S.size()); std::string W = S.substr(P, Q - P); P = Q + 1; const size_t I = W.find('='); if (I == std::string::npos) continue; const float V = float(std::atof(W.c_str() + I + 1)); W = W.substr(0, I); if (const size_t A = W.find('@'); A != std::string::npos) { if (std::atoi(W.c_str() + A + 1) != Level) continue; W = W.substr(0, A); } bool b = false;
#define TRY(N) if (W == #N) { T.N = decltype(T.N)(V); b = true; }
		TRY(CopDamage) TRY(CopError) TRY(CopReact) TRY(MaxAlive) TRY(WaveBase) TRY(WaveStep) TRY(LateStep) TRY(SpawnGap) TRY(WaveGap) TRY(FirstGap) TRY(UpBreath) TRY(bPushNoPage) TRY(PushDrill) TRY(LiveShooters) TRY(Assault) TRY(Pause) TRY(CarAfter) TRY(GasHurt) TRY(NerveBreaks) TRY(ArmourWait) TRY(ArmourFill) TRY(HealTo) TRY(HealRate) TRY(FirstWave) TRY(SquadCars) TRY(Patrolmen) TRY(Specials) TRY(PushMore) TRY(PushMost) TRY(Push) TRY(PushLull) TRY(PushGap) TRY(PauseMost) TRY(HostagePause) TRY(TradePause) TRY(CallAt) TRY(CopHealth) TRY(DrillTime) TRY(NoPage) TRY(PayScale) TRY(WavePay) TRY(WavePayMost) TRY(Courage) TRY(Warning) TRY(GasEvery) TRY(DownTime) TRY(ReviveTime) TRY(PhoneFirst) TRY(DownBreath) TRY(FirstExtra) TRY(DownNear) TRY(NerveLeast) TRY(SafePlate)
		TRY(MateHealth) TRY(MateArmour) TRY(MateReact) TRY(MateError) TRY(MateDamage) TRY(MateBurst) TRY(MateTaken) TRY(MateDownTime) TRY(MateDowns) TRY(DownsAllowed) TRY(CampTime) TRY(PressAfter) TRY(Forget) TRY(ReviveHealth)
#undef TRY
		if (!b) std::printf("unknown number %s\n", W.c_str()); }
}
// Nothing to do, as he sees it: the words only ask him to wait, his hands are empty, and there is no policeman whom he can see or who has him in his sights. Who hides behind a wall or runs away is no company.
static bool Idle(const Job& J, bool bNews) {
	const Hero& M = J.Me; Pt G; const EGoal Do = J.Goal(G); if ((Do != EGoal::Drill && Do != EGoal::Hold) || J.Twist.Task != EStep::None || M.Busy.Do != EDo::None || M.Bag || M.bDown || M.bTaken || M.bInCar || M.ReloadLeft > 0.f) return false;
	if (J.Loud()) { if (M.HurtAgo <= 3.f) return false; for (const Cop& C : J.Cops) if (Job::Fights(C) && (C.Target == 0 || (C.At.Dist(M.At) < 45.f && J.W.Sees(M.At, J.EyeOfMe(), C.At, C.Z + 1.5f)))) return false; return true; }
	if (bNews) return false; for (const Cop& C : J.Cops) if (Job::Fights(C) && C.At.Dist(M.At) < 25.f) return false; for (const Guard& Q : J.H.Guards) if (Q.Up() && Q.At.Dist(M.At) < 12.f) return false; return true;
}
static Played Play(uint32_t Seed, int Level, int Skill, EStyle Style, Tally& T, bool bTrace, bool bWay = false, const std::set<ECounter>* Ready = nullptr, bool bFollow = false) { // bFollow: he knows only what the screen says. bWay: the way home comes after it, so nobody is paid yet. Ready: how the shop has prepared, else some of the seeds bring preparations
	JobSetup S; S.Seed = Seed; S.Level = EHardness(Level); S.OpenFor = Seed % 2 ? 40.f : 0.f; S.Gun = Seed % 5 == 0 ? EGun::Harbor : Seed % 5 == 1 ? EGun::Longshore : EGun::Riveter; S.Deploy = Seed % 3 ? EDeploy::DoctorsBag : EDeploy::AmmoCrate;
	if (Ready) S.Counters = *Ready; else if (Seed % 4 == 3) for (int K = 0; K < 11; ++K) if ((Seed >> K) & 1) S.Counters.insert(ECounter(5 + K));
	auto J = std::make_unique<Job>(S); Try(J->T, Level); if (const char* D = std::getenv("NR_DRILL")) J->Bit.Seconds *= float(std::atof(D)); if (J->T.DrillTime != JobTune::For(EHardness(Level)).DrillTime) J->Bit.Seconds *= J->T.DrillTime / JobTune::For(EHardness(Level)).DrillTime; JobBot B(*J, Style, Skill, Seed); B.bFollow = bFollow; constexpr float Dt = 1.f / 30.f; float Last = 0.f, Gap = 0.f, Next = 0.f, Hurt = 0.f, Dull = 0.f, DullMost = 0.f, First = -1.f, Whole = 0.f; int Why = -1; bool bCars = false, bGas = false, bGasMan = false, bThird = false, bCame = false, bAimed = false; float WaveLen = 0.f, PushLen = 0.f; EWave Was = EWave::None;
	while (!J->Over() && J->Stage != EJobStage::Getaway && J->Clock < 1500.f) {
		B.Tick(Dt); const double A = Cpu(); J->Tick(Dt); const double Ms = Cpu() - A; Spent += Ms; Slow = std::max(Slow, Ms); Over2 += Ms > 2.0; ++Steps;
		for (const JobCue& C : J->Cues) { bCars |= C.What == EJobCue::SquadCar; if (Matters(C.What)) { Gap = std::max(Gap, J->Clock - Last); Last = J->Clock; } if (bTrace && C.What != EJobCue::Shot && C.What != EJobCue::HitWall && C.What != EJobCue::DialTick && C.What != EJobCue::NearMiss && C.What != EJobCue::HitBody && C.What != EJobCue::HitMe && C.What != EJobCue::HitMate && C.What != EJobCue::CopTell && C.What != EJobCue::CopShout && C.What != EJobCue::CopSees) { static const char* N[] = {
#define X(Q) #Q,
			NR_JOB_CUES(X)
#undef X
			}; std::printf("      %.1f %s who %d v %.2f\n", J->Clock, N[int(C.What)], C.Who, C.Value); } }
		if (J->Phase == EWave::Assault) { WaveLen += Dt; for (const Cop& C : J->Cops) bGasMan |= C.Kind == EKind::Gasser; } else if (J->Phase == EWave::Push) PushLen += Dt; if (J->Phase == EWave::Assault) T.Fight += Dt; else if (J->Phase == EWave::Pause) T.Rest += Dt;
		if (J->Wave == 3 && J->Phase >= EWave::Warning && J->Phase <= EWave::Pause) { bThird |= J->Phase == EWave::Pause; for (const Cop& C : J->Cops) if (C.Kind == EKind::Marksman && Job::Fights(C)) { bCame = true; bAimed |= C.Target >= 0; } }
		if (Was == EWave::Assault && J->Phase != Was) { if (J->Phase == EWave::Pause) T.Wave.push_back(WaveLen); if (J->Wave == J->T.GasWave && bGasMan && WaveLen > 20.f) { ++T.GasWaves; T.Gassed += bGas; } WaveLen = 0.f; bGas = bGasMan = false; } Was = J->Phase;
		bool bNews = false; for (const JobCue& C : J->Cues) { bGas |= C.What == EJobCue::GasThrown; if (C.What == EJobCue::HitMe) Hurt += C.Value; if (C.What == EJobCue::GoesLoud) Why = int(C.Value); bNews |= Matters(C.What); if (First < 0.f && J->Loud() && (C.What == EJobCue::CopTell || C.What == EJobCue::HitMe || C.What == EJobCue::CopDown)) First = float(J->SecondsLoud()); }
		if (J->Loud() || J->Stage == EJobStage::Quiet) { Dull = Idle(*J, bNews) ? Dull + Dt : 0.f; DullMost = std::max(DullMost, Dull); }
		if (!J->Me.bDown && !J->Me.bTaken && std::all_of(std::begin(J->Crew), std::end(J->Crew), [](const Mate& M) { return M.Up(); })) Whole = J->Clock; // the last moment in which all four stood
		J->Cues.clear();
		if (bTrace && J->Clock > Next) { Next = J->Clock + 3.f; std::printf("%6.1f st%d me %.1f,%.1f hp%.0f/%.0f %-18s wave %d/%d left %.0f cops %d drill %d %.2f bags %d loaded %d crew %.0f %.0f %.0f mag %d/%d busy %d\n", J->Clock, int(J->Stage), J->Me.At.X, J->Me.At.Y, J->Me.Health, J->Me.Armour, B.Doing, J->Wave, int(J->Phase), J->PhaseLeft, J->PoliceAlive(), int(J->Bit.State), J->Bit.Done, int(J->Bags.size()), J->BagsLoaded(), J->Crew[0].Health, J->Crew[1].Health, J->Crew[2].Health, J->Me.Mag[0], J->Me.Reserve[0], int(J->Me.Busy.Do)); }
		if (!std::isfinite(J->Me.At.X + J->Me.At.Y + J->Me.Health)) { std::printf("BROKEN NUMBERS seed %u\n", Seed); std::exit(1); }
	}
	const bool bWon = J->Stage == EJobStage::Getaway, bStuck = !J->Over() && !bWon; if (bWon && !bWay) J->ReachHideout(); const JobResult& Q = J->Result; ++T.Runs; T.Won += bWon; T.Loud += Q.bLoud; T.Dead += bStuck; T.Time += J->Clock; T.LoudTime += float(J->SecondsLoud()); T.Bags += bWon ? float(J->BagsLoaded()) : 0.f; T.Downs += float(Q.Downs); T.Waves += float(J->Wave); T.Civ += Q.CivHurt; T.Pay += float(Q.Share); T.Kills += float(Q.CopsDown); if (Q.bLoud) T.Hurt += Hurt / std::max(0.5f, float(J->SecondsLoud()) / 60.f); if (DullMost > T.Dull) { T.Dull = DullMost; T.DullSeed = Seed; } if (First >= 0.f) T.First += First; if (Why >= 0) ++T.Why[std::min(Why, 4)]; T.Lost += !bWon; T.Blow += !bWon && Q.Downs <= 1; if (bWon && Q.bLoud) { ++T.LoudOut; if (J->bPage) T.Push.push_back(PushLen); } if (!bWon) T.Fall.push_back(J->Clock - Whole); if (J->SecondsLoud() > 60) { ++T.Loud60; T.Cars += bCars; } T.Broken += float(Q.Broken); T.Half += bWon && !J->bPage;
	if (Q.bLoud && J->DamageMine + J->DamageCrew > 200.f) { T.Crew += J->DamageCrew / (J->DamageMine + J->DamageCrew); T.CrewN += 1.f; } if (Q.Shots) T.Hit += float(Q.Hits) / float(Q.Shots); T.Gap += Gap; if (Gap > T.Worst) { T.Worst = Gap; T.WorstSeed = Seed; }
	if (bThird) { ++T.Third; T.ThirdCame += bCame; T.ThirdAimed += bAimed; }
	if (bStuck) std::printf("DEAD END seed %u level %d skill %d style %s: %s at %.1f,%.1f bags %d loaded %d stage %d\n", Seed, Level, Skill, StyleNames[int(Style)], B.Doing, J->Me.At.X, J->Me.At.Y, int(J->Bags.size()), J->BagsLoaded(), int(J->Stage));
	if (bTrace) std::printf("%s\n", J->ResultJson().c_str());
	Played P; P.bWon = bWon; P.bLoud = Q.bLoud; P.Pay = float(Q.Share); P.Time = J->Clock; P.J = std::move(J); return P;
}
static const char* Ln[] = {"easy", "normal", "hard"}; static const char* Sn[] = {"clumsy", "decent", "expert"};
static void Head() { std::printf("%-7s %-7s %-13s %5s %5s %6s %6s %5s %5s %5s %6s %6s %6s %6s %6s %6s %6s %6s %5s %5s %5s\n", "level", "player", "plan", "won", "loud", "time", "loud s", "bags", "downs", "waves", "crew", "gap", "worst", "police", "share", "hurt/m", "dull", "broken", "aim", "first", "fall"); }
static float Mid(std::vector<float> V) { if (V.empty()) return 0.f; std::sort(V.begin(), V.end()); return V[V.size() / 2]; } // fall: seconds from the last moment all four stood to the end of a lost job, middle
static void Row(const Tally& T, int L, int S, int Y) {
	const float Q = 1.f / float(T.Runs); std::printf("%-7s %-7s %-13s %4.0f%% %4.0f%% %5.0fs %5.0fs %5.1f %5.1f %5.1f %5.0f%% %5.0fs %5.0fs %6.1f %5.0f$ %6.0f %5.0fs %6.1f %4.0f%% %4.0fs %4.0fs\n", Ln[L], Sn[S], StyleNames[Y], 100.f * float(T.Won) * Q, 100.f * float(T.Loud) * Q, T.Time * Q, T.LoudTime * Q, T.Won ? T.Bags / float(T.Won) : 0.f, T.Downs * Q, T.Waves * Q, T.CrewN > 0.f ? 100.f * T.Crew / T.CrewN : 0.f, T.Gap * Q, T.Worst, T.Kills * Q, T.Pay * Q, T.Hurt / float(std::max(1, T.Loud)), T.Dull, T.Broken * Q, 100.f * T.Hit * Q, T.First / float(std::max(1, T.Loud)), Mid(T.Fall)); std::fflush(stdout);
}
// ---- the aims, one level at a time ----
static int Bad_ = 0;
static void Aim(const char* What, float Is, float Low, float High, const char* Unit = "") { const bool b = Is >= Low && Is <= High; Bad_ += !b; std::printf("  %-4s %-66s %6.1f%s  (", b ? "ok" : "OFF", What, double(Is), Unit); if (Low > -1e8f && High < 1e8f) std::printf("%.0f to %.0f)\n", double(Low), double(High)); else if (High < 1e8f) std::printf("at most %.1f)\n", double(High)); else std::printf("at least %.1f)\n", double(Low)); }
static int Limits(int L, int N, int First) {
	Tally T[int(EStyle::Count)], All; Head(); for (int Y = 0; Y < int(EStyle::Count); ++Y) { for (int K = 0; K < N; ++K) Play(uint32_t(First + K + 100 * Y), L, L, EStyle(Y), T[Y], false); Row(T[Y], L, L, Y); }
	const auto Is = [&](EStyle S) -> const Tally& { return T[int(S)]; }; const auto Pay = [&](EStyle S) { return Is(S).Pay / float(N); }; const auto Won = [&](EStyle S) { return 100.f * float(Is(S).Won) / float(N); };
	float Dull = 0.f; uint32_t DullSeed = 0; int Dead = 0, Lost = 0, Blow = 0; std::vector<float> Fall; for (EStyle S : {EStyle::Quiet, EStyle::Loud, EStyle::Mixed, EStyle::Greedy}) { const Tally& Q = Is(S); All.Runs += Q.Runs; All.Won += Q.Won; All.Crew += Q.Crew; All.CrewN += Q.CrewN; Lost += Q.Lost; Blow += Q.Blow; Fall.insert(Fall.end(), Q.Fall.begin(), Q.Fall.end()); } for (int Y = 0; Y < int(EStyle::Count); ++Y) { Dead += T[Y].Dead; if (Y != int(EStyle::Camp) && T[Y].Dull > Dull) { Dull = T[Y].Dull; DullSeed = T[Y].DullSeed; } }
	static constexpr float Low[3] = {70.f, 55.f, 35.f}, High[3] = {90.f, 75.f, 60.f}; std::printf("%s, %s player, %d jobs of each plan from seed %d\n", Ln[L], Sn[L], N, First);
	Aim("gets away with the minimum: quiet, loud, mixed, greedy", 100.f * float(All.Won) / float(All.Runs), Low[L], High[L], " %"); if (L == 1) Aim("share of the crew in the damage", All.CrewN > 0.f ? 100.f * All.Crew / All.CrewN : 0.f, 33.f, 47.f, " %"); else std::printf("       share of the crew in the damage %59.1f %%\n", double(All.CrewN > 0.f ? 100.f * All.Crew / All.CrewN : 0.f));
	std::vector<std::pair<float, int>> P; for (int Y = 0; Y < int(EStyle::Count); ++Y) P.push_back({Pay(EStyle(Y)), Y}); std::sort(P.rbegin(), P.rend()); char Name[160]; std::snprintf(Name, sizeof Name, "best plan (%s) against the next (%s), times the pay", StyleNames[P[0].second], StyleNames[P[1].second]); Aim(Name, P[0].first / std::max(1.f, P[1].first), -1e9f, 2.f);
	const float Best = std::max(Pay(EStyle::Loud), Pay(EStyle::Greedy)), Least = std::min({Pay(EStyle::Quiet), Pay(EStyle::Loud), Pay(EStyle::Greedy)}); for (EStyle S : {EStyle::NoDrill, EStyle::Rush}) { std::snprintf(Name, sizeof Name, "%s: pay against the better loud plan", StyleNames[int(S)]); Aim(Name, 100.f * Pay(S) / std::max(1.f, Best), -1e9f, 60.f, " %"); std::snprintf(Name, sizeof Name, "%s: gets away", StyleNames[int(S)]); Aim(Name, Won(S), 30.f, 90.f, " %"); }
	std::snprintf(Name, sizeof Name, "never drill: pay against the worst of quiet, loud, greedy"); Aim(Name, 100.f * Pay(EStyle::NoDrill) / std::max(1.f, Least), -1e9f, 90.f, " %");
	{ int Gw = 0, G = 0; std::vector<float> W, Pu; for (EStyle S : {EStyle::Loud, EStyle::Mixed, EStyle::Greedy}) { Gw += Is(S).GasWaves; G += Is(S).Gassed; W.insert(W.end(), Is(S).Wave.begin(), Is(S).Wave.end()); Pu.insert(Pu.end(), Is(S).Push.begin(), Is(S).Push.end()); }
		Aim("second waves over 20 s in which gas was thrown", 100.f * float(G) / float(std::max(1, Gw)), 60.f, 1e9f, " %"); std::sort(W.begin(), W.end()); std::sort(Pu.begin(), Pu.end()); if (W.size() > 9) { Aim("length of a wave: the middle one", W[W.size() / 2], 18.f, 45.f, " s"); Aim("length of a wave: the longest tenth less the shortest tenth", W[W.size() * 9 / 10] - W[W.size() / 10], 8.f, 1e9f, " s"); } if (Pu.size() > 4) Aim("seconds of the last push for who gets away with the page, middle", Pu[Pu.size() / 2], 15.f, 90.f, " s");
		float Rest = 0.f, Fight = 0.f; int Third = 0, Came = 0, Aimed = 0; for (EStyle S : {EStyle::Loud, EStyle::Mixed, EStyle::Greedy}) { const Tally& Q = Is(S); Rest += Q.Rest; Fight += Q.Fight; Third += Q.Third; Came += Q.ThirdCame; Aimed += Q.ThirdAimed; } Aim("seconds of pause for each second of a wave", Rest / std::max(1.f, Fight), -1e9f, 1.f); Aim("third waves in which the marksman came", 100.f * float(Came) / float(std::max(1, Third)), 90.f, 1e9f, " %"); Aim("third waves in which he had one of them in his sights", 100.f * float(Aimed) / float(std::max(1, Third)), 60.f, 1e9f, " %"); }
	if (const int M = std::max(4, N / 3); true) { int Won2 = 0; std::vector<float> Late; for (int K = 0; K < M; ++K) { GossipNet City; City.Add(90, 0, 1); for (int Q = 91; Q < 95; ++Q) City.Add(Q, Q == 91 ? 0 : -1, Q < 93 ? 1 : -1); for (int Nt = 0; Nt < 3; ++Nt) { const std::set<ECounter> Ready = City.Counters(0); Tally X; Played G = Play(uint32_t(First + 700 + 10 * K + Nt), L, L, EStyle::Loud, X, false, false, &Ready); if (Nt) { Won2 += G.bWon; Late.insert(Late.end(), X.Push.begin(), X.Push.end()); } G.J->SpreadWord(City, 0, Nt, 90, 1); } } // the same shop three nights running, and it remembers
		Aim("loud on the second and third night, when the shop has prepared", 100.f * float(Won2) / float(2 * M), Low[L] - 20.f, 95.f, " %"); if (Late.size() > 4) Aim("the last push of those nights, middle", Mid(Late), 10.f, 90.f, " s"); }
	{ Tally F; for (int K = 0; K < N; ++K) Play(uint32_t(First + 1200 + K), L, L, EStyle::Loud, F, false, false, nullptr, true); static constexpr float Least_[3] = {55.f, 35.f, 20.f}; Row(F, L, L, int(EStyle::Loud)); Aim("who does only what the screen says gets away", 100.f * float(F.Won) / float(N), Least_[L], 95.f, " %"); if (F.Dull > Dull) { Dull = F.Dull; DullSeed = F.DullSeed; } Dead += F.Dead; }
	std::snprintf(Name, sizeof Name, "longest with nothing to do and nobody in sight (seed %u)", DullSeed); Aim(Name, Dull, -1e9f, 20.f, " s"); Aim("loud: seconds until the first policeman is a danger", Is(EStyle::Loud).First / float(std::max(1, Is(EStyle::Loud).Loud)), -1e9f, 35.f, " s"); std::sort(Fall.begin(), Fall.end()); if (!Fall.empty()) Aim("lost jobs: from the last moment all four stood to the end, middle", Fall[Fall.size() / 2], 15.f, 1e9f, " s"); std::printf("       the same, the fastest tenth %.1f s; lost at his first fall: %.0f %% of the lost jobs\n", double(Fall.empty() ? 0.f : Fall[Fall.size() / 10]), double(100.f * float(Blow) / float(std::max(1, Lost)))); int L60 = 0, Cars = 0; for (const Tally& Q : T) { L60 += Q.Loud60; Cars += Q.Cars; } Aim("loud jobs over a minute in which the police cars came", 100.f * float(Cars) / float(std::max(1, L60)), 100.f, 1e9f, " %"); Aim("jobs without an end", float(Dead), -1e9f, 0.f);
	return Bad_;
}
// ---- the whole night ----
static void Ride(Job& J, int L, uint32_t Seed, float& Time) {
	Drive D(J.W, Seed + 7u, EHardness(L)); D.bCrewAboard = true; D.bDispatch = false; D.SetFoot(J.CarAt + Pt{0.f, 3.f}, {1.f, 0.f}, 0.f, false, false); for (int K = 0; K < 60 * 6; ++K) { D.Step(); D.Cues.clear(); D.Meets.clear(); }
	const int All = std::max(1, J.BagsLoaded()); D.bDispatch = true; D.StartGetaway(J.CarAt, J.CarYaw, All, J.ChaseHeat()); Fugitive Me(D, J.W, EFlee::Clever, L, Seed); for (Time = 0.f; Time < 900.f && !Me.Done(); Time += Drive::H) { Me.Step(); D.Cues.clear(); D.Meets.clear(); }
	if (Me.bHome) J.ReachHideout(float(std::min(D.BagsHome(), All)) / float(All)); else J.GetawayLost();
}
static int Night(int N, int L0, int First) {
	std::printf("%-7s %-13s %6s %6s %6s %7s %7s %8s %8s\n", "level", "plan", "out", "home", "loud", "job s", "ride s", "$ a night", "$ an hour"); for (int L = 0; L < 3; ++L) if (L0 < 0 || L == L0) for (EStyle Y : {EStyle::Quiet, EStyle::Loud, EStyle::Greedy, EStyle::NoDrill}) {
		int Out = 0, Home = 0, Loud = 0; float A = 0.f, B = 0.f, Pay = 0.f; for (int K = 0; K < N; ++K) { Tally T; const uint32_t Seed = uint32_t(First + K + 100 * int(Y)); JobSetup S; (void)S; float R = 0.f; Played P = Play(Seed, L, L, Y, T, false, true); A += P.Time; Loud += P.bLoud; if (P.bWon) { ++Out; Ride(*P.J, L, Seed, R); B += R; Home += P.J->Stage == EJobStage::Paid; Pay += float(P.J->Result.Share); } }
		const float Q = 100.f / float(N); std::printf("%-7s %-13s %5.0f%% %5.0f%% %5.0f%% %7.0f %7.0f %8.0f$ %8.0f$\n", Ln[L], StyleNames[int(Y)], double(float(Out) * Q), double(float(Home) * Q), double(float(Loud) * Q), double(A / float(N)), double(B / float(std::max(1, Out))), double(Pay / float(N)), double(Pay * 3600.f / (A + B + 60.f * float(N)))); std::fflush(stdout); }
	return 0;
}
static int Visit(int N) { // the same place, but he is no robber today
	int Bad = 0, Sent = 0, Alarm = 0, No = 0; for (int K = 0; K < N; ++K) { JobSetup S; S.Seed = uint32_t(1 + K); S.Level = EHardness(K % 3); S.bVisit = true; S.OpenFor = 400.f; auto J = std::make_unique<Job>(S); JobBot B(*J, EStyle::Quiet, K / 3 % 3, S.Seed); bool bTold = false; for (; J->Clock < 120.f && !B.Left();) { B.Tick(1.f / 30.f); J->Tick(1.f / 30.f); for (const JobCue& C : J->Cues) { No += C.What == EJobCue::NotByDay; Alarm += C.What == EJobCue::StaffAlarm; bTold |= C.What == EJobCue::StaffOnly; } J->Cues.clear(); } Sent += bTold;
		if (!B.Left() || J->Me.bMasked || J->Loud() || J->Over() || !J->Bags.empty() || J->Me.Health < J->T.Health) { ++Bad; std::printf("VISIT WENT WRONG seed %u: %s at %.1f %.1f, mask %d, loud %d, health %.0f\n", S.Seed, B.Doing, double(J->Me.At.X), double(J->Me.At.Y), J->Me.bMasked, J->Loud(), double(J->Me.Health)); } }
	std::printf("%d visits by day: %d went wrong, %d sent out of the back, %d of those too late, %d times told that this is no time for a mask\n", N, Bad, Sent, Alarm, No); return Bad;
}
int main(int C, char** V) {
	if (C > 5 && !std::strcmp(V[1], "trace")) { Tally T; Play(uint32_t(std::atoi(V[2])), std::atoi(V[3]), std::atoi(V[4]), EStyle(std::atoi(V[5])), T, true); return 0; }
	const auto Arg = [&](int K, int Else) { return C > K ? std::atoi(V[K]) : Else; }; if (C > 1 && !std::strcmp(V[1], "--limits")) return Limits(std::clamp(Arg(2, 1), 0, 2), Arg(3, 60), Arg(4, 1)) != 0; if (C > 1 && !std::strcmp(V[1], "--night")) return Night(Arg(2, 20), Arg(3, -1), Arg(4, 1)); if (C > 1 && !std::strcmp(V[1], "--visit")) return Visit(Arg(2, 36)) != 0;
	const int N = C > 1 ? std::atoi(V[1]) : 10, L0 = C > 2 ? std::atoi(V[2]) : -1, S0 = C > 3 ? std::atoi(V[3]) : -1, Y0 = C > 4 ? std::atoi(V[4]) : -1, First = C > 5 ? std::atoi(V[5]) : 1; int Bad = 0;
	Head();
	for (int L = 0; L < 3; ++L) if (L0 < 0 || L == L0) for (int S = 0; S < 3; ++S) if (S0 < 0 || S == S0) { Tally All; for (int Y = 0; Y < int(EStyle::Count); ++Y) if (Y0 < 0 || Y == Y0) {
		Tally T; for (int K = 0; K < N; ++K) Play(uint32_t(First + K + 100 * Y), L, S, EStyle(Y), T, false); Bad += T.Dead;
		Row(T, L, S, Y);
		if (Y < 3) { All.Runs += T.Runs; All.Won += T.Won; All.Crew += T.Crew; All.CrewN += T.CrewN; } std::fflush(stdout); }
		if (All.Runs) std::printf("%-7s %-7s %-13s %4.0f%%   crew %.0f%%\n", Ln[L], Sn[S], "THREE STYLES", 100.f * float(All.Won) / float(All.Runs), All.CrewN > 0.f ? 100.f * All.Crew / All.CrewN : 0.f); }
	std::printf("%ld steps, %.3f ms on average, %.2f ms worst, %ld over 2 ms, %d dead ends\n", Steps, Spent / double(std::max(1L, Steps)), Slow, Over2, Bad); return Bad != 0;
}
