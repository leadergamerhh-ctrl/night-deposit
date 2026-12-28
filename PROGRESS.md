# PROGRESS

Nickel Rain is built through the ten phases of `Docs/WORLDFORGE.md`, in order. A phase starts only when the gate before it is passed. Status rests on evidence, not intent. The gates are judged on the browser version of the pawnshop job, its street and the district; everything in Unreal stays **unverified** until it runs on the owner's PC. Record of version 1: `Docs/PROGRESS_V1.md`.

**Current step (2026-12-28):** phase 2 only. The owner asked for the phases strictly in order.

| Phase | Gate for version 2 | Evidence | Missing |
|---|---|---|---|
| 1 Vision | **Passed** 2026-12-28 | `GAME_CARD.md` version 2 written from the owner's answers. `DESIGN.md`: hook, loop at three scales, three pillars, world, palette, sound, 16.7 ms budget; every scope item names its pillar | Nothing |
| 2 Movement, camera, controls | In progress | | Inside of the shop is blown out to white in the browser; feel, metrics and tests |
| 3 Map and world | Not started | | |
| 4 Gameplay and AI | Not started | Quiet half from version 1: 224 rule checks passed, 720 simulated heists without a dead end | |
| 5 Graphics | Not started | Seven asset families finished in Blender | |
| 6 Animation and game feel | Not started | | |
| 7 Audio and music | Not started | | |
| 8 Interface, saving, accessibility | Not started | | |
| 9 Wow layer | Not started | | |
| 10 Performance, testing, release | Not started | | |

After phase 10 passes in the browser, the same rules move to Unreal and phases 2 to 10 are checked again there.

## Departures from the guide
1. Parts for phases 2 to 8 were built side by side for about 40 minutes. The owner stopped that on 2026-12-28. Their unfinished files are kept, stay as they are, and are finished and judged only when their own phase comes.
2. The guide has Unreal run the game. The browser version comes first because Unreal cannot run where this is being built. Both use the same rules in `Source/NickelRain/Core/`.
3. Folder names differ: `Art/` and `Art/export/` instead of `ArtSource/` and `ArtExport/`.

## Toolchain
- Blender 5.3.1 (Python package) works here and exports FBX.
- Unreal: owner reports 5.5 or newer. Exact version, C++ tools and graphics card **unverified**.
- ElevenLabs: works. 14 of about 5,000 sample credits used. The connected key cannot read plan or usage.
- Pipeline proof, Blender and sound side: **passed** (post is 2.000 m and bends after export; sound made).
- Pipeline proof, Unreal side: **unverified**. Run `Tools/setup.ps1` on the owner's PC; results go to `Saved/pipeline_proof.json`. It imports the rig with two scale settings; use the one that passes `root_scale_1` in `Art/build_assets.py`.
- `Tools/setup.ps1` has never been run against Unreal: there is no Windows or Unreal where it was written.
- 2026-12-28: the C++ test, `nr_setup.py` and `setup.ps1` were reviewed and corrected by reading only. **Still not compiled or run in Unreal.** `setup.ps1` now stops if a pipeline check fails, if neither rig setting gives a root scale of 1, or if the gray room is missing.

## Player metrics
To be recorded in phase 2.
