// What falls, drifts and passes: rain, splashes, lightning, the train, steam, and the signs that turn.
#include "Game/NRTownWork.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	constexpr int32 Puffs_ = 9, VentsSeen = 4;
	/** All copies of a list that gets longer and shorter: what is not used has no size. */
	void Put(UInstancedStaticMeshComponent* C, TArray<FTransform>& L)
	{
		while (L.Num() < C->GetInstanceCount()) L.Add(NRTownTo::None());
		const int32 Have = C->GetInstanceCount();
		if (L.Num() > Have)
		{
			TArray<FTransform> More;
			for (int32 K = Have; K < L.Num(); ++K) More.Add(L[K]);
			C->AddInstances(More, false, true);
		}
		if (Have) { L.SetNum(Have); C->BatchUpdateInstancesTransforms(0, L, true, true, true); }
	}
}

void ANRTown::BeginSky()
{
	RainNear = Many(TEXT("SM_RainColumn"), 2);
	RainFar = Many(TEXT("SM_RainColumn"), 2);
	Splashes = Many(TEXT("SM_Splash"), 1);
	Puffs = Many(TEXT("SM_Puff"), 1);
	Perches = Many(TEXT("SM_Perch"), 0, true); // the marksman's places high on a wall: without these he stood on air
	for (const nr::district::SpotDef& Q : nr::district::Posts) if (Q.At.Y < 0.f && Q.Z < 20.f) Perches->AddInstance(FTransform(NRTownTo::Turned('Z', PI), NRPlace::At(Q.At.X, Q.At.Y, Q.Z)), true);
	for (UInstancedStaticMeshComponent* C : {ToRawPtr(RainNear), ToRawPtr(RainFar), ToRawPtr(Splashes), ToRawPtr(Puffs)}) C->SetVisibility(false);
	if (W->Rails.Gap > 0.f)
		for (int32 K = 0; K < 4; ++K)
		{
			TrainCars.Add(Piece(TEXT("SM_TrainCar"), TEXT("Town"), false));
			TrainCars.Last()->SetVisibility(false);
		}
}

