# NIGHT DEPOSIT: build spec for version 2

**Since 2026-12-30 the browser game is frozen (`CLAUDE.md`, rule 16).** Where this file asks for something in the browser or in `Web/src` or `Web/tests`, build and prove it for Unreal instead (`Docs/UNREAL_GAME.md`).

One source of truth for everyone who builds. `GAME_CARD.md` and `DESIGN.md` say what the game is; this file says how the parts fit. If the code has to differ, change this file in the same step.

## 1. Frame of reference
Metres. The rules frame is the pawnshop frame that already exists: x across the shop, y from the street wall (0) to the alley wall (11).
The street lies at negative y. Art from `Art/render_street.py` sits at rules = art - (5.5, 10.1).

| Strip | y |
|---|---|
| Alley behind the shop | 11 and up |
| Shop inside, x from -4.2 to 4.2 | 0 to 11 |
| Near sidewalk | -4.1 to 0 |
| Road, two lanes and parking on both sides | -16.1 to -4.1 |
| Far sidewalk, far buildings start at -20.2 | -20.2 to -16.1 |

The gap between the pawnshop and the Velvet Hour (x 4.5 to 6.7) is a walkway from the street to the alley. Height is only used for sight and for marksmen on roofs; everybody walks at ground level. Browser: three.js (x, height, y) as function `at` in `Web/src/gfx.js` does. Unreal: (x*100, -y*100, z*100), yaw negated.

## 2. The parts
| Part | Files | Job |
|---|---|---|
| World | `Core/NRWorld.h`, `Core/NRDistrictMap.h` (generated), `Art/district.py`, `Art/kit_data/district.json`, `Web/export_district.py`, `Web/data/district*` | Layout, collision, sight, paths, roads, spawn points, cover, and the picture of it |
| Job | `Core/NRJob.h` (plus small headers beside it), `Tests/job_*` | Everything from looking around to getting paid |
| Drive | `Core/NRDrive.h`, `Tests/drive_*` | Cars, traffic, people on the street, heat, pursuit |
| Gear | `Art/kit/arsenal.py`, `Art/kit/crew.py`, `Web/export_arsenal.py`, `Web/data/arsenal*`, `Web/data/crew*` | Guns, hands, masks, bags, drill, police kit, animations |
| Sound | `Web/src/audio.js`, `AudioSource/`, `Web/data/voice/`, `Web/data/sfx/` | Voices, guns, music, ambience |
| Game | `Web/src/*` except `audio.js` (`camera.js` keeps the view out of walls, `hands.js` moves hands and guns, `room.js` is the gray room, `input.js` keys, mouse and controller), `Web/index.html`, `Web/style.css`, `Web/bridge_job.cpp`, `Web/build.sh` | What the player sees and does |

Rules: only `Core/` decides what happens. The view reads state and cues and sends input. All `Core/` code is header-only C++17 without engine code, uses `nr::Dice` for chance, gives the same result for the same seed and input, never allocates without limit, and costs under 2 ms for each 1/60 s step with 14 police, 3 crew and 12 civilians in WebAssembly.

## 3. World, `Core/NRWorld.h`
```cpp
namespace nr {
struct Spot { Pt At; Pt Face; float Z = 0.f; int Kind = 0; };           // cover (1 low, 2 tall corner), spawns, marksman posts
class World {
public:
	Room& Shop;                                    // doors, power, smoke inside, as today
	explicit World(Room& InShop, bool bGray = false); // bGray: the plain test room (namespace graymap) instead of the city
	bool Inside(Pt P) const;                       // in the shop
	bool Free(Pt P, float Radius = 0.27f) const;
	Pt Nearest(Pt P) const;
	bool Home(Pt P) const;                         // inside the crew's garage or its shooting lane
	bool Linked(Pt P) const;                       // can he walk from here to the rest of the town
	Pt Rescue(Pt P) const;                         // where somebody goes who ended up where nobody can be: closed in, or outside the town
	Pt Slide(Pt From, Pt By) const;                // walking, inside and outside and through open doors
	bool Sees(Pt A, float ZA, Pt B, float ZB) const; // walls, cars, doors, smoke
	std::vector<Pt> Path(Pt A, Pt B) const;        // under 1 ms on average; the shop's street door, back door and alley connect both parts
	int Walls(Pt A, Pt B) const;                   // for sound
	// heights for the player: metres, 0 is the pavement, the road -0.13. The city is flat apart from the hotel's steps; the gray room is not
	float Floor(Pt P, float Z) const;              // what carries feet that are at Z, never more than StepUp (0.30) above them
	float Roof(Pt P, float Z) const;               // the lowest underside above them, 99 in the open
	bool Fits(Pt P, float Z, float Tall) const;    // room for a body this tall, rolling cars counted; so does Gap()
	Pt Walk(Pt From, Pt By, float Z, float Tall) const; // Slide() with steps, slopes and low ceilings
	void Rolls(int Who, const std::vector<Car>&); void Stands(int Who, std::vector<Pt>); // what moves near the player, told anew before each picture: cars, people. Who: 0 the job, 1 the streets
	Pt Past(Pt From, Pt To, float Z, float Tall, float Dt) const; // after Walk(): cars and people that move stop him or push him aside, never at a jump. A friend or customer in his way holds him up for a third of a second, then they squeeze past each other; police always block
	Vault Over(Pt At, Pt Dir, float Z) const;      // low thing ahead, up to 1.12 m: where he lands, and whether on it or behind it
	int Corner(Pt At, Pt Dir, float Z) const;      // tall corner to lean from: -1 left is open, 1 right, 0 none
	bool Low(Pt At, Pt Dir, float Z) const;        // low cover ahead that he can look over
	float EyeRoom(Pt At, Pt Side, float Z, float Want) const; // how far the eye may move that way and keep 0.12 m to every wall
	float Gap(Pt P, float Z, float Most) const;    // metres to the nearest solid, 0 inside one
	bool Wet(Pt P) const;                          // rain outside, the patch in the gray room; not under the roofs of Roofed(P): garage, hotel, cafe
	const std::vector<Spot>& Cover() const;        // at least 40 around the shop, inside and outside
	const std::vector<Spot>& Spawns() const;       // police arrive here, out of the player's sight, at least 6 in 3 directions
	const std::vector<Spot>& Posts() const;        // marksman posts across the street
	struct Lane { Pt A, B; int Next[3]; float Speed; bool bWalk; };
	const std::vector<Lane>& Lanes() const;        // road graph for traffic, and sidewalks for people
	bool bShutterOpen = false, bBackOpen = false;  // the shop's street and back doors
};
}
```
Beyond the interface above, `NRWorld.h` also offers: `Reach` (how far a bullet gets, 0..1), `Clear`, `Ground` (road is 0.13 lower), `OnRoad`, `Places()` / `Find("hideout")`, `Cars()` / `Leave(id)` / `Park(at, face, model, who)` / `Own(id, who)` (standing cars are walls, sight blockers and cover; a car that drives off must `Leave`, one that stops for good must `Park`). `Cars()` is the one list of everything that stands: `who` 0 is a car of the job, which the job shows and moves (`nj_things`), 1 a car of the streets (`nj_cars`). `Drive` reads the list before every step, so traffic goes round the job's cars. `Job::HandOver()` gives them to the streets, at the getaway and for a walk without a job. `Job::CrewHome()`, called after it for such a walk, puts Dot, Sal and Augie at `home_dot`, `home_sal` and `home_augie`; whoever pushes one of them aside sees him step back. `Rolls(who)` without a list reads what the other side has on the move. A friend who blocks the way gives in after 0.7 s of pushing, `PushBox` (how a car gets out of what it hit), `Signal(lane, clock)` (0 red, 1 amber, 2 green; rules and picture both ask it). `Lane` has four more fields at its end: `Junction`, `bNorthSouth`, `Kind` (0 street or pavement, 1 turn or crossing, 2 back lane: alley, yard, opening, garage; traffic stays out of them) and `From`. Back lanes join one another, and both lanes of every street they meet, without a gap: one that ends on a street lane does so anywhere along it, one that leaves a street lane names it in `From` (else -1). Paths go through a closed shop door at a cost of 14 m: whoever walks there has to open it. `Face` is always a unit vector.

