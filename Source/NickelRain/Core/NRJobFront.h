// Night Deposit core: the police of the job as the player reads them: how near a wave is to breaking, from which side they come, which specialist has just come. The bodies are in NRJobPolice.h.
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
	static constexpr float Tell = 1.5f; // from his call-out to the first thing a specialist does
	EKind New = EKind::Watchman; int NewWho = 0; float NewIn = 0.f, SideLeft = 0.f;
	void Arrives(Job& J, const Cop& C);              // called for every specialist who comes
	bool MayAct(const Cop& C) const { return C.Id != NewWho || NewIn <= 0.f; }
	void Step(Job& J, float D);
	FrontShow Show(const Job& J) const;
};
static_assert(sizeof(FrontShow) == 9 * sizeof(float));

} // namespace nr
