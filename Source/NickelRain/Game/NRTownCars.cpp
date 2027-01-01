// Every car, driven or parked, its lamps and smoke, the own car from inside, and the sawhorses of a roadblock.
#include "Game/NRTownWork.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Trial/NRTrialStreet.h"

namespace
{
	const TCHAR* const PaneSlot = TEXT("M_VhGlass");
	/** The car of the crew that waits for him, while he sits in it. */
	bool Waits(const nrg::Moment& M, const nrg::CarPic& C) { return M.View.Mode == nrg::EEye::Seat && C.bJob && C.Model == nr::EAuto::Getaway && std::hypot(C.X - M.S.CarX, C.Y - M.S.CarY) < 1.f; }
	constexpr int32 HeadLamps = 5, TailLamps = 3, BeaconLamps = 2;
	const TCHAR* const LampSlots[] = {TEXT("M_VhBeam"), TEXT("M_VhLens"), TEXT("M_VhPark"), TEXT("M_VhTail"), TEXT("M_VhBeacon")};
	const TCHAR* const LampLooks[] = {TEXT("MI_Twn_VhBeam"), TEXT("MI_Twn_VhLens"), TEXT("MI_Twn_VhPark"), TEXT("MI_Twn_VhTail"), TEXT("MI_Twn_VhBeacon")};
	/** A place on a car: metres ahead, to the right, and up from the ground under it. */
	nrw::V3 On(const nrg::CarPic& C, float Ahead, float Right, float Up)
	{
		const nr::Pt F = nr::Ahead(C.Yaw);
		return {C.X + F.X * Ahead + F.Y * Right, C.Y + F.Y * Ahead - F.X * Right, (C.Front + C.Back) * .5f + Up};
	}
}

static int32 TryParts = 0; // until the rules know what he has bought (phase 4, step 2)
#if !UE_BUILD_SHIPPING
static FAutoConsoleCommand SetParts(TEXT("nr.CarParts"), TEXT("bought parts on his own car: 1 tyres, 2 boot, 4 plates, 8 engine, added up"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryParts = A.IsEmpty() ? 0 : FMath::Clamp(FCString::Atoi(*A[0]), 0, 15); }));
#endif

void ANRTown::BeginCars()
{
	for (const TCHAR* Name : LampLooks)
	{
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/NickelRain/Town/%s.%s"), Name, Name));
		if (!M) UE_LOG(LogNRTown, Warning, TEXT("NR_GAME material missing: Town/%s"), Name);
		CarLamps.Add(M);
	}
	PaneRain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/NickelRain/Town/M_TwnPaneRain.M_TwnPaneRain"));
	if (!PaneRain) UE_LOG(LogNRTown, Warning, TEXT("NR_GAME material missing: Town/M_TwnPaneRain"));
	for (const nrt::CarParts& P : nrt::Models)
		for (const char* Name : {P.Body, P.Whole, P.FrontWheel, P.BackWheel})
			if (Name && *Name && (Name != P.Whole || !*P.Body)) Mesh(UTF8_TO_TCHAR(Name), TEXT("Models")); // the whole one is only needed where there is no body without wheels
	for (int32 K = 0; K < HeadLamps; ++K)
	{
		USpotLightComponent* L = NewObject<USpotLightComponent>(this);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(160.f); // as in the small test
		L->SetLightColor(FLinearColor(1.f, .82f, .58f));
		L->SetAttenuationRadius(3500.f);
		L->SetInnerConeAngle(12.f);
		L->SetOuterConeAngle(34.f);
		L->SetCastShadows(false);
		L->SetVisibility(false);
		L->SetupAttachment(RootComponent);
		L->RegisterComponent();
		Heads.Add(L);
	}
	for (int32 K = 0; K < TailLamps; ++K) Tails.Add(Bulb(FLinearColor(1.f, .03f, .02f), 1.5f, 450.f));
	for (int32 K = 0; K < BeaconLamps; ++K) Beacons.Add(Bulb(FLinearColor(1.f, .05f, .03f), 30.f, 1800.f));
	Dash = Bulb(FLinearColor(1.f, .66f, .36f), .5f, 140.f);
	Wheel = Piece(TEXT("SM_SteeringWheel"), TEXT("Town"), false);
	Wheel->SetVisibility(false);
	W->bHandsWheel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/NickelRain/Hands/SM_H_item_wheel_body.SM_H_item_wheel_body"), nullptr, LOAD_NoWarn | LOAD_Quiet) != nullptr;
	Horses = Many(TEXT("SM_Horse"), 0, true);
	Broken = Many(TEXT("SM_Horse_Broken"), 0, true);
	Smoke = Many(TEXT("SM_Puff"), 2);
	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/NickelRain/Town/M_TwnSmoke.M_TwnSmoke"))) Smoke->SetMaterial(0, M);
	TArray<FTransform> L;
	L.Init(NRTownTo::None(), nrw::Smoke::Many);
	Smoke->AddInstances(L, false, true);
	Smoke->SetVisibility(false);
}

