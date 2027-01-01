# What the Game designer does next

Owner's order (2026-12-30): "Both chats build" (`CLAUDE.md` rule 17). This list replaces the older ones. Work through it without pauses: the owner ended the shifts on 2026-12-31.

**Rules.** Branch `pc-run-3`, small commits, push often. `Tools/setup.ps1` stays unchanged without the owner's yes. Never force-push, nothing onto `main`. No personal names or paths in files, `AndroidFileServerRuntimeSettings` stays out. Stop only programs you started. No browser game (rule 16). Nothing new in the game before phase 4 (rule 15). Install nothing without asking. If a step fails twice for the same reason, write it down and go on. The PC has little memory: few helpers at once, `-Jobs 2`.

**All the time.** Work by `Docs/WORLDFORGE.md` and keep your section of the report fresh (`Docs/PC_REPORT.md`). The hourly updates for the owner come from the Creative engineer; push often so that they are true. After each step `git fetch`: if there is a new version on `pc-run-3`, pull, build, run the 16 tests.

**New since 2027-01-01, 11:30 am (owner: "Do all 3", `CLAUDE.md` rule 18). It counts for both chats.**
1. Steps overlap: five builders in the cloud build step 2 now, while step 1 gets its last tests. Work on step 2 and what follows too, without waiting for step 1 to be closed.
2. Fine balance waits for phase 10. If pay or difficulty feels a little off, write it into `Docs/PC_RUN_4.md`, do not stop for it. Real faults are repaired at once.
3. Bundle: several changes, then one build and one run of the 16 tests, not one for each small thing. The owner gets an update every hour.

## Whose files

| Creative engineer, in the cloud | Game designer, on the PC |
|---|---|
| `Source/NickelRain/Core/`, `Tests/`, `Source/NickelRain/Tests/`, `Trial/`, `Source/NickelRain/Game/NRGame*`, `NRSaveFile*`, `NRTownCars.cpp`, `NRShopBoxes.h`, everything in `Docs/` that is not named on the right | `Source/NickelRain/Game/NRScreen*`, `NRHands*`, `NRFx*`, **for phase 4, step 1 also `NRPeople*`, `NRSound*` and the other `NRTown*`**, `Art/`, `Content/Python/`, `Config/`, `Docs/PC_RUN_4.md`, `Docs/pc_pictures/`, `Docs/report/unreal.json` |

A fault in a file of the other side: write it down in `Docs/PC_RUN_4.md` under "For the Creative engineer", with what you saw and where, and push. Small and urgent, because the game does not start without it: repair it yourself and write that down too.

## New (2027-01-01, evening): step 2 is joined. This version first, before anything else

`main` and `pc-run-3` are the same commit. Your step 3 work up to the three buyers is in it, and the pin board too: its page and my page of the counters never stand over each other (`NRScreenOpening.h`, one line, please look). Build, 16 tests, then play one career by hand: old save, one job, the page after it, a shop, the bench, the lane, the next job. Nothing of the rules of step 2 has run in Unreal yet; what to look for stands in `Docs/UNREAL_GAME.md`, "Added for phase 4, step 2".

**I changed files of yours** so that your pictures and the rules meet; please look at them and make them yours:
1. **The page after a job** (`NRScreenMoney.h`, `NRScreenOpening.h`): yours and the rules' brought together by hand. Your ledger, name, goals and bonds stand; the rows left are counted by the rules (`G.Desk.Offers`, one every 0.45 s, a press shows all), the three ways to share are its buttons, and the first row changes with them. It reads the bill, not the events, so nothing counts twice. Two rows are new: "For the silence" and "Your partners empty their pockets".
2. **Counters** (`NRScreenShop.h`): `nrg::ToCounter` instead of `FromDesk`. Keys and controller belong to the rules (`Flow::AtDesk`), your page keeps the mouse (`DeskPoint`, `DeskPick`, `DeskTurn`, `DeskShut`). The piece he is about to buy is still red on the gun.
3. **Prompts** (`NRScreenHud.h`): all words of places and counters come from `G.NearSays()` (`Do`, `bKey`, `Note`); the words of `Hud::Place` are gone, `HomeWords` stays for `nr.Places`. A counter is asked before a car beside it.
4. **Map:** the shops come from `Owned.Shops`, so they are still there after loading. The car wash has a mark of its own, and the counter of the Comet is a hiding place when the cafe is his.
5. **The lane** (`NRTownHome.cpp`): the men that stand come from `J->Lane.Up()`; `DownFor` is gone. `RangeHit` tells in Value how far beside the middle the round went, in metres.
6. **"Hold out"** now says what to do: cover Augie, or call the car and how.
7. **`NRTownCity.h` and `NRScreenBoard.h`** take `Trial/NRTrialRules.h` before any header of `Core/`, else `check_game.py` fails (`rules_by_one_door`). Please run that check too before you push.
8. **Testers:** `nr.Desk n` opens the real page by its number, `nr.Desk after` a page after a job.

**Done on my side, nothing for you to do:** `HomeGrows` starts with `Purse.Home` already at the new step; `PocketFull` and `PocketEmpty` carry dollars; `StoreOpen` asks `CityClock`. The half of `LooksAway` that waits for nine seconds is not needed any more and does no harm.

**Open, yours, small:**
- The mark for few rounds left reads the gun without its parts; with a longer magazine it is off by a round or two.
- While he is down, the name over a partner who stands close lies on "Hold on, they have you." Names should give way.
- A driver's eye a hand's breadth further ahead would show more street. Not done here: it needs your hands on the wheel and `check_solid` together.
- Sounds for `BribeWorks`, `SkillWorks` and the help of the partners; today they are silent.
- The pictures of the four new guns with single shots, and a gun on a partner's back (your own list).
- Four warnings of the compiler in your files: `NRHandsBench.h` 38, `NRScreenHud.h` 172 and 195, `NRScreenCheck.cpp` 114. Harmless.

## New (2027-01-01, 2:30 pm)
**Your last look at step 1 is merged, thank you: the partners with the bags on their shoulders are splendid.** The creeping car in Quay Road is being hunted here. `PocketFull` and `PocketEmpty`: `Value` is indeed the dollars that go in or out. Still open from step 1: one picture of a partner who fires from the car (no hurry, take it when a loud drive is played anyway).

**3:45 pm: Halloran and the four back doors are merged, they are just right.** The goods in `Core/NRStores.h` now stand where your rooms have them: the four places on the counter, the four furs on the wall, all four pieces of the yard behind its gate at (69.0, -36.4), Halloran unchanged. **The dog lies beside that gate now: `DogAt` (71.5, -36.5),** on a chain at the wall, head to the gate. The second piece of brass taken standing upright wakes him, crouching does not; 12 seconds later the man is there. So he needs: asleep, head up and listening (`DogHears`), barking (`DogBarks`), busy with a sausage (40 s). No points `shop_radio` or `shop_coats` are needed on the map.
**5:00 pm: dog, ticket box and boards are merged; the barking dog under his lamp is great.** You built him at the old place (74.99, -43.4). Please move him with blanket, ring, lamp and name to the gate: he has to lie within 3 m of where the brass is taken, or he would never hear anything. If (71.5, -36.5) stands in the way of something, choose a better spot within 3 m of (69.0, -36.4) and write it down; I take it over into `DogAt`. The newsman goes home at one and the cashier works by her clock when step 3 is wired. **Step 1 is closed.**
**The creeping car** pushed two parked cars that kept their handbrake on. Parked cars now roll when he pushes them (`NRDrive.h`): please look once, they should roll a few metres and stop, not slide.

