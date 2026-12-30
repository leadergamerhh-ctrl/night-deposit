// Night Deposit core: who knows what about the thief, and how it spreads.
// Engine-free on purpose so it can be tested without Unreal.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace nr {

enum class EFact : uint8_t {
	EntryDoor, EntrySkylight, EntrySewer, EntryWindow,
	UsedTripwire, UsedNoise, UsedSmoke, UsedDecoy, UsedMagnet, UsedFuse, UsedGas, UsedSpring,
	SawFace, HeardGunfire,
	EntryFront, UsedDrill, CutPower, CutLine, WentLoud, SawCar, Count // new facts go last: saves store the numbers
};

struct Rumour {
	EFact Fact = EFact::EntryDoor;
	float Confidence = 1.f; // fades with time and with every retelling
	int Hops = 0;           // 0 = saw it personally
	int HeistId = 0;
};

struct Citizen {
	int Id = 0;
	int Venue = -1;         // building they protect, -1 for bystanders
	int PhoneLine = -1;     // -1 = no phone within reach
	bool bSilenced = false; // unconscious, bribed or gone: neither tells nor listens
	std::map<EFact, Rumour> Knows;
};

enum class ECounter : uint8_t {
	GuardedDoors, LockedSkylights, WeldedGrates, BarredWindows,
	WireChecks, IgnoresNoise, GasMasks, SpareFuses, PairedPatrols, WantedPosters, ArmedGuards,
	SteelShutter, BatteryBell, Sergeant, Roadblock, ReinforcedSafe
};

class GossipNet {
public:
	static constexpr float RetellFactor = 0.8f;
	static constexpr float MinConfidence = 0.2f;
	static constexpr float ActOnConfidence = 0.35f;

	Citizen& Add(int Id, int Venue = -1, int PhoneLine = -1) {
		Citizen& C = People[Id];
		C.Id = Id; C.Venue = Venue; C.PhoneLine = PhoneLine;
		return C;
	}
	Citizen* Find(int Id) {
		auto It = People.find(Id);
		return It == People.end() ? nullptr : &It->second;
	}
	const std::map<int, Citizen>& All() const { return People; }

	void Witness(int Id, EFact Fact, int HeistId, float Confidence = 1.f) {
		Citizen* C = Find(Id);
		if (!C || C->bSilenced) return;
		Learn(*C, Rumour{Fact, std::clamp(Confidence, 0.f, 1.f), 0, HeistId});
	}
	// Two people physically together. Returns how many rumours were news to somebody.
	int Meet(int A, int B) {
		Citizen* CA = Find(A); Citizen* CB = Find(B);
		if (!CA || !CB || CA == CB || CA->bSilenced || CB->bSilenced) return 0;
		const auto FromA = CA->Knows; // snapshot: a rumour cannot bounce straight back
		return Tell(FromA, *CB) + Tell(CB->Knows, *CA);
	}
	// Works only while both ends of the call have a live line.
	int Phone(int From, int To) {
		Citizen* A = Find(From); Citizen* B = Find(To);
		if (!A || !B || !LineUp(A->PhoneLine) || !LineUp(B->PhoneLine)) return 0;
		return Meet(From, To);
	}
	void CutLine(int Line, float Hours = 30.f) { DeadLines[Line] = Hours; } // until somebody repairs it
	void RepairLine(int Line) { DeadLines.erase(Line); }
	bool LineUp(int Line) const { return Line >= 0 && !DeadLines.count(Line); }

	void Silence(int Id, bool bOn = true) { if (Citizen* C = Find(Id)) C->bSilenced = bOn; }

	// People forget: confidence halves every HalfLife hours.
	void PassTime(float Hours, float HalfLife = 72.f) {
		const float K = std::exp2(-Hours / HalfLife);
		for (auto It = DeadLines.begin(); It != DeadLines.end();) { if ((It->second -= Hours) <= 0.f) It = DeadLines.erase(It); else ++It; }
		for (auto& P : People)
			for (auto It = P.second.Knows.begin(); It != P.second.Knows.end();) {
				It->second.Confidence *= K;
				if (It->second.Confidence < MinConfidence) It = P.second.Knows.erase(It); else ++It;
			}
	}

	float VenueBelief(int Venue, EFact Fact) const {
		float Best = 0.f;
		for (const auto& P : People) {
			if (P.second.Venue != Venue || P.second.bSilenced) continue;
			auto It = P.second.Knows.find(Fact);
			if (It != P.second.Knows.end()) Best = std::max(Best, It->second.Confidence);
		}
		return Best;
	}
	// How a venue prepares, based only on what its own staff have been told.
	std::set<ECounter> Counters(int Venue) const {
		static const std::pair<EFact, ECounter> Table[] = {
			{EFact::EntryDoor, ECounter::GuardedDoors}, {EFact::EntrySkylight, ECounter::LockedSkylights},
			{EFact::EntrySewer, ECounter::WeldedGrates}, {EFact::EntryWindow, ECounter::BarredWindows},
			{EFact::UsedTripwire, ECounter::WireChecks}, {EFact::UsedSpring, ECounter::WireChecks},
			{EFact::UsedNoise, ECounter::IgnoresNoise}, {EFact::UsedDecoy, ECounter::IgnoresNoise},
			{EFact::UsedGas, ECounter::GasMasks}, {EFact::UsedSmoke, ECounter::PairedPatrols},
			{EFact::UsedMagnet, ECounter::PairedPatrols}, {EFact::UsedFuse, ECounter::SpareFuses},
			{EFact::SawFace, ECounter::WantedPosters}, {EFact::HeardGunfire, ECounter::ArmedGuards},
			{EFact::EntryFront, ECounter::SteelShutter}, {EFact::CutPower, ECounter::BatteryBell}, {EFact::CutLine, ECounter::BatteryBell},
			{EFact::WentLoud, ECounter::Sergeant}, {EFact::SawCar, ECounter::Roadblock}, {EFact::UsedDrill, ECounter::ReinforcedSafe}};
		std::set<ECounter> Out;
		for (const auto& Row : Table)
			if (VenueBelief(Venue, Row.first) >= ActOnConfidence) Out.insert(Row.second);
		return Out;
	}

private:
	static bool Learn(Citizen& C, const Rumour& R) {
		if (R.Confidence < MinConfidence) return false;
		auto It = C.Knows.find(R.Fact);
		if (It == C.Knows.end()) { C.Knows[R.Fact] = R; return true; }
		if (R.Confidence > It->second.Confidence) It->second = R;
		return false;
	}
	static int Tell(const std::map<EFact, Rumour>& Facts, Citizen& To) {
		int News = 0;
		for (const auto& F : Facts) {
			Rumour R = F.second;
			R.Confidence *= RetellFactor;
			R.Hops++;
			News += Learn(To, R) ? 1 : 0;
		}
		return News;
	}
	std::map<int, Citizen> People;
	std::map<int, float> DeadLines; // hours until it works again
};

} // namespace nr
