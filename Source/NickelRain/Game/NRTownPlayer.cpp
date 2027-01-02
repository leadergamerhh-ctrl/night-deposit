// Only for testers: the test player of Tests/job_bot.h sits at the keys of the real game. nr.Play 1 plays the job that runs (start it with -nrstart=loud): skill 0 clumsy, 1 decent, 2 good; nr.Play alone stops.
// He presses keys and turns the head, as in Tests/game_check.cpp; the rules, the screen and the sound do not know that it is not a person. In the car the driver of Tests/drive_bot.h steers.
// What happens is written into the log (NR_PLAY), and a picture is taken of every kind of moment, once: into the folder given as the third word.
#include "Game/NRTownWork.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"

#if UE_BUILD_SHIPPING || !__has_include("../../../Tests/job_bot.h")
void NRPlayHimself(const UObject*, const nrg::Moment&) {}
#else
THIRD_PARTY_INCLUDES_START
#pragma warning(push)
#pragma warning(disable : 4244 4267 4305 4456 4457 4458 4459 4701 4703 4996 4100 4189)
#include "Core/NRJob.h"
#include "Core/NRDrive.h"
#include "Core/NRDay.h"
#define private public // what he wants to press is his own business there
#include "../../../Tests/job_bot.h"
#undef private
#include "../../../Tests/drive_bot.h"
#pragma warning(pop)
THIRD_PARTY_INCLUDES_END
#include <memory>
#include <set>

static int32 TrySkill = -1;
static nr::EStyle TryStyle = nr::EStyle::Loud;
static FString TryFolder;
static FAutoConsoleCommand SetPlay(TEXT("nr.Play"), TEXT("skill 0 to 2 [quiet loud mixed camp rush nodrill greedy as 0 to 6] [folder for pictures]: the test player plays this job; without a number he stops"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
	{
		TrySkill = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 0, 2) : -1;
		TryStyle = nr::EStyle(A.Num() > 1 ? FMath::Clamp(FCString::Atoi(*A[1]), 0, int32(nr::EStyle::Count) - 1) : 1);
		TryFolder = A.Num() > 2 ? A[2] : FString();
	}));

static int32 TryLost = 0;
static FAutoConsoleVariable Now_(TEXT("nr.Now"), 0, TEXT("only to read: which screen is up, nrg::EScreen; 100 more while a page of the shops is open"));
void LoseNow(nr::Job& J, nr::ELoss Why);
template <void (nr::Job::*F)(nr::ELoss, float)> struct TOpen { friend void LoseNow(nr::Job& J, nr::ELoss Why) { (J.*F)(Why, 0.f); } }; // the rules keep it to themselves, a tester may
template struct TOpen<&nr::Job::Lose>;
static FAutoConsoleCommand SetLost(TEXT("nr.Lost"), TEXT("1 to 15: this job is lost for that reason, to see its banner and its newspaper"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryLost = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 1, int32(nr::ELoss::Count) - 1) : 0; }));

