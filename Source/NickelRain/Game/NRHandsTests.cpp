#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Game/NRFx.h"
#include "Game/NRHands.h"
#include "Game/NRHandsRig.h"
#include "Game/NRHandsBench.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/Object.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** Every model and material that the code asks for by name is there. nr_game.py has to have run before. */
	void LookFor(FAutomationTestBase& Test, const TArray<FString>& Names)
	{
		for (const FString& Name : Names)
		{
			int32 Cut = 0;
			Name.FindLastChar(TEXT('/'), Cut);
			const FString Short = Name.RightChop(Cut + 1);
			Test.TestTrue(*FString::Printf(TEXT("%s is there"), *Name), LoadObject<UObject>(nullptr, *FString::Printf(TEXT("/Game/NickelRain/%s.%s"), *Name, *Short), nullptr, LOAD_NoWarn | LOAD_Quiet) != nullptr);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRHandsTest, "NickelRain.Game.Hands", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRHandsTest::RunTest(const FString& Parameters)
{
	LookFor(*this, ANRHands::Wanted());
	const USkeletalMesh* Skin = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/NickelRain/Hands/SK_Arms.SK_Arms"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!TestNotNull(TEXT("the arms are a figure with bones"), Skin)) return false;
	for (const nrh::BoneDef& B : nrh::Bones) TestTrue(*FString::Printf(TEXT("bone %s"), UTF8_TO_TCHAR(B.Name)), Skin->GetRefSkeleton().FindBoneIndex(FName(UTF8_TO_TCHAR(B.Name))) >= 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRFxTest, "NickelRain.Game.Fx", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRFxTest::RunTest(const FString& Parameters)
{
	LookFor(*this, ANRFx::Wanted());
	return true;
}

/** No gun at all. Until 2026-12-31 the game fell over when he looked from the seat of a car before he had ever drawn a gun. */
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
