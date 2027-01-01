// Night Deposit core: hot streets and patrols that remember (Docs/PHASE4_STEP3.md, section 5). The seven roads are cut at the twelve crossings: 17 pieces, each with a heat from 0 to 100. 17 numbers, no search.
//   HotStreets S;   S.Tick(Day, Hour);   S.Add(Where, EHeat::SmallSeen);   if (S.Band(Where) >= EBand::Hot) ...   S.Rule(Where).KnowAt   everything that follows from it stands in BandRules
// The name Streets belongs to the map of the walkers in NRDrive.h. While a job or its hunt runs (bJob) Band and Rule say Calm everywhere: hot streets never touch a job.
#pragma once
#include "NRGadgets.h"
#include "NRDistrictMap.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace nr {

constexpr int StreetCount = 17, RowCount = 9; // 0 to 8 run west to east, three roads from south to north; 9 to 16 run south to north, four roads from west to east
constexpr const char* StreetNames[StreetCount] = {"Cannery Street, the west end", "Cannery Street by the pier", "Cannery Street, the east end", "Canal Street by the hardware shop", "Canal Street by the hotel", "Canal Street by the bank",
	"Chandler Street, the west end", "Chandler Street by the camera shop", "Chandler Street, the east end", "Quay Road below the ferry", "Quay Road by the garage", "Union Avenue by the pier", "Union Avenue by the radio mast", "Railway Avenue by the scrapyard", "Railway Avenue by the cafe", "Foundry Road behind the bank", "Foundry Road above the power house"};
constexpr int HotelStreet = 4;
struct StreetPiece { Pt A, B; bool bNorth; }; // from crossing to crossing, the middle of the road. bNorth: it runs south to north
constexpr StreetPiece PieceOf(int S) {
	const auto& R = district::Streets; if (S < 0 || S >= StreetCount) S = HotelStreet;
	if (S < RowCount) { const float Y = R[S / 3].A.Y; return {{R[3 + S % 3].A.X, Y}, {R[4 + S % 3].A.X, Y}, false}; }
	const int K = (S - RowCount) / 2, H = (S - RowCount) % 2; const float X = R[3 + K].A.X; return {{X, R[H].A.Y}, {X, R[H + 1].A.Y}, true};
}
inline int StreetOf(Pt P) { int Best = HotelStreet; float Near = 1e9f; for (int S = 0; S < StreetCount; ++S) { const StreetPiece Q = PieceOf(S); const float D = SegmentDistance(P, Q.A, Q.B); if (D < Near - 1e-3f) { Near = D; Best = S; } } return Best; } // the nearest piece; on a crossing the one that runs west to east

enum class EBand : uint8_t { Calm, Warm, Hot, Boiling, Count };
struct BandRule {
	float From; const char* Name; const char* Says; // Says: one line for the map
	int MoreMen; bool bPair, bDoorways, bSquadCar, bNotices, bShut; // MoreMen: on the beat here. bPair: two together. bDoorways: they look into doorways. bSquadCar: one stands at the curb without lights. bShut: the small places have their shutters down
	float KnowAt, Folk, SmallPay, TruckPay, BreakPay, Answer, Risk; // KnowAt: from so near they know a coat or a car. Folk: share of the walkers. Pay: share of what a robbery brings. Answer: seconds until one is there after a call, 0 as usual. Risk: so much more often somebody sees him, for bots
};
constexpr BandRule BandRules[] = {
	{0.f, "Calm", "Nobody thinks of you here.", 0, false, false, false, false, false, 0.f, 1.f, 1.f, 1.f, 1.f, 0.f, 1.f},
	{25.f, "Warm", "One more officer. He looks into doorways.", 1, false, true, false, false, false, 10.f, 1.f, 1.f, 1.f, 1.f, 0.f, 1.2f},
	{50.f, "Hot", "Two officers together, a car at the curb.", 1, true, true, true, true, false, 16.f, 2.f / 3.f, 0.75f, 0.75f, 0.75f, 10.f, 1.5f},
	{80.f, "Boiling", "Shutters down. Stay away tonight.", 1, true, true, true, true, true, 16.f, 2.f / 3.f, 0.f, 0.75f, 0.5f, 10.f, 2.f}};
constexpr EBand BandFor(float Heat) { int B = 0; while (B + 1 < int(EBand::Count) && Heat >= BandRules[B + 1].From) ++B; return EBand(B); }

