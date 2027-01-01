// The band. No Unreal in it. The same player as class Band in Web/src/audio.js: it writes bar after bar for the state of the night and hands the notes to a small mixer, which plays the single notes of AudioSource/unreal/band/band.bin.
// Changes fall on the bar line and are led in by a fill; heat makes it louder and busier. With the same dice it writes exactly the same notes as the browser (NRSoundCheck.cpp proves it).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
#include "Game/NRSoundData.h"

namespace nra
{
enum class EMusic : int { None = -1, Title, Calm, Tense, Warning, Assault, Pause, Chase, Paid, Lost, Count };
enum class ESting : int { Mask, Loud, Bag, Down, Up, Page, Drill, Rise, Name };

struct Dice { // the dice of the browser
	uint32_t Seed = 1952u;
	double Roll() { Seed += 0x6D2B79F5u; uint32_t T = (Seed ^ (Seed >> 15)) * (1u | Seed); T = (T + (T ^ (T >> 7)) * (61u | T)) ^ T; return double(T ^ (T >> 14)) / 4294967296.0; }
};
struct Tone { // one note for the mixer. Times in seconds of its clock
	int Player = 0, Note = 0; double Rate = 1.0, At = 0.0, End = 0.0, Stop = 0.0, FallFrom = -1.0, FallTo = 0.0; double Gain = 1.0, Fade = 0.02, Low = 0.0; bool bGrow = false; // FallFrom: from here on the pitch sinks until FallTo. Low: a filter, 0 none
};

class Band {
public:
	EMusic State = EMusic::None, Want = EMusic::None; double Heat = 0.0, Wave = 1.0; int Bar = 0; double Start = 0.0; // Start: when the running bar began
	std::function<double()> Now = [] { return 0.0; }; std::function<void(const Tone&)> Play = [](const Tone&) {}; Dice Luck; int Changes = 0;
	static constexpr double Beat = 60.0 / 168.0;

