#include "Heist/NRGuardActor.h"
#include "Animation/AnimSequence.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/SkeletalMesh.h"

namespace NRGuard
{
	// Speeds the walk and run were animated at; playing them at any other rate makes the feet slide.
	constexpr float WalkPace = 1.32f, RunPace = 3.6f;
	// The figures face -Y in Blender, which arrives as +Y here.
	constexpr float MeshYaw = -90.f;
	constexpr float BlowAt = .42f; // how far into the Punch motion the fist lands
	constexpr float TorchPower = 9000.f;
}

ANRGuardActor::ANRGuardActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Feet")));
	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
	Body->SetRelativeRotation(FRotator(0.f, NRGuard::MeshYaw, 0.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the rules keep people apart
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Skin = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Skin"));
	Skin->SetupAttachment(GetRootComponent());
	Skin->SetRelativeRotation(FRotator(0.f, NRGuard::MeshYaw, 0.f));
	Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
	if (Mesh)
	{
		Body->SetSkeletalMeshAsset(Mesh);
		Skin->SetSkinnedAssetAndUpdate(Mesh);
	}
	Body->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	Body->SetVisibility(!bEase);
	Skin->SetVisibility(bEase);
	Play(TEXT("Idle"), 1.f);
}

void ANRGuardActor::Show(const FVector& At, float Yaw, float Speed, FName Wanted, bool bTorch, float Dt)
{
	const FRotator Facing(0.f, Yaw, 0.f);
	SetActorLocationAndRotation(At, bPlaced ? FMath::RInterpTo(GetActorRotation(), Facing, Dt, 12.f) : Facing);
	bPlaced = true;
	Torch->SetIntensity(FMath::FInterpTo(Torch->Intensity, bTorch ? NRGuard::TorchPower : 0.f, Dt, 9.f));
	if (!Wanted.IsNone()) Play(Wanted, 1.f);
	else if (Speed > 2.2f) Play(TEXT("Run"), Speed / NRGuard::RunPace); // no special motion: legs follow the speed
	else if (Speed > .15f) Play(TEXT("Walk"), FMath::Clamp(Speed / NRGuard::WalkPace, .5f, 1.9f));
	else Play(TEXT("Idle"), 1.f);
	if (bEase) Ease(Dt);
}

void ANRGuardActor::Play(FName Move, float Rate)
{
	const TObjectPtr<UAnimSequence>* Found = Moves.Find(Move);
	if (!Found || !*Found) return;
	const bool bPunch = Move == TEXT("Punch");
	if (Move != Now || bAgain)
	{
		const bool bSudden = bPunch || Move == TEXT("HitReact"), bOnce = bSudden || Move == TEXT("KnockedOut");
		if (!Now.IsNone()) From = Skin->BoneSpaceTransforms;
		EaseLeft = EaseFor = bSudden ? .07f : .22f;
		Now = Move;
		bAgain = false;
		Body->PlayAnimation(*Found, !bOnce);
	}
	Body->SetPlayRate(bPunch ? (*Found)->GetPlayLength() * NRGuard::BlowAt / FMath::Max(.1f, WindUp) : Rate);
}

/** Copies the played pose to the visible body, mixed with the pose he had when the motion changed. */
void ANRGuardActor::Ease(float Dt)
{
	const TArray<FTransform> Pose = Body->GetBoneSpaceTransforms();
	if (Pose.Num() == 0 || Pose.Num() != Skin->BoneSpaceTransforms.Num()) return;
	EaseLeft = FMath::Max(0.f, EaseLeft - Dt);
	const float K = From.Num() == Pose.Num() ? FMath::SmoothStep(0.f, 1.f, 1.f - EaseLeft / EaseFor) : 1.f;
	for (int32 B = 0; B < Pose.Num(); ++B)
	{
		Skin->BoneSpaceTransforms[B] = Pose[B];
		if (K < 1.f) Skin->BoneSpaceTransforms[B].Blend(From[B], Pose[B], K);
	}
	Skin->RefreshBoneTransforms(nullptr);
}