enum class EHeat : uint8_t { Small, News, SmallSeen, NewsSeen, TruckSeen, SmallLoud, Break, Yard, BreakSeen, YardSeen, JobQuiet, JobLoud, CarStolen, OfficerHurt, HuntEnds, Count }; // one for each deed, never two: unseen, or seen, or loud with mask and gun. Yard: the scrapyard
constexpr float HeatAdds[] = {10.f, 5.f, 35.f, 25.f, 30.f, 40.f, 20.f, 15.f, 40.f, 35.f, 10.f, 25.f, 5.f, 30.f, 15.f};
static_assert(sizeof(BandRules) / sizeof(BandRules[0]) == size_t(EBand::Count) && sizeof(HeatAdds) / sizeof(HeatAdds[0]) == size_t(EHeat::Count));

constexpr int NightOf(int Day, float Hour) { const int N = Hour < 7.f ? Day - 1 : Day; return N < 1 ? 1 : N; } // the number of a night is the day on which it began. It changes at seven in the morning everywhere: the same as SpyNight in NRSpy.h, streets_tests compares them
constexpr int FivesOf(int Day, float Hour) { return Hour < 5.f ? Day - 1 : Day; } // how many five o'clocks have passed: then the streets cool

struct Sighting { int Which = -1, Street = -1; float Sure = 0.f; }; // Which: EDress of the coat, colour of the car (EAuto). Street: where it was seen last. Sure: 100, 34 less each night
struct BeatMan { int Man = 0, Street = -1; bool bSecond = false; }; // Man: 0 to 5, always the same face. Street -1: he goes round as today. bSecond: he walks beside the one before him
struct BeatPost { Pt At, Face{0.f, -1.f}; bool bStands = false; };

class HotStreets {
public:
	static constexpr float Cool = 25.f, Most = 100.f, Forget = 34.f, Beside = 8.6f, Curb = 4.8f, Step = 1.15f, Stop = 4.f, Between = 14.f, FromCorner = 13.f; // Beside: from the middle of a road to where one walks. Curb: to a parked car. Step, Stop, Between: pace, seconds and metres of a beat
	static constexpr int MostMen = 6, UsualMen = 2;
	float Heat[StreetCount] = {}; uint32_t Walked = 0; Sighting Coat, Car; // the save keeps these
	int Counted = -9999; bool bJob = false;   // Counted: the last five o'clock that has cooled. bJob: a job or its hunt runs
	int JobAt = -1, HuntAt = -1; float JobAdds = 0.f; // the street of tonight's job and what it has added there

	// Once a second is enough. Every five o'clock that has passed, awake, asleep or at work, cools all streets. Returns the streets whose band fell, as bits. The first call after a start or a loaded save only looks at the clock
	uint32_t Tick(int Day, float Hour) {
		const int N = FivesOf(Day, Hour); if (Counted == -9999 || N < Counted) { Counted = N; return 0; } uint32_t Fell = 0; if (N == Counted) return 0;
		const float Nights = float(std::min(N - Counted, 100)); Counted = N; Walked = 0; JobAt = HuntAt = -1;
		for (int S = 0; S < StreetCount; ++S) { const EBand Was = BandFor(Heat[S]); Heat[S] = std::max(0.f, Heat[S] - Cool * Nights); if (BandFor(Heat[S]) < Was) Fell |= 1u << S; }
		for (Sighting* Q : {&Coat, &Car}) if ((Q->Sure -= Forget * Nights) <= 0.f) *Q = Sighting();
		return Fell;
	}
	bool Add(Pt P, EHeat What) { return AddTo(StreetOf(P), What); } // true: the street has come into a higher band
	bool AddTo(int S, EHeat What) { // of a job only the job itself and the place where its hunt ends count, and both in the same street count once, the bigger of the two: a heist every night never makes a street hot
		const bool bWork = What == EHeat::JobQuiet || What == EHeat::JobLoud; if (S < 0 || S >= StreetCount || What >= EHeat::Count || (bJob && !bWork && What != EHeat::HuntEnds)) return false; float By = HeatAdds[size_t(What)];
		if (bWork || (bJob && What == EHeat::HuntEnds)) { if (JobAt == S || HuntAt == S) { const float Had = JobAdds; JobAdds = std::max(Had, By); By = JobAdds - Had; } else JobAdds = By; (bWork ? JobAt : HuntAt) = S; }
		const EBand Was = BandFor(Heat[S]); Heat[S] = std::min(Most, Heat[S] + By); return BandFor(Heat[S]) > Was;
	}
	EBand Shown(int S) const { return S < 0 || S >= StreetCount ? EBand::Calm : BandFor(Heat[S]); } // for the map, also while a job runs
	EBand BandOf(int S) const { return bJob ? EBand::Calm : Shown(S); }
	EBand Band(Pt P) const { return BandOf(StreetOf(P)); }
	const BandRule& Rule(Pt P) const { return BandRules[size_t(Band(P))]; }
	const BandRule& RuleOf(int S) const { return BandRules[size_t(BandOf(S))]; }
	int Hottest() const { int B = 0; for (int S = 1; S < StreetCount; ++S) if (Heat[S] > Heat[B]) B = S; return B; }
	int Calmest(Pt P) const { int B = StreetOf(P); float V = 1e9f; for (int S = 0; S < StreetCount; ++S) { const StreetPiece Q = PieceOf(S); const float D = Heat[S] * 100.f + SegmentDistance(P, Q.A, Q.B); if (D < V) { V = D; B = S; } } return B; } // the nearest of the calmest
	bool Ease(int S, float By) { if (S < 0 || S >= StreetCount || !(By > 0.f)) return false; const EBand Was = BandFor(Heat[S]); Heat[S] = std::max(0.f, Heat[S] - By); return BandFor(Heat[S]) < Was; } // a bribe

