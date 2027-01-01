// The police of the job: do they play fair? They know only what they saw or heard, come from the side that was called out, announce their specialists,
// keep the pause, keep their distance, and only so many of them shoot at him at once (NRJobFront.h, NRJobPolice.h).
#include "NRWorld.h"
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#define private public // the eyes of one policeman are looked at alone
#include "NRJob.h"
#undef private
static int Pass = 0, Fail = 0;
#define T(x) do { if (x) ++Pass; else { ++Fail; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
using namespace nr;
constexpr float Dt = 1.f / 30.f;
using Game = std::unique_ptr<Job>;

// A loud job in which he stands somewhere and nothing kills him. Without a crew unless asked: then every shot is one of the police.
static Game Start(uint32_t Seed, EHardness L, Pt At, bool bCrew = false, float Yaw = 0.f) {
	JobSetup S; S.Seed = Seed; S.Level = L; S.OpenFor = 0.f; auto J = std::make_unique<Job>(S); J->H.Guards.clear(); J->Civs.clear(); J->Me.bMasked = true; J->Me.At = J->Me.Last = J->W.Nearest(At); J->Me.Yaw = Yaw; if (!bCrew) for (Mate& M : J->Crew) M.Task = EMate::Arrested; J->Stage = EJobStage::Quiet; J->GoLoud(1); J->Cops.clear(); J->Cues.clear(); return J;
}
static void Step(Job& J, float Yaw, bool bLow = false) { J.Me.Health = 100.f; J.Me.Armour = J.T.Armour; J.Me.bDown = false; J.Me.Downs = 0; JobInput I; I.Yaw = Yaw; I.Buttons = bLow ? uint32_t(BtnCrouch) : 0u; J.Input(I); J.Tick(Dt); }
static bool Busy(EWave P) { return P == EWave::Assault || P == EWave::Push; }

