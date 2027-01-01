#include "Game/NRSound.h"
#include "Game/NRGame.h"
#include "Game/NRHands.h"
#include "Game/NRHandsBench.h"
#include "Game/NRHandsSums.h"
#include "Game/NRScreen.h"
#include "Game/NRSoundHear.h"
#include "Game/NRTown.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundWaveProcedural.h"

DEFINE_LOG_CATEGORY_STATIC(LogNRSound, Log, All);

namespace
{
	/** Room for the peaks when much is loud at once. The browser takes away as much before its limiter. */
	constexpr float Headroom = 0.62f;
	/** The band goes up to twice full scale before its volume is set, and whole numbers end at one. */
	constexpr float BandScale = 0.45f;
	/** Unreal ends a sound that begins in silence. */
	constexpr float Audible = 0.0015f;

	/** The rooms of the browser: how long they ring in seconds, how dull above 5000 Hz, how early the first wall answers, how much of it one hears. Shop, back room, street, alley, car. */
	struct FRoom { float Ring, Bright, First, Late, Much; };
	constexpr FRoom RoomRows[] = { { 0.42f, 0.55f, 0.007f, 0.011f, 0.5f }, { 0.75f, 0.8f, 0.004f, 0.008f, 0.6f }, { 1.9f, 0.3f, 0.026f, 0.06f, 0.34f }, { 1.15f, 0.45f, 0.009f, 0.018f, 0.55f }, { 0.12f, 0.3f, 0.003f, 0.005f, 0.3f } };
	static_assert(UE_ARRAY_COUNT(RoomRows) == int(nra::ESpace::Count));
}

struct FNRSoundInside
{
	nra::Ears Ears;
	nra::Stage Stage;
	float Block[nra::Stage::Block * 2] = {};
	int16 Out[nra::Stage::Block * 2] = {};
	/** What each voice is playing now, how long ago Unreal was told to begin, and whether it was told to be dull. */
	struct FNow { bool bOn = false, bPaused = false, bDull = false; float Told = 0.f; };
	FNow Now[nra::Desk::Slots_];
	float Late[4] = {};
	int LateAt = 0;
	bool bBandPaused = false;
};

