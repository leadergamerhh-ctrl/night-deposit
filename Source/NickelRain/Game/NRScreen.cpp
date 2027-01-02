#include "Game/NRScreen.h"
#include "Game/NRScreenOpening.h"
#include "Game/NRGame.h"
#include "Game/NRSound.h"
#include "Game/NRTown.h"
#include "Trial/NRTrialMath.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Layout/Clipping.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/RenderingCommon.h"
#include "Rendering/SlateRenderTransform.h"
#include "Scalability.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Slate/WidgetRenderer.h"
#include "Widgets/SLeafWidget.h"
#include <iterator>
#include <type_traits>

DEFINE_LOG_CATEGORY_STATIC(LogNRScreen, Log, All);

/** Unreal keeps colours of corners as they look on the screen. If the signs come out much too bright or too dark while the letters are right, this version does it the other way round: type nr.ScreenLinear 1. */
static TAutoConsoleVariable<int32> CVarScreenLinear(TEXT("nr.ScreenLinear"), 0, TEXT("0: colours of shapes as they look on the screen, 1: linear"));

/** What the painter needs, and nothing that Unreal's garbage collector has to know. */
struct FNRScreenInside
{
	nrs::Whole All;
	FIntPoint Dots = FIntPoint(1280, 720);
	TSharedPtr<FStandaloneCompositeFont> Fonts[int32(nrs::EFont::Count)];
	FSlateBrush White, Images[int32(nrs::EImage::Count)];
	bool bImages[int32(nrs::EImage::Count)] = {};
	Scalability::FQualityLevels Before;
	bool bBefore = false;
	float LampsBefore = 1.f;

	/** Size in dots of the screen. Slate counts in points, 96 dots for 72 of them. */
	FSlateFontInfo Font(nrs::EFont F, int32 Size) const { return FSlateFontInfo(Fonts[int32(F)], float(Size) * .75f); }
	static FColor Corner(const nrs::Colour& C, bool bLinear)
	{
		const auto B = [](float V) { return uint8(FMath::Clamp(FMath::RoundToInt(V * 255.f), 0, 255)); };
		const FColor Q(B(C.R), B(C.G), B(C.B), B(C.A));
		return bLinear ? FLinearColor::FromSRGBColor(Q).ToFColor(false) : Q;
	}
	static FLinearColor Tint(const nrs::Colour& C)
	{
		FLinearColor Q = FLinearColor::FromSRGBColor(Corner(C, false));
		Q.A = FMath::Clamp(C.A, 0.f, 1.f);
		return Q;
	}
};

/** A sheet of glass over the whole window. It paints the list and lets every click through. */
class SNRSheet : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SNRSheet) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, TSharedPtr<FNRScreenInside> InWhat)
	{
		What = InWhat;
		SetCanTick(false);
		ForceVolatile(true); // another picture every time
		SetVisibility(EVisibility::HitTestInvisible);
	}
	virtual FVector2D ComputeDesiredSize(float Scale) const override { return FVector2D(1280.0, 720.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Room, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;

private:
	TSharedPtr<FNRScreenInside> What;
};

int32 SNRSheet::OnPaint(const FPaintArgs& Args, const FGeometry& Room, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	if (!What || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer()) return Layer;
	const nrs::Sheet& P = What->All.P;
	const FVector2f Size = FVector2f(Room.GetLocalSize());
	if (P.List.empty() || What->Dots.X < 8 || Size.X < 8.f) return Layer;
	const float U = Size.X / float(What->Dots.X); // the sheet is measured in dots of the screen
	const bool bLinear = CVarScreenLinear.GetValueOnAnyThread() != 0;
	const FSlateRenderTransform& Place = Room.GetAccumulatedRenderTransform();
	const TSharedRef<FSlateFontMeasure> Rule = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FSlateResourceHandle Plain = FSlateApplication::Get().GetRenderer()->GetResourceHandle(What->White);
	using Matrix = std::decay_t<decltype(Place.GetMatrix())>;
	bool bWords = false;
	int Cut = -1;
	for (const nrs::Draw& D : P.List)
	{
		if (D.Cut != Cut) // a list that is rolled ends at its frame
		{
			if (Cut >= 0) Out.PopClip();
			Cut = D.Cut;
			if (Cut >= 0)
			{
				const nrs::Box& B = P.Cuts[size_t(Cut)];
				Out.PushClip(FSlateClippingZone(Room.ToPaintGeometry(FVector2f(B.W, B.H), FSlateLayoutTransform(U, FVector2f(B.X, B.Y) * U))));
			}
		}
		const nrs::Turn R = D.Turned >= 0 ? P.Turns[size_t(D.Turned)] : nrs::Turn();
		const float Co = FMath::Cos(R.Angle) * R.Scale, Si = FMath::Sin(R.Angle) * R.Scale;
		const auto To = [&R, Co, Si](float X, float Y) { X -= R.X; Y -= R.Y; return FVector2f(R.X + X * Co - Y * Si + R.MoveX, R.Y + X * Si + Y * Co + R.MoveY); };
		const auto Box = [&](float X, float Y, float W, float H)
		{
			const FVector2f At = To(X, Y);
			if (D.Turned < 0) return Room.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(U, At * U));
			return Room.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(U, At * U), FSlateRenderTransform(Matrix(Co, Si, -Si, Co)), FVector2f(0.f, 0.f));
		};
		// what lies in the same layer is painted in any order. So only words that follow each other share one
		if (D.What != nrs::EDraw::Word || !bWords) ++Layer;
		bWords = D.What == nrs::EDraw::Word;
		if (D.What == nrs::EDraw::Shape)
		{
			// only the corners this shape uses, each once
			uint32 Low = MAX_uint32, High = 0;
			for (size_t I = D.First; I < D.First + D.Count; ++I) { Low = FMath::Min(Low, P.Index[I]); High = FMath::Max(High, P.Index[I]); }
			if (!D.Count || !Plain.IsValid()) continue;
			TArray<FSlateVertex> Corners;
			TArray<SlateIndex> Index;
			Corners.Reserve(int32(High - Low + 1));
			Index.Reserve(int32(D.Count));
			for (uint32 I = Low; I <= High; ++I)
			{
				const nrs::Corner& C = P.Corners[I];
				Corners.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Place, To(C.X, C.Y) * U, FVector2f(.5f, .5f), FNRScreenInside::Corner(C.C, bLinear)));
			}
			for (size_t I = D.First; I < D.First + D.Count; ++I) Index.Add(SlateIndex(P.Index[I] - Low));
			FSlateDrawElement::MakeCustomVerts(Out, uint32(Layer), Plain, Corners, Index, nullptr, 0, 0);
		}
		else if (D.What == nrs::EDraw::Word)
		{
			const FSlateFontInfo Font = What->Font(D.Font, D.Size);
			const float Up = float(Rule->GetMaxCharacterHeight(Font)) + float(Rule->GetBaseline(Font)); // from the top of the line to where the letters stand
			FSlateDrawElement::MakeText(Out, uint32(Layer), Box(D.X, D.Y - Up, 4096.f, float(D.Size) * 2.f), FString(UTF8_TO_TCHAR(D.Text.c_str())), Font, ESlateDrawEffect::None, FNRScreenInside::Tint(D.C));
		}
		else if (What->bImages[int32(D.Image)])
			FSlateDrawElement::MakeBox(Out, uint32(Layer), Box(D.Where.X, D.Where.Y, D.Where.W, D.Where.H), &What->Images[int32(D.Image)], ESlateDrawEffect::IgnoreTextureAlpha, FLinearColor(1.f, 1.f, 1.f, D.C.A));
	}
	if (Cut >= 0) Out.PopClip();
	return Layer;
}