static void Skylight() { // how often it happens is chance (6 of 75 jobs), so here two men are told to: they must come over the roof and get down into the shop
	int Came = 0, In = 0; for (uint32_t Seed = 1; Seed <= 8; ++Seed) { auto J = Start(Seed, EHardness::Hard, {-1.f, 3.1f}); std::set<int> Up; std::map<int, float> Since;
		for (int K = 0; K < 30 * 200 && J->Stage == EJobStage::Loud; ++K) { if (K == 30 * 60) J->Siege.RoofLeft = 2; for (Cop& C : J->Cops) if (Job::Fights(C) && C.Duty != EDuty::Roof && (Since[C.Id] += Dt) > 28.f) J->HurtCop(C, 999.f, EPart::Body, C.At + C.Face, -1); Step(*J, float(K) * 0.01f, K / 300 % 2); for (const Cop& C : J->Cops) if (Job::Fights(C)) { if (C.Duty == EDuty::Roof && C.Z > 4.f && Up.insert(C.Id).second) ++Came; if (Up.count(C.Id) && C.Z < 0.5f && J->W.Inside(C.At)) { Up.erase(C.Id); ++In; } } } }
	std::printf("over the roof: %d, down through the skylight: %d\n", Came, In); T(Came > 1); T(In > 1);
}
static void Loud() { // long loud jobs with a target that does not fight back, on every level
	struct Sum { int Came = 0, Shown = 0, Acts = 0, Shots = 0, Hits = 0, PauseShots = 0, Turns = 0, Both = 0, Roof = 0, Roofs = 0, Down = 0; float Soonest = 99.f, Nearest = 99.f, Face = 0.f, Most = 0.f, Crowd = 0.f; long Live = 0, Frames = 0; } A[3]; int Inner[2] = {0, 0}, Pulled = 0;
	for (int L = 0; L < 3; ++L) for (uint32_t Seed = 1; Seed <= 5; ++Seed) {
		Sum& Q = A[L]; auto J = Start(Seed, EHardness(L), Seed % 2 ? Pt{1.9f, 7.8f} : Pt{-1.f, 3.1f}); std::map<int, float> Told, Close, Since; std::map<int, int> Known; std::map<int, float> Height; std::map<int, bool> Acted; float SideAge = 99.f, Called = -99.f, Hammer = -99.f; int Side = J->Siege.Side, Next = -1; EWave Was = J->Phase; float Yaw = 0.f;
		for (int K = 0; K < 30 * 420 && J->Stage == EJobStage::Loud; ++K) {
			Yaw += 0.01f; for (Cop& C : J->Cops) if (Job::Fights(C) && (Since[C.Id] += Dt) > 28.f) J->HurtCop(C, 999.f, EPart::Body, C.At + C.Face, -1); // nobody lives for ever, so that others come
			Step(*J, Yaw, K / 300 % 2); const FrontShow S = J->Siege.Show(*J); ++Q.Frames; T(S.Nerve >= 0.f && S.Nerve <= 1.f && S.NewIn >= 0.f && S.NewIn <= Front::Tell && S.Side >= 0.f && S.Side <= 2.f && S.SideLeft >= 0.f && S.SideLeft <= Front::SideFor);
			for (const JobCue& C : J->Cues) switch (C.What) {
			case EJobCue::SpecialComes: ++Q.Came; Q.Shown += int(S.NewWho) == C.Who && int(S.New) == int(C.Value); Told[C.Who] = J->Clock; break;
			case EJobCue::SpecialActs: ++Q.Acts; T(!Acted[C.Who]); Acted[C.Who] = true; T(Told.count(C.Who) == 1); Q.Soonest = std::min(Q.Soonest, J->Clock - Told[C.Who]); break;
			case EJobCue::Glint: case EJobCue::GasThrown: case EJobCue::PowerCut: if (C.Who >= 200) T(Acted[C.Who]); break; // nothing special before it is told
			case EJobCue::SquadTurns: ++Q.Turns; Called = J->Clock; Next = int(C.Value); Q.Both += Next == 2; T(Next < 2 || J->Wave >= Front::TwoFrom); break;
			case EJobCue::Breach: if (C.Z > 2.9f && C.Value < 0.5f && J->Clock - Hammer > 5.f) Hammer = J->Clock; if (C.Z > 2.9f && C.Value > 0.5f) { ++Q.Roofs; T(J->Clock - Hammer >= 1.9f); T(J->Wave >= Front::RoofFrom[L]); } break;
			case EJobCue::Shot: if (C.Who >= 200) { ++Q.Shots; Q.PauseShots += J->Siege.Calm(*J) && Was == J->Phase && C.At.Dist(J->Me.At) > Front::TruceNear + 0.3f; } break;
			case EJobCue::HitMe: ++Q.Hits; break; default: break; }
			J->Cues.clear(); SideAge += Dt; if (J->Siege.Side != Side) { T(J->Siege.Side == Next && J->Clock - Called > (J->Phase == EWave::First ? -0.01f : Front::Ahead - 0.1f)); if (Busy(J->Phase) && Was == J->Phase) T(SideAge > Front::SideFor - 0.1f); Side = J->Siege.Side; SideAge = 0.f; } if (J->Phase != Was && J->Phase != EWave::Assault) SideAge = 99.f; Was = J->Phase;
			int Live = 0, Near = 0; for (const Cop& C : J->Cops) if (Job::Fights(C)) {
				Live += C.Target == 0 && (C.Tell > 0.f || C.Shots > 0); const float D = C.At.Dist(J->Me.At); if (C.Z < 1.f) { Near += D < Front::FaceFar - 0.6f; if (J->ThiefUp(0) && C.Knows[0].Age < 1.f && C.Task != ECop::Errand && C.Task != ECop::Fallback) { Q.Nearest = std::min(Q.Nearest, D); float& F = Close[C.Id]; F = D < 1.5f ? F + Dt : 0.f; Q.Face = std::max(Q.Face, F); } }
				if (!Known.count(C.Id)) { Known[C.Id] = C.Side; bool bCar = false; for (const ParkedBox& B : J->Boxes) bCar |= B.At.Dist(C.At) < 6.f; if (C.Kind != EKind::Marksman && !bCar && C.Duty != EDuty::Cordon) T(J->Siege.Side == 2 || C.Side == J->Siege.Side); Height[C.Id] = C.Z; } // he comes from where the crew said
				if (const float Z = std::fabs(C.Z - Height[C.Id]); Z > 0.45f) { ++Pulled; std::printf("  he jumps %.1f m at %.1f, %.1f\n", double(Z), double(C.At.X), double(C.At.Y)); } Height[C.Id] = C.Z; Q.Roof += C.Duty == EDuty::Roof && C.Z > 4.f; if (C.Task == ECop::Flank && C.Via >= 0) ++Inner[C.Via]; }
			Q.Live = std::max(Q.Live, long(Live)); T(Live <= J->T.LiveShooters); Q.Crowd = Near > Front::FaceMen[L] + 1 ? Q.Crowd + Dt : 0.f; Q.Most = std::max(Q.Most, Q.Crowd); } }
	int Roofs = 0, Both = 0; for (int L = 0; L < 3; ++L) { const Sum& Q = A[L]; std::printf("level %d: %d specialists, first act after %.2f s at the soonest; %d turns, %d from both sides, %d through the skylight; %ld shoot at most; %d shots, %d hits, %d shots in a pause; nearest %.2f m, longest in his face %.1f s, longest crowd %.1f s\n", L, Q.Came, double(Q.Soonest), Q.Turns, Q.Both, Q.Roofs, Q.Live, Q.Shots, Q.Hits, Q.PauseShots, double(Q.Nearest), double(Q.Face), double(Q.Most));
		T(Q.Came > 5); T(Q.Shown * 10 >= Q.Came * 9); T(Q.Acts > 2); T(Q.Soonest >= Front::Tell - Dt); T(Q.PauseShots == 0); T(Q.Shots > 100); T(Q.Face < 2.6f); T(Q.Most < 8.f); Roofs += Q.Roofs; Both += Q.Both; }
	std::printf("ways round inside: %d and %d steps\n", Inner[0], Inner[1]); T(Both > 3); T(Inner[0] > 100 && Inner[1] > 100); T(Pulled == 0);
}

