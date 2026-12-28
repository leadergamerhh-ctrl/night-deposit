#include "Heist/NRHeistDirector.h"
#include "Animation/AnimSequence.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NRHeist.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Heist/NRGuardActor.h"
#include "Kismet/GameplayStatics.h"
#include "Player/NRThief.h"

namespace
{
	const FName CueNames[] = {
		"Hum", "Huh", "GoLook", "AllClear", "Search", "Spotted", "Lost", "Phoning", "LineDead", "PoliceCalled", "PoliceHere", "LightsGone", "LightsBack",
		"FoundOpen", "FoundBody", "Waking", "WindUp", "Hit", "Parried", "Blocked", "Countered", "Shoved", "GuardDown", "PlayerHit", "GunShot", "Click",
		"DialTick", "DialGate", "DialSlip", "SafeOpen", "TookLoot", "WayOpen", "DoorOpen", "DoorShut", "LeverPulled", "WireCut",
		"GadgetPlaced", "GadgetFired", "SmokeUp", "GasUp", "Coughing", "RainStops", "RainBack", "TrainComes", "TrainGone", "Blackout", "BellRings", "BellStops", "Escaped", "Caught"};
	static_assert(UE_ARRAY_COUNT(CueNames) == int(nr::ECue::Caught) + 1, "One name for every cue");
	const FName WayParts[] = {"back_door", "skylight_sash", "grate_cover"};
	const TCHAR* const WayNames[] = {TEXT("the back door"), TEXT("the skylight"), TEXT("the storm grate")};
	const FVector WayOutside[] = {FVector(2.75, 11.9, 0.), FVector(1.2, 3.1, 4.75), FVector(-3.2, .6, -1.5)}; // metres
	const FName DoorParts[] = {"door_office", "door_stock", "door_connecting"};

	bool TagValue(const AActor* A, const TCHAR* Key, FString& Out)
	{
		for (const FName& T : A->Tags)
		{
			const FString S = T.ToString();
			if (S.StartsWith(Key)) { Out = S.RightChop(FCString::Strlen(Key)); return true; }
		}
		return false;
	}
}

ANRHeistDirector::ANRHeistDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics; // after the player's body has moved
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

ANRHeistDirector::~ANRHeistDirector() = default; // here, where nr::Heist is a complete type

ANRHeistDirector* ANRHeistDirector::Get(const UWorld* World)
{
	if (World) for (TActorIterator<ANRHeistDirector> It(World); It; ++It) return *It;
	return nullptr;
}

void ANRHeistDirector::BeginPlay()
{
	Super::BeginPlay();
	FindParts();
	StartNight();
}

void ANRHeistDirector::FindParts()
{
	LootActors.SetNum(UE_ARRAY_COUNT(nr::pawnshop::Loot));
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		FString Id, Move, Circuit, Rides;
		if (TagValue(*It, TEXT("circuit:"), Circuit)) Lamps[FMath::Clamp(FCString::Atoi(*Circuit), 0, 2)].Add(*It);
		if (!TagValue(*It, TEXT("id:"), Id)) continue;
		for (int32 K = 0; K < LootActors.Num(); ++K) if (Id == UTF8_TO_TCHAR(nr::pawnshop::Loot[K].Name)) LootActors[K] = *It;
		if (!TagValue(*It, TEXT("move:"), Move)) continue;
		TArray<FString> P;
		Move.ParseIntoArray(P, TEXT(","));
		if (P.Num() != 4) continue;
		FNRMover M;
		M.Actor = *It; M.Shut = It->GetActorTransform();
		M.bSlides = P[0] == TEXT("slide");
		M.Axis = P[1] == TEXT("X") ? FVector::XAxisVector : P[1] == TEXT("Y") ? FVector::YAxisVector : FVector::ZAxisVector;
		// The art is mirrored in Y on its way in, which turns rotations about X and Z, and slides along Y, the other way.
		const float Mirror = M.bSlides ? (P[1] == TEXT("Y") ? -1.f : 1.f) : (P[1] == TEXT("Y") ? 1.f : -1.f);
		M.Closed = FCString::Atof(*P[2]) * Mirror; M.Open = FCString::Atof(*P[3]) * Mirror;
		if (TagValue(*It, TEXT("rides:"), Rides)) M.RidesOn = FName(*Rides);
		Movers.Add(FName(*Id), M);
	}
}

