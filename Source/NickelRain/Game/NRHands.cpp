// What the player sees of himself, and the things that lie about. The sums are in NRHandsRig.h and NRHandsSums.h; here they only get their models.
#include "Game/NRHands.h"
#include "Game/NRFx.h"
#include "Game/NRGame.h"
#include "Game/NRHandsWork.h"
#include "Game/NRHandsBench.h"
#include "Game/NRPeopleLook.h"
#include "Trial/NRTrialMath.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"

DEFINE_LOG_CATEGORY_STATIC(LogNRHands, Log, All);

#if !UE_BUILD_SHIPPING
// nr.Gun courier: the hands hold that gun, the rules go on with their own. nr.Gun courier reload .4: its move held still at that part. Without a name: as the rules say
// nr.Suit 2: he wears the clothes of the telephone man: 0 his own, 1 night watchman, 2 telephone man, 3 waiter, 4 policeman, 5 his second coat. nr.Suit 2 2.1: and sees himself 2.1 m away, as in a tall mirror
static FAutoConsoleCommand SetSuit(TEXT("nr.Suit"), TEXT("0 to 5 [metres: he stands so far before himself]"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { nrp::Borrowed = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 0, 5) : 0; nrp::ShowHim = A.Num() > 1 ? FCString::Atof(*A[1]) : 0.f; }));
static FAutoConsoleCommand SetVest(TEXT("nr.Vest"), TEXT("0 none, 1 coat with cartridges, 2 padded, 3 steel; without a number as the rules say. See it with nr.Suit 0 2.1"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { nrp::TryVest = A.Num() ? FMath::Clamp(FCString::Atoi(*A[0]), 0, 3) : -1; }));
static FAutoConsoleCommand SetTryGun(TEXT("nr.Gun"), TEXT("sparrow, courier, doorman, canal, nightowl, magistrate, typist, stevedore, ridgeback, foundry, or one of the first four"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
{
	nrh::TryGun = -1;
	nrh::TryClip = nullptr;
	for (const char* K : {"fire", "reload", "reload_empty", "sprint", "melee", "point", "vault", "carry", "draw"}) if (A.Num() > 2 && A[1] == UTF8_TO_TCHAR(K)) nrh::TryClip = K;
	if (A.Num() > 2) nrh::TryAt = FCString::Atod(*A[2]);
	for (int32 K = 0; K < int32(std::size(nrh::GunNames)); ++K) if (A.Num() && A[0] == UTF8_TO_TCHAR(nrh::GunNames[K])) nrh::TryGun = K;
}));
// nr.Work 20 .5: the hands at half of job 20 (the number in nr::EDo: 3 pry, 7 crank, 11 clock, 14 drill, 18 smash, 20 pick up, 21 load, 22 tie, 24 revive). Nothing happens in the rules. Without numbers: off
static FAutoConsoleCommand SetTryWork(TEXT("nr.Work"), TEXT("number of a job, 0 to 1"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
{
	nrh::TryWork = A.Num() ? FCString::Atoi(*A[0]) : 0;
	nrh::TryBusy = A.Num() > 1 ? FCString::Atod(*A[1]) : 0.;
}));
#endif

namespace
{
	constexpr int32 CordPieces = 40;
	constexpr float HandsUp = 54.f;                   // how high the picture of the hands reaches, degrees
	constexpr float Closer = .35f;                    // the hands are drawn at this share of their distance, so that they do not reach into a wall. It does not change how they look
	const char* const Bags[5] = {"SM_T_bag_cash", "SM_T_bag_cash", "SM_T_bag_gold", "SM_T_bag_gold", "SM_T_bag_goods"}; // nr::EBag: none, cash, silver, jewels, furs
	const char* const Loose[] = {"SM_T_bag_cash", "SM_T_bag_gold", "SM_T_bag_goods", "SM_T_drill", "SM_T_drill_chuck", "SM_T_drill_wheel", "SM_T_rounds", "SM_T_doctor", "SM_T_ammo", "SM_T_grenade"};
	const char* const OwnMask = "SM_Mask_Heron";

