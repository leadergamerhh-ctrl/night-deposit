#pragma once
// WHAT THE LEVEL MUST HOLD. Content/Python fills this in; ANRHeistDirector::BeginPlay reads it. Anything missing is skipped, never fatal.
//
// Map       /Game/NickelRain/Maps/L_Pawnshop, with one actor of class /Script/NickelRain.NRHeistDirector (its place does not matter).
// Places    layout (x, y, z) in metres and yaw in degrees become location (x*100, -y*100, z*100) and yaw -yaw, scale 1.
//
// Actor tags, one string each, no spaces. Ids are those of layout() in Art/kit/pawnshop.py.
//   id:<id>                              every piece named here; loot is id:cage_cash, id:safe_cash_0, id:safe_cash_1, id:safe_rings
//   move:<type>,<axis>,<closed>,<open>   pieces with a "move" entry. type is hinge, turn or slide; axis X, Y or Z; numbers exactly as in the layout
//                                        (degrees, or metres for slide), not mirrored: this class mirrors them. Example: move:hinge,Z,0,-100
//   rides:safe_door                      on safe_bolts, safe_dial and safe_handle
//   (all pieces that move, and the lights below, should be Movable)
//   circuit:<n>                          1 shop lamps, 2 back-room lamps. On light actors and on lamp meshes. Lights go on and off; meshes get
//                                        custom primitive data index 0 set to 1 or 0, which a glowing material may multiply by
//   Movers used: door_office door_stock door_connecting back_door skylight_sash grate_cover street_door_l street_door_r
//                safe_door safe_bolts safe_dial safe_handle fusebox_door fusebox_lever
//
// Properties of the director (Python names in brackets)
//   GuardMesh, PoliceMesh [guard_mesh, police_mesh]          SkeletalMesh: SK_Guard, SK_Detective, facing -Y in Blender
//   GuardMoves, PoliceMoves [guard_moves, police_moves]      Map Name -> AnimSequence. Keys: Idle Walk Run LookAround Alert Punch HitReact KnockedOut
//   GadgetMeshes [gadget_meshes]                             8 StaticMesh in this order: Tripwire NoiseMaker Smoke Decoy Magnet FuseJumper SleepGas SpringTrap
//   RevolverMesh, HandFist, HandHold [revolver_mesh, hand_fist, hand_hold]   StaticMesh, optional: what the player holds
//   TorchPower [torch_power]                                 candelas, 24. Set it to suit the lamps; the muzzle flash follows it
//   Exposure, NightEyes [exposure, night_eyes]               the camera's exposure compensation in stops (1), and what is added while the lights are out
//                                                            (1.3). The camera overrides the level here, so tune the light with these two
//   Sounds [sounds]                                          Map Name -> SoundBase, optional: overrides the lookup by name below
//
// Sounds are found by asset name in /Game/NickelRain/Audio, voices in /Game/NickelRain/Audio/Voice (a_huh1, b_look1, p_in1 ... as in AudioSource).
//   One for each nr::ECue by its name (Hit, Blocked, GunShot, DialTick, DialGate, SafeOpen, DoorOpen, BellRings ...), plus
//   Step StepWood GuardStep GuardStepWood Swing Heart Thunder Siren Ring Pick Paper Stamp Coin UiMove UiPick Gramophone Radio
//   Fired_NoiseMaker Fired_Decoy Fired_Tripwire Fired_SpringTrap Fired_FuseJumper
//   Loops: Rain Train Bell MusicTitle MusicCalm MusicChase MusicEnd (the code makes them loop)
//   Two or more takes of one sound: GuardStep, GuardStep_2, GuardStep_3 ... are picked at random.
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Heist/NRStory.h"
#include "NRHeistDirector.generated.h"

class ANRGuardActor;
class ANRThief;
class UAnimSequence;
class UAudioComponent;
class ULocalFogVolumeComponent;
class UPointLightComponent;
class USkeletalMesh;
class USoundAttenuation;
class USoundBase;
class UStaticMesh;
namespace nr { class City; class Heist; struct Cue; struct Guard; struct Pt; }

/** A part of the room that moves. Its actor carries the tags "id:<name>" and "move:<type>,<axis>,<closed>,<open>". */
struct FNRMover
{
	TWeakObjectPtr<AActor> Actor;
	FTransform Shut;
	FName RidesOn;
	bool bSlides = false;
	FVector Axis = FVector::UpVector;
	float Closed = 0.f, Open = 0.f; // degrees, or metres when it slides
	float At = 0.f, Goal = 0.f, Rate = 5.f;
	float BackIn = 0.f;             // shuts itself after this many seconds
};

