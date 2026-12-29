# The small Unreal test

The owner said yes on 2026-12-29: "prepare the Unreal test while phase 3 is built". Work on it starts when phase 2 has passed, beside phase 3, on its own files. It does not replace the ten phases and it does not hold them up.

**Question it answers:** does this project compile, import and run on the owner's PC, with the same walking and the same car as in the browser? A small answer now is better than a surprise after phase 10.

## What it holds

1. **The pawnshop street**, by day-one means: the kit pieces placed from `Art/kit_data/district.json`, the wet road, the lamps and neon as lights, rain if it is cheap. Only the block of the shop and the streets around it. Beyond that, plain blocks.
2. **Walking** in first person: walk, sprint, crouch, jump, slide, climb, look. The rules in `Source/NickelRain/Core/` move the body, as in the browser. Unreal shows it and never decides it.
3. **One car** to enter, drive and leave, from `NRDrive.h`, with the chase view and the view from the seat.
4. **Keys on screen**, a controller, pause, mouse speed, and a line with pictures per second that can be switched off.

Not in it: crew, police, guns, the job, menus beyond pause, music.

## Rules for the work

- Do not change `Source/NickelRain/Core/`, `Web/` or `Tests/` for it: phase 3 works there. If a rule is missing for Unreal, write it down here and use what exists.
- New Unreal code goes to `Source/NickelRain/Trial/`. The older code in `Heist/` and `Player/` belongs to version 1; reuse what fits, and leave it compiling.
- Rules use metres, x east, y north, z up, angles in radians, and turn to the left. Unreal uses centimetres, a left-handed world and degrees. One file does the conversion, both ways, and a test in plain C++ proves it.
- The rules step at a fixed rate. Pictures between two steps are blended.
- No `.uasset` or `.umap` as text. `Content/Python/nr_setup.py` makes them, with a second script for this street if that is clearer.
- `Art/export/` is not in git, so the PC would have no models. The pieces this test needs go to `Art/unreal/` through Git LFS: only those, and the total size is written here.
- `Tools/setup.ps1` stays the one command. It says what is missing in plain words, and ends with the street open and ready to play.

## What can be proven where

| Check | In the cloud | On the owner's PC |
|---|---|---|
| Conversion of places and angles | Plain C++ test | |
| The bridge code gives the same path and the same car run as the browser, for the same keys | Plain C++ test of the part without Unreal in it | Automation test in Unreal |
| Every model named by the street exists, with its size and its materials | Script | Import report |
| Unreal code compiles | **Cannot be checked** | `Tools/setup.ps1` |
| Street, walking and car work, look right and run smoothly | **Cannot be checked** | The owner plays it for five minutes |

Nothing here counts as working until it ran on the PC. Until then every Unreal line stays **unverified**.

## What the owner needs

Unreal Engine 5.5 or newer, Visual Studio with *Game development with C++*, Git with Git LFS, and a Claude Code session on that computer, in the project folder. The first compile and import can take a while.

## What to look at afterwards

Exact Unreal version, graphics card, pictures per second at 1080p, compile errors if any, one picture of the street, and what feels different from the browser.