void ANRTown::ShowRain(const nrg::Moment& M)
{
	const bool bAlways = M.Game.Screen == nrg::EScreen::Opening || M.Game.Screen == nrg::EScreen::Title || M.Game.Screen == nrg::EScreen::Board;
	const float To = M.Game.bGray ? 0.f : bAlways || W->AwayX != 0.f || M.S.Rain > 0.f ? 1.f : 0.f; // before the window of the cells it always rains
	W->RainMuch = W->RainMuch < 0.f ? To : W->RainMuch + (To - W->RainMuch) * nrw::Ease(.7f, M.WorldDt);
	if (FMath::Abs(To - W->RainMuch) < .01f) W->RainMuch = To;
	const bool bOn = W->RainMuch > 0.f;
	if (bOn != RainNear->IsVisible())
		for (UInstancedStaticMeshComponent* C : {ToRawPtr(RainNear), ToRawPtr(RainFar), ToRawPtr(Splashes)}) C->SetVisibility(bOn);
	if (!bOn) return;
	const nrt::Sight& E = M.View.Eye;
	const float EX = float(E.X) + W->AwayX, EY = float(E.Y) + W->AwayY;
	nrw::Cabin Car;
	if (M.View.bCabin)
	{
		if (const nrg::CarPic* C = M.S.Car()) Car = {true, C->X, C->Y, C->Yaw};
		else Car = {true, M.S.CarX, M.S.CarY, M.S.CarYaw}; // he waits in the getaway car
	}
	W->Fallen = FMath::Fmod(W->Fallen + 11.f * M.WorldDt, 300.f); // a drop of this size falls so fast. The picture repeats every three metres
	for (UInstancedStaticMeshComponent* C : {ToRawPtr(RainNear), ToRawPtr(RainFar)})
	{
		C->SetCustomPrimitiveDataFloat(0, W->Fallen);
		C->SetCustomPrimitiveDataFloat(1, W->RainMuch);
		C->SetCustomPrimitiveDataVector4(18, Car.bOn ? FVector4(Car.X * 100., Car.Y * -100., FMath::Sin(Car.Yaw), FMath::Cos(Car.Yaw)) : FVector4(0., 0., 0., 0.)); // no direction: no car
	}
	if (W->Rain.Around(EX, EY, M.Opt.Quality, W->Dry, W->Lamps))
	{
		for (int32 K = 0; K < FMath::Min(int32(W->Dry.size()), int32(nrw::Rain::Roofs)); ++K)
			for (UInstancedStaticMeshComponent* C : {ToRawPtr(RainNear), ToRawPtr(RainFar)})
			{
				const nrw::Rect& R = W->Dry[size_t(K)];
				C->SetCustomPrimitiveDataVector4(2 + K * 4, FVector4(R.X0 * 100., R.Y1 * -100., R.X1 * 100., R.Y0 * -100.)); // y runs the other way there
			}
		for (const bool bFar : {false, true})
		{
			UInstancedStaticMeshComponent* C = bFar ? RainFar : RainNear;
			const std::vector<nrw::Cell>& Cells = bFar ? W->Rain.Far : W->Rain.Near;
			const double Wide = bFar ? nrw::Rain::FarCell / nrw::Rain::NearCell : 1.;
			TArray<FTransform> L;
			for (const nrw::Cell& Q : Cells) // the wind leans them all the same way, about five degrees
				L.Add(FTransform(FRotator(4., 0., 3.).Quaternion() * FRotator(0., Q.Yaw * nrw::Deg, 0.).Quaternion(), NRPlace::At(Q.X, Q.Y, bFar ? 8.f : 4.f), FVector(Wide, Wide, bFar ? 2. : 1.)));
			Put(C, L);
			for (int32 K = 0; K < int32(Cells.size()); ++K)
			{
				C->SetCustomDataValue(K, 0, Cells[size_t(K)].Much, false);
				C->SetCustomDataValue(K, 1, Cells[size_t(K)].Warm, K + 1 == int32(Cells.size()));
			}
		}
	}
	// drops that hit the ground around him
	const int32 Count = M.Opt.Quality <= 0 ? 120 : M.Opt.Quality == 1 ? 260 : 520;
	W->Drops.resize(size_t(Count));
	TArray<FTransform> L;
	for (int32 K = 0; K < Count; ++K)
	{
		nrw::Splash& P = W->Drops[size_t(K)];
		nrw::Fall(P, K, W->Time, EX, EY, W->Dry);
		if (!P.bOn) { L.Add(NRTownTo::None()); continue; }
		const double Size = P.Size * (.6 + 1.2 * P.Age);
		L.Add(FTransform(FRotator(0., nrw::Dice(K, 8) * 360., 0.), NRPlace::At(P.X, P.Y, M.World.Ground(P.X, P.Y) + .01f), FVector(Size * 1.6, Size * 1.6, Size * 2.)));
	}
	Put(Splashes, L);
	for (int32 K = 0; K < Count; ++K)
		Splashes->SetCustomDataValue(K, 0, W->Drops[size_t(K)].bOn ? W->RainMuch * (1.f - W->Drops[size_t(K)].Age) : 0.f, K == Count - 1);
}

void ANRTown::ShowStorm(const nrg::Moment& M)
{
	const bool bRain = !M.Game.bGray && W->RainMuch > .5f;
	const float B = W->Storm.Step(M.WorldDt, bRain, M.Opt.bFlash), Was = Flash;
	Flash = FMath::Min(1.f, B / 1.6f);
	if (Flash == Was) return;
	if (Night)
	{
		Night->SetCustomPrimitiveDataFloat(0, B);
		Night->SetCustomPrimitiveDataFloat(1, -W->Storm.Dir);
	}
	// the moon has no shadows and would shine through the roof, so somebody in the shop gets only a glimmer
	if (Moon) Moon->SetIntensity(W->MoonFull * W->MoonShare + 2.2f * B * (M.S.Inside() ? .10f : 1.f));
}

