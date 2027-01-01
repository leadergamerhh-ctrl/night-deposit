# Phase 4, step 1: the heist and the hunt

Written 2026-12-31 as the contract of five builders, corrected the same day after their parts were joined: sections 1 and 2 say what is there now, section 4 stays the design, section 6 names what the join changed in it. Nothing of this step has run in Unreal yet except what the Game designer built (`Docs/PC_RUN_4.md`). The plan is `Docs/PHASE4.md`, the wishes stand in `Docs/JOB_SPEC.md` 11 and 16, the reasons in `Docs/HEIST_LESSONS.md` and `Docs/REFERENCES.md`. Five builders (HEIST, POLICE, HUNT, CITY, BOTS) work side by side here, the Game designer (GD) on the PC. **Nobody changes a file of somebody else;** what you need from it goes into your report.

## 1. The twenty changes, checked in the code
Core files without the `NR` and `.h`. "Done" means: the rule is there. How well it plays is for the testers.

| # | Change | State | Proof, and what is missing |
|---|---|---|---|
| 1 | Drill never the goal while there is work | done | `Goal` JobPeople, small steps `EStep` JobPlan. Longest time with nothing to do in the limits of `job_sim`: section 2 |
| 2 | Break the wave by fighting | done | `EndWave`, `Fell` JobPolice. A wave breaks when 80 % of it has fallen, from 14 s on (`NerveLeast`); `Front.Nerve` is full in that moment and not before. The next pause is not longer for it (repair 2): he is paid, and the next wave comes sooner. Waves last about 14 to 35 s now, before every one lasted 30 |
| 3 | One new problem in each wave, lineman | done | `Compose` JobPolice: riot, gasser, marksman, Bulldog. The gasser comes among the first four of wave 2, throws at who has stayed 4 s in one place, and when he falls before that one more comes. Lineman after 10 s |
| 4 | Hits stop people | done | `HurtCop` JobPolice |
| 5 | Crew helps by itself | done | `ThinkMate` JobCrew. Bulldog down in 10.3 s on average, 13.3 s at most (24 fights, before the last balance) |
| 6 | The captain telephones | done | `Trade`, `CanTrade`, `TradeNow` JobPolice and JobPeople. It rings only when a trade is possible; in the last push once more (repair 3). After a quiet start the watchman is the hostage, tied up before or after the alarm, also with the line cut, and whoever is given back walks out (`LetGo`, repair 5) |
| 7 | Last push | done | `StepWaves` JobPolice. It begins with the page, the open or nearly open safe (`NearlyOpen`), or without a drill with the first bag in the car; on easy the bags within reach count and the car is at most 15 s away |
| 8 | Car called at half the drill | done | `StepDrill` JobPeople, `CallCar` JobPolice |
| 9 | Slide, climb, lean | done | `StepLegs` JobPlayer:11 |
| 10 | Ammunition and courage | done | JobPlayer, `StepWaves` JobPolice |
| 11 | Arrest is not the end alone | done | `Standing` JobCrew. Every lost job has a reason, `ELoss` with its words in `Losses` (NRJobTypes.h): `JobResult::Why`, the Value of the cue `JobLost`, `why` in `ResultJson`. After he is helped up nobody fires at him for 2.5 s unless he shoots first (`UpBreath`). New: when all four lie, one of the crew gets up by himself, once in a job, not on hard (`Job::LastOne`). Who sat in handcuffs to the end reads why nobody was given back for him (`NoTrade`, repair 5) |
| 12 | Specialists announce themselves | rules done | `Siege.MayAct` JobPolice: 1.5 s from the call-out to the first act, `SpecialActs`. Own sounds and the dip of the music: GD, to be heard on the PC |
| 13 | Loud pays | done | Danger money: a fixed sum for every wave he has beaten back, for three at most, 1000 dollars on normal, 700 easy, 1500 hard, a quarter of it his (`Job::Danger`). It is paid only with loot that comes home. Before: 15 % of the loot for each wave, which the screen never told |
| 14 | Five things change with the seed | done | `JobPlan::Begin`: furs in 4 pairs of places, lever in 2, side of the car, first attack, marksman. `Flow::Again` keeps the seed |
| 15 | Clear the way for the car | done | `Twist.Bar` JobPlan: a van to roll (3 s), a chained gate to cut (4 s), or nothing. After 25 s the crew does it |
| 16 | Squads from one side | done | Side for 20 s, `SquadTurns` 3 s ahead, two sides only from wave 3: `front_tests` |
| 17 | Quiet work counts | done | Crew inside at most 1.7 s after the alarm when he stays inside (on hard later than 8 s in 40 of 200 jobs in which he ran out to them), guns full at most 6.7 s: `plan_tests` |
| 18 | First trespass: walked out | done | `Plan.Staff` JobPlan: 6 s warning, then alarm and a known face |
| 19 | Recoil you can learn | done | `KickPath` Guns:40 |
| 20 | Doctor's bag gives back a down | done | `UseDoctor` JobPlayer |

