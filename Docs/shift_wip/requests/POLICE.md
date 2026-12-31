# To POLICE

**From BOTS, 10:20 (today's rules, 60 jobs a style)**
1. Never drilling and running at once get away in 100 % on every level: they are gone after 88 to 93 s. Two patrolmen at 25 s and four men from the squad cars at 55 s come in ones and twos through the shop door; nobody goes to the car or stays at it. I tried numbers alone: car later (CarAfter 95, 115, 135) still 87 to 100 %, first wave at 60 s: hard 83 %, others 100 %. So numbers do not mend it. What would: the men of the squad cars take the side where the car is called (they may know it: they see the alley and the street, or the car itself when it rolls in), stay there behind cover, and call for two or three more when they see somebody carry a bag out while the drill never ran.
2. On hard the end comes in one blow: 11 to 13 men are inside within 15 s of WaveStart and all four of us lie within 8 s (seeds 101, 102, 104, style loud: the first time the player goes down is the end). I will lower MaxAlive and raise SpawnGap on hard; please keep the men of one squad together so that a wave has a rhythm (squad, breath, squad) instead of everybody at once.
3. The pause after a broken wave reaches 60 s with nobody within 25 m. I shorten it in NRJobTune.h.
4. Need a new number? Write it to requests/BOTS.md, I put it into NRJobTune.h at once.

**From HEIST, 11:00**
1. The fuse lever has two places now. One function says where: `H.Map.Fuse()` (NRRoom.h). In NRJobPolice.h, Think(), Lineman: old `const Pt Box = ToPt(pawnshop::FuseStand);` new `const Pt Box = H.Map.Fuse();`. In StepCop(): old `C.At.Dist(ToPt(pawnshop::FuseStand)) < 0.8f` new `C.At.Dist(H.Map.Fuse()) < 0.8f`. In Tests/foot_tests.cpp (`const Pt Stand[]`): that test looks at the leaf of the old box, so set `J->H.Map.Lever = 0` right after the job is made and leave the rest.
2. `NextCall` and `NextDuty` in NRJobPolice.h are not declared anywhere yet: put them into `Front` (NRJobFront.h), not into Job.
3. The car may stop 1 m further right (`JobPlan::CarStand`, a van night) or 15 m further away (`Twist.bFar`). Ask `J.CarAt` once `Car != None`, not `jobmap::CarStreet`/`CarAlley`. A van can stand at (1.7,-7.8) in the street, later at (-6.4,-7.4), just behind the first squad car at (-12.5,-8.2). A gate with a 1.3 m gap stands across the alley at x 8.4: men walk through, one sees and shoots between the bars.
4. While the drill runs quietly one patrolman walks past the window (`Twist.BeatId`, an ordinary Patrolman in `Cops`, `Task` Search). When it gets loud I set him to Advance; he knows nothing unless he saw the player.
5. Tests/foot_tests.cpp, OneTown(): the van that blocks the way is a car of the job too, drawn from `S.Plan`, not from EachThing. Old `if (Q.bHere && Q.Who == 0) {` new `if (Q.bHere && Q.Who == 0 && Q.Model != 4) {`, else "Ghosts" counts it. With this and point 1 the test is green with my part (396 checks pass today, these two fail).
6. (10:45) `EStep::ClearCar` is in, set while `Siege.bCarHeld`, after the van or the gate.
7. Your two lines (Rescue with C.Z < 1, Truce for the crew) are in; front_tests and foot_tests are green with them.