static void Blind() { // two nights that differ in one thing only: where he hides. As long as nobody has seen or heard him, every policeman does the same in both
	int Same = 0, Apart = 0; float Long = 0.f; const Pt Hide[][2] = {{{-1.98f, 9.88f}, {3.78f, 8.9f}}, {{-3.8f, 7.2f}, {1.95f, 9.3f}}, {{1.95f, 7.75f}, {-1.98f, 9.88f}}};
	for (int L = 0; L < 3; ++L) for (const auto& P : Hide) for (uint32_t Seed = 1; Seed <= 4; ++Seed) {
		auto A = Start(Seed, EHardness(L), P[0]), B = Start(Seed, EHardness(L), P[1]); bool bKnown = false; const auto Knows = [](const Job& J) { for (const Cop& C : J.Cops) { if (C.Knows[0].Age < 90.f) return true; for (float N : C.Notice) if (N > 0.f) return true; } return false; };
		for (int K = 0; K < 30 * 100 && !bKnown; ++K) { Step(*A, 0.f, true); Step(*B, 0.f, true); A->Cues.clear(); B->Cues.clear(); bKnown = Knows(*A) || Knows(*B); if (bKnown) { Long = std::max(Long, float(K) * Dt); break; }
			bool bSame = A->Cops.size() == B->Cops.size(); for (size_t I = 0; bSame && I < A->Cops.size(); ++I) bSame = A->Cops[I].At.Dist(B->Cops[I].At) < 1e-4f && A->Cops[I].Goal.Dist(B->Cops[I].Goal) < 1e-4f; ++(bSame ? Same : Apart); if (!bSame) { std::printf("  level %d seed %u: they part after %.1f s\n", L, Seed, double(float(K) * Dt)); break; } } }
	std::printf("nobody knows where he is: %d steps alike, %d different; the longest hiding took %.0f s\n", Same, Apart, double(Long)); T(Apart == 0); T(Same > 20000);
}

