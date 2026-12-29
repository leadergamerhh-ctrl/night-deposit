#pragma once
#include "CoreMinimal.h"
#include "Game/NRGamePart.h"
#include "GameFramework/Actor.h"
#include "NRFx.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UPointLightComponent;
struct FNRFxWork;

/** Tracers, muzzle flashes, sparks, dust, smoke, gas, glass, marks, brass, wounds, spray of the tyres. */
UCLASS(NotPlaceable, Transient)
class NICKELRAIN_API ANRFx : public AActor, public FNRPart
{
	GENERATED_BODY()
public:
	ANRFx();
	virtual void Begin(const FNRParts& All) override;
	virtual void NewJob(const nrg::Moment& M) override;
	virtual void Show(const nrg::Moment& M) override;
	/** For the other parts. Kind: a name from the table in NRFx.cpp. Way: where it flies to, length 1. */
	void Burst(FName Kind, const FVector& At, const FVector& Way, float Much = 1.f);

	/** Names of everything this part loads, "Folder/Name", for the test. */
	static TArray<FString> Wanted();

private:
	/** The sums (Game/NRFxSums.h) and what was drawn last. */
	TSharedPtr<FNRFxWork> W;

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Smoke;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Light;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Marks;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Brass;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Hulls;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Chips;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Shards;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;

	UInstancedStaticMeshComponent* Many(const TCHAR* Model, const TCHAR* Look, int32 Count, int32 Numbers);
	void ShowCards(const nrg::Moment& M);
	void ShowMarks();
	void ShowLamps();
};
