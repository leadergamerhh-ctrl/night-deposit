#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NRGuardActor.generated.h"

class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;
class USpotLightComponent;

/** Shows one guard of the heist rules. It decides nothing: the director tells it where he is and what he does. */
UCLASS()
class NICKELRAIN_API ANRGuardActor : public AActor
{
	GENERATED_BODY()
public:
	ANRGuardActor();
	void Dress(USkeletalMesh* Mesh, const TMap<FName, TObjectPtr<UAnimSequence>>& InMoves);
	/** Where he stands, which way he looks, his speed in metres a second, and the motion the rules ask for. */
	void Show(const FVector& At, float Yaw, float Speed, FName Wanted, bool bTorch, float Dt);

	int32 GuardId = 0;

private:
	void Play(FName Move, float Rate);

	UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpotLightComponent> Torch;
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UAnimSequence>> Moves;
	FName Now;
	bool bPlaced = false;
};