static void Eyes() { // near and lit at once, far or low and still later; a cloud or a wall never
	auto J = Start(3, EHardness::Normal, {-20.f, -10.f}); const auto Time = [&](float D, bool bLow) { auto K = Start(3, EHardness::Normal, {-20.f, -10.f}); Cop& C = K->AddCop(EKind::Patrolman, K->Me.At + Pt{D, 0.f}, 0); C.Face = {-1.f, 0.f}; C.Goal = C.At; K->Me.bCrouched = bLow; float S = 0.f; while (S < 5.f && C.Target < 0) { K->LookRound(C, 0.05f); S += 0.05f; } return S; };
	const float Near = Time(4.f, false), Far = Time(30.f, false), Low = Time(30.f, true); std::printf("seen after %.2f s at 4 m, %.2f s at 30 m, %.2f s at 30 m when he is low and still\n", double(Near), double(Far), double(Low)); T(Near <= 0.11f); T(Far > 0.6f && Far < 1.6f); T(Low > Far + 0.2f && Low < 2.6f);
	Cop& C = J->AddCop(EKind::Patrolman, J->Me.At + Pt{8.f, 0.f}, 0); C.Face = {1.f, 0.f}; for (int K = 0; K < 40; ++K) J->LookRound(C, 0.2f); T(C.Target < 0); // he looks the other way
	C.Knows[0] = Trace{J->Me.At + Pt{2.f, 3.f}, 1.5f, false}; C.Face = Norm(C.Knows[0].At - C.At); J->Me.At = {-20.f, -40.f}; J->LookRound(C, 0.2f); T(C.Knows[0].Age > 90.f && C.Lead.Age < 5.f); // he looked where he thought he was: nobody there, so he searches from there
}

static void Calls() { // the call box: whoever is let alone there brings more; whoever is shot at does not
	int More = 0, Less = 0, Told = 0; for (uint32_t Seed = 1; Seed <= 6; ++Seed) for (int Stop = 0; Stop < 2; ++Stop) { auto J = Start(Seed, EHardness::Normal, {-1.98f, 9.88f}); int Came = 0; for (int K = 0; K < 30 * 80; ++K) { Step(*J, 0.f, true); for (const JobCue& C : J->Cues) if (C.What == EJobCue::PoliceCalled) { Told += C.Value < 0.5f; if (C.Value < 0.5f && Stop) for (Cop& P : J->Cops) if (P.Id == C.Who) J->HurtCop(P, 500.f, EPart::Body, P.At + Pt{3.f, 0.f}, 0); if (C.Value > 0.5f) ++Came; } J->Cues.clear(); } (Stop ? Less : More) += Came; T(Came <= Front::Calls[1]); }
	std::printf("call box: %d began to telephone, %d of 6 got through when nobody stopped them, %d of 6 when he did\n", Told, More, Less); T(More >= 5); T(Less == 0);
}

static void Car() { // they wait at the car only after one of them has seen or heard it
	int Watch = 0, Early = 0; for (uint32_t Seed = 1; Seed <= 6; ++Seed) { auto J = Start(Seed, EHardness::Normal, {-1.98f, 9.88f}); J->Order(EOrder::Car); int Most = 0; for (int K = 0; K < 30 * int(J->T.CarAfter + Front::HoldMost[1] + 17.f); ++K) { Step(*J, 0.f, true); int N = 0; for (const Cop& C : J->Cops) N += Job::Fights(C) && C.Duty == EDuty::WatchCar; Most = std::max(Most, N); Early += N > 0 && !J->Siege.bCarKnown; J->Cues.clear(); } Watch += Most; T(Most <= Front::CarMen[1]); }
	std::printf("the car: %d men went there in 6 jobs\n", Watch); T(Watch >= 6); T(Early == 0);
}

static void Pause() { // in a pause they leave him alone, but whoever starts gets an answer
	auto J = Start(2, EHardness::Normal, {1.9f, -2.2f}); J->Wave = 1; Cop& C = J->AddCop(EKind::Patrolman, J->Me.At + Pt{18.f, 0.f}, 0); C.Face = {-1.f, 0.f}; J->EndWave(true); T(J->Siege.Calm(*J)); int Shots = 0, After = 0; for (int K = 0; K < 30 * 6; ++K) { for (Cop& P : J->Cops) P.Goal = P.At, P.Wait = 9.f; Step(*J, -1.5708f); for (const JobCue& Q : J->Cues) Shots += Q.What == EJobCue::Shot; J->Cues.clear(); }
	J->HurtCop(J->Cops[0], 5.f, EPart::Body, J->Me.At, 0); for (int K = 0; K < 30 * 4; ++K) { for (Cop& P : J->Cops) P.Goal = P.At, P.Wait = 9.f; Step(*J, -1.5708f); for (const JobCue& Q : J->Cues) After += Q.What == EJobCue::Shot; J->Cues.clear(); }
	std::printf("a pause at 18 m: %d shots in 6 s, %d in the 4 s after he was hit\n", Shots, After); T(Shots == 0); T(After > 0);
}

