# PROGRESS of version 1 (kept for reference, no longer updated)

Checked against the owner's WORLDFORGE guide on 2026-12-28. Status is based on evidence in this repository, not intent.

**Current phase:** 2, waiting for the first build on the owner's PC. Art for the slice was started early, before the gray blockout.

| Phase | Gate | Evidence | Missing |
|---|---|---|---|
| 1 Vision | **PASSED** 2026-12-28 | Card approved; hook is specific; every scope item names its pillar | Nothing |
| 2 Movement, camera, controls | Written, **not compiled or run** | Character, gray room script, metrics test | Build and test on the owner's PC; full key rebinding |
| 3 Map and world | Pawnshop only, **gate not passed** | Every patrol stop, hiding place, safe, fuse box and exit is reachable from all 3 ways in (automated) | District map, blockout screenshots, a person playing it start to finish |
| 4 Gameplay and AI | Rules complete and bot-tested here, **gate not passed** | 221 rule tests pass; bot played 2,880 whole heists (3 levels, 3 ways in, 8 styles) with 0 crashes and 0 dead ends; results used for balance, see below | A person playing it; the Unreal version |
| 5 Graphics | In progress, **gate not passed** | Seven asset families being built in Blender | Finished set, two review passes, grayscale check, frame time |
| 6 Animation and feel | In progress, **gate not passed** | Character clips being authored | Review, action response table |
| 7 Audio and music | **Not started** | One test sound | Everything else, including licence and credit check |
| 8 Interface, saving, accessibility | Part built, **gate not passed** | Damaged saves are rejected in tests | Backup save, menus, settings, controller |
| 9 Wow layer | **Not started** | Opening coin model in progress | Intro, events, five secrets |
| 10 Performance, testing, release | **Not started** | None | Everything, on the owner's PC |

## Toolchain
- Blender 5.3.1 (Python package) works here and exports FBX.
- Unreal: owner reports 5.5 or newer. Exact version, C++ tools and graphics card **unverified**.
- ElevenLabs: works. 14 of about 5,000 sample credits used. The connected key cannot read plan or usage.
- Pipeline proof, Blender and sound side: **passed** (post is 2.000 m and bends after export; sound made).
- Pipeline proof, Unreal side: **unverified**. Run `Tools/setup.ps1` on the owner's PC; results go to `Saved/pipeline_proof.json`. It imports the rig with two scale settings; use the one that passes `root_scale_1` in `Art/build_assets.py`.
- `Tools/setup.ps1` has never been run against Unreal: there is no Windows or Unreal where it was written.
- 2026-12-28: the C++ test, `nr_setup.py` and `setup.ps1` were reviewed and corrected by reading only. **Still not compiled or run in Unreal.** `setup.ps1` now stops if a pipeline check fails, if neither rig setting gives a root scale of 1, or if the gray room is missing.

## Heist balance, measured by the bot on 2026-12-28
Share of heists where the thief got out with the safe's contents (`BOT_RUNS=40 Tests/run.sh`, average of the 3 ways in):

| Level | Careful, no gadgets | Spring traps | Smoke + magnet | Takedowns | Reckless |
|---|---|---|---|---|---|
| Easy | 100% | 100% | 100% | 100% | 100% |
| Normal | 93% | 96% | 93% | 100% | 54% |
| Hard | 18% | 26% | 30% | 36% | 13% |

- Changes made because of these numbers: real hiding places behind furniture, an alarm button guards reach for, guards who parry, a shorter counter window, and only a chance (not a certainty) that a guard notices the way in.
- Open question: Easy cannot be lost by the bot. The bot never panics or gets lost, so a person should find it harder. Check with real players before changing it.
- A button-mashing test found a crash the bot never hit: a gadget thrown outside the building. Fixed.

## Departures from the guide
1. Final art began before the gray blockout. Correction: no further art families until phases 2 and 3 pass; pieces that do not fit the measured player metrics get changed.
2. The guide's folders are `ArtSource/`, `ArtExport/`, `AudioSource/`. This project uses `Art/` and `Art/export/`. Rename after the current art agents finish.
3. The approved plan made audio inside Unreal only. The guide uses ElevenLabs for voices, effects and music.

## Decisions
- The gossip model is the hook, so it stays fully simulated: no scripted "the city knows" shortcuts.
- Player metrics: not measured yet.
- First version is the pawnshop slice only. Audio is limited to about 5,000 credits of samples until the owner agrees to more.

## Next, on the owner's PC
1. Run `Tools/setup.ps1`. Fix compile errors, then failed pipeline checks.
2. Open the gray room, check by eye that the camera never passes through walls, and tune the movement.
3. Copy the numbers from `Saved/nr_metrics.json` into this file. That closes phase 2.
4. Phase 3: district and pawnshop blockout from those numbers.

## Next, here
1. Review and combine the seven art families. Name every armature object `Armature` on export, or Unreal adds an extra root bone.
