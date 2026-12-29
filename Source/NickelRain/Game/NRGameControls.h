// The whole game in Unreal, the part without Unreal in it: which key does what, and what keys, mouse and controller together ask for.
// A copy of Web/src/input.js and the list of acts in Web/src/core.js, without the touch screen. Keys carry the names Unreal gives them;
// "MouseWheel" is the wheel in either direction and is ours. Tests/game_check.cpp proves the behaviour.
#pragma once
#include "Game/NRGameOptions.h"
#include "Trial/NRTrialControls.h"
#include <cmath>
#include <functional>
#include <iterator>
#include <utility>

namespace nrg {

enum class EAct : uint8_t { Forward, Back, Left, Right, Sprint, Crouch, Fire, Aim, Reload, Swap, Melee, Use, Mask, Bag, Kit, Gadget, Order, Shout, Gas, Brake, SteerLeft, SteerRight, Handbrake, Behind, View, Horn, Leave, Map, Pause, Count };
enum class ESet : uint8_t { Foot, Car, All };
struct ActRow { const char* Id; const char* What; const char* Key; const char* Also; const char* Pad; ESet Set; const char* Group; }; // Id: the name in the save file and in texts such as "Hold {use}"
constexpr ActRow Acts[] = { // in the order of EAct
	{"fwd", "Forward", "W", "Up", "", ESet::Foot, "Moving"}, {"back", "Back", "S", "Down", "", ESet::Foot, "Moving"}, {"left", "Left", "A", "Left", "", ESet::Foot, "Moving"}, {"right", "Right", "D", "Right", "", ESet::Foot, "Moving"},
	{"sprint", "Run", "LeftShift", "", "Gamepad_LeftThumbstick", ESet::Foot, "Moving"}, {"crouch", "Crouch, slide while running", "C", "", "Gamepad_FaceButton_Right", ESet::Foot, "Moving"},
	{"fire", "Fire", "LeftMouseButton", "", "Gamepad_RightTrigger", ESet::Foot, "Guns and fists"}, {"aim", "Aim, lean at a corner", "RightMouseButton", "", "Gamepad_LeftTrigger", ESet::Foot, "Guns and fists"}, {"reload", "Reload", "R", "", "Gamepad_FaceButton_Left", ESet::Foot, "Guns and fists"}, {"swap", "Change gun", "Q", "MouseWheel", "Gamepad_FaceButton_Top", ESet::Foot, "Guns and fists"}, {"melee", "Hit", "F", "", "Gamepad_RightThumbstick", ESet::Foot, "Guns and fists"},
	{"use", "Use, hold to work", "E", "", "Gamepad_FaceButton_Bottom", ESet::Foot, "Work"}, {"mask", "Mask, hold", "G", "", "Gamepad_DPad_Up", ESet::Foot, "Work"}, {"bag", "Throw the bag", "T", "", "Gamepad_RightShoulder", ESet::Foot, "Work"}, {"kit", "Set down your kit", "X", "", "Gamepad_DPad_Down", ESet::Foot, "Work"}, {"gadget", "Use a gadget", "H", "", "Gamepad_DPad_Left", ESet::Foot, "Work"},
	{"order", "Order, hold for more", "Z", "MiddleMouseButton", "Gamepad_LeftShoulder", ESet::Foot, "Partners and people"}, {"shout", "Shout", "V", "", "Gamepad_DPad_Right", ESet::Foot, "Partners and people"},
	{"gas", "Gas", "W", "Up", "Gamepad_RightTrigger", ESet::Car, "Driving"}, {"brake", "Brake, then reverse", "S", "Down", "Gamepad_LeftTrigger", ESet::Car, "Driving"}, {"steerL", "Steer left", "A", "Left", "", ESet::Car, "Driving"}, {"steerR", "Steer right", "D", "Right", "", ESet::Car, "Driving"}, {"jump", "Handbrake", "SpaceBar", "", "Gamepad_RightShoulder", ESet::Car, "Driving"},
	{"look", "Look behind", "C", "B", "Gamepad_RightThumbstick", ESet::Car, "In the car"}, {"view", "Driver seat or behind", "Q", "", "Gamepad_FaceButton_Top", ESet::Car, "In the car"}, {"horn", "Horn", "H", "V", "Gamepad_LeftThumbstick", ESet::Car, "In the car"}, {"leave", "Get out", "E", "", "Gamepad_FaceButton_Bottom", ESet::Car, "In the car"},
	{"map", "Map, hold", "Tab", "", "Gamepad_Special_Left", ESet::All, "Always"}, {"pause", "Pause", "P", "", "Gamepad_Special_Right", ESet::All, "Always"}}; // Escape always pauses, whatever is chosen here
static_assert(std::size(Acts) == size_t(EAct::Count), "one row for every act");
constexpr const char* NoKey = "";

// ---- which key ----
inline int ActOf(const std::string& Id) { for (size_t K = 0; K < std::size(Acts); ++K) if (Id == Acts[K].Id) return int(K); return -1; }
inline Options::Keys KeysOf(const Options& O, EAct A) { const ActRow& R = Acts[size_t(A)]; const auto I = O.Bound.find(R.Id); return I != O.Bound.end() ? I->second : Options::Keys{R.Key, R.Also, R.Pad}; }
inline bool SameKey(const std::string& A, const std::string& B) { const auto W = [](const std::string& S) { return S == "MouseWheel" || S == "MouseScrollUp" || S == "MouseScrollDown"; }; return A == B || (W(A) && W(B) && (A == "MouseWheel" || B == "MouseWheel")); }
inline bool Meet(ESet A, ESet B) { return A == B || A == ESet::All || B == ESet::All; }
struct Clash { EAct Act; int Slot; }; // Slot 0 key, 1 second key, 2 button
inline std::vector<Clash> Clashes(const Options& O, EAct A, int Slot, const std::string& Key) { // everything else that this key already does in the same situation
	std::vector<Clash> L; if (Key.empty()) return L; for (size_t K = 0; K < std::size(Acts); ++K) { if (EAct(K) == A || !Meet(Acts[K].Set, Acts[size_t(A)].Set)) continue; const Options::Keys Q = KeysOf(O, EAct(K)); if (Slot == 2) { if (Q.Pad == Key) L.push_back({EAct(K), 2}); } else { if (SameKey(Q.Key, Key)) L.push_back({EAct(K), 0}); if (SameKey(Q.Also, Key)) L.push_back({EAct(K), 1}); } } return L;
}
inline void Bind(Options& O, EAct A, int Slot, const std::string& Key) { Options::Keys Q = KeysOf(O, A); if (Slot == 2) Q.Pad = Key; else { std::string& Other = Slot ? Q.Key : Q.Also; if (!Key.empty() && Other == Key) Other.clear(); (Slot ? Q.Also : Q.Key) = Key; } O.Bound[Acts[size_t(A)].Id] = Q; } // take the key away from the others first: for each clash Bind(O, C.Act, C.Slot, NoKey)
inline void FirstKeys(Options& O, ESet Set) { for (const ActRow& R : Acts) if (R.Set == Set || R.Set == ESet::All) O.Bound.erase(R.Id); }
inline std::string KeyName(const std::string& Key, int Family = 0) { // what stands on the key
	struct Row { const char* Name; const char* Say[3]; }; static constexpr Row Pads[] = {{"Gamepad_FaceButton_Bottom", {"A", "Cross", "B"}}, {"Gamepad_FaceButton_Right", {"B", "Circle", "A"}}, {"Gamepad_FaceButton_Left", {"X", "Square", "Y"}}, {"Gamepad_FaceButton_Top", {"Y", "Triangle", "X"}}, {"Gamepad_LeftShoulder", {"LB", "L1", "L"}}, {"Gamepad_RightShoulder", {"RB", "R1", "R"}}, {"Gamepad_LeftTrigger", {"LT", "L2", "ZL"}}, {"Gamepad_RightTrigger", {"RT", "R2", "ZR"}}, {"Gamepad_Special_Left", {"View", "Create", "Minus"}}, {"Gamepad_Special_Right", {"Menu", "Options", "Plus"}}, {"Gamepad_LeftThumbstick", {"LS", "L3", "LS"}}, {"Gamepad_RightThumbstick", {"RS", "R3", "RS"}}, {"Gamepad_DPad_Up", {"D-pad up", "D-pad up", "D-pad up"}}, {"Gamepad_DPad_Down", {"D-pad down", "D-pad down", "D-pad down"}}, {"Gamepad_DPad_Left", {"D-pad left", "D-pad left", "D-pad left"}}, {"Gamepad_DPad_Right", {"D-pad right", "D-pad right", "D-pad right"}}};
	for (const Row& R : Pads) if (Key == R.Name) return R.Say[std::clamp(Family, 0, 2)];
	static const std::map<std::string, std::string> More{{"LeftMouseButton", "Left click"}, {"RightMouseButton", "Right click"}, {"MiddleMouseButton", "Wheel click"}, {"ThumbMouseButton", "Mouse 4"}, {"ThumbMouseButton2", "Mouse 5"}, {"MouseWheel", "Wheel"}, {"MouseScrollUp", "Wheel up"}, {"MouseScrollDown", "Wheel down"}, {"RightShift", "Right Shift"}, {"RightControl", "Right Ctrl"}, {"LeftAlt", "Alt"}, {"RightAlt", "Right Alt"}, {"Zero", "0"}, {"One", "1"}, {"Two", "2"}, {"Three", "3"}, {"Four", "4"}, {"Five", "5"}, {"Six", "6"}, {"Seven", "7"}, {"Eight", "8"}, {"Nine", "9"}, {"Comma", ","}, {"Period", "."}, {"Slash", "/"}, {"Semicolon", ";"}, {"Hyphen", "-"}, {"Equals", "="}, {"LeftBracket", "["}, {"RightBracket", "]"}, {"Backslash", "\\"}, {"Apostrophe", "'"}, {"Tilde", "`"}, {"CapsLock", "Caps"}};
	const auto I = More.find(Key); return I != More.end() ? I->second : nrt::KeyText(Key.c_str());
}

// ---- what the machine reports in one picture ----
struct Device {
	virtual ~Device() = default;
	virtual bool Down(const std::string& Key) const = 0;  // held at this moment
	virtual bool Hit(const std::string& Key) const = 0;   // went down since the last picture, even if it is up again
	float LX = 0.f, LY = 0.f, RX = 0.f, RY = 0.f, LT = 0.f, RT = 0.f; // sticks -1..1, up and right count up; triggers 0..1; without Unreal's own dead zones
	float MouseX = 0.f, MouseY = 0.f; int Turned = 0;     // counts of the mouse since the last picture, right and up count up. Turned: notches of the wheel, away from him counts up
};
struct Sighting { float X = 0.f, Y = 0.f, Z = 0.f, Yaw = 0.f, Pitch = 0.f, Fov = 78.f; bool bAiming = false; }; // where he looks from: a scope turns as fast on the screen as the bare eye
struct Foe { int Key = 0; float X = 0.f, Y = 0.f, High = 1.25f; };

class Input {
public:
	// after Read()
	float Right = 0.f, Forward = 0.f;     // walking, length at most 1. In the car: steering and gas
	float Gas = 0.f, Brake = 0.f, Steer = 0.f; // Steer: right counts up
	float Left = 0.f, Up = 0.f;           // how far to turn the eye now, radians
	float RawX = 0.f, RawY = 0.f;         // the right stick after its dead zone, for the order wheel; up counts up
	int Turned = 0; bool bMoved = false;  // the mouse moved
	bool bPad = false;                    // a controller was touched last: texts show its buttons
	bool Is(EAct A) const { return Now[size_t(A)]; } bool Hit(EAct A) const { return Edge[size_t(A)]; } // the names of input.js
	bool Any() const { return bAny; }     // anything at all went down
	// a menu is open: the arrows, Enter and Escape, the left stick and the buttons, always the same ones
	struct Menu { bool bUp = false, bDown = false, bLeft = false, bRight = false, bTake = false, bBack = false, bNext = false, bLast = false; } Pick; // bNext, bLast: the pages at the top

