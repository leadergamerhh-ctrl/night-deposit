// Night Deposit core: Dot, Sal and Augie, and the people who only wanted to get home.
#pragma once
#include "NRPolice.h"

namespace nr {

enum class EOrder : uint8_t { Follow, Hold, TakeBag, Revive, Car, Count };
enum class EMate : uint8_t { Outside, Follow, Hold, Fetch, Load, Fix, Revive, ToCar, InCar, Arrested };
enum class EBag : uint8_t { None, Cash, Silver, Jewels, Furs, Count };

struct Mate : Body {
	EMate Task = EMate::Outside;
	EOrder Order = EOrder::Follow;
	Pt Goal, OrderAt, Slot;
	int Target = 0, Bag = 0, Helps = -1; // Bag: id of the bag on his back
	float React = 0.f, FireIn = 0.f, Burst = 0.f, Reload = 0.f, HurtAgo = 9.f, Armour = 60.f, DownLeft = 0.f, ReviveFor = 0.f, NextThink = 0.f, NextPath = 0.f, NextSay = 0.f, Stuck = 0.f, UseFor = 0.f, Aside = 0.f;
	int Mag = 0, Downs = 0, Shots = 0;
	Pt AsideTo, Last;
	std::vector<Pt> Path;
	bool Up() const { return Health > 0.f && Task != EMate::Arrested; }
	bool Down() const { return Health <= 0.f && Task != EMate::Arrested; }
};

enum class ECiv : uint8_t { Stroll, Browse, Frozen, Floor, Tied, Flee, Told, Gone };
struct Civ : Body {
	ECiv Task = ECiv::Stroll;
	bool bInside = false, bSaw = false, bClerk = false, bSent = false; // bSent: traded, he goes home and is not called back
	float Left = 0.f, Alarm = 0.f, NextThink = 0.f, Stuck = 0.f; // Alarm 0..1: about to call for help
	Pt Goal, Last, Seen;   // Seen: where the thieves were when he ran
	std::vector<Pt> Path;
};

} // namespace nr