void ANRHeistDirector::StartNight()
{
	std::vector<nr::EGadget> Pockets;
	for (int32 G : Bag) if (Pockets.size() < 4 && G >= 0 && G < int32(nr::EGadget::Count)) Pockets.push_back(nr::EGadget(G));
	Game = MakeUnique<nr::Heist>(uint32(Seed ? Seed + Night : FMath::Rand()), nr::EHardness(FMath::Clamp(Hardness, 0, 2)), Pockets);
	for (auto& P : People) if (P.Value) P.Value->Destroy();
	for (auto& P : Lying) if (P.Value) P.Value->Destroy();
	People.Reset(); Lying.Reset(); LastAt.Reset(); Fuses.Reset();
	for (auto& M : Movers) M.Value.At = M.Value.Goal = 0.f;
	for (auto& L : LootActors) if (L.IsValid()) L->SetActorHiddenInGame(false);
	bDialling = false; EndedFor = -1.f; Slot = 0; DialShown = 0.f;
	Thief = Cast<ANRThief>(UGameplayStatics::GetPlayerPawn(this, 0));
	ChooseWay(0);
}

void ANRHeistDirector::PutPlayer(const FVector& Feet, float Yaw, bool bFree)
{
	if (!Thief.IsValid()) return;
	UCharacterMovementComponent* M = Thief->GetCharacterMovement();
	M->StopMovementImmediately();
	M->SetMovementMode(bFree ? MOVE_Walking : MOVE_None);
	Thief->SetActorLocation(Feet + FVector(0.f, 0.f, 90.f), false, nullptr, ETeleportType::TeleportPhysics);
	if (AController* C = Thief->GetController()) C->SetControlRotation(FRotator(0.f, Yaw, 0.f));
}

void ANRHeistDirector::ChooseWay(int32 Way)
{
	if (!Game || Game->Stage != nr::EStage::Outside || Way < 0 || Way > 2) return;
	Game->ChooseWay(nr::EWay(Way));
	const FVector O = WayOutside[Way];
	// Rules yaw: +Y in the room is -Y here. The back door looks into the shop, the others look towards the safe.
	PutPlayer(ToWorld(O.X, O.Y, O.Z), Way == 0 ? 90.f : -90.f, false);
}

bool ANRHeistDirector::IsOutside() const { return Game && Game->Stage == nr::EStage::Outside; }
bool ANRHeistDirector::IsOver() const { return Game && Game->Over(); }

void ANRHeistDirector::Say(const FString& Text, float Seconds, bool bUrgent)
{
	Message = Text; MessageLeft = Seconds; bMessageUrgent = bUrgent;
}

void ANRHeistDirector::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Game) return;
	MessageLeft = FMath::Max(0.f, MessageLeft - Dt);
	if (!Thief.IsValid())
	{
		Thief = Cast<ANRThief>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (Thief.IsValid()) ChooseWay(int32(Game->Way));
	}
	if (Thief.IsValid() && Game->Stage == nr::EStage::Inside)
	{
		const FVector L = Thief->GetActorLocation() / 100.f, F = Thief->GetControlRotation().Vector();
		const UCharacterMovementComponent* M = Thief->GetCharacterMovement();
		Game->SetBody({float(L.X), float(-L.Y)}, float(Thief->GetVelocity().Size2D()) / 100.f, M->IsCrouching(), Thief->IsSprinting());
		Game->Wren.Face = nr::Norm(nr::Pt{float(F.X), float(-F.Y)});
		if (Game->Wren.Health <= 0) bDialling = false;
	}
	for (auto It = Fuses.CreateIterator(); It; ++It) if ((It.Value() -= Dt) <= 0.f) { const int32 Id = It.Key(); It.RemoveCurrent(); Game->TriggerGadget(Id); }
	Game->Tick(FMath::Min(Dt, 0.25f));
	const std::vector<nr::Cue> Cues = std::move(Game->Cues);
	Game->Cues.clear();
	for (const nr::Cue& C : Cues) Read(C);
	if (bDialling && !Game->AtSafe()) bDialling = false;
	ShowRoom(Dt); ShowGuards(Dt); ShowGadgets();
	if (Game->Over())
	{
		if (EndedFor < 0.f)
		{
			EndedFor = 0.f;
			if (Game->Stage == nr::EStage::Escaped) TotalCash += Game->Wren.Cash;
			if (Thief.IsValid()) Thief->GetCharacterMovement()->DisableMovement();
		}
		EndedFor += Dt;
	}
}

