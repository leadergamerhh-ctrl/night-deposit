// Closing time: the customers of an open shop leave by the one door, whoever stands about, and nobody jumps. The crew waits for it, so a job where they hold each other up at the door never begins.
#include "NRJob.h"
#include <cstdio>
#include <memory>
using namespace nr;

static int Good = 0, Bad = 0;
static void Check(bool b, const char* What, int Line) { if (b) { ++Good; return; } ++Bad; std::printf("FAIL line %d: %s\n", Line, What); }
#define T(X) Check((X), #X, __LINE__)

int main(int C, char** V) {
	const int N = C > 1 ? std::atoi(V[1]) : 40; constexpr float Dt = 1.f / 60.f; constexpr Pt Watch[] = {{7.6f, -2.2f}, {1.2f, 3.4f}, {3.1f, 0.7f}, {2.2f, -1.3f}}; const char* Name[] = {"on the pavement", "among them in the shop", "beside the door", "in front of the door"};
	for (int Place = 0; Place < 4; ++Place) {
		int Open = 0, Left = 0, Jobs = 0; float Late = 0.f, Jump = 0.f;
		for (int Level = 0; Level < 3; ++Level) for (int S = 0; S < N; ++S) {
			JobSetup Set; Set.Seed = uint32_t(S * 7919 + 1 + Place * 13); Set.Level = EHardness(Level); auto J = std::make_unique<Job>(Set); J->Me.At = J->Me.Last = J->W.Nearest(Watch[Place]); float T_ = 0.f; ++Jobs;
			for (; T_ < Set.OpenFor + 60.f && J->bOpen && J->Stage == EJobStage::Look; T_ += Dt) {
				Pt Was[16]; for (size_t K = 0; K < J->Civs.size(); ++K) Was[K] = J->Civs[K].At; JobInput I; I.Yaw = J->Me.Yaw; J->Input(I); J->Tick(Dt); J->Cues.clear();
				for (size_t K = 0; K < J->Civs.size(); ++K) if (J->Civs[K].Task != ECiv::Gone) Jump = std::max(Jump, Was[K].Dist(J->Civs[K].At));
			}
			Open += J->bOpen; Late = std::max(Late, T_ - Set.OpenFor); for (const Civ& P : J->Civs) Left += P.Task != ECiv::Gone && J->W.Inside(P.At);
		}
		std::printf("he stands %-23s %d jobs, %d still open after a minute, %d customers left inside, the last door shut after %.1f s, biggest step %.3f m\n", Name[Place], Jobs, Open, Left, double(Late), double(Jump)); T(Open == 0); T(Left == 0); T(Late < 30.f); T(Jump < 0.15f);
	}
	// he himself in the way: Moreau asks once more, shows him out of the door and shuts it. W: he leans against it, W2: he walks in and out all the time
	{ constexpr Pt Door_[] = {{2.2f, -0.2f}, {2.2f, 0.15f}, {2.2f, -0.55f}, {2.2f, -0.2f}, {2.2f, -0.2f}}; const char* How[] = {"in the door", "inside the door", "outside the door", "in the door, walking in", "in and out without end"};
		for (int Place = 0; Place < 5; ++Place) { int Open = 0, Loud_ = 0, In = 0, Jobs = 0; float Late = 0.f, Jump = 0.f; for (int Level = 0; Level < 3; ++Level) for (int S = 0; S < N / 2; ++S) {
			JobSetup Set; Set.Seed = uint32_t(S * 7919 + 5 + Place * 13); Set.Level = EHardness(Level); auto J = std::make_unique<Job>(Set); J->Me.At = J->Me.Last = J->W.Nearest(Door_[Place]); float T_ = 0.f; bool bTo = false; ++Jobs;
			for (; T_ < Set.OpenFor + 60.f && J->bOpen && J->Stage == EJobStage::Look; T_ += Dt) { JobInput I; if (Place == 3 && T_ > Set.OpenFor) I.MoveY = 1.f; if (Place == 4) { if (J->Me.At.Y > 0.9f) bTo = true; else if (J->Me.At.Y < -1.1f) bTo = false; I.MoveY = 0.8f; } I.Yaw = bTo ? 3.1416f : 0.f; const Pt Was = J->Me.At; J->Input(I); J->Tick(Dt); J->Cues.clear(); Jump = std::max(Jump, Was.Dist(J->Me.At)); }
			Open += J->bOpen; Loud_ += J->Stage != EJobStage::Look; Late = std::max(Late, T_ - Set.OpenFor); In += std::fabs(J->Me.At.X - 2.2f) < 0.4f && std::fabs(J->Me.At.Y) < 0.4f; }
			std::printf("he stands %-23s %d jobs, %d still open after a minute, shut after %.1f s at the latest, %d times with him in the door, his biggest step %.3f m\n", How[Place], Jobs, Open, double(Late), In, double(Jump)); T(Open == 0); T(Loud_ == 0); T(Late < 30.f); T(In == 0); T(Jump < 0.15f); } }
	// locked in without a mask: E at the front door lets him out within a fair time and nobody calls anybody; the door shuts behind him. Who stays is seen in the end
	{ int Out = 0, Alarm = 0, Shut_ = 0, Seen = 0, Soon = 0, Jobs = 0; for (int Level = 0; Level < 3; ++Level) for (int S = 0; S < N / 2; ++S) for (const bool bStay : {false, true}) {
			JobSetup Set; Set.Seed = uint32_t(S * 7919 + 3); Set.Level = EHardness(Level); auto J = std::make_unique<Job>(Set); J->Me.At = J->Me.Last = J->W.Nearest({1.2f, 3.4f}); const auto Go = [&](JobInput I) { J->Input(I); J->Tick(Dt); J->Cues.clear(); };
			for (float T_ = 0.f; T_ < Set.OpenFor + 60.f && J->bOpen; T_ += Dt) Go({}); if (bStay) { float T_ = 0.f; for (; T_ < 120.f && J->Stage == EJobStage::Look; T_ += Dt) Go({}); Seen += J->Stage == EJobStage::Loud; Soon += T_ < 25.f; continue; }
			++Jobs; for (float T_ = 0.f; T_ < 15.f; T_ += Dt) Go({}); // he takes his time
			std::vector<Pt> P; bool bUse = false; for (float T_ = 0.f; T_ < 10.f && J->Me.At.Dist({4.2f, -1.6f}) > 0.4f; T_ += Dt) { if (P.empty()) P = {{2.2f, 0.8f}, {2.2f, -1.3f}, {4.2f, -1.6f}}; while (P.size() > 1 && J->Me.At.Dist(P.front()) < 0.2f) P.erase(P.begin()); JobInput I; I.Yaw = YawOf(P.front() - J->Me.At); I.MoveY = 1.f; bUse = !bUse && !J->W.bShutterOpen && J->Nearby().Do == EDo::OpenDoor && J->Nearby().With == 3; I.Buttons = bUse ? uint32_t(BtnUse) : 0u; Go(I); }
			Out += !J->W.Inside(J->Me.At); for (float T_ = 0.f; T_ < 5.f; T_ += Dt) Go({}); Shut_ += !J->W.bShutterOpen; for (float T_ = 0.f; T_ < 30.f; T_ += Dt) Go({}); Alarm += J->Stage != EJobStage::Look; }
		std::printf("locked in without a mask %d times: %d let themselves out, %d times the door shut behind him, %d alarms; of %d who stay %d are seen, %d before 25 s\n", Jobs, Out, Shut_, Alarm, Jobs, Seen, Soon); T(Out == Jobs); T(Shut_ == Jobs); T(Alarm == 0); T(Seen > Jobs / 2); T(Soon == 0); }
	std::printf("close_tests: %d passed, %d failed\n", Good, Bad); return Bad ? 1 : 0;
}
