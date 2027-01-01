#include "Game/NRTown.h"
#include "Game/NRTownWork.h"
#include "Game/NRTownGroup.h"
#include "Game/NRTownStores.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Trial/NRTrialStreet.h"

DEFINE_LOG_CATEGORY(LogNRTown);

namespace
{
	/** The rest of a tag that begins with Head, or an empty text. */
	FString TagAfter(const AActor& A, const TCHAR* Head)
	{
		const FString H(Head);
		for (const FName& Tag : A.Tags)
		{
			const FString T = Tag.ToString();
			if (T.StartsWith(H, ESearchCase::IgnoreCase)) return T.RightChop(H.Len());
		}
		return FString();
	}
	/** Number of a tag such as J12 or P3, or -1. A finished game may hand names out in small letters. */
	int32 TagNumber(const AActor& A, TCHAR Head)
	{
		for (const FName& Tag : A.Tags)
		{
			const FString T = Tag.ToString();
			if (T.Len() > 1 && FChar::ToUpper(T[0]) == Head && FChar::IsDigit(T[1])) return FCString::Atoi(*T.RightChop(1));
		}
		return -1;
	}
	/** Numbers typed into the console, as in the small test. The names belong to Trial/NRTrialStreet.cpp. */
	float Asked(const TCHAR* Name)
	{
		const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
		return V ? V->GetFloat() : nrt::NotAsked;
	}
}

ANRTown::ANRTown()
{
	PrimaryActorTick.bCanEverTick = false; // ANRPlayController calls Show
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

// ---------------------------------------------------------------- making things

UStaticMesh* ANRTown::Mesh(const FString& Name, const TCHAR* Folder)
{
	if (Name.IsEmpty()) return nullptr;
	const FName Key(*FString::Printf(TEXT("%s/%s"), Folder, *Name));
	if (const TObjectPtr<UStaticMesh>* Known = Meshes.Find(Key)) return ToRawPtr(*Known);
	UStaticMesh* M = NRPlace::Model(*Name, Folder); // tells the log once when it is missing
	Meshes.Add(Key, M);
	return M;
}

UStaticMeshComponent* ANRTown::Piece(const TCHAR* Name, const TCHAR* Folder, bool bShadow)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Mesh(Name, Folder));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(bShadow);
	C->SetupAttachment(RootComponent);
	C->RegisterComponent();
	return C;
}

UInstancedStaticMeshComponent* ANRTown::Many(const TCHAR* Name, int32 Numbers, bool bShadow)
{
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Mesh(Name, TEXT("Town")));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(bShadow);
	C->SetNumCustomDataFloats(Numbers);
	C->SetupAttachment(RootComponent);
	C->RegisterComponent();
	return C;
}

UPointLightComponent* ANRTown::Bulb(const FLinearColor& Colour, float Candela, float Radius)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetMobility(EComponentMobility::Movable);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Candela);
	L->SetLightColor(Colour);
	L->SetAttenuationRadius(Radius);
	L->SetCastShadows(false);
	L->SetVisibility(false);
	L->SetupAttachment(RootComponent);
	L->RegisterComponent();
	return L;
}

TArray<FString> ANRTown::Wanted()
{
	TArray<FString> L;
	for (const TCHAR* N : {TEXT("SM_RainColumn"), TEXT("SM_Splash"), TEXT("SM_Puff"), TEXT("SM_Horse"), TEXT("SM_Horse_Broken"), TEXT("SM_SteeringWheel"), TEXT("SM_TrainCar"), TEXT("SM_Shutter_Slat"), TEXT("SM_Shutter_Foot"), TEXT("SM_Shutter_Frame"), TEXT("SM_Shop_Card"), TEXT("SM_Perch"), TEXT("SM_Find_Watch"), TEXT("SM_Find_Phone"), TEXT("SM_Find_Letter"), TEXT("SM_Find_Chalk"), TEXT("SM_Find_Clock"), TEXT("SM_Find_ClockDoor"), TEXT("SM_Find_HandH"), TEXT("SM_Find_HandM"), TEXT("SM_Way_Ladder"), TEXT("SM_Way_GrateFrame"), TEXT("SM_Way_GrateLid"), TEXT("SM_TestCone"), TEXT("SM_TestTarget"),
		TEXT("MI_Twn_VhBeam"), TEXT("MI_Twn_VhLens"), TEXT("MI_Twn_VhPark"), TEXT("MI_Twn_VhTail"), TEXT("MI_Twn_VhBeacon"), TEXT("M_TwnSmoke"), TEXT("M_TwnPaneRain"), TEXT("M_TwnMeasure")}) L.Add(FString::Printf(TEXT("Town/%s"), N));
	for (const nrt::CarParts& P : nrt::Models)
		for (const char* N : {*P.Body ? P.Body : P.Whole, P.FrontWheel, P.BackWheel}) // the whole car is only for a map without the body
			if (N && *N) L.AddUnique(FString::Printf(TEXT("Models/%s"), UTF8_TO_TCHAR(N)));
	return L;
}

