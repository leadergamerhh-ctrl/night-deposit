#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Game/NRScreen.h"
#include "Game/NRScreenDraw.h"
#include "UObject/Object.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Every material and every letter file that the screen asks for by name is there. nr_game.py has to have run before. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRScreenTest, "NickelRain.Game.Screen", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRScreenTest::RunTest(const FString& Parameters)
{
	for (const FString& Path : ANRScreen::Wanted()) TestTrue(*FString::Printf(TEXT("%s is there"), *Path), LoadObject<UObject>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet) != nullptr);
	for (int32 I = 0; I < int32(nrs::EFont::Count); ++I) TestTrue(*FString::Printf(TEXT("%s is there"), *ANRScreen::FontFile(I)), FPaths::FileExists(ANRScreen::FontFile(I)));
	return true;
}

#endif
