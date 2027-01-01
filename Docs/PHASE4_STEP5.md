# Phase 4, step 5: the bank, and rooms on more than one floor
Written 2027-01-01 as the contract of four builders who can start now, those who wire it in later, and the Game designer (GD). The plan is row 5 of `Docs/PHASE4.md`; the owner's wishes are `Docs/JOB_SPEC.md` and `CLAUDE.md`; what banks of 1952 looked like stands in `Docs/REFERENCES.md`, section 2. **Nothing in here is built.** What comes from step 2 is marked **[S2]**, from step 3 **[S3]**, from step 4 **[S4]**; none is joined. "Measured" was measured (section 2 says how). "Calculated" was worked out from measured things. Every other number is a first value that BOTS may change, in its table only.

**In one paragraph.** The Ropewalk Savings Bank stands on Chandler Street beside the elevated railway: hall, gallery with offices, cellar with the vault, flat roof. **Quiet** he comes at a quarter past four in the morning, finds the two halves of the combination on two floors while the watchmen walk, and stands at the vault with Dot when the time lock runs out at half past four. At ten to five the charwomen come. **Loud** he comes at eight minutes to nine in the evening, while the last dockers pay in their wages. The cellar guard slams the vault, and now it is the drill in the cellar or burning a hole through the floor of the hall, with the police coming through the street, the alley and the roof. The rules learn height in the cheapest way there is: **every floor is a flat plan of its own, and a stair is a line where one plan ends and the next begins.** So nearly all of today's code works upstairs without knowing it, and the pawnshop stays as it is, number for number.
## 1. What exists and what is missing
Files of `Source/NickelRain/Core` without `NR` and `.h`; line numbers of main, commit `711bdf4`. In step 2's copy World and Room are the same files, JobPlayer and Job are 54 and 22 lines longer. Look them up again after the join.
- **Already there and reused.** World:241 `Sees`, :252 `Reach` and Guns:87 `HitPerson` take heights at both ends. Steps of 0.17 by 0.30 m and slopes of 22 degrees work for the player, but only in the gray room (World:132 `Floor`, :149 `Walk`). One function walks every partner, policeman and civilian: JobPlayer:217 `WalkOn`. One function gives every thing to the picture: JobPeople:165 `EachThing`. Gas, waves, trades, drill, jams, bags, car and the train that drowns noise (Heist:413) are rules without a place.
- **Bound to one floor:**
  - `Pt` has two numbers. `W.Free`, `Path`, `Slide` and about 200 `.Dist(` in Job, Heist and their parts ask for two. Only `Hero::Z`, `Cop::Z` and `LootBag::Z` exist; partners, watchmen and civilians have none: JobPlayer:433 and :435 shoot at them at height 0, JobCrew:84 lets them shoot from 1.45.
  - World:82 `Ground` is flat but for the hotel's steps; :137 `Roof` says 3.4 inside the shop. `C.Z < 1` in JobPlayer:173, 184, 200 and JobPeople:80, 102 means "not on the roof".
- **Bound to the pawnshop:**
  - **The room itself:** Room:31 takes its size from `pawnshop::NX, NY`, so there can be no second one; :38 `Fuse`, :41 three doors, :44 walls, :139 lamps. Heist:93 owns exactly this Room as `Map`; 27 more lines of Heist ask `pawnshop::` (round, covers, ways in, goods, safe, telephones). World:74 `Inside` is a rectangle of 8.4 x 11 m and is asked 72 times; :361 two doors with their mats; :388 their leaves; :394 `Doorway`; :455 `Clip`; :602 indoor distances.
  - **The job:** `namespace jobmap`, Job:17 to 25, with 92 uses. Job:58 `Pile`, :157 `Reachable` (to the front door). JobPlayer:122 to 130 places of goods, people and car; :163 `Rescue`; :293, :294, :302, :334, :335 safe, telephone, ways. JobPeople:9 to 16 closing time, :49 to 53 the clock, :58 the drill, :110 `BagsLeft` begins at 8, :141 to 156 what he is told and where the crew stands. JobPolice:29 car in the alley or not, :63 `BestPost`, :90 and :120 to 124 cues at the front, :116 two squad cars at fixed places, :202 and :278 to 291 two doors, :230 searches `pawnshop::Cover`, :381 to 396 the climb over the skylight. JobCrew:20, 62, 119. JobPlan: van, gate, where one looks from.
  - **The words:** fourteen texts in JobTypes:117 to 131 name Moreau's Loans. Scenes:20 "Moreau's. Closed at eight". Spy:54 to 57 his round. In `Game/`: GameFlow:154, 175, 176 and GameRun:207, 208.
  - **The goods:** `SafeTaken < 3` (JobPlayer:294), BagsNeeded 3 (JobTune).
