// The mixing desk. No Unreal in it. It decides which sounds play at all, how loud, how dull and at what pitch, and hands over a fixed row of slots that ANRSound copies into Unreal.
// Rules and numbers are those of class Sound in Web/src/audio.js. Two things are stricter: no voice ever cuts off another or talks over its own side, and never more than Slots_ sounds run at once.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include "Game/NRSoundData.h"

namespace nra
{
enum class ESpace : int { Shop, Back, Street, Alley, Car, Count };
enum class ESide : int { Crew, Law, Public, Horn, Count }; // who shares one mouth
struct Spot { float X = 0.f, Y = 0.f, Z = 1.2f; };
struct How { float Gain = 1.f, Pitch = 1.f, Delay = 0.f, Reach = 0.f, Room = -1.f, Prio = -1.f; }; // 0 or -1: as the table says
struct Slot { // what Unreal needs to know about one running sound
	bool bOn = false, bNew = false, bPlaced = false, bMenu = false, bLoop = false; // bNew: it starts now
	int Sound = -1, Take = 0, Line = -1;                                            // Line: a recorded voice instead of a sound
	Spot At; float Volume = 0.f, Pitch = 1.f, Low = 20000.f, Room = 0.f, From = 0.f; // Low: everything above is taken away, Hz. From: where a loop begins, seconds
	// only for the desk
	int Key = 0, Follow = -1; EBus Bus = EBus::Effects; float Level = 0.f, Now = 0.f, Reach = 3.f, Rank = 0.f, Wait = 0.f, Left = 0.f, Fade = 1.f, FadeIn = 0.f, Glide = 0.f, PitchTo = 1.f, Bend = 0.06f, Dull = 20000.f, Life = 0.f, Age = 0.f, WallAt = 0.f; int Walls = 0; bool bLeaving = false;
};
struct Caption { const char* Who; const char* Text; float Seconds; };
inline constexpr float BusBase[] = {0.62f, 0.85f, 1.05f, 0.8f, 0.8f};
inline float Clip(float V, float A = 0.f, float B = 1.f) { return V < A ? A : V > B ? B : V; }

class Desk {
public:
	static constexpr int Slots_ = 30; Slot Slots[Slots_]; std::vector<Caption> Said;                              // Said: for the screen, emptied by whoever reads it
	std::function<int(float, float, float, float)> Walls = [](float, float, float, float) { return 0; };
	float Master = 0.8f, Volume[int(EBus::Count)] = {0.6f, 0.9f, 1.f, 0.8f, 0.9f}; bool bMute = false, bHeld = false; // bHeld: a pause. Only menus are heard
	Spot Ear; float EarYaw = 0.f; ESpace Space = ESpace::Street; float Health = 1.f; double Clock = 0.0; long Played = 0, Dropped = 0, Cut_ = 0; int MostTalk = 0;

	float Duck(EBus B) const { return Ducked[int(B)]; } float BusLevel(EBus B) const { return bMute ? 0.f : Master * Volume[int(B)] * BusBase[int(B)] * (B == EBus::Menu ? 1.f : Ducked[int(B)]); }
	float Muffle() const { return Dulled; } // how high one still hears when badly hurt
	float Dist(const Spot& P) const { return std::hypot(P.X - Ear.X, P.Y - Ear.Y); } float Roll() { Seed = Seed * 1664525u + 1013904223u; return float((Seed >> 8) & 0xffffffu) / 16777216.f; }
	int Running() const { int N = 0; for (const Slot& S : Slots) N += S.bOn; return N; } bool Speaking(ESide S) const { return Mouths[int(S)].Left > 0.f; }

