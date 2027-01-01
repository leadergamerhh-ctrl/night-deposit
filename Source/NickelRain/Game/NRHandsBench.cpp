// The workbench from close by: the eye over the mat, the gun in five pieces, his hands that change one of them, and the paper card. The sums are in NRHandsBench.h.
#include "Game/NRHandsBench.h"
#include "Game/NRHandsWork.h"
#include "Game/NRGame.h"
#include "Trial/NRTrialMath.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

struct FNRBenchWork
{
	struct FBit { int32 View = 0, Set = -1; };        // Set: -1 on the gun, otherwise the slot of the new piece it belongs to
	nrh::Bench B;
	nrh::Arms A;
	TArray<FBit> Bits;
	int32 Gun = -1, Slot = -1, Kind = 1, Was = 0;     // Kind: the piece he puts on, 1 or 2. Was: the one he takes off
	double T = 0, Clock = 0, In = 0, Hold = -1;       // In: how far the eye is down at the mat. Hold: the moment a tester wants to look at
	double Aside = 0;                                 // the eye stands this share to the right, while the page of the bench lies there
	bool bOn = false, bOdd = false, bKey = false, bDesk = false;
	FVector2D From = FVector2D::ZeroVector;
};

#if !UE_BUILD_SHIPPING
// nr.Bench courier barrel: he fits a new barrel at the workbench. nr.Bench courier barrel 2: the second kind, 0 the old one again. nr.Bench courier barrel .4, nr.Bench courier barrel 2 .4: held still at that part. nr.Bench courier: only the close view. nr.Bench: back. E or the left button cuts it short, once more leaves
static TArray<FString> TryBench;
static bool bTryBench = false;
static FAutoConsoleCommand SetTryBench(TEXT("nr.Bench"), TEXT("gun barrel|sight|magazine|grip|action [kind 0..2] [part .0...9]"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryBench = A; bTryBench = true; }));
// nr.Fit courier 1 0 2 0 1: these pieces are on that gun: barrel, sight, magazine, grip, action
static FAutoConsoleCommand SetTryFit(TEXT("nr.Fit"), TEXT("gun and five numbers 0..2"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
{
	nrh::bTryFit = true;
	for (int32 G = 0; G < int32(std::size(nrh::GunNames)); ++G) if (A.Num() && A[0] == UTF8_TO_TCHAR(nrh::GunNames[G])) for (int32 K = 0; K < nrh::SlotCount; ++K) nrh::Fitted[G][K] = A.Num() > K + 1 ? FMath::Clamp(FCString::Atoi(*A[K + 1]), 0, 2) : 0;
}));
#endif

