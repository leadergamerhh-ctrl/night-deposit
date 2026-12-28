#include "CoreMinimal.h"
#include "Core/NRSafe.h"
#include "Core/NRSave.h"
#include "Core/NRSenses.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Player/NRThief.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRCoreTest, "NickelRain.Core", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRCoreTest::RunTest(const FString&)
{
	nr::GossipNet Net;
	Net.Add(1, 0, 5);
	Net.Add(2, 1, 6);
	Net.Witness(1, nr::EFact::EntrySkylight, 1);
	Net.CutLine(5);
	TestEqual(TEXT("A cut line carries nothing"), Net.Phone(1, 2), 0);
	Net.RepairLine(5);
	TestEqual(TEXT("A live line carries the story"), Net.Phone(1, 2), 1);
	TestTrue(TEXT("The next venue locks its skylights"), Net.Counters(1).count(nr::ECounter::LockedSkylights) == 1);
	nr::SaveGame Game, Back;
	Game.Cash = 40;
	TestTrue(TEXT("Save round trip"), nr::ReadSave(nr::WriteSave(Game), Back) && Back.Cash == 40);
	return true;
}

/** Measures the real character on a flat floor and writes Saved/nr_metrics.json. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRMetricsTest, "NickelRain.Metrics", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRMetricsTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
	Context.SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay(); // no game mode here to do it, and actors only tick once play has begun

	AStaticMeshActor* Floor = World->SpawnActor<AStaticMeshActor>(FVector(0, 0, -50), FRotator::ZeroRotator);
	Floor->SetMobility(EComponentMobility::Movable);
	Floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Floor->SetActorScale3D(FVector(400, 400, 1));
	ANRThief* Thief = World->SpawnActor<ANRThief>(FVector(0, 0, 95), FRotator::ZeroRotator);

	constexpr float Dt = 1.f / 60.f;
	auto Run = [&](float Seconds, bool bMove)
	{
		for (int32 I = 0; I < FMath::RoundToInt(Seconds / Dt); ++I)
		{
			if (bMove) Thief->AddMovementInput(FVector::ForwardVector, 1.f);
			World->Tick(LEVELTICK_All, Dt);
			++GFrameCounter;
		}
	};
	Run(1.f, false);
	TestTrue(TEXT("Stands on the floor"), Thief->GetCharacterMovement()->IsMovingOnGround());
	Run(1.5f, true);
	const float Walk = Thief->GetVelocity().Size2D();
	Thief->SetSprinting(true);
	Run(2.f, true);
	const float Sprint = Thief->GetVelocity().Size2D();
	const float BrakeFrom = Thief->GetActorLocation().X;
	Run(1.5f, false);
	const float Brake = Thief->GetActorLocation().X - BrakeFrom;
	const float Ground = Thief->GetActorLocation().Z;
	Run(1.5f, true);
	const float TakeOff = Thief->GetActorLocation().X;
	Thief->PressJump();
	float Peak = 0.f;
	int32 Frames = 0;
	do { Run(Dt, true); Peak = FMath::Max(Peak, Thief->GetActorLocation().Z - Ground); } while (++Frames < 180 && (Frames < 4 || !Thief->GetCharacterMovement()->IsMovingOnGround()));
	const float JumpLength = Thief->GetActorLocation().X - TakeOff;

	TestTrue(TEXT("Walk speed"), FMath::IsNearlyEqual(Walk, Thief->WalkSpeed, 8.f));
	TestTrue(TEXT("Sprint speed"), FMath::IsNearlyEqual(Sprint, Thief->SprintSpeed, 12.f));
	TestTrue(TEXT("Jump clears a 60 cm crate"), Peak > 62.f && Peak < 110.f);
	TestTrue(TEXT("Stops within 1.5 m of a sprint"), Brake < 150.f);
	const FString Json = FString::Printf(TEXT("{\"walk_cm_s\":%.1f,\"sprint_cm_s\":%.1f,\"brake_cm\":%.1f,\"jump_height_cm\":%.1f,\"sprint_jump_cm\":%.1f,\"air_frames\":%d}"), Walk, Sprint, Brake, Peak, JumpLength, Frames);
	AddInfo(Json);
	FFileHelper::SaveStringToFile(Json, *(FPaths::ProjectSavedDir() / TEXT("nr_metrics.json")));

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}
#endif
