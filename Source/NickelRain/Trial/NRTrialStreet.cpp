#include "Trial/NRTrialStreet.h"
#include "Trial/NRTrialLight.h"
#include "Trial/NRTrialMath.h"
#include "Trial/NRTrialRun.h"
#include "Trial/NRTrialView.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNRTrialStreet, Log, All);

namespace
{
	constexpr int32 HeadLamps = 5, TailLamps = 3;
	constexpr float CarsSeen = 18000.f, WheelsSeen = 7000.f, LampsSeen = 70.f; // the last one in metres
	FVector Vec(const nrt::Place& P) { return FVector(P.X, P.Y, P.Z); }

	// To try other light while playing, open the console and type for example: nr.Light.Sky 5. What looks right belongs into nr_street.py for simple lighting, into NRTrialLight.h for full
	TAutoConsoleVariable<float> AskedStops(TEXT("nr.Light.Exposure"), nrt::NotAsked, TEXT("Exposure of the street in stops, without the player's own brightness. -99: as planned"));
	TAutoConsoleVariable<float> AskedSky(TEXT("nr.Light.Sky"), nrt::NotAsked, TEXT("Light of the sky on the street. -99: as planned"));
	TAutoConsoleVariable<float> AskedMist(TEXT("nr.Light.Mist"), nrt::NotAsked, TEXT("Glow of the mist, times what the map has. -99: as planned"));
	int32 Number(IConsoleVariable* V) { return V ? V->GetInt() : -1; }
}

// ---------------------------------------------------------------- a car

ANRTrialCar::ANRTrialCar()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(Ground = CreateDefaultSubobject<USceneComponent>(TEXT("Ground")));
	Tilt = CreateDefaultSubobject<USceneComponent>(TEXT("Tilt"));
	Tilt->SetupAttachment(Ground);
	Frame = CreateDefaultSubobject<USceneComponent>(TEXT("Frame"));
	Frame->SetupAttachment(Tilt);
	Springs = CreateDefaultSubobject<USceneComponent>(TEXT("Springs"));
	Springs->SetupAttachment(Frame);
	Shell = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shell"));
	Shell->SetupAttachment(Springs);
	const TCHAR* const Names[] = {TEXT("WheelFrontLeft"), TEXT("WheelFrontRight"), TEXT("WheelBackLeft"), TEXT("WheelBackRight")};
	for (const TCHAR* Name : Names)
	{
		UStaticMeshComponent* W = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		W->SetupAttachment(Frame);
		Wheels.Add(W);
	}
	Ground->SetMobility(EComponentMobility::Movable);
	Tilt->SetMobility(EComponentMobility::Movable);
	Frame->SetMobility(EComponentMobility::Movable);
	Springs->SetMobility(EComponentMobility::Movable);
	Shell->SetMobility(EComponentMobility::Movable);
	Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (UStaticMeshComponent* W : Wheels)
	{
		W->SetMobility(EComponentMobility::Movable);
		W->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Tilt->SetRelativeLocation(FVector(0, 0, nrt::TipAt * 100.f));
	Frame->SetRelativeLocation(FVector(0, 0, -nrt::TipAt * 100.f));
}

void ANRTrialCar::Dress(const nrt::CarParts& P, UStaticMesh* Body, UStaticMesh* Front, UStaticMesh* Back, UStaticMesh* Box)
{
	Last.Reset();
	const float Down = -nrt::LeanAt * 100.f;
	Shell->SetStaticMesh(Body ? Body : Box);
	Shell->SetRelativeLocation(FVector(0, 0, Body ? Down : Down + 90.f));
	Shell->SetRelativeScale3D(Body ? FVector::OneVector : FVector(4.9, 1.9, 1.3)); // the cube of Unreal is one metre wide
	Shell->SetCullDistance(CarsSeen);
	for (int32 K = 0; K < 4; ++K)
	{
		const bool bFront = K < 2, bLeft = K % 2 == 0;
		Hub[K] = Vec(nrt::ToUnreal(bFront ? P.FrontX : P.BackX, (bLeft ? 1.f : -1.f) * (bFront ? P.FrontY : P.BackY), P.Hub));
		UStaticMesh* M = Body ? (bFront ? Front : Back) : nullptr;
		Wheels[K]->SetStaticMesh(M);
		Wheels[K]->SetVisibility(M != nullptr);
		Wheels[K]->SetCullDistance(WheelsSeen);
	}
}

