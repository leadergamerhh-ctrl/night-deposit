# First run of the small Unreal test on the owner's PC

2026-12-29, Unreal 5.8.2, starting from commit `539d26f` plus the repair below. Compiler 14.44.35229, Windows SDK 10.0.22621.0, Radeon 780M (built in, 4 GB), 11.8 GB usable memory.

**Result: it compiles, the street is built, the 6 tests in Unreal pass, and the owner walked and drove in it.** Open: the street is too dark for the owner, and people cannot be imported at the right size and scale yet.

## The setup, step by step

| Step | How it ended |
|---|---|
| Files | `git pull --ff-only`, `git lfs pull`: no pointers left |
| `setup.ps1 -Check` | "Everything needed is here." Only 1.4 GB of memory was unused; the owner kept some programs open, so both runs used `-Jobs 2`. Memory never ran out |
| Run 1, 3 minutes | STOPPED while compiling: one kind of error, in two places. All other files compiled |
| Run 2, 10.4 minutes | Compiled. Import proof: 2 checks failed. Street: all 15 checks passed (58 of 58 models with right materials and bounds, 526 of 526 placed, 501 blocks, 143 lights, 24 traffic lights). Ended with THE STREET IS BUILT, BUT (exit code 1), because of the import proof |

## The error, and what was repaired

`Player/NRThief.cpp(154,38)` and `(168,38)`: `error C2440: 'const_cast': cannot convert from 'TObjectPtr<const T>' to 'UInputAction *'`. In 5.8 `FInputActionInstance::GetSourceAction()` returns a `TObjectPtr`. Repair: `ToRawPtr(...)` around the call, in both places. Nothing else was changed.

## Open: people (for the cloud session)

| Proof file | Import setting | Scale of the root bone | Height (200 wanted) |
|---|---|---|---|
| `none` | as in `nr_setup.py` | 100 | 200 |
| `none` | `convert_scene_unit` on | 100 | 200 |
| `all` | as in `nr_setup.py` | 1 | 2 |
| `all` | `convert_scene_unit` on | 100 | 200 |
| `all` | `import_uniform_scale` 100 | 100 | 200 |

So neither file passes both checks, and none of the import settings tried here helps. `setup.ps1` says "Root bone scale is 1 with: rig_all", but that rig is only 2 cm high: do not choose it for that line alone. The likely place for a repair is the export from Blender (`Art/`), for example from a scene in centimetres; **not tried**. Until then `setup.ps1` ends with BUT and exit code 1. The street needs no people.

## Tests inside Unreal

6 passed, 0 failed: `Trial.Places`, `Trial.SameKeys`, `Trial.Car`, `Trial.Names`, `Core`, `Metrics` (this one with a warning about a missing `EndPlay` in the test world). `SameKeys`: 220 points, furthest apart 0.8 cm on foot, 0.6 cm in the car.

## Pictures per second

Simple lighting, played inside the editor. The size of the picture on the screen was **not measured**, the screen is 2560 x 1440.

| Who | Average | Slowest |
|---|---|---|
| The owner, 5 plays of 9, 71, 29, 10 and 14 seconds | 40.2, 29.5, 27.0, 25.2, 26.7 | 21 or lower |
| By script, standing still, 14 and 20 seconds | 48.6, 49.5 | 39 |

Why the two differ is not known: moving, shaders made in the meantime or another picture size are possible. Not tried: `-Low`, `-Play`, `-Full`.

## The owner's answers

Walking and mouse: both feel right. Car: feels right. Pictures per second: 20 to 30. Different from the browser: **too dark**. The owner said it plays well.

## Picture

`Docs/pc_run_street.jpg`: during play, simple lighting, 1280 x 720, start moved to x -9.0, y 4.2 for the picture only (not saved in the map). It shows rain, lamps, neon, parked cars with lamps and the help on the screen.

## Still open

- Brightness: `EXPOSURE` in `nr_street.py` is still 1.0. This picture has simple lighting, so look once with `-Full` before changing it for everyone.
- Longer play: the owner's five plays were 133 seconds together. Controller and all of the town beyond the start: not tried.
- Unreal adds a section `AndroidFileServerRuntimeSettings` with a security token to `Config/DefaultEngine.ini` by itself. It was not committed; it should stay out.
- `Content/NickelRain/` (made by the setup) is not in `.gitignore`, so it shows up as new files.
