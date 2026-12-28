#include "Player/NRThief.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	constexpr float StandingEye = 74.f; // above the capsule centre: 1.62 m from the ground
	constexpr float SneakingEye = 42.f;
}

ANRThief::ANRThief()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
	bUseControllerRotationYaw = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, StandingEye));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(90.f);

	UCharacterMovementComponent* M = GetCharacterMovement();
	M->bRunPhysicsWithNoController = true; // lets automated tests drive the body
	M->NavAgentProps.bCanCrouch = true;
	M->SetCrouchedHalfHeight(56.f);
	M->MaxWalkSpeed = WalkSpeed;
	M->MaxWalkSpeedCrouched = SneakSpeed;
	M->MaxAcceleration = 2200.f;
	M->BrakingDecelerationWalking = 1500.f;
	M->GroundFriction = 7.f;
	M->GravityScale = 1.45f;  // a heavy coat: quick up, quicker down
	M->JumpZVelocity = 470.f;
	M->AirControl = 0.28f;
	M->MaxStepHeight = 42.f;
}

void ANRThief::BuildInput()
{
	if (Mapping) return;
	auto Make = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* A = NewObject<UInputAction>(this, Name);
		A->ValueType = Type;
		return A;
	};
	MoveAction = Make(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction = Make(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	StickAction = Make(TEXT("IA_LookStick"), EInputActionValueType::Axis2D);
	JumpAction = Make(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	SprintAction = Make(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	SneakAction = Make(TEXT("IA_Sneak"), EInputActionValueType::Boolean);

	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Thief"));
	// A key gives a value on X; swizzling moves it to Y (forward).
	auto Key = [this](FKey K, bool bForward, bool bNegate)
	{
		FEnhancedActionKeyMapping& Map = Mapping->MapKey(MoveAction, K);
		if (bNegate) Map.Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
		if (bForward) Map.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Mapping));
	};
	Key(EKeys::W, true, false);
	Key(EKeys::S, true, true);
	Key(EKeys::D, false, false);
	Key(EKeys::A, false, true);
	Mapping->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Mapping));
	Mapping->MapKey(LookAction, EKeys::Mouse2D);
	Mapping->MapKey(StickAction, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Mapping));
	Mapping->MapKey(JumpAction, EKeys::SpaceBar);
	Mapping->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	Mapping->MapKey(SprintAction, EKeys::LeftShift);
	Mapping->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
	Mapping->MapKey(SneakAction, EKeys::C);
	Mapping->MapKey(SneakAction, EKeys::Gamepad_FaceButton_Right);
}

void ANRThief::PawnClientRestart()
{
	Super::PawnClientRestart();
	BuildInput();
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
		if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Sub->RemoveMappingContext(Mapping);
			Sub->AddMappingContext(Mapping, 0);
		}
}

void ANRThief::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	BuildInput();
	UEnhancedInputComponent* E = CastChecked<UEnhancedInputComponent>(Input);
	E->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANRThief::Move);
	E->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANRThief::Look);
	E->BindAction(StickAction, ETriggerEvent::Triggered, this, &ANRThief::LookStick);
	E->BindAction(JumpAction, ETriggerEvent::Started, this, &ANRThief::PressJump);
	E->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	E->BindAction(SprintAction, ETriggerEvent::Started, this, &ANRThief::SprintOn);
	E->BindAction(SprintAction, ETriggerEvent::Completed, this, &ANRThief::SprintOff);
	E->BindAction(SneakAction, ETriggerEvent::Started, this, &ANRThief::SneakPressed);
	E->BindAction(SneakAction, ETriggerEvent::Completed, this, &ANRThief::SneakReleased);
}

void ANRThief::Move(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	const FRotationMatrix Facing(FRotator(0.f, GetControlRotation().Yaw, 0.f));
	AddMovementInput(Facing.GetUnitAxis(EAxis::X), V.Y);
	AddMovementInput(Facing.GetUnitAxis(EAxis::Y), V.X);
}

void ANRThief::ApplyLook(FVector2D Amount)
{
	AddControllerYawInput(Amount.X * LookSensitivity);
	AddControllerPitchInput(Amount.Y * LookSensitivity * (bInvertY ? 1.f : -1.f));
}

