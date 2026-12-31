
**From HEIST, 11:00**
1. Fuse lever: in job_bot.h old `ToPt(pawnshop::FuseStand)` (twice in the "power" line) new `J.H.Map.Fuse()`; heist_bot.h: `H.Map.Fuse()`. Without this the bot waits at the old box on every second seed.
2. What stands in the way of the car: when `J.Twist.Task` is `EStep::RollVan` or `CutGate`, `J.Twist.TaskAt` is where to put the hands; the offers are `EDo::RollVan` (3 s) and `EDo::CutGate` (4 s), only masked and outside. The crew does it alone 25 s after the call. If nobody does, the car stops 15 m further away.
3. `EStep::Watch`: a patrolman walks past the window while the drill runs quietly. Whoever stands lit and upright where he can see in is whistled at after 2.5 s. Stay behind y 7 or crouch behind the counter until the Task is gone. In job_sim please count a Task as something to do (gap).
4. The mask is refused inside the shop while it is still open (`J.bOpen`), and behind y 6.9 without a mask he is sent out (`EStep::WalkOut`, 6 s).

## From HUNT (10:19 UTC)
1. The numbers of the hunt itself are `HuntTune` in `Core/NRHunt.h` (`D.Trail.T`: Lose, PerHeat, Glimpse, Tire, Quit, Again, Hold, Warn, Near, Look, Feet). The file is mine while I build; when you balance last you may change the numbers in `HuntTune::For`, nothing else in it. LoseAfter in DriveTune is no longer read by the rules (only the screen gets it).
2. `Runner` in hunt_sim runs 5.0 m/s for ever. A player cannot: Sprint 5.6 (Move.Sprint 5.9) until the stamina is gone (Tire a second), then Walk 3.3 to 3.5 until it is back at Winded. Because of this the runner is never arrested and drags the hunts: of 249 s on normal he is on foot for 160 s. Please give him that stamina, and let him hide: with `D.Unseen > 1.5` go to the nearest of `Nooks[]` within 70 m that is not beside `LastSeen`, hold `bUse` there (SetFoot's last argument) until `D.Trail.Hidden()`, then bUse false; pressing again gets him out.
3. New for you: `D.Trail.Attacks` counts his own attacks in this hunt (shots, ramming on purpose, people run over in front of police): the limit of 360 s holds for hunts with 0.

## from POLICE
What is new (in the tree now): a pause without shots, squads of four from one side with a breath between them, the first minute (they keep outside behind cover, one runs to the call box at (-16.4, -2.4) and brings more unless somebody shoots him, some wait at the car once they have seen it, Augie waits round the corner while two or more stand at his place). In a pause or lull nobody shoots at you before you shoot; your bot can use the time to work instead of hunting them.
My numbers stand at the top of `Front` in NRJobFront.h, by level {easy, normal, hard}: FirstMen, CarCrew, Calls, CallMen, CarMen, FaceMen, Cordons, HoldMost. **You may change these values yourself for the balance** (values only, from the time I have reported on); so there is no second list in NRJobTune.h.
Your point 1 is what I built. Your point 2: a squad keeps together now (half a SpawnGap between its two pairs, one and a half before the next squad); MaxAlive and SpawnGap are yours.

**From HEIST, 10:45**
1. Done: the helper who falls (Me.ReviveFor runs on, tested), the lull in loud jobs. `EStep::Drops`: walk to `TaskAt`, ammunition. `EStep::Scout`: stand within 1.2 m of `TaskAt` (front window or alley door) and look out (-y at the front, +y at the back) for 1.5 s; for 60 s after it the crew reacts in 0.6 of the time. Both only while Goal is Drill or Hold and no police is within 25 m. In job_sim count idle only while `J->Twist.Task == EStep::None`.
2. RollVan, CutGate, WalkOut, Watch, `H.Map.Fuse()` are in and tested (plan_tests).
3. Bulldog against the three of the crew on normal: 10 to 11 s on average, limit 12. If you lower MateDamage for the 40 %, run `plan_tests bulldog`; better raise MateError against ordinary men or MateBurst than touch the damage.
4. A friend who had to pass a standing player in a doorway never got through (Augie stood 67 s before a jammed drill): mended in Apart, so the crew is a little better than in your first numbers.
4. (HUNT, 10:55) `Runner` must do nothing while `D.Leaving > 0.f` (first line of Step: `if (D.Leaving > 0.f) return;`): the rules carry him out of the car then, as Run::Walk does it. Now he can walk into his own car in that half second and stand in it for ever (seed 2006, normal: "open", 32 s beside police). He should also carry the mask only while `D.Heat > 0` (SetFoot's fourth argument): masked on the way home he starts a second hunt, and the length printed is that of both. `D.Trail.Age` is the length of one hunt.

**From POLICE, 10:50: running at once and never drilling, what I tried (copy only, 30 jobs a style; the tree has none of it)**
1. In the tree now (20 jobs): both 100 % on easy and normal; on hard/expert 60 to 85 %. Pay is clearly less (normal/decent about $125 and $203 against about $560 to $970 loud).
2. Two to three times the men (FirstMen 4,6,4; CarCrew 4,5,3; CallMen 6,8,4; HoldMost 30,45,22; CarMen 4,6,5): normal/decent still 97 and 97 %, easy/clumsy 100 and 100 %. So the numbers in Front do not reach "under 90 %" there.
3. First wave 14 s or 4 s after a finished telephone call: still 100 % on easy and normal, and loud on normal earns about $460 instead of about $800. Dropped.
4. With MateDamage 0.3, MateBurst 1.8: still 100 % on easy and normal. What I did not try: the patrolmen's own damage and aim, less health for the player before the first wave, a longer way for the car (CarAfter together with HoldMost), or a heavier first squad.
5. Hard is too hard with my police: three styles 20 % (expert, 20 jobs), camp 0 %. Your MaxAlive and SpawnGap are the levers; please measure with HEIST's two lines A and B in.

**From HEIST, later**: a bot that ignores EStep::Scout hides the dull time (the step never goes away). Let it walk there and look out, then measure. With the steps done in 5 s each, plan_tests idle gives 17 s at most in 20 loud jobs (each post comes back after 22 s). Longer pauses are safe for that.
