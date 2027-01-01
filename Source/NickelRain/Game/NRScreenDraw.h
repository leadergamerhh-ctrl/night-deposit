// The screen, the part without Unreal in it: a sheet of paper that remembers what was drawn on it.
// Every page and every sign draws here, in the measures of the browser. NRScreen.cpp hands the list to Slate, NRScreenCheck.cpp paints the same list into pictures.
#pragma once
#include "Game/NRGameControls.h"
#include <functional>
#include <unordered_map>

namespace nrs {

using nrg::EAct;
struct Colour { float R = 1.f, G = 1.f, B = 1.f, A = 1.f; }; // as the browser writes colours: not linear, 0..1
constexpr Colour Rgb(uint32_t Hex, float A = 1.f) { return {float(Hex >> 16 & 255) / 255.f, float(Hex >> 8 & 255) / 255.f, float(Hex & 255) / 255.f, A}; }
constexpr Colour Fade(Colour C, float K) { C.A *= K; return C; }
constexpr Colour Mix(Colour A, Colour B, float K) { return {A.R + (B.R - A.R) * K, A.G + (B.G - A.G) * K, A.B + (B.B - A.B) * K, A.A + (B.A - A.A) * K}; }
constexpr Colour Ink = Rgb(0x0a0c11), Amber = Rgb(0xf2a541), Paper = Rgb(0xe9e0c9), Card = Rgb(0xdccfae), Red = Rgb(0xd3323b), Blue = Rgb(0x1f4067), Blue2 = Rgb(0x16304f), Cream = Rgb(0xf0e7cf), Dim = Rgb(0xa9b0bd), Black = Rgb(0), Night = Rgb(0x0b0e14), Dark = Rgb(0x1f170c), Warm = Rgb(0xffd9a0), Alarm = Rgb(0xff4038);

enum class EFont : uint8_t { Body, Strong, Heavy, Head, News, NewsBold, NewsItalic, Count };
constexpr const char* FontFiles[] = {"BarlowCondensed-Medium", "BarlowCondensed-SemiBold", "BarlowCondensed-Bold", "Limelight-Regular", "OldStandardTT-Regular", "OldStandardTT-Bold", "OldStandardTT-Italic"}; // Content/Slate/Fonts/<name>.ttf
enum class EImage : uint8_t { Opening, Shop, News, Photo, Count };    // Opening: the material of the first shot. Shop, News: pictures taken in the game
enum class EAt : uint8_t { Left, Middle, Right };

struct Point { float X = 0.f, Y = 0.f; };
struct Box { float X = 0.f, Y = 0.f, W = 0.f, H = 0.f; bool Has(float PX, float PY) const { return PX >= X && PX < X + W && PY >= Y && PY < Y + H; } float Right() const { return X + W; } float Bottom() const { return Y + H; } Box Grown(float N) const { return {X - N, Y - N, W + 2 * N, H + 2 * N}; } };
struct Corner { float X, Y; Colour C; };                        // dots of the screen
struct Turn { float Angle = 0.f, Scale = 1.f, X = 0.f, Y = 0.f, MoveX = 0.f, MoveY = 0.f; }; // about X Y, clockwise, radians; dots of the screen
enum class EDraw : uint8_t { Shape, Word, Image };
struct Draw {
	EDraw What = EDraw::Shape; int Turned = -1, Cut = -1;       // places in Turns and Cuts, -1 none
	size_t First = 0, Count = 0;                               // Shape: part of Index
	std::string Text; EFont Font = EFont::Body; int Size = 0; float X = 0.f, Y = 0.f; Colour C; // Word: Size in dots, Y the line the letters stand on
	EImage Image = EImage::Opening; Box Where;
};

class Sheet {
public:
	// ---- one picture ----
	float Veil = 1.f;                                           // 0..1 on everything that is drawn from now on, but pictures
	float W = 1280.f, H = 720.f, K = 1.f, T = 1.f;             // W H: the sheet in the browser's pixels, K: dots for each of them, T: size of texts
	float Side = 26.f;                                         // free room at the sides
	bool bPad = false, bStrong = false; int Family = 0; const nrg::Options* Opt = nullptr; // whose keys the texts show; strong contrast
	std::vector<Draw> List; std::vector<Corner> Corners; std::vector<uint32_t> Index; std::vector<Turn> Turns; std::vector<Box> Cuts; // Cuts in dots
	std::function<float(EFont, int, const std::string&)> Measure; // how wide a text is, in dots. From Slate in the game

	float TryT = 0.f; // testers: another size of the words, the options stay as they are
	void Begin(int DotsX, int DotsY, const nrg::Options& O, bool bPad_) {
		List.clear(); Corners.clear(); Index.clear(); Turns.clear(); Cuts.clear(); TurnNow = CutNow = -1; Veil = 1.f; Opt = &O; bPad = bPad_; Family = O.PadFamily; T = TryT > 0.f ? TryT : O.Text; bStrong = O.bContrast;
		// the browser shows 18 pixels at any size of the window. On a television far away that is small, so the signs grow, but slower than the picture
		const float DX = float(std::max(DotsX, 320)), DY = float(std::max(DotsY, 240)); K = std::max(.4f, std::min(.9f + (DY - 720.f) / 1440.f, DX / 1240.f)); if (DY < 720.f) K = std::min(K, .9f * DY / 720.f); W = DX / K; H = DY / K; Side = DX / DY >= 21.f / 9.f - .02f ? W * .05f : 26.f;
		if (Widths.size() > 6000) Widths.clear();
	}
	float Em(float N = 1.f) const { return 18.f * T * N; }