	/** A thing of the world. Its model looks along +x, that of the browser along +z. RX RY RZ as the browser turns it, order XYZ. */
	FQuat Turned(double RX, double RY, double RZ)
	{
		const nrh::Quat Q = nrh::Quat::About({1, 0, 0}, RX) * nrh::Quat::About({0, 1, 0}, RY) * nrh::Quat::About({0, 0, 1}, RZ);
		return FQuat(-Q.X, -Q.Z, -Q.Y, Q.W) * FQuat(FVector(0, 0, 1), nrh::Pi / 2);
	}
}

ANRHands::ANRHands()
{
	PrimaryActorTick.bCanEverTick = false; // ANRPlayController calls Show
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

UStaticMesh* ANRHands::Mesh(const char* Name)
{
	const FName Key(UTF8_TO_TCHAR(Name));
	if (const TObjectPtr<UStaticMesh>* Known = Meshes.Find(Key)) return ToRawPtr(*Known);
	UStaticMesh* M = NRPlace::Model(UTF8_TO_TCHAR(Name), !std::strncmp(Name, "SM_Spy_", 7) || !std::strncmp(Name, "SM_Dog_", 7) || !std::strncmp(Name, "SM_Ch_", 6) ? TEXT("Town") : TEXT("Hands")); // tells the log once when it is missing
	Meshes.Add(Key, M);
	return M;
}

TArray<FString> ANRHands::Wanted()
{
	TArray<FString> L;
	L.Add(TEXT("Hands/SK_Arms"));
	const auto Add = [&L](const TCHAR* Front, const char* Name) { L.AddUnique(FString::Printf(TEXT("Hands/%s%s"), Front, UTF8_TO_TCHAR(Name))); };
	for (const char* N : nrh::Views) Add(TEXT("SM_H_"), N);
	for (const char* N : Loose) Add(TEXT(""), N);
	for (const char* N : nrh::ToolNames) Add(TEXT(""), N);
	Add(TEXT(""), OwnMask);
	Add(TEXT(""), "SM_FX_Cord");
	Add(TEXT(""), "M_Hands_Mirror");
	return L;
}

UStaticMeshComponent* ANRHands::Near(const char* Name)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	UStaticMesh* M = Mesh(Name);
	C->SetStaticMesh(M);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->SetReceivesDecals(false);
	C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	C->SetLightingChannels(true, true, false);
	// a small part before a wall must not count as hidden behind it: its bounds reach back to the eye
	if (M) C->SetBoundsScale(FMath::Max(1.f, 150.f / FMath::Max(1.f, float(M->GetBounds().SphereRadius))));
	C->SetVisibility(false);
	C->SetupAttachment(Eye);
	C->RegisterComponent();
	return C;
}