	// ---- what he knows: bands stand on the map only where he has walked since the morning, or everywhere when he has the paper
	void Walk(Pt P) { Walked |= 1u << StreetOf(P); }
	void Paper() { Walked = (1u << StreetCount) - 1u; }
	int Strokes(int S) const { return S >= 0 && S < StreetCount && (Walked >> S & 1u) ? int(Shown(S)) : -1; } // 0 to 3 strokes, -1 he does not know

	// ---- what they remember of him
	static bool Worth(bool bRobbing, bool bHunted, bool bGun, bool bMasked) { return bRobbing || bHunted || (bGun && !bMasked); } // an officer who sees this remembers the coat and the car
	void See(int InCoat, int InCar, Pt P) { const int S = StreetOf(P); if (InCoat >= 0) Coat = {InCoat, S, 100.f}; if (InCar >= 0) Car = {InCar, S, 100.f}; } // -1: he sits in a car, or in none
	void ForgetCoat() { Coat = Sighting(); } void ForgetCar() { Car = Sighting(); } // a bribe, new plates
	bool Knows(int InCoat, int InCar) const { return InCar >= 0 ? Car.Which == InCar && Car.Sure > 0.f : InCoat >= 0 && Coat.Which == InCoat && Coat.Sure > 0.f; } // in a car they look at the car, on foot at the coat
	bool KnownHere(Pt Officer, float Far, int InCoat, int InCar) const { const float At = Rule(Officer).KnowAt; return At > 0.f && Far < At && Knows(InCoat, InCar); } // the cheap question first, then the line of sight