**Your next work, in this order** (1 and 2 need no rule and no other file):
1. Step 3: the back doors, Halloran, then the rest of its list.
2. Step 4, the small jail: read `Docs/PHASE4_STEP4.md` sections 3, 5 and 8, then points 1 to 5 of the list at the end of section 10 (the station under the elevated railway, bars that can be worked on, Sergeant Hobb, his hands, what one sees through the window). Its rules come in `Core/NRCell.h`, `NRJail.h`, `NRPartner.h`; do not wire them yourself.
3. Step 5, the bank: the gray house is walked, thank you, that saved us days. Answers (the tables are being changed right now): the hole over the west stairs comes in; stairs stay 2.5 m and a bag makes nobody wider; the rail stays 1.0; the middle desk gets 1.1 and the line of fire behind the counter is broken; the corner under the west stairs becomes a hiding place. **Yes to your big floor numbers on each landing and a colour up to the hip for each floor.** Nothing more at the bank until the new measures stand here. Small thing on the pin board: on the card "What he says at the clock" the quote runs over the right edge.
   After the small jail of step 4, before anything else of step 6: **one picture**, `Docs/PHASE4_STEP6.md` section 12, point 2: the gap opposite the garage, black water, rain, the fort with its two turning lamps, and what it costs in ms. This picture decides how the prison is built.
4. Step 2 is joined: that version first, see above.

## New (2027-01-01): loud play pays, the way home

The rules are in, nothing of it has run in Unreal. In your files a few lines were changed so that the words are there; please look at them and make them yours:
- `NRScreenHud.h`, `Hear`: "You broke them" with the danger money when a wave breaks (cue `WaveBroken`, Value: his dollars so far); "One car is after you..." when they drive off (`CarLeaves`, Value above 0: seconds the second car comes later); "Your partners run with 6 bags" (new cue `CrewRuns`, Who: partners, Value: bags); "One police car less" (`SquadWrecked`); after an arrest on the way the banner tells his share when the partners got home.
- `NRScreenMenu.h`, newspaper page: the share and the bags of the partners also after an arrest (`JobResult::Sent`), and a line for the danger money (`JobResult::Danger`, his dollars). `NRScreenWords.h`: a headline and a sentence for that morning.
- `NRSoundHear.h`: `CrewRuns` stands among the silent ones. Three pairs of running feet and a shout would suit it.
- **To be seen:** up to three partners who jump out of the lost car and run off with bags. The rules only tell that it happens and where; they have no people for it. Until you draw it, they are simply gone.

## Now: phase 4, step 1, the heist and the hunt

Written 2026-12-31. The whole contract is `Docs/PHASE4_STEP1.md`: read its sections 1, 3 and 4 first. **The numbers and events below exist in the code now; most rules behind them are built by the cloud during this step.** So build your half already and see it work with the ways named here. Until its rule is finished a number stands at 0: draw nothing then. Phase 3 is closed.

First pull, build, the 16 tests, then the points in this order. Push after each one. There are no pauses any more: both chats work full time (owner, 2026-12-31).

**Where the numbers are** (`M` is the `Moment`, `S = M.State`): `S.Plan` (`HeistShow`, `Core/NRJobPlan.h`), `S.Front` (`FrontShow`, `NRJobFront.h`), `S.Drive.Hunt` (`HuntShow`, `NRHunt.h`), `M.Game.Day` (`DayShow`, `NRDay.h`), `M.Game.Scene` (`SceneShow`, `NRScenes.h`). Every number is explained beside its name. **New starts:** `-nrhour=12.5` sets the clock of the city, `-nrday` lets it run (a day of 12 hours in 8 minutes, a night in 16), `-nrscene=2` plays a cinematic sequence again and again (1 big target, 2 masks on, 3 safe opens, 4 first police car, 5 last car door, 6 home with the loot). With `-nrstart=roam`, `loud` or `look` as before. To see a number that is still 0, set it by hand in your own copy of the moment, never in the rules, and take it out again.

1. **Day and night: sky, sun, fog, lamps, signs, wet ground.** Reads `Day.Sun`, `Day.Lamps`, `Day.Signs` (each 0 to 1, never faster than 0.1 a second), `Day.Hour`, `Day.Part`. See it: `-nrstart=roam -nrhour=6` with `-nrday`, then 12.5, 18.5 and 22. Your own measurement counts: night 33.2 ms, noon 28.1, late dusk 35.1, no shadow of the sun while more than half of the lamps burn. The night keeps its approved brightness of 55 %. Four pictures from the same corner, with the milliseconds. It rains by day too; a grey city, no postcard.
2. **Moreau's by day.** `Day.Open` 1: shutter up, light on, sign "Open". 0: shut, the shutter down. The event `EOwn::StoreOpens` tells the change (Value 1 opens, 0 shuts). See it: `-nrhour=7.9 -nrday`, half a minute at the shop.
3. **Cinematic sequences: camera, light, looks.** Shots, length and the key are rules (`NRScenes.h`, the table in section 4 of the contract). Yours: `Flow::Camera`, a function called with the moment and the eye for each picture of a sequence, in which you may move, tilt and widen the eye, but never change the length; a light of its own for a face or the safe; depth of field; narrow black bars by `Scene.Blend`; the words `ScenePlans[Id].Words` as a subtitle; the ring of the held key by `Scene.Skip` with "Hold {use} to skip" from the first second. Hands and the rest of the screen vanish by `Scene.Blend`. See it: `-nrscene=1` to `6`. Look for a camera in a wall, his own missing head or mask, a jump at the beginning and the end. If a shot is bad, write the better numbers of the mark (right, ahead, up) into `PC_RUN_4.md`; the cloud puts them in.
4. **The wave and the call-out of a specialist.** `S.Front.Nerve` (0 to 1: at 1 they break and run) as one thin bar beside the wave. `S.Front.New` (its `EKind`), `NewX`, `NewY`, `NewIn`: 1.5 seconds before he may act, a mark at his place and his name, once, big enough to read in a fight: Gasser, Lineman, Marksman, Bulldog. `S.Front.Side` and `SideLeft`: "From the street", "From the alley", "From both sides". See it: `-nrstart=loud`, stay inside; from wave 2 on a specialist comes. These numbers are real already, except `SideLeft`.
5. **Sounds of the specialists, from what exists or made in code (no new ElevenLabs).** Event `EJobCue::SpecialComes`, first act `SpecialActs` (comes with POLICE). Each its own: gasser glass and breath in a mask, lineman tools on a belt, marksman one bolt and a glint, Bulldog heavy steps and plates. Music and shots 6 dB lower for 0.6 seconds, then back. Nobody may confuse two of them with closed eyes. All 23 new events stand in `NRSoundHear.h` under "no sound yet": take each out of there when it gets one.
6. **Looks of the specialists.** Known at 25 m at night by their outline alone: canister and mask, coil and hard hat, long rifle, wide plates. In front of the lamp of the shop and in front of the dark alley. One picture of each at 10 and 25 m.
7. **The hunt on the screen.** `Hunt.Stage` with the words `Hunts[]` ("They see you", "They lost you" and so on), and one bar `Hunt.Close` instead of the stars; how many are after him is still `Heat`. On the map the circle `SearchX`, `SearchY`, `SearchR`. `KnowsCar` 1: "They know this car". `Ring` above 0.35: "Surrounded. Break out or give up" with a bar. "Nobody is looking" and "Nearly lost them" never within five seconds of an arrest. See it: `-nrstart=roam`, take a car while an officer looks, drive off, stop out of sight: stage and bar are real already.
8. **Hiding places.** `Hunt.Hide` (`EHide`), `HideX`, `HideY`, `HideIn`, `HideCheck`; thirteen places in `Nooks[]`. Each needs something one believes he fits behind: crates, bins, a yard door, an awning, a deep doorway. Look at all thirteen in Unreal at their coordinates now and write down where nothing stands or a wall is in the way. Inside: a narrow view between things, breath, steps outside; `HideCheck` is the officer who comes nearer. The place shows only within 12 m and only while he is wanted.
9. **The way for the car and the shop that changes.** `S.Plan.Task` (`EStep`) with `StepTexts[]`, place `TaskX`, `TaskY`, seconds `TaskLeft`: shown before the goal. `S.Plan.Bar` 1 a van in the way, 2 a gate with a chain, `BarX`, `BarY`, `BarDone` 0 to 1 (the van rolls, the chain falls). Models: the delivery van exists; gate and chain are new. `S.Plan.Furs` 0 to 3 and `Lever` 0 or 1: rack and lever stand where the seed says; the places come from HEIST within this step, so build them so that they can be moved.
10. **Only staff.** `S.Plan.Staff` 1 with `StaffLeft`: "Staff only. Go back to the shop" and the seconds. The clerk points at the door.
11. **Try again and the bed.** A button "Try again, same night" beside "Try again" after a lost job: `Flow::Again()`, `Flow::bSameNight` says that it is possible. The bed in the hideout, when CITY has it (`ENear::Bed`): "Sleep until evening" and "Sleep until morning", a slow dark and the clock.
12. **Words for the new events.** The full list is in section 3 of the contract. Each needs an answer: a word, a sound or a picture. `NRScreenWords.h` counts `EGoal` and `EFact`; neither has grown.

