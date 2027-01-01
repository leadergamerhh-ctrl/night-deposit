// The mirror in the car. Seen from the seat it shows what is behind him: a second, small and plain look at the street, a few times a second.
// The model of the car has only a bright plate there; this glass hangs a hair in front of it.
#include "Game/NRHands.h"
#include "Game/NRHandsSums.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float MirrorEvery = 1.f / 15.f; // seconds
	constexpr float MirrorFar = 9000.f;       // centimetres
	constexpr int32 MirrorX = 320, MirrorY = 92;

	/** A point of the model of the car, x ahead, y to the left, z up, metres, in Unreal's world. The same sums as for the steering wheel (BodyOf). */
	FVector OnCar(const nrg::CarPic& C, double X, double Y, double Z)
	{
		const bool bTip = C.Tip != 0.f;
		const double Low = bTip ? nrt::TipAt : nrt::LeanAt, Base = bTip ? (C.Front + C.Back) * .5 + nrt::TipLift(C.Tip) : C.Heave + nrt::LeanAt;
		const nrh::V3 P = nrh::Quat::Turned(C.Pitch, C.Yaw, -(double(C.Roll) + C.Tip)) * nrh::V3{-Y, Z - Low, -X};
		return NRPlace::At(float(C.X + P.X), float(C.Y - P.Z), float(Base + P.Y));
	}
}

void ANRHands::HangMirror()
{
	UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/NickelRain/Hands/M_Hands_Mirror.M_Hands_Mirror"));
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (!Look || !Plane) return; // then the bright plate stays
	const auto Hang = [this](UStaticMesh* Mesh_, UMaterialInterface* Look_)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh_);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetReceivesDecals(false);
		C->SetVisibility(false);
		C->SetupAttachment(RootComponent);
		C->RegisterComponent();
		C->SetMaterial(0, Look_);
		return C;
	};
	GlassLook = UMaterialInstanceDynamic::Create(Look, this);
	Glass = Hang(Plane, GlassLook);
	DoorLook = UMaterialInstanceDynamic::Create(Look, this);
	DoorLook->SetScalarParameterValue(TEXT("Side"), 1.f);
	DoorGlass = Hang(Plane, DoorLook);
	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
		if (UMaterialInterface* Dark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/NickelRain/Hands/M_FX_Cord.M_FX_Cord"))) Needle = Hang(Cube, Dark);
}

