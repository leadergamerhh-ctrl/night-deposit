// Draws what NRFxSums.h works out: seven sets of copies and six small lamps, made once and used again. No Niagara: such an asset cannot be written as text.
//
// The kinds for Burst. Much 1 is the usual amount; it grows with it.
//   Glass       splinters of a pane, 26             Sparks      steel on steel, 10          Spark       a single one
//   Chips       splinters of wood, 7                Dust        plaster, 5 clouds           Smoke       6 grey clouds
//   Steam       2 pale clouds that rise             Splash      5 drops of water            Wound       modest; over 1: on armour
//   Flash       muzzle of a gun with its lamp, Much is its size: revolver 1, shotgun 1.5, machine gun .75, rifle 1.35
//   ToolSmoke ToolGas SleepGas ToolLands Rattle Tick Fuse SmokeLater    gadgets, for NRHands
#include "Game/NRFx.h"
#include "Game/NRFxSums.h"
#include "Game/NRHands.h"
#include "Game/NRPeople.h"
#include "Trial/NRTrialMath.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogNRFx, Log, All);

struct FNRFxWork
{
	struct FCopies { int32 Shown = 0; bool bMoves = false; };
	nrfx::Fx Now;
	nrfx::Lent Lent;
	TArray<nrfx::Card> Lit, Bright;
	TArray<FTransform> Places;                        // used again in every picture
	FCopies Smoke, Light, Brass, Hulls, Chips, Shards;
	FVector Away = FVector(0, 0, -5000);              // copies that are not needed wait here, without a size
};

namespace
{
	constexpr int32 CardNumbers = 7;                  // red green blue alpha, column and row of the picture, which of its channels
	constexpr float Candela = 32.f;                   // one unit of the browser's lights
	const TCHAR* const Models[] = {TEXT("SM_FX_Quad"), TEXT("SM_FX_Brass"), TEXT("SM_FX_Hull"), TEXT("SM_FX_Chip")};
	const TCHAR* const Looks[] = {TEXT("M_FX_Smoke"), TEXT("M_FX_Light"), TEXT("M_FX_Mark"), TEXT("M_FX_Brass"), TEXT("M_FX_Hull"), TEXT("M_FX_Chip"), TEXT("M_FX_Shard")};

	FVector At(const nrfx::P3& P) { return NRPlace::At(P.X, P.Y, P.Z); }
	FVector Way(const nrfx::P3& P) { return FVector(P.X, -P.Y, P.Z); }
	nrfx::P3 Back(const FVector& P) { const nrt::Place Q = nrt::ToRules({P.X, P.Y, P.Z}); return {float(Q.X), float(Q.Y), float(Q.Z)}; }

	/** Loose pieces: the moving ones first, lying ones stay where they are. */
	template <class ListT>
	void Pieces(UInstancedStaticMeshComponent* C, const ListT& All, FNRFxWork::FCopies& Was, TArray<FTransform>& Places, const FVector& Away, bool bTint)
	{
		int32 Shown = 0;
		bool bMoves = false;
		for (const nrfx::Loose& L : All)
			if (L.T > 0.f) { ++Shown; bMoves |= !L.bRest || L.T < .34f; }
		if (!bMoves && !Was.bMoves && Shown == Was.Shown) return; // all of them lie still, as before
		Places.Reset();
		int32 K = 0;
		for (const nrfx::Loose& L : All)
		{
			if (L.T > 0.f)
			{
				const float Fade = FMath::Min(1.f, L.T * 3.f); // the last moment: it shrinks away
				Places.Add(FTransform(FRotator(L.Pitch * nrt::Degree, -L.Yaw * nrt::Degree, L.Roll * nrt::Degree), At(L.P), FVector(L.SX, L.SY, L.SZ) * Fade));
				if (bTint)
				{
					const float D[3] = {L.C.R, L.C.G, L.C.B};
					C->SetCustomData(K, MakeArrayView(D, 3), false);
				}
			}
			else Places.Add(FTransform(FQuat::Identity, Away, FVector(.0001)));
			++K;
		}
		C->BatchUpdateInstancesTransforms(0, Places, true, true, true);
		if ((Shown > 0) != (Was.Shown > 0)) C->SetVisibility(Shown > 0);
		Was = {Shown, bMoves};
	}
}

