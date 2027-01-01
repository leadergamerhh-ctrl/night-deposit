# Phase 4, step 4: jail, small
Written 2027-01-01 as the contract of three builders who can start now, four who wire it in later, and the Game designer (GD). The plan is row 4 of `Docs/PHASE4.md`, the owner's wishes are `Docs/JOB_SPEC.md` 16 ("Jail", "Changing over", "Cinematic sequences"). **Nothing in here is built except the picture of the cells.** What comes from step 2 is marked **[S2]**, from step 3 **[S3]**; neither is joined. "Measured" was measured (section 2 says how); every other number is a first value that BOTS may change in its table only. **In one paragraph.** An arrest goes on behind bars. He wakes in cell 2 of the police station on Railway Avenue, under the elevated railway, in first person. He can lie down and be free in the morning, pay, or find the iron that somebody hid behind a brick and work on the window bars while the trains go over. All the while he can change over to Dot, Sal or Augie in the same city: fetch a file, steal the bail, keep the sergeant busy, or pull the bars out with a chain. Lying down is always there and costs nothing, so no save can get stuck. Nobody earns by being arrested.
## 1. What exists and what is missing
Files without `NR` and `.h`. "Main" is commit `2acdea1`, "S2" is the working copy `p4s2/repo` (read at 19:00 UTC, not joined).
- **Arrest in the street:** main DriveLaw:133 `Take` sets `EGetaway::Arrested`, S2 empties the pocket there too (`Lose(1)`). GameRun:150 `Held` waits 2.4 s, puts him into the garage, DriveLaw:131 `Release`. The screen says "They had nothing on you" (ScreenHud:44). *Missing:* everything after the handcuffs.
- **Arrest in a job:** JobPeople:111 `Job::Lose(ELoss)`, Job:97 `GetawayLost`. Who counts as arrested stands in S2 Climb:170 (`bArrested`: no hostage, civilian hurt, second arrest, caught on the way, held out, all traded, no watchman). All four shot down is *not* an arrest: they get home, as today. Then S2 GameFlow:238 shows the page and it is seven in the morning. The trade for a hostage inside a job (JobTune:39) stays as it is: **the cell begins only when the job is over.**
- **What is lost,** S2: pocket (`EmptyPocket` Climb:144), one long gun from rank 3 on (`TakeGun` Climb:189), back for a quarter of its price at the gun seller. S3: the dress (`Dress::Arrest`, NRDress:68). Nothing more is taken in this step.
- **The cells:** only a picture, `Art/cells.py`, at (400, 300), shown by `nr.Cell 1`; sizes in `Docs/PC_RUN_4.md`:1205. No box, door, sergeant or rule. **No police station stands in the town:** neither DistrictMap nor `Art/district.py` has one, only two call boxes.
- **Films:** Scenes has `ScenePlans`, `FilmQueue`, `FilmPlayer` (skip 0.6 s, short form from the second time), seven scenes and seven marks; the same file in main and S2. None for the jail. **Changing person:** nothing; `Job::Me` is one body. **Two worlds side by side** exist for the visit by day (`Run::Visit`, `Back`: the street waits in `KeptD`); the cell uses the same idea. **Save:** S2 writes version 3, S3 will write 4.
## 2. What was measured before the numbers were set
Programs in `scratchpad/p4s4`, thrown away afterwards.
- **The place** (`map2`, the real `World`): the house at (42.5, -44.32) has a straight north wall at y -37.78 over an alley 5.54 m wide, free for car and man. He can stand at (33.9, -37.3) before the middle window. On foot from there: garage 136 m, Moreau's 53, call box 2 26, scrapyard 28, hardware shop 105. Only a quarter of the walkable points along Railway Avenue see that window.
- **The arrests** (S2's own `career_sim`, real jobs, 25 jobs a career; normal 14 careers, hard 10): 15 and 16 % of the jobs end in an arrest, so one in six or seven; 43 and 22 % of the lost jobs. At that moment he has $75 and $85 clean (middle). **Bail of section 4 can be paid** at once from clean money in 43 and 54 % of the arrests, with the lawyer's rate for dirty money in 60 and 78 %, and after two small robberies by a partner ($145) in every case seen. Best bond 30 or more: 62 and 49 %. A second arrest while the first is still on record: one in five; a third: never seen.
- **The escape** (`esc`, 4,000 nights a line, sergeant, trains, rain and noise as in section 5; the players are guesses):

| Rain in 3 nights of 4 | out unseen | out, but heard | found at it | seconds until out (fast tenth, middle, slow tenth) |
|---|---|---|---|---|
| careful | 99 % | 1 | 0 | 172, 230, 317 |
| usual (reacts after 1.2 s, goes on too long 15 %, forgets the dust 20 %) | 81 | 3 | 15 | 176, 227, 307 |
| the first time, slow | 73 | 4 | 23 | 241, 284, 344 |
| hasty (never listens, always loud) | 29 | 9 | 62 | 153, 177, 199 |

- Dry night: usual 71 %, first time 57 %, hasty 0 %, about 60 s longer. With the file: usual 89 %, 169 s. With Dot at the desk for 90 s: usual 87 %, 204 s. New bars after an escape: usual 73 %, 272 s. The longest took 716 s (a night has 720). At most 1 in 100 needed more than the 480 s of the shortest night; the cuts stay for the next one.
- **On purpose** (by hand, worst case: empty pocket, no gun, nothing to lose). A loud job on normal: about $31 and 0.85 name a minute. Serving: 0 and 0. Bail: a loss. Breaking out: no money, 1.1 name a minute the first time, 0.3 after that.
## 3. The place
**In the town:** the tenement at (42.5, -44.32), yaw 90, becomes the police station. Only its outside changes: front door on Railway Avenue, he stands at (45.2, -44.3); two globe lamps; in the north wall four barred windows at pavement height, middles at x 31.2, 33.9, 36.6 (cells 1 to 3) and 39.7 (sergeant), 1.0 m wide, from 0.42 to 1.00 m above the alley. The door never opens for him from outside. Nothing in the alley is moved.
**Inside:** the model stays where it is. Cell frame plus (29.7, -43.53) is the town: so the middle window is one and the same window seen from two sides. Nobody ever sees both, and the climb through it (3.5 s, dark for 0.3 s) hides the change. Main measures, all in `Art/cells.py`: corridor 8.4 x 2.08 m, 3.1 high; three cells 2.4 x 3.1 m; bars at y 2.2, door 0.90; bunk on the left wall, 0.69 wide, top at 0.55; basin and bucket right; window 2.20 to 2.78 m high; loose brick in cell 2, 0.68 m above the floor; sergeant's corner 4.4 x 5.3 m with desk, bail book, keys; the floor lies 1.78 m below the street.
**Why the window can be reached with nothing:** standing on the head of his bunk (3.5, 5.0) his eye is at 2.2 m and the left end of the window begins 1 cm beside the bunk. Eight bars stand 12.6 cm apart, a flat iron crosses them half way up. Three bars cut at the sill and the flat iron cut once: that corner breaks out as one piece and leaves 42 x 58 cm. He goes through sideways. When he hears steps he only drops down and lies on his bunk.
**Who is there:** he in cell 2. *Sergeant Hobb* at the desk, heavy, tired, never cruel. In cell 1 a neighbour (section 6). Partners caught outside sit together in cell 3. He wears his own coat without belt and laces. Steel door and captain's door stay shut (step 6 may use them).
## 4. From the handcuffs to the street
**When:** he comes into the cell the same evening at the hour it is, if that is between 21 and 24; otherwise at 21:00 of that day, after hours on the bench that nobody has to watch. A cell night ends at six: 9 hours, 720 s of play, never under 480. The clock of the city runs while he is inside.

| Time of play | What happens (first time; in brackets from the second time on) |
|---|---|
| 0:00 | Handcuffs, 2.4 s as today. In a job the page after it comes first, as in **[S2]** |
| 0:03 | Sequence **Arrest**, 7 s (3.5): into the squad car |
| 0:10 | Sequence **Booked**, 7 s (2.5): the lamp, the camera, the bail book. What they took stands on the line: "1 revolver. $55. 1 coat, brown." |
| 0:17 | Sequence **First night**, 9 s (left out): bars of shadow, shoes at the window |
| 0:26 (0:06) | He stands in cell 2 and has his hands. One line: "One night. Or less." Nothing else on the screen |
| about 0:50 | Hobb's first round. He stops: "Bail is sixty. Breakfast is at six." |
| from then on | Any way out below, in any order. A partner whistles at the window once: the key for changing over is shown |
| 1:15 (0:12) | Free by lying down at once |
| about 2:30 | Free by bail that a partner brings |
| 4 to 6 min | In the alley by his own hands (section 2; the other times here are estimates) |

**Four ways out** (`EOut`). Everything is done at the thing itself, no list and no menu:

| Way | Where, how | Needs | Costs | Brings |
|---|---|---|---|---|
| **Serve** | bunk, hold E 1.5 s; one cut, then the sequence Walks free | nothing, always there | 1, 2, 3 nights (below) | record empty, coat and car forgotten by the police |
| **Bail** | bars, E while Hobb is near, or call him with E; also a partner at the front door | $60, +50 for each arrest on record (three at most), +30 if they hold his gun. Clean; lawyer Tolliver also takes dirty money, $3 for 2 | money | free at once, this very night; gun and dress come back |
| **The window** | section 5 | nothing | gun and dress stay, record +1, his coat is known in every street for 3 nights **[S3]** | name +8 once, later +2, at most once in five nights |
| **The crew comes** | section 7, the chain | bond 30 with that partner **[S2]**, a car | as the window, and heat 2 at once | as the window; his own car stands there |

- **Nights:** 1 with an empty record, 2 with one arrest on it, 3 with more. Found at the bars: one night more, never over 3 left. **Record** (`Record`, 0 to 4): +1 for an arrest that ended in bail or an escape, -1 for every four jobs played, 0 after serving. Every night that passes is a real one for everything else: streets cool, facts on the board run out, buyers go. That is the price of serving, and sleeping at home costs exactly the same, so nobody does it for that.
- **Who does nothing** is free too: at six comes breakfast, a cut to 21:00, one night less. When the last night is over he is let out at seven, wherever the player is.
- **Option** "After an arrest: the cell / straight to the morning" (default the cell). The second serves at once, without a sequence.
- **Kept from the owner's list:** safe, hideout, ranks, parts and tricks are never touched. **Moved to step 6:** "one new skill" from inside. In this small jail it would be a present for being arrested.
## 5. The window (`Core/NRCell.h`)
**Chain of small steps, each seen in the room:** the broken plaster; one brick stands out (E 3 s); behind it a flat iron, left by the Tommy who scratched his name into the wall; the bright scratch somebody began on the first bar; four cuts; the corner; the street. From the second stay on the iron lies in one of three places by the seed: brick, under a slat of the bunk, in the handle of the bucket.

| What | Number |
|---|---|
| A cut | 18 s of work, four cuts; E held on the bunk. With C held half as fast and much quieter. Work stays when he lets go, also until the next night. File 9 s. After each escape new bars: x 1.5, not more |
| Break the corner, climb | 5 s loud, then 3.5 s |
| Drop down; wipe the dust | 0.8 s; 1.5 s on the bunk, by itself when he lies still |
| Hobb's round | every 35 to 60 s, from 1 to 4 at night every 55 to 85. 1.25 m/s (CELL, measured), 7.4 m from desk to cell 2, stops 2.5 s at every cell with somebody in it, both ways |
| Warning | keys jingle when he stands up, then steps: 5.5 s until he can see into cell 2. After noise he first listens 3 s, then comes at 2.4 m/s: again 5.5 s. Never less than 5 |
| Heard, metres | scraping 9, slow 4, corner 16. Times .55 in rain, .3 under a train; times .6 while he dozes (1 to 4), .5 on the telephone, .4 while Dot talks to him. From window to desk it is 8.1 m |
| Trains | every 55 to 90 s, 9 s long, as in the job. Telephone: once a night, 25 s |

- **So he listens:** in rain he can scrape at the desk's back; on a dry night slowly, or under the trains; the corner goes when a train comes or after one o'clock. A thin ring at the bar shows the work, a small ear beside it how loud he is against what Hobb can hear now. No other meter.
- **Heard for 2 s:** "Quiet in there!" and the next round comes within 20 s. Again: he comes now. Loud while the corner breaks: he runs, but the corner is open: out, with heat 2.
- **Looking in:** he sees somebody who stands at the window: found. Dust on the sill: the first time "Sweep that up, you live here", the second time found. Lying, standing, washing: nothing.
- **Found:** the iron is gone, he moves to cell 3, one night more. There is no loose brick. A partner can pass a file through that window, once. Found a second time: Hobb takes whatever comes to the window; bunk, bail and chain stay.
- **The blanket** (E 3 s at the bunk, when the fourth cut is done): a man made of a blanket. The empty bed is found at six. Without it at the next round: `Report(2)` at the window, he has 35 to 85 s, and it is 136 m home (24 s running, 41 walking). Seen by a beat officer while he climbs out: heat 1. Then it is the hunt as everybody knows it; the garage ends it.
## 6. Inside besides
**The neighbour,** cell 1, a voice through the wall and a shape on a bunk. E at the wall: three lines, then one tip a stay, for $40 dirty from the safe "on your word", the same price as at the table, so nobody comes for it. It hangs as a pin for the first night in which he is free **[S3]** `Spy::Learn`.

| No. | Who | Says | Tip | Wants (for step 6) |
|---|---|---|---|---|
| 0 | **Old Pike,** pockets, 70 years | "Hobb jingles before he walks. Thirty years, and he never noticed." | where the furs hang | a daughter who does not write |
| 1 | **Lenny Crouse,** ferry hand | "Rain is a friend. So is the eleven-forty." | the cash, when it comes | his boat back |
| 2 | **The Professor,** papers | "Nobody reads a list as carefully as the man who wrote it." | the road blocks | his glasses, and a name cleared |

In that order, then again from the first. Whoever he has met is kept (`Met`, bits): they sit in the big prison later and know him. **Hobb,** ten lines as text by what he sees: first round, quiet, twice quiet, dust, found, bail paid, bail short ("That is not sixty"), a dog report, good night, good morning.
## 7. Outside (`Core/NRPartner.h`)
**Changing over:** the key for orders (Z, middle mouse, left shoulder; without a mask it does nothing today, GameFlow:226; in the free walk it now always means this). Held: four faces in a wheel, the one he is, who is caught crossed out. 0.35 s dark, then name, place, hour. It works at any time but these: Hobb looks in, he climbs, police are after the partner, a robbery or a page is open. "Not while they look for her." **Only one world moves:** while the player is outside, Wren lies on his bunk and nothing can be found; while he is inside, the partner stands where he was left, and is not taken. The clock runs in either.
**All three handle alike** with Wren's moves, his guns that are not with the police, one safe, one pocket, one night of small robberies for all together. Each begins at his place in the garage and is better at one thing:

| | Good at | Number | So he is the one for |
|---|---|---|---|
| **Dot** | being believed | whoever watches a small place looks away half as long again; she alone can keep Hobb busy | tills, the desk of the station |
| **Sal** | carrying | each piece of goods 2.5 s instead of 4, a load does not slow him; hooks the chain in 1.5 s instead of 3 | break-ins, the chain |
| **Augie** | locks and engines | back doors in 3 s instead of 6 as with picks (with picks 2), a parked car in half the time | getting a car and goods quickly |

**What can be done in the five minutes:** everything the city has **[S3]**, except the pawnshop ("We need four. We are three.") and spying facts for later nights (they belong to Wren's eyes). And four things for him (`EErrand`):

| Errand | How | Time, estimated | Result |
|---|---|---|---|
| **The file** | E at the workbench at home, free; to the window; E | 1 min by car, 1.5 on foot | cuts take half as long; also works in cell 3 |
| **The bail** | rob small places, or nothing if the safe has it; E at the front door | 1 to 5 min | free this night. Who pays there walks out with him |
| **The lost dog** (Dot) | E at the front door, once a night, 21 to 5: "He is brown. Mostly." | 1 min | from the moment the player is inside again 45 s without a round (90 before CELL measured: then everybody got out), and Hobb hears less |
| **The chain** (bond 30) | E at the lift at home takes it; stop any car within 6 m of his window; E hooks it on; drive away | 2 to 3 min | bars out, heat 2, he climbs out to the running car and takes the wheel, the partner slides over |

- **The chain in numbers:** 8 m long. Tight and pulled for 1.2 s with the throttle down: the whole grille comes out. Slower than that it only creaks. He works with it at any window, also cell 3, and needs no iron. From bond 70 that partner whistles at two o'clock and asks: "Say when." Then it goes without a drive: E at the window, the sequence, and he is at the wheel.
- **Caught outside:** that partner sits in cell 3, the pocket is empty, and he is out on the morning when Wren is out, however Wren gets out. All three caught: only the inside is left, and the bunk. Nobody's bond falls.
- **A partner left behind in a job** is free the next morning, as today. Leaving him in jail or doing a job with two is for step 6.
- **The sentence ends while the player is outside:** when nobody is after the partner, Walks free plays and he is Wren again. The partner goes home by himself.
## 8. Cinematic sequences (`Core/NRScenes.h`, added at the end)
Skip as everywhere: 0.6 s E; skipping one of the three at the beginning skips them all (`Jail::Skipped`). Setting "never": none plays. They wait for `Calm`, which for all five means: nobody shoots, he is not hit, heat 0 (not for BarsOff). New marks: `Station` (45.2, -44.3, looks east), `Desk` (cell frame 10.7, 2.7, looks to the corridor), `Cell` (4.2, 3.9, looks to the window), `Window` (town 33.9, -37.78, looks north). `MarkReach` .35, .6, .3, .3. Eye as right, ahead, up; then what it looks at.

| `EScene` | Shots (the first also in the short form) | Words |
|---|---|---|
| **Arrest** | 3.5 s Me (.7, 1.8, 1.5) to (.5, 1.5, 1.5), at Me 1.5, fov 38. 3.5 s Squad (3, 4.5, 1.2) to (2.4, 5.5, 1.3), at Squad 1.0; left out if no squad car is within 30 m | none |
| **Booked** | 2.5 s Desk (.5, 1.7, 1.5) to (.4, 1.5, 1.5), at Desk 1.2, fov 36, one flash. 4.5 s Desk (-.7, -.5, 1.9) to (-.4, -.5, 1.75), at the book, Desk (0, -.3, 1.15) | "Name?" "You have it there already." |
| **FirstNight** | 5 s Cell (.6, -2.9, 1.5) to (.2, -2.6, 1.5), at Cell .7, through the bars. 4 s Cell (-.3, -.7, .6) to (-.3, -.5, .6), at Cell (0, 1.4, 2.5): shoes pass in the rain. Once in the whole game | "Somewhere up there it is still raining." |
| **BarsOff** | 3 s Window (3, 3.5, 1.1) to (2.6, 3.9, 1.2), at Window .7, fov 46 | none |
| **WalksFree** | 4 s Station (-3, 6, 1.5) to (-2.4, 5, 1.5), at Station 1.4. 3 s Me (-.8, -2.4, 1.6) to (-.5, -2, 1.6), at the street; whoever has the best bond stands at the car | by bond: under 0 "Sal: You are late." Else "Dot: Coffee first." |

Full 7, 7, 9, 3, 7 s; short 3.5, 2.5, -, 3, 4. `FitShot` gets walls of the cells from `CellRoom`. **Not filmed on purpose:** brick, cuts, climb. The best moment stays in his hands.
## 9. Data
```
// NRCell.h: needs only NRGadgets.h (Pt). One room, one guard, no search for ways. A ward is a table, so the big prison is another table
enum class ETool { None, Iron, File };   enum class ECellDo { None, Bunk, Hobb, Brick, Slat, Bucket, Bar, Corner, Climb, Wall, Blanket };
struct WardPlan { const CellBox* Boxes; int BoxCount; const Pt* Round; int RoundCount; Pt Desk; CellDef Cells[3]; float CutTime; int Cuts; /* and the table of section 5 */ };
struct CellSave { int Cell = 1, Cuts = 0, Tries = 0, Place = 0; float Work = 0; ETool Tool = ETool::None; bool bOpen = false; };
struct CellIn { float X, Y, Yaw; bool bUse, bNew, bLow, bRain; float Hour; bool bAway; };          // bAway: the player is outside
class CellRoom { CellRoom(const WardPlan&, uint32_t Seed, const CellSave&); void Step(float Dt, const CellIn&);  ECellDo Before() const;
  void Give(ETool); void Dog(float Seconds); void Chain(); bool Out() const, Heard() const, Found() const; CellShow Show() const; std::vector<CellCue> Cues; CellSave Keep() const; };
// NRJail.h: plain numbers, no world, no Career: it takes and gives dollars
enum class EJail { Free, Inside };   enum class EOut { None, Served, Bail, Window, Chain };
struct ArrestFacts { int Day; float Hour; uint32_t Seed; bool bJob; int Gun, Dress, Pocket; };
struct JailBook { EJail Now; int Left, Record, Arrests, Escapes, EscapeNight; uint32_t Met, Held; bool bTip, bDog, bFile; CellSave Cell; int Jobs;
  Stay Arrest(const ArrestFacts&); int Bail(bool bGun) const; bool Pay(int& Clean, int& Dirty, bool bGun); bool Dawn(); void Found(); Freed Leave(EOut, int Night); void JobPlayed(); void Tidy(); };
// NRPartner.h
enum class EWho { Wren, Dot, Sal, Augie };   enum class EErrand { None, File, Bail, Dog, Chain };
struct PartnerSkill { float Looks, Piece, Load, Hook, Door, Start; };   constexpr PartnerSkill PartnerSkills[4];   // Wren: all 1
struct Crew4 { EWho Now; Pt At[4]; float Yaw[4]; uint32_t Held; EErrand Has; ENoChange May(const ChangeIn&) const; bool Change(EWho, const ChangeIn&); };
class ChainPull { bool Hook(Pt Car, float Speed, float Hold, float Dt); bool Step(Pt Car, float Speed, float Throttle, float Dt); };   // true: the grille is out
```
- `Freed` says: nights passed, name, whether record, coat and car are cleared, gun and dress back, where he stands, heat. HOME does it. Every text stands beside its table. All random numbers from `Seed` of the arrest: opening the save again changes nothing.
- **Save, version 5,** first line `nickelrain 5`; the version 4 file is kept once as `NickelRain.save.v4`. Lines, all may be missing: `jail=now,left,record,arrests,escapes,escapenight,met,held,jobs`, `cell=cell,cuts,work x100,tool,tries,place,open`, `stay=seed,day,flags` (tip, dog, file, gun held, dress held), `crew=who,x,y,yaw` for each partner. Version 0 to 4 opens: no line means free, record 0. **Written** in the same write as the arrest, before the first sequence, so ending the program saves nobody; then at each new night, when a cut is done, at every change over and on getting out. Opened inside: 21:00 of that night, cell 2 or 3, cuts kept, the partner at home.
- **No dead save:** `Tidy` makes `Left` 1 to 3 while inside, a wrong cell 2, a wrong tool none, `Held` only while inside. Whatever the file says, the bunk works. Damaged `cell` or `stay`: inside with empty hands.
- **New names, only at the ends:** `EScene` and `EMark` of section 8. `ENear` Bunk, Hobb, CellWall, CellWindow, StationDoor, File, Chain. `EOwn` Jailed (Value nights, Who record), Freed (Who `EOut`), Changed (Who `EWho`), PartnerTaken, ErrandDone. `EMapMark` Station. `EStart`, `EScreen`, `EDesk` do not grow. `NR_CELL_CUES` Jingle, Step, LooksIn, LooksAway, Listens, Quiet, Sweep, Found, PhoneRings, PhoneDown, TrainComes, TrainGone, BrickOut, ToolFound, Scrape, CutDone, CornerBreaks, ClimbsOut, BedEmpty, Knock, Whistle. `M.Game.Cell` (`CellShow`, floats): On, Cell, Cuts, Work, Loud, Hears, HobbX, HobbY, HobbYaw, HobbDoes, Brick, Tool, Lying, Dust, Nights, Bail, Who, Held: 18. `Numbers` and `Road` do not grow.
## 10. Who builds what
**Now, before steps 2 and 3 are joined.** New files only; they include nothing but `NRGadgets.h` and each other, so no join can break them. Each ends with the whole table of its section tested.

| Who | Files (his alone) | Builds |
|---|---|---|
| **CELL** | `Core/NRCell.h`, `Tests/cell_tests.cpp`, `Tests/jail_bot.h`, `Tests/jail_sim.cpp` | sections 3 and 5: boxes, walking, Hobb, noise, steps; four test players; the table of section 2 from the real rules |
| **JAIL** | `Core/NRJail.h`, `Tests/jail_tests.cpp` | sections 4, 6: nights, record, bail, getting free, neighbours, texts, `Pack` and `Unpack` of the save lines as text |
| **OUTSIDE** | `Core/NRPartner.h`, `Tests/partner_tests.cpp` | section 7: changing over, skills, errands, chain |

**After the join of step 3.** First the lead: the station into `Art/district.py` and DistrictMap (house kept, places `station_door` and `station_window` of kind 9, `callbox` unchanged), `jail` lines into `Tests/run.sh`, GameRun cut once more: the cell as `Game/NRGameCell.h`, empty.

| Who | Files | Wires |
|---|---|---|
| **HOME** | `Game/` NRGame*, NRSaveFile; `Core/` NRSave, NRScenes; `Trial/`; `Tests/` scene | street: `Held` ends in `Jail.Arrest` instead of the garage (the trial keeps the old way). Job: after the page. `Run::Cell(bool)`: rules of the street wait as in `Visit`, State gets x + 400, y + 300 and Hobb as a person. Save 5, wheel of faces, all of `Freed`, seven o'clock calls `Dawn` for each night |
| **STREET** | `Core/` NRDrive, NRDriveWalk, NRDriveLaw, NRHunt, NRSmallJobs | `PartnerSkills` in small places, break-ins and cars; `ChainPull` from car and throttle; `Report(2)` at the window; `Release` without the garage; heat 1 when seen climbing |
| **BOTS** | `Tests/` career_sim, city_sim, run.sh, tables of sections 4, 5, 7 | section 11 |
| **GD** | below | the picture |
| **Lead** | `Web/bridge_job.cpp`, NRDistrictMap, `Docs/` | join; `NRClimb` and `NRDress` need no change: gun and dress come back through what they have |

**The Game designer makes** (`Docs/PC_NEXT.md`, "Phase 4, step 4"; 1 to 5 can begin now, they need no rule):
1. **The station outside:** front on Railway Avenue with door, three steps as today, two globe lamps, the word POLICE in iron letters; four windows with light in the north wall at the places of section 3; through them one sees the ceiling, never the room. `SM_Station_Front`, `SM_Station_Window`, `SM_Station_Grille` (comes off whole).
2. **Bars that can be worked on,** one grille for each cell window: `SM_Cell_Bars` and its corner `SM_Cell_BarsCorner` (three bars and a piece of the flat iron), five states 0 to 4 cuts, bright metal at each cut, dust on the sill, corner out. Iron 18 cm, file 25 cm, chain 8 m with hook.
3. **Hobb:** sits, writes, dozes, telephones, stands up, walks, stops and looks in with his head to the bars, listens, runs. Keys at his belt that swing. One neighbour as a shape in three coats. No face of a real person.
4. **His hands:** draws the brick, puts it back; scrapes with both hands, quick and slow; breaks the corner; drops and lies; wipes; the blanket; climbs out. Empty wrists without cuffs. Sleeves of Dot, Sal, Augie for the time outside.
5. **Through the window:** shoes, wheels, rain that one can see (drops in the cone of the lamp), headlamps across the ceiling, the shadow of a train with a light that runs along the wall. The picture of the cell at 21, 3 and 7 o'clock. Under 33 ms.
6. **Screen:** wheel of four faces; ring and ear at the bar; what was taken, on the page of the bail book; nights as strokes on the wall beside Tommy's. Then the five sequences by section 8, each looked at twice.
Sounds from what we have: cuffs, steps, train, telephone, metal on metal, rain. No new bought sounds, no voices. Testers: `nr.Cell 1`, `nr.Cuts 0..4`, `nr.Hobb 0..8`, `nr.Who 0..3`, `nrscene` with the new numbers.
## 11. Proof
1. **cell_tests:** with nothing bought every step can be reached from the bunk; Hobb never sees a man who lies; warning never under 5 s, over 2,000 rounds; each noise of the table heard and not heard where it should be; found gives cell 3; no place in the cell holds him fast; the three hiding places all open.
2. **jail_tests:** 10,000 random stays with random files: always free after at most 3 nights without a key (4 if he was found once and had 1 served); no number negative; bail never pays money; `Record` and nights by the table; every save line and every cut piece of one opens and lets him serve. **Nobody gains:** for each way out, with nothing to lose: dollars at most 0, and name a minute under that of a job, except once.
3. **jail_sim,** 400 nights a player, real rules: careful at least 90 % out, usual 65 to 90, first time 50 to 80, hasty under 40; middle under 6 minutes; the same four after new bars; file and dog each help, neither is needed.
4. **partner_tests:** each errand alone and all together; changing 1,000 times in random order loses no person, no dollar and no cut; all three caught; the sentence ends in a hunt; chain too slow, too far, at the wrong window.
5. **career_sim and city_sim** after the join: 25 jobs where every arrest is served, bailed or broken out of: rank 10 at most 2 jobs apart, money at most 15 %. One who lets himself be arrested every night has after ten nights under half of the small robber. Steps 1 to 3 with no arrest: number for number as before.
6. **By keys,** 20 seeds: arrested in the street and in a job; each of the four ways; the file; a partner caught; program ended in the cell and opened again; every sequence skipped. From the second time on, from handcuffs to the morning in under 15 s.
7. **Three testers** ask besides: did you know what to do without being told? Did the steps make you hold your breath? Was it a punishment or an evening?
**Cost:** one guard, about 30 boxes, no search for ways. Limit .05 ms a step, an estimate; the town stands still meanwhile, so the cell is the cheapest place of the game.
## 12. Decided, unsure, left for step 6
**Decided without asking:** the station is the house under the railway, because the trains are the cover. Serving is free and always there. Bail also in dirty money through the lawyer, 3 for 2; the plan said clean only, but then over half of the arrests on normal could not pay and a robbery outside would not help. One name for breaking out of a small jail is 8, not "a big step": more would pay for an arrest. No key from the board, no captain's door, no fight with Hobb, nobody is hurt in here. Changing over stands the other world still instead of running both. A partner outside does not play the pawnshop.
**For the owner:** is it right that only one of two worlds moves, so that nothing can happen to Wren while he plays Dot? Planned is yes.
**Unsure:** whether the players of section 2 are like people (their reaction is a guess; the first thing CELL measures, and the first thing testers look at). Whether 18 s a cut is tense or dull: if dull, three cuts, not shorter ones. Whether one arrest in six jobs is often enough to be seen at all and seldom enough not to annoy; small robberies add some that are not counted here. Whether the chain feels right in the car model; if not, it pulls by itself once it is tight. Whether `Report(2)` 35 s after the climb makes any hunt at all when he runs straight home. The times outside are estimates.
**To look at again when steps 2 and 3 stand:** line numbers; `Settle` still takes the gun and bail gives it back (`Gone` = -1); the name of the free walking after an arrest in a job (`News` comes when he is out); `NightOf` at seven; whether the coat shop sells the second coat early enough to hide from the posters.
**Made so that step 6 throws nothing away:** `WardPlan` is a table: walls, round, cells, cuts; the prison is a second one with more guards. `ETool`, `EErrand`, `EWho`, changing over, files from outside, chain, save lines and marks stay. `Met` brings the three neighbours, each with the thing he wants. Record 4 is kept free: it means "next time it is the harbour". Left for step 6: the fixed day, work and yard, one new skill, trading, a room with what was taken, two who need each other, a job to get a partner out, the ride over the bridge.
