#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NRThief.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/** Wren Calloway: first-person movement with forgiving jumps and a camera that never snaps. */
UCLASS()
class NICKELRAIN_API ANRThief : public ACharacter
{
	GENERATED_BODY()
public:
	ANRThief();

	UPROPERTY(EditDefaultsOnly, Category = "Move") float WalkSpeed = 330.f;
	UPROPERTY(EditDefaultsOnly, Category = "Move") float SprintSpeed = 570.f;
	UPROPERTY(EditDefaultsOnly, Category = "Move") float SneakSpeed = 165.f;
	/** Seconds after leaving a ledge in which a jump still counts. */
	UPROPERTY(EditDefaultsOnly, Category = "Move") float CoyoteTime = 0.12f;
	/** Seconds before landing in which a jump press is remembered. */
	UPROPERTY(EditDefaultsOnly, Category = "Move") float JumpBuffer = 0.14f;
	UPROPERTY(EditAnywhere, Category = "Camera") float LookSensitivity = 1.f;
	UPROPERTY(EditAnywhere, Category = "Camera") bool bInvertY = false;
	/** 0 turns all head movement off. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = 0, ClampMax = 1)) float HeadMotion = 1.f;
	UPROPERTY(EditAnywhere, Category = "Move") bool bToggleSneak = true;

	void SetSprinting(bool bOn);
	void PressJump();
	/** Current loudness in metres, for guard hearing. */
	float FootstepLoudness() const;

	virtual void Tick(float Dt) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual void PawnClientRestart() override;
	virtual void Falling() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnJumped_Implementation() override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

protected:
	virtual bool CanJumpInternal_Implementation() const override;

private:
	void BuildInput();
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void LookStick(const FInputActionValue& Value);
	void SneakPressed();
	void SneakReleased();
	void SprintOn();
	void SprintOff();
	void ApplyLook(FVector2D Amount);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> StickAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SprintAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SneakAction;

	float EyeOffset = 0.f;      // smooths crouching and standing
	float LandDip = 0.f;
	float StridePhase = 0.f;
	float CoyoteLeft = 0.f;
	float BufferLeft = 0.f;
	bool bSprinting = false;
	bool bJumpedSinceGround = false;
};
