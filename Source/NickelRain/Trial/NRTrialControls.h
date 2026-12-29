// The small Unreal test: which key does what, and what the keys, the mouse and the controller together ask of the rules. No engine code.
// The names are those Unreal gives its keys; the pawn only looks up which of them are down. The table is also what the help on the screen prints.
#pragma once
#include "Trial/NRTrialRules.h"
#include <array>
#include <string>
#include <vector>

namespace nrt {

enum class EAct : uint8_t { Forward, Back, Left, Right, Run, Crouch, Use, Hand, Behind, View, Horn, Pause, Keys, Speed, Up, Down, Less, More, Take, Count };
enum class EWhen : uint8_t { Foot, Car, Both, Menu };
struct KeyRow { EAct Act; EWhen When; const char* What; const char* Key; const char* Also; const char* Pad; const char* InCar; bool bShow; }; // InCar: what it is called behind the wheel, when that differs
constexpr KeyRow KeyRows[] = { // in the order of EAct. No F keys: in the editor Unreal keeps them for itself
	{EAct::Forward, EWhen::Both, "Forward", "W", "Up", "", "Gas", true},
	{EAct::Back, EWhen::Both, "Back", "S", "Down", "", "Brake, then reverse", true},
	{EAct::Left, EWhen::Both, "Left", "A", "Left", "", "Steer left", true},
	{EAct::Right, EWhen::Both, "Right", "D", "Right", "", "Steer right", true},
	{EAct::Run, EWhen::Foot, "Run. Into something low: climb over it", "LeftShift", "", "Gamepad_LeftThumbstick", "", true},
	{EAct::Crouch, EWhen::Foot, "Crouch. While running: slide", "C", "LeftControl", "Gamepad_FaceButton_Right", "", true},
	{EAct::Use, EWhen::Both, "Get into a car (hold)", "E", "", "Gamepad_FaceButton_Bottom", "Get out", true},
	{EAct::Hand, EWhen::Car, "Handbrake", "SpaceBar", "", "Gamepad_RightShoulder", "", true},
	{EAct::Behind, EWhen::Car, "Look behind", "C", "B", "Gamepad_RightThumbstick", "", true},
	{EAct::View, EWhen::Car, "Driver's seat or behind the car", "Q", "", "Gamepad_FaceButton_Top", "", true},
	{EAct::Horn, EWhen::Car, "Horn", "H", "", "Gamepad_LeftThumbstick", "", true},
	{EAct::Pause, EWhen::Both, "Pause and settings", "P", "Escape", "Gamepad_Special_Right", "", true},
	{EAct::Keys, EWhen::Both, "Show or hide the keys", "K", "", "Gamepad_Special_Left", "", true},
	{EAct::Speed, EWhen::Both, "Pictures per second on or off", "O", "", "", "", true},
	{EAct::Up, EWhen::Menu, "", "Up", "W", "Gamepad_DPad_Up", "", false},
	{EAct::Down, EWhen::Menu, "", "Down", "S", "Gamepad_DPad_Down", "", false},
	{EAct::Less, EWhen::Menu, "", "Left", "A", "Gamepad_DPad_Left", "", false},
	{EAct::More, EWhen::Menu, "", "Right", "D", "Gamepad_DPad_Right", "", false},
	{EAct::Take, EWhen::Menu, "", "Enter", "SpaceBar", "Gamepad_FaceButton_Bottom", "", false},
};
static_assert(sizeof(KeyRows) / sizeof(KeyRows[0]) == size_t(EAct::Count), "one row for every act");

// what the help prints for a key or button of the table
inline std::string KeyText(const char* Name) {
	struct Pair { const char* From; const char* To; }; constexpr Pair All[] = {{"LeftShift", "Shift"}, {"LeftControl", "Ctrl"}, {"SpaceBar", "Space"}, {"Escape", "Esc"}, {"Up", "Arrow up"}, {"Down", "Arrow down"}, {"Left", "Arrow left"}, {"Right", "Arrow right"},
		{"Gamepad_LeftThumbstick", "Left stick pressed"}, {"Gamepad_RightThumbstick", "Right stick pressed"}, {"Gamepad_FaceButton_Bottom", "A"}, {"Gamepad_FaceButton_Right", "B"}, {"Gamepad_FaceButton_Left", "X"}, {"Gamepad_FaceButton_Top", "Y"}, {"Gamepad_LeftShoulder", "LB"}, {"Gamepad_RightShoulder", "RB"}, {"Gamepad_Special_Right", "Menu"}, {"Gamepad_Special_Left", "View"}};
	for (const Pair& P : All) if (std::string(Name) == P.From) return P.To;
	return Name;
}
struct HelpRow { std::string Key, What; };
inline std::vector<HelpRow> Help(bool bCar, bool bPad) {
	std::vector<HelpRow> L; if (bPad) { L.push_back({"Left stick", bCar ? "Steer" : "Walk"}); if (bCar) { L.push_back({"RT", "Gas"}); L.push_back({"LT", "Brake, then reverse"}); } L.push_back({"Right stick", "Look round"}); } else L.push_back({"Mouse", "Look round"});
	for (const KeyRow& K : KeyRows) { if (!K.bShow || K.When == (bCar ? EWhen::Foot : EWhen::Car)) continue; std::string S = KeyText(bPad ? K.Pad : K.Key); if (S.empty()) continue; if (!bPad && *K.Also) S += " or " + KeyText(K.Also); L.push_back({S, bCar && *K.InCar ? K.InCar : K.What}); }
	return L;
}
inline std::string Prompt(EAct A, bool bPad) { const KeyRow& K = KeyRows[size_t(A)]; return KeyText(bPad && *K.Pad ? K.Pad : K.Key); }

struct Wishes { bool bHoldCrouch = false, bHoldRun = true, bPadHoldRun = false, bInvert = false; float Mouse = 1.f, Stick = 1.f; };
struct Raw { // what the machine reports in one picture
	struct Key { bool bDown = false, bHit = false; };
	std::array<Key, size_t(EAct::Count)> Board{}, Pad{}; // Board: keys and mouse buttons. bHit: went down since the last picture, even if it is up again
	float LX = 0.f, LY = 0.f, RX = 0.f, RY = 0.f, LT = 0.f, RT = 0.f; // sticks -1..1, up and right count up; triggers 0..1
	float MouseX = 0.f, MouseY = 0.f;                                 // counts of the mouse since the last picture, right and up count up
};

class Hands {
public:
	// after Read(): what goes to the rules, and what the view does with it
	uint32_t Buttons = 0, Taps = 0; float Right = 0.f, Forward = 0.f; nr::Controls Wheel;
	float TurnBy = 0.f, RiseBy = 0.f;    // radians to turn the view by, left and up count up
	bool bPad = false;                   // the controller was used last: the help shows its buttons
	bool Hit(EAct A) const { return Hits[size_t(A)]; }
	bool Down(EAct A) const { return Downs[size_t(A)]; }

