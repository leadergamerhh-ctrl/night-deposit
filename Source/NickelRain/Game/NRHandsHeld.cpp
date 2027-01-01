// The camera in both hands and the sausage in the left one. Nothing of the rules is asked here: who wants them sets nrh::Pocket_ (NRHandsHeld.h).
#include "Game/NRHandsHeld.h"
#include "Game/NRHandsWork.h"
#include "Game/NRGame.h"
#include "Game/NRPeopleLook.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"

struct FNRHeldWork { nrh::Arms A; };

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommand SetCamera(TEXT("nr.Camera"), TEXT("0 away, 1 in his hands, 2 at his eye, 3 takes the picture, 4 turns the film, 5 and 6 begin and end a picture in every frame (to measure what one costs) [0..1: how full the ring is] [pictures left]"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
{
	nrh::Pocket& P = nrh::Pocket_;
	const int32 N = A.Num() ? FCString::Atoi(*A[0]) : 1;
	if (A.Num() > 1) P.Ring = FMath::Clamp(FCString::Atod(*A[1]), 0., 1.);
	if (A.Num() > 2) P.Left = FMath::Clamp(FCString::Atoi(*A[2]), 0, 8);
	if (N == 5 || N == 6) P.bEvery = P.bShoot = N == 5; else if (N == 3) P.Snap(); else if (N == 4) P.Wind(); else P.Want = FMath::Clamp(N, 0, 2);
}));
static FAutoConsoleCommand SetSausage(TEXT("nr.Sausage"), TEXT("1: a sausage in paper in his left hand, 0: away"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { nrh::Pocket_.bSausage = !A.Num() || FCString::Atoi(*A[0]) != 0; }));
static FAutoConsoleCommand SetTapWork(TEXT("nr.TapWork"), TEXT("he hangs the tap on the wall, 5 seconds; with a number 0..1 held still at that part, below 0 it ends"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { nrh::Pocket& P = nrh::Pocket_; P.bStill = A.Num() > 0; P.Work = A.Num() ? FMath::Min(FCString::Atod(*A[0]), .999) : 0.; }));
static FAutoConsoleCommand SetListen(TEXT("nr.Listen"), TEXT("1: he has the receiver of the booth at his ear, 0: back on the hook"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { nrh::Pocket_.bListen = !A.Num() || FCString::Atoi(*A[0]) != 0; }));
static FAutoConsoleCommand SetGrip(TEXT("nr.Grip"), TEXT("0 camera right, 1 camera left, 2 sausage, 3 receiver, 4 tap left, 5 tap right; x y z turn lean bend thumb"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
{
	if (A.Num() < 8) return;
	const auto N = [&A](int32 K) { return FCString::Atod(*A[K]); };
	nrh::Holds_[FMath::Clamp(FCString::Atoi(*A[0]), 0, 5)] = {N(1), N(2), N(3), N(4), N(5), N(6), N(7)};
}));
#endif

/** The moment goes on, and the answer is whether something of this is to be seen. Before ShowHands, so that the arms do not go and come. */
bool ANRHands::StepHeld(const nrg::Moment& M)
{
	const nrg::State& S = M.S;
	nrh::Pocket_.Step(M.bStill ? 0. : double(M.Dt), M.Game.Screen == nrg::EScreen::Roam && S.Masked <= 0.f && !S.Driving() && S.InCar <= 0.f && S.Down <= 0.f && S.Taken <= 0.f && M.Game.Scene.Id <= 0.f);
	return nrh::Pocket_.Any() && !W->Now.R.bVisible && M.View.Ads <= 0.f;
}