13. **The Velvet Hour is not a night club.** The owner's rule: no night club in the game. Its front beside the shop has a canopy and a cocktail in neon. Make it a picture house (movie theater) of 1952 with the same body: a ticket window, two frames for posters of made-up films, "Velvet" as its name, and instead of the cocktail a sign that fits. Name in the files unchanged. After point 6, one picture by day and one at night.

14. **What the clock and the sequences need on the screen (built in the cloud, 2026-12-31).** Without these lines he does not see that he can go in by day or sleep.
    - **The code for this point is not on `main` yet.** It comes when the five parts are joined. To read the names already now, look at the branch `shift-wip-2026-12-31` (`git show origin/shift-wip-2026-12-31:Source/NickelRain/Game/NRGameMarks.h`); do not merge that branch, it is unfinished. Points 3 to 13 come first.
    - Prompt, in `NRScreenHud.h` where `ENear::Shop` says "Look Moreau's over": `Store` "Go in, as a customer"; `Bed` "Sleep until evening" when `M.Game.BedTo` is 20, else "Sleep until morning"; `Shut` with `ShutTill` -1 "Not while the police look for you"; otherwise he stands at the shop: before eight in the morning "Shut. Moreau's opens at eight", else "Closing. Come back after eight".
    - The event `EOwn::NotNow` (Value: the hour, or -1): the same words as a note, and a short dull sound.
    - The hour in a corner of the walk and of the map, from `M.Game.Day.Hour`.
    - Settings, page Play: a row `films`, "Cinematic sequences", with "Never", "Only the first time", "Always".
    - "Try again, same night": show it when `Flow::CanAgain()`, press calls `Flow::Again()`.
    - The map: draw what `nrg::MarksOf(M.Game, List)` in `Game/NRGameMarks.h` gives (shop by day and night, bed, his car, search circle, hiding places, van or gate in the way).
    - While `M.Game.Rolling()`: no prompt, no goal, no marks. While `M.Game.Visiting()`: no job card, "Use the door to leave".
    - The van that blocks the way is drawn already (car 10600). The chained gate, the bare switch on the shop wall and the new places of the furs are not: gate at (8.4, 14.2), two halves of 1.5 m, 2.2 m high, hinged at (8.4, 12.05) and (8.4, 16.35), `Plan.BarDone` 0 to 1 turns them along the walls; switch at (3.3, 6.0); furs as in `S.Plan.Furs`.
    - `NRSoundCheck.cpp`: "one side with two voices" counts wrongly. Lines `p_...` stand in the table under "sergeant" but are said by an ordinary policeman, with a mouth of his own. Count a line whose `Also` begins with "cop:" as the law, not as the horn.

15. **While the five parts are being joined (from 2026-12-31, 1:40 pm).** Points 1 to 13 are done, thank you: that was fast and good. The rules you wait for (point 14, hiding places, gate, furs, bed) come in one commit when the join is finished; pull whenever you begin something new. Until then, in this order:
    - **One piece for each kind of hiding place** (`ENook`: doorway, crates, dustbins, yard, awning): tall enough to hide a standing man of 1.8 m, against a wall, at most 2.2 m wide and 1.2 m deep, looks right from 2 m away. Tell the sizes in `Docs/PC_RUN_4.md`. The places get settled with the join: your table in point 8 has been handed on, with the six free spots.
    - **The gate at night:** a small lamp over it or a paler sign, so that he sees the chain from 10 m without the mark.
    - **The first four new guns of step 2, only their models and hands** (names and uses are approved, section on guns in `Docs/JOB_SPEC.md`): *Sparrow* pocket pistol, *Courier* army pistol with eight shots, *Doorman* sawn-off double barrel, *Canal* light carbine. Made by a script in Blender like the four that exist, shapes of our own from the time, no real maker's name or mark. Each with five separate pieces that can be changed later: barrel, sight, magazine (or shells), stock or grip, action. Grip points for both hands, and the way each one is loaded. Show each in the hands in the garage, one picture each from the hip and aimed. Do not put them into the rules or the shop yet: their numbers come with the contract of step 2.

16. **The workbench, seen from close by (from 2026-12-31, 2:45 pm), while you wait for the joined rules.** The four guns are very good. The owner approved: parts are bought in the city, but he fits them himself at the bench in the hideout. The look: `gunsmith_shop_1943` and `gunsmith_vise_1943` in `Docs/REFERENCES.md`, section "Fitting parts by hand at a workbench".
    - The bench in the garage: wood with oil stains, a vise, tools hanging on a board with their painted outlines, a lamp on an arm that lights the gun, small drawers, a mat.
    - A view from above at an angle when he works there: the gun lies on the mat or in the vise, his hands rest beside it, the five pieces lie loose around it. One move for each kind of piece (barrel, sight, magazine, stock or grip, action): old piece off, new one on, two to three seconds, always to be cut short. The new piece is then seen on the gun in his hands.
    - A small paper card beside the piece with one line for what it does and one for what it costs him (the plus and the minus). Words only as an example, the real ones come with the contract of step 2.
    - A start for testers (`nr.Bench courier barrel`), nothing in the rules. Two pictures: the bench as he walks up, and a piece going on.
    - **As soon as the commit with the joined rules is here, that goes first:** pull, build, the 16 tests, then point 14, the hiding places, and one look at everything in real play.

**Your question on point 2, the shutter:** yes, as you plan it. At night outside a job only the light out and the sign turned; the shutter only where the rules put one (`M.S.Shutter`).

**Day and night: very good work.** Headlights at noon belong to the Creative engineer (`NRTownCars.cpp`) and get done when the five parts are joined.

**To look at in Unreal, with a yes or a no and a picture:** the sun through windows and into the garage; lamps that burn at noon; the speed at late dusk, which is the dearest hour; a sequence in rain and in the shop; whether the call-out can be read in a fight; whether he knows without a map how close they are to losing him. Results into `Docs/PC_RUN_4.md` under "Phase 4, step 1".

## From the Creative engineer (2026-12-31, 6:15 pm): what the first testers found for your side

Your point 14, the plates and the sounds are on `main`. Please build `f2fa3f5` or newer, run the 14 tests, bring the plates and `SM_NeonCocktail` in again, make the town again, and write the result into `Docs/PC_RUN_4.md`. Then, still for step 1:

1. **A lost job says why.** Today nothing on the screen handles `JobLost`: the last 2.6 seconds are silent. A banner with the reason and one short hint. The reason comes into the rules with the repair now running (look for it in `JobResult`); until then use a fixed text and see it with `-nrstart=loud`, standing still in the front of the shop.
2. **"You are down"** says "Somebody is coming" even when nobody of the crew stands. Another line then: "Nobody is left standing."
3. **"Try again, same night"** is always shown. Only when `Flow::CanAgain()` is true.
4. **While `Flow::Rolling()` is true** (a cinematic sequence): no hands, no marks, no goal line.
5. **Eleven lines of the crew have no words yet:** CallingCar, PhoneRings, TheyBreak, LastPush, PutItThere, FromFront, FromAlley, VanInWay, GateInWay, WayIsFree, TwoSides. As text, two short choices each, in the voice of the one who says it. No new recordings.
6. **Bar of the wave's nerve:** it is full after 18 seconds while the wave cannot break before 30. The rules change with the repair; look at it again after that.
7. I move hiding place 10 under the hotel's canopy, and the prompt at your feet will win over "Take the car".

