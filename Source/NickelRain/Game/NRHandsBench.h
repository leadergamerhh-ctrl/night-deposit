// The workbench of the garage from close by, without Unreal in it: where the gun and its loose pieces lie on the mat, and what both hands do while one piece is changed.
// Frame of the bench: x to the right, y up, z towards him, metres; 0 is the middle of the mat. The gun lies on its right side, muzzle to the left.
// Nothing here is in the rules yet. Testers start it with nr.Bench (NRHandsBench.cpp).
#pragma once
#include "Game/NRHandsRig.h"
#include <string>

namespace nrh {

enum ESlot { SlotBarrel, SlotSight, SlotMagazine, SlotGrip, SlotAction, SlotCount };
constexpr const char* SlotNames[SlotCount] = {"barrel", "sight", "magazine", "grip", "action"};
struct BenchWords { const char* Name, * Plus, * Minus; };
constexpr BenchWords BenchSays[2][SlotCount] = {{{"Long barrel", "Hits farther away", "Slower to raise"}, {"Tall sight", "Faster on the mark", "Wide from the hip"}, {"Long magazine", "More rounds", "Slower to load"}, {"Broad grip", "Kicks less", "Slower to draw"}, {"Light action", "Fires faster", "Kicks more"}},
	{{"Silencer", "Hardly heard", "Hits less hard"}, {"Fine sight", "Steady far away", "Slower to aim"}, {"Quick magazine", "Loads faster", "Fewer rounds"}, {"Slim grip", "Steady on the run", "Kicks more"}, {"Heavy action", "Hits harder", "Fires slower"}}}; // the words of Docs/PHASE4_STEP2.md section 4, until Core/NRParts.h has them
constexpr BenchWords ShortBarrel = {"Short barrel", "Quick in the hand", "Hits less far"}, HardShells = {"Strong shells", "Hits harder", "Fewer spare rounds"}, Telescope = {"Telescope", "Shows far things close", "Slower to aim"};
inline const BenchWords& Says(int Gun, int Slot, int Kind) { if (Slot == SlotBarrel && Kind == 2 && Gun != 4 && Gun != 5 && Gun != 7 && Gun != 10) return ShortBarrel; if (Slot == SlotSight && Kind == 2 && Gun == 12) return Telescope; if (Slot == SlotMagazine && Kind == 1 && (Gun == 0 || Gun == 6)) return HardShells; return BenchSays[std::clamp(Kind, 1, 2) - 1][std::clamp(Slot, 0, int(SlotCount) - 1)]; }
struct BenchCard { float On = 0, A = 0, X = .5f, Y = .5f; int Slot = 0, Gun = 0, Kind = 1; bool bDone = false; bool bOpen = false; int Work = -1; double T = 0; }; // On: he works at the bench, nothing else is told meanwhile. bOpen, Work, T: for the sounds: the slot he works on, or -1, and the moment of it. A: how much of it is seen. X Y: where in the picture, 0..1
inline BenchCard Card_; // NRScreenHud.h draws it

/** What a model of the view is: which of the five places, and 0 for the old piece, 1 and 2 for those to buy (courier_new_barrel, courier_two_barrel). Slot -1: none of them. */
struct Piece { int Slot = -1, Kind = 0; bool bFront = false; };
constexpr int GunCount = int(std::size(GunNames));
inline bool IsGun(int Gun) { return Gun >= 0 && Gun < GunCount; } // -1: no gun in the hands, they hold the wheel of the car or nothing
inline Piece PieceOf(const char* View, int Gun) {
	if (!IsGun(Gun)) return {};
	const size_t L = std::strlen(GunNames[Gun]); if (std::strncmp(View, GunNames[Gun], L) || View[L] != '_') return {}; const char* T = View + L + 1; Piece P;
	if (!std::strncmp(T, "new_", 4)) { P.Kind = 1; T += 4; } else if (!std::strncmp(T, "two_", 4)) { P.Kind = 2; T += 4; }
	for (int K = 0; K < SlotCount; ++K) if (!std::strcmp(T, SlotNames[K])) P.Slot = K; if (!std::strcmp(T, "stock")) P.Slot = SlotGrip; if (!std::strcmp(T, "front")) { P.Slot = SlotSight; P.bFront = true; } if (Gun < 4 && P.Slot < 0) { if (!std::strcmp(T, "cylinder") || !std::strcmp(T, "drum") || !std::strcmp(T, "rotor")) P.Slot = SlotMagazine; if ((Gun == 0 && !std::strcmp(T, "hammer")) || (Gun == 1 && !std::strcmp(T, "slide")) || (Gun > 1 && !std::strcmp(T, "bolt"))) P.Slot = SlotAction; if (!std::strcmp(T, "ejector")) P.Slot = SlotBarrel; } // the stock of a long gun is its grip, the bead at the muzzle belongs to the sight
	return P; }
inline int Fitted[GunCount][SlotCount] = {}; // what is on each gun, 0 to 2. So far only testers change it (nr.Bench, nr.Fit); the rules will say it with S.Fit
/** Whether there is a model of this kind. */
inline bool Made(int Gun, int Slot, int Kind) { static int All[GunCount][SlotCount] = {}; static bool bKnown = false; if (!bKnown) { bKnown = true; for (int G = 0; G < GunCount; ++G) for (const char* V : Views) if (const Piece P = PieceOf(V, G); P.Slot >= 0) All[G][P.Slot] |= 1 << P.Kind; } return IsGun(Gun) && Slot >= 0 && Slot < SlotCount && (All[Gun][Slot] >> Kind & 1); }
inline int Worn(int Gun, int Slot) { if (!IsGun(Gun)) return 0; const int K = Fitted[Gun][Slot]; return K && Made(Gun, Slot, K) ? K : 0; }
/** Metres that the end of the barrel lies further ahead than that of the old one: there the flash and the smoke come out, and there a bead at the muzzle stands. */
constexpr double Reaches[GunCount][3] = {{0, .051, -.052}, {0, .090, -.084}, {0, .070, -.050}, {0, .080, -.110}, {0, .032, .097}, {0, .045, .136}, {0, .080, -.074}, {0, .060, .164}, {0, .058, -.048}, {0, .064, -.070}, {0, .070, .110}, {0, .070, -.090}, {0, .070, -.120}, {0, .060, -.090}}; // from the ninth on: REACH in Art/kit/arsenal7.py
inline double Reach(int Gun) { return !IsGun(Gun) ? 0. : Reaches[Gun][Worn(Gun, SlotBarrel)]; }
inline bool Silenced(int Gun) { return Gun == 8 || (Gun == 4 || Gun == 5 || Gun == 7 || Gun == 10) && Worn(Gun, SlotBarrel) == 2; }

struct Curl { double Fingers = .2, Thumb = .2; };
struct Bench {
	static constexpr double Reach = .30, Pulled = .72, Aside = 1.10, There = 1.38, Before = 1.80, On = 2.22, Pressed = 2.42, Long = 2.9; // seconds
	static constexpr double Ground = .001;
	struct Bit { V3 Mid, Half; }; // of a piece as it was made, in the frame of the gun, metres
	Pose Gun, Loose[SlotCount], Gone; V3 Pull[SlotCount]; Bit Bits[SlotCount], News[SlotCount]; double Wide = .3, Deep = .1; int G = 0; bool bBig = false; /* its new stock is as long as the mat: it lies there only while he works on it, and the old one leaves the picture */
	static Quat Lying() { return Quat::Axes({0, -1, 0}, {0, 0, -1}, {1, 0, 0}); }
	static V3 Flat(const V3& V) { return {V.Z, -V.X, -V.Y}; } // Lying() * V
	static Pose Laid(const Bit& B, double X, double Z) { const V3 F = Flat(B.Mid); return {{X - F.X, Ground + B.Half.X - F.Y, Z - F.Z}, Lying()}; }

