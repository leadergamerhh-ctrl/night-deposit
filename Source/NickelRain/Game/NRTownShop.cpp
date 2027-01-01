// The pawnshop: doors, safe, lever, what is taken, glass that breaks, the steel shutter.
#include "Game/NRTownWork.h"
#include "Game/NRFx.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"

void ANRTown::BeginShop()
{
	// bolts, dial and handle ride on the door of the safe; glass hangs in its door. All stand shut in the map, so they are hung on as they are
	for (int32 K = 0; K < MoverMeshes.Num(); ++K)
	{
		if (!W->Movers[K].On.IsEmpty())
			for (int32 I = 0; I < MoverMeshes.Num(); ++I)
				if (W->Movers[I].Move.Id == TCHAR_TO_UTF8(*W->Movers[K].On)) MoverMeshes[K]->AttachToComponent(MoverMeshes[I], FAttachmentTransformRules::KeepWorldTransform);
	}
	for (int32 K = 0; K < PaneMeshes.Num(); ++K)
		for (int32 I = 0; I < MoverMeshes.Num(); ++I)
			if (W->Movers[I].Move.Id == TCHAR_TO_UTF8(*W->Panes[K].On)) PaneMeshes[K]->AttachToComponent(MoverMeshes[I], FAttachmentTransformRules::KeepWorldTransform);
	for (int32 K = 0; K < MoverMeshes.Num(); ++K) W->Movers[K].Rest = MoverMeshes[K]->GetRelativeTransform();
	for (const char* Name : nrw::Leaves)
	{
		bool bHere = false;
		for (const FNRTownWork::FMover& Q : W->Movers) bHere |= Q.Move.Id == Name;
		if (!bHere && MoverMeshes.Num()) UE_LOG(LogNRTown, Warning, TEXT("NR_GAME door missing in the map: %s"), UTF8_TO_TCHAR(Name));
	}
}

void ANRTown::ShowShop(const nrg::Moment& M, bool bAtOnce)
{
	for (int32 K = 0; K < MoverMeshes.Num(); ++K)
	{
		FNRTownWork::FMover& Q = W->Movers[K];
		UStaticMeshComponent* C = MoverMeshes[K];
		if (Q.Move.Kind == nrw::EMove::Loot)
		{
			const bool bGone = nrw::Taken(Q.Move, M.S);
			if (bGone != Q.bGone || bAtOnce) C->SetVisibility(!bGone);
			Q.bGone = bGone;
			continue;
		}
		nrw::Swing(Q.Move, M.S, M.WorldDt, bAtOnce);
		if (Q.Move.Now == Q.Shown) continue;
		Q.Shown = Q.Move.Now;
		const FVector Way = Q.Move.Axis == 'X' ? FVector(1, 0, 0) : Q.Move.Axis == 'Y' ? FVector(0, -1, 0) : FVector(0, 0, 1);
		if (Q.Move.Kind == nrw::EMove::Slide) C->SetRelativeLocation(Q.Rest.GetLocation() + Q.Rest.GetRotation().RotateVector(Way * double(Q.Move.Now * 100.f)));
		else C->SetRelativeRotation(Q.Rest.GetRotation() * NRTownTo::Turned(Q.Move.Axis, Q.Move.Now));
	}
}

void ANRTown::Break(int32 K, const FVector& At, const FVector& Way)
{
	FNRTownWork::FPane& P = W->Panes[K];
	if (P.bBroken) return;
	P.bBroken = true;
	PaneMeshes[K]->SetVisibility(false);
	const nrw::Glass& G = P.Sheet;
	const FVector Mid = PaneMeshes[K]->GetComponentTransform().TransformPosition(FVector(G.Lo.X + G.Hi.X, G.Lo.Y + G.Hi.Y, G.Lo.Z + G.Hi.Z) * 50.0);
	if (Parts && Parts->Fx) Parts->Fx->Burst(TEXT("Glass"), Mid, Way.IsNearlyZero() ? FVector(0, 0, 1) : Way, FMath::Clamp((G.Hi.X - G.Lo.X + G.Hi.Y - G.Lo.Y) * (G.Hi.Z - G.Lo.Z + .1f) * 2.f, .3f, 2.f));
}

