// What the player sees of himself, and the things that lie about. The sums are in NRHandsRig.h and NRHandsSums.h; here they only get their models.
#include "Game/NRHands.h"
#include "Game/NRFx.h"
#include "Game/NRGame.h"
#include "Game/NRHandsSums.h"
#include "Game/NRHandsBench.h"
#include "Trial/NRTrialMath.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"

DEFINE_LOG_CATEGORY_STATIC(LogNRHands, Log, All);

struct FNRArmsAt { const nrh::Arms& A; const nrh::Pose& Root; };

struct FNRHandsWork
{
	struct FThing { int32 Key = 0; const char* Name = nullptr; bool bUsed = false, bSeen = false; };
	nrh::Worker Now;
	std::vector<int> ViewNode;                        // node of each model of the view
	std::vector<bool> ViewSeen;
	int32 MaskNode = -1;
	bool bMask = false, bArms = false, bArmsTold = false;
	TArray<FTransform> Rest;                          // for each bone of SK_Arms as it came in: from its place there to how the rules' rest pose has it
	TArray<int32> Bone;                               // which bone of nrh::Bones it is, or -1
	FTransform RootBack;
	std::vector<FThing> Things;
	float Spin = 0.f, Time = 0.f;                     // of the bit
	FVector4 CordAt = FVector4(0, 0, 0, -9);
	bool bCord = false;
	// the eye of this picture, for Muzzle and Port
	nrt::Sight Sight;
	bool bGun = false;
};