The picture of the district is loaded by the module `Web/data/district.js` (belongs to World), not by generic chunk code: about 45 materials go into one palette, so a whole building is one instanced draw call. `const d = await District.load(U, 'data/', say); scene.add(d.group); d.update(camera, clock, dt)`. `U` is the shared uniform block of `gfx.js` (it uses `uTime, uTown, uL, uLd, uLc, uFog, uFogC, uRain, uWet, uMirror, uMirrorM`), so torches, flashes, lightning, power cuts and the mirror work on it. Detailed models are on layer 0, cheap ones for the mirror on layer 1. `d.lamps` lists lamps and neon for the view's own lights, `d.dry` the roofed areas, `d.lightAt(x, y, h)` the street light for people and cars, `d.park(id, on)` hides or shows a parked car, `d.cars.add(model)` gives a movable car.

District for this version: at least 3 by 2 blocks, about 220 by 160 m, made from the finished building families, with the elevated railway over one street, one alley network, the hideout garage about 150 m of driving away from the pawnshop, and at least two different routes between them. Places on the map have ids and names: pawnshop, hideout, cafe till, hotel desk, newsstand, delivery truck, two police call boxes, five secrets. `Place::Kind`: 0 job, 1 hideout, 2 small score, 3 call box, 4 secret, 5 a mark on the way (alley, yard, cut, court, square, back_gate, garage_door, phone_booth), 6 a job for later (bank_front, bank_side, bank_back), 7 where one of the crew waits (crew_...), 8 in the garage (home_...). The graph of areas, locks and ways is in DESIGN.md. `Art/kit_data/district.json` and `Web/data/district.json` also hold `landmarks` [id, name, x, y, height], `streets` [name, x0, y0, x1, y1], `junctions` [name, x, y] and `teach` [climb or slide, x, y, height].

## 4. The job, `Core/NRJob.h`
The existing `Heist` class stays the quiet half. `Job` owns one `Heist` and adds the rest. It must keep every quiet rule working (all 224 heist checks stay green).

**Stages:** `Look` (no mask, free to walk the street, look in, mark ways in) > `Quiet` (masked, existing rules) > `Loud` > `Getaway` > `Paid` or `Lost`. Loud can also start straight from `Look`: pull the mask on, walk in the front.

**Mask:** hold 1.2 s. Without a mask no gun, no gadgets, no breaking in; police and people ignore you. With it, anybody who sees you on the street raises the alarm within 3 to 6 s.

**Watchman's clock (quiet):** the watchman must punch a time clock in the back room every 90 s. When he is down, the crew must punch it: at most 3 times, needs his key (picked up when he goes down). Missed: the exchange rings the shop, and 20 s later the alarm goes out unless the line is cut; then a patrolman walks over instead.

**Ways to open the safe:** dial by hand (existing, silent, no gun meanwhile) or drill: place it (4 s), 150 s on Normal (110, 150, 190), runs on the back-room circuit, jams 2 or 3 times (fix 5 s, Augie fixes by himself), loud inside the shop.

**Loot and bags:** safe: 2 cash, 1 silver, 1 ledger page (not a bag, in a pocket). Shop floor: 3 jewellery bags from the glass counters (smash 0.6 s, then bag 2 s), 2 bags of furs and instruments. Weight: cash and jewellery walk at 85 %, furs 80 %, silver 60 %. No sprint with a bag. Throw up to 6 m. Minimum for full pay: the ledger page and 3 bags. Leaving without the page pays half. Full score: all 8.

**Getaway car:** quiet: waits in the alley. When it gets loud it pulls out and is gone when nobody sees it any more; on the way in and out it brakes for people and cars. Loud: Augie calls it when the drill passes 50 % or the safe opens, whichever is first, or when the player orders it earlier. It arrives 75 s later in the street or the alley (the free side). Getting in starts 8 s in which the crew runs to the car; it leaves as soon as all are in, and stepping out stops the count. Load by throwing or carrying. The player leaves by getting in. Then `Getaway` runs on `NRDrive.h` until the hideout.

**Player:** 100 health, 60 armour that comes back 3 s after the last hit. At 0: down, can shoot the revolver, 30 s to be revived (4 s). Health comes back by itself only up to 40, 3 a second, 7 s after the last hit; more needs the doctor's bag. Fourth time down: arrested. When the player is arrested the view moves to a standing crew member, who trades a tied hostage for you once in each job (see 11.11). Arrested crew can be traded for one hostage in the pause between waves. Nobody standing: `Lost`.

