#include "Game/NRSound.h"
#include "Game/NRSoundHear.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Sound/SoundWave.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Every sound and every line that the game asks for by name lies in the content, as long as its table says, and the band finds its notes. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNRGameSoundTest, "NickelRain.Game.Sound", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FNRGameSoundTest::RunTest(const FString& Parameters)
{
	int32 Gone = 0, Odd = 0;
	const auto Look = [this, &Gone, &Odd](const FString& Path, float Seconds, float Slack)
	{
		const USoundWave* W = LoadObject<USoundWave>(nullptr, *Path);
		if (!W) { if (Gone++ < 10) AddError(FString::Printf(TEXT("missing: %s"), *Path)); return; }
		if (FMath::Abs(W->Duration - Seconds) > Slack && Odd++ < 10) AddError(FString::Printf(TEXT("%s is %.3f s long, not %.3f"), *Path, W->Duration, Seconds));
	};
	for (int32 K = 0; K < int32(nra::ESound::Count); ++K)
		for (int32 T = 0; T < nra::Sounds[K].Takes; ++T) Look(ANRSound::PathOf(FString(UTF8_TO_TCHAR(nra::Sounds[K].Name)), T), nra::Lengths[nra::Sounds[K].First + T], 0.01f);
	for (const nra::LineRow& L : nra::Lines)
		if (L.bRecorded) Look(ANRSound::VoiceOf(FString(UTF8_TO_TCHAR(L.Id))), L.Length, 0.2f);
	TestEqual(TEXT("sounds missing"), Gone, 0);
	TestEqual(TEXT("sounds of another length"), Odd, 0);

	TArray<uint8> Notes;
	nra::Stage Stage;
	TestTrue(TEXT("the notes of the band"), FFileHelper::LoadFileToArray(Notes, *ANRSound::BandFile()) && Stage.Load(Notes.GetData(), size_t(Notes.Num())));
	return true;
}

#endif
