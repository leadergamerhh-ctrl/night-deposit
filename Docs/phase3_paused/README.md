# Phase 3, paused on 2026-12-29 by the owner's order

"Pause phase 3 for right now. Just have everything transferred over. And then resume the phases."

This branch holds the finished work of the five builders on top of `main`, **not joined and not tested as a whole**.

State: hideout, ways, ground and layout reported finished (`BUILDERS.md`). Test runs: finished but for the last repeats and the final report; the last requests stand in `RUNS.md`, `JOIN.md`.

To resume:
1. Merge this branch into `main` (take the newer lines of `main` for `PROGRESS.md`, `CLAUDE.md` and everything of Unreal).
2. `patch -p1 < Docs/phase3_paused/NRDrive_both.diff` (cars outside the town, no police in the garage; the two single patches clash).
3. Do every line of `JOIN.md`; the shop door check is a fault of the test, not of the game.
4. `bash Tests/run.sh`, `bash Web/build.sh`, all browser checks, then two testers who built nothing.
5. Run the export into Unreal again, so that the new town and the hideout appear there.
Remove this folder when phase 3 has passed.
