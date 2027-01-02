// The screen, the part without Unreal in it: money and the climb. What he carries in the street, the card of a new rank, one line for a goal, a bond or a gift, the slate in the lane, and the page after a job.
// Everything comes from nrg::PurseShow, nrg::DeskShow and the events of nrg::EOwn; prices, ranks and words from Core/NRMoney.h and NRClimb.h.
#pragma once
#include "Game/NRScreenHud.h"
#include "Game/NRScreenShop.h"

namespace nrs {

class Ledger {
public:
	bool bTry = false; nrg::PurseShow Try; // a tester lends his own numbers (nr.Desk after, nr.Purse)
	const nrg::PurseShow& Purse(const Moment& M) const { return bTry ? Try : M.Game.Purse; }
	bool bPage = false;                    // the page after a job is open: what it says needs no line in the street afterwards
	float Overflow = 0.f;                  // how far the page after a job reaches below its edge, for the check

	void Hear(const Moment& M, Hud& H) {
		H.Shops = M.Game.Owned.Shops; const bool bWasPage = bPage; bPage = M.Game.Desk.Kind == nrg::EDesk::After; if (bWasPage && !bPage) Forget();
		for (const nrg::Event& E : M.Events) {
			if (E.From != nrg::EFrom::Own) continue; const int V = int(std::lround(E.Value)), W = std::clamp(E.Who, 0, 2); static constexpr const char* Three[3] = {"Dot", "Sal", "Augie"};
			switch (EOwn(E.What)) {
			case EOwn::MoneyIn: Pop(V, E.Who != 0); break; case EOwn::MoneyLost: Pop(-V, E.Who != 0); break;
			case EOwn::RankUp: Ranks.push_back(std::clamp(V, 2, nr::RankCount)); break;
			case EOwn::HalfRank: if (V < nr::RankCount) Later(std::string("Halfway to *") + nr::RankNames[std::clamp(V, 1, nr::RankCount - 1)] + "*. Look at the mask wall"); break;
			case EOwn::GoalDone: Later("Goal met: " + Goal(E.Who, V)); break;
			case EOwn::BondUp: for (int K = 0; K < 2; ++K) if (V >= nr::BondFrom[K] && Bonds[W] < nr::BondFrom[K]) Later(nr::BondTexts[W][K]); Bonds[W] = V; break;
			case EOwn::BondLow: Bonds[W] = V; Later(std::string(Three[W]) + " thinks the share was too small"); break;
			case EOwn::Gift: Later(nr::GiftTexts[W]); break;
			case EOwn::ShopFound: if (E.Who >= 0 && E.Who < int(nr::EStore::Count)) Later(std::string("On your map now: ") + nr::StoreHours[E.Who].Name); break;
			case EOwn::GunGone: Later(std::string("The police have your ") + nr::Def(nr::GunFrom(V)).Name); break;
			case EOwn::GunBack: Later(std::string(nr::Def(nr::GunFrom(V)).Name) + ": yours again"); break;
			case EOwn::TooDear: if (!M.Game.Desk.Open()) H.Tell(Money(V) + " are missing"); break; case EOwn::Locked: if (!M.Game.Desk.Open()) H.Tell(std::string("Not yet. First you have to be *") + nr::RankNames[std::clamp(V, 1, nr::RankCount) - 1] + "*"); break;
			case EOwn::RangeHit: HitFor = 2.f; HitAt = E.Value; break;
			case EOwn::Begin: Forget(); break;
			default: break; } }
	}