void ANRTrialCar::Show(const nrt::CarShow& C)
{
	if (Last && Last->X == C.X && Last->Y == C.Y && Last->Yaw == C.Yaw && Last->Wheels == C.Wheels && Last->WheelsBack == C.WheelsBack && Last->Steer == C.Steer && Last->Roll == C.Roll
		&& Last->Pitch == C.Pitch && Last->Heave == C.Heave && Last->Front == C.Front && Last->Back == C.Back && Last->Tip == C.Tip) return; // most cars are parked
	if (!Last) Last = MakeShared<nrt::CarShow>();
	*Last = C;
	const bool bTip = C.Tip != 0.f;
	SetActorLocationAndRotation(Vec(nrt::ToUnreal(C.X, C.Y, 0.0)), FRotator(0.0, nrt::YawToUnreal(C.Yaw), 0.0));
	Tilt->SetRelativeLocationAndRotation(FVector(0, 0, (bTip ? (C.Front + C.Back) * .5f + nrt::TipLift(C.Tip) : nrt::TipAt) * 100.f), FRotator(0.0, 0.0, C.Tip * nrt::Degree));
	Springs->SetRelativeLocationAndRotation(FVector(0, 0, (nrt::LeanAt + (bTip ? 0.f : C.Heave)) * 100.f), FRotator(C.Pitch * nrt::Degree, 0.0, C.Roll * nrt::Degree));
	for (int32 K = 0; K < 4; ++K)
	{
		const bool bFront = K < 2, bLeft = K % 2 == 0;
		// rolling forward carries the front of a wheel down, so the pitch counts down. The left wheels are the right ones turned round
		const FQuat Turn = FRotator(0.0, bFront ? nrt::SpinToUnreal(C.Steer) : 0.0, 0.0).Quaternion() * FQuat(FVector(0, 1, 0), bFront ? C.Wheels : C.WheelsBack) * FRotator(0.0, bLeft ? 180.0 : 0.0, 0.0).Quaternion();
		Wheels[K]->SetRelativeLocationAndRotation(Hub[K] + FVector(0, 0, (bTip ? 0.f : bFront ? C.Front : C.Back) * 100.f), Turn);
	}
}

// ---------------------------------------------------------------- the street

ANRTrialStreet::ANRTrialStreet()
{
	PrimaryActorTick.bCanEverTick = false; // the controller calls Play, so that keys, rules and picture belong to the same moment
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
	for (int32 K = 0; K < HeadLamps; ++K)
	{
		USpotLightComponent* L = CreateDefaultSubobject<USpotLightComponent>(*FString::Printf(TEXT("Head%d"), K));
		L->SetupAttachment(RootComponent);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(160.f); // the street lamps have about 24
		L->SetLightColor(FLinearColor(1.f, .82f, .58f));
		L->SetAttenuationRadius(3500.f);
		L->SetInnerConeAngle(12.f);
		L->SetOuterConeAngle(34.f);
		L->SetCastShadows(K == 0); // only the player's own
		L->SetVisibility(false);
		Heads.Add(L);
	}
	for (int32 K = 0; K < TailLamps; ++K)
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Tail%d"), K));
		L->SetupAttachment(RootComponent);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(1.5f);
		L->SetLightColor(FLinearColor(1.f, .03f, .02f));
		L->SetAttenuationRadius(450.f);
		L->SetCastShadows(false);
		L->SetVisibility(false);
		Tails.Add(L);
	}
}

bool ANRTrialStreet::IsReady() const { return Run.IsValid() && Run->Ready(); }

UStaticMesh* ANRTrialStreet::Mesh(const char* Name)
{
	const FString N = UTF8_TO_TCHAR(Name);
	if (N.IsEmpty()) return nullptr;
	if (const TObjectPtr<UStaticMesh>* Known = Meshes.Find(FName(*N))) return *Known;
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/NickelRain/Models/%s.%s"), *N, *N), nullptr, LOAD_NoWarn | LOAD_Quiet);
	Meshes.Add(FName(*N), M);
	if (!M)
	{
		Missing.Add(N);
		UE_LOG(LogNRTrialStreet, Warning, TEXT("NR_TRIAL model missing: %s"), *N);
	}
	return M;
}

