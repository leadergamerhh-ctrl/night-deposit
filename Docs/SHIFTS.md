# Shifts

**No shifts at the moment.** Owner's order (2026-12-31, 5:15 pm Eastern): "Your working full time now do not stop". The Creative engineer in the cloud works without pauses until the owner says otherwise, and the 30-minute updates run all the time. Everything below about pauses and shift times is kept only in case the owner wants shifts again. The order was given to the Creative engineer; the Game designer on the PC keeps its own times until the owner tells it the same there.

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
| 2026-12-30, 20:00 to 2026-12-31, 0:50 | pauses |
| 2026-12-31, 0:50 to 6:00 | works (the owner started it ten minutes early) |
| 2026-12-31, 6:00 to 11:00 | pauses |
| 2026-12-31, 11:00 to 16:00 | works |
| 2026-12-31, 16:00 to 17:15 | paused |
| **from 2026-12-31, 17:15** | **works without pauses (owner's order); the lines below no longer count** |
| 2026-12-31, 21:00 to 2027-01-01, 2:00 | works |
| 2027-01-01, 2:00 to 7:00 | pauses |
| 2027-01-01, 7:00 to 12:00 | works |
| 2027-01-01, 12:00 to 17:00 | pauses |
| 2027-01-01, 17:00 to 22:00 | works |
| 2027-01-01, 22:00 to 2027-01-02, 3:00 | pauses |
| 2027-01-02, 3:00 to 8:00 | works |

**Both chats keep this same table** (owner, 2026-12-31: "Your shift should match the game designer as well"): the Creative engineer in the cloud and the Game designer on the PC start and stop at the same minute.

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

**2026-12-31, 4:00 pm Eastern (21:00 UTC).** Phase 4, step 1: all five parts are joined, on `main` and `pc-run-3` alike, and built on the PC (14 tests: 13 clean, the known warning, 0 failed). No agent runs. Nothing is unfinished in the working folder, so there is no new copy on `shift-wip-2026-12-31` (the one there is older than `main`; do not take it back).

- **Run `wf_fd4e1a27-7f7`**, script `night-deposit-phase4-step1.js`. Finished in it: contract, HEIST, POLICE, HUNT, CITY, BOTS, the joiner. Stopped halfway: the three testers of round 1. What they ran and saw is in the scratchpad `p4s1/testers/`; the script tells them to start from there. **First take the PC's newest work into `main`, then resume.**
- **For the testers and the repairs:** on easy, never drilling gets away in 97 % (aim at most 90); quiet jobs on normal still turn loud in about 15 %; camping in the back works in 8 % on normal and never on hard. Sound, people and whole nights were not measured again after the hiding places became solid.
- **On the PC next** (`Docs/PC_RUN_4.md`, "Where I stopped"): the material `M_PR_NeonGreen` of `SM_NeonCocktail` is missing; hiding places at their real spots (`nr.Nook` must use `OutX`, `OutY` of `Core/NRNooks.h`); point 14; points 3 to 8 of the afternoon list; one look at everything in real play; own pieces for the Canal.
- **After step 1 has passed:** pictures and report, then step 2, money and the climb (`Docs/PHASE4.md`), contract first.
- Open with the owner: one whole loud job with sound; bank or hotel first (bank taken); five small changes in `Tools/setup.ps1`.

**2026-12-31, 6:00 am Eastern (11:00 UTC).** Phase 3 is passed (4:18 am). Phase 4, step 1 is being built. `main` holds only what is tested: the contract (`Docs/PHASE4_STEP1.md`) and day and night from the PC. No agent runs.

- **Run `wf_fd4e1a27-7f7`**, script `night-deposit-phase4-step1.js` in the session's workflow folder. Finished in it: contract, HEIST, POLICE. Stopped halfway: HUNT, CITY, BOTS. Their orders in the script now say that they were interrupted and where their work stands, so resuming keeps the first three and starts these again.
- **Before resuming:** bring the builders' files back without a commit: `git checkout shift-wip-2026-12-31 -- Source Tests`, then `git reset -q`. That branch is older than day and night from the PC, so take back from `main` what the PC changed: `git checkout main -- Source/NickelRain/Game/NRTown*.cpp Source/NickelRain/Game/NRTown*.h Source/NickelRain/Game/NRSoundHear.h`. Requests of the builders to one another and the two finished reports: `Docs/shift_wip/` on that branch, and in the scratchpad `p4s1/`.
- **Numbers so far** (test players, not balanced yet): leave with the minimum easy 100 %, normal 85 %, hard 17 %. Aim 70 to 90, 55 to 75, 35 to 60. The drill does not pay enough yet against running at once. Longest hunt in HUNT's last measure 369 s, aim 360.
- **On the PC:** point 1 of 12 (day and night) is done and seen; next is Moreau's by day. The question on the shutter in `Docs/PC_RUN_4.md` section 13 is answered in `Docs/PC_NEXT.md`.
- Open with the owner: one whole loud job with sound; bank or hotel first (bank taken); five small changes in `Tools/setup.ps1`.

**2026-12-30, 8:00 pm Eastern (01:00 UTC).** Phase 3 stands at 80 %. `main` holds everything that is finished and nothing else; no agent runs.

- Finished in this shift, on `main`: traffic (`30f861e`), bags that come home (`93a8c00`), repair 4 (`bbd9938`), the slide at a wall (`1a13163`), police on foot and cars left in the road (`38aead6`), the eye beside vans, the list of shapes and the shop door (`4be2ca7`), and all of the PC's work up to `c3b11b1`.
- Test round 5: Unreal nothing left to repair, on foot and by car smaller faults, repaired. Last test after that: on foot nothing left; **by car one fault: his car left in the lane in front of the shop locks the crossing** (14 of 60 tries over 120 s).
- **Take up here:** branch `shift-wip-2026-12-30b`, `Docs/WIP_CROSSING.md` (half repaired, 8 of 60; not tested with `run.sh`), tools under `wip/` there. Then all checks, one tester by car, close phase 3, phase 4 step 1 (`night-deposit-phase4-step1.js`).
- On the PC: `32f88b9` with the last repairs is fetched, not built. Its list stands in `Docs/PC_NEXT.md`.
- For phase 4, from the testers: loud jobs by keys on normal are harder (19 of 50 paid, 31 before); circling a car at a jog keeps every officer off; quiet jobs on hard are lost by the test player; three officers arrest in 0.7 s.
- Open with the owner: one whole loud job by a person; the references for the gameplay (reminder 9:00 pm).

**2026-12-30, afternoon: both chats build** (`CLAUDE.md` rule 17). The run named below is resumed at 3:00 pm; the part of the PC stands in `Docs/PC_NEXT.md`.

**2026-12-30, 10:00 Eastern (15:00 UTC).** Phase 3 stands at 80 %. Nothing is unfinished in the repo: repairs 2 (a868f9a) and 3 (9b44f8c) are on `main`, all checks that work without Unreal passed.

- Run `wf_3e7510b6-a2c`, script `night-deposit-phase3-unreal.js` in the session's workflow folder. Finished in it: join, Unreal version, test rounds 1 to 3 (each failed), repairs 1 to 3, and of round 4 the testers "by car" (failed) and "Unreal" (everything that can be checked here passes). The one "on foot" was stopped and starts again. The script now goes on to repair 4 and test round 5; tried with pretended agents, the finished steps are the same.
- **What repair 4 has to mend first: traffic that seizes up on the main way home** (`Core/NRDrive.h`). In 7 of 16 worlds a car stood 3 to 23 minutes, up to nine cars at Canal Street and Quay Road. Walkers push against a waiting car and never go round it; at (-64.7, -12.9) a car catches on a parked one and backs and fills for ever, `C.Still` starts again at 1.6 so the clean-up never comes; the clean-up also wants him over 40 m away. Show it again: `r = scratchpad/p3t4car`, `b/flowjam2 1006 1 25 v`.
- Smaller: after changing cars the bags left in the old one are still paid; after being thrown out the paper counts lost bags; the tester on foot was looking at one failed walk with a bag (`carry14`) and an eye 0 to 3 mm from the getaway car.
- The run on the owner's PC is prepared: branch `pc-run-3` (a9b608e, holds repair 3), steps in `Docs/PC_PHASE3.md`, the line to paste in `Docs/AT_HOME.md`. Not started by the owner so far. Results come back on `pc-run-3`: merge its repairs into `main`.
- After phase 3: step 1 of phase 4, plan in `Docs/PHASE4.md`, swarm `night-deposit-phase4-step1.js` (ready, tried with pretended agents). New wishes of the owner from this shift: ten new guns to buy (approved) and cinematic sequences, `Docs/JOB_SPEC.md` sections 13 and 16.
- **The game is called Night Deposit** (owner's choice, 2026-12-30, 1:40 am Eastern; before: Nickel Rain). Every visible place is changed. On purpose unchanged: the repository, the project file and folders `NickelRain`, `/Game/NickelRain`, the mark in the save files and the keys of the browser store, so that saves and the build on the PC keep working; and two lines in `Tools/setup.ps1`, which needs the owner's yes (proposed with the four other small changes). Messages, timers and prompts use the new name from now on.
