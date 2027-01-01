#pragma once
#include "CoreMinimal.h"
#include "Game/NRGamePart.h"
#include "GameFramework/Actor.h"
#include "NRTown.generated.h"

class ANRTrialCar;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class ULightComponent;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UPrimitiveComponent;
class USkyLightComponent;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;
struct FNRTownWork;

/** A tester's own money, name and garage (nr.Purse), in place of those of the rules. Empty as a rule. */
namespace nrg { struct PurseShow; }
inline const nrg::PurseShow* NRLentPurse = nullptr;

/** Everything of the city and the shop that moves or can break: cars and their lamps, sawhorses, traffic lights, rain, sky, mist, thunder, neon, the train, doors, safe, glass, light cones. What only stands there is in the map (Content/Python/nr_town.py). */
UCLASS(NotPlaceable, Transient)
class NICKELRAIN_API ANRTown : public AActor, public FNRPart
{
	GENERATED_BODY()
public:
	ANRTown();
	virtual void Begin(const FNRParts& All) override;
	virtual void NewJob(const nrg::Moment& M) override;
	virtual void Show(const nrg::Moment& M) override;
	/** How far the camera has to open for this map, in stops. The player's own brightness comes on top. */
	float Stops() const { return Open; }
	USkyLightComponent* SkyLamp() const { return Sky; } // for the camera that takes the photos
	/** 0 dark to 1: how bright the lightning is at this moment, for effects and screen. Always 0 when the player wants no flashes. */
	float Bolt() const { return Flash; }

	/** Names of all models this part loads by itself, "Folder/Name", for the test. */
	static TArray<FString> Wanted();

private:
	float Open = 0.f, Flash = 0.f;
	/** Sums and lists without Unreal's own objects in them. */
	TSharedPtr<FNRTownWork> W;

	// what the map has. The actors belong to the map; these only keep hold of their parts
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> MoverMeshes;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PaneMeshes;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Signals;
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> NeonMeshes;
	/** All boards and far landmarks: number 7 of each tells its paint how much day it is. */
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> BoardMeshes;
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> PowerMeshes;
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> DustMeshes;
	UPROPERTY() TArray<TObjectPtr<ULightComponent>> NeonLights;
	UPROPERTY() TArray<TObjectPtr<ULightComponent>> ShopLights;
	UPROPERTY() TArray<TObjectPtr<ULightComponent>> StreetLights;
	UPROPERTY() TArray<TObjectPtr<ULightComponent>> HomeLights;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> SignMeshes;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Night;
	UPROPERTY() TObjectPtr<ULightComponent> Moon;
	UPROPERTY() TObjectPtr<USkyLightComponent> Sky;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY() TArray<TObjectPtr<ULightComponent>> DuskLights;
	/** The garage as it grows, the money in its safe and the door of the safe. Game/NRTownHome.cpp */
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> GrowParts;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> PileParts;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> PlateParts;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> DogParts;
	UPROPERTY() TObjectPtr<USceneComponent> SafeDoor;
	UPROPERTY() TObjectPtr<USceneComponent> SafeLamp;
	/** The three shops: what is there while one is open, or while it is shut. */
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> StoreParts;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Glows;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Mist;

	// what is made here
	UPROPERTY() TArray<TObjectPtr<ANRTrialCar>> Cars;
	UPROPERTY() TMap<FName, TObjectPtr<UStaticMesh>> Meshes;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> CarLamps;
	UPROPERTY() TObjectPtr<UMaterialInterface> PaneRain;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Heads;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Tails;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Beacons;
	UPROPERTY() TObjectPtr<UPointLightComponent> Dash;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Perches;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Gloom;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> WayParts; // the ladder to the skylight, the grate in the pavement and its lid
	float LidUp = 0.f, CaseOpen = 0.f;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FindParts; // what the secrets of the town talk about
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> FindLights;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Wheel;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> RainNear;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> RainFar;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Splashes;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Puffs;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Smoke;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Horses;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Broken;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> TrainCars;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Slats;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ShutterFoot;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ShutterFrame;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Card;
	UPROPERTY() TObjectPtr<UPointLightComponent> GateLamp;
	UPROPERTY() TObjectPtr<UPointLightComponent> NookSheen;
	UPROPERTY() TObjectPtr<UPointLightComponent> PaneLight;
	/** By day: the light in the two cafes next to him. At night their front lamps do that. */
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> CafeLights;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> DayPanes;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> NightParts; // what differs from night to night: gate, furs, second switch
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> RoomParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> RoomCones;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> RoomTargets;
	UPROPERTY() TObjectPtr<UTextRenderComponent> RoomHits;