## 2. Numbers after the join (test players)
**Jobs after repair 3** (test players; loud plans begin as the game does). `LIMITS=1 bash Tests/run.sh` measures the seeds from 80000. In brackets the rules before repair 3 with the same start.

| | easy, clumsy | normal, decent | hard, expert |
|---|---|---|---|
| Ranges of seeds and jobs of each plan behind the means | 151, 164 million: 120 | 86, 97, 131, 142, 151, 164 million: 360 | 151, 164 million: 120 |
| All four plans together (aim 70 to 90, 55 to 75, 35 to 60) | **78.2 %** (before 82.8) | **71.2 %** (69.3) | **54.5 %** (50.8) |
| Plain loud alone, twice as many jobs (at least 70, 55, 35) | **77.1 %** (85) | **63.8 %** (58) | **53.4 %** (60) |
| Quiet / mixed / greedy | 84 / 81 / 70 % (82 / 92 / 72) | 91 / 70 / 61 % (92 / 82 / 45) | 54 / 55 / 54 % (45 / 50 / 48) |
| Dollars of a loud or greedy job that works, against a quiet one that works | 640 against 328 | 1258 against 620 | 2120 against 722 |
| Dollars a night with the failures: quiet / loud / greedy | 324 / 300 / 642 (299 / 454 / 608) | 573 / 622 / 936 (550 / 264 / 523) | 624 / 953 / 1367 (513 / 782 / 857) |
| Hurt a minute, wave 1 and wave 3 of the same nights | 138 and 250 (195 and 179) | 115 and 256 (165 and 162) | 132 and 194 (190 and 189) |
| Hurt a minute, wave 3 and wave 4 of the same nights | too few fourth waves | 245 and 308 (162 and 145) | 184 and 322 (189 and 160) |
| The marksman fired in his wave | 97 % (20 of 40) | 99 % (19 of 38) | 99 % (20 of 36) |
| Loud jobs with two or more tied up | 39 % (0) | 98 % (0) | 97 % (0) |
| Best plan against the next, in pay (at most 2) | 1.99 | 1.5 | 1.4 |
| Second and third night, loud, 80 jobs a range (at least 50, 35, 15) | 56.9 % | 38.9 % | 31.3 % |
| Who does only what the screen says (at least 55, 35, 20) | 65.8 % | 47.9 % | 29.2 % |
| Longest with nothing to do, worst range (at most 20 s) | 16.2 s | 18.5 s | 22.0 s |
| Sign changed five times within three seconds | 0 | 0 | 0 |

**Hunts** of people who do not fight, normal, clumsy and decent, wanted level 1 to 4, half of them on foot from the start, 1,200 on three ranges of seeds: none over 6 minutes, 11.3 s at most in the squeeze. In some of them he still ran into an officer or a police car; from the third bump on the six minutes count from the last one.
**Whole nights**, job and way home, measured with the danger money, seeds from 180000000 on normal, from 180010000 on easy and hard (one mean is good to about 10 % on normal, 15 to 30 % on easy and hard):

