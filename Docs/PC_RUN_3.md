# The new city of phase 3 in Unreal on the owner's PC

2026-12-30, Unreal 5.8.2, branch `pc-run-3`, starting from commit `a9b608e` plus the repairs below. The same PC and the same folder as in `Docs/PC_RUN_2.md`: Radeon 780M (built in), 11.8 GB usable memory. The instructions were `Docs/PC_PHASE3.md`.

**Result: it compiles without an error, all of the content is made, the 14 tests in Unreal pass, and the new city runs without a crash.** The name Night Deposit, the garage of Bell and Son with Dot, Sal and Augie, the landmarks, the boards and both ways home were seen in real pictures. In the normal window (1280 x 720) every measured place makes more than 30 pictures per second, in the big one (1920 x 1080) only the square does.

## The setup, step by step

| Step | How it ended |
|---|---|
| Files | Only the open change of Unreal in `Config/DefaultEngine.ini` (see the end), nothing unpushed, large files complete |
| `setup.ps1 -Jobs 2 -NoOpen` on `a9b608e` | First try: compiled, import proof right (`rig_cm`), street built, 14 tests passed, READY. Only note: 5.8 is newer than 5.5 and 5.6 |
| The game's own checks (`Saved/game.json`) | 55 of 55; 282 town materials, 903 things in 57 groups, 25 landmarks and signs, 17 places in the hideout, 12 people, 78 hand and gun models, 491 sounds; 356 lamps, after the repairs 361 |
| `Failed to compile Material` | Not once in all logs, before and after playing. `M_TwnRain`, `M_TwnBeam` and `M_TwnWayWind` work |
| After the repairs | Compiled again, content made again, 55 of 55 |

`Tools/setup.ps1` was not changed.

## Errors, and what was repaired

There was no error of the compiler or of the scripts. Three things were found by looking:

| | Where | What was seen | Repair | Commit |
|---|---|---|---|---|
| 1 | `Art/unreal/screen/opening.hlsl` | The S of the sign never flickered: its flicker began at second 8.1, but the sign is gone at 6.4 | The same flicker, 2.7 seconds earlier. Seen: all letters lit, then "DEPO IT" with a dark S, then lit again. `Web/src/title.js` has the same fault and stays as it is (rule 16) | `992c95c` |
| 2 | `nr_plan.py`, `town_lights()` | The three boards "Moreau's, at the next corner" before Cannery Street and the name of the Meridian Bank hung in the dark | Five lamps. Seen: both can be read from the street | `b9be227` |
| 3 | `NRScreen.cpp` | Unreal wrote a yellow line about its shadows ("Non-Nanite Marking Job Queue overflow") across the picture while driving | The line stays in the log and no longer comes onto the screen. What it warns of (speed) is not changed | `b9be227` |

## Tests inside Unreal

First build: 14 passed, 0 failed. Walk 330 cm/s, run 570, brake 18.8 cm, jump 77.7 cm, jump while running 380 cm. After the repairs: 14 passed again, 0 failed (one with the known warning about `EndPlay` in the test world).

## The fifteen points of `Docs/UNREAL_GAME.md`, section 7

A script pressed the game's keys and turned the view. Nobody was playing.

