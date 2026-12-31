# Not finished: the crossing that locks up behind a left car (2026-12-30, 7:50 pm Eastern)

In this branch only, not on `main`. `Core/NRDrive.h`, three changes: `Waits` in `MayGo` (a car in the crossing that waits for him does not hold him back), a driver left standing at the way out of the crossing counts as out and passes the left car from there, and a wedged driver may turn round after 25 s.
Tester's 60 cases (`neat 60 703001`): over 120 s 14 before, 8 now; the whole crossing locked (6 to 8 cars) 4 before, 0 now (at most 3 cars). None of `Tests/run.sh` has run on it.
Left: seeds 703038, 703050, 703054: one driver wedged at (-5.0, -12.9), yaw 33, full gas at 0.2 m/s, about 50 shunts, the parked car beside it pushed to (-0.8, -16.2). Seeds 703027, 703036, 703041, 703053: passing is tried again and again (up to 29 times) and fails close to the crossing.
Tools: scratchpad `p3r5/ring` (`neat4.cpp` splits the cases over four cores, `nd.cpp` with DBG=1 prints who waits for whom).
Then: new test in `traffic_tests`, all of `run.sh`, `trial_check --write`, `game_check`, balance with `drive_sim`, one tester by car.