// ---------------------------------------------------------------- begin and end

namespace
{
	const TCHAR* const ScreenFolder = TEXT("/Game/NickelRain/Screen");
	FString AssetPath(const TCHAR* Name) { return FString::Printf(TEXT("%s/%s.%s"), ScreenFolder, Name, Name); }
}

TArray<FString> ANRScreen::Wanted()
{
	return {AssetPath(TEXT("M_Opening")), AssetPath(TEXT("M_Mood")), AssetPath(TEXT("M_Print")), AssetPath(TEXT("M_Pinned"))};
}

FString ANRScreen::FontFile(int32 Font)
{
	return FPaths::ProjectContentDir() / TEXT("Slate/Fonts") / (FString(UTF8_TO_TCHAR(nrs::FontFiles[Font])) + TEXT(".ttf"));
}

ANRScreen::ANRScreen()
{
	PrimaryActorTick.bCanEverTick = false; // ANRPlayController calls Show
}

UMaterialInstanceDynamic* ANRScreen::Dress(const TCHAR* Name)
{
	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *AssetPath(Name));
	if (!M)
	{
		UE_LOG(LogNRScreen, Warning, TEXT("NR_GAME material missing: Screen/%s"), Name);
		return nullptr;
	}
	return UMaterialInstanceDynamic::Create(M, this);
}

UTextureRenderTarget2D* ANRScreen::Plate(int32 X, int32 Y)
{
	UTextureRenderTarget2D* T = NewObject<UTextureRenderTarget2D>(this);
	T->RenderTargetFormat = RTF_RGBA8_SRGB;
	T->TargetGamma = 1.f; // the texture itself turns light into picture values
	T->ClearColor = FLinearColor::Black;
	T->InitAutoFormat(uint32(X), uint32(Y));
	T->UpdateResourceImmediate(true);
	return T;
}

void ANRScreen::Begin(const FNRParts& All)
{
	FNRPart::Begin(All);
	In = MakeShared<FNRScreenInside>();
	In->Before = Scalability::GetQualityLevels();
	In->bBefore = true;
	if (const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LightMaxDrawDistanceScale"))) In->LampsBefore = V->GetFloat();
	// Unreal writes a yellow line across the picture when many shadows are drawn at once, mostly while driving. It only speaks of speed and stays in the log
	if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.AllowScreenOverflowMessages"))) V->Set(0, ECVF_SetByGameSetting);
	for (int32 I = 0; I < int32(nrs::EFont::Count); ++I)
	{
		if (!FPaths::FileExists(FontFile(I))) UE_LOG(LogNRScreen, Warning, TEXT("NR_GAME letters missing: %s"), *FontFile(I));
		In->Fonts[I] = MakeShared<FStandaloneCompositeFont>();
		In->Fonts[I]->DefaultTypeface.AppendFont(TEXT("Regular"), FontFile(I), EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}
	White = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	In->White.DrawAs = ESlateBrushDrawType::Image;
	In->White.ImageSize = FVector2f(4.f, 4.f);
	if (White) In->White.SetResourceObject(ToRawPtr(White));
	else UE_LOG(LogNRScreen, Warning, TEXT("NR_GAME texture missing: the white square of the engine"));

	const auto Give = [this](nrs::EImage K, UObject* What, float X, float Y)
	{
		FSlateBrush& B = In->Images[int32(K)];
		B.DrawAs = ESlateBrushDrawType::Image;
		B.ImageSize = FVector2f(X, Y);
		B.SetResourceObject(What);
		In->bImages[int32(K)] = What != nullptr;
	};
	Film = Dress(TEXT("M_Opening"));
	Mood = Dress(TEXT("M_Mood"));
	ShopPrint = Dress(TEXT("M_Print"));
	NewsPrint = Dress(TEXT("M_Print"));
	ShopShot = Plate(720, 378);
	NewsShot = Plate(560, 360);
	PhotoShot = Plate(256, 192);
	PhotoPrint = Dress(TEXT("M_Print"));
	if (PhotoPrint)
	{
		PhotoPrint->SetTextureParameterValue(TEXT("Shot"), ToRawPtr(PhotoShot));
		PhotoPrint->SetScalarParameterValue(TEXT("Grey"), 1.f);
	}
	Give(nrs::EImage::Photo, PhotoPrint ? static_cast<UObject*>(ToRawPtr(PhotoPrint)) : static_cast<UObject*>(ToRawPtr(PhotoShot)), 256.f, 192.f);
	if (ShopPrint) ShopPrint->SetTextureParameterValue(TEXT("Shot"), ToRawPtr(ShopShot));
	if (NewsPrint)
	{
		NewsPrint->SetTextureParameterValue(TEXT("Shot"), ToRawPtr(NewsShot));
		NewsPrint->SetScalarParameterValue(TEXT("Grey"), 1.f); // printed with one ink
	}
	Give(nrs::EImage::Opening, ToRawPtr(Film), 1920.f, 1080.f);
	Give(nrs::EImage::Shop, ShopPrint ? static_cast<UObject*>(ToRawPtr(ShopPrint)) : static_cast<UObject*>(ToRawPtr(ShopShot)), 720.f, 378.f);
	Give(nrs::EImage::News, NewsPrint ? static_cast<UObject*>(ToRawPtr(NewsPrint)) : static_cast<UObject*>(ToRawPtr(NewsShot)), 560.f, 360.f);

	Lens = NewObject<USceneCaptureComponent2D>(this);
	Lens->bCaptureEveryFrame = false;
	Lens->bCaptureOnMovement = false;
	Lens->bAlwaysPersistRenderingState = true;
	Lens->CaptureSource = SCS_FinalColorLDR;
	Lens->RegisterComponent();
	BeginFilm();

	nrs::Whole& W = In->All;
	W.Open.bFilm = Film != nullptr;
	W.Hud.bAlone = !Parts->Sound;
	W.Hud.Secret = [this](int I) { const nr::Drive* D = Parts->Game->World.Streets(); return std::string(D && I >= 0 && I < int(std::size(D->Secrets)) ? D->Secrets[I].Name + std::string("|") + D->Secrets[I].Text : ""); };
	W.Menu.Leave = [this] { if (Parts->Player) Parts->Player->Quit(); };
	const TWeakPtr<FNRScreenInside> Weak = In;
	W.P.Measure = [Weak](nrs::EFont F, int Size, const std::string& Text)
	{
		const TSharedPtr<FNRScreenInside> I = Weak.Pin();
		if (!I || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer()) return float(Text.size()) * float(Size) * .4f;
		return float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(FString(UTF8_TO_TCHAR(Text.c_str())), I->Font(F, Size)).X);
	};
	HangBoard();
	if (UGameViewportClient* V = GetWorld()->GetGameViewport())
	{
		Sheet = SNew(SNRSheet, In);
		V->AddViewportWidgetContent(Sheet.ToSharedRef(), 10);
	}
}

void ANRScreen::End()
{
	if (Sheet && GetWorld() && GetWorld()->GetGameViewport()) GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Sheet.ToSharedRef());
	Sheet.Reset();
	if (!In || !In->bBefore) return;
	Scalability::SetQualityLevels(In->Before); // the editor keeps its own
	if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DynamicRes.OperationMode"))) V->Set(0, ECVF_SetByGameSetting);
	if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LightMaxDrawDistanceScale"))) V->Set(In->LampsBefore, ECVF_SetByGameSetting);
}

