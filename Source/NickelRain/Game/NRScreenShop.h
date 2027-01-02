// The screen, the part without Unreal in it: the page of every counter, the shops and the places at home where something is bought, fitted or chosen.
// The rules own the row, the page and the purchase. This file draws what they say (Counter) and tells what the mouse wants (Wish). Keys and controller go to the rules by themselves.
// Prices, names and numbers are never written here; Sample() at the end is only for the testers' command nr.Desk, until the rules fill the page.
#pragma once
#include "Game/NRHandsBench.h"
#include "Game/NRScreenMenu.h"

namespace nrs {

enum class EGoods : uint8_t { Yours, On, Ready, TooDear, NeedsRank, NeedsUse, NeedsGun, NotReady, Note }; // Note: a row to read, a press does nothing
struct Figure { std::string Word; float Old = 0.f, New = 0.f; bool bLess = false; int Digits = 0; }; // bLess: a smaller number is the better one
struct Goods {
	std::string Name, Plus, Minus, Why, Verb = "Buy", Right;       // Why: what is missing, "" for the usual words. Verb: what one press does
	int Price = 0; bool bClean = false, bBoth = false; /* bBoth: dirty first, clean for the rest */ EGoods State = EGoods::Ready; int Gun = -1, Slot = -1, Kind = 0; std::vector<Figure> Figures; // Slot, Kind: a piece for this gun
	bool Takes() const { return State == EGoods::Ready || State == EGoods::Yours || State == EGoods::On; }
};
struct Counter { bool bOn = false; std::string Name, Line; std::vector<std::string> Pages; int Page = 0, Row = 0, Dirty = 0, Clean = 0; std::vector<Goods> List; };
struct Wish { int Row = -1, Turn = 0; bool bTake = false, bShut = false; };  // Row: the mouse points at it. Turn: to another page

class ShopPage {
public:
	float Overflow = 0.f;                                       // how far the card reaches below the page, for the check

	Wish Hear(const Counter& C, const Hands& H) {               // the mouse, with the places of the last picture
		Wish W; if (!C.bOn) return W;
		if (H.bMoved || H.bClick) for (const Spot& Q : Rows) if (Q.B.Has(H.X, H.Y) && View.Has(H.X, H.Y)) { W.Row = Q.N; W.bTake = H.bClick; }
		if (H.bClick) { for (const Spot& Q : Tabs) if (Q.B.Has(H.X, H.Y)) W.Turn = Q.N - C.Page; if (Press.Has(H.X, H.Y)) { W.Row = C.Row; W.bTake = true; } W.bShut = Leave.Has(H.X, H.Y); }
		if (H.Turned && !C.List.empty()) W.Row = std::clamp(C.Row - H.Turned, 0, int(C.List.size()) - 1);
		return W;
	}
	void Dud() { Shake = .16f; }                                // it cannot be had

