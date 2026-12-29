#pragma once
#include "CoreMinimal.h"

class ANRFx;
class ANRHands;
class ANRPeople;
class ANRPlayController;
class ANRPlayPawn;
class ANRScreen;
class ANRSound;
class ANRTown;
class UStaticMesh;
namespace nrg { class Flow; struct Moment; }
namespace nrt { struct Turn; }

/** Everybody who shows a part of the game, so that one can ask the other. Any of them can be null: ask before use. */
struct FNRParts
{
	nrg::Flow* Game = nullptr; // only the screen calls what changes it, and only the functions under "what a menu may do"
	ANRPlayController* Player = nullptr;
	ANRPlayPawn* Eye = nullptr;
	ANRTown* Town = nullptr;
	ANRPeople* People = nullptr;
	ANRHands* Hands = nullptr;
	ANRFx* Fx = nullptr;
	ANRSound* Sound = nullptr;
	ANRScreen* Screen = nullptr;
};

/**
 * One part of the picture or the sound. ANRPlayController calls all parts in every picture, one after another: town, people, hands, effects, sound, screen.
 * Nobody ticks by himself, nobody changes the rules, and nobody keeps a reference to the Moment: it is only good until Show returns.
 */
class FNRPart
{
public:
	virtual ~FNRPart() = default;
	/** Once, when the map runs. Load models here, never while playing. */
	virtual void Begin(const FNRParts& All) { Parts = &All; }
	/** A new world: put everything back to how a night begins. Comes right before Show. */
	virtual void NewJob(const nrg::Moment& M) {}
	/** Every picture, also while paused (then M.bStill, and M.Dt is 0). */
	virtual void Show(const nrg::Moment& M) {}
	virtual void End() {}
protected:
	const FNRParts* Parts = nullptr;
};

/** From the frame of the rules into Unreal's. The only place where Game/ does it. */
namespace NRPlace
{
	/** Metres of the rules to centimetres of Unreal. */
	NICKELRAIN_API FVector At(float X, float Y, float Z);
	/** For anything that stands upright and looks along +x in its own model. */
	NICKELRAIN_API FRotator Facing(float Yaw);
	NICKELRAIN_API FRotator Turned(float Pitch, float Yaw, float Roll);
	/** A model by its asset name in /Game/NickelRain/<Folder>. Null and one line in the log when it is missing. */
	NICKELRAIN_API UStaticMesh* Model(const TCHAR* Name, const TCHAR* Folder = TEXT("Models"));
}
