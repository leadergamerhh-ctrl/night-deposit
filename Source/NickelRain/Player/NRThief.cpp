#include "Player/NRThief.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Heist/NRHeistDirector.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Player/NRSettings.h"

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

	auto InHand = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Camera);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetVisibility(false);
		return C;
	};
	Right = InHand(TEXT("RightHand"));
	Left = InHand(TEXT("LeftHand"));
	Held = InHand(TEXT("Held"));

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
	auto Make = [this](const FString& Name, EInputActionValueType Type)
	{
		UInputAction* A = NewObject<UInputAction>(this, FName(*(TEXT("IA_") + Name)));
		A->ValueType = Type;
		return A;
	};
	MoveAction = Make(TEXT("Move"), EInputActionValueType::Axis2D);
	LookAction = Make(TEXT("Look"), EInputActionValueType::Axis2D);
	StickAction = Make(TEXT("LookStick"), EInputActionValueType::Axis2D);
	for (int32 K = 4; K < UNRSettings::AllKeys().Num(); ++K) // the first four are the walking directions
	{
		const FName Name = UNRSettings::AllKeys()[K].Name;
		Actions.Add(Name, Make(Name.ToString(), EInputActionValueType::Boolean));
	}
	for (const TCHAR* Name : {TEXT("Prev"), TEXT("Slot1"), TEXT("Slot2"), TEXT("Slot3"), TEXT("Slot4")}) Actions.Add(Name, Make(Name, EInputActionValueType::Boolean));
	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_Thief"));
	MapKeys();
}

void ANRThief::MapKeys()
{
	const UNRSettings& S = UNRSettings::Get();
	Mapping->UnmapAll();
	// A key gives a value on X; swizzling moves it to Y (forward).
	auto Walk = [&](const TCHAR* Name, bool bForward, bool bNegate)
	{
		FEnhancedActionKeyMapping& Map = Mapping->MapKey(MoveAction, S.KeyFor(Name));
		if (bNegate) Map.Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
		if (bForward) Map.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Mapping));
	};
	Walk(TEXT("Forward"), true, false);
	Walk(TEXT("Back"), true, true);
	Walk(TEXT("Right"), false, false);
	Walk(TEXT("Left"), false, true);
	Mapping->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Mapping));
	Mapping->MapKey(LookAction, EKeys::Mouse2D);
	Mapping->MapKey(StickAction, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Mapping));
	for (const FNRKey& K : UNRSettings::AllKeys())
		if (const TObjectPtr<UInputAction>* A = Actions.Find(K.Name))
		{
			Mapping->MapKey(*A, S.KeyFor(K.Name));
			if (K.Pad.IsValid()) Mapping->MapKey(*A, K.Pad);
		}
	Mapping->MapKey(Actions[TEXT("Next")], EKeys::MouseScrollDown);
	Mapping->MapKey(Actions[TEXT("Prev")], EKeys::MouseScrollUp);
	Mapping->MapKey(Actions[TEXT("Prev")], EKeys::Gamepad_LeftShoulder);
	Mapping->MapKey(Actions[TEXT("Slot1")], EKeys::One);
	Mapping->MapKey(Actions[TEXT("Slot2")], EKeys::Two);
	Mapping->MapKey(Actions[TEXT("Slot3")], EKeys::Three);
	Mapping->MapKey(Actions[TEXT("Slot4")], EKeys::Four);
}

void ANRThief::RemapKeys()
{
	if (!Mapping) return;
	MapKeys();
	PawnClientRestart();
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
	for (const auto& A : Actions)
	{
		E->BindAction(A.Value, ETriggerEvent::Started, this, &ANRThief::Act);
		E->BindAction(A.Value, ETriggerEvent::Completed, this, &ANRThief::ActEnded);
	}
}

ANRHeistDirector* ANRThief::Heist() const { return ANRHeistDirector::Get(GetWorld()); }

