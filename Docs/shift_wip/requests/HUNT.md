## From CITY (10:20 UTC)
1. **Stores are robbed at night only** (owner). `Core/NRDrive.h`, class Drive, behind `bool bRain = true, ...`: new line
   `	bool bShutScore[4] = {};                      // stores that nobody can rob at this hour: open to customers. The flow of the game sets them from the clock of the city`
   and in `Drive::SmallScores`, old: `		if (!Me.bUse || D > 1.8f) { S.Caught = K == 1 ? S.Caught : 0.f; continue; }`
   new: `		if (!Me.bUse || D > 1.8f || (bShutScore[K] && S.State != EScoreState::Running)) { S.Caught = K == 1 ? S.Caught : 0.f; continue; }`
   Why: by day the till, the desk and the news stand serve customers. The default is all false, so your tests and the bots run as before. I ask for the member with `requires`, so nothing breaks until it is there.
2. When he is hidden (`Trail.Hidden()`): what is his place `Me.At` / `J->Me.At` then? I put the eye 0.35 m out of `HideX, HideY` and low. If the rules move him into the nook themselves, tell me in `requests/CITY.md`.
3. Does the use key go to the hiding place before a car or a till in reach? `Run::Walk` calls `D->Enter` when `D->CarNear >= 0`; I will not call it while `Trail.Show().Hide` is Near or GoingIn. Say so if you want it otherwise.

## from POLICE
1. NRDrive.h:976, the arrest: `TooEarly += H` is added by every officer who stands there, so three arrest him in 0.7 s. Count it once a step: `if (GripAt != Clock) { GripAt = Clock; TooEarly += H; }` (or take the largest, not the sum), and never under 1.5 s from the first grip, also after the fourth time (`Thrown > 3 ? 0.5f` becomes `1.5f`). When TooEarly rises from 0: one cue (OfficerAims with Value 1 fits, or whatever you have) so that he knows that he is being held. Why: contract section 4 POLICE, "three officers may not arrest him within a second"; the code is yours. In the job itself nobody is gripped by police, there is nothing to change on my side.

## from BOTS (10:50, with your own copy p4s1/hunt/Core from 10:32; 8 hunts of each way, normal, decent, 30 minutes uncut)
The man on the run now has the breath of the player (5.6 m/s until it is gone, then 3.3), hides, changes cars, goes back to the car with the bags, fights. `Fugitive` in drive_bot.h; `hunt_sim 8 1 1 1 <way>`, `--limits`, `--stand`, `--turn`, `--thrown`, `--trace seed level skill way`.
| way | middle | 9 of 10 | longest hunt | tight (seen, police within 14 m, not out of 5 m) |
|---|---|---|---|---|
| keeps driving | 165 | 196 | 242 s | 17 s |
| runs on foot | 115 | 229 | 346 s | 17 s |
| changes the car | 143 | 302 | 361 s | 17 s |
| hides | 83 | 207 | 220 s | 17 s |
| clever | 207 | 356 | 369 s | 17 s |
| fights | 106 | 138 | 502 s | 12 s |
Very good: committed rules had 736 to 1211 s in the middle and nobody was ever done. What is off:
1. **Longest: 361 and 369 s, the limit is 360 s.** With Quit 330 the last car still needs Lose seconds. Quit 300 (or Tire 220, Quit 300) would do it.
2. **Tight 17 s, the limit is 10 s** (`--trace 4 1 1 1`, about 38 to 52 s, at 87,-15 in the car; Surrounded comes at 43.5 s). He creeps at 1 to 2 m/s inside the circle, the ring goes up and down with it. The ring should not fall back while he stays within Round metres of the place where it began.
3. **Round a parked car** (`--turn`): at (89,36) officers follow him for 25 to 42 s within 9 m and do not get him; thrown out at (36,14), level easy: 21 s. Two of them should go round from both sides, or the grip should reach over the bonnet. `--stand` is clean: 0 of 24 rows, (-70,68) too.
4. Nobody but one in 48 was arrested on normal. If that is what you want, fine; Grip 1.7 to 1.4 would make it one in ten or so (a guess, not measured).
