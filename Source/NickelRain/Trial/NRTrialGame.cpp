#include "Trial/NRTrialGame.h"
#include "Trial/NRTrialControls.h"
#include "Trial/NRTrialLight.h"
#include "Trial/NRTrialMath.h"
#include "Trial/NRTrialRun.h"
#include "Trial/NRTrialStreet.h"
#include "Trial/NRTrialView.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Player/NRSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogNRTrial, Log, All);

namespace
{
	FString Text(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	FKey KeyOf(const char* Name) { return *Name ? FKey(FName(UTF8_TO_TCHAR(Name))) : EKeys::Invalid; }
}

// ---------------------------------------------------------------- the eye

ANRTrialPawn::ANRTrialPawn()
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

void ANRTrialPawn::Show(const nrt::Sight& E, float Wide)
{
	const nrt::Place P = nrt::ToUnreal(E.X, E.Y, E.Z);
	const nrt::Turn T = nrt::TurnToUnreal(E.Pitch, E.Yaw, E.Roll);
	SetActorLocationAndRotation(FVector(P.X, P.Y, P.Z), FRotator(T.Pitch, T.Yaw, T.Roll));
	Camera->SetFieldOfView(float(nrt::Across(E.Up, Wide)));
}

void ANRTrialPawn::Expose(float Stops)
{
	// what the camera asks for goes over the volume of the map, which also sets everything else of the exposure
	Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->PostProcessSettings.AutoExposureBias = Stops;
}

// ---------------------------------------------------------------- keys and time

ANRTrialController::ANRTrialController()
{
	Hand = MakeShared<nrt::Hands>();
	Clock = MakeShared<nrt::Meter>();
	View = MakeShared<nrt::Viewer>();
	for (const nrt::KeyRow& K : nrt::KeyRows) Table.Add({KeyOf(K.Key), KeyOf(K.Also), KeyOf(K.Pad)});
}

void ANRTrialController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	FActorSpawnParameters P;
	P.Owner = this;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Town = GetWorld()->SpawnActor<ANRTrialStreet>(ANRTrialStreet::StaticClass(), FTransform::Identity, P);
	Restart();
}

void ANRTrialController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Clock->Seconds() > 1.0) UE_LOG(LogNRTrial, Display, TEXT("NR_TRIAL ends after %.0f s, %.1f pictures per second on average"), Clock->Seconds(), Clock->Average());
	if (bHalted) UNRSettings::Get().SaveConfig(); // in the editor Escape ends the play, also out of the menu
	UE_LOG(LogNRTrial, Display, TEXT("NR_TRIAL brightness of the player: %.2f"), UNRSettings::Get().Brightness);
	Super::EndPlay(Reason);
}

void ANRTrialController::Restart()
{
	if (!Town) return;
	Town->Begin();
	const float Yaw = Town->Rules().Rules()->Me.Yaw;
	*View = nrt::Viewer();
	View->Face(Yaw);
	Hand->Drop();
}

void ANRTrialController::Collect(nrt::Raw& R) const
{
	const auto Is = [this](const FKey& K) { return K.IsValid() && IsInputKeyDown(K); };
	const auto Was = [this](const FKey& K) { return K.IsValid() && WasInputKeyJustPressed(K); };
	for (int32 K = 0; K < Table.Num(); ++K)
	{
		const FRow& T = Table[K];
		R.Board[size_t(K)].bDown = Is(T.Board) || Is(T.Also);
		R.Board[size_t(K)].bHit = Was(T.Board) || Was(T.Also);
		R.Pad[size_t(K)].bDown = Is(T.Pad);
		R.Pad[size_t(K)].bHit = Was(T.Pad);
	}
	if (!PlayerInput) return;
	// the raw numbers: without the dead zones, smoothing and factors of Unreal, because the rules have their own
	const auto Axis = [this](const FKey& K) { return float(PlayerInput->GetRawKeyValue(K)); };
	R.MouseX = Axis(EKeys::MouseX);
	R.MouseY = Axis(EKeys::MouseY);
	R.LX = Axis(EKeys::Gamepad_LeftX);
	R.LY = Axis(EKeys::Gamepad_LeftY);
	R.RX = Axis(EKeys::Gamepad_RightX);
	R.RY = Axis(EKeys::Gamepad_RightY);
	R.LT = Axis(EKeys::Gamepad_LeftTriggerAxis);
	R.RT = Axis(EKeys::Gamepad_RightTriggerAxis);
}