	// ---- the beat: who walks where now, hottest street first. Never over six. Ask again when a band changes and at eight and five o'clock
	int Beats(float Hour, BeatMan (&Out)[MostMen]) const {
		int Order[StreetCount], N = 0, Usual = 0, Fresh = UsualMen, Pairs = Hour >= 20.f || Hour < 5.f ? 2 : 0, Men = 0; if (!bJob) for (int S = 0; S < StreetCount; ++S) if (Heat[S] >= BandRules[1].From) { int K = N++; for (; K > 0 && Heat[Order[K - 1]] < Heat[S]; --K) Order[K] = Order[K - 1]; Order[K] = S; }
		for (int K = 0; K < N; ++K) { const int S = Order[K]; const bool bHot = RuleOf(S).bPair; if (Men + (UsualMen - Usual) >= MostMen && !(bHot && Usual < UsualMen)) break; if (bHot && Usual < UsualMen) Out[Men++] = {Usual++, S, false}; else Out[Men++] = {Fresh++, S, false}; if (bHot && Pairs > 0 && Men + (UsualMen - Usual) < MostMen) { --Pairs; Out[Men++] = {Fresh++, S, true}; } }
		while (Usual < UsualMen) Out[Men++] = {Usual++, -1, false}; return Men;
	}
	// His round by the clock, so it can be learned: along one pavement and back, with a stop before every second door. Seconds: of play
	static float RoundOf(int S) { const StreetPiece Q = PieceOf(S); const float L = Q.A.Dist(Q.B) - 2.f * FromCorner; return 2.f * (L / Step + Stop * std::floor(L / Between)); }
	static BeatPost BeatAt(int S, float Seconds, bool bSecond = false) {
		const StreetPiece Q = PieceOf(S); const float L = Q.A.Dist(Q.B), Go = L - 2.f * FromCorner, Half = RoundOf(S) * 0.5f, Leg = Between / Step + Stop; float T = std::fmod(std::max(0.f, Seconds), Half * 2.f); const bool bBack = T >= Half; if (bBack) T -= Half;
		const float K = std::floor(T / Leg), Rest = T - K * Leg; const bool bStop = Rest > Between / Step && (K + 1.f) * Between < Go; const float D = std::min(Go, K * Between + std::min(Rest * Step, Between)), U = FromCorner + (bBack ? Go - D : D), Off = Beside - (bSecond ? 0.9f : 0.f); const float F = bBack ? -1.f : 1.f;
		BeatPost P; P.bStands = bStop; P.At = Q.bNorth ? Pt{Q.A.X + Off, Q.A.Y + U} : Pt{Q.A.X + U, Q.A.Y + Off}; P.Face = bStop ? (Q.bNorth ? Pt{1.f, 0.f} : Pt{0.f, 1.f}) : Q.bNorth ? Pt{0.f, F} : Pt{F, 0.f}; return P; // he stops and turns to the doors
	}
	// Where the squad car waits: the free place at the curb nearest to the middle of the piece, between parked cars and the pillars of the railway. Ask when a band changes, not in every step
	static bool CurbAt(int S, Pt& At, Pt& Face) {
		const StreetPiece Q = PieceOf(S); const float Mid = Q.A.Dist(Q.B) * 0.5f; for (int K = 0; K < 44; ++K) { const float Side = K & 1 ? -1.f : 1.f, U = Mid + float((K / 2 + 1) / 2) * (K / 2 & 1 ? 2.f : -2.f); const Pt P = Q.bNorth ? Pt{Q.A.X + Side * Curb, Q.A.Y + U} : Pt{Q.A.X + U, Q.A.Y + Side * Curb};
			bool bFree = true; for (const auto& C : district::Cars) bFree &= std::hypot(C.At.X - P.X, C.At.Y - P.Y) > 6.6f; for (const auto& B : district::Boxes) if (B.HX < 2.f && B.HY < 2.f) bFree &= std::fabs(Q.bNorth ? B.Y - P.Y : B.X - P.X) > 3.3f || std::fabs(Q.bNorth ? B.X - P.X : B.Y - P.Y) > 1.5f; if (bFree) { At = P; Face = Q.bNorth ? Pt{0.f, Side} : Pt{-Side, 0.f}; return true; } } return false;
	}
	void Mend() { for (float& V : Heat) V = V >= 0.f ? std::min(V, Most) : 0.f; Walked &= (1u << StreetCount) - 1u; for (Sighting* Q : {&Coat, &Car}) if (!(Q->Sure > 0.f) || Q->Which < 0 || Q->Which > 15) *Q = Sighting(); else { Q->Sure = std::min(Q->Sure, 100.f); Q->Street = std::clamp(Q->Street, -1, StreetCount - 1); } } // after a save was read
};

// An officer who knows his coat or his car. One at a time in the whole city. Each step: bKnown from HotStreets::KnownHere and plain sight, bSight plain sight alone, bOff a job, a hunt, a mask or a gun: then other rules speak
enum class EStare : uint8_t { None, Stares, Follows, Whistles, Loses, Count }; // what Step returns when it begins. Whistles: heat 1
struct Stare { // While Busy() give it the same officer again: Who
	static constexpr float Notice = 1.5f, Stand = 1.5f, Whistle = 6.f, GiveUp = 4.f, Rest = 30.f, Pace = 1.6f; // seconds: in sight until he stops, he stands, in sight from then to the whistle, out of sight until he gives up, and so long he minds his own business. Pace: m/s behind him
	EStare Now = EStare::None; int Who = -1; float For = 0.f, Gone = 0.f, Idle = 0.f;
	bool Busy() const { return Now == EStare::Stares || Now == EStare::Follows; } float Speed() const { return Now == EStare::Follows ? Pace : 0.f; }
	EStare Step(float Dt, int Officer, bool bKnown, bool bSight, bool bOff) {
		if (bOff) { const bool bWas = Busy(); *this = Stare(); return bWas ? EStare::Loses : EStare::None; } Idle = std::max(0.f, Idle - Dt);
		if (!Busy()) { if (Officer != Who) { Who = Officer; For = 0.f; } For = bKnown && bSight && Idle <= 0.f && Officer >= 0 ? For + Dt : 0.f; if (For < Notice) return Now = EStare::None; For = Gone = 0.f; return Now = EStare::Stares; }
		const bool bOn = bSight && Officer == Who; Gone = bOn ? 0.f : Gone + Dt; For += bOn ? Dt : 0.f; if (Gone >= GiveUp || Officer < 0) { *this = Stare(); Idle = Rest; return EStare::Loses; }
		if (For >= Whistle) { *this = Stare(); Idle = Rest; return EStare::Whistles; } if (Now == EStare::Stares && For >= Stand) return Now = EStare::Follows; return EStare::None;
	}
};

} // namespace nr
