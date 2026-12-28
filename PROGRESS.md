# PROGRESS

Checked against the owner's WORLDFORGE guide on 2026-12-28. Status is based on evidence in this repository, not intent.

**Current phase:** 1, awaiting Game Card approval. Art for the slice was started early, before the gray blockout.

| Phase | Gate | Evidence | Missing |
|---|---|---|---|
| 1 Vision | Ready for approval | `DESIGN.md`, `GAME_CARD.md` | Owner's approval of the card |
| 2 Movement, camera, controls | **Not started** | None | Unreal project, gray room, metrics |
| 3 Map and world | **Not started** | Pawnshop room layout in progress | District map, blockout, reachability check |
| 4 Gameplay and AI | Part built, **gate not passed** | 63 rule tests pass: gossip, senses, gadgets, safe | Nothing runs in Unreal; no 20-run bot |
| 5 Graphics | In progress, **gate not passed** | Seven asset families being built in Blender | Finished set, two review passes, grayscale check, frame time |
| 6 Animation and feel | In progress, **gate not passed** | Character clips being authored | Review, action response table |
| 7 Audio and music | **Not started** | None | Everything, including licence check |
| 8 Interface, saving, accessibility | Part built, **gate not passed** | Damaged saves are rejected in tests | Backup save, menus, settings, controller |
| 9 Wow layer | **Not started** | Opening coin model in progress | Intro, events, five secrets |
| 10 Performance, testing, release | **Not started** | None | Everything, on the owner's PC |

## Toolchain
- Blender 5.3.1 (Python package) works here and exports FBX.
- Unreal: owner reports 5.5 or newer. Exact version, C++ tools and graphics card **unverified**.
- ElevenLabs: service answers, but the connected key cannot read plan or usage. No audio generated.
- **Pipeline proof not done:** one-metre cube and rigged test mesh into Unreal at 100 units, plus one sound.

## Departures from the guide
1. Final art began before the gray blockout. Correction: no further art families until phases 2 and 3 pass; pieces that do not fit the measured player metrics get changed.
2. The guide's folders are `ArtSource/`, `ArtExport/`, `AudioSource/`. This project uses `Art/` and `Art/export/`. Rename after the current art agents finish.
3. The approved plan made audio inside Unreal only. The guide uses ElevenLabs for voices, effects and music.

## Decisions
- The gossip model is the hook, so it stays fully simulated: no scripted "the city knows" shortcuts.
- Player metrics: not measured yet.
- First version is the pawnshop slice only. Audio is limited to about 5,000 credits of samples until the owner agrees to more.

## Next
1. Owner approves the card (their answers are in).
2. Private GitHub repository, then a session on the owner's PC.
3. Unreal project and pipeline proof, then the gray test room.
