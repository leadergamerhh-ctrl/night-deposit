// Everybody but the player. Who is shown, how he moves and what he wears is decided in NRPeopleShow.h, NRPeopleAct.h and NRPeopleLook.h; here bones, models and lamps only get their places.
#include "Game/NRPeople.h"
#include "Game/NRPeopleShow.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/IConsoleManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogNRPeople, Log, All);
static int32 TryRuns = 0, TryRunBags = 0;
static FAutoConsoleCommand SetRuns(TEXT("nr.Runs"), TEXT("1 to 3 [bags]: so many partners run off from the car beside him, only to look at"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryRuns = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 0, 3) : 3; TryRunBags = A.Num() > 1 ? FCString::Atoi(*A[1]) : TryRuns; }));

namespace
{
	constexpr int32 Slots = 8, Steps = 3; // Slots: four worn, a gun, three held. Steps: of detail
	const TCHAR* const StepNames[Steps] = {TEXT(""), TEXT("_L1"), TEXT("_L2")};
	const TCHAR* const ShadeName = TEXT("/Game/NickelRain/People/M_PeopleShade.M_PeopleShade");
	const TCHAR* const ClothName = TEXT("/Game/NickelRain/People/M_People.M_People");

	FString Path(const FString& Name) { return FString::Printf(TEXT("/Game/NickelRain/People/%s.%s"), *Name, *Name); }
	FString FigureName(int32 K) { return FString(UTF8_TO_TCHAR(nrp::FigureNames[K / Steps])) + StepNames[K % Steps]; }
	/** From the frame of a figure (metres, z up, he looks along -y) into Unreal's, where the same model looks along +y. */
	FVector Away(const nrp::V& P) { return FVector(double(P.X) * 100., double(P.Y) * -100., double(P.Z) * 100.); }
	FQuat Turned(const nrp::Q& T) { return FQuat(-double(T.X), double(T.Y), -double(T.Z), double(T.W)); }
}

struct FNRPeopleWork
{
	/** How a figure came in: for each of its bones which of ours it is, and the way from the model's own place to that bone at rest. How the file turned or sized the bones does not matter then. */
	struct FRig { TArray<int32> Bone, Over; TArray<FTransform> Rest, Own; bool bGood = false; };
	struct FBody { int32 Figure = -1, Row = -1; bool bSeen = false; int32 Piece[Slots]; bool bBit[Slots]; FBody() { for (int32 K = 0; K < Slots; ++K) { Piece[K] = -1; bBit[K] = false; } } };
	nrp::Bodies Now;
	FRig Rigs[int32(nrp::EFigure::Count) * Steps];
	FBody Bodies[nrp::MostBodies];
	TArray<FTransform> There;
	bool bLoose[nrp::MostFlying] = {}, bTorch[nrp::MostTorches] = {};
};

ANRPeople::ANRPeople()
{
	PrimaryActorTick.bCanEverTick = false; // ANRPlayController calls Show
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

TArray<FString> ANRPeople::Wanted()
{
	TArray<FString> Out;
	for (int32 K = 0; K < int32(nrp::EFigure::Count) * Steps; ++K) Out.Add(Path(FigureName(K)));
	for (const char* N : nrp::PieceNames) if (const FString Name(UTF8_TO_TCHAR(N)); Name.StartsWith(TEXT("SM_P_"))) Out.Add(Path(Name));
	Out.Add(ClothName);
	Out.Add(ShadeName);
	return Out;
}

UStaticMeshComponent* ANRPeople::Part(bool bShadow)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(bShadow);
	C->SetReceivesDecals(false);
	C->SetVisibility(false);
	C->SetupAttachment(RootComponent);
	C->RegisterComponent();
	return C;
}