void ANRTrialController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt);
	if (!Town || !Town->IsReady()) return;
	UNRSettings& S = UNRSettings::Get();
	nrt::TrialRun& Run = Town->Rules();
	if (const nrt::LightPlan* Light = Town->Light()) // also in the menu, so that a change is seen at once
		if (ANRTrialPawn* P = Cast<ANRTrialPawn>(GetPawn())) P->Expose(nrt::Exposure(*Light, S.Brightness));

	nrt::Raw R;
	Collect(R);
	nrt::Wishes W;
	W.bHoldCrouch = S.bHoldToSneak;
	W.bHoldRun = S.bHoldToRun;
	W.bInvert = S.bInvertY;
	W.Mouse = S.LookSpeed;
	W.Stick = S.StickSpeed;
	Hand->Read(R, W, Dt, Run.InCar(), Run.Latest().Slide);

	if (Hand->Hit(nrt::EAct::Keys)) { S.bShowKeys = !S.bShowKeys; S.SaveConfig(); }
	if (Hand->Hit(nrt::EAct::Speed)) { S.bShowSpeed = !S.bShowSpeed; S.SaveConfig(); }
	if (Hand->Hit(nrt::EAct::Pause)) { Halt(!bHalted); return; }
	if (!bHalted && !FApp::HasFocus()) { Halt(true); return; }
	if (bHalted) { Menu(); return; } // the rules stand still, the picture stays

	Clock->Add(Dt);
	if (Clock->Seconds() - Told > 10.0)
	{
		Told = Clock->Seconds();
		UE_LOG(LogNRTrial, Display, TEXT("NR_TRIAL %.0f s: %.0f pictures per second, slowest %.0f, average %.1f"), Told, Clock->Now(), Clock->Slowest(), Clock->Average());
	}

	View->Turn(Hand->TurnBy, Hand->RiseBy, Run.InCar());
	if (Hand->Hit(nrt::EAct::View) && Run.InCar()) View->bSeat = !View->bSeat;
	Run.Look(View->Yaw, View->Pitch);
	Run.Hold(Hand->Buttons, Hand->Right, Hand->Forward);
	Run.Press(Hand->Taps);
	Run.Wheel(Hand->Wheel);
	Town->Play(Dt);

	int32 X = 0, Y = 0;
	GetViewportSize(X, Y);
	const float Wide = Y > 0 ? float(X) / float(Y) : 16.f / 9.f;
	nrt::ViewWishes V;
	V.FootUp = float(nrt::UpFrom(S.FieldOfView, 16.0 / 9.0)); // the setting counts for an ordinary screen; a wider one shows more at the sides
	V.bMotion = S.bHeadMotion;
	const nrt::Sight Eye = View->See(Run, Dt, V, Run.InCar() && Hand->Down(nrt::EAct::Behind));
	if (ANRTrialPawn* P = Cast<ANRTrialPawn>(GetPawn())) P->Show(Eye, Wide);
	const nrt::Place At = nrt::ToUnreal(Eye.X, Eye.Y, Eye.Z);
	Town->Follow(FVector(At.X, At.Y, At.Z));
}

// ---------------------------------------------------------------- pause

void ANRTrialController::Halt(bool bOn)
{
	bHalted = bOn;
	Row = 0;
	Hand->Drop();
	if (!bOn) UNRSettings::Get().SaveConfig();
}

void ANRTrialController::Menu()
{
	if (Hand->Hit(nrt::EAct::Up)) Row = (Row + MenuRows - 1) % MenuRows;
	if (Hand->Hit(nrt::EAct::Down)) Row = (Row + 1) % MenuRows;
	if (Hand->Hit(nrt::EAct::Less)) Change(-1);
	else if (Hand->Hit(nrt::EAct::More)) Change(1);
	else if (Hand->Hit(nrt::EAct::Take)) Change(0);
}

