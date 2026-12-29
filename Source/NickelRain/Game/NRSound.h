#pragma once
#include "CoreMinimal.h"
#include "Game/NRGamePart.h"
#include "GameFramework/Actor.h"
#include "NRSound.generated.h"

class UAudioComponent;
class UReverbEffect;
class USoundWave;
class USoundWaveProcedural;
struct FNRSoundInside;

/**
 * Everything that is heard: guns, steps, engines, doors, rain, music, voices.
 * What plays when, how loud and how dull is decided without Unreal in NRSoundHear.h and NRSoundDesk.h; the music is played note by note by NRSoundBand.h. Here it only gets a voice.
 */
UCLASS(NotPlaceable, Transient)
class NICKELRAIN_API ANRSound : public AActor, public FNRPart
{
	GENERATED_BODY()
public:
	ANRSound();
	virtual void Begin(const FNRParts& All) override;
	virtual void NewJob(const nrg::Moment& M) override;
	virtual void Show(const nrg::Moment& M) override;
	virtual void End() override;
	/** A sound of the menus, flat in both ears: click, dud, paper, tick. */
	void Click(FName Name);
	/** Where a sound lies in the content, for the game and for its test. Voice: the name of a recorded line. */
	static FString PathOf(const FString& Name, int32 Take);
	static FString VoiceOf(const FString& Id);
	/** The notes of the band, next to the project and not in the content. */
	static FString BandFile();

private:
	USoundWave* Bring(const FString& Path, bool bLoop);
	void Copy();
	void Play(float Dt);
	void Listen(const nrg::Moment& M);
	void Room();

	/** One for each place on the desk. */
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Voices;
	UPROPERTY() TArray<TObjectPtr<USoundWave>> Takes;
	UPROPERTY() TArray<TObjectPtr<USoundWave>> Lines;
	UPROPERTY() TArray<TObjectPtr<UReverbEffect>> Rooms;
	UPROPERTY() TObjectPtr<UAudioComponent> BandVoice;
	UPROPERTY() TObjectPtr<USoundWaveProcedural> BandWave;
	/** The desk, the ears and the band. Shared, because Unreal's own code for this class must be able to clear it away without knowing it. */
	TSharedPtr<FNRSoundInside> In;
	int32 Missing = 0;
	int32 RoomNow = -1;
};
