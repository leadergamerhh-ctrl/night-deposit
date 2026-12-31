#include "Game/NRGame.h"
#include "Game/NRFx.h"
#include "Game/NRGameFlow.h"
#include "Game/NRHands.h"
#include "Game/NRPeople.h"
#include "Game/NRSaveFile.h"
#include "Game/NRScreen.h"
#include "Game/NRSound.h"
#include "Game/NRTown.h"
#include "Trial/NRTrialMath.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerInput.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogNRGame, Log, All);

// ---------------------------------------------------------------- places

FVector NRPlace::At(float X, float Y, float Z)
{
	const nrt::Place P = nrt::ToUnreal(X, Y, Z);
	return FVector(P.X, P.Y, P.Z);
}

FRotator NRPlace::Turned(float Pitch, float Yaw, float Roll)
{
	const nrt::Turn T = nrt::TurnToUnreal(Pitch, Yaw, Roll);
	return FRotator(T.Pitch, T.Yaw, T.Roll);
}

FRotator NRPlace::Facing(float Yaw)
{
	return Turned(0.f, Yaw, 0.f);
}

UStaticMesh* NRPlace::Model(const TCHAR* Name, const TCHAR* Folder)
{
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/NickelRain/%s/%s.%s"), Folder, Name, Name));
	if (!M) UE_LOG(LogNRGame, Warning, TEXT("NR_GAME model missing: %s/%s"), Folder, Name);
	return M;
}

// ---------------------------------------------------------------- the eye

ANRPlayPawn::ANRPlayPawn()
{
	PrimaryActorTick.bCanEverTick = false;
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SetRootComponent(Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera")));
	Camera->bUsePawnControlRotation = false;
	Camera->SetConstraintAspectRatio(false);
	// the angle given below is how WIDE the picture reaches, whatever the shape of the window
	Camera->bOverrideAspectRatioAxisConstraint = true;
	Camera->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
}

void ANRPlayPawn::Look(const nrt::Sight& E, float Shape)
{
	SetActorLocationAndRotation(NRPlace::At(E.X, E.Y, E.Z), NRPlace::Turned(E.Pitch, E.Yaw, E.Roll));
	Camera->SetFieldOfView(float(nrt::Across(E.Up, Shape)));
}

void ANRPlayPawn::Expose(float Stops)
{
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = Stops;
}

// ---------------------------------------------------------------- keys

namespace
{
	/** What the keys, the mouse and the controller say in this picture. Without the dead zones, smoothing and factors of Unreal, because the rules have their own. */
	struct FDevice : nrg::Device
	{
		const ANRPlayController& PC;
		explicit FDevice(const ANRPlayController& InPC) : PC(InPC)
		{
			if (const UPlayerInput* In = ToRawPtr(PC.PlayerInput))
			{
				const auto Axis = [In](const FKey& K) { return float(In->GetRawKeyValue(K)); };
				MouseX = Axis(EKeys::MouseX);
				MouseY = Axis(EKeys::MouseY);
				LX = Axis(EKeys::Gamepad_LeftX);
				LY = Axis(EKeys::Gamepad_LeftY);
				RX = Axis(EKeys::Gamepad_RightX);
				RY = Axis(EKeys::Gamepad_RightY);
				LT = Axis(EKeys::Gamepad_LeftTriggerAxis);
				RT = Axis(EKeys::Gamepad_RightTriggerAxis);
			}
			this->Turned = int(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp)) - int(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown));
		}
		virtual bool Down(const std::string& Key) const override { const FKey& K = PC.KeyOf(Key); return K.IsValid() && PC.IsInputKeyDown(K); }
		virtual bool Hit(const std::string& Key) const override { const FKey& K = PC.KeyOf(Key); return K.IsValid() && PC.WasInputKeyJustPressed(K); }
	};
}

const FKey& ANRPlayController::KeyOf(const std::string& Name) const
{
	const FName N(UTF8_TO_TCHAR(Name.c_str()));
	if (const FKey* K = Names.Find(N)) return *K;
	return Names.Add(N, Name.empty() ? FKey() : FKey(N));
}