void ANRHeistDirector::Read(const nr::Cue& C)
{
	using nr::ECue;
	const FName Name = CueNames[int32(C.What)];
	const FVector Where = ToWorld(C.At.X, C.At.Y, 1.2f);
	if (const TObjectPtr<USoundBase>* S = Sounds.Find(Name)) if (*S) UGameplayStatics::PlaySoundAtLocation(this, *S, Where);
	switch (C.What)
	{
	case ECue::WayOpen:
	{
		const int32 W = int32(Game->Way);
		Swing(WayParts[W], 1.f, 4.f);
		const nr::pawnshop::XY In = nr::pawnshop::Ways[W].Inside;
		PutPlayer(ToWorld(In.X, In.Y), W == 0 ? 90.f : -90.f, true);
		if (Thief.IsValid()) Thief->Crouch();
		break;
	}
	case ECue::Spotted: Say(TEXT("Seen. Block just before the blow lands, then hit back."), 6.f, true); break;
	case ECue::PoliceCalled: Say(TEXT("The police are coming."), 6.f, true); break;
	case ECue::PoliceHere: Swing(TEXT("street_door_l"), 1.f); Swing(TEXT("street_door_r"), 1.f); break;
	case ECue::Countered: Say(TEXT("Countered. Hit now."), 2.f); break;
	case ECue::DialSlip: Say(TEXT("Lost it. Start again from the first number.")); break;
	case ECue::SafeOpen: bDialling = false; Swing(TEXT("safe_door"), 1.f, 1.6f); Swing(TEXT("safe_handle"), 1.f, 12.f); Swing(TEXT("safe_bolts"), 1.f, 9.f); Say(TEXT("The safe is open.")); break;
	case ECue::PlayerHit: bDialling = false; if (Thief.IsValid()) Thief->Jolt(1.f); break;
	case ECue::GunShot: if (Thief.IsValid()) Thief->Jolt(C.Who == 0 ? .8f : .5f); break;
	case ECue::WireCut: Say(TEXT("The line is dead. The police will be slow.")); break;
	case ECue::RainStops: Say(TEXT("The rain has stopped. Sound carries now.")); break;
	case ECue::RainBack: Say(TEXT("Rain again. Good.")); break;
	case ECue::TrainComes: Say(TEXT("The elevated train. Nobody hears a thing.")); break;
	case ECue::Blackout: Say(TEXT("The whole street has gone dark.")); break;
	case ECue::BellRings: Say(TEXT("The alarm. It drowns the tumblers too."), 6.f, true); break;
	default: break;
	}
}

void ANRHeistDirector::Swing(FName Id, float Goal, float Rate)
{
	if (FNRMover* M = Movers.Find(Id)) { M->Goal = Goal; M->Rate = Rate; }
}

void ANRHeistDirector::ShowRoom(float Dt)
{
	for (int32 K = 0; K < 3; ++K) Swing(DoorParts[K], Game->Map.Doors[size_t(K)].bOpen ? 1.f : 0.f);
	Swing(TEXT("fusebox_lever"), Game->Map.Power[1] ? 0.f : 1.f, 14.f);
	const float ToFuse = Game->Wren.At.Dist(nr::ToPt(nr::pawnshop::FuseStand));
	Swing(TEXT("fusebox_door"), Game->Stage == nr::EStage::Inside && ToFuse < 1.5f ? 1.f : 0.f);

	// The dial takes the short way round between two notches.
	const float Want = float(Game->Safe.At()), Gap = FMath::Fmod(Want - DialShown + 150.f, 100.f) - 50.f;
	DialShown = FMath::Fmod(DialShown + Gap * FMath::Min(1.f, Dt * 26.f) + 100.f, 100.f);

	auto Pose = [this](const FNRMover& M, FName Id)
	{
		const float V = Id == TEXT("safe_dial") ? DialShown * 3.6f : FMath::Lerp(M.Closed, M.Open, M.At);
		return M.bSlides ? FTransform(M.Axis * V * 100.f) : FTransform(FQuat(M.Axis, FMath::DegreesToRadians(V)));
	};
	for (auto& P : Movers)
	{
		FNRMover& M = P.Value;
		if (!M.Actor.IsValid()) continue;
		M.At = FMath::FInterpTo(M.At, M.Goal, Dt, M.Rate);
		FTransform T = Pose(M, P.Key) * M.Shut;
		if (const FNRMover* Carrier = M.RidesOn.IsNone() ? nullptr : Movers.Find(M.RidesOn)) // the dial rides on the safe door
			T = T.GetRelativeTransform(Carrier->Shut) * (Pose(*Carrier, M.RidesOn) * Carrier->Shut);
		M.Actor->SetActorTransform(T);
	}
	for (int32 Circuit = 1; Circuit <= 2; ++Circuit)
		for (const TWeakObjectPtr<AActor>& L : Lamps[Circuit])
			if (L.IsValid()) if (ULightComponent* Light = L->FindComponentByClass<ULightComponent>()) Light->SetVisibility(Game->Map.Power[size_t(Circuit)]);
	for (int32 K = 0; K < LootActors.Num(); ++K) if (LootActors[K].IsValid()) LootActors[K]->SetActorHiddenInGame(Game->Taken[size_t(K)]);
}