// ---------------------------------------------------------------- the part

void ANRTown::Begin(const FNRParts& All)
{
	FNRPart::Begin(All);
	W = MakeShared<FNRTownWork>();
	FindThings();
	BeginShop();
	BeginCars();
	BeginSky();
	Light();
	BeginDay();
	UE_LOG(LogNRTown, Display, TEXT("NR_GAME town: %d movers, %d panes, %d traffic lights, %d lamps, %d of the shop, %d at home, %d neon signs, %d roofs, %d signs"), MoverMeshes.Num(), PaneMeshes.Num(), Signals.Num(), StreetLights.Num(), ShopLights.Num(), HomeLights.Num(), NeonMeshes.Num(), int32(W->Dry.size()), SignMeshes.Num());
}

void ANRTown::NewJob(const nrg::Moment& M)
{
	if (!W) return;
	for (FNRTownWork::FPane& P : W->Panes) P.bBroken = false;
	for (UStaticMeshComponent* C : PaneMeshes) C->SetVisibility(true);
	W->Smoke.Clear();
	W->SmokeWait.Empty();
	W->Train = nrw::Train();
	W->RainMuch = -1.f;
	W->ShadowWait = 0.f;
	W->bShutter = false;
	if (const nr::Job* J = M.World.Rules()) W->bShutter = J->Setup.Counters.count(nr::ECounter::SteelShutter) > 0;
	for (FNRTownWork::FSignal& Q : W->Signals) Q.Shown = -1;
	ShowShop(M, true);
	ShowShutter(M, true);
	ShowCard(M, true);
	ShowNight(M, true);
	if (M.Game.bGray && !W->bRoomMade) BeginRoom();
	W->Cones.clear();
	for (const nr::district::XY& C : nr::graymap::Cones) { nrw::Cone Q; Q.X = C.X; Q.Y = C.Y; Q.bMoves = true; W->Cones.push_back(Q); }
	for (nrw::Target& Q : W->Targets) Q = nrw::Target();
	W->Hits = 0;
}

void NRPlayHimself(const UObject* In, const nrg::Moment& M); // NRTownPlayer.cpp, only for testers

void ANRTown::Show(const nrg::Moment& M)
{
	if (!W) return;
	NRPlayHimself(this, M);
	CellEye(M);
	W->Time += M.WorldDt;
	Light();
	ShowDay(M); // before the neon, which asks how far the signs are on
	ShowCars(M); // first, because rain asks where the own car is
	for (ANRTrialCar* A : Cars)
		if (A && A->Id) A->Shell->SetCustomPrimitiveDataFloat(4, float(1000 + (uint32(A->Model == int32(nr::EAuto::Getaway) ? 10599 : A->Id) * 2654435761u >> 8) % 9000u)); // the number on its plates, always the same for the same car. The crew's car gets a new Id when he drives off in it: it keeps its plates
	ShowCarLamps(M);
	ShowSmoke(M);
	ShowHorses(M);
	ShowStorm(M);
	ShowCurrent(M);
	ShowWays(M);
	ShowFinds(M);
	ShowHome(M);
	ShowDog(M);
	ShowCity(M);
	ShowChance(M);
	ShowRain(M);
	ShowSignals(M);
	ShowTrain(M);
	ShowSteam(M);
	ShowSigns(M);
	ShowShop(M, false);
	ShowShutter(M, false);
	ShowCard(M, false);
	ShowNight(M, false);
	ShowGlass(M);
	ChooseShadows(M);
	ShowRoom(M);
}