ANRFx::ANRFx()
{
	PrimaryActorTick.bCanEverTick = false; // ANRPlayController calls Show
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

TArray<FString> ANRFx::Wanted()
{
	TArray<FString> L;
	for (const TCHAR* N : Models) L.Add(FString::Printf(TEXT("Hands/%s"), N));
	for (const TCHAR* N : Looks) L.Add(FString::Printf(TEXT("Hands/%s"), N));
	return L;
}

UInstancedStaticMeshComponent* ANRFx::Many(const TCHAR* Model, const TCHAR* Look, int32 Count, int32 Numbers)
{
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(NRPlace::Model(Model, TEXT("Hands")));
	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/NickelRain/Hands/%s.%s"), Look, Look));
	if (M)
	{
		M->CacheShaders(EMaterialShaderPrecompileMode::Synchronous); // or the first shell flies in the pale colour of a material that is not ready
		C->SetMaterial(0, M);
	}
	else UE_LOG(LogNRFx, Warning, TEXT("NR_GAME material missing: Hands/%s"), Look);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->SetReceivesDecals(false);
	C->SetNumCustomDataFloats(Numbers);
	C->SetVisibility(false);
	C->SetupAttachment(RootComponent);
	C->RegisterComponent();
	TArray<FTransform> L;
	L.Init(FTransform(FQuat::Identity, W->Away, FVector(.0001)), Count);
	C->AddInstances(L, false, true);
	return C;
}

void ANRFx::Begin(const FNRParts& All)
{
	FNRPart::Begin(All);
	W = MakeShared<FNRFxWork>();
	Smoke = Many(TEXT("SM_FX_Quad"), TEXT("M_FX_Smoke"), nrfx::Caps[2], CardNumbers);
	Light = Many(TEXT("SM_FX_Quad"), TEXT("M_FX_Light"), nrfx::Caps[2], CardNumbers);
	Marks = Many(TEXT("SM_FX_Quad"), TEXT("M_FX_Mark"), nrfx::Marks, 2);
	Brass = Many(TEXT("SM_FX_Brass"), TEXT("M_FX_Brass"), nrfx::Brasses, 0);
	Hulls = Many(TEXT("SM_FX_Hull"), TEXT("M_FX_Hull"), nrfx::Hulls, 0);
	Chips = Many(TEXT("SM_FX_Chip"), TEXT("M_FX_Chip"), nrfx::Chips, 3);
	Shards = Many(TEXT("SM_FX_Chip"), TEXT("M_FX_Shard"), nrfx::Shards, 0);
	Marks->SetTranslucentSortPriority(-2); // on the wall, behind every cloud
	Light->SetTranslucentSortPriority(1);
	for (int32 K = 0; K < nrfx::Lights; ++K)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f);
		L->SetSourceRadius(4.f);
		L->SetCastShadows(false);
		L->SetVisibility(false);
		L->SetupAttachment(RootComponent);
		L->RegisterComponent();
		Lamps.Add(L);
	}
	W->Lent.Muzzle = [this](nrfx::P3& P) { FVector V; if (!Parts || !Parts->Hands || !Parts->Hands->Muzzle(V)) return false; P = Back(V); return true; };
	W->Lent.Port = [this](nrfx::P3& P) { FVector V, D; if (!Parts || !Parts->Hands || !Parts->Hands->Port(V, D)) return false; P = Back(V); return true; };
	W->Lent.Hushed = [this] { return Parts && Parts->Hands && Parts->Hands->Hushed(); };
	W->Lent.Gun = [this](int Who, nrfx::P3& P) { FVector V; if (!Parts || !Parts->People || !Parts->People->Muzzle(Who, V)) return false; P = Back(V); return true; };
	W->Lent.Head = [this](int Who, nrfx::P3& P) { FVector V; if (!Parts || !Parts->People || !Parts->People->Head(Who, V)) return false; P = Back(V); return true; };
}

void ANRFx::NewJob(const nrg::Moment& M)
{
	W->Now.Clear(M.World.Town());
}

void ANRFx::Burst(FName Kind, const FVector& Where, const FVector& Dir, float Much)
{
	if (!W) return;
	const FString Name = Kind.ToString();
	if (!W->Now.Burst(TCHAR_TO_UTF8(*Name), Back(Where), {float(Dir.X), float(-Dir.Y), float(Dir.Z)}, Much)) UE_LOG(LogNRFx, Warning, TEXT("NR_GAME no such effect: %s"), *Name);
}

void ANRFx::Show(const nrg::Moment& M)
{
	W->Now.Show(M, W->Lent);
	const nrt::Sight& E = M.View.Eye;
	W->Away = NRPlace::At(E.X, E.Y, E.Z); // copies without a size keep the bounds of the set around the eye
	ShowCards(M);
	ShowMarks();
	ShowLamps();
	Pieces(ToRawPtr(Brass), W->Now.Brass, W->Brass, W->Places, W->Away, false);
	Pieces(ToRawPtr(Hulls), W->Now.Hull, W->Hulls, W->Places, W->Away, false);
	Pieces(ToRawPtr(Chips), W->Now.Chip, W->Chips, W->Places, W->Away, true);
	Pieces(ToRawPtr(Shards), W->Now.Shard, W->Shards, W->Places, W->Away, false);
}