- **In the town:** Meridian Bank stands on Lantern Square as a closed house with three places of kind 6 (bank_front, bank_side, bank_back). It belongs to step 7. Spy has bits 16 to 27 free for a bank (Spy:19), a second place to tap a line (Spy:120) and a text for it. No other bank, no vault, no second floor anywhere.
## 2. What was measured before the numbers were set
Programs in `/tmp/claude-0/s/936695750120/scratchpad/p4s5`; only `house.cpp` is needed later, for its tables (section 12), the rest can go; one light process at a time on a shared machine.
- **Old jobs stay the same** (`ident`): a copy of the rules in which Room and World first ask "is a building loaded?" in 15 functions, with the folding of section 3 in `WalkOn` and 12 distances that stand beside a sight check. `job_sim 1` on all three levels, all players and styles, 475,574 steps: **every line equal to today's**, 0.072 ms a step instead of 0.071 (the differences between two runs are as large). `hunt_sim 6 1`: equal.
- **The house in the town** (`site`, real `World`): all places of section 5 are free and can be walked to from the garage, 152 to 175 m on foot. By street, along the middles of the roads, it is 233 m home, from the shop 166. An alley runs behind the house, free for a car from x 64 to 98. Of today's arrival places of the police, eight on foot lie 35 to 98 m from the front door and three for cars 20 to 101 m.
- **The boxes of the town must not move.** With the tenement's front steps taken away, 36 hunts came out differently (people walk other ways). With only the height of the house lowered from 22 to 7.7 m everything stayed equal. So: lower, and keep every box on the pavement.
- **The plan** (`house`): the tables of section 5 drawn on squares of 10 cm with a man 0.54 m wide. Every room can be reached, 149 m2 to walk on in the ground floor, 115 cellar, 108 upper floor, 199 roof. 247 of 57,132 squares are closed corners. From the middle of the gallery one sees 34 % of the hall standing, 24 % of it when people crouch; from the hall one sees a man up there from 28 % of it.
- **Cost of such a building:** standing free 0.013 microseconds, sight on one floor 0.23, sight between two floors 0.06 to 0.11. **Searching a way is too dear:** A* over a whole floor takes up to 1.8 ms with 10 cm squares, 0.75 ms with 20 cm. Walking down a ready-made field of distances takes 16 on average and 54 at worst, over three floors. So fields, no search.
- **The watchmen and a thief** (`walk2`, 60 nights a line; he walks crouched at 1.65 m/s, needs 8 s at each desk; "by sight" goes on when nobody looks right now, and steps back otherwise; he has no gadgets, no partners and hits nobody):
| From, goal: in front of the vault with both numbers | knows the round: gets there | after (middle, slow tenth) | goes by sight: gets there |
|---|---|---|---|
| easy, alley door | 100 % | 80, 112 s | 28 % |
| normal, alley door | 100 % | 106, 135 s | 15 % |
| normal, coal hatch | 100 % | 117, 162 s | 12 % |
| normal, coal hatch, manager's number known | 100 % | 61, 83 s | 53 % |
| hard, alley door | 100 % | 118, 158 s | 7 % |
| hard, coal hatch | 100 % | 148, 227 s | 3 % |
- So there is always a way past them, the round is worth more than any other fact, and 200 s until the lock runs out is right. Without the facts he must use partners, gadgets or his fists, which is the game.
- **Carrying** (`walk2`, calculated from measured ways): vault to the car in the alley 31 m by the stairs, 33 by the front door, 20 to the ash hoist. 12 bags by four people: upright 76 s by the stairs, 61 with the hoist, 101 through the hole in the floor; crouched 145, 102 and 187 s.
- **Guns** (`guns`) and **pay** (`pay.py`): sections 9 and 10.
## 3. Height in the rules: floors as sheets
**Chosen.** Each floor is a *sheet*, a flat plan at its own place in the plane. Sheet 0 is the ground floor and lies where the house stands. Sheet k lies exactly 200 x k metres further north (y + 200 k): 1 cellar, 2 upper floor, 3 roof. A `Pt` therefore says by itself on which floor somebody is. Two people on two floors are 200 m apart for every old line of code: they do not push, see, hear or hit each other by mistake. On each sheet the floor is height 0, so eyes, counters and bullets keep their numbers. The cells of step 4 at (400, 300) are not touched. 200 m is further than any sound or shot; the error of a float there is 0.03 mm.
- **Not chosen.** A third number in `Pt`: about 200 distances, 72 `Inside`, 19 `Free`, 39 `Sees` and every list of places would have to be looked at, and each could move an old job by a hair. Several `Room` objects: one cannot see or shoot from one to the other.
- **The five rules of a building** (`Core/NRHouse.h`, asked by World and Room only while one is loaded):
1. **Stairs.** A stairwell is 2.5 x 4.2 m: two flights side by side, 10 steps of 0.17 x 0.30 each, a landing of 1.2 m at the end. Seen from the foot of the stairs, **one lane always leads up and the other always down**, on every floor the same. On sheet 0 the up lane rises from 0 to 1.7 on its half of the landing; the middle line of the landing is the seam; whoever steps over it stands on the down lane's half of sheet 2 at -1.7 and rises to 0. Floors are 3.4 m apart. `Slide` and `Walk` do the jump, nobody else. Walking on steps is a quarter slower for all, police too. The picture takes the jump away again, so nobody can see it.
2. **Height of the feet** comes from the place: `Floor(Pt)`. Whoever has no Z (partners, watchmen, civilians) gets it there at the three places that need it: `HitPerson`, his own shot, `EachBody`. The player keeps his own Z and can fall: over the gallery rail or through the hole it is 3.4 m, he is stopped for a moment (`LandHard` 2.2) and loses 15 health. AI never jumps down.
3. **Gaps.** The seam of each landing, the rail of the gallery and the burnt hole are *gaps*: a piece of a line with a lowest and highest height, or a rectangle in the floor. Sight, shots and thrown things go over one gap at most, in the true straight line: the far end is moved onto the near sheet, the line must cross the gap, then each half is tested on its own sheet. One sees only to the next floor.
4. **Noise.** On one floor as today. Through a gap: the true distance. Through the ceiling: the distance in the plan plus 12 m for each floor. The shortest counts. So a crouched man above a watchman is not heard, a shot is, everywhere.
5. **Ways.** Each door, seam and gate is a node with a field of distances over the rooms on its two sides, made once while the job loads. `Path` picks the nodes from a small table (20 to 25 of them, shut ones left out or 14 m dearer, as the shop's doors today) and walks down their fields. It returns points as today. `World::Fold(A, B)` gives B as seen from A's sheet; `WalkOn` uses it for its next point, and that is all the walking there is. `World::Far(A, B)` is the true distance; it replaces `.Dist` only where two people look, aim or shout: the 42 lines with `Sees`, `Walls` or `Reach`. Without a building both return what today's line returns.
- **The data.** A building is one table and nothing else; the hotel and Meridian Bank of step 7 are two more such tables. Measures in the house's own frame: `u` east from its west wall, `w` north from its back wall. `Pt = At + (u, w + 200 k)`.
```cpp
enum class EBox : uint8_t { Wall, Thing, Glass };                 // Glass: also bars. Stops a man, no look and no shot
enum class EGap : uint8_t { Landing, Rail, Hole, Shaft };         // Shaft: only bags
struct HouseBox   { int8_t Sheet; float U0, U1, W0, W1, Z0, Z1; EBox Kind; };
struct HouseRoom  { int8_t Sheet; float U0, U1, W0, W1, High; uint8_t Circuit; bool bStaff; const char* Name; };
struct HouseDoor  { int8_t Sheet; Pt At; bool bAlongW; float Wide; EHouseDoor Kind; const char* Name; };    // Kind: Leaf, Gate, Front, Alley, Vault, Hatch
struct HouseStair { int8_t Low, High; float U0, U1, W0, W1; bool bLandingNorth; };
struct HouseGap   { int8_t Sheet, To; Pt A, B; float Z0, Z1; EGap Kind; };
struct HouseSpot  { int8_t Sheet; Pt At, Face; uint8_t Kind; };   // cover low, cover tall, hiding place, crew post, guest, teller, phone, goods, pile
struct HouseStop  { uint8_t Who; int8_t Sheet; Pt At; float Wait, LookYaw; bool bClock; };                   // a watchman's round, in order
struct HouseWay   { const char* Name; Pt Out, In; int8_t Sheet; float Seconds, Loud; };
struct HouseDef   { const char* Name; Pt At; float Wide, Deep; int Sheets; float Height[5]; /* spans of all tables above */ };
class House { public: explicit House(const HouseDef&);            // rasters, fields, cover: once
	bool In(Pt) const; int Sheet(Pt) const; Pt Fold(Pt A, Pt B) const; float Far(Pt, Pt) const; float Floor(Pt) const;
	bool Free(Pt, float R) const; Pt Nearest(Pt) const; Pt Slide(Pt, Pt By) const; std::vector<Pt> Path(Pt, Pt) const;
	bool Sees(Pt, float, Pt, float) const; float Reach(Pt, float, Pt, float) const; int Walls(Pt, Pt) const; float Heard(Pt, Pt) const;
	void Real(Pt, float Z, float (&XYZ)[3]) const;                // for picture and sound: the one place where sheets become storeys
	std::vector<Door> Doors; bool bHole = false; /* smoke, power, state */ };
```
**How World and Room ask it.** One pointer `const House* Plan = nullptr` in Room. Room's `Free, Nearest, Slide, Sees, Walls, LightAt, Path` and World's `Inside, Free, Nearest, Slide, Sees, Reach, Walls, Path, Floor, Roof` each get one first line `if (Plan && ...) return Plan->...`. From outside to inside the walk is joined at the house's doors, as `World::Path` does today with its two (:273). The solid box of the house stays in the town; only while the Ropewalk is loaded does World leave that slab out. Hunts, traffic and the pawnshop never load it.
- **Limits.** Loading under 80 ms while the screen is dark (21 fields over the *whole* house took 205 ms and 4.6 MB; over two rooms each it is far less, not measured). A step with 15 policemen, four of the crew and ten others: under 0.25 ms on average, 0.85 at worst, as the city.
## 4. Which house
**Ropewalk Savings Bank**, in the town "the Ropewalk": founded by the rope makers of Chandler Street, rebuilt in 1949, for dockers and their wives. It is open from noon to nine, because its people work by day. Meridian Bank is where the money of the town lies; here lies the money of the street, and Dot says so once.
- It takes the two houses at the south-east corner of Chandler Street and Railway Avenue: the cafe house (67.94, 48.24) and the tenement (79.44, 48.24). Nobody uses them (checked in the contracts of steps 2 to 4 and in `Places`). Outer walls x 62.94 to 85.94, y 36.24 to 48.24: **23 x 12 m.** The bank has two storeys and a flat roof, 6.8 m, edge at 7.7; its neighbour to the east stays 22 m high. Why here:
  - **The train.** The tracks lie 10 m from the west wall, 7.4 m high. A train passes every 55 to 90 s for 9 s (Heist:413). Under it the drill, the hoist and a pried door are heard half as far, as today. And its lit windows look straight onto the roof.
  - **Far from Moreau's** (83 m) and from the garage (233 m by street, 1.4 times the shop's way), 92 m from the police station **[S4]**, and both great streets lead home.
  - **An alley behind it** for car, coal, coins and ashes, with two mouths.
