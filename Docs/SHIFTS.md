# Shifts

The owner's order of 2026-12-29: five hours of work, then five hours of pause, again and again. While this project pauses, another project of the owner works, so the two must never run at the same time. Times in Eastern time.

**The hold is over.** The owner had stopped all work at 22:58 on 2026-12-29 "until the Unreal Engine transfer is completed". It is completed since 23:31: the game was built and ran on the owner's PC (`Docs/PC_RUN_2.md`, joined into `main` as 3ea400c).

| When | Night Deposit |
|---|---|
| 2026-12-29, 17:38 to 22:38 | works |
| 2026-12-29, 22:41 to 22:58 | worked, then put on hold by the owner |
| 2026-12-29, 22:58 to 23:32 | pauses (hold) |
| 2026-12-29, 23:32 to 24:00 | worked |
| 2026-12-30, 0:00 to 5:00 | pauses |
| 2026-12-30, 5:00 to 10:00 | works (start set by the owner) |
| 2026-12-30, 10:00 to 15:00 | pauses |
| 2026-12-30, 15:00 to 20:00 | works |
| 2026-12-30, 20:00 to 2026-12-31, 1:00 | pauses |

It goes on like this, five hours each. Timers are set to the exact minute of the plan (`at`, never "300 minutes from now"), so that delays do not add up.

## Timers

One timer ends the shift, and it sets the timer that starts the next one, and so on. The 30-minute updates only run during a shift.

**End of a shift**
1. Set the timer "Night Deposit: next 5-hour shift starts" to the exact time of the plan.
2. Stop the running workflow. Stop only what this project's own session started.
3. Save all unfinished work, also the agents' working copies outside the repository, as a commit on `shift-wip` and push it. Never on `main`, no force.
4. Fill in "Where it stopped" below, commit to `main`, push.
5. Delete the pending 30-minute update. Refresh the report if something changed.
6. Tell the owner what the shift finished, the bar, and when work goes on. Start nothing until then. Questions of the owner are answered during a pause.

**Start of a shift**
1. Set the timer "Night Deposit: shift ends, 5-hour pause" to the exact time of the plan, with the steps above.
2. Start the 30-minute updates again (text below).
3. Read "Where it stopped", check the saved files, resume the workflow so that finished agents are kept and the last one goes on from the saved work.
4. Look for results from the owner's PC (branch `pc-run-2`).
5. Tell the owner that the shift has started.

## The 30-minute update

Start with the bar of the current phase (ten blocks and a percentage) and what changed since the last one. Count only finished work: the parts 60 %, joining 10 % (with its Unreal version), testing 20 % (half after the first round of testers), closing 10 % (saved, report, pictures, run on the owner's PC). Never round up. Then what is finished (✅), what is being worked on, problems; all ten phases with an emoji (✅ done, 🔨 worked on, 🖥️ waits for the PC, ⏸️ paused, ⏳ waiting, ❌ failed); a good new picture, saying whether it is from Unreal or from the browser bench; the time of the next update and of the end of the shift. Set the next update first. Refresh the report. Resume an agent that died.

## Where it stopped

**2026-12-30, 0:00 Eastern (05:00 UTC).** Phase 3 stands at 80 %. Nothing is unfinished in the repo: repair 1 is on `main` (2772228), all checks that work without Unreal passed. The branches `shift-wip`, `shift-wip-2026-12-29` and `shift-wip-2026-12-29b` are older copies and not needed any more.

- Run `wf_3e7510b6-a2c`. Finished in it: join, Unreal version, test round 1 (failed), repair 1. The three testers of round 2 had only just begun and start again. **Resume it with the script `night-deposit-phase3-unreal.js`** in the session's workflow folder (not with `nickel-rain-phase3-resume.js`): the finished steps are the same letter for letter, so they are kept, and from round 2 on everything is Unreal only (rule 16). Tried with pretended agents.
- The run on the owner's PC is prepared: branch `pc-run-3`, steps in `Docs/PC_PHASE3.md`, the line to paste in `Docs/AT_HOME.md`. Results come back on `pc-run-3`: merge its repairs into `main`. A second run follows if the testers find faults that need repair.
- `ground_sight` was a check of the browser picture and is no longer needed. Look for small gaps in the ground on the PC instead: walk past the ends of the streets and look down along the house fronts.
- Not repaired, in `PROGRESS.md`: he stops 1.2 m before the Velvet Hour doors and the barricades; two small spots in the hotel furniture; a truck can stand 12 to 13 s in a rare spot; how often he gets home on normal has to be measured again; the small faults seen on the PC (`Docs/PC_RUN_2.md`).
- **The game is called Night Deposit** (owner's choice, 2026-12-30, 1:40 am Eastern; before: Nickel Rain). Every visible place is changed. On purpose unchanged: the repository, the project file and folders `NickelRain`, `/Game/NickelRain`, the mark in the save files and the keys of the browser store, so that saves and the build on the PC keep working; and two lines in `Tools/setup.ps1`, which needs the owner's yes (proposed with the four other small changes). Messages, timers and prompts use the new name from now on.
