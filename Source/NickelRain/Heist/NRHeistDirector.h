#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NRHeistDirector.generated.h"

class ANRGuardActor;
class ANRThief;
class UAnimSequence;
class USkeletalMesh;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;
namespace nr { class Heist; struct Cue; }

/** A part of the room that moves. Its actor carries the tags "id:<name>" and "move:<type>,<axis>,<closed>,<open>". */
struct FNRMover
{
	TWeakObjectPtr<AActor> Actor;
	FTransform Shut;
	FName RidesOn;
	bool bSlides = false;
	FVector Axis = FVector::UpVector;
	float Closed = 0.f, Open = 0.f; // degrees, or metres when it slides
	float At = 0.f, Goal = 0.f, Rate = 5.f;
};

/**
 * Runs one night at Moreau's Loans. All decisions come from Core/NRHeist.h, the same tested rules the bot and the browser
 * playtest use. This class only passes the player's body in, and shows what comes out.
 */
UCLASS()
class NICKELRAIN_API ANRHeistDirector : public AActor
{
	GENERATED_BODY()
public:
	ANRHeistDirector();
	virtual ~ANRHeistDirector() override;
	static ANRHeistDirector* Get(const UWorld* World);

	/** 0 easy, 1 normal, 2 hard. */
	UPROPERTY(EditAnywhere, Category = "Heist") int32 Hardness = 0;
	/** 0 makes a new night every time. */
	UPROPERTY(EditAnywhere, Category = "Heist") int32 Seed = 0;
	/** Up to four, numbered as in nr::EGadget. */
	UPROPERTY(EditAnywhere, Category = "Heist") TArray<int32> Bag = {1, 1, 2, 7};
	UPROPERTY(EditAnywhere, Category = "Looks") TObjectPtr<USkeletalMesh> GuardMesh;
	UPROPERTY(EditAnywhere, Category = "Looks") TObjectPtr<USkeletalMesh> PoliceMesh;
	UPROPERTY(EditAnywhere, Category = "Looks") TMap<FName, TObjectPtr<UAnimSequence>> GuardMoves;
	UPROPERTY(EditAnywhere, Category = "Looks") TMap<FName, TObjectPtr<UAnimSequence>> PoliceMoves;
	UPROPERTY(EditAnywhere, Category = "Looks") TArray<TObjectPtr<UStaticMesh>> GadgetMeshes;
	/** By cue name, such as "GunShot". A missing sound is silent. */
	UPROPERTY(EditAnywhere, Category = "Sound") TMap<FName, TObjectPtr<USoundBase>> Sounds;

	virtual void Tick(float Dt) override;

	// What the player can do.
	void UsePressed();
	void UseReleased();
	void Punch();
	void Shove();
	void Shoot();
	void SetBlock(bool bOn);
	void ThrowGadget();
	void NextGadget(int32 Step);
	void ChooseWay(int32 Way);
	/** While the dial is in hand, sideways input turns it. Returns true when it used the input. */
	bool DialInput(FVector2D Stick);
	void LeaveDial() { bDialling = false; }

	// What the screen shows.
	bool IsDialling() const { return bDialling; }
	bool IsOutside() const;
	bool IsOver() const;
	/** Seconds since the last job ended; the screen fades on it. */
	float OverFor() const { return EndedFor; }
	const nr::Heist* Rules() const { return Game.Get(); }
	FString Prompt() const;
	FString Goal() const;
	FString Message;
	float MessageLeft = 0.f;
	bool bMessageUrgent = false;
	int32 Slot = 0;
	int32 Night = 1, TotalCash = 0;

	static FVector ToWorld(float X, float Y, float Z = 0.f) { return FVector(X, -Y, Z) * 100.f; }

protected:
	virtual void BeginPlay() override;

private:
	void StartNight();
	void FindParts();
	void Read(const nr::Cue& C);
	void Say(const FString& Text, float Seconds = 5.f, bool bUrgent = false);
	void ShowGuards(float Dt);
	void ShowGadgets();
	void ShowRoom(float Dt);
	void Swing(FName Id, float Goal, float Rate = 5.f);
	void PutPlayer(const FVector& Feet, float Yaw, bool bFree);

	TUniquePtr<nr::Heist> Game;
	TWeakObjectPtr<ANRThief> Thief;
	TMap<FName, FNRMover> Movers;
	TArray<TWeakObjectPtr<AActor>> Lamps[3];
	TArray<TWeakObjectPtr<AActor>> LootActors;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<ANRGuardActor>> People;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<AActor>> Lying;
	TMap<int32, FVector> LastAt;
	TMap<int32, float> Fuses; // thrown things go off after a moment
	bool bDialling = false;
	float TurnWait = 0.f, TurnHeld = 0.f, DialShown = 0.f, EndedFor = -1.f;
};