void ANRHands::Begin(const FNRParts& All)
{
	FNRPart::Begin(All);
	W = MakeShared<FNRHandsWork>();
	Eye = NewObject<USceneComponent>(this);
	Eye->SetMobility(EComponentMobility::Movable);
	Eye->SetupAttachment(RootComponent);
	Eye->RegisterComponent();
	for (const char* N : nrh::Views)
	{
		ViewMeshes.Add(Near((std::string("SM_H_") + N).c_str()));
		W->ViewNode.push_back(nrh::NodeOf(N));
		W->ViewSeen.push_back(false);
	}
	Mask = Near(OwnMask);
	W->MaskNode = nrh::NodeOf("item_mask");
	for (const char* N : Loose) Mesh(N);
	for (const char* N : nrh::ToolNames) Mesh(N);

	USkeletalMesh* Skin = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/NickelRain/Hands/SK_Arms.SK_Arms"));
	if (!Skin) UE_LOG(LogNRHands, Warning, TEXT("NR_GAME model missing: Hands/SK_Arms"));
	Arms = NewObject<UPoseableMeshComponent>(this);
	Arms->SetMobility(EComponentMobility::Movable);
	Arms->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Arms->SetCastShadow(false);
	Arms->SetReceivesDecals(false);
	Arms->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	Arms->SetLightingChannels(true, true, false);
	Arms->SetBoundsScale(4.f);
	Arms->SetVisibility(false);
	Arms->SetupAttachment(Eye);
	Arms->RegisterComponent();
	if (Skin)
	{
		Arms->SetSkinnedAssetAndUpdate(Skin);
		// the bones hang on the root side by side. How the file turned them on its way in does not matter: only the way from the rest pose to the new one counts
		const FReferenceSkeleton& Sk = Skin->GetRefSkeleton();
		TArray<FTransform> There;
		int32 Known = 0;
		for (int32 K = 0; K < Sk.GetNum(); ++K)
		{
			const int32 Over = Sk.GetParentIndex(K);
			There.Add(Over < 0 ? Sk.GetRefBonePose()[K] : Sk.GetRefBonePose()[K] * There[Over]);
			int32 I = -1;
			for (int32 B = 0; B < int32(std::size(nrh::Bones)); ++B)
				if (Sk.GetBoneName(K) == FName(UTF8_TO_TCHAR(nrh::Bones[B].Name))) I = B;
			W->Bone.Add(I);
			FTransform Rest = There[K];
			if (I >= 0)
			{
				const nrh::BoneDef& D = nrh::Bones[I];
				const FTransform Bind = InView(nrh::Pose{nrh::V3(D.P), {D.Q[0], D.Q[1], D.Q[2], D.Q[3]}});
				Rest = There[K] * Bind.Inverse();
				++Known;
			}
			W->Rest.Add(Rest);
		}
		W->RootBack = There.IsEmpty() ? FTransform::Identity : There[0].Inverse();
		W->bArms = Known == int32(std::size(nrh::Bones)) && Arms->BoneSpaceTransforms.Num() == Sk.GetNum();
		if (!W->bArms) UE_LOG(LogNRHands, Warning, TEXT("NR_GAME arms: %d of %d bones known, %d places for %d bones. They stay hidden"), Known, int32(std::size(nrh::Bones)), Arms->BoneSpaceTransforms.Num(), Sk.GetNum());
	}

	// a breath of light that only the hands get, so that black steel has an edge in a dark street
	Shine = NewObject<UPointLightComponent>(this);
	Shine->SetMobility(EComponentMobility::Movable);
	Shine->SetIntensityUnits(ELightUnits::Candelas);
	Shine->SetIntensity(.05f);
	Shine->SetLightColor(FLinearColor(.72f, .82f, 1.f));
	Shine->SetAttenuationRadius(160.f);
	Shine->SetSourceRadius(12.f);
	Shine->SetCastShadows(false);
	Shine->SetLightingChannels(false, true, false);
	Shine->SetupAttachment(Eye);
	Shine->SetRelativeLocation(FVector(5., -35., 45.));
	Shine->RegisterComponent();

	Cord = NewObject<UInstancedStaticMeshComponent>(this);
	Cord->SetMobility(EComponentMobility::Movable);
	Cord->SetStaticMesh(Mesh("SM_FX_Cord"));
	Cord->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cord->SetCastShadow(false);
	Cord->SetVisibility(false);
	Cord->SetupAttachment(RootComponent);
	Cord->RegisterComponent();
	TArray<FTransform> None;
	None.Init(FTransform(FQuat::Identity, FVector(0, 0, -5000), FVector(.001)), CordPieces);
	Cord->AddInstances(None, false, true);

	HangMirror();
	Camera = All.Eye ? ToRawPtr(All.Eye->Camera) : nullptr;
	if (Camera)
	{
		Camera->SetEnableFirstPersonFieldOfView(true);
		Camera->SetEnableFirstPersonScale(true);
	}
	if (GEngine) GEngine->Exec(GetWorld(), TEXT("r.SetNearClipPlane 1")); // the hands are drawn closer than they are
}