**After repair 1 of the rules (seven small points, thank you for `99d6dda`).** Pull, build, 14 tests, run `nr_town.py` again (hiding place 10 has moved and is no piece), then:
- **The reason of a lost job is in the rules now.** `nr::Losses[int(E.Value)]` for the event `JobLost`, or `Paper.R.Why` for the newspaper: `Head` for the banner, `Hint` for the line under it, `Paper` as the first sentence instead of "ended where it began". There are five reasons; your three fixed texts in `NRScreenHud.h` guess them from `Taken`. `Job::DownSay()` gives the line under "You are down", also when one of the others is just getting up or he has the trick with the second breath.
- **The bar of the wave's nerve:** full means it breaks now. Look at it again: does it read as "keep shooting, they are about to run"?
- **Gas in the second wave:** it comes in most of them now (before 3 to 8 in 100). Look whether one sees the canister fly and the cloud grow in the narrow shop, and whether there is a way out of it.
- **Hiding place 10** is now the corner beside the hotel steps (34.55, -19.75), under the edge of the canopy. From the front it is still open; tell me if it looks wrong at night.
- **Hide or take the car:** the nearer one gets the key, and `Hunt.Hide` is 0 when the car wins, so your prompt follows by itself.
- **Names on each other:** `NRScreenCheck.cpp` fails once with the new rules. At 1280x720 and text size 160 "fixes the drill" lies on "Marksman, 32 m": the name of the specialist (`NRScreenHud.h`, line 272) does not look for a free spot as the other signs do.
- **`NRHandsCheck.cpp`, line 45,** still expects 140 nodes and 145 clips and fails since the workbench came in. Please set the new numbers.
- **"Try again, same night"** brings back the shop's preparations of that night too. Nothing to do.

When this is done, "Phase 4, step 2" below: its first point for you, the bench out of `NRHands.cpp`, and the pieces for the four old guns need no rule from me.

## From the Creative engineer (2026-12-31, 9:30 pm)

- Your version of 9:16 pm is on `main`. Checked here: street, town, game content and solid all right. Screen, sound and people were run on your version of 8:50 pm and were right too.
- **One line of yours changed:** in `nr_town_looks.py` the bricks now read their place through `place(m)`, as the rain does. The bare node did not compile in shader code once before. Please build `M_TwnBrick` again and search the log for `Failed to compile Material`.
- `nr_town_check.py` links `Source` into its copy now, and the stand-in for Unreal knows the lamp with a shade and the new hair.
- The second repair of step 1 changes the rules again tonight (less waiting in a loud job, a marksman who shoots, when to leave, shorter chases, no rattling doors). It also moves nothing of yours. Hiding place 10 has moved, see below.
- **11 pm:** your crash repair and the mirror are on `main`. In `nr_hands.py` a variable `mark` hid the function `mark()`, so on a fresh project the bullet marks (`FX_Mark`) would have failed. It is called `recipe` now. Nothing to build again on your PC.
- **Midnight:** the seat of the truck is in, with your numbers, on both sides (`NRTrialView.h` and `NRHandsSums.h`). Please look at it once from the seat, and at the people who sit in the truck from outside (`NRPeopleShow.h` line 46 is unchanged and yours).
- **Midnight: hiding place 10 has moved.** It is now a dark doorway with its own model (`SM_Nook_Doorway`, 28.3, -19.68, flush with the wall of the hotel), no longer the corner under the canopy. Please stand the town up again and look at it at night: does it cover a real window or door of the hotel?
- Your three wishes of 0:52 (the eye rises on the ladder, "Climb" is still shown inside, `S.Mine` from getting in) are mine; they come after the third repair.
- Your questions of 1:42: `nr_town_check.py` passes here with the new lamps. The rules do not count on darkness in the yards: whether somebody sees him depends on distance, walls, his pace and the hiding places, so your light changes nothing there. The halls and the pier look great.
- Repair 3 of the hunt is in (`ed0edac`, only `Core/`, nothing to look at). The repair of the loud job follows. Please build both together then.
- **2:45 am, new work for you, before the split of step 2.** The bank and the power house are beautiful. The third repair of the loud job still needs a while here, so these points of "Phase 4, step 2" below are free **now**, because they are only models, light and place and need no rule: push after each, with one picture.
  1. **The three shops, as one sees them from the street** (point 5): hardware shop, gun seller's back door, scrapyard gate, at the places given there, each lit and shut. Put them where `nr_plan.py` can place them. Do **not** change `Art/district.py` yet: new places on the map change the recorded path, that comes with the split.
  2. **The bench split** (point 1, `NRHandsBench.cpp`), nothing to see, tests as before. `NRScreenShop.h` waits for the split.
  3. **The pile of money in the safe** in five sizes, dirty and clean told apart by shape (point 9, only the models and `nr.Pile 0..5`).
  4. **The garage in five steps** (point 11, models and light, `nr.Home 1..5`), every step under 33 ms.
  5. **Range targets, the parts on the car on the lift, the car wash** (points 12 and 13, only the models).
  Keep the guns' pieces you have; the rest of step 2 waits for the commit "the split of step 2".
- **3:55 am:** the three shops are on `main`, and they are exactly right, above all the hatch of the gun seller. `check_solid.py` now looks at the town twice, with the shops open and shut, and `check_doors.py` knows the hardware shop: both pass here. Hours and reach go into the rules with the split. Please go on with points 3 to 5 of the list of 2:45.
- **6:55 am, the next work.** All ten guns, the empty cases and the cafe are on `main`; the waitress who puts her hands up is the best thing of the night. In this order, push after each with one picture:
  1. **The loud job is here (8:10 am), please take it first.** Pull, build, 16 tests, then **one whole loud job from the door to the getaway with sound** (`-nrstart=loud`), and the questions of the next section. With it comes the chase repair: try `nr.Wanted 272` and walk crouched in a circle before a squad car; it must be over within a minute and a half. Your Comet is merged and beautiful. One question about it: in the lower right picture of `s40_comet_shut.jpg` the ring "Empty the till" lies on the table of the booth and not on the till. Is that only the direction he looks in, or does it point at the wrong place?
  2. The Comet stays **open all night**, as you built it at 7:05: the quiet robbery of the till needs the waitress there, and it is still robbed at night. My word about eleven is taken back; the rules get the hours with the split. The hotel, the newsstands and the words at the small robberies: **on `main`, very good**.
  3. **Parts to buy for the six new guns**, as the first four have them: for each at least another barrel, sight and grip, the Ridgeback its telescope. On the bench with `nr.Bench`.
  4. **Disguises for step 3, looks only:** watchman, telephone man, waiter, police officer. Each his sleeves and gloves in the first person, and a whole figure for the mirror and the others to see. `nr.Suit 0..4`.
  5. **The cells of the police station for step 4, looks only:** one place far outside the town, `nr.Cell 1`: three cells, a corridor, the sergeant's desk with the keys and the bail book, a bench, a high barred window with the street's light and rain, one loose thing in the wall that an eye can find. Write down the sizes; the rules take them over later.
  Not by you: the lamp before the bank's door (it is in the split, `Docs/PHASE4_STEP2.md`).
  After new pieces on walls please go on running `trial_check` and `game_check`, as you do now. Well found with the turned posters.
- To stand the town up again: `nr_game.run(('town',))` or `-ExecutePythonScript=nr_game.py`, not `nr_town.py`.

## From the Creative engineer (2027-01-01, late morning): repair 5, after the fourth testers

Only rules, nothing of yours was touched and nothing has to be built in Blender. Pull, build, the 16 tests, then look at these in the one whole loud job you play anyway:
- **The watchman is a hostage now.** Start quietly, strike them down, let it get loud, tie them up ("Tie up a hostage") and trade them ("Trade a hostage"), also with the telephone line cut. Traded people get up (`ECop::Leave`) and walk out through the door. Do they stand up cleanly from lying tied, and do their hands come free?
- **Three new reasons of a loss** (`ELoss::NoWatchman`, `HeldOut`, `AllTraded`), taken by number like the others. Does the longest hint fit at the largest size?
- **A partner on the floor comes before the car:** "Help your partner up" stays, also while the van is in the way.