void ANRThief::Act(const FInputActionInstance& Instance)
{
	const FName* Name = Actions.FindKey(const_cast<UInputAction*>(Instance.GetSourceAction()));
	if (!Name) return;
	const UNRSettings& S = UNRSettings::Get();
	ANRHeistDirector* H = Heist();
	if (H && !H->IsPlaying()) return;
	if (*Name == TEXT("Run")) SetSprinting(S.bHoldToRun || !bSprinting);
	else if (*Name == TEXT("Jump")) { if (!H) PressJump(); } // nothing in the shop is worth climbing
	else if (*Name == TEXT("Sneak"))
	{
		if (H) H->Sneak(S.bHoldToSneak || !H->IsSneaking());
		else if (!S.bHoldToSneak && GetCharacterMovement()->IsCrouching()) UnCrouch();
		else Crouch();
	}
	else if (!H) return;
	else if (*Name == TEXT("Use")) H->UsePressed();
	else if (*Name == TEXT("Gadget")) H->ThrowGadget();
	else if (*Name == TEXT("Next")) H->NextGadget(1);
	else if (*Name == TEXT("Prev")) H->NextGadget(-1);
	else if (*Name == TEXT("Hit")) H->Hit();
	else if (*Name == TEXT("Block")) H->SetBlock(true);
	else if (*Name == TEXT("Shove")) H->Shove();
	else if (*Name == TEXT("Gun")) H->DrawGun();
	else for (int32 K = 1; K <= 4; ++K) if (*Name == FName(*FString::Printf(TEXT("Slot%d"), K))) H->PickSlot(K - 1);
}

void ANRThief::ActEnded(const FInputActionInstance& Instance)
{
	const FName* Name = Actions.FindKey(const_cast<UInputAction*>(Instance.GetSourceAction()));
	if (!Name) return;
	const UNRSettings& S = UNRSettings::Get();
	ANRHeistDirector* H = Heist();
	if (*Name == TEXT("Run")) { if (S.bHoldToRun) SetSprinting(false); }
	else if (*Name == TEXT("Jump")) StopJumping();
	else if (*Name == TEXT("Sneak")) { if (S.bHoldToSneak) { if (H) H->Sneak(false); else UnCrouch(); } }
	else if (!H) return;
	else if (*Name == TEXT("Use")) H->UseReleased();
	else if (*Name == TEXT("Block")) H->SetBlock(false);
}

void ANRThief::ReleaseAll()
{
	SetSprinting(false);
	Wish = FVector2D::ZeroVector;
	if (ANRHeistDirector* H = Heist()) { H->UseReleased(); H->SetBlock(false); }
}

void ANRThief::Move(const FInputActionValue& Value)
{
	const FVector2D V = Value.Get<FVector2D>();
	Wish = V;
	if (bRidden) return;
	const FRotationMatrix Facing(FRotator(0.f, GetControlRotation().Yaw, 0.f));
	AddMovementInput(Facing.GetUnitAxis(EAxis::X), V.Y);
	AddMovementInput(Facing.GetUnitAxis(EAxis::Y), V.X);
}

FVector2D ANRThief::TakeWish()
{
	const FVector2D W = Wish.GetClampedToMaxSize(1.0);
	Wish = FVector2D::ZeroVector;
	return W;
}

void ANRThief::ApplyLook(FVector2D Amount)
{
	const ANRHeistDirector* H = Heist();
	if (bLean || (H && !H->IsPlaying())) return;
	const UNRSettings& S = UNRSettings::Get();
	AddControllerYawInput(Amount.X * S.LookSpeed);
	AddControllerPitchInput(Amount.Y * S.LookSpeed * (S.bInvertY ? 1.f : -1.f));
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

void ANRThief::LookTowards(float Yaw, float Pitch)
{
	if (GetController()) GetController()->SetControlRotation(FRotator(Pitch, Yaw, 0.f));
}

void ANRThief::LimitLook(float Yaw, float Range, float LowPitch, float HighPitch)
{
	if (!GetController()) return;
	const FRotator R = GetControlRotation();
	const float Off = FMath::FindDeltaAngleDegrees(Yaw, float(R.Yaw)), Up = FRotator::NormalizeAxis(float(R.Pitch));
	LookTowards(Range >= 180.f ? float(R.Yaw) : Yaw + FMath::Clamp(Off, -Range, Range), FMath::Clamp(Up, LowPitch, HighPitch));
}

void ANRThief::SetSprinting(bool bOn)
{
	bSprinting = bOn;
	if (bOn && !bRidden) UnCrouch();
}

void ANRThief::Jolt(float Strength)
{
	if (UNRSettings::Get().bHeadMotion) JoltLeft = FMath::Max(JoltLeft, Strength);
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

void ANRThief::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bRidden) return; // the director calls Ride once the rules have moved the body
	UCharacterMovementComponent* M = GetCharacterMovement();
	CoyoteLeft = FMath::Max(0.f, CoyoteLeft - Dt);
	BufferLeft = FMath::Max(0.f, BufferLeft - Dt);
	if (BufferLeft > 0.f && M->IsMovingOnGround() && !M->IsCrouching()) Jump();

	// Sprint only forwards, and ease between speeds.
	const FVector Flat = GetVelocity().GetSafeNormal2D();
	const bool bForward = FVector::DotProduct(Flat, GetActorForwardVector()) > 0.4;
	M->MaxWalkSpeed = FMath::FInterpTo(M->MaxWalkSpeed, bSprinting && bForward ? SprintSpeed : WalkSpeed, Dt, 8.f);
	EyeOffset = FMath::FInterpTo(EyeOffset, 0.f, Dt, 11.f);
	LandDip = FMath::FInterpTo(LandDip, 0.f, Dt, 9.f);
	PlaceCamera(M->IsMovingOnGround() ? float(GetVelocity().Size2D()) / 100.f : 0.f, (M->IsCrouching() ? SneakingEye : StandingEye) + EyeOffset, Dt);
}

