// The whole game in Unreal, the part without Unreal in it: what the crew keeps between nights, and the same as text for the save file (NRSaveFile.h carries it).
// The first line names the version, the last one is a check sum. Version 3 is phase 4, step 2 (Docs/PHASE4_STEP2.md, section 8). Version 2 is read as it was and becomes version 3 with the next write: nothing he had is lost or locked.
#pragma once
#include "Trial/NRTrialRules.h"
#include "Game/NRGameOptions.h"

namespace nrg {

struct Profile : nr::Career { // what the crew owns. The money, the guns, the parts, his name and the bond are in nr::Career
	int Cash = 0, Jobs = 0, Best = 0; std::vector<int> Finds; bool bPage = false; float Hour = 22.f; int Days = 1; uint32_t Films = 0, Coming = 0; int Prepared = -1; // Cash: dirty and clean together, only to be shown; Count() makes it. Coming: the seed of the coming night, 0 none yet: who looks around by day sees the shop of this very night. Prepared: how the shop was guarded when he last stood before it, bits of nr::ECounter, -1 never. Hour, Days: the clock of the city, NRDay.h. Films: the cinematic sequences he has seen, bits of nr::EScene. Guns: nr::EGun. Tricks: number of the bit in nr::ETrick. bPage: the ledger page was found once
	int Lent = -1;                 // the gun the seller lets him try in the lane at home, -1 none
	std::string City;              // what Memory::Save made
	Profile() { Count(); }
	bool Owns(int Gun) const { return std::find(Guns.begin(), Guns.end(), Gun) != Guns.end(); } bool Knows(int Trick) const { return std::find(Tricks.begin(), Tricks.end(), Trick) != Tricks.end(); }
	bool Has(int Code) const { return std::find(Own.begin(), Own.end(), Code) != Own.end(); } // a part, nr::PartCode
	void Count() { Cash = Dirty + Clean; }
	void Tidy() { nr::Tidy(*this); constexpr int Most = 99999999; for (int* V : {&Jobs, &Best}) *V = std::clamp(*V, 0, Most); if (Lent <= 0 || Lent >= nr::GunCount || Owns(Lent)) Lent = -1; Count(); } // nonsense from a file becomes something that can be
	std::string Write() const; bool Read(const std::string& Text); // false when the text was damaged: then nothing is changed
	static bool Old(const std::string& Text) { return Text.rfind("nickelrain 2\n", 0) == 0; } // written before phase 4, step 2
};

inline uint32_t Sum_(const std::string& S) { uint32_t H = 7; for (char C : S) H = H * 31u + uint8_t(C); return H; } // finds damage, not cheats
template <class T> std::string Row_(const T* V, size_t N) { std::string S; for (size_t K = 0; K < N; ++K) S += (K ? "," : "") + std::to_string(int(V[K])); return S; }
inline void Row_(const std::string& S, int* V, size_t N, int Low, int High) { std::stringstream I(S); std::string W; for (size_t K = 0; K < N && std::getline(I, W, ','); ++K) V[K] = std::clamp(std::atoi(W.c_str()), Low, High); } // what is missing keeps its value
inline std::string Profile::Write() const {
	std::ostringstream S; S.imbue(std::locale::classic()); const auto L = [&](const char* N, const auto& V) { S << N << '=' << V << '\n'; }; S << "nickelrain 3\n";
	L("dirty", Dirty); L("clean", Clean); L("carried", Carried); L("tin", Tin); L("risk", Risk); L("name", Name); L("bond", Row_(Bond, 3)); L("split", int(Split)); L("goals", Row_(Goal, 3)); L("grades", Row_(Grades, std::size(Grades)));
	L("guns", List_(Guns)); L("own", List_(Own)); { std::string F; for (const nr::Fit& Q : Fits) { F += F.empty() ? "" : ","; for (int K : Q.Kind) F += char('0' + K); } L("fit", F); } { int U[nr::GunCount]; for (int K = 0; K < nr::GunCount; ++K) U[K] = int(std::lround(Used[K] * 100.f)); L("used", Row_(U, nr::GunCount)); }
	L("scrap", Scrap); L("things", CarParts | DrillParts << 4 | (Vests >> 1 & 7u) << 8 | uint32_t(bBigBag) << 12); L("on", CarOn | DrillOn << 4 | uint32_t(VestOn) << 8); L("gone", Gone); L("home", Home); L("business", Business); { const int W[2] = {Wanted, WantedLast}; L("wanted", Row_(W, 2)); } L("sold", Row_(&Sold[0][0], 6));
	L("dry", Dry); L("bad", Bad); L("seen", Shops); { const int R[2] = {RobbedNight, int(Robbed)}; L("robbed", Row_(R, 2)); } L("tried", Tried); L("wear", Row_(Wear, 3)); L("bribe", int(Bribe)); L("lent", Lent);
	L("jobs", Jobs); L("best", Best); L("tricks", List_(Tricks)); L("finds", List_(Finds)); L("page", int(bPage)); L("minutes", int(Hour * 60.f)); L("days", Days); L("films", Films); L("coming", Coming); L("prepared", Prepared); S << "city=" << City.size() << '\n' << City << '\n';
	const std::string T = S.str(); return T + "sum=" + std::to_string(Sum_(T)) + "\n";
}
inline bool Profile::Read(const std::string& Text) {
	const bool bOld = Old(Text); const size_t E = Text.rfind("sum="); if ((!bOld && Text.rfind("nickelrain 3\n", 0) != 0) || E == std::string::npos || std::strtoul(Text.c_str() + E + 4, nullptr, 10) != Sum_(Text.substr(0, E))) return false;
	Profile P; size_t At = 13; while (At < E) { const size_t Q = Text.find('\n', At); if (Q == std::string::npos || Q > E) return false; const std::string L = Text.substr(At, Q - At); At = Q + 1; const size_t I = L.find('='); if (I == std::string::npos) continue; const std::string N = L.substr(0, I), V = L.substr(I + 1); const int Z = std::atoi(V.c_str()), K = std::max(0, Z); int R[8] = {};
		if (N == "cash") P.Cash = K; else if (N == "jobs") P.Jobs = K; else if (N == "best") P.Best = K; else if (N == "guns") P.Guns = List_(V, nr::GunCount - 1, size_t(nr::GunCount)); else if (N == "tricks") P.Tricks = List_(V, 7, 8); else if (N == "finds") P.Finds = List_(V, 63, 64); else if (N == "page") P.bPage = K > 0; else if (N == "minutes") P.Hour = float(std::min(K, 1439)) / 60.f; else if (N == "days") P.Days = std::max(1, K); else if (N == "films") P.Films = uint32_t(K); else if (N == "coming") P.Coming = uint32_t(K); else if (N == "prepared") P.Prepared = std::max(-1, Z);
		else if (N == "city") { if (At + size_t(K) > E) return false; P.City = Text.substr(At, size_t(K)); At += size_t(K) + 1; }
		else if (bOld) continue;
		else if (N == "dirty") P.Dirty = K; else if (N == "clean") P.Clean = K; else if (N == "carried") P.Carried = K; else if (N == "tin") P.Tin = K; else if (N == "risk") P.Risk = K; else if (N == "name") P.Name = K; else if (N == "bond") Row_(V, P.Bond, 3, -20, 100); else if (N == "split") P.Split = nr::ESplit(std::min(K, 2)); else if (N == "goals") Row_(V, P.Goal, 3, -1, int(nr::EFeat::Count) - 1); else if (N == "grades") Row_(V, P.Grades, std::size(P.Grades), 0, 3);
		else if (N == "own") P.Own = List_(V, nr::PartCode(nr::GunCount - 1, nr::FitSlots - 1, 2), 80); else if (N == "fit") { size_t A = 0; for (int G = 0; G < nr::GunCount; ++G, ++A) for (int S = 0; S < nr::FitSlots && A < V.size() && V[A] != ','; ++S, ++A) P.Fits[G].Kind[S] = V[A] >= '0' && V[A] < '0' + nr::FitKinds ? uint8_t(V[A] - '0') : uint8_t(0); } else if (N == "used") { int U[nr::GunCount] = {}; Row_(V, U, nr::GunCount, 0, 999999); for (int G = 0; G < nr::GunCount; ++G) P.Used[G] = float(U[G]) / 100.f; }
		else if (N == "scrap") P.Scrap = K; else if (N == "things") { P.CarParts = uint32_t(K) & 15u; P.DrillParts = uint32_t(K) >> 4 & 7u; P.Vests = (uint32_t(K) >> 8 & 7u) << 1; P.bBigBag = K >> 12 & 1; } else if (N == "on") { P.CarOn = uint32_t(K) & 15u; P.DrillOn = uint32_t(K) >> 4 & 7u; P.VestOn = nr::EVest(K >> 8 & 3); } else if (N == "gone") P.Gone = Z; else if (N == "home") P.Home = K; else if (N == "business") P.Business = uint32_t(K);
		else if (N == "wanted") { Row_(V, R, 2, 0, 9); P.Wanted = R[0]; P.WantedLast = R[1]; } else if (N == "sold") Row_(V, &P.Sold[0][0], 6, 0, 99); else if (N == "dry") P.Dry = K; else if (N == "bad") P.Bad = K; else if (N == "seen") P.Shops = uint32_t(K); else if (N == "robbed") { R[0] = -1; Row_(V, R, 2, -1, 999999); P.RobbedNight = R[0]; P.Robbed = uint32_t(std::max(0, R[1])); } else if (N == "tried") P.Tried = uint32_t(K); else if (N == "wear") Row_(V, P.Wear, 3, 0, 2); else if (N == "bribe") P.Bribe = nr::EBribe(std::min(K, int(nr::EBribe::Count) - 1)); else if (N == "lent") P.Lent = Z; }
	if (bOld) static_cast<nr::Career&>(P) = nr::FromVersion2(P.Cash, P.Jobs, P.Guns, P.Tricks); // once: what he had becomes clean money, and for every job he played he has a name
	P.Tidy(); *this = P; return true;
}

} // namespace nrg
