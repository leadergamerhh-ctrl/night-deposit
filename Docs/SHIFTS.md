# Shifts

The owner's order of 2026-12-29: five hours of work, then five hours of pause, again and again. While this project pauses, another project of the owner works, so the two must never run at the same time. Times in Eastern time.

**On hold since 2026-12-29, 22:58 Eastern.** The owner: "I want you to pause as of right now until the Unreal Engine transfer is completed." Phase 3 and everything after it wait until the game has been built and has started on the owner's PC (branch `pc-run-2`, `Docs/PC_RUN_2.md`). Only help with that run is allowed meanwhile. After it, work goes on in the hours of the table that belong to this project.

| When | Nickel Rain |
|---|---|
| 2026-12-29, 17:38 to 22:38 | works |
| 2026-12-29, 22:41 to 22:58 | worked, then put on hold by the owner |
| 2026-12-29, 22:58 to 2026-12-30, 5:00 | pauses |
| 2026-12-30, 5:00 to 10:00 | works, if the transfer is completed |
| 2026-12-30, 10:00 to 15:00 | pauses |
| 2026-12-30, 15:00 to 20:00 | works |
| 2026-12-30, 20:00 to 2026-12-31, 1:00 | pauses |

It goes on like this, five hours each. Timers are set to the exact minute of the plan (`at`, never "300 minutes from now"), so that delays do not add up.

## Timers

One timer ends the shift, and it sets the timer that starts the next one, and so on. The 30-minute updates only run during a shift.

**End of a shift**
1. Set the timer "Nickel Rain: next 5-hour shift starts" to the exact time of the plan.
2. Stop the running workflow. Stop only what this project's own session started.
3. Save all unfinished work, also the agents' working copies outside the repository, as a commit on `shift-wip` and push it. Never on `main`, no force.
4. Fill in "Where it stopped" below, commit to `main`, push.
5. Delete the pending 30-minute update. Refresh the report if something changed.
6. Tell the owner what the shift finished, the bar, and when work goes on. Start nothing until then. Questions of the owner are answered during a pause.

**Start of a shift**
1. Set the timer "Nickel Rain: shift ends, 5-hour pause" to the exact time of the plan, with the steps above.
2. Start the 30-minute updates again (text below).
3. Read "Where it stopped", check the saved files, resume the workflow so that finished agents are kept and the last one goes on from the saved work.
4. Look for results from the owner's PC (branch `pc-run-2`).
5. Tell the owner that the shift has started.

## The 30-minute update

Start with the bar of the current phase (ten blocks and a percentage) and what changed since the last one. Count only finished work: the parts 60 %, joining 10 % (with its Unreal version), testing 20 % (half after the first round of testers), closing 10 % (saved, report, pictures, run on the owner's PC). Never round up. Then what is finished (✅), what is being worked on, problems; all ten phases with an emoji (✅ done, 🔨 worked on, 🖥️ waits for the PC, ⏸️ paused, ⏳ waiting, ❌ failed); a good new picture, saying whether it is from Unreal or from the browser bench; the time of the next update and of the end of the shift. Set the next update first. Refresh the report. Resume an agent that died.

## Where it stopped

**2026-12-29, 22:58 Eastern (03:58 UTC).** Phase 3 stands at 80 %.

- Run `wf_3e7510b6-a2c`, script `nickel-rain-phase3-resume.js` in the session's workflow folder (copy: `wip/` on the branch `shift-wip`). Finished in it: join, Unreal version, round 1 of the three testers (all three failed it). Stopped in the middle for the second time: "phase 3 repair 1".
- All its unfinished changes are on the branch `shift-wip-2026-12-29b`: the first commit is the work, the second only its scripts and results (`wip/p3rep`, never for `main`). `/home/user/NickelRain` stands on that branch. To go on: `git switch main`, then `git cherry-pick -n shift-wip-2026-12-29b~1`. The older branches `shift-wip-2026-12-29` and `shift-wip` hold earlier copies; the notes `p3fix` are on `shift-wip`.
- On resuming, that agent starts anew. The script already tells it to go on from the open changes; name the folder `p3rep` and this list in it as well.

Written: police lose him when he is inside the hideout; shut doors for closed cafes and hotels; shapes of awnings and bay windows for the Unreal chase camera; city file split (12 MB limit kept); boards to the shop; getting out of a car. The art and the city were built anew at 03:54 UTC.

Seen passing in this second part: `check_street`, trial 10,440, routes 15, browser `feel`, `input`, `drive`, `drawn-shop`, `drawn-street`, `drawn-alley`.

Open: one failed line in `world_tests` (26,220 passed, 1 failed; line 107, may be repaired since, run again); `Trial/NRTrialView.h` was being changed when it stopped (chase camera), so read that change first; `game_check` and the other Unreal checks, the rest of the browser tests of phases 2 and 3 were cut off. Newsstand panels, water tower ladder and the sign at Chandler and Foundry: not confirmed. After that: commit to `main`, round 2 of the testers.