/** How one guard is being shown. */
struct FNRPerson
{
	TWeakObjectPtr<ANRGuardActor> Actor;
	FVector Was = FVector::ZeroVector;
	float Speed = 0.f, Walked = .5f, Stagger = 0.f, PunchLeft = 0.f;
};

/** A gadget on its way through the air, or lying about. */
struct FNRThing
{
	TWeakObjectPtr<AActor> Actor;
	FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
	float Flown = 0.f;
};

/** What the newspaper page shows after a night. */
struct FNRReport
{
	NRStory::FNight Night;
	NRStory::FPaper Paper;
	int32 Number = 0;
	TArray<FString> Saw, Tomorrow;
	bool bSaved = true, bCanBuy = false;
};

/**
 * Runs one night at Moreau's Loans. All decisions come from Core/NRHeist.h, the same tested rules the bot and the browser
 * playtest use. This class only passes on what the player wants, and shows what comes out.
 */
UCLASS()
class NICKELRAIN_API ANRHeistDirector : public AActor
{
	GENERATED_BODY()
public:
	ANRHeistDirector();
	virtual ~ANRHeistDirector() override;
	static ANRHeistDirector* Get(const UWorld* World);

	/** 0 makes a new night every time. */
	UPROPERTY(EditAnywhere, Category = "Heist") int32 Seed = 0;
	UPROPERTY(EditAnywhere, Category = "Looks") TObjectPtr<USkeletalMesh> GuardMesh;
	UPROPERTY(EditAnywhere, Category = "Looks") TObjectPtr<USkeletalMesh> PoliceMesh;
	UPROPERTY(EditAnywhere, Category = "Looks") TMap<FName, TObjectPtr<UAnimSequence>> GuardMoves;
	UPROPERTY(EditAnywhere, Category = "Looks") TMap<FName, TObjectPtr<UAnimSequence>> PoliceMoves;
	UPROPERTY(EditAnywhere, Category = "Looks") TArray<TObjectPtr<UStaticMesh>> GadgetMeshes;
	UPROPERTY(EditAnywhere, Category = "Looks") TObjectPtr<UStaticMesh> RevolverMesh;
	UPROPERTY(EditAnywhere, Category = "Looks") TObjectPtr<UStaticMesh> HandFist;
	UPROPERTY(EditAnywhere, Category = "Looks") TObjectPtr<UStaticMesh> HandHold;
	UPROPERTY(EditAnywhere, Category = "Looks") float TorchPower = 24.f;
	UPROPERTY(EditAnywhere, Category = "Looks") float Exposure = 1.f;
	UPROPERTY(EditAnywhere, Category = "Looks") float NightEyes = 1.3f;
	/** By name, such as "GunShot". Used before the lookup by asset name; a missing sound is silent. */
	UPROPERTY(EditAnywhere, Category = "Sound") TMap<FName, TObjectPtr<USoundBase>> Sounds;

	virtual void Tick(float Dt) override;

	// ---- between jobs ----
	void StartNight(int32 Way);
	/** Walks away from the night; nothing is kept and nothing is told. */
	void AbandonNight();
	void LieLow();
	int32 LieLowCost() const;
	void NewStory();
	void BuyThePage();
	const nr::City& City() const { return *Town; }
	/** Set when a night is over, until the screens have taken it. */
	TOptional<FNRReport> Report;

	static bool WriteCity(const nr::City& C, const FString& Path);
	static bool ReadCity(nr::City& C, const FString& Path);
	static FString SavePath();

	// ---- what the player can do ----
	bool IsPlaying() const;
	void UsePressed();
	void UseReleased();
	void Hit();
	void Shove();
	void DrawGun();
	void SetBlock(bool bOn) { bBlock = bOn; }
	void Sneak(bool bOn);
	bool IsSneaking() const { return bLow; }
	void ThrowGadget();
	void NextGadget(int32 Step);
	void PickSlot(int32 N);

	// ---- what the screen shows ----
	const nr::Heist* Rules() const { return Game.Get(); }
	bool IsDialling() const { return bDialling; }
	bool HasGunOut() const { return bGun; }
	/** Where the gadget in hand would land. */
	bool Aim(nr::Pt& At) const;
	FString DialHelp() const;
	float DialGauge() const;
	bool IsOnGate() const { return CatchLeft > 0.f || GateLeft > 0.f; }
	FString KeyText(FName Name) const;
	FString Prompt, Goal, Advice, Message, SpeakerName, Spoken;
	float MessageLeft = 0.f, SpokenLeft = 0.f, HintsLeft = 0.f;
	float Fade = 0.f;       // to black, 0 to 1
	float Hurt = 0.f;       // red at the edges, 0 to 1
	float Lightning = 0.f;
	bool bMessageHot = false;
	bool bPad = false;      // the player last touched a controller
	int32 Slot = 0, LastWay = 0;
	/** A letter to read. The screens show it and empty this. */
	TArray<FString> Page;
	TOptional<FVector> WayOn, Nook;
	float NookShown = 0.f;
	struct FSign { FVector At; FString Word; float Left; };
	TArray<FSign> Signs;

