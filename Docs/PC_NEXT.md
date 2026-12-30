# What the Game designer does next

Owner's order (2026-12-30): "No longer build in this chat. We're going to use the other chat for now on." So the Game designer (the chat on the owner's PC) builds everything from here on, code and rules too (`CLAUDE.md` rule 17). The Creative engineer only plans and looks at the results. This list replaces the older ones. It has no end time of its own: work through it in the shifts the owner gave you.

**Rules.** Branch `pc-run-3`, small commits, push often. `Tools/setup.ps1` stays unchanged without the owner's yes. Never force-push, nothing onto `main`. No personal names or paths in files, `AndroidFileServerRuntimeSettings` stays out. Stop only programs you started. No browser game (rule 16). Nothing new in the game before phase 4 (rule 15). Install nothing without asking. If a step fails twice for the same reason, write it down and go on. The PC has little memory: few helpers at once, `-Jobs 2`.

**All the time.** Work by `Docs/WORLDFORGE.md`, keep your section of the report fresh (`Docs/PC_REPORT.md`), and every 30 minutes tell the owner in plain words: percentage and ten-block bar of the phase first, what changed, what is being done, all ten phases with an emoji. Count only finished work: parts 60 %, joining 10 %, testing 20 % (half after the first round), closing 10 %. Phase 3 stands at 80 %.

## First: close phase 3

1. **Traffic that seizes up on the main way home** (`Source/NickelRain/Core/NRDrive.h`). In 7 of 16 test worlds a car stood for 3 to 23 minutes, up to nine cars at Canal Street and Quay Road, the crossing before the hideout. Causes found: walkers push against a waiting car and never go round it, and the car waits for them; at (-64.7, -12.9) on Canal Street west a car catches on the corner of a parked one, backs 30 cm and drives in again for ever; `C.Still` starts again at 1.6, so the clean-up test `> 6` in `Tick` never comes true; the clean-up also wants him over 40 m away with no view of the car, and the garage is about 38 m from the crossing. Aim: in 16 worlds of 25 minutes with him in the garage no car stands longer than a minute without a reason, and none disappears before his eyes. Leave a test for it in the repo.
2. **Bags.** After changing cars the bags left in the old one are still paid; after being thrown out the results paper counts lost bags.
3. **Two finds of the tester on foot that nobody has explained:** one walk with a bag that failed, and the eye 0 to 3 mm from the getaway car in an easy job. Look for the cause.
4. **What you saw yourself in run 3:** loose rods in the steering wheel, the dark thing before the number plate, the mirror light on MASKS, KIT, RADIO and WORKBENCH, the two marks that run into each other, "Patrolmen on the way" that stays too long, the board on Union Avenue behind the street name.
5. **What run 3 did not look at:** points 3, 4, 9, 10, 13 and 14 of `Docs/PC_RUN_3.md`. Points 5 and 15 need the owner's ears and hands: ask them once to play a loud job.
6. **Phase 2 in Unreal.** It was judged in the browser. Go through its gate in the real game and repair what fails.
7. **Speed.** Find the three dearest things at 1920 x 1080 with `-Measure` and `stat gpu` and make them cheaper where nobody can see it. Goal: 30 pictures per second.
8. **Last test round.** All 14 tests in Unreal, `Tests/run.sh` if a C++ compiler for it is there (if not, say so), the checks in `Tools/`, and testers who built nothing: on foot, by car, and the whole of phase 3 in Unreal. Repair until it passes. Then report `Docs/PC_RUN_4.md`, pictures, the gate line by line with proof in `PROGRESS.md`, and tell the owner that phase 3 is complete.

The cloud testers' tools and results lie on the branch `shift-wip-2026-12-30` in `wip/` (`p3t4car` by car, `p3t4foot` on foot, `t4ue` Unreal). They were made for Linux; take from them what helps.

## Then: phase 4, step by step

Go on without asking. The plan is `Docs/PHASE4.md`, the owner's wishes stand in `Docs/JOB_SPEC.md` sections 9, 11 and 13 to 16, how Payday heists work in `Docs/HEIST_LESSONS.md`. Begin with **step 1, the heist and the hunt**, with the player for cinematic sequences. Write its contract first (data, files, who owns what), build, join, test with bots and testers, run it, show the owner pictures. Then step 2 with the money, the gun seller and the first four of the ten new guns (approved: Sparrow, Courier, Doorman, Canal), and so on to step 6. `wip/night-deposit-phase4-step1.js` on the same branch holds the task texts that were prepared for a swarm.

If a wish of the owner's is unclear, ask the owner. If a plan does not work in the real game, change the smallest thing, write down why, and go on.