/** Only a picture: the rules know no holes, so a pane that is gone stops nothing and hides nobody more or less. */
void ANRTown::ShowGlass(const nrg::Moment& M)
{
	if (PaneMeshes.IsEmpty()) return;
	const auto Within = [&](int32 K, const FVector& P) { const FVector L = PaneMeshes[K]->GetComponentTransform().InverseTransformPosition(P) * .01; return nrw::V3{float(L.X), float(L.Y), float(L.Z)}; };
	for (const nrg::Event& E : M.Events)
	{
		const FVector A = NRPlace::At(E.X, E.Y, E.Z), B = NRPlace::At(E.ToX, E.ToY, E.ToZ);
		if (E.Is(nr::EJobCue::Shot))
		{
			for (int32 K = 0; K < PaneMeshes.Num(); ++K)
				if (!W->Panes[K].bBroken && nrw::Crossed(W->Panes[K].Sheet, Within(K, A), Within(K, B))) Break(K, A, (B - A).GetSafeNormal());
		}
		else if (E.Is(nr::EJobCue::GlassSmash))
		{
			const FVector At = NRPlace::At(E.X, E.Y, E.Z != 0.f ? E.Z : 1.f);
			for (int32 K = 0; K < PaneMeshes.Num(); ++K)
				if (!W->Panes[K].bBroken && nrw::Off(W->Panes[K].Sheet, Within(K, At)) < 1.f) Break(K, At, FVector(0, 0, 1));
		}
		else if (E.Is(nr::EJobCue::FrontSmashed))
			for (int32 K = 0; K < PaneMeshes.Num(); ++K)
				if (W->Panes[K].On.StartsWith(TEXT("street_door"))) Break(K, NRPlace::At(2.2f, -.05f, 1.3f), FVector(0, -1, .3).GetSafeNormal()); // into the shop
	}
	// a glass case that was broken open, also when the blow itself was not seen
	for (int32 I = 0; I < 2; ++I)
		if (M.S.Shelf[I] >= 1.f)
			for (int32 K = 0; K < PaneMeshes.Num(); ++K)
				if (W->Panes[K].On == FString::Printf(TEXT("counter_%d"), I)) Break(K, FVector::ZeroVector, FVector(0, 0, 1));
}

/** The card behind the glass of the left leaf: "Open" to the street while Moreau's is open, else "Closed". It hangs on the leaf and moves with it. */
void ANRTown::ShowCard(const nrg::Moment& M, bool bAtOnce)
{
	if (!Card)
	{
		for (int32 K = 0; K < MoverMeshes.Num() && !Card; ++K)
			if (W->Movers[K].Move.Id == "street_door_l")
			{
				Card = Piece(TEXT("SM_Shop_Card"), TEXT("Town"), false);
				Card->AttachToComponent(MoverMeshes[K], FAttachmentTransformRules::KeepRelativeTransform);
			}
		if (!Card) return;
		bAtOnce = true;
	}
	const float To = M.Game.Day.Open > 0.f ? 0.f : 1.f;
	if (W->CardAt == To && !bAtOnce) return;
	W->CardAt = bAtOnce ? To : FMath::FInterpConstantTo(W->CardAt, To, M.WorldDt, 1.1f);
	const float K = W->CardAt * W->CardAt * (3.f - 2.f * W->CardAt);
	Card->SetRelativeLocationAndRotation(FVector(33., -1.6, 172.), FRotator(0., K * 180., 0.));
}

#if !UE_BUILD_SHIPPING
// For testers. nr.Night 2 1 2 0.5: furs in place 2, the switch in place 1, a gate (2) half open. -1 leaves a number as the rules have it. The rules hear nothing of it
static float TryNight[4] = {-1.f, -1.f, -1.f, -1.f};
static FAutoConsoleCommand SetNight(TEXT("nr.Night"), TEXT("furs lever bar done"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { for (int32 K = 0; K < 4; ++K) TryNight[K] = A.IsValidIndex(K) ? FCString::Atof(*A[K]) : -1.f; }));
// nr.Stand SM_Nook_Yard 72 17 90: puts a model of the town there to look at it, 0 looks towards -y. Without a name they are all gone
static TArray<FString> StandHere;
static FAutoConsoleCommand SetStand(TEXT("nr.Stand"), TEXT("model x y yaw"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { StandHere = A; if (A.IsEmpty()) StandHere.Add(TEXT("-")); }));
#endif

constexpr float SheenMost = 7.f; // candela, at night