/** The parts of the lift (Art/home_work.py) on the car he drives: 1 tyres, 2 boot, 4 plates, 8 engine. Everything but the tyres leans with the body. */
void ANRTown::FitCar(ANRTrialCar* A, int32 Bits)
{
	if (A && FCStringAnsi::Strcmp(nrt::Models[FMath::Clamp(A->Model, 0, int32(UE_ARRAY_COUNT(nrt::Models)) - 1)].Body, "SM_Sedan_Body") != 0) Bits = 0; // they are made for this body
	if (!Bits) A = nullptr;
	ANRTrialCar* const Was = W->Fitted.Get();
	if (A == Was && Bits == W->FitShown) return;
	if (Bits && FitPieces.IsEmpty())
		for (const TCHAR* Name : {TEXT("SM_Part_Boot"), TEXT("SM_Part_Plates"), TEXT("SM_Part_Pipes")}) FitPieces.Add(Piece(Name, TEXT("Town")));
	const auto Tyres = [this](ANRTrialCar& C, bool bRough)
	{
		const nrt::CarParts& P = nrt::Models[FMath::Clamp(C.Model, 0, int32(UE_ARRAY_COUNT(nrt::Models)) - 1)];
		UStaticMesh* const Rough = bRough ? Mesh(TEXT("SM_Part_Wheel"), TEXT("Town")) : nullptr;
		for (int32 K = 0; K < 4; ++K)
		{
			UStaticMesh* const M = Rough ? Rough : Mesh(UTF8_TO_TCHAR((K < 2 ? P.FrontWheel : P.BackWheel)), TEXT("Models"));
			C.Wheels[K]->SetStaticMesh(M);
			C.Wheels[K]->SetRelativeScale3D(FVector(Rough ? .965 : 1.)); // as high as the old ones: the rules know one height of the hub
		}
	};
	if (Was && Was != A) Tyres(*Was, false);
	W->Fitted = A;
	W->FitShown = Bits;
	for (int32 K = 0; K < FitPieces.Num(); ++K)
	{
		if (!FitPieces[K]) continue;
		FitPieces[K]->SetVisibility(A && (Bits >> (K + 1) & 1) != 0);
		if (!A || FitPieces[K]->GetAttachParent() == ToRawPtr(A->Springs)) continue;
		FitPieces[K]->AttachToComponent(ToRawPtr(A->Springs), FAttachmentTransformRules::KeepRelativeTransform);
		FitPieces[K]->SetRelativeLocationAndRotation(FVector(0., 0., -nrt::LeanAt * 100.), FRotator::ZeroRotator);
	}
	if (A) Tyres(*A, (Bits & 1) != 0);
}

void ANRTown::Dress(ANRTrialCar& A, int32 Model)
{
	if (W->Fitted.Get() == &A) FitCar(nullptr, 0);
	const nrt::CarParts& P = nrt::Models[FMath::Clamp(Model, 0, int32(UE_ARRAY_COUNT(nrt::Models)) - 1)];
	UStaticMesh* Body = Mesh(UTF8_TO_TCHAR(P.Body), TEXT("Models"));
	const bool bWhole = !Body;
	if (bWhole) Body = Mesh(UTF8_TO_TCHAR(P.Whole), TEXT("Models"));
	UStaticMesh* Box = Body ? nullptr : LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	A.Shell->EmptyOverrideMaterials();
	if (W->Inside.Get() == &A) W->Inside.Reset();
	A.Dress(P, Body, bWhole ? nullptr : Mesh(UTF8_TO_TCHAR(P.FrontWheel), TEXT("Models")), bWhole ? nullptr : Mesh(UTF8_TO_TCHAR(P.BackWheel), TEXT("Models")), Box);
	A.Model = Model;
	for (int32 K = 0; Body && K < CarLamps.Num(); ++K)
	{
		const int32 Slot = A.Shell->GetMaterialIndex(FName(LampSlots[K]));
		if (Slot != INDEX_NONE && CarLamps[K]) A.Shell->SetMaterial(Slot, CarLamps[K]);
	}
}