// ---------------------------------------------------------------- the map

void ANRTown::FindThings()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor& A = **It;
		if (const APostProcessVolume* Eye = Cast<APostProcessVolume>(&A))
		{
			if (A.ActorHasTag(TEXT("NREye"))) { W->MapLight.Stops = Eye->Settings.AutoExposureBias; W->bEye = true; }
			continue;
		}
		if (const ANRTownFacts* F = Cast<ANRTownFacts>(&A))
		{
			for (const FVector4& R : F->Dry) W->Dry.push_back({float(R.X), float(R.Y), float(R.Z), float(R.W)});
			for (const FVector& V : F->Steam) W->Vents.push_back({float(V.X), float(V.Y), float(V.Z)});
			W->Rails = {float(F->Rail.X), float(F->Rail.Y), float(F->Rail.Z), float(F->Rail.W), F->RailGap};
			continue;
		}
		if (!A.ActorHasTag(TEXT("NRGame"))) continue;
		UStaticMeshComponent* Mesh_ = A.FindComponentByClass<UStaticMeshComponent>();
		ULightComponent* Lamp = A.FindComponentByClass<ULightComponent>();
		if (A.ActorHasTag(TEXT("NRSky"))) Sky = A.FindComponentByClass<USkyLightComponent>();
		if (A.ActorHasTag(TEXT("NRMist"))) Mist = A.FindComponentByClass<UExponentialHeightFogComponent>();
		if (A.ActorHasTag(TEXT("NRNight"))) Night = Mesh_;
		if (A.ActorHasTag(TEXT("NRMoon"))) { Moon = Lamp; if (Lamp) W->MoonFull = Lamp->Intensity; }
		if (Lamp && A.ActorHasTag(TEXT("NRCityLight")))
		{
			const nrw::V3 P = NRTownTo::Back(A.GetActorLocation());
			const bool bStreet = A.ActorHasTag(TEXT("lamp"));
			if (bStreet || A.ActorHasTag(TEXT("neon")) || A.ActorHasTag(TEXT("sign"))) W->Lamps.push_back({P.X, P.Y, P.Z, bStreet ? 9.f : 5.f});
			if (bStreet) { StreetLights.Add(Lamp); W->Street.Add({P, false}); }
			if (A.ActorHasTag(TEXT("room")) && !A.ActorHasTag(TEXT("NRGrows")) && !A.ActorHasTag(TEXT("NRSafeLamp")) && nrg::State::InBox(nr::district::Home[0], P.X, P.Y)) { HomeLights.Add(Lamp); W->Home.Add({Lamp->Intensity, 1.f, P, false}); }
			if (A.ActorHasTag(TEXT("NRNeon"))) { NeonLights.Add(Lamp); W->NeonFull.Add(Lamp->Intensity); }
		}
		if (A.ActorHasTag(TEXT("NRPower")))
		{
			const int32 Circuit = FMath::Clamp(TagNumber(A, TEXT('C')), 0, 1);
			if (Lamp) { ShopLights.Add(Lamp); W->Shop.Add({Lamp->Intensity, Circuit, NRTownTo::Back(A.GetActorLocation()), false}); }
			else if (Mesh_ && A.ActorHasTag(TEXT("NRDust"))) { DustMeshes.Add(Mesh_); W->DustCircuit.Add(Circuit); }
			else if (Mesh_) { PowerMeshes.Add(Mesh_); W->PowerCircuit.Add(Circuit); }
		}
		if (FindHome(A)) continue;
		if (A.ActorHasTag(TEXT("NRStore")) && A.GetRootComponent())
		{
			StoreParts.Add(Lamp ? static_cast<USceneComponent*>(Lamp) : A.GetRootComponent());
			W->Stores.Add({TagNumber(A, TEXT('S')), A.ActorHasTag(TEXT("Open"))});
		}
		if (!Mesh_) continue;
		if (A.ActorHasTag(TEXT("NRNeon"))) NeonMeshes.Add(Mesh_);
		if (A.ActorHasTag(TEXT("NRSignal")))
		{
			if (const int32 J = TagNumber(A, TEXT('J')); J >= 0) { Signals.Add(Mesh_); W->Signals.Add({J, -1}); }
		}
		if (A.ActorHasTag(TEXT("NRSign")))
		{
			for (const TCHAR* Move : {TEXT("Bell"), TEXT("Wheel"), TEXT("Hour"), TEXT("Minute")})
				if (A.ActorHasTag(Move)) { SignMeshes.Add(Mesh_); W->Signs.Add({FName(Move), Mesh_->GetComponentTransform()}); }
		}
		if (A.ActorHasTag(TEXT("NRPane")))
		{
			FNRTownWork::FPane P;
			P.On = TagAfter(A, TEXT("On:"));
			if (P.On.IsEmpty()) P.On = TagAfter(A, TEXT("In:"));
			P.On.ToLowerInline();
			if (const UStaticMesh* M = Mesh_->GetStaticMesh())
			{
				const FBox B = M->GetBoundingBox();
				P.Sheet = {{float(B.Min.X) * .01f, float(B.Min.Y) * .01f, float(B.Min.Z) * .01f}, {float(B.Max.X) * .01f, float(B.Max.Y) * .01f, float(B.Max.Z) * .01f}};
			}
			PaneMeshes.Add(Mesh_);
			W->Panes.Add(P);
		}
		if (A.ActorHasTag(TEXT("NRMover")) && A.Tags.Num() > 2)
		{
			// the name stands right behind NRMover: nr_town.py writes it so
			const int32 K = A.Tags.IndexOfByKey(FName(TEXT("NRMover")));
			if (!A.Tags.IsValidIndex(K + 1)) continue;
			FNRTownWork::FMover Q;
			Q.Move.Id = TCHAR_TO_UTF8(*A.Tags[K + 1].ToString().ToLower()); // all names of the plan are lower case; Unreal keeps names without case
			const FString Axis = TagAfter(A, TEXT("A:")), Kind = TagAfter(A, TEXT("K:"));
			if (!Axis.IsEmpty()) Q.Move.Axis = char(FChar::ToUpper(Axis[0]));
			Q.Move.Open = FCString::Atof(*TagAfter(A, TEXT("O:")));
			Q.Move.Kind = Kind == TEXT("slide") ? nrw::EMove::Slide : Kind == TEXT("turn") ? nrw::EMove::Turn : Kind == TEXT("loot") ? nrw::EMove::Loot : nrw::EMove::Hinge;
			Q.On = TagAfter(A, TEXT("On:")).ToLower();
			MoverMeshes.Add(Mesh_);
			W->Movers.Add(Q);
		}
	}
	if (Sky) W->MapLight.Sky = Sky->Intensity;
	if (Mist) W->MistColour = Mist->FogInscatteringLuminance;
	W->NowLight = W->MapLight;
	if (!Sky || !Mist || !W->bEye) UE_LOG(LogNRTown, Warning, TEXT("NR_GAME town: sky %d, mist %d, exposure %d found in the map. Run nr_game.py again"), Sky ? 1 : 0, Mist ? 1 : 0, W->bEye ? 1 : 0);
}

