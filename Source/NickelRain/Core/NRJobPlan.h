// Night Deposit core: what differs from night to night at the pawnshop, and the small steps between the big ones. The bodies are in NRJobPeople.h.
// The seed chooses once in Begin: the player can see each of these while he looks the shop over, and "Try again" keeps the seed.
#pragma once
#include "NRRoom.h"
#include <cstdint>
#include <vector>

namespace nr {
class Job;

enum class EStep : uint8_t { None, RollVan, CutGate, WalkOut, Watch, ClearCar, Drops, Scout, TieUp, Patch, Shout, Swap, Count }; // beside EGoal: when it is not None the screen shows it before the goal
struct StepWords { const char* Head; const char* Say; };
constexpr StepWords StepTexts[] = {{"", ""}, {"Clear the way for the car", "A van stands where Augie has to stop. Hold use at its door and it rolls away."}, {"Clear the way for the car", "The alley gate is chained. Hold use at the chain."}, {"You are being sent out", "Leave the back room. A second time they will remember your face."}, {"A patrolman walks past", "Keep out of the light of the window until he is gone."}, {"Police where the car stops", "Augie waits round the corner. Drive them away and he comes."}, {"Fill up your ammunition", "Walk over what the police have dropped."}, {"Look out for the next squad", "Look out here for a moment. Then the crew is ready for them."}, {"Tie up a hostage", "Hold use beside him. Each one makes them wait longer, and you can trade him for a friend."}, {"Patch yourself up", "Put down your doctor's bag. Hold use at it: it heals you and takes back a fall."}, {"Keep them in the shop", "Shout with {shout}, and they lie down before they run. Who lies there can be tied up."}, {"Trade a hostage", "The line is cut, so the captain waits outside. Hold use beside somebody you have tied."}};
enum class EBar : uint8_t { None, Van, Gate }; // what stands in the way of the car

struct NightPlan { bool bAlley = true; EBar Bar = EBar::None; int Furs = 0, Lever = 0, Side = 0; }; // what the seed of a night decides before it begins: what the tip tells him at the table. bAlley: where the car comes when it gets loud. Side: where they come from first, 0 the street, 1 the alley
constexpr const char* NightTexts[5][4] = {{"When it gets loud, the car comes to the street", "When it gets loud, the car comes to the alley"}, {"Nothing stands in the way of the car", "A van stands where the car has to stop", "The gate of the alley is chained"},
	{"Furs on the rack and in the wardrobe", "Furs in the window and in the wardrobe", "Furs on the front shelf and on the rack", "Furs on the rear shelf and in the window"}, {"The fuse lever is where it always was", "The fuse lever is in its other place"}, {"They come from the street first", "They come from the alley first"}};
constexpr const char* NightSays(const NightPlan& N, int Line) { return NightTexts[Line][Line == 0 ? int(N.bAlley) : Line == 1 ? int(N.Bar) : Line == 2 ? N.Furs & 3 : Line == 3 ? N.Lever & 1 : N.Side & 1]; } // Line 0 to 4

struct HeistShow { // for the screen, all float: the block goes into the state as it is
	float Task = 0.f, TaskX = 0.f, TaskY = 0.f, TaskLeft = 0.f;         // EStep, where, seconds left or 0
	float Staff = 0.f, StaffLeft = 0.f, Warned = 0.f;                   // Staff 1: he stands where only staff may. StaffLeft: seconds until it counts against him. Warned: how often they sent him out
	float Bar = 0.f, BarX = 0.f, BarY = 0.f, BarDone = 0.f;             // EBar, where, 0..1 cleared
	float Alley = 1.f, Furs = 0.f, Lever = 0.f, FirstSide = 0.f;        // this night: car in the alley or on the street, place of the furs 0..3, of the fuse lever 0..1, first attack from 0 the street or 1 the alley
};

struct JobPlan {
	EStep Task = EStep::None; Pt TaskAt; float TaskLeft = 0.f;
	EBar Bar = EBar::None; Pt BarAt; float BarDone = 0.f; bool bClear = true; // bClear: the car may come all the way. BarAt: where it is now, also while it rolls; a van always looks towards -x
	int Furs = 0, Lever = 0, Warned = 0; float WarnedAgo = 99.f, StaffLeft = 0.f;
	static constexpr Pt VanAt{1.7f, -7.8f}, VanTo{-6.4f, -7.4f}, GateAt{8.4f, 14.2f}; static constexpr float VanTime = 3.5f, GateTime = 1.f, FarAway = 15.f, HelpAfter = 25.f, SentOut = 6.f, SentAgain = 60.f, LookAgain = 18.f, Closing = 20.f; // Closing: the hour
	static constexpr Pt LookFrom[2] = {{-0.6f, 0.9f}, {2.75f, 10.1f}}; // where he looks out for the next squad: the window, the alley door
	bool bFar = false, bOut = false, bTold = false; int Helper = -1, BarSlot = -1, BeatId = 0, Leg = 0; float Called = -1.f, HelpFor = 0.f, NoIn = 0.f, OutIn = 0.f, Late = 0.f, BeatIn = 10.f, BeatWait = 0.f, ScoutFor = 0.f, QuietIn = 0.f, Seen[2] = {-99.f, -99.f}, StepAge = 0.f, GuardFor = 0.f, ElseFor = 0.f, Alone = 0.f; Pt Else; /* where he guards when nobody is to be seen from the usual places */ std::vector<Pt> OutPath; // Helper: who of the crew clears the way. Called: seconds since Augie has been called. BeatId: the patrolman who walks past while the drill runs quietly. Seen: when he last looked out at the window and at the alley door. StepAge: how long the small step stands there. GuardFor: so long the sign still says that a wave is on. Alone: how long nobody has been in sight while it is loud
	static constexpr float Keep = 2.5f, Least = 1.2f;                // a small step stays at least so long, unless it is done or cannot be done any more: the sign must be read. Least: even then
	static NightPlan Tonight(uint32_t Seed);                  // the same dice as Begin, without a job
	void Begin(Job& J);
	void Step(Job& J, float D);
	Pt CarStand(const Job& J) const;                   // where Augie stops tonight
	Pt Hand(Pt From) const;                            // where to put the hands on what stands in the way
	float Work() const { return Bar == EBar::Van ? 3.f : 4.f; }
	bool Waits(const Job& J) const;                    // he is ready to turn in, but somebody is just clearing the way
	void TurnsIn(Job& J);                              // now it is decided how far he comes
	void Clear(Job& J, int Who);
	void HandOver(Job& J);                             // the streets take over
	bool Refuses(Job& J, uint32_t New, bool bTakes);   // by day, and with the mask in the open shop: says NotByDay, at most every two seconds
	void Bars(Job& J) const; void Roll(Job& J, float D); void Staff(Job& J, float D); void Beat(Job& J, float D); void Lull(Job& J, float D); bool Holds(const Job& J) const; EStep Choose(const Job& J, Pt& At) const; bool Ready(const Job& J) const; void ShowOut(Job& J, Pt To, float D);
	HeistShow Show(const Job& J) const;
};
static_assert(sizeof(HeistShow) == 15 * sizeof(float) && sizeof(StepTexts) / sizeof(StepTexts[0]) == size_t(EStep::Count));

} // namespace nr