| Dollars a night, failures included, before / after | quiet | loud | greedy | mixed |
|---|---|---|---|---|
| Normal, tester's driver, 80 nights a plan | 448 / 454 | 302 / **711** | 455 / **885** | 213 / 522 |
| Normal, builders' driver, 80 | 436 / 447 | 397 / **669** | 705 / **956** | 418 / 736 |
| Easy, tester's, 40, only after | 469 | 369 | 728 | 496 |
| Easy, builders', 40, only after | 393 | 580 | 922 | 396 |
| Hard, tester's, 40, only after | 924 | 549 | 535 | 497 |
| Hard, builders', 40, only after | 826 | 1157 | 1313 | 909 |

On normal he gets home from 82 of 100 loud and 78 of 100 greedy jobs he got out of (before 53 and 54), tester's driver. `night_sim --limits` watches it.

**Weak:** staying in the back of the shop through every wave succeeds in 44, 29 and 31 % (easy, normal, hard), more often than before repair 3 (40, 5, 5 with the same start). Test players are not people: how it feels nobody has judged yet.

## 3. What is ready for everybody
- **New numbers**, only at the end, all real already where the rules know them, else 0. In `S` (188 numbers): `S.Plan` 164 to 178 (`HeistShow`, NRJobPlan.h), `S.Front` 179 to 187 (`FrontShow`, NRJobFront.h). In `S.Drive` (97): `S.Drive.Hunt` 81 to 96 (`HuntShow`, NRHunt.h). `Web/bridge_job.cpp` copies the same blocks for `game_check`, so nobody needs to touch it: fill your `Show()`. The meaning of each number stands beside it. No new number without the lead.
- `M.Game.Day` (`DayShow`, NRDay.h) and `M.Game.Scene` (`SceneShow`, NRScenes.h) belong to the flow, not to the job.
- **New events**, added at the end, sent only where noted. Job: StaffAlarm, WayBlocked, WayClear, CarFar, SquadTurns (Value 0 street, 1 alley, 2 both), SpecialActs, NotByDay. Streets: HuntStage (Who: `EHunt`, sent), NearlyFree (Value: seconds, sent), HuntOver (Value: length, sent), HideIn, HideOut, HideChecked, HideFound, CarForgotten, CarKnown, Surrounded. Own: SceneStarts, SceneEnds, DayPart, StoreOpens, Slept (all sent), NotNow (not yet). Crew lines: VanInWay, GateInWay, WayIsFree, TwoSides. Actions: RollVan, CutGate.
- **`EGoal` and `EFact` must not grow** (tables of the GD count them). New small steps are `EStep` with their words in NRJobPlan.h; the screen shows them before the goal.
- `JobPlan`, `Front` and `Pursuit` are friends of `Job` and `Drive` with empty or simple `Begin`, `Step`, `Show`: add what you need inside them. In the three headers of the classes only the owner changes something.

## 4. What is to be built

**HEIST**
- *14:* `Twist.Furs` 0 to 3: four pairs of places for the two fur bags, `Twist.Lever` 0 or 1: a second wall for the fuse lever; everything that uses `FuseStand` and `Shelf` asks one function. All chosen by the seed in `Begin`, seen from inside the shop while looking around, the same seed always the same night. Pictures can only follow a place that has a model: name the places in your report for the GD.
- *15:* `Twist.Bar` from the seed: none in 1 of 3 nights, else a van on the street side (hold use 3 s, it rolls away) or a chained gate on the alley side (4 s). Task and WayBlocked when Augie calls. Not done when he comes: he stops 15 m further away (CarFar) and goes home as always. Never an end, never a car in a wall: `foot_tests` stays green. Crew does it itself 25 s after the call when nobody else is there.
- *18:* mask off, shop open, behind y 6.9: StaffOnly at once, 6 s to go (`StaffLeft`), the clerk walks up to him. Not gone, or again within 60 s: StaffAlarm, his face is known (`EFact` that exists), the watchman looks for him. Never a gun, never an end by itself.
- *17:* crew, drill and full ammunition inside within 8 s of the alarm; a test measures it.
- *1:* a test plays 20 loud jobs: never over 20 s without a goal that can be done or police within 25 m. The 68 s above come from quiet jobs: give him something there too (clock, bags, a look out of the window for the patrolman).
- *By day* (`Setup.bVisit`): a customer. The mask, a drawn gun and every action that takes something answer NotByDay with the hour of closing. He leaves by the door. The mask inside the shop is also refused while it is still open at night.
- *Moments for sequences:* the events exist (MaskOn, SafeOpen, SquadCar, CarLeaves). Nothing to add.