	void Lay(int Gun_, const V3& Low, const V3& High, const Bit (&B)[SlotCount], const Bit (&N)[SlotCount]) { // B: what is on the gun, N: what lies there to be put on. Low, High: the whole gun
		G = Gun_; for (int K = 0; K < SlotCount; ++K) { Bits[K] = B[K]; News[K] = N[K]; } Wide = High.Z - Low.Z; Deep = High.Y - Low.Y; const bool bLong = !OneHanded(G);
		Gun = {{-(High.Z + Low.Z) / 2, Ground + High.X, (High.Y + Low.Y) / 2 - .01}, Lying()};
		const double Far = Gun.P.Z - High.Y, Close = Gun.P.Z - Low.Y; // the edges of the gun, towards the wall and towards him
		const auto Row = [&](std::initializer_list<int> L, double Edge, double Way, double From) { double All = -.045; for (int K : L) All += News[K].Half.Z * 2 + .045; double X = From - All / 2; for (int K : L) { const double W = News[K].Half.Z, H = News[K].Half.Y; Loose[K] = Laid(News[K], X + W, Edge + Way * (.030 + H)); X += W * 2 + .045; } };
		if (bLong) { Row({SlotBarrel, SlotAction, SlotMagazine}, Far, -1, 0); /* the right hand takes the action: from the far left its sleeve would tear */ bBig = News[SlotGrip].Half.Z > .25; Row({SlotSight}, bBig ? Close + .20 : Close, 1, bBig ? 0 : -.30); Row({SlotGrip}, Close, 1, bBig ? .02 : .22); } else { bBig = false; Row({SlotAction, SlotBarrel, SlotSight}, Far, -1, 0); Row({SlotGrip, SlotMagazine}, Close - .075, 1, Wide * .5 + .085); } // on the side of the hand that takes them
		const V3 Ways[SlotCount] = {{0, 0, -1}, {0, 1, 0}, {0, -1, 0}, bLong ? V3{0, -.35, 1} : V3{0, -1, .2}, OneHanded(G) ? V3{0, 0, -1} : V3{0, 1, 0}}; const double Less[SlotCount] = {Bits[0].Half.Z * 1.1 + .03, .07, Bits[2].Half.Y * 1.7 + .03, .09, OneHanded(G) ? Bits[4].Half.Z + .04 : .08};
		for (int K = 0; K < SlotCount; ++K) Pull[K] = Ways[K] * Less[K]; }
	void Drop(int Slot) { if (bBig && Slot == SlotGrip) { Gone = Laid(Bits[Slot], .10, Gun.P.Z + .50); return; } Gone = Laid(Bits[Slot], OneHanded(G) ? -.02 : .02, Gun.P.Z + (OneHanded(G) ? .175 : .17)); }

