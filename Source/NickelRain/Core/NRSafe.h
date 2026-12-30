// Night Deposit core: a mechanical combination lock you crack by ear.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace nr {

class SafeLock {
public:
	static constexpr int Numbers = 100;
	enum class EEvent { None, Tick, Gate, Slip, Open };

	explicit SafeLock(std::vector<int> InCombo = {}, int InTolerance = 0)
		: Combo(std::move(InCombo)), Tolerance(InTolerance) {}

	// Turn one notch: +1 clockwise, -1 counter-clockwise.
	// The first number is dialled clockwise, the next counter-clockwise, and so on.
	EEvent Turn(int Dir) {
		if (bOpen || Dir == 0 || Combo.empty()) return EEvent::None;
		Dir = Dir > 0 ? 1 : -1;
		EEvent Out = EEvent::Tick;
		if (Dir != LastDir) {
			if (LastDir != 0) Out = Reverse();
			LastDir = Dir;
		}
		Position = (Position + Dir + Numbers) % Numbers;
		if (Out == EEvent::Open || Out == EEvent::Slip) return Out;
		return (Dir == WantedDir() && OnGate()) ? EEvent::Gate : Out;
	}
	// Pull the handle: accepts the last number without another turn.
	bool TryHandle() {
		if (!bOpen && Stage == int(Combo.size()) - 1 && LastDir == WantedDir() && OnGate()) bOpen = true;
		return bOpen;
	}
	// 0..1 cue for sound and vibration: rises as the right number approaches in the right direction.
	float Whisper() const {
		if (bOpen || Combo.empty() || LastDir != WantedDir()) return 0.f;
		return std::max(0.f, 1.f - float(Gap()) / 8.f);
	}
	int At() const { return Position; }
	int Progress() const { return Stage; }
	bool IsOpen() const { return bOpen; }
	void Reset() { Stage = 0; LastDir = 0; }

private:
	int WantedDir() const { return Stage % 2 == 0 ? 1 : -1; }
	int Gap() const {
		const int D = std::abs(Position - Combo[size_t(Stage)]);
		return std::min(D, Numbers - D);
	}
	bool OnGate() const { return Gap() <= Tolerance; }
	EEvent Reverse() {
		if (LastDir != WantedDir()) { return EEvent::Tick; } // was already turning the idle way
		if (OnGate() && Stage < int(Combo.size()) - 1) { ++Stage; return EEvent::Tick; }
		const bool bLost = Stage > 0;
		Stage = 0;
		return bLost ? EEvent::Slip : EEvent::Tick;
	}
	std::vector<int> Combo;
	int Tolerance = 0, Position = 0, LastDir = 0, Stage = 0;
	bool bOpen = false;
};

} // namespace nr