static int32 TryTrade = 0;
void TradeNow(nr::Job& J, int With);
template <void (nr::Job::*F)(int)> struct TSwap { friend void TradeNow(nr::Job& J, int With) { (J.*F)(With); } };
template struct TSwap<&nr::Job::Trade>;
static FAutoConsoleCommand SetTrade(TEXT("nr.Trade"), TEXT("1: a tied watchman kneels 3 m before him. 2: he is traded, and one should see him get up and walk out"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryTrade = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 0, 2) : 2; }));
static bool bTryWreck = false;
static FAutoConsoleCommand SetWreck(TEXT("nr.Wreck"), TEXT("the engine of his car is finished: on the way home his partners run off with the bags"), FConsoleCommandDelegate::CreateLambda([] { bTryWreck = true; }));
static int32 TryAway = -1, TryAwayBags = 8;
static FAutoConsoleCommand SetAway(TEXT("nr.Away"), TEXT("[beaten waves 0 to 5] [bags]: during a loud job all four sit in the car with the bags and the way home begins"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryAway = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 0, 5) : 3; TryAwayBags = A.Num() > 1 ? FMath::Clamp(FCString::Atoi(*A[1]), 1, 8) : 8; }));
static void GoAway(nr::Job& J)
{
	if (TryAway < 0 || J.Stage != nr::EJobStage::Loud) return;
	if (J.Car != nr::ECarState::Here) { if (J.Car != nr::ECarState::Coming) { J.Car = nr::ECarState::Coming; J.bCarInAlley = false; J.CarAt = nr::jobmap::CarStreet; } J.CarIn = FMath::Min(J.CarIn, .02f); return; }
	for (int32 K = J.BagsLoaded(); K < TryAwayBags; ++K) { nr::LootBag B; B.Id = 9200 + K; B.At = J.CarAt; B.bLoaded = true; J.Bags.push_back(B); }
	for (nr::Mate& M : J.Crew) { M.Health = J.T.MateHealth; M.Task = nr::EMate::InCar; M.At = J.CarAt; M.Path.clear(); }
	J.Result.Broken = TryAway; J.Me.At = J.CarAt; J.Me.bInCar = true; J.CarIn = 0.f; TryAway = -1;
}
static int32 TryFloor = -1; static float FloorLeft = 22.f;
static FAutoConsoleCommand SetFloor(TEXT("nr.Floor"), TEXT("0 to 2 [seconds he has left]: this partner falls 5 m before him while the bags are in, the car is on its way and the van stands in its place"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryFloor = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 0, 2) : 0; FloorLeft = A.Num() > 1 ? FMath::Clamp(FCString::Atof(*A[1]), 2.f, 60.f) : 22.f; }));
static void Floored(nr::Job& J, float Yaw)
{
	static int32 Watch = -1; static float Told = 0.f;
	if (TryFloor >= 0)
	{
		Watch = TryFloor; TryFloor = -1; Told = 0.f;
		for (int32 K = J.BagsLoaded(); K < J.T.BagsNeeded; ++K) { nr::LootBag B; B.Id = 9100 + K; B.At = J.CarAt; B.bLoaded = true; J.Bags.push_back(B); }
		auto& P = J.Twist; P.Bar = nr::EBar::Van; P.bClear = false; P.bFar = false; P.BarDone = 0.f; P.BarAt = nr::JobPlan::VanAt;
		J.bCarInAlley = false; J.Car = nr::ECarState::Coming; J.CarIn = 40.f;
		nr::Mate& M = J.Crew[Watch]; M.At = J.W.Nearest(J.Me.At + nr::Pt{-FMath::Sin(Yaw), FMath::Cos(Yaw)} * 5.f); M.Health = 0.f; ++M.Downs; M.DownLeft = FloorLeft; M.Path.clear();
	}
	if (Watch < 0) return;
	if (const nr::Mate& M = J.Crew[Watch]; J.Clock - Told > .5f || J.Clock < Told) { Told = J.Clock; UE_LOG(LogTemp, Display, TEXT("NR_FLOOR down %d left %.0f | sign %d (11 helps, 10 car) | step %d | car %d in %.0f"), M.Down() ? 1 : 0, M.DownLeft, int32(J.SignIs), int32(J.Twist.Task), int32(J.Car), J.CarIn); }
}
static void Traders(nr::Job& J, float Yaw)
{
	constexpr int Id = 391;
	if (TryTrade == 1)
	{
		nr::Cop C;
		C.Id = Id; C.Kind = nr::EKind::Watchman; C.At = C.Last = J.W.Nearest(J.Me.At + nr::Pt{-FMath::Sin(Yaw), FMath::Cos(Yaw)} * 3.f);
		C.Face = nr::Norm(J.Me.At - C.At); C.bUp = false; C.bTied = true; C.Pose = nr::EPose::Tied; C.Health = 0.f;
		J.Cops.push_back(C);
	}
	else if (TryTrade == 2) { J.TradesLeft = FMath::Max(J.TradesLeft, 1); TradeNow(J, Id); }
	TryTrade = 0;
	for (const nr::Cop& C : J.Cops) if (C.Id == Id) UE_LOG(LogTemp, Display, TEXT("NR_TRADE at %.1f %.1f, tied %d, up %d, task %d, hostages %d"), C.At.X, C.At.Y, C.bTied ? 1 : 0, C.bUp ? 1 : 0, int32(C.Task), J.Hostages());
}