	// NRTown.cpp: the map, light, current, signals
	void FindThings();
	void Light();
	void ShowCurrent(const nrg::Moment& M);
	void ShowWays(const nrg::Moment& M);
	void ShowFinds(const nrg::Moment& M);
	void ShowSignals(const nrg::Moment& M);
	void ChooseShadows(const nrg::Moment& M);
	UStaticMesh* Mesh(const FString& Name, const TCHAR* Folder);
	UStaticMeshComponent* Piece(const TCHAR* Name, const TCHAR* Folder, bool bShadow = true);
	UInstancedStaticMeshComponent* Many(const TCHAR* Name, int32 Numbers, bool bShadow = false);
	UPointLightComponent* Bulb(const FLinearColor& Colour, float Candela, float Radius);

	// NRTownShop.cpp
	void BeginShop();
	void ShowShop(const nrg::Moment& M, bool bAtOnce);
	void ShowGlass(const nrg::Moment& M);
	void Break(int32 K, const FVector& At, const FVector& Way);
	void ShowShutter(const nrg::Moment& M, bool bAtOnce);
	void ShowCard(const nrg::Moment& M, bool bAtOnce);
	void ShowNight(const nrg::Moment& M, bool bAtOnce);

	// NRTownCars.cpp
	void BeginCars();
	void ShowCars(const nrg::Moment& M);
	void ShowCarLamps(const nrg::Moment& M);
	void ShowSmoke(const nrg::Moment& M);
	void ShowHorses(const nrg::Moment& M);
	void Dress(ANRTrialCar& A, int32 Model);
	void FitCar(ANRTrialCar* A, int32 Parts);
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FitPieces; // trunk, plates, pipes on his own car
	void ShowPanes(ANRTrialCar* Inside);

	// NRTownSky.cpp
	void BeginSky();
	void ShowHome(const nrg::Moment& M);
	bool FindDog(AActor& A);
	void ShowDog(const nrg::Moment& M);
	void ShowCity(const nrg::Moment& M);
	void ShowChance(const nrg::Moment& M);
	int32 SceneSteam(FVector (&At)[2], float& Size, float& Tall) const;
	UPROPERTY() TObjectPtr<UPointLightComponent> SceneLight; // the small scenes of chance
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ScenePieces;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Parcel; // what he hid, in its nook
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Beacon; // the lamp on the tow truck
	bool bSceneDark = false;
	void DarkLamps(int32 Street);
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> DarkPosts;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> DarkGlass;
	TArray<float> DarkFull;
	UPROPERTY() TObjectPtr<UPointLightComponent> StageLight; // over the stage door while Otto stands there by day; at night the lamps of the city do it
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> HotPieces; // NRTownCity.cpp: notices, squad car, shutters
	bool FindHome(AActor& A);
	void GrowHome(const nrg::Moment& M);
	void CellEye(const nrg::Moment& M);
	void ShowRain(const nrg::Moment& M);
	void ShowStorm(const nrg::Moment& M);
	void ShowTrain(const nrg::Moment& M);
	void ShowSteam(const nrg::Moment& M);
	void ShowSigns(const nrg::Moment& M);

	// NRTownDay.cpp
	void BeginDay();
	void ShowDay(const nrg::Moment& M);

	// NRTownRoom.cpp
	void BeginRoom();
	void ShowRoom(const nrg::Moment& M);
};
