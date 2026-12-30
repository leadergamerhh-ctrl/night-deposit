# NIGHT DEPOSIT: rules for every session

The owner named the game **Night Deposit** on 2026-12-30 (before: Nickel Rain). Use it everywhere people can read it. The code name `NickelRain` stays in the repository, folders, classes and save files.

This game is built with **WORLDFORGE**, the owner's guide: `Docs/WORLDFORGE.md` (original: https://claude.ai/artifact/MZbzDqwLCbcXv4Mbd4uQwY). Follow it for all game work.

1. Read `GAME_CARD.md` (version 2, approved, so skip the interview), `DESIGN.md`, `Docs/JOB_SPEC.md` (how the parts fit) and `PROGRESS.md` first. Continue from the current phase.
2. Work through the ten phases in order. A phase is passed only when its whole gate is proven. Write the evidence in `PROGRESS.md`. If a check cannot be done where you are, mark it **unverified**, say how to check it, and continue.
3. Finish the pawnshop job on its street, quiet and loud, to final quality before adding another job.
4. For visual work: capture from real player viewpoints, name the three weakest things, fix them, capture again. At least twice.
5. Never say something ran, passed or was measured unless it did. Never quietly drop a feature.
6. Rules live only in `Source/NickelRain/Core/` (no engine code) and are shared by Unreal and the browser playtest. After changing them, run `bash Tests/run.sh`, then `Web/build.sh`.
7. Never write `.uasset` or `.umap` files as text. Unreal content is made by `Content/Python/nr_setup.py`, art by the scripts in `Art/`.
8. ElevenLabs: about 5,000 credits of samples in total, then ask the owner. Log every file in `AudioSource/manifest.csv`. Never print, store or ask for a key.
9. Commit to `main` after each passed phase or tested step. No pull requests, no force push.
10. Owner's order (2026-12-28): go on to the next phase without asking, strictly one phase at a time. Every phase gets its own swarm: builders side by side on separate files, one agent who joins their work, then two testers who built nothing, with repairs and new tests until the gate passes. Send the owner pictures and a message with emojis when a phase is complete.
11. Owner's order (2026-12-29): prepare the small Unreal test in `Docs/UNREAL_TEST.md` (street, walking, one car) while phase 3 is built, on its own files. It never holds up the phases.
12. Owner's order (2026-12-29, after the first good run on the PC): "transfer everything into Unreal Engine. Pause phase 3 for right now. Just have everything transferred over. And then resume the phases." So first the move (`Docs/UNREAL_GAME.md`), starting from the last passed version on `main`. Phase 3 is saved unjoined on the branch `phase3-paused` (its `Docs/phase3_paused/README.md` says how to resume). After the move the phases go on in order. Running anything on the owner's PC still needs the owner's yes.
13. Owner's order (2026-12-29): "Once you move everything to unreal engine I want you to update each phase from now on unreal engine." So every phase after the move is made in Unreal. The browser copy stays only as the bench that proves the shared rules here, because Unreal cannot run in the cloud; it needs no final looks of its own. A phase is complete only when its Unreal version has run on the owner's PC. Until then it counts as "waiting for the PC", and the next phase goes on.
14. Owner's order (2026-12-29): work in shifts, "five hours starting right now and then pause for five hours", again and again. First shift until 22:38 Eastern on 2026-12-29, the next from 3:38 to 8:38. Another project of the owner works in the pauses, so keep to the minute. At the end of a shift the running agents are stopped and all unfinished work is saved on the branch `shift-wip`; nothing runs during a pause. `Docs/SHIFTS.md` holds the plan, the messages of the timers and where the work stopped.
15. Owner's order (2026-12-29): "Don't add anything until the gameplay phase, I want to have a payday 3 gameplay mix with open world exploration." Later: "Think of payday meets gta and cop and Robber." So until phase 4 starts nothing new goes into the game: no new places, features, enemies, guns, jobs or decoration. Phase 3 is only finished: what exists is built into Unreal, tested and repaired. New ideas go into section 16 of `Docs/JOB_SPEC.md`. Phase 4 is then built around that mix: how a heist plays as in `Docs/HEIST_LESSONS.md` (mechanics only, every name, mask, map, line and sound our own), and between and around the heists a city worth exploring.

On the owner's PC, start with `Tools/setup.ps1`.