	static void Zone(float X, float Y, float Dead, float Curve, float& OutX, float& OutY) { const float L = std::hypot(X, Y); if (L <= Dead) { OutX = OutY = 0.f; return; } const float K = std::pow(std::clamp((L - Dead) / (0.96f - Dead), 0.f, 1.f), Curve) / L; OutX = X * K; OutY = Y * K; }

	void Read(const Raw& R, const Wishes& W, float Dt, bool bCar, float Slide) { // the numbers are those of Web/src/input.js
		if (bCar != bWasCar) { bWasCar = bCar; bRunOn = bCrouchOn = bSlid = false; for (size_t K = size_t(EAct::Run); K < size_t(EAct::Up); ++K) Stale[K] = R.Board[K].bDown || R.Pad[K].bDown; } // a key still held from before must be let go first: E would put him straight back in
		Hits.fill(false); Downs.fill(false); bool bBoard = R.MouseX != 0.f || R.MouseY != 0.f, bStick = std::max(std::hypot(R.LX, R.LY), std::hypot(R.RX, R.RY)) > 0.45f || std::max(R.LT, R.RT) > 0.35f;
		for (size_t K = 0; K < size_t(EAct::Count); ++K) { const Raw::Key& B = R.Board[K]; const Raw::Key& P = R.Pad[K]; bBoard |= B.bHit; bStick |= P.bHit; if (!B.bDown && !P.bDown && Stale[K]) { Stale[K] = false; continue; } if (Stale[K]) continue; Downs[K] = B.bDown || P.bDown; Hits[K] = B.bHit || P.bHit; }
		if (bStick) bPad = true; else if (bBoard) bPad = false;
		const auto Axis = [&](EAct More, EAct Less) { return float(R.Board[size_t(More)].bDown || R.Board[size_t(More)].bHit) - float(R.Board[size_t(Less)].bDown || R.Board[size_t(Less)].bHit); };
		float SX, SY, TX, TY; Zone(R.LX, R.LY, 0.12f, 1.15f, SX, SY); Zone(R.RX, R.RY, 0.10f, 1.8f, TX, TY);
		const bool bFull = std::hypot(TX, TY) > 0.95f; Edge = std::clamp(Edge + (bFull ? Dt / 0.4f : -Dt / 0.12f), 0.f, 1.f); const float Fast = bCar ? 1.f : 1.f + 0.5f * Edge * Edge * (3.f - 2.f * Edge), Up = W.bInvert ? -1.f : 1.f;
		TurnBy = -(R.MouseX * 0.0021f * W.Mouse + TX * Dt * 3.4f * Fast * W.Stick); RiseBy = Up * (R.MouseY * 0.0021f * W.Mouse + TY * Dt * 2.3f * Fast * W.Stick);
		Buttons = Taps = 0; Right = Forward = 0.f; Wheel = {};
		if (bCar) {
			Wheel.Throttle = std::clamp(std::max(float(R.Board[size_t(EAct::Forward)].bDown), Trigger(R.RT)) - std::max(float(R.Board[size_t(EAct::Back)].bDown), Trigger(R.LT)), -1.f, 1.f);
			Wheel.Steer = -std::clamp(Axis(EAct::Right, EAct::Left) + SX * std::pow(std::fabs(SX), 0.35f), -1.f, 1.f); Wheel.bHand = Down(EAct::Hand); Wheel.bHorn = Down(EAct::Horn);
			if (Down(EAct::Use)) Buttons |= nr::BtnUse;
			if (Hit(EAct::Use)) Taps |= nr::BtnUse;
			return;
		}
		Right = Axis(EAct::Right, EAct::Left) + SX; Forward = Axis(EAct::Forward, EAct::Back) + SY; if (const float L = std::hypot(Right, Forward); L > 1.f) { Right /= L; Forward /= L; }
		// run and crouch: held, or switched on and off
		const auto Of = [&](EAct A, bool bFromPad) { const size_t K = size_t(A); return !Stale[K] && (bFromPad ? R.Pad[K].bDown : R.Board[K].bDown); }; const auto Tap = [&](EAct A, bool bFromPad) { const size_t K = size_t(A); return !Stale[K] && (bFromPad ? R.Pad[K].bHit : R.Board[K].bHit); };
		CrouchAgo += Dt; Stood = Forward > 0.3f ? 0.f : Stood + Dt;
		if (Hit(EAct::Crouch)) { CrouchAgo = 0.f; if (!W.bHoldCrouch) bCrouchOn = !bCrouchOn; }
		for (const bool b : {false, true}) if (Tap(EAct::Run, b)) { if (b ? W.bPadHoldRun : W.bHoldRun) bRunOn = false; else { bRunOn = !bRunOn; Stood = 0.f; } }
		const bool bHeldRun = (W.bHoldRun && Of(EAct::Run, false)) || (W.bPadHoldRun && Of(EAct::Run, true)); if (bRunOn && (Stood > 0.35f || ((bCrouchOn || bSlid) && CrouchAgo > 0.2f && CrouchAgo < 0.7f))) bRunOn = false; // who stops or slides no longer runs
		const bool bRun = bHeldRun || bRunOn, bRunning = bRun && Forward > 0.3f;
		if (Slide > 0.f && bCrouchOn) bSlid = true;
		if (bSlid) { if (Slide > 0.f) bCrouchOn = !bRunning; else bSlid = false; } // who still runs at the end of a slide stands up at once
		if (bCrouchOn && bRunning && CrouchAgo > 0.7f) bCrouchOn = false;
		if (bRun) Buttons |= nr::BtnSprint;
		if (bCrouchOn || (W.bHoldCrouch && Down(EAct::Crouch))) Buttons |= nr::BtnCrouch;
		if (Down(EAct::Use)) Buttons |= nr::BtnUse;
		if (Hit(EAct::Run) && bRun) Taps |= nr::BtnSprint;
		if (Hit(EAct::Crouch) && (W.bHoldCrouch || bCrouchOn)) Taps |= nr::BtnCrouch;
	}
	void Drop() { bRunOn = bCrouchOn = bSlid = false; Buttons = Taps = 0; Right = Forward = TurnBy = RiseBy = 0.f; Wheel = {}; Stale.fill(true); } // a menu opens or the window goes away: nothing stays pressed

private:
	std::array<bool, size_t(EAct::Count)> Hits{}, Downs{}, Stale{}; bool bWasCar = false, bRunOn = false, bCrouchOn = false, bSlid = false; float CrouchAgo = 9.f, Stood = 9.f, Edge = 0.f;
	static float Trigger(float V) { return V < 0.12f ? 0.f : V; }
};

// Pictures per second: the last half second, and the slowest picture of the last five.
class Meter {
public:
	void Add(float Dt) { if (Dt <= 0.f) return; Last[At] = Dt; At = (At + 1) % Last.size(); Seen = std::min(Seen + 1, Last.size()); ++All; Time += double(Dt); }
	float Now() const { float T = 0.f; int N = 0; for (size_t K = 0; K < Seen && T < 0.5f; ++K) { T += Back(K); ++N; } return T > 0.f ? float(N) / T : 0.f; }
	float Slowest() const { float T = 0.f, Worst = 0.f; for (size_t K = 0; K < Seen && T < 5.f; ++K) { T += Back(K); Worst = std::max(Worst, Back(K)); } return Worst > 0.f ? 1.f / Worst : 0.f; }
	double Average() const { return Time > 0.0 ? double(All) / Time : 0.0; } // since the start
	double Seconds() const { return Time; }
private:
	std::array<float, 1500> Last{}; size_t At = 0, Seen = 0; long long All = 0; double Time = 0.0;
	float Back(size_t K) const { return Last[(At + Last.size() - 1 - K) % Last.size()]; }
};

} // namespace nrt