	void Ask(EMusic To, double Heat_ = -1.0, double Wave_ = 0.0, bool bUrgent_ = false) {
		if (To == EMusic::None) return; if (Heat_ >= 0.0) Heat = Clamp(Heat_); if (Wave_ > 0.0) Wave = Wave_; if (To == (Want != EMusic::None ? Want : State)) return; if (To == State) { Want = EMusic::None; return; } Want = To; bUrgent = bUrgent_; bFilled = false;
	}
	// Keeps the page written up to Until. The change itself falls on a bar line; what is left of the running bar becomes a fill.
	void Go(double Until) {
		if (State == EMusic::None) { if (Want == EMusic::None) return; State = Want; Want = EMusic::None; Bar = 0; Start = Now() + 0.08; Page_(false); }
		for (;;) {
			if (Want != EMusic::None && !bFilled) { const double From = std::ceil((std::max(Now() + 0.03, Start) - Start) / Beat - 0.05); bFilled = true;
				if (From <= 2.05 || bUrgent) { std::vector<Mark> Rest; for (size_t K = Next; K < Page.size(); ++K) if (Page[K].B < From - 0.1) Rest.push_back(Page[K]); Fill(Want); for (const Mark& M : Page) if (M.B >= From - 0.1) Rest.push_back(M); Page = Rest; Sort(); bSwap = true; } }
			while (Next < Page.size() && Start + Page[Next].B * Beat < Until) { const Mark M = Page[Next++]; Note(M.Who, M.M, Start + M.B * Beat, M.D * Beat, M.V, M.How); }
			if (Next < Page.size() || Start + 4.0 * Beat >= Until) return;
			Start += 4.0 * Beat; if (Start < Now() - 1.0) Start = Now() + 0.05; ++Bar;
			if (Want != EMusic::None && bSwap) { State = Want; Want = EMusic::None; bSwap = false; Bar = 0; ++Changes; Page_(true); } else if (Want != EMusic::None) { Fill(Want); Sort(); bSwap = true; } else Page_(false);
		}
	}
	// A short answer to something the player did, on the next half beat and in the chord that is sounding.
	void Answer(ESting What) {
		if (State == EMusic::None) return; using P = EPlayer; const double When = Now() + 0.03, T = Start + std::ceil((When - Start) / Beat * 2.0) / 2.0 * Beat; const auto N = [&](P Who, double M, double At, double D, double V, bool bFall = false) { Note(Who, M, T + At * Beat, D * Beat, V, Open | (bFall ? Fall : 0)); };
		switch (What) {
		case ESting::Mask: { N(P::Keys, 38, 0, 7, 0.8); N(P::Keys, 38, 0, 7, 0.6); int I = 0; for (const int M : {62, 65, 69, 73, 76}) N(P::Vibe, M, I++ * 0.33, 6, 0.5); N(P::Bari, 38, 0, 4, 0.7); break; }
		case ESting::Loud: { for (int I = 0; I < 6; ++I) N(I < 3 ? P::Tbn : P::Tpt, Chords[Ax].Wide[I], 0, 2.4, 1, true); N(P::Crash, 0, 0, 7, 1); N(P::Floor, 0, 0, 1, 1); N(P::Kick, 0, 0, 1, 1); break; }
		case ESting::Bag: { int I = 0; for (const int M : {69, 74, 77}) N(P::Vibe, M, I++ * 0.33, 3, 0.75); break; }
		case ESting::Down: { int I = 0; for (const int M : {57, 56, 55}) { N(P::Tbn, M, I * 0.67, I > 1 ? 3 : 0.6, 0.85, I > 1); ++I; } N(P::Floor, 0, 0, 1, 0.9); break; }
		case ESting::Up: { int I = 0; for (const int M : {62, 65, 69, 74}) { N(I > 2 ? P::Tpt : P::TbnS, M, I * 0.33, I > 2 ? 1.6 : 0.3, 0.7); ++I; } break; }
		case ESting::Rise: { int I = 0; for (const int M : {50, 57, 62, 65, 69, 74}) { N(I > 2 ? P::Tpt : P::Tbn, M, I * 0.33, 4.6 - I * 0.33, 0.55 + I * 0.08); ++I; } N(P::Floor, 0, 0, 1, 0.6); N(P::Crash, 0, 2, 6, 0.75); N(P::Bari, 38, 2, 3, 0.9); break; } // all lie, and one gets up: voice over voice, then the cymbal
		case ESting::Name: { const struct { double B; double D; int M[3]; } Calls[] = {{0, .28, {57, 62, 65}}, {.67, .28, {57, 62, 65}}, {1, .9, {60, 64, 69}}, {2, 4.5, {62, 66, 74}}}; /* the city says his new name: twice short, once higher, and then the one bright chord of the whole night */
			for (const auto& C : Calls) for (int K = 0; K < 3; ++K) N(C.D > .5 ? P::Tpt : P::TptS, C.M[K], C.B, C.D, .62 + .1 * C.B); for (const int M : {50, 57, 62, 66}) N(P::Tbn, M, 2, 4.5, .6); N(P::Bari, 38, 2, 4, .8); N(P::Floor, 0, 0, 1, .7); N(P::Floor, 0, 1, 1, .6); N(P::Crash, 0, 2, 7, .7); int I = 0; for (const int M : {74, 78, 81, 86}) N(P::Vibe, M, 2.5 + I++ * .33, 5, .5); break; }
		case ESting::Page: { int I = 0; for (const int M : {64, 67, 71, 74, 78}) N(P::Vibe, M, I++ * 0.5, 6, 0.55); N(P::Mute, 73, 1, 4, 0.8); break; }
		case ESting::Drill: { for (int I = 0; I < 6; ++I) N(I < 3 ? P::TbnS : P::TptS, Chords[Dm].Wide[I], 0, 0.3, 0.9); for (int I = 0; I < 6; ++I) N(I < 3 ? P::Tbn : P::Tpt, Chords[Dm].Wide[I], 0.64, 1.6, 0.9); N(P::Crash, 0, 0.64, 5, 0.7); break; }
		}
	}

private:
	enum EHow : int { Plain = 0, Open = 1, Fall = 2, Grow = 4 };
	enum EChord : int { Dm, Bb, Gm, Eh, A7, DC, Bh, Ax, C7, Fj, Bj, D9, D7, E7, As };
	struct Mark { double B; EPlayer Who; double M, D, V; int How; };
	struct Chord { int Close[4], Wide[6], Root; int Steps[6]; };
	static constexpr Chord Chords[] = {
		{{53, 59, 64, 69}, {53, 57, 62, 64, 71, 76}, 38, {0, 0, 3, 5, 6, 7}}, {{56, 62, 64, 67}, {50, 56, 62, 64, 72, 76}, 34, {0, 0, 3, 5, 6, 7}}, {{58, 62, 65, 69}, {50, 58, 62, 65, 69, 74}, 31, {0, 0, 3, 5, 6, 7}}, {{55, 58, 62, 64}, {52, 58, 62, 67, 70, 74}, 28, {0, 0, 3, 5, 6, 3}}, {{55, 61, 64, 70}, {55, 61, 64, 67, 70, 73}, 33, {0, 0, 3, 5, 6, 7}},
		{{53, 60, 64, 69}, {53, 57, 60, 64, 69, 72}, 38, {0, 0, 3, 5, 6, 7}}, {{57, 59, 62, 65}, {53, 59, 62, 65, 69, 74}, 35, {0, 0, 3, 5, 6, 3}}, {{55, 61, 65, 70}, {55, 61, 65, 70, 72, 77}, 33, {0, 0, 3, 5, 6, 7}}, {{58, 62, 64, 69}, {52, 58, 62, 64, 69, 74}, 36, {0, 0, 3, 5, 6, 7}}, {{57, 60, 64, 67}, {53, 57, 60, 64, 67, 72}, 29, {0, 0, 4, 7, 9, 7}},
		{{57, 60, 62, 65}, {50, 57, 60, 65, 69, 74}, 34, {0, 0, 4, 7, 9, 7}}, {{53, 57, 60, 64}, {53, 57, 60, 64, 69, 76}, 38, {0, 0, 3, 5, 6, 7}}, {{54, 60, 63, 69}, {54, 60, 63, 66, 69, 75}, 38, {0, 0, 3, 5, 6, 7}}, {{56, 59, 62, 65}, {56, 62, 65, 68, 71, 77}, 28, {0, 0, 3, 5, 6, 7}}, {{55, 57, 62, 64}, {55, 57, 62, 67, 69, 74}, 33, {0, 0, 3, 5, 6, 7}}};
	static constexpr EChord FormA[] = {Dm, Dm, Bb, Bb, Gm, Gm, Eh, A7, Dm, DC, Bh, Bb, Eh, Ax, Dm, Ax}, FormB[] = {Gm, C7, Fj, Bj, Eh, A7, D9, D9, Gm, C7, Fj, D7, E7, E7, As, A7};
	static constexpr int WalkA[] = {38, 41, 45, 48, 47, 45, 41, 35, 34, 38, 41, 44, 46, 41, 38, 44, 43, 41, 38, 34, 31, 34, 38, 41, 40, 43, 46, 50, 45, 43, 40, 37, 38, 40, 41, 45, 48, 45, 41, 36, 35, 38, 41, 45, 46, 44, 38, 41, 40, 43, 46, 44, 45, 41, 43, 37, 38, 45, 41, 38, 33, 34, 37, 40};
	static constexpr int WalkA2[] = {50, 48, 45, 41, 38, 40, 41, 45, 46, 44, 41, 38, 34, 36, 38, 42, 43, 46, 50, 46, 43, 38, 34, 41, 40, 46, 43, 40, 33, 37, 40, 43, 38, 36, 33, 36, 36, 41, 45, 46, 47, 45, 41, 38, 34, 38, 44, 41, 40, 34, 38, 40, 45, 49, 46, 43, 41, 38, 33, 38, 45, 43, 40, 37};
	static constexpr int WalkB[] = {43, 46, 50, 46, 48, 46, 43, 40, 41, 45, 48, 47, 46, 45, 43, 41, 40, 43, 46, 44, 45, 43, 40, 37, 38, 41, 45, 41, 38, 40, 41, 42, 43, 41, 38, 37, 36, 40, 43, 46, 41, 45, 48, 49, 50, 48, 42, 39, 40, 44, 47, 50, 52, 50, 47, 46, 45, 43, 38, 40, 45, 43, 40, 37};
	struct Sung { int Slow; double B, L; int M; }; // slow bar, beat, length, note
	static const std::vector<Sung>& Song(bool bB) {
		static const std::vector<Sung> A = {{0, 0.5, 0.5, 62}, {0, 1, 0.5, 65}, {0, 1.5, 0.5, 69}, {0, 2, 1.5, 73}, {0, 3.5, 0.5, 69}, {1, 0, 1.5, 72}, {1, 1.5, 0.5, 70}, {1, 2, 1.9, 64}, {2, 0.5, 0.5, 67}, {2, 1, 0.5, 70}, {2, 1.5, 0.5, 74}, {2, 2, 1, 77}, {2, 3, 0.5, 76}, {2, 3.5, 0.5, 74}, {3, 0, 1, 74}, {3, 1, 1, 70}, {3, 2, 1, 73}, {3, 3, 0.5, 70}, {3, 3.5, 0.5, 67}, {4, 0, 2.4, 69}, {4, 3, 0.5, 74}, {4, 3.5, 0.5, 76}, {5, 0, 1.5, 77}, {5, 1.5, 0.5, 74}, {5, 2, 1, 76}, {5, 3, 1, 72}, {6, 0, 1, 70}, {6, 1, 1, 67}, {6, 2, 0.67, 65}, {6, 2.67, 0.67, 64}, {6, 3.33, 0.6, 61}, {7, 0, 3, 62}};
		static const std::vector<Sung> B = {{0, 0.5, 0.5, 69}, {0, 1, 0.5, 70}, {0, 1.5, 0.5, 74}, {0, 2, 1.5, 76}, {0, 3.5, 0.5, 74}, {1, 0, 2.4, 72}, {1, 3, 0.5, 69}, {1, 3.5, 0.5, 72}, {2, 0, 1.5, 70}, {2, 1.5, 0.5, 69}, {2, 2, 1, 67}, {2, 3, 1, 64}, {3, 0, 3, 65}, {4, 0.5, 0.5, 67}, {4, 1, 0.5, 70}, {4, 1.5, 0.5, 74}, {4, 2, 1.5, 79}, {4, 3.5, 0.5, 77}, {5, 0, 1.5, 76}, {5, 1.5, 0.5, 72}, {5, 2, 1, 75}, {5, 3, 0.5, 74}, {5, 3.5, 0.5, 72}, {6, 0, 1, 71}, {6, 1, 1, 74}, {6, 2, 1.4, 77}, {6, 3.5, 0.5, 76}, {7, 0, 2, 74}, {7, 2, 1, 73}, {7, 3, 0.9, 70}};
		return bB ? B : A;
	}
	struct Lick { double B, D; int M; }; struct Punch { double B, D, V; }; // what the saxophones answer with, and where the brass hits
	static const std::vector<Lick>& Riff(int I) {
		static const std::vector<Lick> R[16] = {{{0, 0.5, 62}, {0.5, 0.5, 65}, {1, 0.5, 67}, {1.5, 0.5, 68}, {2, 0.9, 69}, {3, 0.5, 65}, {3.5, 0.4, 62}}, {{0.5, 0.9, 72}, {1.5, 0.5, 69}, {2, 0.5, 67}, {2.5, 0.5, 65}, {3, 0.8, 62}}, {{0, 0.5, 62}, {0.5, 0.5, 65}, {1, 0.5, 68}, {1.5, 0.5, 70}, {2, 0.9, 72}, {3, 0.5, 68}, {3.5, 0.4, 64}}, {},
			{{0, 0.5, 67}, {0.5, 0.5, 70}, {1, 0.5, 72}, {1.5, 0.5, 73}, {2, 0.9, 74}, {3, 0.5, 70}, {3.5, 0.4, 67}}, {{0.5, 0.9, 77}, {1.5, 0.5, 74}, {2, 0.5, 72}, {2.5, 0.5, 70}, {3, 0.8, 67}}, {{0, 0.8, 70}, {1, 0.5, 67}, {1.5, 0.5, 64}, {2, 0.8, 62}, {3, 0.8, 58}}, {{0, 0.5, 61}, {0.5, 0.5, 64}, {1, 0.5, 67}, {1.5, 0.5, 70}, {2, 1.6, 73}},
			{{0, 0.5, 62}, {0.5, 0.5, 65}, {1, 0.5, 67}, {1.5, 0.5, 68}, {2, 0.9, 69}, {3, 0.5, 72}, {3.5, 0.4, 74}}, {{0.5, 0.9, 72}, {1.5, 0.5, 69}, {2, 0.5, 67}, {2.5, 0.5, 65}, {3, 0.8, 60}}, {{0, 0.5, 59}, {0.5, 0.5, 62}, {1, 0.5, 65}, {1.5, 0.5, 69}, {2, 0.9, 71}, {3, 0.8, 69}}, {{0, 0.5, 58}, {0.5, 0.5, 62}, {1, 0.5, 64}, {1.5, 0.5, 68}, {2, 0.9, 72}, {3, 0.8, 70}},
			{{0, 0.5, 64}, {0.5, 0.5, 67}, {1, 0.5, 70}, {1.5, 0.5, 74}, {2, 1.7, 76}}, {{0, 0.8, 73}, {1, 0.5, 70}, {1.5, 0.5, 67}, {2, 0.5, 65}, {2.5, 0.5, 64}, {3, 0.8, 61}}, {{0, 0.4, 62}, {1.5, 0.4, 62}}, {{2, 0.33, 69}, {2.33, 0.33, 70}, {2.67, 0.33, 73}, {3, 0.8, 76}}};
		return R[I];
	}
	static const std::vector<Punch>& Hits(int I) {
		static const std::vector<Punch> H[16] = {{}, {{2.5, 0.3, 0.8}, {3.5, 0.5, 1}}, {}, {{0.5, 0.3, 0.7}, {1.5, 0.3, 0.8}, {3, 0.3, 0.8}, {3.5, 0.5, 1}}, {}, {{2.5, 0.3, 0.8}, {3.5, 0.5, 1}}, {{0, 0.3, 0.8}, {1.5, 0.3, 0.8}, {3, 0.3, 0.8}}, {{0, 0.3, 0.8}, {1.5, 0.3, 0.9}, {2.5, 1.5, 1}}, {{0, 0.5, 1}}, {{2.5, 0.3, 0.8}, {3.5, 0.5, 1}}, {{1, 0.3, 0.7}, {2.5, 0.3, 0.8}}, {{1, 0.3, 0.8}, {2.5, 0.3, 0.8}, {3.5, 0.5, 1}}, {{0, 1.9, 0.9}}, {{0, 0.3, 0.8}, {1, 0.3, 0.85}, {2, 0.3, 0.9}, {3, 0.3, 1}}, {{0, 0.5, 1}, {1.5, 0.5, 1}}, {{0.5, 0.3, 0.8}, {1.5, 0.3, 0.9}, {2.5, 0.3, 1}, {3.5, 0.9, 1}}};
		return H[I];
	}
	static constexpr double Force[] = {1, 0.9, 0.95, 1.1, 1.25, 0.95, 1.2, 1, 0.9}; // how hard they play, by state