/** From the seat the panes themselves are not seen, only the rain that runs down them. */
void ANRTown::ShowPanes(ANRTrialCar* Inside)
{
	ANRTrialCar* const Was = W->Inside.Get();
	if (Inside != Was)
	{
		const auto Set = [](ANRTrialCar* A, UMaterialInterface* M)
		{
			const int32 Slot = A ? A->Shell->GetMaterialIndex(FName(PaneSlot)) : int32(INDEX_NONE);
			if (Slot != INDEX_NONE) A->Shell->SetMaterial(Slot, M); // none: the material of the model again
		};
		Set(Was, nullptr);
		if (PaneRain) Set(Inside, ToRawPtr(PaneRain));
		W->Inside = Inside;
	}
	if (Inside) Inside->Shell->SetCustomPrimitiveDataFloat(3, FMath::Max(W->RainMuch, 0.f));
}

void ANRTown::ShowCars(const nrg::Moment& M)
{
	const nrt::Sight& E = M.View.Eye;
	const int32 Quality = FMath::Clamp(M.Opt.Quality, 0, 2);
	const float Seen = Quality == 0 ? 80.f : Quality == 1 ? 120.f : 160.f;
	const size_t Most = Quality == 0 || M.Game.bRelief ? 14 : Quality == 1 ? 24 : 40;
	std::vector<nrw::Close> Near;
	for (int32 K = 0; K < int32(M.S.Cars.size()); ++K)
	{
		const nrg::CarPic& C = M.S.Cars[size_t(K)];
		const float D = C.Has(nrg::CarMine) ? -1.f : float(std::hypot(C.X - E.X, C.Y - E.Y));
		if (C.Id && D < Seen) Near.push_back({D, K});
	}
	nrw::Nearest(Near, Most);
	// a car keeps its body as long as it is seen, so that nothing is dressed anew while driving
	TArray<int32> Wants;
	Wants.Init(-1, Cars.Num());
	std::vector<nrw::Close> Homeless;
	for (const nrw::Close& Q : Near)
	{
		const nrg::CarPic& C = M.S.Cars[size_t(Q.I)];
		const int32 K = Cars.IndexOfByPredicate([&](const TObjectPtr<ANRTrialCar>& A) { return A && A->Id == C.Id && A->Model == int32(C.Model); });
		if (K != INDEX_NONE) Wants[K] = Q.I; else Homeless.push_back(Q);
	}
	for (const nrw::Close& Q : Homeless)
	{
		const int32 Model = int32(M.S.Cars[size_t(Q.I)].Model);
		int32 K = INDEX_NONE;
		for (int32 I = 0; I < Cars.Num(); ++I)
			if (Wants[I] < 0 && Cars[I] && (K == INDEX_NONE || Cars[I]->Model == Model)) K = I; // best one that already looks like it
		if (K == INDEX_NONE)
		{
			FActorSpawnParameters P;
			P.Owner = this;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			K = Cars.Add(GetWorld()->SpawnActor<ANRTrialCar>(ANRTrialCar::StaticClass(), FTransform::Identity, P));
			Wants.Add(-1);
			if (!Cars[K]) continue;
		}
		if (Cars[K]->Model != Model) Dress(*Cars[K], Model);
		Wants[K] = Q.I;
	}
	const nrg::CarPic* Mine = nullptr;
	ANRTrialCar* Inside = nullptr;
	ANRTrialCar* Own = nullptr;
	for (int32 K = 0; K < Cars.Num(); ++K)
	{
		ANRTrialCar* A = Cars[K];
		if (!A) continue;
		const int32 I = Wants[K], Id = I < 0 ? 0 : M.S.Cars[size_t(I)].Id;
		if ((Id == 0) != (A->Id == 0) || M.View.bSwitch) A->SetActorHiddenInGame(Id == 0);
		A->Id = Id;
		if (!Id) continue;
		const nrg::CarPic& C = M.S.Cars[size_t(I)];
		A->Show(nrg::ShowOf(C));
		const bool bDead = C.Has(nrg::CarDead), bLit = C.Lit(M.Game.Day.Lamps); // no headlamps by day
		A->Shell->SetCustomPrimitiveDataFloat(0, bLit ? 1.f : 0.f);
		A->Shell->SetCustomPrimitiveDataFloat(1, bDead ? 0.f : (bLit ? .35f : 0.f) + FMath::Clamp(C.Braking, 0.f, 1.f));
		A->Shell->SetCustomPrimitiveDataFloat(2, C.Has(nrg::CarSiren) && !bDead ? nrw::Beacon(W->Time, C.Id, M.Opt.bFlash) : 0.f);
		if (M.View.bCabin && (C.Has(nrg::CarMine) || Waits(M, C))) Inside = A;
		if (C.Has(nrg::CarMine)) W->OwnId = Id;
		if (Id == W->OwnId) Own = A;
		if (!C.Has(nrg::CarMine) || C.Model == nr::EAuto::Truck) continue;
		Mine = &C;
		USceneComponent* const On_ = ToRawPtr(A->Springs);
		if (Wheel->GetAttachParent() != On_) Wheel->AttachToComponent(On_, FAttachmentTransformRules::KeepRelativeTransform);
		// the rim leans towards the driver and turns seven times as far as the wheels on the road
		Wheel->SetRelativeLocationAndRotation(FVector(31.5, -36., 102.5 - nrt::LeanAt * 100.), FRotator(-34.8, 0., 0.).Quaternion() * NRTownTo::Turned('X', -C.Steer * 7.f));
	}
	FitCar(Own, TryParts);
	ShowPanes(Inside);
	Wheel->SetVisibility(Mine && (!M.View.bCabin || !W->bHandsWheel));
}

