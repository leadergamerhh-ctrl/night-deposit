#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NRThief.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UStaticMesh;
class UStaticMeshComponent;
struct FInputActionInstance;
struct FInputActionValue;
class ANRHeistDirector;

/**
 * Wren Calloway: first-person movement with forgiving jumps and a camera that never snaps.
 * During a job the tested rules move the body, wall by wall as in every other version; this class then only reports what
 * the player wants, and carries the camera and the hands.
 */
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

	void SetSprinting(bool bOn);
	bool WantsRun() const { return bSprinting; }
	void PressJump();
	/** A knock to the head, 0 to 1. */
	void Jolt(float Strength);
	/** Lets go of everything, for when a menu opens. */
	void ReleaseAll();
	/** After a key changed in the options. */
	void RemapKeys();

	// ---- during a job ----
	/** Where the player pushes, X right and Y ahead, since the last call. */
	FVector2D TakeWish();
	/** Puts the eyes at a place. Speed is in metres a second and drives the head and the hands. */
	void Ride(const FVector& Eye, float Speed, float Dt);
	/** True once for each footfall. */
	bool TookStep() { const bool B = bStep; bStep = false; return B; }
	/** Exposure in stops: eyes get used to the dark. */
	void SetEyes(float Stops);
	void LookTowards(float Yaw, float Pitch);
	/** Keeps the look within Range degrees of Yaw. A Range of 180 or more leaves it free. */
	void LimitLook(float Yaw, float Range, float LowPitch, float HighPitch);
	/** Leans to the safe dial and back. */
	void LeanTo(const FVector& Eye, const FRotator& Look) { LeanEye = Eye; LeanLook = Look; bLean = true; }
	void LeanBack() { bLean = false; }
	bool IsLeaning() const { return bLean; }
	void Hold(UStaticMesh* Item, UStaticMesh* RightHand, UStaticMesh* LeftHand, bool bGun);
	enum class EMotion : uint8 { Punch, Shove, Throw, Kick };
	void Motion(EMotion M);
	/** Hands up to block, close to a fight, or put away. */
	void SetHands(bool bShown, bool bGuard, bool bFight) { bHands = bShown; bGuarding = bGuard; bFighting = bFight; }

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
	void MapKeys();
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void LookStick(const FInputActionValue& Value);
	void ApplyLook(FVector2D Amount);
	void Act(const FInputActionInstance& Instance);
	void ActEnded(const FInputActionInstance& Instance);
	void PlaceCamera(float Speed, float EyeZ, float Dt);
	void PlaceHands(float Speed, float Dt);
	ANRHeistDirector* Heist() const;

	UPROPERTY(VisibleAnywhere, Category = "Body") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, Category = "Body") TObjectPtr<UStaticMeshComponent> Right;
	UPROPERTY(VisibleAnywhere, Category = "Body") TObjectPtr<UStaticMeshComponent> Left;
	UPROPERTY(VisibleAnywhere, Category = "Body") TObjectPtr<UStaticMeshComponent> Held;
	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> StickAction;
	/** Everything that is a single press, by name. The names are those in UNRSettings::AllKeys, and a few with fixed keys. */
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UInputAction>> Actions;

	FVector2D Wish = FVector2D::ZeroVector;
	FVector LeanEye = FVector::ZeroVector;
	FRotator LeanLook = FRotator::ZeroRotator;
	float LeanAmount = 0.f;
	float JoltLeft = 0.f;
	float EyeOffset = 0.f;      // smooths crouching and standing
	float LandDip = 0.f;
	float StridePhase = 0.f;
	float CoyoteLeft = 0.f;
	float BufferLeft = 0.f;
	// Hands: each runs from 1 to 0 as its motion plays, or eases between 0 and 1
	float PunchLeft = 0.f, ShoveLeft = 0.f, ThrowLeft = 0.f, KickLeft = 0.f, Shown = 0.f, Guard = 0.f, Fight = 0.f;
	bool bStep = false, bHands = false, bGuarding = false, bFighting = false, bLeftPunch = false, bHoldsGun = false;
	bool bRidden = false, bLean = false;
	bool bSprinting = false;
	bool bJumpedSinceGround = false;
};