void ANRPeople::Begin(const FNRParts& All)
{
	FNRPart::Begin(All);
	W = MakeShared<FNRPeopleWork>();
	for (int32 K = 0; K < int32(nrp::EFigure::Count) * Steps; ++K)
	{
		USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *Path(FigureName(K)));
		if (!M) UE_LOG(LogNRPeople, Warning, TEXT("NR_GAME model missing: People/%s"), *FigureName(K));
		Figures.Add(M);
		if (M) Learn(K);
	}
	for (const char* N : nrp::PieceNames) Pieces.Add(NRPlace::Model(UTF8_TO_TCHAR(N), FString(UTF8_TO_TCHAR(N)).StartsWith(TEXT("SM_P_")) ? TEXT("People") : TEXT("Hands")));
	Cloth = LoadObject<UMaterialInterface>(nullptr, ClothName);
	if (!Cloth) UE_LOG(LogNRPeople, Warning, TEXT("NR_GAME material missing: People/M_People"));
	for (int32 K = 0; K < nrp::MostBodies; ++K)
	{
		UPoseableMeshComponent* C = NewObject<UPoseableMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetReceivesDecals(false);
		C->SetBoundsScale(2.2f); // he may lie on the ground or sit; his bounds are those of a man who stands
		C->SetVisibility(false);
		C->SetupAttachment(RootComponent);
		C->RegisterComponent();
		Skins.Add(C);
		Colours.Add(Cloth ? UMaterialInstanceDynamic::Create(ToRawPtr(Cloth), this) : nullptr);
		for (int32 S = 0; S < Slots; ++S) Bits.Add(Part(S <= 3)); // what he wears and his gun throw a shadow, what he holds does not
	}
	for (int32 K = 0; K < nrp::MostFlying; ++K) Loose.Add(Part(true));
	for (int32 K = 0; K < nrp::MostTorches; ++K)
	{
		USpotLightComponent* L = NewObject<USpotLightComponent>(this);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(45.f); // a head lamp of a car has 160 in the same street
		L->SetLightColor(FLinearColor(1.f, .86f, .62f));
		L->SetAttenuationRadius(1500.f);
		L->SetInnerConeAngle(7.f);
		L->SetOuterConeAngle(21.f);
		L->SetCastShadows(false);
		L->SetVisibility(false);
		L->SetupAttachment(RootComponent);
		L->RegisterComponent();
		Torches.Add(L);
	}
	Lantern = NewObject<UPointLightComponent>(this);
	Lantern->SetMobility(EComponentMobility::Movable);
	Lantern->SetIntensityUnits(ELightUnits::Candelas);
	Lantern->SetIntensity(9.f);
	Lantern->SetLightColor(FLinearColor(1.f, .56f, .20f));
	Lantern->SetAttenuationRadius(420.f);
	Lantern->SetSourceRadius(4.f);
	Lantern->SetCastShadows(false);
	Lantern->SetVisibility(false);
	Lantern->SetupAttachment(RootComponent);
	Lantern->RegisterComponent();
	FParse::Value(FCommandLine::Get(), TEXT("nrlineup="), W->Now.LineUp); FParse::Value(FCommandLine::Get(), TEXT("nrlinewho="), W->Now.LineWho);
	UMaterialInterface* Dark = LoadObject<UMaterialInterface>(nullptr, ShadeName);
	UStaticMesh* Sheet = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (!Dark) UE_LOG(LogNRPeople, Warning, TEXT("NR_GAME material missing: People/M_PeopleShade"));
	if (!Dark || !Sheet) return; // without its material the sheet would be a white tile on the road
	Shades = NewObject<UInstancedStaticMeshComponent>(this);
	Shades->SetMobility(EComponentMobility::Movable);
	Shades->SetStaticMesh(Sheet);
	Shades->SetMaterial(0, Dark);
	Shades->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shades->SetCastShadow(false);
	Shades->SetupAttachment(RootComponent);
	Shades->RegisterComponent();
	TArray<FTransform> None;
	None.Init(FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.001)), nrp::MostBodies);
	Shades->AddInstances(None, false, true);
}

/** Only the way from a bone at rest to the bent one counts, so it is worked out once how each bone lies at rest. */
void ANRPeople::Learn(int32 Figure)
{
	FNRPeopleWork::FRig& R = W->Rigs[Figure];
	const FReferenceSkeleton& Sk = Figures[Figure]->GetRefSkeleton();
	const float Size = nrp::SizeOf(nrp::EFigure(Figure / Steps));
	TArray<FTransform> At;
	int32 Known = 0, HeadAt = INDEX_NONE;
	for (int32 K = 0; K < Sk.GetNum(); ++K)
	{
		const int32 Over = Sk.GetParentIndex(K);
		const FTransform Own = Sk.GetRefBonePose()[K];
		At.Add(Over < 0 ? Own : Own * At[Over]);
		int32 I = -1;
		for (int32 B = 0; B < nrp::Bones; ++B)
			if (Sk.GetBoneName(K) == FName(UTF8_TO_TCHAR(nrp::BoneNames[B]))) I = B;
		if (I >= 0) ++Known;
		if (I == nrp::Head) HeadAt = K;
		R.Bone.Add(I);
		R.Over.Add(Over);
		R.Own.Add(Own);
	}
	R.bGood = Known == nrp::Bones && HeadAt != INDEX_NONE;
	if (!R.bGood)
	{
		UE_LOG(LogNRPeople, Warning, TEXT("NR_GAME %s: %d of %d bones known. It stays hidden"), *FigureName(Figure), Known, int32(nrp::Bones));
		return;
	}
	// a file can come in a hundred times too small or too large: the height of the head tells
	const double Should = Away(nrp::Rest().At[nrp::Head]).Z * Size, Is = At[HeadAt].GetLocation().Z;
	const double Fit = Is > .001 && FMath::Abs(Should / Is - 1.) > .02 ? Should / Is : 1.;
	if (Fit != 1.) UE_LOG(LogNRPeople, Warning, TEXT("NR_GAME %s came in at %.4f of its size, put right while playing"), *FigureName(Figure), float(1. / Fit));
	for (int32 K = 0; K < Sk.GetNum(); ++K)
	{
		const int32 I = R.Bone[K];
		R.Rest.Add(I < 0 ? FTransform::Identity : At[K] * FTransform(FQuat::Identity, Away(nrp::Rest().At[I]) * -Size, FVector(Fit)));
	}
}