/** The approved picture is that of simple lighting; full lighting gets its own plan. The same sums as in the small test. */
void ANRTown::Light()
{
	const auto Number = [](const TCHAR* Name) { const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name); return V ? V->GetInt() : -1; };
	const bool bFull = nrt::IsFull(Number(TEXT("sg.GlobalIlluminationQuality")), Number(TEXT("r.Lumen.DiffuseIndirect.Allow")));
	const nrt::LightPlan P = nrt::Chosen(bFull, W->MapLight, {Asked(TEXT("nr.Light.Exposure")), Asked(TEXT("nr.Light.Sky")), Asked(TEXT("nr.Light.Mist"))});
	const bool bNew = !(P == W->NowLight);
	if (bNew)
	{
		if (Sky && P.Sky != W->NowLight.Sky) Sky->SetIntensity(P.Sky);
		if (Mist && P.Mist != W->NowLight.Mist) Mist->SetFogInscatteringColor(FLinearColor(W->MistColour.R * P.Mist, W->MistColour.G * P.Mist, W->MistColour.B * P.Mist, W->MistColour.A));
		W->NowLight = P;
		W->DayShown = -1.f;
	}
	if (bNew || !W->bLightTold) UE_LOG(LogNRTown, Display, TEXT("NR_GAME light: %s, exposure %.2f, sky %.2f, mist %.2f of the map"), bFull ? TEXT("full") : TEXT("simple"), P.Stops, P.Sky, P.Mist);
	W->bLightTold = true;
	Open = P.Stops;
}