/** What the seed of the night has chosen: the gate across the alley with its chain, where the two furs hang, on which wall the main switch is. */
/** The five secrets of the town (Drive::Secrets) speak of a chair with a lantern, a telephone, a letter and a clock. They stand where the rules have them, so that he who looks around finds something. The fourth is a tune on the horn and needs nothing. */
void ANRTown::ShowFinds(const nrg::Moment& M)
{
	enum { Watch, Chair, Phone, Letter, Chalk, Clock, Door, HandH, HandM };
	const nr::Drive* D = M.World.Streets();
	if (!D) return;
	const auto& S = D->Secrets;
	const auto Z = [&M](float X, float Y) { return M.World.Ground(X, Y); };
	const FQuat Front = NRTownTo::Turned('Z', -HALF_PI), Side = NRTownTo::Turned('Z', HALF_PI);
	const float CX = S[4].At.X + .46f, CY = S[4].At.Y, CZ = Z(S[4].At.X, CY) + 1.80f;
	if (FindParts.IsEmpty())
	{
		for (const TCHAR* N : {TEXT("SM_Find_Watch"), TEXT("SM_Chair_Banker"), TEXT("SM_Find_Phone"), TEXT("SM_Find_Letter"), TEXT("SM_Find_Chalk"), TEXT("SM_Find_Clock"), TEXT("SM_Find_ClockDoor"), TEXT("SM_Find_HandH"), TEXT("SM_Find_HandM")}) FindParts.Add(Piece(N, TEXT("Town")));
		const float WX = S[0].At.X - 2.70f, WY = S[0].At.Y - .30f;
		FindParts[Watch]->SetWorldTransform(FTransform(NRTownTo::Turned('Z', PI), NRPlace::At(WX, WY, Z(WX, WY))));
		FindParts[Chair]->SetWorldTransform(FTransform(Side, NRPlace::At(WX + .75f, WY + .10f, Z(WX, WY))));
		FindParts[Phone]->SetWorldTransform(FTransform(Side, NRPlace::At(4.5f, S[1].At.Y - .05f, Z(S[1].At.X, S[1].At.Y) + 1.42f)));
		for (int32 K : {Letter, Chalk}) FindParts[K]->SetWorldTransform(FTransform(FQuat::Identity, NRPlace::At(S[2].At.X, S[2].At.Y + .678f, Z(S[2].At.X, S[2].At.Y) + 1.45f)));
		FindParts[Clock]->SetWorldTransform(FTransform(Front, NRPlace::At(CX, CY, CZ)));
		FindLights = {Bulb(FLinearColor(1.f, .62f, .30f), 0.f, 420.f), Bulb(FLinearColor(1.f, .74f, .46f), 0.f, 380.f), Bulb(FLinearColor(1.f, .80f, .55f), 0.f, 260.f), Bulb(FLinearColor(1.f, .74f, .46f), 0.f, 380.f)};
		FindLights[3]->SetWorldLocation(NRPlace::At(S[2].At.X, S[2].At.Y + .678f - .22f, Z(S[2].At.X, S[2].At.Y) + 2.05f));
		FindLights[0]->SetWorldLocation(NRPlace::At(WX + .12f, WY + .10f, Z(WX, WY) + .80f));
		FindLights[1]->SetWorldLocation(NRPlace::At(4.5f + .24f, S[1].At.Y - .05f, Z(S[1].At.X, S[1].At.Y) + 1.92f));
		FindLights[2]->SetWorldLocation(NRPlace::At(CX - .32f, CY, CZ - .30f));
	}
	const float Dark = M.Game.Day.Lamps, Ring = D->BoothRings > 0.f ? (std::fmod(D->BoothRings, 2.f) > .9f ? 2.2f : .5f) : 1.f; // its lamp blinks with the bell
	const float Cd[4] = {(2.2f + 4.f * Dark) * (.94f + .06f * std::sin(W->Time * 9.f)), 2.4f * Dark * Ring, .35f * CaseOpen, 2.4f * Dark};
	const nr::Pt Of[4] = {S[0].At, S[1].At, S[4].At, S[2].At};
	for (int32 K = 0; K < 4; ++K)
	{
		const bool bOn = Cd[K] > .01f && std::hypot(Of[K].X - M.View.Eye.X, Of[K].Y - M.View.Eye.Y) < 45.f;
		if (FindLights[K]->IsVisible() != bOn) FindLights[K]->SetVisibility(bOn);
		if (bOn) FindLights[K]->SetIntensity(Cd[K]);
	}
	if (FindParts[Letter]->IsVisible() == S[2].bFound) FindParts[Letter]->SetVisibility(!S[2].bFound); // he has it in his pocket
	CaseOpen = FMath::FInterpTo(CaseOpen, S[4].bFound ? 1.f : 0.f, M.WorldDt, 2.5f);
	const auto On = [&](float X, float Y, float H) { return NRPlace::At(CX + Y, CY - X, CZ + H); }; // a point of the clock, which looks towards -x
	FindParts[Door]->SetWorldTransform(FTransform(Front * NRTownTo::Turned('Z', -CaseOpen * 1.9f), On(-.15f, -.13f, -.20f)));
	const float Hour = M.Game.Day.Hour - 5.f / 60.f; // it owes five minutes
	FindParts[HandH]->SetWorldTransform(FTransform(Front * NRTownTo::Turned('Y', std::fmod(Hour, 12.f) / 12.f * TWO_PI), On(0.f, -.137f, 0.f)));
	FindParts[HandM]->SetWorldTransform(FTransform(Front * NRTownTo::Turned('Y', std::fmod(Hour, 1.f) * TWO_PI), On(0.f, -.140f, 0.f)));
}