/** Looks for the frame in the garage (Content/Python/nr_plan.py) and hangs a plane before its cork. Without the frame there is nothing to do. */
void ANRScreen::HangBoard()
{
	AActor* Frame = nullptr;
	for (TActorIterator<AActor> I(GetWorld()); I && !Frame; ++I) if (I->ActorHasTag(TEXT("NRPinBoard"))) Frame = *I;
	UStaticMesh* const Plane = Frame ? LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")) : nullptr;
	UMaterialInstanceDynamic* const Look = Plane ? Dress(TEXT("M_Pinned")) : nullptr;
	if (!Look) return;
	BoardShot = Plate(960, 600);
	Look->SetTextureParameterValue(TEXT("Shot"), ToRawPtr(BoardShot));
	BoardFace = NewObject<UStaticMeshComponent>(Frame); // not of this screen: Unreal shows nothing that belongs to it
	BoardFace->SetStaticMesh(Plane);
	BoardFace->SetMaterial(0, Look);
	BoardFace->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoardFace->SetCastShadow(false);
	BoardFace->RegisterComponent();
	// he reads it from the front, and the front of the frame looks to its own -y: right for him, down, and towards him
	const FVector Front = Frame->GetActorRotation().RotateVector(FVector(0., 1., 0.)), Down(0., 0., -1.), Right = FVector::CrossProduct(Down, Front);
	BoardFace->SetWorldTransform(FTransform(FMatrix(Right, Down, Front, FVector::ZeroVector).ToQuat(), Frame->GetActorLocation(), FVector(1.6, 1., 1.)));
	BoardIn = MakeShared<FNRScreenInside>();
	for (int32 K = 0; K < int32(nrs::EFont::Count); ++K) BoardIn->Fonts[K] = In->Fonts[K];
	BoardIn->White = In->White;
	BoardIn->Dots = FIntPoint(960, 600);
	BoardIn->All.P.Measure = In->All.P.Measure;
	BoardSheet = SNew(SNRSheet, BoardIn);
}

void ANRScreen::NewJob(const nrg::Moment& M)
{
	if (!In) return;
	In->All.NewJob(M);
	In->All.Menu.bNewsPicture = false;
}

// ---------------------------------------------------------------- pictures, moods, quality

void ANRScreen::Shoot(UTextureRenderTarget2D* On, const nrg::Moment& M, bool bShop, float Brighter)
{
	if (!Lens || !On || !Parts->Eye) return;
	const nrt::Sight E = bShop ? nrg::Rig::PhotoEye() : M.View.Eye;
	Lens->TextureTarget = On;
	Lens->SetWorldLocationAndRotation(NRPlace::At(E.X, E.Y, E.Z), NRPlace::Turned(E.Pitch, E.Yaw, 0.f));
	Lens->FOVAngle = float(nrt::Across(E.Up, double(On->SizeX) / double(On->SizeY)));
	if (Parts->Eye->Camera) Lens->PostProcessSettings = Parts->Eye->Camera->PostProcessSettings;
	Lens->PostProcessSettings.WeightedBlendables.Array.Reset(); // what he feels is not in the photo
	Lens->PostProcessSettings.bOverride_AutoExposureBias = true;
	Lens->PostProcessSettings.AutoExposureBias = (Parts->Town ? Parts->Town->Stops() : 0.f) + (bShop ? 1.3f * FMath::Clamp(1.f - M.Game.Day.Sun * 2.f, 0.f, 1.f) : .5f) + Brighter; // paper swallows light, and the lamps alone do not fill the street
	Lens->PostProcessBlendWeight = 1.f;
	USkyLightComponent* const Sky = Parts->Town ? Parts->Town->SkyLamp() : nullptr; // nothing keeps the light of the sky from a wet road in a photo, and it looked like snow
	const float Full = Sky ? Sky->Intensity : 0.f;
	if (Sky) Sky->SetIntensity(Full * FMath::Lerp(.85f, .30f, FMath::Clamp(M.Game.Day.Sun * 4.f, 0.f, 1.f)));
	Lens->CaptureScene();
	if (Sky) Sky->SetIntensity(Full);
}

void ANRScreen::Feel()
{
	const nrs::Moods& F = In->All.Mood;
	if (!Mood || !Parts->Eye || !Parts->Eye->Camera) return;
	FPostProcessSettings& S = Parts->Eye->Camera->PostProcessSettings;
	if (MoodAt < 0)
	{
		MoodAt = S.WeightedBlendables.Array.Num();
		S.AddBlendable(ToRawPtr(Mood), 0.f);
	}
	if (!S.WeightedBlendables.Array.IsValidIndex(MoodAt)) return;
	S.WeightedBlendables.Array[MoodAt].Weight = F.Any() ? 1.f : 0.f; // at 0 it costs nothing
	if (!F.Any()) return;
	const auto Set = [this](const TCHAR* Name, float V) { Mood->SetScalarParameterValue(Name, V); };
	Set(TEXT("Hurt"), F.Hurt);
	Set(TEXT("Noir"), F.Noir);
	Set(TEXT("Focus"), F.Focus);
	Set(TEXT("Mask"), F.Mask);
	Set(TEXT("Wet"), F.Wet);
	Set(TEXT("Rush"), F.Rush);
	Set(TEXT("Shape"), float(In->Dots.X) / float(FMath::Max(In->Dots.Y, 1)));
}