**POLICE**
- *12:* `Siege.MayAct`: no throw, no power cut, no shot of a marksman, no volley of a Bulldog before 1.5 s after his call-out; SpecialActs with the first act.
- *16:* a side for 20 s (`Siege.SideLeft`), then the other, SquadTurns 3 s before with the crew's call. Two sides only from wave 3, never without TwoSides.
- *First minute:* the patrolmen of the first 85 s must be able to stop somebody who runs at once: they take the side of the car and call for others. Never more than `LiveShooters` who shoot. He must see where each comes from.
- *Specialists at once* and everything else from section 1 stays. Three officers may not arrest him within a second: from the first grip to the arrest at least 1.5 s, with a cue.
- Police know only what they have seen or heard. A test proves it: nobody goes to a place where no officer, bell or shot has told of him.

**HUNT**
- *Stages:* Chase (they see him), Lost (they go to where he was last), Search (a circle there, 25 m, growing 1.5 m a second to 90 m; officers on foot with torches, 2, 3 or 4 by level), GiveUp (from 75 %: car after car turns away). They are sent already, computed from the old rule.
- *One bar instead of four stars:* without being seen it is over after 26, 34 or 44 s (easy, normal, hard) plus 6 s for each level of `Heat` above 1. A glimpse under 1.5 s costs a third of what he has, longer all of it. `Heat` still says how many come.
- *They get tired:* after 180, 230 or 260 s no new car, sight a fifth shorter, the bar a third faster; after 240, 270 or 300 s one car stays, the others turn away; 30 s later that one and every man on his beat have given him up too (`Pursuit::Over()`), and who has given up does not look for him. An attack (shots at police, ramming, running somebody over) sets `Length` back by 10 s, a second one within 45 s to 120 s, so whoever fights keeps his hunt. When they are spent already, a shot at them or an officer wounded by a man on foot costs all of it at once (120 s), and any other crime they see starts the last 30 s again. Thrown out of his car, he has them on him for 12 s whatever the clock says (`Seize`). An officer who runs against a bumper slower than 5 m/s falls, but that is no attack. Aim: on normal nothing over 360 s in 300 hunts without an attack.
- *Surrounded:* seen, police within 14 m, and he does not get out of a circle of 5 m for 10 s: `Ring` rises, Surrounded at 4 s, at 10 s he is thrown out of the car or arrested. In the car, on foot, round a car, everywhere. Shooting stops it for 3 s only.
- *Shaking them off:* alleys under 4 m wide stop cars; another car that nobody saw him take is not known (CarForgotten) until an officer sees his face within 12 m; engine and lamps off in an alley or yard; the thirteen `Nooks`: hold use 0.8 s, not while they see him or within 2 s of it. An officer within 2.2 m for 3 s finds him, else HideChecked and he goes on. The hideout as today.
- *Seen stops him:* a car that carries bags is not lost in the hiding place; he comes back to it.

**CITY**
- *Clock* (NRDay.h, works, tested, stands at 22:00): switch `bClockRuns` on, set the numbers of people and cars by `Day.Folk`, rain rather in the morning. Open 8 to 20, robbed from 20 to 5. A job begun by day from the table begins at 20:00 (the clock jumps). By day the door leads into a visit (`EStart::Visit`, `ENear::Store`) with the seed of the coming night, so that what he sees is true at night, and back to the street where he was. Bed: `ENear::Bed`, evening or morning, `Flow::Sleep`.
- *Sequences* (NRScenes.h and `Flow::Play`, work, tested, not started by anything yet):