| | Point | Result |
|---|---|---|
| 1 | Lamps of the garage | **Right.** The log says 6 at home |
| 2 | Rain at the gate | **Right.** Rain begins at the edge of the roof, no drop inside, no dry strip. On foot at medium, low and high (low and high set with Unreal's own `scalability` 0 and 3, not in the game's menu), and from the seat at medium with the car in the garage; there only the drops on its glass stay. At low the puddles are pale grey, without mirror images |
| 3 | Lamps and signs in the garage | **Right, with one flaw.** Bright enough, the signs can be read. MASKS, KIT, RADIO and WORKBENCH mirror their lamp so strongly that some letters wash out, depending on where one stands. Whether the lamps come up softly and no shadow jumps was not looked at |
| 4 | Dot, Sal and Augie | **Right**: at their places, feet on the floor, not in the furniture. Pushing one was not tried |
| 5 | Sound at the gate | **Not looked at**: a script cannot hear. The log says 0 sounds missing |
| 6 | Landmarks, street signs of Canal Street and Quay Road | **Right.** Ferry House, power station, radio tower, bell and bank stand out and can be read. The bank has no clock of its own; the clock is on a post beside it. Its name was dark (repair 2) |
| 7 | Ground under Railway Avenue and beyond the last houses | **Right.** No hole, also looked at without light and shadow (`viewmode unlit`), where a hole would show at once: both ends of the avenue, the west and the east edge, the north and the south |
| 8 | Speed | See below |
| 9 | Hotels and cafés | **Doors right**: one hotel and three cafés were looked at, each with a shut door and a card "Closed". The cafés also say "Open all night" above it. Driving close along the awnings while turning the view was **not looked at** |
| 10 | Home with the police behind | **Partly.** On one drive home the police had him in sight up to the gate ("They see you"), inside it said "Out of sight". How long it takes and that the night then ends was **not looked at**: the words "Stay inside" belong to the getaway of a real job. Three more tries brought no police, because nobody saw the car being taken |
| 11 | Velvet Hour, power station, barricades | **Right.** He stops at the doors, the wall and the barricades; no rain in the doorway of the Velvet Hour |
| 12 | Size of `SM_Shut_Cafe` and `SM_Shut_Hotel` | **Right**, 52 of 52 models fit |
| 13 | Boards at Cannery Street and Quay Road, and at the alley | **Right after repair 2, with one flaw.** The board before Cannery Street on Quay Road and the one at the alley can be read. On Union Avenue, seen from the corner across, the street name and the traffic light stand in front of the board and hide the word "Moreau's"; hand and "next corner" stay readable. Looked at from two of the four corners, not from all four |
| 14 | Getting out and in beside things | **Right beside a street lamp**: E pressed and held, he gets out and in again; the eye goes about 1 m to the side, 9 cm at most from one picture to the next, and stays more than 1 m from the lamp. With the view from behind the car the way is longer and goes in steps of up to 55 cm, quick, but without a picture that shows a jump. Railway post, steam vent, and leaning at the gate and the café window were **not looked at** |
| 15 | The whole loud job, then home by car and on foot | **Not looked at as a whole.** The job takes more than five minutes with drill and police, and the script cannot fight. Its pieces were seen: door, shop and street of the loud job; driving home through the front gate and through the back gate; getting out in the garage |

## Real pictures

In `Docs/pc_pictures/phase3/`, 1920 x 1080, quality medium, not retouched, only saved as .jpg. Each was looked at in full size: the sign with all letters and with the dark S, the title, the opening, the crossing of Canal Street and Quay Road, the bank with the clock and from the front, Ferry House, power station, radio tower, the street of the pawnshop, a closed café, the board before Cannery Street, both ways home from the seat and from behind, the garage from the gate, planning table with Dot and Sal, workbench, Augie, the loud job in the shop and on the street.

| Seen, not repaired | Likely place |
|---|---|
| Loose pale rods in the steering wheel, as in run 2 | model `SM_H_item_wheel_body` |
| The number plate: something dark sits in front of the first 4 of "SM 4471" | `Art/kit/vehicles.py`, the text and the holder of the plate |
| Tools on the workbench and the board above it are plain blocks when one stands close | `Art/`, the pieces of the garage |
| The marks "Bell and Son" and "Moreau's Loans" run into each other when both places are behind him | `NRScreenHud.h` |
| "Patrolmen on the way" still stands there when "Patrolmen in the street" comes | `NRScreenHud.h`, as in run 2 |
| The board on Union Avenue behind the street name (point 13) | places of the boards in `Art/kit_data` |
| Away from the lamps the ends of Railway Avenue are nearly black | light, as the owner chose |

## Pictures per second

Quality medium (the normal one). Average over 10 to 12 seconds at one place. The goal is 30. The clock of the script counts in steps of about 16 thousandths of a second, so "slowest" is rough: of a hundred pictures ninety-nine were at least this fast.

| Place | 1280 x 720 | slowest | 1920 x 1080 | slowest |
|---|---|---|---|---|
| Garage | 42 | 32 ms | 27 | 47 ms |
| Railway Avenue under the track | 47 | 32 ms | 28 | 47 ms |
| Square with the bank | 50 | 32 ms | 31 | 47 ms |
| Loud job, in the shop | 37 | 32 ms | 22 | 47 ms |
| Loud job, at the door | 36 | 32 ms | 22 | 47 to 62 ms |
| Loud job, on the street | 37 to 40 | 32 to 47 ms | 23 | 47 ms |

Single pictures took up to 78 ms (small window) and 109 ms (big window), both on Railway Avenue. In the big window the game's own help ("too slow: fewer people, cars and shadows") came on after about ten seconds. The new city costs the loud job nothing that can be seen: run 2 had 31 to 40 and 20 to 26.

## Still open

- By the owner: how it feels to play, the sound at the gate (point 5), the whole job with the way home (point 15).
- By a later run: the end of the night at home (10), the awnings (9), pushing somebody (4), lamps coming up (3), a railway post and a steam vent beside the car and the iron of the gate (14), the other two corners (13).
- The big window stays below 30 pictures per second nearly everywhere.
- Unreal again wrote its section `AndroidFileServerRuntimeSettings` into `Config/DefaultEngine.ini`; it is not committed and should stay out.