/** The ways in beside and before the shop: the ladder to the skylight at the wall where he climbs, the grate where he lifts it. Without them he climbed a bare wall and lifted a paving stone. */
void ANRTown::ShowWays(const nrg::Moment& M)
{
	constexpr float GrateX = nr::jobmap::GrateOut.X, GrateY = -.46f, WallX = 4.5f;
	const float Z = M.World.Ground(GrateX, GrateY - .3f);
	if (WayParts.IsEmpty())
	{
		for (const TCHAR* Name : {TEXT("SM_Way_Ladder"), TEXT("SM_Way_GrateFrame"), TEXT("SM_Way_GrateLid")}) WayParts.Add(Piece(Name, TEXT("Town")));
		WayParts[0]->SetWorldTransform(FTransform(NRTownTo::Turned('Z', HALF_PI), NRPlace::At(WallX, nr::jobmap::SkyOut.Y, M.World.Ground(WallX + .5f, nr::jobmap::SkyOut.Y))));
		WayParts[1]->SetWorldLocation(NRPlace::At(GrateX, GrateY, Z));
	}
	const bool bLifts = M.S.BusyOf() == nr::EDo::Grate;
	if (bLifts) LidUp = FMath::Max(LidUp, FMath::SmoothStep(.35f, .95f, M.S.Busy)); // it stays open behind him
	else if (LidUp < .9f || M.Game.Screen != nrg::EScreen::Job || M.S.StageOf() == nr::EJobStage::Look) LidUp = FMath::Max(0.f, LidUp - M.WorldDt * 2.5f);
	WayParts[2]->SetWorldTransform(FTransform(NRTownTo::Turned('X', -LidUp * 1.75f), NRPlace::At(GrateX, GrateY, Z)));
}