void ANRHeistDirector::ShowGuards(float Dt)
{
	using nr::ETask;
	for (const nr::Guard& G : Game->Guards)
	{
		TObjectPtr<ANRGuardActor>& A = People.FindOrAdd(G.Id);
		const FVector At = ToWorld(G.At.X, G.At.Y);
		if (!A)
		{
			A = GetWorld()->SpawnActor<ANRGuardActor>(At, FRotator::ZeroRotator);
			if (!A) continue;
			A->GuardId = G.Id;
			A->Dress(G.bPolice ? PoliceMesh : GuardMesh, G.bPolice ? PoliceMoves : GuardMoves);
			LastAt.Add(G.Id, At);
		}
		FVector& Was = LastAt.FindOrAdd(G.Id);
		const float Speed = Dt > 0.f ? float((At - Was).Size2D()) / 100.f / Dt : 0.f;
		Was = At;
		FName Wanted;
		if (!G.Up()) Wanted = TEXT("KnockedOut");
		else if (G.Stagger > .05f) Wanted = TEXT("HitReact");
		else if (G.WindUp > 0.f) Wanted = TEXT("Punch");
		else if (Speed < .15f && G.Task == ETask::Chase) Wanted = TEXT("Alert");
		else if (Speed < .15f && G.Task != ETask::Patrol) Wanted = TEXT("LookAround");
		const bool bTorch = G.Up() && (G.bPolice || !Game->Map.Power[1] || (G.Task != ETask::Patrol && G.Task != ETask::Phone));
		A->Show(At, FMath::RadiansToDegrees(FMath::Atan2(-G.Face.Y, G.Face.X)), Speed, Wanted, bTorch, Dt);
	}
}

void ANRHeistDirector::ShowGadgets()
{
	TSet<int32> Here;
	for (const auto& P : Game->Tools.Gadgets)
	{
		if (P.second.bSpent) continue;
		Here.Add(P.first);
		if (Lying.Contains(P.first)) continue;
		const int32 Type = int32(P.second.Type);
		AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(ToWorld(P.second.At.X, P.second.At.Y), FRotator::ZeroRotator);
		if (!A) continue;
		A->SetMobility(EComponentMobility::Movable);
		if (GadgetMeshes.IsValidIndex(Type)) A->GetStaticMeshComponent()->SetStaticMesh(GadgetMeshes[Type]);
		A->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Lying.Add(P.first, A);
	}
	for (auto It = Lying.CreateIterator(); It; ++It) if (!Here.Contains(It.Key())) { if (It.Value()) It.Value()->Destroy(); It.RemoveCurrent(); }
}

void ANRHeistDirector::UsePressed()
{
	if (!Game) return;
	if (Game->Over()) { if (EndedFor > 1.5f) { ++Night; StartNight(); } return; }
	if (bDialling) { Game->PullHandle(); return; }
	if (Game->Nearby().Act == nr::EAct::Safe) { bDialling = true; TurnWait = TurnHeld = 0.f; return; }
	Game->Use();
}

void ANRHeistDirector::UseReleased() { if (Game && Game->Stage == nr::EStage::Outside) Game->Cancel(); }
void ANRHeistDirector::Punch() { if (Game && !bDialling) Game->Punch(); }
void ANRHeistDirector::Shove() { if (Game && !bDialling) Game->Shove(); }
void ANRHeistDirector::Shoot() { if (Game && !bDialling) Game->Shoot(); }
void ANRHeistDirector::SetBlock(bool bOn) { if (Game) Game->SetBlock(bOn); }

void ANRHeistDirector::NextGadget(int32 Step)
{
	const int32 N = Game ? int32(Game->Wren.Bag.size()) : 0;
	Slot = N ? (Slot + Step + N) % N : 0;
}

