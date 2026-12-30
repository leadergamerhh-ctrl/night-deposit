# What the Game designer does next

Owner's order (2026-12-30): "Both chats build" (`CLAUDE.md` rule 17). This list replaces the older ones. Work through it in the shifts the owner gave you.

**Rules.** Branch `pc-run-3`, small commits, push often. `Tools/setup.ps1` stays unchanged without the owner's yes. Never force-push, nothing onto `main`. No personal names or paths in files, `AndroidFileServerRuntimeSettings` stays out. Stop only programs you started. No browser game (rule 16). Nothing new in the game before phase 4 (rule 15). Install nothing without asking. If a step fails twice for the same reason, write it down and go on. The PC has little memory: few helpers at once, `-Jobs 2`.

**All the time.** Work by `Docs/WORLDFORGE.md` and keep your section of the report fresh (`Docs/PC_REPORT.md`). The 30-minute updates for the owner come from the Creative engineer; push often so that they are true. After each step `git fetch`: if there is a new version on `pc-run-3`, pull, build, run the 14 tests.

## Whose files

| Creative engineer, in the cloud | Game designer, on the PC |
|---|---|
| `Source/NickelRain/Core/`, `Tests/`, `Source/NickelRain/Game/NRGame*`, `NRTownCars.cpp`, everything in `Docs/` that is not named on the right | `Source/NickelRain/Game/NRScreen*`, `NRHands*`, `NRFx*`, `Art/`, `Content/Python/`, `Config/`, `Docs/PC_RUN_4.md`, `Docs/pc_pictures/`, `Docs/report/unreal.json` |

A fault in a file of the other side: write it down in `Docs/PC_RUN_4.md` under "For the Creative engineer", with what you saw and where, and push. Small and urgent, because the game does not start without it: repair it yourself and write that down too.

## Your list, to close phase 3

1. **What you saw yourself in run 3:** loose rods in the steering wheel, the dark thing before the number plate, the mirror light on MASKS, KIT, RADIO and WORKBENCH, the two marks that run into each other, "Patrolmen on the way" that stays too long, the board on Union Avenue behind the street name. Each looked at in the game after the repair.
2. **What run 3 did not look at:** points 3, 4, 9, 10, 13 and 14 of `Docs/PC_RUN_3.md`. Points 5 and 15 need the owner's ears and hands: ask them once to play a loud job.
3. **Phase 2 in Unreal.** It was judged in the browser. Go through its gate in `Docs/WORLDFORGE.md` in the real game: walk, run, jump, crouch, lean, climb, get in and out, drive, brake, camera near walls. Right, wrong or not looked at, with numbers.
4. **Speed.** Find the three dearest things at 1920 x 1080 with `-Measure` and `stat gpu`, in the shop and in the garage, and make them cheaper where nobody can see it. Goal: 30 pictures per second.
5. **The new version with the traffic repaired** (it comes onto `pc-run-3` when it is tested): build it and watch the crossing at Canal Street and Quay Road from the garage for ten minutes. Does a car stand longer than a minute?
6. **Report** `Docs/PC_RUN_4.md` in the form of `Docs/PC_RUN_3.md`, new pictures in `Docs/pc_pictures/phase3/`, commit, push, and tell the owner in plain words.

Meanwhile the Creative engineer repairs the traffic that seizes up, the bags that are counted wrong and what the tester on foot found, and runs the last test round.

## After that: phase 4

The plan is `Docs/PHASE4.md`; it begins with step 1, the heist and the hunt, with cinematic sequences. The Creative engineer writes the contract and puts your part of it here as a new list. If phase 3 is closed and the new list is not here yet, look every 30 minutes and start nothing else.
