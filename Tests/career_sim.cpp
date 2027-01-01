// Careers: a player who buys, fits, cleans his money and robs the pawnshop again and again, through the real rules of the job, the way home, the money and the climb.
//   career_sim [careers] [level 0-2, -1 all] [begins with 0 nothing, 1 half, 2 everything, -1 all] [first seed] [jobs]    a line for each career and the sums; ends with 1 when somebody is stuck or three jobs in a row bring nothing new
//   career_sim --limits level begins [careers] [first seed]    the limits of Docs/PHASE4_STEP2.md, section 10, point 4; ends with 1 when one is missed
//   career_sim --builds [runs] [level] [rank] [first seed]     the same nights with different things: who wins how often, what it pays. No build may pay twice the next
//   career_sim --diary seed level begins                       one career, every night a line
#include "job_bot.h"
#define YawOf YawOfDrive
#include "drive_bot.h"
#undef YawOf
#include "NRClimb.h"
#include "NRGossip.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

static const char* Ln[] = {"easy", "normal", "hard"}; static const char* Bn[] = {"nothing", "half", "everything"};
static constexpr int Shop_ = 0, Owner_ = 90, Line_ = 1;

// ---- one night: the job by the test player, and home by a driver as good as he is ----
struct Night_ { JobFacts F; bool bOut = false; float Ride = 0.f; };
static Night_ Rob(const JobSetup& S, EStyle Style, int Skill, uint32_t CarOn, GossipNet* City, int Number) {
	Night_ N; auto J = std::make_unique<Job>(S); JobBot B(*J, Style, Skill, S.Seed); while (!J->Over() && J->Stage != EJobStage::Getaway && J->Clock < 1500.f) { B.Tick(1.f / 30.f); J->Tick(1.f / 30.f); J->Cues.clear(); }
	N.bOut = J->Stage == EJobStage::Getaway; float Hunt = -1.f; bool bWreck = false, bKnown = false, bTaken = false;
	if (N.bOut) { Drive D(J->W, S.Seed + 7u, S.Level); D.CarParts = CarOn; D.Mates = J->Aboard(); D.Late = J->LateCars(); D.bDispatch = false; D.SetFoot(J->CarAt + Pt{0.f, 3.f}, {1.f, 0.f}, 0.f, false, false); for (int K = 0; K < 60 * 4; ++K) { D.Step(); D.Cues.clear(); D.Meets.clear(); }
		const int All = std::max(1, J->BagsLoaded()); D.bDispatch = true; D.StartGetaway(J->CarAt, J->CarYaw, All, J->ChaseHeat()); Fugitive Me(D, J->W, EFlee::Clever, Skill, S.Seed); for (; N.Ride < 900.f && !Me.Done(); N.Ride += Drive::H) { Me.Step(); D.Cues.clear(); D.Meets.clear(); }
		if (Me.bHome) J->ReachHideout(float(std::min(D.BagsHome(), All)) / float(All)); else J->GetawayLost(float(std::min(D.Sent, All)) / float(All)); Hunt = Me.bHome && D.ShakenIn > 0.f ? D.ShakenIn : -1.f; bWreck = D.Wrecked(); bKnown = D.bPlatesKnown; bTaken = Me.bTaken; }
	N.F = FactsOf(J->Result, S, J->Stage == EJobStage::Paid); N.F.Hunt = Hunt; N.F.bWrecked = bWreck; if (N.bOut) N.F.bKnown = bKnown; N.F.bArrested |= bTaken; if (City) J->SpreadWord(*City, Shop_, Number, Owner_, Line_); return N;
}