void ANRTrialController::Change(int32 By)
{
	UNRSettings& S = UNRSettings::Get();
	const auto Step = [By](float& V, float D, float Low, float High) { V = FMath::Clamp(V + D * By, Low, High); };
	switch (Row)
	{
	case 0: if (!By) Halt(false); break;
	case BrightRow: Step(S.Brightness, nrt::BrightStep, nrt::Darkest, nrt::Brightest); break;
	case 2: Step(S.LookSpeed, .05f, .1f, 4.f); break;
	case 3: Step(S.StickSpeed, .05f, .2f, 3.f); break;
	case 4: S.bInvertY = !S.bInvertY; break;
	case 5: Step(S.FieldOfView, 1.f, 75.f, 115.f); break;
	case 6: S.bHeadMotion = !S.bHeadMotion; break;
	case 7: S.bHoldToSneak = !S.bHoldToSneak; break;
	case 8: S.bHoldToRun = !S.bHoldToRun; break;
	case 9: S.bShowSpeed = !S.bShowSpeed; break;
	case 10: if (!By) { Restart(); Halt(false); } break;
	case 11: if (!By) { S.SaveConfig(); UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); } break;
	default: break;
	}
}

void ANRTrialController::MenuLine(int32 K, FString& Label, FString& Value) const
{
	const UNRSettings& S = UNRSettings::Get();
	const auto Yes = [](bool b) { return FString(b ? TEXT("On") : TEXT("Off")); };
	const TCHAR* const Labels[MenuRows] = {TEXT("Go on"), TEXT("Brightness"), TEXT("Mouse speed"), TEXT("Stick speed"), TEXT("Up and down swapped"), TEXT("Width of the view"), TEXT("Head and car movement in the view"), TEXT("Hold the key to crouch"), TEXT("Hold the key to run"), TEXT("Pictures per second"), TEXT("Start again"), TEXT("Leave the game")};
	Label = Labels[FMath::Clamp(K, 0, MenuRows - 1)];
	switch (K)
	{
	case BrightRow: Value = FString::Printf(TEXT("%.2f"), S.Brightness); break;
	case 2: Value = FString::Printf(TEXT("%.2f"), S.LookSpeed); break;
	case 3: Value = FString::Printf(TEXT("%.2f"), S.StickSpeed); break;
	case 4: Value = Yes(S.bInvertY); break;
	case 5: Value = FString::Printf(TEXT("%.0f"), S.FieldOfView); break;
	case 6: Value = Yes(S.bHeadMotion); break;
	case 7: Value = Yes(S.bHoldToSneak); break;
	case 8: Value = Yes(S.bHoldToRun); break;
	case 9: Value = Yes(S.bShowSpeed); break;
	default: Value.Reset(); break;
	}
}

// ---------------------------------------------------------------- the screen

void ANRTrialHud::Line(const FString& Words, float X, float Y, float Size, const FLinearColor& Colour, int32 Align)
{
	if (Words.IsEmpty() || !GEngine) return;
	UFont* Font = GEngine->GetLargeFont();
	float W = 0.f, H = 0.f;
	GetTextSize(Words, W, H, Font, 1.f);
	const float Scale = H > 0.f ? Size / H : 1.f;
	X -= W * Scale * (Align == 0 ? 0.f : Align == 1 ? .5f : 1.f);
	DrawText(Words, FLinearColor(0.f, 0.f, 0.f, .85f), X + 2.f, Y + 2.f, Font, Scale);
	DrawText(Words, Colour, X, Y, Font, Scale);
}

