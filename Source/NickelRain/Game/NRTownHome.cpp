// The garage of Bell and Son as it grows, and the money in its safe (phase 4, step 2). Models: Art/home_steps.py. Places: home_things() in Content/Python/nr_plan.py.
// The numbers come from the rules, M.Game.Purse (Home 1 to 5, Dirty, Clean, Business) and the open page; testers say others: nr.Home 3, nr.Pile 4, nr.Pile 2 5.
// The lane (nr.Range 1 0 1), the car on the lift with its parts (nr.Lift 15) and the car wash (nr.Wash 2), Art/home_work.py, are hidden until the rules have boxes for them. So are the cells of the police station (nr.Cell 1), Art/cells.py.
#include "Game/NRTownWork.h"
#include "Game/NRTownStores.h"
#include "Game/NRPeopleRooms.h"
#include "Game/NRHandsHeld.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

static int32 TryHome = 0, TryDirty = -1, TryClean = -1, TryWash = 0, TryLift = -1, TryRange = -1, TryCell = 0, TryDoor[4] = {0, 0, 0, 0}, TryAwake = 0, TryWire = 0, TryLeft[4] = {4, 4, 4, 4}; // TryDoor: 0 shut, 1 pried, 2 open. TryAwake: a bit for every window over a back door. TryWire: the wire of the bell is cut. TryLeft: what is still there of the four pieces in the hardware store, at Ackerly's, at Halloran's and in the yard
static float TryEyeX = 0.f, TryEyeY = 0.f;
#if !UE_BUILD_SHIPPING
static int32 Number(const TArray<FString>& A, int32 K, int32 Without, int32 Most) { return A.IsValidIndex(K) ? FMath::Clamp(FCString::Atoi(*A[K]), 0, Most) : Without; }
using FTry = FConsoleCommandWithArgsDelegate;
static FAutoConsoleCommand SetHome(TEXT("nr.Home"), TEXT("1 to 5: how far the garage has grown; without a number as the rules say"), FTry::CreateLambda([](const TArray<FString>& A) { TryHome = Number(A, 0, 0, 5); }));
static FAutoConsoleCommand SetPile(TEXT("nr.Pile"), TEXT("dirty [clean], 0 to 5: the money in the open safe; without a number the safe is shut"), FTry::CreateLambda([](const TArray<FString>& A) { TryDirty = Number(A, 0, -1, 5); TryClean = Number(A, 1, TryDirty, 5); }));
static FAutoConsoleCommand SetWash(TEXT("nr.Wash"), TEXT("0 no car wash, 1 for sale, 2 his"), FTry::CreateLambda([](const TArray<FString>& A) { TryWash = Number(A, 0, 0, 2); }));
static FAutoConsoleCommand SetLift(TEXT("nr.Lift"), TEXT("the car on the lift with its parts: 1 tyres, 2 boot, 4 plates, 8 engine, added up; without a number the lift is down"), FTry::CreateLambda([](const TArray<FString>& A) { TryLift = Number(A, 0, -1, 15); }));
static FAutoConsoleCommand SetRange(TEXT("nr.Range"), TEXT("three times 1 or 0: which target stands; without a number the old boards"), FTry::CreateLambda([](const TArray<FString>& A) { TryRange = A.IsEmpty() ? -1 : Number(A, 0, 1, 1) + 2 * Number(A, 1, 1, 1) + 4 * Number(A, 2, 1, 1); }));
static FAutoConsoleCommand SetBack(TEXT("nr.Back"), TEXT("hardware, coats, radio or scrap, and up to four numbers: so many of its four pieces are gone; its back door is 0 shut, 1 pried, 2 open; 1: somebody is awake over the door; 1: the wire of the bell is cut"), FTry::CreateLambda([](const TArray<FString>& A) { static const TCHAR* Names[] = {TEXT("hardware"), TEXT("coats"), TEXT("radio"), TEXT("scrap")}; for (int32 K = 0; K < 4; ++K) if (A.IsValidIndex(0) && A[0] == Names[K]) { const int32 Gone = Number(A, 1, 0, 4), Awake = Number(A, 3, 0, 1); TryLeft[K] = 4 - Gone; TryDoor[K] = A.IsValidIndex(2) ? Number(A, 2, 0, 2) : Gone ? 2 : 0; TryAwake = (TryAwake & ~(1 << K)) | Awake << K; if (K == 2) TryWire = Number(A, 4, 0, 1); } }));
static FAutoConsoleCommand SetNews(TEXT("nr.News"), TEXT("the newsstands: 0 open, 1 boards, 2 one board pried off; without a number as the clock says"), FTry::CreateLambda([](const TArray<FString>& A) { nrt::TryNews = A.IsEmpty() ? -1 : Number(A, 0, 0, 2); }));
static FAutoConsoleCommand SetTap(TEXT("nr.Tap"), TEXT("0: no tap, 1: on the wall behind Moreau's, 2: behind the bank"), FTry::CreateLambda([](const TArray<FString>& A) { nrh::Pocket_.TapAt = Number(A, 0, 0, 2); }));
static FAutoConsoleCommand SetBox(TEXT("nr.Box"), TEXT("the cashier of the theater: 0 sells, 1 looks up, 2 counts with her back to the street [0 to 3 people wait] [1: the money is gone]; without numbers as the clock says"), FTry::CreateLambda([](const TArray<FString>& A) { nrt::TryBox = A.IsEmpty() ? -1 : Number(A, 0, 0, 2); nrt::TryQueue = A.IsValidIndex(1) ? Number(A, 1, 0, 3) : -1; nrt::TryBoxLeft = 1 - Number(A, 2, 0, 1); }));
static FAutoConsoleCommand SetEye(TEXT("nr.Eye"), TEXT("x y: his eye stands so many metres beside him, to look into rooms the rules do not let him into yet; without numbers back"), FTry::CreateLambda([](const TArray<FString>& A) { TryEyeX = A.IsValidIndex(1) ? FCString::Atof(*A[0]) : 0.f; TryEyeY = A.IsValidIndex(1) ? FCString::Atof(*A[1]) : 0.f; }));
static FAutoConsoleCommand SetCell(TEXT("nr.Cell"), TEXT("1: the cells of the police station are there and he stands in the middle one, 0: back in the street"), FTry::CreateLambda([](const TArray<FString>& A) { TryCell = Number(A, 0, 0, 1); IConsoleManager::Get().ProcessUserConsoleInput(TryCell ? TEXT("nr.At 60 -19") : TEXT("nr.At -30 4.6"), *GLog, nullptr); }));
#endif

