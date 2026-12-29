#pragma once
#include "CoreMinimal.h"
#include "Game/NRGamePart.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include <string>
#include "NRGame.generated.h"

class UCameraComponent;
namespace nrt { struct Sight; }

/** The eye of the whole game. The rules carry the body, so there is nothing here but a camera. The hands hang on it. */
UCLASS()
class NICKELRAIN_API ANRPlayPawn : public APawn
{
	GENERATED_BODY()
public:
	ANRPlayPawn();
	/** Shape: width of the window divided by its height. */
	void Look(const nrt::Sight& Eye, float Shape);
	/** How far the camera opens, in stops. */
	void Expose(float Stops);
	/** The screen adds its moods here (hurt, black and white, wet eye). The exposure belongs to Expose. */
	UPROPERTY(VisibleAnywhere, Category = "View") TObjectPtr<UCameraComponent> Camera;
};

/** Keys in, rules, picture out: once in every picture, in this order. Owns the game (nrg::Flow) and all parts. */
UCLASS()
class NICKELRAIN_API ANRPlayController : public APlayerController
{
	GENERATED_BODY()
public:
	ANRPlayController();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PlayerTick(float Dt) override;

	nrg::Flow& Game() { return *Flow; }
	const FNRParts& All() const { return Parts; }
	/** A name of Unreal's key list, for example "Gamepad_LeftShoulder". Remembered, so it is cheap. */
	const FKey& KeyOf(const std::string& Name) const;
	/** The key that went down in this picture, or an invalid one: for the page where keys are changed. */
	FKey Pressed() const;
	/** Pictures per second, over the last half second. */
	float Pictures() const { return Rate; }
	/** Saves and leaves. */
	void Quit();

private:
	TSharedPtr<nrg::Flow> Flow;
	FNRParts Parts;
	UPROPERTY() TObjectPtr<ANRTown> Town;
	UPROPERTY() TObjectPtr<ANRPeople> People;
	UPROPERTY() TObjectPtr<ANRHands> Hands;
	UPROPERTY() TObjectPtr<ANRFx> Fx;
	UPROPERTY() TObjectPtr<ANRSound> Sound;
	UPROPERTY() TObjectPtr<ANRScreen> Screen;
	mutable TMap<FName, FKey> Names;
	int32 World = -1;
	int32 Limit = -1;
	float LimitBefore = 0.f;
	FDelegateHandle Plug;
	bool bEased = false;
	float Rate = 60.f, Sum = 0.f;
	int32 Count = 0;
	double Told = 0.0;
	bool bMenu = true, bFirst = true;

	void ForEach(TFunctionRef<void(FNRPart&)> Do);
	/** The cursor belongs to a menu, and only there. */
	void Cursor(bool bOn);
	void Save();
};

/** Named by the World Settings of L_PortSorrow and L_TestRoom. */
UCLASS()
class NICKELRAIN_API ANRPlayMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ANRPlayMode();
};