void ANRTown::ShowTrain(const nrg::Moment& M)
{
	for (const nrg::Event& E : M.Events) if (E.Is(nr::EJobCue::TrainComes)) W->Train.Comes();
	W->Train.Step(M.WorldDt);
	for (int32 K = 0; K < TrainCars.Num(); ++K)
	{
		nrw::V3 P;
		float Yaw = 0.f;
		const bool bOn = nrw::Train::Car(W->Rails, W->Train.Clock(), K, P, Yaw);
		if (bOn != TrainCars[K]->IsVisible()) TrainCars[K]->SetVisibility(bOn);
		if (bOn) TrainCars[K]->SetWorldLocationAndRotation(NRTownTo::At(P), FRotator(0., nrt::SpinToUnreal(Yaw), 0.));
	}
}

void ANRTown::ShowSteam(const nrg::Moment& M)
{
	const nrt::Sight& E = M.View.Eye;
	std::vector<nrw::Close> Near;
	for (size_t K = 0; K < W->Vents.size(); ++K)
		if (const float D = float(std::hypot(W->Vents[K].X - E.X, W->Vents[K].Y - E.Y)); D < 60.f) Near.push_back({D, int(K)});
	FVector Motor[2];
	float Small = 1.f, Tall = 1.f;
	const int32 Motors = SceneSteam(Motor, Small, Tall);
	nrw::Nearest(Near, VentsSeen - Motors);
	const bool bAny = !Near.empty() || Motors;
	if (bAny != Puffs->IsVisible()) Puffs->SetVisibility(bAny);
	if (!bAny) return;
	const FVector Eye = NRPlace::At(E.X, E.Y, E.Z);
	TArray<FTransform> L;
	TArray<float> Much;
	for (const nrw::Close& Q : Near)
		for (int32 K = 0; K < Puffs_; ++K)
		{
			const nrw::Puff A = nrw::Steam(W->Vents[size_t(Q.I)], K, W->Time);
			const FVector P = NRTownTo::At(A.P);
			L.Add(FTransform((Eye - P).Rotation().Quaternion(), P, FVector(A.Size * 2.)));
			Much.Add(A.Much);
		}
	for (int32 Q = 0; Q < Motors; ++Q)
		for (int32 K = 0; K < Puffs_; ++K)
		{ // the same cloud, smaller, from a motor
			nrw::Puff A = nrw::Steam({0.f, 0.f, 0.f}, K, W->Time * 1.9f);
			const FVector P = NRTownTo::At({float(Motor[Q].X) + A.P.X * Small, float(Motor[Q].Y) + A.P.Y * Small, float(Motor[Q].Z) + A.P.Z * Tall});
			L.Add(FTransform((Eye - P).Rotation().Quaternion(), P, FVector(A.Size * 2. * Small)));
			Much.Add(FMath::Min(1.f, A.Much * (Small < .3f ? .8f : 2.6f)));
		}
	Put(Puffs, L);
	for (int32 K = 0; K < Much.Num(); ++K) Puffs->SetCustomDataValue(K, 0, Much[K], K == Much.Num() - 1);
}

/** The bell of the garage swings, the waggon wheel on the roof goes round, the clock of the Ferry House goes right. */
void ANRTown::ShowSigns(const nrg::Moment& M)
{
	for (int32 K = 0; K < SignMeshes.Num(); ++K)
	{
		const FNRTownWork::FSign& Q = W->Signs[K];
		FQuat Turn;
		if (Q.Move == FName(TEXT("Bell"))) Turn = FQuat(FVector(.70710678, .70710678, 0.), -nrw::BellAt(W->Time));
		else if (Q.Move == FName(TEXT("Wheel"))) Turn = NRTownTo::Turned('Z', nrw::WheelAt(W->Time));
		else
		{
			const float T = (M.Game.Day.Hour - 23.66f) * 3600.f; // the hands count from twenty to twelve, when the story begins
			Turn = NRTownTo::Turned('Y', Q.Move == FName(TEXT("Hour")) ? nrw::HourHand(T) : nrw::MinuteHand(T));
		}
		SignMeshes[K]->SetWorldRotation(Q.Rest.GetRotation() * Turn);
	}
}