	std::vector<Mark> Page; size_t Next = 0; bool bUrgent = false, bFilled = false, bSwap = false; int LastTake[int(EPlayer::Count)] = {}; bool bTaken[int(EPlayer::Count)] = {};
	static double Clamp(double V, double A = 0.0, double B = 1.0) { return V < A ? A : V > B ? B : V; }
	static bool Loud(EMusic S) { return S == EMusic::Warning || S == EMusic::Assault || S == EMusic::Chase; }
	double Roll() { return Luck.Roll(); }
	double Bell() { double A = 0.0; for (int I = 0; I < 4; ++I) A += Roll(); return A - 2.0; } // close to a bell curve, -2..2
	void Sort() { std::stable_sort(Page.begin(), Page.end(), [](const Mark& A, const Mark& B) { return A.B < B.B; }); Next = 0; }
	void Put(double B, EPlayer Who, double M, double D, double V, int How = Plain) { Page.push_back({B, Who, M, D, V, How}); }

	void Note(EPlayer Who, double M, double T, double Dur, double V, int How) { // M is the pitch for tuned instruments; Dur in seconds
		if (V < 0.01) return; const int W = int(Who); const PlayerRow& I = Players[W]; Tone O; O.Player = W;
		if (I.Takes) { int N = int(Roll() * I.Takes); if (bTaken[W] && N == LastTake[W]) N = (N + 1) % I.Takes; LastTake[W] = N; bTaken[W] = true; O.Note = I.First + N; O.Rate = 1.0 + Bell() * 0.006; }
		else { while (M < I.Lo - 2) M += 12.0; while (M > I.Hi + 2) M -= 12.0; const int N = int(std::floor((M - I.Lo) / I.Gap + 0.5)); O.Note = I.First + N; O.Rate = std::pow(2.0, (M - I.Lo - N * I.Gap) / 12.0) * (1.0 + Bell() * 0.0008); }
		O.At = std::max(Now() + 0.001, T + Exact(I.Lag) + Bell() * Exact(I.Loose)); O.End = O.At + std::min(Dur, Exact(I.Seconds) / O.Rate); O.Gain = V * Force[int(State)]; O.bGrow = (How & Grow) != 0; const double Rel = Exact(I.Release); O.Fade = Rel / (How & Fall ? 1.2 : 3.0); O.Stop = O.End + Rel * 2.2 + 0.02;
		if (How & Fall) { O.FallFrom = O.At + Dur * 0.35; O.FallTo = O.End + Rel; } if (V < 0.8 && !(How & Open) && (I.Gap || Who == EPlayer::Floor || Who == EPlayer::Snare)) O.Low = 900.0 + 9000.0 * V * V; Play(O);
	}
	static double Exact(float V) { return std::round(double(V) * 1e6) / 1e6; } // the table holds short numbers; the browser counts with long ones

