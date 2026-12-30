// Night Deposit core: how visible and audible the thief is, and how a guard's suspicion moves.
#pragma once
#include <algorithm>
#include <cstdint>

namespace nr {

struct Sight {
	float Distance = 0.f;  // metres
	float AngleDeg = 0.f;  // away from the guard's facing
	float Light = 1.f;     // 0 dark .. 1 fully lit
	bool bCrouched = false;
	bool bMoving = false;
	bool bBlocked = false; // wall or smoke in between
};

inline float Visibility(const Sight& S, float Range = 24.f, float HalfFov = 60.f) {
	if (S.bBlocked || S.Distance > Range || S.AngleDeg > HalfFov) return 0.f;
	const float Near = 1.f - S.Distance / Range;
	const float Centre = 1.f - 0.6f * (S.AngleDeg / HalfFov);
	float V = Near * Centre * (0.12f + 0.88f * std::clamp(S.Light, 0.f, 1.f));
	if (S.bCrouched) V *= 0.6f;
	if (S.bMoving) V *= 1.35f;
	if (S.Distance < 1.5f) V = std::max(V, 0.8f); // bumping into someone is never subtle
	return std::clamp(V, 0.f, 1.f);
}

// Loudness is the radius in metres at which a noise is just audible in the open.
inline float Audibility(float Loudness, float Distance, int Walls, float Rain) {
	const float Reach = Loudness * (1.f - 0.4f * std::clamp(Rain, 0.f, 1.f)) / (1.f + 0.7f * std::max(Walls, 0));
	return Reach <= 0.f ? 0.f : std::clamp(1.f - Distance / Reach, 0.f, 1.f);
}

enum class EMind : uint8_t { Calm, Curious, Searching, Alarmed };

class Suspicion {
public:
	float Level = 0.f;
	EMind Mind = EMind::Calm;

	void Tick(float Dt, float Seen, float Heard) {
		const float Push = Seen * 1.6f + Heard * 0.7f;
		if (Push > 0.02f) { Level = std::min(1.f, Level + Push * Dt); Quiet = 0.f; }
		else {
			Quiet += Dt;
			// a grace period first: guards do not shrug things off instantly
			if (Quiet > Grace()) Level = std::max(0.f, Level - 0.09f * Dt);
		}
		// Noise alone can start a search but never proves an intruder.
		if (Seen <= 0.02f && Mind != EMind::Alarmed) Level = std::min(Level, 0.95f);
		Update();
	}
	void Alarm() { Level = 1.f; Quiet = 0.f; Mind = EMind::Alarmed; }

private:
	float Quiet = 0.f;
	float Grace() const { return Mind == EMind::Alarmed ? 12.f : Mind == EMind::Searching ? 6.f : 2.f; }
	void Update() { // separate rise and fall thresholds stop flickering between states
		if (Level >= 1.f) Mind = EMind::Alarmed;
		else if (Mind == EMind::Alarmed) { if (Level < 0.75f) Mind = EMind::Searching; }
		else if (Level >= 0.6f) Mind = EMind::Searching;
		else if (Mind == EMind::Searching) { if (Level < 0.4f) Mind = EMind::Curious; }
		else if (Level >= 0.25f) Mind = EMind::Curious;
		else if (Level < 0.12f) Mind = EMind::Calm;
	}
};

} // namespace nr