void ANRHands::End()
{
	float Near = 10.f; // Unreal's own, unless the project says otherwise. The view of the editor gets it back
	if (GConfig) GConfig->GetFloat(TEXT("/Script/Engine.Engine"), TEXT("NearClipPlane"), Near, GEngineIni);
	if (GEngine) GEngine->Exec(GetWorld(), *FString::Printf(TEXT("r.SetNearClipPlane %g"), Near));
}

void ANRHands::NewJob(const nrg::Moment& M)
{
	W->Now.Clear();
	W->CordAt = FVector4(0, 0, 0, -9);
	for (FNRHandsWork::FThing& T : W->Things) T.Key = 0;
}

void ANRHands::Show(const nrg::Moment& M)
{
	W->Sight = M.View.Eye;
	W->Now.Show(M, [this](const char* Kind, const nrh::V3& At, double Much)
	{
		if (Parts && Parts->Fx) Parts->Fx->Burst(FName(UTF8_TO_TCHAR(Kind)), NRPlace::At(float(At.X), float(At.Y), float(At.Z)), FVector(0, 0, 1), float(Much));
	});
	ShowLens(M);
	W->bHeld = StepHeld(M);
	if (!ShowBench(M)) { ShowHands(M); ShowHeld(); }
	ShowThings(M);
	ShowCord(M);
	ShowMirror(M);
}

// ---------------------------------------------------------------- the hands

/** The hands have an angle of view of their own, so that a wide view of the world does not stretch them. The wheel of the car stands in the world and has the angle of the world. */
void ANRHands::ShowLens(const nrg::Moment& M)
{
	if (!Camera) return;
	int32 X = 0, Y = 0;
	if (Parts && Parts->Player) Parts->Player->GetViewportSize(X, Y);
	const bool bCar = W->Now.R.bCar;
	Camera->SetFirstPersonFieldOfView(float(nrt::Across(bCar ? M.View.Eye.Up : HandsUp, Y > 0 ? double(X) / double(Y) : 16. / 9.)));
	Camera->SetFirstPersonScale(bCar ? 1.f : Closer);
}

void ANRHands::ShowHands(const nrg::Moment& M)
{
	const nrh::Rig& R = W->Now.R;
	W->bGun = R.bVisible && R.Holds() && R.A.bGun && !R.bCar;
	// into a cinematic sequence and out of it the hands sink out of the picture, they do not vanish
	const float Gone = M.Game.Scene.Id > 0.f ? M.Game.Scene.Blend * 2.5f : 0.f;
	const bool bSeen = R.bVisible && (M.View.bHands || (Gone > 0.f && Gone < 1.f)) && !M.View.bScoped;
	const nrt::Sight& E = M.View.Eye;
	const FRotator Way = NRPlace::Turned(E.Pitch, E.Yaw, E.Roll);
	Eye->SetWorldLocationAndRotation(NRPlace::At(E.X, E.Y, E.Z) - Way.RotateVector(FVector(0, 0, 45. * Gone)), Way);
	for (int32 K = 0; K < ViewMeshes.Num(); ++K)
	{
		bool bNow = bSeen && R.A.Sees(K);
		const nrh::Piece Is = bNow ? nrh::PieceOf(nrh::Views[K], R.A.G) : nrh::Piece();
		if (Is.Slot >= 0) bNow = nrh::Worn(R.A.G, Is.Slot) == Is.Kind;
		if (bNow)
		{
			nrh::Pose At = R.Root * R.A.Out[W->ViewNode[size_t(K)]];
			if (Is.bFront) At = At * nrh::Pose{{0, 0, -nrh::Reach(R.A.G)}, {}};
			ViewMeshes[K]->SetRelativeTransform(InView(At));
		}
		if (bNow != W->ViewSeen[size_t(K)]) ViewMeshes[K]->SetVisibility(bNow);
		W->ViewSeen[size_t(K)] = bNow;
	}
	const bool bMask = bSeen && W->MaskNode >= 0 && (R.A.Shown & nrh::IMask) != 0;
	if (bMask) Mask->SetRelativeTransform(InView(R.Root * R.A.Out[W->MaskNode])); // its model looks ahead, away from the eye: he sees the inside
	if (bMask != W->bMask) Mask->SetVisibility(bMask);
	W->bMask = bMask;
	const bool bArms = bSeen && W->bArms;
	if (bArms) ShowArms();
	if (bArms != Arms->IsVisible() && !W->bHeld) Arms->SetVisibility(bArms);
	if (bSeen != Shine->IsVisible() && !W->bHeld) Shine->SetVisibility(bSeen);
}

