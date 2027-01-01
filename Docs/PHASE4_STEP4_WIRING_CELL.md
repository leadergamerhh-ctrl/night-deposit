# CELL: what others must wire
New files: `Core/NRCell.h`, `Tests/cell_tests.cpp`, `Tests/jail_bot.h`, `Tests/jail_sim.cpp`. Nothing existing was changed.

## Lead
1. `Tests/run.sh`, in `List`, after the line `dress_tests`:
```
cell_tests    |$Safe -O1|
```
   and after the line `hunt_sim      |-O2|--stand`:
```
jail_sim      |-O2|$((N * 400))
```
2. `Docs/PHASE4_STEP4.md`, section 5: new first numbers, all in `WardPlan`. Hobb walks 1.25 m/s (was 1.1). `Warning` 5.5 s: he jingles or listens so long that it is the same in cell 2 and cell 3 (with 1.1 m/s and a fixed start cell 3 had under 5 s, cell 2 nearly 8). `DogFor` 45 s (was 90).

## JAIL and OUTSIDE
1. `Core/NRPartner.h`, line 42: `DogTime = 90.f` to `Ward.DogFor` (45). Why: with 90 s without a round all four test players got out in 100 % of 1,000 nights each (99.9 to 100), also the one who never listens. `CellRoom::Dog` already cuts anything longer down to 45, so until then only the number shown is wrong.

## HOME (`Game/NRGameCell.h`)
1. **Each step:** `CellIn{MoveX, MoveY, Yaw, Pitch, E held, E pressed in this step, crouch HELD, rain, hour, outside}`. Pitch is new against section 9: brick, bunk and window are told apart by where he looks. If crouch is a switch in the settings, give `bLow` the state of the key here. One `CellRoom` lives for one night; make it new at each new night, with `Jail.CellSeed()`, `Jail.Cell`, `Jail.Bars()`.
2. **The eye:** `Room.At()` and `Room.EyeZ()`, in the frame of `Art/cells.py`; plus (400, 300) it is the model, plus (`ward::TownX`, `ward::TownY`) the town. At the bars he may turn his head freely: work goes on, so he can look back into the corridor.
3. **Words at the key:** `CellText(Room)`, ring: `Room.Hold()`. For the cut the ring is `Show().Work`, the ear `Show().Loud` (1 and more: Hobb hears it; it is there before he presses). `CellSays(Cue)` is his own thought, one line, "" for none. What Hobb says comes from NRJail.h by cue: first LooksIn `First`, Quiet `Quiet`, Listens `Again`, Sweep `Dust`, Found `Found`.
4. **Cues with no line yet:** `GetDown` (he stood at the window and nothing was cut yet, no punishment), `Calls` (he calls Hobb), `Seen` (Hobb sees him climb out). `Value` is explained at `CellCue`.
5. `Room.Done`: `Bunk` serve, `Hobb` bail, `Wall` neighbour. True for one step only. `Found()` too.
6. `Room.Out()`: `Heard()` gives heat 2 now. Else `Alarm()` seconds later `Report(2)` at the window and the cue BedEmpty; below 0 nothing until six.
7. `Room.MayChange()` is also false while he is at the window: he must get down first. Say "Not from up here." Else one could slip away from Hobb with the key for the partners. While the player is outside go on calling `Step` with `bAway`: everything in the cell stands still.
8. The chain: change to Wren first, then `Room.Chain()`: he climbs by himself, 3.5 s, and `Out()` and `Heard()` follow.
9. `FitShot`: the boxes are `ward::Boxes` (x0, y0, x1, y1, height, kind).
10. Commands for testers: `nr.Hobb 0..8` is `EHobb` in its order.

## The Game designer
1. **The keys must always be heard.** Jingle and Listens are the only warning: never under the train, rain or telephone, and from the side of the desk. Listens: the chair creaks, then silence. SitsDown: the chair again, then it is safe.
2. Crumbs: a small fall of plaster, a creak or a tinkle at the place where the iron lies, after 45 s and then every 35 s until he has it. `Value` 0 brick, 1 bunk, 2 bucket. For 1 and 2 something dark must stick out there a little: under the long side of the bunk, 30 cm from its foot end, and in the handle of the bucket.
3. `Show().Lying` is `ECellPose`: stands, lies, at the bars, goes up, drops, gets up, climbs. `Show().HobbYaw` as in the street.
4. The broken corner leans back in its place when he lies down (the dust is wiped in the same 1.5 s).