- **Places** (new, kind 0 for the front, else 9): `ropewalk` (70.34, 49.6) looks (0, -1); `rope_alley` (82.94, 35.6); `rope_coal` (85.0, 35.6); `rope_hoist` (80.2, 35.6); `rope_ladder` (86.6, 35.6) on the neighbour's wall; `rope_line` (64.6, 35.6) the line box; `rope_tap` (66.5, 35.3); `rope_watch` (70.3, 66.3) across the street; `rope_slot` (73.4, 49.0), the night deposit. Car: alley (76.5, 33.8), street (71.0, 53.6).
## 5. The plan
Frame `u, w` of section 3: x = 62.94 + u, y = 36.24 + w. Outer walls 0.35, inner 0.15. Clear height 3.1, hall 6.5. The full table with every desk and wall is `Plan()` in `house.cpp` of the trial (there `X` is u and `Y` is w); PLAN copies it and owns it from then on.
```
 UPPER FLOOR  +3.4                       GROUND FLOOR  0                         CELLAR  -3.4            north, w 12: Chandler Street
+----+---------------+------+--------+  +----+--[door]--slot-+------+--------+  +----+---------------+------+########+
|west|  open: the    |secre-|manager |  |west|  H A L L      |loans |cashier |  |west| booths, chest |watch-|########|
|stai|  hall below   |tary  |  No. 1 |  |stai|  two storeys  |      |  No. 2 |  |stai| guard's desk  |men   |########|
|rs  +-----rail------+-- ---+--------+  |rs  | ==counter== g +-- ---+-- -----+  |rs gate  ~beam~      +-- ---+########+
|  gallery              corridor     |  |  tellers' strip      corridor      |  +####+--[VAULT]-+       corridor      |
+---- ----+-- -------+----+-- -------+  |       (hole)       +----+-------- -+  #####|  racks,  ||     +----+-- ------+
| books   | exchange |back| trustees |  |              +cage-+back|hoist|    |  #####|  boxes   || old |back|  boiler |
|         |  clock   |    |          |  |              |     |    |     |coin|  #####|  6 x 4 m ||books|    |hoist coal|
+---------+----------+----+----------+  +--------------+-----+----+-----+[al]+  #####+----------++-----+----+---------+   w 0: alley
```
| Part | u | w | What it is |
|---|---|---|---|
| Hall | 0.35 to 13.0 | 6.2 to 11.65 | 5.5 m deep, 6.5 high; two writing tables, two tall pillars, a bench; front door u 7.4, lies back 0.78 m as today's box |
| Counter, tellers' strip | 1.2 to 11.4, 0.35 to 13.0 | 5.6 to 6.2, 0.35 to 5.6 | 1.05 high, low wood with small glass, he can climb over it, gate at its east end; behind it desks as cover, and the vault right below |
| West stairs | 0.35 to 2.85 | 7.45 to 11.65 | the public way: to the gallery, and down to the boxes |
| Back stairs | 13.15 to 15.65 | 0.35 to 4.55 | cellar to roof; on top the hatch |
| Gallery | 0.35 to 13.0 | 4.7 to 6.1 | rail 1.0 high along w 6.15: sight, shots and a jump into the hall |
| Manager up, head cashier below | 17.55 and 18.05 to 22.65 | 6.15 to 11.65 | his desk (20.2, 9.3) **number one**, hers (20.4, 9.1) **number two** |
| Vault | 3.5 to 9.5 | 0.95 to 5.0 | walls 0.6; door u 5.2 to 6.4 in the north wall; dials at u 5.0 and 6.8, **1.8 m apart** |
| In front of it | 2.95 to 13.0 | 5.6 to 11.65 | day gate at u 2.95, light beam along w 6.4 at knee height, guard's desk, four booths, night chest |
| Watchmen; boiler | 13.15 to 18.6; 15.8 to 22.65 | 6.15 to 11.65; 0.35 to 4.45 | their table, rack with one gun; fuse box (18.8, 4.2), coal hatch (21, 1), foot of the ash hoist (17.3, 1.0) |
- **Loops.** Between every two floors there are two stairs, 12 m apart; in the hall one more way over the rail; later the hole. Dead ends, good to hide in and bad to fight in: books, exchange, trustees, manager, watchmen, boiler. **Ways in:** each serves both plans; what opens it quicker stands in section 7.
| Way | Seconds, how loud | Where he comes in | Good for | Its price |
|---|---|---|---|---|
| **Front door** | open until nine | hall | loud | everybody sees you |
| **Alley door** | pry 5.0, 6 m; picks 3.0 | coins, near the cashier and the back stairs | number two first | two rounds pass there |
| **Roof** | ladder 6 s, hatch 6.0, 4 m | top of the back stairs; with a rope from the skylight straight into the hall | number one first; a partner on the gallery | every train shows him: 1 s upright in its light while watchman D is outside and he looks up |
| **Coal hatch** | 5.0, 5 m; two at most | boiler room, at the fuses | the vault first, the hoist | a slide: nobody comes back out here; soot, so that whoever sees him in a uniform **[S3]** does not believe it |
## 6. Who is there
**By night, from nine to five.** Watchmen (`Who`, name, round, calculated at 1.3 m/s with their stops):
| | Name | Round | Seconds | On |
|---|---|---|---|---|
| A | Lyle Pruett | hall, loans, coins, up the back stairs, manager, gallery (**turns the key in the clock beside the door of the exchange**), down the west stairs | 104 | all |
| B | Otto Brandage | sits at his table with his back to the door 25 s, boiler, old books, desk before the vault 6 s, day gate | 80 | all |
| D | Walter Finch | gallery, manager, hatch, twice across the roof, books | 100 | normal, hard |
| C | Emmett Sloane | hall, coins, cashier, loans | 67 | hard |
- The clock works as at Moreau's (`ClockEvery`, here 104 s), but it hangs upstairs on the gallery: if A lies tied up, somebody must be up there every 104 s. Six hiding places: under both desks, behind the boiler, in a booth, in the cashier's cage, behind the trustees' table.
- **In the evening** (20:52, loud): manager Ambrose Tull in the hall by the gate, head cashier Henrietta Poole, three tellers, 4 customers (easy 3, hard 5), watchman A at the front door, B in the cellar. All can be shouted down and tied; each is a hostage as today. **By day** the same people without A's gun. Tull talks on the telephone upstairs at two; Miss Poole writes at her desk at three and leads people to the boxes.
- **What stands in for cameras in 1952.** Four things, each can be seen, understood and beaten:
  - **The round mirror,** one in each of two corners of the hall (12.6, 11.3) and (3.2, 6.6). A watchman within 9 m who can see the mirror sees what the mirror sees, at 0.4 of his eyes. Turn it with E, 2 s; or smash it, 10 m loud.
  - **The light beam** before the vault, an "electric eye" between two brass boxes at 0.45 m. Crouched men break it, upright ones step over it, a bag dragged low breaks it. It rings at B's table only: he comes and looks. In dust or smoke one can see it. Off: fuse, or the switch under the guard's desk.
  - **The watchman's clock:** above.
  - **Pedals** under the four windows and the manager's desk. In the evening a teller who is not on the floor within 5 s of the first mask steps on one: no bell, only a lamp in the police station. Cut the line first (`rope_line`, 2.2 s, seen from the avenue) and it takes `LineCutDelay` longer, as today.