ANRSound::ANRSound()
{
	PrimaryActorTick.bCanEverTick = false; // ANRPlayController calls Show
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

FString ANRSound::PathOf(const FString& Name, int32 Take) { return FString::Printf(TEXT("/Game/NickelRain/Audio/S_%s_%d.S_%s_%d"), *Name, Take, *Name, Take); }
FString ANRSound::VoiceOf(const FString& Id) { return FString::Printf(TEXT("/Game/NickelRain/Audio/S_voice_%s.S_voice_%s"), *Id, *Id); }
FString ANRSound::BandFile() { return FPaths::ProjectDir() / TEXT("AudioSource/unreal/band/band.bin"); }

USoundWave* ANRSound::Bring(const FString& Path, bool bLoop)
{
	USoundWave* W = LoadObject<USoundWave>(nullptr, *Path);
	if (!W)
	{
		if (Missing++ < 8) UE_LOG(LogNRSound, Warning, TEXT("NR_GAME sound missing: %s"), *Path);
		return nullptr;
	}
	W->bLooping = bLoop;
	W->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; // a loop goes on behind the wall and with the sound switched off
	return W;
}

void ANRSound::Begin(const FNRParts& All)
{
	FNRPart::Begin(All);
	In = MakeShared<FNRSoundInside>();
	for (int32 K = 0; K < int32(nra::ESound::Count); ++K)
		for (int32 T = 0; T < nra::Sounds[K].Takes; ++T) Takes.Add(Bring(PathOf(FString(UTF8_TO_TCHAR(nra::Sounds[K].Name)), T), nra::Sounds[K].bLoop));
	for (const nra::LineRow& L : nra::Lines) Lines.Add(L.bRecorded ? Bring(VoiceOf(FString(UTF8_TO_TCHAR(L.Id))), false) : nullptr);

	const auto Voice = [this](float Priority)
	{
		UAudioComponent* C = NewObject<UAudioComponent>(this);
		C->bAutoActivate = false;
		C->bAutoDestroy = false;
		C->bOverridePriority = true;
		C->Priority = Priority;
		// how loud something is after so many metres and walls is known by the desk; Unreal only has to say from where it comes, and to let it ring in the room
		C->bOverrideAttenuation = true;
		FSoundAttenuationSettings& A = C->AttenuationOverrides;
		A.bAttenuate = false;
		A.bSpatialize = false;
		A.bAttenuateWithLPF = false;
		A.bEnableListenerFocus = false;
		A.bEnableOcclusion = false;
		A.bEnableReverbSend = true;
		A.ReverbSendMethod = EReverbSendMethod::Manual;
		A.ManualReverbSendLevel = 0.f;
		A.FalloffDistance = 1000000.f;
		C->SetupAttachment(GetRootComponent());
		C->SetUsingAbsoluteLocation(true);
		C->RegisterComponent();
		return C;
	};
	for (int32 K = 0; K < nra::Desk::Slots_; ++K) Voices.Add(Voice(1.f));

	TArray<uint8> Notes;
	const FString File = BandFile();
	if (!FFileHelper::LoadFileToArray(Notes, *File) || !In->Stage.Load(Notes.GetData(), size_t(Notes.Num())))
	{
		UE_LOG(LogNRSound, Warning, TEXT("NR_GAME no music: %s is missing or only a placeholder of Git LFS"), *File);
	}
	else
	{
		BandWave = NewObject<USoundWaveProcedural>(this);
		BandWave->SetSampleRate(nra::Stage::Rate);
		BandWave->NumChannels = 2;
		BandWave->Duration = INDEFINITELY_LOOPING_DURATION;
		BandWave->SoundGroup = SOUNDGROUP_Music;
		BandWave->bLooping = false;
		BandWave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		BandVoice = Voice(10.f); // when Unreal runs out of voices, the music is the last to go
		BandVoice->AttenuationOverrides.bEnableReverbSend = false;
		BandVoice->SetSound(ToRawPtr(BandWave));
	}

	FString Town;
	if (FFileHelper::LoadFileToString(Town, *(FPaths::ProjectDir() / TEXT("Web/data/district.json"))))
	{
		const FTCHARToUTF8 Text(*Town);
		In->Ears.Roofs = nra::RoofsOf(Text.Get(), size_t(Text.Length()));
	}

	for (const FRoom& R : RoomRows)
	{
		UReverbEffect* E = NewObject<UReverbEffect>(this);
		E->DecayTime = FMath::Max(0.1f, R.Ring);
		E->DecayHFRatio = R.Bright;
		E->GainHF = R.Bright;
		E->ReflectionsDelay = R.First;
		E->ReflectionsGain = 0.4f;
		E->LateDelay = R.Late;
		E->LateGain = 1.f;
		E->Gain = 0.32f;
		Rooms.Add(E);
	}
	UE_LOG(LogNRSound, Log, TEXT("NR_GAME sound: %d takes and %d lines wanted, %d missing, music %s"), Takes.Num(), Lines.Num(), Missing, BandWave ? TEXT("ready") : TEXT("missing"));
}

void ANRSound::NewJob(const nrg::Moment& M)
{
	if (In) In->Ears.NewNight();
}

void ANRSound::Click(FName Name)
{
	if (In) In->Ears.Click(TCHAR_TO_UTF8(*Name.ToString().ToLower()));
}

void ANRSound::End()
{
	for (const TObjectPtr<UAudioComponent>& C : Voices) if (C) C->Stop();
	if (BandVoice) BandVoice->Stop();
	if (GetWorld()) UGameplayStatics::DeactivateReverbEffect(this, TEXT("NRRoom"));
	if (Parts && Parts->Player) Parts->Player->ClearAudioListenerOverride();
	In.Reset();
}

#if !UE_BUILD_SHIPPING
// For testers: every sound that begins is written into the log, with the second it began
static int32 HearAll = 0;
static FAutoConsoleVariableRef HearAllVar(TEXT("nr.Hear"), HearAll, TEXT("1: write down every sound that begins"));
#endif

void ANRSound::Show(const nrg::Moment& M)
{
	if (!In) return;
	nra::Ears& E = In->Ears;
	E.Shown = nrh::TryGun;
	E.bSilencer = Parts && Parts->Hands && Parts->Hands->Hushed();
	E.Mat = {nrh::Card_.bOpen, nrh::Card_.Gun, nrh::Card_.Work, nrh::Card_.T};
	E.Hear(M, Parts && Parts->Town ? Parts->Town->Bolt() : -1.f);
	if (E.bFresh) // a new night: what still rings from the last one is over
	{
		E.bFresh = false;
		for (int32 K = 0; K < Voices.Num(); ++K) if (In->Now[K].bOn) { Voices[K]->Stop(); In->Now[K] = {}; }
	}
#if !UE_BUILD_SHIPPING
	if (HearAll) for (const nra::Slot& S : E.Mix.Slots) if (S.bOn && S.bNew && S.Wait <= 0.f && S.Sound >= 0 && !S.bLoop) UE_LOG(LogTemp, Display, TEXT("NR HEAR %.2f %s %d level %.2f pitch %.2f low %.0f"), FPlatformTime::Seconds() - GStartTime, UTF8_TO_TCHAR(nra::Sounds[S.Sound].Name), S.Take, S.Level, S.Pitch, S.Dull);
#endif
	Listen(M);
	Room();
	Copy();
	Play(float(FApp::GetDeltaTime()));
#if !UE_BUILD_SHIPPING
	if (HearAll) for (const nra::Caption& C : E.Mix.Said) UE_LOG(LogTemp, Display, TEXT("NR SAID %.2f wave %d %s: %s"), FPlatformTime::Seconds() - GStartTime, int32(M.S.PhaseOf()), UTF8_TO_TCHAR(C.Who), UTF8_TO_TCHAR(C.Text));
#endif
	for (const nra::Caption& C : E.Mix.Said)
		if (Parts && Parts->Screen) Parts->Screen->Say(FString(UTF8_TO_TCHAR(C.Who)), FString(UTF8_TO_TCHAR(C.Text)), C.Seconds);
	E.Mix.Said.clear();
}

/** The ear is the head of the player, not the camera behind his car. */
void ANRSound::Listen(const nrg::Moment& M)
{
	if (!Parts || !Parts->Player) return;
	const nrg::EScreen Sc = M.Game.Screen;
	if (Sc == nrg::EScreen::Job || Sc == nrg::EScreen::Roam)
	{
		const nra::Desk& D = In->Ears.Mix;
		Parts->Player->SetAudioListenerOverride(nullptr, NRPlace::At(D.Ear.X, D.Ear.Y, D.Ear.Z), NRPlace::Facing(D.EarYaw));
	}
	else Parts->Player->ClearAudioListenerOverride();
}

void ANRSound::Room()
{
	const int32 R = int32(In->Ears.Mix.Space);
	if (R == RoomNow || !Rooms.IsValidIndex(R)) return;
	RoomNow = R;
	UGameplayStatics::ActivateReverbEffect(this, ToRawPtr(Rooms[R]), TEXT("NRRoom"), 1.f, RoomRows[R].Much, 0.15f);
}

/** The desk into Unreal's voices, place by place. */
void ANRSound::Copy()
{
	nra::Desk& D = In->Ears.Mix;
	const float Dt = float(FApp::GetDeltaTime());
	for (int32 K = 0; K < Voices.Num(); ++K)
	{
		nra::Slot& S = D.Slots[K];
		FNRSoundInside::FNow& N = In->Now[K];
		UAudioComponent* C = ToRawPtr(Voices[K]);
		N.Told += Dt;
		if (!S.bOn || (S.bNew && N.bOn)) // over, or the place was given to another sound
		{
			if (N.bOn) C->Stop();
			N = {};
			if (!S.bOn) continue;
		}
		const bool bPause = D.bHeld && !S.bMenu;
		if (S.Wait > 0.f || (S.bNew && bPause)) continue; // the bang of a far gun is still on its way
		const float V = S.Volume * Headroom;
		// a loop that Unreal ended by itself comes back; everything else is told once
		const bool bBegin = S.bNew ? !S.bLoop || V > Audible : S.bLoop && N.bOn && !bPause && N.Told > 0.5f && V > Audible && !C->IsPlaying();
		if (bBegin)
		{
			const int32 I = S.Line >= 0 ? S.Line : nra::Sounds[S.Sound].First + S.Take;
			const TArray<TObjectPtr<USoundWave>>& From = S.Line >= 0 ? Lines : Takes;
			USoundWave* W = From.IsValidIndex(I) ? ToRawPtr(From[I]) : nullptr;
			S.bNew = false;
			if (!W) continue;
			C->AttenuationOverrides.bSpatialize = S.bPlaced;
			C->AttenuationOverrides.ManualReverbSendLevel = FMath::Clamp(S.Room, 0.f, 1.f);
			C->Priority = 1.f + S.Rank * 0.2f;
			C->SetSound(W);
			N = {};
			N.bOn = true;
		}
		if (!N.bOn) continue;
		if (S.bPlaced) C->SetWorldLocation(NRPlace::At(S.At.X, S.At.Y, S.At.Z));
		C->SetVolumeMultiplier(V);
		C->SetPitchMultiplier(FMath::Clamp(S.Pitch, 0.4f, 2.f));
		const bool bDull = S.Low < 18000.f;
		if (bDull || N.bDull) C->SetLowPassFilterFrequency(FMath::Clamp(S.Low, 40.f, 20000.f));
		if (bDull && !N.bDull) { C->SetLowPassFilterEnabled(true); N.bDull = true; }
		if (bBegin)
		{
			if (!bDull) C->SetLowPassFilterEnabled(false); // the place may have been dull before
			C->Play(S.bLoop ? S.From : 0.f);
		}
		if (bPause != N.bPaused) { C->SetPaused(bPause); N.bPaused = bPause; }
	}
}

/** The band plays ahead by a fifth of a second, or by more when the pictures come slowly, so that the music never breaks off. */
void ANRSound::Play(float Dt)
{
	if (!BandWave || !BandVoice) return;
	nra::Ears& E = In->Ears;
	In->Late[In->LateAt++ & 3] = Dt;
	const bool bPause = E.Mix.bHeld;
	if (bPause != In->bBandPaused) { BandVoice->SetPaused(bPause); In->bBandPaused = bPause; }
	if (bPause) return;
	In->Stage.Players_.Ask(E.Tune, double(E.Heat), double(E.Wave), E.bUrgent);
	for (const nra::ESting S : E.Stings) In->Stage.Players_.Answer(S);
	E.Stings.clear();

	const float Slowest = FMath::Max(FMath::Max(In->Late[0], In->Late[1]), FMath::Max(In->Late[2], In->Late[3]));
	const int32 Want = int32(FMath::Clamp(0.18f + Slowest * 2.f, 0.18f, 0.6f) * float(nra::Stage::Rate)) * 4; // left and right, two bytes each
	int32 Have = BandWave->GetAvailableAudioByteCount();
	for (int32 K = 0; K < 28 && Have < Want; ++K, Have += int32(sizeof(In->Out)))
	{
		In->Stage.Render(In->Block);
		for (int32 I = 0; I < nra::Stage::Block * 2; ++I)
		{
			const float V = In->Block[I] * BandScale, B = FMath::Abs(V);
			In->Out[I] = int16(32767.f * (B <= 0.9f ? V : FMath::Sign(V) * (1.f - 0.1f * FMath::Exp((0.9f - B) * 10.f)))); // a soft ceiling for the rare peak above it
		}
		BandWave->QueueAudio(reinterpret_cast<const uint8*>(In->Out), int32(sizeof(In->Out)));
	}
	BandVoice->SetVolumeMultiplier(E.Mix.BusLevel(nra::EBus::Music) * Headroom / BandScale);
	BandVoice->SetLowPassFilterFrequency(E.Mix.Muffle());
	if (!BandVoice->IsPlaying())
	{
		BandVoice->SetLowPassFilterEnabled(true);
		BandVoice->Play();
	}
}
