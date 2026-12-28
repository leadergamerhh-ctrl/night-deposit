# NICKEL RAIN: build spec for version 2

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

The gap between the pawnshop and the Velvet Hour (x 4.5 to 6.7) is a walkway from the street to the alley. Height is only used for sight and for marksmen on roofs; everybody walks at ground level. Browser: three.js (x, height, y) as `Web/src/world.js` does today. Unreal: (x*100, -y*100, z*100), yaw negated.

## 2. The parts
| Part | Files | Job |
|---|---|---|
| World | `Core/NRWorld.h`, `Core/NRDistrictMap.h` (generated), `Art/district.py`, `Art/kit_data/district.json`, `Web/export_district.py`, `Web/data/district*` | Layout, collision, sight, paths, roads, spawn points, cover, and the picture of it |
| Job | `Core/NRJob.h` (plus small headers beside it), `Tests/job_*` | Everything from looking around to getting paid |
| Drive | `Core/NRDrive.h`, `Tests/drive_*` | Cars, traffic, people on the street, heat, pursuit |
| Gear | `Art/kit/arsenal.py`, `Art/kit/crew.py`, `Web/export_arsenal.py`, `Web/data/arsenal*`, `Web/data/crew*` | Guns, hands, masks, bags, drill, police kit, animations |
| Sound | `Web/src/audio.js`, `AudioSource/`, `Web/data/voice/`, `Web/data/sfx/` | Voices, guns, music, ambience |
| Game | `Web/src/*` except `audio.js`, `Web/index.html`, `Web/style.css`, `Web/bridge_job.cpp`, `Web/build.sh` | What the player sees and does |

Rules: only `Core/` decides what happens. The view reads state and cues and sends input. All `Core/` code is header-only C++17 without engine code, uses `nr::Dice` for chance, gives the same result for the same seed and input, never allocates without limit, and costs under 2 ms for each 1/60 s step with 14 police, 3 crew and 12 civilians in WebAssembly.

## 3. World, `Core/NRWorld.h`
```cpp
namespace nr {
struct Spot { Pt At; Pt Face; float Z = 0.f; int Kind = 0; };           // cover (1 low, 2 tall corner), spawns, marksman posts
class World {
public:
	Room& Shop;                                    // doors, power, smoke inside, as today
	explicit World(Room& InShop);
	bool Inside(Pt P) const;                       // in the shop
	bool Free(Pt P, float Radius = 0.27f) const;
	Pt Nearest(Pt P) const;
	Pt Slide(Pt From, Pt By) const;                // walking, inside and outside and through open doors
	bool Sees(Pt A, float ZA, Pt B, float ZB) const; // walls, cars, doors, smoke
	std::vector<Pt> Path(Pt A, Pt B) const;        // under 1 ms on average; the shop's street door, back door and alley connect both parts
	int Walls(Pt A, Pt B) const;                   // for sound
	const std::vector<Spot>& Cover() const;        // at least 40 around the shop, inside and outside
	const std::vector<Spot>& Spawns() const;       // police arrive here, out of the player's sight, at least 6 in 3 directions
	const std::vector<Spot>& Posts() const;        // marksman posts across the street
	struct Lane { Pt A, B; int Next[3]; float Speed; bool bWalk; };
	const std::vector<Lane>& Lanes() const;        // road graph for traffic, and sidewalks for people
	bool bShutterOpen = false, bBackOpen = false;  // the shop's street and back doors
};
}
```
Beyond the interface above, `NRWorld.h` also offers: `Reach` (how far a bullet gets, 0..1), `Clear`, `Ground` (road is 0.13 lower), `OnRoad`, `Places()` / `Find("hideout")`, `Cars()` / `Leave(id)` / `Park(at, face, model)` (standing cars are walls, sight blockers and cover; a car that drives off must `Leave`, one that stops for good must `Park`), `PushBox` (how a car gets out of what it hit), `Signal(lane, clock)` (0 red, 1 amber, 2 green; rules and picture both ask it). `Lane` has three more fields at its end: `Junction`, `bNorthSouth`, `Kind` (0 street or pavement, 1 turn or crossing, 2 alley; traffic stays out of alleys). Paths go through a closed shop door at a cost of 14 m: whoever walks there has to open it. `Face` is always a unit vector.