void ANRTrialStreet::Begin()
{
	nrt::TrialSetup S;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("NRStart"))) continue;
		const FVector P = It->GetActorLocation();
		const nrt::Place At = nrt::ToRules({P.X, P.Y, P.Z});
		S.At = nr::Pt{float(At.X), float(At.Y)};
		S.Yaw = float(nrt::YawToRules(It->GetActorRotation().Yaw));
		break;
	}
	if (!Run) Run = MakeShared<nrt::TrialRun>();
	Run->Begin(S);
	if (Signals.IsEmpty() && !Rain) FindThings();
	if (!MapLight) FindLight();
	for (FSignal& Q : Signals) Q.Shown = -1;
	ShowCars();
	ShowSignals();
	UE_LOG(LogNRTrialStreet, Display, TEXT("NR_TRIAL begins at %.2f %.2f, %d cars, %d traffic lights, rain %s, %d models missing"), S.At.X, S.At.Y, int32(Run->Latest().Cars.size()), Signals.Num(), Rain ? TEXT("yes") : TEXT("no"), Missing.Num());
}

void ANRTrialStreet::FindThings()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("NRRain"))) Rain = *It;
		if (!It->ActorHasTag(TEXT("NRSignal"))) continue;
		FSignal Q;
		Q.Mesh = It->FindComponentByClass<UStaticMeshComponent>();
		bool bKnown = false;
		for (const FName& Tag : It->Tags)
		{
			const FString T = Tag.ToString();
			if (T.Len() < 2 || T[0] != TEXT('J') || !FChar::IsDigit(T[1])) continue;
			Q.Junction = FCString::Atoi(*T.RightChop(1));
			bKnown = true;
		}
		if (bKnown && Q.Mesh.IsValid()) Signals.Add(Q);
	}
}

void ANRTrialStreet::FindLight()
{
	nrt::LightPlan Map{1.f, 0.f, 1.f};
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("NRSky"))) Sky = It->FindComponentByClass<USkyLightComponent>();
		if (It->ActorHasTag(TEXT("NRMist"))) Mist = It->FindComponentByClass<UExponentialHeightFogComponent>();
		if (!It->ActorHasTag(TEXT("NREye"))) continue;
		if (const APostProcessVolume* Eye = Cast<APostProcessVolume>(*It)) Map.Stops = Eye->Settings.AutoExposureBias;
		bEye = true;
	}
	if (Sky) Map.Sky = Sky->Intensity;
	if (Mist) MistColour = Mist->FogInscatteringLuminance;
	if (!Sky || !Mist || !bEye) UE_LOG(LogNRTrialStreet, Warning, TEXT("NR_TRIAL light: sky %d, mist %d, exposure %d found. A map from before the brightness setting? Run Tools/setup.ps1"), Sky ? 1 : 0, Mist ? 1 : 0, bEye ? 1 : 0);
	MapLight = MakeShared<nrt::LightPlan>(Map);
	NowLight = MakeShared<nrt::LightPlan>(Map);
}

const nrt::LightPlan* ANRTrialStreet::Light()
{
	if (!MapLight || !bEye) return nullptr;
	// looked up once: Unreal keeps them as long as it runs
	static IConsoleVariable* const Quality = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.GlobalIlluminationQuality"));
	static IConsoleVariable* const Lumen = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.DiffuseIndirect.Allow"));
	static IConsoleVariable* const Capture = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SkyLight.RealTimeReflectionCapture"));
	const bool bFull = nrt::IsFull(Number(Quality), Number(Lumen));
	const nrt::LightPlan P = nrt::Chosen(bFull, *MapLight, {AskedStops.GetValueOnGameThread(), AskedSky.GetValueOnGameThread(), AskedMist.GetValueOnGameThread()});
	const bool bNew = !(P == *NowLight);
	if (bNew)
	{
		if (Sky && P.Sky != NowLight->Sky) Sky->SetIntensity(P.Sky);
		if (Mist && P.Mist != NowLight->Mist) Mist->SetFogInscatteringColor(FLinearColor(MistColour.R * P.Mist, MistColour.G * P.Mist, MistColour.B * P.Mist, MistColour.A));
		*NowLight = P;
	}
	if (bNew || !bLightTold) UE_LOG(LogNRTrialStreet, Display, TEXT("NR_TRIAL light: %s (quality %d, Lumen %d, live picture of the sky %d), exposure %.2f, sky %.2f, mist %.2f of the map"), bFull ? TEXT("full") : TEXT("simple"), Number(Quality), Number(Lumen), Number(Capture), P.Stops, P.Sky, P.Mist);
	bLightTold = true;
	return NowLight.Get();
}

void ANRTrialStreet::Play(float Dt)
{
	if (!IsReady()) return;
	Run->Advance(Dt);
	ShowCars();
	ShowSignals();
}