bool ANRHands::ShowBench(const nrg::Moment& M)
{
	// the middle of the mat, 1.2 cm over the wood of Art/hideout.py; he looks towards +x of the rules there
	static constexpr float X = -74.76f, Y = 21.32f;
	if (!Bench) Bench = MakeShared<FNRBenchWork>();
	FNRBenchWork& Q = *Bench;
	const float High = M.World.Ground(-76.f, 21.3f) + .9565f;
	const FTransform Mat(NRPlace::Turned(0.f, -UE_PI / 2.f, 0.f), NRPlace::At(X, Y, High));
	const bool bNear = FMath::Square(M.View.Eye.X - X) + FMath::Square(M.View.Eye.Y - Y) < 12.f * 12.f;
	if (!BenchLamp)
	{
		if (!bNear) return false;
		BenchLamp = NewObject<USpotLightComponent>(this);
		BenchLamp->SetMobility(EComponentMobility::Movable);
		BenchLamp->SetIntensityUnits(ELightUnits::Candelas);
		BenchLamp->SetIntensity(1.1f);
		BenchLamp->SetLightColor(FLinearColor(1.f, .74f, .46f));
		BenchLamp->SetAttenuationRadius(260.f);
		BenchLamp->SetInnerConeAngle(34.f);
		BenchLamp->SetOuterConeAngle(62.f);
		BenchLamp->SetSourceRadius(3.f);
		BenchLamp->SetCastShadows(true);
		BenchLamp->SetLightingChannels(true, true, false);
		BenchLamp->SetupAttachment(RootComponent);
		BenchLamp->SetWorldLocation(Mat.TransformPosition(InView(nrh::V3(.20, .50, -.10))));
		BenchLamp->SetWorldRotation(Mat.TransformVectorNoScale(InView(nrh::V3(-.12, -.50, .13))).Rotation());
		BenchLamp->RegisterComponent();
		BenchIdle = NewObject<UStaticMeshComponent>(this);
		BenchIdle->SetMobility(EComponentMobility::Movable);
		BenchIdle->SetStaticMesh(Mesh("SM_Gun_Alderman"));
		BenchIdle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BenchIdle->SetupAttachment(RootComponent);
		BenchIdle->RegisterComponent();
	}
	if (bNear != BenchLamp->IsVisible()) BenchLamp->SetVisibility(bNear);
	const auto Clear = [&] { for (UStaticMeshComponent* C : BenchMeshes) if (C) C->DestroyComponent(); BenchMeshes.Reset(); Q.Bits.Reset(); };
	const auto Rest = [](int32 View) { int32 N = nrh::NodeOf(nrh::Views[View]); nrh::Pose P; for (; N >= 0 && N != nrh::GunNode; N = nrh::Nodes[N].Over) { const nrh::NodeDef& D = nrh::Nodes[N]; P = nrh::Pose{nrh::V3(D.P), {D.Q[0], D.Q[1], D.Q[2], D.Q[3]}} * P; } return P; };
	const auto Under = [](int32 View, int32 Over) { const int32 O = nrh::NodeOf(nrh::Views[Over]); for (int32 N = nrh::NodeOf(nrh::Views[View]); N >= 0; N = nrh::Nodes[N].Over) if (N == O) return true; return false; };
	// the gun is laid out on the mat in its five pieces, and beside it the new one. Slot -1: only the gun
	const auto Start = [&](int32 Gun, int32 Slot, int32 Kind)
	{
		Q.bOn = nrh::IsGun(Gun) && (Slot < 0 || nrh::Made(Gun, Slot, Kind)); // a gun without pieces to buy keeps its own: only the close view
		Q.Slot = Slot;
		Q.Kind = Kind;
		Q.T = 0;
		Q.Hold = -1.;
		Q.From = FVector2D(M.S.X, M.S.Y);
		if (!Q.bOn) return;
		Clear();
		Q.Gun = Gun;
		Q.Was = Slot >= 0 ? nrh::Worn(Gun, Slot) : 0;
		nrh::Bench::Bit Five[nrh::SlotCount], New[nrh::SlotCount];
		FBox All(ForceInit), Olds[nrh::SlotCount], News[nrh::SlotCount];
		for (int32 K = 0; K < nrh::SlotCount; ++K) Olds[K] = News[K] = FBox(ForceInit);
		for (int32 Set = -1; Set < nrh::SlotCount; ++Set)
			for (int32 K = 0; K < int32(std::size(nrh::Views)); ++K)
			{
				const FString Name(UTF8_TO_TCHAR(nrh::Views[K]));
				const nrh::Piece Is = nrh::PieceOf(nrh::Views[K], Gun);
				if (!Name.StartsWith(FString(UTF8_TO_TCHAR(nrh::GunNames[Gun])) + TEXT("_")) || Name.EndsWith(TEXT("_shell")) || Name.EndsWith(TEXT("_loader")) || Name.EndsWith(TEXT("_spent"))) continue;
				if (Set >= 0)
				{
					bool bPart = false;
					for (int32 O = 0; O < int32(std::size(nrh::Views)); ++O) if (const nrh::Piece P = nrh::PieceOf(nrh::Views[O], Gun); P.Slot == Set && !P.Kind) bPart |= Under(K, O);
					if (!bPart || (Is.Slot == Set ? Is.Kind != Kind : Is.Slot >= 0 && Is.Kind != nrh::Worn(Gun, Is.Slot))) continue; // what hangs on the old piece hangs on the new one too
				}
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
				C->SetMobility(EComponentMobility::Movable);
				C->SetStaticMesh(Mesh((std::string("SM_H_") + nrh::Views[K]).c_str()));
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetReceivesDecals(false);
				C->SetupAttachment(RootComponent);
				C->RegisterComponent();
				BenchMeshes.Add(C);
				Q.Bits.Add({K, Set});
				if (!C->GetStaticMesh() || (Set >= 0 && Is.Slot != Set)) continue;
				const FBox Box = C->GetStaticMesh()->GetBoundingBox().TransformBy(InView(Rest(K)));
				if (Set >= 0) { News[Set] += Box; continue; }
				if (Is.Slot >= 0 && Is.Kind != nrh::Worn(Gun, Is.Slot)) continue;
				All += Box;
				if (Is.Slot >= 0) Olds[Is.Slot] += Box;
			}
		const auto Bit = [](const FBox& Box) { if (!Box.IsValid) return nrh::Bench::Bit{}; const FVector O = Box.GetCenter() / 100., E = Box.GetExtent() / 100.; return nrh::Bench::Bit{{O.Y, O.Z, -O.X}, {E.Y, E.Z, E.X}}; };
		for (int32 K = 0; K < nrh::SlotCount; ++K) { Five[K] = Bit(Olds[K]); New[K] = Bit(News[K].IsValid ? News[K] : Olds[K]); }
		Q.B.Lay(Gun, {All.Min.Y / 100., All.Min.Z / 100., -All.Max.X / 100.}, {All.Max.Y / 100., All.Max.Z / 100., -All.Min.X / 100.}, Five, New);
		Q.B.Drop(FMath::Max(Slot, 0));
	};
	// the page of the rules is the workbench: they say which gun lies there, which piece he changes and the second of the move
	const nrg::DeskShow& Desk = M.Game.Desk;
	const bool bDesk = Desk.Kind == nrg::EDesk::Bench;
	for (const nrg::Event& E : M.Events)
		if (const int32 Slot = int32(E.Value) / 10, Kind = int32(E.Value) % 10; nrh::IsGun(E.Who) && Slot >= 0 && Slot < nrh::SlotCount)
		{
			if (E.Is(nrg::EOwn::Fitted)) nrh::Fitted[E.Who][Slot] = Kind;
			else if (E.Is(nrg::EOwn::PartOff)) nrh::Fitted[E.Who][Slot] = 0;
		}
	if (!nrh::bTryFit && M.S.Gun >= 0.f) for (int32 K = 0; K < nrh::SlotCount; ++K) nrh::Fitted[int32(nr::GunFrom(int32(M.S.Gun)))][K] = FMath::Clamp(int32(M.S.Fit[K]), 0, 2);
	if (bDesk)
	{
		const nrg::BenchShow& B = Desk.Bench;
		const bool bWork = B.T >= 0.f && B.Slot >= 0 && B.Slot < nrh::SlotCount;
		if (!Q.bOn || Q.Gun != B.Gun || (Q.Slot >= 0) != bWork || (bWork && (Q.Slot != B.Slot || Q.Kind != B.Kind || B.T < Q.T - .5))) Start(B.Gun, bWork ? B.Slot : -1, bWork ? FMath::Clamp(B.Kind, 0, 2) : 1);
		if (bWork) Q.T = B.T;
	}
	else if (Q.bDesk) Q.bOn = false;
	Q.bDesk = bDesk;
#if !UE_BUILD_SHIPPING
	if (bTryBench)
	{
		bTryBench = false;
		nrh::bTryFit = true;
		int32 Gun = -1, Slot = -1;
		for (int32 K = 0; K < int32(std::size(nrh::GunNames)); ++K) if (TryBench.Num() && TryBench[0] == UTF8_TO_TCHAR(nrh::GunNames[K])) Gun = K;
		for (int32 K = 0; K < nrh::SlotCount; ++K) if (TryBench.Num() > 1 && (TryBench[1] == UTF8_TO_TCHAR(nrh::SlotNames[K]) || (K == nrh::SlotGrip && TryBench[1] == TEXT("stock")))) Slot = K;
		int32 Kind = 1;
		double Hold = -1.;
		for (int32 K = 2; K < TryBench.Num(); ++K) if (TryBench[K].Contains(TEXT("."))) Hold = FCString::Atod(*TryBench[K]) * nrh::Bench::Long; else Kind = FMath::Clamp(FCString::Atoi(*TryBench[K]), 0, 2);
		Q.bOn = Gun >= 0 && (Slot < 0 || nrh::Made(Gun, Slot, Kind)); // a gun without pieces to buy keeps its own: only the close view
		if (Q.bOn)
		{
			if (Slot >= 0 && nrh::Worn(Gun, Slot) == Kind) nrh::Fitted[Gun][Slot] = Kind ? 0 : 1; // so that there is something to change
			Start(Gun, Slot, Kind);
			Q.Hold = Hold;
		}
	}
#endif
	if (!Q.bOn && Q.In <= 0.) { if (BenchMeshes.Num()) Clear(); if (BenchIdle->IsVisible() != bNear) BenchIdle->SetVisibility(bNear); if (bNear) BenchIdle->SetWorldTransform(InView(nrh::Pose{{.04, .022, -.02}, nrh::Quat::About({0, 1, 0}, .16) * nrh::Bench::Lying()}) * Mat); nrh::Card_ = {}; return false; }
	BenchIdle->SetVisibility(false);

	const double Dt = M.WorldDt;
	Q.Clock += Dt;
	Q.bOdd = !Q.bOdd; // a lamp that has moved, even by a hair, has all its shadows drawn anew. Otherwise Unreal keeps bits of the shadow of a piece that is gone
	BenchLamp->SetWorldLocation(Mat.TransformPosition(InView(nrh::V3(.20, .50, -.10))) + FVector(0, 0, Q.bOdd ? .02 : 0.));
	if (Q.Hold >= 0.) Q.T = Q.Hold; else if (Q.bOn && !bDesk && Q.In > .75) Q.T += Dt;
	const APlayerController* Keys = Parts && Parts->Player ? Cast<APlayerController>(Parts->Player) : nullptr;
	const bool bKey = Keys && (Keys->IsInputKeyDown(EKeys::E) || Keys->IsInputKeyDown(EKeys::LeftMouseButton) || Keys->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left)), bPress = bKey && !Q.bKey; // one press is one step, however long it is held
	Q.bKey = bKey;
	if (Q.bOn && !bDesk && Q.Hold < 0. && bPress)
	{
		if (Q.Slot >= 0 && Q.T < nrh::Bench::On) Q.T = nrh::Bench::On; else Q.bOn = false;
	}
	if (!bDesk && FVector2D::DistSquared(Q.From, FVector2D(M.S.X, M.S.Y)) > .09) Q.bOn = false; // he walks away
	if (Q.Slot >= 0 && Q.T >= nrh::Bench::On) nrh::Fitted[Q.Gun][Q.Slot] = Q.Kind;
	if (!Q.bOn && nrh::bTryFit && nrh::TryGun < 0 && Q.Slot >= 0) nrh::TryGun = Q.Gun; // and sees it on the gun in his hands
	Q.In = FMath::Clamp(Q.In + (Q.bOn ? Dt : -Dt) / .55, 0., 1.);
	const double In = FMath::SmoothStep(0., 1., Q.In);
	Q.Aside = FMath::FInterpTo(Q.Aside, bDesk && Q.Slot < 0 ? 1. : 0., Dt, 6.);

	// the eye goes down to the mat
	const nrt::Sight& E = M.View.Eye;
	const double Off = nrh::OneHanded(Q.Gun) ? FMath::Clamp(.345 + .95 * Q.B.Wide, .44, .62) : FMath::Clamp(.76 * Q.B.Wide / .98, .76, .92); // a small gun from closer by, a rifle with a long barrel from further away
	const nrh::Pose Over{{Off * .46 * Q.Aside, Off * (.80 + .22 * Q.Aside), Off * (.66 + .18 * Q.Aside)}, nrh::Quat::About({1, 0, 0}, -.90)};
	const FTransform Down = InView(Over) * Mat, Up(NRPlace::Turned(E.Pitch, E.Yaw, E.Roll), NRPlace::At(E.X, E.Y, E.Z));
	FTransform Now;
	Now.Blend(Up, Down, float(In));
	int32 PX = 0, PY = 0;
	if (Parts && Parts->Player) Parts->Player->GetViewportSize(PX, PY);
	const float Across = float(FMath::Lerp(double(nrt::Across(E.Up, PY > 0 ? double(PX) / double(PY) : 16. / 9.)), 66., In));
	if (Camera) { Camera->SetWorldLocationAndRotation(Now.GetLocation(), Now.GetRotation()); Camera->SetFieldOfView(Across); Camera->SetFirstPersonFieldOfView(Across); Camera->SetFirstPersonScale(1.f); }
	Eye->SetWorldLocationAndRotation(Now.GetLocation(), Now.GetRotation());

	// the pieces
	for (int32 K = 0; K < BenchMeshes.Num(); ++K)
	{
		const FNRBenchWork::FBit& B = Q.Bits[K];
		const nrh::Piece Is = nrh::PieceOf(nrh::Views[B.View], Q.Gun);
		const bool bThere = B.Set >= 0 ? B.Set == Q.Slot || (nrh::Worn(Q.Gun, B.Set) != Q.Kind && nrh::Made(Q.Gun, B.Set, Q.Kind) && !(Q.B.bBig && B.Set == nrh::SlotGrip && Q.Slot >= 0)) : Is.Slot < 0 || Is.Kind == (Is.Slot == Q.Slot ? Q.Was : nrh::Worn(Q.Gun, Is.Slot));
		if (BenchMeshes[K]->IsVisible() != bThere) BenchMeshes[K]->SetVisibility(bThere);
		bool bMoving = false;
		for (int32 O = 0; O < int32(std::size(nrh::Views)) && B.Set < 0 && Q.Slot >= 0; ++O) if (const nrh::Piece P = nrh::PieceOf(nrh::Views[O], Q.Gun); P.Slot == Q.Slot && !P.Kind) bMoving |= Under(B.View, O);
		nrh::Pose At = B.Set >= 0 ? (B.Set == Q.Slot ? Q.B.New(B.Set, Q.T) : Q.B.Loose[B.Set]) : bMoving ? Q.B.Old(Q.Slot, Q.T) : Q.B.Gun;
		if (Is.bFront) At = At * nrh::Pose{{0, 0, -nrh::Reaches[Q.Gun][Q.Slot == nrh::SlotBarrel ? (B.Set == nrh::SlotBarrel ? Q.Kind : Q.Was) : nrh::Worn(Q.Gun, nrh::SlotBarrel)]}, {}};
		const FTransform Own = InView(Rest(B.View));
		BenchMeshes[K]->SetWorldTransform(Own * InView(At) * Mat);
	}

	// the hands
	for (int32 K = 0; K < ViewMeshes.Num(); ++K) if (W->ViewSeen[size_t(K)]) { ViewMeshes[K]->SetVisibility(false); W->ViewSeen[size_t(K)] = false; }
	if (W->bMask) { Mask->SetVisibility(false); W->bMask = false; }
	W->bGun = false;
	nrh::Pose At[2];
	nrh::Curl C[2];
	Q.B.Hands(Q.Slot, Q.T, Q.Clock, At, C);
	const nrh::Pose Seen = Over.Back();
	for (nrh::Pose& P : At) { P = Seen * P; P.P.Y -= .30 * (1. - In); }
	const double Bent[2][2] = {{C[0].Fingers, C[0].Thumb}, {C[1].Fingers, C[1].Thumb}};
	Q.A.Lay(At, Bent);
	if (W->bArms) { PutArms({Q.A, nrh::Pose{}}); if (!Arms->IsVisible()) Arms->SetVisibility(true); }
	if (!Shine->IsVisible()) Shine->SetVisibility(true);

	// the paper card beside the new piece
	nrh::Card_.On = float(In);
	nrh::Card_.Slot = FMath::Max(Q.Slot, 0);
	nrh::Card_.Gun = FMath::Max(Q.Gun, 0);
	nrh::Card_.Kind = Q.Kind;
	nrh::Card_.A = Q.Slot >= 0 && Q.Kind ? float(FMath::Clamp((In - .6) / .4, 0., 1.)) : 0.f;
	nrh::Card_.bDone = Q.T >= nrh::Bench::On;
	nrh::Card_.bOpen = Q.bOn;
	nrh::Card_.Work = Q.Slot;
	nrh::Card_.T = Q.T;
	if (Q.Slot >= 0 && Parts && Parts->Player && PX > 0)
	{
		const nrh::V3 P = Q.B.Middle(Q.B.Loose[Q.Slot], Q.B.News[Q.Slot]);
		const FVector L = Down.InverseTransformPosition(Mat.TransformPosition(InView(P)));
		const double Wide = FMath::Tan(FMath::DegreesToRadians(33.));
		nrh::Card_.X = float(.5 + .5 * L.Y / L.X / Wide);
		nrh::Card_.Y = float(.5 - .5 * L.Z / L.X / Wide * PX / PY);
	}
	return true;
}
