# Shifts

The owner's order of 2026-12-29: five hours of work, then five hours of pause, again and again. Times in Eastern time.

| Shift | Works | Then pauses |
|---|---|---|
| 1 | 17:37 to 22:37, 2026-12-29 | to 3:37 |
| 2 | 3:37 to 8:37, 2026-12-30 | to 13:37 |
| 3 | 13:37 to 18:37, 2026-12-30 | to 23:37 |

## Timers

One timer ends the shift, and it sets the timer that starts the next one, and so on. The 30-minute updates only run during a shift.

**End of a shift**
1. Set the timer "Nickel Rain: next 5-hour shift starts", 300 minutes ahead.
2. Stop the running workflow. Stop only what this project's own session started.
3. Save all unfinished work, also the agents' working copies outside the repository, as a commit on `shift-wip` and push it. Never on `main`, no force.
4. Fill in "Where it stopped" below, commit to `main`, push.
5. Delete the pending 30-minute update. Refresh the report if something changed.
6. Tell the owner what the shift finished, the bar, and when work goes on. Start nothing until then. Questions of the owner are answered during a pause.

**Start of a shift**
1. Set the timer "Nickel Rain: shift ends, 5-hour pause", 300 minutes ahead, with the steps above.
2. Start the 30-minute updates again (text below).
3. Read "Where it stopped", check the saved files, resume the workflow so that finished agents are kept and the last one goes on from the saved work.
4. Look for results from the owner's PC (branch `pc-run-2`).
5. Tell the owner that the shift has started.

## The 30-minute update

Start with the bar of the current phase (ten blocks and a percentage) and what changed since the last one. Count only finished work: the parts 60 %, joining 10 % (with its Unreal version), testing 20 % (half after the first round of testers), closing 10 % (saved, report, pictures, run on the owner's PC). Never round up. Then what is finished (✅), what is being worked on, problems; all ten phases with an emoji (✅ done, 🔨 worked on, 🖥️ waits for the PC, ⏸️ paused, ⏳ waiting, ❌ failed); a good new picture, saying whether it is from Unreal or from the browser bench; the time of the next update and of the end of the shift. Set the next update first. Refresh the report. Resume an agent that died.

## Where it stopped

Nothing has been paused yet. Running: phase 3 (join, Unreal version, three testers, repairs).
