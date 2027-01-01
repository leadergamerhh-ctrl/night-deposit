# Phase 4, step 6: the big prison
Written 2027-01-01 as the contract of four builders who can start now, those who wire it in later, and the Game designer (GD). The plan is row 6 of `Docs/PHASE4.md`; the owner's wishes are `Docs/JOB_SPEC.md` 16 ("Jail", "One world", "Changing over", "Cinematic sequences"); what to take from other works stands in `Docs/REFERENCES.md`. **Nothing in here is built.** From step 2 is marked **[S2]**, step 3 **[S3]**, step 4 **[S4]**, step 5 **[S5]**. "Measured" was measured (section 2 says how). "Calculated" was worked out from measured things. Every other number is a first value that BOTS may change, in its table only.

**In one paragraph.** Fort Tarry, an old sea fort, lies in the harbour straight across from the hideout: whoever leaves the garage sees its lamps turn. He goes there only when he puts his name on a paper. Inside there is one clear day of four parts: **Line, Work, Yard, Dark**. Three people are worth knowing, each needs one thing from outside and each knows one way out: under the wall at low water, through the gate in a guard's coat, or by force with the crew at the gate. Each way needs three pieces; every piece can be made inside or fetched by Dot, Sal or Augie in the city. One thing always changes on the last day. **The siren always comes; the only question is where he is when it does.** Then the same harbour, the same streets, the same hunt. What he brings home is not money but a person, and each person changes the city for good. Whoever has enough lies down, and is free.
## 1. What exists and what is missing
- **On main:** the small jail as rules, not wired: NRCell (one guard, one window, `WardPlan` is a table), NRJail (`JailBook`, `Record` 0 to 4, `Met`, the three neighbours with what they want), NRPartner (`Crew4`, `EErrand`, changing over). NRScenes, NRDress, NRSpy, NRHunt.
- **Only on the copy of step 5:** NRHouse (floors as sheets, stairs, fields, sight through gaps), NRRopewalk, NRSite, NRVault. NRHouse needs nothing but `NRGadgets.h`.
- **Kept free for this step [S4]:** record 4, one new skill, work and yard, trading, two who need each other, the ride over the bridge. **Kept by this step:** the sentence "serving is always there and costs nothing", one of two worlds moves, skipping by 0.6 s E.
- **Missing:** any water, harbour or bridge. The west side of Quay Road is a closed row of houses without boxes in the rules; behind it is nothing. Ferry House stands at its middle as a picture.
- **No second system.** The fort is a `HouseDef`. The night work is `CellRoom` with a second `WardPlan`. The fight at the gate is a row in `NRSite.h`. New are only the day, the book of a stay, and the bay.
## 2. What was measured before the numbers were set
Programs in `/tmp/claude-0/s/936695750120/scratchpad/p4s6`: only `fort.h` is needed later (section 12). They use the real `House`, `World`, `CellRoom` and its test players. Shared machine, one process at a time.
- **The fort** (`t1`): 66 x 50 m, four sheets, 35 rooms, 259 boxes, 41 doors, in the real `House`. 400 random ways over all floors were walked to the end, **0 got stuck**. Built in about 240 ms, 25 MB; a way takes 0.15 ms on average and 4.2 at worst, one look across the yard 0.0025.
  - **Two traps for tables.** A stairwell needs its own walls on three sides (and its middle on a full 10 cm line, as in the Ropewalk): without them 33 of the 400 ways ended on the wrong floor. `House::Tree` holds 64 doors and seams; with a door in each of the 24 cells there were 63. So only the seven cells of people with names have real doors: 46.
- **Ways by foot** (`day`, 3.3 m/s): from the middle of the yard every place of work is at most 11 s away, sick room 15 s. Cell to the winches 79 m, 24 s. Nobody will ever walk for half a minute.
- **The day** (`days.py`, 3,000 stays a line; walks are measured, seconds of each chore are guesses): only skipping **43 s a day**; an ordinary day 3 to 4 minutes; until a way is ready 7 to 13 minutes of play inside, or 10 to 13 with the crew's 5 minutes outside.

| Way | made inside alone: days, minutes (usual player) | with the crew: days, minutes | lost something to a search (careful, usual, first time), inside alone |
|---|---|---|---|
| Low Water | 3 (slow tenth 4), 13 | 2, 13 | 19, 38, 47 % |
| Clean Linen | 2 (slow tenth 4), 7 | 2, 11 | 11, 24, 27 % |
| The Front Door | 3 (slow tenth 4), 10 | 2, 10 | 19, 39, 47 % |

  With searches on 45 % of all mornings a usual player lost something in 54 % of the stays: too much. So 30 %, never the first morning, one thing at most.