FKey ANRPlayController::Pressed() const
{
	TArray<FKey> Every;
	EKeys::GetAllKeys(Every);
	for (const FKey& K : Every)
		if (!K.IsAxis1D() && !K.IsAxis2D() && !K.IsTouch() && !K.IsGesture() && K != EKeys::AnyKey && WasInputKeyJustPressed(K)) return K;
	return FKey();
}

// ---------------------------------------------------------------- the game

ANRPlayController::ANRPlayController()
{
	Flow = MakeShared<nrg::Flow>();
}

void ANRPlayController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;
	FActorSpawnParameters P;
	P.Owner = this;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	UWorld* W = GetWorld();
	Town = W->SpawnActor<ANRTown>(ANRTown::StaticClass(), FTransform::Identity, P);
	People = W->SpawnActor<ANRPeople>(ANRPeople::StaticClass(), FTransform::Identity, P);
	Hands = W->SpawnActor<ANRHands>(ANRHands::StaticClass(), FTransform::Identity, P);
	Fx = W->SpawnActor<ANRFx>(ANRFx::StaticClass(), FTransform::Identity, P);
	Sound = W->SpawnActor<ANRSound>(ANRSound::StaticClass(), FTransform::Identity, P);
	Parts.Game = Flow.Get();
	Parts.Player = this;
	Parts.Town = ToRawPtr(Town);
	Parts.People = ToRawPtr(People);
	Parts.Hands = ToRawPtr(Hands);
	Parts.Fx = ToRawPtr(Fx);
	Parts.Sound = ToRawPtr(Sound);

	FString Start;
	FParse::Value(FCommandLine::Get(), TEXT("nrstart="), Start); // title, board, loud, look, roam, gray
	const std::string Options = FNRSaveFile::Options(), Profile = FNRSaveFile::Profile();
	const uint32 Seed = uint32(FPlatformTime::Cycles());
	Flow->bOnlyGray = W->GetMapName().Contains(TEXT("L_TestRoom"));
	Flow->BootSafe(Options, Profile, FNRSaveFile::ProfileBefore(), std::string(TCHAR_TO_UTF8(*Start)), Seed);
	if (Flow->bDamaged) UE_LOG(LogNRGame, Warning, TEXT("NR_GAME the save file is damaged, %s"), Flow->bLost ? TEXT("and there is no good copy") : TEXT("the copy before it is read"));
	// To see any hour and any cinematic sequence at once: -nrhour=12.5 sets the clock and stops it there, with -nrday it goes on from there as it does in the game, -nrscene=2 plays one again and again (nr::EScene)
	float Hour = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("nrhour="), Hour))
	{
		Flow->Clock.Set(Hour);
		Flow->bClockRuns = FParse::Param(FCommandLine::Get(), TEXT("nrday"));
	}
	FParse::Value(FCommandLine::Get(), TEXT("nrscene="), Flow->Rehearse);
	if (GEngine) LimitBefore = GEngine->GetMaxFPS();
	// The user in this message is not to be trusted when a controller goes, so only the change itself counts
	Plug = IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddWeakLambda(this, [this](EInputDeviceConnectionState Now, FPlatformUserId, FInputDeviceId)
	{
		if (Now == EInputDeviceConnectionState::Disconnected) Flow->PadGone();
		else if (Now == EInputDeviceConnectionState::Connected) Flow->PadBack();
	});
}

void ANRPlayController::ForEach(TFunctionRef<void(FNRPart&)> Do)
{
	if (Town) Do(*Town);
	if (People) Do(*People);
	if (Hands) Do(*Hands);
	if (Fx) Do(*Fx);
	if (Sound) Do(*Sound);
	if (Screen) Do(*Screen);
}