	void Brass(double B, EChord Name, double D, double V, bool bFall = false) { const bool bWide = D > 1.0; for (int I = 0; I < 6; ++I) Put(B, I < 3 ? bWide ? EPlayer::Tbn : EPlayer::TbnS : bWide ? EPlayer::Tpt : EPlayer::TptS, Chords[Name].Wide[I], D, V * (I == 5 ? 1.0 : 0.86), Open | (bFall ? Fall : 0)); }
	void Comp(EPlayer Who, double B, EChord Name, double D, double V, double Spread = 0.0) { for (int I = 0; I < 4; ++I) Put(B + I * Spread, Who, Chords[Name].Close[I], D, V * (I == 3 ? 1.0 : 0.8)); }
	void Tune(bool bB, int N, EPlayer Who, double V, int Up = 0, double D = 1.0) {
		const int H = N & 1; const auto Sw = [](double B) { const double I = std::floor(B + 1e-6), F = B - I; return I + (std::fabs(F - 0.5) < 0.01 ? 0.62 : F); };
		for (const Sung& S : Song(bB)) if (S.Slow == (N % 16) >> 1 && S.B >= H * 2 && S.B < H * 2 + 2) Put((Sw(S.B) - H * 2) * 2, Who, S.M + Up, std::max(0.4, S.L * 2 * D - 0.12), V * (0.86 + 0.14 * std::min(1.0, S.L)));
	}

	void Fill(EMusic To) {
		using P = EPlayer; constexpr double T = 1.0 / 3.0; Page.clear(); Next = 0;
		if (Loud(To)) { const double K = To == EMusic::Warning ? 0.55 : 1.0; const struct { double B; P Who; double V; } Run[] = {{0, P::Snare, 0.8}, {T, P::Ghost, 1}, {2 * T, P::Snare, 0.7}, {1, P::High, 1}, {1 + T, P::High, 0.7}, {1 + 2 * T, P::Mid, 0.9}, {2, P::Mid, 1}, {2 + T, P::Mid, 0.75}, {2 + 2 * T, P::Floor, 0.95}, {3, P::Floor, 1}, {3 + T, P::Floor, 0.8}, {3 + 2 * T, P::Snare, 1}};
			for (const auto& R : Run) Put(R.B, R.Who, 0, 1, R.V * K); int I = 0; for (const int M : {45, 43, 40, 37}) Put(I++, P::Bass, M, 0.8, 0.95); if (To != EMusic::Warning) { Brass(2.66, Ax, 0.3, 0.8); Brass(3.66, Ax, 0.3, 1); } Put(0, P::Kick, 0, 1, 0.8); Put(2, P::Kick, 0, 1, 0.8); }
		else { Put(0, P::Crash, 0, 6, Loud(State) ? 0.6 : 0.12); Put(0, P::Kick, 0, 1, 0.6); Put(0, P::Bass, 45, 1.8, 0.8); Put(2, P::Bass, To == EMusic::Paid ? 48 : 37, 1.7, 0.7); Put(2, P::Tap, 0, 1, 0.7); Put(3.3, P::Tap, 0, 1, 0.5); if (Loud(State)) Brass(0, A7, 1.6, 0.55, true); }
	}