	void Draw(Sheet& P, const Counter& C, float Dt, bool bStill) {
		Rows.clear(); Tabs.clear(); Press = Leave = {}; Overflow = 0.f; if (!C.bOn) { In = Scroll = 0.f; return; }
		In = bStill ? 1.f : std::min(1.f, In + Dt * 5.f); Shake = std::max(0.f, Shake - Dt); const float Big = std::min(P.T, 1.35f), Ease = 1.f - (1.f - In) * (1.f - In);
		const float Wide = std::min(P.W - 40.f, 830.f * std::max(1.f, Big)), High = std::min(P.H - 36.f, 700.f * std::max(1.f, Big)), X = P.W - Wide - 24.f + (1.f - Ease) * 60.f, Y = (P.H - High) * .5f, In_ = 24.f; // at the right, so that the man and his goods stay in sight
		P.RectAcross(0.f, 0.f, P.W * .30f, P.H, Rgb(0x05070b, .10f * Ease), Rgb(0x05070b, .34f * Ease)); P.Rect(P.W * .30f, 0.f, P.W * .70f, P.H, Rgb(0x05070b, .34f * Ease));
		P.Glow(X, Y + 5.f, Wide, High, 22.f, Rgb(0, .55f * Ease)); P.RectDown(X, Y, Wide, High, Rgb(0x2c221a, .97f * Ease), Rgb(0x1a140f, .98f * Ease)); P.Frame(X + 5.f, Y + 5.f, Wide - 10.f, High - 10.f, 1.5f, Rgb(0xb98a44, .55f * Ease)); if (In < .35f) return;

		const float HS = 30.f * Big, L = X + In_, R = X + Wide - In_; float YY = Y + 20.f;
		const float Purse_ = std::max(Sum(P, R, YY, C.Clean, true, Cream, false), Sum(P, R, YY + P.Em(1.4f), C.Dirty, false, Cream, false)); Sum(P, R, YY + P.Em(.95f), C.Clean, true, Cream); Sum(P, R, YY + P.Em(2.35f), C.Dirty, false, Cream);
		P.Word(EFont::Head, HS, L, YY + HS * .86f, Warm, C.Name); const float Said = P.Say(L, YY + HS * 1.16f, Wide - 2.f * In_ - Purse_ - 24.f, C.Line, P.Plain(P.Em(), Rgb(0xd8c9a6), 1.25f)); YY += std::max(HS * 1.16f + Said, P.Em(2.75f)) + 12.f;
		if (C.Pages.size() > 1) { // the pages of this counter
			const float F = P.Em(), BH = std::max(40.f, F * 1.35f + 12.f); float XX = L; for (size_t I = 0; I < C.Pages.size(); ++I) { const float BW = P.Width(EFont::Strong, F, C.Pages[I]) + 28.f; if (XX > L && XX + BW > R) { XX = L; YY += BH + 5.f; } const bool b = int(I) == C.Page; P.Rect(XX, YY, BW, BH, b ? Rgb(0x4a3a29) : Rgb(0x241c15)); if (b) P.Rect(XX, YY + BH - 4.f, BW, 4.f, Amber); P.Word(EFont::Strong, F, XX + BW * .5f, YY + BH * .5f + F * .335f - 1.f, b ? Cream : Rgb(0xbfb08f), C.Pages[I], EAt::Middle); Tabs.push_back({{XX, YY, BW, BH}, int(I)}); XX += BW + 5.f; } YY += BH + 12.f; }
		const float Foot = std::max(40.f, P.Em(1.9f)), Low = Y + High - Foot - 14.f, LW = (Wide - 2.f * In_ - 18.f) * .47f, DX = L + LW + 18.f, DW = R - DX;
		Goods_(P, C, {L, YY, LW, Low - YY}, Dt, bStill); if (C.Row >= 0 && C.Row < int(C.List.size())) Card(P, C.List[size_t(C.Row)], {DX, YY, DW, Low - YY});
		const std::string Out = P.bPad ? "{=Gamepad_FaceButton_Right}  Leave" : "{=Escape}  Leave", Turn_ = C.Pages.size() > 1 ? P.bPad ? "{=Gamepad_LeftShoulder} {=Gamepad_RightShoulder}  Other goods" : "{=PageUp} {=PageDown}  Other goods" : ""; Sheet::Style Q = P.Plain(P.Em(), Rgb(0xd8c9a6)); Q.CapSize = P.Em(.8f);
		const float FY = Low + 12.f + (Foot - Q.CapSize * 1.86f) * .5f, OW = P.Long(Out, Q); P.Say(L, FY, Wide, Out, Q); Leave = {L - 6.f, Low + 8.f, OW + 12.f, Foot}; if (!Turn_.empty()) P.Say(L + OW + 30.f, FY, Wide, Turn_, Q);
	}
	/** An amount with its kind, told by a word and by a shape: clean is a round coin, dirty a creased note. Right end at X, letters on Y. Returns the width. */
	static float Sum(Sheet& P, float X, float Y, int N, bool bClean, Colour C, bool bSee = true, bool bBoth = false) {
		const char* const Word = bBoth ? "dirty or clean" : bClean ? "clean" : "dirty";
		const float F = P.Em(1.18f), G = P.Em(.92f), WW = P.Width(EFont::Body, G, Word), NW = P.Width(EFont::Heavy, F, Money(N)), M = P.Em(.62f); const float All = WW + 7.f + NW + 9.f + M * 2.f; if (!bSee) return All;
		P.Word(EFont::Body, G, X, Y, Fade(C, .82f), Word, EAt::Right); P.Word(EFont::Heavy, F, X - WW - 7.f, Y, C, Money(N), EAt::Right); Mark(P, X - All + M, Y - F * .33f, M, bClean); if (bBoth) Mark(P, X - All - M * .9f, Y - F * .33f, M, true); return All;
	}
	static void Mark(Sheet& P, float X, float Y, float R, bool bClean) {
		if (bClean) { P.Disc(X, Y, R, Rgb(0xd9b45b)); P.Circle(X, Y, R * .70f, std::max(1.f, R * .13f), Rgb(0x7a5a1c)); return; }
		P.Fill({{X - R * 1.1f, Y - R * .42f}, {X - R * .3f, Y - R * .74f}, {X + R * .25f, Y - R * .46f}, {X + R * 1.1f, Y - R * .70f}, {X + R * .98f, Y + R * .46f}, {X + R * .2f, Y + R * .72f}, {X - R * .35f, Y + R * .44f}, {X - R, Y + R * .70f}}, Rgb(0x6f8a5c)); P.Line({{X - R * .3f, Y - R * .7f}, {X - R * .12f, Y}, {X - R * .35f, Y + R * .44f}}, std::max(1.f, R * .12f), Rgb(0x33452a)); P.Line({{X + R * .25f, Y - R * .46f}, {X + R * .42f, Y + R * .1f}, {X + R * .2f, Y + R * .72f}}, std::max(1.f, R * .12f), Rgb(0x33452a));
	}

private:
	struct Spot { Box B; int N = 0; }; std::vector<Spot> Rows, Tabs; Box View, Press, Leave; float In = 0.f, Scroll = 0.f, Shake = 0.f;
	static constexpr Colour Good = Rgb(0x23602f), Bad = Rgb(0xa3141f), Pen = Rgb(0x20170c);

