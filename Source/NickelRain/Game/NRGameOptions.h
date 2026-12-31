// The whole game in Unreal, the part without Unreal in it: every setting, what is kept between nights, and both as text for the save file.
// The settings and their first values are those of Web/src/core.js. What each is called on the screen stands in Web/src/menu.js and belongs to NRScreen.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <locale>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace nrg {

struct Options {
	// sound
	float Master = 0.8f, Music = 0.6f, Effects = 0.9f, Voice = 1.f, Ambience = 0.8f; bool bMute = false, bSubtitles = true;
	// picture. Fov: how HIGH the picture reaches, degrees, as in the browser; nrt::Across makes Unreal's width of it. Quality 0 to 2. Limit: pictures per second, 0 for none. Bright: stops added to the planned exposure
	float Fov = 78.f, Text = 1.f, Bright = 0.f; int Quality = 1, Limit = 0; bool bNoir = false, bContrast = false, bPictures = false;
	// comfort. Shake 0..1.5. bMotion: LESS movement in the picture, off as planned
	float Shake = 1.f; bool bFlash = true, bMotion = false, bBob = true;
	// play. Style 0: through the front door, 1: look first. Level 0..2. Hints 0 none, 1 few, 2 all. Films, the cinematic sequences: 0 never, 1 only the first time, 2 always, from the second time on short
	int Level = 0, Hints = 2, Style = 0, Films = 2; bool bAdvice = true, bMarks = true, bSeat = false;
	// what he takes along. Gun: nr::EGun, Kit: nr::EDeploy, Bag: nr::EGadget
	int Gun = 1, Kit = 0; std::vector<int> Bag{1, 4};
	// mouse and keys
	float Mouse = 1.f, MouseAim = 0.9f; bool bInvert = false, bHoldAim = true, bHoldCrouch = false, bHoldSprint = true;
	// controller. PadFamily 0 Xbox, 1 PlayStation, 2 Nintendo: only the names on the screen
	float Stick = 1.f, StickAim = 0.8f, Curve = 1.8f, DeadLeft = 0.12f, DeadRight = 0.1f, AimHelp = 1.f; bool bPadInvert = false, bSwapSticks = false, bPadHoldAim = true, bPadHoldCrouch = false, bPadHoldSprint = false, bVibrate = true; int PadFamily = 0;
	// changed keys: the name of the act, then key, second key, button. An empty text is no key. What is not in here has its first keys
	struct Keys { std::string Key, Also, Pad; }; std::map<std::string, Keys> Bound;
	bool bSeen = false;            // the opening was watched once

	std::string Write() const; void Read(const std::string& Text); // unknown lines are passed over, missing ones keep their first value
};

struct Profile { // what the crew owns
	int Cash = 0, Jobs = 0, Best = 0; std::vector<int> Guns{0, 1}, Tricks, Finds; bool bPage = false; float Hour = 22.f; int Days = 1; uint32_t Films = 0, Coming = 0; int Prepared = -1; // Coming: the seed of the coming night, 0 none yet: who looks around by day sees the shop of this very night. Prepared: how the shop was guarded when he last stood before it, bits of nr::ECounter, -1 never. Hour, Days: the clock of the city, NRDay.h. Films: the cinematic sequences he has seen, bits of nr::EScene. Guns: nr::EGun. Tricks: number of the bit in nr::ETrick. bPage: the ledger page was found once
	std::string City;              // what Memory::Save made
	bool Owns(int Gun) const { return std::find(Guns.begin(), Guns.end(), Gun) != Guns.end(); } bool Knows(int Trick) const { return std::find(Tricks.begin(), Tricks.end(), Trick) != Tricks.end(); }
	std::string Write() const; bool Read(const std::string& Text); // false when the text was damaged: then nothing is changed
};