	// Writes one bar for the state that is playing.
	void Page_(bool bEntry) {
		using P = EPlayer; Page.clear(); Next = 0; const int N = Bar; const EMusic St = State; const double H = Heat, Sw = 0.64; const auto S8 = [&](int I) { return double(I >> 1) + (I & 1 ? Sw : 0.0); }; const int Sec = N >> 4, I = N % 16, Two = N % 2; const bool bLast = I % 8 == 7;
		const bool bB = St == EMusic::Paid ? Sec % 2 == 0 : Sec % 4 == 2; const EChord* Form = bB ? FormB : FormA; const EChord C = Form[I], Nx = Form[(I + 1) % 16]; const int* W = (bB ? WalkB : Sec % 2 ? WalkA2 : WalkA) + I * 4; const int* Kc = Chords[C].Close; const auto E = [&](double B, P Who, double M, double D, double V, int How = Plain) { Put(B, Who, M, D, V, How); };
		const auto Ride = [&](double V) { const double R[6][2] = {{0, 0.8}, {1, 1}, {1 + Sw, 0.55}, {2, 0.8}, {3, 1}, {3 + Sw, 0.55}}; for (const auto& X : R) E(X[0], P::Ride, 0, 3, V * X[1] * (0.88 + Roll() * 0.24)); };
		const auto Swung = [&](double B) { return std::fabs(std::fmod(B, 1.0) - 0.5) < 0.01 ? std::floor(B) + Sw : B; };

		if (St == EMusic::Title || St == EMusic::Calm) { // slow: two bars here are one bar of the ballad
			const bool bTitle = St == EMusic::Title, bThin = !bTitle && H < 0.12, bSing = bTitle ? Sec % 4 != 1 || bB : (!bThin && Sec % 2 == 1) || (bThin && Sec % 3 == 2); E(0, P::Bass, W[0] > 45 ? W[0] - 12 : W[0], Two || bThin ? 2.6 : 3.4, 0.82);
			if (!bThin || Two) { if (Roll() < 0.75) E(Two ? 2 : 3 + 0.28, P::Bass, Two ? W[2] : W[3], Two ? 1.2 : 0.6, 0.6); if (Two && Roll() < 0.55) E(3.28, P::Bass, W[3], 0.6, 0.62); }
			E(0, P::Swish, 0, 2, 0.8); E(2, P::Tap, 0, 1, bThin ? 0.55 : 0.8); E(2, P::Chick, 0, 1, 0.5); if (!bThin) { E(1.28, P::Swish, 0, 2, 0.5); if (Roll() < 0.4) E(3.28, P::Tap, 0, 1, 0.4); } if ((bTitle && Sec > 0) || H > 0.25) { E(0, P::Ride, 0, 3, 0.35); E(2, P::Ride, 0, 3, 0.42); E(3.28, P::Ride, 0, 3, 0.26); }
			static constexpr double Vb[8] = {0, 3.28, 0, -1, 0, 1.28, 0, 2}; const double B0 = Vb[I % 8]; if (!(bThin && I % 4 == 3) && B0 >= 0.0) Comp(P::Vibe, B0, B0 > 3 ? Nx : C, 4.5, bThin ? 0.5 : 0.56, 0.035);
			if (bSing) Tune(bB, N, P::Mute, bTitle ? 0.95 : 0.72); else if (I == 6 || I == 14) { const double L[5][2] = {{0, 81}, {0.66, 77}, {1.33, 76}, {2, 72}, {3.28, 69}}; for (const auto& X : L) if (Roll() < 0.8) E(X[0], P::Vibe, I == 14 ? X[1] - 5 : X[1], 2.4, 0.5); }
			if (I == 15 || I == 7) { E(2, P::Keys, C == A7 ? 61 : 58, 2, 0.3); E(2, P::Keys, C == A7 ? 55 : 49, 2, 0.3); } if (I == 0 && Sec % 2 == 0) { E(0, P::Keys, 38, 6, 0.42); E(0, P::Keys, 50, 6, 0.3); }
		} else if (St == EMusic::Tense) { // a pedal note that will not move, a clock, and something low walking about
			const double K = 0.7 + H * 0.3, Bs[4][3] = {{0, 38, 1}, {0.5 + 0.14, 38, 0.55}, {1.5 + 0.14, 38, 0.8}, {3, double(Two ? 39 : 38), 0.7}}; for (const auto& X : Bs) E(X[0], P::Bass, X[1], 0.55, X[2] * K); for (int B = 0; B < 4; ++B) { E(B, P::Clock, 0, 1, B % 2 ? 0.75 : 1); if (H > 0.4) E(B + 0.5 + 0.14, P::Hat, 0, 1, 0.5); } E(1, P::Chick, 0, 1, 0.6); E(3, P::Chick, 0, 1, 0.6);
			static const std::vector<Lick> Low[8] = {{{0, 2.6, 50}, {3, 0.9, 51}}, {{0, 1.6, 50}, {2, 1.8, 49}}, {{1, 2.6, 53}, {3.64, 0.4, 52}}, {{0, 3.4, 51}}, {{0, 2.6, 50}, {3, 0.9, 48}}, {{0, 1.6, 46}, {2, 1.8, 45}}, {{0, 1, 44}, {1, 1, 45}, {2, 1.8, 46}}, {{0, 3.6, 49}}};
			if (Sec % 2 || H > 0.25) for (const Lick& L : Low[I % 8]) E(L.B, P::Bari, L.M, L.D, 0.5 + H * 0.25); if (Two == 0) for (int B = 0; B < 8; ++B) E(B * 0.5, P::Vibe, B & 1 ? 77 : 76, 0.5, 0.16 + 0.11 * std::sin(3.141592653589793 * B / 8) + H * 0.1);
			if (I % 4 == 3) { E(2, P::Keys, 38, 5, 0.5); E(2, P::Keys, 39, 5, 0.34); E(2, P::Keys, 51, 5, 0.3); } if (I % 8 == 5) { E(0, P::Mute, 73, 1.4, 0.6); E(1.64, P::Mute, 72, 0.5, 0.6); E(2, P::Mute, 68, 1.9, 0.6); } if (H > 0.35) { E(0, P::Floor, 0, 1, 0.3 + H * 0.3); E(0.34, P::Floor, 0, 1, 0.18 + H * 0.2); } if (H > 0.7) { E(2, P::Floor, 0, 1, 0.45); E(2.34, P::Floor, 0, 1, 0.3); }
		} else if (St == EMusic::Warning) { // eight seconds: five and a half bars that only go up
			const double U = Clamp((N + 1) / 6.0, 0.15, 1.0); const int Den = N < 1 ? 2 : 3;
			for (int B = 0; B < 4; ++B) { const int M = 38 + std::min(7, N * 2 + (B >> 1)); E(B, P::Bass, M, 0.8, 0.75 + U * 0.25); if (N > 1) E(B + Sw, P::Bass, M, 0.3, 0.5); E(B, P::Floor, 0, 1, 0.45 + U * 0.5); if (N > 1) E(B + Sw, P::Floor, 0, 1, 0.3 + U * 0.5); for (int K = 0; K < Den; ++K) E(B + double(K) / Den, P::Buzz, 0, 1, (0.10 + U * 0.9) * (0.8 + 0.2 * (B * Den + K) / (4 * Den))); }
			static constexpr EChord Rise[6] = {Dm, Dm, Eh, Eh, Ax, Ax}; const int* V = Chords[Rise[std::min(5, N)]].Wide; for (int K = 0; K < 6; ++K) if (K < 3 || N > 1) E(0, K < 3 ? P::Tbn : P::Tpt, V[K], 3.7, 0.3 + U * 0.6, Grow | Open); E(3, P::Bari, 38 + std::min(7, N * 2 + 1), 0.8, 0.8); if (N == 0) E(0, P::Crash, 0, 6, 0.5); if (N == 3) E(0, P::Swell, 0, 9, 1);
			if (N > 3) { int K = 0; for (const double B : {3.0, 3.33, 3.67}) Brass(B, Ax, 0.28, 0.6 + K++ * 0.15); }
		} else if (St == EMusic::Assault) { // the whole band. A: saxophones ask, brass answers. Second A: trumpets sing the tune on top. B: the tune in the open. Last A: everybody
			const int Turn = Sec % 4; const double Hot = Clamp(0.55 + H * 0.25 + (Wave - 1.0) * 0.08); const bool bShout = Turn == 3; if (bEntry || I == 0) { E(0, P::Crash, 0, 7, bEntry ? 1 : 0.8); if (bEntry) Brass(0, Dm, 0.5, 1); }
			{ const double V = 0.98, Ghost = 0.22 + H * 0.2; for (int K = 0; K < 4; ++K) { E(K, P::Bass, W[K], 0.92, V * (K & 1 ? 1 : 0.92)); if (Roll() < Ghost) { const int M = Roll() < 0.5 ? W[K] : W[K] + 12; E(K + Sw, P::Bass, M, 0.28, V * 0.5); } } }
			for (int B = 0; B < 4; ++B) E(B, P::Kick, 0, 1, B ? 0.42 : 0.7); E(1, P::Chick, 0, 1, 0.9); E(3, P::Chick, 0, 1, 0.9); Ride(0.8 + Hot * 0.2);
			const char* Toms = Two ? "xXx.XxXx" : "X.xXx.X."; for (int K = 0; K < 8; ++K) if (Toms[K] != '.' && !(bLast && K > 3)) E(S8(K), Turn == 2 && K & 1 ? P::Mid : P::Floor, 0, 1, (Toms[K] == 'X' ? 0.92 : 0.42) * (Turn == 2 ? 0.8 : 1) * Hot * 1.15); if (Hot > 0.7) for (int K = 0; K < 8; ++K) if (Roll() < 0.22) E(S8(K), P::Ghost, 0, 1, 0.7); E(1, P::Snare, 0, 1, 0.36 + Hot * 0.3); E(3, P::Snare, 0, 1, 0.42 + Hot * 0.3);
			if (bLast) { if (I == 15) { E(2, P::Snare, 0, 1, 0.9); E(2.33, P::Snare, 0, 1, 0.6); E(2.67, P::High, 0, 1, 0.9); E(3, P::Mid, 0, 1, 1); E(3.33, P::Mid, 0, 1, 0.7); E(3.67, P::Floor, 0, 1, 1); } else { E(2, P::High, 0, 1, 0.7); E(2.33, P::High, 0, 1, 0.5); E(2.67, P::Mid, 0, 1, 0.8); E(3, P::Floor, 0, 1, 0.9); E(3.67, P::Snare, 0, 1, 0.8); } }
			if (Turn != 2) {
				for (const Lick& L : Riff(I)) { const double X = Swung(L.B); E(X, P::Sax, L.M, L.D * 0.92, 0.9, Open); E(X, P::Sax, L.M - 12, L.D * 0.92, 0.62, Open); if (bShout) E(X, L.D > 0.7 ? P::Tpt : P::TptS, L.M + 12, L.D * 0.9, 0.62, Open); }
				for (const Punch& L : Hits(I)) { const double X = Swung(L.B); if (bEntry && L.B == 0.0) continue; Brass(X, L.B >= 3.5 ? Nx : C, L.D, L.V * 0.92, I == 15 && L.B == 3.5); E(X, P::Kick, 0, 1, 0.9); if (L.V >= 1.0 && L.D < 1.0) E(X, P::Crash, 0, 2.2, 0.35); E(X, P::Keys, Kc[0] - 12, 0.4, 0.5); E(X, P::Keys, Kc[3], 0.4, 0.4); }
			} else { Tune(true, N, P::Tpt, 0.95); Tune(true, N, P::Tbn, 0.62, -12); for (const double B : {1 + Sw, 3.0}) for (int K = 0; K < 3; ++K) E(B, P::Sax, Chords[C].Wide[K], 0.3, 0.55); if (I == 13 || I == 15) Brass(2, C, 1.6, 0.8); }
			if (Turn == 1) Tune(false, N, P::Tpt, 0.74); if (Hot > 0.85 && I % 4 == 1) { int K = 0; for (const double B : {0.0, 0.33, 0.67}) E(B, P::TptS, 81 - K++, 0.3, 0.5, Open); }
		} else if (St == EMusic::Pause) { // everybody breathes; the bass keeps an eye on the door
			E(0, P::Bass, W[0], 1.8, 0.78); E(2, P::Bass, W[2], 1.2, 0.62); if (Two) E(3.28, P::Bass, W[3], 0.6, 0.6); E(1, P::Chick, 0, 1, 0.6); E(3, P::Chick, 0, 1, 0.6); E(0, P::Swish, 0, 2, 0.7); E(2, P::Swish, 0, 2, 0.6); E(3, P::Tap, 0, 1, 0.4); if (I % 4 == 0) Comp(P::Vibe, 0, C, 7, 0.5, 0.04); if (I % 4 == 2) Comp(P::Keys, 1.64, C, 1.2, 0.3, 0.01);
			for (const int K : {0, 3, 6}) E(S8(K), Two ? P::BongoL : P::BongoH, 0, 1, 0.28); if (Sec % 2 ? (I >= 4 && I < 8) || I >= 12 : I < 4 || (I >= 8 && I < 12)) Tune(bB, N, P::Mute, 0.66); if (I % 8 == 7) { E(2, P::Floor, 0, 1, 0.35); E(2.33, P::Floor, 0, 1, 0.25); E(3, P::Floor, 0, 1, 0.4); }
		} else if (St == EMusic::Chase) { // wheels: bongos and a low figure that never stops, trumpets leaning on the horn
			const int Lo = Chords[C].Root; const int* Up = Chords[C].Steps; if (bEntry || I == 0) E(0, P::Crash, 0, 7, bEntry ? 1 : 0.7); static constexpr double Low[6][2] = {{0, 0.4}, {0.5, 0.4}, {1.5, 0.4}, {2, 0.4}, {3, 0.3}, {3.5, 0.4}};
			for (int J = 0; J < 6; ++J) { const double B = Low[J][0], D = Low[J][1], X = std::fmod(B, 1.0) == 0.5 ? std::floor(B) + Sw : B; E(X, P::Bass, Lo + Up[J], D, 0.95); if (Sec % 2 == 0 || H > 0.5) E(X, P::Bari, Lo + Up[J] + (Lo < 36 ? 12 : 0), D * 0.9, 0.72, Open); }
			E(0, P::Kick, 0, 1, 0.85); E(2, P::Kick, 0, 1, 0.85); E(3 + Sw, P::Kick, 0, 1, 0.5); E(1, P::Snare, 0, 1, 0.72); E(3, P::Snare, 0, 1, 0.8); E(1 + Sw, P::Ghost, 0, 1, 0.8); E(2 + Sw, P::Ghost, 0, 1, 0.9); Ride(0.85); E(1, P::Tamb, 0, 1, 0.7); E(3, P::Tamb, 0, 1, 0.7);
			const char* Bongo = Two ? "HlhSLhHL" : "HsLhHLhl"; for (int K = 0; K < 8; ++K) { const char X = Bongo[K]; const bool bBig = X < 'a'; const char Y = bBig ? X : char(X - 32); E(S8(K), Y == 'S' ? P::BongoS : Y == 'H' ? P::BongoH : P::BongoL, 0, 1, bBig ? 0.95 : 0.5); } if (Roll() < 0.4) E(3 + Sw + 0.16, P::BongoH, 0, 1, 0.4);
			if (bB) Tune(true, N, P::Sax, 0.85); else if (Sec % 4 == 1) Tune(false, N, P::Tpt, 0.8);
			static const std::vector<Punch> Lean[8] = {{}, {{1 + 0.64, 0.3, 0.8}, {2 + 0.64, 0.3, 1}}, {{0, 0.4, 0.9}}, {{2, 0.33, 0.7}, {2.33, 0.33, 0.8}, {2.67, 0.33, 0.9}, {3, 0.8, 1}}, {}, {{1 + 0.64, 0.3, 0.8}, {2 + 0.64, 0.3, 1}}, {{0, 0.3, 0.8}, {1 + 0.64, 0.3, 0.8}, {3, 0.3, 0.8}}, {{0, 2.6, 1}}}; if (!(bB && I % 8 < 4)) for (const Punch& L : Lean[I % 8]) Brass(L.B, C, L.D, L.V * 0.9, I % 8 == 7);
			if (bLast) { E(2, P::Snare, 0, 1, 0.7); E(2.33, P::Snare, 0, 1, 0.5); E(2.67, P::High, 0, 1, 0.8); E(3.33, P::Mid, 0, 1, 0.8); E(3.67, P::Floor, 0, 1, 0.9); }
		} else if (St == EMusic::Paid) { // the same tune with its collar open: the part in F, an easy swing
			const double V = 0.85; if (N == 0) { Brass(0, Gm, 1.7, 0.6); E(0, P::Crash, 0, 7, 0.4); } E(0, P::Bass, W[0], 1.7, V); E(2, P::Bass, W[2], 1.2, V * 0.9); if (Two) E(3.28, P::Bass, W[3], 0.6, V * 0.8); E(0, P::Ride, 0, 3, 0.6); E(2, P::Ride, 0, 3, 0.7); E(3.28, P::Ride, 0, 3, 0.45); E(2, P::Chick, 0, 1, 0.8); E(0, P::Kick, 0, 1, 0.4); E(0, P::Swish, 0, 2, 0.6); E(2, P::Tap, 0, 1, 0.7); if (Roll() < 0.35) E(3.28, P::Tap, 0, 1, 0.5);
			static constexpr double At[4] = {0, 1.28, 0, 3.28}; Comp(P::Keys, At[I % 4], I % 4 == 3 ? Nx : C, I % 2 ? 0.7 : 2.4, 0.42, 0.008); if (I % 4 == 1) Comp(P::Vibe, 2, C, 4, 0.42, 0.03); Tune(bB, N, P::Horn, 0.95); if (Sec % 2 == 0 && I % 4 == 3) for (int K = 0; K < 4; ++K) E(1.28, K < 2 ? P::Tbn : P::Sax, Kc[K], 2.2, 0.42); if (I == 15) { E(2, P::Vibe, 72, 2, 0.6); E(2.66, P::Vibe, 74, 2, 0.6); E(3.33, P::Vibe, 77, 2, 0.6); }
		} else { // lost: one horn, one string, a long way off
			if (Two == 0) { E(0, P::Bow, W[0] > 40 ? W[0] - 12 : W[0], 7.6, 0.7); E(0, P::Keys, W[0] > 45 ? W[0] - 12 : W[0], 7, 0.5); for (int K = 0; K < 4; ++K) E(0.1 + K * 0.05, P::Keys, Kc[K], 7, 0.3); } if (Sec % 2 == 0) Tune(false, N, P::Mute, 0.8, 0, 1.05); else if (I % 8 == 0) E(0, P::Mute, 69, 7, 0.5); if (I % 8 == 7) E(0, P::Swell, 0, 9, 0.16); if (I % 4 == 2) E(0, P::Swish, 0, 2, 0.7); if (I == 0) E(0, P::Floor, 0, 2, 0.35);
		}
		Sort();
	}
};

// ---- the mixer: every player has his place on the stage and his share of the hall ----
class Stage {
public:
	static constexpr int Rate = 44100, Block = 1024; Band Players_; double Clock = 0.0; int Playing = 0, Most = 0;
	Stage() { Players_.Now = [this] { return Clock; }; Players_.Play = [this](const Tone& T) { if (int(Voices.size()) < 160) Voices.push_back(Voice{T, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}); }; }
	Stage(const Stage&) = delete; Stage& operator=(const Stage&) = delete;
	bool Ready() const { return !Body.empty(); }
	// Takes the file band.bin. False when it is not what it should be, for example only a placeholder of Git LFS.
	bool Load(const uint8_t* Data, size_t Size) {
		int32_t Head[3] = {}; float Loud = 0.f; if (Size < 20 || std::memcmp(Data, "NRB1", 4) != 0) return false; std::memcpy(Head, Data + 4, 12); std::memcpy(&Loud, Data + 16, 4); const size_t N = size_t(Head[0]), All = size_t(Head[1]), Echo = size_t(Head[2]); if (Head[0] != Notes || Head[1] <= 0 || Head[2] <= 0 || Size != 20 + N * 12 + All * 2 + Echo * 4) return false;
		Where.resize(N * 3); std::memcpy(Where.data(), Data + 20, N * 12); for (size_t K = 0; K < N; ++K) if (Where[K * 3] < 0 || Where[K * 3 + 1] < 4 || size_t(Where[K * 3]) + size_t(Where[K * 3 + 1]) > All || Where[K * 3 + 2] < 8000) return false;
		std::vector<int16_t> Hall(Echo * 2); std::memcpy(Hall.data(), Data + 20 + N * 12 + All * 2, Echo * 4); Body.resize(All); std::memcpy(Body.data(), Data + 20 + N * 12, All * 2); Echo_(Hall, double(Loud) / 32767.0); return true;
	}
	// The next Block frames, left and right in turn.
	void Render(float* Out) {
		constexpr double Dt = 1.0 / Rate; Players_.Go(Clock + Block * Dt + 0.06); std::vector<float> &L = Left, &R = Right, &Wl = SendL, &Wr = SendR; L.assign(Block, 0.f); R.assign(Block, 0.f); Wl.assign(Block, 0.f); Wr.assign(Block, 0.f); Playing = 0;
		for (Voice& V : Voices) { if (V.T.At >= Clock + Block * Dt) continue; ++Playing; Sound_(V); } Most = std::max(Most, Playing);
		Voices.erase(std::remove_if(Voices.begin(), Voices.end(), [this](const Voice& V) { return V.T.At < 0.0 || V.T.Stop <= Clock + Block / double(Rate); }), Voices.end()); Hall_(); for (int K = 0; K < Block; ++K) { Out[K * 2] = L[size_t(K)]; Out[K * 2 + 1] = R[size_t(K)]; } Clock += Block * Dt;
	}
	void Silence() { Voices.clear(); std::fill(Past.begin(), Past.end(), 0.f); std::fill(Lines_.begin(), Lines_.end(), 0.f); }

private:
	struct Voice { Tone T; double Pos, X1, X2, Y1, Y2, B0, B1, A1, A2, FallNow; };
	std::vector<int16_t> Body; std::vector<int32_t> Where; std::vector<Voice> Voices; std::vector<float> Left, Right, SendL, SendR;

