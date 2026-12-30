# Shifts

The owner's order of 2026-12-29: five hours of work, then five hours of pause, again and again. While this project pauses, another project of the owner works, so the two must never run at the same time. Times in Eastern time.

| When | Nickel Rain |
|---|---|
| 2026-12-29, 17:38 to 22:38 | works |
| 2026-12-29, 22:41 to 24:00 | works, added by the owner ("I'm going to let you stop at 12 a.m.") |
| 2026-12-30, 0:00 to 5:00 | pauses |
| 2026-12-30, 5:00 to 10:00 | works (start set by the owner) |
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

**2026-12-29, 22:38 Eastern (03:38 UTC).** Phase 3 stands at 80 %.

- Run `wf_3e7510b6-a2c`, script `nickel-rain-phase3-resume.js` in the session's workflow folder (copy: `wip/` on the branch `shift-wip`). Finished in it: join, Unreal version, round 1 of the three testers (all three failed it). Stopped in the middle: "phase 3 repair 1", begun 02:16 UTC.
- Its unfinished changes are committed on the branch `shift-wip-2026-12-29`, one commit on top of `main`, and `/home/user/NickelRain` stands on that branch (an older copy is on `shift-wip`, 51c92f2). To go on: `git switch main`, then `git cherry-pick -n shift-wip-2026-12-29`, so that they are open changes on `main` again. Commit them to `main` only when the tests pass. Its notes and test programs: `p3fix/` in the scratchpad, copy in `wip/p3fix` on that branch. Nothing of `wip/` belongs on `main`.
- On resuming, that agent starts anew: first add to its prompt that it must look at `git diff HEAD` and `p3fix/` and go on from there, not start over.

What it had written, not yet tested as a whole:
1. Police in the hideout gate: out of their sight after 8 s inside (`ShutAfter`, `NRDrive.h`), test `Besieged` in `Tests/foot_tests.cpp`.
2. Closed cafes and hotels get shut doors (`SM_Shut_Cafe`, `SM_Shut_Hotel`, `Tools/check_doors.py`, `Tools/check_closed.py`).
3. Unreal chase camera: shapes of awnings and bay windows (`Art/view_shapes.py`, `Trial/NRViewShapes.h`).
4. City file split: `room.bin` 7.3 MB, `district_shapes.bin` 9.2 MB (limit 12), test `Web/tests/phase3/size.js`.
5. Boards to the shop moved; getting out of a car into something (`Drive::Leave`), just being tested.

Open when it stopped: `check_street.py` failed `inside_the_map` (four `SM_Street_12m`); `game_check` failed its lines 154 and 155 (view after a non-finite position); a new run of the look for things the draw list leaves out listed at least 10 places; newsstand panels, water tower ladder and the sign at Chandler and Foundry: state unknown, check. After that: the whole test lists, commit to `main`, round 2 of the testers.
