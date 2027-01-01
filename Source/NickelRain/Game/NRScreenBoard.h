// The screen, the part without Unreal in it: the pin board over the planning table. What he found out between two jobs hangs here as photographs and notes, at most five of them on red pins.
// The rules own what he knows, what hangs and for how long (Core/NRSpy.h, Notebook). This file draws it, big on the screen or small on the board in the garage, and says which card the mouse means.
#pragma once
#include "Game/NRScreenMenu.h"
#include "Trial/NRTrialRules.h"
#include "Core/NRSpy.h"

namespace nrs {

struct BoardShow { // Known: bits of ESpied he knows tonight. Hung: those on red pins. Left: nights, with tonight. Pick: the card he looks at, -1 none
	bool bOn = false; uint32_t Known = 0, Hung = 0; int Left[nr::FactCount] = {}; int Pick = -1;
	bool Has(int K) const { return (Known >> K & 1u) != 0; } bool Hangs(int K) const { return Has(K) && (Hung >> K & 1u) != 0; }
	int Pins() const { int N = 0; for (int K = 0; K < nr::FactCount; ++K) N += Hangs(K); return N; }
	static BoardShow Of(const nr::Notebook& B, int OfNight) { BoardShow S; S.bOn = true; S.Known = B.Bits(OfNight); S.Hung = B.Hung & S.Known; for (int K = 0; K < nr::FactCount; ++K) S.Left[K] = B.Left(nr::ESpied(K), OfNight); return S; }
};

class PinBoard {
public:
	static constexpr float Wide = 1000.f, High = 625.f;         // the board in its own measure: 1.6 x 1.0 m
	float Overflow = 0.f;                                       // how far a word reaches out of its card or its strip, for the check
	struct Spot { Box B; int N = 0; }; std::vector<Spot> Cards; // where the cards hang in the last picture

	int Under(const Hands& H) const { for (const Spot& C : Cards) if (C.B.Has(H.X, H.Y)) return C.N; return -1; }

	/** Over the whole screen, with the keys below it. Pick is then the card under the mouse, or the last one. */
	void Page(Sheet& P, const BoardShow& S, float Dt, bool bStill) {
		if (!S.bOn) { In = 0.f; Cards.clear(); return; } In = bStill ? 1.f : std::min(1.f, In + Dt * 4.f); const float Ease = 1.f - (1.f - In) * (1.f - In);
		P.Rect(0.f, 0.f, P.W, P.H, Rgb(0x05060a, .80f * Ease)); const float Foot = P.Em(2.1f), W = std::min(P.W - 36.f, (P.H - 30.f - Foot) * Wide / High), H = W * High / Wide, X = (P.W - W) * .5f, Y = (P.H - Foot - H) * .5f + (1.f - Ease) * 26.f;
		P.Veil = Ease; P.Glow(X + 4.f, Y + 10.f, W - 8.f, H, 26.f, Rgb(0, .6f)); Draw(P, {X, Y, W, H}, S, true);
		Sheet::Style Q = P.Plain(P.Em(), Rgb(0xd8c9a6)); Q.CapSize = P.Em(.8f); const bool bHung = S.Pick >= 0 && S.Hangs(S.Pick), bFull = S.Pins() >= nr::MostPins;
		const std::string Take = S.Pick < 0 ? "" : bHung ? "{use}  Take it down      " : bFull ? "All five pins are used. Take one down first.      " : "{use}  Hang it up      ", Out = P.bPad ? "{=Gamepad_FaceButton_Right}  Leave" : "{=Escape}  Leave";
		P.Say(X, Y + H + 8.f, W, Take + Out, Q, EAt::Middle); P.Veil = 1.f;
	}