	uint32_t Buttons() const { constexpr std::pair<EAct, uint32_t> L[] = {{EAct::Fire, nr::BtnFire}, {EAct::Aim, nr::BtnAim}, {EAct::Sprint, nr::BtnSprint}, {EAct::Crouch, nr::BtnCrouch}, {EAct::Use, nr::BtnUse}, {EAct::Reload, nr::BtnReload}, {EAct::Shout, nr::BtnShout}, {EAct::Bag, nr::BtnThrow}, {EAct::Mask, nr::BtnMask}, {EAct::Melee, nr::BtnMelee}, {EAct::Kit, nr::BtnDeploy}, {EAct::Gadget, nr::BtnGadget}}; uint32_t B = 0; for (const auto& P : L) if (Is(P.first)) B |= P.second; return B; }
	uint32_t Taps() const { uint32_t B = 0; constexpr std::pair<EAct, uint32_t> L[] = {{EAct::Fire, nr::BtnFire}, {EAct::Use, nr::BtnUse}, {EAct::Reload, nr::BtnReload}, {EAct::Shout, nr::BtnShout}, {EAct::Bag, nr::BtnThrow}, {EAct::Melee, nr::BtnMelee}, {EAct::Kit, nr::BtnDeploy}, {EAct::Gadget, nr::BtnGadget}}; for (const auto& P : L) if (Hit(P.first)) B |= P.second; return B; } // a tap between two steps of the rules still counts