static constexpr float GloomCandela = 9.f;
/** Neon of the town and the two circuits of the shop. */
void ANRTown::ShowCurrent(const nrg::Moment& M)
{
	const float Neon = nrw::Current(W->Time, M.Opt.bFlash) * FMath::Max(0.f, W->SignsNow);
	if (Neon != W->Neon)
	{
		W->Neon = Neon;
		for (UPrimitiveComponent* C : NeonMeshes) C->SetCustomPrimitiveDataFloat(0, Neon);
		for (int32 K = 0; K < NeonLights.Num(); ++K) NeonLights[K]->SetIntensity(W->NeonFull[K] * Neon);
	}
	// outside a job a shut shop has only its night light: little in front, the lamp of the watchman behind. A job begins behind a black picture, so nobody sees it change there
	const bool bNight = M.Game.Screen == nrg::EScreen::Roam && !M.Game.bGray && M.Game.Day.Open <= 0.f;
	const float To[2] = {M.S.Power * (bNight ? .12f : 1.f), M.S.PowerBack * (bNight ? .45f : 1.f)}, Rate = FMath::Min(1.f, M.WorldDt * 14.f);
	bool bNew = false;
	for (int32 K = 0; K < 2; ++K)
	{
		float V = W->Power[K] + (To[K] - W->Power[K]) * Rate;
		if (FMath::Abs(To[K] - V) < .002f) V = To[K];
		bNew |= V != W->Power[K];
		W->Power[K] = V;
	}
	if (!bNew) return;
	for (int32 K = 0; K < PowerMeshes.Num(); ++K) PowerMeshes[K]->SetCustomPrimitiveDataFloat(0, W->Power[W->PowerCircuit[K]]);
	for (int32 K = 0; K < ShopLights.Num(); ++K) ShopLights[K]->SetIntensity(W->Shop[K].Full * W->Power[W->Shop[K].Circuit]);
	for (int32 K = 0; K < 2; ++K) // what comes in from the street when the lamps are out in a job: dark, but he finds the door
	{
		const float Want = bNight || M.Game.bGray ? 0.f : GloomCandela * FMath::Square(1.f - W->Power[K]);
		if (Want > 0.f && Gloom.Num() == 0)
		{
			Gloom = {Bulb(FLinearColor(.46f, .62f, 1.f), 0.f, 620.f), Bulb(FLinearColor(.46f, .62f, 1.f), 0.f, 560.f)};
			Gloom[0]->SetWorldLocation(NRPlace::At(.3f, 3.2f, 2.5f)); Gloom[1]->SetWorldLocation(NRPlace::At(-.2f, 8.7f, 2.4f));
			for (UPointLightComponent* L : Gloom) L->SetSpecularScale(.15f);
		}
		if (Gloom.Num() > K) { Gloom[K]->SetIntensity(Want); Gloom[K]->SetVisibility(Want > .01f); }
	}
	for (int32 K = 0; K < DustMeshes.Num(); ++K)
	{
		const float V = W->Power[W->DustCircuit[K]];
		DustMeshes[K]->SetVisibility(V > .02f);
		DustMeshes[K]->SetCustomPrimitiveDataFloat(0, V);
	}
}

