// Night Deposit core: versioned, checksummed save text. A damaged save is refused, never half-loaded.
#pragma once
#include <array>
#include <cstdint>
#include <locale>
#include <set>
#include <sstream>
#include <string>
#include "NRGadgets.h"
#include "NRGossip.h"

namespace nr {

struct SaveGame {
	int Cash = 0;
	int Defeats = 0;
	float Heat = 0.f;
	float Hour = 21.f;
	std::set<int> VaultsRobbed;
	std::array<int, size_t(EGadget::Count)> Stock{};
	std::array<int, size_t(EGadget::Count)> Level{};
	std::map<int, std::map<EFact, Rumour>> Memory; // citizen -> what they know
};

inline uint32_t Fnv1a(const std::string& S) {
	uint32_t H = 2166136261u;
	for (char C : S) { H ^= uint8_t(C); H *= 16777619u; }
	return H;
}

inline std::string WriteSave(const SaveGame& G) {
	std::ostringstream O;
	O.imbue(std::locale::classic());
	O.precision(9);
	O << G.Cash << ' ' << G.Defeats << ' ' << G.Heat << ' ' << G.Hour << '\n' << G.VaultsRobbed.size();
	for (int V : G.VaultsRobbed) O << ' ' << V;
	O << '\n';
	for (int S : G.Stock) O << S << ' ';
	for (int L : G.Level) O << L << ' ';
	O << '\n' << G.Memory.size() << '\n';
	for (const auto& M : G.Memory) {
		O << M.first << ' ' << M.second.size();
		for (const auto& R : M.second)
			O << ' ' << int(R.first) << ' ' << R.second.Confidence << ' ' << R.second.Hops << ' ' << R.second.HeistId;
		O << '\n';
	}
	const std::string Body = O.str();
	return "NICKELRAIN 1 " + std::to_string(Fnv1a(Body)) + "\n" + Body;
}

inline bool ReadSave(const std::string& Text, SaveGame& Out) {
	const size_t Line = Text.find('\n');
	if (Line == std::string::npos) return false;
	std::istringstream H(Text.substr(0, Line));
	std::string Magic; int Version = 0; uint32_t Sum = 0;
	if (!(H >> Magic >> Version >> Sum) || Magic != "NICKELRAIN" || Version != 1) return false;
	const std::string Body = Text.substr(Line + 1);
	if (Fnv1a(Body) != Sum) return false;
	std::istringstream I(Body);
	I.imbue(std::locale::classic());
	SaveGame G; size_t N = 0;
	if (!(I >> G.Cash >> G.Defeats >> G.Heat >> G.Hour >> N) || N > 64) return false;
	while (N--) { int V; if (!(I >> V)) return false; G.VaultsRobbed.insert(V); }
	for (int& S : G.Stock) if (!(I >> S)) return false;
	for (int& L : G.Level) if (!(I >> L)) return false;
	if (!(I >> N) || N > 100000) return false;
	while (N--) {
		int Id; size_t Count;
		if (!(I >> Id >> Count) || Count > size_t(EFact::Count)) return false;
		auto& M = G.Memory[Id];
		while (Count--) {
			int F; Rumour R;
			if (!(I >> F >> R.Confidence >> R.Hops >> R.HeistId) || F < 0 || F >= int(EFact::Count)) return false;
			R.Fact = EFact(F); M[R.Fact] = R;
		}
	}
	Out = G;
	return true;
}

} // namespace nr
