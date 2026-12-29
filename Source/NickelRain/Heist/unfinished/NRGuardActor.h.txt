#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NRGuardActor.generated.h"

class UAnimSequence;
class UPoseableMeshComponent;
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
	/** The blow of the Punch motion lands this many seconds after it starts. */
	void SetWindUp(float Seconds) { WindUp = Seconds; }
	/** Starts a motion again even if it is still playing, for a second blow. */
	void Again() { bAgain = true; }

	/** Eases from one motion into the next. Without it motions cut. */
	bool bEase = true;

private:
	void Play(FName Move, float Rate);
	void Ease(float Dt);

	UPROPERTY(VisibleAnywhere, Category = "Looks") TObjectPtr<USkeletalMeshComponent> Body; // plays the motions; hidden while Skin shows them
	UPROPERTY(VisibleAnywhere, Category = "Looks") TObjectPtr<UPoseableMeshComponent> Skin;
	UPROPERTY(VisibleAnywhere, Category = "Looks") TObjectPtr<USpotLightComponent> Torch;
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UAnimSequence>> Moves;
	TArray<FTransform> From;
	FName Now;
	float WindUp = .6f, EaseLeft = 0.f, EaseFor = .2f;
	bool bPlaced = false, bAgain = false;
};