void ANRTrialStreet::ShowCars()
{
	const std::vector<nrt::CarShow>& All = Run->Shown().Cars;
	while (Cars.Num() < int32(All.size()))
	{
		FActorSpawnParameters P;
		P.Owner = this;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cars.Add(GetWorld()->SpawnActor<ANRTrialCar>(ANRTrialCar::StaticClass(), FTransform::Identity, P));
	}
	for (int32 K = 0; K < Cars.Num(); ++K)
	{
		ANRTrialCar* A = Cars[K];
		if (!A) continue;
		const nrt::CarShow Empty;
		const nrt::CarShow& C = K < int32(All.size()) ? All[size_t(K)] : Empty;
		if (C.Id != A->Id) A->SetActorHiddenInGame(C.Id == 0);
		A->Id = C.Id;
		if (!C.Id) continue;
		if (C.Model != A->Model)
		{
			const nrt::CarParts& P = nrt::Models[FMath::Clamp(C.Model, 0, int32(UE_ARRAY_COUNT(nrt::Models)) - 1)];
			UStaticMesh* Body = Mesh(P.Body);
			const bool bWhole = !Body;
			if (bWhole) Body = Mesh(P.Whole);
			UStaticMesh* Box = Body ? nullptr : LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			A->Dress(P, Body, bWhole ? nullptr : Mesh(P.FrontWheel), bWhole ? nullptr : Mesh(P.BackWheel), Box);
			A->Model = C.Model;
		}
		A->Show(C);
	}
}

void ANRTrialStreet::ShowSignals()
{
	for (FSignal& Q : Signals)
	{
		const int32 NS = Run->Lamp(Q.Junction, true), EW = Run->Lamp(Q.Junction, false), Now = NS * 3 + EW;
		UStaticMeshComponent* M = Q.Mesh.Get();
		if (Q.Shown == Now || !M) continue;
		Q.Shown = Now;
		// 0 red, 1 amber, 2 green. The posts have two lenses for each direction: amber is both together
		M->SetCustomPrimitiveDataFloat(0, NS < 2 ? 1.f : 0.f);
		M->SetCustomPrimitiveDataFloat(1, NS > 0 ? 1.f : 0.f);
		M->SetCustomPrimitiveDataFloat(2, EW < 2 ? 1.f : 0.f);
		M->SetCustomPrimitiveDataFloat(3, EW > 0 ? 1.f : 0.f);
	}
}

void ANRTrialStreet::Follow(const FVector& Eye)
{
	if (!IsReady()) return;
	if (Rain) Rain->SetActorLocation(Eye);
	const nrt::Place At = nrt::ToRules({Eye.X, Eye.Y, Eye.Z});
	struct FNear { float Far; const nrt::CarShow* Car; };
	TArray<FNear, TInlineAllocator<32>> Near;
	for (const nrt::CarShow& C : Run->Shown().Cars)
	{
		if (!C.Id || !C.bLamps || C.Tip != 0.f) continue;
		const float D = C.bMine ? -1.f : FMath::Sqrt(FMath::Square(C.X - float(At.X)) + FMath::Square(C.Y - float(At.Y)));
		if (D < LampsSeen) Near.Add({D, &C});
	}
	Near.Sort([](const FNear& A, const FNear& B) { return A.Far < B.Far; });
	const bool bMine = Near.Num() && Near[0].Car->bMine;
	for (int32 K = 0; K < Heads.Num() + Tails.Num(); ++K)
	{
		const bool bHead = K < Heads.Num();
		ULightComponent* L = bHead ? static_cast<ULightComponent*>(Heads[K].Get()) : static_cast<ULightComponent*>(Tails[K - Heads.Num()].Get());
		int32 I = bHead ? K : K - Heads.Num();
		if (bHead && !bMine) --I; // the first one has shadows and is kept for the player
		const bool bOn = Near.IsValidIndex(I);
		L->SetVisibility(bOn);
		if (!bOn) continue;
		const nrt::CarShow& C = *Near[I].Car;
		const nr::Pt Nose = nr::Ahead(C.Yaw);
		const float Along = bHead ? (C.Model == int32(nr::EAuto::Truck) ? 3.f : 2.75f) : -2.95f;
		L->SetWorldLocationAndRotation(Vec(nrt::ToUnreal(C.X + Nose.X * Along, C.Y + Nose.Y * Along, C.Heave + (bHead ? .78f : .7f))), FRotator(-4.0 + C.Pitch * nrt::Degree, nrt::YawToUnreal(C.Yaw), 0.0));
		if (!bHead) L->SetIntensity(1.5f + 5.f * FMath::Clamp(C.Brake, 0.f, 1.f));
	}
}
