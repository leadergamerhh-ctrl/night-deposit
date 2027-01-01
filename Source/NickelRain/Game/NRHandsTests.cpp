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
	for (const int32 Gun : {-1, int32(nrh::GunCount)})
	{
		for (const char* View : nrh::Views) if (nrh::PieceOf(View, Gun).Slot != -1) AddError(FString::Printf(TEXT("gun %d has a piece %s"), Gun, UTF8_TO_TCHAR(View)));
		for (int32 K = 0; K < nrh::SlotCount; ++K) TestEqual(TEXT("nothing worn"), nrh::Worn(Gun, K), 0);
		TestEqual(TEXT("no reach"), nrh::Reach(Gun), 0.);
		TestFalse(TEXT("no silencer"), nrh::Silenced(Gun));
	}
	int32 Pieces = 0;
	for (int32 Gun = 0; Gun < nrh::GunCount; ++Gun) for (const char* View : nrh::Views) Pieces += nrh::PieceOf(View, Gun).Slot >= 0;
	TestTrue(TEXT("the guns themselves keep their pieces"), Pieces >= 95);
	return true;
}

/** What the hands do at work: the bar lies in both of them, and the arms do not cross. Until 2026-12-31 he pried with empty hands and set up the drill with crossed arms. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRHandsWorkTest, "NickelRain.Hands.Work", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FNRHandsWorkTest::RunTest(const FString&)
{
	for (const int32 Kind : {3, 4, 5, 7, 14}) // back door, skylight, grate, shutter, drill
	{
		nrh::Rig H; nrh::Body S; S.Masked = 1; S.BusyKind = Kind; double Crossed = 9., Off = 0., Least = 9., Most = 0., Jump = 0.; nrh::V3 Was; bool bWas = false; int32 Seen = 0;
		for (int32 P = 0; P <= 240; ++P) // four seconds of work, then whatever follows
		{
			S.Busy = P / 240.; H.Update(1. / 60., S);
			if (P < 30) continue;
			const nrh::Pose &R = H.A.Out[nrh::HandR], &L = H.A.Out[nrh::HandL], &Bar = H.A.Out[nrh::JemmyNode];
			if (P / 60. < 3.3) Crossed = FMath::Min(Crossed, R.P.X - L.P.X);
			if (bWas) Jump = FMath::Max(Jump, FMath::Max((R.P - Was).Length(), 0.));
			Was = R.P; bWas = true;
			if (Kind == 14) continue;
			Seen += (H.A.Shown & nrh::IJemmy) != 0;
			if (Kind == 4 && S.Busy < .74) { TestTrue(TEXT("on the ladder no hand goes behind his face"), R.P.Z < -.25 && L.P.Z < -.25); continue; } // up the ladder first, hand over hand
			for (const nrh::Pose* One : {&R, &L}) { const nrh::V3 At = Bar.Back() * One->P; Off = FMath::Max(Off, FMath::Sqrt(At.X * At.X + At.Y * At.Y)); TestTrue(TEXT("the hand is on the bar, not past its end"), At.Z > -.2 && At.Z < .18); }
			const double Turned = (Bar.Q * nrh::V3{0, 0, 1}).X; Least = FMath::Min(Least, Turned); Most = FMath::Max(Most, Turned);
		}
		TestTrue(FString::Printf(TEXT("job %d: right hand right of the left one, %.3f m"), Kind, Crossed), Crossed > .01);
		TestTrue(FString::Printf(TEXT("job %d: no jump, %.3f m in a picture"), Kind, Jump), Jump < .09);
		if (Kind != 14)
		{
			TestEqual(FString::Printf(TEXT("job %d: the bar is seen"), Kind), Seen, 211);
			TestTrue(FString::Printf(TEXT("job %d: wrist beside the bar, %.3f m"), Kind, Off), Off < .09);
			TestTrue(FString::Printf(TEXT("job %d: it moves, %.2f to %.2f"), Kind, Least, Most), Most - Least > .15);
		}
	}
	{ // the bag: a hand on the strap points away from him, never at his own chest. The coil of rope lies between both hands
		nrh::Rig H; nrh::Body S; S.Masked = 1; S.BusyKind = 20; double Back = -9.;
		for (int32 P = 0; P <= 90; ++P) { S.Busy = FMath::Min(1., P / 90.); H.Update(1. / 60., S); if (P > 30) { Back = FMath::Max(Back, (H.A.Out[nrh::HandR].Q * nrh::V3{1, 0, 0}).Z); TestTrue(TEXT("bag: arms not crossed"), H.A.Out[nrh::HandR].P.X > H.A.Out[nrh::HandL].P.X); } }
		TestTrue(FString::Printf(TEXT("bag: fingers point ahead, %.2f"), Back), Back < -.5);
		nrh::Rig R; S.BusyKind = 22; double Gap = 0.;
		for (int32 P = 0; P <= 90; ++P) { S.Busy = P / 90.; R.Update(1. / 60., S); if (P < 30 || P > 75) continue; for (const int32 One : {nrh::HandR, nrh::HandL}) { const nrh::Pose& W = R.A.Out[One]; const nrh::V3 Grip = W * nrh::V3{.085, 0, -.02} - R.A.Out[nrh::CordNode].P; Gap = FMath::Max(Gap, FMath::Abs(FMath::Sqrt(Grip.X * Grip.X + Grip.Y * Grip.Y) - .057)); } }
		TestTrue(FString::Printf(TEXT("rope: it lies in the fingers, %.3f m off"), Gap), Gap < .03);
	}
	return true;
}

#endif
