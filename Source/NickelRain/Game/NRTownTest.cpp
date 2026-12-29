#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Game/NRTown.h"
#include "UObject/Object.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Every model and material that the code of the town asks for by name is there. nr_game.py has to have run before. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRTownTest, "NickelRain.Game.Town", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRTownTest::RunTest(const FString& Parameters)
{
	const TArray<FString> Names = ANRTown::Wanted();
	TestTrue(TEXT("there are names to look for"), Names.Num() > 20);
	for (const FString& Name : Names)
	{
		int32 Cut = 0;
		Name.FindLastChar(TEXT('/'), Cut);
		const FString Short = Name.RightChop(Cut + 1);
		TestTrue(*FString::Printf(TEXT("%s is there"), *Name), LoadObject<UObject>(nullptr, *FString::Printf(TEXT("/Game/NickelRain/%s.%s"), *Name, *Short), nullptr, LOAD_NoWarn | LOAD_Quiet) != nullptr);
	}
	return true;
}

#endif