void ANRThief::Ride(const FVector& Eye, float Speed, float Dt)
{
	if (!bRidden)
	{
		bRidden = true;
		GetCharacterMovement()->DisableMovement();
		SetActorEnableCollision(false);
	}
	SetActorLocation(Eye - FVector(0.f, 0.f, StandingEye), false, nullptr, ETeleportType::TeleportPhysics);
	PlaceCamera(Speed, StandingEye, Dt);
	PlaceHands(Speed, Dt);
}

void ANRThief::PlaceCamera(float Speed, float EyeZ, float Dt)
{
	const UNRSettings& S = UNRSettings::Get();
	const float Head = S.bHeadMotion ? 1.f : 0.f;
	JoltLeft = FMath::Max(0.f, JoltLeft - Dt * 2.4f);
	const float Knock = JoltLeft * JoltLeft * 3.f, Beat = GetWorld()->GetTimeSeconds() * 41.f;
	const bool bWasLeft = StridePhase > UE_PI;
	StridePhase = FMath::Fmod(StridePhase + Speed * Dt * 1.6f, 2.f * UE_PI);
	bStep |= bWasLeft != (StridePhase > UE_PI);
	const float Weight = FMath::Clamp(Speed * 100.f / SprintSpeed, 0.f, 1.f) * Head;
	const float Bob = FMath::Sin(StridePhase * 2.f) * 1.6f * Weight;
	const float Sway = FMath::Sin(StridePhase) * 1.1f * Weight;
	Camera->SetRelativeLocation(FVector(0.f, Sway + FMath::Sin(Beat) * Knock, EyeZ + Bob - LandDip * Head + FMath::Sin(Beat * 1.3f) * Knock));

	LeanAmount = FMath::FInterpTo(LeanAmount, bLean ? 1.f : 0.f, Dt, 7.f);
	const bool bLeaning = LeanAmount > .002f;
	Camera->bUsePawnControlRotation = !bLeaning;
	if (bLeaning)
		Camera->SetWorldLocationAndRotation(FMath::Lerp(Camera->GetComponentLocation(), LeanEye, double(LeanAmount)),
			FQuat::Slerp(GetControlRotation().Quaternion(), LeanLook.Quaternion(), LeanAmount));
	Camera->SetFieldOfView(S.FieldOfView - LeanAmount * 32.f);
}

void ANRThief::SetEyes(float Stops)
{
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = Stops;
}

void ANRThief::Hold(UStaticMesh* Item, UStaticMesh* RightHand, UStaticMesh* LeftHand, bool bGun)
{
	Held->SetStaticMesh(Item);
	Right->SetStaticMesh(RightHand);
	Left->SetStaticMesh(LeftHand);
	bHoldsGun = bGun;
}

void ANRThief::Motion(EMotion M)
{
	if (M == EMotion::Punch) { PunchLeft = 1.f; bLeftPunch = !bLeftPunch; }
	else if (M == EMotion::Shove) ShoveLeft = 1.f;
	else if (M == EMotion::Throw) ThrowLeft = 1.f;
	else KickLeft = 1.f;
}