	// Plays one take. When the desk is full the weakest sound gives way, never a voice.
	Slot* Play(ESound What, const Spot* P, const How& H = {}) {
		const SoundRow& R = Sounds[int(What)]; const float Reach = H.Reach > 0.f ? H.Reach : R.Reach, D = P ? Dist(*P) : 0.f, Lv = R.Level * H.Gain; const int W = P && D > 0.5f ? Walls(Ear.X, Ear.Y, P->X, P->Y) : 0; const float G = Path(D, W, Reach), Rank = (H.Prio >= 0.f ? H.Prio : float(R.Prio)) + std::min(1.f, Lv * G * 2.f);
		if (Lv * G < 0.0015f) return nullptr; int Same = 0; for (const Slot& S : Slots) Same += S.bOn && S.Sound == int(What) && !S.bLeaving && S.Age < 0.06f; if (Same >= R.Overlap) { ++Dropped; return nullptr; }
		Slot* S = Room_(Rank); if (!S) { ++Dropped; return nullptr; } int N = int(Roll() * float(R.Takes)); if (R.Takes > 1 && N == LastTake[int(What)]) N = (N + 1) % R.Takes; LastTake[int(What)] = N;
		*S = Slot{}; S->bOn = S->bNew = true; S->bPlaced = P != nullptr; S->bMenu = R.Bus == EBus::Menu; S->Sound = int(What); S->Take = N; if (P) S->At = *P; S->Bus = R.Bus; S->Level = Lv * (1.f - Roll() * 0.14f); S->Reach = Reach; S->Rank = Rank; S->Walls = W; S->Room = (H.Room >= 0.f ? H.Room : R.Room) * (P ? 1.f + std::min(1.2f, D / 20.f) : 1.f); S->WallAt = 0.12f; S->Wait = H.Delay + (D > 12.f ? std::min(0.3f, D / 343.f) : 0.f);
		S->Pitch = S->PitchTo = Clip(H.Pitch * (1.f + (Roll() - 0.5f) * 2.f * R.Jitter), 0.4f, 2.f); S->Left = Lengths[R.First + N] / S->Pitch; ++Played; return S;
	}
	// A loop lives as long as somebody asks for it.
	Slot* Loop(int Key, ESound What, const Spot* P, float Gain, float Pitch = 1.f, float Glide = 0.06f, float Bend = 0.06f, float Dull = 20000.f, float Prio = -1.f, float Life = 0.6f) {
		const SoundRow& R = Sounds[int(What)]; Slot* S = Find(Key); const float Level = R.Level * Gain; if (!S) { const float D = P ? Dist(*P) : 0.f, Rank = (Prio >= 0.f ? Prio : float(R.Prio)) + std::min(1.f, Level * Path(D, 0, R.Reach)); S = Room_(Rank); if (!S) { ++Dropped; return nullptr; }
			*S = Slot{}; S->bOn = S->bNew = S->bLoop = true; S->Sound = int(What); S->Key = Key; S->Bus = R.Bus; S->Reach = R.Reach; S->Room = R.Room; S->From = Roll() * Lengths[R.First]; S->Pitch = Clip(Pitch, 0.4f, 2.f); S->WallAt = -1.f; S->Dull = Dull; ++Played; }
		S->bPlaced = P != nullptr; if (P) S->At = *P; S->Level = Level; S->Glide = Glide; S->PitchTo = Clip(Pitch, 0.4f, 2.f); S->Bend = Bend; S->Dull = Dull; S->Life = Life; S->Rank = (Prio >= 0.f ? Prio : float(R.Prio)) + std::min(1.f, Level * Path(P ? Dist(*P) : 0.f, S->Walls, R.Reach)); return S;
	}
	Slot* Find(int Key) { if (Key) for (Slot& S : Slots) if (S.bOn && S.Key == Key && !S.bLeaving) return &S; return nullptr; }
	void Off(int Key, float Fade = 0.25f) { if (Slot* S = Find(Key)) Leave(*S, Fade); }
	void Leave(Slot& S, float Fade) { if (S.Wait > 0.f || Fade <= 0.f) { S.bOn = false; return; } S.bLeaving = true; S.FadeIn = Fade / 3.f; S.Left = std::min(S.bLoop ? 1e9f : S.Left, Fade * 1.6f); S.Key = 0; }
	void Hush(float Music, float Ambience, float Effects, float Sec) { Ducks.push_back({{Music, Effects, 1.f, Ambience, 1.f}, Sec}); }
	void Reset() { for (Slot& S : Slots) S.bOn = false; Ducks.clear(); Said.clear(); for (Mouth& M : Mouths) M = Mouth{}; for (Asked& A : Waiting) A.Line = -1; Health = 1.f; Drilling = 0; BeatAt = 0.0; Tails.clear(); for (float& D : Ducked) D = 1.f; Dulled = 20000.f; }

