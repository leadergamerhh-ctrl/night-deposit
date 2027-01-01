// What NRHands.cpp and NRHandsBench.cpp share: the state of the hands and the turn from their frame to Unreal's.
#pragma once
#include "Game/NRHands.h"
#include "Game/NRHandsSums.h"

struct FNRArmsAt { const nrh::Arms& A; const nrh::Pose& Root; };

struct FNRHandsWork
{
	struct FThing { int32 Key = 0; const char* Name = nullptr; bool bUsed = false, bSeen = false; };
	nrh::Worker Now;
	std::vector<int> ViewNode;                        // node of each model of the view
	std::vector<bool> ViewSeen;
	int32 MaskNode = -1;
	bool bHeld = false;                               // the camera or the sausage is in his hands, the arms belong to it
	bool bMask = false, bArms = false, bArmsTold = false;
	TArray<FTransform> Rest;                          // for each bone of SK_Arms as it came in: from its place there to how the rules' rest pose has it
	TArray<int32> Bone;                               // which bone of nrh::Bones it is, or -1
	FTransform RootBack;
	std::vector<FThing> Things;
	float Spin = 0.f, Time = 0.f;                     // of the bit
	FVector4 CordAt = FVector4(0, 0, 0, -9);
	bool bCord = false;
	// the eye of this picture, for Muzzle and Port
	nrt::Sight Sight;
	bool bGun = false;
};

// The frame of the hands (x right, y up, -z ahead, metres) to Unreal's (x ahead, y right, z up, centimetres)
inline FVector InView(const nrh::V3& P) { return FVector(-P.Z, P.X, P.Y) * 100.0; }
inline FQuat InView(const nrh::Quat& Q) { return FQuat(Q.Z, -Q.X, -Q.Y, Q.W); }
inline FTransform InView(const nrh::Pose& P) { return FTransform(InView(P.Q), InView(P.P)); }