The picture of the district is loaded by the module `Web/data/district.js` (belongs to World), not by generic chunk code: about 45 materials go into one palette, so a whole building is one instanced draw call. `const d = await District.load(U, 'data/', say); scene.add(d.group); d.update(camera, clock, dt)`. `U` is the shared uniform block of `gfx.js` (it uses `uTime, uTown, uL, uLd, uLc, uFog, uFogC, uRain, uWet, uMirror, uMirrorM`), so torches, flashes, lightning, power cuts and the mirror work on it. Detailed models are on layer 0, cheap ones for the mirror on layer 1. `d.lamps` lists lamps and neon for the view's own lights, `d.dry` the roofed areas, `d.lightAt(x, y, h)` the street light for people and cars, `d.park(id, on)` hides or shows a parked car, `d.cars.add(model)` gives a movable car.

District for this version: at least 3 by 2 blocks, about 220 by 160 m, made from the finished building families, with the elevated railway over one street, one alley network, the hideout garage about 150 m of driving away from the pawnshop, and at least two different routes between them. Places on the map have ids and names: pawnshop, hideout, cafe till, hotel desk, newsstand, delivery truck, two police call boxes, five secrets.

## 4. The job, `Core/NRJob.h`
The existing `Heist` class stays the quiet half. `Job` owns one `Heist` and adds the rest. It must keep every quiet rule working (all 224 heist checks stay green).

**Stages:** `Look` (no mask, free to walk the street, look in, mark ways in) > `Quiet` (masked, existing rules) > `Loud` > `Getaway` > `Paid` or `Lost`. Loud can also start straight from `Look`: pull the mask on, walk in the front.

**Mask:** hold 1.2 s. Without a mask no gun, no gadgets, no breaking in; police and people ignore you. With it, anybody who sees you on the street raises the alarm within 3 to 6 s.

**Watchman's clock (quiet):** the watchman must punch a time clock in the back room every 90 s. When he is down, the crew must punch it: at most 3 times, needs his key (picked up when he goes down). Missed: the exchange rings the shop, and 20 s later the alarm goes out unless the line is cut; then a patrolman walks over instead.

**Ways to open the safe:** dial by hand (existing, silent, no gun meanwhile) or drill: place it (4 s), 150 s on Normal (110, 150, 190), runs on the back-room circuit, jams 2 or 3 times (fix 5 s, Augie fixes by himself), loud inside the shop.

**Loot and bags:** safe: 2 cash, 1 silver, 1 ledger page (not a bag, in a pocket). Shop floor: 3 jewellery bags from the glass counters (smash 0.6 s, then bag 2 s), 2 bags of furs and instruments. Weight: cash and jewellery walk at 85 %, furs 80 %, silver 60 %. No sprint with a bag. Throw up to 6 m. Minimum for full pay: the ledger page and 3 bags. Leaving without the page pays half. Full score: all 8.

**Getaway car:** quiet: waits in the alley. Loud: Augie calls it when the drill passes 50 % or the safe opens, whichever is first, or when the player orders it earlier. It arrives 75 s later in the street or the alley (the free side). Getting in starts 8 s in which the crew runs to the car; it leaves as soon as all are in, and stepping out stops the count. Load by throwing or carrying. The player leaves by getting in. Then `Getaway` runs on `NRDrive.h` until the hideout.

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
Arcade cars with weight: grip, slip, handbrake, wet road, body roll values for the view; no tunnelling at 30 m/s; damage from hits. Player can enter any parked or stopped car (1.2 s). At least 12 traffic cars and 24 people near the player, following lanes and lights, stopping for people, panicking at gunfire. **Heat** 0 to 4: seen crimes raise it, breaking sight for 25 s lowers it, changing cars or taking the mask off out of sight helps. Pursuit: up to 4 squad cars that follow, box in and set roadblocks on routes that avoid being unfair (a way round always exists). Lost when the car is destroyed or stopped for 6 s with police beside it: then on foot, not game over.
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
nj_things() -> count, then for each: id, kind, x, y, z, yaw, state     kind 0 bag, 1 drill, 2 gas cloud, 3 smoke, 4 ammunition, 5 doctor's bag, 6 ammunition crate, 7 gadget, 8 broken counter, 9 squad car, 10 getaway car, 11 traffic car, 12 parked car, 13 roadblock, 14 grenade
nj_cues()   -> count, then for each: cue, who, x, y, z, x2, y2, z2, value     shots carry start and end point; hits carry body part and damage
nj_result() -> text (JSON) for the newspaper        nj_save() / nj_load(text)
```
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