	/** Menus and other sounds that come from nowhere in particular. */
	void Play(FName Name, float Loud = 1.f);
	static FVector ToWorld(float X, float Y, float Z = 0.f) { return FVector(X, -Y, Z) * 100.f; }

protected:
	virtual void BeginPlay() override;

private:
	void FindParts();
	void ClearRoom();
	void MovePlayer(float Dt);
	void PlaceEyes(float Dt);
	void TurnDial(FVector2D Wish, float Dt);
	void Notch(int32 Dir);
	void LeaveDial();
	void Read(const nr::Cue& C);
	void Enter();
	void Search(const NRStory::FFind& F);
	void Rearm();
	void Finish();
	bool Keep() const;
	void Say(const FString& Text, bool bHot = false);
	void Speak(const FString& Who, const TCHAR* Words, const TCHAR* File, const FVector* Where);
	void Bark(FName Cue, int32 Id, const FVector& Where);
	void Sign(const TCHAR* Word, const FVector& Where, float Seconds = 1.5f);
	void After(float Seconds, TFunction<void()> What) { Later.Emplace(Seconds, MoveTemp(What)); }

	void ShowGuards(float Dt);
	void ShowGadgets(float Dt);
	void ShowRoom(float Dt);
	void ShowLight(float Dt);
	void Swing(FName Id, float Goal, float Rate = 5.f);
	void Offers();
	void Guide(float Dt);
	void Tell(float Dt);
	FString Advise();

	// Sound
	USoundBase* Take(FName Name);
	void PlayAt(FName Name, const FVector& Where, float Loud = 1.f, bool bVoice = false);
	void Bed(FName Name, float Loud, float Dt, bool bMusic, const FVector* Where = nullptr);
	void Beds(float Dt);

	UPROPERTY(VisibleAnywhere, Category = "Looks") TObjectPtr<UPointLightComponent> Flash;
	UPROPERTY(VisibleAnywhere, Category = "Looks") TObjectPtr<UPointLightComponent> DialGlow;
	UPROPERTY(Transient) TObjectPtr<USoundAttenuation> Falloff;
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UAudioComponent>> Loops;
	UPROPERTY(Transient) TArray<TObjectPtr<USoundBase>> LoadedSounds;
	UPROPERTY(Transient) TArray<TObjectPtr<ULocalFogVolumeComponent>> Clouds;
	TArray<FVector2f> CloudAge; // how old and how long it lasts, in step with Clouds
	TMap<FName, TArray<USoundBase*>> Takes;

	TUniquePtr<nr::Heist> Game;
	TUniquePtr<nr::City> Town;
	TWeakObjectPtr<ANRThief> Thief;
	TMap<FName, FNRMover> Movers;
	TArray<TWeakObjectPtr<AActor>> Lamps[3];
	TArray<TWeakObjectPtr<AActor>> LootActors;
	TMap<int32, FNRPerson> People;
	TMap<int32, FNRThing> Things;
	TArray<TPair<float, TFunction<void()>>> Later;
	TArray<FString> Queue; // messages waiting for an urgent one to pass
	NRStory::FNight Log;
	const NRStory::FFind* Find = nullptr;
	bool bDialling = false, bGun = false, bBlock = false, bLow = true, bHoldingUse = false, bOut = false, bCaught = false, bDone = false, bTaught = false, bLeftPunch = false;
	int32 LastTurn = 0, FirstNumber = -1, Knew = 0, LeftBy = 0;
	float Clock = 0.f, InsideAt = 0.f, OutFor = 0.f, EnterLeft = 0.f, EyeHeight = 1.62f, SwingLeft = 0.f;
	float TurnWait = 0.f, TurnHeld = 0.f, DialShown = 0.f, CatchLeft = 0.f, GateLeft = 0.f, LastGate = -9.f, Pull = 0.f;
	float HotLeft = 0.f, AdviceIn = 0.f, RouteIn = 0.f, Nearest = -1.f, HeartIn = 0.f, BoltIn = 20.f, BoltLeft = 0.f, TuneLeft = 0.f, TuneBeat = 0.f, SlowLeft = 0.f, Stops = 1.f;
};