	static void Lock(Sheet& P, float X, float Y, float R, Colour C) { P.Round(X - R * .8f, Y - R * .15f, R * 1.6f, R * 1.2f, R * .2f, C); std::vector<Point> A = Sheet::Arc(X, Y - R * .15f, R * .52f, R * .72f, 3.14159265f, 6.2831853f); P.Line(A, R * .24f, C); }
	static void Tick(Sheet& P, float X, float Y, float R, Colour C) { P.Line({{X - R * .7f, Y}, {X - R * .15f, Y + R * .55f}, {X + R * .8f, Y - R * .6f}}, R * .32f, C); }
	static void Arrow(Sheet& P, float X, float Y, float R, bool bUp, Colour C) { const float D = bUp ? 1.f : -1.f; P.Fill({{X - R * .8f, Y + R * .6f * D}, {X, Y - R * .75f * D}, {X + R * .8f, Y + R * .6f * D}}, C); }

	void Goods_(Sheet& P, const Counter& C, const Box& B, float Dt, bool bStill) {
		View = B; const float F = P.Em(1.06f), BH = std::max(44.f, F * 1.35f + 16.f), Step = BH + 4.f, All = Step * float(C.List.size()) - 4.f, Most = std::max(0.f, All - B.H);
		float To = Scroll; const float At = float(C.Row) * Step; if (At - Step * .6f < To) To = At - Step * .6f; if (At + BH + Step * .6f > To + B.H) To = At + BH + Step * .6f - B.H; To = std::clamp(To, 0.f, Most); Scroll = bStill || std::fabs(To - Scroll) < .5f ? To : Scroll + (To - Scroll) * (1.f - std::exp(-18.f * Dt));
		P.CutTo(B); const float Bar = Most > 1.f ? 12.f : 0.f;
		for (size_t I = 0; I < C.List.size(); ++I) { const Goods& G = C.List[I]; const Box Q{B.X, B.Y + float(I) * Step - Scroll, B.W - Bar, BH}; if (Q.Bottom() < B.Y || Q.Y > B.Bottom()) continue; const bool b = int(I) == C.Row, bFar = !G.Takes(); const float M = Q.Y + BH * .5f, TY = M + F * .335f;
			P.Rect(Q.X, Q.Y, Q.W, Q.H, b ? Blue : Rgb(0x120d09, .62f)); if (b) P.Rect(Q.X, Q.Y, 5.f, Q.H, Amber); const Colour T = b ? Cream : bFar ? Rgb(0xa69a80) : Rgb(0xe6dbbf); float End = Q.Right() - 12.f; // Right: what stands at the end of a row that is no possession
			if (G.State == EGoods::Note || (G.State == EGoods::Yours && !G.Right.empty())) {}
			else if (G.State == EGoods::Yours || G.State == EGoods::On) { const std::string S = G.State == EGoods::On ? "On" : "Yours"; End -= P.Word(EFont::Body, P.Em(.96f), End, TY, Rgb(b ? 0xd6e8c8 : 0x9fc08a), S, EAt::Right) + P.Em(.95f); Tick(P, End + P.Em(.4f), M, P.Em(.36f), Rgb(b ? 0xd6e8c8 : 0x9fc08a)); }
			else if (G.State == EGoods::Ready || G.State == EGoods::TooDear) { End -= P.Word(EFont::Strong, F, End, TY, G.State == EGoods::TooDear ? Rgb(0xff9a86) : T, Money(G.Price), EAt::Right) + P.Em(1.4f); Mark(P, End + P.Em(.62f), M, P.Em(.46f), G.bClean); if (G.bBoth) { End -= P.Em(.9f); Mark(P, End + P.Em(.62f), M, P.Em(.46f), true); } }
			else { End -= P.Em(1.1f); Lock(P, End + P.Em(.7f), M, P.Em(.42f), T); }
			if (!G.Right.empty()) End -= (G.State == EGoods::On ? P.Em(.7f) : 0.f) + P.Word(EFont::Strong, F, End - (G.State == EGoods::On ? P.Em(.7f) : 0.f), TY, T, G.Right, EAt::Right) + P.Em(.6f);
			P.Word(EFont::Strong, Fitted(P, G.Name, End - Q.X - 26.f, F), Q.X + 16.f, TY, T, G.Name); Rows.push_back({Q, int(I)}); }
		P.CutBack(); if (Bar > 0.f) { const float H = std::max(28.f, B.H * B.H / All); P.Round(B.Right() - 6.f, B.Y, 5.f, B.H, 2.5f, Rgb(0xe9e0c9, .12f)); P.Round(B.Right() - 6.f, B.Y + (B.H - H) * Scroll / Most, 5.f, H, 2.5f, Rgb(0xe9e0c9, .6f)); }
	}
	static float Fitted(Sheet& P, const std::string& S, float Wide, float F) { const float W = P.Width(EFont::Strong, F, S); return W > Wide && W > 1.f ? F * std::max(.7f, Wide / W) : F; }
	static std::string Number(float V, int Digits) { char T[24]; std::snprintf(T, sizeof(T), "%.*f", Digits, double(V)); return T; }