static void Bottles() { // the bottles on a gasser's back reach up beside his neck: a hit there from behind bursts them, from in front it does not
	for (const float Z : {1.2f, 1.55f, 1.64f}) for (const bool bBehind : {true, false}) { auto J = Start(3, EHardness::Normal, {1.9f, 7.8f}); Cop C; C.Id = J->NewId(); C.Kind = EKind::Gasser; C.At = {1.9f, 3.f}; C.Face = {0.f, bBehind ? -1.f : 1.f}; C.Health = 500.f; J->Cops.push_back(C); Ray R; R.From = {2.02f, 6.f}; R.Dir = {0.f, -1.f}; R.Z = Z; R.Rise = 0.f; J->FireRay(R, 0, 20.f, 40.f, Guns[0], EGun::Alderman); int N = 0; for (const auto& Q : J->Cues) N += Q.What == EJobCue::TankBurst; T(N == int(bBehind)); }
}
static Cop& Aims(Job& J, float Far, EKind Kind = EKind::Patrolman) { J.Cops.clear(); Cop& C = J.AddCop(Kind, J.Me.At + Pt{Far, 0.f}, 0); C.Face = {-1.f, 0.f}; C.Goal = C.At; C.Duty = EDuty::None; return C; }
static void Again() { // who has lost him needs his moment again before he fires, however long he had him before
	float Soonest = 99.f; int N = 0; for (uint32_t Seed = 1; Seed <= 6; ++Seed) { auto J = Start(Seed, EHardness::Normal, {-20.f, -10.f}); Aims(*J, 9.f); const Pt Here = J->Me.At; bool bShot = false; const auto Stay = [&] { for (Cop& P : J->Cops) P.Goal = P.At, P.Wait = 9.f, P.Path.clear(); }; for (int K = 0; K < 30 * 8 && !bShot; ++K) { Stay(); J->Phase = EWave::Assault; J->PhaseLeft = 40.f; Step(*J, 1.57f); for (const JobCue& Q : J->Cues) bShot |= Q.What == EJobCue::Shot; J->Cues.clear(); } T(bShot);
		J->Cops.resize(1); J->Me.At = J->Me.Last = {-20.f, -60.f}; for (int K = 0; K < 30 * 5; ++K) { J->Cops.resize(1); Stay(); J->Phase = EWave::Assault; J->PhaseLeft = 40.f; Step(*J, 1.57f); J->Cues.clear(); } T(J->Cops[0].Target < 0); J->Me.At = J->Me.Last = Here; J->Cops[0].Face = {-1.f, 0.f}; float S = 0.f; bool bAgain = false, bSeen = false; for (; S < 6.f && !bAgain; S += Dt) { J->Cops.resize(1); Stay(); J->Phase = EWave::Assault; J->PhaseLeft = 40.f; Step(*J, 1.57f); bSeen |= J->Cops[0].Target == 0; if (!bSeen) S = 0.f; for (const JobCue& Q : J->Cues) bAgain |= Q.What == EJobCue::Shot; J->Cues.clear(); if (J->Clock > 60.f) break; }
		if (bAgain) ++N, Soonest = std::min(Soonest, S); }
	std::printf("he comes back after 5 s: the first shot %.2f s after they see him, in %d of 6\n", double(Soonest), N); T(N >= 4); T(Soonest >= 1.6f * CopDefs[int(EKind::Patrolman)].Reaction); // his reaction, and then the warning
}
static void Nerve() { // the bar is full in the moment the wave breaks and not before, and a quick crew ends it early
	int Broken = 0; for (int L = 0; L < 3; ++L) { auto J = Start(4, EHardness(L), {1.9f, 7.8f}); while (J->Phase != EWave::Assault && J->Clock < 120.f) { for (Cop& C : J->Cops) if (Job::Fights(C)) J->HurtCop(C, 999.f, EPart::Body, C.At, 0); Step(*J, 0.f); } float S = 0.f, Before = 0.f, Rest = 0.f; bool bOver = false; while (S < 60.f && !bOver) { J->Cues.clear(); for (Cop& C : J->Cops) if (Job::Fights(C)) J->HurtCop(C, 999.f, EPart::Body, C.At, 0); T(J->Nerve() <= 1.f); Before = J->Nerve(); Step(*J, 0.f); S += Dt; bOver = J->Phase == EWave::Pause; if (!bOver) T(J->Nerve() < 1.f || S >= J->T.NerveLeast - Dt); for (const JobCue& Q : J->Cues) Broken += Q.What == EJobCue::WaveBroken; } Rest = J->PhaseLeft;
		std::printf("level %d: broken after %.1f s, the bar at %.2f just before, %.0f s of rest\n", L, double(S), double(Before), double(Rest)); T(bOver); T(Before > 0.97f); T(S < 32.f); T(Rest < J->T.Pause + 1.f); /* whoever breaks them early does not wait longer for it: he is paid, and the next wave comes sooner */ }
	T(Broken == 3); auto J = Start(4, EHardness::Normal, {1.9f, 7.8f}); J->Phase = EWave::Assault; J->Planned = 10.f; J->Fallen = 10.f; J->WaveFor = J->T.NerveLeast * 0.5f; T(std::fabs(J->Nerve() - 0.5f) < 0.01f);
}
static void Breath() { // after he has been helped up they give him a moment, unless he shoots at them
	int Shots[3] = {}; for (int Do = 0; Do < 3; ++Do) for (uint32_t Seed = 1; Seed <= 4; ++Seed) { auto J = Start(Seed, EHardness::Hard, {-20.f, -10.f}); Aims(*J, 8.f); for (int K = 0; K < 90; ++K) { J->Cops.resize(1); J->Cops[0].Goal = J->Cops[0].At; J->Cops[0].Wait = 9.f; J->Phase = EWave::Assault; J->PhaseLeft = 40.f; Step(*J, 1.57f); } if (Do) J->RaiseMe(50.f); J->Cues.clear();
		for (int K = 0; K < int((J->T.UpBreath - 0.1f) / Dt); ++K) { J->Cops.resize(1); J->Cops[0].Goal = J->Cops[0].At; J->Cops[0].Wait = 9.f; if (Do == 2 && K == 2) J->HurtCop(J->Cops[0], 1.f, EPart::Body, J->Me.At, 0); J->Phase = EWave::Assault; J->PhaseLeft = 40.f; Step(*J, 1.57f); for (const JobCue& Q : J->Cues) Shots[Do] += Q.What == EJobCue::Shot && Q.Who >= 200; J->Cues.clear(); } }
	std::printf("in the %.1f s after he is up: %d shots; without that %d; when he shoots first %d\n", double(JobTune().UpBreath), Shots[1], Shots[0], Shots[2]); T(Shots[1] == 0); T(Shots[0] > 3); T(Shots[2] > 0);
}
static void Why() { // whoever loses is told why, once, and in words
	for (int K = 1; K < int(ELoss::Count); ++K) { T(Losses[K].Head[0] && Losses[K].Hint[0] && Losses[K].Paper[0]); T(std::string(Losses[K].Head).size() < 34); }
	const auto Ends = [&](const std::function<void(Job&)>& Set, bool bCrew) { auto J = Start(5, EHardness::Normal, {1.9f, 7.8f}, bCrew); J->Cops.clear(); J->LastFor = 0.f; J->bLastOne = true; Set(*J); int Told = 0, V = -1; for (int K = 0; K < 30 * 90 && !J->Over(); ++K) { J->Cops.clear(); J->Queue.clear(); J->Phase = EWave::Pause; J->PhaseLeft = 30.f; J->Tick(Dt); for (const JobCue& Q : J->Cues) if (Q.What == EJobCue::JobLost) ++Told, V = int(Q.Value); J->Cues.clear(); } T(J->Over()); T(Told == 1); T(V == int(J->Result.Why)); T(J->ResultJson().find("\"why\":" + std::to_string(V)) != std::string::npos); return J->Result.Why; };
	const auto Take = [](Job& J) { J.Me.bDown = false; J.Me.bTaken = true; J.TakenFor = 0.f; };
	T(Ends([](Job& J) { J.Setup.bLoudStart = true; J.Me.Downs = 9; J.DropMe(); }, false) == ELoss::PartnersTaken); T(Ends([](Job& J) { J.Me.Downs = 9; J.DropMe(); }, false) == ELoss::NoWatchman); // after a quiet start there was nobody to tie up but the watchman
	T(Ends([](Job& J) { for (Mate& M : J.Crew) M.Task = EMate::Follow, M.Health = 0.f, M.DownLeft = 0.5f; J.Me.Downs = 9; J.DropMe(); }, false) == ELoss::PartnersDown);
	for (const auto& [Kind, Why_] : {std::pair{EKind::Patrolman, ELoss::NobodyUp}, std::pair{EKind::Bulldog, ELoss::ToBulldog}, std::pair{EKind::Marksman, ELoss::ToMarksman}}) { const EKind By = Kind; T(Ends([&](Job& J) { Cop& C = J.AddCop(By, J.W.Nearest({1.f, 4.f}), 0); J.Me.Downs = 9; for (int K = 0; K < 9 && !J.Me.bDown; ++K) J.HurtMe(90.f, C.Id, C.At); for (Mate& M : J.Crew) M.Health = 0.f, M.DownLeft = 0.5f; }, true) == Why_); }
	T(Ends([](Job& J) { J.Me.Downs = 9; J.Me.Health = 0.5f; Puff G; G.At = J.Me.At; G.Radius = 2.6f; G.Left = 9.f; J.Gas.push_back(G); for (int K = 0; K < 90 && !J.Me.bDown; ++K) { J.Cops.clear(); J.Tick(Dt); } J.Cues.clear(); for (Mate& M : J.Crew) M.Health = 0.f, M.DownLeft = 0.5f; }, true) == ELoss::Gassed);
	T(Ends([](Job& J) { J.Me.At = J.Me.Last = J.W.Nearest({12.f, -6.f}); J.Me.Downs = 9; J.DropMe(); for (Mate& M : J.Crew) M.Health = 0.f, M.DownLeft = 0.5f; }, true) == ELoss::AloneOutside);
	T(Ends([&](Job& J) { for (Mate& M : J.Crew) M.Task = EMate::Arrested; Take(J); }, false) == ELoss::NobodyUp);
	T(Ends([&](Job& J) { J.Setup.bLoudStart = true; Take(J); }, true) == ELoss::NoHostage); T(Ends([&](Job& J) { Take(J); }, true) == ELoss::NoWatchman);
	T(Ends([&](Job& J) { Take(J); J.bCivHurt = true; }, true) == ELoss::CivilianHurt);
	T(Ends([](Job& J) { J.Setup.bLoudStart = J.bCivHurt = true; J.Me.Downs = 9; J.DropMe(); }, false) == ELoss::CivilianHurt); /* partners in handcuffs, and why nobody came back for a hostage */
	T(Ends([](Job& J) { J.Setup.bLoudStart = true; J.MostHeld = 2; J.Me.Downs = 9; J.DropMe(); }, false) == ELoss::AllTraded);
	T(Ends([](Job& J) { J.Setup.bLoudStart = true; Civ V; V.Id = 950; V.At = J.W.Nearest({1.f, 4.f}); V.Task = ECiv::Tied; J.Civs.push_back(V); J.Me.Downs = 9; J.DropMe(); }, false) == ELoss::HeldOut);
	T(Ends([](Job& J) { J.Setup.bLoudStart = true; Civ V; V.Id = 950; V.At = J.W.Nearest({1.f, 4.f}); V.Task = ECiv::Tied; J.Civs.push_back(V); J.bPhone = true; J.TradesLeft = 1; for (Mate& M : J.Crew) M.Task = EMate::Arrested; J.Me.Downs = 9; J.DropMe(); }, false) == ELoss::Unanswered); /* the captain's offer stood open when it ended */
	T(Ends([&](Job& J) { Take(J); J.bTradedMe = true; }, true) == ELoss::SecondArrest);
	{ auto J = Start(5, EHardness::Normal, {1.9f, 7.8f}); J->Stage = EJobStage::Getaway; J->GetawayLost(); T(J->Result.Why == ELoss::OnTheWay); }
	{ auto J = Start(5, EHardness::Normal, {1.9f, 7.8f}, true); J->DropMe(); T(J->Helpers() == 3); T(std::string(J->DownSay()).find("Somebody is coming") != std::string::npos); for (Mate& M : J->Crew) M.Task = EMate::Arrested; T(J->Helpers() == 0); J->bLastOne = true; T(std::string(J->DownSay()) == "Nobody is left standing."); }
}
static void Gas() { // a new gasser takes the place of one who fell before he threw, once in the wave
	auto J = Start(6, EHardness::Normal, {1.9f, 7.8f}); J->Wave = J->T.GasWave; J->Phase = EWave::Assault; J->PhaseLeft = 50.f; J->Queue.clear(); const auto Count = [&] { int N = 0; for (EKind K : J->Queue) N += K == EKind::Gasser; return N; };
	Cop& A = J->AddCop(EKind::Gasser, J->W.Nearest(Pt{1.9f, -6.f}), 0); J->HurtCop(A, 999.f, EPart::Body, A.At, 0); T(Count() == 1); J->Queue.clear(); Cop& B = J->AddCop(EKind::Gasser, J->W.Nearest(Pt{1.9f, -6.f}), 0); J->HurtCop(B, 999.f, EPart::Body, B.At, 0); T(Count() == 0);
	J->Siege.bGasAgain = false; Cop& C = J->AddCop(EKind::Gasser, J->W.Nearest(Pt{1.9f, -6.f}), 0); --C.Gas; J->HurtCop(C, 999.f, EPart::Body, C.At, 0); T(Count() == 0);
}
static void Marksman() { // the third wave is about him: he comes with its first men, whoever else is there, to a post from which he sees where they know the thieves, and has one of them in his sights
	int Came = 0, First = 0, Saw = 0; for (uint32_t Seed = 1; Seed <= 12; ++Seed) { auto J = Start(Seed, EHardness(Seed % 3), {-0.6f, 2.f}); J->Wave = 2; J->Phase = EWave::Pause; J->PhaseLeft = 0.f; J->AddCop(EKind::Lineman, J->W.Nearest(Pt{20.f, -6.f}), 0); J->AddCop(EKind::Gasser, J->W.Nearest(Pt{22.f, -6.f}), 0); bool bCame = false, bSaw = false; int Men = 0; std::set<int> Ids; for (int K = 0; K < 30 * 45 ; ++K) { Step(*J, 0.f); for (const Cop& C : J->Cops) { if (C.Kind == EKind::Marksman) { bCame = true; bSaw |= C.Target >= 0; } else if (!bCame && C.Kind == EKind::Patrolman && Ids.insert(C.Id).second) ++Men; } if (J->Wave > 3) break; } Came += bCame; First += bCame && Men <= 8; Saw += bSaw; }
	std::printf("third wave: the marksman came in %d of 12, with the first men in %d, had him in his sights in %d\n", Came, First, Saw); T(Came == 12); T(First >= 10); T(Saw >= 9);
	auto J = Start(3, EHardness::Normal, {0.f, 13.f}); J->Siege.HeldAt = {0.f, 14.f}; J->Siege.HeldAge = 1.f; int Back = 0; for (int K = 0; K < 10; ++K) { const int P = J->BestPost(); Back += P >= 0 && J->W.Posts()[size_t(P)].At.Y > 0.f; } J->Siege.HeldAge = 99.f; int Front_ = 0; for (int K = 0; K < 10; ++K) { const int P = J->BestPost(); Front_ += P >= 0 && J->W.Posts()[size_t(P)].At.Y < 0.f; } T(Back > 7); T(Front_ > 7); // in the yard when they have him in the yard. What they do not know does not help them
}
int main() {
	Again(); Nerve(); Breath(); Why(); Gas(); Marksman(); Loud(); Skylight(); Blind(); Eyes(); Calls(); Car(); Pause(); Bottles(); std::printf("front_tests: %d passed, %d failed\n", Pass, Fail); return Fail != 0; }