	// ---- the sounds that are made of several ----
	// The four new guns have no takes of their own yet: an old bang, higher or lower. Sparrow a small sharp one, Courier a harder one, Doorman deep and long, Canal between the long guns. Magistrate the heaviest of the small ones, Typist short and high. The Night Owl has its silencer built in and always puffs. Stevedore between the two shotguns, Ridgeback one deep long crack, Foundry a slow low hammer.
	struct GunVoice { ESound Bang, Mech; float High, MechHigh; GunRow Row; };
	static constexpr GunVoice GunVoices[] = {{ESound::Gun0, ESound::Mech0, 1.f, 1.f, GunSounds[0]}, {ESound::Gun1, ESound::None, 1.f, 1.f, GunSounds[1]}, {ESound::Gun2, ESound::None, 1.f, 1.f, GunSounds[2]}, {ESound::Gun3, ESound::Mech3, 1.f, 1.f, GunSounds[3]},
		{ESound::Gun0, ESound::Mech0, 1.3f, 1.35f, {0.82f, 0.4f, 1.22f, 6.f}}, {ESound::Gun2, ESound::Mech0, 0.84f, 1.15f, {1.05f, 0.55f, 1.05f, 7.f}}, {ESound::Gun1, ESound::None, 0.82f, 1.f, {1.4f, 1.f, 0.8f, 10.f}}, {ESound::Gun3, ESound::Mech3, 1.2f, 1.2f, {1.05f, 0.75f, 1.06f, 9.f}},
		{ESound::Gun0, ESound::Mech0, 1.15f, 1.3f, {0.8f, 0.3f, 1.2f, 5.f}}, {ESound::Gun0, ESound::Mech0, 0.72f, 0.85f, {1.35f, 1.f, 0.86f, 9.5f}}, {ESound::Gun2, ESound::None, 1.28f, 1.f, {0.85f, 0.42f, 1.2f, 6.f}},
		{ESound::Gun1, ESound::None, 0.92f, 1.f, {1.3f, 0.95f, 0.88f, 9.f}}, {ESound::Gun3, ESound::None, 0.84f, 1.f, {1.3f, 1.f, 0.88f, 10.f}}, {ESound::Gun2, ESound::None, 0.78f, 1.f, {1.1f, 0.7f, 0.9f, 8.f}}};
	void Gun(int Id, const Spot* P, const Spot* To, bool bInside, bool bFoe, int Who, bool bQuiet = false) {
		const GunVoice& V = GunVoices[Id >= 0 && Id < int(std::size(GunVoices)) ? Id : 0]; const GunRow& G = V.Row;
		if (bQuiet) { // a silencer: a dull puff and the gun's own works, no echo, and nothing else grows still
			if (Slot* S = Play(V.Bang, P, {G.Level * 0.2f, V.High * 0.8f, 0.f, G.Reach * 0.4f, -1.f, P ? 5.f : 9.f})) S->Dull = 1500.f; Play(ESound::Mech0, P, {2.4f, V.MechHigh * 0.9f, 0.01f}); if (P && To && bFoe) Pass(*P, *To, Id); return; } const bool bMine = P == nullptr; const float D = P ? Dist(*P) : 0.f, Far = Clip((D - 16.f) / 40.f); Play(V.Bang, P, {G.Level * (bMine ? 1.f : 1.05f) * (1.f - Far * 0.75f), V.High, 0.f, 0.f, -1.f, bMine ? 9.f : 6.5f});
		if (bMine && V.Mech != ESound::None) Play(V.Mech, nullptr, {1.f, V.MechHigh}); if (Far > 0.1f) Play(ESound::Far, P, {G.Level * Far, G.Rate, 0.f, 34.f});
		const auto Old = Tails.find(Who); if (Old != Tails.end()) { for (Slot& S : Slots) if (S.bOn && S.Key == Old->second && S.Sound >= int(ESound::TailShop) && S.Sound <= int(ESound::TailCar)) Leave(S, Id == 2 ? 0.09f : 0.16f); }
		if (Far < 0.8f) { const ESpace Sp = bMine ? Space : bInside ? ESpace::Shop : Space == ESpace::Alley ? ESpace::Alley : ESpace::Street; static constexpr ESound Tail[] = {ESound::TailShop, ESound::TailBack, ESound::TailStreet, ESound::TailAlley, ESound::TailCar}; if (Slot* S = Play(Tail[int(Sp)], P, {G.Tail * (1.f - Far), G.Rate, 0.f, G.Reach * 1.7f, -1.f, bMine ? 6.f : 4.f})) { S->Key = NextTail; Tails[Who] = NextTail; NextTail = NextTail < 1999 ? NextTail + 1 : 1000; } }
		if (P && To && bFoe) Pass(*P, *To, Id); if (bMine || D < 14.f) Hush(bMine ? 0.74f : 0.85f, 0.5f, 1.f, 0.16f);
	}
	void Pass(const Spot& A, const Spot& B, int Id) { const float Dx = B.X - A.X, Dy = B.Y - A.Y, L = std::max(1e-4f, Dx * Dx + Dy * Dy), K = Clip(((Ear.X - A.X) * Dx + (Ear.Y - A.Y) * Dy) / L); const Spot Q{A.X + Dx * K, A.Y + Dy * K, 1.6f}; const float D = Dist(Q); if (K <= 0.08f || D >= 3.2f) return; const Spot By{Ear.X + std::cos(EarYaw) * 0.5f, Ear.Y + std::sin(EarYaw) * 0.5f, 1.6f}; Play(ESound::Pass, D < 0.3f ? &By : &Q, {1.1f - D * 0.28f, Id == 3 ? 1.12f : 1.f, std::sqrt(L) * K / 500.f}); }
	void Impact(ESound What, const Spot* P, float K = 1.f) { Play(What, P, {0.55f + 0.45f * K}); const bool bSteel = What == ESound::HitSteel; if ((bSteel || What == ESound::HitBrick || What == ESound::HitStone) && Roll() < (bSteel ? 0.4f : 0.16f)) Play(ESound::Ricochet, P, {1.f, 1.f, 0.01f}); }
	void Shell(int Id, bool bWood) { Play(Id == 1 ? ESound::Hull : bWood ? ESound::ShellWood : ESound::ShellStone, nullptr, {1.f, Id == 3 ? 0.82f : Id == 2 ? 1.05f : 1.f, 0.32f + Roll() * 0.12f}); }
	void Foot(const Spot* P, float Loud, ESound Bare, bool bBoot) { Play(ESound(int(Bare) + (bBoot ? 1 : 0)), P, {0.12f + 0.95f * Clip(Loud), 0.94f + 0.12f * Loud, 0.f, 0.f, 0.15f + 0.3f * Loud}); } // Bare: StepWood, StepTile ... the boot stands right behind each
	void Siren(int Id, const Spot& P) { // wound up by a motor, never quite steady; a second car is never in tune with the first
		const int Key = 2000 + Id % 1000; const Slot* S = Find(Key); const float A = S ? S->Age : 0.f, H = float((uint32_t(Id) * 2654435761u) >> 24) / 255.f, Wind = 1.f - std::exp(-A / 1.5f), Slow = 0.5f + 0.5f * std::sin((A * (0.42f + H * 0.1f) - 0.9f) * 3.14159265f), F = (170.f + (330.f + 250.f * Slow) * Wind) * (0.96f + H * 0.08f); Loop(Key, ESound::LSiren, &P, 0.25f + 0.75f * Wind, F / 440.f, 0.15f, 0.12f);
	}
	void Drill(int State, const Spot& P, float Load) {
		const int Was = Drilling; if (State != Was) { Drilling = State; if (State == 2 && Was == 1) Play(ESound::DrillJam, &P); if (State == 3 && Was == 1) Play(ESound::PowerOff, &P, {0.6f}); if (State == 1 && Was > 0) Play(ESound::DrillBite, &P); } const float K = Clip(Load);
		if (State == 1) { const float Wob = 1.f + 0.025f * float(std::sin(Clock * 5.1)) * K; Loop(1, ESound::LDrill, &P, 0.8f + 0.3f * K, (1.22f - 0.34f * K) * Wob, 0.12f, 0.25f); Loop(2, ESound::LGrind, &P, K * 1.3f, 0.92f + 0.1f * K, 0.2f); }
		else { if (Slot* S = Find(1)) { S->PitchTo = 0.4f; S->Bend = State == 2 ? 0.07f : 0.35f; Leave(*S, State == 2 ? 0.4f : 1.3f); } Off(2, 0.12f); if (State == 2) Loop(3, ESound::LHum, &P, 2.f, 0.8f, 0.1f); }
	}
	void Engine(int Id, const Spot* P, float Rev, float Load, float Slip, float Speed, bool bOwn, bool bFull) { // three speeds of the same motor, mixed by how fast it turns. bFull false: only the strongest of them, for cars further off
		const float R = Clip(Rev), L = Clip(Load), Rpm = 600.f + 3300.f * R, Mix[3] = {Clip(1.f - (Rpm - 600.f) / 700.f), Rpm < 1300.f ? Clip((Rpm - 600.f) / 700.f) : Clip(1.f - (Rpm - 1700.f) / 900.f), Clip((Rpm - 1700.f) / 900.f)}, Dull = bOwn ? 700.f + 900.f * L : 1500.f + 6500.f * L * (0.4f + 0.6f * R), G = (0.42f + 0.5f * L + 0.25f * R) * (bOwn ? 0.8f : 1.f), M[3] = {600.f, 1500.f, 3000.f}; const int Key = 10000 + (Id % 20000) * 8, Best = Mix[0] > Mix[1] ? Mix[0] > Mix[2] ? 0 : 2 : Mix[1] > Mix[2] ? 1 : 2; const float Pr = bOwn ? 8.f : bFull ? 5.f : 3.f;
		for (int K = 0; K < 3; ++K) if (bFull ? Mix[K] > 0.02f : K == Best) Loop(Key + K, ESound(int(ESound::LV8Idle) + K), P, G * std::sqrt(bFull ? Mix[K] : 1.f), Rpm / M[K], 0.06f, 0.05f, Dull, Pr, bFull ? 0.35f : 0.2f);
		if (bFull && Speed > 1.5f) Loop(Key + 3, ESound::LRoll, P, Clip(Speed / 22.f) * (bOwn ? 0.6f : 1.1f), 0.7f + Speed / 45.f, 0.06f, 0.06f, bOwn ? 1800.f : 20000.f, Pr - 1.f); const float Sl = Clip(Slip); if (Sl > 0.12f) Loop(Key + 4, ESound::LSkid, P, Sl * (bOwn ? 0.75f : 1.f), 0.86f + 0.2f * Sl, 0.04f, 0.06f, 20000.f, Pr, 0.2f);
	}