	void Draw(Sheet& P, const Moment& M, Hud& H) { // in the street and in the garage
		const nrg::State& S = M.S; const nrg::Flow& G = M.Game; if (!M.bStill) { PopFor = std::max(0.f, PopFor - M.Dt); HitFor = std::max(0.f, HitFor - M.Dt); Rest = std::max(0.f, Rest - M.Dt); } const float Carried = bTry ? Try.Carried : std::max(G.Purse.Carried, S.Drive.Carried); Pocket += (Carried - Pocket) * (1.f - std::exp(-7.f * M.Dt)); if (std::fabs(Carried - Pocket) < .6f) Pocket = Carried;
		const bool bCalm = S.StageOf() != EJobStage::Loud && S.Drive.Heat <= 0.f && S.Down <= 0.f && !G.Film.On() && !G.Desk.Open() && !S.Driving();
		if (G.Screen == EScreen::Roam && !G.bGray && !S.Driving() && (Pocket > .5f || PopFor > 0.f)) { // low at the right, over the clock or over the gun
			const float R = P.W - P.Side, F = P.Em(1.18f), Y = H.RightLow(P, S.Masked > 0.f) - 10.f; if (Pocket > .5f) { const float A = 1.f, WW = P.Word(EFont::Body, P.Em(.92f), R, Y, Fade(Cream, .9f * A), "in your pocket", EAt::Right, .9f), NW = P.Word(EFont::Heavy, F, R - WW - 7.f, Y, Cream, Money(int(std::lround(Pocket))), EAt::Right, .9f); ShopPage::Mark(P, R - WW - NW - 16.f - P.Em(.62f), Y - F * .33f, P.Em(.62f), false); }
			if (PopFor > 0.f) { const float A = std::min(1.f, PopFor / .5f), Up = P.Em(1.5f) + (M.Opt.bMotion ? 0.f : (1.f - std::min(1.f, (3.f - PopFor) * 4.f)) * -14.f); P.Word(EFont::Heavy, P.Em(1.4f), R, Y - Up, Fade(PopN < 0 ? Rgb(0xff8a76) : Rgb(0xbfe0a4), A), (PopN < 0 ? "" : "+") + Money(PopN), EAt::Right, .9f); } }
		if (G.Desk.Kind == nrg::EDesk::Range) Slate(P, G.Desk);
		if (!bCalm) return;
		if (Card <= 0.f && !Ranks.empty() && Rest <= 0.f) { CardIs = Ranks.front(); Ranks.erase(Ranks.begin()); Card = CardAll; }
		if (Card > 0.f) { if (!M.bStill) Card -= M.Dt; Calling(P, CardAll - Card, CardIs, !M.Opt.bMotion); Rest = .6f; return; }
		if (!Lines.empty() && Rest <= 0.f) { H.Tell(Lines.front(), 1); Lines.erase(Lines.begin()); Rest = 2.2f; }
	}