**Answers to your notes of 9:25 am.** Three whole jobs in the real game, 51 parts and five disguises: very good work. What follows from it:
- *A squad car before him:* `X.AddCar(nr::EAuto::Squad, Place, Yaw, nr::EDriver::Police)` on the `nr::Drive& X` you already have at `nr.Wanted` (`NRScreen.cpp`, about line 496) puts one there. Set `X.bDispatch = false` as well, then no others come and nobody on foot arrests him before the circle begins (`Tests/hunt_tests.cpp` lines 23 and 54 do it like that). With a second number: that many metres ahead of his car on the road.
- *"Keep them in the shop" for 1.2 s after a trade:* repaired. Whoever was traded (`Civ::bSent`) is not called back, and a shout does not hold them.
- *His driver stands or creeps on the way home:* the agent who works on the way home has it. If you see it again, write down the place on the map and what stands before the car.
- *`bScoped` for the Ridgeback:* comes with the rules of the new guns (step 5, the gun itself), not before.
- *The waiter's apron:* the two ends of the bow hang down in the middle of the lap and look wrong there. Tie it at the back, or put the knot at the hip.
- *Still to see:* the two patrolmen who watch in the pauses, and watchman against policeman by night in Canal Street. If they cannot be told apart there, give the watchman's lantern a light.

**To your notes up to 1:13 pm (shop page, garage in five steps, vests, page after a job, the crew in the Comet).** All merged, and they are the best pictures so far. Your five wishes to HOME and those about the page after a job are with the agent who joins step 2; he brings your pages and the rules together, so please change `NRScreenShop.h`, `NRScreenAfter*` and the counter part of `NRScreen.cpp` only for real faults until "step 2 is joined" stands here. Meanwhile:
1. **The last look at step 1** (this version, build it once): a loud job to the end and the drive home. New and never seen in Unreal: danger money on the screen and in the newspaper ("You broke them", `WaveBroken`); "One car is after you..." when you leave; partners who fire from the car (now only those who are aboard, faster); `CrewRuns`, when the car is lost the partners run with the bags (they are not drawn yet: two or three figures who run off in different directions for a few seconds would be enough); the newspaper "Caught, but paid"; the new reason `nr.Lost 15` "The captain was waiting for you". When all this is seen, step 1 is closed.
2. Then the list of step 3 (`Docs/PHASE4_STEP3.md` section 12, row GD): the looks that need no rules: what belongs on the pin board, the camera, the two stores to rob. New rules for it (`NRSpy.h`, `NRDress.h`, `NRStreets.h`, `NRStores.h`, `NRChance.h`) are being written now.
   Ackerly is merged and looks splendid. `STEP3` in `Art/district.py` stays False until the rules shut both doors at night; that comes with step 3, whose first rules stand in `Core/` since 2:00 pm (`NRStores.h` has hours and goods of both new stores; nothing uses them yet, please do not wire them yourself). The newsstand moves four metres west at the same time. Canal Hardware as a real room: yes, go on; a passage 4 m wide to its back door, like `Stores[]` says.
3. Sounds and words for `PocketFull` and `PocketEmpty`; a partner's name lies over "Hold on, they have you." while he is down.

**To your notes of 11:10 am.** All merged. The page of the counters is the best screen of the game, and the chase before a squad car is proven: thank you. **"The split of step 2" is on `main` now**: `M.Game.Purse`, `M.Game.Desk`, `S.Fit`, `S.Vest`, `S.Slot2` and the price tables exist, and `Docs/PHASE4_STEP2.md` section 7 lists at its end what came. Values stay 0 until the builders have filled them, so:
1. Connect `NRScreenShop.h` to `M.Game.Desk` and give it keys, mouse and controller. What your `struct Goods` needs of each `Offer` is a fixed task for the builders (HOME and MONEY); keep `Sample()` until the numbers come.
2. New guns show wrongly or not at all in places that still know four: `NRScreenHud.h`, `NRScreenMenu.h`, `NRScreenWords.h`, `NRFxSums.h`, `NRPeople.cpp`. Names and numbers come from `Def(EGun)` and `GunFrom(int)` in `Core/NRGuns.h`.
3. Then your list "Phase 4, step 2" below, from point 2 on.
4. The silhouette of the Courier on its card is a plain block: let the picture come from the real model, as with the others.

**To your notes of 10:05 am (cells, lantern).** Both are in `main`. The cell is the best room so far, and the lantern solves the question of the night. The rule takes it over: by night the lantern is what people know the watchman by.