	// ---- voices ----
	// Somebody wants to say something. It is said at once, or when his side has finished and the thing is still true, or not at all. A voice that has begun is always heard to its end. False when nobody has such a line or it was said a moment ago.
	bool Speak(const char* Who, const char* Use, const Spot* P, int Follow = -1) {
		const bool bLaw = Is(Who, "cop") || Is(Who, "sully") || Is(Who, "dobbs"); const ESide S = Is(Who, "sergeant") ? ESide::Horn : bLaw ? ESide::Law : Is(Who, "man") || Is(Who, "woman") ? ESide::Public : ESide::Crew; const std::string Both = std::string(Who) + ":" + Use; int Best = -1, Prio = -1; float Top = -1.f; const auto Before = HeardUse.find(Both); static constexpr float Wait_[] = {40.f, 9.f, 5.f, 3.f, 2.5f, 1.f};
		for (int K = 0; K < int(std::size(Lines)); ++K) { const LineRow& L = Lines[K]; if (!Is(L.Also, Both.c_str()) && !(Is(L.Use, Use) && Is(L.Who, Who))) continue; if (Prio < 0) { Prio = L.Priority; if (Before != HeardUse.end() && Clock - Before->second < double(Wait_[Prio])) return false; } const float Age = float(std::min(900.0, Clock - Heard[K])), V = Age + (L.bRecorded && Age > 25.f ? 1000.f : 0.f) + Roll() * 9.f; if (V > Top) { Top = V; Best = K; } } // recorded takes first, unless they were heard a moment ago
		if (Best < 0) return false; const Asked A{Best, Prio, P != nullptr, P ? *P : Spot{}, Follow, Prio > 4 ? 6.f : Prio > 2 ? 2.5f : 0.8f, Both}; if (Free(S)) { Begin_(S, A); return true; } Asked& W = Waiting[int(S)]; if (W.Line >= 0 && W.Prio > Prio) return false; W = A; return true;
	}