	void Sound_(Voice& V) {
		constexpr double Dt = 1.0 / Rate; constexpr double Tau = 6.283185307179586; const Tone& T = V.T; const PlayerRow& P = Players[T.Player]; const int16_t* D = Body.data() + Where[size_t(T.Note) * 3]; const int Frames = Where[size_t(T.Note) * 3 + 1]; const double Step = T.Rate * Where[size_t(T.Note) * 3 + 2] / Rate; const bool bVibe = T.Player == int(EPlayer::Vibe);
		if (T.Low > 0.0 && V.B0 == 0.0) { const double W = Tau * T.Low / Rate, Al = std::sin(W) / 2.0 / std::pow(10.0, 1.0 / 20.0), C = std::cos(W), A0 = 1.0 + Al; V.B0 = (1.0 - C) / 2.0 / A0; V.B1 = (1.0 - C) / A0; V.A1 = -2.0 * C / A0; V.A2 = (1.0 - Al) / A0; }
		const double Ang = (double(P.Pan) + 1.0) / 2.0 * Tau / 4.0, Gl = P.Level * std::cos(Ang) / 32767.0, Gr = P.Level * std::sin(Ang) / 32767.0; const float Send = P.Room; const double Off = std::exp(-Dt / T.Fade); double Env = Clock > T.End ? std::exp(-(Clock - T.End) / T.Fade) : 1.0;
		for (int K = std::max(0, int(std::ceil((T.At - Clock) * Rate))); K < Block; ++K) {
			const double Now = Clock + K * Dt; if (Now >= T.Stop) break; const int I = int(V.Pos); if (I >= Frames - 1) { V.T.At = -1.0; break; }
			const float Y0 = I ? D[I - 1] : D[0], Y1_ = D[I], Y2_ = D[I + 1], Y3 = I + 2 < Frames ? D[I + 2] : 0.f, F = float(V.Pos - I), C1 = 0.5f * (Y2_ - Y0), C2 = Y0 - 2.5f * Y1_ + 2.f * Y2_ - 0.5f * Y3, C3 = 0.5f * (Y3 - Y0) + 1.5f * (Y1_ - Y2_); double X = double(((C3 * F + C2) * F + C1) * F + Y1_);
			if (T.FallFrom >= 0.0 && Now > T.FallFrom) V.Pos += Step * std::pow(0.62, std::min(1.0, (Now - T.FallFrom) / (T.FallTo - T.FallFrom))); else V.Pos += Step;
			if (Now > T.End) Env *= Off; else if (T.bGrow) Env = 0.25 + 0.75 * (Now - T.At) / (T.End - T.At); X *= T.Gain * Env;
			if (T.Low > 0.0) { const double Y = V.B0 * (X + V.X2) + V.B1 * V.X1 - V.A1 * V.Y1 - V.A2 * V.Y2; V.X2 = V.X1; V.X1 = X; V.Y2 = V.Y1; V.Y1 = Y; X = Y; } if (bVibe) X *= 0.8 + 0.2 * std::sin(Tau * 5.1 * Now);
			const float A = float(X * Gl), B = float(X * Gr); Left[size_t(K)] += A; Right[size_t(K)] += B; SendL[size_t(K)] += A * Send; SendR[size_t(K)] += B * Send;
		}
	}