/** Two cones and red lamps for the few nearest cars. The glow of the glass itself is in the material of every car. */
void ANRTown::ShowCarLamps(const nrg::Moment& M)
{
	const nrt::Sight& E = M.View.Eye;
	std::vector<nrw::Close> Lit, Stops, Red;
	for (int32 K = 0; K < int32(M.S.Cars.size()); ++K)
	{
		const nrg::CarPic& C = M.S.Cars[size_t(K)];
		if (!C.Id || C.Tip != 0.f || C.Has(nrg::CarDead)) continue;
		const float D = C.Has(nrg::CarMine) ? -1.f : float(std::hypot(C.X - E.X, C.Y - E.Y));
		const bool bLit = C.Lit(M.Game.Day.Lamps);
		if (bLit && D < 70.f) Lit.push_back({D, K});
		if ((bLit || C.Braking > .1f) && D < 30.f) Stops.push_back({D, K});
		if (C.Has(nrg::CarSiren) && D < 60.f) Red.push_back({D, K});
	}
	nrw::Nearest(Lit, size_t(M.Opt.Quality <= 0 ? 2 : HeadLamps));
	nrw::Nearest(Stops, size_t(TailLamps));
	nrw::Nearest(Red, size_t(BeaconLamps));
	for (int32 K = 0; K < Heads.Num(); ++K)
	{
		const bool bOn = size_t(K) < Lit.size();
		Heads[K]->SetVisibility(bOn);
		if (!bOn) continue;
		const nrg::CarPic& C = M.S.Cars[size_t(Lit[size_t(K)].I)];
		Heads[K]->SetWorldLocationAndRotation(NRTownTo::At(On(C, C.Model == nr::EAuto::Truck ? 3.f : 2.75f, 0.f, .78f)), NRPlace::Turned(C.Pitch - .07f, C.Yaw, 0.f));
	}
	for (int32 K = 0; K < Tails.Num(); ++K)
	{
		const bool bOn = size_t(K) < Stops.size();
		Tails[K]->SetVisibility(bOn);
		if (!bOn) continue;
		const nrg::CarPic& C = M.S.Cars[size_t(Stops[size_t(K)].I)];
		Tails[K]->SetWorldLocation(NRTownTo::At(On(C, -2.95f, 0.f, .7f)));
		Tails[K]->SetIntensity((C.Lit(M.Game.Day.Lamps) ? 1.5f : 0.f) + 5.f * FMath::Clamp(C.Braking, 0.f, 1.f));
	}
	for (int32 K = 0; K < Beacons.Num(); ++K)
	{
		const bool bOn = size_t(K) < Red.size();
		Beacons[K]->SetVisibility(bOn);
		if (!bOn) continue;
		const nrg::CarPic& C = M.S.Cars[size_t(Red[size_t(K)].I)];
		Beacons[K]->SetWorldLocation(NRTownTo::At(On(C, .1f, 0.f, 2.05f)));
		Beacons[K]->SetIntensity(30.f * nrw::BeaconLight(W->Time, C.Id, M.Opt.bFlash));
	}
	const nrg::CarPic* Mine = M.S.Car();
	for (const nrg::CarPic& C : M.S.Cars)
		if (Waits(M, C)) Mine = &C; // the front seat of the car that waits
	Dash->SetVisibility(M.View.bCabin && Mine);
	if (M.View.bCabin && Mine) Dash->SetWorldLocation(NRTownTo::At(On(*Mine, .12f, -.12f, 1.30f)));
}