| Sequence | Starts | Not when | Length, short form |
|---|---|---|---|
| big target | first time in sight of Moreau's within 25 m, at night, on foot | wanted | 8, 3.5 s |
| masks on | MaskOn in a job, still quiet | somebody is suspicious | 5, 2.5 s |
| safe opens | SafeOpen | police within 25 m see him, hit within 3 s | 5, 2.2 s |
| first police car | first SquadCar of a loud job | the same | 5, 5 s |
| last car door | Stage Getaway, before the first metre | hit within 1 s | 5, 2.5 s |
| home with the loot | Delivered, before the newspaper | never | 9, 4 s |

  An event whose moment is not calm within 4 s is dropped, not saved up. While one runs in a job the clocks of the police stand: no wave, no car, no bleeding goes on. Hold use 0.6 s skips; a shot at him ends it at once. A test asks `World` that no eye of a shot stands in a wall or behind one.
- *Flow:* `Flow::DrillTime` takes `Bit.Seconds` of the rules. Save: hour, day and seen sequences are in already, old saves open (tested).

**BOTS**
- Test players learn what is new: the way of the car, hiding, shaking off, telling a visit from a job. They know only what a player sees. Style "attacks police" for hunts.
- Then the balance, only in the two files of numbers: easy 70 to 90 %, normal 55 to 75 %, hard 35 to 60 % with 60 jobs each, on seeds nobody used; crew about 40 % on normal; never drill and run at once clearly less pay on **every** level and under 90 % success; no style over twice the pay of the next; a whole night (job and way home) reported too. First try with `NR_SET=`, then write it down.
- `hunt_sim` gets limits that end with 1 (360 s, 10 s), `job_sim` the 20 s. `trial_path.txt` is written anew at the very end, by whoever joins.

## 5. Whose file

| Who | Files |
|---|---|
| HEIST | `Core/` NRJob, NRJobTypes, NRJobPlan, NRJobPlayer, NRJobPeople, NRJobCrew, NRHeist, NRGadgets, NRGuns, NRRoom, NRSafe, NRSenses, NRCrew, NRWorld, NRPawnshopMap; `Tests/` plan_tests, heist_tests, player_tests, route_tests, world_tests, core_tests |
| POLICE | `Core/` NRJobPolice, NRJobFront, NRPolice; `Tests/` front_tests, foot_tests |
| HUNT | `Core/` NRDrive, NRDriveLaw, NRHunt; `Tests/` hunt_tests, drive_tests, traffic_tests, close_tests |
| CITY | `Core/` NRDay, NRScenes, NRSave, NRGossip; `Game/` NRGame*, NRSaveFile; `Trial/`; `Tests/` day_tests, scene_tests; `Source/NickelRain/Tests/` |
| BOTS | `Core/` NRJobTune, NRDriveTune; `Tests/` job_bot, job_sim, heist_bot, heist_sim, drive_bot, drive_sim, hunt_sim, run.sh |
| Lead, who joins | `Web/bridge_job.cpp`, `trial_path.txt`, NRDistrictMap, `Game/` NRTownCars and NRShopBoxes, `Player/`, `Tools/`, the rest of `Docs/` |
| GD, on the PC | `Game/` NRScreen*, NRHands*, NRFx*, and for this step also NRPeople*, NRSound* and NRTown* without NRTownCars; `Art/`, `Content/Python/`, `Config/`, `Docs/` PC_RUN_4, pc_pictures, report/unreal.json |

