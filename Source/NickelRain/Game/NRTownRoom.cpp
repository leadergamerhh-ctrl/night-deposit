// The plain test room: exactly the boxes the rules have, everything measured. Web/src/room.js.
#include "Game/NRTownWork.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr float Tones[] = {.42f, .32f, .40f, .33f}; // wall, block, slope, floor
	/** A box of the rules as a copy of Unreal's cube, which is a metre wide with its middle in its middle. */
	FTransform Box(float X, float Y, float Degrees, float HX, float HY, float Z0, float Z1) { return FTransform(FRotator(0., -Degrees, 0.), NRPlace::At(X, Y, (Z0 + Z1) * .5f), FVector(2. * HX, 2. * HY, Z1 - Z0)); }
}

void ANRTown::BeginRoom()
{
	W->bRoomMade = true;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/NickelRain/Town/M_TwnMeasure.M_TwnMeasure"));
	if (!Look) UE_LOG(LogNRTown, Warning, TEXT("NR_GAME material missing: Town/M_TwnMeasure"));
	TArray<FTransform> Rows[4];
	for (const nr::district::BoxDef& B : nr::graymap::Boxes)
	{
		if (B.Kind != 5) { Rows[B.Kind == 0 ? 0 : 1].Add(Box(B.X, B.Y, B.Yaw, B.HX, B.HY, B.Z0, B.Z1)); continue; }
		// a slope: a plate on top and steps of a tenth of a metre below it, so that it is solid to look at
		constexpr float Thick = .14f;
		const nrw::Slope R = nrw::Ramp(B.HX, B.Z0, B.Z1, Thick);
		const FQuat Turn = FRotator(0., -B.Yaw, 0.).Quaternion();
		const FVector Mid = NRPlace::At(B.X, B.Y, 0.f);
		Rows[2].Add(FTransform(Turn * FRotator(R.Pitch * nrw::Deg, 0., 0.).Quaternion(), Mid + Turn.RotateVector(FVector(R.Mid.X, 0., R.Mid.Z) * 100.), FVector(R.Long, 2. * B.HY, Thick)));
		const int32 N = FMath::CeilToInt((B.Z1 - B.Z0) / .1f);
		for (int32 K = 1; K < N; ++K)
		{
			const float High = (B.Z1 - B.Z0) * float(K) / float(N), At = -B.HX + 2.f * B.HX * (float(K) + .5f) / float(N);
			Rows[2].Add(FTransform(Turn, Mid + Turn.RotateVector(FVector(At * 100., 0., (B.Z0 + High * .5f - .01f) * 100.)), FVector(2. * B.HX / N, 2. * B.HY - .02, High)));
		}
	}
	Rows[3].Add(Box(71.f, 41.f, 0.f, 41.3f, 19.3f, -.1f, 0.f));
	const auto Solid = [&](const TArray<FTransform>& L, float Tone, float Wet)
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Cube);
		if (Look) C->SetMaterial(0, Look);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(RootComponent);
		C->RegisterComponent();
		C->SetCustomPrimitiveDataFloat(0, Tone);
		C->SetCustomPrimitiveDataFloat(1, Wet);
		C->AddInstances(L, false, true);
		RoomParts.Add(C);
	};
	for (int32 K = 0; K < 4; ++K) Solid(Rows[K], Tones[K], 0.f);
	const float (&P)[4] = nr::graymap::WetPatch;
	Solid({Box((P[0] + P[2]) * .5f, (P[1] + P[3]) * .5f, 0.f, (P[2] - P[0]) * .5f, (P[3] - P[1]) * .5f, -.05f, .003f)}, .16f, 1.f);

	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultTextMaterialOpaque.DefaultTextMaterialOpaque"));
	const auto Word = [&](const nr::graymap::Mark& Q)
	{
		const bool bFlat = Q.Z < .05f;
		const nr::Pt F = nr::Heading(Q.Yaw);
		UTextRenderComponent* C = NewObject<UTextRenderComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		if (Paint) C->SetTextMaterial(Paint);
		C->SetText(FText::FromString(FString(UTF8_TO_TCHAR(Q.Text))));
		C->SetWorldSize(Q.Size * 100.f);
		C->SetHorizontalAlignment(EHTA_Center);
		C->SetVerticalAlignment(EVRTA_TextCenter);
		C->SetTextRenderColor(FColor(48, 48, 50));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(RootComponent);
		C->RegisterComponent();
		// words look back at the reader; on the floor they look up, with their feet towards him
		C->SetWorldLocationAndRotation(NRPlace::At(Q.X - (bFlat ? 0.f : F.X * .006f), Q.Y - (bFlat ? 0.f : F.Y * .006f), bFlat ? .008f : Q.Z), FRotator(bFlat ? 90. : 0., NRPlace::Facing(Q.Yaw).Yaw + 180., 0.));
		RoomParts.Add(C);
		return C;
	};
	for (const nr::graymap::Mark& Q : nr::graymap::Marks) Word(Q);
	RoomHits = Word({33.f, 25.44f, .82f, 0.f, .16f, "HITS 0"});
	for (const float X : nrw::RoomLampsX)
		for (const float Y : nrw::RoomLampsY)
		{
			UPointLightComponent* L = Bulb(FLinearColor(1.f, .985f, .955f), 60.f, 1900.f);
			L->SetWorldLocation(NRPlace::At(X, Y, 7.f));
			L->SetVisibility(true);
			RoomParts.Add(L);
		}
	for (size_t K = 0; K < UE_ARRAY_COUNT(nr::graymap::Cones); ++K)
	{
		UStaticMeshComponent* C = Piece(TEXT("SM_TestCone"), TEXT("Town"));
		RoomCones.Add(C);
		RoomParts.Add(C);
	}
	W->bRoomShown = true;
}

