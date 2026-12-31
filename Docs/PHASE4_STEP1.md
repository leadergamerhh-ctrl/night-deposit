# Phase 4, step 1: the heist and the hunt

Written 2026-12-31 as the contract of five builders, corrected the same day after their parts were joined: sections 1 and 2 say what is there now, section 4 stays the design, section 6 names what the join changed in it. Nothing of this step has run in Unreal yet except what the Game designer built (`Docs/PC_RUN_4.md`). The plan is `Docs/PHASE4.md`, the wishes stand in `Docs/JOB_SPEC.md` 11 and 16, the reasons in `Docs/HEIST_LESSONS.md` and `Docs/REFERENCES.md`. Five builders (HEIST, POLICE, HUNT, CITY, BOTS) work side by side here, the Game designer (GD) on the PC. **Nobody changes a file of somebody else;** what you need from it goes into your report.

## 1. The twenty changes, checked in the code
Core files without the `NR` and `.h`. "Done" means: the rule is there. How well it plays is for the testers.

| # | Change | State | Proof, and what is missing |
|---|---|---|---|
| 1 | Drill never the goal while there is work | done | `Goal` JobPeople, small steps `EStep` JobPlan. Longest time with nothing to do in the limits of `job_sim`: section 2 |
| 2 | Break the wave by fighting | changed | `EndWave`, `Fell` JobPolice. The longer pause is 8 s, not 10. On the screen: `Front.Nerve` |
| 3 | One new problem in each wave, lineman | done | `Compose` JobPolice:45: riot, gasser, marksman, Bulldog. Lineman after 20 s :100 |
| 4 | Hits stop people | done | `HurtCop` JobPolice:256 |
| 5 | Crew helps by itself | done | `ThinkMate` JobCrew. Bulldog down in 10.3 s on average, 13.3 s at most (24 fights, before the last balance) |
| 6 | The captain telephones | done | `Trade` JobPolice:87, phone :118 |
| 7 | Last push | done | JobPolice:114 to 117 |
| 8 | Car called at half the drill | done | JobPeople:64, `CallCar` JobPolice:95 |
| 9 | Slide, climb, lean | done | `StepLegs` JobPlayer:11 |
| 10 | Ammunition and courage | done | JobPlayer:266, JobPolice:79 |
| 11 | Arrest is not the end alone | done | `Standing` JobCrew. New: when all four lie, one of the crew gets up by himself, once in a job, not on hard (`Job::LastOne`) |
| 12 | Specialists announce themselves | rules done | `Siege.MayAct` JobPolice: 1.5 s from the call-out to the first act, `SpecialActs`. Own sounds and the dip of the music: GD, to be heard on the PC |
| 13 | Loud pays | done | JobPeople:114: 5 % for each wave survived, up to 20 % |
| 14 | Five things change with the seed | done | `JobPlan::Begin`: furs in 4 pairs of places, lever in 2, side of the car, first attack, marksman. `Flow::Again` keeps the seed |
| 15 | Clear the way for the car | done | `Twist.Bar` JobPlan: a van to roll (3 s), a chained gate to cut (4 s), or nothing. After 25 s the crew does it |
| 16 | Squads from one side | done | Side for 20 s, `SquadTurns` 3 s ahead, two sides only from wave 3: `front_tests` |
| 17 | Quiet work counts | done | Crew inside at most 1.7 s after the alarm, guns full at most 6.7 s: `plan_tests` |
| 18 | First trespass: walked out | done | `Plan.Staff` JobPlan: 6 s warning, then alarm and a known face |
| 19 | Recoil you can learn | done | `KickPath` Guns:40 |
| 20 | Doctor's bag gives back a down | done | `UseDoctor` JobPlayer:351 |

## 2. Numbers after the join (test players)
**Jobs**, `LIMITS=1 bash Tests/run.sh`: 60 of each plan, seeds from 80000. **The balance was set by looking at these seeds,** so they flatter it; on seeds from 200000, which nobody had used, he leaves with the minimum in 85.8, 70.8 and 56.7 %, the crew does 39, 37 and 36 % of the damage, and never drilling pays 17, 22 and 32 %. **One limit is missed there:** on easy, never drilling gets away in 96.7 % (limit 90); it still pays only a sixth. In brackets: before this step.

| | easy, clumsy | normal, decent | hard, expert |
|---|---|---|---|
| Leaves with the minimum | 85.4 % (100; aim 70 to 90) | 69.6 % (86; aim 55 to 75) | 56.2 % (18; aim 35 to 60) |
| Share of the crew in the damage | 41 % (60) | 36.5 % (53; aim about 40) | 36 % (41) |
| Best plan against the next, in pay (at most 2) | 1.7 | 1.1 | 1.6 |
| Never drill, share of the pay of a loud job | 18 % | 26 % | 29 % |
| Longest with nothing to do (aim 20 s) | 16.2 s | 17.8 s | 17.8 s |

**Hunts** without an attack, normal, decent, 100 of them (`hunt_sim --limits 20 3000`): none over 6 minutes, longest 321 s (before: 8 of 60, longest 1,324 s), none without an end, longest in the squeeze 10.9 s (27), longest standing beside police 3.1 s. Arrested: keeps driving 5 %, runs 10 %, changes the car 20 %, hides 0 %, clever 5 % (20 each, so rough).
**Whole nights**, job and way home, 40 each, before the hiding places became solid: out of the shop with the minimum / home / dollars a night, loud: easy 72 % / 68 % / 276, normal 72 % / 55 % / 335, hard 55 % / 35 % / 190. Quiet: 92 / 88 / 374, 88 / 88 / 590, 60 / 40 / 428. Never drill: 90 / 78 / 98, 70 / 55 / 106, 70 / 42 / 124.
**Weak:** staying in the back of the shop through every wave succeeds in 55, 8 and 2 % (easy, normal, hard), so it is a bad plan on normal and hard. Test players are not people: how it feels nobody has judged yet.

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
- *They get tired:* after 180, 240 or 300 s no new car, sight a fifth shorter, the bar a third faster; after 270, 330 or 390 s one car stays, the others turn away. An attack (shots at police, ramming, running somebody over) sets `Length` back to 120 s, so whoever fights keeps his hunt. Aim: on normal nothing over 360 s in 300 hunts without an attack.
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
- *Flow:* `Flow::DrillTime` still tells the screen 110, 150 and 190 s, the rules have 180, 240 and 290 (`Bit.Seconds`): take it from there. Save: hour, day and seen sequences are in already, old saves open (tested).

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
- **Who has beaten back a wave has fewer cars behind him** on the way home (`Job::ChaseHeat`).
- **Hiding places** (`Core/NRNooks.h`): thirteen, eight of them with a piece of its own (`SM_Nook_...`). A piece is solid all through; the rules put him in and he comes out at its open end. `nr_plan.py` reads the same lines and stands the pieces there, so a place moves in one file only.
- **Balance:** `CopDamage` 1.65 and `MateDamage` 0.43 on normal.