void ANRHands::ShowMirror(const nrg::Moment& M)
{
	if (!Glass) return;
	const nrg::CarPic* C = M.View.bCabin ? M.S.Car() : nullptr;
	if ((C != nullptr) != Glass->IsVisible()) Glass->SetVisibility(C != nullptr);
	const bool bTruck = C && C->Model == nr::EAuto::Truck;
	DoorGlass->SetVisibility(C && !bTruck);
	if (Needle) Needle->SetVisibility(C != nullptr);
	if (!C) { MirrorIn = 0.f; return; }
	if (Needle)
	{ // the middle of the dial and its scale: fittings in Art/kit/vehicles.py. 80 miles an hour is the last mark, as on the screen
		const double Mph = FMath::Clamp(FMath::Abs(double(C->Speed)) * 2.237, 0., 80.), Turn = FMath::DegreesToRadians(130. - 260. * Mph / 80.), DX = bTruck ? .6335 : .5635, DY = bTruck ? .4232 : .36, DZ = bTruck ? 1.237 : .975, Long = .062;
		const auto On = [&](double D) { return OnCar(*C, DX, DY + FMath::Sin(Turn) * D * Long, DZ + FMath::Cos(Turn) * D * Long); };
		const FVector Tail = On(-.22), Tip = On(.78), Out = (OnCar(*C, DX - 1, DY, DZ) - OnCar(*C, DX, DY, DZ)).GetSafeNormal();
		Needle->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Tip - Tail, Out).ToQuat(), (Tail + Tip) * .5, FVector(FVector::Dist(Tail, Tip) * .01, .0028, .0012)));
	}
	// its window is higher and wider (fittings in Art/kit/vehicles.py)
	const double X = bTruck ? .498 : .4435, Y = bTruck ? .022 : 0., Z = bTruck ? 1.7745 : 1.4475, Wide = bTruck ? .2251 : .201, High = .057;
	const FVector Mid = OnCar(*C, X, Y, Z), Ahead = (OnCar(*C, X + 1, Y, Z) - Mid).GetSafeNormal(), Right = (OnCar(*C, X, Y - 1, Z) - Mid).GetSafeNormal(), Down = (OnCar(*C, X, Y, Z - 1) - Mid).GetSafeNormal();
	Glass->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(Right, Down).ToQuat(), Mid, FVector(Wide, High, 1.)));
	if (!bTruck)
	{
		const FVector At = OnCar(*C, .5045, .8989, 1.185), To = (OnCar(*C, .5045 - .18, .8989 - 1, 1.185) - At).GetSafeNormal();
		DoorGlass->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(To, Down).ToQuat(), At, FVector(.1, .1, 1.)));
	}
	for (UMaterialInstanceDynamic* L : {ToRawPtr(GlassLook), ToRawPtr(DoorLook)})
	{
		L->SetScalarParameterValue(TEXT("Cabin"), FMath::Lerp(.012f, .05f, FMath::Clamp(M.Game.Day.Sun, 0.f, 1.f)));
		L->SetScalarParameterValue(TEXT("Gain"), FMath::Lerp(2.6f, 1.5f, FMath::Clamp(M.Game.Day.Sun, 0.f, 1.f)));
	}
	const bool bLive = M.Opt.Quality > 0; // the lowest quality keeps a dark glass: a second look costs time
	GlassLook->SetScalarParameterValue(TEXT("Live"), bLive ? 1.f : 0.f);
	DoorLook->SetScalarParameterValue(TEXT("Live"), bLive ? 1.f : 0.f);
	if (!bLive) return;
	if (!Back)
	{
		Behind = NewObject<UTextureRenderTarget2D>(this);
		Behind->RenderTargetFormat = RTF_RGBA16f;
		Behind->ClearColor = FLinearColor::Black;
		Behind->InitAutoFormat(MirrorX, MirrorY);
		Behind->UpdateResourceImmediate(true);
		GlassLook->SetTextureParameterValue(TEXT("Shot"), ToRawPtr(Behind));
		DoorLook->SetTextureParameterValue(TEXT("Shot"), ToRawPtr(Behind));
		Back = NewObject<USceneCaptureComponent2D>(this);
		Back->bCaptureEveryFrame = false;
		Back->bCaptureOnMovement = false;
		Back->bAlwaysPersistRenderingState = true;
		Back->CaptureSource = SCS_SceneColorHDR; // light as it is: the glass stands in the same picture and is exposed with it
		Back->TextureTarget = Behind;
		Back->FOVAngle = 46.f;
		Back->MaxViewDistanceOverride = MirrorFar;
		Back->LODDistanceFactor = 3.f;
		Back->RegisterComponent();
		FEngineShowFlags& F = Back->ShowFlags; // after RegisterComponent, which sets all of them back
		F.SetDynamicShadows(false); F.SetAmbientOcclusion(false); F.SetDistanceFieldAO(false); F.SetLumenGlobalIllumination(false); F.SetLumenReflections(false); F.SetScreenSpaceReflections(false);
		F.SetSkyLighting(false); /* nothing keeps the light of the sky from the wet road here, and it would look like snow */ F.SetContactShadows(false); F.SetVolumetricFog(false); F.SetMotionBlur(false); F.SetBloom(false); F.SetAntiAliasing(false); F.SetTemporalAA(false); F.SetDecals(false); F.SetParticles(false); F.SetEyeAdaptation(false);
	}
	MirrorIn -= M.Dt;
	if (MirrorIn > 0.f) return;
	MirrorIn = MirrorEvery;
	// from behind the back window, so that seats and roof do not stand in the way
	const double From = bTruck ? -3.3 : -1.75, Up = bTruck ? 1.9 : 1.42;
	Back->SetWorldLocationAndRotation(OnCar(*C, From, 0, Up), FRotationMatrix::MakeFromXZ(-Ahead, -Down).ToQuat());
	Back->CaptureScene();
}
