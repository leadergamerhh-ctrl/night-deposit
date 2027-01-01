// The screen, the part without Unreal in it: the first shot with the nickel, what he feels as numbers for the picture, and everything flat in the right order.
// A copy of Web/src/title.js and of the moods in Web/src/job.js. NRScreen.cpp gives it the keys and paints its list; NRScreenCheck.cpp paints the same list into files.
#pragma once
#include "Game/NRScreenFilm.h"
#include "Game/NRScreenHud.h"
#include "Game/NRScreenMenu.h"
#include "Game/NRScreenMoney.h"
#include "Game/NRScreenShop.h"
#include "Game/NRScreenBoard.h"

namespace nrs {

/** Numbers for the material M_Opening, under the same names. Text: Art/unreal/screen/opening.hlsl. */
struct Film { float Time = 0.f, On = 0.f, Hit = -1.f, Zoom = .8f, Calm = 0.f; float At[4] = {0.f, 0.f, 0.f, 0.f}, Spin[3] = {0.f, 0.f, 0.f}; bool bOn = false; }; // At: where the nickel is, the last one 1 while it is seen

class Opening {
public:
	static constexpr float Land = nrg::Rig::CoinLands, End = nrg::Rig::CoinEnds, Low = -.54f; Film Now; bool bFilm = true; // bFilm: the material is there. Without it the sign is written with letters
	void Draw(Sheet& P, float T, float Dt, bool bCalm) {
		if (T < Was) { Drops.clear(); bLanded = false; Now = Film(); } Was = T; Now.bOn = T < End; const float Z0 = std::min(1.f, T / (Land + 2.2f)), K = std::clamp((T - .5f) / (Land - .5f), 0.f, 1.f), Fall = std::pow(K < .12f ? K * 1.1f : .132f + (K - .12f) * .986f, 1.35f); Now.Time = T; Now.Calm = bCalm ? 1.f : 0.f; Now.Zoom = bCalm ? 1.f : .80f + .20f * Z0 * Z0 * (3.f - 2.f * Z0); Now.On = std::clamp((T - Land - .55f) * .95f, 0.f, 1.f); Now.Hit = T >= Land ? T - Land : -1.f; Now.At[0] = std::sin(K * 3.f) * .06f; Now.At[1] = 1.5f + (Low - 1.5f) * Fall; Now.At[2] = .55f - K * .55f; Now.At[3] = T < Land ? 1.f : 0.f; Now.Spin[0] = T * 5.3f; Now.Spin[1] = T * 1.7f; Now.Spin[2] = T * .8f;
		if (Now.bOn) { P.Rect(0.f, 0.f, P.W, P.H, Rgb(0x040506)); if (bFilm) P.Image(EImage::Opening, 0.f, 0.f, P.W, P.H); else if (Now.On > 0.f) Words(P, Now.On); Splash(P, T, Dt); if (T > End - .35f) P.Rect(0.f, 0.f, P.W, P.H, Fade(Black, (T - End + .35f) / .35f)); }
		else { const float W = nrg::Rig::WalkEnds, I = nrg::Rig::InsideEnds, Q = T < W ? 1.f - (T - End) / (W - End) * 7.f : (T - W) / (I - W) > .93f ? ((T - W) / (I - W) - .93f) / .07f : 1.f - (T - W) / (I - W) * 8.f; if (Q > 0.f) P.Rect(0.f, 0.f, P.W, P.H, Fade(Black, std::min(1.f, Q))); const float C = std::clamp((T - End - .4f) / .9f, 0.f, 1.f) * std::clamp((W - T) / .5f, 0.f, 1.f); if (C > 0.f) P.Word(EFont::Head, std::clamp(P.W * .034f, 26.f, 46.f) * std::min(P.T, 1.3f), P.W * .07f, P.H * .87f, Fade(Warm, C), "Port Sorrow, 1952", EAt::Left, .9f); }
		const float A = std::clamp(T / .5f, 0.f, 1.f) * std::clamp((5.2f - T) / .6f, 0.f, 1.f); if (A > 0.f) P.Word(EFont::Body, P.Em(), P.W - 28.f, P.H - 22.f, Fade(Cream, A * .75f), "Any key skips", EAt::Right, .8f);
	}
private:
	struct Drop { float X, Y, Z, VX, VY, VZ, Size; }; std::vector<Drop> Drops; bool bLanded = false; float Was = 1e9f; uint32_t Dice = 77777u;
	float Roll() { Dice ^= Dice << 13; Dice ^= Dice >> 17; Dice ^= Dice << 5; return float(Dice % 10000u) / 10000.f; }
	static void Words(Sheet& P, float On) { const float F = P.W * .11f; for (int R = 0; R < 2; ++R) for (int I = 0; I < 10; ++I) { const float A = float(I) * .6283f, N = 4.f + float(R) * 8.f; P.Word(EFont::Head, F, P.W * .5f + N * std::cos(A), P.H * .34f + N * std::sin(A), Rgb(0xff2f24, On * .09f), "NIGHT DEPOSIT", EAt::Middle); } P.Word(EFont::Head, F, P.W * .5f, P.H * .34f, Rgb(0xffb0a0, On), "NIGHT DEPOSIT", EAt::Middle); }
	void Splash(Sheet& P, float T, float Dt) { // water that jumps where the nickel went in
		if (T >= Land && !bLanded) { bLanded = true; if (T < Land + .5f) for (int I = 0; I < 60; ++I) { const float A = Roll() * 6.28f, R = .15f + Roll() * .55f, H = Roll(); Drops.push_back({0.f, Low, 0.f, std::cos(A) * R, 1.1f + H * H * 2.6f, std::sin(A) * R * .6f, .4f + Roll()}); } } const float U = P.H / .61146f;
		for (Drop& D : Drops) { D.VY -= 6.5f * Dt; D.X += D.VX * Dt; D.Y += D.VY * Dt; D.Z += D.VZ * Dt; if (D.Y < Low - .1f) continue; const float S = U / (3.f - D.Z), X = P.W * .5f + D.X * S, Y = P.H * .5f - D.Y * S, R = .0062f * D.Size * S; P.Oval(X, Y, R, R * (1.f + std::fabs(D.VY) * 1.1f), Rgb(0xa9b4c6, .8f)); P.Disc(X - R * .3f, Y - R * .3f, R * .35f, Rgb(0xffffff, .8f)); }
	}
};

/** What he feels, for the material M_Mood, under the same names. All 0: the picture as it is. Text: Art/unreal/screen/moods.hlsl. */
struct Moods {
	float Hurt = 0.f, Noir = 0.f, Focus = 0.f, Mask = 0.f, Wet = 0.f, Rush = 0.f; bool Any() const { return Hurt > .004f || Noir > 0.f || Focus > .01f || Mask > 0.f || Wet > .01f || Rush > .01f; }
	void Clear() { *this = Moods(); }
	void Feel(const Moment& M) {
		const nrg::State& S = M.S; const float Dt = M.Dt; const auto To = [Dt](float& V, float Aim, float Rate) { V += (Aim - V) * (1.f - std::exp(-Rate * Dt)); }; const EScreen Q = M.Game.Screen; Noir = M.Opt.bNoir && Q != EScreen::Board && Q != EScreen::News ? 1.f : 0.f; if (Q != EScreen::Job && Q != EScreen::Roam) { Hurt = Focus = Mask = Wet = Rush = 0.f; HurtK = 0.f; MaskT = 9.f; return; }
		for (const nrg::Event& E : M.Events) { if (E.Is(EJobCue::HitMe)) HurtK = std::min(1.f, HurtK + E.Value / 45.f); if (E.Is(EJobCue::MaskOn)) MaskT = 0.f; } if (M.bStill) return; const float Move = M.Opt.bMotion ? 0.f : 1.f; HurtK = std::max(0.f, HurtK - Dt * 1.8f); To(Hurt, S.Stage > 3.f ? 0.f : std::clamp(std::clamp((45.f - S.Health) / 45.f, 0.f, 1.f) * .75f + HurtK * .8f + (S.Down > 0.f ? .6f : 0.f), 0.f, 1.f), 9.f);
		To(Focus, S.Dial > 0.f ? 1.f : S.Tear > .1f ? S.Tear * 1.5f : S.Masked > 0.f && !M.View.bScoped ? M.View.Ads * .55f : 0.f, 8.f); MaskT += Dt; Mask = MaskT < 1.1f ? MaskT / 1.1f : 0.f; To(Wet, S.Driving() || S.InCar > 0.f || S.Inside() || S.Garage() || S.Rain <= 0.f || S.Gray > 0.f ? 0.f : .5f * Move, 1.5f); To(Rush, S.Driving() ? std::clamp((std::fabs(S.Drive.Speed) - 11.f) / 22.f, 0.f, .8f) * Move : 0.f, 4.f);
	}
private:
	float HurtK = 0.f, MaskT = 9.f;
};

/** All of it: called once in every picture, after the rules. */
class Whole {
public:
	Sheet P; nrs::Hud Hud; Menus Menu; nrs::Opening Open; Moods Mood; ShopPage Shop; PinBoard Pins; BoardShow Board; Counter Desk; DeskHand Hand; Ledger Book; // Book: money, name and goals. Desk: the open page, as the rules fill it. Hand: the mark on it
	void NewJob(const Moment& M) { Hud.NewJob(M); Book.NewJob(); Mood.Clear(); World = M.World.World(); }
	void Frame(nrg::Flow& G, const Moment& M, Hands H, int DotsX, int DotsY, float Dt, float Pictures) { // H: the mouse in dots; Dt: time of the picture, also while the game is paused
		if (M.World.World() != World) NewJob(M); P.Begin(DotsX, DotsY, G.Opt, G.Keys.bPad); H.X /= P.K; H.Y /= P.K; Mood.Feel(M); const bool bPlay = G.Screen == EScreen::Job || G.Screen == EScreen::Roam; if (bPlay) Hud.Hear(M); Book.Hear(M, Hud); Hand.Mouse = [this](const Hands& Q, int Row) { return Book.HearPage(Q, Row); }; if (G.Screen != EScreen::Opening) Open.Now.bOn = false;
		Menu.Step(G, H, Dt); Hand.Step(G, Shop, Desk, H, Menu.Clicks); if (G.World.World() != World) { P.Rect(0.f, 0.f, P.W, P.H, Black); return; } // the menu began another night: the other parts hear of it in the next picture
		if (G.Screen == EScreen::Opening) { Open.Draw(P, G.Time, M.Dt, G.Opt.bMotion); Hud.DrawSpeech(P, M); return; } if (G.Fade > 0.f && G.Screen != EScreen::Board && G.Screen != EScreen::News) P.Rect(0.f, 0.f, P.W, P.H, Fade(Black, std::min(1.f, G.Fade))); if (G.Playing()) { const bool bFilm = Cinema::On(G); if (bFilm) { Cinema::Draw(P, M); P.Veil = 1.f - std::min(1.f, G.Scene.Blend * 1.6f); } if (!Hud.bBare && !Desk.bOn && !Board.bOn && G.Desk.Kind != nrg::EDesk::After) { Hud.Draw(P, M, Pictures); if (!bFilm) Book.Draw(P, M, Hud); } P.Veil = 1.f; if (!bFilm) Shop.Draw(P, Desk, Dt, G.Opt.bMotion); } Menu.Draw(P, G, H, Dt); Book.Page(P, M, Hand.Row); Board.bOn &= G.Playing() && !G.Menu(); if (Board.bOn && H.bMoved) { const int K = Pins.Under(H); if (K >= 0) Board.Pick = K; } Pins.Page(P, Board, Dt, G.Opt.bMotion); if (G.Screen == EScreen::Title) Hud.DrawSpeech(P, M);
	}
private:
	int World = -1;
};

} // namespace nrs
