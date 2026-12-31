// The pawnshop: doors, safe, lever, what is taken, glass that breaks, the steel shutter.
#include "Game/NRTownWork.h"
#include "Game/NRFx.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

void ANRTown::BeginShop()
{
	// bolts, dial and handle ride on the door of the safe; glass hangs in its door. All stand shut in the map, so they are hung on as they are
	for (int32 K = 0; K < MoverMeshes.Num(); ++K)
	{
		if (!W->Movers[K].On.IsEmpty())
			for (int32 I = 0; I < MoverMeshes.Num(); ++I)
				if (W->Movers[I].Move.Id == TCHAR_TO_UTF8(*W->Movers[K].On)) MoverMeshes[K]->AttachToComponent(MoverMeshes[I], FAttachmentTransformRules::KeepWorldTransform);
	}
	for (int32 K = 0; K < PaneMeshes.Num(); ++K)
		for (int32 I = 0; I < MoverMeshes.Num(); ++I)
			if (W->Movers[I].Move.Id == TCHAR_TO_UTF8(*W->Panes[K].On)) PaneMeshes[K]->AttachToComponent(MoverMeshes[I], FAttachmentTransformRules::KeepWorldTransform);
	for (int32 K = 0; K < MoverMeshes.Num(); ++K) W->Movers[K].Rest = MoverMeshes[K]->GetRelativeTransform();
	for (const char* Name : nrw::Leaves)
	{
		bool bHere = false;
		for (const FNRTownWork::FMover& Q : W->Movers) bHere |= Q.Move.Id == Name;
		if (!bHere && MoverMeshes.Num()) UE_LOG(LogNRTown, Warning, TEXT("NR_GAME door missing in the map: %s"), UTF8_TO_TCHAR(Name));
	}
}

void ANRTown::ShowShop(const nrg::Moment& M, bool bAtOnce)
{
	for (int32 K = 0; K < MoverMeshes.Num(); ++K)
	{
		FNRTownWork::FMover& Q = W->Movers[K];
		UStaticMeshComponent* C = MoverMeshes[K];
		if (Q.Move.Kind == nrw::EMove::Loot)
		{
			const bool bGone = nrw::Taken(Q.Move, M.S);
			if (bGone != Q.bGone || bAtOnce) C->SetVisibility(!bGone);
			Q.bGone = bGone;
			continue;
		}
		nrw::Swing(Q.Move, M.S, M.WorldDt, bAtOnce);
		if (Q.Move.Now == Q.Shown) continue;
		Q.Shown = Q.Move.Now;
		const FVector Way = Q.Move.Axis == 'X' ? FVector(1, 0, 0) : Q.Move.Axis == 'Y' ? FVector(0, -1, 0) : FVector(0, 0, 1);
		if (Q.Move.Kind == nrw::EMove::Slide) C->SetRelativeLocation(Q.Rest.GetLocation() + Q.Rest.GetRotation().RotateVector(Way * double(Q.Move.Now * 100.f)));
		else C->SetRelativeRotation(Q.Rest.GetRotation() * NRTownTo::Turned(Q.Move.Axis, Q.Move.Now));
	}
}

void ANRTown::Break(int32 K, const FVector& At, const FVector& Way)
{
	FNRTownWork::FPane& P = W->Panes[K];
	if (P.bBroken) return;
	P.bBroken = true;
	PaneMeshes[K]->SetVisibility(false);
	const nrw::Glass& G = P.Sheet;
	const FVector Mid = PaneMeshes[K]->GetComponentTransform().TransformPosition(FVector(G.Lo.X + G.Hi.X, G.Lo.Y + G.Hi.Y, G.Lo.Z + G.Hi.Z) * 50.0);
	if (Parts && Parts->Fx) Parts->Fx->Burst(TEXT("Glass"), Mid, Way.IsNearlyZero() ? FVector(0, 0, 1) : Way, FMath::Clamp((G.Hi.X - G.Lo.X + G.Hi.Y - G.Lo.Y) * (G.Hi.Z - G.Lo.Z + .1f) * 2.f, .3f, 2.f));
}