void ANRHands::ShowArms() { Borrow(nrp::Borrowed); PutArms({W->Now.R.A, W->Now.R.Root}); }

/** Sleeves, buttons and gloves of the clothes he wears. */
void ANRHands::Borrow(int32 Suit)
{
	if (Suit == Borrowed) return;
	Borrowed = Suit;
	struct FLook { FLinearColor Dye, Trim, Braid, Button, Glove; float Cotton; };
	static const FLook Looks[] = {
		{FLinearColor::Black, FLinearColor::Black, FLinearColor::Black, FLinearColor::White, FLinearColor::Black, 0.f},
		{{.016f, .017f, .021f}, {.011f, .012f, .015f}, FLinearColor::Black, {1.f, 1.f, 1.f}, {.110f, .048f, .020f}, .85f},
		{{.120f, .090f, .050f}, {.085f, .062f, .032f}, FLinearColor::Black, {1.f, 1.f, 1.f}, {.230f, .125f, .048f}, 0.f},
		{{.600f, .580f, .530f}, {.560f, .540f, .490f}, FLinearColor::Black, {.6f, .6f, .7f}, {.600f, .580f, .540f}, .85f},
		{{.012f, .018f, .040f}, {.009f, .013f, .030f}, {.420f, .290f, .070f}, {18.f, 15.f, 6.f}, {.014f, .013f, .014f}, 0.f},
		{{.230f, .165f, .090f}, {.150f, .105f, .056f}, FLinearColor::Black, {1.f, 1.f, 1.f}, {.045f, .020f, .010f}, 0.f}};
	const FLook& Q = Looks[FMath::Clamp(Suit, 0, 5)];
	const float Worn = Suit > 0 ? 1.f : 0.f;
	const TArray<FName> Slots = Arms->GetMaterialSlotNames();
	for (int32 K = 0; K < Slots.Num(); ++K)
	{
		UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(Arms->GetMaterial(K));
		if (!M) M = Arms->CreateDynamicMaterialInstance(K);
		if (!M) continue;
		const FString Name = M->GetBaseMaterial() ? M->GetBaseMaterial()->GetName() : Slots[K].ToString();
		const bool bGlove = Name.Contains(TEXT("Glove"));
		M->SetScalarParameterValue(TEXT("Worn"), Worn);
		M->SetScalarParameterValue(TEXT("Cotton"), Q.Cotton);
		M->SetVectorParameterValue(TEXT("Dye"), bGlove ? Q.Glove : Q.Dye);
		M->SetVectorParameterValue(TEXT("Trim"), Q.Trim);
		M->SetVectorParameterValue(TEXT("Braid"), Q.Braid);
		M->SetVectorParameterValue(TEXT("Tint"), Q.Button);
	}
}

void ANRHands::PutArms(const FNRArmsAt& R)
{
	for (int32 K = 1; K < W->Bone.Num(); ++K)
		if (W->Bone[K] >= 0) Arms->BoneSpaceTransforms[K] = W->Rest[K] * InView(R.Root * R.A.Bone(W->Bone[K])) * W->RootBack;
	Arms->RefreshBoneTransforms(nullptr);
	Arms->MarkRenderDynamicDataDirty();
}