namespace
{
	const char* const CueNames[] = {
#define X(N) #N,
		NR_JOB_CUES(X)
#undef X
	};
	struct FPlayer
	{
		const nr::Job* J = nullptr;
		std::unique_ptr<nr::JobBot> Bot;
		const nr::Drive* D = nullptr;
		std::unique_ptr<Driver> Hands;
		TSet<FName> Down;
		nr::Controls Wheel;
		float Left[3] = {}, Owed = 0.f, T = 0.f, Every = 0.f, Soon = -1.f, SignAt = 0.f;
		FString Photo;
		TSet<FString> Had;
		int32 Step = -1, Goal = -1, Phase = -1, Signs = 0, Quick = 0, N = 0;
		bool bDone = false;
	} Player;

	/** What a stick would do, done with keys: what is missing now is made good in the next pictures. */
	int32 Spread(int32 K, float V) { float& L = Player.Left[K]; L = FMath::Clamp(L + V, -1.5f, 1.5f); const int32 Out = L > .5f ? 1 : L < -.5f ? -1 : 0; L -= float(Out); return Out; }
	void Hold(APlayerController& PC, const TCHAR* Name, bool bOn)
	{
		const FName Key(Name);
		if (bOn == Player.Down.Contains(Key)) return;
		if (bOn) Player.Down.Add(Key); else Player.Down.Remove(Key);
		PC.InputKey(FInputKeyEventArgs::CreateSimulated(FKey(Key), bOn ? IE_Pressed : IE_Released, bOn ? 1.f : 0.f));
	}
	void Loose(APlayerController& PC) { const TSet<FName> All = Player.Down; for (const FName& K : All) Hold(PC, *K.ToString(), false); }
	void Picture(const FString& Name, float In = .25f) { if (TryFolder.IsEmpty() || Player.Soon >= 0.f || Player.Had.Contains(Name)) return; Player.Had.Add(Name); Player.Photo = Name; Player.Soon = In; }
}

