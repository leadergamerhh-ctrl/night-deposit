#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "NRTrialGame.generated.h"

class ANRTrialStreet;
class UCameraComponent;
namespace nrt { class Hands; class Meter; class Viewer; struct Raw; struct Sight; }

/** The eye. The rules carry the body, so there is nothing here but a camera. */
UCLASS()
class NICKELRAIN_API ANRTrialPawn : public APawn
{
	GENERATED_BODY()
public:
	ANRTrialPawn();
	void Show(const nrt::Sight& Eye, float Wide);
	/** How far the camera opens, in stops. */
	void Expose(float Stops);
	UPROPERTY(VisibleAnywhere, Category = "View") TObjectPtr<UCameraComponent> Camera;
};

/** Keys, mouse and controller in, picture out: once in every picture, in this order. */
UCLASS()
class NICKELRAIN_API ANRTrialController : public APlayerController
{
	GENERATED_BODY()
public:
	ANRTrialController();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PlayerTick(float Dt) override;

	// for the screen
	const ANRTrialStreet* Street() const { return Town; }
	const nrt::Hands& Keys() const { return *Hand; }
	const nrt::Meter& Speed() const { return *Clock; }
	bool IsHalted() const { return bHalted; }
	int32 MenuRow() const { return Row; }
	static constexpr int32 MenuRows = 12;
	static constexpr int32 BrightRow = 1; // a line of its own: the Windows compiler refuses two in one inside an exported class
	void MenuLine(int32 K, FString& Label, FString& Value) const;

private:
	UPROPERTY() TObjectPtr<ANRTrialStreet> Town;
	TSharedPtr<nrt::Hands> Hand;
	TSharedPtr<nrt::Meter> Clock;
	TSharedPtr<nrt::Viewer> View;
	struct FRow { FKey Board, Also, Pad; };
	TArray<FRow> Table;
	bool bHalted = false;
	int32 Row = 0;
	double Told = 0.0;

	void Collect(nrt::Raw& Out) const;
	void Halt(bool bOn);
	void Menu();
	void Change(int32 By);
	void Restart();
};

/** Prompts, keys, pause and the line with pictures per second. */
UCLASS()
class NICKELRAIN_API ANRTrialHud : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
private:
	/** Align: 0 from the left, 1 in the middle, 2 from the right. */
	void Line(const FString& Text, float X, float Y, float Size, const FLinearColor& Colour, int32 Align = 0);
};

/** Named by the World Settings of L_TrialStreet. */
UCLASS()
class NICKELRAIN_API ANRTrialGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ANRTrialGameMode();
};
