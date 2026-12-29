# First run of the small Unreal test on the owner's PC

2026-12-29, Unreal 5.8.2, starting from commit `539d26f` plus the repair below. Compiler 14.44.35229, Windows SDK 10.0.22621.0, Radeon 780M (built in, 4 GB), 11.8 GB usable memory.

**Result: it compiles, the street is built, the 6 tests in Unreal pass, and the owner walked and drove in it.** The owner found it too dark, so it was made brighter; the owner saw before and after pictures and keeps the new light. Open: people cannot be imported at the right size and scale yet.

## The setup, step by step

| Step | How it ended |
|---|---|
| Files | `git pull --ff-only`, `git lfs pull`: no pointers left |
| `setup.ps1 -Check` | "Everything needed is here." Only 1.4 GB of memory was unused; the owner kept some programs open, so both runs used `-Jobs 2`. Memory never ran out |
| Run 1, 3 minutes | STOPPED while compiling: one kind of error, in two places. All other files compiled |
| Run 2, 10.4 minutes | Compiled. Import proof: 2 checks failed. Street: all 15 checks passed (58 of 58 models with right materials and bounds, 526 of 526 placed, 501 blocks, 143 lights, 24 traffic lights). Ended with THE STREET IS BUILT, BUT (exit code 1), because of the import proof |

## The error, and what was repaired

`Player/NRThief.cpp(154,38)` and `(168,38)`: `error C2440: 'const_cast': cannot convert from 'TObjectPtr<const T>' to 'UInputAction *'`. In 5.8 `FInputActionInstance::GetSourceAction()` returns a `TObjectPtr`. Repair: `ToRawPtr(...)` around the call, in both places. Found on the second import: `rig_*_has_animation` failed. Over a rig that exists, Unreal refreshes the mesh and leaves the animation out. `nr_setup.py` now brings it in by itself, saves it, and no longer lets Unreal guess the file type. Passed on a clean folder and twice over an old one. Checked afterwards in the cloud: `people()` in `nr_assets.py` had the same fault whenever a figure was changed, and is repaired the same way; **not yet run on the PC**.

## Open: people (for the cloud session)

| Proof file | Import setting | Scale of the root bone | Height (200 wanted) |
|---|---|---|---|
| `none` | as in `nr_setup.py`, or `convert_scene_unit` on | 100 | 200 |
| `all` | as in `nr_setup.py` | 1 | 2 |
| `all` | `convert_scene_unit` on, or `import_uniform_scale` 100 | 100 | 200 |

So neither file passes both checks, and none of the import settings tried here helps. `setup.ps1` says "Root bone scale is 1 with: rig_all", but that rig is only 2 cm high: do not choose it for that line alone. The likely place for a repair is the export from Blender (`Art/`), for example from a scene in centimetres; **not tried**. Until then `setup.ps1` ends with BUT and exit code 1. The street needs no people.

Added afterwards in the cloud: a third file, `cm`, and the setup now only recommends a file with the right scale **and** height. See "Round 2" in `Docs/UNREAL_TEST.md`; **not yet run on the PC**.

## Tests inside Unreal

6 passed, 0 failed, the same again with the new light: `Trial.Places`, `Trial.SameKeys`, `Trial.Car`, `Trial.Names`, `Core`, `Metrics` (this one with a warning about a missing `EndPlay` in the test world). `SameKeys`: 220 points, furthest apart 0.8 cm on foot, 0.6 cm in the car.

## Pictures per second and the owner's answers

Simple lighting, inside the editor, before the light was changed. The size of the picture on the screen was **not measured**, the screen is 2560 x 1440. Why the two differ is not known: moving, shaders made in the meantime or another picture size are possible. Not tried: `-Low`, `-Play`, `-Full`.

| Who | Average | Slowest |
|---|---|---|
| The owner, 5 plays of 9, 71, 29, 10 and 14 seconds | 40.2, 29.5, 27.0, 25.2, 26.7 | 21 or lower |
| By script, standing still; again after the light was changed | 48.6, 49.5; 47.7, 48.0 | 39 |

Walking and mouse: both feel right. Car: feels right. Pictures per second: 20 to 30. Different from the browser: **too dark**. The owner said it plays well.

## Brightness, changed after the owner's answer

`nr_street.py`: `EXPOSURE` 1.0 -> 2.2, sky light 1.6 -> 4.0, glow of the mist four times as strong. Simple lighting switches off most of the mist that lifts the shadows in the browser. Exposure alone (2.8) washed out the number over the shop door.

| Same view, upper 62 % of the picture | Before | After | Browser (`p2_street`, `wetstreet`, other views) |
|---|---|---|---|
| Street: mean brightness of 255, almost black | 26, 59 % | 59, 15 % | 94 and 87, 0 % |
| Shop door | 51, 38 % | 82, 13 % | |

**Later that day the owner found this light a little too bright: it should look like night.** New plan, reckoned from both pictures and not yet seen in Unreal: `EXPOSURE` 1.45, `SKY` 3.4, `MIST` .026 .032 .053, 60 % as bright as the second light, the owner's number (the first was 44 % of it). The pale mist had made the sky look like dusk.

`check_street.py` passes; on Windows its `symlink` needs special rights, so it was run with links to a copy of `Art/`. `Docs/pc_run_street.jpg` shows the new light, start moved for the picture only.

## Still open

- The new light was chosen with simple lighting. With `-Full` it may be too bright: **not tried**.
- Longer play: the owner's five plays were 133 seconds together. Controller and all of the town beyond the start: not tried.
- Unreal adds a section `AndroidFileServerRuntimeSettings` with a security token to `Config/DefaultEngine.ini` by itself. It was not committed; it should stay out.
