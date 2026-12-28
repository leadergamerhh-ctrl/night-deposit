#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NRHud.generated.h"

/** Everything the player must read during a job, drawn at a size that follows the screen height. */
UCLASS()
class NICKELRAIN_API ANRHud : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	/** Player setting: 0.8 to 1.5. */
	UPROPERTY(EditAnywhere, Category = "Text") float TextScale = 1.f;

private:
	void Line(const FString& Text, float X, float Y, float Size, const FLinearColor& Colour, int32 Align = 0);
};