void ANRThief::PlaceHands(float Speed, float Dt)
{
	PunchLeft = FMath::Max(0.f, PunchLeft - Dt * 3.1f);
	ShoveLeft = FMath::Max(0.f, ShoveLeft - Dt * 2.6f);
	ThrowLeft = FMath::Max(0.f, ThrowLeft - Dt * 3.f);
	KickLeft = FMath::Max(0.f, KickLeft - Dt * 5.f);
	Shown = FMath::FInterpTo(Shown, bHands ? 1.f : 0.f, Dt, 8.f);
	Guard = FMath::FInterpTo(Guard, bGuarding ? 1.f : 0.f, Dt, 18.f);
	Fight = FMath::FInterpTo(Fight, bFighting ? 1.f : 0.f, Dt, 6.f);
	const bool bAny = Shown > .02f;
	for (UStaticMeshComponent* C : {Right.Get(), Left.Get(), Held.Get()}) C->SetVisibility(bAny);
	if (!bAny) return;

	auto Arc = [](float LeftOver) { return LeftOver > 0.f ? FMath::Sin(FMath::Pow(1.f - LeftOver, .6f) * UE_PI) : 0.f; }; // out fast, back slowly
	const float Punch = Arc(PunchLeft), Push = Arc(ShoveLeft), Stride = FMath::Min(1.f, Speed / 2.f);
	const float Sway = FMath::Cos(StridePhase) * 1.2f * Stride, Drop = FMath::Abs(FMath::Sin(StridePhase)) * 1.4f * Stride + (1.f - Shown) * 50.f;
	for (const bool bLeft : {false, true})
	{
		const float Side = bLeft ? -1.f : 1.f, Jab = bLeft == bLeftPunch ? Punch : 0.f, Up = FMath::Max3(Guard, Punch, Push);
		const float Raised = FMath::Max(!bLeft && Held->GetStaticMesh() ? 1.f : Fight, Up);
		const float Toss = bLeft ? 0.f : ThrowLeft, Kick = bLeft ? 0.f : KickLeft;
		// Ahead, right and up from the eye, in centimetres
		const FVector At(40.f + Jab * 30.f - Guard * 4.f + Push * 22.f + FMath::Sin(Toss * UE_PI) * 22.f - Kick * 6.f,
			Side * (20.f - Jab * 15.f - Guard * 7.f - Push * 6.f) + Sway, -20.f - (1.f - Raised) * 31.f + Jab * 10.f + Guard * 10.f + Push * 7.f - Toss * 8.f - Drop);
		const FRotator Turn(FMath::RadiansToDegrees(.34f - Jab * .3f + Guard * .62f + Kick * .35f), FMath::RadiansToDegrees(-Side * (.2f + Guard * .55f - Jab * .1f)),
			FMath::RadiansToDegrees(Side * (Guard * .5f - Jab * .6f)));
		const FTransform Arm(Turn, At);
		// The hand meshes point away from the viewer along Blender's +Y, which is -Y here; props point along Blender's -Y.
		const float Roll = bLeft || !Held->GetStaticMesh() ? 0.f : bHoldsGun ? -1.5f : 2.6f;
		(bLeft ? Left : Right)->SetRelativeTransform(FTransform(FQuat(FVector::XAxisVector, Roll) * FQuat(FVector::ZAxisVector, UE_HALF_PI), FVector::ZeroVector, FVector(Side, 1.f, 1.f)) * Arm);
		if (bLeft || !Held->GetStaticMesh()) continue;
		const FBoxSphereBounds Size = Held->GetStaticMesh()->GetBounds();
		const float Scale = bHoldsGun ? 1.f : FMath::Min(1.f, 6.5f / FMath::Max(.1f, float(Size.BoxExtent.GetMax())));
		const FQuat Facing(FVector::ZAxisVector, -UE_HALF_PI);
		const FVector Grip = bHoldsGun ? FVector(8.5f, -.6f, 2.2f) : FVector(8.2f, 0.f, 5.2f) - Facing.RotateVector(Size.Origin) * Scale;
		Held->SetRelativeTransform(FTransform(Facing, Grip, FVector(Scale)) * Arm);
	}
}