void ANRTown::ShowRoom(const nrg::Moment& M)
{
	if (!W->bRoomMade) return;
	if (M.Game.bGray != W->bRoomShown)
	{
		W->bRoomShown = M.Game.bGray;
		for (USceneComponent* C : RoomParts) C->SetVisibility(W->bRoomShown);
		for (UStaticMeshComponent* C : RoomTargets) C->SetVisibility(W->bRoomShown);
	}
	if (!W->bRoomShown) return;
	const nrg::CarPic* Car = M.S.Driving() ? M.S.Car() : nullptr;
	for (int32 K = 0; K < RoomCones.Num() && size_t(K) < W->Cones.size(); ++K)
	{
		nrw::Cone& C = W->Cones[size_t(K)];
		const bool bFirst = C.bMoves && C.Down <= 0.f;
		C.Step(M.WorldDt, Car);
		if (C.bMoves || bFirst) RoomCones[K]->SetWorldLocationAndRotation(NRPlace::At(C.X, C.Y, C.Lift()), NRTownTo::Turned('Y', C.Tip()));
	}
	int32 K = 0;
	for (const nrg::Thing& T : M.S.Things)
	{
		if (T.Kind != nr::EThing::Target) continue;
		if (K >= RoomTargets.Num()) RoomTargets.Add(Piece(TEXT("SM_TestTarget"), TEXT("Town")));
		if (size_t(K) >= W->Targets.size()) W->Targets.push_back({});
		nrw::Target& Q = W->Targets[size_t(K)];
		Q.Step(M.WorldDt, T.State);
		if (Q.bHit && RoomHits) RoomHits->SetText(FText::FromString(FString::Printf(TEXT("HITS %d"), ++W->Hits)));
		// a target falls away from the shooting line, that is to the north
		RoomTargets[K]->SetWorldLocationAndRotation(NRPlace::At(T.X, T.Y, T.Z), NRTownTo::Turned('X', -Q.Back()));
		++K;
	}
}
