#pragma once
#include "CoreMinimal.h"
#include "Game/NRGamePart.h"
#include "GameFramework/HUD.h"
#include "NRScreen.generated.h"

class SNRSheet;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneCaptureComponent2D;
class USpotLightComponent;
class UStaticMeshComponent;
class UTexture2D;
class UTextureRenderTarget2D;
struct FNRScreenInside;

/**
 * Everything flat: the opening's coin and sign, title, board, settings, keys, pause, newspaper, the signs of the game, moods of the picture. The only part that calls nrg::Flow.
 * What is drawn where, and what a key does in a menu, is decided without Unreal in NRScreenOpening.h, NRScreenMenu.h and NRScreenHud.h; here the finished list is painted.
 */
UCLASS(NotPlaceable, Transient)
class NICKELRAIN_API ANRScreen : public AHUD, public FNRPart
{
	GENERATED_BODY()
public:
	ANRScreen();
	virtual void Begin(const FNRParts& All) override;
	virtual void NewJob(const nrg::Moment& M) override;
	virtual void Show(const nrg::Moment& M) override;
	virtual void End() override;
	virtual void DrawHUD() override;
	/** Somebody speaks. Who: his name as it is shown. Called by the sound, which knows how long the line is. Off when the player wants no subtitles. */
	void Say(const FString& Who, const FString& Text, float Seconds);
	/** Paths of all assets this part loads, for its test. */
	static TArray<FString> Wanted();
	/** Where a letter file lies. */
	static FString FontFile(int32 Font);

private:
	/** Shared, because Unreal's own code for this class must be able to clear it away without knowing it. */
	TSharedPtr<FNRScreenInside> In;
	TSharedPtr<SNRSheet> Sheet;
	UPROPERTY() TObjectPtr<UTexture2D> White;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Film;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Mood;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ShopPrint;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> NewsPrint;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> ShopShot;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> NewsShot;
	/** What he took with his own camera, the last one. */
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> PhotoShot;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PhotoPrint;
	/** The pin board in the garage: what hangs on it, painted once whenever it changes. */
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> BoardShot;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BoardFace;
	TSharedPtr<FNRScreenInside> BoardIn;
	TSharedPtr<SNRSheet> BoardSheet;
	TSharedPtr<class FWidgetRenderer> BoardPaint;
	void HangBoard();
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Lens;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> FilmLights;
	bool bFilmOn = false;
	int32 Quality = -1;
	int32 ShopShots = 0;
	int32 MoodAt = -1;

	UMaterialInstanceDynamic* Dress(const TCHAR* Name);
	UTextureRenderTarget2D* Plate(int32 X, int32 Y);
	void Shoot(UTextureRenderTarget2D* On, const nrg::Moment& M, bool bShop, float Brighter = 0.f);
	void Feel();
	void Choose(int32 To);
	// NRScreenFilm.cpp: cinematic sequences
	void BeginFilm();
	void ShowFilm(const nrg::Moment& M);
};
