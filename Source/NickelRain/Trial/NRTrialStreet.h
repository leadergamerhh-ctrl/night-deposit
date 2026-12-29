#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NRTrialStreet.generated.h"

class UPointLightComponent;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
namespace nrt { class TrialRun; struct CarShow; struct CarParts; }

/** One car of the rules. It is only shown here: no physics, no collision, nothing decided. */
UCLASS(NotPlaceable, Transient)
class NICKELRAIN_API ANRTrialCar : public AActor
{
	GENERATED_BODY()
public:
	ANRTrialCar();
	/** Without a body it becomes a plain box, so that a missing model is seen and not walked into. */
	void Dress(const nrt::CarParts& Parts, UStaticMesh* Body, UStaticMesh* Front, UStaticMesh* Back, UStaticMesh* Box);
	void Show(const nrt::CarShow& Car);
	/** Which car of the rules this is now, and its model. */
	int32 Id = 0, Model = -1;

	UPROPERTY() TObjectPtr<USceneComponent> Ground;
	/** Turns a car on its side about a point 62 cm up. */
	UPROPERTY() TObjectPtr<USceneComponent> Tilt;
	UPROPERTY() TObjectPtr<USceneComponent> Frame;
	/** The body leans on its springs about a point 42 cm up; the wheels do not. */
	UPROPERTY() TObjectPtr<USceneComponent> Springs;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shell;
	/** Front left, front right, back left, back right. */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;

private:
	FVector Hub[4];
	TSharedPtr<nrt::CarShow> Last;
};

/** Owns the rules of the small Unreal test and shows the town as they have it: cars, their lamps, traffic lights, rain. The player's keys and view belong to ANRTrialController. */
UCLASS(NotPlaceable, Transient)
class NICKELRAIN_API ANRTrialStreet : public AActor
{
	GENERATED_BODY()
public:
	ANRTrialStreet();
	/** Starts the rules at the PlayerStart with the tag NRStart. Called again, it starts anew. */
	void Begin();
	/** Steps the rules and puts everything where it is at this moment. */
	void Play(float Dt);
	/** What follows the eye: rain, and the lamps of the cars near it. */
	void Follow(const FVector& Eye);
	nrt::TrialRun& Rules() { return *Run; }
	const nrt::TrialRun& Rules() const { return *Run; }
	bool IsReady() const;
	/** Models that were not found. The screen names them. */
	TArray<FString> Missing;

private:
	struct FSignal { TWeakObjectPtr<UStaticMeshComponent> Mesh; int32 Junction = 0, Shown = -1; };
	TSharedPtr<nrt::TrialRun> Run;
	TArray<FSignal> Signals;
	UPROPERTY() TArray<TObjectPtr<ANRTrialCar>> Cars;
	UPROPERTY() TMap<FName, TObjectPtr<UStaticMesh>> Meshes;
	UPROPERTY() TObjectPtr<AActor> Rain;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Heads;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Tails;

	UStaticMesh* Mesh(const char* Name);
	void FindThings();
	void ShowCars();
	void ShowSignals();
};