	// ---- time goes on ----
	void Step(float Dt) {
		const float Menu = Dt, World = bHeld ? 0.f : Dt; Clock += double(World); for (Asked& A : Waiting) if (A.Line >= 0 && (A.Still -= World) < 0.f) A.Line = -1; int Talk = 0; for (Mouth& M : Mouths) { M.Left = std::max(0.f, M.Left - World); Talk += M.Left > 0.25f; } MostTalk = std::max(MostTalk, Talk); for (const int S : {3, 0, 1, 2}) if (Waiting[S].Line >= 0 && Free(ESide(S))) { const Asked A = Waiting[S]; Waiting[S].Line = -1; Begin_(ESide(S), A); }
		float To[int(EBus::Count)] = {1.f, 1.f, 1.f, 1.f, 1.f}; for (Hushed& D : Ducks) { for (int K = 0; K < int(EBus::Count); ++K) To[K] = std::min(To[K], D.To[K]); D.Left -= World; } Ducks.erase(std::remove_if(Ducks.begin(), Ducks.end(), [](const Hushed& D) { return D.Left <= 0.f; }), Ducks.end()); for (int K = 0; K < int(EBus::Count); ++K) Ducked[K] = Near(Ducked[K], To[K], World, To[K] > Ducked[K] ? 0.22f : 0.035f);
		const float X = Clip((0.4f - Health) / 0.4f); Dulled = Near(Dulled, 20000.f * std::pow(1300.f / 20000.f, X), World, 0.12f); if (!bHeld && Health < 0.36f && Health > 0.f && Clock > BeatAt) { Play(ESound::Heart, nullptr, {std::min(1.1f, 0.45f + (0.36f - Health) * 1.5f)}); BeatAt = Clock + 0.5 + double(Health) * 1.3; }
		for (Slot& S : Slots) {
			if (!S.bOn) continue; const float T = S.bMenu ? Menu : World; if (S.Wait > 0.f) { S.Wait -= T; if (S.Wait > 0.f) { S.Volume = 0.f; continue; } } else S.Age += T; if (S.bLoop && !S.bLeaving && (S.Life -= T) < 0.f) Leave(S, 0.25f); if ((!S.bLoop || S.bLeaving) && (!S.bNew || S.Age > 0.2f)) { /* its clock runs from the moment Unreal has begun it: a tick is shorter than one picture of the game and was never heard */ S.Left -= T; if (S.Left <= 0.f) { S.bOn = false; continue; } }
			if (S.bLeaving) S.Fade = Near(S.Fade, 0.f, T, S.FadeIn); S.Now = S.bLoop ? Near(S.Now, S.Level, T, std::max(0.001f, S.Glide)) : S.Level; S.Pitch = Near(S.Pitch, S.PitchTo, T, S.Bend); float G = 1.f, F = 20000.f; if (S.bPlaced) { const float D = Dist(S.At); if ((S.WallAt -= T) <= 0.f) { S.Walls = D > 0.5f ? Walls(Ear.X, Ear.Y, S.At.X, S.At.Y) : 0; S.WallAt = 0.12f; } G = Path(D, S.Walls, S.Reach); F = 19000.f / (1.f + float(S.Walls) * 2.3f) / (1.f + D / 60.f); }
			F = std::min(F, S.Dull); if (S.Bus != EBus::Voice && S.Bus != EBus::Menu) F = std::min(F, Dulled); S.Low = S.bNew ? F : Near(S.Low, F, T, 0.05f); S.Volume = S.Now * S.Fade * G * BusLevel(S.Bus);
		}
	}

private:
	struct Hushed { float To[int(EBus::Count)]; float Left; }; struct Mouth { float Left = 0.f; int Prio = 0; }; struct Asked { int Line = -1, Prio = 0; bool bPlaced = false; Spot At; int Follow = -1; float Still = 0.f; std::string Both; };
	std::vector<Hushed> Ducks; float Ducked[int(EBus::Count)] = {1.f, 1.f, 1.f, 1.f, 1.f}, Dulled = 20000.f; int LastTake[int(ESound::Count)] = {}, Drilling = 0, NextTail = 1000; uint32_t Seed = 77u; double BeatAt = 0.0; std::unordered_map<int, int> Tails; Mouth Mouths[int(ESide::Count)]; Asked Waiting[int(ESide::Count)]; std::unordered_map<std::string, double> HeardUse; std::vector<double> Heard = std::vector<double>(std::size(Lines), -900.0);

