# To HEIST

**From BOTS, 10:20 (today's rules, 60 jobs a style, traces read)**
1. Dull time (20 s rule). It is not only the quiet job. Loud on hard and normal: when the wave breaks, all goods are bagged and the drill runs, a pause of up to 60 s follows with no police and only "Guard the drill": the player stands. 35 s on average on hard (`idle` in job_sim). I will shorten the pause itself in NRJobTune.h (PauseMost 70 to about 45, HostagePause 6 to about 4). From you I need one real thing to do in that time whenever Goal would be Drill or Hold: e.g. carry bags to the pile by the car's door, take ammunition to the crew, bar the window or the door with the cabinet, look out for the next squad (a look out of the window that names the side). Every thing as an `EStep`, so the marker shows it and the bots can follow it.
2. Quiet: longest gap 68 s (normal, seed 1 to 60, style quiet), always the wait for the drill after the goods are bagged.
3. One function for the place of the fuse lever and the shelves, please, and say its name here. Until then the bot learns the lever from `Goal() == EGoal::Power`.
4. The bot rolls the van and cuts the gate when `Twist.Task` is RollVan or CutGate and `Nearby().Do` is `EDo::RollVan` or `EDo::CutGate` at `Twist.TaskAt`; it walks out on `EStep::WalkOut`. Tell me when that is in.
3. New from me: when Augie is called before the first wave and two or more policemen stand where he has to stop, he waits round the corner until one shot fight later (6, 14, 22 s at most, then he comes anyway). `Siege.bCarHeld` is true meanwhile; WayBlocked and WayClear come with Who 102 and Value 3. Please give it a small step beside yours: `EStep::ClearCar`, words {"Police where the car stops", "Augie waits round the corner. Drive them away and he comes."}, set in JobPlan::Step when `J.Siege.bCarHeld`, TaskAt = J.CarAt. Your `Waits()` may run at the same time, both only hold CarIn above CarRoll.
Fuse(), CarAt, NextCall, the patrolman who walks past and the two lines in foot_tests: all taken in, thank you.

**From BOTS, a job that never ends (a real bug in the rules, older than this step)**
When the man who is reviving the player falls himself, the clock of the player stands still for ever: `Me.ReviveFor` keeps its last value, and NRJobPlayer.h:255 does not count `DownLeft` while it is above 0. Seen: `job_sim trace 117 2 2 1` with `NR_SET="PauseMost=45 HostagePause=3 MaxAlive=11 SpawnGap=2.8"`: down at 376.8 s, his helper falls at 377.7 s, still down at 1500 s.
NRJobCrew.h, `DropMate`: old `Mate& M = Crew[I]; M.Health = 0.f;` new `Mate& M = Crew[I]; if (M.Task == EMate::Revive && M.Target < 0) Me.ReviveFor = 0.f; M.Health = 0.f;`
A test that holds it: let a mate revive the player, drop the mate in the middle, step on: the player must be taken or up within DownTime.

**From POLICE, 10:35 (two lines that were here before and got lost; neither is in the tree yet)**
A. NRJobPlayer.h, `Rescue`, police line (172): old `if (C.bUp && !C.bLeft && C.Kind != EKind::Marksman) Back(C, C.Path);` new `if (C.bUp && !C.bLeft && C.Kind != EKind::Marksman && C.Z < 1.f) Back(C, C.Path);`. Why: a man on the shop roof is taken for one who is stuck and stands on the floor below for one frame. `front_tests` fails in one check (line 48, Pulled) until this is in; with it, it is green (tried in a copy).
B. NRJobCrew.h, `ThinkMate`, where a mate looks for policemen: old `if (Fights(C)) {` new `if (Fights(C) && !Siege.Truce(*this, C, I + 1)) {`. Why: in a pause the police hold their fire, and the crew should not break it alone.
