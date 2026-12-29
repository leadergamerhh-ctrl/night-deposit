#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UObject/Object.h"
#include "NRSettings.generated.h"

/** One thing a key can do. */
struct FNRKey
{
	FName Name;
	const TCHAR* Label;
	FKey Board, Pad;
};

/** The player's own settings, kept in GameUserSettings.ini. */
UCLASS(Config = GameUserSettings)
class NICKELRAIN_API UNRSettings : public UObject
{
	GENERATED_BODY()
public:
	static UNRSettings& Get() { return *GetMutableDefault<UNRSettings>(); }

	UPROPERTY(Config) float Volume = .8f;
	UPROPERTY(Config) float Music = .55f;
	UPROPERTY(Config) float Effects = .9f;
	UPROPERTY(Config) float Voices = 1.f;
	UPROPERTY(Config) bool bMute = false;
	UPROPERTY(Config) float LookSpeed = 1.f;
	/** Turning speed with the sticks of a controller. */
	UPROPERTY(Config) float StickSpeed = 1.f;
	UPROPERTY(Config) bool bInvertY = false;
	UPROPERTY(Config) float FieldOfView = 95.f;
	/** What the player adds to the exposure of the camera, in stops: 0 as planned, 1 twice as bright. */
	UPROPERTY(Config) float Brightness = 0.f;
	UPROPERTY(Config) float TextSize = 1.f;
	UPROPERTY(Config) bool bSubtitles = true;
	UPROPERTY(Config) bool bAdvice = true;
	/** An arrow for the way to go and a mark on hiding places. */
	UPROPERTY(Config) bool bGuide = true;
	/** Sounds as words around the middle of the screen. */
	UPROPERTY(Config) bool bSigns = false;
	UPROPERTY(Config) bool bHoldToSneak = false;
	UPROPERTY(Config) bool bHoldToRun = true;
	UPROPERTY(Config) bool bHoldToUse = true;
	UPROPERTY(Config) bool bHeadMotion = true;
	UPROPERTY(Config) bool bFlashes = true;
	/** The list of keys and the line with pictures per second, in the street of the Unreal test. */
	UPROPERTY(Config) bool bShowKeys = true;
	UPROPERTY(Config) bool bShowSpeed = true;
	/** 0 easy, 1 normal, 2 hard. */
	UPROPERTY(Config) int32 Hardness = 0;
	/** What was packed last time, numbered as in nr::EGadget. */
	UPROPERTY(Config) TArray<int32> Bag = {1, 2, 7};
	/** Keys the player changed: what it does, and the name of the key. */
	UPROPERTY(Config) TMap<FName, FName> Keys;

	static const TArray<FNRKey>& AllKeys();
	FKey KeyFor(FName Name) const;
	/** Gives a key a new job. Whatever had it before gets the old one. */
	void Rebind(FName Name, FKey Key);
};