	void Drop(bool bAway = false) { Now.fill(false); Edge.fill(false); Was.fill(false); Raw.fill(false); for (size_t K = 0; K < N; ++K) Stale[K] = bAway || !Moves(EAct(K)); Latch = {}; Pick = {}; bAny = false; Right = Forward = Gas = Brake = Steer = Left = Up = 0.f; Turned = 0; Turn_ = 0.f; Last = 0; bSlid = false; } // a menu opens or closes, or the window goes away: nothing stays pressed, and what is held must be let go first. Only who holds a key to walk goes on walking, unless the window was away

	void Read(const Device& D, const Options& O, float Dt, bool bCar, float Slide, const Sighting& S, const std::vector<Foe>* Foes = nullptr, const std::function<bool(const Foe&)>& Sees = {}) {
		const ESet Set = bCar ? ESet::Car : ESet::Foot; if (Set != Set_) { Set_ = Set; for (size_t K = 0; K < N; ++K) if (Moves(EAct(K)) == false) Stale[K] = true; Latch = {}; bSlid = false; }
		bool bBoard = std::fabs(D.MouseX) + std::fabs(D.MouseY) > 0.f || D.Turned != 0, bStick = false; bAny = D.Turned != 0; ++Tick; std::array<std::array<bool, 2>, N> On{}, Rise{}; // [act][board, pad]
		for (size_t K = 0; K < N; ++K) {
			const Options::Keys Q = KeysOf(O, EAct(K)); const auto Held = [&](const std::string& Key) { if (Key.empty()) return false; if (Key == "MouseWheel") return D.Turned != 0; if (Key == "MouseScrollUp") return D.Turned > 0; if (Key == "MouseScrollDown") return D.Turned < 0; return D.Down(Key) || D.Hit(Key); }; const auto Fresh = [&](const std::string& Key) { return !Key.empty() && (Key.rfind("MouseWheel", 0) == 0 || Key.rfind("MouseScroll", 0) == 0 ? Held(Key) : D.Hit(Key)); };
			const bool bEsc = EAct(K) == EAct::Pause && (D.Down("Escape") || D.Hit("Escape")), bHitB = Fresh(Q.Key) || Fresh(Q.Also) || (bEsc && D.Hit("Escape")), bHitP = Fresh(Q.Pad); bool bB = Held(Q.Key) || Held(Q.Also) || bEsc, bP = Held(Q.Pad); bBoard |= bHitB; bStick |= bHitP; bAny |= bHitB || bHitP; const bool bOn = Acts[K].Set == ESet::All || Acts[K].Set == Set;
			if (Stale[K]) { if (bHitB || bHitP || (!bB && !bP)) Stale[K] = false; else bB = bP = false; } if (!bOn) { bB = bP = false; } On[K] = {bB, bP}; Rise[K] = {bB && !Old[K][0], bP && !Old[K][1]}; if (bB && bHitB) Since[K] = Tick; Was[K] = Raw[K]; Raw[K] = bB || bP; Edge[K] = bOn && ((Raw[K] && !Was[K]) || (Raw[K] && (bHitB || bHitP))); Now[K] = Raw[K]; Old[K] = On[K];
		}
		const float Far = std::max(std::hypot(D.LX, D.LY), std::hypot(D.RX, D.RY)); bStick |= Far > 0.45f; if (bStick) bPad = true; else if (bBoard) bPad = false;
		float LX, LY; { const float X1 = O.bSwapSticks ? D.RX : D.LX, Y1 = O.bSwapSticks ? D.RY : D.LY, X2 = O.bSwapSticks ? D.LX : D.RX, Y2 = O.bSwapSticks ? D.LY : D.RY; nrt::Hands::Zone(X1, Y1, O.DeadLeft, 1.15f, LX, LY); nrt::Hands::Zone(X2, Y2, O.DeadRight, O.Curve, RawX, RawY); }
		const auto Axis = [&](EAct A, EAct B) { const bool P = Raw[size_t(A)], Q = Raw[size_t(B)]; return P && Q ? (Since[size_t(A)] >= Since[size_t(B)] ? 1.f : -1.f) : P ? 1.f : Q ? -1.f : 0.f; }; // both at once: the later key wins
		const auto Pull = [&](EAct A) { const std::string B = KeysOf(O, A).Pad; const float V = B == "Gamepad_RightTrigger" ? D.RT : B == "Gamepad_LeftTrigger" ? D.LT : On[size_t(A)][1] ? 1.f : 0.f; return Stale[size_t(A)] || V < 0.12f ? 0.f : V; };
		Right = bCar ? 0.f : Axis(EAct::Right, EAct::Left) + LX; Forward = bCar ? 0.f : Axis(EAct::Forward, EAct::Back) + LY; if (const float L = std::hypot(Right, Forward); L > 1.f) { Right /= L; Forward /= L; } CrouchAgo += Dt; if (Hit(EAct::Crouch)) CrouchAgo = 0.f; Still = Forward > 0.3f ? 0.f : Still + Dt; Gas = Brake = Steer = 0.f;
		if (bCar) { Gas = std::max(On[size_t(EAct::Gas)][0] ? 1.f : 0.f, Pull(EAct::Gas)); Brake = std::max(On[size_t(EAct::Brake)][0] ? 1.f : 0.f, Pull(EAct::Brake)); Steer = std::clamp(Axis(EAct::SteerRight, EAct::SteerLeft) + LX * std::pow(std::fabs(LX), 0.35f), -1.f, 1.f); Right = Steer; Forward = Gas - Brake; }
		// crouch, run and aim: held, or switched on and off
		const auto Sticky = [&](EAct A, bool& L, bool bHoldB, bool bHoldP) { const size_t K = size_t(A); const bool Hold[2] = {bHoldB, bHoldP}; bool bFlip = false; for (int I = 0; I < 2; ++I) if (Rise[K][size_t(I)] || (I == 0 && Edge[K] && On[K][0] && Since[K] == Tick)) { if (Hold[I]) L = false; else bFlip = true; } if (bFlip) { L = !L; if (A == EAct::Sprint) Still = 0.f; } Now[K] = L || (On[K][0] && bHoldB) || (On[K][1] && bHoldP); };
		bool& Run_ = Now[size_t(EAct::Sprint)]; bool& Low = Now[size_t(EAct::Crouch)]; bool& Aim_ = Now[size_t(EAct::Aim)];
		Sticky(EAct::Crouch, Latch.bCrouch, O.bHoldCrouch, O.bPadHoldCrouch); Sticky(EAct::Sprint, Latch.bSprint, O.bHoldSprint, O.bPadHoldSprint); Sticky(EAct::Aim, Latch.bAim, O.bHoldAim, O.bPadHoldAim);
		if (Latch.bSprint && (Still > 0.35f || Hit(EAct::Fire) || (Aim_ && Hit(EAct::Aim)) || ((Latch.bCrouch || bSlid) && CrouchAgo > 0.2f && CrouchAgo < 0.7f))) { Latch.bSprint = false; Run_ = On[size_t(EAct::Sprint)][0] && O.bHoldSprint; } if (Run_ && Hit(EAct::Sprint) && Latch.bAim) Latch.bAim = Aim_ = false;
		if (Slide > 0.f && Latch.bCrouch) bSlid = true; if (bSlid) { if (Slide > 0.f) Latch.bCrouch = Low = !(Run_ && Forward > 0.3f && !Aim_); else bSlid = false; } // whoever still runs at the end of a slide stands up in that very step
		if (Latch.bCrouch && Run_ && Forward > 0.3f && !Aim_ && CrouchAgo > 0.7f) Latch.bCrouch = Low = false; // running stands you up
		Turned = D.Turned; bMoved = D.MouseX != 0.f || D.MouseY != 0.f; Look(D, O, Dt, bCar, S, Foes, Sees); Menus(D, Dt);
	}
private:
	static constexpr size_t N = size_t(EAct::Count); std::array<bool, N> Now{}, Was{}, Raw{}, Edge{}, Stale{}; std::array<std::array<bool, 2>, N> Old{}; std::array<int, N> Since{}; int Tick = 0; ESet Set_ = ESet::Foot; bool bAny = false, bSlid = false; struct { bool bCrouch = false, bSprint = false, bAim = false; } Latch; float CrouchAgo = 9.f, Still = 9.f, Turn_ = 0.f, AimK = 0.f, LastA = 0.f, LastP = 0.f, MenuIn = 0.f; int Last = 0, MenuWas = 0;
	static bool Moves(EAct A) { return A <= EAct::Right || (A >= EAct::Gas && A <= EAct::SteerRight); }
	static float Soft(float K) { K = std::clamp(K, 0.f, 1.f); return K * K * (3.f - 2.f * K); }
	void Look(const Device& D, const Options& O, float Dt, bool bCar, const Sighting& S, const std::vector<Foe>* Foes, const std::function<bool(const Foe&)>& Sees) {
		const bool bAim = S.bAiming && !bCar; AimK += ((bAim ? 1.f : 0.f) - AimK) * (1.f - std::exp(-18.f * Dt)); const float Zoom = bCar ? 1.f : std::min(1.f, std::tan(S.Fov * 0.00872665f) / std::tan(O.Fov * 0.00872665f)), M = 0.0021f * O.Mouse * Zoom * (1.f + (O.MouseAim - 1.f) * AimK); const bool bFull = std::hypot(RawX, RawY) > 0.95f && !bAim && !bCar; Turn_ = std::clamp(Turn_ + (bFull ? Dt / 0.4f : -Dt / 0.12f), 0.f, 1.f); // a stick held to the edge turns faster after a moment
		const float K = Dt * Zoom * (O.Stick + (O.StickAim - O.Stick) * AimK); float SX = -RawX * K * 3.4f * (1.f + 0.5f * Soft(Turn_)), SY = RawY * K * 2.3f * (O.bPadInvert ? -1.f : 1.f); if (bPad && O.AimHelp > 0.f && Foes && !bCar) Help(SX, SY, Dt, O, S, Zoom, *Foes, Sees); else Last = 0;
		Left = -D.MouseX * M + SX; Up = D.MouseY * M * (O.bInvert ? -1.f : 1.f) + SY;
	}
	void Help(float& SX, float& SY, float Dt, const Options& O, const Sighting& S, float Zoom, const std::vector<Foe>& Foes, const std::function<bool(const Foe&)>& Sees) { // controller only. Near somebody in plain sight the stick grows heavier and follows a part of his movement; it never turns the view while both sticks rest
		const Foe* Best = nullptr; float Most = 1.f, BA = 0.f, BP = 0.f; for (const Foe& Q : Foes) { const float DX = Q.X - S.X, DY = Q.Y - S.Y, L = std::hypot(DX, DY); if (L > 40.f || L < 0.6f) continue; const float A = nr::Turned(std::atan2(-DX, DY) - S.Yaw), P = std::atan2(Q.High - S.Z, L) - S.Pitch, W = std::max(0.035f, 0.05f * (0.4f + 0.6f * Zoom) + 0.42f / L), H = std::hypot(A, P * 0.8f) / W; if (H < Most && (!Sees || Sees(Q))) { Best = &Q; Most = H; BA = A; BP = P; } }
		if (!Best) { Last = 0; return; } const float K = std::clamp(O.AimHelp, 0.f, 1.5f), Near = Soft((1.f - Most) * 1.6f), A = BA + S.Yaw, B = BP + S.Pitch, Push = std::hypot(RawX, RawY), Away = Push > 0.3f && SX * BA + SY * BP < 0.f ? 0.35f : 1.f, On = Push > 0.02f || std::hypot(Right, Forward) > 0.3f ? K * Near * Away : 0.f; SX *= 1.f - 0.48f * K * Near * Away; SY *= 1.f - 0.48f * K * Near * Away;
		if (Last == Best->Key && On > 0.f) { const float C = 1.2f * Dt; SX += std::clamp(nr::Turned(A - LastA), -C, C) * std::min(0.7f, 0.45f * On); SY += std::clamp(B - LastP, -C, C) * std::min(0.7f, 0.3f * On); } Last = Best->Key; LastA = A; LastP = B; const float R = std::min(0.5f, Dt * On * (S.bAiming ? 2.4f : 1.1f)); SX += std::clamp(BA, -0.08f, 0.08f) * R; SY += std::clamp(BP, -0.08f, 0.08f) * R * 0.7f;
	}
	void Menus(const Device& D, float Dt) { // a stick held to one side goes on, first after a moment and then faster
		Pick = {}; const auto H = [&](const char* A, const char* B, const char* C) { return D.Hit(A) || D.Hit(B) || (*C && D.Hit(C)); }; Pick.bUp = H("Up", "Gamepad_DPad_Up", ""); Pick.bDown = H("Down", "Gamepad_DPad_Down", ""); Pick.bLeft = H("Left", "Gamepad_DPad_Left", ""); Pick.bRight = H("Right", "Gamepad_DPad_Right", ""); Pick.bTake = H("Enter", "Gamepad_FaceButton_Bottom", "SpaceBar"); Pick.bBack = H("Escape", "Gamepad_FaceButton_Right", "BackSpace"); Pick.bLast = H("PageUp", "Gamepad_LeftShoulder", ""); Pick.bNext = H("PageDown", "Gamepad_RightShoulder", "");
		const int To = std::fabs(D.LY) > 0.55f && std::fabs(D.LY) >= std::fabs(D.LX) ? (D.LY > 0.f ? 1 : 2) : std::fabs(D.LX) > 0.55f ? (D.LX < 0.f ? 3 : 4) : 0; bool bGo = false; if (To != MenuWas) { MenuIn = 0.42f; bGo = To != 0; } else if (To && (MenuIn -= Dt) <= 0.f) { MenuIn = 0.12f; bGo = true; } MenuWas = To; if (bGo) { Pick.bUp |= To == 1; Pick.bDown |= To == 2; Pick.bLeft |= To == 3; Pick.bRight |= To == 4; }
	}
};
} // namespace nrg