	// ---- the hall: its echo laid over everything that is sent to it, in the frequencies, a piece of 1024 at a time ----
	static constexpr int Size_ = Block * 2, Half = Block + 1; std::vector<float> Turn_, Past, Lines_, Room_; int Parts = 0, Head_ = 0; // Lines_: the last pieces that were sent, as frequencies (left re, im, right re, im)
	void Fft(std::vector<float>& Re, std::vector<float>& Im) const {
		for (int I = 1, J = 0; I < Size_; ++I) { int Bit = Size_ >> 1; for (; J & Bit; Bit >>= 1) J ^= Bit; J ^= Bit; if (I < J) { std::swap(Re[size_t(I)], Re[size_t(J)]); std::swap(Im[size_t(I)], Im[size_t(J)]); } }
		float* A = Re.data(); float* B = Im.data(); for (int Len = 2; Len <= Size_; Len <<= 1) { const int H = Len / 2, S = Size_ / Len; for (int I = 0; I < Size_; I += Len) for (int K = 0; K < H; ++K) { const float C = Turn_[size_t(K * S * 2)], D = Turn_[size_t(K * S * 2 + 1)], X = A[I + K + H] * C - B[I + K + H] * D, Y = A[I + K + H] * D + B[I + K + H] * C; A[I + K + H] = A[I + K] - X; B[I + K + H] = B[I + K] - Y; A[I + K] += X; B[I + K] += Y; } }
	}
	std::vector<float> Re_, Im_, SumL, SumR;
	void Split(float* Out) const { for (int K = 0; K < Half; ++K) { const size_t A = size_t(K), B = size_t((Size_ - K) % Size_); Out[K * 4] = 0.5f * (Re_[A] + Re_[B]); Out[K * 4 + 1] = 0.5f * (Im_[A] - Im_[B]); Out[K * 4 + 2] = 0.5f * (Im_[A] + Im_[B]); Out[K * 4 + 3] = 0.5f * (Re_[B] - Re_[A]); } }
	void Echo_(const std::vector<int16_t>& Hall, double Scale) {
		Turn_.resize(size_t(Size_)); for (int K = 0; K < Size_ / 2; ++K) { Turn_[size_t(K * 2)] = float(std::cos(-6.283185307179586 * K / Size_)); Turn_[size_t(K * 2 + 1)] = float(std::sin(-6.283185307179586 * K / Size_)); }
		const int N = int(Hall.size() / 2); Parts = (N + Block - 1) / Block; Room_.assign(size_t(Parts * Half * 4), 0.f); Lines_.assign(size_t(Parts * Half * 4), 0.f); Past.assign(size_t(Block * 2), 0.f); Head_ = 0; Re_.resize(size_t(Size_)); Im_.resize(size_t(Size_));
		for (int P = 0; P < Parts; ++P) { std::fill(Re_.begin(), Re_.end(), 0.f); std::fill(Im_.begin(), Im_.end(), 0.f); for (int K = 0; K < Block && P * Block + K < N; ++K) { Re_[size_t(K)] = float(Hall[size_t((P * Block + K) * 2)] * Scale); Im_[size_t(K)] = float(Hall[size_t((P * Block + K) * 2 + 1)] * Scale); } Fft(Re_, Im_); Split(Room_.data() + P * Half * 4); }
	}
	void Hall_() {
		if (!Parts) return; for (int K = 0; K < Block; ++K) { Re_[size_t(K)] = Past[size_t(K * 2)]; Im_[size_t(K)] = Past[size_t(K * 2 + 1)]; Re_[size_t(K + Block)] = Past[size_t(K * 2)] = SendL[size_t(K)]; Im_[size_t(K + Block)] = Past[size_t(K * 2 + 1)] = SendR[size_t(K)]; }
		Fft(Re_, Im_); Head_ = (Head_ + Parts - 1) % Parts; Split(Lines_.data() + Head_ * Half * 4); SumL.assign(size_t(Half * 2), 0.f); SumR.assign(size_t(Half * 2), 0.f);
		for (int P = 0; P < Parts; ++P) { const float* X = Lines_.data() + (Head_ + P) % Parts * Half * 4; const float* H = Room_.data() + P * Half * 4; float* A = SumL.data(); float* B = SumR.data(); for (int K = 0; K < Half; ++K, X += 4, H += 4) { A[K * 2] += X[0] * H[0] - X[1] * H[1]; A[K * 2 + 1] += X[0] * H[1] + X[1] * H[0]; B[K * 2] += X[2] * H[2] - X[3] * H[3]; B[K * 2 + 1] += X[2] * H[3] + X[3] * H[2]; } }
		// both sides at once, and backwards: the two parts change places
		for (int K = 0; K < Size_; ++K) { const bool bUp = K >= Half; const size_t Q = size_t(bUp ? Size_ - K : K) * 2; const float Ar = SumL[Q], Ai = bUp ? -SumL[Q + 1] : SumL[Q + 1], Br = SumR[Q], Bi = bUp ? -SumR[Q + 1] : SumR[Q + 1]; Im_[size_t(K)] = Ar - Bi; Re_[size_t(K)] = Ai + Br; }
		Fft(Re_, Im_); constexpr float Wet = 0.55f / float(Size_); for (int K = 0; K < Block; ++K) { Left[size_t(K)] += Im_[size_t(K + Block)] * Wet; Right[size_t(K)] += Re_[size_t(K + Block)] * Wet; }
	}
};
} // namespace nra