## 6. What the join changed in the design
- **Who shoots at the police in the city has furious police.** For 10 s after a shot at them (25 m) their officers fire every 0.4 to 0.9 s, cars every 0.9 to 1.7 s, and hit harder (`HuntTune` Fury...). One of them falls after two hits. Before, a shoot-out was the safest way home, because they hardly ever fired.
- **A watchman who is striking does not press the alarm.** Before, the first fist fight always ended a quiet job.
- **Who has beaten back a wave has fewer cars behind him** on the way home (`Job::ChaseHeat`), and the second car comes 12 s later for each of them, three at most (`Job::LateCars`). The first is there at once.
- **Partners on the way home:** they fire from the windows as long as they sit in the car (`Drive::Mates`), three of them faster than one. When the car is lost, every man runs with two bags, the partners each by another street (`Drive::Part`, cue `CrewRuns`, `Drive::Sent`). Is he caught, he still gets his quarter of what they bring (`JobResult::Sent`), at half price, because the ledger page was on him.
- **Hiding places** (`Core/NRNooks.h`): thirteen, eight of them with a piece of its own (`SM_Nook_...`). A piece is solid all through; the rules put him in and he comes out at its open end. `nr_plan.py` reads the same lines and stands the pieces there, so a place moves in one file only.
- **Balance:** `CopDamage` 1.6 and `MateDamage` 0.43 on normal.
- **Repair 1** changed rows 2, 3, 7, 11 and the hunt above. Besides: of hiding and stealing a car the nearer one gets the key, and `Hunt.Hide` is 0 when the car wins; hiding place 10 is the corner beside the hotel steps; "same night again" keeps what the shop had prepared (`Flow::ThatReady`); the drill on hard takes 250 s.
- **Repair 2:** pause 20 s whether the wave was broken or not; `EStep` has grown by `TieUp` and `Patch` (words in `StepTexts`); `Job::GuardPost()` gives three places to guard in turn; the last push begins with the page, the open or nearly open safe, or with the first bag in the car when no drill was ever set; the marksman stands where he sees what the police know (`BestPost()`); one bump costs a driver 10 s, the last police car turns away after 300 s; `CopDamage` 1.36 easy, 1.17 hard.
- **Repair 3, the hunt:** a hunt ends at the latest about 281, 314 or 348 s after it began when he does not strike, whoever is after him; `World::Path` finds the way through gaps narrower than its squares (`Narrow`), so the corner in the hotel's lobby needs no change of the model; `World::Nearby` gives the nearest place to who finds no way; men get out of a police car that has not got on for 3 s within 30 m of him. `hunt_sim --circle` runs circles on all levels.
- **Repair 4, the end of a hunt:** men get out of a police car only while nobody calls them back (`Pursuit::Lets()`) and not far outside the circle; who has just given him up lets his mask pass for 45 s (`Walker::Grace`).
- **Repair 3, the loud job:** `JobSetup::bLoudStart` is the start of the loud plan: shop shut, clerk and late customers inside, he stands at `jobmap::LoudFrom`. `EStep` has grown by `Shout` and `Swap`, `ELoss` by six reasons. `Job::Goal()` is the sign with a memory, `Job::Want()` the bare choice of the moment: whoever shows something takes `Goal()`. The first wave comes 30 s later on normal (6 on hard) once the drill of a loud start runs (`LoudHead`). Waves rise by `WaveFirst` and `WaveRise`. On easy the last push sends more men (`PushMore` 3), so staying for everything is a risk. `Front::StepOut` sends two patrolmen to the front when nobody is to be seen. `CopDamage` 1.27 easy, 1.38 normal, 0.91 hard (before the factor of the wave).
- **Repair 5, after the fourth testers:** (1) `Job::CanTie` and `Cop::bOut`: a watchman who was struck down in the quiet part can still be tied up when it is loud, and counts as somebody to trade; `EStep::Swap` and the offer beside him know tied policemen too. (2) `ECop::Leave` and `Job::LetGo`: who is traded gets up and walks out through the door, nobody shoots at him, he cannot be hit. (3) A partner on the floor comes before "Clear the way" and "Police where the car stops". (4) With eight bags loaded he is sent to the car only when it is there. (5) The sign leaves a bag that somebody else has taken. (6) `ELoss` has grown by `NoWatchman`, `HeldOut`, `AllTraded`, chosen by `Job::NoTrade`; "Arrested, and they will not trade" is now "The captain would not trade".

**Last test round (2027-01-01, seeds 185000000 and 190000000).** Two testers, about 1,500 jobs and 400 whole nights. Held: trading the watchman with the line cut (18 of 18, before 0 of 16), all signs, pay and danger money against their own sums, farming waves and getting caught on purpose do not pay, random keys. Both found the same fault: whoever lost while the captain's offer stood open was told to wait for the end of the wave. Now a reason of its own, `ELoss::Unanswered`, test in `front_tests`. The newspaper said "half" for a loot without the page, on hard it is 40 %: now "much less".

