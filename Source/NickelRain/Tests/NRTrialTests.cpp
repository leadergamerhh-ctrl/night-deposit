// The small Unreal test, checked inside Unreal: places and angles, the same keys leading to the same path as in trial_check.cpp, a car put together the right way round, keys and models by name.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Tests/NRTrialScript.h"
#include "Trial/NRTrialMath.h"
#include "Trial/NRTrialStreet.h"
#include "Trial/NRTrialView.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRTrialPlacesTest, "NickelRain.Trial.Places", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRTrialPlacesTest::RunTest(const FString&)
{
	double Worst = 0.0;
	for (int32 K = 0; K < 500; ++K)
	{
		const double Yaw = FMath::Sin(K * .37) * 3.1, Pitch = FMath::Sin(K * .9) * 1.3, Roll = FMath::Sin(K * 1.3) * 1.5;
		const double FX = -FMath::Sin(Yaw), FY = FMath::Cos(Yaw), SP = FMath::Sin(Pitch), CP = FMath::Cos(Pitch), SR = FMath::Sin(Roll), CR = FMath::Cos(Roll);
		const nrt::Turn T = nrt::TurnToUnreal(Pitch, Yaw, Roll);
		const FQuat Q = FRotator(T.Pitch, T.Yaw, T.Roll).Quaternion();
		// ahead, right and up of a body in the rules, against those of Unreal's own rotator
		const auto Off = [&Q](const FVector& Axis, double X, double Y, double Z) { const nrt::Place P = nrt::ToUnreal(X, Y, Z); return FVector::Dist(Q.RotateVector(Axis), FVector(P.X, P.Y, P.Z) * .01); };
		Worst = FMath::Max(Worst, Off(FVector(1, 0, 0), FX * CP, FY * CP, SP));
		Worst = FMath::Max(Worst, Off(FVector(0, 1, 0), FY * CR + FX * SP * SR, -FX * CR + FY * SP * SR, -CP * SR));
		Worst = FMath::Max(Worst, Off(FVector(0, 0, 1), FY * SR - FX * SP * CR, -FX * SR - FY * SP * CR, CP * CR));
	}
	TestTrue(FString::Printf(TEXT("Angles mean the same in both worlds, off by at most %.6f"), Worst), Worst < 1e-4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRTrialSameKeysTest, "NickelRain.Trial.SameKeys", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRTrialSameKeysTest::RunTest(const FString&)
{
	const FString Home = FPaths::ProjectDir() / TEXT("Source/NickelRain");
	TArray<uint8> Bytes;
	std::vector<nrt::PathPoint> Written;
	std::string Stamp;
	if (!TestTrue(TEXT("trial_path.txt can be read"), FFileHelper::LoadFileToArray(Bytes, *(Home / TEXT("Tests/trial_path.txt"))))) return false;
	if (!TestTrue(TEXT("trial_path.txt holds a path"), nrt::Script::Read(std::string(reinterpret_cast<const char*>(Bytes.GetData()), size_t(Bytes.Num())), Written, Stamp))) return false;
	nrt::Script::Stamper Now;
	for (const char* File : nrt::Script::RuleFiles)
	{
		Bytes.Reset();
		if (!TestTrue(TEXT("The rules can be read"), FFileHelper::LoadFileToArray(Bytes, *(Home / TEXT("Core") / UTF8_TO_TCHAR(File))))) return false;
		Now.Add(reinterpret_cast<const char*>(Bytes.GetData()), size_t(Bytes.Num()));
	}
	nrt::TrialRun Run;
	const std::vector<nrt::PathPoint> Path = nrt::Script::Run(Run);
	const nrt::Script::Apart A = nrt::Script::Compare(Path, Written);
	AddInfo(FString::Printf(TEXT("%d points. Furthest apart: %.4f m on foot, %.4f m in the car, %.4f rad"), int32(Path.size()), A.Foot, A.Car, A.Yaw));
	if (Now.Text() != Stamp)
	{
		AddWarning(TEXT("The rules have changed since trial_path.txt was written, so the path was NOT compared. Write it anew with trial_check --write"));
		return true;
	}
	TestTrue(TEXT("In and out of the car at the same moments"), A.bSame);
	TestTrue(TEXT("The same path: within 2 cm for 28 seconds, within half a metre to the end"), nrt::Script::Close(Path, Written));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRTrialCarTest, "NickelRain.Trial.Car", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRTrialCarTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
	Context.SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	ANRTrialCar* Car = World->SpawnActor<ANRTrialCar>();
	if (TestNotNull(TEXT("A car can be made"), Car))
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		const nrt::CarParts& P = nrt::Models[0];
		Car->Dress(P, Cube, Cube, Cube, Cube);
		nrt::CarShow C;
		C.Id = 1;
		C.X = 10.f; C.Y = 20.f; C.Yaw = .6f; C.Heave = -.13f; C.Front = -.13f; C.Back = -.12f; C.Steer = .3f;
		Car->Show(C);
		const nr::Pt F = nr::Ahead(C.Yaw), Left{-F.Y, F.X};
		const auto Is = [this](const TCHAR* What, const FVector& Got, double X, double Y, double Z) { const nrt::Place W = nrt::ToUnreal(X, Y, Z); TestTrue(FString::Printf(TEXT("%s, off by %.3f cm"), What, FVector::Dist(Got, FVector(W.X, W.Y, W.Z))), FVector::Dist(Got, FVector(W.X, W.Y, W.Z)) < .05); };
		const auto Way = [this](const TCHAR* What, const FVector& Got, nr::Pt D, double Z) { const nrt::Place W = nrt::ToUnreal(D.X, D.Y, Z); TestTrue(What, FVector::Dist(Got, FVector(W.X, W.Y, W.Z) * .01) < .001); };
		Is(TEXT("Body on the road"), Car->Shell->GetComponentLocation(), C.X, C.Y, C.Heave);
		Is(TEXT("Front left wheel"), Car->Wheels[0]->GetComponentLocation(), C.X + F.X * P.FrontX + Left.X * P.FrontY, C.Y + F.Y * P.FrontX + Left.Y * P.FrontY, P.Hub + C.Front);
		Is(TEXT("Back right wheel"), Car->Wheels[3]->GetComponentLocation(), C.X + F.X * P.BackX - Left.X * P.BackY, C.Y + F.Y * P.BackX - Left.Y * P.BackY, P.Hub + C.Back);
		Way(TEXT("The nose points along the drive"), Car->Shell->GetForwardVector(), F, 0.0);
		Way(TEXT("Steering left turns the right front wheel left"), Car->Wheels[1]->GetForwardVector(), nr::Ahead(C.Yaw + C.Steer), 0.0);
		C.Wheels = .5f; C.Steer = 0.f; C.Roll = .1f; C.Pitch = .05f;
		Car->Show(C);
		TestTrue(TEXT("Rolling forward carries the front of the right wheel down"), Car->Wheels[1]->GetForwardVector().Z < -.4);
		TestTrue(TEXT("Rolling forward carries the back of the left wheel up"), Car->Wheels[0]->GetForwardVector().Z > .4);
		TestTrue(TEXT("Nose up"), Car->Shell->GetForwardVector().Z > .04);
		TestTrue(TEXT("Leaning right lowers the right side"), Car->Shell->GetRightVector().Z < -.09);
		C.Tip = 1.5708f; C.Roll = C.Pitch = C.Front = C.Back = 0.f;
		Car->Show(C);
		TestTrue(TEXT("Tipped over its right side the right side is below"), Car->Shell->GetRightVector().Z < -.99);
		TestTrue(TEXT("and all wheels are above the road"), Car->Wheels[1]->GetComponentLocation().Z > -5. && Car->Wheels[0]->GetComponentLocation().Z > 100.);
	}
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRTrialNamesTest, "NickelRain.Trial.Names", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNRTrialNamesTest::RunTest(const FString&)
{
	for (const nrt::KeyRow& K : nrt::KeyRows)
		for (const char* Name : {K.Key, K.Also, K.Pad})
			if (*Name) TestTrue(FString::Printf(TEXT("Unreal knows the key %s"), UTF8_TO_TCHAR(Name)), FKey(FName(UTF8_TO_TCHAR(Name))).IsValid());
	if (!FPackageName::DoesPackageExist(TEXT("/Game/NickelRain/Maps/L_TrialStreet")))
	{
		AddWarning(TEXT("The street has not been built yet, so its models were NOT looked for"));
		return true;
	}
	for (const nrt::CarParts& P : nrt::Models)
		for (const char* Name : {*P.Body ? P.Body : P.Whole, P.FrontWheel, P.BackWheel})
			if (*Name) TestTrue(FString::Printf(TEXT("The model %s is there"), UTF8_TO_TCHAR(Name)), FPackageName::DoesPackageExist(FString(TEXT("/Game/NickelRain/Models/")) + UTF8_TO_TCHAR(Name)));
	return true;
}
#endif
