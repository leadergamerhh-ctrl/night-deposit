#pragma once
#include "CoreMinimal.h"
#include <string>

/** Carries the texts of nrg::Options and nrg::Profile to Saved/SaveGames and back. What is in them, and whether it is whole, is decided in NRGameOptions.h and NRGameProfile.h. */
struct NICKELRAIN_API FNRSaveFile
{
	static std::string Options();
	static std::string Profile();
	/** The copy that was there before the last one. */
	static std::string ProfileBefore();
	static bool KeepOptions(const std::string& Text);
	/** The old file stays as a copy, and the new one is only put in its place when it is written whole. */
	static bool KeepProfile(const std::string& Text);
};