## 7. What spying opens
Bits 16 to 26 of `ESpied`, in the order kept for them in step 3; bit 27, the dog, stays free for Meridian. Pins, strings, nights and "used up" as in step 3: five pins, nothing for sale. Nothing here is needed to play. Second row of the map at the table: the Ropewalk with its floors side by side.
| Bit, fact | How, where, when | Holds | What it changes |
|---|---|---|---|
| 16 **Their round** | two photographs of A at two windows at least 30 s apart, from `rope_watch` and the west windows, 21 to 5 | 3 nights | all watchmen on the floor plans, until the alarm. Worth most: see section 2 |
| 17 **When the lock runs out** | rent a box by day ($15), camera on the three clocks inside the open vault door, 5 m | tonight | the crew comes 200 s before it, not 320 s |
| 18 **Mr. Tull's face** | camera, 6 m, in a visit | 3 nights | he is marked from the first second; if he lies within 5 s no pedal is pressed: the first patrolmen 10 s later |
| 19 **Mr. Tull telephones** | tap `rope_tap`, second listening | tonight | **number one** is known: no way upstairs |
| 20 **Miss Poole's writing blocks** | camera on the block on her desk in a visit, 2 to 4 pm, 4 m: the pencil has pressed through | tonight | **number two** is known: no way to her desk |
| 21 **Pay day** | tap, first listening; or the notice in the window of the Comet | the night it names, at most every fourth | two more bags of cash in the vault; two more customers |
| 22 **How the coins come** | watch the coin truck in the alley, 20 to 21: three knocks | 3 nights | alley door in 1 s without a sound |
| 23 **The hatch** | up the ladder by night, camera on the hook | 3 nights | hatch in 2 s without a sound, and a rope hangs ready |
| 24 **The coal man** | see him leave the hatch open, 18 to 19 | tonight | hatch in 1.5 s, fuses and hoist are marked |
| 25 **Key of the day gate** | wax print from B's coat in the Comet, 18:30 to 19:30 | 4 nights, used up | gate in 1 s without a sound, not 5 s and 6 m |
| 26 **Key of the gun rack** | wax print, the same coat, the second evening | 4 nights, used up | rack in 1.5 s, not 8 s |
- String 19 + 20: the crew begins at the coal hatch with both numbers, 160 s before the lock. **A customer's visit** (noon to nine): change a dollar at window 3, sit on the bench, rent a box: Miss Poole leads him down past the gate, and he has 60 s alone in a booth. The best place to look around in the whole game, and it costs $15.
## 8. The vault (`Core/NRVault.h`)
Square steel door, stepped, 0.18 m thick, two dials, one wheel, a time lock with three clocks, glass behind the plate. (Meridian gets the round one.) A small engine of states without a world; the job tells it who stands where.
- `EVault`: Timed, Dials, Swinging, Open, Jumped, Cut.
- **The clock** in the hall, in the cellar and at the top of the screen in small hands: 4 seconds of it pass in one. Lock: 4:30. Charwomen: 4:50, so **300 s after the lock**. When it runs out: three clicks, heard in the cellar.
- **Two numbers of three each.** Each lies in one of three places of its desk (block, calendar, lower drawer), 4 s a place, drawn from the seed. Once found it stands on the screen for good.
- **Two dials.** `SafeLock` twice, slack 1, no listening: behind 18 cm there is nothing to hear. He turns one himself, about 15 s; Dot stands at the other as soon as he begins, and is ready after 12 s. Nobody is ordered around. Alone: turn the second dial, hold it with a wooden wedge (E 2 s), walk to the first. Then the wheel: he pulls it himself, E, 2 s, and the door swings 5 s.
- **Jumped.** At an alarm before the door is open the guard, or the glass, throws the bolts: numbers are worth nothing until morning. In the evening B slams it 6 s after the first shout, always. Then there are two tools, both in the car, **and he may use both:**
| | **Drill at the door** | **Lance through the floor** (a shipyard's oxygen lance) |
|---|---|---|
| Where | cellar, in front of the vault; one fights with two stairs in the back, gas is bad down here | tellers' strip (7.5, 2.2), behind the counter; windows, gallery and three doors look at it |
| Work | place it 4 s; then it runs alone. 180, 240, 250 s by level (`DrillTime`), jams as today | three cuts of 45 s, each needs a bottle of oxygen; **somebody must hold it**, he or a partner by order |
| Chores | a jam to mend; at 60 % the tone changes for 5 s: change to the soft bit (E 3 s) or the glass breaks, +40 s | three bottles from the car: each is carried like a bag of silver, 21 m; change a bottle 6 s; nobody can cross 1.5 m around it; its light shows him to everyone |
| Enemy | the lineman goes for the fuses in the boiler room | a shot at a standing bottle: 2.5 m, 60 damage, a third of the cut lost |
| Open after (calculated) | about 280 s | about 160 s in peace, 200 if a quarter of the time is lost |
| Then | 12 bags out by the stairs in 76 s, by the hoist in 61 | 101 s: one pulls bags up at the hole, 3 s each, two carry |
- **Inside:** 6 cash, 3 silver (dollars in canvas), 3 jewels in the customers' boxes (each must be forced, 5 s). **The black ledger** is the page of this job (`bPage`, `NoPage` as today). In front of it the **night chest**: 1 cash, 6 s. 13 bags; 15 on pay day. He needs 5.
- **The ash hoist:** E lays a bag on it, room for 4; it goes up with a rattle, 12 s, 9 m loud, and stands open in the alley 4 m from the car. Somebody up there must load. The police may look into it too.
- **The night deposit.** Three times between 4:20 and 4:50 (fish market, night kitchens, a bakery) and twice in the evening somebody comes to the slot, drops a leather pouch and goes: one hears it slide down the chute into the chest. A pouch is $60 each, straight into his pocket **[S2]**. In the quiet plan that man stands 1.5 m from the front windows for 8 s: everybody freezes. It is the sentence the whole game is named after.
## 9. How it plays
**Quiet, normal, minute by minute** (from section 2; what partners save or cost is not measured). 4:16:40 the car stops in the alley. 0 to 120 s: both numbers, past A, B and D; Dot listens at the exchange and turns the key if A sleeps; Sal waits at the hoist; Augie takes the fuses or the beam. 120 to 200 s: day gate, mirror, chest, boxes of tools down the stairs; the last pouch comes. 200 s: click, click, click. 217 s: both dials. 225 s: open. Until about 370 s: twelve bags, by hoist or stairs. 500 s: the charwomen come through the alley door with their buckets, and if one of them sees a man without a uniform she screams. The drive home is the first one at dawn, with light in the streets.
- **What turns it.** Seen with time to shout, a shot, a missed clock with the line whole, the beam with B awake and no answer, the charwomen. The phases are today's `GoLoud`. Nothing is lost: *before the lock* Sal brings drill and bottles down in 20 s and the loud plan goes on with fewer hostages; *door open* they fight for the bags that are left; *numbers found* stay worth $0, and everybody knows it. In the dark before dawn the police come 15 s later than in the evening.
- **Loud, normal.** 20:52 through the front door. 0 to 20 s: masks, shout, tie; B slams the vault; choose drill, lance or both. First patrolmen 20 s, squad cars 40 s, first wave 52 s (all later than at Moreau's by the longer way; BOTS). Each wave brings one thing that only a house with floors can:
| Wave | From | New here |
|---|---|---|
| 1 | street and alley | the gallery: a partner up there sees them first; the police want it too |
| 2 | street; gasser | he throws down the stairs: gas stays longest in the cellar |
| 3 | alley; marksman on the tracks (57.0, 47.0), 7.4 m high | two men over the neighbour's ladder onto the roof: steps are heard above, then the skylight breaks |
| 4 | everywhere; Bulldog | he comes down the back stairs. Two stairs: one holds him, the others go the other way |
| Push | as today | the bags are all on one floor now; the hoist still runs |
- At most 15 alive, as today. They come over sides, not out of corners: `Side` gets a third value, Roof, used from wave 3.
- **What the crew does.** Four orders as today; `Hold` holds on the floor where he looks. Without an order they spread: one where the work is, one on the floor above it, one at the pile. They use both stairs, never the rail. On the way out: 5 bags are enough, and the more stairs the heavier each of them: silver up the stairs is 1.5 m/s.
- **Never more than 20 s with nothing to do:** jams, soft bit, bottles, chest, boxes to force, hoist, pouches, ammunition in the watchmen's room, hostages, telephone, mirror, rack. BOTS measure the longest gap; limit 20 s.
- **Why it is not the pawnshop again.** A puzzle with a clock instead of a race; two people open it; three floors with a fight above and below at once; a second way into the vault that he makes himself; money that comes in while he takes money out. **What one tells others:** the man at the slot while four people hold their breath. The beam in the plaster dust. Burning through the floor and seeing the guard look up. Standing at the drill while the train shakes the lamps. Lying flat on the roof in the light of the train. Silver dollars rolling down the stairs when a bag is shot. The charwoman with her bucket at ten to five.
## 10. Pay, rank, guns
**Pay.** The bags keep their prices (`BagPay`). `Site::Pay` is 0.7: notes of a bank have numbers, and the buyers know it. A quarter each, waves as today. Calculated, his quarter before costs:
| | quiet, 11 bags | loud, 8 bags, 2 waves | Moreau's today, a try (measured) |
|---|---|---|---|
| easy | $1,232 | $1,330 | 406 to 425 |
| normal | $1,760 | $1,900 | 609 to 670 |
| hard | $2,641 | $2,850 | 543 to 1,070 |
- With the same share of won jobs that is about twice as much a try, for a job that takes about half as long again. Name: won 14 instead of 10, the rest as in step 2.
- **Rank.** It opens at **rank 6, Talk of the Docks** (88, about the ninth job). Dot puts the plan on the table: "Not Moreau this time." The table then asks first *where*, then how. A career of 25 jobs of which 8 are banks brings on normal about $5,700 more (calculated, with BOTS' pay of a try): that pays for the $2,250 of new guns and what step 3 left open. **Not twice in a row:** after a bank job, won or lost, the Ropewalk has three watchmen and a policeman at the door for three nights; he sees it from the street. Moreau's is always open.
- **Three guns,** `EGun` 11 to 13, behind the eleven of step 3. Fields in the order of `GunDef`:
```cpp
{"Stevedore automatic shotgun", 5, 30, 17.f, 27.f, 2.9f, 9.f, 25.f, 0.12f, 0.60f, 8, true, false, 0.054f, 0.039f, 0.014f, 0.012f, 0.100f, 0.060f, 0.016f, 58.f, 0.24f, 0.21f},
{"Ridgeback hunting rifle", 5, 25, 125.f, 340.f, 0.95f, 70.f, 120.f, 0.80f, 3.1f, 1, false, false, 0.048f, 0.0004f, 0.046f, 0.026f, 0.100f, 0.062f, 0.012f, 66.f, 0.34f, 0.28f},
{"Foundry automatic rifle", 20, 100, 43.f, 104.f, 8.0f, 32.f, 66.f, 0.60f, 3.2f, 1, false, true, 0.040f, 0.006f, 0.038f, 0.006f, 0.080f, 0.016f, 0.009f, 62.f, 0.32f, 0.30f},
```
Men a minute, one after the other, with loading (`guns`: plain target men with the health of normal, a hand that shakes 0.012 rad; the order counts, not the value):
| | patrolman at 6, 12, 25, 40 m | riot officer | Bulldog |
|---|---|---|---|
| Harbor / **Stevedore** | 32, 23, 3, 0 / **44, 32, 2, 0** | 29, 17, 1, 0 / **40, 24, 2, 0** | 17, 9, 0, 0 / **25, 14, 0, 0** |
| Longshore / **Ridgeback** | 35, 33, 21, 14 / **30, 28, 18, 11** | 21, 19, 12, 7 / **30, 28, 18, 11** | 14, 13, 8, 5 / **17, 15, 9, 6** |
| Riveter / **Foundry** | 56, 48, 25, 9 / **61, 51, 31, 18** | 43, 36, 16, 6 / **48, 39, 22, 13** | 26, 21, 8, 2 / **29, 23, 13, 6** |
- **Stevedore:** five shells in 1.4 s, then 3.3 s with an empty gun. Gun seller, rank 7, $620.
- **Ridgeback:** every man but the Bulldog falls to one shot in the body, as far as he can see; better than the Longshore only against armour. Its sight is a glass: while he aims the view narrows to 28 degrees. Rank 8, $680.
- **Foundry:** 120 bullets in all; he walks 12 % slower with it and cannot climb with a bag and it. `GunDef` has no weight: one new field at the end, `float Weight = 1.f` (here 0.88), read by `WalkWish`. **It hangs in the rack of the watchmen's room.** Force the rack, carry it out in the hand of his second gun, and it is his for good. Whoever never does can buy it at rank 9 for $950.
Each gets the five places with two kinds from step 2's general shares, no special ones.
## 11. Sequences, texts, save
**Sequences** (`EScene`, at the end; E 0.6 s skips, short form from the second time, never while somebody can shoot at him):
| Name | When | Long, short |
|---|---|---|
| `RopePlan` | first time at the table: the street with a train, the door, Miss Poole turning the sign to "Closed" | 7 s, 2.5 s |
| `LockRuns` | the third click: clock, his eyes, Dot's hand on the dial. He can move after it at once | 2.5 s, none |
| `VaultOpens` | after his own pull at the wheel: the steps of the door, the light runs over the racks | 5 s, 2 s. Loud: none, the door just opens |
| `FloorFalls` | the cut closes: the round slab drops, dust, the beam below | 2.5 s, 1 s, at half speed of everything around |
| `Dawn` | the way home after a quiet job: the car under the tracks, milk bottles, first light | 6 s, 2.5 s |
- `EMark` gets Front, Vault, Hole, Roof. `MasksOn`, `FirstSquad`, `LastDoor`, `HomeWithLoot` come from step 1 with this house's marks. **Texts** stand beside their tables. The fourteen losses in JobTypes get `%s` for the house: "Moreau's Loans" or "the Ropewalk Savings Bank" (`Site::Name`, `Site::Street`, `Site::Inside` "the shop" or "the bank"); the pawnshop's fourteen sentences stay letter by letter, and a test compares them. Crew lines as text, no voices. Dot: "Two numbers, two people. They do not like each other, so we have to find both." Sal: "Third click. Now." Augie: "Do not step on the slab." Sounds from what we have: train, dial, telephone, metal, gas, coins; no new bought ones.
- **Save, version 6.** First line `nickelrain 6`, as long as before. New lines, all may be missing: `site=0|1` (what the table shows), `ropewalk=won,lost,best bags,best pay,nights shut`, `ropefacts=11 numbers` (as `holds` of step 3: nights left + 10 x order; `known` keeps the bits), `rack=0|1`. Guns go into `own`, `used`, `fit` of step 2, which grow at their ends. **Version 5 [S4]** opens with none of these lines: Moreau's on the table, bank open if the rank is 6 or more, and the plan sequence still to come. The first write keeps the old file once as `NickelRain.save.v5`. Numbers out of range are clamped; a damaged line is a missing line. A job is never saved half way, as today.
- **New names, only at the ends.** `EDo` ReadDesk, SecondDial, Wedge, Wheel, DayGate, RoofHatch, CoalHatch, Ladder, TurnMirror, Beam, Lance, Bottle, SoftBit, ForceBox, Chest, Hoist, RopeUp, Rack. `EGoal` Numbers, LockWait, Dials, Lance, Bottles. `EThing` Lance, Bottle, Slab, Hoist, Mirror, Pouch, Bucket. `NR_JOB_CUES` NumberFound, LockClick, DialSet, VaultSlams, VaultSwings, BeamBroken, MirrorTurned, BottleSet, CutHalf, CutDone, FloorFalls, ToneChanges, GlassBreaks, HoistRuns, HoistUp, PouchDrops, RoofSteps, SkylightBreaks, CharsCome, RackOpen, TrainSees. `NR_LINES` OneNumber, BothNumbers, AtTheDial, ThirdClick, VaultShut, BottleEmpty, SlabFalls, OnTheRoof, BelowUs, HoistFull. `ESpied` 16 to 26, `EString` Numbers. `ENear` Ropewalk. `ESite` Pawnshop, Ropewalk. `Numbers`, after 201: `Site, Sheet, LockIn, Number1, Number2, Dial2, Cut, Bottle, HoistLoad, Train`: 211. `Road` does not grow. `Numbers` X, Y, Z of everybody are real storeys, never sheets.
## 12. Who builds what
**Now, before steps 2, 3 and 4 are joined.** New files only. They include `NRGadgets.h`, `NRSafe.h` and each other, nothing of Job, World or Room; so no join can break them. Each has its own tests.
| Who | Files (his alone) | Builds |
|---|---|---|
| **HOUSE** | `Core/NRHouse.h`, `Tests/house_tests.cpp` | section 3: types, squares, gaps, stairs, fields, noise, `Real`. Tests with a small house of his own: three floors, 6 x 8 m |
| **PLAN** | `Core/NRRopewalk.h` (the tables), `Core/NRSite.h` (what a job needs from a place), `Tests/ropewalk_tests.cpp` | sections 4 to 6 as data: rooms, ways, rounds, covers, crew posts, goods, seats, car, sides of the police, texts. `NRSite.h` also holds **the pawnshop's row, copied number by number** from `jobmap`, tested against it. Begins with the trial's `house.cpp`; until HOUSE is ready he tests with that |
| **VAULT** | `Core/NRVault.h`, `Tests/vault_tests.cpp`, `Tests/vault_sim.cpp` | section 8: clock, numbers, dials, drill with soft bit, lance, bottles, hoist, chest and pouches, as states with times; 10,000 random orders of action |
| **NIGHT** | `Core/NRNightWatch.h`, `Tests/watch_tests.cpp`, `Tests/quiet_sim.cpp` | section 6: rounds over sheets, mirror, beam, clock, charwomen, the man at the slot, evening people and their seats; the two thieves of section 2 as test players, with partners and hiding added |
- `NRSite.h`, the heart of the later wiring:
```cpp
struct Site { const char* Name; const char* Street; const char* Inside; const HouseDef* House;   // House nullptr: the pawnshop's Room
	Pt Front[3], Back[3];                       // outside, door, inside
	Pt Middle, Clock, Phone[2], Fuse, Pile[2], CarAt[2], LoudFrom, Squad[2], Ladder; float CarYaw;
	const HouseSpot* Goods; int GoodsN; int BagsAll, BagsNeeded; float Pay, NameWon;
	float FirstMen, FirstCars, FirstWave; /* added to JobTune */ int Sides; };
```
**After the join of steps 2, 3 and 4.** First the lead: `if (Plan)` in Room and World as in the trial, `Fold` in `WalkOn`, and *nothing else*; then `job_sim`, `heist_sim`, `hunt_sim`, `night_sim` must be equal line by line. Only then the rest.
| Who | Files | Wires |
|---|---|---|
| **HEIST** | `Core/` NRJob*, NRHeist, NRRoom, NRWorld; `Tests/` plan, heist, player, route, world, core, front, foot | **a.** `jobmap::` and `pawnshop::` become `S.` of `Site` (92 + 59 uses), old jobs equal again. **b.** `Far` in the 42 lines, heights of partners, watchmen and civilians. **c.** vault, lance, hoist, ways, roof side, orders on floors. Three steps, three joins |
| **HOME** | `Game/` NRGame*, NRSaveFile; `Core/` NRSave, NRScenes, NRSpy (bits 16 to 26) | choice of the place, floor plans on the table, visit with the box, sequences, save 6, `Real` where State, Bodies, Things and sounds are filled |
| **MONEY** | `Core/` NRGuns, NRParts, NRClimb, NRMoney | three guns, `Weight`, rank 6, pay, nights shut |
| **STREET** | `Core/` NRDrive, NRDriveLaw, NRHunt, NRDay | hunt from Chandler Street, hours noon to nine, coin truck, drive at dawn |
| **BOTS** | `Core/NRJobTune.h`; `Tests/` job_bot, job_sim, career_sim, run.sh | section 13 |
| **Lead** | NRDistrictMap, `Art/district.py` with the GD, `Web/bridge_job.cpp`, `Docs/` | new places; house height 7.7 (`NR_STEP5`, as `NR_STEP3` today); **every pavement box of the two old houses stays**, and no `rnd` is drawn more or less than now |
- **The Game designer makes** (1 to 6 can begin today: sizes are final unless HOUSE finds a fault; frame as in section 5, origin the south-west outer corner at the pavement's height; into `Docs/PC_NEXT.md`, "Phase 4, step 5"):
1. **A gray house first:** floors, walls, stairs and holes as plain boxes, 23 x 12 x 10.9 m, in the test map. Walk it: are 2.5 m stairs wide enough with a bag, is the gallery's rail right at 1.0? This answer is the most valuable of all and wanted first.
2. **`SM_Rope_Front`** 23 x 7.7 m: pale brick, green glass tiles, steel letters ROPEWALK SAVINGS, tall windows of the hall, clock, door u 7.4 lying back, night slot of brass at u 10.5 (`SM_Rope_Slot`). `SM_Rope_Side` to the railway with four windows, `SM_Rope_Back` with alley door 1.1 x 2.3, coal hatch 1.0 x 0.8, hoist hatch 1.5 x 1.2. Where the old steps stand (79.44, 48.84; 2.5 x 1.2 x 1.0) a stone flower box, at (74.75, 48.74; 1.26 x 1.0 x 0.52) a low bench.
3. **`SM_Rope_Hall`**: patterned tiles, tube lamps, counter 10.2 x 0.6 x 1.05 with four glass sides, two pillars, `SM_Rope_WriteTable` 1.8 x 0.6 (two), gallery with rail, `SM_Rope_Mirror` 0.6 round on an arm that turns.
4. **`SM_Rope_Stairs_A`** and `_B`: two flights of 10 steps 0.17 x 0.30, landing 2.5 x 1.2, rail; one piece for each storey, so that it can be used in the hotel.
5. **`SM_Vault_Square`**: frame, door 1.2 x 2.0 x 0.18 with three steps, hinge on the east, wheel, two dials 0.12 that turn, bolts, behind glass three clocks that run; drill place as on the safe. Day gate `SM_Vault_Gate`. Inside: racks, `SM_Vault_Boxes` wall with three doors that bend, canvas bags, black ledger.
6. **The lance:** `SM_Lance` 1.6 m with hose, `SM_Oxygen` bottle 1.1 x 0.2 m, sparks, a line in the floor that glows behind the flame in three thirds (`nr.Cut 0..3`), the slab 0.9 m across and the hole with its broken iron rods. The light of it on walls and faces is the picture of this step.
7. Upper floor: manager with portrait, secretary, trustees' table 4.4 x 1.2, exchange with switchboard and watchman's clock, books. Cellar: booths, guard's desk with the two brass boxes of the beam, chest, watchmen's table, rack with the Foundry, boiler with fire, coal, `SM_AshHoist` 1.4 x 1.1 with lattice doors. Roof: hatch, skylight 5.0 x 2.5 that breaks, chimney, puddles.
8. **Three guns** with hands, loading, glass sight; then people: Tull, Miss Poole, three tellers, four watchmen, three charwomen with buckets. No faces of real people.
9. **Light and cost:** only the floor he is on, its stairs and what the rail and hole show are drawn; under 33 ms as everywhere. The train's light through the west windows and over the roof. Morning at ten to five.
10. Floor plans for the table and the small map: four sheets of blue paper, his own floor in front. Testers: `nr.Rope 1`, `nr.Sheet 0..3`, `nr.Lock 0..1`, `nr.Hole 0..1`, `nr.Hoist 0..1`.
## 13. Proof
1. **house_tests:** 100,000 random walks over all stairs: never in a wall, never off a sheet, up and down brings him back to the centimetre; `Sees(A, B) == Sees(B, A)` within one square; nothing seen across two floors or without a gap; each way of `Path` can be walked by `Slide`, with every combination of shut doors; a shot over the rail hits the same man whether asked from above or below; `Real` has no jump over 2 cm between two steps anywhere.
2. **ropewalk_tests:** every room, spot, seat, post, stop and bag can be reached from every way in; a man with a bag fits; rounds have the seconds of section 6 within 3; each floor pair has two ways when any one door is shut; no cover stands in a wall; the pawnshop's row equals `jobmap`, each number.
3. **vault_tests, vault_sim:** from every state of the vault one can still get the money; no order of events loses the job by itself; drill and lance at once; glass, shot bottle, empty bottle, holder falls, power off. Lost: never for lack of a tool.
4. **quiet_sim:** the two thieves again in the real classes: with the round known 100 %, as in section 2; by sight with partners and hiding 45 to 70 % on normal; each fact alone makes nothing worse; facts 16 + 19 + 20 save at least 60 s.
5. **Old jobs number for number:** after the lead's step and again after a. of HEIST; `job_sim`, `heist_sim`, `night_sim`, `hunt_sim`, `drive_sim`, `route_tests`, outputs compared as files.
6. **job_sim** at the Ropewalk, loud and quiet, without facts, a fitted Riveter and rank 6 (the usual player at that time): **easy 70 to 90 %, normal 55 to 75 %, hard 35 to 60 %**; neither drill nor lance over 65 % of the won loud jobs and at most 12 points apart; each of the four ways in used in at least a tenth of the quiet ones; a fight on every floor in two of three loud jobs; longest gap under 20 s; 8 to 12 minutes with the drive. Up to 10 points off goes into `Docs/BALANCE_LATER.md`, as ordered.
7. **career_sim,** 25 jobs: nobody gains more than 25 % by robbing only the bank; rank 10 between job 14 and 24 as in step 2; some new thing at least every third job up to the end.
8. **Saves:** real files of versions 2 to 5 and a damaged one open, write 6, open again. **By keys,** 20 seeds a plan: visit, box, table, job, hoist, hole, home; each sequence skipped.
9. **Cost:** `SPEED=1` with 15 policemen on three floors: section 3's limit. **Three testers** ask besides: did you always know which floor the noise came from? Did you ever wait? What did you tell somebody afterwards?
## 14. Decided, unsure, left for step 7
**Decided without asking.** Floors as sheets instead of a third number. A savings bank of 1949, not a small copy of Meridian. Two old houses under one new front. Loud in the evening with people, quiet before dawn without: the vault makes them two different jobs, and it stays within the hours of robbing, 20 to 5. No numbers at gunpoint, no one led around: the owner wants no escorts. The manager cannot open it alone, and the sign on the door says so. Numbers are never lost by chance. Partners set the second dial by themselves. The dog stays away. The Foundry is stolen, not bought. No dropping bags down the chute, no lift, no tunnel: later.
- **For the owner:** does the bank open at rank 6 (about the ninth job), or should one see it earlier? Planned is 6; from rank 3 on he can already visit it and rent a box.
- **Unsure.** Whether 2.5 m stairs are good to fight on: the gray house answers it. Whether the police do well on stairs; if they stand in rows, they wait on the landing below until two are there. Whether the lance is too strong, with one player holding it and three good partners: first lever is the bottle. All times of waves. How much a career really gains: the calculation uses today's share of won jobs. Kills a minute hang on a hand that shakes 0.012 rad; with half of that the rifles gain most. Whether fields over two rooms load in 80 ms. Line numbers after three joins. Whether five pins are too few for two targets.
- **To settle when the earlier steps stand:** numbers of `ESite` in `JobSetup` (a field at its end, 0 = pawnshop); whether step 3's visit code can lead him into a second house; whether the lawyer and cell **[S4]** know a loss at the bank.
- **Left for step 7, and nothing thrown away:** hotel and Meridian are `HouseDef` and `Site` tables; stairs, fields, mirror, beam, clock, hoist, vault and both tools are there. Meridian gets what is missing here: the grand hall of 1910, the round door, more floors, a lift, being locked in over night, the dog, a second crew of guards, its own square with four sides. The hotel gets guests, sleepers and safes in rooms. Open for both: five sheets and more, sight over two floors in an open stairwell, and a building that is loaded while the town lives on around it.

## 15. The plan as it was really drawn (2027-01-01, 4:55 pm Eastern)
PLAN has built the tables (`Core/NRRopewalk.h`, not on `main` yet) and walked through them. **Where this section differs from section 5, this section counts.** Picture of all four floors: [ropewalk_plan.jpg](ropewalk_plan.jpg), drawn from the tables.

| What | Where (u, w) | Why |
|---|---|---|
| Buttress beside the vault door, cellar | 8.0-8.5, 5.6-6.6 | otherwise one walks past the light beam |
| Day gate opens at w 6.4-7.4, bars 5.6-6.4 | u 2.95 | the beam begins at the bars |
| Door hall to loans | 13.075, 10.5 | a loop; no dead end |
| Door manager to upper corridor | 20.7, 6.075 | a loop |
| Counter open at its west end too | u 0.35-1.2 | the strip behind it was a trap |
| Hall pillars | u 4.35-4.85 and 9.15-9.65, w 6.9-7.4 | they stood before the tellers' windows |
| Fuse box | 19.9, 4.4 | it hung in a doorway |
| Night chest; chute | u 9.9-11.2 (chest), 10.5 (chute) | right under the slot |
| East end of the cellar corridor is filled | from u 20.0 | dead corner |
| Tall cupboards at the east ends of the ground and upper corridors | 22.0-22.65, 4.6-6.0 | dead corner |
| Recess under the back of the hoist is filled, ground and cellar | 15.8-16.6, up to w 1.5 | dead corner |
| Walls of the booths are longer | w 9.7-11.65 | the hiding place could be seen from the round |
| Desks with a raised edge 1.1 high toward the door | loans, cashier, secretary, manager, one behind the counter | 0.78 covers nobody |
| Street car | town 69.2, 53.6 | a parked car stands at 74.84, 53.54 |
| Front door lies back | w 11.22 | as in the picture of the front |

In the gray house please look above all at: the two stairs with a bag and with somebody coming the other way; the view from the gallery's rail into the hall; the strip behind the counter as a place to fight; the corridor in the cellar, which is the only way back while the day gate is shut.
## 16. Changed after the gray house (5:55 pm Eastern). This counts before sections 5 and 15
| What | Before | Now |
|---|---|---|
| Upper floor, west stairs, over the up lane (0.35-1.6, 7.45-11.65) | drawn as floor; the rules already had it open | open, with a rail 1.0 high at 0.35-1.6, 7.35-7.45 |
| Upper floor, door of the trustees | 18.8, 4.525 | 16.4, 4.525: now the first door, on the alley side |
| Upper floor, door of the secretary | 15.4, 6.075 | 16.8, 6.075: 3.15 m of blank wall before it |
| Upper floor, east end of the corridor (22.0-22.65, 4.6-6.0) | cupboard 1.9 high | bench 0.5 high; a picture over it would help. Ground floor keeps its cupboard |
| Ground floor, middle desk (5.2-6.6, 3.3-4.0) | 0.78 high | 1.1 high, all of it |
| Ground floor, tall cupboard at the counter | none | 7.0-7.5, 4.75-5.6, 1.9 high; 0.75 m and more free between it and the desks |
| Post of the crew behind the counter | 6.8, 4.95 | 6.4, 4.9 |
| New covers | none | 4.85, 3.65; 6.95, 3.65; 7.85, 4.75 |
| Cellar, under the west stairs | shut | open 1.65-2.85, 7.45-10.45; broom cupboard 2.4-2.85, 8.0-8.5, 1.9 high; shelf with buckets 1.65-2.1, 9.4-9.7, 1.5 high; he hides at 2.05, 10.08; sign BROOMS AND BUCKETS |
Unchanged: stairs 2.5, rail 1.0, the surprise before the vault, all names, the order of doors and spots (new ones stand at the end).