**Guns** (all original designs and names):
| Id | Name | Magazine, reserve | Damage body, head | Shots a second | Range, note |
|---|---|---|---|---|---|
| 0 | Alderman revolver | 6, 36 | 45, 110 | 2.6 | 40 m, everyone has it |
| 1 | Harbor pump gun | 6, 30 | 8 pellets of 16 | 1.1 | falls off after 9 m, shell by shell |
| 2 | Riveter submachine gun | 40, 160 | 19, 40 | 10.5 | 25 m, climbs |
| 3 | Longshore rifle | 5, 35 | 80, 220 | 1.3 | 80 m, scope |
Reload times 2.2, 0.55 for each shell, 2.8, 2.6 s. Spread grows with movement and fire, shrinks when aiming. Each downed officer drops 10 % of the full reserve for both guns, rounded up, double for a gun under 25 %, taken by walking within 1.2 m. One deployable: doctor's bag (3 uses) or ammunition crate (3 uses).

**People inside and outside:** 3 to 8 civilians by time and place. Shout (12 m): civilians get down for 20 to 40 s. Tie (1.5 s, 6 ropes). A free frightened civilian runs and tells the police what they saw. Every tied hostage makes the pause between waves 6 s longer (up to 4). Hurting a civilian costs 25 % of the pay and stops trades.

**Police clock, Normal:** alarm; 25 s: 2 patrolmen; 55 s: two squad cars with 4. Then waves: 8 s warning (bullhorn, sirens), 70 s assault with at most 9 alive, 28 s pause (they fall back and shout). A wave that is beaten ends early (11.2). Each wave brings one new problem: riot officer, gasser, marksman, Bulldog; the lineman comes in any wave while the drill runs (11.3). Waves 1 to 4 get harder; from wave 5 on only small steps, so a slow crew is squeezed but not cheated. Easy: at most 6 alive, damage 65 %. Hard: at most 13, damage 135 %. Police know only what somebody saw or heard and told by voice or whistle. They use cover, move in pairs, wait at doors, throw gas at campers, surrender when alone, hurt and shouted at. They never appear in view and never shoot without a tell of at least 0.35 s.

**Crew AI:** follow, hold a spot, cover the player, revive first the player and then each other, move bags by themselves when no police are within 15 m (orders come first), keep out of the player's line of fire, never block a doorway for more than 0.5 s, step aside when pushed. They do about 40 % of the damage on Normal: useful, never playing the game for you. Orders: follow me, hold here, take that bag, revive, get to the car. They speak when it matters. They wait outside while the job is quiet and come in on the mask signal or when it goes loud.

**Pay and memory:** bags x value x difficulty, minus penalties, split four ways, player's share to the bank. Tricks to buy (8) and guns. After the job `GossipNet` takes what survivors saw: ways in, drill, gas, trap, faces, the car. New counters: steel shutter, second bell on its own battery, sergeant on the street, roadblock on the way to the hideout, reinforced safe door. Every counter must be noticed and must have an answer.

## 5. Driving and the district, `Core/NRDrive.h`
Arcade cars with weight: three gears, grip by ground (road, pavement, alley; dry, wet), weight shift, handbrake, kerbs, body roll values for the view; no tunnelling at 30 m/s; damage from hits, which slows the player's car and never stops it for good. A car that is stuck, on its side or on its roof comes free by itself while the gas or reverse is held: after 1.4 s without getting anywhere (3.6 s with a policeman's car within 14 m, which keeps the chase as hard as it was) it looks through every position within 9 m for a way out, first round everything, then by pushing standing cars aside (never the police), then in smaller steps close to the stone, and glides along it in a few moves. A car that posts close in on all sides is lifted over one after the third search in vain, only while nobody is after him. A squad car that boxes it in stays in the way. While it glides nobody gets out (about 2 s; 2.25 s was the longest in 21 hours of blind driving, with the waiting for a car it pushes aside). 1000 of 1000 starts close to walls come free in under 10 s with gas alone and with reverse alone; from 9456 places reached in 10.4 hours of blind driving gas or reverse always freed it, the slowest after 7.8 s (`drive_sim --stuck 5.2` with 20001 and 30001; in 21 of them only one of the two did). **Cars never stand in each other:** they shove, and where walls let neither give way nobody gets deeper; the deepest was 0.10 m (`Drive::Into`, checked in `drive_tests` and in every chase of `drive_sim`). The numbers are held by `Tests/drive_tests.cpp` (`--table` prints them). **The camera behind the car** (`Web/src/drive.js`) moves at most 22 m/s against the car, 0.37 m from one picture to the next at 60 a second; and turns at most 9 radians a second; it looks half a second ahead, goes in before a wall reaches it, rounds a corner that comes between, rises when the plain view is shut and is down again within a second once that is free. Only getting in, looking behind, coming back from the seat (Q) and walls that leave it no way through are cuts. At rest no lamp or post stands within 1.6 m before it. `Web/tests/phase2/chase.js` holds this. One car row of `nj_cars` is `Drive::CarFields` numbers; heave is the height of the body in the world (road -0.13). Player can enter any parked or stopped car (1.2 s). At least 12 traffic cars and 24 people near the player, following lanes and lights, stopping for people, panicking at gunfire. **Heat** 0 to 4: seen crimes raise it, breaking sight for 25 s lowers it, changing cars or taking the mask off out of sight helps. Pursuit: up to 4 squad cars that follow, box in and set roadblocks on routes that avoid being unfair (a way round always exists). Lost when the car is stopped for 6 s with police beside it: then on foot, not game over. He may get in again; thrown out for the fourth time at the same spot, he is arrested faster than he can get in (`Drive::Thrown`). Paid, and printed in the paper, are the bags that come home with him; `JobResult::Lost` counts those left on the way (`Drive::BagsHome`). Arrested on a walk without a job: the town goes on, after 2.4 s he stands at the hideout, unmasked and not wanted (`Drive::Release()`).
Small scores (30 to 90 s, one idea each): cafe till, hotel desk, newsstand, delivery truck.

