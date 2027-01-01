#include "Game/NRSaveFile.h"
#include "Game/NRGameProfile.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	FString PathOf(const TCHAR* Name) { return FPaths::ProjectSavedDir() / TEXT("SaveGames") / Name; }
	std::string Load(const TCHAR* Name)
	{
		FString S;
		if (!FFileHelper::LoadFileToString(S, *PathOf(Name))) return {};
		return std::string(TCHAR_TO_UTF8(*S));
	}
	const TCHAR* const Fresh = TEXT("NickelRain.new");
	/** The new text lies next to the old one first, so that the old one is only given up for something whole. */
	bool Write(const std::string& Text) { return FFileHelper::SaveStringToFile(FString(UTF8_TO_TCHAR(Text.c_str())), *PathOf(Fresh), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM); }
	bool Put(const TCHAR* Name) { return IFileManager::Get().Move(*PathOf(Name), *PathOf(Fresh), true); }
	bool Whole(const std::string& Text) { nrg::Profile P; return !Text.empty() && P.Read(Text); }
}

std::string FNRSaveFile::Options() { return Load(TEXT("NickelRain.options")); }
std::string FNRSaveFile::Profile()
{
	std::string S = Load(TEXT("NickelRain.save"));
	return S.empty() ? ProfileBefore() : S; // the computer went off between two files: then there is still the copy
}
std::string FNRSaveFile::ProfileBefore() { return Load(TEXT("NickelRain.before")); }
bool FNRSaveFile::KeepOptions(const std::string& Text) { return Write(Text) && Put(TEXT("NickelRain.options")); }

bool FNRSaveFile::KeepProfile(const std::string& Text)
{
	if (!Write(Text)) return false;
	const FString Old = PathOf(TEXT("NickelRain.save"));
	const FString First = PathOf(TEXT("NickelRain.save.v2")); // the last save from before phase 4, step 2 is kept once, whatever happens later
	if (!IFileManager::Get().FileExists(*First) && nrg::Profile::Old(Load(TEXT("NickelRain.save")))) IFileManager::Get().Copy(*First, *Old, true);
	if (Whole(Load(TEXT("NickelRain.save")))) IFileManager::Get().Copy(*PathOf(TEXT("NickelRain.before")), *Old, true); // a damaged file must not take the place of the good copy
	return Put(TEXT("NickelRain.save"));
}