void ANRPlayController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt);
	if (!Town || !IsLocalController()) return;
	if (bFirst) // the pawn and the screen may come after BeginPlay
	{
		Parts.Eye = Cast<ANRPlayPawn>(GetPawn());
		Screen = Cast<ANRScreen>(GetHUD());
		Parts.Screen = ToRawPtr(Screen);
		if (!Parts.Eye || !Screen) return;
		bFirst = false;
		ForEach([this](FNRPart& A) { A.Begin(Parts); });
		Cursor(Flow->Menu());
	}

	Sum += Dt;
	++Count;
	if (Sum > .5f)
	{
		Rate = float(Count) / Sum;
		Sum = 0.f;
		Count = 0;
		if (GetWorld()->GetTimeSeconds() - Told > 10.0)
		{
			Told = GetWorld()->GetTimeSeconds();
			UE_LOG(LogNRGame, Display, TEXT("NR_GAME %.0f s: %.0f pictures per second, screen %d"), Told, Rate, int32(Flow->Screen));
		}
	}

	Flow->Frame(FDevice(*this), Dt, FApp::HasFocus());
	if (Flow->bRelief != bEased)
	{
		bEased = Flow->bRelief;
		UE_LOG(LogNRGame, Display, TEXT("NR_GAME %s, %.0f pictures per second"), bEased ? TEXT("too slow: fewer people, cars and shadows") : TEXT("fast enough: everything is shown again"), Rate);
	}
	if (Flow->Opt.Limit != Limit && GEngine)
	{
		Limit = Flow->Opt.Limit;
		GEngine->SetMaxFPS(float(Limit));
	}

	int32 X = 0, Y = 0;
	GetViewportSize(X, Y);
	const nrg::Moment M = Flow->Now();
	Parts.Eye->Look(M.View.Eye, Y > 0 ? float(X) / float(Y) : 16.f / 9.f);
	Parts.Eye->Expose(Town->Stops() + Flow->Opt.Bright);
	if (Flow->World.World() != World)
	{
		World = Flow->World.World();
		ForEach([&M](FNRPart& A) { A.NewJob(M); });
	}
	ForEach([&M](FNRPart& A) { A.Show(M); });

	const nrg::Rumble R = Flow->View.Felt();
	if (R.Seconds > 0.f && Flow->Opt.bVibrate && Flow->Keys.bPad)
	{
		// the heavy motor sits on the left, the light one on the right
		// both last values are written out, because Unreal has a second function of this name for Blueprints
		if (R.Strong > 0.f) PlayDynamicForceFeedback(R.Strong, R.Seconds, true, false, false, false, EDynamicForceFeedbackAction::Start, FDynamicForceFeedbackHandle(0));
		if (R.Weak > 0.f) PlayDynamicForceFeedback(R.Weak, R.Seconds, false, false, false, true, EDynamicForceFeedbackAction::Start, FDynamicForceFeedbackHandle(0));
	}
	Flow->Seen();
	if (Flow->bSaveOptions || Flow->bSaveProfile) Save();
	if (Flow->Menu() != bMenu) Cursor(Flow->Menu());
}

void ANRPlayController::Cursor(bool bOn)
{
	bMenu = bOn;
	bShowMouseCursor = bOn;
	if (bOn)
	{
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else SetInputMode(FInputModeGameOnly());
}

void ANRPlayController::Save()
{
	if (Flow->bSaveOptions) FNRSaveFile::KeepOptions(Flow->Opt.Write());
	if (Flow->bSaveProfile) FNRSaveFile::KeepProfile(Flow->Owned.Write());
	Flow->bSaveOptions = Flow->bSaveProfile = false;
}

void ANRPlayController::Quit()
{
	Save();
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void ANRPlayController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (!bFirst)
	{
		ForEach([](FNRPart& A) { A.End(); });
		Save();
		if (GEngine) GEngine->SetMaxFPS(LimitBefore); // the editor keeps its own
	}
	if (Plug.IsValid()) IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(Plug);
	Plug.Reset();
	Super::EndPlay(Reason);
}

ANRPlayMode::ANRPlayMode()
{
	DefaultPawnClass = ANRPlayPawn::StaticClass();
	PlayerControllerClass = ANRPlayController::StaticClass();
	HUDClass = ANRScreen::StaticClass();
}