## 6. From the rules to the picture
`Web/bridge_job.cpp` exposes the following. All arrays are Float32 in one fixed buffer each; no allocation while playing.
```
nj_start(seed, level, gun1, deployable, bag, tricks)   nj_tick(dt)
nj_input(moveX, moveY, lookYaw, lookPitch, buttons)    buttons: 1 fire, 2 aim, 4 sprint, 8 crouch, 16 use (held), 32 reload, 64 shout, 128 throw bag, 256 mask (held), 512 melee, 1024 place deployable, 2048 gadget
nj_gun(slot)   nj_order(kind, x, y)   nj_dial(dir)   nj_handle()   nj_enter_car()
nj_state()  -> [stage, clock, x, y, yaw, health, armour, downed 0..1, masked, gun, magazine, reserve, spread, recoilPitch, recoilYaw, busyKind, busy 0..1, offerKind, offerTarget, bagKind, wave, wavePhase, phaseLeft, policeAlive, hostages, ropes, drill 0..1, drillState, power, bagsLoaded, bagsNeeded, bagsLeft, cash, clockDue, heat, carState, carX, carY, carYaw, rain, train, goalKind, goalX, goalY, speed, crouched, aiming, hidden, suspicion, noise]
nj_people() -> count, then for each: id, kind, x, y, yaw, speed, pose, poseTime, health, gun, flags, aimPitch
     kind 0 watchman, 1 patrolman, 2 riot, 3 bulldog, 4 gasser, 5 lineman, 6 marksman, 7 civilian man, 8 civilian woman, 9 Dot, 10 Sal, 11 Augie, 12 sergeant
     pose 0 stand, 1 walk, 2 run, 3 aim, 4 fire, 5 reload, 6 crouch, 7 crouch aim, 8 hands up, 9 down on knees, 10 tied, 11 hurt, 12 downed, 13 dead, 14 revive, 15 use, 16 carry walk, 17 throw, 18 phone, 19 punch, 20 cower, 21 drive
     flags 1 masked, 2 carrying bag, 4 seen by crew, 8 armour broken, 16 speaking, 32 torch on
nj_things() -> count, then for each: id, kind, x, y, z, yaw, state     kind 0 bag, 1 drill (only once somebody set it up; it hangs on the door of the safe and turns with it), 2 gas cloud, 3 smoke, 4 ammunition, 5 doctor's bag, 6 ammunition crate, 7 gadget, 8 broken counter, 9 squad car, 10 getaway car (id 599 comes or waits, 598 pulls out), 11 traffic car, 12 parked car, 13 roadblock, 14 grenade, 15 target of the gray room (state 1 fresh, 0 down)
nj_cues()   -> count, then for each: cue, who, x, y, z, x2, y2, z2, value     shots carry start and end point; hits carry body part and damage
nj_state(), behind the names above and the 18 crew numbers, from 137 on:
     eyeH eye above the feet, floor height of the feet, velX, velY m/s, slide 0..1, climb 0..1 (how much is done), climbH, lean metres to his right, air 1 while falling, rise m/s,
     wet, gray, corner -1 0 1 (could lean), aimIn 0..1 gun at the eye, stride 0..1 of two steps, landing 0..1, breath 1 while winded, lookUp sight pitch the rules use,
     wait (last number, 161): 1 while he has pressed fire and the gun is still on its way up from a run or a slide
     leaf0 to leaf7 radians each hinged leaf stands open: six door leaves, 6 the fuse box, 7 the safe. The leaves are solid: the view draws this angle and never swings a door by itself
nj_start with bag -9 opens the gray room: x 30 to 112, y 22 to 60, no people, five targets, three bags, one car
nj_place(x, y, yaw)  in the gray room on top of what stands there        nj_car(x, y, yaw)  the player's car, standing, for tests
nj_gap(x, y, z) -> metres to the nearest solid, 0 inside one, at most 0.5     nj_solid(x, y, z) -> 1 inside one     nj_floor(x, y, z)     nj_free(x, y, z, tall)
nj_sees(x, y, z, x2, y2, z2) -> 1 when nothing solid is in between          nj_room() -> text (JSON): marks, stations, cones, targets, wet patch
nj_pilot(dt, top speed m/s, cornering) -> throttle, steer (left is positive), 1 when it heads home, handbrake: what a decent driver would do; it moves nothing, a test presses the keys
nj_result() -> text (JSON) for the newspaper        nj_save() / nj_load(text)
```
Cues added at the end of the list for phase 2: Land (value: metres fallen), StoodUp. A bag in flight is listed where it is, from the hand to the landing place. GadgetPlaced and GadgetFired come in the same step for a thrown tool: the view shows the throw, the thing on the floor and its cloud.
**Tests of the feel:** `Web/tests/phase2/run.sh` presses real keys, moves the real mouse and holds a make-believe controller: feel, input, drive, camera, stuck, solid (traffic, fronts, ground, presses while the controls change), controls, seen (hands, flash, tools, bag, slide at every picture rate), drawn (every picture against the drawn triangles: shop, street, alley, corners, doors, car against the fronts, in and out of every kind of car, the camera among standing cars), gun (Q and trigger at every moment of a change and of a slide), whole (what is drawn is solid and what is solid is drawn: quiet, loud, walk; held is an arrest on a walk), play. See the head of `kit.js`.
Cue numbers live in one enum in `NRJob.h` and are exported by `nj_names()` as JSON, so nobody copies numbers by hand.

## 7. Feel targets
Input to visible answer: next frame. Every shot: gun kick, muzzle light, sound with a tail that differs inside and outside, tracer or smoke, hit mark, a reaction of the person hit, shell on the floor. A finished job from a cold start takes 8 to 14 minutes loud, 6 to 12 quiet. First run on Easy: a new player should leave with the minimum in most attempts.

## 8. Limits for the browser version
Whole download under 75 MB and no file over 12 MB, no network calls, no eval beyond WebAssembly. At 1080p on a mid-range card: under 450 draw calls, under 1.6 million triangles, at most 8 moving lights, skinned people thinned with distance, quality setting that scales all of it.

## 9. Owner's priority: loud comes first
On 2026-12-28 the owner sent a second reference, a full walkthrough played loud. So the loud job is the heart of this version and gets the most polish; quiet play stays complete. For the integrator and the reviewer, in this order:
1. **The fight feels great** within the first minute: guns, hits, police reactions, sound, crew chatter.
2. **Always a next step.** A loud job is a chain, never one long wait for the drill: secure the room, get the drill running, bag the counters while it turns, restore the power when it is cut, clear a path for the car, move the bags, leave. The goal line always names the current step. At most 20 s without something to do.
3. **Rising pressure and real pauses.** Each wave brings one new problem. The pause is for bargaining: give a hostage back for more time or for an arrested crew member, patch up, refill, move bags.
4. **Moving well under fire:** sprint, slide on the wet floor, lean or crouch behind counters, climb over the shop counter.
5. **The last run** to the car is the peak: music, rain, headlights, crew shouting, then straight into the chase without a loading break.
A player who picks "Go loud" on the job board starts at the shop door, mask in hand, within 15 s.
Only the lessons are taken from the reference, never its content.

