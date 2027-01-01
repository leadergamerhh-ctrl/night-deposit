// The whole game in Unreal, the part without Unreal in it: what the crew keeps between nights, and the same as text for the save file (NRSaveFile.h carries it).
// The first line names the version, the last one is a check sum. Version 3 of phase 4, step 2 comes with nr::Career (Core/NRClimb.h); how is in Docs/PHASE4_STEP2.md, section 8.
#pragma once
#include "Game/NRGameOptions.h"

namespace nrg {

struct Profile { // what the crew owns
	int Cash = 0, Jobs = 0, Best = 0; std::vector<int> Guns{0, 1}, Tricks, Finds; bool bPage = false; float Hour = 22.f; int Days = 1; uint32_t Films = 0, Coming = 0; int Prepared = -1; // Coming: the seed of the coming night, 0 none yet: who looks around by day sees the shop of this very night. Prepared: how the shop was guarded when he last stood before it, bits of nr::ECounter, -1 never. Hour, Days: the clock of the city, NRDay.h. Films: the cinematic sequences he has seen, bits of nr::EScene. Guns: nr::EGun. Tricks: number of the bit in nr::ETrick. bPage: the ledger page was found once
	std::string City;              // what Memory::Save made
	bool Owns(int Gun) const { return std::find(Guns.begin(), Guns.end(), Gun) != Guns.end(); } bool Knows(int Trick) const { return std::find(Tricks.begin(), Tricks.end(), Trick) != Tricks.end(); }
	std::string Write() const; bool Read(const std::string& Text); // false when the text was damaged: then nothing is changed
};

inline uint32_t Sum_(const std::string& S) { uint32_t H = 7; for (char C : S) H = H * 31u + uint8_t(C); return H; } // finds damage, not cheats
inline std::string Profile::Write() const { std::string S = "nickelrain 2\ncash=" + std::to_string(Cash) + "\njobs=" + std::to_string(Jobs) + "\nbest=" + std::to_string(Best) + "\nguns=" + List_(Guns) + "\ntricks=" + List_(Tricks) + "\nfinds=" + List_(Finds) + "\npage=" + (bPage ? "1" : "0") + "\nminutes=" + std::to_string(int(Hour * 60.f)) + "\ndays=" + std::to_string(Days) + "\nfilms=" + std::to_string(Films) + "\ncoming=" + std::to_string(Coming) + "\nprepared=" + std::to_string(Prepared) + "\ncity=" + std::to_string(City.size()) + "\n" + City + "\n"; return S + "sum=" + std::to_string(Sum_(S)) + "\n"; }
inline bool Profile::Read(const std::string& Text) {
	const size_t E = Text.rfind("sum="); if (Text.rfind("nickelrain 2\n", 0) != 0 || E == std::string::npos || std::strtoul(Text.c_str() + E + 4, nullptr, 10) != Sum_(Text.substr(0, E))) return false;
	Profile P; size_t At = 13; while (At < E) { const size_t Q = Text.find('\n', At); if (Q == std::string::npos || Q > E) return false; const std::string L = Text.substr(At, Q - At); At = Q + 1; const size_t I = L.find('='); if (I == std::string::npos) continue; const std::string N = L.substr(0, I), V = L.substr(I + 1); const int K = std::max(0, std::atoi(V.c_str()));
		if (N == "cash") P.Cash = K; else if (N == "jobs") P.Jobs = K; else if (N == "best") P.Best = K; else if (N == "guns") P.Guns = List_(V, int(nr::EGun::Count) - 1, size_t(nr::EGun::Count)); else if (N == "tricks") P.Tricks = List_(V, 7, 8); else if (N == "finds") P.Finds = List_(V, 63, 64); else if (N == "page") P.bPage = K > 0; else if (N == "minutes") P.Hour = float(std::min(K, 1439)) / 60.f; else if (N == "days") P.Days = std::max(1, K); else if (N == "films") P.Films = uint32_t(K); else if (N == "coming") P.Coming = uint32_t(K); else if (N == "prepared") P.Prepared = std::max(-1, std::atoi(V.c_str())); else if (N == "city") { if (At + size_t(K) > E) return false; P.City = Text.substr(At, size_t(K)); At += size_t(K) + 1; } }
	*this = P; return true;
}

} // namespace nrg
