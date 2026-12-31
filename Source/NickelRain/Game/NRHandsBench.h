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
constexpr BenchWords BenchSays[SlotCount] = {{"Long barrel", "Hits farther away", "Slower to raise"}, {"Tall sight", "Faster on the mark", "Hard to hide"}, {"Long magazine", "Four more rounds", "Slower to load"}, {"Broad grip", "Kicks less", "Hard to hide"}, {"Light action", "Fires faster", "Kicks more"}}; // examples; the real words come with the contract of step 2
struct BenchCard { float On = 0, A = 0, X = .5f, Y = .5f; int Slot = 0; bool bDone = false; }; // On: he works at the bench, nothing else is told meanwhile. A: how much of it is seen. X Y: where in the picture, 0..1
inline BenchCard Card_; // NRScreenHud.h draws it

/** Which of the five a model of the view is, or -1. The stock of a long gun is its grip. */
inline int SlotOf(const char* View, int Gun) {
	const size_t L = std::strlen(GunNames[Gun]); if (std::strncmp(View, GunNames[Gun], L) || View[L] != '_') return -1; const char* T = View + L + 1;
	for (int K = 0; K < SlotCount; ++K) if (!std::strcmp(T, SlotNames[K])) return K; return !std::strcmp(T, "stock") ? int(SlotGrip) : -1; }
/** Which of the five a new piece belongs to (courier_new_barrel), or -1. */
inline int NewOf(const char* View, int Gun) { const size_t L = std::strlen(GunNames[Gun]); if (std::strncmp(View, GunNames[Gun], L) || std::strncmp(View + L, "_new_", 5)) return -1; for (int K = 0; K < SlotCount; ++K) if (!std::strcmp(View + L + 5, SlotNames[K])) return K; return !std::strcmp(View + L + 5, "stock") ? int(SlotGrip) : -1; }
/** Where the new piece has no model of its own yet it is the old one, longer or broader. In the frame of the gun. */
constexpr V3 NewSize[SlotCount] = {{1, 1, 1.28}, {1, 1.5, 1}, {1, 1.25, 1}, {1.3, 1.06, 1.04}, {1.04, 1.04, 1}};
inline bool Fitted[8][SlotCount] = {}; // what a tester has put on
constexpr double Longer[8] = {0, 0, 0, 0, .032, .045, .080, .060}; // metres that the new barrel reaches further than the old one: there the flash and the smoke come out
inline bool Own[8][SlotCount] = {};     // its new piece has a model of its own
inline V3 Shift[8][SlotCount];          // and how far it moves so that it still sits where the old one was fastened: a barrel at its rear, a sight at its foot, a magazine at its top
constexpr V3 Fast[SlotCount] = {{0, 0, 1}, {0, -1, 0}, {0, 1, 0}, {0, 0, 0}, {0, 0, 0}};

struct Curl { double Fingers = .2, Thumb = .2; };
struct Bench {
	static constexpr double Reach = .30, Pulled = .72, Aside = 1.10, There = 1.38, Before = 1.80, On = 2.22, Pressed = 2.42, Long = 2.9; // seconds
	static constexpr double Ground = .001;
	struct Bit { V3 Mid, Half; }; // of a piece as it was made, in the frame of the gun, metres
	Pose Gun, Loose[SlotCount], Gone; V3 Pull[SlotCount]; Bit Bits[SlotCount], News[SlotCount]; double Wide = .3, Deep = .1; int G = 0; bool bBig = false; /* its new stock is as long as the mat: it lies there only while he works on it, and the old one leaves the picture */
	static Quat Lying() { return Quat::Axes({0, -1, 0}, {0, 0, -1}, {1, 0, 0}); }
	static V3 Flat(const V3& V) { return {V.Z, -V.X, -V.Y}; } // Lying() * V
	static Pose Laid(const Bit& B, double X, double Z) { const V3 F = Flat(B.Mid); return {{X - F.X, Ground + B.Half.X - F.Y, Z - F.Z}, Lying()}; }
	static V3 Times(const V3& A, const V3& B) { return {A.X * B.X, A.Y * B.Y, A.Z * B.Z}; }
	V3 Size(int Slot) const { return Own[G][Slot] ? V3{1, 1, 1} : NewSize[Slot]; }

	void Lay(int Gun_, const V3& Low, const V3& High, const Bit (&B)[SlotCount], const Bit (&N)[SlotCount]) { // N: of the new pieces that have a model. Low, High: the whole gun
		G = Gun_; for (int K = 0; K < SlotCount; ++K) { Bits[K] = B[K]; News[K] = Own[G][K] ? N[K] : Bit{Times(B[K].Mid, NewSize[K]), Times(B[K].Half, NewSize[K])}; } Wide = High.Z - Low.Z; Deep = High.Y - Low.Y; const bool bLong = !OneHanded(G);
		Gun = {{-(High.Z + Low.Z) / 2, Ground + High.X, (High.Y + Low.Y) / 2 - .01}, Lying()};
		for (int K = 0; K < SlotCount; ++K) { Shift[G][K] = {}; if (Own[G][K]) continue; const V3 M = Bits[K].Mid, H = Bits[K].Half, F = Fast[K], Z = NewSize[K]; Shift[G][K] = {(M.X + H.X * F.X) * (1 - Z.X), (M.Y + H.Y * F.Y) * (1 - Z.Y), (M.Z + H.Z * F.Z) * (1 - Z.Z)}; }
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
	Pose New(int Slot, double T) const { if (T <= There) return Loose[Slot]; Pose A = Off(Slot, 1 - Part(T, Before, On), Turns(Slot)); A.P = A.P + A.Q * Shift[G][Slot]; if (T >= Before) return A; const double U = Part(T, There, Before); return {Arc(Loose[Slot].P, A.P, U, .05), Between(Loose[Slot].Q, A.Q, U)}; }

	static Pose Hand(const V3& Wrist, V3 Along, V3 Palm) { const V3 X = Along.Unit(), Z = ((Palm - X * Palm.Dot(X)) * -1.0).Unit(); return {Wrist, Quat::Axes(X, Z.Cross(X), Z)}; }
	V3 Middle(const Pose& P, const Bit& B) const { return P * B.Mid; }
	bool LeftWorks(int Slot) const { return Slot == SlotBarrel || Slot == SlotSight; }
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
