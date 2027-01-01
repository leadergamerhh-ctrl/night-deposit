// Night Deposit core: the police of the job as the player reads them: how near a wave is to breaking, from which side they come, which specialist has just come. The bodies are in NRJobPolice.h.
// Also the rules of a fair fight: who may shoot, who comes how near, when a pause is a pause, who watches the car and who calls for more.
#pragma once
#include "NRPolice.h"

namespace nr {
class Job;

struct FrontShow { // for the screen, all float
	float Nerve = 0.f;                                                  // 0..1: at 1 the wave breaks
	float Side = 0.f, SideLeft = 0.f;                                   // this squad comes from 0 the street, 1 the alley, 2 both; seconds until the next side, 0 when nobody comes
	float New = 0.f, NewWho = 0.f, NewX = 0.f, NewY = 0.f, NewIn = 0.f; // EKind of the specialist who came last, his id and place, seconds until he may act. New 0: nobody
	float More = 0.f;                                                   // men of this wave who have not come yet
};

struct Front {
	// numbers by level: easy, normal, hard
	static constexpr float Tell = 1.5f;                                 // from his call-out to the first thing a specialist does
	static constexpr float SideFor = 20.f, Ahead = 3.f;                 // so long they come from one side; so long before the change it is called out
	static constexpr int TwoFrom = 3, RoofFrom[] = {4, 4, 3};           // first wave with two sides at once, first wave over the roof
	static constexpr int FirstMen[] = {2, 3, 4}, CarCrew[] = {2, 2, 3}, Calls[] = {1, 1, 2}, CallMen[] = {2, 3, 4};    // before the first wave: who comes first, how many in each police car, how often one of them telephones for more, and how many come then
	static constexpr int Cordons[] = {1, 2, 3};                         // 1: the men of the second car stay outside, 2: also those who were called, 3: everybody after the first two
	static constexpr float HoldMost[] = {40.f, 40.f, 40.f}, HoldNear = 17.f; static constexpr int HoldMen = 2; // so long Augie waits round the corner while so many of them stand where he has to stop, if he was called before the first wave
	static constexpr float CallTime = 4.f, CallAgain = 8.f;
	static constexpr int CarMen[] = {1, 3, 5}, FaceMen[] = {2, 2, 3};   // how many wait at the car; how many come nearer to him than FaceFar
	static constexpr float FaceFar = 4.2f, TruceNear = 3.f, TruceOut = 8.f, AngryFor = 4.f;
	static constexpr float BlindOdds = 0.35f, BackError = 1.5f, BackTell = 1.3f; // Back: he does not have this man in his picture yet

	EKind New = EKind::Watchman; int NewWho = 0; float NewIn = 0.f;
	int Side = 0, Next = -1, Turns = 0; float SideLeft = 0.f;           // Next: the side that has been called out, -1 for none
	int Early = -1;                                                     // the side of the coming wave, when Dot has called it before the others know
	int Turn(const Job& J, int Wave) const;                            // the side they take next
	bool bGasAgain = false, bMarkFired = false, bShow = false; float Bare = 0.f; /* how long nobody was to be seen from the window of the shop. */ /* bShow: who was called comes along the street, where he is seen */ int MarkAgain = 0; bool bRoofDone = false; int RoofLeft = 0;                           // two men of this wave
	bool bCarKnown = false, bCallOut = false; int Called = 0, Joined = 0; float NextCall = 0.f, NextDuty = 0.f; // Joined: called for, not yet here
	float CarHeld = 0.f; bool bCarHeld = false, bEarly = false;         // Augie waits: police at his place. bEarly: he was called before the first wave
	Pt HeldAt; float HeldFor = 0.f, HeldAge = 99.f;                     // how long they have had him in one place: only what they saw themselves
	int Word = -1; float WordFor = 0.f;                                 // a line of the crew that waits for its turn

	void Begin(Job& J);                              // it gets loud
	void Arrives(Job& J, Cop& C);                    // called for every specialist who comes
	bool MayAct(const Cop& C) const { return C.Told <= 0.f; }
	void Acts(Job& J, Cop& C);                       // the first thing a specialist does
	void Step(Job& J, float D);
	FrontShow Show(const Job& J) const;
	bool Calm(const Job& J) const;                   // a pause, the breath of the last push, or the warning before a wave
	bool Truce(const Job& J, const Cop& C, int I) const; // nobody has a reason to shoot: not he at thief I, not thief I at him
	int Shooters(const Job& J, const Cop& Not) const; // how many have the player in their sights now
	bool Slot(const Job& J, const Cop& C) const;     // may this man take aim at the player as well?
	int Nearer(const Job& J, const Cop& C, float L) const; // policemen who stand nearer to the player than L
	float Space(const Job& J, const Cop& C) const;   // how near he goes to the player, 0 when it does not matter
	float Takes(const Job& J, const Cop& C, int I, float L) const; // seconds until he is sure of what he sees
	bool BehindMe(const Job& J, const Cop& C) const; // out of the picture of the player
	void StepOut(Job& J, bool bKnown);
	void Withdraw(Job& J);
	void Call(Job& J, int Which);                    // announce a side
	bool Duty(Job& J, Cop& C);                       // true: he has something else to do than to fight
	bool OnRoof(Job& J, Cop& C, float D);
	bool OnCall(Job& J, Cop& C, float D);
	bool Round(Job& J, Cop& C, Pt Where);            // the way to him that nobody else takes
	void Blind(Job& J, Cop& C);

private:
	void Sides(Job& J, float D);
	void HoldCar(Job& J, float D);
	void Send(Job& J);
};
static_assert(sizeof(FrontShow) == 9 * sizeof(float));

} // namespace nr
