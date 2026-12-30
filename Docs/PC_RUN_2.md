# First run of the whole game in Unreal on the owner's PC

2026-12-29, Unreal 5.8.2, starting from commit `6cc9867` plus the repairs below (branch `pc-run-2`). Compiler 14.44.35207, Windows SDK 10.0.22621.0, Radeon 780M (built in, 4 GB), 11.8 GB usable memory. The new city of phase 3 is not in this version.

**Result: it compiles, all of the content is made, the 14 tests in Unreal pass, and the game starts and runs without a crash.** Title, opening, street, shop, loud job, crew, police, driving, board, hideout and pause menu were seen in real pictures. In the normal window (1280 x 720) a loud job makes more than 30 pictures per second.

## The setup, step by step

| Step | How it ended |
|---|---|
| Files | Git clean, nothing unpushed, `git lfs pull`: 1009 files, no pointers left |
| `setup.ps1 -Jobs 2 -NoOpen`, first run | STOPPED while compiling, two errors (1 and 2 below) |
| Later runs | Compiled. The import of the whole game stopped twice (3 and 4), then one check failed (5) |
| Last full run | Compiled, import proof right, street built, 14 tests passed, READY. Only note: 5.8 is newer than 5.5 and 5.6 |
| The game's own checks (`Saved/game.json`) | 55 of 55, again after repair 7; numbers from before it: 286 town materials, 909 things in 49 groups, 413 lamps, 12 of 12 people dressed, 78 of 78 hand and gun models, 491 of 491 sounds |

`Tools/setup.ps1` was not changed.

## Errors, and what was repaired

| | Where | What Unreal said | Repair | Commit |
|---|---|---|---|---|
| 1 | `Game/NRTown.cpp` | `Expected NRTown.h to be first header included` | Its own header comes first | `626539b` |
| 2 | `Trial/NRTrialGame.h` (44) | `C2487: 'BrightRow'` | `MenuRows` and `BrightRow` on lines of their own | `626539b` |
| 3 | `nr_town_looks.py`, `paint()` | Assertion in `MaterialShader.cpp`: `M_TwnWayWind` has no shader for its shadow | 5.8 makes shaders at once in `set_material_usage`, so this is now called before the corners are moved | `32db0bc` |
| 4 | `nr_hands.py`, `finish()` | Access violation in `has_vertex_colors` | 5.8 reads a simpler version of the model that has no mesh of its own. The question is asked before those are made; the answer is kept with the model | `b506b18` |
| 5 | `nr_hands.py`, check of the shade | 68 of 78 | Gadgets, coin and torch are no longer asked for shade in their corners. Seven files were read: the six of them that the check had named are plain white. The other four, all gadgets, were not read | `b506b18` |
| 6 | `nr_town_looks.py`, `M_TwnSplash` | No error; splashes on the pavement glowed blue-white like small plants | A quarter as bright | `a7db1f3` |
| 7 | `nr_plan.py`, `town_lights()` | No error; the hideout was almost black. The strong garage bulb of `BULBS` in `Web/src/street.js` was never brought over | One lamp, 80 cd, reach 13 m. The second bulb is left out: its place is behind the back wall. A town with `home` places does not get it | `0b038e1` |
| 8 | `NRFx.cpp`, `Many()` | No error; the shell of the first shot was a pale plate, later ones red. Unreal's stand-in material while the real one is made | The materials of the effects are made ready at the start. Not proven: by now this PC has them ready anyway | `0b038e1` |

## People: the import proof

| Proof file | Scale of the root bone (1 wanted) | Height (200 wanted) | Moves |
|---|---|---|---|
| `none` | 100 | 200 | yes |
| `all` | 1 | 2 | yes |
| `cm`, made in the cloud after the first run | **1** | **200** | yes |

The setup chose `cm`. All 12 figures came in at the right size with it. The open point of `Docs/PC_RUN.md` is closed.

## Tests inside Unreal

14 passed, 0 failed: `Game.Flow`, `Fx`, `Hands`, `People`, `Save`, `Screen`, `Sound`, `Town`; `Trial.Car`, `Names`, `Places`, `SameKeys`; `Core`; `Metrics` (with one warning, a missing `EndPlay` in the test world, as in the first run). Walk 330 cm/s, run 570, brake 18.8 cm, jump 77.7 cm. Run again after repairs 6 to 8: 14 passed, 0 failed.

## Real pictures

In `Docs/pc_pictures/`, 1920 x 1080, quality medium, not retouched, made smaller only by saving as .jpg. They were taken with Unreal's own `Shot showui` command. A small script outside the project pressed the game's keys and turned the view, so nobody was playing. Title, opening (3), street, crew in the shop, loud job on the street (2, one with a patrolman), driving (from behind and from the seat), hideout after its repair, board, pause.

Good at full size: people have the right size, hands hold the gun, signs can be read, houses and windows differ, glass breaks, subtitles and crew cards are there, the front door can be kicked in.

| Seen, not repaired | Likely place |
|---|---|
| The hideout is nearly empty, no car stands in it | phase 3 |
| Two loose pale rods stick out of the steering wheel, seen from the seat | model `SM_H_item_wheel_body`, not looked into |
| People on the street are dark away from the lamps | light, see below |
| Drops on the lens also run inside the dry hideout. Outside they are meant (`moods.hlsl`) | `Inside()` in `NRGameState.h` only knows the shop |
| Unreal's words "Preparing Shaders" stand over the task box in the first minutes | setting of the engine |
| "Patrolmen on the way" still stood there after policemen had spoken | `NRScreenHud.h`, not looked into |

## Light

Exposure 1.3, sky 3.4, mist .026 .032 .053, as the owner chose. `Docs/pc_pictures/street.jpg` is taken near the place of `Docs/pc_run_street.jpg`, but that older picture was made before the owner chose 55 %, with exposure 2.2 and sky 4.0. No lamp of the small test is missing in the game. The clouds of the game are darker than the sky of the test, so by calculation about 30 % less light falls into the shadows; 1.4 times the sky light was tried and hardly shows. The owner's answer, chosen from the offered ones: "Keep it".

## Pictures per second

A loud job of about 90 seconds, up to policemen in the street, with `stat unit`, averages over 10 seconds from the game's own log. The slowest single picture was not measured. The goal is 30.

| Window, quality | Average | Slowest 10 s | One picture: game / graphics card |
|---|---|---|---|
| 1280 x 720, low | 73 to 87 | 73 | 8 / 10 to 12 ms |
| 1280 x 720, medium (normal) | 31 to 40 | 31 | 7 / 22 to 26 ms |
| 1920 x 1080, medium | 20 to 26 | 20 | 10 to 13 / 38 to 44 ms |

The graphics card is the limit; draw only waits for it. At 1920 x 1080 the game's own help ("too slow") came on after about 10 seconds. One thing after another at 1920 x 1080, whole picture, street / shop: as it is 40 / 43 ms; Lumen off 39 / 43; also 67 % of the dots 27 / 30; also TAA 23 / 27; also no virtual shadow maps 27 / 30, worse. So for the big window the dots matter most (`NRScreen.cpp`, `Percent`). Nothing of this was changed.

## The owner's answers

Light: "Keep it". How it feels to play (shooting, crew, driving, sound): "I'll play later", so **not tried by the owner yet**. The quality `-Full` was not offered.

## Not tried

`-Full`, `-Room`, quality high, controller, sound by ear, a whole job up to the pay, the waves of police, the getaway, the quiet way to its end. The keys were pressed by a script. Unreal again wrote its section `AndroidFileServerRuntimeSettings` into `Config/DefaultEngine.ini`; it is not committed and should stay out.