	// ---- the page after a job: the rules count its rows (Shop::After_) and own the mark on them, here is the book in which they stand ----
	Wish HearPage(const Hands& H, int Row) const { Wish W; if (H.bMoved || H.bClick) for (const auto& Q : Lines_) if (Q.B.Has(H.X, H.Y) && View.Has(H.X, H.Y)) { W.Row = Q.N; W.bTake = H.bClick && Q.bDoes; } if (H.bClick && Press.W > 0.f && Press.Has(H.X, H.Y)) { W.Row = Row; W.bTake = true; } if (H.bClick && On.W > 0.f && On.Has(H.X, H.Y)) W.bShut = true; if (H.Turned) W.Row = std::max(0, Row - H.Turned); return W; }
	void Page(Sheet& P, const Moment& M) {
		Lines_.clear(); On = Press = View = {}; Overflow = 0.f; const nrg::DeskShow& D = M.Game.Desk; if (D.Kind != nrg::EDesk::After) { In = Need = Scroll = 0.f; return; } const nrg::PurseShow& Q = Purse(M); In = M.Opt.bMotion ? 1.f : std::min(1.f, In + std::max(M.Dt, .016f) * 1.1f);
		if (Need <= 0.f) { const float V = P.Veil; P.Veil = 0.f; Sheet_(P, M, Q); P.Veil = V; Lines_.clear(); } Sheet_(P, M, Q); // once unseen, to learn how high it has to be
	}
	void Forget() { Lines.clear(); PopFor = 0.f; }
	void NewJob() { Forget(); Card = 0.f; Pocket = 0.f; }
	static std::string Goal(int Which, int Grade) { if (Which < 0 || Which >= int(nr::EFeat::Count)) return ""; const nr::FeatWords& W = nr::GoalTexts[Which]; std::string S = W.Text; const int N = W.Grade[std::clamp(Grade, 1, 3) - 1]; if (const size_t I = S.find('#'); I != std::string::npos) S.replace(I, 1, std::to_string(N)); if (N == 1 && Which == int(nr::EFeat::Waves)) S.pop_back(); return S; }

private:
	void Sheet_(Sheet& P, const Moment& M, const nrg::PurseShow& Q) {
		const nrg::DeskShow& D = M.Game.Desk; const float T = std::min(P.T, 1.22f), Wide = std::min(P.W - 40.f, 1080.f * std::max(1.f, T)), High = std::min(P.H - 32.f, std::max(Need, 690.f * std::max(1.f, T))), X = (P.W - Wide) * .5f, Y = (P.H - High) * .5f; const auto E = [T](float N) { return 18.f * T * N; };
		P.Rect(0.f, 0.f, P.W, P.H, Rgb(0x05070b, .72f)); P.Glow(X, Y + 6.f, Wide, High, 26.f, Rgb(0, .6f)); P.RectDown(X, Y, Wide, High, Rgb(0xe9dec2), Rgb(0xd8caa5)); P.Frame(X + 7.f, Y + 7.f, Wide - 14.f, High - 14.f, 1.4f, Rgb(0x8c774c, .8f)); // a page of the book that Bell and Son keep
		const float L = X + 30.f, R = X + Wide - 30.f, Mid = L + (R - L) * .53f, LW = Mid - 22.f - L, RX = Mid + 22.f, RW = R - RX, Low = Y + High - 24.f - E(2.9f); P.Rect(Mid, Y + 30.f, 1.2f, Low - Y - 44.f, Rgb(0x8c774c, .55f));
		const auto Title = [&](const std::string& S, float PX, float PY) { P.Word(EFont::Head, E(1.28f), PX, PY + E(1.05f), Pen, S); return PY + E(1.5f); };
		// left: what the night brought and cost, row by row
		float A = Title(D.Name, L, Y + 24.f); A += P.Say(L, A, LW, D.Line, Small(E(.95f))) + 6.f; { const float F = E(1.f), B = Low - F * .35f; P.Word(EFont::Body, F, L, B, Fade(Pen, .78f), "In the safe now"); if (D.bCounts) P.Word(EFont::Body, F, L + LW, B, Fade(Pen, .6f), "still counting", EAt::Right); else P.Word(EFont::Strong, F, L + LW, B, Pen, Money(int(Q.Dirty)) + " dirty, " + Money(int(Q.Clean)) + " clean", EAt::Right); } // the sum comes last
		const float DH = E(7.4f), DY = Low - E(1.6f) - DH, RH = E(1.62f); View = {L, A, LW, std::max(1.f, std::floor((DY - 8.f - A) / RH)) * RH}; /* whole rows only: none is cut in half */ const int N = int(D.Offers.size()); const float All = RH * float(N), Most = std::max(0.f, All - View.H), Bar = Most > 1.f ? 11.f : 0.f; float Aim = Scroll; const float At = float(D.Row) * RH; if (At - RH < Aim) Aim = At - RH; if (At + RH * 2.f > Aim + View.H) Aim = At + RH * 2.f - View.H; Aim = std::clamp(Aim, 0.f, Most); Scroll = M.Opt.bMotion || std::fabs(Aim - Scroll) < .5f ? Aim : Scroll + (Aim - Scroll) * (1.f - std::exp(-9.f * std::max(M.Dt, .016f)));
		P.CutTo(View); for (int I = 0; I < N; ++I) { const nrg::Offer& O = D.Offers[size_t(I)]; const Box B{L, View.Y + float(I) * RH - Scroll, LW - Bar, RH - 2.f}; if (B.Bottom() < View.Y || B.Y > View.Bottom()) continue; const bool b = I == D.Row; const float F = E(1.06f), TY = B.Y + B.H * .5f + F * .335f; if (b) { P.Rect(B.X, B.Y, B.W, B.H, Blue); P.Rect(B.X, B.Y, 4.f, B.H, Amber); } else P.Rect(B.X, B.Bottom(), B.W, 1.f, Rgb(0x8c774c, .35f));
			const bool bIn = O.Right.rfind("+", 0) == 0, bOut = O.Right.rfind("-", 0) == 0; const float End = O.Right.empty() ? 0.f : P.Word(bIn || bOut ? EFont::Heavy : EFont::Strong, F, B.Right() - 9.f, TY, b ? bOut ? Rgb(0xffb09f) : Cream : bOut ? Bad : bIn ? Good : Pen, O.Right, EAt::Right) + 14.f; const float NW = P.Width(EFont::Strong, F, O.Name), Room = B.W - 22.f - End, FF = NW > Room ? F * std::max(.66f, Room / NW) : F; P.Word(EFont::Strong, FF, B.X + 12.f, TY, b ? Cream : Pen, O.Name); Lines_.push_back({B, I, !O.Verb.empty()}); } P.CutBack();
		if (Bar > 0.f) { const float H = std::max(24.f, View.H * View.H / All); P.Round(View.Right() - 5.f, View.Y, 4.f, View.H, 2.f, Rgb(0x8c774c, .3f)); P.Round(View.Right() - 5.f, View.Y + (View.H - H) * Scroll / Most, 4.f, H, 2.f, Rgb(0x8c774c)); }
		P.Rect(L, DY, LW, DH, Rgb(0xc9ba92, .7f)); if (D.Row >= 0 && D.Row < N) { const nrg::Offer& O = D.Offers[size_t(D.Row)]; float C = DY + 8.f; const bool bDoes = !O.Verb.empty() && !D.bCounts; const float BW = bDoes ? E(12.f) : 0.f, W = LW - 24.f; for (int I = 0; I < 2; ++I) if (const std::string& S = I ? O.Minus : O.Plus; !S.empty()) C += P.Say(L + 12.f, C, W, S, Text(E(1.f), I ? Bad : Good)) + 2.f;
			if (O.N) { std::string S; for (int I = 0; I < O.N; ++I) { const auto& V = O.Pairs[I]; const auto Num = [&V](float K) { char Z[24]; std::snprintf(Z, sizeof(Z), "%.*f", V.Digits, double(K)); return std::string(Z); }; S += (I ? ".   " : "") + std::string(V.Word) + " " + Num(V.Old) + (Num(V.Old) == Num(V.New) ? "" : " to *" + Num(V.New) + "*"); } C += P.Say(L + 12.f, C, W, S, Text(E(1.f))) + 2.f; }
			if (bDoes) { const float BH = E(2.1f); Press = {L + LW - BW - 10.f, DY + DH - BH - 9.f, BW, BH}; Enamel(P, Press, 1.f, false, 1.f); Sheet::Style V = P.Plain(E(1.f), Cream); V.Font = V.BoldFont = EFont::Strong; V.CapSize = E(.8f); P.Say(Press.X, Press.Y + (BH - std::max(V.Size * V.Line, V.CapSize * 1.86f)) * .5f, BW, std::string(P.bPad ? "{=Gamepad_FaceButton_Bottom}  " : "{=Enter}  ") + O.Verb, V, EAt::Middle); } Overflow = std::max(Overflow, C - (bDoes ? Press.Y : DY + DH)); }
		// right: the name, the goals, the three
		float B = Y + 24.f; const int Rank = std::clamp(int(Q.Rank), 1, nr::RankCount); B = Title("Your name", RX, B); { const float F = E(2.1f), W = P.Width(EFont::Head, F, nr::RankNames[Rank - 1]), FF = W > RW ? F * RW / W : F; P.Word(EFont::Head, FF, RX, B + F * .92f, Bad, nr::RankNames[Rank - 1]); B += F * 1.28f; const float K = Q.RankTo > Q.RankFrom ? std::clamp((Q.Name - Q.RankFrom) / (Q.RankTo - Q.RankFrom), 0.f, 1.f) : 1.f, H = E(.62f); P.Round(RX, B, RW, H, H * .5f, Rgb(0xb6a47a)); if (K > .01f) P.Round(RX, B, std::max(H, RW * K * Grow(.15f)), H, H * .5f, Bad); P.Rect(RX + RW * .5f - 1.f, B - 2.f, 2.f, H + 4.f, Fade(Pen, .55f)); B += H + 5.f;
			if (Rank < nr::RankCount) B += P.Say(RX, B, RW, std::to_string(std::max(0, int(std::lround(Q.RankTo - Q.Name)))) + " more make you *" + nr::RankNames[Rank] + "*. That opens: " + Small_(nr::RankOpens[Rank]), Text(E(1.f))) + 10.f; else B += P.Say(RX, B, RW, "There is no bigger name in Port Sorrow.", Text(E(1.f))) + 10.f; }
		if (Q.Goal[0] >= 0.f || Q.Goal[1] >= 0.f || Q.Goal[2] >= 0.f) { B = Title("Your goals now", RX, B) + 2.f; for (int I = 0; I < 3; ++I) { if (Q.Goal[I] < 0.f) continue; const int Met = std::clamp(int(Q.GoalDone[I]), 0, 3); const float S = E(.34f), BW = S * 8.4f; for (int K = 0; K < 3; ++K) { const float CX = RX + RW - BW + S * (1.f + 2.9f * float(K)), CY = B + E(.68f); if (K < Met) P.Disc(CX, CY, S, Good); P.Circle(CX, CY, S, 1.6f, K < Met ? Good : Fade(Pen, .55f)); if (K < Met) P.Line({{CX - S * .45f, CY}, {CX - S * .08f, CY + S * .38f}, {CX + S * .5f, CY - S * .38f}}, 1.8f, Cream); } B += P.Say(RX, B, RW - BW - 8.f, Goal(int(Q.Goal[I]), std::max(1, Met)), Text(E(1.f), Met ? Good : Pen)) + 3.f; } B += 8.f; }
		B = Title("What they think of you", RX, B) + 4.f; static constexpr const char* Names[3] = {"Dot", "Sal", "Augie"}; for (int I = 0; I < 3; ++I) { const float V = std::clamp(Q.Bond[I], -20.f, 100.f), F = E(1.06f), NW = P.Width(EFont::Strong, F, "Augie") + 14.f, BX = RX + NW, BW = RW - NW, H = E(.5f), BY = B + F * .5f - H * .5f, Zero = BX + BW * 20.f / 120.f, To = BX + BW * (V + 20.f) / 120.f; P.Word(EFont::Strong, F, RX, B + F * .84f, Pen, Names[I]); P.Round(BX, BY, BW, H, H * .5f, Rgb(0xb6a47a)); const float A0 = std::min(Zero, To), A1 = std::max(Zero, To); if (A1 - A0 > 1.f) P.Rect(A0, BY, (A1 - A0) * Grow(.3f), H, V < 0.f ? Bad : Good); P.Rect(Zero - 1.f, BY - 4.f, 2.f, H + 8.f, Pen); for (int K : nr::BondFrom) P.Disc(BX + BW * float(K + 20) / 120.f, BY + H * .5f, H * .62f, V >= float(K) ? Amber : Rgb(0x8c774c)); B += F * 1.3f; const int St = V >= float(nr::BondFrom[1]) ? 1 : V >= float(nr::BondFrom[0]) ? 0 : -1; if (St >= 0) B += P.Say(BX, B - F * .12f, BW, nr::BondTexts[I][St], Small(E(.9f))) + 3.f; else if (V < 0.f) B += P.Say(BX, B - F * .12f, BW, "Not happy. Share fairly, or help when it counts", Small(E(.9f))) + 3.f; }
		Overflow = std::max(Overflow, B - Low); Need = B - Y + 24.f + E(2.9f) + 16.f; Sheet::Style W = P.Plain(E(1.22f), Cream); W.Font = W.BoldFont = EFont::Strong; W.CapSize = E(.9f); const std::string Go = std::string(P.bPad ? "{=Gamepad_FaceButton_Right}  " : "{=Escape}  ") + "Go home"; const float GW = P.Long(Go, W) + 54.f, GH = E(2.5f); On = {R - GW, Y + High - 22.f - GH, GW, GH}; Enamel(P, On, 1.f, true, 1.1f); P.Say(On.X, On.Y + (GH - std::max(W.Size * W.Line, W.CapSize * 1.86f)) * .5f, GW, Go, W, EAt::Middle);
		{ Sheet::Style K = P.Plain(E(1.f), Fade(Pen, .85f)); K.CapSize = E(.8f); P.Say(L, On.Y + (GH - K.CapSize * 1.86f) * .5f, On.X - L - 10.f, D.bCounts ? P.bPad ? "{=Gamepad_FaceButton_Bottom}  Count faster" : "{=Enter}  Count faster" : P.bPad ? "{=Gamepad_DPad_Up} {=Gamepad_DPad_Down}  Look through it" : "{=Up} {=Down}  Look through it", K); }
	}
	static constexpr Colour Good = Rgb(0x23602f), Bad = Rgb(0xa3141f), Pen = Rgb(0x20170c); static constexpr float CardAll = 6.5f;
	int PopN = 0, CardIs = 2, Bonds[3] = {}; float PopFor = 0.f, Pocket = 0.f, Card = 0.f, Rest = 0.f, In = 0.f, HitFor = 0.f, HitAt = 0.f, Need = 0.f, Scroll = 0.f; std::vector<int> Ranks; std::vector<std::string> Lines; struct Line_ { Box B; int N = 0; bool bDoes = false; }; std::vector<Line_> Lines_; Box View, Press, On;
	void Pop(int N, bool) { PopN = PopFor > 0.f && (PopN < 0) == (N < 0) ? PopN + N : N; PopFor = 3.f; } void Later(std::string S) { Lines.push_back(std::move(S)); }
	float Grow(float From) const { const float K = std::clamp((In - From) / .6f, 0.f, 1.f); return K * K * (3.f - 2.f * K); } // the bars and numbers run up, in less than a second
	static Sheet::Style Text(float F, Colour C = Pen) { Sheet::Style S; S.Size = F; S.C = S.Bold = C; S.Line = 1.25f; return S; } static Sheet::Style Small(float F) { Sheet::Style S = Text(F, Fade(Pen, .86f)); S.Line = 1.2f; return S; }
	static std::string Small_(const char* T) { std::string S = T; if (S.rfind("The ", 0) == 0 || S.rfind("A ", 0) == 0 || S.rfind("Any ", 0) == 0 || S.rfind("Begin ", 0) == 0) S[0] = char(S[0] - 'A' + 'a'); return S; }