void ANRHeistDirector::ThrowGadget()
{
	using nr::EGadget;
	if (!Game || Game->Stage != nr::EStage::Inside || Game->Wren.Bag.empty()) return;
	Slot = FMath::Clamp(Slot, 0, int32(Game->Wren.Bag.size()) - 1);
	const EGadget G = Game->Wren.Bag[size_t(Slot)];
	if (G == EGadget::Magnet) { Say(TEXT("The magnet works from your pocket.")); return; }
	const bool bThrown = G == EGadget::NoiseMaker || G == EGadget::Decoy || G == EGadget::Smoke || G == EGadget::SleepGas;
	const FVector F = Thief.IsValid() ? Thief->GetControlRotation().Vector() : FVector::ForwardVector;
	const float Eye = Game->Wren.bCrouched ? nr::Heist::EyeSneaking : nr::Heist::EyeStanding, Down = float(-F.Z / FMath::Max(.01, F.Size2D()));
	float Far = bThrown ? 5.8f : 1.45f;
	if (Down > .06f) Far = FMath::Min(Far, Eye / Down);
	int32 Id = 0;
	const nr::Pt Me = Game->Wren.At, Dir = Game->Wren.Face;
	const bool bWire = std::find(Game->Wren.Bag.begin(), Game->Wren.Bag.end(), EGadget::Tripwire) != Game->Wren.Bag.end();
	if (G == EGadget::FuseJumper) Id = Game->PlaceGadget(size_t(Slot), Me);
	else for (float R = Far; R > .35f && !Id; R -= .15f) // the farthest spot on the line of sight where it can lie
	{
		const nr::Pt At{Me.X + Dir.X * R, Me.Y + Dir.Y * R};
		int32 Link = 0;
		if (G == EGadget::Tripwire)
			for (const auto& P : Game->Tools.Gadgets)
				if (!P.second.bSpent && (P.second.Type == EGadget::Smoke || P.second.Type == EGadget::SleepGas || P.second.Type == EGadget::NoiseMaker) && P.second.At.Dist(At) < 5.f) Link = P.first;
		Id = Game->PlaceGadget(size_t(Slot), At, Link);
	}
	if (!Id) { Say(G == EGadget::FuseJumper ? TEXT("Set this at the fuse box.") : TEXT("No room for that here.")); return; }
	if (G == EGadget::NoiseMaker || G == EGadget::Decoy) Fuses.Add(Id, .9f);
	else if (G == EGadget::Smoke) Fuses.Add(Id, .7f);
	else if (G == EGadget::FuseJumper) Fuses.Add(Id, 6.f);
	else if (G == EGadget::SleepGas && !bWire) Fuses.Add(Id, 1.2f); // with a wire in the bag it waits to be tied
	NextGadget(0);
}

bool ANRHeistDirector::DialInput(FVector2D Stick)
{
	if (!bDialling || !Game) return false;
	if (Stick.Y < -.3f) { bDialling = false; return true; }
	const float Dt = GetWorld()->GetDeltaSeconds();
	if (FMath::Abs(Stick.X) < .2f) { TurnWait = TurnHeld = 0.f; return true; }
	TurnHeld += Dt;
	if ((TurnWait -= Dt) <= 0.f)
	{
		Game->Turn(Stick.X > 0.f ? 1 : -1);
		TurnWait = TurnHeld < .25f ? .2f : Game->Whisper() > 0.f ? .13f : .075f; // slows by itself where there is something to hear
	}
	return true;
}

FString ANRHeistDirector::Goal() const
{
	if (!Game) return FString();
	if (Game->Over()) return Game->Stage == nr::EStage::Escaped
		? FString::Printf(TEXT("Away with $%d. $%d in all. Use starts night %d."), Game->Wren.Cash, TotalCash, Night + 1)
		: FString::Printf(TEXT("Caught. You talk your way out before dawn, without the money. Use starts night %d."), Night + 1);
	if (Game->Stage == nr::EStage::Outside) return TEXT("Watch the guard's round, then slip in. 1, 2 and 3 choose the way.");
	return Game->bSafeOpened ? TEXT("Empty the safe, then get out.") : TEXT("Reach the safe in the back office.");
}

FString ANRHeistDirector::Prompt() const
{
	using nr::EAct;
	if (!Game || Game->Over() || bDialling) return FString();
	const nr::Offer O = Game->Nearby();
	switch (O.Act)
	{
	case EAct::Enter: return FString::Printf(TEXT("Hold to go in by %s"), WayNames[int32(Game->Way)]);
	case EAct::Leave: return Game->bSafeOpened ? TEXT("Slip out the way you came") : TEXT("Leave without the safe");
	case EAct::Lever: return Game->Map.Power[1] ? TEXT("Pull the lever: lights out") : TEXT("Pull the lever: lights on");
	case EAct::CutLine: return TEXT("Cut the phone line");
	case EAct::OpenDoor: return Game->Map.Doors[size_t(O.With)].bOpen ? TEXT("Close the door") : TEXT("Open the door");
	case EAct::Safe: return TEXT("Work the dial");
	case EAct::Loot: return TEXT("Take it");
	case EAct::Takedown: return TEXT("Knock him out");
	case EAct::StreetDoor: return TEXT("Leave by the street door");
	default: return FString();
	}
}