void ANRPeople::NewJob(const nrg::Moment& M)
{
	W->Now.Clear();
	for (int32 K = 0; K < nrp::MostBodies; ++K)
	{
		if (W->Bodies[K].bSeen) Skins[K]->SetVisibility(false);
		W->Bodies[K].bSeen = false;
		for (int32 S = 0; S < Slots; ++S)
		{
			if (W->Bodies[K].bBit[S]) Bits[K * Slots + S]->SetVisibility(false);
			W->Bodies[K].bBit[S] = false;
		}
	}
}

void ANRPeople::Show(const nrg::Moment& M)
{
	nrp::Bodies& B = W->Now;
	if (TryRuns) { B.Away.Test = TryRuns; B.Away.TestBags = TryRunBags; TryRuns = 0; }
	B.Step(M);
#if !UE_BUILD_SHIPPING
	if (nrt::TryCrowd >= 0 && int32(M.Game.Time) / 4 != int32(M.Game.Time - M.Dt) / 4) // what a measure with nr.Crowd is worth: how many are drawn, how many of them in the picture
	{
		int32 Used = 0, Front = 0;
		for (const nrp::Bodies::One& O : B.All) if (O.bUsed) { ++Used; const nr::Pt F = nr::Heading(M.View.Eye.Yaw); const float DX = O.ShownX - M.View.Eye.X, DY = O.ShownY - M.View.Eye.Y; Front += DX * F.X + DY * F.Y > .6f * FMath::Sqrt(DX * DX + DY * DY); }
		UE_LOG(LogNRPeople, Display, TEXT("NR_CROWD asked %d, drawn %d, before him %d, relief %d, quality %d"), nrt::TryCrowd, Used, Front, int32(M.Game.bRelief), int32(M.Opt.Quality));
	}
#endif
	for (int32 K = 0; K < nrp::MostBodies; ++K)
	{
		const nrp::Bodies::One& O = B.All[K];
		FNRPeopleWork::FBody& Y = W->Bodies[K];
		if (O.bUsed) Dress(K);
		const bool bSeen = O.bUsed && !O.bTooClose && Y.Figure >= 0;
		if (bSeen)
		{
			UPoseableMeshComponent* C = ToRawPtr(Skins[K]);
			const float Size = O.Dress.Scale / nrp::SizeOf(O.Dress.Figure);
			C->SetWorldTransform(FTransform(Turned(nrp::Rz(O.Move.Face)), NRPlace::At(O.ShownX, O.ShownY, O.ShownZ), FVector(Size)));
			if (O.bMoved || !Y.bSeen) Bend(K);
		}
		if (bSeen != Y.bSeen) Skins[K]->SetVisibility(bSeen);
		Y.bSeen = bSeen;
		Carry(K);
	}
	for (int32 K = 0; K < nrp::MostFlying; ++K)
	{
		const nrp::Bodies::Loose& L = B.Flying[K];
		const bool bSeen = L.Age < 8.f;
		UStaticMeshComponent* C = ToRawPtr(Loose[K]);
		if (bSeen)
		{
			UStaticMesh* Model = ToRawPtr(Pieces[int32(L.What)]);
			if (C->GetStaticMesh() != Model) C->SetStaticMesh(Model);
			const nrp::V At = nrp::OriginOf(L);
			C->SetWorldLocationAndRotation(NRPlace::At(At.X, At.Y, At.Z), Turned(L.Turn));
		}
		if (bSeen != W->bLoose[K]) C->SetVisibility(bSeen);
		W->bLoose[K] = bSeen;
	}
	for (int32 K = 0; K < nrp::MostTorches; ++K)
	{
		const int32 I = B.Torch[K];
		if (I >= 0)
		{
			const nrp::Mover& V = B.All[I].Move;
			for (int32 H = 0; H < V.HoldCount; ++H)
				if (V.Holds[H].What == nrp::EHeld::Torch)
				{
					const nrp::V At = V.World(V.Holds[H].At * nrp::V{0.f, 0.f, .16f});
					const nrp::V Way = nrp::Rz(V.Face) * (V.Holds[H].At.Turn * nrp::V{0.f, 0.f, 1.f});
					Torches[K]->SetWorldLocationAndRotation(NRPlace::At(At.X, At.Y, At.Z), Away(Way).ToOrientationQuat()); // the beam goes along z of the torch
				}
		}
		if ((I >= 0) != W->bTorch[K]) Torches[K]->SetVisibility(I >= 0);
		W->bTorch[K] = I >= 0;
	}
	float Near = 45.f; // of several watchmen only the nearest throws light, the glass glows in every lantern
	nrp::V Flame;
	for (const nrp::Bodies::One& O : B.All)
		if (O.bUsed && O.D < Near)
			for (int32 H = 0; H < O.Move.HoldCount; ++H)
				if (O.Move.Holds[H].What == nrp::EHeld::Lantern) { Near = O.D; Flame = O.Move.World(O.Move.Holds[H].At * nrp::V{0.f, -.20f, 0.f}); }
	const bool bFlame = Near < 45.f;
	if (bFlame) Lantern->SetWorldLocation(NRPlace::At(Flame.X, Flame.Y, Flame.Z));
	if (bFlame != Lantern->IsVisible()) Lantern->SetVisibility(bFlame);
	Shade(M);
}

