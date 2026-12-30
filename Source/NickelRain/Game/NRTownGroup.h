#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NRTownGroup.generated.h"

class UHierarchicalInstancedStaticMeshComponent;

/** One model of the city with all its places: a street of houses costs one draw for each material. Made and filled by Content/Python/nr_town.py, stands still for ever. */
UCLASS()
class NICKELRAIN_API ANRTownGroup : public AActor
{
	GENERATED_BODY()
public:
	ANRTownGroup();
	UPROPERTY(VisibleAnywhere, Category = "Night Deposit") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Copies;
};

/** Numbers of the city that no thing in the map shows. Written by nr_town.py from Art/kit_data/district.json, in metres of the rules. */
UCLASS()
class NICKELRAIN_API ANRTownFacts : public AActor
{
	GENERATED_BODY()
public:
	ANRTownFacts();
	/** Where no rain falls: x0, y0, x1, y1. */
	UPROPERTY(EditAnywhere, Category = "Night Deposit") TArray<FVector4> Dry;
	/** The elevated railway: x, y0, y1, height of the rails. */
	UPROPERTY(EditAnywhere, Category = "Night Deposit") FVector4 Rail = FVector4(0, 0, 0, 0);
	/** From the middle to each track. */
	UPROPERTY(EditAnywhere, Category = "Night Deposit") float RailGap = 0.f;
	/** Covers in the street that steam comes out of. */
	UPROPERTY(EditAnywhere, Category = "Night Deposit") TArray<FVector> Steam;
};