	static double Part(double T, double A, double B) { return Smooth(std::clamp((T - A) / (B - A), 0.0, 1.0)); }
	static V3 Arc(const V3& A, const V3& B, double U, double High) { V3 P = Mix(A, B, U); P.Y += High * 4 * U * (1 - U); return P; }
	Pose Off(int Slot, double U, double Turn_) const { return {Gun.Q * (Pull[Slot] * U) + Gun.P + V3{0, .012 * U, 0}, Gun.Q * Quat::About({0, 0, 1}, Turn_ * U)}; } // U: 0 on the gun, 1 off it
	double Turns(int Slot) const { return Slot == SlotBarrel ? -1.2 : 0; }
	Pose Old(int Slot, double T) const { if (T < Aside) { const Pose A = Off(Slot, Part(T, Reach, Pulled), Turns(Slot)); if (T <= Pulled) return A; const double U = Part(T, Pulled, Aside); return {Arc(A.P, Gone.P, U, .05), Between(A.Q, Gone.Q, U)}; } return Gone; }
	Pose New(int Slot, double T) const { if (T <= There) return Loose[Slot]; Pose A = Off(Slot, 1 - Part(T, Before, On), Turns(Slot)); if (T >= Before) return A; const double U = Part(T, There, Before); return {Arc(Loose[Slot].P, A.P, U, .05), Between(Loose[Slot].Q, A.Q, U)}; }

	static Pose Hand(const V3& Wrist, V3 Along, V3 Palm) { const V3 X = Along.Unit(), Z = ((Palm - X * Palm.Dot(X)) * -1.0).Unit(); return {Wrist, Quat::Axes(X, Z.Cross(X), Z)}; }
	V3 Middle(const Pose& P, const Bit& B) const { return P * B.Mid; }
	bool LeftWorks(int Slot) const { return Slot == SlotBarrel || Slot == SlotSight || (G == 1 && Slot == SlotAction); } // the slide of the pump gun lies far to the left
	/** Both hands at the moment T. Slot -1: they only rest beside the gun. */
	void Hands(int Slot, double T, double Clock, Pose (&At)[2], Curl (&C)[2]) const { // 0 right, 1 left
		const double Out = std::min(.33, (OneHanded(G) ? .215 : .16) + Wide * .30);
		for (int S = 0; S < 2; ++S) { const double E = S ? -1 : 1, B = std::sin(Clock * 1.3 + S) * .0012; At[S] = Hand({E * Out, .050 + B, .215}, {-E * .34, -.16, -1}, {E * .10, -1, .1}); C[S] = {.20, .15}; }
		if (Slot < 0) return; const int W = LeftWorks(Slot) ? 1 : 0, H = 1 - W; const double E = W ? -1 : 1;
		const auto Grab = [&](const V3& M) { return Hand(M + V3{E * .030, .078, .118}, {-E * .22, -.42, -1}, {0, -1, .35}); };
		const auto Blend = [](const Pose& A, const Pose& B, double U, double High) { return Pose{Arc(A.P, B.P, U, High), Between(A.Q, B.Q, U)}; };
		const Pose Rest_ = At[W]; Pose P = Grab(Middle(Old(Slot, T), Bits[Slot])); double Hold = 1;
		if (T < Reach) { const double U = Part(T, 0, Reach); P = Blend(Rest_, P, U, .02); Hold = Part(T, Reach - .10, Reach); }
		else if (T > Aside) { const Pose N = Grab(Middle(New(Slot, T), News[Slot])); if (T < There) { P = Blend(P, N, Part(T, Aside, There), .05); Hold = 1 - Part(T, Aside, Aside + .09) + Part(T, There - .09, There); } else { P = N; if (T > On) { const double U = Part(T, On, Pressed); P.P.Y -= std::sin(U * Pi) * .006; } if (T > Pressed) { P = Blend(P, Rest_, Part(T, Pressed, Long), .03); Hold = 1 - Part(T, Pressed, Pressed + .12); } } }
		At[W] = P; C[W] = {.20 + .42 * Hold, .15 + .75 * Hold};
		const double Still = Part(T, .05, .32) * (1 - Part(T, Pressed, Long)); // the other hand keeps the gun where it lies
		const Pose K = Hand(Gun.P + Gun.Q * V3{0, OneHanded(G) ? -.035 : -.01, 0} + V3{-E * std::clamp(Wide * .40, .085, .16), .066, .132}, {E * .25, -.38, -1}, {0, -1, .3}); At[H] = Blend(At[H], K, Still, .015); C[H] = {.20 + .25 * Still, .15 + .4 * Still}; }
};

} // namespace nrh
