#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Game/NRGameFlow.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	struct FNoKeys : nrg::Device
	{
		std::string Held;
		virtual bool Down(const std::string& Key) const override { return Key == Held; }
		virtual bool Hit(const std::string& Key) const override { return false; }
	};
}

/** The whole way from the opening to a job and back, without a picture. The same code is proven at length by Tests/game_check.cpp; here it is only shown that Unreal's compiler builds it the same. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRGameFlowTest, "NickelRain.Game.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRGameFlowTest::RunTest(const FString& Parameters)
{
	nrg::Flow G;
	FNoKeys K;
	const auto Go = [&](int32 N) { for (int32 I = 0; I < N; ++I) { G.Frame(K, 1.f / 60.f); G.Now(); G.Seen(); } };
	G.Boot("", "", "", 99);
	Go(60 * 9);
	TestEqual(TEXT("four people walk in the opening"), int32(G.Now().Extras.size()), 4);
	Go(60 * 8);
	TestTrue(TEXT("the title comes by itself"), G.Screen == nrg::EScreen::Title);
	TestTrue(TEXT("people and cars live behind the title"), G.World.Latest().People.size() > 3 && G.World.Latest().Cars.size() > 3);
	G.StartJob(nrg::EStart::Loud);
	Go(5);
	K.Held = "G";
	Go(150);
	TestTrue(TEXT("the mask is on"), G.World.Latest().Masked > 0.f);
	K.Held = "W";
	const float Y = G.World.Latest().Y;
	Go(30);
	TestTrue(TEXT("he walks to the door"), G.World.Latest().Y > Y + .5f);
	G.Pause();
	const float Clock = G.World.Latest().Clock;
	Go(30);
	TestTrue(TEXT("pause stands still"), G.World.Latest().Clock == Clock);
	return true;
}

/** What is written is read again, and a damaged file is refused. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRGameSaveTest, "NickelRain.Game.Save", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRGameSaveTest::RunTest(const FString& Parameters)
{
	nrg::Profile P, Q;
	P.Cash = 1234;
	P.Guns = {0, 1, 3};
	P.City = nrg::Memory().Save(1234);
	std::string Text = P.Write();
	TestTrue(TEXT("read again"), Q.Read(Text) && Q.Cash == 1234 && Q.Owns(3) && Q.City == P.City);
	Text[20] = '9';
	nrg::Profile R;
	TestFalse(TEXT("damage is seen"), R.Read(Text));
	return true;
}

#endif