void ANRScreen::Choose(int32 To)
{
	Quality = To;
	// Low and medium: the simple light the owner chose on the PC. High: everything, with full lighting. Unreal's own screen percentage takes the place of the changing picture size of the browser
	constexpr int32 Level[3] = {0, 1, 3};
	constexpr float Percent[3] = {67.f, 85.f, 100.f};
	To = FMath::Clamp(To, 0, 2);
	Scalability::FQualityLevels L = Scalability::GetQualityLevels();
	L.SetFromSingleQualityLevel(Level[To]);
	L.ResolutionQuality = Percent[To];
	if (To < 2) // what the owner saw on the PC had simple light, but sharp surfaces and nothing that vanishes early
	{
		L.TextureQuality = To + 1;
		L.ViewDistanceQuality = To == 0 ? 1 : 3;
		L.ShadingQuality = To + 1;
	}
	Scalability::SetQualityLevels(L);
	// plainer shadows also halve the distance at which Unreal still shows a lamp, and at the lowest level nearly take it away. The town has planned that distance itself
	if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.LightMaxDrawDistanceScale"))) V->Set(To == 0 ? .6f : To == 1 ? .8f : 1.f, ECVF_SetByGameSetting);
	// 30 pictures a second come first: while one takes longer, Unreal draws it with fewer dots and puts it together from the ones before. Words and signs of the screen keep theirs
	const auto Dots = [](const TCHAR* Name, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) C->Set(V, ECVF_SetByGameSetting); };
	constexpr float Fewest[3] = {50.f, 60.f, 70.f};
	Dots(TEXT("r.DynamicRes.MinScreenPercentage"), Fewest[To]);
	Dots(TEXT("r.DynamicRes.MaxScreenPercentage"), Percent[To]);
	Dots(TEXT("r.DynamicRes.FrameTimeBudget"), 32.f);
	Dots(TEXT("r.DynamicRes.OperationMode"), 2.f);
	UE_LOG(LogNRScreen, Display, TEXT("NR_GAME quality %d: level %d, %.0f percent of the dots"), To, Level[To], Percent[To]);
}

// ---------------------------------------------------------------- one picture

