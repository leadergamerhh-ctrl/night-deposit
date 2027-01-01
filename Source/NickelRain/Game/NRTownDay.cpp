// The hour of the city: sky, sun, mist, street lamps and signs. The clock is a rule (Core/NRDay.h); here it is only shown. The numbers were tried and measured in Content/Python/nr_day_trial.py.
#include "Game/NRTownWork.h"
#include "Game/NRTownGroup.h"
#include "Game/NRTownStores.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"

constexpr double CafeDeep = -260.; // behind the window, over the stools
constexpr float CafeCandela = 30.f, CafeGlow = .45f;

void ANRTown::BeginDay()
{
	TMap<UMaterialInterface*, UMaterialInstanceDynamic*> MadeHere, MadeCafe; // one copy for all things that wear the same paint; the cafes have their own
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor& A = **It;
		const bool bRoom = A.ActorHasTag(TEXT("room")) || A.ActorHasTag(TEXT("NRPower")), bNeon = A.ActorHasTag(TEXT("NRNeon"));
		if (ULightComponent* L = A.FindComponentByClass<ULightComponent>(); L && A.ActorHasTag(TEXT("NRCityLight")) && !bRoom && !bNeon)
		{
			const FVector P = A.GetActorLocation();
			DuskLights.Add(L);
			W->Dusk.Add({L->Intensity, .06f + .88f * nrw::Dice(FMath::RoundToInt32(P.X * .13 + P.Y * .71), 5), A.ActorHasTag(TEXT("sign")), true}); // they do not all go out in the same moment
		}
		if (bRoom || !(A.IsA<ANRTownGroup>() || bNeon || A.ActorHasTag(TEXT("NRSign")))) continue;
		TInlineComponentArray<UMeshComponent*> Meshes_(&A);
		if (A.ActorHasTag(TEXT("NRSign"))) for (UMeshComponent* C : Meshes_) BoardMeshes.Add(C);
		for (UMeshComponent* C : Meshes_)
		{
			const UStaticMeshComponent* const Solid = Cast<UStaticMeshComponent>(C);
			const FString Model = Solid && Solid->GetStaticMesh() ? Solid->GetStaticMesh()->GetName() : FString();
			const bool bCafe = Model.StartsWith(TEXT("SM_House_Cafe")) && !Model.Contains(TEXT("Comet"));
			TMap<UMaterialInterface*, UMaterialInstanceDynamic*>& Made = bCafe ? MadeCafe : MadeHere;
			if (const UInstancedStaticMeshComponent* Many = bCafe ? Cast<UInstancedStaticMeshComponent>(C) : nullptr)
				for (int32 K = 0; K < Many->GetInstanceCount(); ++K)
					if (FTransform At; Many->GetInstanceTransform(K, At, true)) W->CafeRooms.AddUnique(At.TransformPosition(FVector(60., CafeDeep, 285.)));
			for (int32 K = 0; K < C->GetNumMaterials(); ++K)
			{
				UMaterialInterface* const Paint = C->GetMaterial(K);
				if (!Cast<UMaterialInstance>(Paint) || Paint->IsA<UMaterialInstanceDynamic>() || Paint->GetName().Contains(TEXT("Neon"))) continue; // neon goes by the signs and has a number of its own
				if (UMaterialInstanceDynamic** Had = Made.Find(Paint)) { if (*Had) C->SetMaterial(K, *Had); continue; }
				float Full = 0.f;
				UMaterialInstanceDynamic* New = nullptr;
				if (Paint->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Glow")), Full) && Full > .01f)
				{
					New = UMaterialInstanceDynamic::Create(Paint, this);
					if (Paint->GetName().Contains(TEXT("DayPane"))) { DayPanes.Add(New); New->SetScalarParameterValue(TEXT("Glow"), .01f); C->SetMaterial(K, New); Made.Add(Paint, New); continue; } // a window seen from inside: the day behind it
					Glows.Add(New);
					W->GlowFull.Add(Full);
					const FString Name = Paint->GetName();
					W->GlowDay.Add(bCafe && (Name.Contains(TEXT("Globe")) || Name.Contains(TEXT("ShadeGlow")) || Name.Contains(TEXT("Tube"))));
					C->SetMaterial(K, New);
				}
				Made.Add(Paint, New);
			}
		}
	}
	Sun = NewObject<UDirectionalLightComponent>(this);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetupAttachment(RootComponent);
	Sun->SetUsingAbsoluteRotation(true);
	Sun->ForwardShadingPriority = 1;
	Sun->LightSourceAngle = 2.5f;
	Sun->DynamicShadowDistanceMovableLight = 12000.f;
	Sun->bAtmosphereSunLight = false;
	Sun->SetIntensity(0.f);
	Sun->SetCastShadows(true);
	Sun->SetVisibility(false);
	Sun->RegisterComponent();
	if (Mist) W->MistNight = Mist->FogDensity;
	UE_LOG(LogNRTown, Display, TEXT("NR_GAME day: %d lamps that go out, %d glowing paints, sun ready"), DuskLights.Num(), Glows.Num());
}

