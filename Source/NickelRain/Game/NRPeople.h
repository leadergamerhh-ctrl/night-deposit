#pragma once
#include "CoreMinimal.h"
#include "Game/NRGamePart.h"
#include "GameFramework/Actor.h"
#include "NRPeople.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPoseableMeshComponent;
class USkeletalMesh;
class USpotLightComponent;
class UStaticMeshComponent;
struct FNRPeopleWork;

/** Everybody but the player: crew, watchmen, police, citizens. Also the four of the opening (M.Extras). */
UCLASS(NotPlaceable, Transient)
class NICKELRAIN_API ANRPeople : public AActor, public FNRPart
{
	GENERATED_BODY()
public:
	ANRPeople();
	virtual void Begin(const FNRParts& All) override;
	virtual void NewJob(const nrg::Moment& M) override;
	virtual void Show(const nrg::Moment& M) override;
	/** Where the shot leaves the gun of this person (Person::Key()), in Unreal's frame. False: he is not shown, take the place in the event. */
	bool Muzzle(int32 Key, FVector& Out) const;
	/** The middle of his head, for signs and voices. */
	bool Head(int32 Key, FVector& Out) const;
	/** Everything it loads by name, for the test. */
	static TArray<FString> Wanted();

private:
	/** Four figures, each in three steps of detail. */
	UPROPERTY() TArray<TObjectPtr<USkeletalMesh>> Figures;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Pieces;
	/** One body for each person that is seen, with the clothes' colours and what he wears and holds. */
	UPROPERTY() TArray<TObjectPtr<UPoseableMeshComponent>> Skins;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Colours;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bits;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Loose;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Torches;
	/** The lantern of the night watchman: by it one knows him from a policeman in the dark. */
	UPROPERTY() TObjectPtr<class UPointLightComponent> Lantern;
	/** A soft dark spot below everybody, so that nobody floats where no lamp throws his shadow. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Shades;
	UPROPERTY() TObjectPtr<UMaterialInterface> Cloth;
	TSharedPtr<FNRPeopleWork> W;

	void Learn(int32 Figure);
	void Dress(int32 Body);
	void Bend(int32 Body);
	void Carry(int32 Body);
	void Shade(const nrg::Moment& M);
	UStaticMeshComponent* Part(bool bShadow);
};