bool ANRHands::Muzzle(FVector& Out) const
{
	if (!W || !W->bGun) return false;
	const nrh::Rig& R = W->Now.R;
	const double* const M = nrh::Guns[R.A.G].Muzzle;
	const double End[3] = {M[0], M[1], M[2] - nrh::Reach(R.A.G)};
	const nrh::V3 P = nrh::Through(R.Root * R.A.World(End), std::tan(HandsUp / 2 * nrh::Pi / 180), std::tan(W->Sight.Up / 2 * nrh::Pi / 180), nrh::OneHanded(R.A.G) ? .62 : .85);
	Out = NRPlace::At(W->Sight.X, W->Sight.Y, W->Sight.Z) + NRPlace::Turned(W->Sight.Pitch, W->Sight.Yaw, W->Sight.Roll).Quaternion().RotateVector(InView(P));
	return true;
}

bool ANRHands::Hushed() const { return W && W->bGun && nrh::Silenced(W->Now.R.A.G); }

bool ANRHands::Port(FVector& Out, FVector& Way) const
{
	if (!W || !W->bGun || W->Now.R.A.G == 0) return false; // the revolver keeps its cases
	const nrh::Rig& R = W->Now.R;
	const nrh::V3 P = nrh::Through(R.Root * R.A.World(nrh::Guns[R.A.G].Port), std::tan(HandsUp / 2 * nrh::Pi / 180), std::tan(W->Sight.Up / 2 * nrh::Pi / 180), .5);
	const FQuat Q = NRPlace::Turned(W->Sight.Pitch, W->Sight.Yaw, W->Sight.Roll).Quaternion();
	Out = NRPlace::At(W->Sight.X, W->Sight.Y, W->Sight.Z) + Q.RotateVector(InView(P));
	Way = Q.RotateVector(FVector(-.12, .82, .56));
	return true;
}

// ---------------------------------------------------------------- things in the world

void ANRHands::Put(int32 Key, const char* Name, const FTransform& At)
{
	int32 Slot = -1, Free = -1;
	for (int32 K = 0; K < int32(W->Things.size()); ++K)
	{
		const FNRHandsWork::FThing& T = W->Things[size_t(K)];
		if (T.Key == Key) { Slot = K; break; }
		if (T.Key == 0 && (Free < 0 || T.Name == Name)) Free = K;
	}
	if (Slot < 0) Slot = Free;
	if (Slot < 0)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(true);
		C->SetVisibility(false);
		C->SetupAttachment(RootComponent);
		C->RegisterComponent();
		Slot = Things.Add(C);
		W->Things.push_back({});
	}
	FNRHandsWork::FThing& T = W->Things[size_t(Slot)];
	UStaticMeshComponent* C = ToRawPtr(Things[Slot]);
	if (T.Name != Name) C->SetStaticMesh(Mesh(Name));
	C->SetWorldTransform(At);
	if (!T.bSeen) C->SetVisibility(true);
	T = {Key, Name, true, true};
}