	float Width(EFont F, float Size, const std::string& S) {
		if (S.empty()) return 0.f; const int D = Dots(Size); std::string Key = S; Key += '\x02'; Key += char('A' + int(F)); Key += std::to_string(D); const auto I = Widths.find(Key); if (I != Widths.end()) return I->second / K;
		const float V = Measure ? Measure(F, D, S) : float(S.size()) * float(D) * .4f; Widths.emplace(std::move(Key), V); return V / K;
	}

	// ---- turning and cutting ----
	void TurnTo(float Angle, float Scale, float X, float Y, float MoveX = 0.f, float MoveY = 0.f) { Turns.push_back({Angle, Scale, X * K, Y * K, MoveX * K, MoveY * K}); TurnNow = int(Turns.size()) - 1; }
	void TurnBack() { TurnNow = -1; }
	void CutTo(const Box& B) { Cuts.push_back({B.X * K, B.Y * K, B.W * K, B.H * K}); CutNow = int(Cuts.size()) - 1; }
	void CutBack() { CutNow = -1; }

	// ---- shapes ----
	void Rect(float X, float Y, float BW, float BH, Colour C) { RectDown(X, Y, BW, BH, C, C); }
	void RectDown(float X, float Y, float BW, float BH, Colour Top, Colour Low) { Quad(X, Y, BW, BH, Top, Top, Low, Low); }
	void RectAcross(float X, float Y, float BW, float BH, Colour L, Colour R) { Quad(X, Y, BW, BH, L, R, R, L); }
	void Four(Point A, Point B, Point C, Point D, Colour CA, Colour CB, Colour CC, Colour CD) { Open(); const uint32_t F = Put(A.X, A.Y, CA); Put(B.X, B.Y, CB); Put(C.X, C.Y, CC); Put(D.X, D.Y, CD); Tri(F, F + 1, F + 2); Tri(F, F + 2, F + 3); } // hard edges, for large quiet areas
	void Four(Point A, Point B, Point C, Point D, Colour Q) { Four(A, B, C, D, Q, Q, Q, Q); }
	void Frame(float X, float Y, float BW, float BH, float N, Colour C) { Rect(X, Y, BW, N, C); Rect(X, Y + BH - N, BW, N, C); Rect(X, Y + N, N, BH - 2 * N, C); Rect(X + BW - N, Y + N, N, BH - 2 * N, C); }
	void Glow(float X, float Y, float BW, float BH, float N, Colour C) { // a soft edge around a card: its shadow
		const Colour O = Fade(C, 0.f); Quad(X, Y - N, BW, N, O, O, C, C); Quad(X, Y + BH, BW, N, C, C, O, O); Quad(X - N, Y, N, BH, O, C, C, O); Quad(X + BW, Y, N, BH, C, O, O, C);
		for (int I = 0; I < 4; ++I) { const float CX = I == 0 || I == 3 ? X : X + BW, CY = I < 2 ? Y : Y + BH, A = 3.14159265f + float(I) * 1.5707963f; Open(); const uint32_t M = Put(CX, CY, C); uint32_t Old = Put(CX + N * std::cos(A), CY + N * std::sin(A), O); for (int J = 1; J <= 4; ++J) { const float Q = A + float(J) * .3926991f; const uint32_t New = Put(CX + N * std::cos(Q), CY + N * std::sin(Q), O); Tri(M, Old, New); Old = New; } }
	}
	void Fill(const std::vector<Point>& Given, Colour C, Colour Low = {0, 0, 0, -1.f}) { // any outline that does not cross itself, with a soft edge of one dot. Low: colour at the bottom
		std::vector<Point> P; for (const Point& A : Given) if (P.empty() || std::hypot(A.X - P.back().X, A.Y - P.back().Y) > .02f) P.push_back(A); while (P.size() > 1 && std::hypot(P[0].X - P.back().X, P[0].Y - P.back().Y) <= .02f) P.pop_back(); // two corners on one spot would throw a splinter
		const size_t N = P.size(); if (N < 3) return; float Top = 1e9f, End = -1e9f, Area = 0.f; for (size_t I = 0; I < N; ++I) { const Point& A = P[I]; const Point& B = P[(I + 1) % N]; Area += A.X * B.Y - B.X * A.Y; Top = std::min(Top, A.Y); End = std::max(End, A.Y); }
		const auto Hue = [&](float Y) { return Low.A < 0.f ? C : Mix(C, Low, (Y - Top) / std::max(End - Top, .001f)); }; const float S = Area > 0.f ? 1.f : -1.f, E = .5f / K; Open(); const uint32_t F = uint32_t(Corners.size());
		for (size_t I = 0; I < N; ++I) { const Point O = Outward(P, I, S); Put(P[I].X - O.X * E, P[I].Y - O.Y * E, Hue(P[I].Y)); } for (size_t I = 0; I < N; ++I) { const Point O = Outward(P, I, S); Put(P[I].X + O.X * E, P[I].Y + O.Y * E, Fade(Hue(P[I].Y), 0.f)); }
		for (size_t I = 0; I < N; ++I) { const uint32_t A = F + uint32_t(I), B = F + uint32_t((I + 1) % N), M = uint32_t(N); Tri(A, B, A + M); Tri(B, B + M, A + M); }
		Ears(P, S, F);
	}
	void Line(const std::vector<Point>& P, float Thick, Colour C, bool bClosed = false) { // a stroke with soft edges
		std::vector<Point> Q; for (const Point& A : P) if (Q.empty() || std::hypot(A.X - Q.back().X, A.Y - Q.back().Y) > .01f) Q.push_back(A); if (bClosed && Q.size() > 2 && std::hypot(Q[0].X - Q.back().X, Q[0].Y - Q.back().Y) < .01f) Q.pop_back(); const size_t N = Q.size(); if (N < 2) return;
		const float E = 1.f / K, In = std::max(Thick * .5f - E * .5f, 0.f), Out = Thick * .5f + E * .5f; const Colour O = Fade(C, 0.f), M = Thick < E ? Fade(C, Thick / E) : C; Open(); const uint32_t F = uint32_t(Corners.size());
		for (size_t I = 0; I < N; ++I) { const Point A = bClosed || I ? Side_(Q[(I + N - 1) % N], Q[I]) : Side_(Q[0], Q[1]), B = bClosed || I + 1 < N ? Side_(Q[I], Q[(I + 1) % N]) : A; Point D{A.X + B.X, A.Y + B.Y}; const float L = std::max(D.X * D.X + D.Y * D.Y, .35f); D = {D.X * 2.f / L, D.Y * 2.f / L}; const float V[4] = {-Out, -In, In, Out}; for (int J = 0; J < 4; ++J) Put(Q[I].X + D.X * V[J], Q[I].Y + D.Y * V[J], J == 1 || J == 2 ? M : O); }
		for (size_t I = 0; I + (bClosed ? 0 : 1) < N; ++I) for (uint32_t J = 0; J < 3; ++J) { const uint32_t A = F + uint32_t(I) * 4 + J, B = F + uint32_t((I + 1) % N) * 4 + J; Tri(A, B, A + 1); Tri(B, B + 1, A + 1); }
	}
	static std::vector<Point> Rounded(float X, float Y, float BW, float BH, float R) { std::vector<Point> P; R = std::min(R, std::min(BW, BH) * .5f); if (R < .3f) return {{X, Y}, {X + BW, Y}, {X + BW, Y + BH}, {X, Y + BH}}; const int N = R > 12.f ? 10 : R > 5.f ? 6 : 3; for (int C = 0; C < 4; ++C) for (int I = 0; I <= N; ++I) { const float A = 3.14159265f + (float(C) + float(I) / float(N)) * 1.5707963f; P.push_back({(C == 0 || C == 3 ? X + R : X + BW - R) + R * std::cos(A), (C < 2 ? Y + R : Y + BH - R) + R * std::sin(A)}); } return P; }
	void Round(float X, float Y, float BW, float BH, float R, Colour C) { Fill(Rounded(X, Y, BW, BH, R), C); }
	void Round(float X, float Y, float BW, float BH, float R, Colour Top, Colour Low) { Fill(Rounded(X, Y, BW, BH, R), Top, Low); }
	void RoundLine(float X, float Y, float BW, float BH, float R, float N, Colour C) { Line(Rounded(X, Y, BW, BH, R), N, C, true); }
	static std::vector<Point> Arc(float X, float Y, float RX, float RY, float A, float B, int N = 0) { std::vector<Point> P; if (N <= 0) N = std::clamp(int(std::fabs(B - A) * std::sqrt(std::max(RX, RY)) * 1.3f) + 2, 3, 64); for (int I = 0; I <= N; ++I) { const float Q = A + (B - A) * float(I) / float(N); P.push_back({X + RX * std::cos(Q), Y + RY * std::sin(Q)}); } return P; }
	void Disc(float X, float Y, float R, Colour C) { Oval(X, Y, R, R, C); }
	void Oval(float X, float Y, float RX, float RY, Colour C) { std::vector<Point> P = Arc(X, Y, RX, RY, 0.f, 6.2831853f); P.pop_back(); Fill(P, C); }
	void Circle(float X, float Y, float R, float N, Colour C) { std::vector<Point> P = Arc(X, Y, R, R, 0.f, 6.2831853f); P.pop_back(); Line(P, N, C, true); }
	void Path(const char* Svg, float X, float Y, float S, Colour C, float Stroke = 0.f, bool bMirror = false, float Wide = 0.f) { // an outline as the browser writes it. Stroke 0: filled
		for (const Loop& L : Read(Svg)) { std::vector<Point> P; for (const Point& Q : L.P) P.push_back({X + (bMirror ? Wide - Q.X : Q.X) * S, Y + Q.Y * S}); if (Stroke > 0.f) Line(P, Stroke * S, C, L.bClosed); else Fill(P, C); }
	}
	void Image(EImage I, float X, float Y, float BW, float BH, float A = 1.f) { Draw D; D.What = EDraw::Image; D.Turned = TurnNow; D.Cut = CutNow; D.Image = I; D.Where = {X * K, Y * K, BW * K, BH * K}; D.C.A = A; List.push_back(std::move(D)); }