void NRPlayHimself(const UObject* In, const nrg::Moment& M)
{
	FPlayer& P = Player;
	UWorld* const W = In->GetWorld();
	APlayerController* const PC = W ? W->GetFirstPlayerController() : nullptr;
	if (!PC) return;
	nrg::Flow& G = const_cast<nrg::Flow&>(M.Game); // a tester may
	if (const int32 Up = int32(G.Screen) + (G.Desk.Open() ? 100 : 0); Now_->GetInt() != Up) Now_->Set(Up, ECVF_SetByConsole);
	if (TryLost > 0 && G.Screen == nrg::EScreen::Job) { if (nr::Job* const Now = G.World.Rules()) { LoseNow(*Now, nr::ELoss(TryLost)); TryLost = 0; } }
	if (G.Screen == nrg::EScreen::Job) if (nr::Job* const Now = G.World.Rules()) { if (TryTrade > 0) Traders(*Now, G.View.Yaw); Floored(*Now, G.View.Yaw); GoAway(*Now); }
	if (bTryWreck) { bTryWreck = false; if (nr::Drive* const D = G.World.Streets(); D && D->Mine >= 0) { D->Cars[size_t(D->Mine)].Health = 0.f; UE_LOG(LogTemp, Display, TEXT("NR_PLAY the engine is finished, %d partners aboard, %d bags"), D->Mates, D->Cars[size_t(D->Mine)].Bags); } }
	if (TrySkill < 0) { if (P.J) { Loose(*PC); P = FPlayer(); } return; }
	if (P.Soon >= 0.f && (P.Soon -= M.Dt) < 0.f) { PC->ConsoleCommand(FString::Printf(TEXT("Shot showui filename=\"%s/p%02d_%s.png\""), *TryFolder, P.N++, *P.Photo)); UE_LOG(LogTemp, Display, TEXT("NR_PLAY %.1f picture %s"), P.T, *P.Photo); }
	if (G.Screen != nrg::EScreen::Job)
	{
		Loose(*PC);
		if (P.J && !P.bDone) { P.bDone = true; UE_LOG(LogTemp, Display, TEXT("NR_PLAY the end after %.1f s: paid %d, $%d, bags %d, why %d %s, signs %d, of them too short %d"), G.Paper.R.Seconds, int32(G.Paper.bPaid), G.Paper.R.Share, G.Paper.R.Bags, int32(G.Paper.R.Why), UTF8_TO_TCHAR(nr::Losses[int32(G.Paper.R.Why)].Head), P.Signs, P.Quick); Picture(TEXT("news"), 2.f); }
		return;
	}
	nr::Job* const J = G.World.Rules();
	if (!J || M.bStill) return;
	if (P.J != J) { P = FPlayer(); P.J = J; P.Bot = std::make_unique<nr::JobBot>(*J, TryStyle, TrySkill, G.Tonight); G.Opt.bHoldCrouch = true; G.Opt.AimHelp = 0.f; UE_LOG(LogTemp, Display, TEXT("NR_PLAY begins: night %u, level %d, skill %d, %s"), G.Tonight, G.Opt.Level, TrySkill, UTF8_TO_TCHAR(nr::StyleNames[int32(TryStyle)])); }
	P.T += M.Dt;
	const nrg::State& S = G.World.Latest();

	// ---- what a person would notice
	for (const nrg::Event& E : M.Events)
	{
		if (E.From != nrg::EFrom::Job || E.What < 0 || E.What >= int(nr::EJobCue::Count)) continue;
		using C = nr::EJobCue;
		const C Q = C(E.What);
		static const std::set<C> Tells{C::MaskOn, C::GoesLoud, C::IAmDown, C::IAmUp, C::MateDown, C::MateUp, C::MateTaken, C::MateBack, C::CopDown, C::SquadCar, C::WaveWarning, C::WaveStart, C::WaveEnd, C::WaveBroken, C::Glint, C::GasThrown, C::Breach, C::PowerCut, C::DrillPlaced, C::DrillJams, C::DrillFixed, C::DrillDone, C::SafeOpen, C::BagReady, C::BagLoaded, C::EnoughBags, C::CarCalled, C::CarComing, C::CarHere, C::CarFar, C::WayBlocked, C::WayClear, C::CivTied, C::CivDown, C::CivHurt, C::CivRuns, C::Traded, C::PhoneRings, C::PhoneTaken, C::SpecialComes, C::PushStarts, C::PushLull, C::JobPaid, C::JobLost, C::OutOfCar, C::ArmourGone};
		if (!Tells.count(Q)) continue;
		UE_LOG(LogTemp, Display, TEXT("NR_PLAY %.1f %s who %d value %.1f at %.1f %.1f, he at %.1f %.1f"), P.T, UTF8_TO_TCHAR(CueNames[E.What]), E.Who, E.Value, E.X, E.Y, S.X, S.Y);
		if (Q != C::CopDown && Q != C::ArmourGone) Picture(UTF8_TO_TCHAR(CueNames[E.What]), Q == C::JobLost || Q == C::JobPaid ? 1.2f : .3f);
	}
	const int32 Step = int32(J->Twist.Task), Goal = int32(S.Goal), Phase = int32(J->Phase);
	if (Step != P.Step || Goal != P.Goal)
	{
		++P.Signs;
		if (P.T - P.SignAt < 1.f && P.Signs > 1) ++P.Quick;
		UE_LOG(LogTemp, Display, TEXT("NR_PLAY %.1f sign: goal %d, step %d %s, the last stood %.1f s"), P.T, Goal, Step, UTF8_TO_TCHAR(nr::StepTexts[Step].Head), P.T - P.SignAt);
		P.Step = Step; P.Goal = Goal; P.SignAt = P.T;
		if (Step) Picture(FString::Printf(TEXT("step%d"), Step), .9f); else Picture(FString::Printf(TEXT("goal%d"), Goal), .9f);
	}
	if (Phase != P.Phase) { UE_LOG(LogTemp, Display, TEXT("NR_PLAY %.1f phase %d, wave %d"), P.T, Phase, J->Wave); P.Phase = Phase; }
	if ((P.Every -= M.Dt) <= 0.f) { P.Every = 5.f; UE_LOG(LogTemp, Display, TEXT("NR_PLAY %.1f at %.1f %.1f, health %.0f armour %.0f, bags %d, drill %.0f, police %d, %s, stage %.0f"), P.T, S.X, S.Y, J->Me.Health, J->Me.Armour, J->BagsLoaded(), J->Bit.Seconds * (1.f - J->Bit.Done), J->PoliceAlive(), UTF8_TO_TCHAR(P.Bot->Doing), S.Stage); }

	// ---- his hands
	static const std::pair<uint32, const TCHAR*> Map[] = {{nr::BtnFire, TEXT("LeftMouseButton")}, {nr::BtnAim, TEXT("RightMouseButton")}, {nr::BtnSprint, TEXT("LeftShift")}, {nr::BtnCrouch, TEXT("C")}, {nr::BtnUse, TEXT("E")}, {nr::BtnReload, TEXT("R")}, {nr::BtnShout, TEXT("V")}, {nr::BtnThrow, TEXT("T")}, {nr::BtnMask, TEXT("G")}, {nr::BtnMelee, TEXT("F")}, {nr::BtnDeploy, TEXT("X")}, {nr::BtnGadget, TEXT("H")}};
	const auto Keys = [&](uint32 B) { for (const auto& Q : Map) Hold(*PC, Q.second, (B & Q.first) != 0); };
	const auto Ways = [&](float Right, float Forward) { const int32 X = Spread(0, Right), Y = Spread(1, Forward); Hold(*PC, TEXT("D"), X > 0); Hold(*PC, TEXT("A"), X < 0); Hold(*PC, TEXT("W"), Y > 0); Hold(*PC, TEXT("S"), Y < 0); };
	if (G.Rolling()) { Loose(*PC); Picture(FString::Printf(TEXT("film%d"), int32(P.Signs)), 1.f); return; } // he watches the sequence
	if (S.Driving())
	{
		nr::Drive* const D = G.World.Streets();
		if (P.D != D || !P.Hands) { P.D = D; P.Hands = std::make_unique<Driver>(*D, TrySkill, G.Tonight + 3u); Picture(TEXT("drive"), 4.f); }
		Keys(0);
		P.Owed = FMath::Min(P.Owed + M.Dt, .1f);
		for (; P.Owed >= nr::Drive::H; P.Owed -= nr::Drive::H) P.Wheel = P.Hands->Step(nr::Drive::H); // he counts in steps of the rules, not in pictures
		const nr::Controls C = P.Wheel;
		Ways(-C.Steer, C.Throttle);
		if (P.Every == 5.f) { const nr::Auto& A = D->Cars[size_t(D->Mine)]; UE_LOG(LogTemp, Display, TEXT("NR_PLAY %.1f the car: %.1f m/s, heat %d, unseen %.1f, pursuers %d, health %.2f, wants gas %.2f steer %.2f"), P.T, A.Speed(), D->Heat, D->Unseen, D->Pursuers(), A.Health, C.Throttle, C.Steer); }
		Hold(*PC, TEXT("SpaceBar"), C.bHand);
		return;
	}
	Hold(*PC, TEXT("SpaceBar"), false);
	if (S.Stage == 3.f) { Ways(0.f, 0.f); Keys(FMath::Fmod(P.T, 2.5f) > .1f ? uint32(nr::BtnUse) : 0u); return; }
	P.Bot->Tick(M.Dt);
	const nr::JobInput In_ = P.Bot->In; // what he wants: the rules get it from the keys
	Ways(In_.MoveX, In_.MoveY);
	Keys(In_.Buttons);
	G.View.Yaw = In_.Yaw;
	G.View.Pitch = In_.Pitch;
}
#endif
