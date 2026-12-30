# What the chat on the owner's PC does next

Owner's order (2026-12-30): the chat in the cloud is the creative engineer, the chat on the PC does the work in Unreal for all phases (`CLAUDE.md` rule 17). The owner starts a list by pasting a line. This list is for the shift of 2026-12-30, 3:00 pm to 8:00 pm Eastern.

**Rules.** Nothing before 3:00 pm and nothing after 8:00 pm Eastern: another project of the owner works then. Same folder, branch `pc-run-3`. Do not change `Tools/setup.ps1`, never force-push, nothing onto `main`, no personal names or paths in files, `AndroidFileServerRuntimeSettings` stays out. Stop only programs you started. Nothing new goes into the game before phase 4 (rule 15): only finish and repair. If a step fails twice for the same reason, write it down and go on.

**Not your files now,** the cloud chat works on them: `Source/NickelRain/Core/` (the stuck traffic is repaired in `NRDrive.h`) and `Source/NickelRain/Game/NRGame*`. If something there is wrong, write down what you saw and where.

**All the time:** work by `Docs/WORLDFORGE.md` and keep your section of the report fresh. How: `Docs/PC_REPORT.md`.

1. **Bring the branch up to date.** `git pull` on `pc-run-3`.
2. **Phase 2 in Unreal.** Walking, camera and controls were judged only in the browser. Go through the phase 2 gate of `Docs/WORLDFORGE.md` in the real game: walk, run, jump, crouch, lean, climb, get in and out, drive, brake, camera near walls. Record numbers and say right, wrong or not looked at.
3. **What run 3 left open** (`Docs/PC_RUN_3.md`): the awnings (9), home with the police behind until the night ends (10), pushing one of the crew (4), lamps coming up (3), railway post, steam vent and gate (14), the other two corners at Cannery Street (13). Sound (5) and how it feels stay with the owner.
4. **Repair what you saw there:** the loose rods in the steering wheel, the dark thing before the number plate, the mirror light on MASKS, KIT, RADIO and WORKBENCH, the two marks that run into each other, "Patrolmen on the way" that stays too long, the board on Union Avenue behind the street name. Small commits, each looked at in the game. After a change in `Art/` say which models were exported again.
5. **Speed.** Find what costs most at 1920 x 1080 (`-Measure`, Unreal's own `stat gpu`) in the shop and in the garage, and write down the three dearest things with numbers. Change only what cannot be seen; the goal is 30 pictures per second.
6. **When a new version comes:** the cloud chat brings it onto `pc-run-3` when the traffic is repaired and tested. Look with `git fetch` after each step above; if there is one, pull, build, run the 14 tests, watch the crossing at Canal Street and Quay Road from the garage for ten minutes and say whether a car stands still for more than a minute.
7. **Save by 7:50 pm.** Report `Docs/PC_RUN_4.md` in the form of `Docs/PC_RUN_3.md`, new pictures in `Docs/pc_pictures/phase3/`, commit, push. Tell the owner in a few plain words how it went.