void ANRThief::Look(const FInputActionValue& Value)
{
	ApplyLook(Value.Get<FVector2D>() * 0.6f);
}

void ANRThief::LookStick(const FInputActionValue& Value)
{
	FVector2D V = Value.Get<FVector2D>();
	V *= V.Size(); // gentle near the centre, fast at the edge
	ApplyLook(V * 75.f * GetWorld()->GetDeltaSeconds());
}

void ANRThief::SprintOn() { SetSprinting(true); }
void ANRThief::SprintOff() { SetSprinting(false); }

void ANRThief::SetSprinting(bool bOn)
{
	bSprinting = bOn;
	if (bOn) UnCrouch();
}

void ANRThief::SneakPressed()
{
	if (bToggleSneak && GetCharacterMovement()->IsCrouching()) UnCrouch(); else Crouch();
}

void ANRThief::SneakReleased()
{
	if (!bToggleSneak) UnCrouch();
}

void ANRThief::PressJump()
{
	BufferLeft = JumpBuffer;
	if (GetCharacterMovement()->IsCrouching()) UnCrouch();
	Jump();
}

bool ANRThief::CanJumpInternal_Implementation() const
{
	return Super::CanJumpInternal_Implementation() || (CoyoteLeft > 0.f && !bJumpedSinceGround && !IsCrouched());
}

void ANRThief::Falling()
{
	Super::Falling();
	if (!bJumpedSinceGround) CoyoteLeft = CoyoteTime;
}

void ANRThief::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	bJumpedSinceGround = true;
	CoyoteLeft = BufferLeft = 0.f;
}

void ANRThief::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	bJumpedSinceGround = false;
	CoyoteLeft = 0.f;
	LandDip = FMath::Clamp(-GetVelocity().Z * 0.014f, 0.f, 14.f);
}

void ANRThief::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	// The capsule centre just dropped; keep the eye where it was and let Tick ease it down.
	EyeOffset += HalfHeightAdjust + (StandingEye - SneakingEye);
}

void ANRThief::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	EyeOffset -= HalfHeightAdjust + (StandingEye - SneakingEye);
}

float ANRThief::FootstepLoudness() const
{
	const UCharacterMovementComponent* M = GetCharacterMovement();
	if (!M->IsMovingOnGround()) return 0.f;
	const float Speed = GetVelocity().Size2D() / 100.f;
	return Speed * (M->IsCrouching() ? 0.8f : bSprinting ? 2.6f : 1.8f);
}

void ANRThief::Tick(float Dt)
{
	Super::Tick(Dt);
	UCharacterMovementComponent* M = GetCharacterMovement();
	CoyoteLeft = FMath::Max(0.f, CoyoteLeft - Dt);
	BufferLeft = FMath::Max(0.f, BufferLeft - Dt);
	if (BufferLeft > 0.f && M->IsMovingOnGround() && !M->IsCrouching()) Jump();

	// Sprint only forwards, and ease between speeds.
	const FVector Flat = GetVelocity().GetSafeNormal2D();
	const bool bForward = FVector::DotProduct(Flat, GetActorForwardVector()) > 0.4f;
	M->MaxWalkSpeed = FMath::FInterpTo(M->MaxWalkSpeed, bSprinting && bForward ? SprintSpeed : WalkSpeed, Dt, 8.f);

	EyeOffset = FMath::FInterpTo(EyeOffset, 0.f, Dt, 11.f);
	LandDip = FMath::FInterpTo(LandDip, 0.f, Dt, 9.f);
	const float Speed = M->IsMovingOnGround() ? GetVelocity().Size2D() : 0.f;
	StridePhase = FMath::Fmod(StridePhase + Speed * Dt / 75.f * UE_PI, 2.f * UE_PI);
	const float Weight = FMath::Clamp(Speed / SprintSpeed, 0.f, 1.f) * HeadMotion;
	const float Bob = FMath::Sin(StridePhase * 2.f) * 1.6f * Weight;
	const float Sway = FMath::Sin(StridePhase) * 1.1f * Weight;
	Camera->SetRelativeLocation(FVector(0.f, Sway, (M->IsCrouching() ? SneakingEye : StandingEye) + EyeOffset + Bob - LandDip * HeadMotion));
}