void ANRTrialHud::DrawHUD()
{
	Super::DrawHUD();
	const ANRTrialController* PC = Cast<ANRTrialController>(GetOwningPlayerController());
	if (!Canvas || !PC || !PC->Street() || !PC->Street()->IsReady()) return;
	const FLinearColor Paper(.86f, .83f, .74f), Amber(1.f, .42f, .08f), Shade(0.f, 0.f, 0.f, .55f);
	const UNRSettings& S = UNRSettings::Get();
	const nrt::TrialRun& Run = PC->Street()->Rules();
	const bool bPad = PC->Keys().bPad, bCar = Run.InCar();
	const float W = Canvas->ClipX, H = Canvas->ClipY, U = H / 720.f, T = 18.f * U * S.TextSize, M = 24.f * U;

	if (S.bShowSpeed) Line(FString::Printf(TEXT("%.0f pictures per second, slowest %.0f"), PC->Speed().Now(), PC->Speed().Slowest()), W - M, M, T * .85f, Paper, 2);
	const TArray<FString>& Gone = PC->Street()->Missing;
	if (Gone.Num()) Line(FString::Printf(TEXT("Models missing: %s"), *FString::Join(Gone, TEXT(", "))), M, M, T * .85f, Amber);

	if (PC->IsHalted())
	{
		const float X = W * .5f - 230.f * U, Y = H * .2f;
		// who sets the brightness has to see the street as it will be, so then only the menu itself lies on dark
		if (PC->MenuRow() == ANRTrialController::BrightRow) DrawRect(FLinearColor(0.f, 0.f, 0.f, .8f), X - 40.f * U, Y - 66.f * U, 540.f * U, (ANRTrialController::MenuRows + 1.6f) * 32.f * U + 66.f * U);
		else DrawRect(FLinearColor(0.f, 0.f, 0.f, .6f), 0.f, 0.f, W, H);
		Line(TEXT("Paused"), W * .5f, Y - 50.f * U, T * 1.7f, Amber, 1);
		for (int32 K = 0; K < ANRTrialController::MenuRows; ++K)
		{
			FString Label, Value;
			PC->MenuLine(K, Label, Value);
			const float Z = Y + K * 32.f * U;
			const bool bOn = K == PC->MenuRow();
			if (bOn) DrawRect(FLinearColor(1.f, .42f, .08f, .22f), X - 12.f * U, Z - 5.f * U, 484.f * U, 29.f * U);
			Line(Label, X, Z, T, bOn ? Amber : Paper);
			Line(Value, X + 460.f * U, Z, T, bOn ? Amber : Paper, 2);
		}
		Line(bPad ? TEXT("Up and down: choose. Left and right: change. A: take. Menu: go on") : TEXT("Up and down: choose. Left and right: change. Enter: take. P: go on"), W * .5f, Y + (ANRTrialController::MenuRows + .6f) * 32.f * U, T * .85f, Paper, 1);
		return;
	}

	if (S.bShowKeys)
	{
		const std::vector<nrt::HelpRow> Rows = nrt::Help(bCar, bPad);
		const float Step = T * 1.2f, Y = H - M - Step * float(Rows.size());
		DrawRect(Shade, M - 10.f * U, Y - 8.f * U, 440.f * U * S.TextSize, Step * float(Rows.size()) + 14.f * U);
		for (size_t K = 0; K < Rows.size(); ++K)
		{
			Line(Text(Rows[K].Key), M, Y + Step * float(K), T * .85f, Amber);
			Line(Text(Rows[K].What), M + 165.f * U * S.TextSize, Y + Step * float(K), T * .85f, Paper);
		}
	}

	if (bCar)
	{
		const nrt::Picture& P = Run.Shown();
		if (P.Mine >= 0 && size_t(P.Mine) < P.Cars.size()) Line(FString::Printf(TEXT("%.0f mph"), FMath::Abs(P.Cars[size_t(P.Mine)].Speed) * 2.237f), W - M, H - M - T * 1.6f, T * 1.6f, Paper, 2);
	}
	else
	{
		if (Run.Entering() > 0.f)
		{
			DrawRect(Shade, W * .5f - 80.f * U, H * .72f + T * 1.6f, 160.f * U, 6.f * U);
			DrawRect(Amber, W * .5f - 80.f * U, H * .72f + T * 1.6f, 160.f * U * FMath::Clamp(Run.Entering(), 0.f, 1.f), 6.f * U);
		}
		if (Run.NearCar()) Line(FString::Printf(TEXT("Hold %s to get into the car"), *Text(nrt::Prompt(nrt::EAct::Use, bPad))), W * .5f, H * .72f, T * 1.1f, Paper, 1);
		if (Run.Breath() < .999f)
		{
			DrawRect(Shade, W - M - 150.f * U, H - M - 6.f * U, 150.f * U, 6.f * U);
			DrawRect(Run.Winded() ? Amber : Paper, W - M - 150.f * U, H - M - 6.f * U, 150.f * U * FMath::Clamp(Run.Breath(), 0.f, 1.f), 6.f * U);
		}
		DrawRect(FLinearColor(.86f, .83f, .74f, .7f), W * .5f - 1.5f * U, H * .5f - 1.5f * U, 3.f * U, 3.f * U);
	}
}

// ---------------------------------------------------------------- the game

ANRTrialGameMode::ANRTrialGameMode()
{
	DefaultPawnClass = ANRTrialPawn::StaticClass();
	PlayerControllerClass = ANRTrialController::StaticClass();
	HUDClass = ANRTrialHud::StaticClass();
}
