// Night Deposit core: gadgets, what they do to the world, and how they set each other off.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <map>
#include <vector>

namespace nr {

enum class EGadget : uint8_t { Tripwire, NoiseMaker, Smoke, Decoy, Magnet, FuseJumper, SleepGas, SpringTrap, Count };

struct Pt {
	float X = 0.f, Y = 0.f;
	float Dist(const Pt& O) const { return std::hypot(X - O.X, Y - O.Y); }
};

inline float SegmentDistance(const Pt& P, const Pt& A, const Pt& B) {
	const float Dx = B.X - A.X, Dy = B.Y - A.Y, L2 = Dx * Dx + Dy * Dy;
	const float T = L2 <= 0.f ? 0.f : std::clamp(((P.X - A.X) * Dx + (P.Y - A.Y) * Dy) / L2, 0.f, 1.f);
	return P.Dist(Pt{A.X + T * Dx, A.Y + T * Dy});
}

struct Placed {
	int Id = 0;
	EGadget Type = EGadget::Tripwire;
	Pt At;
	int LinkedTo = 0;  // a tripwire can pull the pin of another gadget
	int Circuit = 0;   // fuse jumper only
	bool bSpent = false;
};

struct Foe {
	int Id = 0;
	Pt At;
	int Circuit = 0;        // the fuse box this guard is responsible for
	bool bMask = false;     // learned about gas
	bool bChecksWires = false;
	bool bIgnoresNoise = false;
	bool bDown = false;
	bool bHasTarget = false;
	Pt Target;
};

enum class EHappening : uint8_t { Fired, LightsOut, Lured, FoeDown, WireFound, SmokeUp, Pulled, Wasted };
struct Happening { EHappening What; int Gadget; int Foe; };

class GadgetWorld {
public:
	std::map<int, Placed> Gadgets;
	std::map<int, Foe> Foes;
	std::map<int, Pt> FuseBoxes;       // circuit -> position
	std::map<int, bool> DarkCircuits;
	std::vector<Happening> Log;

	int Place(EGadget Type, Pt At, int LinkedTo = 0, int Circuit = 0) {
		const int Id = ++NextId;
		Gadgets[Id] = Placed{Id, Type, At, LinkedTo, Circuit, false};
		return Id;
	}
	void Trigger(int Id) { Queue.push_back(Id); Drain(); }

	// Walk guards toward whatever caught their attention, springing anything in the way.
	// Split into short steps so a slow frame can never carry a guard past a wire.
	void Step(float Dt, float Speed = 1.6f) {
		constexpr float MaxStep = 0.1f;
		for (Dt = std::min(Dt, 30.f); Dt > 0.f; Dt -= MaxStep) SubStep(std::min(Dt, MaxStep), Speed);
	}

private:
	void SubStep(float Dt, float Speed) {
		for (auto& Pair : Foes) {
			Foe& F = Pair.second;
			if (F.bDown || !F.bHasTarget) continue;
			const Pt From = F.At;
			const float D = From.Dist(F.Target), Move = Speed * Dt;
			if (D <= Move) { F.At = F.Target; F.bHasTarget = false; }
			else { F.At.X += (F.Target.X - From.X) / D * Move; F.At.Y += (F.Target.Y - From.Y) / D * Move; }
			Cross(F, From);
		}
		Drain();
	}

	int NextId = 0;
	std::deque<int> Queue;

	void Note(EHappening W, int G, int F = 0) { Log.push_back(Happening{W, G, F}); }
	void Down(Foe& F, int G) { F.bDown = true; F.bHasTarget = false; Note(EHappening::FoeDown, G, F.Id); }
	void Lure(Pt To, float Radius, int G) {
		bool bAny = false;
		for (auto& P : Foes) {
			Foe& F = P.second;
			if (F.bDown || F.bIgnoresNoise || F.At.Dist(To) > Radius) continue;
			F.Target = To; F.bHasTarget = true; bAny = true;
			Note(EHappening::Lured, G, F.Id);
		}
		if (!bAny) Note(EHappening::Wasted, G);
	}
	void Cross(Foe& F, Pt From) {
		for (auto& P : Gadgets) {
			Placed& G = P.second;
			if (F.bDown) return;
			if (G.bSpent || (G.Type != EGadget::Tripwire && G.Type != EGadget::SpringTrap)) continue;
			if (SegmentDistance(G.At, From, F.At) > 0.6f) continue;
			if (F.bChecksWires) { G.bSpent = true; Note(EHappening::WireFound, G.Id, F.Id); continue; }
			if (G.Type == EGadget::SpringTrap) { G.bSpent = true; Note(EHappening::Fired, G.Id, F.Id); Down(F, G.Id); }
			else Queue.push_back(G.Id);
		}
	}
	void Drain() { // each gadget fires once, so even a loop of linked wires always ends
		while (!Queue.empty()) {
			const int Id = Queue.front(); Queue.pop_front();
			auto It = Gadgets.find(Id);
			if (It == Gadgets.end() || It->second.bSpent) continue;
			It->second.bSpent = true;
			Note(EHappening::Fired, Id);
			Fire(It->second);
		}
	}
	void Fire(const Placed& G) {
		switch (G.Type) {
		case EGadget::Tripwire:
			if (G.LinkedTo) Queue.push_back(G.LinkedTo);
			else for (auto& P : Foes) // unlinked, it simply takes someone's feet away
				if (!P.second.bDown && P.second.At.Dist(G.At) < 2.f) { Down(P.second, G.Id); break; }
			break;
		case EGadget::NoiseMaker: Lure(G.At, 18.f, G.Id); break;
		case EGadget::Decoy: Lure(G.At, 11.f, G.Id); break;
		case EGadget::Smoke: Note(EHappening::SmokeUp, G.Id); break;
		case EGadget::FuseJumper: {
			DarkCircuits[G.Circuit] = true;
			Note(EHappening::LightsOut, G.Id);
			auto Box = FuseBoxes.find(G.Circuit);
			if (Box == FuseBoxes.end()) break;
			Foe* Best = nullptr; // the nearest responsible guard goes to look
			for (auto& P : Foes) {
				Foe& F = P.second;
				if (F.bDown || F.Circuit != G.Circuit) continue;
				if (!Best || F.At.Dist(Box->second) < Best->At.Dist(Box->second)) Best = &F;
			}
			if (Best) { Best->Target = Box->second; Best->bHasTarget = true; Note(EHappening::Lured, G.Id, Best->Id); }
			break;
		}
		case EGadget::SleepGas:
			for (auto& P : Foes)
				if (!P.second.bDown && !P.second.bMask && P.second.At.Dist(G.At) <= 3.5f) Down(P.second, G.Id);
			break;
		case EGadget::Magnet: // drags metal parts: springs traps and wires close by
			Note(EHappening::Pulled, G.Id);
			for (auto& P : Gadgets)
				if (!P.second.bSpent && P.second.At.Dist(G.At) <= 5.f &&
					(P.second.Type == EGadget::Tripwire || P.second.Type == EGadget::SpringTrap)) Queue.push_back(P.first);
			break;
		case EGadget::SpringTrap:
			for (auto& P : Foes)
				if (!P.second.bDown && P.second.At.Dist(G.At) <= 1.f) { Down(P.second, G.Id); break; }
			break;
		default: break;
		}
	}
};

} // namespace nr