	static int Clip4(int V) { return V < 0 ? 0 : V > 3 ? 3 : V; } static bool Is(const char* A, const char* B) { return std::strcmp(A, B) == 0; } static float Near(float V, float To, float T, float Tau) { return Tau <= 0.f ? To : To + (V - To) * std::exp(-T / Tau); }
	static float Path(float D, int W, float Reach) { return Reach / std::max(Reach, D) * std::pow(0.72f, float(W)); }
	Slot* Room_(float Rank) { Slot* Weak = nullptr; for (Slot& S : Slots) { if (!S.bOn) return &S; if (S.Line < 0 && (!Weak || S.Rank - (S.bLeaving ? 5.f : 0.f) < Weak->Rank - (Weak->bLeaving ? 5.f : 0.f))) Weak = &S; } if (!Weak || Weak->Rank - (Weak->bLeaving ? 5.f : 0.f) >= Rank) return nullptr; ++Cut_; return Weak; }
	bool Free(ESide S) const { if (Mouths[int(S)].Left > 0.f) return false; int N = 0; for (const Mouth& M : Mouths) N += M.Left > 0.25f; return N < 2; } // two sides may talk at once, a third waits
	void Begin_(ESide S, const Asked& A) {
		const LineRow& L = Lines[A.Line]; Heard[size_t(A.Line)] = HeardUse[A.Both] = Clock; Mouths[int(S)] = {L.Length + 0.15f, A.Prio}; Said.push_back({A.Both.starts_with("cop:") ? "Policeman" : L.Name, L.Text, L.Length}); // the watchman lent them a line, not his name
		if (L.bRecorded) { const bool bHorn = S == ESide::Horn && std::strncmp(L.Id, "sergeant", 8) == 0; if (Slot* V = Room_(20.f)) { *V = Slot{}; V->bOn = V->bNew = true; V->Line = A.Line; V->bPlaced = A.bPlaced; V->At = A.At; if (A.Follow >= 0) V->At.Z = 1.6f; V->Follow = A.Follow; V->Bus = EBus::Voice; V->Level = L.Gain; V->Reach = bHorn ? 16.f : L.Priority > 2 ? 6.f : 3.2f; V->Rank = 20.f; V->Room = bHorn ? 0.6f : 0.22f; V->Left = L.Length + 0.12f; V->WallAt = -1.f; ++Played; } if (L.Priority > 1) Hush(L.Priority > 3 ? 0.5f : 0.62f, 0.62f, L.Priority > 3 ? 0.78f : 0.9f, L.Length); }
		else if (S == ESide::Law && A.Prio > 2) Play(ESound::PoliceWhistle, A.bPlaced ? &A.At : nullptr, {0.7f});
	}
};
} // namespace nra