	// ---- words ----
	float Word(EFont F, float Size, float X, float Y, Colour C, const std::string& S, EAt At = EAt::Left, float Shade = 0.f) { // Y: the line the letters stand on. Shade: how dark the shadow is. Returns the width
		if (S.empty() || C.A <= .003f) return Width(F, Size, S); const float WW = Width(F, Size, S); if (At == EAt::Middle) X -= WW * .5f; if (At == EAt::Right) X -= WW;
		if (Shade > 0.f) { const Colour B{0.f, 0.f, 0.f, C.A * Shade}; Write(F, Size, X + .7f, Y + 1.6f, B, S); Write(F, Size, X - .8f, Y + .5f, Fade(B, .45f), S); Write(F, Size, X + 1.f, Y - .3f, Fade(B, .45f), S); } Write(F, Size, X, Y, C, S); return WW;
	}
	struct Style { EFont Font = EFont::Body; float Size = 18.f; Colour C = Cream; float Line = 1.3f; float Shade = 0.f; Colour Bold = Cream; EFont BoldFont = EFont::Strong; float CapSize = 0.f; bool bBold = false; Style& With(Colour Q) { C = Bold = Q; return *this; } };
	Style Plain(float Size, Colour C, float Line = 1.3f, float Shade = 0.f) const { Style S; S.Size = Size; S.C = S.Bold = C; S.Line = Line; S.Shade = Shade; return S; }
	/** Text with keys such as {use}, with *strong* words, and with breaks at \n. Y is the top. Returns the height; draws nothing when bSee is false. */
	float Say(float X, float Y, float Wide, const std::string& S, const Style& Q, EAt At = EAt::Left, bool bSee = true, float* Widest = nullptr) {
		const std::vector<Bit>& B = Bits_(S); std::vector<Run> Row; float RowW = 0.f, High = 0.f, Most = 0.f; bool bStrongNow = Q.bBold; const float LH = Q.Size * Q.Line, Cap_ = (Q.CapSize > 0.f ? Q.CapSize : Q.Size * .88f), Space = Width(Q.Font, Q.Size, "x x") - Width(Q.Font, Q.Size, "xx");
		const auto Flush = [&] { while (!Row.empty() && Row.back().bSpace) { RowW -= Row.back().W; Row.pop_back(); } bool bCap = false; for (const Run& R : Row) bCap |= !R.Key.empty(); const float RH = bCap ? std::max(LH, Cap_ * 1.86f) : LH; if (bSee) { float XX = At == EAt::Left ? X : At == EAt::Middle ? X + (Wide - RowW) * .5f : X + Wide - RowW; const float Mid = Y + High + RH * .5f, Base = Mid + Q.Size * .335f; for (const Run& R : Row) { if (!R.Key.empty()) CapOf(R.Key, XX + Cap_ * .16f, Mid, Cap_, Q.C.A); else if (!R.bSpace) Word(R.bStrong ? Q.BoldFont : Q.Font, Q.Size, XX, Base, R.bStrong ? Q.Bold : Q.C, R.S, EAt::Left, Q.Shade); XX += R.W; } } Most = std::max(Most, RowW); High += RH; Row.clear(); RowW = 0.f; };
		for (size_t I = 0; I < B.size(); ++I) { const Bit& A = B[I]; if (A.What == Bit::Break) { Flush(); continue; } if (A.What == Bit::Strong) { bStrongNow = !bStrongNow; continue; } if (A.What == Bit::Space) { if (!Row.empty()) { Row.push_back({"", "", Space, false, true}); RowW += Space; } continue; }
			float Need = 0.f; { bool bB = bStrongNow; for (size_t J = I; J < B.size() && B[J].What != Bit::Space && B[J].What != Bit::Break; ++J) { if (B[J].What == Bit::Strong) bB = !bB; else Need += B[J].What == Bit::Cap ? CapWide(B[J].S, Cap_) + Cap_ * .32f : Width(bB ? Q.BoldFont : Q.Font, Q.Size, B[J].S); } } // what hangs together goes to the next line together
			if (!Row.empty() && RowW + Need > Wide + .5f && (Row.back().bSpace)) Flush(); Run R; R.bStrong = bStrongNow; if (A.What == Bit::Cap) { R.Key = A.S; R.W = CapWide(A.S, Cap_) + Cap_ * .32f; } else { R.S = A.S; R.W = Width(bStrongNow ? Q.BoldFont : Q.Font, Q.Size, A.S); } RowW += R.W; Row.push_back(std::move(R)); }
		if (!Row.empty() || B.empty()) Flush(); if (Widest) *Widest = Most; return B.empty() ? 0.f : High;
	}
	float Tall(float Wide, const std::string& S, const Style& Q) { return Say(0.f, 0.f, Wide, S, Q, EAt::Left, false); }
	float Long(const std::string& S, const Style& Q) { float V = 0.f; Say(0.f, 0.f, 1e6f, S, Q, EAt::Left, false, &V); return V; }