## 10. Sound, `Web/src/audio.js`
One class, `Sound`. Places are rules coordinates `[x, y]` or `[x, y, z]`; no place means "at the player". Every call is safe before `start()`, and unknown names are ignored. Everything `game.js` of version 1 called keeps working.
```
new Sound(opt)   opt: master, music, fx, voice, amb, ui (0..1), mute     apply() after a change      start() from a click or key
walls = (x1, y1, x2, y2) => count                      listen(x, y, fx, fy, z)      space('shop' | 'back' | 'street' | 'alley' | 'car')
gun(id, at, {to, inside, foe})      0 to 3, police use the same guns; at null = own hand; to [x, y, z] gives the bullet passing the ear
impact('wood' | 'glass' | 'steel' | 'brick' | 'stone' | 'flesh' | 'armour', at, strength)      shell(id, at, surface)      reload(id, 'out' | 'in' | 'close' | 'shell' | 'pump' | 'bolt')
step(at, loud 0..1, 'wood' | 'tile' | 'stone' | 'wet' | 'metal' | 'glass' | 'carpet', heavy)
fx(name, at, {gain, pitch, delay})      names: Sound.names
drill(state, at, load 0..1)             state 0 off, 1 turning, 2 jammed, 3 no power
engine(id, at, {on, rev 0..1, load 0..1, slip 0..1, speed, inside})      siren(id, at, on)      bell(on, at)      phone(on, at)      gas(id, at, on)
ambience({rain, train, traffic, inside, power, skylight, cover: 'tin' | 'glass' | 'cloth' | null})
music(state, {heat 0..1, wave, urgent})     title, calm, tense, warning, assault, pause, chase, paid, lost; changes on the bar     sting('mask' | 'loud' | 'bag' | 'down' | 'up' | 'page' | 'drill')
line(who, use, at, {horn, chance})      picks a take that was not heard lately, plays it, returns {id, who, name, text, len} for the subtitle, or null when somebody more important is speaking
hurt(health 0..1)                       heartbeat and dull hearing
```
`who` is dot, sal, augie, wren, cop, sergeant, man, woman, sully, dobbs; `use` is listed in `Web/data/voice/lines.json`.

## 11. Lessons from research
`Docs/HEIST_LESSONS.md` holds research on how Payday 3 plays, asked for by the owner. Mechanics only, never content. The numbers in its part C are the rules here; 11.N means change N of that table. The lead decided on 2026-12-28:

- **Must be in this version:** changes 1 to 13 and 17. Section 4 above already carries the parts that changed. `CopHealth` is 1.0 on every level.
- **If time is left, in this order:** 14 (five things that change with the seed), 16, 19, 15, 20, 18. If 15 is not built, take "clear a path for the car" out of section 9.
- **Order of work:** 3, 4, 10, then 1, 2, 7, 8, then 5, 6, 11, 12, 13, 17, then 9.
- These rules came after the job builder had started. The integrator checks each one in the code, builds what is missing, runs the balance bots again to the targets given to the job builder, and lists every change as done, not done or changed, with the reason. The reviewer tries each one in play.
- A loud bot that skips the drill must earn clearly less than one that opens the safe. That is a test, not a hope.
- All of this is a proposal until the bots and a person have played it. If a number feels wrong in play, change it here and say so.

## 12. The masks are of 1952
The owner asked on 2026-12-28 for masks that fit the era. They are no longer painted tin but cheap printed card with an elastic string, given away in Port Sorrow's Harbor Week of 1952, each the mascot of a local firm (see `DESIGN.md` and `Art/kit/masks.py`). Names, crew and voice lines stay. Use the same firms on posters, signs and radio lines in the city. Leather straps, rivets and rust do not belong on them.

## 13. Money and upgrades (built in phase 4)
The owner asked on 2026-12-28 for a currency and for upgrading guns and other things. One currency: cash, 1952 dollars, earned only by playing. Never real money, never a second coin.