- **Night work at the grille** (`vent`, real `CellRoom`, 400 nights a line, rain): two parts of 12 s a night with the first search for the iron: careful 83 s, usual 89, first time 160. Found: 0, 0, 3 and for the one who never listens 16 %.
- **The walk under the yard** (`night`, real sight, Gorm's round 152 s, Moss at the boilers): 39 s crouched without a stop. Before there was a closet at the end of the passage nobody got through well (22 % at best). With it:

| | knows Gorm's round | waits for the shovel | usual | first time | never waits |
|---|---|---|---|---|---|
| unseen to the tide room | past Gorm 100 %, 39 to 63 s | 66 %, 106 s | 43 %, 83 s | 27 %, 74 s | 15 % |
| Lenny keeps watch and whistles | | 74 % | 59 % | 47 % | 38 % |

  Seen does not mean lost: the siren goes earlier (section 7).
- **The bay** (`bay2.py`, 1,200 a line; rowing 1.7 m/s, two lamps, a rifle while the light holds him; the players are guesses): with the siren from the first stroke careful and usual get over in 118 and 104 s, first time in 98 % with 60 of 100 health; **who never lies flat is pulled out of the water in 87 %.** With lamps that swing blindly it was no game at all (92 to 100 % unseen), so they search where they think he is.
- **The town** (`see.py`, `town`): if the cafe and the tenement opposite the garage (y 11.9 to 34.9) are not drawn, the fort is seen from 373 of 1,565 places, well seen from 63; today its lamps would be seen from 230, over the low Ferry House. From the garage door it is 20 degrees wide, wall 4, lamp mast 12 degrees high. Landing places: section 4.
- **Those two houses may not simply be left out** (`Art/district.py` on a copy): four boxes of their fronts vanish from NRDistrictMap, and step 5 measured that such a thing changes 36 hunts. So their boxes stay: steps, bench, pipes become quay furniture.
- **Not measured.** The fight of the third way: a sum of fire exchanged was tried, said "100 %" for everybody, and was thrown away. All times outside (5 minutes, as in step 4). Every hunt from the landing places.
## 3. How he gets there
**Nobody is ever sent. He is asked.**

| Way in | When | What he sees |
|---|---|---|
| **The paper** | in the small jail **[S4]**, from his second arrest on and from rank 4 | Hobb hangs a sheet on the bars: "Sign, and you go over in the morning." E held 1.5 s at the sheet. Bunk, bail, window and chain work as before, whatever the record says |
| **On purpose** | rank 6, a card at the planning table, by day or night | Tolliver: "You want in? Nobody ever asked me that." No arrest, no gun lost, pockets empty, two lines for the friend he wants |
- Calculated from step 4's 15 to 16 % arrests a job: the paper has been seen by 46 to 49 % of players after 10 jobs, 68 to 72 after 15, 91 to 93 after 25 (rank not counted). Hence the second door at rank 6, about the ninth job.
- **A player who never wants it** never signs, and misses no gun, rank, job or money; only the three people of section 9. Option "Fort Tarry: when I sign / never ask me".
- **Does going in pay?** Once for each friend. About 20 minutes with the hunt (calculated) bring 24 name the first time and no money; a loud job brings about 31 dollars and 0.85 name a minute **[S4]**. So it is, once for each way, a little more name than working, no dollar, and one person. When all three are out, card and paper disappear: "The fort is full of people who never rob anything."
- **The sentence** is 10 nights. The judge said months; nobody counts them. There is no bail. **Serving:** his bunk, any time, hold E 1.5 s: one cut, all nights pass one by one as in a bed (streets cool, facts run out), the sequence TarryFree, record empty, name +0. This never closes.
- **Lost on entry:** what the arrest has taken already. Never safe, hideout, ranks, parts, tricks.
## 4. Where it stands
- **Fort Tarry**, 1861, for guns that were never fired. East wall at x -226, corner (-292, -2) in the town's frame, 66 m east to west, 50 north to south. It stands on 4 m of rock, so its cellar lies just above the water. Beyond the map in every direction; no box of the town moves. Its sheets lie at y +200, +400, +600, far from the Ropewalk (x 63 to 86) and the small cells (400, 300).
- **The gap.** On Quay Road the two houses opposite the garage are no longer drawn. There is a quay with an iron rail, steps down to the water, a bell buoy, and 120 m of water. The view: garage door, road, fort. **The Tarry causeway** runs on wooden piles from the arch of Ferry House to the gate, 120 m, one lane, closed to him.
- **In the free city before he is ever inside:** two lamps sweep the water from 21 to 6; the whistle at seven and five; **Old Agnes**, the bell buoy, every 40 to 70 s for 6 s in rain and fog; the grey linen van over Canal Street at three each afternoon; Tibbet drinks coffee in the Comet from 18 to 20.
- **Landing places,** all free and joined to the town (measured, metres to the garage on foot):

| Id (kind 9) | Where | Home | Good for |
|---|---|---|---|
| `quay_steps` | (-105.3, 23.0) | 18 | nobody waits there yet |
| `cannery_steps` | (-105.3, -78.0) | 107 | headlamps stand on the quay |
| `ferry_gate` | (-101.0, -10.1); 94 % of the apron free for a car | 39 | van and truck |
| `boat_slip` | (-27.7, -88.0), Pier 9 | 145 | where Lenny's boat lies |
- **From one world into the other without a cut that anybody notices.** At the quay he goes under the steps, dark for 0.3 s; with van or truck through the arch of Ferry House. As the window of the small jail **[S4]**.
## 5. The plan
Frame `u` east, `w` north, as in NRHouse. Floors 0, cellar -3.4, upper +3.4, roof +6.8. Outer walls 1.0. The exact table is `Make()` in `fort.h` of the trial; FORT copies it and owns it from then on.
```
 GROUND                                                          north, w 50
+------------------------------------------------------------------------+
| ##  p i p e   w a l k   (dark, 1.1 m wide) ------------------- slit -> | -> the lamp in his own garage
|st| 1  2 [3] 4 [5][6] 7  8 [9]10 11 12 |hatch| RECEPTION  |stairs| arms |
|A | c e l l   h o u s e    desk   |stB|      |            |  C   |      |
+--+---------------== gate ==-------------------+----------+------+------+
| kitchen  |                                               | guard room  |
+----------+                 Y A R D  40 x 23 m            +-------------+
| mess     =    bench     wall      weights                =  PASSAGE    = -> causeway, town
| hall     |                                          van  +-------------+
|          |                                               | van house   |
+---- == --+-----+ -- +--------- -- -----------+--- == ----+-------------+
| WORKSHOP       |stD | LAUNDRY tubs, lines    | loading   | stores      |
+----------------+----+------------------------+-----------+-------------+   w 0
 CELLAR: quiet rooms (4-16, 36-49) | cistern (16-38, 36-49) | ladder foot, stairs (38-43, 36-49)
         powder passage (40-43, 12-36) with a closet at its south end (39-40.5, 13-14.6)
         boiler room (19-46, 1-12), up to the laundry by stairs D | TIDE ROOM (46-60, 1-12), grate at u 51.5 in the south wall
 UPPER:  second row of cells behind a gallery | sick room (43-54, 36-49) | corridor, records, warden (54-65, 27-49)
         WINCH ROOM over the passage (54-65, 12-27), two wheels 6 m apart | bunks (54-65, 1-12) | flat roofs south and west
 ROOF:   north and east roof, two lamps: east post (54.7, 34), south post one floor lower (20, 11.5)
```
- His cell is number 5, ground floor, 2.1 x 2.6 m: bunk, shelf, basin, and the grille to the pipe walk at the back wall, low, beside the bunk. At the far east end of the pipe walk is a slit in the wall. Through it he sees across the water, through the gap, **the lamp in his own garage** (the line passes the gap at y 29.7, measured; 139 m). Blinks it three times, something is ready outside.
- **From the yard** both posts together see 91 %. The 9 % that nobody sees are two corners under the south eaves, 3 to 5 m deep: beside the workshop door and beside the loading door (measured). There one talks and passes things.
- **Ladder** in the pipe walk, u 41.5 (3 s, by E): the only link that is not a stair; guards never use it. House stays as it is, the day moves him from one place to the other.
- Scenery, one look and no function: kitchen, records, stores, warden's desk. **Cut:** chapel, library, visitors, boxing, a shop for prisoners, a school.
## 6. The day
The clock of the city runs (40 s an hour by day, 80 by night), the same one his partners live in.

| Part | Hours | Play, at most | What is allowed | Skip |
|---|---|---|---|---|
| **Line** | 7:00, and 17:00 | 14 s each | he stands on the yellow line before his cell. Crade walks the row and counts aloud. May a search come, then now | cannot be skipped; E as soon as he was counted |
| **Work** | 7:30 to 12 | 180 s | he picks his place by walking there: **laundry**, **workshop** or **boiler room**. One chore there | at any bench, E 1 s: to the next whistle |
| **Yard** | 12 to 17 | 200 s | everywhere but cells, upper floor and passage. Two talks or chores. The van stands at the loading door from 15 to 16:30 (60 s) | as above |
| **Dark** | 17:20 to 7 | 1,070 s | locked in. Until nine light and quiet handwork at the bunk (60 s are enough), then the grille | bunk: to the next part, or to the morning |
- A whistle begins each part; three words stand on the screen for 3 s ("Work. Laundry, workshop, boilers."). No timetable to learn, no food meter, no strength, no washing.
- **A missed line** is the one real danger of the day: he has 20 s, then Crade calls his name, then the siren of section 8. Skipping always brings him to the line.
- **Guards by day:** Crade in the yard, four at doors, two posts, Moss, one at the gate, Gorm. Prisoners seen: twelve at most, twenty are counted. By night seven guards: Penn, Gorm, Moss, two posts, two asleep over the winches.
- **Where he may not be** is a door with a red line. In sight there: "Wrong door." and he is walked back, twice a day. The third time, or with a tool in his hand: section 7, found.
- **While he is Dot, Sal or Augie** the hours go on and Wren does what is normal: line, bench, bunk. Nothing is searched, found or missed **[S4]**.
## 7. People, tools, searches
**Three friends.** They are the neighbours of the small jail; who was met there says so. Trust: 1 he has talked (30 s), 2 he has got what he wants, 3 he was let out. At 2 he shows his way.

| Friend | Wants (`NRJail`) | Inside | By the crew (`EErrand`) | His way | What he brings for good when he is out |
|---|---|---|---|---|---|
| **Lenny Crouse**, ferry hand | his boat | three knots, tied right at the bench (45 s by hand) | **Boat:** take it from the slip at Pier 9, leave it under the fort. One beat officer | Low Water | **The skiff:** once in three nights a hunt can end at `quay_steps` or `boat_slip`: 2 s unseen, E 3 s, $40. He comes out at the other one |
| **The Professor**, papers | his glasses | Pike lifts Tibbet's reading glasses for a favour | **Glasses:** from Hobb's drawer at the station, Dot keeps him talking | Clean Linen | **A pass:** once a night the first person who doubts him in strange clothes, or a road block, believes him |
| **Old Pike**, pockets | a letter from his daughter | he dictates, you write it down (25 s, three lines that count) | **Letter:** she works at the Comet; she reads it and writes four words | The Front Door | **Light Fingers,** the one new skill: E 1.2 s behind a man who does not see him takes his keys. In Moreau's the back door, in the Ropewalk day gate and gun rack **[S5]**. Once in each job |
- **One way, one friend.** The way takes two, and that is the whole idea: one works, the other keeps watch. Who leaves the friend behind gets out, without his gift, name -6, and Lenny says one sentence when they meet again. He can be fetched next time.
- **Three others trade:** Wick, barber (hair, soap), Vail, kitchen (string, bread), Dorn, workshop (tin). One thing each for a day's work in his place. **One of them, by the seed, talks to Gorm.** He shows it: he knows something nobody told him, he stands at the guards' door at noon, he never asks for anything. If he has sold something, the next search is certain and goes to the place where things of that kind usually lie. **And he can be used:** tell him a place (E at the wall, "It is in the mattress"), and for two mornings Gorm looks only there. The best hiding place in the fort is a lie.
- **Guards, each with one habit:** *Captain Ira Crade* counts aloud and is never wrong by a minute; he carries the winch keys at his left side. *Gorm* searches, always in the same order, and walks the cellar at night, 152 s. *Penn* walks the cells at night and hums: heard 11 s before he can see (measured). *Moss* hates damp, so he never looks into wet linen; at the boilers he shovels 8 s with his back turned. *Tibbet* on the east post can be bought: $120 dirty from a partner at the Comet, 18 to 20 h, each time $60 more. He turns his lamp away for 60 s in the night one names. He always keeps his word. *Warden Lucian Ames* appears twice, says little, and thinks the fort is a school.
- **Nobody is beaten, starved or humiliated here,** nobody dies; the quiet room is a bed, a lamp and a cut. No slurs. Guards are tired, exact, vain or kind.

**Things and tools.** He carries two things. Five tools, each made by hand in front of his eyes, no list and no menu: what belongs together snaps together on the blanket.

| Tool | Out of | Where, how long |
|---|---|---|
| **Iron** | a spoon from the mess, ground on the cell step | 10 s, then hidden in the grille itself, never found |
| **Key** | soap pressed on a real key for 2 s, then tin poured into it | print in the yard or laundry, workshop 50 s |
| **Head** | soap, bread, hair from Wick, the blanket | bunk 40 s. Buys time in the last night |
| **Coat** | a guard's coat off the drying line; its button is missing, one of his own goes on | laundry 50 s, bunk 40 s |
| **Raft** | two tub lids, string | laundry 45 s, bunk 45 s |
- **Searches.** 30 % of the mornings from the second on, never two in a row; certain when the talker has sold something. 8 s: he watches Gorm do it, in his order. One thing lies in one place:

| Place | Mattress | Shelf | Behind the basin | In the leg of the bunk | Tub nine in the laundry |
|---|---|---|---|---|---|
| Found when searched | 100 % | 90 | 35 | 25 | 12; only to be reached by who works there |
- **Found:** the thing is gone, a night in the quiet room as a cut of 10 s, one night more (never over 12). What is open, written or learned stays. To make it again takes one chore. Workshop to yard is a pat-down for metal: pass it to the friend in the dark corner beside the door, or go by the laundry.
## 8. Three ways out
Each needs the friend and **three pieces**. Each piece has an inside way and a way through the city; the city saves days, the fort saves money. Nothing has to be bought.

| | **Low Water** (under, quiet, night) | **Clean Linen** (through the gate, by day) | **The Front Door** (by force, night) |
|---|---|---|---|
| With | Lenny | the Professor | Pike and the crew |
| Piece 1 | **Hole:** grille, 4 parts of 12 s in two nights. A file from outside: one night | **Coat** (above). Or a real one: Sal takes a watchman's coat as in **[S3]**, it comes in with the clean linen | **Winch key:** from Crade's belt while Wren drops the weights (20 s). Or a print, twice |
| Piece 2 | **Grate:** Key for the chain. Or the crew saws it from the boat (then one saws and nobody keeps watch: 12 m loud, under Old Agnes only) | **Paper:** the Professor needs his glasses and a night | **Dark:** loosen the big fuse at the boilers, 50 s. Or Augie cuts the cable at Ferry House |
| Piece 3 | **Boat.** Or the raft: 1.2 m/s instead of 1.7, hangs low: lamps lose him twice as fast | **Seat:** his name on the loading list, from Moss for a dry pair of socks. Or Dot drives the van | **Guns:** print and key for the arms locker, two pump guns. Or the crew brings his own, **and his mask** |
| When | low water, 3 hours each night (240 s): from 21:30 in the first night, an hour later each night, after 1:30 again from the front | van at the door, 15 to 16:30 | any night 20 to 5, when the lamp at home blinks |

**How each goes, in play** (times calculated from section 2 where it names them):
1. **Low Water, about 5 minutes.** Head on the pillow. Grille, pipe walk, the slit, ladder, down. Lenny stays at the corner and whistles; Wren goes to the closet, waits for the shovel, 12 m along the boilers, tide room. Grate: 20 s, two men, one holds, one pulls; change over by E. Then the bay: he rows with W, **lies flat with C**, steers between two lamps. 138 m to the quay, 154 to Cannery.
2. **Clean Linen, about 2 minutes, the most nervous ones.** In the coat through the loading door, 8 m to the van, 19 to the gate. Four looks: Gorm at the line, a guard who asks for a match, the man at the inner gate, Crade with the paper. NRDress decides **[S3]**: walk, do not run; do not stop; look at the paper, not at him; the button holds if it was sewn. He needs 13 s and has 60. Then he drives, slowly, 120 m, and behind him the whistle for the line goes at five.
3. **The Front Door, about 4 minutes, loud.** Pike opens cell 5. 79 m to the winch room, if possible unseen. The lights die. Two wheels 6 m apart must turn at the same time, 25 s each gate: Pike one, he the other. The truck comes in under the gate, Dot throws him the Heron. Guards come from the bunks (11 m), the guard room (46 m), the yard: waves of 5, 5, 6 on normal (easy 3, 4, 4, hard 6, 7, 8) **[S5's rules]**. Second gate, 56 m down to the truck, last one in pulls the door. No prisoner is armed but Pike, and Pike holds his gun like a fish; the others stay in their cells and bang on the bars.

**On the last day one thing has changed** (`ETwist`, by the seed; he hears it at the line in the morning, so he can still wait a day). Each has two answers, the second needs nothing:

| | What changes | Answers |
|---|---|---|
| Low Water | the water is an hour late | wait in the cistern / go early, 12 m wading, heard at 6 m |
| | Gorm takes a second man along | put out the one lamp in the passage / stairs D from the laundry, hidden in there since work |
| | the boat was found and lies at the fort's own jetty | the raft / take it from there, 15 m in the light between two sweeps |
| Clean Linen | Crade himself stands at the gate | the Professor writes Crade's own order, 25 s / into the hamper, under wet sheets, Moss's side |
| | the van comes an hour early | the coat without a button, hand in the pocket / let it go, tomorrow is another one |
| | the coats are counted | bring one back and take it again / the overall of the driver, he sleeps in the kitchen |
| The Front Door | Crade wears the keys inside his coat | Pike stumbles into him at the line, Wren says sorry for 5 s / crowbar at the winch door, 12 s, loud |
| | an electrician has found the fuse | pull it again during the night, 20 s / shoot out the two lamps |
| | the causeway gate is locked too | Sal needs 40 s more: one more wave / the linen van inside, Pike knows how it starts |

**What can go wrong and what it becomes:**
- *Seen on the way:* siren, and he runs: 5.7 m/s against 3.6. Doors on his way can be barred behind him (E 2 s, hold 20 s). A guard has him after 1.5 s at arm's length. The boat is still there.
- *Caught before the water, van gone without him, shot down in the passage:* quiet room, one night more, back at the line. Every try leaves something for good: the round of whoever caught him hangs as strokes on his wall, and stands on the map from then on. Lost: hole (welded, two parts to do again) or coat or key, only that one. **The other two ways do not know of it.**
- *The third failure on the same way:* Crade moves him to cell 6, where somebody before him has already loosened half of the grille; the guard who caught him looks away half as long again. It gets easier, never harder.
- *A partner is caught outside:* he sits at the station till morning **[S4]**; the inside way of each piece is still there. *All three:* the same.
- *The friend is caught:* carry on or go back for him, 15 s. Nobody decides that for the player.
## 9. Outside meanwhile, and the night it works
- **Changing over** as in step 4, key and wheel the same. At the line, in a search, in a wrong room and in the last night it says "Not now." The garage has a switch at the lamp: three blinks.
- **Errands,** each about 5 minutes with the drive (estimate), each with something to rob or to risk in it: **Boat, Glasses, Letter, Coat** as above; **Tibbet** ($120 in the Comet; a till or two brings it); **Cable** (Ferry House, Augie, 12 s under the tower clock); **Truck** (any delivery truck, to the arch; after that the crew waits at the quay till morning, however late it gets). One errand is carried at a time. The linen van takes small things in at three the next day.
- **Everything else goes on:** tills, desks, break-ins, buyers, guns. Not the pawnshop and the Ropewalk, they need four **[S4]**.
- **The siren always comes.** Clean Linen: at the line at five, he is then 20 s beyond the gate. The Front Door: when the lights die. Low Water: when he was seen; else when Penn finds no head (his round takes 118 s, so about a minute after the grille); with a head when the boat has made three quarters of the way.
- **What the siren does:** both lamps hunt for him; the rifle on the post shoots at what the light holds, 16 health a hit, and the boat is never sunk by it: at 0 he is pulled out. In the town `Report(2)` at `quay_steps`: two squad cars stand on the quay after about 30 s. He sees their headlamps from the water and rows to Cannery Street. So a siren in the last quarter lets him walk 18 m home, and an early one makes a real hunt out of it. Clean Linen: heat 2 at `ferry_gate`. Front Door: heat 3, in the truck, the crew with him.
- **The hunt** is the one everybody knows. Prison clothes: every face in the street is a witness until he has another coat (garage, coat shop, a clothes line in Bell's Court, E 2 s). Caught: back at the line at seven, but a friend who has landed stays free, and the name is paid at home only.
- **Afterwards:** name +24 the first time, +12 for each way that is new, +4 for one he knows, at most once in five nights. His coat is known for 5 nights **[S3]**, record 4. Bond +10 with who ran an errand **[S2]**. From the next evening the fort has **one more lamp on the water**, and it stays for good. In the hideout: the jacket with his number on a nail, the friend in his corner (three lines, his gift), a headline in the paper by way and friend. Money: 0.
- **What one will tell others:** seeing one's own lamp from prison. Lying flat in a rowing boat while the light goes over. Lying to the barber so that the guard tears up the wrong mattress. Walking past the man who counts him every morning, in a coat with his own button. The mask that flies through the gate. Landing across the road from one's own bed, with a police car in front of it.
## 10. Cinematic sequences
`EScene`, at the end; E 0.6 s skips, also the first time; short form from the second time; never while somebody can shoot at him; setting "never" plays none. They wait for `Calm`.

| Name | When | Long, short |
|---|---|---|
| **TarryRide** | after the paper, or Tolliver: the van under the arch, over the causeway in the first grey, through the bars the town gets small; the fort loads meanwhile | 14 s, 4 s |
| **TarryGate** | both gates, the camera, the number painted on the jacket: 1, and his stays as a number | 10 s, 3 s |
| **HoleOpens** | the grille comes off: dark, pipes, far away one yellow light | 5 s, none |
| **Tarry** | boat off, van through, gate up: the fort from outside, both lamps, small in it he himself, the siren if it is on. Then his hands again at once | 6 s, 2 s |
| **ThreeChairs** | first time home with a friend: a fourth chair is moved to the table, the jacket on the nail | 7 s, 2.5 s |
| **TarryFree** | served: the gate from inside, rain, the causeway on foot; who has the best bond waits at the arch | 7 s, 3 s |

Six, 49 s in all; no stay shows more than 24 s at a stretch. **Not filmed on purpose:** first bell, searches, grate, landing, the keys from Crade's belt: those are his hands. Marks: `Fort`, `FortGate`, `Line`, `Slit`, `Arch`, `Chair`.
## 11. Screen, save, data
- **Screen:** nothing but a small row of four marks (Line, Work, Yard, Dark) with the one he is in; the two things he carries; the word at the key. Plan on E at his wall: three drawings in pencil, each with three empty places that fill up. Strokes for nights. In the bay: nothing at all.
- **Texts** beside their tables, no voices. Crade: "Nineteen. Nineteen? Twenty. Stand up straight, Twenty." Gorm: "I am not looking for anything. I am only looking." Penn hums. Moss: "Everything in this place is wet except the soup." Tibbet: "I see everything. I mention very little." Lenny: "Water always goes home. You just have to be lying in it." The Professor: "It is not false. It is early." Pike: "He salutes with the right. So the left is mine." Dot at the arch: "You forgot something." Ames: "We are all here to learn."
- **Save, version 7.** First line `nickelrain 7`, version 6 kept once as `NickelRain.save.v6`. Lines, all may be missing: `tarry=now,nights,day,part,cell,seed,tries x3,out`, `pieces=bits x3` (9 pieces, 9 from outside), `things=carried x2,places x5`, `friends=trust x3,gifts`, `talker=who,told,mornings`, `knows=bits` (rounds), `twist=x3`. Written at each whistle, at each piece, at changing over, before TarryRide, on landing. Opened in the last night: the evening before it. Versions 0 to 6 open: nobody is inside. Numbers out of range are clamped; a damaged line: he is inside with empty hands, and the bunk works.
```cpp
// NRPrison.h: the book. Needs NRJail.h and NRPartner.h (both on main). No place, no clock of its own
enum class EWayOut : uint8_t { LowWater, CleanLinen, FrontDoor, Count };   enum class EPiece : uint8_t { Hole, Grate, Boat, Coat, Paper, Seat, WinchKey, Dark, Guns, Count };
enum class EMade : uint8_t { None, Iron, Key, Head, Coat, Raft, Print, Soap, Tin, Hair, Bread, String, Button, Count };   enum class EStash : uint8_t { Mattress, Shelf, Basin, Leg, Tub, Count };
enum class EFriend : uint8_t { Lenny, Professor, Pike, Count };   enum class ETwist : uint8_t { LateWater, TwoGuards, BoatFound, CradeAtGate, EarlyVan, CoatsCounted, KeysInside, FuseFound, GateLocked, Count };
struct PrisonTune { int Nights = 10, MostNights = 12, NameFirst = 24, NameNew = 12, NameAgain = 4, NameEvery = 5, NameLeft = -6, Bribe = 120, BribeMore = 60, CoatNights = 5; float Search = .30f; float Finds[5]; };
struct PrisonBook { bool bIn; int Nights, Day; uint32_t Seed; /* pieces, things, trust, talker, tries, knows */
	bool Offered(int Arrests, int Rank) const; void Enter(bool bOnPurpose, uint32_t Seed, int Day); bool Have(EPiece) const; bool Ready(EWayOut) const; ETwist Twist(EWayOut) const;
	bool Make(EMade, EStash); SearchResult Morning(); void Tell(int Who, EStash); void Errand(EErrand); void Failed(EWayOut, int Who); PrisonFreed Leave(EWayOut, bool bFriend, int Night); PrisonFreed Serve(); std::string Pack() const; bool Line(const std::string&, const std::string&); void Tidy(); };
// NRTarryDay.h: one part of one day in the House. Needs NRHouse.h, NRFort.h, NRCell.h
class TarryDay { public: TarryDay(const House&, PrisonBook&, uint32_t Seed); void Step(float Dt, const DayIn&); EDayDo Before() const; EPart Part() const; bool Siren() const, Found() const, Gone() const; TarryShow Show() const; std::vector<DayCue> Cues; };
// NRBay.h: the water. Needs NRGadgets.h only
class Bay { public: Bay(const BayPlan&, uint32_t Seed, EBoat, float SirenAt); void Step(float Dt, float Ahead, float Turn, bool bFlat); void Siren(); bool Landed() const; int Where() const; BayShow Show() const; /* boat, two lamps, lit, health */ };
```
- New names, only at the ends: `EScene`, `EMark` above; `EErrand` Boat, Glasses, Letter, Uniform, Tibbet, Cable, Truck; `ESite` Tarry; `EGift` Skiff, Pass, Fingers; `ENear` Lamp, Sheet; `EOwn` Signed, TarryOut. `NR_TARRY_CUES` Whistle, Counted, Missing, SearchStarts, SearchFinds, WrongDoor, Hums, Shovels, Siren, LampOnYou, LampOff, GrilleOff, GrateUp, WheelTurns, GateUp, LampAtHome. `M.Game.Tarry` floats: On, Part, Left, Cell, People x12 (X, Y, Z, Yaw, Does), Lamp x2, Things x2, Pieces, Lit, Boat x3.
- **Cost:** the fort loads once, under 400 ms, behind TarryRide or while the program opens. A step with ten guards under 0.10 ms; their rounds are made once while loading, so no way is searched during play. The town stands still meanwhile.
## 12. Who builds what
**Now.** New files only. NRHouse.h is finished with tests on step 5's copy and needs nothing else: the lead hands it to FORT and DAY as it is, unchanged. BOOK and BAY need only what is on main.

| Who | Files (his alone) | Builds |
|---|---|---|
| **FORT** | `Core/NRFort.h`, `Tests/fort_tests.cpp`, `Art/plan_fort.py` | sections 4, 5 as tables: rooms, doors (64 with seams at most), stairs, rounds, places of work, covers, hiding places, posts, landing places. Begins with `fort.h` |
| **BOOK** | `Core/NRPrison.h`, `Tests/prison_tests.cpp` | sections 3, 7, 8 and 9 as a book: pieces, friends, talker, searches, twists, tries, name, texts, save lines |
| **DAY** | `Core/NRTarryDay.h`, `Tests/tarry_tests.cpp`, `Tests/tarry_bot.h`, `Tests/tarry_sim.cpp` | section 6, the walk below, Low Water up to the boat, Clean Linen up to the arch (with a `DressLook` of his own until **[S3]**); night work through `CellRoom` with a second `WardPlan`. Until FORT and BOOK are ready he uses `fort.h` and a stub of ten lines |
| **BAY** | `Core/NRBay.h`, `Tests/bay_tests.cpp`, `Tests/bay_sim.cpp` | the crossing: boat, raft, two or three lamps, rifle, two landings |

**After the joins of steps 2 to 5,** first the lead: the two houses not drawn, their boxes kept, four places, the arch; then `job_sim`, `heist_sim`, `hunt_sim`, `night_sim`, `drive_sim` equal line by line.

| Who | Files | Wires |
|---|---|---|
| **HOME** | `Game/` NRGame*, new `NRGameTarry.h`, NRSaveFile; `Core/` NRSave, NRScenes, NRJail (the sheet), NRPartner | paper, card, day and bay as worlds of their own as `Run::Cell`, landing, save 7, lamp, chair, jacket |
| **HEIST** | `Core/` NRSite (row Tarry), NRJob*, NRHeist | The Front Door as a job: wheels instead of a safe, no bags, guards by `CopDefs` in other coats, no gas and no marksman |
| **STREET** | `Core/` NRDrive*, NRHunt, NRSmallJobs, NRDress, NRSpy | errands, `Report` while nobody is in the town yet, prison clothes, skiff, pass, Light Fingers |
| **BOTS** | `Tests/` career_sim, run.sh, all tables above | section 13 |
| **Lead** | NRDistrictMap, `Art/district.py`, `Web/bridge_job.cpp`, `Docs/` | |

**The Game designer,** in this order (1 and 2 can begin today):
1. **A gray fort to walk.** Floors, walls, stairs, doors from `fort.h` as plain boxes, in the test map. Questions: is the pipe walk, 1.1 m, good to go through with open eyes? Is the yard, 40 x 23, large enough to feel free in and small enough not to bore? Can one find the laundry on the second day without thinking?
2. **The gap and the water.** Two houses away, rail, steps, water, the fort as a black shape with two turning lamps, from the garage door, in rain. This one picture decides the step. Under 33 ms, or the lamps become cones without shadows.
3. **The bay from the boat:** height of the eye 0.9 m, lying 0.3; the light as it comes over the water; fort behind, town ahead. Then `Tarry` is only this, seen from above.
4. **Cell house:** two rows, gallery, bars, levers, desk, yellow line; cell 5 with grille, bunk leg, basin; the slit with the lamp at home.
5. **Hands:** grind the spoon, press the soap, pour the tin, sew the button, pull the grille, row, lie flat, turn a wheel, drop weights.
6. **People:** six guards with their one habit each, six prisoners, blue shirt and grey trousers; no face from any series or film. Twelve at once, no more.
7. **Laundry and boilers:** lines with wet sheets one walks through, steam, tubs 1 to 9, fire on Moss's back. Workshop with melting pot. Tide room with the grate and black water. Then **causeway, arch, both gates, winches, the grey van.** Yard with handball wall and weights. Reception; the rest as plain rooms.
8. Sequences by section 10, each looked at twice. Commands: `nr.Tarry 1`, `nr.Part 0..3`, `nr.Piece 0..8`, `nr.Twist 0..8`, `nr.Siren 1`, `nr.Bay 0..1`, `nr.Lamp 0..2`.
Sounds from what we have: whistle, keys, steps, rain, metal, steam, bell, train far away. A siren and the oars are new: ask before buying.
## 13. Proof
1. **fort_tests:** every room from his cell; every round walked; each way out walkable with any one other door shut; no cover in a wall; the 9 % out of sight stay between 6 and 12; every landing place `Linked` in the real World; two people get past each other in each passage but the pipe walk.
2. **prison_tests:** 10,000 random stays with random files, searches and failures: **free after at most 12 nights, from every state,** by lying down; each way ready within 4 days by whoever does one chore in each part; each of the 9 twists answered without anything from outside; no piece ever lost but the one named; the talker can be found out in every seed; nothing negative; every cut save line opens.
3. **tarry_sim, bay_sim,** four players as in step 4, 400 stays each way, normal: **out at the first try: careful 75 to 95 %, usual 55 to 80, first time 35 to 65, hasty under 35; within three tries 95 % of all but the hasty.** No way more than 15 points better than another; with crew help at most 15 points better than without. Each fact learned makes the next try better.
4. **Time:** only skipping under 50 s a day; an ordinary day under 5 minutes, the longest without an errand under 9; no 20 s with nothing in reach to do; whistle to play under 1 s.
5. **The Front Door** in `job_sim` as a place of its own: easy 70 to 90 %, normal 55 to 75, hard 35 to 60, with and without the crew's guns. **This is the first time that fight is measured.**
6. **Hunts** from each landing: normal 60 to 85 % home; from `cannery_steps` at least 45 s of hunt in the middle.
7. **Old jobs number for number:** after the lead's step and after each join, files compared; a career without an arrest is the same as in step 5. **career_sim:** all three friends out, against never signing: rank 10 at most 3 jobs apart, money at most 15 %, name from the fort at most 20 % of 250.
8. **Gifts:** skiff, pass and keys used whenever they can be: won jobs at most 8 points more, hunts at most 10.
9. **By keys,** 20 seeds a way: paper, day, errand, twist, last night, landing, home; each sequence skipped; program ended at every part and opened again.
10. **Three testers** ask besides: did you know on the first morning what to do? When were you bored, to the minute? Whom did you get out first, and why him? Did you look over at the fort afterwards?
## 14. Decided, unsure, for the owner
**Decided without asking.** The prison is always a choice. Three friends, three ways, one each. Four parts of a day and no meters. The siren always comes. No money in it. Bought guards keep their word; betrayal comes from a prisoner, costs a thing and never the plan. The two houses opposite the hideout go. A causeway and water: the owner's own list has the bridge, and a boat is the better escape. Sick room, warden and kitchen get no play of their own. A breakout for somebody else ("going back in free") is left for later; the site row of The Front Door is the place for it.
**Cut because it only sounded good:** a riot, a tunnel of many days, food and strength, gangs, a fight for respect, swimming (the boat does all of it better), night watches one has to sit through, a fourth way over the roof by rope, a map to draw oneself.

**Unsure, most dangerous first.**
- **Whether the day is fun the third time.** The 3 to 4 minutes are made of guessed chores. If testers skip more than half of the yard after the second day, Work and Yard become one part.
- **The Front Door is not proven at all,** and it hangs on the whole wiring of step 5. If it comes late, step 6 is finished with two ways, and it follows in step 7. Then the gate's third way is not promised on any screen.
- **Clean Linen hangs on four looks.** Too easy it is a walk, too hard it is a lottery. First lever: how long each of them looks.
- Low Water below the yard is hard for beginners (27 % unseen, 47 with Lenny). First lever: Moss's glance, 2.5 s. The simulated players do not listen like people.
- The bay: whether lying still is exciting or only waiting. If dull: 20 m nearer, never more lamps. Water in Unreal at 33 ms, with rain and two moving lamps: nothing of it is measured.
- Whether `Report` before he is in the town works with the hunt as it is (two worlds, one moves): STREET looks at that first. Whether three gifts stay small: each must help once, not always.

**For the owner:**
1. Is it right that nobody is ever sent to Fort Tarry against his will, that he always signs himself? Planned is yes.
2. May he also go in on purpose, to get somebody out? It is the strongest reason to go, and it is near to how the series begins (without brothers, tattoo or death row, with our own people). If that is too near, the card at the table goes and only the paper stays. Planned is yes.
