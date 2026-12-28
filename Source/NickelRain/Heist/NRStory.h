#pragma once
#include "CoreMinimal.h"

/** Words: the case board, the guards, the newspaper and the things you can find. The same as in Web/src/story.js. */
namespace NRStory
{
	struct FTool { const TCHAR* Name; const TCHAR* About; };
	extern const FTool Tools[8]; // in the order of nr::EGadget
	struct FWay { const TCHAR* Name; const TCHAR* About; const TCHAR* Risk; };
	extern const FWay Ways[3];
	extern const TCHAR* const Counters[11]; // in the order of nr::ECounter
	extern const TCHAR* const Facts[14];    // in the order of nr::EFact

	/** Something to find in the shop. Its place in the list is its bit in the save. */
	struct FFind
	{
		const TCHAR* Id;
		float X, Y, Reach;
		const TCHAR* Prompt;
		float Loud;             // more than 0 when it makes a noise the guards hear
		const TCHAR* Note;      // said once
		const TCHAR* Page[2];   // read as a letter
	};
	constexpr int32 FindCount = 6;
	extern const FFind Finds[FindCount];

	struct FLine { const TCHAR* File; const TCHAR* Words; };
	enum class ESpeaker : uint8 { Sully, Dobbs, Police };
	const TCHAR* NameOf(ESpeaker Who);
	/** A line for a cue, by its name in nr::ECue, or "Dark" and "Arrive". Null when nothing is said. */
	const FLine* Bark(FName Cue, ESpeaker Who);
	const TCHAR* Radio(int32 Night);
	extern const TCHAR* const Ending[4];

	/** What happened tonight, for the newspaper. */
	struct FNight
	{
		int32 Way = 0, Cash = 0, Downed = 0, Shots = 0;
		float Seconds = 0.f;
		bool bCaught = false, bSeen = false, bPolice = false, bDark = false, bLine = false, bBell = false, bSmoke = false, bGramophone = false, bNobodyKnowsHow = false;
	};
	struct FPaper { FString Headline, Below; TArray<FString> Body; };
	FPaper Newspaper(const FNight& N, int32 Night);
	/** 1234 becomes $1,234. */
	FString Money(int32 Dollars);
}