// ---- the man who has the money ----
enum class EHabit : uint8_t { Fitter, Saver, Tinkerer, Count }; constexpr const char* HabitNames[] = {"finishes his gun", "saves for the next gun", "buys what is cheap"};
struct Person {
	Career C; Dice R; EHabit Habit; int Skill; float Quiet, Nerve; int Love = 0, Kind[FitSlots] = {}, Visits = 0, Bought = 0, Paid = 0, Idle[3] = {}; // Kind: which of the two pieces he likes better. Nerve: how often he risks the edge of the tin and the greedy split
	Person(uint32_t Seed, int InSkill, int B) : R(Seed * 97u + 13u), Habit(EHabit(Seed % 3)), Skill(InSkill) { Quiet = R.In(0.15f, 0.65f); Nerve = R.In(0.f, 0.3f); for (int& K : Kind) K = 1 + R.Below(2); if (B) Rich(B); }
	void Give(EGoods What, int N) { const int D = C.Dirty, Q = C.Clean, S = C.Scrap; C.Dirty = C.Clean = 99999; C.Scrap = 99; C.Used[What == EGoods::Part ? PartGun(N) : 0] = 9.f; Buy(C, What, N); C.Dirty = D; C.Clean = Q; C.Scrap = S; }
	void Rich(int B) { // as if he had played for a while: half is rank 5 with two guns and some pieces, everything is all 112 things
		C.Name = B == 1 ? RankFrom[4] : RankFrom[9]; C.Dirty = C.Clean = B == 1 ? 150 : 500; for (int& K : C.Bond) K = B == 1 ? 30 : 75; const int First = R.Below(2) ? int(EGun::Harbor) : int(EGun::Riveter);
		for (const Ware& W : Wares()) { bool b = B == 2; if (B == 1) { const int G = W.What == EGoods::Gun ? W.Number : W.What == EGoods::Part ? PartGun(W.Number) : -1; b = G >= 0 ? (G == First || G == int(EGun::Courier) || G == 0) && (W.What == EGoods::Gun || R.Unit() < 0.4f) : W.What != EGoods::Garage && W.What != EGoods::Business && R.Unit() < 0.4f; if (W.What == EGoods::Garage) b = W.Number <= 3; } if (b) Give(W.What, W.Number); }
		for (float& U : C.Used) U = B == 1 ? 2.f : 9.f; C.Used[0] = 3.f; FillGoals(C); PutOn();
	}
	int Value() const { int V = 0; for (const Ware& W : Wares()) if (Has(C, W.What, W.Number)) V += PriceOf(W.What, W.Number); return V; }
	static int ValueAll() { int V = 0; for (const Ware& W : Wares()) V += PriceOf(W.What, W.Number); return V; }
	int Full() const { int Best = 0; for (int G = 0; G < GunCount; ++G) { int N = 0; for (int S = 0; S < FitSlots; ++S) N += C.OwnsPart(PartCode(G, S, 1)) || C.OwnsPart(PartCode(G, S, 2)); Best = std::max(Best, N); } return Best; } // slots of one gun that are filled
	int Best(bool bSecond) const { int B = 0; float V = -1.f; for (int G : C.Guns) if (C.HasGun(G) && (!bSecond || (G != Love && FitsSecond(EGun(G), C.Rank())))) { float Q = float(GunPrices[G]) + 20.f; if (G == int(EGun::Doorman)) Q = 150.f; for (int S = 0; S < FitSlots; ++S) Q += C.Fits[G].Kind[S] ? 40.f : 0.f; if (Q > V) { V = Q; B = G; } } return bSecond && V < 0.f ? Love : B; }
	void PutOn() { for (int G : C.Guns) for (int S = 0; S < FitSlots; ++S) { const int A = Kind[S], B = 3 - A; if (!FitOn(C, G, S, A)) FitOn(C, G, S, B); } for (uint32_t P : {1u, 2u, 4u, 8u}) CarPut(C, P, true); for (uint32_t P : {1u, 2u, 4u}) DrillPut(C, P, true); for (EVest V : {EVest::Steel, EVest::Padded, EVest::Coat}) if (VestPut(C, V)) break; }
	float Wish(const Ware& W) const { // the lower, the sooner
		const float P = float(PriceOf(W.What, W.Number)); if (Habit == EHabit::Tinkerer) return P;
		if (W.What == EGoods::Gun) return P * (Habit == EHabit::Saver ? 0.35f : IsPistol(EGun(W.Number)) ? 1.5f : 0.7f); if (W.What == EGoods::GunBack) return 0.f;
		if (W.What == EGoods::Part) { const int G = PartGun(W.Number), S = PartSlot(W.Number); const bool bOther = C.OwnsPart(PartCode(G, S, 3 - PartKind(W.Number))); return P * (G == Love ? 1.1f : 5.f) + (bOther ? 400.f : PartKind(W.Number) == Kind[S] ? 0.f : 15.f); }
		return P * (W.What == EGoods::Garage || W.What == EGoods::Business ? 1.3f : 1.5f);
	}
	int Could() const { int N = 0; for (const Ware& W : Wares()) N += TagOf(C, W.What, W.Number).Can == ECan::Ready; return N; } // what he could still buy: the saver often walks past it
	int Shopping() { // he drives round the city and then to his bench. What he had to walk past because it was too dear is what he saves for
		int N = 0; std::vector<Ware> L = Wares(); if (C.Gone >= 0) L.push_back({EGoods::GunBack, C.Gone}); std::stable_sort(L.begin(), L.end(), [&](const Ware& A, const Ware& B) { return Wish(A) < Wish(B); });
		for (const Ware& W : L) { const ECan Can = TagOf(C, W.What, W.Number).Can; if (Can == ECan::TooDear && Habit == EHabit::Saver && W.What == EGoods::Gun && C.Dry < 1 && PriceOf(W.What, W.Number) < C.Dirty + 450) break; if (Can != ECan::Ready) continue; if (Buy(C, W.What, W.Number)) { ++N; ++Bought; Paid += PriceOf(W.What, W.Number); } } // he waits for the gun only if it is a job away
		PutOn(); Love = 0; Love = Best(false); return N;
	}
	void Wash() { // only as much as he has a use for, and not the money for the next gun
		int Need = 0; for (const Ware& W : Wares()) { const Tag T = TagOf(C, W.What, W.Number); if ((T.Can == ECan::Ready || T.Can == ECan::TooDear) && (T.bClean || T.bBoth)) Need += T.Price; } Need = int(float(std::max(0, Need - C.Clean)) * 1.18f); int Edge = TinMost(C); if (R.Unit() < Nerve) Edge += 150; TinPut(C, std::min({Need, Edge, std::max(0, C.Dirty - 60)}));
	}
};