/** The right figure in the right step of detail, in his own colours. */
void ANRPeople::Dress(int32 K)
{
	const nrp::Bodies::One& O = W->Now.All[K];
	FNRPeopleWork::FBody& Y = W->Bodies[K];
	int32 Figure = -1;
	for (int32 S = 0; S < Steps && Figure < 0; ++S) // the step that is wanted, or another one when its model is missing
	{
		const int32 I = int32(O.Dress.Figure) * Steps + (O.Detail + S) % Steps;
		if (W->Rigs[I].bGood) Figure = I;
	}
	UPoseableMeshComponent* C = ToRawPtr(Skins[K]);
	if (Figure != Y.Figure && Figure >= 0)
	{
		C->SetSkinnedAssetAndUpdate(ToRawPtr(Figures[Figure]));
		C->SetCastShadow(Figure % Steps < 2); // whoever is far away only has the dark spot below him
		if (Colours[K]) C->SetMaterial(0, ToRawPtr(Colours[K]));
		Y.bSeen = false; // bones of another model: bend them in this picture
		C->SetVisibility(false);
	}
	Y.Figure = Figure;
	if (Y.Row != O.Dress.Row && Colours[K])
	{
		Colours[K]->SetVectorParameterValue(TEXT("Row"), FLinearColor(1.f, (float(O.Dress.Row) + .5f) / float(nrp::PaletteRows), 0.f, 0.f));
		Y.Row = O.Dress.Row;
	}
}

void ANRPeople::Bend(int32 K)
{
	const nrp::Bodies::One& O = W->Now.All[K];
	const FNRPeopleWork::FRig& R = W->Rigs[W->Bodies[K].Figure];
	UPoseableMeshComponent* C = ToRawPtr(Skins[K]);
	const int32 Count = R.Bone.Num();
	if (C->BoneSpaceTransforms.Num() != Count) return;
	const nrp::Body& Y = O.Move.B;
	const float Size = nrp::SizeOf(O.Dress.Figure);
	TArray<FTransform>& There = W->There;
	There.SetNum(Count);
	for (int32 I = 0; I < Count; ++I)
	{
		const int32 B = R.Bone[I], Over = R.Over[I];
		if (B < 0) There[I] = Over < 0 ? R.Own[I] : R.Own[I] * There[Over];
		else There[I] = R.Rest[I] * FTransform(Turned(Y.D[B]), Away(Y.P[B]) * Size, FVector(B == nrp::Hat && !O.Dress.bHat ? .001 : 1.)); // below a helmet the hat is gone
		C->BoneSpaceTransforms[I] = Over < 0 ? There[I] : There[I].GetRelativeTransform(There[Over]);
	}
	C->RefreshBoneTransforms(nullptr);
	C->MarkRenderDynamicDataDirty();
}