#if !UE_BUILD_SHIPPING
// For testers. nr.At 21 -45: stand there. nr.Nook 3: stand before hiding place 3 and look at it, nr.Nook 3 1: stand in it and look out. nr.Spot 21 -45: the same for any place. nr.Wanted: the police have seen him ram a car
static FString GoTo;
static FAutoConsoleCommand GoAt(TEXT("nr.At"), TEXT("x y: stand there"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("at ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoNook(TEXT("nr.Nook"), TEXT("number [1: inside]"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("nook ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoSpot(TEXT("nr.Spot"), TEXT("x y [1: inside]"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("spot ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoPlan(TEXT("nr.Plan"), TEXT("task x y left staff left warned bar done: the small step on the screen, nothing in the rules. Without numbers: off"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("plan ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoSleep(TEXT("nr.Sleep"), TEXT("[1: until evening] as in the bed of the hideout"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("sleep ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoWanted(TEXT("nr.Wanted"), TEXT("[seconds] [metres] the hunt begins, or is already that old; with metres: one squad car stands so far before him, and no others come"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("wanted ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoOfficer(TEXT("nr.Officer"), TEXT("[metres] stand that far from the nearest officer and look at him"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("officer ") + FString::Join(A, TEXT(" ")); }));
static int32 bTellHunt = 0; // nr.Hunt 1: twice a second the log says how the hunt stands and where the police are
static FAutoConsoleVariableRef TellHuntVar(TEXT("nr.Hunt"), bTellHunt, TEXT("1: write down how the hunt stands"));
static FAutoConsoleCommand GoWave(TEXT("nr.Wave"), TEXT("number: this wave is called out now"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("wave ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoPush(TEXT("nr.Push"), TEXT("[1: without the page] enough bags are in the car and it rolls in: the last push"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("push ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoPost(TEXT("nr.Post"), TEXT("number: the marksman goes to this place"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("post ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoFind(TEXT("nr.Find"), TEXT("number 0 to 4: this secret of the town is found now; the second one rings instead"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("find ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoTruck(TEXT("nr.Truck"), TEXT("the car he sits in becomes a truck"), FConsoleCommandDelegate::CreateLambda([] { GoTo = TEXT("truck"); }));
static FAutoConsoleCommand GoRoof(TEXT("nr.Roof"), TEXT("the two nearest officers climb to the skylight now"), FConsoleCommandDelegate::CreateLambda([] { GoTo = TEXT("roof"); }));
static bool bUnhurt = false, bFrail = false; // nr.Safe: he and his crew keep their health, to look at something in peace. nr.Frail: every hit fells one of them, to see a job lost
static FAutoConsoleCommand GoSafe(TEXT("nr.Safe"), TEXT("on or off: nobody of the crew is hurt"), FConsoleCommandDelegate::CreateLambda([] { bUnhurt = !bUnhurt; bFrail = false; }));
static FAutoConsoleCommand GoFrail(TEXT("nr.Frail"), TEXT("on or off: every hit fells one of the crew"), FConsoleCommandDelegate::CreateLambda([] { bFrail = !bFrail; bUnhurt = false; }));
static float TryText = 0.f; // nr.Text 1.6: the size of the words on the screen for this run, 0 as the options say
static FAutoConsoleCommand GoText(TEXT("nr.Text"), TEXT("size of the words, 0.8 to 1.6"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { TryText = A.Num() ? FCString::Atof(*A[0]) : 0.f; }));
static FString PressIt; // nr.Press options: as if this line or button of the menu had been clicked (options, tab.Play, main, again ...), nr.Press pause: the pause
static TArray<TArray<FString>> Says;
static FAutoConsoleCommand GoDesk(TEXT("nr.Desk"), TEXT("1 to 14 [who]: a page of the rules, as nrg::EDesk; pick: presses its row. guns, tools, bench, or shut: a page with goods to look at; then: row number, page 1 or -1, work slot kind: the move of the bench"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("desk ") + FString::Join(A, TEXT(" ")); }));
static nr::Notebook TryBook; // nr.Board: what he would know, by the rules themselves
static FAutoConsoleCommand GoBoard(TEXT("nr.Board"), TEXT("bits of the facts he knows, 0 to 4095, [card he looks at] [-1: only on the board in the garage]; without a number the page is put away"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("board ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoOwn(TEXT("nr.Own"), TEXT("name value who, such as RankUp 3, MoneyIn 55, GoalDone 2 2, ShopFound 0 4: says what the rules will say"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { Says.Add(A); }));
static FAutoConsoleCommand GoPurse(TEXT("nr.Purse"), TEXT("carried dirty clean name home business: numbers in place of those of the rules; without numbers the rules again"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("purse ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoBare(TEXT("nr.Bare"), TEXT("1: no signs and words over the picture, for photographs"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("bare ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoPlaces(TEXT("nr.Places"), TEXT("1: the word of every place of the garage"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("places ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoArm(TEXT("nr.Arm"), TEXT("number 0 to 7: the rules give him this gun, loaded, until the next night"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { GoTo = TEXT("arm ") + FString::Join(A, TEXT(" ")); }));
static FAutoConsoleCommand GoPress(TEXT("nr.Press"), TEXT("name of a button of the menu, or pause"), FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A) { PressIt = FString::Join(A, TEXT(" ")); }));
#endif

void ANRScreen::Show(const nrg::Moment& M)
{
	if (!In || !Parts->Player) return;
	nrg::Flow& G = *Parts->Game;
	ANRPlayController* const PC = Parts->Player;
	nrs::Whole& W = In->All;
	if (G.Opt.Quality != Quality) Choose(G.Opt.Quality);
	if (G.World.Ready()) // he steps into a hiding place: his eyes go to the way out, else he would stare at the wall
	{
		static bool bWasHid = false; static float Turning = 0.f; static float Out = 0.f; const nr::HuntShow& H = G.World.Latest().Drive.Hunt; const bool bHid = H.Hide >= float(int32(nr::EHide::In));
		if (bHid && !bWasHid)
			for (const nr::Nook& Q : nr::Nooks)
				if (std::hypot(Q.X - H.HideX, Q.Y - H.HideY) < .3f) { Out = FMath::Atan2(-Q.OutX, Q.OutY); Turning = Q.bPiece ? .01f : .45f; } // the piece cuts the picture anyway, behind crates he turns
		bWasHid = bHid;
		if (Turning > 0.f && bHid)
		{
			const float K = FMath::Clamp(M.Dt / Turning, 0.f, 1.f), Off = FMath::FindDeltaAngleRadians(G.View.Yaw, Out);
			G.View.Face(G.View.Yaw + Off * K, G.View.Pitch * (1.f - K)); Turning -= M.Dt;
		}
	}
	{ // the page of a counter stands at the right: he turns his head a little, so that the man behind it stays in sight
		static float Turned = 0.f; const float Aim = W.Desk.bOn && G.Desk.Kind != nrg::EDesk::Bench ? -.40f : 0.f, Step = FMath::Clamp(Aim - Turned, -2.2f * M.Dt, 2.2f * M.Dt);
		if (Step != 0.f) { Turned += Step; G.View.Face(G.View.Yaw + Step, G.View.Pitch); }
	}
#if !UE_BUILD_SHIPPING
	int32 Lost = -1; // -nrnews=2 with -nrstart=board: the paper after a loud night with so many bags lost, only to look at. Nothing of it is saved
	if (static bool bAsked = false; !bAsked && FParse::Value(FCommandLine::Get(), TEXT("nrnews="), Lost))
	{
		nrg::News& P = G.Paper; P = nrg::News(); P.Night = 7; P.bPaid = true; P.Seen = 0x21;
		P.R.Stage = nr::EJobStage::Paid; P.R.bLoud = true; P.R.Bags = 6 - Lost; P.R.Lost = Lost; P.R.Gross = 9200; P.R.Share = 1840; P.R.Seconds = 612.f; P.R.Shots = 143; P.R.Hits = 81; P.R.Heads = 17; P.R.CopsDown = 24; P.R.Waves = 3; P.R.Downs = 1;
		G.Screen = nrg::EScreen::News;
		bAsked = true;
	}
	if (!PressIt.IsEmpty())
	{
		const std::string Id = TCHAR_TO_UTF8(*PressIt);
		PressIt.Reset();
		if (Id == "pause") G.Pause(!G.bPaused);
		else
		{
			std::function<void()> Take;
			for (const auto& I : W.Menu.Items()) if (I.Id == Id && !I.bOff) Take = I.Take;
			UE_LOG(LogNRScreen, Display, TEXT("NR_PRESS %s %s"), UTF8_TO_TCHAR(Id.c_str()), Take ? TEXT("done") : TEXT("is not there"));
			if (Take) Take();
		}
	}
	static bool bLentWork = false;
	if (bLentWork && G.Desk.Kind == nrg::EDesk::Bench)
	{
		nrg::BenchShow& B = G.Desk.Bench;
		const float Was = B.T;
		B.T += M.WorldDt;
		if (Was < 2.42f && B.T >= 2.42f) G.World.Own(nrg::EOwn::Fitted, B.Gun, float(B.Slot * 10 + B.Kind));
		if (B.T >= 2.9f) { B.T = -1.f; B.Slot = -1; bLentWork = false; }
	}
	for (const TArray<FString>& A : Says)
	{
		static const TCHAR* Names[] = {TEXT("MoneyIn"), TEXT("MoneyLost"), TEXT("Cleaned"), TEXT("TinTaken"), TEXT("Costs"), TEXT("Bought"), TEXT("TooDear"), TEXT("Locked"), TEXT("PartOff"), TEXT("Fitted"), TEXT("RankUp"), TEXT("HalfRank"), TEXT("GoalDone"), TEXT("BondUp"), TEXT("BondLow"), TEXT("HomeGrows"), TEXT("GunGone"), TEXT("GunBack"), TEXT("ShopFound"), TEXT("Gift"), TEXT("DeskOpen"), TEXT("DeskShut"), TEXT("RangeHit")};
		static_assert(UE_ARRAY_COUNT(Names) == int32(nrg::EOwn::Count) - int32(nrg::EOwn::MoneyIn));
		for (int32 K = 0; K < int32(UE_ARRAY_COUNT(Names)); ++K) if (A.Num() && A[0].Equals(Names[K], ESearchCase::IgnoreCase)) G.World.Own(nrg::EOwn(int32(nrg::EOwn::MoneyIn) + K), A.IsValidIndex(2) ? FCString::Atoi(*A[2]) : 0, A.IsValidIndex(1) ? FCString::Atof(*A[1]) : 0.f);
	}
	Says.Reset();
	if (!GoTo.IsEmpty() && G.World.Ready() && G.World.Streets()) // the commands of the testers, below
	{
		TArray<FString> L; GoTo.ParseIntoArrayWS(L); GoTo.Reset();
		const auto N = [&L](int32 I) { return L.IsValidIndex(I) ? FCString::Atof(*L[I]) : 0.f; };
		const nr::Drive& D = *G.World.Streets();
		nr::Pt At{N(1), N(2)}, To = At + nr::Pt{0.f, 5.f};
		const bool bNook = L[0] == TEXT("nook");
		if (L[0] == TEXT("bare")) { W.Hud.bBare = N(1) > 0.f; return; }
		if (L[0] == TEXT("board"))
		{
			nrs::BoardShow& B = W.Board;
			if (L.Num() < 2) { B.bOn = false; return; }
			TryBook = nr::Notebook();
			for (int32 K = 0; K < nr::FactCount; ++K) if (int32(N(1)) >> K & 1) { TryBook.Learn(nr::ESpied(K), 10); if (nr::ESpied(K) == nr::ESpied::Cash) TryBook.CashNight = 10; }
			TryBook.Hang(10);
			B = nrs::BoardShow::Of(TryBook, 10);
			B.Pick = L.IsValidIndex(2) ? int32(N(2)) : -1;
			if (L.IsValidIndex(3)) B.bOn = false;
			UE_LOG(LogNRScreen, Display, TEXT("NR_BOARD knows %d, hung %d, pins %d"), B.Known, B.Hung, B.Pins());
			return;
		}
		if (L[0] == TEXT("places")) { W.Hud.bTryPlaces = N(1) > 0.f; return; }
		if (L[0] == TEXT("purse"))
		{
			nrg::PurseShow& Q = W.Book.Try; Q = {}; W.Book.bTry = L.Num() > 1; NRLentPurse = nrs::Cinema::Lent = W.Book.bTry ? &Q : nullptr; Q.Carried = N(1); Q.Dirty = N(2); Q.Clean = N(3); Q.Name = N(4); Q.Home = FMath::Max(1.f, N(5)); Q.Business = N(6);
			const int32 R = nr::RankOf(int32(Q.Name)); Q.Rank = float(R); Q.RankFrom = float(nr::RankFrom[R - 1]); Q.RankTo = float(R < nr::RankCount ? nr::RankFrom[R] : nr::RankFrom[R - 1]);
			Q.Bond[0] = 34.f; Q.Bond[1] = 12.f; Q.Bond[2] = -8.f; Q.Goal[0] = 2.f; Q.Goal[1] = 4.f; Q.Goal[2] = 9.f; Q.GoalDone[0] = 2.f; Q.GoalDone[2] = 1.f;
			return;
		}
		if (L[0] == TEXT("arm"))
		{
			if (nr::Job* J = G.World.Rules()) { nr::Hero& H = J->Me; H.Gun[H.Slot] = nr::GunFrom(int32(N(1))); H.Mag[H.Slot] = nr::Def(H.Gun[H.Slot]).Magazine; H.Reserve[H.Slot] = nr::Def(H.Gun[H.Slot]).Reserve; const int32 Is = H.Slot; H.Slot = 1 - Is; J->SwitchGun(Is); }
			return;
		}
		if (L[0] == TEXT("desk"))
		{
			const FString Word = L.IsValidIndex(1) ? L[1] : TEXT("guns");
			if (Word.IsNumeric()) G.DeskOpen(nrg::EDesk(FMath::Clamp(int32(N(1)), 0, int32(nrg::EDesk::Count) - 1)), int32(N(2))); // the real page of the rules
			else if (Word == TEXT("shut")) G.DeskShut();
			else if (Word == TEXT("row")) G.DeskPoint(int32(N(2)));
			else if (Word == TEXT("work")) { G.Desk.Kind = nrg::EDesk::Bench; G.Desk.Bench = {5, FMath::Clamp(int32(N(2)), 0, nr::FitSlots - 1), FMath::Clamp(int32(N(3)), 0, 2), 0.f}; bLentWork = true; } // the move of the workbench, with the clock of the tester in place of the rules
			else if (Word == TEXT("pick")) G.DeskPick(int32(N(2)));
			else if (Word == TEXT("page")) G.DeskTurn(int32(N(2)));
			else if (Word == TEXT("safe") || Word == TEXT("lift")) { G.Desk = {}; G.Desk.Kind = Word == TEXT("safe") ? nrg::EDesk::Safe : nrg::EDesk::Lift; }
			else if (Word == TEXT("after") || Word == TEXT("range"))
			{
				G.Desk = {}; G.Desk.Kind = Word == TEXT("range") ? nrg::EDesk::Range : nrg::EDesk::After;
				if (Word == TEXT("range")) { nrg::Offer O; O.Name = "Courier, long barrel"; O.N = 4; O.Pairs[0] = {"Hits", 5.f, 7.f}; O.Pairs[1] = {"Shots", 8.f, 8.f}; O.Pairs[2] = {"Rounds a minute", 148.f, 162.f}; O.Pairs[3] = {"Spread, cm", 11.f, 6.5f, true}; G.Desk.Offers.push_back(O); }
				else for (const auto& [Name, Price] : {std::pair<const char*, int>{"Your quarter", 486}, {"Danger money", 120}, {"Honest repairs", 40}}) { nrg::Offer O; O.Name = Name; O.Right = "+$" + std::to_string(Price); O.Plus = "Only a test"; O.State = nrg::EOffer::Note; G.Desk.Name = "The take"; G.Desk.Line = "Count it again. Then count us."; G.Desk.Offers.push_back(O); }
			}
			else G.Desk = nrs::Lent(nrs::Sample(TCHAR_TO_UTF8(*Word)), Word == TEXT("tools") ? nrg::EDesk::Hardware : Word == TEXT("bench") ? nrg::EDesk::Bench : nrg::EDesk::GunSeller), G.Desk.Bench.Gun = 5;
			UE_LOG(LogNRScreen, Display, TEXT("NR_DESK %s, %d goods, page %d of %d"), *Word, int32(G.Desk.Offers.size()), G.Desk.Page + 1, G.Desk.Pages);
			return;
		}
		if (bNook || L[0] == TEXT("spot"))
		{
			const nr::Nook& Q = nr::NookOf(FMath::Clamp(int32(N(1)), 0, nr::NookCount)); const nr::Pt Is = bNook ? nr::Pt{Q.X, Q.Y} : nr::Pt{N(1), N(2)}; float Best = 0.f; At = Is;
			if (bNook && N(2) > 0.f) To = Is + nr::Pt{Q.OutX, Q.OutY} * 4.f; // in his place, looking out as the rules turn him
			else if (bNook) // in front of it and a little to its open end, as far back as the way is free
			{
				const nr::Pt Door{Q.DoorX(), Q.DoorY()}, Go{Q.OutX + Q.RightX() * .5f, Q.OutY + Q.RightY() * .5f}; while (Best < 3.f && D.Flat.At(Door + Go * (Best + .2f)) > .3f) Best += .2f;
				At = Door + Go * Best; To = {Q.LookX(), Q.LookY()};
			}
			else
			{
				for (int32 K = 0; K < 24; ++K) // the side from which most of the way is free
				{
					const float Way = float(K) * PI / 12.f; float Go = 0.f; while (Go < 5.5f && D.Flat.At(Is + nr::Pt{FMath::Cos(Way), FMath::Sin(Way)} * (Go + .25f)) > .3f) Go += .25f;
					if (Go > Best) { Best = Go; At = Is + nr::Pt{FMath::Cos(Way), FMath::Sin(Way)} * FMath::Max(Go - .3f, 0.f); }
				}
				To = Is; if (N(3) > 0.f) std::swap(At, To); // from inside, looking out
			}
			UE_LOG(LogNRScreen, Display, TEXT("NR_NOOK %d %s at %.1f %.1f, piece %d: wall %.2f m away, free %.1f m"), bNook ? int32(N(1)) : -1, bNook ? UTF8_TO_TCHAR(Q.Name) : TEXT("a new place"), Is.X, Is.Y, bNook && Q.bPiece ? 1 : 0, D.Flat.At(Is), Best);
		}
		if (L[0] == TEXT("sleep")) G.Sleep(N(1) > 0.f);
		else if (L[0] == TEXT("roof"))
		{
			if (nr::Job* J = G.World.Rules()) for (int32 K = 0; K < 2; ++K)
			{
				nr::Cop* Who = nullptr;
				for (nr::Cop& C : J->Cops) if (C.bUp && C.Health > 0.f && C.Kind == nr::EKind::Patrolman && C.Duty != nr::EDuty::Roof && (!Who || C.At.Dist(nr::jobmap::SkyOut) < Who->At.Dist(nr::jobmap::SkyOut))) Who = &C;
				if (!Who) break;
				Who->Duty = nr::EDuty::Roof; Who->Task = nr::ECop::Errand; Who->At = nr::jobmap::SkyOut; Who->Work = Who->Recover = 0.f; Who->Target = -1; Who->Path.clear();
				UE_LOG(LogNRScreen, Display, TEXT("NR_ROOF officer %d"), Who->Id);
			}
		}
		else if (L[0] == TEXT("plan"))
		{
			static nr::HeistShow Try; Try = nr::HeistShow(); W.Hud.TryPlan = L.Num() > 1 ? &Try : nullptr;
			Try.Task = N(1); Try.TaskX = N(2); Try.TaskY = N(3); Try.TaskLeft = N(4); Try.Staff = N(5); Try.StaffLeft = N(6); Try.Warned = N(7); Try.Bar = N(8); Try.BarDone = N(9);
		}
		else if (L[0] == TEXT("wave")) { if (nr::Job* J = G.World.Rules()) { if (!J->Loud()) J->GoLoud(1); J->Wave = FMath::Max(0, int32(N(1)) - 1); J->Phase = nr::EWave::Pause; J->PhaseLeft = .1f; } }
		else if (L[0] == TEXT("push")) { if (nr::Job* J = G.World.Rules()) { if (!J->Loud()) J->GoLoud(1); for (int32 K = J->BagsLoaded(); K < J->T.BagsNeeded; ++K) { nr::LootBag B; B.Id = 9000 + K; B.At = J->CarAt; B.bLoaded = true; J->Bags.push_back(B); } J->bPage = N(1) == 0.f; J->bCarInAlley = true; J->CarAt = nr::jobmap::CarAlley; J->Car = nr::ECarState::Coming; J->CarIn = nr::Job::CarRoll + 1.f; } }
		else if (L[0] == TEXT("find")) { nr::Drive& R = *G.World.Streets(); const int32 K = FMath::Clamp(int32(N(1)), 0, 4); if (K == 1) R.BoothRings = 16.f; else { R.Secrets[K].bFound = true; R.Say(nr::EDriveCue::SecretFound, K, R.Secrets[K].At); } }
		else if (L[0] == TEXT("post")) { if (nr::Job* J = G.World.Rules()) for (nr::Cop& C : J->Cops) if (C.Kind == nr::EKind::Marksman && nr::Job::Fights(C)) { const std::vector<nr::Spot>& P = J->W.Posts(); const int32 K = FMath::Clamp(int32(N(1)), 0, int32(P.size()) - 1); C.At = C.Last = P[size_t(K)].At; C.Z = P[size_t(K)].Z; C.Face = P[size_t(K)].Face; C.Spot = K; } }
		else if (L[0] == TEXT("officer"))
		{
			const nr::Walker* Who = nullptr;
			for (const nr::Walker& P : D.People) if (P.Kind == 1 && P.Want != nr::EWant::Down && (!Who || P.At.Dist(D.Spot()) < Who->At.Dist(D.Spot()))) Who = &P;
			if (Who)
			{
				const float Far = L.Num() > 1 ? N(1) : 8.f;
				nr::Pt Best = D.Spot(); float Free = L.Num() > 1 ? 0.f : 1e9f; // without a number he stays where he is and only turns
				for (int32 K = 0; K < 24 && L.Num() > 1; ++K) { const nr::Pt Way{FMath::Cos(K * PI / 12.f), FMath::Sin(K * PI / 12.f)}; float Go = .6f; while (Go < Far && D.Flat.At(Who->At + Way * Go) > .3f) Go += .2f; if (Go > Free) { Free = Go; Best = Who->At + Way * (Go - .3f); } }
				const float Yaw = FMath::Atan2(-(Who->At.X - Best.X), Who->At.Y - Best.Y); G.World.Place(Best.X, Best.Y, Yaw); G.View.Face(Yaw);
				UE_LOG(LogNRScreen, Display, TEXT("NR_OFFICER %d at %.1f %.1f, %.1f m, wound %.0f"), Who->Id, Who->At.X, Who->At.Y, Who->At.Dist(Best), Who->Wound);
			}
		}
		else if (L[0] == TEXT("truck")) { nr::Drive& X = const_cast<nr::Drive&>(D); if (X.Mine >= 0) X.Cars[size_t(X.Mine)].Model = nr::EAuto::Truck; } // to look out of its cab; the rules go on with it as with any other
		else if (L[0] == TEXT("wanted")) { nr::Drive& X = const_cast<nr::Drive&>(D); X.Crime(nr::ECrime::RamPolice, X.Spot()); X.Heat = FMath::Max(X.Heat, 2); X.Known = 1.f; X.Unseen = X.Cool = 0.f; X.bSeen = true; X.LastSeen = X.Spot(); if (L.Num() > 1) X.Trail.Length = N(1);
			if (L.Num() > 2) // only this one car, so that nobody on foot takes him before it is there
			{
				const nr::Pt Way = nr::Ahead(X.Mine >= 0 ? X.Cars[size_t(X.Mine)].Yaw : G.View.Yaw), Place = X.Spot() + Way * N(2);
				X.bDispatch = false;
				const int32 Made = X.AddCar(nr::EAuto::Squad, Place, nr::YawOf(Way * -1.f), nr::EDriver::Police);
				UE_LOG(LogNRScreen, Display, TEXT("NR_WANTED squad car %d at %.1f %.1f, %.0f m before him"), Made, Place.X, Place.Y, N(2));
			} } // also when nobody was near
		else { const float Yaw = FMath::Atan2(-(To.X - At.X), To.Y - At.Y); G.World.Place(At.X, At.Y, Yaw); G.View.Face(Yaw); }
	}
	if (static double TellAt = 0.; bTellHunt && G.World.Streets() && FPlatformTime::Seconds() > TellAt)
	{
		TellAt = FPlatformTime::Seconds() + .5;
		const nr::Drive& D = *G.World.Streets();
		const nr::Pt Me = D.Spot();
		int32 Feet = 0, Cars = 0;
		float FootBy = 999.f, CarBy = 999.f;
		for (const nr::Walker& P : D.People) if (P.Kind == 1) { ++Feet; FootBy = FMath::Min(FootBy, P.At.Dist(Me)); }
		for (const nr::Auto& C : D.Cars) if (C.By == nr::EDriver::Police) { ++Cars; CarBy = FMath::Min(CarBy, C.At.Dist(Me)); }
		UE_LOG(LogNRScreen, Display, TEXT("NR_HUNT stage %d clock %.1f age %.1f spent %d seen %d heat %d ring %.2f mask %d | on foot %d nearest %.1f | cars %d nearest %.1f | at %.1f %.1f"), int32(D.Trail.Stage), D.Trail.Length, D.Trail.Age, D.Trail.Spent() ? 1 : 0, D.bSeen ? 1 : 0, int32(D.Heat), D.Trail.Ring, D.Me.bMasked ? 1 : 0, Feet, FootBy, Cars, CarBy, Me.X, Me.Y);
	}
	W.P.TryT = TryText;
	if (nr::Job* J = bUnhurt ? G.World.Rules() : nullptr) { J->Me.Health = J->T.Health; for (auto& C : J->Crew) if (C.Health > 0.f) C.Health = FMath::Max(C.Health, 60.f); }
	if (nr::Job* J = bFrail ? G.World.Rules() : nullptr) { J->Me.Armour = 0.f; J->Me.Health = FMath::Min(J->Me.Health, 2.f); for (auto& C : J->Crew) C.Health = FMath::Min(C.Health, 2.f); }
#endif
	int32 X = 0, Y = 0;
	PC->GetViewportSize(X, Y);
	if (X < 8 || Y < 8) return; // the window is folded away
	In->Dots = FIntPoint(X, Y);

	nrs::Hands H;
	if (G.Menu() || W.Board.bOn)
	{
		float MX = -1.f, MY = -1.f;
		if (PC->GetMousePosition(MX, MY)) { H.X = MX; H.Y = MY; }
		H.bClick = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
		H.bHeld = H.bClick || PC->IsInputKeyDown(EKeys::LeftMouseButton);
		H.Turned = int32(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) - int32(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown));
		H.bClear = PC->WasInputKeyJustPressed(EKeys::Delete) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left);
		if (const UPlayerInput* I = ToRawPtr(PC->PlayerInput))
		{
			H.bMoved = I->GetRawKeyValue(EKeys::MouseX) != 0.f || I->GetRawKeyValue(EKeys::MouseY) != 0.f;
			H.LX = I->GetRawKeyValue(EKeys::Gamepad_LeftX);
			H.LY = I->GetRawKeyValue(EKeys::Gamepad_LeftY);
			H.RX = I->GetRawKeyValue(EKeys::Gamepad_RightX);
			H.RY = I->GetRawKeyValue(EKeys::Gamepad_RightY);
		}
		H.bStick = G.Keys.bPad;
		H.Down = [PC](const std::string& Key) { return PC->IsInputKeyDown(PC->KeyOf(Key)); };
		if (W.Menu.Listening())
		{
			const FKey K = PC->Pressed();
			if (K.IsValid()) H.Pressed = std::string(TCHAR_TO_UTF8(*K.ToString()));
		}
	}

	// the shop's photo for the board: a few pictures after another, because light needs some of them to settle
	static float Since = 0.f, Again = 0.f; // and now and then for a few seconds: coming from the title the hour may jump, and the town needs a while to follow
	if (M.Game.Screen == nrg::EScreen::Board)
	{
		Since += GetWorld()->GetDeltaSeconds();
		if (ShopShots < 12 || (Since < 6.f && Since > Again)) { Shoot(ToRawPtr(ShopShot), M, true); ++ShopShots; W.Menu.bShopPicture = ShopShots > 3; Again = Since + .4f; }
	}
	else { ShopShots = 0; Since = Again = 0.f; }
	if (nrh::Pocket_.bShoot) { nrh::Pocket_.bShoot = nrh::Pocket_.bEvery; Shoot(ToRawPtr(PhotoShot), M, false, .35f); }
	if (M.bPhoto) { Shoot(ToRawPtr(NewsShot), M, false); W.Menu.bNewsPicture = true; }

#if !UE_BUILD_SHIPPING
	if (W.Board.bOn && H.bClick) // testers: a click hangs a card or takes it down, as the rules allow it
		if (const int32 K = W.Pins.Under({H.X / W.P.K, H.Y / W.P.K}); K >= 0) { TryBook.Pin(nr::ESpied(K), 10); W.Board = nrs::BoardShow::Of(TryBook, 10); W.Board.Pick = K; }
#endif
	if (BoardFace && BoardIn)
	{
		static std::string Was; std::string Now(1, '+'); // painted anew only when something on it has changed
		for (int32 K = 0; K < nr::FactCount; ++K) Now += W.Board.Has(K) ? char('a' + W.Board.Left[K] + (W.Board.Hangs(K) ? 12 : 0)) : '.';
		if (BoardIn->All.P.List.empty() || Was != Now)
		{
			Was = Now;
			nrs::Sheet& P = BoardIn->All.P; nrs::BoardShow Small = W.Board; Small.Pick = -1;
			P.Begin(960, 600, G.Opt, false);
			BoardIn->All.Pins.Draw(P, {0.f, 0.f, P.W, P.H}, Small, false);
			if (!BoardPaint) BoardPaint = MakeShared<FWidgetRenderer>(false); // the texture itself turns light into picture values
			BoardPaint->DrawWidget(ToRawPtr(BoardShot), BoardSheet.ToSharedRef(), FVector2D(960., 600.), 0.f);
		}
	}
	W.Frame(G, M, H, X, Y, GetWorld()->GetDeltaSeconds(), PC->Pictures());
	if (Parts->Sound)
		for (const char* Name : W.Menu.Clicks) Parts->Sound->Click(FName(UTF8_TO_TCHAR(Name)));

	if (const nrs::Film& F = W.Open.Now; F.bOn && Film)
	{
		const auto Set = [this](const TCHAR* Name, float V) { Film->SetScalarParameterValue(Name, V); };
		const float Shape = float(X) / float(Y);
		Set(TEXT("Clock"), F.Time);
		Set(TEXT("On"), F.On);
		Set(TEXT("Hit"), F.Hit);
		Set(TEXT("Zoom"), F.Zoom);
		Set(TEXT("Calm"), F.Calm);
		Set(TEXT("Shape"), Shape);
		Set(TEXT("Fine"), 1.f / float(Y));
		Set(TEXT("Soft"), FMath::Clamp(.9f - .5f * (float(X) / 1280.f - 1.f), 0.f, 2.f)); // which size of the sign's picture fits the window
		Film->SetVectorParameterValue(TEXT("At"), FLinearColor(F.At[0], F.At[1], F.At[2], F.At[3]));
		Film->SetVectorParameterValue(TEXT("Spin"), FLinearColor(F.Spin[0], F.Spin[1], F.Spin[2], 0.f));
	}
	Feel();
	ShowFilm(M);
}

void ANRScreen::Say(const FString& Who, const FString& Text, float Seconds)
{
	if (In) In->All.Hud.Say(std::string(TCHAR_TO_UTF8(*Who)), std::string(TCHAR_TO_UTF8(*Text)), Seconds);
}

void ANRScreen::DrawHUD()
{
	Super::DrawHUD(); // everything is painted by the sheet, so that shapes have soft edges and letters stay sharp at any size
}