void ANRTown::ShowNight(const nrg::Moment& M, bool bAtOnce)
{
	enum { PostA, PostB, LeafA, LeafB, Chain, Fallen, Mink, Fox, Board, Knife, Note, Arch, Glow, Count };
	struct FHook { float X, Y, Z, Yaw; }; // Yaw in degrees as the rules count: 0 looks towards -y, 90 towards +x
	static constexpr FHook Rack{3.33f, 3.15f, 1.36f, -90.f}, Wardrobe{3.62f, 5.35f, 1.80f, -90.f}, Window{3.68f, 1.15f, 1.50f, -90.f}, Front{-3.62f, 1.7f, 1.80f, 90.f}, Rear{-3.62f, 4.6f, 1.80f, 90.f};
	static constexpr FHook Furs[4][2] = {{Rack, Wardrobe}, {Window, Wardrobe}, {Front, Rack}, {Rear, Window}}; // the pairs of jobmap::Furs
	static constexpr FHook Hinge[2] = {{8.4f, 12.05f, 0.f, 90.f}, {8.4f, 16.35f, 0.f, -90.f}}, Switch{3.86f, 6.70f, 1.42f, 0.f};
	float F = M.S.Plan.Furs, L = M.S.Plan.Lever, Bar = M.S.Plan.Bar, Done = M.S.Plan.BarDone;
#if !UE_BUILD_SHIPPING
	static TArray<TWeakObjectPtr<UStaticMeshComponent>> Standing;
	if (StandHere.Num() == 1) { for (const auto& C : Standing) if (C.IsValid()) C->DestroyComponent(); Standing.Reset(); }
	else if (StandHere.Num() >= 3)
	{
		const float X = FCString::Atof(*StandHere[1]), Y = FCString::Atof(*StandHere[2]);
		UStaticMeshComponent* C = Piece(*StandHere[0], TEXT("Town"));
		C->SetWorldTransform(FTransform(FRotator(0., -(StandHere.IsValidIndex(3) ? FCString::Atof(*StandHere[3]) : 0.f), 0.), NRPlace::At(X, Y, M.World.Ground(X, Y))));
		Standing.Add(C);
	}
	StandHere.Reset();
	static FString NightWas;
	if (const FString Now = FString::Printf(TEXT("furs %d lever %d bar %d alley %d"), int32(F), int32(L), int32(Bar), int32(M.S.Plan.Alley)); M.Game.Screen == nrg::EScreen::Job && Now != NightWas) { NightWas = Now; UE_LOG(LogTemp, Display, TEXT("NR NIGHT %s"), *Now); }
	if (TryNight[0] >= 0.f) F = TryNight[0];
	if (TryNight[1] >= 0.f) L = TryNight[1];
	if (TryNight[2] >= 0.f) Bar = TryNight[2];
	if (TryNight[3] >= 0.f) Done = TryNight[3];
#endif
	const auto At = [](const FHook& H, float Turn = 0.f) { return FTransform(FRotator(0., -(H.Yaw + Turn), 0.), NRPlace::At(H.X, H.Y, H.Z)); };
	if (NightParts.IsEmpty())
	{
		static const TCHAR* const Names[Count] = {TEXT("SM_Gate_Post"), TEXT("SM_Gate_Post"), TEXT("SM_Gate_Leaf"), TEXT("SM_Gate_Leaf"), TEXT("SM_Gate_Chain"), TEXT("SM_Gate_ChainDown"), TEXT("SM_Fur_Mink"), TEXT("SM_Fur_Fox"), TEXT("SM_Switch_Board"), TEXT("SM_Switch_Knife"), TEXT("SM_Switch_Card"), TEXT("SM_Gate_Arch"), TEXT("SM_Gate_Bulb")};
		for (const TCHAR* Name : Names) NightParts.Add(Piece(Name, TEXT("Town")));
		NightParts[PostA]->SetWorldTransform(At(Hinge[0]));
		NightParts[PostB]->SetWorldTransform(At(Hinge[1]));
		NightParts[Chain]->SetWorldTransform(At({8.4f, 14.2f, 0.f, 90.f}));
		NightParts[Fallen]->SetWorldTransform(At({8.4f, 14.2f, .01f, 90.f}));
		NightParts[Board]->SetWorldTransform(At(Switch));
		NightParts[Arch]->SetWorldTransform(At({8.4f, 14.2f, 0.f, 90.f}));
		NightParts[Glow]->SetWorldTransform(At({8.4f, 14.2f, 0.f, 90.f}));
		GateLamp = Bulb(FLinearColor(1.f, .70f, .40f), 34.f, 650.f); // he has to see the chain from ten metres
		GateLamp->SetWorldLocation(NRPlace::At(8.4f, 14.2f, 2.46f));
		NookSheen = Bulb(FLinearColor(.62f, .74f, 1.f), 0.f, 620.f); // a hiding place stays dark, but he must see that something to hide behind stands there: a little of the sky falls on it. One light, always at the nearest place
		for (int32 K = 0; K < MoverMeshes.Num(); ++K)
			if (W->Movers[K].Move.Id == "fusebox_door")
			{
				const FBoxSphereBounds B = MoverMeshes[K]->Bounds; // it hangs on the front of the closed door, which looks towards -x
				NightParts[Note]->SetWorldTransform(FTransform(FRotator(0., 90., 0.), FVector(B.Origin.X - B.BoxExtent.X - .4, B.Origin.Y, B.Origin.Z + B.BoxExtent.Z * .55)));
				NightParts[Note]->AttachToComponent(MoverMeshes[K], FAttachmentTransformRules::KeepWorldTransform);
			}
	}
	const auto See = [this](int32 K, bool bOn) { if (NightParts[K]->IsVisible() != bOn) NightParts[K]->SetVisibility(bOn); };
	const bool bGate = int32(Bar) == int32(nr::EBar::Gate);
	for (int32 K : {PostA, PostB, LeafA, LeafB, Arch}) See(K, bGate);
	const bool bLit = bGate && M.Game.Day.Lamps > .5f;
	See(Glow, bLit);
	if (GateLamp->IsVisible() != bLit) GateLamp->SetVisibility(bLit);
	const nr::Nook* Near = nullptr;
	float Far = 34.f;
	for (const nr::Nook& Q : nr::Nooks)
		if (const float D = std::hypot(Q.X - M.S.X, Q.Y - M.S.Y); D < Far) { Far = D; Near = &Q; }
	const float Sheen = Near ? SheenMost * M.Game.Day.Lamps * FMath::SmoothStep(0.f, 1.f, (34.f - Far) / 12.f) : 0.f; // gone before another place is the nearest
	if (NookSheen->IsVisible() != Sheen > .01f) NookSheen->SetVisibility(Sheen > .01f);
	if (Sheen > .01f)
	{
		NookSheen->SetIntensity(Sheen);
		NookSheen->SetWorldLocation(NRPlace::At(Near->X + Near->OutX * 2.f - Near->RightX() * .8f, Near->Y + Near->OutY * 2.f - Near->RightY() * .8f, M.World.Ground(Near->X, Near->Y) + 3.3f));
	}
	See(Chain, bGate && Done <= 0.f);
	See(Fallen, bGate && Done > 0.f);
	if (bGate)
	{
		const float Turn = 88.f * nrw::Soft(Done);
		NightParts[LeafA]->SetWorldTransform(At(Hinge[0], Turn));
		NightParts[LeafB]->SetWorldTransform(At(Hinge[1], -Turn));
	}
	const int32 Pair = FMath::Clamp(int32(F), 0, 3);
	for (int32 I = 0; I < 2; ++I)
	{
		See(Mink + I, M.S.Shelf[3 + I] < 2.f || M.Game.Screen == nrg::EScreen::Roam);
		NightParts[Mink + I]->SetWorldTransform(At(Furs[Pair][I]));
	}
	const bool bWall = L >= .5f;
	See(Board, bWall);
	See(Knife, bWall);
	See(Note, bWall);
	const float To = M.S.Power < 1.f || M.S.PowerBack < 1.f ? 1.f : 0.f;
	W->KnifeAt = bAtOnce ? To : FMath::FInterpTo(W->KnifeAt, To, M.WorldDt, 9.f);
	NightParts[Knife]->SetWorldTransform(FTransform(NRTownTo::Turned('X', W->KnifeAt * 120.f / nrw::Deg), NRPlace::At(Switch.X, Switch.Y - .046f, Switch.Z)));
}