constexpr double PlateFall = 1.; // away from the shooter

/** The rules let nobody walk outside the town, and they know no cells yet. So he stays on the pavement of 60, -19, and his eye goes as many metres round in the middle cell. Only for testers. */
void ANRTown::CellEye(const nrg::Moment& M)
{
	W->AwayX = TryCell ? 404.2f - 60.f : TryEyeX;
	W->AwayY = TryCell ? 303.6f + 19.f : TryEyeY;
	if (TryCell && !W->bCellLamp) { W->bCellLamp = true; W->Lamps.push_back({404.2f, 306.7f, 3.5f, 9.f}); W->Lamps.push_back({407.9f, 314.1f, 5.3f, 9.f}); } // so that one sees the rain before the window
	if (W->AwayX != 0.f || W->AwayY != 0.f)
		if (const APlayerController* C = GetWorld()->GetFirstPlayerController())
			if (APawn* P = C->GetPawn()) P->SetActorLocation(NRPlace::At(M.View.Eye.X + W->AwayX, M.View.Eye.Y + W->AwayY, M.View.Eye.Z));
}

/** True when this thing belongs to the growing garage. Its lamps go on through the list of all lamps. */
bool ANRTown::FindHome(AActor& A)
{
	if (FindDog(A)) return true;
	USceneComponent* const Root = A.GetRootComponent();
	if (!Root) return false;
	FNRTownWork::FGrowPart G;
	for (const FName& Tag : A.Tags)
		if (const FString T = Tag.ToString(); T.Len() == 2 && FChar::IsDigit(T[1])) { G.Group = FChar::ToUpper(T[0]); G.Step = T[1] - TEXT('0'); }
	G.bOnly = A.ActorHasTag(TEXT("Only"));
	if (A.ActorHasTag(TEXT("NRGrows"))) { GrowParts.Add(Root); W->Grows.Add(G); return true; }
	if (A.ActorHasTag(TEXT("NRPile"))) { PileParts.Add(Root); W->Piles.Add({A.ActorHasTag(TEXT("Dirty")), G.Step}); return true; }
	if (A.ActorHasTag(TEXT("NRPlate"))) { PlateParts.Add(Root); W->Plates.Add({G.Step}); return true; }
	if (A.ActorHasTag(TEXT("NRSafeDoor"))) { SafeDoor = Root; W->SafeRest = float(Root->GetRelativeRotation().Yaw); return true; }
	if (A.ActorHasTag(TEXT("NRSafeLamp"))) { SafeLamp = Root; Root->SetVisibility(false, true); return true; }
	return false;
}