// ---- one table for everything that is a number, so that saving, a menu and a check walk over the same list ----
struct OptionRow { const char* Id; float Options::* Real; int Options::* Whole; bool Options::* Yes; float Low, High, Step; };
inline const std::vector<OptionRow>& OptionRows() {
	using O = Options; const auto R = [](const char* N, float O::* P, float A, float B, float S) { return OptionRow{N, P, nullptr, nullptr, A, B, S}; }; const auto W = [](const char* N, int O::* P, int A, int B) { return OptionRow{N, nullptr, P, nullptr, float(A), float(B), 1.f}; }; const auto Y = [](const char* N, bool O::* P) { return OptionRow{N, nullptr, nullptr, P, 0.f, 1.f, 1.f}; };
	static const std::vector<OptionRow> L{R("master", &O::Master, 0, 1, .05f), R("music", &O::Music, 0, 1, .05f), R("fx", &O::Effects, 0, 1, .05f), R("voice", &O::Voice, 0, 1, .05f), R("ambience", &O::Ambience, 0, 1, .05f), Y("mute", &O::bMute), Y("subs", &O::bSubtitles),
		R("fov", &O::Fov, 55, 105, 1), R("text", &O::Text, .8f, 1.6f, .1f), R("bright", &O::Bright, -1.5f, 3.f, .25f), W("gfx", &O::Quality, 0, 2), W("limit", &O::Limit, 0, 240), Y("noir", &O::bNoir), Y("contrast", &O::bContrast), Y("fps", &O::bPictures),
		R("shake", &O::Shake, 0, 1.5f, .1f), Y("flash", &O::bFlash), Y("motion", &O::bMotion), Y("bob", &O::bBob), W("level", &O::Level, 0, 2), W("hints", &O::Hints, 0, 2), W("style", &O::Style, 0, 1), W("films", &O::Films, 0, 2), Y("advice", &O::bAdvice), Y("marks", &O::bMarks), Y("seat", &O::bSeat), W("gun1", &O::Gun, 0, 3), W("kit", &O::Kit, 0, 2),
		R("sens", &O::Mouse, .1f, 4.f, .05f), R("aimSens", &O::MouseAim, .2f, 2.f, .05f), Y("invert", &O::bInvert), Y("holdAim", &O::bHoldAim), Y("holdCrouch", &O::bHoldCrouch), Y("holdSprint", &O::bHoldSprint),
		R("padSens", &O::Stick, .2f, 3.f, .05f), R("padAimSens", &O::StickAim, .2f, 2.f, .05f), R("padCurve", &O::Curve, 1.f, 3.f, .1f), R("deadL", &O::DeadLeft, 0, .4f, .01f), R("deadR", &O::DeadRight, 0, .4f, .01f), R("aimHelp", &O::AimHelp, 0, 1.5f, .1f), Y("padInvert", &O::bPadInvert), Y("swapSticks", &O::bSwapSticks), Y("padHoldAim", &O::bPadHoldAim), Y("padHoldCrouch", &O::bPadHoldCrouch), Y("padHoldSprint", &O::bPadHoldSprint), Y("vibrate", &O::bVibrate), W("padFamily", &O::PadFamily, 0, 2), Y("seen", &O::bSeen)};
	return L;
}
inline std::string List_(const std::vector<int>& L) { std::string S; for (int V : L) S += (S.empty() ? "" : ",") + std::to_string(V); return S; }
inline std::vector<int> List_(const std::string& S, int High, size_t Most) { std::vector<int> L; std::stringstream I(S); std::string W; while (std::getline(I, W, ',') && L.size() < Most) { const int V = std::atoi(W.c_str()); if (!W.empty() && V >= 0 && V <= High && std::find(L.begin(), L.end(), V) == L.end()) L.push_back(V); } return L; }
inline std::string Options::Write() const {
	std::ostringstream S; S.imbue(std::locale::classic()); for (const OptionRow& R : OptionRows()) { S << R.Id << '='; if (R.Real) S << this->*R.Real; else if (R.Whole) S << this->*R.Whole; else S << int(this->*R.Yes); S << '\n'; }
	S << "bag=" << List_(Bag) << '\n'; for (const auto& K : Bound) S << "key." << K.first << '=' << K.second.Key << '|' << K.second.Also << '|' << K.second.Pad << '\n'; return S.str();
}
inline void Options::Read(const std::string& Text_) {
	std::stringstream I(Text_); std::string L; while (std::getline(I, L)) {
		if (!L.empty() && L.back() == '\r') L.pop_back(); const size_t E = L.find('='); if (E == std::string::npos) continue; const std::string N = L.substr(0, E), V = L.substr(E + 1);
		if (N == "bag") { Bag = List_(V, 7, 2); continue; }
		if (N.rfind("key.", 0) == 0) { const size_t A = V.find('|'), B = A == std::string::npos ? A : V.find('|', A + 1); if (B != std::string::npos) Bound[N.substr(4)] = {V.substr(0, A), V.substr(A + 1, B - A - 1), V.substr(B + 1)}; continue; }
		for (const OptionRow& R : OptionRows()) if (N == R.Id) { std::istringstream W(V); W.imbue(std::locale::classic()); float F = 0.f; if (!(W >> F)) break; F = std::clamp(F, R.Low, R.High); if (R.Real) this->*R.Real = F; else if (R.Whole) this->*R.Whole = int(F + 0.5f); else this->*R.Yes = F > 0.5f; break; }
	}
}
inline uint32_t Sum_(const std::string& S) { uint32_t H = 7; for (char C : S) H = H * 31u + uint8_t(C); return H; } // finds damage, not cheats
inline std::string Profile::Write() const { std::string S = "nickelrain 2\ncash=" + std::to_string(Cash) + "\njobs=" + std::to_string(Jobs) + "\nbest=" + std::to_string(Best) + "\nguns=" + List_(Guns) + "\ntricks=" + List_(Tricks) + "\nfinds=" + List_(Finds) + "\npage=" + (bPage ? "1" : "0") + "\nminutes=" + std::to_string(int(Hour * 60.f)) + "\ndays=" + std::to_string(Days) + "\nfilms=" + std::to_string(Films) + "\ncoming=" + std::to_string(Coming) + "\nprepared=" + std::to_string(Prepared) + "\ncity=" + std::to_string(City.size()) + "\n" + City + "\n"; return S + "sum=" + std::to_string(Sum_(S)) + "\n"; }
inline bool Profile::Read(const std::string& Text) {
	const size_t E = Text.rfind("sum="); if (Text.rfind("nickelrain 2\n", 0) != 0 || E == std::string::npos || std::strtoul(Text.c_str() + E + 4, nullptr, 10) != Sum_(Text.substr(0, E))) return false;
	Profile P; size_t At = 13; while (At < E) { const size_t Q = Text.find('\n', At); if (Q == std::string::npos || Q > E) return false; const std::string L = Text.substr(At, Q - At); At = Q + 1; const size_t I = L.find('='); if (I == std::string::npos) continue; const std::string N = L.substr(0, I), V = L.substr(I + 1); const int K = std::max(0, std::atoi(V.c_str()));
		if (N == "cash") P.Cash = K; else if (N == "jobs") P.Jobs = K; else if (N == "best") P.Best = K; else if (N == "guns") P.Guns = List_(V, 3, 4); else if (N == "tricks") P.Tricks = List_(V, 7, 8); else if (N == "finds") P.Finds = List_(V, 63, 64); else if (N == "page") P.bPage = K > 0; else if (N == "minutes") P.Hour = float(std::min(K, 1439)) / 60.f; else if (N == "days") P.Days = std::max(1, K); else if (N == "films") P.Films = uint32_t(K); else if (N == "coming") P.Coming = uint32_t(K); else if (N == "prepared") P.Prepared = std::max(-1, std::atoi(V.c_str())); else if (N == "city") { if (At + size_t(K) > E) return false; P.City = Text.substr(At, size_t(K)); At += size_t(K) + 1; } }
	*this = P; return true;
}

} // namespace nrg
