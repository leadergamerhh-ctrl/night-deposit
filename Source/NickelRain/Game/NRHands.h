#pragma once
#include "CoreMinimal.h"
#include "Game/NRGamePart.h"
#include "GameFramework/Actor.h"
#include "NRHands.generated.h"

class UCameraComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UPoseableMeshComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FNRHandsWork;

/** The player's hands and what they hold: four guns, bag, tools, mask, steering wheel. Also everything loose in the world that the rules call a thing: bags, drill, kits, crates, gadgets, gas grenades. */
UCLASS(NotPlaceable, Transient)
class NICKELRAIN_API ANRHands : public AActor, public FNRPart
{
	GENERATED_BODY()
public:
	ANRHands();
	virtual void Begin(const FNRParts& All) override;
	virtual void NewJob(const nrg::Moment& M) override;
	virtual void Show(const nrg::Moment& M) override;
	virtual void End() override;
	/** Where the shot leaves the player's gun as it is seen, in Unreal's frame. False: no gun is up. */
	bool Muzzle(FVector& Out) const;
	/** Whether a silencer is on the gun in his hands. */
	bool Hushed() const;
	/** Where the empty case comes out, and which way. */
	bool Port(FVector& Out, FVector& Way) const;

	/** Names of everything this part loads, "Folder/Name", for the test. */
	static TArray<FString> Wanted();

private:
	/** The sums (Game/NRHandsSums.h) and short lists, without Unreal's own objects in them. */
	TSharedPtr<FNRHandsWork> W;

	/** Stands where the eye stands. Everything of the first-person view hangs on it. */
	UPROPERTY() TObjectPtr<USceneComponent> Eye;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ViewMeshes;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mask;
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Arms;
	UPROPERTY() TObjectPtr<UPointLightComponent> Shine;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	/** Things in the world. A component is used again for the next thing. */
	/** On the mat: the gun piece by piece, then the loose new pieces. */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BenchMeshes;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BenchIdle;
	UPROPERTY() TObjectPtr<USpotLightComponent> BenchLamp;
	TSharedPtr<struct FNRBenchWork> Bench;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Things;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Cord;
	UPROPERTY() TMap<FName, TObjectPtr<UStaticMesh>> Meshes;
	/** The mirror in the car: the glass, the look back and its picture. */
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Glass;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GlassLook;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> DoorGlass; // the round one outside, at the driver's door
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DoorLook;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Needle; // of the big dial on the board
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Back;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Behind;
	float MirrorIn = 0.f;
	/** The camera and the sausage (NRHandsHeld.cpp). */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Held;
	TSharedPtr<struct FNRHeldWork> HeldWork;
	bool StepHeld(const nrg::Moment& M);
	void ShowHeld();

	UStaticMesh* Mesh(const char* Name);
	UStaticMeshComponent* Near(const char* Name);
	void ShowHands(const nrg::Moment& M);
	void ShowArms();
	void Borrow(int32 Suit);
	int32 Borrowed = 0;
	void PutArms(const struct FNRArmsAt& At);
	/** The workbench from close by (NRHandsBench.cpp). True: he works there and the hands belong to it. */
	bool ShowBench(const nrg::Moment& M);
	void ShowLens(const nrg::Moment& M);
	/** The mirror in the car (NRHandsMirror.cpp). */
	void HangMirror();
	void ShowMirror(const nrg::Moment& M);
	void ShowThings(const nrg::Moment& M);
	void ShowCord(const nrg::Moment& M);
	void Put(int32 Key, const char* Name, const FTransform& At);
};