	// ---- keys as pictures: round typewriter keys, a mouse with the button filled in, the buttons of the controller ----
	std::string KeyFor(const std::string& Id) const { // the key of an act on the device in use. "=X" is the key X itself
		if (!Id.empty() && Id[0] == '=') return Id.substr(1); if (Id == "steer" || Id == "walk" || Id == "turn") return bPad ? Opt && Opt->bSwapSticks ? "StickRight" : "StickLeft" : Id == "walk" ? Both("fwd", "left", "back", "right") : Id == "turn" ? Both("left", "right") : Both("steerL", "steerR"); if (Id == "eyes") return bPad ? Opt && Opt->bSwapSticks ? "StickLeft" : "StickRight" : "Mouse";
		const int A = nrg::ActOf(Id); if (A < 0 || !Opt) return "";
		if (bPad && nrg::Acts[A].Pad[0] == 0) return Opt->bSwapSticks ? "StickRight" : "StickLeft"; const nrg::Options::Keys Q = nrg::KeysOf(*Opt, EAct(A)); return bPad ? Q.Pad : Q.Key.empty() ? Q.Also : Q.Key;
	}
	static std::string Print(const std::string& Key, int Family) { return Key == "Escape" ? "Esc" : Key == "PageUp" ? "Page up" : Key == "PageDown" ? "Page down" : Key == "SpaceBar" ? "Space" : Key == "BackSpace" ? "Backspace" : nrg::KeyName(Key, Family); }
	float CapWide(const std::string& Id, float Size) { return Key(KeyFor(Id), 0.f, 0.f, Size, 1.f, false); }
	float CapOf(const std::string& Id, float X, float Mid, float Size, float A = 1.f) { return Key(KeyFor(Id), X, Mid, Size, A, true); }
	/** One key. X left, Mid the middle of its height, Size of the letters. Returns the width. */
	float Key(const std::string& Name, float X, float Mid, float Size, float A, bool bSee) {
		const float Tall_ = Size * 1.62f, R = Tall_ * .5f; const auto C = [&](Colour Q) { return Fade(Q, A); };
		if (Name.empty()) { const float WW = Width(EFont::Body, Size, "none") + Size * .84f; if (bSee) { RoundLine(X, Mid - R, WW, Tall_, R, 1.5f, C(Rgb(0x59616f))); Word(EFont::Body, Size, X + WW * .5f, Mid + Size * .335f, C(Rgb(0x9aa2b0)), "none", EAt::Middle); } return WW; }
		if (Name.rfind("Stick", 0) == 0) { const float WW = Size * 1.8f, M = X + WW * .5f, U = WW / 30.f; if (bSee) { for (int I = 0; I < 4; ++I) { const float Q = float(I) * 1.5707963f, S = std::sin(Q), O = std::cos(Q); const auto P = [&](float PX, float PY) { return Point{M + (PX * O - PY * S) * U, Mid + (PX * S + PY * O) * U}; }; Fill({P(0, -15), P(4, -10), P(-4, -10)}, C(Cream)); } Disc(M, Mid, 9 * U, C(Rgb(0xe6dbbf))); Circle(M, Mid, 9 * U, 1.5f * U, C(Rgb(0x1a1510))); Word(EFont::Strong, 14 * U, M, Mid + 4.7f * U, C(Rgb(0x17120b)), Name == "StickLeft" ? "L" : "R", EAt::Middle); } return WW; }
		if (Name.rfind("Gamepad_", 0) == 0) return Pad(Name, X, Mid, Size, A, bSee);
		const int Part = Name == "LeftMouseButton" ? 0 : Name == "RightMouseButton" ? 1 : Name == "MiddleMouseButton" || Name.rfind("MouseWheel", 0) == 0 || Name.rfind("MouseScroll", 0) == 0 ? 2 : Name == "Mouse" ? 3 : -1;
		if (Part >= 0) { const float U = Size * 1.72f / 30.f, WW = 22 * U; if (bSee) { const float Y = Mid - 15 * U; const Colour Off = C(Rgb(0x1b1815)), Edge = C(Rgb(0xd8d3c6)), On = C(Amber); const auto P = [&](std::vector<Point> V) { for (Point& Q : V) Q = {X + Q.X * U, Y + Q.Y * U}; return V; };
				std::vector<Point> L = Arc(10.6f, 10.6f, 8.6f, 8.6f, 3.14159265f, 4.66f), G = Arc(11.4f, 10.6f, 8.6f, 8.6f, 4.765f, 6.2831853f), B = Arc(11.f, 19.f, 9.f, 9.f, 0.f, 3.14159265f); L.push_back({10.2f, 13.f}); L.push_back({2.f, 13.f}); G.push_back({20.f, 13.f}); G.push_back({11.8f, 13.f}); B.push_back({2.f, 14.6f}); B.push_back({20.f, 14.6f});
				Fill(P(L), Part == 0 ? On : Off); Line(P(L), 1.5f * U, Part == 0 ? On : Edge, true); Fill(P(G), Part == 1 ? On : Off); Line(P(G), 1.5f * U, Part == 1 ? On : Edge, true); Fill(P(B), Off); Line(P(B), 1.5f * U, Edge, true); Round(X + 9 * U, Y + 4.5f * U, 4 * U, 7.5f * U, 2 * U, Part == 2 ? On : Off); RoundLine(X + 9 * U, Y + 4.5f * U, 4 * U, 7.5f * U, 2 * U, 1.2f * U, Part == 2 ? On : Edge);
				if (Name == "MouseWheel" || Name == "MouseScrollUp") Fill(P({{8.4f, 2.6f}, {11.f, -.6f}, {13.6f, 2.6f}}), On); if (Name == "MouseWheel" || Name == "MouseScrollDown") Fill(P({{8.4f, 14.2f}, {11.f, 17.4f}, {13.6f, 14.2f}}), On); } return WW; }
		const int Way = Name == "Up" ? 0 : Name == "Right" ? 1 : Name == "Down" ? 2 : Name == "Left" ? 3 : -1; const std::string S = Way >= 0 ? "" : Print(Name, Family); const float WW = Way >= 0 ? Tall_ : std::max(Tall_, Width(EFont::Strong, Size, S) + Size * (S.size() > 1 ? 1.36f : .84f));
		if (bSee) { Round(X - 2.f, Mid - R - 1.f, WW + 4.f, Tall_ + 5.f, R + 2.f, Fade(Black, .4f * A)); Round(X - 2.6f, Mid - R - 2.6f, WW + 5.2f, Tall_ + 5.2f, R + 2.6f, C(Rgb(0x55534d))); Round(X - 1.5f, Mid - R - 1.5f, WW + 3.f, Tall_ + 3.f, R + 1.5f, C(Rgb(0xc9c6bd))); Round(X, Mid - R, WW, Tall_, R, C(Rgb(0x35302b)), C(Rgb(0x15120f)));
			if (Way >= 0) { const float O = std::cos(float(Way) * 1.5707963f), N = std::sin(float(Way) * 1.5707963f), M = X + WW * .5f; const auto P = [&](float PX, float PY) { return Point{M + (PX * O - PY * N) * Size, Mid + (PX * N + PY * O) * Size}; }; Fill({P(0, -.44f), P(.32f, -.04f), P(.09f, -.04f), P(.09f, .42f), P(-.09f, .42f), P(-.09f, -.04f), P(-.32f, -.04f)}, C(Rgb(0xf6eeda))); } else Word(EFont::Strong, Size, X + WW * .5f, Mid + Size * .345f, C(Rgb(0xf6eeda)), S, EAt::Middle); } return WW;
	}
	/** Key names as plain words, for lines that are read and not looked at. */
	std::string Said(const std::string& S) const { std::string R; for (size_t I = 0; I < S.size(); ++I) { if (S[I] == '{') { const size_t E = S.find('}', I); if (E != std::string::npos) { R += Print(KeyFor(S.substr(I + 1, E - I - 1)), Family); I = E; continue; } } R += S[I]; } return R; }

private:
	struct Bit { enum EWhat : uint8_t { Letters, Cap, Space, Break, Strong } What; std::string S; }; struct Run { std::string S, Key; float W = 0.f; bool bStrong = false, bSpace = false; }; struct Loop { std::vector<Point> P; bool bClosed = false; };
	int TurnNow = -1, CutNow = -1; std::unordered_map<std::string, float> Widths; std::unordered_map<std::string, std::vector<Bit>> Texts; std::map<std::string, std::vector<Loop>> Paths;
	int Dots(float Size) const { return std::max(6, int(Size * K + .5f)); }
	std::string Both(const char* A, const char* B, const char* C = "", const char* D = "") const { std::string S; for (const char* I : {A, B, C, D}) if (*I) { const std::string N = Print(KeyFor(I), Family); S += (S.empty() ? "" : " ") + N; } return S; }
	void Open() { if (List.empty() || List.back().What != EDraw::Shape || List.back().Turned != TurnNow || List.back().Cut != CutNow) { Draw D; D.Turned = TurnNow; D.Cut = CutNow; D.First = Index.size(); List.push_back(std::move(D)); } }
	uint32_t Put(float X, float Y, Colour C) { C.A *= Veil; Corners.push_back({X * K, Y * K, C}); return uint32_t(Corners.size()) - 1; }
	void Tri(uint32_t A, uint32_t B, uint32_t C) { Index.push_back(A); Index.push_back(B); Index.push_back(C); List.back().Count = Index.size() - List.back().First; }
	void Quad(float X, float Y, float BW, float BH, Colour A, Colour B, Colour C, Colour D) { if (BW <= 0.f || BH <= 0.f) return; Open(); const float L = std::round(X * K), Up = std::round(Y * K), R = std::max(L + 1.f, std::round((X + BW) * K)), Lo = std::max(Up + 1.f, std::round((Y + BH) * K)); const uint32_t F = uint32_t(Corners.size()); for (Colour* Q : {&A, &B, &C, &D}) Q->A *= Veil; Corners.push_back({L, Up, A}); Corners.push_back({R, Up, B}); Corners.push_back({R, Lo, C}); Corners.push_back({L, Lo, D}); Tri(F, F + 1, F + 2); Tri(F, F + 2, F + 3); }
	void Write(EFont F, float Size, float X, float Y, Colour C, const std::string& S) { Draw D; D.What = EDraw::Word; D.Turned = TurnNow; D.Cut = CutNow; D.Text = S; D.Font = F; D.Size = Dots(Size); D.X = std::round(X * K); D.Y = std::round(Y * K); D.C = Fade(C, Veil); List.push_back(std::move(D)); }
	static Point Side_(Point A, Point B) { const float L = std::max(std::hypot(B.X - A.X, B.Y - A.Y), 1e-4f); return {(B.Y - A.Y) / L, -(B.X - A.X) / L}; }
	static Point Outward(const std::vector<Point>& P, size_t I, float S) { const size_t N = P.size(); const Point A = Side_(P[(I + N - 1) % N], P[I]), B = Side_(P[I], P[(I + 1) % N]); Point D{A.X + B.X, A.Y + B.Y}; const float L = std::max(D.X * D.X + D.Y * D.Y, .5f); return {D.X * 2.f / L * S, D.Y * 2.f / L * S}; }
	static float Cross(Point A, Point B, Point C) { return (B.X - A.X) * (C.Y - A.Y) - (B.Y - A.Y) * (C.X - A.X); }
	void Ears(const std::vector<Point>& P, float S, uint32_t F) { // cuts any outline into triangles
		std::vector<uint32_t> L(P.size()); bool bRound = true; for (size_t I = 0; I < P.size(); ++I) { L[I] = uint32_t(I); bRound &= Cross(P[I], P[(I + 1) % P.size()], P[(I + 2) % P.size()]) * S >= -1e-4f; } if (bRound) { for (uint32_t I = 1; I + 1 < uint32_t(P.size()); ++I) Tri(F, F + I, F + I + 1); return; }
		int Lost = 0; size_t I = 0; while (L.size() > 3 && Lost < int(L.size())) { const size_t N = L.size(); const uint32_t A = L[(I + N - 1) % N], B = L[I % N], C = L[(I + 1) % N]; bool bEar = Cross(P[A], P[B], P[C]) * S > 0.f; for (size_t J = 0; bEar && J < N; ++J) { const uint32_t Q = L[J]; if (Q == A || Q == B || Q == C) continue; bEar = !(Cross(P[A], P[B], P[Q]) * S > 0.f && Cross(P[B], P[C], P[Q]) * S > 0.f && Cross(P[C], P[A], P[Q]) * S > 0.f); } if (bEar) { Tri(F + A, F + B, F + C); L.erase(L.begin() + long(I % N)); Lost = 0; if (I >= L.size()) I = 0; } else { I = (I + 1) % N; ++Lost; } }
		if (L.size() == 3) Tri(F + L[0], F + L[1], F + L[2]);
	}
	const std::vector<Bit>& Bits_(const std::string& S) {
		const auto I = Texts.find(S); if (I != Texts.end()) return I->second; if (Texts.size() > 1500) Texts.clear(); std::vector<Bit> B; std::string Now; const auto End = [&] { if (!Now.empty()) B.push_back({Bit::Letters, Now}); Now.clear(); };
		for (size_t J = 0; J < S.size(); ++J) { const char C = S[J]; if (C == ' ') { End(); B.push_back({Bit::Space, ""}); } else if (C == '\n') { End(); B.push_back({Bit::Break, ""}); } else if (C == '*') { End(); B.push_back({Bit::Strong, ""}); } else if (C == '{') { const size_t E = S.find('}', J); if (E == std::string::npos) { Now += C; continue; } End(); B.push_back({Bit::Cap, S.substr(J + 1, E - J - 1)}); J = E; } else Now += C; } End(); return Texts.emplace(S, std::move(B)).first->second;
	}
	float Pad(const std::string& Name, float X, float Mid, float Size, float A, bool bSee) {
		const float Tall_ = Size * 1.62f, R = Tall_ * .5f; const auto C = [&](Colour Q) { return Fade(Q, A); }; const Colour Letter = C(Rgb(0x17120b)), Edge = C(Rgb(0x1a1510)); static constexpr const char* Faces[] = {"Bottom", "Right", "Left", "Top"}; static constexpr const char* Ways[] = {"Up", "Right", "Down", "Left"};
		if (Name.rfind("Gamepad_FaceButton_", 0) == 0) { int F = 0; for (int I = 0; I < 4; ++I) if (Name.substr(19) == Faces[I]) F = I; if (bSee) { static constexpr uint32_t Hue[4][2] = {{0xa4d38c, 0x5f9a4a}, {0xee9086, 0xc4483f}, {0x9dbfe6, 0x5585bd}, {0xf7d77e, 0xd9a52f}}; const float M = X + R; Round(X - 1.5f, Mid - R - .5f, Tall_ + 3.f, Tall_ + 4.f, R + 1.5f, Fade(Black, .4f * A)); Disc(M, Mid, R + 1.5f, Edge); Round(X, Mid - R, Tall_, Tall_, R, C(Family == 0 ? Rgb(Hue[F][0]) : Rgb(0xfbf4e2)), C(Family == 0 ? Rgb(Hue[F][1]) : Rgb(0xcfc3a4)));
				if (Family == 1) { const float U = Size * 1.3f / 20.f, N = 2.6f * U; const auto P = [&](float PX, float PY) { return Point{M + (PX - 10) * U, Mid + (PY - 10) * U}; }; if (F == 0) { Line({P(5, 5), P(15, 15)}, N, Letter); Line({P(15, 5), P(5, 15)}, N, Letter); } else if (F == 1) Circle(M, Mid, 6 * U, N, Letter); else if (F == 2) Line({P(4.5f, 4.5f), P(15.5f, 4.5f), P(15.5f, 15.5f), P(4.5f, 15.5f)}, N, Letter, true); else Line({P(10, 3.6f), P(16.6f, 15), P(3.4f, 15)}, N, Letter, true); } else Word(EFont::Strong, Size, M, Mid + Size * .345f, Letter, nrg::KeyName(Name, Family), EAt::Middle); } return Tall_; }
		if (Name.rfind("Gamepad_DPad_", 0) == 0) { const float WW = Size * 1.6f, U = WW / 24.f, M = X + WW * .5f; int F = 0; for (int I = 0; I < 4; ++I) if (Name.substr(13) == Ways[I]) F = I; if (bSee) { const auto P = [&](float PX, float PY) { return Point{M + (PX - 12) * U, Mid + (PY - 12) * U}; }; const std::vector<Point> L{P(8.5f, 1.5f), P(15.5f, 1.5f), P(15.5f, 8.5f), P(22.5f, 8.5f), P(22.5f, 15.5f), P(15.5f, 15.5f), P(15.5f, 22.5f), P(8.5f, 22.5f), P(8.5f, 15.5f), P(1.5f, 15.5f), P(1.5f, 8.5f), P(8.5f, 8.5f)}; Fill(L, C(Rgb(0xe6dbbf))); Line(L, 1.3f * U, Edge, true); const float O = std::cos(float(F) * 1.5707963f), N = std::sin(float(F) * 1.5707963f); const auto Q = [&](float PX, float PY) { PX -= 12; PY -= 12; return Point{M + (PX * O - PY * N) * U, Mid + (PX * N + PY * O) * U}; }; Fill({Q(9, 2), Q(15, 2), Q(15, 8.4f), Q(12, 11.4f), Q(9, 8.4f)}, C(Rgb(0xc2262e))); } return WW; }
		const std::string S = nrg::KeyName(Name, Family).rfind("Gamepad_", 0) == 0 ? Name.substr(8) : nrg::KeyName(Name, Family); const bool bStick = Name.find("Thumbstick") != std::string::npos; const float WW = std::max(Tall_, Width(EFont::Strong, Size, S) + Size * .84f), Q = bStick ? R : Size * .42f; if (bSee) { Round(X - 1.5f, Mid - R - .5f, WW + 3.f, Tall_ + 4.f, Q + 1.5f, Fade(Black, .4f * A)); Round(X - 1.5f, Mid - R - 1.5f, WW + 3.f, Tall_ + 3.f, Q + 1.5f, Edge); Round(X, Mid - R, WW, Tall_, Q, C(Rgb(0xfbf4e2)), C(Rgb(0xcfc3a4))); if (bStick) RoundLine(X + Size * .1f, Mid - R + Size * .1f, WW - Size * .2f, Tall_ - Size * .2f, Q, 1.2f, C(Rgb(0x17120b, .7f))); Word(EFont::Strong, Size * (bStick ? .9f : 1.f), X + WW * .5f, Mid + Size * .335f, Letter, S, EAt::Middle); } return WW;
	}
	const std::vector<Loop>& Read(const char* Svg) { // M L H V Q C Z, large and small letters
		const auto I = Paths.find(Svg); if (I != Paths.end()) return I->second; std::vector<Loop> R; const char* P = Svg; char Do = 0; Point At, From; const auto Num = [&] { while (*P == ' ' || *P == ',') ++P; const char* A = P; if (*P == '-' || *P == '+') ++P; bool bDot = false; while ((*P >= '0' && *P <= '9') || (*P == '.' && !bDot)) { bDot |= *P == '.'; ++P; } float V = 0.f, U = 1.f; bool bFrac = false, bNeg = false; for (const char* C = A; C < P; ++C) { if (*C == '-') bNeg = true; else if (*C == '.') bFrac = true; else if (*C != '+') { if (bFrac) V += float(*C - '0') * (U *= .1f); else V = V * 10.f + float(*C - '0'); } } return bNeg ? -V : V; };
		while (true) { while (*P == ' ' || *P == ',') ++P; if (!*P) break; if ((*P >= 'A' && *P <= 'Z') || (*P >= 'a' && *P <= 'z')) Do = *P++; const bool bRel = Do >= 'a'; const char U = bRel ? char(Do - 32) : Do; const auto XY = [&] { Point Q; Q.X = Num(); Q.Y = Num(); if (bRel) { Q.X += At.X; Q.Y += At.Y; } return Q; };
			if (U == 'Z') { if (!R.empty()) R.back().bClosed = true; At = From; Do = 0; continue; } if (U == 'M') { At = From = XY(); R.push_back({}); R.back().P.push_back(At); Do = bRel ? 'l' : 'L'; continue; } if (R.empty() || !Do) break;
			if (R.back().bClosed) { R.push_back({}); R.back().P.push_back(At); } auto& L = R.back().P; if (U == 'L') { At = XY(); L.push_back(At); } else if (U == 'H') { At.X = Num() + (bRel ? At.X : 0.f); L.push_back(At); } else if (U == 'V') { At.Y = Num() + (bRel ? At.Y : 0.f); L.push_back(At); }
			else if (U == 'Q') { const Point A = XY(), B = XY(); for (int J = 1; J <= 8; ++J) { const float K1 = float(J) / 8.f, K2 = 1.f - K1; L.push_back({K2 * K2 * At.X + 2 * K1 * K2 * A.X + K1 * K1 * B.X, K2 * K2 * At.Y + 2 * K1 * K2 * A.Y + K1 * K1 * B.Y}); } At = B; }
			else if (U == 'C') { const Point A = XY(), B = XY(), C = XY(); for (int J = 1; J <= 10; ++J) { const float K1 = float(J) / 10.f, K2 = 1.f - K1; L.push_back({K2 * K2 * K2 * At.X + 3 * K1 * K2 * K2 * A.X + 3 * K1 * K1 * K2 * B.X + K1 * K1 * K1 * C.X, K2 * K2 * K2 * At.Y + 3 * K1 * K2 * K2 * A.Y + 3 * K1 * K1 * K2 * B.Y + K1 * K1 * K1 * C.Y}); } At = C; } else break; }
		for (Loop& L : R) if (L.P.size() > 2 && std::hypot(L.P[0].X - L.P.back().X, L.P[0].Y - L.P.back().Y) < .01f) L.P.pop_back(); return Paths.emplace(Svg, std::move(R)).first->second;
	}
};

/** A street sign: enamel with a cream line, blue or red. Goals and buttons are made of it. */
inline void Enamel(Sheet& P, const Box& B, float A, bool bRed = false, float K = 1.f) {
	const auto C = [&](uint32_t Hex) { Colour Q = Rgb(Hex, A); Q.R = std::min(1.f, Q.R * K); Q.G = std::min(1.f, Q.G * K); Q.B = std::min(1.f, Q.B * K); return Q; }; P.Glow(B.X + 2.f, B.Y + 5.f, B.W - 4.f, B.H - 2.f, 9.f, Fade(Black, .45f * A)); if (P.bStrong) { P.Round(B.X - 2.f, B.Y - 2.f, B.W + 4.f, B.H + 4.f, 6.f, Fade(Rgb(0xffffff), A)); P.Round(B.X, B.Y, B.W, B.H, 5.f, Fade(bRed ? Rgb(0x700810) : Black, A)); return; }
	P.Round(B.X, B.Y, B.W, B.H, 5.f, C(bRed ? 0x701016 : 0x16304f)); P.Round(B.X + 3.f, B.Y + 3.f, B.W - 6.f, B.H - 6.f, 3.5f, C(bRed ? 0xbd383c : 0x2a5486), C(bRed ? 0x7c1319 : 0x183455)); P.RoundLine(B.X + 4.f, B.Y + 4.f, B.W - 8.f, B.H - 8.f, 3.f, 1.7f, Fade(Rgb(0xf0e7cf), .86f * A));
}

inline std::string Money(int N) { std::string S = std::to_string(N < 0 ? -N : N); for (int I = int(S.size()) - 3; I > 0; I -= 3) S.insert(size_t(I), ","); return (N < 0 ? "-$" : "$") + S; }
inline std::string Clock(float Seconds) { const int S = std::max(0, int(Seconds)); return std::to_string(S / 60) + ":" + (S % 60 < 10 ? "0" : "") + std::to_string(S % 60); }

} // namespace nrs