	void Card(Sheet& P, const Goods& G, const Box& B) { // a price card in the writing of the shop
		const float Pad = 18.f, X = B.X + Pad, W = B.W - 2.f * Pad, FS = 23.f * std::min(P.T, 1.35f); P.Glow(B.X, B.Y + 3.f, B.W, B.H, 10.f, Rgb(0, .45f)); P.RectDown(B.X, B.Y, B.W, B.H, Rgb(0xeadfc3), Rgb(0xdacda9)); P.Frame(B.X + 6.f, B.Y + 6.f, B.W - 12.f, B.H - 12.f, 1.2f, Rgb(0x8c774c, .7f));
		float Y = B.Y + 15.f; Sheet::Style H = P.Plain(FS, Pen, 1.14f); H.Font = EFont::Head; Y += P.Say(X, Y, W, G.Name, H) + 6.f; if (G.Gun >= 0 && G.Gun < int(std::size(GunPictures)) && B.H > 400.f * P.T) { const float GW = std::min(W * .62f, 190.f); GunWear On; if (G.Slot >= 0) { for (int I = 0; I < nr::FitSlots; ++I) On.Fit[I] = nrh::Worn(G.Gun, I); On.Fit[G.Slot] = G.Kind; On.Mark = G.Slot; On.Hot = Rgb(0xa3141f); } DrawGun(P, G.Gun, X + (W - GW) * .5f, Y, GW, Rgb(0x2b2115), EAt::Middle, false, On); Y += GW * 66.f / 148.f + 6.f; }
		const float A = P.Em(.30f); for (int I = 0; I < 2; ++I) { const std::string& S = I ? G.Minus : G.Plus; if (S.empty()) continue; const Colour K = I ? Bad : Good; Arrow(P, X + A + 1.f, Y + P.Em(.66f), A, !I, K); Y += P.Say(X + P.Em(1.1f), Y, W - P.Em(1.1f), S, P.Plain(P.Em(1.06f), K, 1.25f)) + 2.f; } Y += 7.f;
		if (!G.Figures.empty()) { const float F = P.Em(), LH = F * 1.42f, O = X + W * .62f, N = X + W - P.Em(1.1f); for (const Figure& Q : G.Figures) { P.Rect(X, Y, W, 1.f, Rgb(0x8c774c, .45f)); const float T = Y + LH * .5f + F * .34f; const std::string Was = Number(Q.Old, Q.Digits), Now = Number(Q.New, Q.Digits); const bool bSame = Was == Now, bUp = (Q.New > Q.Old) != Q.bLess; P.Word(EFont::Body, F, X, T, Pen, Q.Word); P.Word(EFont::Body, F, O, T, Rgb(0x5d4e35), Was, EAt::Right);
				if (!bSame) { const float AX = O + P.Em(.45f), AY = Y + LH * .52f, AW = P.Em(.9f); P.Line({{AX, AY}, {AX + AW, AY}}, 1.6f, Rgb(0x5d4e35)); P.Line({{AX + AW - 5.f, AY - 4.f}, {AX + AW, AY}, {AX + AW - 5.f, AY + 4.f}}, 1.6f, Rgb(0x5d4e35)); P.Word(EFont::Heavy, F, N, T, bUp ? Good : Bad, Now, EAt::Right); Arrow(P, X + W - P.Em(.38f), AY, P.Em(.28f), bUp, bUp ? Good : Bad); } Y += LH; } P.Rect(X, Y, W, 1.f, Rgb(0x8c774c, .45f)); }
		const float BH = std::max(44.f, P.Em(1.2f) * 1.35f + 14.f), BY = B.Bottom() - 16.f - BH, SX = Shake > 0.f ? std::sin(Shake * 90.f) * 5.f : 0.f; const bool bPrice = G.State != EGoods::Yours && G.State != EGoods::On && G.Price > 0; const float PY = BY - (bPrice ? P.Em(1.5f) : 4.f);
		if (bPrice) { P.Word(EFont::Body, P.Em(), X, PY + P.Em(1.0f), Pen, "Price"); Sum(P, X + W, PY + P.Em(1.0f), G.Price, G.bClean, Pen, true, G.bBoth); }
		if (G.Takes() && G.Verb.empty()) {} else if (G.Takes()) { Press = {X + SX, BY, W, BH}; Enamel(P, Press, 1.f, G.State == EGoods::Ready && G.Price > 0, 1.15f); Sheet::Style Q = P.Plain(P.Em(1.16f), Cream); Q.Font = Q.BoldFont = EFont::Strong; Q.CapSize = P.Em(.86f); const std::string S = (P.bPad ? "{=Gamepad_FaceButton_Bottom}  " : "{=Enter}  ") + G.Verb; P.Say(X + SX, BY + (BH - std::max(Q.Size * Q.Line, Q.CapSize * 1.86f)) * .5f, W, S, Q, EAt::Middle); }
		else if (G.State != EGoods::Note || !G.Why.empty()) { const std::string S = G.Why.empty() ? Usual(G.State) : G.Why; const Sheet::Style Q = P.Plain(P.Em(), G.State == EGoods::TooDear ? Bad : Pen, 1.2f); const float TH = P.Tall(W - 44.f, S, Q), RH = std::max(BH, TH + 14.f), RY = B.Bottom() - 16.f - RH; P.Rect(X + SX, RY, W, RH, Rgb(0xbfae84)); Lock(P, X + SX + 20.f, RY + RH * .5f, 9.f, Pen); P.Say(X + SX + 38.f, RY + (RH - TH) * .5f, W - 44.f, S, Q); }
		Overflow = std::max(0.f, Y - PY);
	}
	static const char* Usual(EGoods S) { switch (S) { case EGoods::TooDear: return "Not enough money for it"; case EGoods::NeedsRank: return "Not for somebody he does not know yet"; case EGoods::NeedsUse: return "Use the gun on more jobs first"; case EGoods::NeedsGun: return "It fits a gun you do not have"; case EGoods::NotReady: return "Not in yet. Ask again another night"; default: return ""; } }
};

/** The mouse on the open page of the rules (M.Game.Desk), and the sound of every press. Keys and controller are heard by the rules themselves (Flow::AtDesk), and the row they stand on is D.Row. */
class DeskHand {
public:
	void Step(Flow& G, ShopPage& Page, Counter& C, const Hands& H, std::vector<const char*>& Clicks) {
		const nrg::DeskShow& D = G.Desk; nrg::ToCounter(D, G.Purse, C); if (D.Kind == nrg::EDesk::Scrapyard || D.Kind == nrg::EDesk::Crew) for (Goods& Q : C.List) Q.bBoth = Q.Price > 0 && !Q.bClean; /* nr::CoinOf: car parts, vests and what one learns */ for (Goods& Q : C.List) if (Q.Gun >= 0) for (int S = 0; S < nr::FitSlots; ++S) for (int I = 1; I <= 2; ++I) if (const std::string W = nr::PartSays(nr::GunFrom(Q.Gun), S, I).Name; !W.empty() && Q.Name.find(W) != std::string::npos) { Q.Slot = S; Q.Kind = I; } /* marked red on the picture of the gun */ if (D.Kind == nrg::EDesk::After) { C.bOn = false; } if (D.Kind == nrg::EDesk::Bench && D.Bench.T >= 0.f) C.bOn = false; /* his hands are at work: the gun alone is seen */
		if (D.Duds > Duds) { Clicks.push_back("dud"); Page.Dud(); } else if (D.Kind != Kind || D.Page != Leaf) Clicks.push_back("click"); else if (D.Row != Row && !D.bCounts) Clicks.push_back("tick"); Kind = D.Kind; Leaf = D.Page; Row = D.Row; Duds = D.Duds; if (G.bPaused || (!C.bOn && D.Kind != nrg::EDesk::After)) return;
		const Wish W = D.Kind == nrg::EDesk::After ? Mouse ? Mouse(H, D.Row) : Wish() : Page.Hear(C, H); /* the page after a job has a look of its own, NRScreenMoney.h */ if (W.bShut) G.DeskShut(); else if (W.Turn) G.DeskTurn(W.Turn); else if (W.bTake && W.Row >= 0) G.DeskPick(W.Row); else if (W.Row >= 0) G.DeskPoint(W.Row);
	}
	std::function<Wish(const Hands&, int)> Mouse; // where the mouse is on the page after a job
private:
	nrg::EDesk Kind = nrg::EDesk::None; int Leaf = 0, Row = 0, Duds = 0;
};

/** The goods of a tester as a page of the rules, so that what he sees went the same way. */
inline nrg::DeskShow Lent(const Counter& C, nrg::EDesk Kind) { nrg::DeskShow D; D.Kind = Kind; D.Row = C.Row; D.Name = C.Name; D.Line = C.Line; D.PageNames = C.Pages; D.Pages = int(C.Pages.size()); for (const Goods& G : C.List) { nrg::Offer O; O.Name = G.Name; O.Plus = G.Plus; O.Minus = G.Minus; O.Price = G.Price; O.bClean = G.bClean; O.State = nrg::EOffer(G.State); O.Why = G.Why; O.Verb = G.Verb; O.Gun = G.Gun; O.Needs = 3; for (const Figure& F : G.Figures) if (O.N < int(std::size(O.Pairs))) { static const char* Words[] = {"Damage", "Rounds", "Shots a second", "Loading, seconds", "Full force, metres", "To the hand, seconds", "To the eye, seconds", "Spread at the hip", "Spread aimed"}; for (const char* W : Words) if (F.Word == W) O.Pairs[O.N++] = {W, F.Old, F.New, F.bLess}; } D.Offers.push_back(std::move(O)); } return D; }

/** Something to look at, for nr.Desk. Not the prices of the game: those come from the rules. */
inline Counter Sample(const std::string& Kind) {
	Counter C; C.bOn = true; C.Dirty = 340; C.Clean = 85; const nr::GunDef& A = nr::Def(nr::EGun::Alderman);
	const auto Gun = [&](const char* Name, const char* Plus, const char* Minus, int Price, EGoods S, const char* Why, int K, float Body, int Mag, float Rate, float Load, float Near, float Ready) { Goods G; G.Name = Name; G.Plus = Plus; G.Minus = Minus; G.Price = Price; G.State = S; G.Why = Why; G.Gun = K; G.Figures = {{"Damage", A.Body, Body}, {"Rounds", float(A.Magazine), float(Mag)}, {"Shots a second", A.Rate, Rate, false, 1}, {"Loading, seconds", A.Reload, Load, true, 2}, {"Full force, metres", A.Near, Near}, {"To the hand, seconds", A.Ready, Ready, true, 2}}; C.List.push_back(G); };
	if (Kind == "tools") { C.Name = "Hardware shop"; C.Line = "Good morning. Screws are on the left, questions are not sold here."; C.Pages = {"Sights", "Grips", "Actions", "Drill"}; for (int I = 0; I < 14; ++I) { Goods G; G.Name = I % 2 ? "Fine sight, test gun" : "Tall sight, test gun"; G.Plus = I % 2 ? "Steady far away" : "Faster on the mark"; G.Minus = I % 2 ? "Slower to aim" : "Wide from the hip"; G.Price = 30 + 5 * I; G.bClean = true; G.State = G.Price > C.Clean ? EGoods::TooDear : EGoods(I == 1 ? 1 : I == 2 ? 0 : I == 3 ? 5 : I == 5 ? 6 : I == 6 ? 7 : 2); if (G.State == EGoods::On) G.Verb = "Take it off"; G.Figures = {{"To the eye, seconds", .15f, I % 2 ? .17f : .11f, true, 2}, {"Spread at the hip", 2.2f, I % 2 ? 2.2f : 2.5f, true, 1}, {"Spread aimed", .4f, I % 2 ? .2f : .4f, true, 1}}; C.List.push_back(G); } return C; }
	if (Kind == "bench") { const nr::GunDef& Q = nr::Def(nr::EGun::Courier); for (int S = 0; S < nr::FitSlots; ++S) for (int K = 1; K <= 2; ++K) { const nr::PartWords& W = nr::PartSays(nr::EGun::Courier, S, K); Goods G; G.Name = W.Name; G.Plus = W.Plus; G.Minus = W.Minus; G.State = S == 1 && K == 1 ? EGoods::On : S < 3 ? EGoods::Yours : EGoods::NeedsUse; G.Figures = {{"Damage", Q.Body, Q.Body * (K == 2 ? .9f : 1.f)}, {"Rounds", 8.f, S == 2 ? K == 1 ? 12.f : 6.f : 8.f}, {"Loading, seconds", Q.Reload, S == 2 ? Q.Reload * (K == 1 ? 1.15f : .8f) : Q.Reload, true}}; C.List.push_back(G); } return C; }
	C.Name = "Back door, Cannery Street"; C.Line = "He counts the money before he says good evening."; C.Pages = {"Guns", "Barrels", "Magazines"};
	Gun("Sparrow", "Quickest to the hand", "Hits less hard", 90, EGoods::Yours, "", 4, 34.f, 7, 5.f, 1.5f, 14.f, .08f); C.List.back().Verb = "Take it along"; Gun("Courier", "Eight quick shots", "Less force up close", 180, EGoods::Ready, "", 5, 48.f, 8, 4.2f, 1.75f, 22.f, .11f); Gun("Harbor pump gun", "Clears a doorway", "Loads shell by shell", 220, EGoods::Ready, "", 1, 128.f, 6, 1.1f, 3.3f, 9.f, .18f); Gun("Doorman", "Ends it within eight metres", "Two shots, then load", 260, EGoods::NeedsRank, "He sells it to a *Small Fry*. You are On the Corner", 6, 306.f, 2, 3.f, 2.f, 8.f, .11f); Gun("Riveter submachine gun", "Forty rounds", "It climbs", 380, EGoods::TooDear, "$40 are missing", 2, 19.f, 40, 10.5f, 2.8f, 14.f, .15f); Gun("Canal", "Good in the middle", "Best at nothing", 520, EGoods::NotReady, "", 7, 38.f, 15, 5.2f, 2.1f, 28.f, .17f); Gun("Longshore rifle", "One round, one man", "Slow to raise", 600, EGoods::NeedsRank, "", 3, 80.f, 5, 1.3f, 2.6f, 50.f, .22f);
	return C;
}

} // namespace nrs