	/** The board itself, into any room with the shape 1.6 to 1. bWords: with the line for the card he looks at. */
	void Draw(Sheet& P, const Box& R, const BoardShow& S, bool bWords) {
		U = R.W / Wide; OX = R.X; OY = R.Y; Cards.clear(); Overflow = 0.f; Ground(P);
		int Pick = S.Pick; if (Pick < 0 || !S.Has(Pick)) { Pick = -1; for (int K = nr::FactCount; K-- > 0;) if (S.Hangs(K)) Pick = K; }
		for (int K = 0; K < nr::FactCount; ++K) if (!S.Has(K)) Empty(P, K);
		Cutting(P);
		for (int Turn_ = 0; Turn_ < 2; ++Turn_) for (int K = 0; K < nr::FactCount; ++K) if (S.Has(K) && S.Hangs(K) == (Turn_ == 1)) Card_(P, K, S, bWords && K == S.Pick);
		for (int T = 0; T < nr::StringCount; ++T) if (const auto& D = nr::Strings[T]; S.Hangs(int(D.A)) && S.Hangs(int(D.B))) String(P, PinOf(int(D.A)), PinOf(int(D.B)), D.Name);
		for (int K = 0; K < nr::FactCount; ++K) if (S.Hangs(K)) Pin(P, PinOf(K), true);
		Strip(P, S, Pick);
	}

private:
	float U = 1.f, OX = 0.f, OY = 0.f, In = 0.f; static constexpr float CW = 226.f, CH = 158.f;
	static Point MiddleOf(int K) { return {136.f + float(K % 4) * 242.7f, 103.f + float(K / 4) * 166.f}; }
	static float Lean(int K) { return std::sin(float(K) * 2.4f + .7f) * .045f; }
	static Point PinOf(int K) { const Point M = MiddleOf(K); return {M.X, M.Y - CH * .5f + 9.f}; }
	static float Dice_(int N) { const float V = std::sin(float(N) * 12.9898f) * 43758.547f; return V - std::floor(V); }
	float X(float V) const { return OX + V * U; } float Y(float V) const { return OY + V * U; }
	void Rect(Sheet& P, float AX, float AY, float W, float H, Colour C) const { P.Rect(X(AX), Y(AY), W * U, H * U, C); }
	void Line(Sheet& P, std::vector<Point> L, float N, Colour C, bool bClosed = false) const { for (Point& Q : L) Q = {X(Q.X), Y(Q.Y)}; P.Line(L, N * U, C, bClosed); }
	void Fill(Sheet& P, std::vector<Point> L, Colour C) const { for (Point& Q : L) Q = {X(Q.X), Y(Q.Y)}; P.Fill(L, C); }