constexpr float PaneMost = 1.05f, PaneCandela = 26.f;

void ANRTown::ShowDay(const nrg::Moment& M)
{
	const nr::DayShow& D = M.Game.Day;
	const auto Soft = [](float K) { K = FMath::Clamp(K, 0.f, 1.f); return K * K * (3.f - 2.f * K); };
	int32 Now = 0;
	for (int32 K = 0; K < nrt::StoreCount; ++K) Now |= nrt::StoreOpen(K, D.Hour) ? 1 << K : 0;
	if (W->Cafe.Ask(D.Hour, M.S.X, M.S.Y)) Now |= 1 << nrt::Comet;
	if (Now != W->StoresShown)
	{
		W->StoresShown = Now;
		for (int32 K = 0; K < StoreParts.Num(); ++K) StoreParts[K]->SetHiddenInGame(((Now >> W->Stores[K].Store) & 1) != (W->Stores[K].bWhenOpen ? 1 : 0), true); // not its visibility: dusk switches that for the lamps over a door
	}
	// signs: the rule switches them, here they take three seconds
	const float SignsWas = W->SignsNow;
	W->SignsNow = SignsWas < 0.f ? D.Signs : FMath::FInterpConstantTo(SignsWas, D.Signs, M.WorldDt, .33f);
	if (D.Lamps != W->LampsShown || W->SignsNow != SignsWas)
	{
		W->LampsShown = D.Lamps;
		for (int32 K = 0; K < DuskLights.Num(); ++K)
		{
			FNRTownWork::FDusk& Q = W->Dusk[K];
			const bool bOn = (Q.bSign ? W->SignsNow : D.Lamps) > Q.When;
			if (bOn == Q.bOn) continue;
			Q.bOn = bOn;
			DuskLights[K]->SetVisibility(bOn);
		}
		for (int32 K = 0; K < Glows.Num(); ++K) Glows[K]->SetScalarParameterValue(TEXT("Glow"), FMath::Lerp(W->GlowDay[K] ? CafeGlow * W->GlowFull[K] : FMath::Min(.012f * W->GlowFull[K], .01f), W->GlowFull[K], D.Lamps)); // bulbs shine sixty times as much as a window, so what is left by day may not be a share of it
	}
	if (W->CafeRooms.Num() > 1)
	{
		while (CafeLights.Num() < 2) CafeLights.Add(Bulb(FLinearColor(1.f, .72f, .42f), 0.f, 620.f));
		const bool bLit = D.Lamps < .98f;
		int32 Near[2] = {INDEX_NONE, INDEX_NONE};
		if (bLit)
		{
			const FVector Me = NRPlace::At(M.S.X, M.S.Y, 1.6f);
			double Best[2] = {FMath::Square(4500.), FMath::Square(4500.)};
			for (int32 K = 0; K < W->CafeRooms.Num(); ++K)
			{
				const double Far = FVector::DistSquared2D(Me, W->CafeRooms[K]);
				if (Far < Best[0]) { Best[1] = Best[0]; Near[1] = Near[0]; Best[0] = Far; Near[0] = K; }
				else if (Far < Best[1]) { Best[1] = Far; Near[1] = K; }
			}
		}
		for (int32 K = 0; K < 2; ++K)
		{
			const bool bOn = Near[K] != INDEX_NONE;
			if (CafeLights[K]->IsVisible() != bOn) CafeLights[K]->SetVisibility(bOn);
			if (!bOn) continue;
			if (!CafeLights[K]->GetComponentLocation().Equals(W->CafeRooms[Near[K]], 1.)) CafeLights[K]->SetWorldLocation(W->CafeRooms[Near[K]]);
			CafeLights[K]->SetIntensity(CafeCandela * (1.f - D.Lamps));
		}
	}
	const float S = D.Sun;
	if (S == W->DayShown && (S <= 0.f || D.Hour == W->HourShown)) return;
	if (FMath::Abs(S - W->DaySigns) > .004f) { W->DaySigns = S; for (UPrimitiveComponent* C : BoardMeshes) C->SetCustomPrimitiveDataFloat(7, S); }
	W->DayShown = S;
	for (UMaterialInstanceDynamic* P : DayPanes)
	{
		P->SetScalarParameterValue(TEXT("Glow"), FMath::Max(.01f, PaneMost * S * S * S)); // the eye of the evening is wide open: as much as the sun would be a lamp at seven
		P->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(.014f, .018f, .028f), FLinearColor(.66f, .74f, .82f), FMath::Clamp(S * 2.5f - 1.f, 0.f, 1.f))); // at night the glass is dark, or the lamps of the room paint it white
	}
	if (!PaneLight)
	{
		PaneLight = Bulb(FLinearColor(.80f, .90f, 1.f), 0.f, 900.f); // what falls through the big window of the garage
		PaneLight->SetWorldLocation(NRPlace::At(-83.5f, 19.7f, 2.3f));
	}
	PaneLight->SetVisibility(S > .02f);
	PaneLight->SetIntensity(PaneCandela * S * S);
	W->HourShown = D.Hour;
	const bool bMorning = D.Hour < 12.f;
	const float Half = 4.f * S * (1.f - S), Noon = S * FMath::Max(0.f, FMath::Sin((D.Hour - 6.f) / 12.f * PI)), Warm = Half * (bMorning ? .75f : .85f);
	// lamps and shadows of the sun together are the dearest minute of the day (35 ms instead of 33), and without shadows a low sun shines through the houses. So the sun itself comes once half of the lamps are out; until then the sky alone brings the light
	const float Bright = S <= 0.f ? 0.f : (3.9f * FMath::Pow(S, 1.4f) + 2.6f * Noon * Noon) * Soft((.5f - D.Lamps) * 2.5f);
	// where it stands, seen from above: rises in the east (+x), at noon in the south (+y in Unreal), sets in the west. In steps of four degrees, because every turn draws all its shadows anew
	const float Along = FMath::DegreesToRadians(FMath::RoundToFloat(FMath::Clamp((D.Hour - 5.5f) / 13.5f, 0.f, 1.f) * 45.f) * 4.f), High = FMath::Max(FMath::DegreesToRadians(14.f), FMath::DegreesToRadians(48.f) * FMath::Sin(Along));
	const FVector Way(FMath::Cos(High) * FMath::Cos(Along), FMath::Cos(High) * FMath::Sin(Along), FMath::Sin(High));
	const bool bSun = Bright > .02f;
	if (Sun)
	{
		Sun->SetVisibility(bSun);
		if (bSun)
		{
			Sun->SetWorldRotation((-Way).Rotation());
			Sun->SetIntensity(Bright);
			Sun->SetLightColor(FLinearColor(1.f, .93f - .22f * Warm, .86f - .42f * Warm));
		}
	}
	W->MoonShare = FMath::Max(0.f, 1.f - S * 4.f);
	if (Moon) Moon->SetIntensity(W->MoonFull * W->MoonShare);
	if (Sky) Sky->SetIntensity(W->NowLight.Sky * (1.f + 2.17f * (1.f - FMath::Cube(1.f - S))));
	if (Mist)
	{
		const FLinearColor Dark = W->MistColour * W->NowLight.Mist, Low = bMorning ? FLinearColor(.20f, .150f, .135f) : FLinearColor(.21f, .140f, .120f), Grey(.33f, .355f, .39f);
		FLinearColor C = FMath::Lerp(FMath::Lerp(Dark, Low, Soft(S * 2.f)), Grey, Soft(S * 2.f - 1.f));
		C.A = W->MistColour.A;
		Mist->SetFogInscatteringColor(C);
		Mist->SetFogDensity(W->MistNight * (1.f + Half * (bMorning ? .45f : .1f) - .35f * Noon));
	}
	if (Night)
	{
		Night->SetCustomPrimitiveDataFloat(2, S * (.88f + .12f * Noon));
		Night->SetCustomPrimitiveDataFloat(3, Warm);
		Night->SetCustomPrimitiveDataVector4(4, FVector4(Way.X, Way.Y, Way.Z, 0.));
	}
}
