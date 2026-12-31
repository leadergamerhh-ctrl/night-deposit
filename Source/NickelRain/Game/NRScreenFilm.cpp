// Light and lens of the cinematic sequences. What stands where is worked out in NRScreenFilm.h.
#include "Game/NRScreenFilm.h"
#include "Game/NRScreen.h"
#include "Game/NRGame.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"

void ANRScreen::BeginFilm()
{
	AActor* Own = Parts->Eye ? static_cast<AActor*>(Parts->Eye) : this; // not this actor: Unreal hides a HUD and every lamp on it
	for (int32 K = 0; K < 2; ++K)
	{
		USpotLightComponent* L = NewObject<USpotLightComponent>(Own);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f);
		L->SetVolumetricScatteringIntensity(0.f); // the lamp is not seen, only what it falls on
		L->SetCastShadows(false);
		L->SetVisibility(false);
		L->SetUsingAbsoluteLocation(true);
		L->SetUsingAbsoluteRotation(true);
		if (Own->GetRootComponent()) L->SetupAttachment(Own->GetRootComponent());
		L->RegisterComponent();
		FilmLights.Add(L);
	}
	FParse::Value(FCommandLine::Get(), TEXT("nrscenewait="), Parts->Game->RehearseIn); // with -nrscene=: so many seconds before the first, to walk where it belongs
	Parts->Game->Camera = [](const nrg::Moment& M, nrt::Sight& E) { nrs::Cinema::Aim(M, E); };
}

void ANRScreen::ShowFilm(const nrg::Moment& M)
{
	const bool bOn = nrs::Cinema::On(M.Game);
	if (!bOn && !bFilmOn) return;
	bFilmOn = bOn;
	const nrs::FilmLook L = nrs::Cinema::Look(M);
	for (int32 K = 0; K < FilmLights.Num(); ++K)
	{
		const nrs::FilmLamp& Q = L.Lamps[K];
		USpotLightComponent* C = ToRawPtr(FilmLights[K]);
		const bool bLit = Q.Candela > .01f;
		if (bLit)
		{
			const FVector At = NRPlace::At(Q.X, Q.Y, Q.Z), To = NRPlace::At(Q.ToX, Q.ToY, Q.ToZ);
			C->SetWorldLocationAndRotation(At, (To - At).ToOrientationQuat());
			C->SetIntensity(Q.Candela);
			C->SetLightColor(FLinearColor(Q.C.R, Q.C.G, Q.C.B));
			C->SetOuterConeAngle(Q.Cone);
			C->SetInnerConeAngle(Q.Cone * .4f);
			C->SetAttenuationRadius(Q.Reach * 100.f);
			C->SetCastShadows(Q.bShadow);
			C->SetSourceRadius(Q.Soft);
			C->SetSoftSourceRadius(Q.Soft);
		}
		C->SetVisibility(bLit);
	}
	if (!Parts->Eye || !Parts->Eye->Camera) return;
	FPostProcessSettings& S = Parts->Eye->Camera->PostProcessSettings;
	const bool bSoft = L.Stop > 0.f && L.Stop < 60.f;
	S.bOverride_DepthOfFieldFocalDistance = S.bOverride_DepthOfFieldFstop = S.bOverride_DepthOfFieldSensorWidth = S.bOverride_DepthOfFieldMinFstop = bSoft;
	if (!bSoft) return;
	S.DepthOfFieldFocalDistance = FMath::Max(L.Focus, .3f) * 100.f;
	S.DepthOfFieldFstop = L.Stop;
	S.DepthOfFieldMinFstop = 1.2f;
	S.DepthOfFieldSensorWidth = 36.f;
}