struct Course { int Jobs = 0, Won = 0, Out = 0, Quiet = 0, QuietWon = 0, Income = 0, First = 0, FullAt = 99, TenAt = 99, FiveAt = 99, Empty = 0, Row = 0, Gifts = 0, Cleaned = 0, Gone = 0, Goals = 0; bool bStuck = false; float Owned[26] = {}; int Ranks[26] = {}; };
static Course Play(uint32_t Seed, int Level, int B, int Jobs, bool bDiary) {
	Person P(Seed, Level, B); Career& C = P.C; GossipNet City; City.Add(Owner_, Shop_, Line_); for (int Q = 91; Q < 95; ++Q) City.Add(Q, Q == 91 ? Shop_ : -1, Q < 93 ? Line_ : -1); Course T; int Night = 0, Row = 0; const float All = float(Person::ValueAll()); P.Shopping();
	for (int N = 1; N <= Jobs; ++N, ++Night) {
		const uint32_t S0 = Seed * 1000u + uint32_t(N); NightBegins(C, S0); if (P.R.Unit() < 0.33f) { static constexpr int Pays[] = {55, 90, 30, 120}; const int K = P.R.Below(4); StreetPay(C, Pays[K], K, Night); PocketHome(C); if (P.R.Unit() < 0.5f) { City.PassTime(24.f); ++Night; } } // a night with a small robbery, often without a job: the shop forgets
		if (!P.C.HasGun(P.Love)) P.Love = P.Best(false); if (N % 4 == 0) for (int K = 0; K < GoalSlots; ++K) if (P.R.Unit() < 0.5f) SetGoal(C, K, P.R.Below(FeatCount)); C.Split = P.R.Unit() < P.Nerve ? ESplit::Greedy : ESplit::Fair; if (C.Dirty > 250 && P.R.Unit() < 0.3f) SetBribe(C, EBribe(1 + P.R.Below(3)));
		const bool bQuiet = P.R.Unit() < P.Quiet; const EStyle Y = bQuiet ? EStyle::Quiet : P.R.Unit() < 0.3f ? EStyle::Greedy : EStyle::Loud; JobSetup S = StartOf(Y, S0, Level); Pack(S, C, P.Love, P.Best(true)); S.Deploy = S0 % 3 ? EDeploy::DoctorsBag : EDeploy::AmmoCrate; S.Counters = City.Counters(Shop_); const Night_ G = Rob(S, Y, P.Skill, C.CarOn, &City, Night);
		const int DirtyWas = C.Dirty, CleanWas = C.Clean; const Bill Q = Settle(C, G.F); const int Got = Q.Share + Q.Buyers + Q.Split, Things = P.Shopping(); const bool bNew = Q.bNew || Things > 0; Row = bNew ? 0 : Row + 1; P.Wash();
		++T.Jobs; T.Won += G.F.bWon; T.Out += G.bOut; T.Quiet += bQuiet; T.QuietWon += bQuiet && G.F.bWon; T.Income += Got; T.Empty += !bNew; T.Row = std::max(T.Row, Row); T.Gifts += Q.GiftBy >= 0; T.Cleaned += Q.Cleaned; T.Gone += Q.GunGone >= 0; for (int K : Q.GoalMet) T.Goals += K > 0; if (N == 1) T.First = Things + P.Could(); if (P.Full() == FitSlots) T.FullAt = std::min(T.FullAt, N); if (C.Rank() >= 10) T.TenAt = std::min(T.TenAt, N); if (C.Rank() >= 5) T.FiveAt = std::min(T.FiveAt, N); if (N < 26) T.Owned[N] = float(P.Value()) / All, T.Ranks[N] = C.Rank();
		if (C.Dirty < 0 || C.Clean < 0 || C.Carried < 0 || C.Tin < 0) { std::printf("WRONG: money below zero, seed %u job %d\n", Seed, N); T.bStuck = true; }
		if (bDiary) std::printf("%2d %-6s %-22s + %-22s %-4s %-4s %3.0f s ride %3.0f s, falls %d, bags %d, +$%4d cleaned %3d costs %2d  name %3d rank %2d  bond %3d %3d %3d  goals %d%s%s  dirty %4d>%4d clean %4d>%4d tin %3d  bought %d, owns %2.0f%%, full %d%s\n", N, StyleNames[int(Y)], Def(S.Gun).Name, S.Gun2 == S.Gun ? "nothing" : Def(S.Gun2).Name, G.F.bWon ? "won" : "lost", G.F.bLoud ? "loud" : "", double(G.F.Seconds), double(G.Ride), G.F.Falls, G.F.Bags, Got, Q.Cleaned, Q.Costs(), C.Name, C.Rank(), C.Bond[0], C.Bond[1], C.Bond[2], int((Q.GoalMet[0] > 0) + (Q.GoalMet[1] > 0) + (Q.GoalMet[2] > 0)), Q.GiftBy >= 0 ? " GIFT" : "", Q.GunGone >= 0 ? " GUN GONE" : "", DirtyWas, C.Dirty, CleanWas, C.Clean, C.Tin, Things, double(100.f * T.Owned[std::min(N, 25)]), P.Full(), bNew ? "" : "  NOTHING NEW");
	}
	return T;
}
static int Mid(std::vector<int> V, float At = 0.5f) { std::sort(V.begin(), V.end()); return V.empty() ? 0 : V[size_t(float(V.size() - 1) * At)]; }
static int Bad_ = 0;
static void Aim(const char* What, float Is, float Low, float High, const char* Unit = "") { const bool b = Is >= Low && Is <= High; Bad_ += !b; std::printf("  %-4s %-62s %6.1f%s  (%.0f to %.0f)\n", b ? "ok" : "OFF", What, double(Is), Unit, double(Low), double(High)); }
static void Group(int N, int L, int B, uint32_t First, int Jobs, bool bLimits) {
	Course A; std::vector<int> Full, Ten, Five, Income; float Own[26] = {}, Most5 = 0.f; int None = 0, Long = 0, Stuck = 0; std::vector<int> Won5[5]; int WonIn[5] = {};
	for (int K = 0; K < N; ++K) { const Course T = Play(First + uint32_t(K), L, B, Jobs, false); A.Jobs += T.Jobs; A.Won += T.Won; A.Out += T.Out; A.Quiet += T.Quiet; A.QuietWon += T.QuietWon; A.Income += T.Income; A.Empty += T.Empty; A.Gifts += T.Gifts; A.Cleaned += T.Cleaned; A.Gone += T.Gone; A.Goals += T.Goals; A.Row = std::max(A.Row, T.Row); Long += T.Row > 2; Stuck += T.bStuck; None += T.First == 0; Full.push_back(T.FullAt); Ten.push_back(T.TenAt); Five.push_back(T.FiveAt); Income.push_back(T.Income); for (int I = 1; I < 26; ++I) Own[I] += T.Owned[std::min(I, Jobs)] * 100.f / float(N); Most5 = std::max(Most5, 100.f * T.Owned[std::min(5, Jobs)]); }
	const float Q = 100.f / float(A.Jobs); std::printf("%-6s begins with %-10s %2d careers of %d: away %3.0f%%, home %3.0f%% (quiet plan %3.0f%%), $%d a career, $%.0f a job; cleaned $%d; goals %.1f, gifts %.1f, guns taken %.1f; nothing new after %.1f%% of the jobs, longest row %d\n", Ln[L], Bn[B], N, Jobs, double(float(A.Out) * Q), double(float(A.Won) * Q), double(100.f * float(A.QuietWon) / float(std::max(1, A.Quiet))), A.Income / N, double(float(A.Income) / float(A.Jobs)), A.Cleaned / N, double(float(A.Goals) / float(N)), double(float(A.Gifts) / float(N)), double(float(A.Gone) / float(N)), double(float(A.Empty) * Q), A.Row);
	std::printf("       owns after 1, 5, 10, 15, 20, 25 jobs: %.0f %.0f %.0f %.0f %.0f %.0f %% of the value; a gun full at job %d/%d/%d, rank 5 at %d/%d/%d, rank 10 at %d/%d/%d (fast tenth, middle, slow tenth)\n", double(Own[1]), double(Own[5]), double(Own[10]), double(Own[15]), double(Own[20]), double(Own[25]), Mid(Full, .1f), Mid(Full), Mid(Full, .9f), Mid(Five, .1f), Mid(Five), Mid(Five, .9f), Mid(Ten, .1f), Mid(Ten), Mid(Ten, .9f)); std::fflush(stdout); (void)Won5; (void)WonIn;
	Aim("careers with three jobs in a row without anything new", float(Long), 0.f, 0.f); Aim("careers in which somebody is stuck", float(Stuck), 0.f, 0.f);
	if (bLimits && B == 0) { Aim("careers in which nothing could be bought after the first job", float(None), 0.f, 0.f); Aim("one gun complete, job (middle career)", float(Mid(Full)), 3.f, 7.f); if (L == 1) Aim("rank 10, job (middle career)", float(Mid(Ten)), 14.f, 24.f); Aim("most that anybody owns after five jobs", Most5, 0.f, 65.f, " %"); }
}
// ---- builds ----
struct Build { const char* Name; EGun Gun, Gun2; uint8_t F[2][5]; EVest Vest; uint32_t Drill, Car, Tricks; int Skill; };
static constexpr uint32_t Hush = SoftSoles | SpareRope | MuleStraps | OiledBit, War = SteelLining | QuickHands | SecondWind | OldFriend;
static const Build Builds_[] = {
	{"nothing", EGun::Alderman, EGun::Alderman, {}, EVest::None, 0, 0, 0, 0},
	{"Riveter, steel", EGun::Riveter, EGun::Courier, {{1, 1, 1, 1, 1}, {1, 1, 1, 1, 1}}, EVest::Steel, 7, 15, 255, 2}, {"Riveter, padded", EGun::Riveter, EGun::Courier, {{2, 2, 2, 2, 2}, {2, 2, 2, 2, 2}}, EVest::Padded, 7, 15, 255, 2},
	{"Harbor, steel", EGun::Harbor, EGun::Courier, {{1, 2, 2, 1, 1}, {1, 1, 1, 1, 1}}, EVest::Steel, 7, 15, 255, 2}, {"Canal, coat", EGun::Canal, EGun::Courier, {{1, 1, 1, 1, 1}, {1, 1, 1, 1, 1}}, EVest::Coat, 7, 15, 255, 2},
	{"Longshore, padded", EGun::Longshore, EGun::Courier, {{1, 2, 2, 1, 1}, {1, 1, 1, 1, 1}}, EVest::Padded, 7, 15, 255, 2}, {"Courier, Doorman", EGun::Courier, EGun::Doorman, {{1, 1, 1, 1, 1}, {1, 1, 1, 1, 1}}, EVest::Steel, 7, 15, 255, 2}, {"Alderman, all parts", EGun::Alderman, EGun::Sparrow, {{1, 1, 1, 1, 1}, {1, 1, 1, 1, 1}}, EVest::Steel, 7, 15, 255, 2},
	{"quiet man", EGun::Sparrow, EGun::Courier, {{2, 2, 2, 2, 1}, {2, 2, 2, 2, 1}}, EVest::Coat, 7, 3, Hush, 2}, {"loud man", EGun::Riveter, EGun::Doorman, {{1, 1, 1, 1, 1}, {1, 1, 1, 1, 1}}, EVest::Steel, 2, 12, War, 1}, {"gun only", EGun::Riveter, EGun::Alderman, {}, EVest::None, 0, 0, 0, 0}};
