// What the files of the town share among themselves. Nobody else includes this.
#pragma once
#include "Game/NRTown.h"
#include "Game/NRGameFlow.h"
#include "Game/NRTownPlan.h"
#include "Game/NRTownStores.h"
#include "Trial/NRTrialLight.h"
#include "Trial/NRTrialMath.h"
#include "Trial/NRTrialStreet.h"

DECLARE_LOG_CATEGORY_EXTERN(LogNRTown, Log, All);

struct FNRTownWork
{
	// the map
	struct FMover { nrw::Mover Move; FString On; FTransform Rest; float Shown = 0.f; bool bGone = false; };
	struct FPane { nrw::Glass Sheet; FString On; bool bBroken = false; };
	struct FSignal { int32 Junction = 0, Shown = -1; };
	struct FSign { FName Move; FTransform Rest; };
	struct FShopLight { float Full = 0.f; int32 Circuit = 0; nrw::V3 At; bool bShadow = false; };
	struct FStreetLight { nrw::V3 At; bool bShadow = false; };
	struct FHomeLight { float Full = 0.f, On = 1.f; nrw::V3 At; bool bShadow = false; };
	TArray<FMover> Movers;
	TArray<FPane> Panes;
	TArray<FSignal> Signals;
	TArray<FSign> Signs;
	TArray<FShopLight> Shop;
	TArray<FStreetLight> Street;
	TArray<FHomeLight> Home;
	TArray<float> NeonFull;
	TArray<int32> PowerCircuit, DustCircuit;
	std::vector<nrw::Rect> Dry;
	std::vector<nrw::Lamp> Lamps;
	std::vector<nrw::V3> Vents;
	nrw::Rail Rails;
	// light
	nrt::LightPlan MapLight{0.f, 0.f, 1.f}, NowLight{0.f, 0.f, 1.f};
	FLinearColor MistColour;
	bool bEye = false, bLightTold = false;
	float MoonFull = 0.f, Power[2] = {1.f, 1.f}, Neon = -1.f, ShadowWait = 0.f;
	int32 ShadowQuality = -1;
	// what goes on
	float Time = 0.f, RainMuch = 0.f, Fallen = 0.f;
	nrw::Rain Rain;
	std::vector<nrw::Splash> Drops;
	nrw::Storm Storm;
	nrw::Train Train;
	nrw::Smoke Smoke;
	nrw::Shutter Shutter;
	bool bShutter = false;
	float CardAt = 1.f; float KnifeAt = 0.f; // 0 "Open" to the street, 1 "Closed"
	// the hour of the city
	struct FDusk { float Full = 0.f, When = 0.f; bool bSign = false, bOn = true; };
	TArray<FDusk> Dusk;
	TArray<float> GlowFull;
	float DaySigns = -1.f;
	TArray<bool> GlowDay; // lamps of the cafes: they are open all day and never go out
	TArray<FVector> CafeRooms; // where the lamp of each cafe hangs that has no room of its own
	float DayShown = -1.f, HourShown = -1.f, LampsShown = -1.f, SignsNow = -1.f, MoonShare = 1.f, MistNight = 0.f;
	struct FPilePart { bool bDirty = false; int32 Size = 1; };
	struct FGrowPart { TCHAR Group = TEXT('H'); int32 Step = 1; bool bOnly = false; };
	TArray<FGrowPart> Grows;
	struct FDog { static constexpr int32 Links = 16; float Pose[12] = {}, Time = 0.f, Face = 0.f, Look = 0.f, Gait = 0.f, Step = 0.f; FVector2D At = FVector2D::ZeroVector; FVector Chain[Links + 1], Was[Links + 1]; bool bPlaced = false, bTurns = false, bShut = false, bFood = false; } Dog; // NRTownDog.cpp
	struct FPlate { int32 K = 0; float Rest = 0.f, Down = 0.f, Speed = 0.f; }; // a target of the lane: 0 stands, 1 lies
	TArray<FPlate> Plates;
	TArray<FPilePart> Piles;
	float DownFor[3] = {}; // seconds until a hit man in the lane stands up again
	int32 HomeShown = -1, PileShown = -1; int64 ThingsShown = -1;
	float SafeOpen = 0.f, SafeRest = 0.f, AwayX = 0.f, AwayY = 0.f; // the last two: how far his eye is from him, in the cells
	struct FStorePart { int32 Store = 0; bool bWhenOpen = true; };
	TArray<FStorePart> Stores;
	int32 StoresShown = -1;
	nrt::CafeDoor Cafe;
	int32 SlatsShown = -1;
	TMap<int32, float> SmokeWait;
	TArray<int32> CarModel;
	bool bHandsWheel = false, bCellLamp = false;
	TWeakObjectPtr<ANRTrialCar> Fitted; // the car that wears his bought parts
	int32 FitShown = 0, OwnId = 0; // the last car he drove counts as his own until the rules know better
	TWeakObjectPtr<ANRTrialCar> Inside; // the car he sits in, with rain on its panes
	// the test room
	bool bRoomMade = false, bRoomShown = false;
	std::vector<nrw::Cone> Cones;
	std::vector<nrw::Target> Targets;
	int32 Hits = 0;
};

namespace NRTownTo
{
	inline FQuat Turned(char Axis, float A) { return FQuat(Axis == 'X' ? FVector(1, 0, 0) : Axis == 'Y' ? FVector(0, 1, 0) : FVector(0, 0, 1), nrw::InUnreal(Axis, A)); }
	inline FVector At(const nrw::V3& P) { return NRPlace::At(P.X, P.Y, P.Z); }
	inline nrw::V3 Back(const FVector& P) { const nrt::Place Q = nrt::ToRules({P.X, P.Y, P.Z}); return {float(Q.X), float(Q.Y), float(Q.Z)}; }
	/** Hidden copies keep their place in the list, but have no size. */
	inline FTransform None() { return FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(0.0001)); }
}