#if !UE_BUILD_SHIPPING
// nr.Gun courier: the hands hold that gun, the rules go on with their own. nr.Gun courier reload .4: its move held still at that part. Without a name: as the rules say
static FAutoConsoleCommand SetTryGun(TEXT("nr.Gun"), TEXT("sparrow, courier, doorman, canal, or one of the first four"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
{
	nrh::TryGun = -1;
	nrh::TryClip = nullptr;
	for (const char* K : {"fire", "reload", "reload_empty", "sprint", "melee", "point"}) if (A.Num() > 2 && A[1] == UTF8_TO_TCHAR(K)) nrh::TryClip = K;
	if (A.Num() > 2) nrh::TryAt = FCString::Atod(*A[2]);
	for (int32 K = 0; K < int32(std::size(nrh::GunNames)); ++K) if (A.Num() && A[0] == UTF8_TO_TCHAR(nrh::GunNames[K])) nrh::TryGun = K;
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

	// The frame of the hands (x right, y up, -z ahead, metres) to Unreal's (x ahead, y right, z up, centimetres)
	FVector InView(const nrh::V3& P) { return FVector(-P.Z, P.X, P.Y) * 100.0; }
	FQuat InView(const nrh::Quat& Q) { return FQuat(Q.Z, -Q.X, -Q.Y, Q.W); }
	FTransform InView(const nrh::Pose& P) { return FTransform(InView(P.Q), InView(P.P)); }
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
	UStaticMesh* M = NRPlace::Model(UTF8_TO_TCHAR(Name), TEXT("Hands")); // tells the log once when it is missing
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
	if (!ShowBench(M)) ShowHands(M);
	ShowThings(M);
	ShowCord(M);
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
		const int32 Slot = bNow ? nrh::SlotOf(nrh::Views[K], R.A.G) : -1, New = bNow ? nrh::NewOf(nrh::Views[K], R.A.G) : -1;
		if (New >= 0) bNow = nrh::Fitted[R.A.G][New];
		if (Slot >= 0 && nrh::Own[R.A.G][Slot] && nrh::Fitted[R.A.G][Slot]) bNow = false; // the new one hangs in its place
		if (bNow)
		{
			FTransform At = InView(R.Root * R.A.Out[W->ViewNode[size_t(K)]]);
			if (Slot >= 0 && nrh::Fitted[R.A.G][Slot])
			{
				At = InView(R.Root * R.A.Out[W->ViewNode[size_t(K)]] * nrh::Pose{nrh::Shift[R.A.G][Slot], {}});
				At.SetScale3D(FVector(nrh::NewSize[Slot].Z, nrh::NewSize[Slot].X, nrh::NewSize[Slot].Y));
			}
			ViewMeshes[K]->SetRelativeTransform(At);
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
	if (bArms != Arms->IsVisible()) Arms->SetVisibility(bArms);
	if (bSeen != Shine->IsVisible()) Shine->SetVisibility(bSeen);
}

void ANRHands::ShowArms() { PutArms({W->Now.R.A, W->Now.R.Root}); }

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
	const double End[3] = {M[0], M[1], M[2] - (nrh::Fitted[R.A.G][nrh::SlotBarrel] ? nrh::Longer[R.A.G] : 0.)};
	const nrh::V3 P = nrh::Through(R.Root * R.A.World(End), std::tan(HandsUp / 2 * nrh::Pi / 180), std::tan(W->Sight.Up / 2 * nrh::Pi / 180), nrh::OneHanded(R.A.G) ? .62 : .85);
	Out = NRPlace::At(W->Sight.X, W->Sight.Y, W->Sight.Z) + NRPlace::Turned(W->Sight.Pitch, W->Sight.Yaw, W->Sight.Roll).Quaternion().RotateVector(InView(P));
	return true;
}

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

// ---------------------------------------------------------------- the workbench from close by

struct FNRBenchWork
{
	struct FBit { int32 View = 0, Set = -1; };        // Set: -1 on the gun, otherwise the slot of the new piece it belongs to
	nrh::Bench B;
	nrh::Arms A;
	TArray<FBit> Bits;
	int32 Gun = -1, Slot = -1;
	double T = 0, Clock = 0, In = 0, Hold = -1;       // In: how far the eye is down at the mat. Hold: the moment a tester wants to look at
	bool bOn = false, bOdd = false, bKey = false;
	FVector2D From = FVector2D::ZeroVector;
};

#if !UE_BUILD_SHIPPING
// nr.Bench courier barrel: he fits a new barrel at the workbench. nr.Bench courier barrel .4: held still at that part. nr.Bench courier: only the close view. nr.Bench: back. E or the left button cuts it short, once more leaves
static TArray<FString> TryBench;
static bool bTryBench = false;
static FAutoConsoleCommand SetTryBench(TEXT("nr.Bench"), TEXT("gun barrel|sight|magazine|grip|action"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryBench = A; bTryBench = true; }));
#endif

bool ANRHands::ShowBench(const nrg::Moment& M)
{
	// the middle of the mat, 1.2 cm over the wood of Art/hideout.py; he looks towards +x of the rules there
	static constexpr float X = -74.76f, Y = 21.32f;
	if (!Bench) Bench = MakeShared<FNRBenchWork>();
	FNRBenchWork& Q = *Bench;
	const float High = M.World.Ground(-76.f, 21.3f) + .9565f;
	const FTransform Mat(NRPlace::Turned(0.f, -UE_PI / 2.f, 0.f), NRPlace::At(X, Y, High));
	const bool bNear = FMath::Square(M.View.Eye.X - X) + FMath::Square(M.View.Eye.Y - Y) < 12.f * 12.f;
	if (!BenchLamp)
	{
		if (!bNear) return false;
		BenchLamp = NewObject<USpotLightComponent>(this);
		BenchLamp->SetMobility(EComponentMobility::Movable);
		BenchLamp->SetIntensityUnits(ELightUnits::Candelas);
		BenchLamp->SetIntensity(1.1f);
		BenchLamp->SetLightColor(FLinearColor(1.f, .74f, .46f));
		BenchLamp->SetAttenuationRadius(260.f);
		BenchLamp->SetInnerConeAngle(34.f);
		BenchLamp->SetOuterConeAngle(62.f);
		BenchLamp->SetSourceRadius(3.f);
		BenchLamp->SetCastShadows(true);
		BenchLamp->SetLightingChannels(true, true, false);
		BenchLamp->SetupAttachment(RootComponent);
		BenchLamp->SetWorldLocation(Mat.TransformPosition(InView(nrh::V3(.20, .50, -.10))));
		BenchLamp->SetWorldRotation(Mat.TransformVectorNoScale(InView(nrh::V3(-.12, -.50, .13))).Rotation());
		BenchLamp->RegisterComponent();
		BenchIdle = NewObject<UStaticMeshComponent>(this);
		BenchIdle->SetMobility(EComponentMobility::Movable);
		BenchIdle->SetStaticMesh(Mesh("SM_Gun_Alderman"));
		BenchIdle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BenchIdle->SetupAttachment(RootComponent);
		BenchIdle->RegisterComponent();
	}
	if (bNear != BenchLamp->IsVisible()) BenchLamp->SetVisibility(bNear);
	const auto Clear = [&] { for (UStaticMeshComponent* C : BenchMeshes) if (C) C->DestroyComponent(); BenchMeshes.Reset(); Q.Bits.Reset(); };
	const auto Rest = [](int32 View) { int32 N = nrh::NodeOf(nrh::Views[View]); nrh::Pose P; for (; N >= 0 && N != nrh::GunNode; N = nrh::Nodes[N].Over) { const nrh::NodeDef& D = nrh::Nodes[N]; P = nrh::Pose{nrh::V3(D.P), {D.Q[0], D.Q[1], D.Q[2], D.Q[3]}} * P; } return P; };
	const auto Under = [](int32 View, int32 Over) { const int32 O = nrh::NodeOf(nrh::Views[Over]); for (int32 N = nrh::NodeOf(nrh::Views[View]); N >= 0; N = nrh::Nodes[N].Over) if (N == O) return true; return false; };
#if !UE_BUILD_SHIPPING
	if (bTryBench)
	{
		bTryBench = false;
		int32 Gun = -1, Slot = -1;
		for (int32 K = 0; K < int32(std::size(nrh::GunNames)); ++K) if (TryBench.Num() && TryBench[0] == UTF8_TO_TCHAR(nrh::GunNames[K])) Gun = K;
		for (int32 K = 0; K < nrh::SlotCount; ++K) if (TryBench.Num() > 1 && (TryBench[1] == UTF8_TO_TCHAR(nrh::SlotNames[K]) || (K == nrh::SlotGrip && TryBench[1] == TEXT("stock")))) Slot = K;
		Q.bOn = Gun >= 4;                                 // the first four are not made of five pieces yet
		Q.Slot = Slot;
		Q.T = 0;
		Q.Hold = TryBench.Num() > 2 ? FCString::Atod(*TryBench[2]) * nrh::Bench::Long : -1.;
		Q.From = FVector2D(M.S.X, M.S.Y);
		if (Q.bOn)
		{
			Clear();
			Q.Gun = Gun;
			if (Slot >= 0) nrh::Fitted[Gun][Slot] = false;
			nrh::Bench::Bit Five[nrh::SlotCount], New[nrh::SlotCount];
			for (const char* N : nrh::Views) if (const int32 K = nrh::NewOf(N, Gun); K >= 0) nrh::Own[Gun][K] = true;
			FBox All(ForceInit);
			for (int32 Set = -1; Set < nrh::SlotCount; ++Set)
				for (int32 K = 0; K < int32(std::size(nrh::Views)); ++K)
				{
					const FString Name(UTF8_TO_TCHAR(nrh::Views[K]));
					const int32 S = nrh::SlotOf(nrh::Views[K], Gun), N = nrh::NewOf(nrh::Views[K], Gun);
					if (!Name.StartsWith(FString(UTF8_TO_TCHAR(nrh::GunNames[Gun])) + TEXT("_")) || Name.EndsWith(TEXT("_shell")) || Name.EndsWith(TEXT("_loader")) || Name.EndsWith(TEXT("_spent"))) continue;
					if (Set >= 0)
					{
						bool bPart = false;
						for (int32 O = 0; O < int32(std::size(nrh::Views)); ++O) bPart |= nrh::SlotOf(nrh::Views[O], Gun) == Set && Under(K, O);
						if (!bPart || (N >= 0 && N != Set) || (S == Set && nrh::Own[Gun][Set])) continue;
					}
					UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
					C->SetMobility(EComponentMobility::Movable);
					C->SetStaticMesh(Mesh((std::string("SM_H_") + nrh::Views[K]).c_str()));
					C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					C->SetReceivesDecals(false);
					C->SetupAttachment(RootComponent);
					C->RegisterComponent();
					BenchMeshes.Add(C);
					Q.Bits.Add({K, Set});
					if (Set >= 0 || !C->GetStaticMesh()) continue;
					const FBox Box = C->GetStaticMesh()->GetBoundingBox().TransformBy(InView(Rest(K)));
					const FVector O = Box.GetCenter() / 100., E = Box.GetExtent() / 100.;
					if (N >= 0) { New[N] = {{O.Y, O.Z, -O.X}, {E.Y, E.Z, E.X}}; continue; }
					All += Box;
					if (S >= 0) Five[S] = {{O.Y, O.Z, -O.X}, {E.Y, E.Z, E.X}};
				}
			Q.B.Lay(Gun, {All.Min.Y / 100., All.Min.Z / 100., -All.Max.X / 100.}, {All.Max.Y / 100., All.Max.Z / 100., -All.Min.X / 100.}, Five, New);
			Q.B.Drop(FMath::Max(Slot, 0));
		}
	}
#endif
	if (!Q.bOn && Q.In <= 0.) { if (BenchMeshes.Num()) Clear(); if (BenchIdle->IsVisible() != bNear) BenchIdle->SetVisibility(bNear); if (bNear) BenchIdle->SetWorldTransform(InView(nrh::Pose{{.04, .022, -.02}, nrh::Quat::About({0, 1, 0}, .16) * nrh::Bench::Lying()}) * Mat); nrh::Card_ = {}; return false; }
	BenchIdle->SetVisibility(false);

	const double Dt = M.WorldDt;
	Q.Clock += Dt;
	Q.bOdd = !Q.bOdd; // a lamp that has moved, even by a hair, has all its shadows drawn anew. Otherwise Unreal keeps bits of the shadow of a piece that is gone
	BenchLamp->SetWorldLocation(Mat.TransformPosition(InView(nrh::V3(.20, .50, -.10))) + FVector(0, 0, Q.bOdd ? .02 : 0.));
	if (Q.Hold >= 0.) Q.T = Q.Hold; else if (Q.bOn && Q.In > .75) Q.T += Dt;
	const APlayerController* Keys = Parts && Parts->Player ? Cast<APlayerController>(Parts->Player) : nullptr;
	const bool bKey = Keys && (Keys->IsInputKeyDown(EKeys::E) || Keys->IsInputKeyDown(EKeys::LeftMouseButton) || Keys->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left)), bPress = bKey && !Q.bKey; // one press is one step, however long it is held
	Q.bKey = bKey;
	if (Q.bOn && Q.Hold < 0. && bPress)
	{
		if (Q.Slot >= 0 && Q.T < nrh::Bench::On) Q.T = nrh::Bench::On; else Q.bOn = false;
	}
	if (FVector2D::DistSquared(Q.From, FVector2D(M.S.X, M.S.Y)) > .09) Q.bOn = false; // he walks away
	if (Q.Slot >= 0 && Q.T >= nrh::Bench::On) nrh::Fitted[Q.Gun][Q.Slot] = true;
	if (!Q.bOn && nrh::TryGun < 0 && Q.Slot >= 0) nrh::TryGun = Q.Gun; // and sees it on the gun in his hands
	Q.In = FMath::Clamp(Q.In + (Q.bOn ? Dt : -Dt) / .55, 0., 1.);
	const double In = FMath::SmoothStep(0., 1., Q.In);

	// the eye goes down to the mat
	const nrt::Sight& E = M.View.Eye;
	const double Off = nrh::OneHanded(Q.Gun) ? FMath::Clamp(.345 + .95 * Q.B.Wide, .44, .62) : .76; // a small gun from closer by
	const FTransform Down = InView(nrh::Pose{{0, Off * .80, Off * .66}, nrh::Quat::About({1, 0, 0}, -.90)}) * Mat, Up(NRPlace::Turned(E.Pitch, E.Yaw, E.Roll), NRPlace::At(E.X, E.Y, E.Z));
	FTransform Now;
	Now.Blend(Up, Down, float(In));
	int32 PX = 0, PY = 0;
	if (Parts && Parts->Player) Parts->Player->GetViewportSize(PX, PY);
	const float Across = float(FMath::Lerp(double(nrt::Across(E.Up, PY > 0 ? double(PX) / double(PY) : 16. / 9.)), 66., In));
	if (Camera) { Camera->SetWorldLocationAndRotation(Now.GetLocation(), Now.GetRotation()); Camera->SetFieldOfView(Across); Camera->SetFirstPersonFieldOfView(Across); Camera->SetFirstPersonScale(1.f); }
	Eye->SetWorldLocationAndRotation(Now.GetLocation(), Now.GetRotation());

	// the pieces
	for (int32 K = 0; K < BenchMeshes.Num(); ++K)
	{
		const FNRBenchWork::FBit& B = Q.Bits[K];
		const int32 New = nrh::NewOf(nrh::Views[B.View], Q.Gun), Old = nrh::SlotOf(nrh::Views[B.View], Q.Gun);
		int32 Moving = -1, Had = -1;                      // Had: a new piece from before that is still on the gun
		for (int32 O = 0; O < int32(std::size(nrh::Views)) && B.Set < 0; ++O) { const int32 S = nrh::SlotOf(nrh::Views[O], Q.Gun); if (S >= 0 && S != Q.Slot && nrh::Fitted[Q.Gun][S] && !nrh::Own[Q.Gun][S] && Under(B.View, O)) Had = S; }
		const bool bThere = B.Set >= 0 ? B.Set == Q.Slot || (!nrh::Fitted[Q.Gun][B.Set] && !(Q.B.bBig && B.Set == nrh::SlotGrip && Q.Slot >= 0)) : New >= 0 ? New != Q.Slot && nrh::Fitted[Q.Gun][New] : !(Old >= 0 && Old != Q.Slot && nrh::Own[Q.Gun][Old] && nrh::Fitted[Q.Gun][Old]);
		if (BenchMeshes[K]->IsVisible() != bThere) BenchMeshes[K]->SetVisibility(bThere);
		for (int32 O = 0; O < int32(std::size(nrh::Views)) && B.Set < 0 && Q.Slot >= 0; ++O) if (nrh::SlotOf(nrh::Views[O], Q.Gun) == Q.Slot && Under(B.View, O)) Moving = Q.Slot;
		nrh::Pose At = B.Set >= 0 ? (B.Set == Q.Slot ? Q.B.New(B.Set, Q.T) : Q.B.Loose[B.Set]) : Moving >= 0 ? Q.B.Old(Moving, Q.T) : Q.B.Gun;
		if (Had >= 0 && Moving < 0) At = At * nrh::Pose{nrh::Shift[Q.Gun][Had], {}};
		const nrh::V3 Size = B.Set >= 0 ? Q.B.Size(B.Set) : Had >= 0 && Moving < 0 ? nrh::NewSize[Had] : nrh::V3(1, 1, 1);
		const FTransform Own = InView(Rest(B.View)) * FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Size.Z, Size.X, Size.Y));
		BenchMeshes[K]->SetWorldTransform(Own * InView(At) * Mat);
	}

	// the hands
	for (int32 K = 0; K < ViewMeshes.Num(); ++K) if (W->ViewSeen[size_t(K)]) { ViewMeshes[K]->SetVisibility(false); W->ViewSeen[size_t(K)] = false; }
	if (W->bMask) { Mask->SetVisibility(false); W->bMask = false; }
	W->bGun = false;
	nrh::Pose At[2];
	nrh::Curl C[2];
	Q.B.Hands(Q.Slot, Q.T, Q.Clock, At, C);
	const nrh::Pose Seen = nrh::Pose{{0, Off * .80, Off * .66}, nrh::Quat::About({1, 0, 0}, -.90)}.Back();
	for (nrh::Pose& P : At) { P = Seen * P; P.P.Y -= .30 * (1. - In); }
	const double Bent[2][2] = {{C[0].Fingers, C[0].Thumb}, {C[1].Fingers, C[1].Thumb}};
	Q.A.Lay(At, Bent);
	if (W->bArms) { PutArms({Q.A, nrh::Pose{}}); if (!Arms->IsVisible()) Arms->SetVisibility(true); }
	if (!Shine->IsVisible()) Shine->SetVisibility(true);

	// the paper card beside the new piece
	nrh::Card_.On = float(In);
	nrh::Card_.Slot = FMath::Max(Q.Slot, 0);
	nrh::Card_.A = Q.Slot >= 0 ? float(FMath::Clamp((In - .6) / .4, 0., 1.)) : 0.f;
	nrh::Card_.bDone = Q.T >= nrh::Bench::On;
	if (Q.Slot >= 0 && Parts && Parts->Player && PX > 0)
	{
		const nrh::V3 P = Q.B.Middle(Q.B.Loose[Q.Slot], Q.B.News[Q.Slot]);
		const FVector L = Down.InverseTransformPosition(Mat.TransformPosition(InView(P)));
		const double Wide = FMath::Tan(FMath::DegreesToRadians(33.));
		nrh::Card_.X = float(.5 + .5 * L.Y / L.X / Wide);
		nrh::Card_.Y = float(.5 - .5 * L.Z / L.X / Wide * PX / PY);
	}
	return true;
}
