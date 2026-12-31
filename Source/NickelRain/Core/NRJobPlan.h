// Night Deposit core: what differs from night to night at the pawnshop, and the small steps between the big ones. The bodies are in NRJobPeople.h.
// The seed chooses once in Begin: the player can see each of these while he looks the shop over, and "Try again" keeps the seed.
#pragma once
#include "NRRoom.h"
#include <cstdint>

namespace nr {
class Job;

enum class EStep : uint8_t { None, RollVan, CutGate, WalkOut, Count }; // beside EGoal: when it is not None the screen shows it before the goal
struct StepWords { const char* Head; const char* Say; };
constexpr StepWords StepTexts[] = {{"", ""}, {"Clear the way for the car", "A van stands where Augie has to stop. Hold use at its door and it rolls away."}, {"Clear the way for the car", "The alley gate is chained. Hold use at the chain."}, {"You are being sent out", "Leave the back room. A second time they will remember your face."}};
enum class EBar : uint8_t { None, Van, Gate }; // what stands in the way of the car

struct HeistShow { // for the screen, all float: the block goes into the state as it is
	float Task = 0.f, TaskX = 0.f, TaskY = 0.f, TaskLeft = 0.f;         // EStep, where, seconds left or 0
	float Staff = 0.f, StaffLeft = 0.f, Warned = 0.f;                   // Staff 1: he stands where only staff may. StaffLeft: seconds until it counts against him. Warned: how often they sent him out
	float Bar = 0.f, BarX = 0.f, BarY = 0.f, BarDone = 0.f;             // EBar, where, 0..1 cleared
	float Alley = 1.f, Furs = 0.f, Lever = 0.f, FirstSide = 0.f;        // this night: car in the alley or on the street, place of the furs 0..3, of the fuse lever 0..1, first attack from 0 the street or 1 the alley
};

struct JobPlan {
	EStep Task = EStep::None; Pt TaskAt; float TaskLeft = 0.f;
	EBar Bar = EBar::None; Pt BarAt; float BarDone = 0.f; bool bClear = true; // bClear: the car may come all the way
	int Furs = 0, Lever = 0, Warned = 0; float WarnedAgo = 99.f, StaffLeft = 0.f;
	void Begin(Job& J);
	void Step(Job& J, float D);
	HeistShow Show(const Job& J) const;
};
static_assert(sizeof(HeistShow) == 15 * sizeof(float) && sizeof(StepTexts) / sizeof(StepTexts[0]) == size_t(EStep::Count));

} // namespace nr