void ANRTown::ShowSmoke(const nrg::Moment& M)
{
	const nrt::Sight& E = M.View.Eye;
	for (const nrg::CarPic& C : M.S.Cars)
	{
		if (!C.Id || !(C.Has(nrg::CarSmokes) || C.Has(nrg::CarDead)) || std::hypot(C.X - E.X, C.Y - E.Y) > 60.f) continue;
		float& Wait = W->SmokeWait.FindOrAdd(C.Id);
		if ((Wait -= M.WorldDt) > 0.f) continue;
		Wait = (C.Health < .12f ? .06f : .10f) * (M.Opt.Quality <= 0 ? 2.f : 1.f);
		W->Smoke.Add(On(C, 2.f, .6f * (nrw::Dice(W->Smoke.Count, 5) - .5f), 1.f), C.Health < .12f);
	}
	W->Smoke.Step(M.WorldDt);
	bool bAny = false;
	TArray<FTransform> L;
	const FVector Eye = NRPlace::At(E.X, E.Y, E.Z);
	for (int32 K = 0; K < nrw::Smoke::Many; ++K)
	{
		const nrw::SmokeOut& Q = W->Smoke.All[K];
		const float Much = nrw::Smoke::Much(Q);
		if (Q.Age >= nrw::Smoke::Life) { L.Add(NRTownTo::None()); continue; }
		bAny = true;
		const FVector P = NRTownTo::At(Q.P);
		L.Add(FTransform((Eye - P).Rotation().Quaternion(), P, FVector(nrw::Smoke::Size(Q))));
		Smoke->SetCustomDataValue(K, 0, Much, false);
		Smoke->SetCustomDataValue(K, 1, Q.Tone, false);
	}
	if (bAny) Smoke->BatchUpdateInstancesTransforms(0, L, true, true, true);
	if (bAny != Smoke->IsVisible()) Smoke->SetVisibility(bAny);
}

void ANRTown::ShowHorses(const nrg::Moment& M)
{
	for (const bool bBroken : {false, true})
	{
		UInstancedStaticMeshComponent* C = bBroken ? Broken : Horses;
		TArray<FTransform> L;
		for (const nrg::Horse& H : M.S.Horses)
			if (H.bBroken == bBroken) L.Add(FTransform(FRotator(0., nrt::SpinToUnreal(H.Yaw), 0.), NRPlace::At(H.X, H.Y, M.World.Ground(H.X, H.Y)), FVector::OneVector)); // a horse lies along x at the angle 0: it is no direction to look
		if (C->GetInstanceCount() != L.Num())
		{
			C->ClearInstances();
			if (L.Num()) C->AddInstances(L, false, true);
		}
		else if (L.Num()) C->BatchUpdateInstancesTransforms(0, L, true, true, true);
	}
}