**What comes next for you, in this order:**
1. Pull this version, build, the 16 tests, and look at the three points of repair 5 above.
2. The chase before a squad car, with the help named above.
3. **You may begin step 2 now with what needs no new rules:** point 1 of its list (the bench out of `NRHands.cpp` into `NRHandsBench.cpp`, a new `NRScreenShop.h`), then the looks of the three shops (gun seller's back room, hardware shop, scrapyard) where their rooms exist. The split of the lead is being made at this moment; it comes onto `main` under the name "the split of step 2", and then the numbers in `M.Game.Purse`, `M.Game.Desk` and `S.Fit` exist.
4. In between, when something builds: the waiter's apron, rain before the window of the cell (drops and streaks on the glass are seen more easily than falling rain).

## From the Creative engineer (2027-01-01): repair 3 of the loud job is in

Pull, build, the **16** tests (two have been added since the 14 of the older lists). Nothing to build again in Blender or in the town. None of it has run in Unreal yet. Please look at these and write yes or no into `Docs/PC_RUN_4.md`:
- **People in the loud start** (`-nrstart=loud`): the clerk and two or more customers stand in the shut shop. Do they stand on the floor and not in a counter, and does one see them through the window?
- **Two new small steps:** "Keep them in the shop" (with the key of `{shout}`) and "Trade a hostage" (`EStep::Shout`, `EStep::Swap`), and "Tie up a hostage" instead of "Tie up a customer". Do the texts fit at the largest size? Is the key filled in?
- **The sign stays** at least a second and mostly two and a half. Does it feel calm now, or late?
- **Six new reasons of a loss** (`ELoss`, texts in `Losses`): banner and newspaper take them by number. Does the longest hint fit?
- **One line of yours was changed**, `NRScreenHud.h`, where the step is written: "It moves" only for van and gate while they move.
- **The telephone** rings only when a trade is possible, and once more in the last push. Does one hear it in the fight?
- **Two patrolmen step out** in the pauses and watch the shop without shooting. Do they look as if they watch, and not as if they were stuck?
- **The marksman** shoots through the window when he sees nobody for 6 s. Glint, shot and glass: does one understand what happened?
- **The safe is filmed** in a loud job only when no policeman is within 15 m.
- **"Somebody on the street sees the mask"** is not said in the loud start: at text size 160 it lay on the banner "Moreau's Loans".

## From the Creative engineer (2027-01-01): repair 2 of the rules is in

Pull, build, the 14 tests. Nothing to build again in Blender or in the town. None of it has run in Unreal yet, so please look at these and write yes or no into `Docs/PC_RUN_4.md`:
- **Two new small steps before the goal:** "Tie up a customer" and "Patch yourself up" (`EStep::TieUp`, `EStep::Patch`, words in `StepTexts`). Your card shows them by itself. Does the text fit at the largest text size?
- **The marker moves now.** With the drill running it goes round three places in the shop, a new one every 25 s. Near the car it points at the policeman who holds the car up. Does it glide or jump?
- **The marksman** comes early in wave 3 and looks at the shop, the window or the car. Does one see the glint and his name in time to take cover?
- **Pause between waves:** 20 s, also after a broken wave. If a word or sound of yours promises a longer rest, take it out.
- **The last push** can begin before the page is his, when the drill is nearly through. Does the "Get in the car" moment stand out?
- **Your mirror and its camera** are only checked here as text: the pretended headers do not know `FEngineShowFlags` and `RTF_RGBA16f`.
- Screen and hands checks that were red after repair 1 are green with your latest version. Thank you.

## Phase 4, step 2: money and the climb

**Starts only after the points of step 1 (above, and the list "the five parts are joined" at the end of this file) are done and the lead's commit "the split of step 2" is on `main`.** The whole contract is `Docs/PHASE4_STEP2.md`; read its sections 3 to 6 and 9 first. All new names and empty blocks come with that commit, so everything below compiles and can be seen before its rule is finished: a number stays 0 until then, and the test commands named here are yours to add in your own files. Push after each point.

**Where the numbers are:** `M.Game.Purse` (`PurseShow`: money, tin, name, rank, bond, goals), `M.Game.Desk` (the open page and its `Offers`), `S.Fit[5]`, `S.Vest`, `S.Slot2`, `S.Drive.CarParts`, `S.Drive.Carried`. Prices, names and card texts come from `Core/NRMoney.h`, `NRParts.h`, `NRClimb.h`: never write one of them a second time.

1. **Split first, no change to look at:** the bench out of `NRHands.cpp` into `NRHandsBench.cpp`; a new `NRScreenShop.h` for all pages of this step. See it: the 14 tests as before.
2. **The bench from the rules.** `Desk.Kind` = `EDesk::Bench` opens your view; `Desk.Bench.Gun`, `Slot`, `Kind`, `T` say which gun, which place (your order: barrel 0, sight 1, magazine 2, grip 3, action 4), which piece (0 old, 1, 2) and the second of the move (0 to 2.9). The rules hold still the feet, the shot and the look, and cut it short with E or the left button. The piece counts from the event `EOwn::Fitted` at 2.42 s. The card shows `Plus` and `Minus` of `nr::PartSays(gun, slot, kind)`, at most 24 letters each, and beside it six old and new numbers from the `Offer`. See it: `nr.Bench courier barrel`.
3. **What is fitted is seen,** in the hands, on the bench and in the picture of the gun: `S.Fit[slot]` for the gun in his hands. A silencer also changes the sound of the shot (from what exists, 9 dB lower, no crack). The flash of the Courier with the long barrel is still 45 mm too far back. See it: `nr.Fit courier 1 0 2 0 1`, five numbers.
4. **Pieces to model,** in this order; when one is finished tell the number, and the lead sets its bit in `PartReady`, then it is for sale: (a) the first new pieces of the Canal, whose stock must lie on the mat; (b) the second pieces of the four new guns: silencer for Sparrow, Courier, Canal, short barrel for the Doorman, fine sight, quick magazine, slim grip, heavy action; (c) the Alderman made of five pieces with both kinds, because he begins with it; (d) Harbor, Riveter, Longshore the same way. The Doorman loads in 2.0 s now instead of 2.4: look whether the hands still read well.
5. **The three shops.** Not a room: an open door with a counter in it, a man behind it and his goods, lit when open, a shut leaf when not. *Hardware shop:* cafe house at (-68.94, -20.2), its door lies back 0.78 m at x -66.54; the card `SM_Shut_Cafe` must go there; a sign of its own over the window, tools and stocks behind the glass. *Gun seller:* back door 1.1 x 2.3 m at (-64.94, -56.44) in the alley behind Cannery Street; a hatch in the door, a weak lamp, a crate as a counter, no sign. *Scrapyard:* the gate of the garage at (62.94, -44.32), 4.8 m wide, middle at y -41.32; half open, a heap of parts, plates against the wall, a board. The names on the boards are free, only no real brand. The places `shop_tools`, `shop_guns`, `shop_scrap`, `shop_wash` go into `Art/district.py` (`pl(...)`, kind 9) at the points of the contract, section 6. Hours: `CityClock::Open(EStore::Hardware)` and so on. See it: `-nrstart=roam -nrhour=12 -nrday` and `-nrhour=22`. `Tools/check_doors.py` has to know the hardware shop as open: tell the lead.
6. **The pages** (`NRScreenShop.h`): one page for all, from `Desk.Offers`: name, plus and minus in words, six numbers old and new side by side (better green, worse red, both also with an arrow), price with a mark for dirty or clean, and the reason when it cannot be had (`TooDear`, `NeedsRank`, `NeedsUse`, `NeedsGun`, `NotReady`). Mouse, arrows and controller as in the menus; Escape leaves. A purchase needs one press, not two. See it: `nr.Desk guns`, with offers of your own until `Shop` fills them.
7. **Prompts at the 17 places** from `ENear`: "Work at the bench", "Try a gun", "Work on the car", "Take your kit", "Choose a mask", "Plan a job", "Open the safe", "Turn on the radio", "Talk to Dot" and so on. `EOwn::HomePlace` tells the change.
8. **The page after a job** (`EDesk::After`) before or on the newspaper: money dirty and clean, costs, the split as three buttons (generous, fair, greedy), name with a bar from `RankFrom` to `RankTo` and the line of `RankOpens`, three goals, bond of the three, "new in the city". It must be readable in ten seconds and passed with one key. See it: `nr.Desk after`.
9. **Money in play.** `S.Drive.Carried` small in the corner of the walk, only while it is more than 0; `EOwn::MoneyIn` counts up with the sound of notes, `MoneyLost` drops it. In the safe a pile in five sizes from `Purse.Dirty + Purse.Clean`: under 100, 500, 1,500, 4,000, more. Dirty and clean must be told apart without colour alone: two words, two shapes.
10. **Rank, goal, bond, gift:** `RankUp`, `HalfRank`, `GoalDone`, `BondUp`, `BondLow`, `Gift`: rank is the big moment (its own card and a swell of music that exists), the others one line each, never in a fight: they wait for the page.
11. **The garage in five steps** by `Purse.Home`: 1 as it is, 2 light and a stove, 3 hoist and shelves, 4 radio corner and trophies, 5 everything polished and the fourth car stand. The sequence `EScene::HomeGrows` shows what is new. Watch the speed: not slower than 33 ms at any step. See it: `nr.Home 3`.
12. **The range:** three targets at 6, 9 and 12 m that fall and stand up, a slate with hits, rounds a minute and spread from `Desk.Offers[0]`; event `RangeHit`. **The lift:** the car stands on it while `EDesk::Lift` is open, and the parts of `CarParts` are seen on the car: other tyres, plates before the lamps and doors, a bigger boot, two pipes. **The shelves:** `S.Vest` on the body where he sees himself.
13. **The car wash** behind the garage, in the yard x -73 to -51, y 22 to 32: a shed, a hose, a board; dark until `Purse.Business` says it is his. The cafe he can buy is the Comet: a small photograph of the crew on its wall is enough.
14. **On the map:** the shops once found (`ShopFound`), with open or shut and the hour.
15. **Sounds,** only from what exists or made in code: bell of a shop door, notes, coins, a wrench for `Fitted`, a dull knock for `Locked` and `TooDear`. The new lines of the crew are text without a voice.

In `Docs/PC_RUN_4.md` for each point: seen or not seen, one picture, and what the numbers of the contract look like from close by. What cannot be drawn in this step, say it early: the shops open without it.

## Before that, 4:00 am (done)

**His own car waits for him now (repair 9, `HisCar` in `NRDrive.h`).** Well found. The car he drove last stays where he left it, however far he goes, until he takes another one or it is wrecked. Finish the run with the shots at the crossing first and push it. Then pull, build, 14 tests, and once more: park in the lane, rob the cafe till, walk back: is the car there? That is the last look phase 3 needs.

## First, 2026-12-31, 3:15 am

**Repair 8 is on `pc-run-3`** (your two officers in one place, `PROGRESS.md`; the recorded path is written again, so `SameKeys` compares). Finish the ten minutes at the crossing first, with whatever version you have; then pull, build, 14 tests, and one more arrest: the second officer steps to his side and stands at least 60 cm from the first. One picture. Push after each of the two.

**After that phase 3 is closed and phase 4, step 1 begins.** Its contract writes your part into this file under "Phase 4, step 1": pull every half hour until it is there. Until then, without building anything new for the game: read `Docs/PHASE4.md`, `Docs/JOB_SPEC.md` section 16 and `Docs/REFERENCES.md`, and measure what the sky and the sun cost at noon, at dusk and at night at 1920 x 1080 in a copy of the map that is not pushed, so that day and night start from numbers.

Seen in your new picture, small: "Nobody is looking" stands top right while he is arrested. Do not say it (nor "nearly lost them") within five seconds of an arrest; it is yours, `NRScreenHud.h`. The officer at his side, who still came as near as 63 cm, takes a step back to about 1.1 m in the next version.

## Before that, 2:25 am

**Take the version of 2:40 am or later (with `Settled()` in `NRDrive.h`); in the one of 2:25 E can put him out of the getaway car right after boarding.** **Repair 7 is on `pc-run-3`: the police car after a chase, the arrest, the E key** (what you found; details in `PROGRESS.md`). Pull, build, 14 tests, then:
1. Ten minutes at the crossing once more, the car stolen in somebody's sight. Do the officers walk back and get in, does the police car drive off, does anybody stand longer than two minutes?
2. One arrest on foot: does he stand still, does the officer stop about a metre away, how much of the picture does the face fill?
3. E held for three seconds in the car: he gets out and stays out.
Two pictures, results into `Docs/PC_RUN_4.md`, push at once. **When these three are right, phase 3 has nothing left for you** except what needs the owner's ears.

## Before that, 1:15 am (done)

**New on `pc-run-3`: the crossing no longer locks up when his car stands in front of the shop** (`NRDrive.h`, repair 6 in `PROGRESS.md`). Pull, build, run the 14 tests. Then leave the getaway car in the lane in front of the pawnshop, stand on the pavement and watch the crossing of Canal Street and Union Avenue for ten minutes: does a driver stand longer than two minutes, do they shunt and turn like people, does the picture stay smooth while one looks for his way out? Write it into `Docs/PC_RUN_4.md` with two pictures and push at once: **this is the last thing phase 3 waits for.** Shifts of both chats are the same: 1:00 to 6:00 am, then 11:00 am to 4:00 pm Eastern.

## Your list, to close phase 3

1. **What you saw yourself in run 3:** loose rods in the steering wheel, the dark thing before the number plate, the mirror light on MASKS, KIT, RADIO and WORKBENCH, the two marks that run into each other, "Patrolmen on the way" that stays too long, the board on Union Avenue behind the street name. Each looked at in the game after the repair.
2. **What run 3 did not look at:** points 3, 4, 9, 10, 13 and 14 of `Docs/PC_RUN_3.md`. Points 5 and 15 need the owner's ears and hands: ask them once to play a loud job.
3. **Phase 2 in Unreal.** It was judged in the browser. Go through its gate in `Docs/WORLDFORGE.md` in the real game: walk, run, jump, crouch, lean, climb, get in and out, drive, brake, camera near walls. Right, wrong or not looked at, with numbers.
4. **Speed.** Find the three dearest things at 1920 x 1080 with `-Measure` and `stat gpu`, in the shop and in the garage, and make them cheaper where nobody can see it. Goal: 30 pictures per second.
5. **The new version with the traffic repaired** (it comes onto `pc-run-3` when it is tested): build it and watch the crossing at Canal Street and Quay Road from the garage for ten minutes. Does a car stand longer than a minute?
6. **Report** `Docs/PC_RUN_4.md` in the form of `Docs/PC_RUN_3.md`, new pictures in `Docs/pc_pictures/phase3/`, commit, push, and tell the owner in plain words.

**Points 1, 3, 4 and 6 are done (`Docs/PC_RUN_4.md`): well done, taken into `main`. While point 5 waits for the traffic, in this order:**

**The repaired traffic and bags are on `pc-run-3` now, so point 5 comes first.** Build, run the 14 tests, watch the crossing at Canal Street and Quay Road for ten minutes, and see how people walk round standing cars. Then:

- **A line for the lost bags in the newspaper.** `JobResult::Lost` (`Core/NRJobTypes.h`) holds how many bags did not come home; the number that came home is already right. Draw the line in `NRScreenMenu.h`, only when it is more than none, with a picture.

7. (done, `93a5c08`) **Boards on Foundry Road.** The tester on foot could not read at once where to go: at Foundry Road with Cannery Street and with Chandler Street no board names a destination, there are only street names and far lights (`Tools/check_ways.py` notes the same for all their corners except Chandler south west). Boards in the manner of the others, readable within a second from each corner a driver comes from. `check_ways.py` must pass, then a picture from each corner in the game.
8. (done, `93a5c08`) **The Moreau's board at Cannery Street and Railway Avenue** is partly covered by the signal and the street plate. Free it.
9. (done, `13d0527`) **Hands.** They are the weakest thing now, and always in view. On the wheel they lie flat: let the fingers close round it. Then the glove itself: knuckles, seams, a cuff. No slower than now.
10. **Measure what is left:** Railway Avenue, the square, a fight on the street, and the quality settings low and high.
11. **The awnings of the hotels** (point 9 of run 3, the rest of it).
12. **Trial for phase 4, in a map of its own and not in the game:** can sky, fog, wet ground and lamps go from night through a grey morning to day and back at 30 pictures per second on this PC? The owner wants day and night (`Docs/JOB_SPEC.md` section 16). Write down what it costs and how you would do it, with three pictures. The approved brightness of the night (55 %) stays.

Meanwhile the Creative engineer repairs the traffic that seizes up, the bags that are counted wrong and what the tester on foot found, and runs the last test round.

## From the Creative engineer (2026-12-30, evening)

The rest of repair 4 is on `main` too (rules only, no model or material changed). When you build for point 5, look at two things more:

- In the shop in opening hours, mask off, wait until it closes. Do the customers leave one after the other, and does the shutter come down behind the last one?
- Stand between two cars that wait at the light, shut in on all sides: after a second he squeezes past them sideways. Does an arm or the eye go into a car?

## From the Creative engineer (2026-12-30, 7:45 pm Eastern): the last repairs, please build and look

On `main` since `4be2ca7` and `38aead6` (rules, the camera, the list of shapes; no model or material changed). First the 14 tests, then with your keys script:

- Loud, on foot, stand behind a parked car with two officers on the other side. Do they come round, one from each side, and does it look like people running?
- Leave your car in Canal Street and wait at the shop door for five minutes. Do drivers pass it or turn round, and do two cars ever slide into each other?
- Get out beside a parked van and in again, view on the van: is it ever cut open?
- Stand in the shop's doorway at closing time, mask off. Moreau should show you out and shut the door. Then once locked in inside, mask off: E at the front door lets you out within 25 seconds.
- Run up and climb the sill of the Comet cafe: does the view go into a post between the windows?
- Run and slide into a wall: he stops at once.

## From the Creative engineer (2026-12-31, afternoon): the five parts are joined

Everything of phase 4, step 1 is on `main`. Merge `main` into `pc-run-3`, make the town again, build, run the 14 tests. Then point 14 (its code is here now) and this list. What only you can see stands in `Docs/UNREAL_GAME.md`, "Added when the five parts were joined".

1. **Hiding places.** Your pieces stand at their real spots: `nr_plan.py` reads them from `Core/NRNooks.h`. Three spots moved because a truck or a wall was there; "Doorway" is not used, and the awning is the one of the hotel. To move one, tell me the number; a change there moves rule and piece together.
2. **I changed files of yours:** `NRScreenFilm.h` (your correction of the height for the last car door is gone, the rules have the right numbers now), `Content/Python/nr_plan.py` (`nooks()`), and `Tools/unreal_api.json` knows `MeshNaniteSettings`, which `nr_town.py` uses.
3. **Is it drawn where the rules have it?** The van in the way, the chained gate, the four pairs of places for the furs, the second lever on the right wall of the shop (`S.Plan`).
4. **Events that need their own voice or sound:** `PoliceCalled` with Who 200 or more is an officer at the call box (Value 0 begins, 1 done). `SquadTurns` Value 2 is both sides. `WayBlocked` and `WayClear` with Value 3: police hold the place of the car. `SpecialActs`: the first act of a specialist. `Surrounded` with Value about 1.5 is a hand on him, about 6 is the ring round him: two sounds. `OfficerFires` in the city now comes much more often.
5. **Heights:** `Breach` and `GlassSmash` can come at 3 to 3.4 m (skylight), policemen can stand at 4.2 m (roof).
6. **The first minute is faster:** police after about 16 s, the first cars after 35 s, the first wave after 47 s. Voices and music have to follow that.
7. **When all four lie, one of the crew gets up** (`MateUp`): a line and a small swell in the music, it is the best moment of a bad job.
8. **Small:** every number plate reads "SM 4471" (`Art/kit/vehicles.py`). The camera behind the car beside a parked van in a chase.

## Phase 4, step 3: the city between the jobs

**Starts only when the points of step 2 (above, "Phase 4, step 2") are done, unless the lead says otherwise.** This is what the Game designer can already model and show before the rules exist. The whole contract is `Docs/PHASE4_STEP3.md`; read its sections 3, 4, 7, 8 and 11 first. Places are in metres, x east, y north. The test commands named here are yours to add in your own files; until the lead's commit "the split of step 3" is on `main` they show things with numbers of your own. Names on boards are free, only no real brand. No new bought sounds. Push after each point.

**Changed by the lead:** the hardware store and Ackerly's are real rooms he walks into, like the Comet, about 8 x 7 m (last paragraph of the contract). For these two read points 1 and 2 as: the room itself with counter, shelves and goods that can go one by one, the shop window one looks out of, and the back door that leads into it.

1. **Two new stores,** built like the hardware shop: an open door, a counter in it, a keeper behind it, goods, a shut leaf at night. *Ackerly, Coats and Furs:* house at (24, -20.2), 13 m wide, he stands at (26.4, -19.2) and looks at the house; beside the door a shop window about 3.5 m wide and 2.2 m high with three figures in coats, a fur on a stand, a round mirror; Mrs. Ackerly, about 50. *Halloran Radio and Camera:* house at (26, 48.24), 10 m wide, its front on Chandler Street, he stands at (28.4, 49.4); window with six radio sets, one lit dial, cameras on a step; Halloran and a boy. Both 9 to 19. Points into `Art/district.py` as `shop_coats`, `shop_radio`, kind 9. See it: `-nrstart=roam -nrhour=12 -nrday` and `-nrhour=22`.
2. **Four back doors with a store room** 1.2 m deep behind them, seen from the doorway: hardware (-66.5, -33.2), Ackerly (26.4, -33.2), Halloran (28.4, 35.2), and the side gate of Low Tide Salvage (69, -36.4). He stands at these points; the door 1.0 x 2.1 m in the wall in front of him, three states: shut, pried (splinters at the lock), open. Shelves with exactly four pieces that go one by one: till and three boxes; four furs on hooks; four radio sets, .45 x .30 x .25; four car parts. Over each door a window that lights up; at Halloran's a bell above the door and its wire left of it at 1.4 m. See it: `nr.Back coats 2`, second number: how many pieces are gone.
3. **The dog of the salvage yard:** lies, lifts its head, stands, barks, eats, sleeps; shoulder about .6 m high, on a chain of 4 m. And a sausage in paper in his left hand. See it: `nr.Dog 0..5` at (67, -36).
4. **The ticket box of the movie theater,** (13.7, -1.2): a cashier behind glass who sells, looks up, and counts with her back to the street; a till drawer seen from the side; a queue of up to three, 1 m apart, along the front; the board with the two shows, 20 and 22. See it: `nr.Box 0..2`.
5. **The second newsstand** (66.34, -30.8) like the first: newsman, customer, boards shut after one at night, pried board. He stands at (66.34, -32.0). See it: `nr.At` there, `-nrhour=21` and `=2`.
6. **The camera in his hands,** small, folding, of the year 1952: take out .5 s, before the eye .25 s, press, turn the film .8 s, away. Through it: a frame of 4 to 3 with soft dark corners, a small ring in the middle that fills, the number of pictures left, a white blink of a flash only on the screen. The picture he took as a card 9 x 7 cm with a white edge, made from a real picture of the game at that moment, 256 x 192 is enough. Look first whether that costs less than 2 ms; if not, a drawn card for each of the twelve facts. See it: `nr.Camera 1`.
7. **The telephone tap:** a small grey box, .12 x .08 x .05, two clips, on the wall behind Moreau's at (-2.6, 12.0), 1.5 m high, with a wire to the pipe there; 5 s of hands. In the booth he takes the receiver and listens (the picture exists in parts: look what can be used again). The second place, (86.6, -33.3) behind the bank, only the empty hook. See it: `nr.Tap 0..1`.
8. **The pin board** over the planning table, 1.6 x 1.0 m, in the new `NRScreenBoard.h`: twelve places for photographs or notes, five red pins, strings between two pins, nights left as small strokes, one line below ("With this: ..."). Empty it must look right too, with one newspaper cutting. Readable from the table without going nearer, also at 1280 x 720. See it: `nr.Board 2071`, bits of the facts.
9. **Five dresses,** `nr.Suit 0..5`: own coat, second coat (another colour and hat, to be told apart at 15 m), waiter (white jacket, apron, tray), telephone man (overall, cap, tool bag big enough for the Typist), watchman (dark coat, cap, lantern), police officer (without a real badge). Each on the crew's figures, in first person the sleeves, on the mask wall a hook with the thing itself. The numbers stay as in your list: 0 own coat, 1 watchman, 2 telephone man, 3 waiter, 4 police officer; new is 5, the second coat. Say early if the watchman cannot be told from an officer at 10 m.
10. **Doubt in a face:** somebody who suspects him turns head, then body, then takes a step; a half and a full circle over his head in the style of the warning that exists. The officer who stares, then follows with a hand at the belt. See it: `nr.Doubt 0..3`.
11. **Hot streets, seen without a number:** a squad car at the curb without lights, two officers side by side, notices on lamp posts (A3, 1.7 m high, no face of a real person), shutters of the small places half or fully down. Shown in Canal Street by the hotel, x -17 to 42. On the map three shades with one, two, three strokes. See it: `nr.Heat 5 60`, street and heat.
12. **Three buyers:** Mrs. Pell on the bench on the square, he stands before her at (69.54, -24.2), big hat, handbag, a magnifying glass; Captain Rourke at (-99.3, -16.0), short coat, pipe; Otto at the stage door in the alley (13.7, 13.4), tape measure round his neck, a rack of costumes, a lamp over the door. One movement each: looks at the piece, nods, shakes the head, counts notes. See it: `nr.Buyer 0..2`.
13. **Small scenes for chance,** from people and cars you have: a hood that opens and steam, a man who pushes a car, a crate that falls and breaks, a purse on the pavement, a man who sways, an envelope, two drivers who quarrel, an officer with a cup in the Comet, a boy with papers, a tow truck (a new body on the delivery truck, hook and chain, 6.5 m long at most). See it: `nr.Chance 0..11`.
14. **The living street:** from 18 to 1 people in pairs who stop at windows, a small crowd that comes out of theater, Comet and hotel. First measure at 1920 x 1080, medium, with 24, 30 and 36 people in Canal Street at 21 o'clock, and write the three numbers down. Not slower than 35 ms; the number that holds is the limit for the rules.
15. **Pieces for the three guns** Night Owl, Magistrate, Typist, in the order of step 2's list: first sight 1, grip 1, magazine 1, then the others. The Night Owl has no silencer to buy, it is built in. If one shot of the Typist can move in .09 s instead of .13, say so: then it may fire faster.
16. **Hiding places** now also serve to change and to leave money: a hand that pushes a wrapped parcel, .25 x .15, behind crates, bins or into the doorway, and takes it back. See it: `nr.Nook 3`, then `nr.Stash 1`.

In `Docs/PC_RUN_4.md` for each point: seen or not seen, one picture, what it costs in ms where it is on screen for long. What cannot be drawn in this step, say it early: the rules work without 3, 6 (the real photograph), 13 and 16.
