# Night Deposit

A first-person 1950s noir heist game for Windows, made with Unreal Engine 5 and Blender. Rob a rainy city whose guards remember you and warn each other.

**Status:** early development. The first job, Moreau's pawnshop and the drive home through one district, can be played in Unreal. See `PROGRESS.md` for what is really done.

| Folder | What is in it |
|---|---|
| `GAME_CARD.md`, `DESIGN.md`, `PROGRESS.md` | What the game is, and where it stands |
| `Source/NickelRain/Core/` | Game rules: gossip, guard senses, gadgets, safes, saves |
| `Tests/` | Tests for those rules: run `Tests/run.sh` |
| `Art/` | Blender scripts that make every model and texture |

## Setting up on Windows

Needs Unreal Engine 5.5 or newer and Visual Studio with *Game development with C++*. In the project folder:

```
git lfs install
git lfs pull
powershell -ExecutionPolicy Bypass -File Tools\setup.ps1 -Open
```

It compiles the game, checks the import pipeline, builds the gray test room and runs the tests.

Models, textures and sounds use Git LFS, so install it before cloning: `git lfs install`.