void ANRTown::ShowSignals(const nrg::Moment& M)
{
	for (int32 K = 0; K < Signals.Num(); ++K)
	{
		FNRTownWork::FSignal& Q = W->Signals[K];
		const int32 NS = M.World.Lamp(Q.Junction, true), EW = M.World.Lamp(Q.Junction, false), Now = NS * 3 + EW;
		if (Q.Shown == Now) continue;
		Q.Shown = Now;
		// 0 red, 1 amber, 2 green. The posts have two lenses for each direction: amber is both together
		Signals[K]->SetCustomPrimitiveDataFloat(0, NS < 2 ? 1.f : 0.f);
		Signals[K]->SetCustomPrimitiveDataFloat(1, NS > 0 ? 1.f : 0.f);
		Signals[K]->SetCustomPrimitiveDataFloat(2, EW < 2 ? 1.f : 0.f);
		Signals[K]->SetCustomPrimitiveDataFloat(3, EW > 0 ? 1.f : 0.f);
	}
}

/** In the garage of Bell and Son the lamp at the place he stands at comes up, as in Web/src/hideout.js. */
void ANRTown::ShowHome(const nrg::Moment& M)
{
	const int32 Was = W->HomeShown;
	GrowHome(M);
	const bool bMore = Was != W->HomeShown;
	const nr::World* T = M.World.Town();
	const bool bFoot = !M.Game.bGray && !M.S.Driving() && (M.Game.Screen == nrg::EScreen::Roam || M.Game.Screen == nrg::EScreen::Job);
	const nr::World::Place* P = T && bFoot ? nrg::HomeNear(*T, M.S.X, M.S.Y, M.S.Yaw) : nullptr;
	for (int32 K = 0; K < HomeLights.Num(); ++K)
	{
		FNRTownWork::FHomeLight& L = W->Home[K];
		const float V = nrw::HomeLamp(L.On, P ? std::hypot(L.At.X - P->At.X - P->Face.X, L.At.Y - P->At.Y - P->Face.Y) : 99.f, M.WorldDt);
		if (V == L.On && !bMore) continue;
		L.On = V;
		HomeLights[K]->SetIntensity(L.Full * V * nrt::HomeLight[W->HomeShown - 1]);
	}
}

/** Shadows cost the most of all lamps, so only the nearest have them: two in the street and two in the shop at the middle quality, or two at home.
 * In the street and the shop those are the ones nearest to the eye. At home they are always the same ones, nearest to the middle of the garage: there one sees the floor under all lamps at once, and a change would show. */
void ANRTown::ChooseShadows(const nrg::Moment& M)
{
	W->ShadowWait -= FMath::Max(M.Dt, .001f);
	const int32 Now = M.Game.bRelief ? 0 : M.Opt.Quality;
	if (W->ShadowWait > 0.f && W->ShadowQuality == Now) return;
	W->ShadowWait = .3f;
	W->ShadowQuality = Now;
	const size_t Most = Now <= 0 ? 1 : Now == 1 ? 2 : 4;
	const nrt::Sight& E = M.View.Eye;
	const auto Give = [&](auto& Rows, TArray<TObjectPtr<ULightComponent>>& L, float Reach, float X, float Y)
	{
		std::vector<nrw::Close> Near;
		for (int32 K = 0; K < Rows.Num(); ++K)
		{
			const float D = float(std::hypot(Rows[K].At.X - X, Rows[K].At.Y - Y)) - (Rows[K].bShadow ? 1.f : 0.f); // the one that has them keeps them for a metre longer
			if (D < Reach) Near.push_back({D, K});
		}
		nrw::Nearest(Near, Most);
		for (int32 K = 0; K < Rows.Num(); ++K)
		{
			const bool bOn = std::any_of(Near.begin(), Near.end(), [K](const nrw::Close& C) { return C.I == K; });
			if (bOn == Rows[K].bShadow) continue;
			Rows[K].bShadow = bOn;
			L[K]->SetCastShadows(bOn);
		}
	};
	Give(W->Street, StreetLights, 30.f, E.X, E.Y);
	Give(W->Shop, ShopLights, 16.f, E.X, E.Y);
	const auto& H = nr::district::Home[0];
	const float MidX = (H[0] + H[2]) * .5f, MidY = (H[1] + H[3]) * .5f;
	Give(W->Home, HomeLights, std::hypot(MidX - E.X, MidY - E.Y) < 22.f ? 12.f : 0.f, MidX, MidY);
}