void ANRTown::GrowHome(const nrg::Moment& M)
{
	// the rules, unless a tester has said something else
	const nrg::PurseShow& Purse = NRLentPurse ? *NRLentPurse : M.Game.Purse;
	const nrg::EDesk Desk = M.Game.Desk.Kind;
	const int32 Home = TryHome > 0 ? TryHome : FMath::Clamp(FMath::RoundToInt32(Purse.Home), 1, 5);
	const int32 Wash = TryWash > 0 ? TryWash : uint32(Purse.Business) & nr::CarWash ? 2 : Purse.Rank >= 6.f ? 1 : 0;
	const int32 Comet = uint32(Purse.Business) & nr::CafeShare ? 1 : 0; // the crew on the wall of the cafe, once a part of it is his
	const int32 Lift = TryLift >= 0 ? TryLift : Desk == nrg::EDesk::Lift ? FMath::Clamp(FMath::RoundToInt32(M.S.Drive.CarParts), 0, 15) : -1;
	for (const nrg::Event& E : M.Events) if (E.Is(nrg::EOwn::RangeHit) && E.Who >= 0 && E.Who < 3) W->DownFor[E.Who] = 1.6f;
	int32 Stands = 0;
	for (int32 K = 0; K < 3; ++K) { W->DownFor[K] = FMath::Max(0.f, W->DownFor[K] - M.WorldDt); Stands |= (W->DownFor[K] <= 0.f) << K; }
	const int32 Range = TryRange >= 0 ? TryRange : Desk == nrg::EDesk::Range ? Stands : -1;
	const auto Size = [](float Money) { return Money < 1.f ? 0 : Money < 100.f ? 1 : Money < 500.f ? 2 : Money < 1500.f ? 3 : Money < 4000.f ? 4 : 5; };
	const bool bSafe = Desk == nrg::EDesk::Safe;
	const int32 Dirty = TryDirty >= 0 ? TryDirty : bSafe ? Size(Purse.Dirty) : -1, Clean = TryDirty >= 0 ? TryClean : bSafe ? Size(Purse.Clean) : -1;
	W->HomeShown = Home;
	const int32 News = nrt::TryNews >= 0 ? nrt::TryNews : nrp::NewsOpen(M.Game.Day.Hour) ? 0 : 1;
	const int64 Things = Home + 10 * Wash + 100 * (Lift + 1) + 10000 * (Range >= 0) + 20000 * TryCell + 40000 * Comet + 80000ll * (TryLeft[0] + 5 * TryLeft[1] + 25 * TryLeft[2] + 125 * TryLeft[3] + 625ll * (TryDoor[0] + 3 * TryDoor[1] + 9 * TryDoor[2] + 27 * TryDoor[3] + 81 * TryAwake + 1296 * TryWire + 2592 * nrt::TryBoxLeft + 5184 * News + 15552 * nrh::Pocket_.TapAt + 46656 * (nrh::Pocket_.Ear > 0.)));
	static const FString DoorLetters(TEXT("EGIJ"));
	if (Things != W->ThingsShown)
	{
		W->ThingsShown = Things;
		for (int32 K = 0; K < GrowParts.Num(); ++K)
		{
			const FNRTownWork::FGrowPart& G = W->Grows[K];
			const auto Since = [&G](int32 Now) { return G.bOnly ? Now == G.Step : Now >= G.Step; };
			const bool bLift = Lift >= 0, bPart = bLift && (Lift >> G.Step & 1) != 0;
			int32 Door = INDEX_NONE; DoorLetters.FindChar(G.Group, Door);
			GrowParts[K]->SetVisibility(Door != INDEX_NONE ? Since(TryDoor[Door]) : G.Group == TEXT('N') ? (TryAwake >> G.Step & 1) != 0 : G.Group == TEXT('U') ? Since(TryWire) : G.Group == TEXT('V') ? Since(nrh::Pocket_.TapAt) : G.Group == TEXT('X') ? Since(nrh::Pocket_.Ear > 0. ? 1 : 0) : G.Group == TEXT('Q') ? Since(News) : G.Group == TEXT('M') ? nrt::TryBoxLeft > 0 : G.Group == TEXT('W') ? Since(Wash) : G.Group == TEXT('K') ? Since(Comet) : G.Group == TEXT('D') ? Since(TryLeft[0]) : G.Group == TEXT('F') ? Since(TryLeft[1]) : G.Group == TEXT('O') ? Since(TryLeft[2]) : G.Group == TEXT('S') ? Since(TryLeft[3]) : G.Group == TEXT('C') ? Since(TryCell) : G.Group == TEXT('L') ? bLift : G.Group == TEXT('P') ? bPart : G.Group == TEXT('T') ? bLift && !bPart : G.Group == TEXT('R') ? Since(Range >= 0) : Since(Home), true);
		}
		for (USceneComponent* P : PlateParts) P->SetVisibility(Range >= 0, true);
	}
	for (int32 K = 0; K < PlateParts.Num(); ++K) // hit, he falls on his back and bounces a little; a spring puts him up again
	{
		FNRTownWork::FPlate& P = W->Plates[K];
		const bool bDown = Range >= 0 && !(Range >> P.K & 1);
		if (bDown ? P.Down >= 1.f && P.Speed == 0.f : P.Down <= 0.f) continue;
		const float Dt = FMath::Min(M.WorldDt, .05f);
		P.Speed = bDown ? P.Speed + 16.f * Dt : -2.6f;
		P.Down += P.Speed * Dt;
		if (P.Down >= 1.f) { P.Down = 1.f; P.Speed = P.Speed > 1.2f ? -.22f * P.Speed : 0.f; }
		if (P.Down <= 0.f) { P.Down = 0.f; P.Speed = 0.f; }
		PlateParts[K]->SetRelativeRotation(FRotator(0., PlateParts[K]->GetRelativeRotation().Yaw, 0.).Quaternion() * FQuat(FVector(1., 0., 0.), FMath::DegreesToRadians(PlateFall * 86. * P.Down)));
	}
	const bool bOpen = Dirty >= 0;
	const int32 Want = bOpen ? Dirty * 10 + Clean : 0;
	if (bOpen || W->SafeOpen <= 0.f) // the money goes when the door is shut
		if (Want != W->PileShown)
		{
			W->PileShown = Want;
			for (int32 K = 0; K < PileParts.Num(); ++K) PileParts[K]->SetVisibility(W->Piles[K].Size == (W->Piles[K].bDirty ? Want / 10 : Want % 10), true);
		}
	const float Was = W->SafeOpen;
	W->SafeOpen = FMath::FInterpConstantTo(Was, bOpen ? 1.f : 0.f, M.WorldDt, 1.1f);
	if (SafeLamp && (Was > 0.f) != (W->SafeOpen > 0.f)) SafeLamp->SetVisibility(W->SafeOpen > 0.f, true);
	if (SafeDoor && (W->SafeOpen != Was)) // heavy: it starts slowly and stops slowly
	{
		const float K = W->SafeOpen * W->SafeOpen * (3.f - 2.f * W->SafeOpen);
		SafeDoor->SetRelativeRotation(FRotator(0., W->SafeRest + 118. * K, 0.));
	}
}