void ANRHands::ShowThings(const nrg::Moment& M)
{
	for (FNRHandsWork::FThing& T : W->Things) T.bUsed = false;
	W->Time = FMath::Fmod(W->Time + M.WorldDt, 600.f);
	const nrt::Sight& E = M.View.Eye;
	for (const nrg::Thing& T : M.S.Things)
	{
		const FVector P = NRPlace::At(T.X, T.Y, T.Z);
		const FQuat Q = NRPlace::Facing(T.Yaw + UE_PI).Quaternion();
		const int32 Key = 1 + T.Id;
		switch (T.Kind)
		{
		case nr::EThing::Bag:
			if (T.Z > .4f && FMath::Square(T.X - E.X) + FMath::Square(T.Y - E.Y) + FMath::Square(T.Z - E.Z) < 1.69f) break; // his own, just thrown: it would fill the picture
			Put(Key, Bags[FMath::Clamp(int32(T.State), 0, 4)], FTransform(Q, P));
			break;
		case nr::EThing::Drill:
		{
			FTransform At(Q, P);
			if (T.State == float(int(nr::EDrill::Running)))
			{
				W->Spin = FMath::Fmod(W->Spin + M.WorldDt, 60.f);
				At.SetLocation(P + FVector(FMath::Sin(W->Time * 90.f) * .12, 0, FMath::Sin(W->Time * 77.f) * .10));
			}
			Put(Key, "SM_T_drill", At);
			Put(Key + 100000, "SM_T_drill_chuck", FTransform(FQuat(FVector(1, 0, 0), W->Spin * 30.f), FVector(6., 0., 0.)) * At); // where they sit: Art/unreal/hands/manifest.json
			Put(Key + 200000, "SM_T_drill_wheel", FTransform(FQuat(FVector(1, 0, 0), W->Spin * .5f), FVector(29.2, -8.4, -.4)) * At);
			break;
		}
		case nr::EThing::Ammo: Put(Key, "SM_T_rounds", FTransform(Q, P)); break;
		case nr::EThing::DoctorsBag: Put(Key, "SM_T_doctor", FTransform(Q, P)); break;
		case nr::EThing::AmmoCrate: Put(Key, "SM_T_ammo", FTransform(Q, P)); break;
		case nr::EThing::Gadget: Put(Key, nrh::ToolNames[FMath::Clamp(int32(T.State), 0, 7)], FTransform(Q, P)); break;
		case nr::EThing::Grenade: Put(Key, "SM_T_grenade", FTransform(Turned(W->Time * 9., W->Time * 5., 0), P)); break;
		default: break; // gas and smoke: NRFx. Cars, sawhorses, targets: NRTown
		}
	}
	// a gadget in the air, or at work after the rules are done with it
	int32 Number = 0;
	for (const nrh::Tool& T : W->Now.T.All)
	{
		++Number;
		if (T.bShown) Put(300000 + Number, nrh::ToolNames[T.Kind], FTransform(Turned(T.RX, T.RY, T.RZ), NRPlace::At(float(T.At.X), float(T.At.Y), float(T.At.Z)), FVector(T.Size)));
	}
	for (int32 K = 0; K < Things.Num(); ++K)
	{
		FNRHandsWork::FThing& T = W->Things[size_t(K)];
		if (T.bUsed || !T.bSeen) continue;
		T.bSeen = false;
		T.Key = 0;
		Things[K]->SetVisibility(false);
	}
}

void ANRHands::ShowCord(const nrg::Moment& M)
{
	const nrg::Thing* D = nullptr;
	for (const nrg::Thing& T : M.S.Things) if (T.Kind == nr::EThing::Drill) D = &T;
	const bool bCord = D && M.S.Gray <= 0.f;
	if (bCord)
	{
		const FVector4 At(D->X, D->Y, D->Z, D->Yaw);
		if (FMath::Abs(At.X - W->CordAt.X) + FMath::Abs(At.Y - W->CordAt.Y) + FMath::Abs(At.Z - W->CordAt.Z) + FMath::Abs(At.W - W->CordAt.W) > 1e-4)
		{
			W->CordAt = At;
			const std::vector<nrh::V3> P = nrh::Cord(At.X, At.Y, At.Z, At.W, CordPieces);
			TArray<FTransform> L;
			for (size_t K = 0; K < size_t(CordPieces); ++K)
			{
				const nrh::V3 Mid = (P[K] + P[K + 1]) * .5;
				const FVector A = NRPlace::At(float(P[K].X), float(P[K].Y), float(P[K].Z)), B = NRPlace::At(float(P[K + 1].X), float(P[K + 1].Y), float(P[K + 1].Z));
				L.Add(FTransform((B - A).Rotation().Quaternion(), NRPlace::At(float(Mid.X), float(Mid.Y), float(Mid.Z)), FVector((P[K + 1] - P[K]).Length() * 1.04, .0052, .0052)));
			}
			Cord->BatchUpdateInstancesTransforms(0, L, true, true, true);
		}
	}
	if (bCord != W->bCord) Cord->SetVisibility(bCord);
	W->bCord = bCord;
}