/** What he wears, his gun and what is in his hands. */
void ANRPeople::Carry(int32 K)
{
	const nrp::Bodies::One& O = W->Now.All[K];
	FNRPeopleWork::FBody& Y = W->Bodies[K];
	bool bNow[Slots] = {};
	if (Y.bSeen)
	{
		const FTransform Him(Turned(nrp::Rz(O.Move.Face)), NRPlace::At(O.ShownX, O.ShownY, O.ShownZ), FVector(O.Dress.Scale));
		const auto Put = [&](int32 S, int32 Piece, const nrp::Spot& At, float Size)
		{
			UStaticMesh* Model = ToRawPtr(Pieces[Piece]);
			if (S >= Slots || !Model) return;
			UStaticMeshComponent* C = ToRawPtr(Bits[K * Slots + S]);
			if (Y.Piece[S] != Piece) C->SetStaticMesh(Model);
			Y.Piece[S] = Piece;
			if (O.bMoved || !Y.bBit[S] || !O.bSeat) C->SetWorldTransform(FTransform(Turned(At.Turn), Away(At.At), FVector(Size)) * Him);
			bNow[S] = true;
		};
		const float Own = 1.f / O.Dress.Scale; // a gun is as big in the hands of a small woman as in those of a tall man
		for (int32 I = 0; I < O.Dress.WornCount; ++I)
		{
			const nrp::EPiece P = O.Dress.Worn[I];
			const bool bMask = P >= nrp::EPiece::Heron && P <= nrp::EPiece::Clock;
			if (bMask && O.D > nrp::MaskOff) continue;
			nrp::Spot At = O.Move.B.Worn(nrp::BoneOf(P));
			if (bMask) At.At += O.Move.MaskFrom();
			Put(I, int32(P), At, 1.f);
		}
		if (O.Move.bGun && O.Move.GunKind >= 0)
		{
			const int32 Kind = int32(nr::GunFrom(O.Move.GunKind));
			nrp::Spot At = O.Move.Gun;
			if (Kind > 3) At.Turn = At.Turn * nrp::Axes({0.f, -1.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}); // the models of the hands point to +x, a figure looks to -y
			Put(4, Kind < 4 ? int32(nrp::EPiece::Alderman) + Kind : int32(nrp::EPiece::Sparrow) + Kind - 4, At, Own);
		}
		for (int32 I = 0; I < O.Move.HoldCount; ++I)
			if (O.Move.Holds[I].What != nrp::EHeld::None) Put(5 + I, int32(nrp::PieceOf(O.Move.Holds[I].What)), O.Move.Holds[I].At, Own);
	}
	for (int32 S = 0; S < Slots; ++S)
	{
		if (bNow[S] != Y.bBit[S]) Bits[K * Slots + S]->SetVisibility(bNow[S]);
		Y.bBit[S] = bNow[S];
	}
}

void ANRPeople::Shade(const nrg::Moment& M)
{
	if (!Shades) return;
	TArray<FTransform>& All = W->There;
	All.SetNum(nrp::MostBodies);
	for (int32 K = 0; K < nrp::MostBodies; ++K)
	{
		const nrp::Bodies::One& O = W->Now.All[K];
		All[K] = FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.001));
		if (!W->Bodies[K].bSeen || O.bSeat || O.D > 34.f) continue;
		const nrp::V Hip = O.Move.World(O.Move.B.P[nrp::Pelvis]), Top = O.Move.World(O.Move.B.P[nrp::Head]);
		const float Long = std::hypot(Top.X - Hip.X, Top.Y - Hip.Y); // a man who lies has a long shade
		All[K] = FTransform(Turned(nrp::Rz(O.Move.Face)), NRPlace::At(Hip.X, Hip.Y, O.ShownZ + .013f), FVector(.80, .72 + 1.7 * Long, 1.));
	}
	Shades->BatchUpdateInstancesTransforms(0, All, true, true, false);
}

bool ANRPeople::Muzzle(int32 Key, FVector& Out) const
{
	const nrp::Bodies::One* O = W ? W->Now.Find(Key) : nullptr;
	if (!O || O->bNew || O->bSeat || !O->Move.bGun) return false;
	const nrp::V P = O->Move.Muzzle();
	Out = NRPlace::At(P.X, P.Y, P.Z);
	return true;
}

bool ANRPeople::Head(int32 Key, FVector& Out) const
{
	const nrp::Bodies::One* O = W ? W->Now.Find(Key) : nullptr;
	if (!O || O->bNew) return false;
	const nrp::V P = O->Move.Middle();
	Out = NRPlace::At(P.X, P.Y, P.Z);
	return true;
}