	static void Calling(Sheet& P, float T, int Rank, bool bMove) { // a visiting card with his new name on it, put down from above
		const float A = std::min({1.f, T / .25f, (CardAll - T) / .5f}), In_ = bMove ? 1.f - std::pow(1.f - std::min(1.f, T / .45f), 3.f) : 1.f, K = std::min(P.T, 1.3f), F = 40.f * K, Wide = std::max(460.f * K, P.Width(EFont::Head, F, nr::RankNames[Rank - 1]) + 70.f); Sheet::Style Q = P.Plain(18.f * K, Pen, 1.28f); const std::string Opens = std::string("Opens: ") + Small_(nr::RankOpens[Rank - 1]); const float TH = P.Tall(Wide - 60.f, Opens, Q), High = F * 1.3f + 18.f * K * 1.5f + TH + 52.f, X = (P.W - Wide) * .5f, Y = P.H * .13f - (1.f - In_) * 46.f;
		P.TurnTo(-.020f + (1.f - In_) * .05f, 1.f, P.W * .5f, Y + High * .5f); P.Glow(X, Y + 10.f, Wide, High, 24.f, Fade(Black, .65f * A)); P.RectDown(X, Y, Wide, High, Fade(Rgb(0xf3e9d0), A), Fade(Rgb(0xe0d2ad), A)); P.Frame(X + 8.f, Y + 8.f, Wide - 16.f, High - 16.f, 1.8f, Fade(Rgb(0xa9822f), A)); P.Frame(X + 12.f, Y + 12.f, Wide - 24.f, High - 24.f, .8f, Fade(Rgb(0xa9822f), A));
		P.Word(EFont::Body, 18.f * K, P.W * .5f, Y + 24.f + 18.f * K * .8f, Fade(Pen, .8f * A), "In Port Sorrow they call you", EAt::Middle); P.Word(EFont::Head, F, P.W * .5f, Y + 24.f + 18.f * K * 1.2f + F, Fade(Bad, A), nr::RankNames[Rank - 1], EAt::Middle); Q.C = Q.Bold = Fade(Pen, A); P.Say(X + 30.f, Y + 24.f + 18.f * K * 1.5f + F * 1.3f, Wide - 60.f, Opens, Q, EAt::Middle); P.TurnBack();
	}
	void Slate(Sheet& P, const nrg::DeskShow& D) const { // in the lane: what this gun does, in chalk
		const float K = std::min(P.T, 1.3f), Wide = 330.f * K, F = 18.f * K, LH = F * 1.45f, X = P.W - P.Side - Wide, Y = 22.f; const nrg::Offer* const O = D.Offers.empty() ? nullptr : &D.Offers[size_t(std::clamp(D.Row, 0, int(D.Offers.size()) - 1))]; const float High = 24.f + F * 1.7f + LH * float(O ? O->N : 1) + (HitFor > 0.f ? LH : 0.f) + 12.f; const Colour Chalk = Rgb(0xe9ecdf), Weak = Rgb(0xb4bcae);
		P.Glow(X, Y + 5.f, Wide, High, 14.f, Rgb(0, .5f)); P.Rect(X, Y, Wide, High, Rgb(0x6b4a2a)); P.Frame(X, Y, Wide, High, 1.5f, Rgb(0x3a2614)); P.RectDown(X + 9.f, Y + 9.f, Wide - 18.f, High - 18.f, Rgb(0x26302d), Rgb(0x1c2422)); float B = Y + 18.f + F * 1.05f; P.Word(EFont::Strong, F * 1.12f, X + 22.f, B, Chalk, O && !O->Name.empty() ? O->Name : "The lane"); B += F * .5f; P.Line({{X + 20.f, B}, {X + Wide * .4f, B + 1.5f}, {X + Wide - 22.f, B - 1.f}}, 1.6f, Fade(Chalk, .6f)); B += LH * .9f;
		if (!O) { P.Word(EFont::Body, F, X + 22.f, B, Weak, "Shoot at the three men"); B += LH; } else for (int I = 0; I < O->N; ++I) { const auto& Q = O->Pairs[I]; char T[2][20]; const int N = std::fabs(Q.New) < 10.f && std::fabs(Q.New - std::round(Q.New)) > .02f ? 1 : 0; std::snprintf(T[0], 20, "%.*f", N, double(Q.Old)); std::snprintf(T[1], 20, "%.*f", N, double(Q.New)); P.Word(EFont::Body, F, X + 22.f, B, Weak, Q.Word); const float W = P.Word(EFont::Strong, F * 1.06f, X + Wide - 22.f, B, Chalk, T[1], EAt::Right); if (std::string(T[0]) != T[1] && Q.Old != 0.f) P.Word(EFont::Body, F, X + Wide - 34.f - W, B, Fade(Weak, .8f), std::string("before ") + T[0], EAt::Right); B += LH; }
		if (HitFor > 0.f) P.Word(EFont::Strong, F, X + 22.f, B, Fade(Rgb(0xffd98a), std::min(1.f, HitFor)), HitAt < .05f ? "Right in the middle" : std::to_string(int(std::lround(HitAt * 100.f))) + " cm beside the middle");
	}
};

} // namespace nrs
