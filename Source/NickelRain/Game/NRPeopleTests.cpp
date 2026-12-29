#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/SkeletalMesh.h"
#include "Game/NRPeople.h"
#include "Game/NRPeopleShow.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Everything the people load by name is there, and a figure has all the bones that the code bends. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRPeopleTest, "NickelRain.Game.People", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRPeopleTest::RunTest(const FString& Parameters)
{
	for (const FString& Path : ANRPeople::Wanted())
	{
		UObject* A = LoadObject<UObject>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		TestTrue(*FString::Printf(TEXT("%s is there"), *Path), A != nullptr);
		const USkeletalMesh* Figure = Cast<USkeletalMesh>(A);
		if (!Figure) continue;
		int32 Known = 0;
		for (const char* Name : nrp::BoneNames) Known += Figure->GetRefSkeleton().FindBoneIndex(FName(UTF8_TO_TCHAR(Name))) != INDEX_NONE;
		TestEqual(*FString::Printf(TEXT("bones of %s"), *Path), Known, int32(nrp::Bones));
	}
	nrp::Mover M;
	nrg::Person P;
	P.Pose = nr::EPose::Walk;
	for (int32 K = 0; K < 120; ++K)
	{
		P.Y += 1.35f / 60.f;
		M.Step(P, 1.f / 60.f, 0.f, 0.f);
	}
	TestTrue(TEXT("a man who walks stands on his feet"), M.B.P[nrp::Head].Z > 1.4f && M.B.P[nrp::FootL].Z < .5f);
	return true;
}

#endif