static void Row(int N, int L, int Rank, uint32_t First) {
	std::printf("%s, rank %d, %d nights of each plan\n%-22s %-16s %-16s %-16s %-16s %8s %8s\n", Ln[L], Rank, N, "build", "quiet", "loud", "mixed", "greedy", "away", "$ a job"); std::vector<std::pair<float, const char*>> Pays; float Base = 0.f, Top = 0.f, Sum_ = 0.f; const char* TopName = "";
	const char* Only = std::getenv("BUILD"); for (const Build& B : Builds_) { if (Only && !std::strstr(B.Name, Only)) continue; float Pay = 0.f, Away = 0.f; std::printf("%-22s", B.Name); for (EStyle Y : {EStyle::Quiet, EStyle::Loud, EStyle::Mixed, EStyle::Greedy}) { int Out = 0; float Sum = 0.f; for (int K = 0; K < N; ++K) { JobSetup S = StartOf(Y, First + uint32_t(K + 100 * int(Y)), L); S.Gun = B.Gun; S.Gun2 = B.Gun2; for (int H = 0; H < 2; ++H) for (int I = 0; I < FitSlots; ++I) S.Fits[H].Kind[I] = B.F[H][I]; S.Rank = Rank; S.Vest = B.Vest; S.DrillParts = B.Drill; S.bBigBag = B.Skill > 1; S.Tricks = B.Tricks; for (int& Q : S.Skill) Q = B.Skill; S.Deploy = S.Seed % 3 ? EDeploy::DoctorsBag : EDeploy::AmmoCrate;
				auto J = std::make_unique<Job>(S); JobBot Bot(*J, Y, L, S.Seed); while (!J->Over() && J->Stage != EJobStage::Getaway && J->Clock < 1500.f) { Bot.Tick(1.f / 30.f); J->Tick(1.f / 30.f); J->Cues.clear(); } if (J->Stage == EJobStage::Getaway) { ++Out; J->ReachHideout(); Sum += float(J->Result.Share); } }
			std::printf(" %3.0f%% %6.0f$    ", double(100.f * float(Out) / float(N)), double(Sum / float(N))); Pay += Sum / float(4 * N); Away += 100.f * float(Out) / float(4 * N); } std::printf(" %6.1f%% %7.0f$\n", double(Away), double(Pay)); std::fflush(stdout); Pays.push_back({Pay, B.Name}); if (&B == Builds_) Base = Away; else { Sum_ += Away; if (Away > Top) { Top = Away; TopName = B.Name; } } }
	if (Only) return; std::sort(Pays.rbegin(), Pays.rend()); char W[120]; std::snprintf(W, sizeof W, "best build (%s) against the next (%s), pay in %%", Pays[0].second, Pays[1].second); Aim(W, 100.f * Pays[0].first / std::max(1.f, Pays[1].first), 0.f, 200.f); const float Mean = Sum_ / float(std::max<size_t>(1, Pays.size() - 1)), Luck = 100.f / std::sqrt(float(4 * N)); Aim("points more jobs won by who owns something, all builds together", Mean - Base, -100.f, 12.f); std::snprintf(W, sizeof W, "the same for the best alone (%s), give or take the luck", TopName); Aim(W, Top - Base, -100.f, 12.f + Luck); static constexpr float High[3] = {90.f, 75.f, 60.f}; Aim("all who own something together stay under the target of the level", Mean, 0.f, High[L], " %"); std::snprintf(W, sizeof W, "the best alone (%s) as well, give or take the luck of %d nights", TopName, 4 * N); Aim(W, Top, 0.f, High[L] + Luck, " %");
}
int main(int C, char** V) {
	const auto Arg = [&](int K, int Else) { return C > K ? std::atoi(V[K]) : Else; };
	if (C > 1 && !std::strcmp(V[1], "--diary")) { const Course T = Play(uint32_t(Arg(2, 1)), Arg(3, 1), Arg(4, 0), 25, true); std::printf("home %d of %d, $%d\n", T.Won, T.Jobs, T.Income); return T.bStuck; }
	if (C > 1 && !std::strcmp(V[1], "--builds")) { Row(Arg(2, 40), std::clamp(Arg(3, 1), 0, 2), Arg(4, 10), uint32_t(Arg(5, 1))); return Bad_ != 0; }
	if (C > 1 && !std::strcmp(V[1], "--limits")) { Group(Arg(4, 20), std::clamp(Arg(2, 1), 0, 2), std::clamp(Arg(3, 0), 0, 2), uint32_t(Arg(5, 1000)), 25, true); std::printf("%d limits missed\n", Bad_); return Bad_ != 0; }
	const int N = Arg(1, 1), L0 = Arg(2, -1), B0 = Arg(3, 0), Jobs = Arg(5, 25); for (int L = 0; L < 3; ++L) if (L0 < 0 || L == L0) for (int B = 0; B < 3; ++B) if (B0 < 0 || B == B0) Group(N, L, B, uint32_t(Arg(4, 1)), Jobs, false); std::printf("%d careers checked, %d limits missed\n", N, Bad_); return Bad_ != 0;
}