	void Ground(Sheet& P) const { // an oak frame, cork, and the paler places where things hung for years
		P.RectDown(OX, OY, Wide * U, High * U, Rgb(0x6b4526), Rgb(0x4a2d17)); Rect(P, 3.f, 3.f, 994.f, 2.f, Rgb(0xa2713f, .7f)); for (int K = 0; K < 26; ++K) Rect(P, 4.f + Dice_(K) * 700.f, K < 13 ? 4.f + Dice_(K + 40) * 7.f : High - 11.f + Dice_(K + 40) * 7.f, 120.f + Dice_(K + 80) * 160.f, .7f, Rgb(0x2b190c, .35f));
		P.RectDown(X(13.f), Y(13.f), 974.f * U, 599.f * U, Rgb(0xa97b4c), Rgb(0x8d6239)); // cork
		for (int K = 0; K < 620; ++K) { const float A = 15.f + Dice_(K) * 962.f, B = 15.f + Dice_(K + 1700) * 588.f, N = 1.6f + Dice_(K + 3100) * 4.6f, O = Dice_(K + 900) * 3.f; Fill(P, {{A, B}, {A + N, B + O * .4f}, {A + N * .8f, B + N * .7f}, {A - N * .2f, B + N * .5f}}, K % 3 ? Rgb(0x5d3c1e, .34f) : Rgb(0xd0a673, .36f)); }
		P.RectDown(X(13.f), Y(13.f), 974.f * U, 12.f * U, Rgb(0, .42f), Rgb(0, 0.f)); P.RectAcross(X(13.f), Y(13.f), 9.f * U, 599.f * U, Rgb(0, .30f), Rgb(0, 0.f)); // the shade of the frame
	}
	void Empty(Sheet& P, int K) const { const Point M = MiddleOf(K); const float W = CW * .78f, H = CH * .80f; P.TurnTo(Lean(K + 5), 1.f, X(M.X), Y(M.Y)); Rect(P, M.X - W * .5f, M.Y - H * .5f, W, H, Rgb(0xe0b985, .11f)); P.TurnBack(); for (int Q = 0; Q < 3; ++Q) P.Disc(X(M.X + Dice_(K * 7 + Q) * 60.f - 30.f), Y(M.Y - 52.f + Dice_(K * 9 + Q) * 16.f), 1.3f * U, Rgb(0x3a2410, .75f)); }
	void Cutting(Sheet& P) const { // always there, under the cards: with an empty board it is all he has
		const Point M{500.f, 270.f}; const float W = 330.f, H = 330.f, L = M.X - W * .5f, T = M.Y - H * .5f; P.TurnTo(-.035f, 1.f, X(M.X), Y(M.Y)); Rect(P, L + 3.f, T + 5.f, W, H, Rgb(0, .34f));
		std::vector<Point> E; for (int K = 0; K <= 22; ++K) E.push_back({L + W * float(K) / 22.f, T + Dice_(K + 11) * 4.f}); for (int K = 0; K <= 22; ++K) E.push_back({L + W - W * float(K) / 22.f, T + H - Dice_(K + 51) * 5.f}); Fill(P, E, Rgb(0xd9cda9));
		P.Word(EFont::NewsBold, 25.f * U, X(M.X), Y(T + 36.f), Rgb(0x1d1812), "My safe is the best in town,", EAt::Middle); P.Word(EFont::NewsBold, 25.f * U, X(M.X), Y(T + 64.f), Rgb(0x1d1812), "says Moreau", EAt::Middle); Rect(P, L + 18.f, T + 76.f, W - 36.f, 1.2f, Rgb(0x1d1812, .7f));
			P.Word(EFont::NewsItalic, 15.5f * U, X(M.X), Y(T + 94.f), Rgb(0x1d1812), "The pawnbroker of Canal Street sleeps well", EAt::Middle); Front(P, L + 18.f, T + 104.f, W - 36.f, 118.f); for (int C = 0; C < 2; ++C) for (int K = 0; K < 10; ++K) Rect(P, L + 18.f + float(C) * 152.f, T + 233.f + float(K) * 8.6f, K == 9 ? 60.f : 128.f + Dice_(K + C * 20) * 14.f, 2.6f, Rgb(0x1d1812, .42f));
		P.TurnBack(); Pin(P, {M.X, T + 9.f}, false);
	}
	void Front(Sheet& P, float AX, float AY, float W, float H) const { // the shop, as coarse as an old newspaper prints it
		Rect(P, AX, AY, W, H, Rgb(0x8d8672)); Rect(P, AX, AY + H * .84f, W, H * .16f, Rgb(0x4b463a)); Rect(P, AX + W * .16f, AY, W * .68f, H * .84f, Rgb(0x5d5748)); Rect(P, AX + W * .20f, AY + H * .30f, W * .60f, H * .13f, Rgb(0xc9c1a6)); P.Word(EFont::Heavy, 13.f * U, X(AX + W * .5f), Y(AY + H * .41f), Rgb(0x2b271e), "MOREAU'S LOANS", EAt::Middle);
		for (const float A : {.20f, .58f}) Rect(P, AX + W * A, AY + H * .48f, W * .22f, H * .30f, Rgb(0x25221b)); Rect(P, AX + W * .45f, AY + H * .48f, W * .10f, H * .36f, Rgb(0x332f26)); for (int K = 0; K < 3; ++K) P.Disc(X(AX + W * .5f + (float(K) - 1.f) * 9.f), Y(AY + H * (K == 1 ? .20f : .12f)), 4.6f * U, Rgb(0xd8d0b4)); for (int K = 0; K < 4; ++K) Rect(P, AX + W * (.24f + .165f * float(K)), AY + H * .03f, W * .06f, H * .06f + (K == 1 || K == 2 ? 0.f : H * .12f), Rgb(0x2b271e)); for (float V = 2.f; V < H; V += 3.f) Rect(P, AX, AY + V, W, .8f, Rgb(0xd9cda9, .16f));
	}
	void Pin(Sheet& P, Point A, bool bRed) const { const float R = bRed ? 7.4f : 4.6f; P.Oval(X(A.X + 4.f), Y(A.Y + 6.f), R * U, R * .7f * U, Rgb(0, .40f)); P.Disc(X(A.X), Y(A.Y), R * U, bRed ? Rgb(0x8c1119) : Rgb(0x6d6a62)); P.Disc(X(A.X - .6f), Y(A.Y - .9f), R * .78f * U, bRed ? Rgb(0xd62a32) : Rgb(0xa8a498)); P.Disc(X(A.X - R * .32f), Y(A.Y - R * .36f), R * .25f * U, Rgb(0xffe6df, .85f)); }
	void String(Sheet& P, Point A, Point B, const char* Name) { // a red thread from pin to pin, with a tag
		std::vector<Point> L, D; for (int K = 0; K <= 16; ++K) { const float T = float(K) / 16.f, Sag = 4.f * T * (1.f - T) * 15.f; L.push_back({A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T + Sag}); D.push_back({L.back().X + 3.f, L.back().Y + 5.f}); }
		Line(P, D, 2.4f, Rgb(0, .32f)); Line(P, L, 2.6f, Rgb(0xb3151e)); const Point M = L[8]; const float FS = 16.f, W = P.Width(EFont::NewsItalic, FS * U, Name) / U + 20.f; Rect(P, M.X - W * .5f + 2.f, M.Y - 3.f, W, 23.f, Rgb(0, .32f)); Rect(P, M.X - W * .5f, M.Y - 6.f, W, 23.f, Rgb(0xefe4c4)); Rect(P, M.X - W * .5f, M.Y - 6.f, 3.f, 23.f, Rgb(0xb3151e)); P.Word(EFont::NewsItalic, FS * U, X(M.X + 1.f), Y(M.Y + 10.5f), Rgb(0x231b10), Name, EAt::Middle);
	}
	void Card_(Sheet& P, int K, const BoardShow& S, bool bPick) {
		const Point M = MiddleOf(K), N = PinOf(K); const nr::FactDef& F = nr::Facts[K]; const bool bHung = S.Hangs(K), bPhoto = F.How == nr::EHow::Camera; const float W = bPhoto ? 186.f : 198.f, H = CH, L = M.X - W * .5f, T = M.Y - H * .5f; P.TurnTo(bPick ? 0.f : Lean(K) * (bHung ? 1.f : 1.9f), bPick ? 1.06f : 1.f, X(N.X), Y(N.Y));
		for (int Q = 3; Q > 0; --Q) Rect(P, L - float(Q) + 4.f, T - float(Q) + 7.f, W + 2.f * float(Q), H + 2.f * float(Q), Rgb(0, .13f)); if (bPick) Rect(P, L - 4.f, T - 4.f, W + 8.f, H + 8.f, Rgb(0xf2a541)); Rect(P, L, T, W, H, bPhoto ? Rgb(0xf0ece0) : F.How == nr::EHow::Print ? Rgb(0xcfae78) : Rgb(0xefe4c4));
		const Colour InkC = Rgb(0x231b10); float Top = 0.f;
		if (bPhoto) { Rect(P, L + 9.f, T + 19.f, W - 18.f, 84.f, Rgb(0x2c2a27)); P.RectDown(X(L + 9.f), Y(T + 19.f), (W - 18.f) * U, 84.f * U, Rgb(0x75716a, .9f), Rgb(0x35322d, .9f)); Sketch(P, K, L + 9.f, T + 19.f, W - 18.f, 84.f, Rgb(0xdedad0), Rgb(0x191815)); Top = T + 105.f; }
		else { if (F.How != nr::EHow::Print) { for (int Q = 0; Q < 7; ++Q) Rect(P, L + 8.f, T + 27.f + float(Q) * 18.5f, W - 16.f, .9f, Rgb(0x6f8fae, .38f)); Rect(P, L + 22.f, T, .9f, H, Rgb(0xb3151e, .42f)); } Sketch(P, K, L + 27.f, T + 21.f, W - 42.f, 78.f, InkC, Rgb(0xb3151e)); Top = T + 101.f; }
		// its name, and the nights it still holds as strokes
		const int N_ = std::clamp(S.Left[K], 1, 5); const float FS = 17.5f; Sheet::Style Q = P.Plain(FS * U, InkC, 1.04f); Q.Font = EFont::Strong; const float TW = (W - (bPhoto ? 18.f : 36.f)) * U, TX = X(bPhoto ? L + 9.f : L + 27.f), Used = P.Say(TX, Y(Top), TW, F.Name, Q); const float Low = T + H - 7.f; Overflow = std::max(Overflow, Y(Top) + Used - Y(Low - 11.f));
		const std::string Word = N_ == 1 ? "tonight only" : "nights"; const float WW = P.Word(EFont::NewsItalic, 14.5f * U, X(L + W - 9.f), Y(Low), Rgb(N_ == 1 ? 0xa3141c : 0x4a3d28), Word, EAt::Right) / U; if (N_ > 1) for (int J = 0; J < N_; ++J) { const float A = L + W - 15.f - WW - float(N_ - J) * 6.f; Line(P, {{A + 1.6f, Low - 11.f}, {A - .6f, Low + .5f}}, 1.9f, InkC); }
		if (!bHung) { Rect(P, L, T, W, H, Rgb(0x1a120a, bPick ? .06f : .26f)); } P.TurnBack(); if (!bHung) Pin(P, {N.X, N.Y}, false); Cards.push_back({{X(M.X - CW * .5f), Y(T), CW * U, H * U}, K});
	}
	void Strip(Sheet& P, const BoardShow& S, int Pick) { // one line below: what the card changes tonight. And the pins that are still free
		const float L = 26.f, T = 528.f, W = 800.f, H = 74.f; P.TurnTo(.004f, 1.f, X(L), Y(T)); Rect(P, L + 3.f, T + 5.f, W, H, Rgb(0, .34f)); Rect(P, L, T, W, H, Rgb(0xefe4c4)); Rect(P, L, T, 5.f, H, Rgb(0xb3151e)); const float TW = (W - 34.f) * U;
		if (Pick < 0) P.Word(EFont::NewsBold, 31.f * U, X(L + W * .5f), Y(T + 47.f), Rgb(0x231b10), S.Known ? "Nothing hangs. Tonight as always." : std::string(nr::EmptyBoard) + ".", EAt::Middle);
		else { Sheet::Style Q = P.Plain(21.f * U, Rgb(0x231b10), 1.16f); Q.Bold = Rgb(0x8c1119); std::string Say = (S.Hangs(Pick) ? "*With this:* " : "*If you hang it up:* ") + std::string(nr::Facts[Pick].With); for (const auto& D : nr::Strings) if ((int(D.A) == Pick || int(D.B) == Pick) && S.Hangs(int(D.A)) && S.Hangs(int(D.B))) Say += " *" + std::string(D.Name) + ":* " + D.With;
			float Tall = P.Tall(TW, Say, Q); for (int K = 0; K < 8 && Tall > (H - 8.f) * U; ++K) { Q.Size *= .95f; Tall = P.Tall(TW, Say, Q); } Overflow = std::max(Overflow, Tall - H * U); P.Say(X(L + 20.f), Y(T) + (H * U - Tall) * .5f, TW, Say, Q); }
		P.TurnBack(); const int Free = nr::MostPins - std::min(nr::MostPins, S.Pins()); for (int K = 0; K < Free; ++K) Pin(P, {850.f + float(K) * 24.f, 551.f + Dice_(K + 3) * 5.f}, true); P.Word(EFont::NewsItalic, 17.f * U, X(900.f), Y(590.f), Rgb(0x2b190c), Free == 0 ? "no pin left" : Free == 1 ? "1 pin left" : std::to_string(Free) + " pins left", EAt::Middle);
	}
	/** One small picture for each fact: A what is light in a photograph or ink on a note, B the darkest or the red. */
	void Sketch(Sheet& P, int K, float AX, float AY, float W, float H, Colour A, Colour B) const {
		const float M = AX + W * .5f, N = AY + H * .5f; const auto At = [&](float QX, float QY) { return Point{M + QX, N + QY}; }; const auto Box_ = [&](float QX, float QY, float QW, float QH, Colour C) { Rect(P, M + QX, N + QY, QW, QH, C); }; const auto Ring = [&](float QX, float QY, float R, float T, Colour C) { P.Circle(X(M + QX), Y(N + QY), R * U, T * U, C); }; const auto Dot = [&](float QX, float QY, float R, Colour C) { P.Disc(X(M + QX), Y(N + QY), R * U, C); };
		switch (nr::ESpied(K)) {
		case nr::ESpied::Round: Line(P, {At(-66, -28), At(58, -28), At(58, 30), At(-66, 30)}, 1.8f, A, true); Line(P, {At(-20, 30), At(-4, 30)}, 5.f, Rgb(0xefe4c4)); Line(P, {At(-50, 18), At(-50, -14), At(-8, -14), At(-8, 8), At(40, 8), At(40, -16)}, 2.2f, B); Fill(P, {At(40, -24), At(34, -13), At(46, -13)}, B); for (const Point& Q : {Point{-50, 18}, Point{-8, -14}, Point{40, 8}}) Dot(Q.X, Q.Y, 3.6f, B); break;
		case nr::ESpied::Furs: Line(P, {At(-70, -26), At(70, -26)}, 2.6f, A); for (int I = 0; I < 3; ++I) { const float C = -44.f + 44.f * float(I); Line(P, {At(C, -26), At(C, -19)}, 1.6f, A); Fill(P, {At(C - 7, -19), At(C + 7, -19), At(C + 17, -9), At(C + 19, 31), At(C - 19, 31), At(C - 17, -9)}, I == 1 ? Mix(A, B, .15f) : Mix(A, B, .5f)); for (int J = 0; J < 6; ++J) Line(P, {At(C - 14 + 5.4f * float(J), -6.f + 3.f * float(J % 2)), At(C - 15 + 5.8f * float(J), 27)}, 1.1f, Fade(B, .55f)); Line(P, {At(C, -17), At(C, 31)}, 1.5f, B); } break;
		case nr::ESpied::Lever: Box_(-26, -34, 52, 66, Mix(A, B, .45f)); Box_(-21, -29, 42, 56, Mix(A, B, .75f)); for (int I = 0; I < 3; ++I) Box_(-15 + 12.f * float(I), 6, 7, 15, A); Line(P, {At(0, -4), At(23, -22)}, 5.f, A); Dot(24, -23, 5.4f, B); Dot(0, -4, 5.f, A); Line(P, {At(-8, -34), At(-8, -42)}, 3.f, A); break;
		case nr::ESpied::Way: Line(P, {At(-62, -32), At(-36, 32)}, 1.8f, A); Line(P, {At(62, -32), At(36, 32)}, 1.8f, A); Box_(-24, -14, 48, 30, A); Box_(-20, -10, 40, 10, Rgb(0xefe4c4)); Dot(-15, 17, 6.f, A); Dot(15, 17, 6.f, A); Line(P, {At(-34, -26), At(34, 28)}, 3.f, B); Line(P, {At(34, -26), At(-34, 28)}, 3.f, B); break;
		case nr::ESpied::Number: Dot(0, 0, 36.f, Mix(A, B, .55f)); Dot(0, 0, 31.f, Mix(A, B, .88f)); for (int I = 0; I < 20; ++I) { const float R = float(I) * .314159f, C = std::cos(R), O = std::sin(R); Line(P, {At(C * 30, O * 30), At(C * (I % 5 ? 26.f : 22.f), O * (I % 5 ? 26.f : 22.f))}, I % 5 ? 1.2f : 2.2f, A); } Dot(0, 0, 13.f, A); Dot(0, 0, 9.f, Mix(A, B, .4f)); Fill(P, {At(0, -41), At(-5, -33), At(5, -33)}, A); break;
		case nr::ESpied::Cash: for (int I = 0; I < 3; ++I) { const float QY = 20.f - 13.f * float(I), QX = -6.f * float(I % 2); Box_(-44 + QX, QY - 10, 62, 11, A); Box_(-42 + QX, QY - 8, 58, 7, Rgb(0xefe4c4)); Box_(-20 + QX, QY - 10, 14, 11, B); } Ring(46, -6, 17.f, 2.f, A); Line(P, {At(46, -6), At(46, -18)}, 2.f, A); Line(P, {At(46, -6), At(54, -2)}, 2.f, A); break;
		case nr::ESpied::Line: Line(P, {At(-74, 12), At(-40, 12), At(-30, 2), At(-8, 2)}, 2.2f, A); Line(P, {At(32, 2), At(52, 2), At(62, -10), At(76, -10)}, 2.2f, A); Box_(-9, -13, 42, 29, A); Box_(-5, -9, 34, 21, Rgb(0xefe4c4)); Dot(3, 5, 4.f, A); Dot(21, -2, 3.f, B); for (int I = 0; I < 3; ++I) { std::vector<Point> L = P.Arc(12.f, -18.f, 9.f + 7.f * float(I), 9.f + 7.f * float(I), 3.9f, 5.52f); for (Point& Q : L) Q = At(Q.X, Q.Y + 6.f); Line(P, L, 1.8f, B); } break;
		case nr::ESpied::Beat: Line(P, {At(-72, 24), At(72, 24)}, 1.8f, A); Line(P, {At(-72, 32), At(72, 32)}, 1.2f, A); Dot(-30, -18, 7.f, A); Box_(-40, -27, 20, 4, A); Box_(-36, -33, 12, 7, A); Fill(P, {At(-38, -9), At(-22, -9), At(-20, 8), At(-40, 8)}, A); Line(P, {At(-34, 8), At(-39, 23)}, 4.f, A); Line(P, {At(-26, 8), At(-20, 23)}, 4.f, A); for (int I = 0; I < 4; ++I) Box_(-4 + 15.f * float(I), 9, 9, 2.6f, B); Fill(P, {At(66, 10), At(56, 4), At(56, 16)}, B); break;
		case nr::ESpied::Side: Box_(-34, -40, 68, 80, A); for (int I = 0; I < 7; ++I) { Box_(-28, -31 + 9.6f * float(I), 9, 5, Mix(A, B, .55f)); Box_(-15, -30 + 9.6f * float(I), 26.f + 16.f * Dice_(I + 5), 3, Mix(A, B, .7f)); } Ring(6, -9, 17.f, 2.6f, B); Line(P, {At(40, -9), At(66, -9)}, 3.f, A); Fill(P, {At(74, -9), At(62, -16), At(62, -2)}, A); break;
		case nr::ESpied::Blocks: for (const float C : {-44.f, 40.f}) { Line(P, {At(C, -8), At(C - 12, 32)}, 3.6f, A); Line(P, {At(C, -8), At(C + 12, 32)}, 3.6f, A); } Box_(-62, -20, 122, 17, A); for (int I = 0; I < 6; ++I) Fill(P, {At(-58 + 20.f * float(I), -4), At(-50 + 20.f * float(I), -19), At(-40 + 20.f * float(I), -19), At(-48 + 20.f * float(I), -4)}, B); Dot(0, -28, 6.f, A); break;
		case nr::ESpied::Key: Box_(-58, -26, 116, 54, Mix(Rgb(0x8c1119), A, .15f)); Box_(-53, -21, 106, 44, Rgb(0xc9493f)); Ring(-30, 1, 12.f, 6.f, Rgb(0x7d1a17)); Line(P, {At(-18, 1), At(38, 1)}, 6.f, Rgb(0x7d1a17)); Line(P, {At(26, 1), At(26, 14)}, 6.f, Rgb(0x7d1a17)); Line(P, {At(37, 1), At(37, 11)}, 6.f, Rgb(0x7d1a17)); break;
		case nr::ESpied::Clock: Ring(-32, 2, 30.f, 2.4f, A); for (int I = 0; I < 12; ++I) { const float R = float(I) * .5235988f; Dot(-32 + std::cos(R) * 24.f, 2 + std::sin(R) * 24.f, 1.5f, A); } Line(P, {At(-32, 2), At(-32, -17)}, 2.4f, A); Line(P, {At(-32, 2), At(-18, 8)}, 2.4f, A); { const float Most = W * .5f - 2.f, Fits = 18.f * std::min(1.f, Most * U / std::max(1.f, std::max(P.Width(EFont::NewsItalic, 18.f * U, "\"All quiet,"), P.Width(EFont::NewsItalic, 18.f * U, "cold soup\"")))); P.Word(EFont::NewsItalic, Fits * U, X(M + 1.f), Y(N - 2.f), B, "\"All quiet,"); P.Word(EFont::NewsItalic, Fits * U, X(M + 1.f), Y(N + 17.f), B, "cold soup\""); } break;
		default: break; }
	}
};

} // namespace nrs