/** The shop hangs up a steel shutter when it has learned that somebody comes through the front. */
void ANRTown::ShowShutter(const nrg::Moment& M, bool bAtOnce)
{
	if (!W->bShutter)
	{
		if (Slats) { Slats->SetVisibility(false); ShutterFoot->SetVisibility(false); ShutterFrame->SetVisibility(false); }
		return;
	}
	using nrw::Shutter;
	if (!Slats)
	{
		Slats = Many(TEXT("SM_Shutter_Slat"), 0, true);
		ShutterFoot = Piece(TEXT("SM_Shutter_Foot"), TEXT("Town"));
		ShutterFrame = Piece(TEXT("SM_Shutter_Frame"), TEXT("Town"));
		TArray<FTransform> L;
		L.Init(NRTownTo::None(), Shutter::Slats);
		Slats->AddInstances(L, false, true);
		ShutterFrame->SetWorldLocation(NRPlace::At(Shutter::X, Shutter::Y, 0.f));
		bAtOnce = true;
	}
	const float Was = W->Shutter.Up;
	W->Shutter.Step(M.S.Shutter > 0.f || (M.Game.Screen == nrg::EScreen::Roam && M.Game.Day.Open > 0.f), bAtOnce ? 99.f : M.WorldDt);
	if (!bAtOnce && Was == W->Shutter.Up) return;
	TArray<FTransform> L;
	for (int32 K = 0; K < Shutter::Slats; ++K)
	{
		const float Z = W->Shutter.Slat(K);
		L.Add(Z < Shutter::Box ? FTransform(FQuat::Identity, NRPlace::At(Shutter::X, Shutter::Y, Z), FVector::OneVector) : NRTownTo::None());
	}
	Slats->BatchUpdateInstancesTransforms(0, L, true, true, true);
	ShutterFoot->SetWorldLocation(NRPlace::At(Shutter::X, Shutter::Y, W->Shutter.Foot()));
	Slats->SetVisibility(true);
	ShutterFoot->SetVisibility(true);
	ShutterFrame->SetVisibility(true);
}
