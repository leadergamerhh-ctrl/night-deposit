// What the hands must bear: no gun at all. Until 2026-12-31 the game fell over when he looked from the seat of a car before he had ever drawn a gun.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Game/NRHandsSums.h"
#include "Game/NRHandsBench.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRHandsNoGun, "NickelRain.Hands.NoGun", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FNRHandsNoGun::RunTest(const FString&)
{
	for (const int32 Gun : {-1, 8})
	{
		for (const char* View : nrh::Views) if (nrh::PieceOf(View, Gun).Slot != -1) AddError(FString::Printf(TEXT("gun %d has a piece %s"), Gun, UTF8_TO_TCHAR(View)));
		for (int32 K = 0; K < nrh::SlotCount; ++K) TestEqual(TEXT("nothing worn"), nrh::Worn(Gun, K), 0);
		TestEqual(TEXT("no reach"), nrh::Reach(Gun), 0.);
		TestFalse(TEXT("no silencer"), nrh::Silenced(Gun));
	}
	int32 Pieces = 0;
	for (int32 Gun = 0; Gun < 8; ++Gun) for (const char* View : nrh::Views) Pieces += nrh::PieceOf(View, Gun).Slot >= 0;
	TestTrue(TEXT("the guns themselves keep their pieces"), Pieces >= 80);
	return true;
}
#endif
