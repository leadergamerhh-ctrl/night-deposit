#include "Heist/NRGuardActor.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/SkeletalMesh.h"

namespace
{
	// Speeds the walk and run were animated at; playing them at any other rate makes the feet slide.
	constexpr float WalkPace = 1.35f, RunPace = 3.4f;
	// The figures face -Y in Blender, which arrives as +Y here.
	constexpr float MeshYaw = -90.f;
}

ANRGuardActor::ANRGuardActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Feet")));
	Body->SetupAttachment(GetRootComponent());
	Body->SetRelativeRotation(FRotator(0.f, MeshYaw, 0.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the rules keep people apart
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Torch = CreateDefaultSubobject<USpotLightComponent>(TEXT("Torch"));
	Torch->SetupAttachment(GetRootComponent());
	Torch->SetRelativeLocation(FVector(35.f, 22.f, 115.f));
	Torch->SetRelativeRotation(FRotator(-7.f, 0.f, 0.f));
	Torch->SetOuterConeAngle(24.f);
	Torch->SetInnerConeAngle(9.f);
	Torch->SetAttenuationRadius(1100.f);
	Torch->SetIntensity(0.f);
	Torch->SetLightColor(FLinearColor(1.f, 0.86f, 0.66f));
}

void ANRGuardActor::Dress(USkeletalMesh* Mesh, const TMap<FName, TObjectPtr<UAnimSequence>>& InMoves)
{
	Moves = InMoves;
	if (Mesh) Body->SetSkeletalMeshAsset(Mesh);
	Body->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	Play(TEXT("Idle"), 1.f);
}

void ANRGuardActor::Show(const FVector& At, float Yaw, float Speed, FName Wanted, bool bTorch, float Dt)
{
	const FRotator Facing(0.f, Yaw, 0.f);
	SetActorLocationAndRotation(At, bPlaced ? FMath::RInterpTo(GetActorRotation(), Facing, Dt, 12.f) : Facing);
	bPlaced = true;
	Torch->SetIntensity(FMath::FInterpTo(Torch->Intensity, bTorch ? 9000.f : 0.f, Dt, 9.f));
	if (Wanted.IsNone()) // no special motion: legs follow the speed
	{
		if (Speed > 2.2f) Play(TEXT("Run"), Speed / RunPace);
		else if (Speed > 0.15f) Play(TEXT("Walk"), FMath::Clamp(Speed / WalkPace, 0.5f, 1.9f));
		else Play(TEXT("Idle"), 1.f);
	}
	else Play(Wanted, 1.f);
}

void ANRGuardActor::Play(FName Move, float Rate)
{
	const TObjectPtr<UAnimSequence>* Found = Moves.Find(Move);
	if (!Found || !*Found) return;
	if (Move != Now)
	{
		Now = Move;
		const bool bOnce = Move == TEXT("KnockedOut") || Move == TEXT("Punch") || Move == TEXT("HitReact");
		Body->PlayAnimation(*Found, !bOnce);
	}
	Body->SetPlayRate(Rate);
}