- **Earning:** the job share, small scores in the city, secrets, clean work (no alarm, nobody hurt), jobs above the minimum. Losing keeps what was already in the safe at the hideout and pays nothing new.
- **Keeping:** the money and everything bought are in the save. Prices are written in one table in Core, so rules, menus and bots read the same numbers.
- **Guns:** each of the four has five places to work on: barrel, sight, magazine, stock, action. Two or three parts for each place, made for 1952 and fitted by hand. Every part gives something and takes something (a longer barrel reaches further but comes up slower), so no build is best everywhere. Parts are seen on the gun, in the hands and in its picture, change the sound where that makes sense, and can be taken off again for free.
- **Buy it in the city, fit it at the workbench, the owner's order of 2026-12-30:** "I want there to be like a attachments / where you can buy it from somewhere else ... and the upgrades. or have some of them be at a workbench. Like you can buy the attachments, but you have to use the workbench to put the attachments on."
  - *Bought* (the order): parts are bought at places in the city, never in a menu and never at the workbench. A bought part lies on the shelf in the hideout, unfitted, and does nothing yet. It cannot be fitted at the seller, in the car or during a job.
  - *Fitted* (the order): only at `Find("home_bench")`. He lays the gun down, takes the old part off and puts the new one on with his own hands, a few seconds and one or two movements, not a bar that fills. Old and new numbers stand side by side. Taking off is free, the part stays his, and one part fits one gun at a time. Then try it at the range.
  - *Who sells what* (approved by the owner on 2026-12-30: "Yes, this would be perfect. I like this."): the **gun seller** in a back room, at night, for dirty money: guns, barrels, magazines, silencer. A **hardware shop** by day, for clean money: stocks, grips, tools, drill parts. The **scrapyard**: car parts and steel plates (its hours were left open; the lead's choice: by day, and it takes dirty money too). A few parts are not for sale: they lie in what is robbed, or are made at the bench from scrap once a gun has been used well.
  - *Other upgrades* (approved with it): the same way, bought outside and fitted at home: drill and tools at the bench, car parts on the lift, vest at the kit shelves. The eight tricks are learned, not fitted.
  - *Never a chore:* several parts can be bought in one trip and fitted in one go, the seller's place is on the map once found, and the first job can be won with nothing fitted. A bought part is never lost by an arrest.
  - *Proof:* a part that was bought and not fitted changes no number; fitting works only at the bench; the save keeps bought, fitted and taken off; bots buy, drive home, fit and play.
- **Buying guns, ten new ones, the owner's order of 2026-12-30:** "you can use the money to also buy guns as well" and "I meant 10 new guns in total". Read as ten new guns besides the four that exist, so fourteen.
  - He begins with the Alderman revolver. The Harbor pump gun, the Riveter submachine gun, the Longshore rifle and the ten new ones are bought from a gun seller in the city, who takes dirty money. Rank opens what he offers. Try at the range before buying. A gun lost by an arrest can be bought back cheaper.
  - Approved by the owner on 2026-12-30 ("Yes, build them like that"), names, types and the order in groups. Every name and shape our own, each with one use no other gun has: **Sparrow** pocket pistol (hidden under a disguise), **Courier** army pistol (quick, eight shots), **Night Owl** pistol with a silencer (quiet work), **Magistrate** heavy revolver (few, hard shots), **Typist** machine pistol (small, very fast, hard to hold), **Canal** carbine (light, good at everything in the middle), **Doorman** sawn-off double barrel (two shots, very near), **Stevedore** automatic shotgun (fast, heavy, slow to load), **Ridgeback** hunting rifle with a sight (far, one shot at a time), **Foundry** automatic rifle (heavy, stops a wave, slows him down).
  - Each new gun needs its model, hands, reload, sound, picture and its five places for parts, so they come in groups: four in step 2 of phase 4 (Sparrow, Courier, Doorman, Canal), three each in steps 3 and 5. No gun is best everywhere; the first job can be won with the revolver. Bots prove both.
- **Other things:** the car (engine, tyres, steel plates, bigger boot), the drill (faster, quieter, jams less), vest, doctor's bag, the eight tricks, and one skill for each crew member. New masks and paint are looks only.
- **With the mix of section 16 (2026-12-29):** also for sale are spy tools (camera, telephone tap, stethoscope, better lock picks, glass cutter) and disguises. Loot that is not cash (jewels, furs, watches) is sold to a fence whose prices move a little with what was sold lately; cash is still the only currency. Prices are not fixed yet, the bots settle them in phase 4.
- **Seven money ideas, all approved by the owner on 2026-12-29** ("Let's do that all the suggestions"). Order of building as listed; numbers are settled by the bots.
  1. **Dirty and clean.** Cash is one currency with a mark: loot from a job is dirty, the rest is clean. Crooks (fence, gun seller, bribes) take dirty money at once; honest shops take clean money only, or dirty money at a risk that is shown before paying. Bell and Son cleans it for a part of the sum, done by the next job, never by a waiting timer.
  2. **Carried money can be lost.** Cash counts as owned only in the hideout's safe. Arrested on the way: what he carries is gone, never what lies in the safe.
  3. **Everyone gets a share.** The player sets the split after a job. Fair pay builds the bond of section 15; greed costs it, and an unhappy partner says so long before anything worse happens. Nobody leaves for good without a warning.
  4. **Buyers with tastes.** Jewels, furs, watches and papers have different buyers; the same goods again and again lower the price, other jobs bring it back.
  5. **Bribes.** A guard looks away, an officer cools the streets, a waiter sells a tip. Always a choice next to a free way.
  6. **Costs after a bad job.** Doctor, wrecked car, new plates. Never more than the player has, never into debt, so nobody can get stuck without money.
  7. **Buy a business.** A cafe, or a car wash beside Bell and Son: a little clean money after each job and a new hiding place. Paid per job, not per hour. No nightclub, the owner's rule of 2026-12-30 (`Docs/REFERENCES.md`).
- **Pace:** something small is affordable after the first job, a gun fully fitted after about five, everything after about twenty. The first run must be winnable without buying anything. Bots play with nothing, half and everything: upgrades help, but no level becomes a sure win, and no single purchase is right for every plan.
- **Feel:** the shop shows what changes in numbers and in plain words before paying, with old and new side by side, and the part can be tried on the range first.

## 14. The hideout: Bell and Son, Motor Repairs
Augie's family garage in the north-west of the district, where the getaway ends, becomes a place to walk around in between jobs. The room exists in the city (`Find("hideout")`, 14 by 12 m), with its lane behind it: 17 places with the ids `home_...` in `Places()` (kind 8), a gate on Quay Road (`garage_door`), a gate to the yard (`back_gate`) and three small doors. A car is home when it stands in there whole, slower than 4 m/s, within 6 m of `hideout` for one second, and nobody sees it; on foot within 6 m. "Plan a job" is offered at `home_table` only. No stranger and no police car gets in.

- **Workbench:** take a gun apart, fit parts. **Range:** a lane behind the garage to try them. **Car lift:** the getaway car and its upgrades. **Kit shelves:** vest, drill, tricks, doctor's bag. **Mask wall.** **Planning table:** the city model, jobs, what the police learned last time. **Safe:** the money, a pile that really grows. **Bed or radio:** save, news, music.
- **Life:** Dot, Sal and Augie do things here, talk about the last job and react to what was bought or lost. The room gets better as the crew earns: light, furniture, tools, trophies from each job.
- **Way in and out:** drive in at the end of a job without a loading break, walk or drive out to the city for the next one. It is safe: no police inside.
- **Which phase does what:** 3 the walkable space, its doors, sizes and routes; 4 everything it does; 5 its final look; 6 and 7 its movement and sound; 8 its screens and saving; 9 how it grows and remembers.

## 15. The climb: a feeling of progress
The owner asked on 2026-12-28 for a progression feel: from four nobodies with one revolver each to the crew the whole city whispers about. Built in phase 4, shown properly in phase 8, dressed up in phase 9. Three kinds of progress run together, so every session moves at least one.

- **Your name:** reputation from jobs, clean work, style, secrets and small scores. Ten ranks, from "Nobody" to "The Night Crew". Each rank opens something real (a gun, a part, a trick, a part of the hideout, a new way to start the job), never only a number. A lost job still earns a little name, never less than nothing.
- **Your things:** cash and upgrades (section 13), the hideout that grows in five visible steps (section 14), guns that open their last parts by being used well.
- **You and the crew:** three goals of the player's choice at a time (for example: no shots fired, all bags, under six minutes), and a bond with each crew member that opens one skill and new lines.
- **The city answers:** more name brings better loot and smarter police, new counters from what they learned, other people talking on the street, headlines, wanted posters with the masks. Difficulty rises with what the player has, so strength is felt: old problems get easier, new ones appear.
- **Always in sight:** after every job one paper shows what was gained and how far the next step is. On the planning table the next goal and the big one are visible from the first minute: the locked place on the city model, Meridian Bank. That job itself comes only after the pawnshop is finished to final quality.
- **Pace:** a new thing in the first ten minutes, after every one of the first five jobs, and at least after every second job until rank ten, which takes about twenty jobs. No waiting timers, no daily chores, no paid shortcuts, nothing lost for not playing.
- **Everything new moves it too, the owner's order of 2026-12-29:** "in the gameplay, there has to be progression as well." So phase 4 does not pass without it, and no part of section 16 may be built without its own steps. Proposed steps:
  - *Targets:* small shops, then the pawnshop, the bank, the hotel, last the big prison and Meridian Bank. All stand in the city from the start; rank and what was found out open them.
  - *Spying:* first watching and a pair of pliers, then camera, telephone tap and better picks; disguises are earned one by one.
  - *City:* every quarter explored gives hiding places, shortcuts, buyers and people who owe a favour; first one shop is bought, later more.
  - *Jail:* time inside is not lost time. New contacts, one new skill, and a breakout gives a big step in name.
  - *Crew:* each of the three gets better at their own thing by being used.
- **Test:** bots of three skills play a whole career of twenty-five jobs. List what opened when, check that there is no job without progress, no dead stretch longer than two jobs, no way to repeat one trick for easy gains, and that the save carries everything.

## 16. The mix: heists and a city to explore (built in phase 4)
**The game in one line, by the owner (2026-12-29):** "use the hitman game for the spy stuff remember what I told you make it like a GTA payday three type of game that also simulator". So: GTA is the world, Payday 3 is the heist, Hitman is the spying, and a simulator is how the work feels in the hands. When two of them pull against each other, the first two win: free city and loud heist stay the heart, spying and handwork are choices that pay. Hitman leads for spying (disguises, routines, places only some people may enter, using what lies around, many ways in); the other spy games in the table below only add details.

The owner's order of 2026-12-29: "a payday 3 gameplay mix with open world exploration". Nothing of it is built before phase 4. And the same evening: "Think of payday meets gta and cop and Robber." A plan, not yet approved in detail:

| The owner's word | What it means here (mechanics only, all content our own) |
|---|---|
| Payday | The heist: crew of four, quiet or loud, waves, drill, bags, last push |
| GTA | The city between heists: go anywhere, take any car, rob small places on the way, people and police who react, trouble that grows and cools down |
| Cops and robbers | The hunt: police search, block roads, follow by car and on foot, lose sight and look again; the player shakes them off with alleys, a changed car, a hiding place, or the hideout. Winning the hunt is a game of its own, not only the end of a job |


- **The heist side** is section 11: look around without a mask, quiet or loud, stages, drill, waves with specialists, hostages and trades, bags, a last push, escape. Mechanics only, never content.
- **The city side** makes exploring useful for the heists: what is found in the streets changes how a job can be done. Examples: a back way in, a guard's habit, a fuse box, a hidden gun or tool, a parked car worth taking, a person who sells a tip, a shortcut for the chase.
- **No break between the two.** The player walks or drives from the hideout to the job, looks around as long as they like, starts it by their own act, and the chase runs through the same streets they explored. No loading, no job list as the only way in.
- **The city answers.** Small robberies, police patrols that remember, streets that are hotter after a job, things that happen by chance.
- **Reason to come back.** Cash, gun upgrades, ranks and the hideout (sections 13 to 15) pay for both: heists give much at once, exploring gives little, but opens new ways.
- **Balance.** A player who only does heists must never be forced to explore; one who explores first must feel it in the next job. Never over 20 s without something to do on a direct way.
- **More places to rob** (the graph of phase 3 keeps room for the cafe till, the hotel desk and the bank): how many come in phase 4 is decided at its start; one finished job is worth more than three half ones.
- **A simulator side, the owner's wish of 2026-12-29:** "make it like a simulator type of game". Read as: living the life of a robber by hand. Two halves, and which one leads is for the owner to choose. (a) By hand: opening a safe by ear, picking a lock, cutting glass, loading bags, repairing the car are done step by step with your own hands, not by holding one key. (b) Running the crew: plan the job at the table, buy tools, sell the loot to a fence whose prices move, pay the crew, keep the hideout going. It must never slow the loud play, which stays first: every handwork step under fire has a quick, loud way. No chores that only cost time, no waiting timers. Not before phase 4.
- **Spy and robber simulator, the owner's order of 2026-12-29:** "Make it more of like a spy/robber simulator use games that are already exist as reference to this game". So half (a), the work by hand, leads together with spying before the job; half (b), running the crew, supports it. References, mechanics only, nothing copied:

| Game | What it teaches | What it becomes here |
|---|---|---|
| Thief Simulator | Watch a house, learn its people's day, pick locks, sell the loot, buy better tools | Every target can be watched from the street; notes fill themselves in on what was really seen |
| Hitman | Disguises, routines, many ways into one place | Work clothes of 1952 (delivery man, plumber, guard, guest); each opens some doors and some people see through it |
| Splinter Cell | Light and sound decide whether you are seen | Lamps and the fuse box, rain and the elevated train cover noise |
| Dishonored | Several routes, peeking round corners, quiet or violent both work | Roof, alley, front door, cellar; looking through keyholes and shop windows |
| Phantom Doctrine | A pin board that links clues to people and places | The planning table: photographs, notes and strings; a finished link opens a new way in |
| Payday 3 | The heist once it goes loud | Section 11, unchanged |

  Spy tools of the time only: small camera, telephone tap, stethoscope, lock picks, glass cutter, false papers. Spying is never forced: a player may still walk in and go loud. A spied job must be clearly easier or pay clearly more; bots prove it.
- **Jail, the owner's wish of 2026-12-29:** "There should be a jail system as well that would be cool". Being arrested no longer ends the night with a screen; it goes on behind bars. A proposal, details not yet approved:
  - *What is lost:* the carried money and loot, and the gun he had with him. Never the safe, the hideout, ranks or upgrades.
  - *Four ways out, always at least one that costs nothing:* serve the time (days pass in one cut, the city cools down, the crew earns nothing meanwhile; never real waiting); pay bail with clean cash, dearer the more he is wanted; escape by hand and by spying (watch the guard's round, a key, a loose bar, the laundry van, a uniform); or the crew comes for him if the bond is good.
  - *The crew too:* Dot, Sal or Augie can be arrested; he pays, frees them, or does the next job without them.
  - *Inside:* other prisoners sell tips and know people, so an arrest can open a job. An escape makes him more wanted, serving the time wipes it.
  - *In the spirit of the series Prison Break, the owner's order of the same evening:* "Yes based on prison break that would be so cool". Only the feeling and the kind of play, no names, characters, story, map or tattoo: one clever plan over several days, a prison with a fixed day (roll call, meals, yard, work, lights out), a small group of prisoners who each bring something and each want something, tools hidden in the cell, a way prepared piece by piece behind the wall, and a night when all of it has to work. What goes wrong changes the plan instead of ending it. The game The Escapists shows how a daily routine and self-made tools play. Our own place, for example an old fort on an island in the harbour, and our own prisoners. Several ways out, and not every prisoner can be trusted. A day inside is short, and serving the time can be chosen at any moment, so nobody is held in the prison against their wish.
  - *One world, the owner's order:* "I want that to be included in this open world city ... you can still rob the stores, the banks, the building buildings, etc., but still trying to escape the prison." So the prison is a real place of the same city, seen from the streets, not a separate level: he is driven there, breaks out into the same harbour and streets, and the hunt starts without a break. Robbing goes on during the prison: proposed is that the player can change over to Dot, Sal or Augie outside at any time, rob shops or do a small job, and what they get (a file, a uniform, a boat, money for a guard) comes in and helps the breakout. The other way round, going back in free to get someone out is a job like any other. Shops, bank, hotel and prison all stand in the city from the start; which ones can be robbed opens step by step.
  - *Changing over to the crew, approved by the owner* ("Yes, do it that way and add it to the report"): only while the player sits in prison, in normal jobs he stays himself. All three handle exactly alike, with the moves, guns and cars that exist; each is better at one thing. One shared safe, one set of guns, one hideout, no own money, ranks or stories. An outside job takes about five minutes: one shop, one thing for the breakout, then back to the cell. Changing over in normal jobs may come later if this is fun.
  - *Order:* first the cell in the police station with time, bail and one escape; a bigger prison only when that is finished. An escape must be winnable without anything bought. Tests: no save without a way out, and getting arrested on purpose never pays.
- **Bigger buildings to rob, the owner's order of 2026-12-29:** "Also add bigger buildings to rob". So phase 4 brings at least one big building besides the pawnshop, with real rooms inside on more than one floor, several ways in, its own guards and its own plan. Walking on several floors needs height in the rules (`Core/NRWorld.h` knows only ground level now), so that is built and tested first. Order proposed, not yet chosen by the owner: the bank first (vault), then the hotel (safes in the rooms, guests), then more. One finished before the next is begun; not before phase 4.
- **Cinematic sequences, the owner's order of 2026-12-30:** "I want there to be cinematic sequences with the jail, and just cinematic sequences that are needed". So the jail gets them first, and elsewhere only where the story of the night needs one:
  - *Jail:* the arrest, the ride over the harbour bridge with the prison ahead, the gate and the number on the jacket, the first night in the cell, the moment the way behind the wall opens, the breakout seen from outside with the searchlights, walking free after serving the time.
  - *Elsewhere, only these:* the opening (exists), the first look at a big target, masks on, the vault or safe swinging open, the first police car of a loud job, the last car door before the chase, coming home with the loot, a new rank or a step of the hideout.
  - *How:* played by the game itself in the same city, with the real weather, masks, guns and what just happened, never a film file. Five to twenty seconds, the jail up to forty. Skipped by holding one key, also from the very first time; the second time a short form. Never while somebody shoots at him, never taking away control in a fight, and it goes over into play without a cut or a loading break. Subtitles, no flicker, camera shake by the settings.
  - *When:* phase 4 builds the player for them (cameras, marks, skipping) and each step brings its own in simple form; phases 5 to 7 give them light, movement and music.
- **Day and night, the owner's order of 2026-12-30:** "Can you add a day and night system? And make all those stores that you can rob clothes [close] during the daytime but when it's night, that's when you can rob the stores". Fixed by the owner: the city has day and night, stores are open to customers by day and are robbed at night only. The rest is the lead's proposal, not yet approved:
  - *Open by day, decided by the owner* ("Okay, let's do open by day"): by day the stores serve customers. The player walks in as one, looks around, spies, learns when the staff leave and where the safe is, buys and sells. Masking up or drawing a gun is not possible in a store then. After closing time the lights go out, the door is locked, and it can be robbed.
  - *How long:* a whole day about 24 minutes, 8 of daylight and 16 of night, because the night is the heart of the game. Sleeping in the hideout jumps to the evening or the morning, so nobody ever waits for the dark. During a job, a hunt or a cinematic sequence the clock does not turn to day.
  - *What each half is for:* day for spying, buying guns, selling loot, the garage and people in the streets; night for robbing, fewer people, more patrols, lamps that can be put out. The jail's fixed day and "serve the time" run on the same clock.
  - *Look:* a grey, wet harbour morning, dawn and dusk between them, shop signs that go on and off. The night keeps its approved brightness (55 %). The rest of the look goes in the graphics phase.
  - *Whose:* the clock, opening hours and people's routines are rules (`Core/`); sky, sun, windows and speed on the PC belong to the Game designer.
  - *Tests:* no store can be robbed by day, every store can be robbed every night, no job is cut off by the morning, old saves open, and with every hour of the day the frame rate stays the same.
- **Sides, decided by the owner:** first "Only the robber for now, police later", then "I don't want the game to be about the police just robbers". So the game is about robbers only. Police are opponents, never a side to play; no police mode is planned unless the owner asks for one.
- **Inspirations proposed to the owner (feel and mechanics only, no names, maps, characters, art or music):** Payday 3 for the heist; GTA V for scouting a target and choosing the approach; Mafia II for the mood of a city around 1950 and heavy cars; Need for Speed: Most Wanted (2005) for a chase that grows and a cooldown while hidden; Red Dead Redemption 2 for small chance events and people who remember; Hitman for routines, disguises and many ways in; films Rififi (1955), The Asphalt Jungle (1950) and The Killing (1956) for crew and tension. Not yet chosen by the owner.