void ANRFx::ShowCards(const nrg::Moment& M)
{
	const nrt::Sight& E = M.View.Eye;
	const nrfx::P3 Eye{E.X, E.Y, E.Z};
	nrfx::P3 F, R, U;
	nrfx::Fx::Frame(E, F, R, U);
	W->Lit.Reset();
	W->Bright.Reset();
	nrfx::Card C;
	for (const nrfx::Puff& P : W->Now.Puffs)
		if (nrfx::Fx::Draw(P, Eye, R, U, C)) (C.Kind == nrfx::ECard::Smoke || C.Kind == nrfx::ECard::Drop ? W->Lit : W->Bright).Add(C);
	// clouds lie over each other: the far ones first. Lights only add up, for them the order does not matter
	W->Lit.Sort([&](const nrfx::Card& A, const nrfx::Card& B) { const nrfx::P3 X = A.At - Eye, Y = B.At - Eye; return X.Dot(X) > Y.Dot(Y); });
	const auto Put = [this](UInstancedStaticMeshComponent* To, const TArray<nrfx::Card>& L, FNRFxWork::FCopies& Was)
	{
		const int32 N = FMath::Min(L.Num(), int32(nrfx::Caps[2])), All = FMath::Max(N, Was.Shown);
		if (!All) return;
		W->Places.Reset();
		for (int32 K = 0; K < All; ++K)
		{
			if (K >= N) { W->Places.Add(FTransform(FQuat::Identity, W->Away, FVector(.0001))); continue; }
			const nrfx::Card& Q = L[K];
			W->Places.Add(FTransform(FRotationMatrix::MakeFromXZ(Way(Q.N), Way(Q.Up)).ToQuat(), At(Q.At), FVector(1., Q.Wide, Q.High)));
			const bool bOther = Q.Kind == nrfx::ECard::Drop || Q.Kind == nrfx::ECard::Star; // smoke is in red, drops, sparks and glow in blue, the star of a muzzle in green
			const float D[CardNumbers] = {Q.C.R, Q.C.G, Q.C.B, Q.A, float(Q.Cell & 3), float(Q.Cell >> 2), bOther ? 1.f : 0.f};
			To->SetCustomData(K, MakeArrayView(D, CardNumbers), false);
		}
		To->BatchUpdateInstancesTransforms(0, W->Places, true, true, true);
		if ((N > 0) != (Was.Shown > 0)) To->SetVisibility(N > 0);
		Was.Shown = N;
	};
	Put(ToRawPtr(Smoke), W->Lit, W->Smoke);
	Put(ToRawPtr(Light), W->Bright, W->Light);
}

void ANRFx::ShowMarks()
{
	if (!W->Now.bMarksNew) return;
	W->Now.bMarksNew = false;
	W->Places.Reset();
	const int32 N = FMath::Min(W->Now.Holed, int32(nrfx::Marks));
	for (int32 K = 0; K < nrfx::Marks; ++K)
	{
		if (K >= N) { W->Places.Add(FTransform(FQuat::Identity, W->Away, FVector(.0001))); continue; }
		const nrfx::Mark& Q = W->Now.Holes[size_t(K)];
		const FVector Out = Way(Q.N);
		const FQuat Flat = FRotationMatrix::MakeFromXZ(Out, FMath::Abs(Out.Z) > .9 ? FVector(1, 0, 0) : FVector(0, 0, 1)).ToQuat();
		W->Places.Add(FTransform(FQuat(Out, Q.Spin) * Flat, At(Q.P), FVector(1., Q.Size, Q.Size)));
		const float D[2] = {float(Q.Cell & 3), float(Q.Cell >> 2)};
		Marks->SetCustomData(K, MakeArrayView(D, 2), false);
	}
	Marks->BatchUpdateInstancesTransforms(0, W->Places, true, true, true);
	Marks->SetVisibility(N > 0);
}

void ANRFx::ShowLamps()
{
	float Sum = 0.f; // when everybody fires in one room their flashes together must not turn it white
	for (const nrfx::Flash& Q : W->Now.Glows) Sum += Q.Now() * FMath::Max3(Q.C.R, Q.C.G, Q.C.B);
	const float Fair = Sum > 7.f ? 7.f / Sum : 1.f;
	for (int32 K = 0; K < Lamps.Num(); ++K)
	{
		const nrfx::Flash& Q = W->Now.Glows[size_t(K)];
		UPointLightComponent* L = ToRawPtr(Lamps[K]);
		const float Much = Q.Now(), Top = FMath::Max3(Q.C.R, Q.C.G, Q.C.B);
		const bool bOn = Much > 0.f && Top > 0.f;
		if (bOn)
		{
			L->SetWorldLocation(At(Q.P));
			L->SetLightColor(FLinearColor(Q.C.R / Top, Q.C.G / Top, Q.C.B / Top));
			L->SetIntensity(Top * Much * Candela * Fair);
			L->SetAttenuationRadius(Q.Reach * 100.f);
		}
		if (bOn != L->IsVisible()) L->SetVisibility(bOn);
	}
}