void ANRHands::ShowHeld()
{
	static const char* const Names[5] = {"SM_Spy_Camera", "SM_Spy_Knob", "SM_Dog_Sausage", "SM_Spy_Tap", "SM_Spy_Receiver"};
	if (!W->bHeld) { for (UStaticMeshComponent* C : Held) if (C->IsVisible()) C->SetVisibility(false); return; }
	if (!HeldWork) { HeldWork = MakeShared<FNRHeldWork>(); for (const char* N : Names) Held.Add(Near(N)); }
	using namespace nrh;
	const Pocket& P = Pocket_;
	const bool bCamera = P.Out > 0., bTap = !bCamera && P.Work >= 0., bEar = !bCamera && !bTap && P.Ear > 0.;
	const double Eye_ = P.AtEye(), In = Smooth(bCamera ? P.Out : bEar ? P.Ear : P.Snack), Breath = .0022 * std::sin(P.Card * 1.7);
	const auto Bar = [](const Hold& H) { return Pose{{H.X, H.Y, H.Z}, Quat::Axes({1, 0, 0}, {0, 0, -1}, {0, 1, 0}) * Quat::About({0, 1, 0}, H.Lean)}; };
	Pose Wrist[2] = {{{.34, -.62, -.10}, {}}, {{-.34, -.62, -.10}, {}}};
	double Bent[2][2] = {{.4, .3}, {.4, .3}};
	if (bCamera)
	{
		// before the chest he looks down on its back; at the eye the finder (4.7 cm over its middle) stands before the pupil
		const V3 Low{.005, -.108 + Breath, -.35}, High{0, -.050, -.085}; const double Sunk = Smooth(P.Up) * P.Down();
		const double K = Smooth(P.Up) - .55 * Sunk;
		const Pose Cam{Low + (High - Low) * K + V3{.03, -.34, .06} * (1 - In), Quat::About({1, 0, 0}, -.38 * (1 - K) - .9 * (1 - In)) * Quat::About({0, 1, 0}, .07 * (1 - K))};
		Held[0]->SetRelativeTransform(InView(Cam));
		Held[1]->SetRelativeTransform(InView(Cam * Pose{{.047, .0405, 0}, Quat::About({0, 1, 0}, -P.Angle)}));
		for (int S = 0; S < 2; ++S) { Hold H = Holds_[S]; if (S == 0 && P.bWinds) { H.Y += .022 * P.Down(); H.Turn += .12 * std::sin(P.Wound * Pi * 6) * P.Down(); H.Thumb += .25 * P.Down(); } Wrist[S] = Fist(S == 1, Cam * Bar(H), H.Turn); Bent[S][0] = H.Bend; Bent[S][1] = H.Thumb; }
	}
	else if (bTap)
	{
		// the left hand hangs the box on its hook, the right one puts a clip on each screw; the last quarter of a second both let go
		const double Come = Smooth(P.Work / .18), Go = Smooth((P.Work - .94) / .06), Clip = P.Work > .25 && P.Work < .9 ? std::sin((P.Work - .25) * 46.) : 0., Second = Smooth((P.Work - .55) / .06);
		const Pose Box{V3{-.035, -.27, -.36} + V3{0, .235, -.17} * Come, Quat::About({1, 0, 0}, -.5 * (1 - Come))};
		Held[3]->SetRelativeTransform(InView(Box * Pose{{}, Quat::Axes({0, 0, 1}, {0, 1, 0}, {-1, 0, 0})}));
		for (int S = 0; S < 2; ++S) { Hold H = Holds_[5 - S]; if (S == 0) { H.Y += -.030 * Second + .004 * Clip; H.Turn += .10 * Clip; } Wrist[S] = Fist(S == 1, Box * Bar(H), H.Turn); Wrist[S].P = Wrist[S].P + V3{S ? -.10 : .12, -.30, .10} * (S == 0 ? std::max(1 - Smooth((P.Work - .12) / .12), Go) : Go); Bent[S][0] = H.Bend; Bent[S][1] = H.Thumb; }
	}
	else if (bEar)
	{
		const Hold& H = Holds_[3];
		const Pose Bar_ = Pose{V3{-.176, -.075 + Breath, -.190} + V3{-.05, -.25, -.05} * (1 - In), Quat::About({1, 0, 0}, .30) * Quat::About({0, 0, 1}, -.12)} * Pose{{}, Quat::Axes({0, 0, -1}, {-1, 0, 0}, {0, 1, 0})};
		Wrist[1] = Fist(true, Bar_, H.Turn); Bent[1][0] = H.Bend; Bent[1][1] = H.Thumb;
		Held[4]->SetRelativeTransform(InView(Bar_ * Pose{{H.X, H.Y, H.Z}, Quat::Axes({0, -1, 0}, {0, 0, 1}, {-1, 0, 0})}));
	}
	else
	{
		// like a torch, low at the left, its upper end leans ahead
		const Hold& H = Holds_[2];
		const Pose Fist_{{-.170, -.130 + Breath - .30 * (1 - In), -.40}, Quat::About({1, 0, 0}, -.45) * Quat::About({0, 0, 1}, -.28)};
		const Pose Bar_ = Fist_ * Pose{{}, Quat::Axes({0, 0, -1}, {-1, 0, 0}, {0, 1, 0})};
		Wrist[1] = Fist(true, Bar_, H.Turn); Bent[1][0] = H.Bend; Bent[1][1] = H.Thumb;
		Held[2]->SetRelativeTransform(InView(Bar_ * Pose{{H.X, H.Y, H.Z}, Quat::Axes({0, 0, -1}, {1, 0, 0}, {0, -1, 0})})); // the sausage lies along x of the hands' frame, here along the bar
	}
	HeldWork->A.Lay(Wrist, Bent);
	const bool bSee = Eye_ < .9; // through the finder one sees neither camera nor hands
	for (int K = 0; K < 5; ++K) { const bool bNow = bSee && (K < 2 ? bCamera : K == 3 ? bTap : K == 4 ? bEar : !bCamera && !bTap && !bEar); if (bNow != Held[K]->IsVisible()) Held[K]->SetVisibility(bNow); }
	if (W->bArms) { Borrow(nrp::Borrowed); PutArms({HeldWork->A, nrh::Pose{}}); if (bSee != Arms->IsVisible()) Arms->SetVisibility(bSee); }
	if (bSee != Shine->IsVisible()) Shine->SetVisibility(bSee);
}
