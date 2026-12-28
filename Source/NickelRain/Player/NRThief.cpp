#include "Player/NRThief.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Heist/NRHeistDirector.h"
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
	Mapping->MapKey(JumpAction, EKeys::Gamepad_LeftShoulder); // the bottom button is Use
	Mapping->MapKey(SprintAction, EKeys::LeftShift);
	Mapping->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
	Mapping->MapKey(SneakAction, EKeys::C);
	Mapping->MapKey(SneakAction, EKeys::Gamepad_FaceButton_Right);

	auto Heisting = [&](const TCHAR* Name, FKey Board, FKey Pad)
	{
		UInputAction* A = Make(*FString::Printf(TEXT("IA_%s"), Name), EInputActionValueType::Boolean);
		HeistActions.Add(FName(Name), A);
		Mapping->MapKey(A, Board);
		if (Pad.IsValid()) Mapping->MapKey(A, Pad);
	};
	Heisting(TEXT("Use"), EKeys::E, EKeys::Gamepad_FaceButton_Bottom);
	Heisting(TEXT("Gadget"), EKeys::G, EKeys::Gamepad_FaceButton_Left);
	Heisting(TEXT("Next"), EKeys::Q, EKeys::Gamepad_RightShoulder);
	Heisting(TEXT("Punch"), EKeys::LeftMouseButton, EKeys::Gamepad_RightTrigger);
	Heisting(TEXT("Block"), EKeys::RightMouseButton, EKeys::Gamepad_LeftTrigger);
	Heisting(TEXT("Shove"), EKeys::F, EKeys::Gamepad_FaceButton_Top);
	Heisting(TEXT("Gun"), EKeys::R, EKeys::Gamepad_DPad_Up);
	Heisting(TEXT("Way1"), EKeys::One, EKeys::Gamepad_DPad_Left);
	Heisting(TEXT("Way2"), EKeys::Two, EKeys::Gamepad_DPad_Down);
	Heisting(TEXT("Way3"), EKeys::Three, EKeys::Gamepad_DPad_Right);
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
	for (const auto& A : HeistActions)
	{
		E->BindAction(A.Value, ETriggerEvent::Started, this, &ANRThief::Act);
		E->BindAction(A.Value, ETriggerEvent::Completed, this, &ANRThief::ActEnded);
	}
}

ANRHeistDirector* ANRThief::Heist() const { return ANRHeistDirector::Get(GetWorld()); }

void ANRThief::Act(const FInputActionInstance& Instance)
{
	ANRHeistDirector* H = Heist();
	const FName* Name = HeistActions.FindKey(const_cast<UInputAction*>(Instance.GetSourceAction()));
	if (!H || !Name) return;
	if (*Name == TEXT("Use")) H->UsePressed();
	else if (*Name == TEXT("Gadget")) H->ThrowGadget();
	else if (*Name == TEXT("Next")) H->NextGadget(1);
	else if (*Name == TEXT("Punch")) H->Punch();
	else if (*Name == TEXT("Block")) H->SetBlock(true);
	else if (*Name == TEXT("Shove")) H->Shove();
	else if (*Name == TEXT("Gun")) H->Shoot();
	else if (*Name == TEXT("Way1")) H->ChooseWay(0);
	else if (*Name == TEXT("Way2")) H->ChooseWay(1);
	else if (*Name == TEXT("Way3")) H->ChooseWay(2);
}

void ANRThief::ActEnded(const FInputActionInstance& Instance)
{
	ANRHeistDirector* H = Heist();
	const FName* Name = HeistActions.FindKey(const_cast<UInputAction*>(Instance.GetSourceAction()));
	if (!H || !Name) return;
	if (*Name == TEXT("Use")) H->UseReleased();
	else if (*Name == TEXT("Block")) H->SetBlock(false);
}

void ANRThief::Move(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	if (ANRHeistDirector* H = Heist()) if (H->DialInput(V)) return; // sideways turns the dial, back lets go of it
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
	JoltLeft = FMath::Max(0.f, JoltLeft - Dt * 2.4f);
	const float Knock = JoltLeft * JoltLeft * 3.f, Beat = GetWorld()->GetTimeSeconds() * 41.f;
	const float Speed = M->IsMovingOnGround() ? GetVelocity().Size2D() : 0.f;
	StridePhase = FMath::Fmod(StridePhase + Speed * Dt / 75.f * UE_PI, 2.f * UE_PI);
	const float Weight = FMath::Clamp(Speed / SprintSpeed, 0.f, 1.f) * HeadMotion;
	const float Bob = FMath::Sin(StridePhase * 2.f) * 1.6f * Weight;
	const float Sway = FMath::Sin(StridePhase) * 1.1f * Weight;
	Camera->SetRelativeLocation(FVector(0.f, Sway + FMath::Sin(Beat) * Knock, (M->IsCrouching() ? SneakingEye : StandingEye) + EyeOffset + Bob - LandDip * HeadMotion + FMath::Sin(Beat * 1.3f) * Knock));
}