/** Only a picture: the rules know no holes, so a pane that is gone stops nothing and hides nobody more or less. */
void ANRTown::ShowGlass(const nrg::Moment& M)
{
	if (PaneMeshes.IsEmpty()) return;
	const auto Within = [&](int32 K, const FVector& P) { const FVector L = PaneMeshes[K]->GetComponentTransform().InverseTransformPosition(P) * .01; return nrw::V3{float(L.X), float(L.Y), float(L.Z)}; };
	for (const nrg::Event& E : M.Events)
	{
		const FVector A = NRPlace::At(E.X, E.Y, E.Z), B = NRPlace::At(E.ToX, E.ToY, E.ToZ);
		if (E.Is(nr::EJobCue::Shot))
		{
			for (int32 K = 0; K < PaneMeshes.Num(); ++K)
				if (!W->Panes[K].bBroken && nrw::Crossed(W->Panes[K].Sheet, Within(K, A), Within(K, B))) Break(K, A, (B - A).GetSafeNormal());
		}
		else if (E.Is(nr::EJobCue::GlassSmash))
		{
			const FVector At = NRPlace::At(E.X, E.Y, E.Z != 0.f ? E.Z : 1.f);
			for (int32 K = 0; K < PaneMeshes.Num(); ++K)
				if (!W->Panes[K].bBroken && nrw::Off(W->Panes[K].Sheet, Within(K, At)) < 1.f) Break(K, At, FVector(0, 0, 1));
		}
		else if (E.Is(nr::EJobCue::FrontSmashed))
			for (int32 K = 0; K < PaneMeshes.Num(); ++K)
				if (W->Panes[K].On.StartsWith(TEXT("street_door"))) Break(K, NRPlace::At(2.2f, -.05f, 1.3f), FVector(0, -1, .3).GetSafeNormal()); // into the shop
	}
	// a glass case that was broken open, also when the blow itself was not seen
	for (int32 I = 0; I < 2; ++I)
		if (M.S.Shelf[I] >= 1.f)
			for (int32 K = 0; K < PaneMeshes.Num(); ++K)
				if (W->Panes[K].On == FString::Printf(TEXT("counter_%d"), I)) Break(K, FVector::ZeroVector, FVector(0, 0, 1));
}

/** The card behind the glass of the left leaf: "Open" to the street while Moreau's is open, else "Closed". It hangs on the leaf and moves with it. */
void ANRTown::ShowCard(const nrg::Moment& M, bool bAtOnce)
{
	if (!Card)
	{
		for (int32 K = 0; K < MoverMeshes.Num() && !Card; ++K)
			if (W->Movers[K].Move.Id == "street_door_l")
			{
				Card = Piece(TEXT("SM_Shop_Card"), TEXT("Town"), false);
				Card->AttachToComponent(MoverMeshes[K], FAttachmentTransformRules::KeepRelativeTransform);
			}
		if (!Card) return;
		bAtOnce = true;
	}
	const float To = M.Game.Day.Open > 0.f ? 0.f : 1.f;
	if (W->CardAt == To && !bAtOnce) return;
	W->CardAt = bAtOnce ? To : FMath::FInterpConstantTo(W->CardAt, To, M.WorldDt, 1.1f);
	const float K = W->CardAt * W->CardAt * (3.f - 2.f * W->CardAt);
	Card->SetRelativeLocationAndRotation(FVector(33., -1.6, 172.), FRotator(0., K * 180., 0.));
}

/** The shop hangs up a steel shutter when it has learned that somebody comes through the front. */
void ANRTown::ShowShutter(const nrg::Moment& M, bool bAtOnce)
{
	if (!W->bShutter)
	{
		if (Slats) { Slats->SetVisibility(false); ShutterFoot->SetVisibility(false); ShutterFrame->SetVisibility(false); }
		return;
	}
	using nrw::Shutter;
	if (!Slats)
	{
		Slats = Many(TEXT("SM_Shutter_Slat"), 0, true);
		ShutterFoot = Piece(TEXT("SM_Shutter_Foot"), TEXT("Town"));
		ShutterFrame = Piece(TEXT("SM_Shutter_Frame"), TEXT("Town"));
		TArray<FTransform> L;
		L.Init(NRTownTo::None(), Shutter::Slats);
		Slats->AddInstances(L, false, true);
		ShutterFrame->SetWorldLocation(NRPlace::At(Shutter::X, Shutter::Y, 0.f));
		bAtOnce = true;
	}
	const float Was = W->Shutter.Up;
	W->Shutter.Step(M.S.Shutter > 0.f || (M.Game.Screen == nrg::EScreen::Roam && M.Game.Day.Open > 0.f), bAtOnce ? 99.f : M.WorldDt);
	if (!bAtOnce && Was == W->Shutter.Up) return;
	TArray<FTransform> L;
	for (int32 K = 0; K < Shutter::Slats; ++K)
	{
		const float Z = W->Shutter.Slat(K);
		L.Add(Z < Shutter::Box ? FTransform(FQuat::Identity, NRPlace::At(Shutter::X, Shutter::Y, Z), FVector::OneVector) : NRTownTo::None());
	}
	Slats->BatchUpdateInstancesTransforms(0, L, true, true, true);
	ShutterFoot->SetWorldLocation(NRPlace::At(Shutter::X, Shutter::Y, W->Shutter.Foot()));
	Slats->SetVisibility(true);
	ShutterFoot->SetVisibility(true);
	ShutterFrame->SetVisibility(true);
}
