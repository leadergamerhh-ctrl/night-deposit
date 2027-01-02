# Closing phase 3 on the owner's PC: repairs, phase 2 with numbers, speed

2026-12-30, from 3 pm Eastern, Unreal 5.8.2, branch `pc-run-3`, commits `fa5464c`, `8ab9e1f`, `6087607`. The same PC as in `Docs/PC_RUN_3.md`: Radeon 780M (built in), 11.8 GB usable memory. The list was `Docs/PC_NEXT.md`.

**Result: the seven flaws of run 3 are repaired and were seen repaired in the game. Phase 2 was gone through in the real game with numbers. In full HD the four measured places now average 31 to 33 pictures per second instead of 21 to 29; single pictures still take up to 47 ms, and the price is a softer picture where the PC is too slow.** Open: the new traffic (not on `pc-run-3` yet), the sound, and one whole loud job, which need the owner.

A script pressed the keys and turned the view. Nobody was playing.

## Builds and tests

| | Result |
|---|---|
| Compiled | Without an error, last with the repaired traffic and bags (`1d448d2`) |
| Content made again, the game's own checks | 55 of 55; `Failed to compile Material` not once |
| 14 tests in Unreal, on the final state | 14 passed, 0 failed (one with the known warning about `EndPlay`, one because a comparison file is older than the rules) |

On the way the content check found 49 of 52 materials: the board on Union Avenue had lost the names of its paints in the new export. Repaired in `Art/unreal/make_town.py`, then 55 of 55.

## 1. The seven flaws of run 3

| Flaw | Repair | Seen in the game |
|---|---|---|
| Loose rods in the steering wheel | `Art/kit/vehicles.py`; the gear lever also got a knob and the mirror its stem | Yes, from the seat |
| Dark thing before the number plate | Holder of the plate, `Art/kit/vehicles.py` | Yes, "SM 4471" is free |
| Mirror light on MASKS, KIT, RADIO, WORKBENCH | Matte signs, `nr_town.py`; the floor mats too | Yes, all can be read |
| Two marks that run into each other | Gap between them, `NRScreenHud.h` | Yes |
| "Patrolmen on the way" stays too long | `NRScreenHud.h` | Yes, it changes to "Patrolmen in the street" |
| Board on Union Avenue behind the street name | 3 m higher, `Art/unreal/make_town.py` | Yes, from all four corners |
| Shadows in the garage jumped from lamp to lamp (found today) | `NRTown.cpp`, `ChooseShadows`: always the two lamps nearest the middle | Yes: 4 changes on one walk before, none after, but for one when the game lowers its own quality |

Exported again: `SM_Sedan_Body`, `SM_Sedan_Maroon`, `SM_Taxi_Body`, `SM_PoliceCar_Body`, `SM_DeliveryTruck_Body`, `town/SM_Way_Turns`, `town/SM_Way_Boards`, and both manifests. `make_pieces.py` now leaves out the picture nodes, because they wrote a personal folder path into the file.

## 2. What run 3 did not look at

| | Point | Result |
|---|---|---|
| 3 | Lamps coming up at home | **Right after the repair.** They rise in 0.52 s, 9 % at most from one picture to the next |
| 4 | Pushing one of the crew | **Right.** Augie gives way and goes back to his mat |
| 5 | Sound | **Not looked at**, needs the owner's ears |
| 9 | Close along the awnings | **Right along the Daisy**: 140 pictures while the view swings, never nearer than 36 cm, through nothing. **Hotels as well**, by the recorded path of the eye against every triangle of the models: at the wheel past two hotels on Canal Street (544 pictures, never nearer than 61 cm), from behind the car on Quay Road (449 pictures, 1.21 m) and on foot under the canopies (329 pictures, 77 cm), each with the view swinging. Through nothing |
| 10 | Home with the police behind | **Partly.** After a car theft that was seen: "Out of sight", then "You lost them", and nobody follows. The eight seconds at home and the end of the night belong to a real job: not looked at |
| 13 | The boards | **Right**, both from all four corners |
| 14 | Railway post, steam vent, gate, café window | **Right.** Nearest: 35 cm at the post, 1.41 m at the vent, 1.04 m at the gate; nothing is cut open. The café was judged by its picture |
| 15 | The whole loud job | **Not looked at**, needs the owner's hands |

## 3. Phase 2 in Unreal

In the test room (`L_TestRoom`), more than 50 pictures per second.

| | Result |
|---|---|
| Walk, run | **Right**: 3.48 and 5.88 m/s |
| Crouch | **Right**: eye from 1.62 to 0.98 m and back |
| Slide | **Right**: eye at 0.90 m, about 3.1 m in 0.7 s |
| Climb | **Right**: running onto a block of 0.9 m |
| Jump | There is no key for it; he climbs instead, as the game is built |
| Lean | **Right**: 0.35 m to the side while aiming |
| Get in | **Right**: about 1.9 s until everything is at rest |
| Drive | **Right**: 10, 20, 30 miles an hour after 0.79, 1.85, 2.92 s; circle of about 25 to 30 m at 20 to 27 miles an hour |
| Brake | **Right**: from 32 miles an hour in 9.8 m and 1.43 s |
| Camera near walls | **Right**: about 6,000 pictures at the doorway, corridor, crawl gap, thin walls and in the car; none in or through a wall, never nearer than 25.9 cm |
| Keys | **Right**: walk, run, crouch, slide, gas and wheel show in the same picture in which the game sees the key, lean one later. The time from the finger to the screen was not measured |

How it feels is for the owner to say.

## 4. Speed

1920 x 1080, quality medium, 6 to 7 seconds at one place.

| Place | Before | After | Slowest of a hundred, after |
|---|---|---|---|
| Garage | 26.4 | 32.6 | 47 ms |
| Street at the garage | 29.4 | 32.7 | 47 ms |
| Loud job, in the shop | 21.6 | 31.3 | 47 ms |
| Loud job, at the door | not measured today | 31.8 | 47 ms |

What costs most, by Unreal's own table (`ProfileGPU`), in thousandths of a second per picture:

| | Garage | Shop |
|---|---|---|
| 1. Light of all lamps with looking up their shadows | 16.5 | 16.9 |
| 2. Making the shadows | 4.1 | 8.7 |
| 3. Putting the big picture together from fewer dots | 3.4 | 3.2 |

With every lamp out the shop makes 35 pictures per second, so the lamps are the main cost. Fewer shadow rays, coarser shadows and simpler mirrors brought 2.5 ms at best, so they stay as they are.

**What was changed:**

- `NRScreen.cpp`: while a picture takes longer than 32 ms, Unreal draws fewer dots (at medium between 85 and 60 percent, at low 67 to 50, at high 100 to 70). Words and signs of the screen stay sharp. **This brought nearly all of the gain.** Side by side the shop at 67 percent looks a little softer, mostly in small letters. How many percent it settles on was not read out; a fixed 67 percent gave 30.5 in the shop.
- `nr_plan.py`: the ceiling lamps of the shop reach 6.5 m instead of 9. About 1.5 ms less, no difference seen in the pictures.

Every place at all three qualities, one run each, 7 seconds a place, with the new models and gloves (pictures per second; in brackets the slowest of a hundred):

| Place | Low | Medium | High |
|---|---|---|---|
| Railway Avenue, by the tracks | 56.6 (32 ms) | 32.3 (47 ms) | 15.0 (125 ms) |
| The square | 59.9 (32 ms) | 32.6 (47 ms) | 16.5 (109 ms) |
| Loud job, in the shop | 43.0 (32 ms) | 31.1 (47 ms) | 14.9 (78 ms) |
| Loud job, at the door | 45.2 (32 ms) | 30.9 (47 ms) | 14.1 (79 ms) |
| Loud job, at the door after a shot | 44.6 (32 ms) | 30.6 (47 ms) | 14.1 (93 ms) |
| Loud job, on the street | 49.0 (32 ms) | 32.5 (47 ms) | 14.0 (79 ms) |
| Loud job, further along the street | 50.0 (32 ms) | 31.9 (47 ms) | 14.1 (109 ms) |

**Medium holds 30 everywhere, low is made for weaker PCs, high is too much for this graphics chip.** The menu already says that high needs a strong card, and the game had taken people, cars and shadows away and still made 15. Medium stays the right choice here. The police were not yet shooting at the measured moments; a siege with a full wave was not measured.

## 5. The new traffic

**Right.** Version `1d448d2`. The place of every car was written down twice a second while the player stood still.

| Where he stood | How long | Longest stop of a car that was driving | Cars near the crossing at once |
|---|---|---|---|
| Garage gate on Canal Street | 10 min | 29 s, two cars on Quay Road behind each other | 1 on average, 4 at most |
| Corner of Canal Street and Quay Road | 4 min | under 25 s | 1 on average, 5 at most |

No car stood longer than a minute; what stood longer were the parked ones, checked against the parking places of the plan. People and umbrellas passed the corner without a jam. **Not seen:** people walking round a car that stands in their way; it did not come up.

**Repair 4 (`72ebb43`)**, built, 14 tests: 13 clean, 1 with the known warning, 0 failed; the comparison file is written anew and passes.

- *The shop closes:* **right**, watched once from the pavement and once from inside, mask off. "Moreau turns the sign round. Closed", then the customers leave through the door one after the other, about two seconds apart, and the two halves of the door shut behind the last one. The guard goes to the door and tries it. Inside, "You stand out" comes up some ten seconds later. The steel shutter hangs there only after a job through the front, so it was **not seen**.
- *Between cars at the light:* **not seen in the game.** It needs four cars round him, and in 14 minutes at the crossing that never came up. While he squeezes, 12 cm are left between him and a car.

**The slide that ends at a wall again (`d62aa44`)**: built, 14 tests: 13 clean, 1 with the known warning, 0 failed. Sliding against a wall was not looked at in the game.

## 6. Better models from Blender

The owner said yes to it. Nothing new is in the game, only what was there looks better.

- **People** (`Art/kit/characters.py`): softer cheekbones, laugh lines as a groove instead of a cut, more open eyes on the man in the coat, duller skin and hair, a real tie knot, finer coats with a round hem, hands with knuckles and tendons, matt gloves, waved hair with strands for the woman. The four figures and their two simpler versions were exported again.
- **Garage** (`Art/hideout.py`, new `Art/workshop.py`): twelve real tools on a wooden wall, vice, toolbox, pistol, trunks and cases with locks and labels.
- **Inside of the cars** (`Art/kit/vehicles.py`): sun visors, frames round the glass, marks and rings on the dials, knobs and chrome lines, a rounded mirror. All four cars and the truck were exported again.
- `make_town.py` can now make the garage alone (`-- room`), `make_people.py` runs in plain Blender for the figures (`-- SK_P_Trench`).

Checked in the real game: content 55 of 55, no broken material, 14 tests with 0 failed (13 clean, 1 with the known warning). Pictures per second with the new models: garage 32.0, street 31.9, shop 30.9, shop door 31.6 (before 32.6, 32.7, 31.3, 31.8), slowest of a hundred 47 ms.

Also repaired: in one of the runs the green words "Nobody is looking" stood on the screen while an officer saw the player in the stolen car. They belong to the small jobs on the street. They also came up in the middle of the loud job. `NRScreenHud.h` now shows them, and "Eyes on you", only during a stroll, on foot, with nobody hunting. In the loud job they were gone afterwards; the moment with the officer did not come up again. The 14 tests ran again with the same result.

Weakest things left: faces do not move, the edge where a shirt meets the coat is a little ragged, small parts of the hair still look like one piece. Seen only in Blender, not in the game: the police officer, the man with glasses and the inside of the truck.

## 7. Boards and hands (points 7 to 9 of the second list)

- **Foundry Road:** four new boards in the manner of the others. At Cannery and at Chandler Street "Moreau's, at the next corner", at Canal Street the big one with the hand, on both sides, each with a lamp of its own. `check_ways.py` passes, now without the exception for this road. Walked to in the game: nine of the twelve corners photographed, the board is readable from each. The other three only by the checker.
- **Cannery Street and Railway Avenue:** the board hangs 3.5 m nearer to the crossing. Free from both western corners and from the lanes. From one spot on the south-east pavement the street plate still crosses the name; one step to the side frees it. Higher or lower was worse from the other corners.
- **Hands at the wheel:** the fingers close round the rim, joint by joint until each lies on it, and the thumb lies along it. They go with the wheel when it turns. New: `on_wheel` in `Art/kit/glove.py`, built into the two moves at the wheel by `make_hands.py`. All other moves are untouched.
- **The gloves:** 8,800 triangles each (before about 4,700), knuckles, a strap with a stud at the wrist, a slit on the back, and pictures of their own with seams, stitches, creases and wear (colour and slope 2048, roughness 1024). Sleeve and shirt cuff stayed. Looked at in the game: at the wheel straight and turned, putting the mask on, pump gun at the hip, loading and aiming.
- Content 55 of 55, no broken material, 14 tests with 0 failed (13 clean, 1 with the known warning). Loud job on the street with the new gloves: 32.3 pictures per second.

## 8. The bags in the newspaper

`NRScreenMenu.h` draws "Lost on the way: 2 bags. Nobody pays for them." from `R.Lost`, only after a paid job and only when it is more than none; with one bag "1 bag. Nobody pays for it." `NRScreenCheck.cpp` now has lost bags in its newspapers; it cannot be compiled here (no g++ with FreeType), so **the overflow check of the page is not run: please run it once**. To look at the page in Unreal without playing: `-nrstart=board -nrnews=2` (new, only in our test builds, saves nothing). Seen in the game: `r6_paper_lost_bags.jpg`.

## 9. Trial for phase 4: day and night

**Yes, it works at 30 pictures per second on this PC, and the day is cheaper than the night.** It is a map of its own, `/Game/NickelRain/Trial/L_DayTrial`, a copy of the city; the game does not know it. Everything is made and driven by `Content/Python/nr_day_trial.py` (run it twice to make the map, how to use it stands at its top). `L_PortSorrow` was not touched.

Pictures of the same corner: `r6_day_1_night.jpg`, `r6_day_2_dawn.jpg`, `r6_day_3_grey_morning.jpg`, `r6_day_4_noon.jpg`.

**What it costs.** 1920 x 1080, medium, in front of the Velvet Hour, 6 seconds each and 15 with the clock running. Measured with the sharpness fixed at 75 percent, because otherwise the game hides a cost behind fewer dots:

| | Per picture | Pictures per second |
|---|---|---|
| Night as now | 32.4 and 33.1 ms | 30.8 and 30.2 |
| Dawn, lamps still on | 31.2 ms | 32.1 |
| Day, sun without shadows | 26.1 ms | 38.3 |
| Day, sun with shadows, standing still | 28.5 ms | 35.1 |
| Day, sun goes on 4 degrees at a time | 29.1 ms | 34.3 |
| Day, sun moves all the time | 31.4 ms | 31.8 |
| Garage, night and noon | 33.3 and 32.8 ms | 30.0 and 30.5 |

With the sharpness free, as in the game, every hour, Railway Avenue, the square and a clock that runs through 12 hours in 30 seconds made 32.3 to 34.1.

**Why it is cheap:** the lamps are the dearest thing of the night. By day all 346 lamps outside the rooms are off, and that pays for the sun.

**The night stays as approved.** Same spot in the real city and in the trial at hour 0, brightness 0 to 255: sky 32.9 and 33.2, houses 10.0 and 10.0, wall 10.3 and 11.9, pavement 3.1 and 3.4 (what is left is probably rain and passing cars).

**How I would build it in the game:**

1. The clock is a rule in `Core/`: hour 0 to 24. The picture only reads it. A table of 12 hours holds daylight, warmth, sun, sky light, mist and lamps; between them it goes over softly (`DAY` in the script, ready to use).
2. One sky instead of two: the approved night sky and the grey one with clouds in one material with the numbers `Day`, `Warm` and `Sun`. The sky light catches it by itself.
3. The sun goes on in steps of 4 degrees, each blended over; 2.3 ms cheaper than moving all the time.
4. Lamps and signs go out one after the other between about half past six and half past seven and come back between six and seven in the evening, each at its own moment. `NRTown` already holds them in lists.
5. Exposure stays fixed at 1.3, so nothing pumps when he steps out of a door. Daylight did not leak into the garage.
6. My part then: the sky in the game, the windows, the shops by day and the measuring of every hour.

**Weak, and to do then:** lamp globes and lit windows look warm even at noon, because their paint is warm; windows need a second paint for the day. Rain falls at every hour, a dry grey morning was not tried. The shop and the cars' insides by day, low and high, and a hunt by day were not looked at. The sun's shadows end after 120 m.

### Sky and sun in numbers (2026-12-31, 4:07 to 4:11)

Same place, 1920 x 1080, medium, sharpness fixed at 75 percent, 7 seconds each, every hour measured two to five times in changing order. The rounds of one hour differ by at most 0.9 ms, those of night and dusk by at most 0.3.

| | Per picture | Against night |
|---|---|---|
| Night, 0:00 | 33.2 ms | |
| Dusk, 18:12, a third of the lamps on | 31.1 ms | 2.1 less |
| **Dusk, 19:00, nearly all lamps on, last bit of sun** | **35.1 ms** | **1.9 more** |
| Noon | 28.1 ms | 5.1 less |
| Noon without the sun's shadows | 26.0 ms | |
| Noon without the sky dome | 28.1 ms | |

- The sky itself costs nothing that can be measured. The sun costs about 2 ms, all of it for its shadows.
- **The dearest minute of the day is not the night but the end of dusk**, when lamps and sun are on together.
- **And that can be avoided** (4:14, two rounds): at 19:00 the last weak sun without its shadows 33.6 ms, with them 35.5; in the morning at 6:36 29.5 instead of 31.8; night in the same run 32.5 and 34.6. So in the game: while more than half of the lamps are on, the sun throws no shadows. They come in softly when the lamps are out.

## 10. The last list of phase 3 (2026-12-31, from 1:00)

Repair 5 (`38aead6`) and repair 6 (`77f6326`): each built, each time 14 tests: 13 clean, 1 with the known warning, 0 failed. A script pressed the keys; the places of the eye, the cars and the people were written down while it ran.

| What | Result |
|---|---|
| Officers and a parked car | **They come round it, but not one from each side.** Cafe till robbed with the mask on, then he stood behind the parked sedan in front of the cafe. Two runs with every place written down: the squad car stops 7 to 8 m before him, two officers get out about a second apart and run (4 to 5 m a second, arms and legs right), and **both** come round the same end of the car, the one nearer to them. The first is with him 2 to 2.5 s after getting out. "Arrested", then the garage. Picture `r7_officers_come_round.jpg` |
| Getting out beside a parked van and in again | **Right**, from the seat and with the view behind the car, also when the view is swung round quickly: the eye was in the van in 0 of 1,616 pictures (four runs, place of the van written down), nearest 0.4 m |
| In the doorway at closing time | **Right.** The sign is turned, the lights go out, he is shown out to the side, the door shuts. Picture `r7_closing_time.jpg` |
| Locked in inside, mask off | **Right.** E at the front door opens it, he walks out, it shuts behind him |
| Over the sill of the Comet cafe | **Right.** Five runs from the wall with Shift, W and Space again and again: four times he got in through the window. The eye never came nearer than 25 cm to a post |
| Running and sliding into a wall | **Right.** From 5.7 to 6 m a second he stands still at the wall at once |

## 11. His car left in the lane in front of the shop (2026-12-31, 1:43 to 1:54)

Version `77f6326`, medium, 1920 x 1080. The car stood at (-8.53, -8.63) in the lane going west, just behind the crossing of Canal Street and Union Avenue. He stood on the pavement without a mask at (-5.0, -2.6). Every car was written down twice a second for 600 s.

| Question | First ten minutes |
|---|---|
| Does a driver stand longer than two minutes? | **Yes, one: 564 s, until the end.** It came at 33 s, stopped at (-1.75, -8.2), 1.5 m behind his car, and never got out. It only rolled a few centimetres at 244, 267 and 507 s and half a metre at 359 s. Everybody else stood 36 s at most |
| Do the others find their way out? | **Yes.** 14 passages through this piece of street of longer than 25 s, all of them got through, round both cars or turned back |
| Do two cars slide into each other? | **No**, no overlap deeper than 5 cm in 1,177 looks |
| Does the picture stay smooth? | **Yes.** 30.9 ms on average, 99 of 100 pictures under 47 ms, none slower while a driver looks for his way. About once a minute one picture takes 110 to 140 ms, always 61 s apart: that is the engine clearing its memory, not the traffic |
| Seen as well | Parked cars are pushed in the course of it: the one at (21.6, -14.9) ended 3 m further on and turned by 55 degrees at 32 to 44 s, by whoever drove out behind it |

**So this is not passed yet.** Picture `r7_car_left_in_lane.jpg`.

**The second ten minutes (1:55 to 2:06), now with the kind of each car.** While pulling out he crashed, was wanted for a moment, and his car ended at the other kerb, so this run says nothing about his car in the lane. It shows the fault itself: **a police car came for him, stopped at the edge of the lane at (-3.4, -11.1) and stood there for 524 s, until the end** (picture `r7_police_car_stays.jpg`). All other drivers stood 36 s at most. In the first run the kind of the stuck car was not written down; it behaved the same way.

**The third ten minutes (2:09 to 2:19), clean start.** His car in the lane at (-9.0, -8.3), he on the pavement at (-5.0, -2.6). Somebody saw him take the car: "The police are looking for you", then "You lost them" before he reached the pavement. **The police car that came stood behind his car at (-2.0, -9.7) for 414 s, until the end.** All normal drivers got through, the longest stand was 50 s, and no two cars slid into each other. 30.9 ms a picture on average, 99 of 100 under 47 ms.

Result of the three runs: the repair works for normal drivers (none over 50 s in 30 minutes, 67 passages counted in front of the shop), **not for a police car after a chase (3 of 3: 564, 524 and 414 s; in the first run the kind of car was not written down)**.

**The hitch once a minute.** Tried in two runs of 36 s in which Unreal was told to clear its memory every 8 s: every 8 s one picture takes 93 or 94 ms, all others at most 62. So that is what it is. In small steps (`gc.AllowIncrementalReachability`, `gc.AllowIncrementalGather`, 2 ms each) it still takes 78 to 94 ms, so **no setting was changed**. The game runs here inside the editor program, which keeps far more in memory than a finished game; to be measured again when the game is packed for the first time.

## 12. Repair 7: after a hunt (2026-12-31, from 2:47)

Version `90f734f` (with `Settled()`): built, 14 tests: 12 clean, 2 with a warning, 0 failed. The warnings: the known one, and `NickelRain.Trial.SameKeys` did not compare its path, because the rules have changed since `trial_path.txt` was written.

| Question | Result |
|---|---|
| One arrest on foot | **Right.** Cafe till robbed, he stands behind the parked sedan. He is not moved at all, the first officer stops 1.14 m before him, the second 1.12 m. The face takes about 1 % of the picture instead of a third. **New:** both officers stop at the same spot, 13 cm apart, and stand inside each other like one man with two heads |
| E held for three seconds in the car | **Right.** He gets out once and stays out, 6 s watched. A new press of 1.6 s puts him in again and he stays in |

**The crossing, first ten minutes with repair 7 (2:52 to 3:04), nobody had seen the theft.** His car in the lane at (-7.3, -7.8). Longest stand of a driver near the crossing 44 s, patrol cars passed too, no two cars slid into each other, 30.8 ms a picture on average, 99 of 100 under 47 ms. **No police came, so this says nothing about the police car.** The next runs only count when a police car has come.

**Second ten minutes with repair 7 (3:14 to 3:24), a patrol car near him, again nobody after him.** The longest stand of a driver near the crossing 37 s, two patrol cars got past his car by themselves (one turned back, one drove through). A parked taxi was pushed 3 m along the kerb. Still no hunt. So the next run makes sure of it: the cafe till is robbed, he runs back to the shop and takes the mask off there.

**Repair 8 (`82e772e`)**: built, 14 tests: 13 clean, 1 with the known warning, 0 failed, `SameKeys` compares again. **One more arrest: right.** The first officer stops 1.13 m before him, the second walks round to his side and stands 86 cm from the first and 63 cm from him. On his way round he comes as near as 55 cm and moves him 18 cm once; then nobody moves. Picture `r8_arrest.jpg`.

**Ten minutes after a robbery (3:31 to 3:41, repair 8).** Cafe till robbed with mask and gun, he runs back to the shop, mask off. **This time police came, but only to look: nobody hunted him.**

- Three police cars came to the cafe, 2, 26 and 39 s after the robbery. The second stood in the lane before the cafe for 18 s, then drove off, waited for the light at the crossing, went on west and was gone. The first and the third were taken away about 43 m from him while he looked the other way.
- No driver near the crossing stood longer than 20 s. 31.0 ms a picture on average, 99 of 100 under 47 ms.
- Officers walking back to their car were not seen: my recording only reached 16 m. The next run fires shots at the crossing itself and records officers up to 60 m.
- **New: his own car was gone when he came back.** Details under "For the Creative engineer".

**The newest version (`ea696e4`, with my small repair of the signs)**: built, 14 tests: 13 clean, 1 with the known warning, 0 failed.

**Two shots at the crossing (3:46).** Two officers on foot were 25 and 26 m away from him, a police car came 8 s after the first shot. He ran 27 m and took his mask off in their sight: arrested 16 s after the shot. So this run says nothing about officers going back to their car either.

**Cafe till robbed, then watched from 23 m (3:54), and one more arrest (3:59), same version.**

- A police car came 6 s after the robbery, its two officers found him behind the parked cars and arrested him after about 40 s; one of them walked round the cars for 17 s first. **Officers going back to their car I have now not seen in five tries**, always for another reason (nobody came, he was too far away, or they arrested him). I leave it at that: a police car that came only to look drives off again, that is seen; officers getting in and driving off after a real hunt are held by `AfterTheHunt` in the tests.
- **Arrest: right.** The first officer stops 1.10 m from him, the second 0.97 m, 1.03 m between them; on his way round he comes as near as 0.75 m. He is not moved. "Nobody is looking" no longer stands there.

**Repair 9 (`9b25bec`): his own car waits. Right.** Built, 14 tests: 13 clean, 1 with the known warning, 0 failed. Twice looked: once he was arrested on the way and stood 66 m away for a minute, the car did not move from its place. Once the whole way: parked in the lane at (-8.4, -8.6), to the cafe on foot (44 m), till robbed, back: **the car is there**. Picture `r9_his_car_waits.jpg`. Police were with him before he could get in, so driving off in it was not tried.

**With this the list of phase 3 is done on the PC.** Not seen by me: officers getting back into their car (held by the tests). Open for the owner: the loud job with sound, by their own ears.

## 13. Phase 4, step 1 (from 2026-12-31, 5:18)

**Builds and tests**

| Version | 14 tests in Unreal |
|---|---|
| `76440d6`, the contract with its hooks | 13 clean, 1 with the known warning about `EndPlay`, 0 failed |
| `16c3746`, with day and night | the same: 13, 1, 0 |
| the commit after it, bulbs out by day | the same: 13, 1, 0 |
| `cde4caf` pulled at 11:01, and with point 2 on top | the same: 13, 1, 0, both times |

### Point 1: day and night (`NRTownDay.cpp`, `nr_town_looks.py`)

Works in the real city now, by `Day.Sun`, `Day.Lamps`, `Day.Signs` and `Day.Hour`: sky, sun, mist, moon, 335 lamps that go out each at its own moment, 19 glowing paints, neon and signs. The map did not have to be built again, only the material of the sky.

The same corner each time, 75 % picture size, five to seven seconds of measuring, one run for each hour:

| Hour | Average | Slowest of a hundred |
|---|---|---|
| 6.9 | 28.7 ms | 32 ms |
| 7.4 | 27.3 ms | 32 ms |
| 12.5 | 27.9 and 28.4 ms | 32 ms |
| 18.6 | 27.6 ms | 32 ms |
| 19.2 | 29.3 ms | 46 ms |
| 22 | 28.3 ms | 32 ms |
| clock runs (`-nrhour=5.6 -nrday`), 40 s | 28.5 ms | 32 ms, worst 47 |

The whole dusk with the clock running (`-nrhour=17.3 -nrday`), six pieces of 14 s one after the other, same corner: 28.0, 30.2, 28.5, 28.6, 28.3, 29.5 ms on average; slowest of a hundred 32 to 47 ms, one single picture 94 ms. So late dusk is no longer the dearest time (35 ms in the trial), because the sun and more than half of the lamps are never on together.

- **Night as approved:** brightness of the picture of 22:00 against the approved one, 0 to 255: sky 33.4 to 32.9, houses 6.7 to 6.6, pavement 2.3 to 2.4, road 14.2 to 14.6.
- **Sun and lamps:** the first try let the sun shine without shadows while more than half of the lamps burn. Then it shone through the houses: bright lines on the pavement at 6.9. Now the sun itself comes only when half of the lamps are out; until then the sky alone brings the light. Seen gone.
- The sun turns in steps of four degrees, because every turn draws its shadows anew.
- *Does the sun come into the garage?* No, seen at 12.5. *Into the shop?* Not to be seen through the window and the door; from inside not looked at yet.
- *Do lamps burn at noon?* No longer. The first version left the bulbs under the canopy of the Velvet Hour and the lamp of the telephone box burning: a leftover of 1.2 % is much for a bulb that shines sixty times as strong as a window, and things with neon on them were passed over. Repaired and seen from the same place at 12.5 and at 22. The headlights of cars burn at noon (`NRTownCars.cpp`, not mine). A teal sign far down Canal Street seemed to glow at noon; not looked at again.
- By day a thin row of bright strokes runs aslant over the brick wall in the alley beside the shop. Looked at closely with finer shadows: it stays in the same place, so I take it for real sun through a narrow slit between two houses. Left as it is.
- Not looked at yet: puddles at noon for longer than a picture, lightning by day, the way through a whole day of 24 hours, late dusk with a car chase (only standing at the corner).
- `nr_town_check.py` cannot run on this PC: it makes links to files, which Windows allows only with special rights.

Pictures: `pc_pictures/phase4/d1_morning.jpg`, `d2_noon.jpg`, `d3_evening.jpg`, `d4_night.jpg`, `d5_hideout_noon.jpg`.

### Point 2: Moreau's by day (`NRTownShop.cpp`, `NRTown.cpp`, model `SM_Shop_Card`)

- By `Day.Open`: a card hangs behind the glass of the left door leaf, "Open" on green to the street or "Closed" on red. It turns round in a second and moves with the leaf. Made by `Art/unreal/make_town.py signs`, which runs in plain Blender.
- Shut and outside a job, the shop has only its night light: 12 % in front, 45 % behind. In a job the light is as before; the change is hidden by the black picture at its start.
- The steel shutter stays with the rules (`SteelShutter`), and is also up while the shop is open. That last part is **not seen yet**: it needs a city that has learned.
- Seen with `-nrhour=7.12 -nrday`: at 8 o'clock the light goes on and the card turns. Seen at 5.9 to 6.9 and at 22: "Closed", dim. **Not seen:** the evening at 20 with the clock running (the same line of code).
- Tests in Unreal: 13 clean, 1 with the known warning, 0 failed.

Pictures: `pc_pictures/phase4/s1_shop_open.jpg`, `s2_shop_night.jpg`, `s3_shop_card.jpg`.

### Point 3: cinematic sequences (`NRScreenFilm.h/.cpp`, `NRPeopleShow.h`, `NRPeopleAct.h`, `NRHands.cpp`)

All six were played with `-nrscene=1` to `6` in the real game and repaired in several rounds.

- Two black bars, the words of the plan as a subtitle, the ring of the held key with "Hold to skip" from the first second. Prompts and numbers fade by `Scene.Blend`; voices stay readable.
- He sees himself: as Wren, standing or at the wheel. In "masks on" he lifts the mask from his chest to his face. His hands sink out of the picture instead of vanishing.
- Two lamps of its own for each sequence: warm and blue on the face, warm on the safe, broad soft ones on cars, a small one from the dials on the driver. Blurred background by the lens.
- The camera is held by hand (not with calm camera), goes nearer or to the other side when a wall or another car is in the way, and flies over the roof of his car on its way back, no longer through it. The side is chosen once per shot. Who stands right before the lens is left out.
- `-nrscenewait=24`: seconds before the first one with `-nrscene=`, to walk to where it belongs.
- **Seen, yes:** in rain, on the street, in the shop at the safe, in the car, at the garage. **Not seen:** by day; while the safe really opens (the rehearsal does not open it); really coming home with the loot; the calm camera; speed measured during a sequence.
- **Better numbers for `NRScenes.h`** (already corrected on my side, so if they are put in, tell me and I take mine out): "last car door" stands too low, the door hides whoever sits inside. Shot 1 up 1.52 to 1.62 instead of 0.9 to 1.0, shot 2 up 1.35 to 1.45 instead of 0.6 to 0.7, target ahead 0.1, up 1.16.
- Tests in Unreal: 13 clean, 1 with the known warning, 0 failed.

Pictures: `pc_pictures/phase4/s3_mask_going_on.jpg`, `s3_mask_on.jpg`, `s3_police.jpg`, `s3_safe.jpg`, `s3_car.jpg`, `s3_shop.jpg`.

### Point 4: the wave and the call-out

- **Nerve and side:** the bar beside the wave runs with `S.Front.Nerve`. "From the street", "From the alley", "From both sides" is built and shows as soon as `SideLeft` is above 0. **Not seen**, the number still stands at 0.
- **Call-out:** his name once, large and red, and a ring at the man that closes until he acts, with name and metres. When he is behind the picture's edge, the ring stands at the edge and points to him. Seen for the gasser in three real robberies, about four seconds before wave 2. Seen with numbers set by hand (taken out again) for the lineman and the marksman. Marksman, lineman and Bulldog called out in a real robbery: **not seen**, the robbery ended before.
- **Three faults found while looking, repaired:** a glow that drew a box behind the word, the mark on top of the bullets, and the name swallowed when "Back on your feet" stood there at the same moment. Now it waits for the other headline.
- Can it be read in a fight? **Yes** in the quiet seconds before a wave. In the middle of shooting: the mark yes, the name after the repair **not seen**.

### Point 5: sounds of the specialists and of the other new events

- Only from sounds that were there, no new credits: gasser two bottles that touch and three breaths in a mask; lineman hooks and pliers; marksman one bolt; Bulldog four slow steps with plates. First act: a lid and a throw, two snips, a tick, a lock. Music, city and shots step back to half for 0.6 s.
- Squad turning, bell of the clerk, horn of Augie when the way is blocked or the car is far, hunt over, hiding place in, out, checked and found, known car, surrounded, sleep and "not now" have a sound too. Quiet on purpose: `HuntStage`, `NearlyFree`, `CarForgotten`, `SceneStarts`, `SceneEnds`, `DayPart`, `StoreOpens`; each has its reason in `NRSoundHear.h`.
- **Not judged by ear.** I cannot hear here. The tests that play every event run clean.

### Point 6: outlines

- Before: at 25 m all six had the same coat and cap. Now: gasser with canvas hood and two tall bottles; lineman with a hook pole half a metre above his cap and a big cable ring; marksman with a broad stiff hat and a rifle case across the back; Bulldog with collar and shoulder plates. The helmet still belongs to the riot man alone.
- Seen at 10 and 25 m, by day and at night against lit windows: **yes**, each can be told apart. The weakest is the Bulldog in the dark, his cap is that of the others.
- To look again: start with `-nrlineup=10` (metres), all six stand in front of the player.
- For the rules: the gasser's bottles are now 1.00 to 1.66 m high and 16 cm wide each, at 12 cm left and right. If the part `Tank` is smaller, hits on the upper end do not count.

Pictures: `pc_pictures/phase4/s4_gasser_called_out.jpg`, `s6_specialists_10_and_25_m.jpg`.

### Point 13: the Velvet is a movie theater

- Same body, no night club any more: "VELVET THEATER" in red neon, a lit canopy with the films of the week, a ticket window with brass bars and somebody behind frosted glass, three cases with posters and bulbs. A reel of film with "PICTURES" hangs where the cocktail was. The second house of this kind in the city is now the "Marine Theater".
- The films are ours, their posters were already in the art files: The Long Wet Night, A Nickel for a Ghost, She Lied Twice.
- File names stay as they were (`VelvetHour`, `NeonCocktail`), because the map asks for them. `Web/export_district.py` got the new names, nothing else there changed.
- Found and repaired: thin layers of print sank into each other, because Unreal keeps the corners of a big house on a coarse grid. Black letters were lacquer and mirrored the street lamps, now matt.
- Seen by day and at night: **yes**. The second theater: **not seen**.

Pictures: `pc_pictures/phase4/s13_velvet_night.jpg`, `s13_velvet_day.jpg`, `s13_velvet_posters.jpg`. To make it anew: `make_town.py -- velvet` and `make_pieces.py -- SM_Bld_VelvetHour SM_Name_VelvetHour_0 SM_Name_VelvetHour_1 SM_NeonCocktail`.

### Point 7: the hunt on the screen

- One plate at the top: the words of `Hunts[]` and **one bar** from `Hunt.Close`. The two lamps of a police car blink while they see him, amber while they search, green when they give up. The four stars are gone.
- `Ring` over 0.35: the same plate says "Surrounded. Break out or give up" with a red bar.
- In the car, under the speed: "They know this car" or "Nobody knows this car" (`KnowsCar`).
- Map: the red circle of `SearchX/Y/R` with "They look here", cut off at the edge of the paper, and small green dots for the hiding places.
- "Nearly lost them" and "Nobody is looking" stay silent for five seconds after an arrest.
- Seen in real hunts at 16:00 and 22:00: They see you, Out of sight, They search with a growing circle, found again, arrested, back in the garage: **yes**. Only with numbers set by hand: "They are giving up" and "Surrounded". Not seen: the words about the car.
- Without a map he knows how close he is: **yes**, from the bar alone.
- For testers in the console: `nr.Wanted` (a hunt begins), `nr.At x y`, `nr.Nook n [1]`, `nr.Spot x y [1]`. Not in the finished game.
- With the old rules the bar is not empty when a hunt starts at two stars. The new `Need()` on the other branch looks right for that.

Pictures: `s7_hunt_they_see_you.jpg`, `s7_hunt_map_circle.jpg`, `s7_hunt_arrested.jpg`.

### Point 8: the hiding places

The screen is ready: a small moon with the name within 12 m while they hunt him, "Hide behind the crates" with the ring of holding, the view from inside (the dark of the place closes round the picture, each kind differently), "Hidden", "Keep still. He is looking" with a bar, "Come out". The rule is not there yet, so this was seen only with numbers set by hand.

**The thirteen places, each looked at from outside and from inside at 12:30. No wall stands in any of them, but nothing to hide behind stands there either:**

| Nr | Place | What is really there | Fits? |
|---|---|---|---|
| 0 | 21, -45 crates | the parked laundry truck stands on it | **no, move** |
| 1 | -70, -46 yard | a parked black sedan stands on it | **no, move** |
| 2 | 71, -52 dustbins | bare wall at the corner of an alley | place yes, bins missing |
| 3 | 30, 22 crates | open yard, large bin 2.4 m away | place yes, crates missing |
| 4 | 72, 17 yard | bare wall of an alley, dark | yes |
| 5 | -49, -17 doorway | open sidewalk beside a lamp and a truck, no door | **no, move** |
| 6 | -5, 30 dustbins | one dustbin and a bench | nearly |
| 7 | -9, -37 dustbins | bare wall of an alley | place yes, bins missing |
| 8 | 96, -18 doorway | sidewalk behind a telephone booth, no door | **no, move** |
| 9 | -41, -52 yard | alley, bare wall, one dustbin | yes |
| 10 | 34, -19 awning | sidewalk, the hotel's canopy is about 3 m beside it | move under the canopy |
| 11 | -70, 67 doorway | sidewalk beside a telephone booth, no door | **no, move** |
| 12 | -40, 31 crates | bare wall at the mouth of an alley | place yes, crates missing |

Free places at a wall without a car, seen the same way: (-72.2, -49.1), (-3.9, -49.1), (-44.6, -36.3), (92.9, -32.8), (-13.2, -36.4), (-9.9, -52.6). The crates that stand in the town are too low to hide a man, so I will build a piece for each kind (`ENook`) that stands against the wall, as soon as the places are settled. They need a box in the rules, or people walk through them.

### Point 9: the way for the car and the shop that changes

New models in `Art/unreal/make_town.py`, set `night` (`blender -b -P Art/unreal/make_town.py -- night`): two gate leaves with a sign, posts, a chain with a padlock and the same chain on the ground, a mink and a fox coat with a price tag, a slate board with a knife switch, a card "Out of order". `ANRTown::ShowNight` in `NRTownShop.cpp` sets them by `S.Plan`: gate at x 8.4 (y 12.05 and 16.35, open to 88 degrees by `BarDone`), both coats at the pair of `Furs`, gone when `S.Shelf[3]` or `[4]` is 2, second switch with the card on the old fuse box when `Lever` is 1. The van is drawn by the game part, nothing of it here.

- Step before the goal: `StepTexts[Task]` stands in the place of the goal with "First" above it, the mark goes to `TaskX`, `TaskY`, seconds from `TaskLeft`. New steps need only their words in `StepTexts`.
- Seen in the real shop with numbers set by hand (`nr.Night furs lever bar done`, `nr.Plan task x y left staff left warned bar done`, only for testers): gate shut, half open and open; all five fur places; switch and card; the step words for van, gate and "sent out". **Not seen:** any of it moved by the rules, because they are not on this branch yet; the knife going down when the lever is pulled.
- Three weakest things, first look: the coats looked like checked shirts (now tufts of fur, seen again: good); the gate is dark at night, only the red of the car lights shows the chain (left so, the mark points to it); the chain on the ground is hardly visible.
- Pictures: `s9_gate_chain.jpg`, `s9_fur_and_switch.jpg`, `s9_fur_on_shelf.jpg`.

**Second round (point 15, 13:55):** a bow over the gate with a caged lamp that is out by day (`Lamps` under 0.5), pale signs on both sides, and a pale plate "NO ENTRY" on the chain. Seen at 22:00 from 10 m, 3 m and from the shop's side: the lamp and the bow show the gate from afar. Picture `s15_gate_lamp.jpg`.

### Point 15: a piece for each kind of hiding place

`Art/kit/nooks.py`, written by `make_town.py -- nooks`: `SM_Nook_Doorway`, `_Bins`, `_Crates`, `_Yard`, `_Awning`. **Same box for all:** x -1.1 to 1.1, y -1.2 to 0, the wall at y 0, open end at the right (x 1.1; doorway: right half of the front, x 0.05 to 0.8).

| Piece | Height | He stands at | Way in | Looks out through |
|---|---|---|---|---|
| Doorway | 2.62 m | (-0.42, -0.38) | front, right half | slats in the storm door, 1.45 to 1.90 m |
| Bins | 2.1 m | (-0.35, -0.32) | right end, 0.5 m deep | gap between two boards |
| Crates | 1.95 m | (-0.40, -0.32) | right end, 0.6 m deep, past a low crate | gap between the upper crates |
| Yard | 2.3 m | (-0.40, -0.45) | front, right, 0.62 m wide, gate folded in | missing stone, 1.52 to 1.70 m |
| Awning | 2.6 m | (-0.35, -0.50) | right half of the front | slit between two cloths |

Boxes for the rules (solid): Doorway x -1.1..0.05, y -1.18..-1.0 and both sides 0.2 thick; Bins x -1.1..0.56, y -1.2..-0.58, and one can at (0.84, -0.90); Crates x -1.1..0.52, y -1.18..-0.66, and x 0.58..1.09; Yard x -1.1..0.22, y -1.16..-0.9, side x -1.1..-0.88, pier x 0.86..1.1; Awning nothing hard but the table x 0.46..1.02, y -1.0..-0.6.

Looked at in Canal Street at 12:30 and 22:00 with `nr.Stand model x y yaw` (new, only for testers: puts any model of the town anywhere), from the street and from inside. Three weakest things, repaired and seen again: nothing could be seen from inside, so each has a gap now; letters broke over the joints of the boards; red and bright green looked like a fair. **Not done:** they stand nowhere in the game yet. As soon as the places and the direction of each wall are settled I put them there. Pictures `s15_nooks_day.jpg`, `s15_nook_from_inside.jpg`.

### Point 10: staff only

"Staff only. Go back to the shop" with the seconds, only while it is quiet. The clerk (400) looks at him and shows the back door with the arm on that side. The words were seen by walking in with the shop open, from the rules' own `Staff`. The gesture was seen only with a test switch, now out again: from the back room the open door hides the clerk. `StaffLeft` was seen only set by hand. Picture: `s10_clerk_shows_door.jpg` (test switch, so the goal there is still the old one).

### Point 11: same night again, and the bed

Buttons "Try again, same night" and "A new night" in the paper, "Try again, same night" and "Start a new night" on the pause page. Sleeping: dark, a clock whose hands run to the new hour, then light again, 4.2 seconds (`nr.Sleep 1` for the evening). Buttons and clock seen; **the buttons were not pressed in the real game**, and the prompt at the bed was not seen: nothing sets `ENear::Bed` yet, and the use key does not call `Flow::Sleep` there.

### Point 12: words for the new events

StaffAlarm, WayBlocked, WayClear, CarFar, SquadTurns, NotByDay, NotNow, Slept and StoreOpens (only for Moreau's, within 30 m). Without words on purpose: SpecialActs (the ring closes at that moment and there is a sound), SceneStarts, SceneEnds, DayPart. `EGoal` and `EFact` did not grow. Only Slept was seen; the others are not sent yet or were not met.

### Point 14, the part that is possible now

Hour in the lower right corner on foot and on the map (`s14_map_hour.jpg`), prompts for `Bed` and `Store`. Waiting for the rules: `BedTo`, `Shut`, `CanAgain`, `Visiting`, `MarksOf`, `Rolling`, the row `films`.

Repaired here too: a line of the horn (`Also` begins with "cop:") counts as the law in `NRSoundCheck.cpp`; the note of `NotNow` says the same words as the prompt, also for -1. Built, the sound check itself was not run here.

### What was still open to look at

- *Shop from inside at noon:* the street outside is grey daylight, the room stays warm from its own lamps, one thin bright strip lies on the floor behind the window. No light where none belongs. `s1_shop_inside_noon.jpg`.
- *Closing at 20:00 with the clock running:* the light in the room goes down to half and the card turns: **yes**. The note "Moreau's closes" was not caught in a picture.
- *Sequences by day (2 and 4 at 12.5):* **yes**, both look right. `s3_mask_on_by_day.jpg`, `s3_police_by_day.jpg`.
- *Late dusk in a car chase:* **yes, smooth.** 26 seconds driving through Union Avenue and Canal Street with police after him, medium, 1920 x 1080, clock standing:

| Hour | Mean | Slowest of a hundred | Worst |
|---|---|---|---|
| 18.6 | 30.9 ms | 47 ms | 47 ms |
| 22 | 31.1 ms | 47 ms | 47 ms |

  With screenshots taken in between: 18.6, 18.9, 12.5 and 22 all 31.7 to 32.0 ms, worst about 700 ms, which is the screenshot. The words "They know this car" were seen while driving. `s7_chase_at_dusk.jpg`.
- Still not looked at: a whole day of 24 hours, lightning by day, the calm camera, the safe really opening, coming home with loot.

Tests after points 9 to 12: new build, 13 clean, 1 known warning (`EndPlay` in Metrics), 0 failed.

### Point 15: the first four new guns

Only models and hands. **Nothing is in the rules or the shop.** `Art/kit/arsenal2.py` draws them, `Art/unreal/hands/make_guns.py` fits the hands and writes `guns2.glb` and `guns2.json` (45 s), `make_hands.py -- guns2 clips pictures` makes the Unreal files, `nr_hands.py` brings them in. The files in `Web/` are as they were. In Unreal: `SM_Gun_Sparrow`, `_Courier`, `_Doorman`, `_Canal` whole (up to 4,500 triangles, for a table or a shop), and `SM_H_<gun>_<piece>` for the hands.

| Gun | Five pieces that can be changed | Moves by itself | Right hand at (mm) | Left hand at (mm) |
|---|---|---|---|---|
| Sparrow, 7 | barrel, sight, magazine, grip, action | body, trigger, shell | (-57, -23, 0) | free |
| Courier, 8 | barrel, sight, magazine, grip, action | body, trigger, hammer, shell | (-68, -37, 0) | free |
| Doorman, 2 | barrel, sight, magazine (two shells), grip, action (hammers) | body, trigger, lever, loader | (-88, -38, 0) | (128, -37, 0), goes with the barrels |
| Canal, 15 | barrel, sight, magazine, stock, action | body, trigger, shell | (-113, -17, 3) | (222, -39, 0) |

The number behind the name is how many rounds the model was drawn for, not a rule. Places are x forward, y up, z right, from the middle of each gun.

| Gun | How it is loaded | Time | Time when empty |
|---|---|---|---|
| Sparrow | the box drops, the left hand pushes a new one in; empty: the slide stays open and the thumb lets it go | 1.5 s | 1.85 s |
| Courier | the same, with a heavier gun | 1.75 s | 2.1 s |
| Doorman | the lever, the barrels fall open, two shells fly out, two new ones go in together, shut | 2.4 s | 2.4 s |
| Canal | the left hand changes the box; empty: the right hand pulls the handle | 2.1 s | 2.75 s |

The clip follows the clock of the rules, so another time may be chosen. Every gun also has `fire`, `dry` and all the moves the first four have (run, vault, knock down, bag and so on). These were made but not looked at one by one.

**For the testers:** `nr.Gun courier` puts that gun into the hands, `nr.Gun courier reload .6` holds a move still at that part, `nr.Gun` alone gives the hands back to the rules. Not in the finished game. The number at the bottom still belongs to the gun of the rules.

Looked at in the garage at 20:00, from the hip, aimed, and at moments of loading. Weakest things, repaired and seen again: while he loaded the Doorman his arm covered a third of the picture (it comes up from below now); the carbine's strap was too wide and too light; his fingertips hid its front sight (both sights are 7 mm higher, the eye nearer). All four were shot and loaded with the keys in the garage after the repairs (14:23): flash, shell and loading come from the right places. The four old guns were looked at again from the hip and aimed: as before. **Not judged:** the speed of the moves in real play and the sounds; they have none of their own yet. `NRHandsCheck.cpp` knows the new numbers (8 guns, 125 nodes, 145 clips) but there is no compiler for it here: please let it run.

Pictures: `pc_pictures/phase4/s15_gun_<name>_hip.jpg` and `_aim.jpg`, and `s15_gun_doorman_load.jpg`. Tests after it (14:19): 13 clean, the known warning, 0 failed.

### Point 16: the workbench from close by (2026-12-31, 14:55 to 15:14)

**The bench** (`Art/hideout.py`, `Art/workshop.py`, part of `SM_Hideout_Room`): oil stains and rings on the wood, painted outlines behind the tools on the board, a lamp on an arm, a chest of 18 small drawers, a green mat with a leather edge, an oil can, a tin of screws, a brush. The vise was there already. The lamp really lights the mat, only when he is within 12 m.

**From above** (`NRHandsBench.h`, `ANRHands::ShowBench` in `NRHands.cpp`): the eye goes down to the mat in half a second. The gun lies there with its five loose pieces, his hands rest beside it. One move of 2.9 s: old piece off, laid aside, new one taken, put on, pressed. The left hand does barrel and sight, the right one magazine, grip or stock, and action. The other hand keeps the gun still. A slip of paper beside the new piece has one plus and one minus (`Fitting` in `NRScreenHud.h`; the words are examples).

**For testers:** `nr.Bench courier barrel` (sparrow, courier, doorman, canal; barrel, sight, magazine, grip or stock, action). `nr.Bench courier barrel .4` holds the move still there. `nr.Bench courier` shows only the view. `nr.Bench` goes back. E or the left button makes it faster, once more leaves, walking away leaves too. Then he holds that gun with the new pieces on it; `nr.Gun` gives the guns of the rules back.

Looked at four times. Repaired and seen again: the lamp was so bright that the mat went white; the hand that keeps the gun still covered it; the old piece lay under a hand; a longer barrel stuck out at both ends; bits of old shadows stayed on the mat (Unreal keeps shadows of what has moved; the lamp now draws them anew while he works); one press of E did two steps; a piece fitted before was gone from the gun at the next one.

**Not done or not seen:**
- **The new pieces of the Canal have no models of their own.** They are the old ones, longer, taller or broader. With this gun the old magazine is laid into the loose stock, and that stock is so long that it leaves the picture.
- The first four guns cannot lie there: they are not made of five pieces.
- With the Doorman the move for the barrel takes the fore wood along, and its magazine is two loose shells.
- No sound yet. Not judged in motion, only in pictures from the running move.
- For the ordinary keys the rules do not know the bench: whether the left button also fires the gun there was not tried.

**The five new pieces of the Courier** (`courier_new` in `Art/kit/arsenal2.py`, models `SM_H_courier_new_*`, 15:15 to 15:27): a longer barrel with a brake at the muzzle, a white bead in a ring with a leaf between two ears behind, a longer magazine with a sleeve of horn, broad plates of red wood, a light action of dull steel with long windows. Each hangs on the node of the old piece, so all moves of the hands fit without a change. Looked at three times: the red wood looked like orange plastic, the action first like the old one, then white; both repaired and seen again. Seen on the gun from the hip, aimed and at three moments of loading. The flash of a shot still comes from the end of the old barrel, 45 mm too far back. `NRHandsCheck.cpp` now expects 140 nodes (with the Sparrow and the Doorman); it cannot run on this PC.

**The five new pieces of the Sparrow** (`sparrow_new`, 15:28 to 15:37): a longer barrel with a brass cap, a broad white bar in front and a wide notch behind, two rounds more with a foot of brass, black horn plates, a blackened action. Weakest, repaired and seen again: the eye was too far from so small a gun; the right hand reached across the left for magazine and grip, so these two now lie on the right with both pistols; the paper card covered the gun. Not repaired: its sight is too small to be told from the old one while it lies on the mat.

**The five new pieces of the Doorman** (`doorman_new`, 15:38 to 15:43): barrels 8 cm longer with bands of brass and black fore wood, a white bead on a ramp, green shells with a tall foot of brass, hammers with a wide thumb rest, a black grip wound with brass wire. Repaired and seen again: reaching far to the left for the hammers tore the right sleeve; the action now lies on the right with both long guns. Not repaired: aimed, his right hand covers much of the view (that was so before), and while he loads, the fresh shells are still the red ones.

Pictures: `s16_bench_walk_up.jpg`, `s16_bench_piece_on.jpg`, `s16_bench_canal.jpg`, `s16_courier_pieces.jpg`, `s16_courier_all_new.jpg`, `s16_sparrow_magazine.jpg`, `s16_sparrow_all_new.jpg`, `s16_doorman_all_new.jpg`.

## Real pictures

In `Docs/pc_pictures/phase3/`, names with `r4_`, for parts 6 and 7 `r5_` and for parts 8 and 9 `r6_`, 1920 x 1080, medium, only saved as .jpg: driver's seat, signs in the garage, garage, shop, shop door, Union and Quay board, café window, car at the railway post, test room.

## For the Creative engineer

**New, 2026-12-31, 23:00: please take the crash repair into `main` soon.** Whoever presses Q in the car before he has drawn a gun falls out of the game. See "From the seat of the car".

**New, 2026-12-31, 20:10: hiding place 10 is the brightest corner of the street.** At (34.55, -19.75) he stands under the lit canopy, one step from the globe lamp on the steps and the lamp at the door, before a lit window. It works, but nobody would believe it. My proposal: about 5 m further west, before the dark end of the hotel and the dark doorway next to it (about x = 28 to 29.5), or leave it out.

**Nothing to do any more:** the calls "Hey! You!" and "Freeze!" with nobody in sight. That was my own sound layer, not the rules, and it is repaired (see "Shouting, hair and shoes").

**Done with `009fd0a`, checked here. 2026-12-31, 19:15: a comment swallows half of the camera behind the car** (`Core/NRDrive.h` line 1119, since `a094ee9`). `// over the roof of a van, not through it` stands in the middle of the line, so `Cam.Fov`, `Cam.Roll` and `Cam.Shake` after it are never counted. Measured in the game: the view stays at 93.8 degrees from standing to 42 miles an hour, the lean at most 0.5 degrees, and a hit does not shake. Repair: put a line break after `not through it` (or move the comment to the end). Nothing else is needed; the view reads all three already (`NRGameRun.h` 194, `NRGameView.h` 161). A test that drives at 20 m a second and asks for `Cam.Fov > 70` would have caught it. I did not change it, the file is yours.

**2026-12-31, evening. The owner said: "Your working full time now do not stop."** So this chat makes no more pauses until they say otherwise.

- **Hiding places, looked at from outside at noon and at 22:00, and three from inside:** all pieces stand at their real spots, against their wall, open end free. *One to move: number 10, "under the awning" (34.2, -19.7).* Nothing covers him there: he stands on the open pavement between two windows of the hotel; its canopy is about 2 m further left, as seen from the street, over the door.
- At the spots 3, 10 and 11 the prompt "Take the car" comes first, because a parked car is near. In front of the shop, at (2.2, -3.4), it also hides "Go in, as a customer"; at (2.2, -1.5) it is right.
- When he goes in, I turn his eyes to `OutX`, `OutY` (`NRScreen.cpp`, `View.Face`). Before that he stared at the wall.
- New for testers: `nr.Press options`, `nr.Press tab.Play`, `nr.Press pause`: as if that button of the menu had been clicked.

**Phase 4, from point 16:**

- The view of the bench needs from the rules: a place and a key to start it, which gun and which piece, and that nothing else happens with E and the left button while it is on. What is fitted I would like as one number for each gun and piece (0 is the old one). The names, the plus and the minus come from you; the card has room for about 24 letters a line.

**Phase 4, from point 9:**

- **The second switch at (3.3, 6.0) is exactly before the stock room door**, so it cannot hang on a wall there. It hangs now on the glass wall right of that door, at (3.86, 6.70), 1.42 m high. Please let `Fuse()` for `Lever` 1 be (3.4, 6.1) or leave it: he can reach it from there. The way from the fuse box to the shop does not cross it.
- A fur in the window place hangs before the small radio with the lamp at (3.65, 1.15), one on a shelf before the goods. Stand places 0.6 m in front of them are free.
- The bed needs `ENear::Bed` and the use key to call `Flow::Sleep`.

**Phase 4, from point 3:**

- **He was arrested while a sequence played.** With `-nrscene=5` the police saw him in his car; the shots went on and at the end he stood arrested in the street. `bDanger` should also be true when an officer is after him close by, not only when he is hit.
- `MarkAt(EMark::Squad)` takes the nearest police car anew in every picture. If two are about, the shot can jump from one to the other. Better: choose one at the start of the shot and keep it.
- *Done (evening):* every car has a number of its own on its plates now, made from its `Id` in `NRTown.cpp`; the digits are in the model.

**From the shift of 2026-12-31:**

- *Done with repair 9 and seen:* **the car he drove himself vanishes.** Left in the lane at (-9.2, -8.5), he went on foot to the cafe (44 m), robbed it, and 16 s after he had left the car it was not there any more. I think it is `NRDrive.h` line 1280: a car without a driver, older than 60 s, goes as soon as he is 40 m away and has not been able to see it for a second. For strangers' cars that is right. The last car he drove himself should stay, at least until he takes another one or is some hundred metres away, or every small robbery with a parked car ends on foot.
- *Done with repair 8 and seen:* the two officers of an arrest stand apart; `SameKeys` compares again.
- *Repaired with repair 7. Seen at 3:31: a car that came only to look drives off again. After a real hunt not seen, the tests hold it:* **a police car that has been after him never gets out of a jam again.** Seen in 3 of 3 runs. The cause is read in the code, not tried: `Dispatch()` turns a patrol car into `EDriver::Police` (`NRDrive.h` 909). When nobody is wanted any more its role is `None` and it does `Cruise(C, 9.f, false)` (878), but passing, turning back, shunting, backing up and `Think` in `Cruise` all ask for `By == EDriver::Traffic`. It also goes away only beyond 40 m and out of his sight (907). Idea: once `Heat == 0` and its officers are back in, make it `EDriver::Traffic` again. A test for it: his car in the lane, a short chase, then ten minutes.
- **An officer who has caught him shoves him along the pavement.** In both runs he stood still and was pushed 2.6 m in 3 s (from 35.21, -3.44 to 33.39, -1.53) before "Arrested" came, without a key. The officer keeps running to his very spot (`Stroll(P, Past(P, Goal), 4.7)` in `NRDrive.h`) and `World::Past` moves him out of the way. Better: the officer stops about 0.9 m before him. That would also repair the next point.
- The officer's face then fills a third of the picture, from about half a metre.
- **Both officers come round the same end of the car**, one behind the other. If they are meant to take one side each, the second one needs the other way.
- A woman in a red coat stood at the postbox in front of the shop for the whole ten minutes, without a move from the spot.
- E held longer than about 1.5 s gets him out of the car and straight in again. The key should be let go first.

**Before:**

- The 14 tests pass with your new version (12 clean, 2 with a warning, 0 failed). New warning: `NickelRain.Trial.SameKeys` says the rules have changed since `trial_path.txt` was written, so that path was **not compared**; it wants `trial_check --write` once.
- `Tools/check_ways.py` (on neither side of the list): it laid equal boards on one line together into one in the middle, and its filter for street names never worked. Both repaired; it now also judges Foundry Road.
- `Source/NickelRain/Game/NRTown.cpp` stands on neither side of the list of files. I changed `ChooseShadows` in it.
- The guns do not fire while he strolls through the city, so police could only be called by a car theft that somebody sees. If that is meant so, nothing is to do.
- Another shot at speed, if wanted: fewer lamps that shine into the shop from the street. Without the street lamps it saves about 4 ms, without the light of signs and doors about 3.

## Your list of the afternoon, points 3 to 8 (looked at on 2026-12-31, 17:30 to 18:20)

| Point | What I saw or did | |
|---|---|---|
| 3 Drawn where the rules have it | Four nights in a row, the choice of the rules written into the log (`NR NIGHT furs lever bar alley`): the laundry van in the way on 3 of them and gone on the fourth, there the gate with its chain; the furs in the pairs 2 and 0; the second switch on the right wall each time | Right. Pairs 1 and 3 and lever 0: only with `nr.Night`, earlier |
| 4 Own sounds | Officer at the call box begins, is through; both sides at once (one whistle answers the other); police at the place of the car; a hand on him against the ring round him; van, gate and police each clear the way with a sound of their own. Words on the screen for each | Built in, the check of all cues passes. Seen in play: call box and turns. **Not heard by anybody yet** |
| 5 Heights | The skylight: he knocks, then the panes come down from up there. Before, the break threw splinters of wood at the floor | Seen: dust while he hammers, the panes fall, the first officer comes down inside |
| 6 First minute | Patrolmen in the street, first wave from about 45 s, voices in time | Seen |
| 7 When all lie | "Sal gets up. It is not over", a rising chord and a cymbal | Built in, not met in play |
| 8 Small | Number plates: see above. The camera behind the car beside a van: see "The small checks of the evening" | |

Also repaired: when somebody else fired near him, the light of the flash burned his whole picture white. "Put the mask on" stood in the middle of the picture for the whole look round; now nine seconds.

The Canal has its five pieces of its own (`canal_new` in `Art/kit/arsenal2.py`), its long stock has its own place on the mat, and the flash of all guns comes from the end of a longer barrel.

## Your list of 6:15 pm (2026-12-31)

Built with `f2fa3f5` and newer. 14 tests: 13 clean, the known warning, 0 failed. Plates and `SM_NeonCocktail` were brought in again with the look of the town: 14 checks, none bad.

| Point | What I did and saw | |
|---|---|---|
| 1 A lost job says why | Banner for 2.6 s with a hint: "Nobody is left standing", "They have you", "They stopped the car", chosen from the state. Your reason can replace that | First one seen, the two others not |
| 2 "You are down" | "Nobody is left standing. Your revolver still works." when all three lie | Built, not met: the job was lost in the same moment |
| 3 "Try again, same night" | Only when `Flow::CanAgain()`, newspaper and pause | Seen where there is one |
| 4 While a sequence runs | Was already so: hands, marks and all of the screen go out with `Scene.Blend` | Nothing changed |
| 5 The eleven lines | Two choices each in `NRScreenWords.h`, as text | "It rings. You or me?" and "Front door. Watch it." seen |
| 6 The wave's nerve | Waits for your repair | Open |

For testers: `nr.Safe` nobody of the crew is hurt, `nr.Frail` every hit fells one of them, `nr.Roof` the two nearest officers climb to the skylight now.

**How the old guns became five pieces:** nothing in `Web/data` or `Art/kit/arsenal.py` changed. `Art/kit/arsenal4.py` draws them with the old recipes and only sorts each bit of the body into its piece; `make_old.py` writes `guns3.glb` (30 s), and `make_hands.py -- old clips pictures` hangs it into the old nodes by name, so all moves and hands stay as they were. One thing looks different on purpose: the spur of the Alderman's hammer is 4 mm lower, because it stood in front of its sights.

**Step 2, point 1:** the bench is in `NRHandsBench.cpp`, what it shares with the hands in `NRHandsWork.h`. The tests are as before. `NRScreenShop.h` comes with its first page.

**Step 2, point 4, pieces that have their models** (all in the pictures of the bench and in the hands; `nr.Bench courier barrel 2` puts the second kind on, `nr.Fit courier 1 0 2 0 1` puts five on at once):

| Gun | Kind 1 | Kind 2 |
|---|---|---|
| 4 Sparrow | all five | all five: silencer, fine sight, quick magazine, slim grip, heavy action |
| 5 Courier | all five | all five, the same |
| 6 Doorman | all five | all five: short barrels, fine sight, two shells on a plate, slim grip, heavy hammers |
| 7 Canal | all five | all five: silencer, fine sight, quick magazine, slim stock, heavy action |
| 0 Alderman | all five: 5 cm longer barrel, tall sight, cylinder of bright steel for strong shells, broad grip, light hammer | all five: short barrel, fine sight, quick cylinder, slim grip, heavy hammer |
| 1 Harbor | all five: 9 cm longer barrel, tall sight, long tube, broad stock, light slide | all five: 8 cm shorter barrel, fine sight, short tube with a wide mouth, slim stock, heavy slide |
| 2 Riveter | all five: 7 cm longer barrel, tall sight, drum of fifty, broad stock, light bolt | all five: 5 cm shorter barrel, fine sight, drum of thirty, stock of steel rod, heavy bolt |
| 3 Longshore | all five: 8 cm longer barrel, wide scope, long magazine, broad stock, light bolt | all five: 11 cm shorter barrel, long thin scope, short magazine, slim stock, heavy bolt |

For the lead: **all eighty** may get their bit in `PartReady`. Fitted pieces are numbers 0 to 2 in `nrh::Fitted` now, as `S.Fit` will be. With a silencer the flash is small and hardly lights the wall, and the shot is a dull puff.

### The small checks of the evening (19:00 to 19:30)

| What | Seen | |
|---|---|---|
| Loading the revolver | His own sleeve covered the whole gun while the new rounds went in. The gun is held higher and turned to him now; old rounds out, loader, turn and closing are all in sight | Repaired |
| The door at 7:30, at 7:55 pm and by day | "Shut. Moreau's opens at eight", "Closing. Come back after eight", "Go in, as a customer" | Right |
| In the open shop | The line of keys said "E: Door", but the door stands open and the key only brought "Not while the shop is open". The key is gone from the line, the panel says "Walk out of the front door to leave" | Repaired |
| "Port Sorrow" after a visit | Does not come again | Right |
| Camera behind the car beside a parked van | Three drives close past the van at (-50, -14.9), about 1,200 pictures: the eye rises to 2.3 m and never comes nearer than 3.2 m to its middle; not cut open once | Right, but see the fault at the top of "For the Creative engineer" |
| Speed at night with the small lights | Pictures per second, 11 pm, medium: garage 32.6, street 32.7, alley 32.4 and 32.7, four hiding places 32.5 to 33.0, square 32.7. By day: garage 32.4, street 32.6, square 32.9. Slowest of a hundred 47 ms | As before |
| The Doorman loads in 2.0 s | The hands still read well in held pictures | Right |

14 tests: 13 clean, the known warning, 0 failed.

### Sounds of the workbench, of the silencer and of the four new guns (19:30 to 20:00)

Everything from sounds the game already has, no credits used. `nr.Hear 1` is new for testers: every sound that begins is written into the log.

- **Workbench:** the gun is laid on the mat; then each place has its own row at the moments of the hands: a thread for the barrel, a small screw for the sight (six ticks), the gun's own magazine, wood for grip and stock, the works for the action and a dry click at the end, because he tries it. Laid aside, taken, pressed home, done. Cut short with E: only the end is heard. Seen in the log for eight changes on seven guns, each at its moment.
- **Silencer:** a dull puff, a fifth as loud, without echo, and the works of the gun (Sparrow and Canal written down; `Ears::bSilencer`). How far officers hear it is yours (`Loud` .35).
- **Sparrow, Courier, Doorman, Canal** had the voice of the revolver. Now each has its own pitch, echo and loading sounds (`GunVoices` in `NRSoundDesk.h`, `Loads` in `NRSoundHear.h`, numbers 4 to 7 as in `nrh::GunNames`). `Shot` with `Value` 4 to 7 works already, also for other people.
- **Old fault, repaired:** sounds shorter than one picture of the game were over before Unreal began them. At 30 pictures per second nearly every tick was lost: the dial of the safe, the steps of a riddle, a thing that lies there ticking. In the log before: 1 of 6 ticks, now 6 of 6.

**Not heard by a person yet.** The log proves which sound, when and how loud, not whether it sounds good.

### After repair 1 of the rules (until 20:30)

| What | Looked at in the game | Result |
|---|---|---|
| Why a job is lost | Lost twice with `nr.Frail`. Banner, line under it and the newspaper take their words from `nr::Losses` and `R.Why`; the line under "You are down" from `Job::DownSay()` | "Nobody is left standing" and its newspaper: right. The other four reasons come from the same list, not seen |
| The bar of the wave's nerve | It filled up in red, so it looked like growing danger. Now it turns green at 0.7 and the card says "They are about to run"; the first wave explains it once: "Every officer who falls fills the bar. When it is full, they run" | Right, the wave broke after it |
| Gas in the second wave | Gas in all five loud jobs, in the shop. The name "Gasser" stands there about 10 s before. The canister can be seen flying, 1.3 s; the cloud fills the corner he stands in, the picture swims; 5 m further the air is clear | Right, there is a way out. I made the trail of the canister thicker; that trail itself is not on a picture yet |
| Hiding place 10, beside the hotel steps | From the street and from both sides at 22:30 | **Looks wrong at night**, see "For the Creative engineer" |
| Hide or car | Walked from the car to the wall in a hunt: "Take the car" down to about 2.7 m from the wall, "Hide beside the hotel steps" from 1.5 m, then hidden | Right |
| Names on each other | The specialist's name now looks for a free spot, also when he is in the picture. Names keep off the row of keys at the bottom too. Looked at with 1280x720 and words at 160 % (`nr.Text 1.6`, new for testers, changes no setting): gas man, three partners, goal, wave card, subtitles | Nothing lies on anything in ten pictures. The plain check `NRScreenCheck.cpp` cannot run here, please run it |
| `NRHandsCheck.cpp` | New number: 232 nodes (145 clips as before) | Please run it |

**With `009fd0a` from `main`:** built, 14 tests: 13 clean, the known warning, 0 failed. The camera behind the car is right again: the view opens from 91.5 to 98.1 degrees (before always 93.8) and leans a little.

Found on the way and repaired: the shadow behind a prompt had a bright hole in the middle, so words looked doubled; large words were lost in front of the lit signs, now a soft dark band lies behind them and behind "You are down"; "1 shots" in the newspaper; "They have you" could mean friends or police, for an arrest it is now "You are arrested. They must trade for you".

### Shouting, hair and shoes (20:30 to 20:50)

| What | Before | Now, seen or heard in the game |
| --- | --- | --- |
| Police shouting in the pause | "Freeze!" and "Hey! You!" with nobody in sight | In a loud job of 3 minutes: no police line from 124 to 163 s, the whole pause. Before the alarm a patrolman who sees the mask should now say "Hey. What's with the mask?" in place of "Drop it!"; **not heard yet**, in two tries he did not walk past |
| "Sully" under a policeman's words | The line is lent from the watchman, his name came with it | It says "Policeman" |
| Hair | Smooth, with pale blotches; the back of a woman's head was a chequer of blocks | Strands from the crown down, waves without blocks, no glare. The material draws the strands (`nr_people.py`), the model lost the lobes that made the blocks (`characters.py`, only `SK_P_Woman` made anew) |
| Eyes, skin | The eyes of dark faces were white spots; pale squares on the cheeks | The iris is there, the squares are gone. From 2 m away the whites are still a little strong on dark faces |
| Shoes | Silver | Brown and black leather |

For testers: `-nrlineup=2.2 -nrlinewho=1` puts the crew and people of the city side by side, after six seconds from behind. `nr.Hear 1` now writes down every spoken line with the phase of the job too (`NR SAID`).

14 tests: 13 clean, the known warning, 0 failed. After the tests only the shine of the shoes changed.

### Walls, alley, gate (20:50 to 21:05)

Six places of the street, at 15:00 and 22:30. The three weakest things and what became of them:

| Weak | Why | Now |
| --- | --- | --- |
| Large brick walls looked like fur | In `Art/nr_textures.py` the soot was stretched sideways in place of downwards, for brick and limestone | Painted anew (only Brick and Stone). The material also lets the wall vary slowly over several metres, so the tile of 1.8 m does not repeat (`brick` in `nr_town_looks.py`) |
| The alley behind the shop was black at night | Its lamps have 4 candela and lit only the wall | A shaded lamp at each of the twelve alley lamps and at the two over the name of the cartage house, and the same two on the next street: 26 candela, 9 m, down and away from the wall (`down` in `nr_plan.py`). They throw no shadow; in the back room no light comes through the wall. Between x = -7 and 1 it stays dark on purpose |
| The gate of the cartage house was a black hole by day | Tin as dark as asphalt | Lighter tin (`BldTin`); the slats can be seen. It stands in the shade and is still dark |

Speed at 1920x1080, medium, loud job: alley 32.8 pictures a second, back room 32.4, shop 31.6 (slowest of a hundred 47 ms), as before. 14 tests: 13 clean, the known warning, 0 failed.

**Not run here:** `Tools/check_street.py` and `nr_town_check.py` need symbolic links, which Windows does not allow here. Please run them; your stand-in for Unreal now also needs `SpotLight`, `inner_cone_angle`, `outer_cone_angle` and `set_actor_rotation`.

### A fight from behind the gun (21:05 to 21:15)

Looked at: the first shot picture by picture, a fight on the street, the first two waves from inside the shop.

| What | Result |
| --- | --- |
| Loose arms in the picture | A partner who aims from right behind the shoulder showed only his hands and his gun. Whoever stands closer than 1.05 m with his head outside the view is no longer drawn (`ArmsOnly`, `NRPeopleShow.h`). The same fight again: no loose arms; the very same spot did not come up again |
| Brick beside a lamp | The edges of the bricks glared white. The relief is half as deep now, the glare is gone |
| Muzzle flash, case, loading, sight, wave card, gas | Right, nothing to repair |

## Streets, hideout, menus and a hunt (2026-12-31, 21:50 to 22:05)

Looked at from a player's view: six streets by day and at night, the hideout, the shooting lane, the map, the pause, the settings, a drive with a hunt. The three weakest things, repaired and looked at again:

| What | Result |
| --- | --- |
| Windows by day | They were flat orange boards. By day they are dark glass now, at night they glow as before (`dayglass`, `gloss` in `nr_town_looks.py`) |
| The clock of the Ferry House | It always showed twenty to twelve. It follows the hour of the game now: seen at 3:00 pm, 8:15 pm and 9:00 pm (`NRTownSky.cpp`) |
| The garage window at night | It glowed white as at noon. It is dark glass at night now (`NRTownDay.cpp`) |

`M_TwnBrick` with the new `place(m)`: made again, no `Failed to compile Material` in the log of the game. Tests: 13 clean, 1 known warning, 0 failed. Speed not measured again. Picture: `pc_pictures/s21_windows.jpg` (left before, right after).

## From the seat of the car (2026-12-31, 22:20 to 23:00)

Looked at: the car from the seat and from behind, looking back, dawn and dusk (6:30 am and pm) in three streets, the title, the planning board, all pages of the settings. Weakest was the seat:

| What | Result |
| --- | --- |
| **The game crashed** when he looked from the seat without ever having drawn a gun (key Q, or the setting "Driver seat") | Mine, since `81b743f` (18:29): `PieceOf` in `NRHandsBench.h` read the name of gun -1. Repaired in `PieceOf`, `Worn` and `Reach`; new test `NickelRain.Hands.NoGun`. Driven again on the same way: no crash |
| The mirror was a blank plate | It shows what is behind him (`NRHandsMirror.cpp`, `M_Hands_Mirror`): 320 x 92 dots, 15 times a second, 90 m far, without shadows and without the light of the sky. At the lowest quality it stays dark glass. Speed from the seat 32.5 pictures a second, 32.1 to 32.7 in the runs before, from behind 32.2 to 32.3: no difference to be measured |
| The dials of the car glared white | Darker and softer (`VhDial` in `Art/kit/vehicles.py` and `manifest.json`) |

Tests: 15, of them 14 clean, 1 known warning, 0 failed.

**A mistake of mine, repaired:** commit `No more crash ...` wrote over `NRHandsTests.cpp`, and with it the tests `NickelRain.Game.Hands` and `NickelRain.Game.Fx`. The next commit brings both back. Please take both commits together. My test script now compares the tests that ran with those in the code and on `main`.

**Not seen:** the mirror of the lorry (its place is only worked out from the model). The needle in the dial on the board does not move, it is part of the model; the speed stands in the corner of the picture.

Picture: `pc_pictures/s22_mirror.jpg` (left before, right after).

## The hands at work (2026-12-31, 23:00 to 23:30)

Looked at: smashing the glass, filling a bag, the back door, the drill, the office, the shop by day as a customer, the newspaper after a loud night. Weakest three:

| What | Result |
| --- | --- |
| He pried the back door open with empty hands | Both hands on the pry bar, in heaves that grow stronger (`Arms::Pry` in `NRHandsRig.h`). The skylight and the grate use the same move; seen only at the back door |
| The window of the back door was a flat grey plate | A real window with its bars: from the alley he sees into the lit stock room (`doors()` in `Art/kit/pawnshop.py`; `make_town.py -- backdoor` makes only this model). Only to be seen through: the rules are as they were |
| At the drill his sleeve hid the work | The arms were crossed: the move came so from the browser. The hands change places (`Arms::Uncross`) |

Tests: 16, of them 15 clean, 1 known warning, 0 failed. New: `NickelRain.Hands.Work` (both hands on the bar, arms not crossed, no jump).

**For whoever runs `NRHandsCheck.cpp` against the recordings of the browser:** the jobs 3, 4, 5 and 14 differ from them now, and that is meant so. I cannot run that check on this PC, it has no compiler for it.

**Seen on the way:** the line "Hey. What's with the mask?" comes, as words on the screen.

**Not seen:** the mirror of the lorry; the last second of the drill move, in which the hands let go (the test holds only that it does not jump).

Picture: `pc_pictures/s23_work.jpg` (left before, right after).

## More work for the hands, and the seat of the truck (2026-12-31, 23:30 to 23:50)

All moves of the hands that are held for a while, looked at one by one with `nr.Work <job> <0 to 1>` (new for testers: holds the hands at that part of a job, changes nothing in the rules). Weakest three:

| What | Result |
| --- | --- |
| Lifting, holding and loading a bag (jobs 20, 21): the fingers of the right hand pointed at his own chest | The hand is turned about its back, the strap stays where it is (`Arms::Strap` in `NRHandsRig.h`). As he throws, it joins the old move again; **the throw itself not looked at again** |
| Tying (22): the rope stood in the air between two empty fists | The coil lies in both hands and turns with them (`Arms::Bind`) |
| Shutter (7): nine seconds of empty hands | He turns the pry bar like a crank, with both hands. Seen in held pictures in the shop, **not at the shutter itself** |

`NickelRain.Hands.Work` now covers these three too. Tests: 16, of them 15 clean, 1 known warning, 0 failed. In `NRHandsCheck.cpp` the jobs 7, 20, 21 and 22 now differ from the recordings of the browser as well, and that is meant so.

Before and after: `pc_pictures/s24_hands.jpg`.

**For the Creative engineer: from the seat of the truck one sees no mirror and no dashboard.** Looked at with `nr.Truck` (new for testers: the car he sits in becomes a truck). The eye sits too high and too far ahead: the ceiling fills the upper quarter, the mirror is out of the picture. In the model the inside of the sedan is moved by only (.07, .262), but the eye by (.42, .52). Tried here, looked at by day and at night, then put back, because `NRTrialView.h` is yours:

- `Trial/NRTrialView.h`, `Seat`: `Tall` .52 to **.262**, `On` .42 to **.07**, `B` from -.36 to **-.42** for the truck.
- `Game/NRHandsSums.h`, line 24 (mine, must change in the same step or the hands leave the wheel): `A` .30 to **-.05**, `H` 1.82 to **1.562**, and -.36 to **-.42** for the truck. Say when yours is in, or change both.
- `Game/NRPeopleShow.h`, line 46 (mine): people who sit in the truck have the same .42 and .52. I have not looked at them from outside.

With it: dashboard, mirror with the street behind him, and a wide window. Left as it is, right the trial: `pc_pictures/s24_truck.jpg`.

## Repair 2 of the rules, looked at in the game (from 2026-12-31, 23:50 to 2027-01-01, 0:26)

| Your question | Answer |
| --- | --- |
| "Tie up a customer", "Patch yourself up": do the words fit at the largest size? | **Yes**, at 160 % in three lines, nothing cut off. Shown with `nr.Plan`, not yet met by themselves in a job |
| Does the marker glide or jump? | It jumped. **Now it glides** and a ring opens round it; to a place more than 12 m away it still jumps (`Glide` in `NRScreenHud.h`). The marker on the policeman at the car uses the same code, not seen yet |
| The marksman: glint and name in time? | Name and call-out come about 2 s before the wave. **There was no glint**, only a small triangle for half a second. Now light flares on his rifle and stays until the shot (`Glint` in `NRFxSums.h`), the triangle stands above it. From behind the window blind he is hidden, there only the triangle helps |
| Pause of 20 s: does anything promise more? | The bar counted from 40 s and began half empty. It begins full now, also with hostages |
| Does "Get in the car" stand out? | It did not: no headline at all, and an empty bar. Now "The last push. Get in the car, in the alley, behind the shop", the bar runs down, then "They catch their breath. 0:08" |

Found on the way and repaired:

- **The marksman stood on air.** Five of his seven places (`Posts` 0 to 4) are in front of a bare wall. A small iron balcony hangs there now (`SM_Perch`, set `perch` in `make_town.py`, placed in `NRTownSky.cpp` from your list). If you move a place, the balcony goes with it. Places 5 and 6 are on roofs; of 6 I saw only the edge from below.
- **When they cut the power the shop was black.** A little blue light comes in from the street now (`GloomCandela` in `NRTown.cpp`). Dark, but he finds the door.

New for testers: `nr.Wave 3` (this wave is called out now), `nr.Push` (bags in the car, it rolls in), `nr.Post 0..6` (the marksman goes there).

Tests: 16, of them 15 clean, 1 known warning, 0 failed. Picture: `pc_pictures/s25_marksman.jpg`. All of this was made to happen with the tester commands and `nr.Safe`; nobody has played a whole loud job with it.

### Your two changes of midnight

- **Seat of the truck:** right, seen at night: dashboard, mirror with the street in it, hands on the wheel. People in the truck have the same numbers now (`NRPeopleShow.h`), but I saw **nobody sitting in one**, so that is not checked.
- **Hiding place 10:** right. Dark, seen from both sides and from inside at 22:30; it does not touch the hotel's lit windows. It stands before one dark window of the house number 88 next to it, whose top shows above it. That looks like a porch and can stay. "Take the car" still comes first there when a car is parked close by.

## The ways in and the way out (2027-01-01, 0:26 to 0:52)

Places nobody had looked at yet: the skylight, the cellar grate, the film when the last car door shuts. The three weakest things, all repaired and looked at again:

1. **"Climb to the skylight" was a bare wall.** An iron ladder goes up there now (`SM_Way_Ladder`), and his hands go up the rungs before they take the bar (`Arms::Rung` in `NRHandsRig.h`).
2. **"Lift the cellar grate" was a paving stone.** There is a grate now (`SM_Way_GrateFrame`, `SM_Way_GrateLid`). It opens with the work and stays open.
3. **The film at the car:** a trash container stood before the doors, nobody sat in the car, and its plates changed when he drove off. Now the eye looks over the container, all four sit inside, and the plates stay `SM 8039` (`NRScreenFilm.h`, `NRPeopleShow.h`, `NRTown.cpp`). Why it was empty: from its second picture on the film hands over `Extras`, and with them the seats were left out.

Models: set `waysin` in `make_town.py`, placed in `ANRTown::ShowWays` from your `SkyOut` and `GrateOut`.

Tests: 16, of them 15 clean, 1 known warning, 0 failed. Picture: `pc_pictures/s26_waysin.jpg`.

**For the Creative engineer:**

- On the ladder only his hands move, the eye stays on the ground. If the eye rose about 2 m during `EDo::Skylight`, it would be a climb. That is in the rules and the view, so yours.
- The words "Climb to the skylight" and the full ring are still there for a moment when he already stands in the shop.
- Before the crew is aboard he sits in the car without hands on the wheel, and its mirror is an empty plate. I can do that, if `S.Mine` is set from the moment he gets in, or if you tell me another sign for it.

## The five secrets of the town (2027-01-01, 0:53 to 1:12)

Photographed sixteen places of the town from a walker's view. The three weakest things:

1. **The secrets told of things that were not there.** The town rewards whoever looks around, but at the place was only ground.
   Now there stand, where the rules have them: a chair and a crate with a burning lantern, a flask, a cup and notes (behind Moreau's);
   a telephone with its own lamp in the alley, whose lamp blinks when it rings; a letter behind a strap on a post of the elevated railway,
   with a chalk arrow and a lamp, and it is gone once it is read; a station clock under the water tower, five minutes late, whose case opens on a tin mask and a key.
   The fourth secret is a tune on the horn and needs nothing. New words at the letter and the ringing phone: "Read the letter", "Pick up the phone".
2. **The words of a find never came.** The screen always said "Port Sorrow keeps small things for people who look".
   `Hud::Fresh` dropped the way to the words. Now every find shows its own name and its own text, long enough to read.
3. **The coat in the café looked like a grey shell, the lamps of the bank had corners.** The coat is a wool coat with lapels, sleeves and folds now; the lamps are round.

Seen in real pictures at night (each find) and by day (all but the open clock). The phone and the letter were found by pressing the key; the clock was opened with the new test command `nr.Find 4`,
not by solving its riddle. The blinking of the phone's lamp was not looked at.
Tests: 16 ran, 15 clean, 1 known warning (Metrics), 0 failed. No material failed.

![The four finds](pc_pictures/s27_secrets.jpg)
![The coat](pc_pictures/s27_coat.jpg)

**For the Creative engineer:**

- The names of the secret places in `Art/district.py` (a page behind the pipes, a cat with a key, chalk marks, a wrong clock, a bed under the water tower) do not fit the order of `Secrets` in `NRDrive.h`.
  So the clock of the fifth secret is under the water tower, while the street clock on the square is the place of the tune on the horn. I built what the texts in `NRDrive.h` say. If you change the order, my things follow `Secrets[k].At`, but the post for the letter and the wall for the phone do not.
- At 21:30 nobody sits in the café.
- A street lamp stands right before the door of the bank.

## The ends of the long streets and the back yards (2027-01-01, 1:19 to 1:58)

**From the list:** the ladder and the grate stood twice. The town was built again with `BY_GAME` and the spot at the zero point looked at: nothing stands there any more.

Sixteen new places photographed at eight in the evening. The three weakest things:

1. **The Ferry House and Radio Sorrow had flat yellow paper behind their windows.** Now one looks into a waiting hall (benches, ticket counter, the board with the next boats, clock, posters, the gate to the boats)
   and into a studio (piano, microphone, music stands, "ON AIR"), a lobby with a desk and two lifts, and a waiting room. They are for looking; nobody can go in. `hall()` and `lobby()` in `Art/landmarks.py`.
2. **The back yards were black at night.** Every house has a lamp over its back door, but most gave no light. They shine now, and fifteen yard lamps (`SM_YardLamp`) hang on the walls (`yard_lamps` in `nr_plan.py`).
   They read the hiding places from `NRNooks.h` and keep 6.5 m away from them; two hiding places were looked at and are still dark.
3. **Pier 9 was a dark door.** Two lamps over the gate, big numbers, a striped foot, bollards, a sign.

Seen at night and by day. Speed at night: 30.6 to 31.2 ms in the yard, in the lane behind it, at the Ferry House and in the street of the shop, so the new lamps cost nothing one could measure there.
Tests: 16 ran, 15 clean, 1 known warning (Metrics), 0 failed. On the way my own helper hid `nooks()` in `nr_plan.py`, and the town was built without its houses; seen in the next pictures, renamed, built again.

![The halls, the pier, a yard](pc_pictures/s28_halls.jpg)

**The coat in the café (your note of 1:30) and the check of what is solid.** `Tools/check_solid.py` runs on this PC now, with the Python of Blender and the compiler of Unreal; nothing was installed.
It found the coat, and two new bollards at Pier 9 in which one could stand. The coat is a little slimmer and hangs closer to its stand, the bollards stand at the wall.
The check passes: 0 spots in all five questions. `Art/view_shapes.py` was run too, so `Trial/NRViewShapes.h` is new. I run both after every change of a model in the town from now on.

**For the Creative engineer:**

- `nr_town_check.py` does not run on this PC (it makes links, which Windows does not allow here). Please run it once with the 459 lamps.
- With more light in the yards, please check that the rules about being seen do not count on darkness there. I changed only what one sees.
- The windows of the bank on the square and of Sorrow Electric were still flat here; done in the next part.

## The bank and the power house (2027-01-01, 2:03 to 2:20)

No new list and no split of step 2 yet. Photographed at nine in the evening: the bank from its street and from Lantern Square, Sorrow Electric from near and from far, the map. The three weakest things:

1. **Meridian Bank had pale paper in its tall windows.** Now one sees the banking hall: columns, two chandeliers, tellers behind brass bars, stairs to a gallery, and up there the round door of the vault under "SAFE DEPOSIT".
   From two streets and from the square. `banking_hall()` in `Art/landmarks.py`.
2. **Sorrow Electric had the same.** Now a turbine hall: three green generators, a red crane, pipes, the switchboard with its dials on a gallery. `turbine_hall()`.
3. **The foot of Sorrow Electric was a black wall.** Now four lamps, the gate with a big 1, the door of the night shift with light behind its glass, a warning sign. The name has a dull board, so the moon no longer makes a white blotch on "SORROW".

Both halls are for looking; nobody can go in. Their lamps are seen from 130 m away, because one drives towards them down a whole street.

Seen at night and by day, twice at night. `check_solid.py`: 0 spots in all five questions. Speed at night: 29.4 ms at the bank, 30.3 before Sorrow Electric, 30.6 from 60 m away.
Tests: 16 ran, 15 clean, 1 known warning (Metrics), 0 failed. Not good yet: by day the name of Sorrow Electric is hard to read, because its tubes are dark and the board shines grey.

![The bank and the power house](pc_pictures/s29_bank.jpg)

**For the Creative engineer:** the vault in the bank is only a picture of a promise. If a bank job comes one day, the hall is 17.9 by 10.7 m, its floor lies at 0.6, the gallery at 5.0, the door of the vault in the middle of the back wall.

## Blank walls, the street under the railway, neon by day (2027-01-01, 2:19 to 2:41)

Sixteen places that had not been looked at, each at nine in the evening and at three in the afternoon: the second theater, Bell's Court, Chandler Street, Foundry Road, Quay Road, Cannery Street, under the railway. The three weakest things:

1. **Bell's Court and the sides of the corner houses were huge blank walls.** Twelve of them carry an old painted advertisement now: Gull Laundry, Owl Cocoa, Comet coffee, Neptune Sardines, Radio Sorrow, Sorrow Electric; all our own.
   The paint lies on the bricks, they show through, and in places the rain has taken it off (`M_TwnGhost` in `nr_town_looks.py`, set `ads` in `make_town.py`, `wall_ads` in `nr_plan.py`). Six have lamps. The other sides carry way signs already.
2. **Under the railway it was black at night.** A lamp hangs in every bay along the streets, 14 of them (`rail_lamps`).
3. **By day the neon names could not be read.** A tube without current is pale glass now, not black. Seen on the Marine Theater and on Sorrow Electric, which also got a darker board.

Seen twice at night and twice by day. 497 lamps. Speed at night: 29.6 ms in front of Bell's Court, 30.5 and 30.6 under the railway.
`check_solid.py`: 0 spots in all five questions, `NRViewShapes.h` is renewed. Tests: 16 ran, 15 clean, 1 known warning (Metrics), 0 failed.
**Seen now:** the second theater, by day and at night. **Still not seen:** the front of the newsstand (a parked truck stood before it).

![Advertisements and the railway](pc_pictures/s30_ads.jpg)

![Neon by day and at night](pc_pictures/s30_neon.jpg)

## The looks of step 2, before the split: the three shops (2027-01-01, 2:41 to 3:21)

The new list of 2:45. **Point 1, the three shops: seen,** open and shut, by day and at night. New: `Art/stores.py`, set `stores` of `make_town.py`, `STORES` in `nr_plan.py`, `Game/NRTownStores.h`.

- **Canal Hardware** (-68.94, -20.2): its own front in green, two windows full of tools, a wall of hammers over a hundred small drawers, the counter in the doorway. 8 to 18.
- **The gun seller** (-64.94, -56.44): a steel door without a sign. By day a shut hatch with a slit, at night the hatch is down, a red shade burns, guns on the wall and on a crate. 21 to 5.
- **Low Tide Salvage** (62.94, -41.32): the roller half up, a plank over three drums right across the gate, tires, a heap, steel plates, car doors, an engine on a chain. 7 to 19.

A man stands behind each counter while it is open (ids 951 to 953) and turns to whoever comes near. Shut: the leaf or the roller with a card that names the hours.
Repaired after the first look: too much light inside, text wider than its card, a heap that was a shiny blob. `check_solid.py` found a gate with nothing in it that stopped him, and two counters one could lean into; now 0 spots with everything open and 0 with everything shut.
Speed: hardware 28.4 to 29.0 ms, gun seller 29.6 to 31.5, scrapyard 29.9 to 30.1. Tests: 16 ran, 15 clean, 1 known warning (Metrics), 0 failed.

**Point 2, the bench split: was done already.** The bench is in `NRHandsBench.cpp` (218 lines) and `NRHands.cpp` only calls `ShowBench`.

**For the Creative engineer:**
- `Tools/check_doors.py` says "missing SM_Shut_Cafe at -68.9, -20.2": that is the hardware shop, please take it out of its list.
- `Tools/check_solid.py` does not know what changes with the hour: `plan.stores(man)` in `nr_plan.py` has it, `when` is Open or Shut. I ran it both ways here.
- The hours stand in `NRTownStores.h` until `CityClock` knows `EStore::Hardware`, `GunSeller` and `Scrapyard`; then `StoreOpen()` asks it. `Art/district.py` is not touched.
- At the hardware shop he can step 31 cm into the doorway; the counter begins 68 cm in, so he is within reach at about (-66.54, -19.9).

![The three shops](pc_pictures/s31_stores.jpg)

## The looks of step 2, before the split: the safe, the garage in five steps, lane, lift, car wash (2027-01-01, 3:23 to 4:12)

Points 3 to 5 of the list of 2:45. Point 2 (the bench in a file of its own) was done already.

**Seen in the running game at 21:00** (`pc_pictures/s32_garage.jpg`, `pc_pictures/s33_lift_wash.jpg`):

- **The money in the safe** (`nr.Pile 0..5`, or `nr.Pile dirty clean`). The safe is hollow now, with a door of its own that swings open and a small lamp inside. Clean money is straight bundles with a paper band on the upper shelf, dirty money a heap of loose notes, rolls in rubber bands and a sack below, each with its word. Five sizes each; `nrt::PileOf(Dollars)` in `NRTownStores.h` has the edges of the contract.
- **The garage in five steps** (`nr.Home 1..5`): 2 the oil drum becomes a stove, four more lamps and a long one over the bench; 3 a hoist with an engine on it, boards with tins, tyres on a pole; 4 rug, wall lamps and records by the radio, two boards with trophies, two front pages, a poster; 5 checkered floor, chrome, the name in neon, a turning plate with a 4. Every step keeps what was there before.
- **The lane** (`nr.Range 1 0 1`): three steel men at 6, 9 and 12 m that fall on their backs and stand up again, and a slate. Its words are there, **its figures are not**: they come with `Desk.Offers[0]`. Without the command the three old boards stand there as before.
- **The lift** (`nr.Lift 0..15`; 1 tyres, 2 boot, 4 plates, 8 engine): the sedan up on its rails with each part to be seen on it. The same four models fit the driven car (x ahead, origin on the ground in the middle); putting them on it is `NRTownCars.cpp`, not mine.
- **The car wash** (`nr.Wash 1` dark and for sale, `nr.Wash 2` his): a roof over the way from the yard gate, a tiled wall with hose, wax and brushes, prices, neon.

**Speed:** garage 30.3, 30.5, 30.1, 31.7 and 30.5 ms at steps 1 to 5 (limit 33), lane 29.0, lift 30.3, car wash 30.3 ms.
**Checks:** `Tools/check_solid.py` (it sees the safe and all five steps now, they are in `plan.town()`), `check_doors.py` and `check_ways.py` PASSED. 16 tests ran, 15 clean, 1 known warning, 0 failed.

**Weakest, and repaired:** boards, a kettle and a bell stood within 3 cm of his eyes (found by `check_solid`); tyres pale in the glare of a lamp; foam like coins; the slate cut off by the fence; the price board behind a brush. My safe door first had the name of the pawnshop's safe door (`SM_Safe_Door`) and replaced it for some minutes; it was never committed, mine is `SM_Home_SafeDoor`.
**Still weak:** the trunk on the tail is a plain block; "DIRTY" on the lip of the safe is half hidden from above.

**For the Creative engineer:**

- All numbers come from testers' commands until `M.Game.Purse` is there. Then `NRTownHome.cpp` reads `Home`, `Dirty`, `Clean`, `Business`; that is mine to join.
- Lane, lift and car wash are hidden in the normal game, because the rules know no boxes for them. Needed (house frame of `hideout.py`): targets (4.95, 19.95), (5.75, 22.95), (4.35, 25.95), each .68 wide and .1 deep, in place of "target 5, 10, 14"; the slate (3.78, 16.7), .84 wide.
- Car wash, in the town: middle (-68.5, 27.12); six posts .24 square at x -71.4, -68.5, -65.6 and y 24.47, 29.77; a wall from x -71.4 to -65.6, y 29.84 to 29.92, 3.3 m high; pipes .07 thick at x -69.8 and -67.2, y 24.82 and 29.42; brushes .36 thick at x -71.4 and -68.5, y 24.8 and 29.44. Free between them: 4.5 m, so the way home stays open for a car. Roof at 3.45 m.

## The alleys (2027-01-01, 4:13 to 4:46)

"The split of step 2" is not on `main` yet, so one round on my own parts. 14 views of alleys and yards at 23:00 and 6:36. **The three weakest:** the long walls were bare brick beside him and overhead; several alleys were black at night; the same row of five posters hung on all 40 boards.

- **Walls** (`Art/alleys.py`): ten fire escapes on the blank sides of the corner houses, with windows, steps, pots and bottles; washing on lines across the alley (25); fans, pipes, meters and cables between the back doors (24). All of it hangs higher than 2.6 m or flat on the wall, so nothing new stops him and the rules know nothing new.
- **Light:** six lamps on wires where no lamp was near. Hiding places stay dark (7 m), and the alley behind the pawnshop is as it was.
- **Posters:** five big bills of our own (a circus, the night boat, a mayor, a soap, the film "The Last Train to Sorrow") on 32 of the 40 boards, never the same one side by side. The others keep the old posters.
- Places: `bills()` and `alley_things()` in `nr_plan.py`.
- **Found by the checks:** a washing line hung before the board that leads to the shop from Union Avenue. It is gone; `check_ways` passes again.

**Measured:** 32.0, 30.8 and 30.5 ms in three alleys at 21:00 (the limit is 33.3; the first was 30.5 before the last lamp). No failed material. 16 tests ran, 15 clean, 1 known warning, 0 failed. `check_solid`, `check_ways` and `check_doors` pass. Looked at twice more, last at 21:00. Picture: `pc_pictures/s34_alleys.jpg`.
**Still weak:** the boards at the mouth of the alley behind the pawnshop are dark at night, and a wall right beside him without a lamp is still nearly black.

## Your list of 4:50, points 1, 2 and 4: parts on the driven car, step 2 of the garage, the boot (2027-01-01, 4:47 to 5:02)

1. **Parts on the car he drives:** `nr.CarParts 0..15` (1 tyres, 2 boot, 4 plates, 8 engine, as `nr.Lift`). `FitCar()` in `NRTownCars.cpp`; the trunk, plates and pipes lean with the body, the tyres turn and steer. They only go on the black sedan's body. They stay on when he gets out: until the rules know his own car, it is the last one he drove (`W->OwnId`).
   - Looked at from the chase camera, from the seat (ahead and behind), and standing beside the car. Nothing is in the way ahead. In the mirror and through the back window one sees the top of the trunk.
   - The coarse tyre is drawn 3.5 % smaller when driving, so that it stands on the road at the height of the hub that the rules know.
   - Not seen: the front wheel at full lock from outside.
2. **Step 2 of the garage:** two warm lamps and a stronger glow of the stove. One sees it at once from the door. 30.5 ms.
4. **The boot:** a leather trunk with a curved lid, laths of oak, belts with buckles, brass edges, a lock, a handle, labels of hotels and two dents.

**Measured:** 30.3 ms from the seat, 30.5 ms in the garage at step 2. 16 tests ran, 15 clean, 1 known warning, 0 failed. `check_solid` passes. Picture: `pc_pictures/s35_car_parts.jpg`.

**For the Creative engineer:** the split needs the car's own number, or a flag "his own", on `CarPic`, so the parts do not go to a car he only borrows.

## The three guns of step 3 (2027-01-01, 5:05 to 5:28)

Only models and hands, as with the first four. **Nothing is in the rules or the shop.** `Art/kit/arsenal5.py` draws them, `Art/unreal/hands/make_three.py` fits the hands and writes `guns4.glb` and `guns4.json` (35 s), `make_hands.py -- guns2 clips pictures` and `nr_hands.py` as before. Their numbers in the hands are 8, 9 and 10.

| Gun | What makes it its own | Five pieces | Moves by itself | Right hand at (mm) | Left hand at (mm) |
|---|---|---|---|---|---|
| Night Owl, 10 | its silencer is built in, a flat rib over it, a bolt with two ears, an owl's eyes in the grip | barrel, sight, magazine, grip, action (bolt) | body, trigger, shell | (-67, -34, 0) | free |
| Magistrate, 6 | breaks open at a hinge, blue steel, red wood, slots under the rib | barrel, sight, magazine (cylinder), grip, action (hammer) | body, trigger, lever, ejector, rounds, loader, shell | (-57, -39, 0) | free |
| Typist, 30 | its switch is three typewriter keys (S, 1, 30), the handle is a fourth with a T | barrel, sight, magazine, grip, action (bolt) | body, trigger, shell | (-64, -47, 0) | (136, -38, 4) |

The number behind the name is how many rounds the model was drawn for, not a rule.

| Gun | How it is loaded | Time | Time when empty |
|---|---|---|---|
| Night Owl | the box drops, the left hand pushes a new one in; empty: the bolt stays back and the thumb lets it go | 1.6 s | 1.95 s |
| Magistrate | the left hand pulls the barrel down, all six fly out at once, six new ones go in together, shut | 2.5 s | 2.5 s |
| Typist | the left hand changes the box; empty: the right hand pulls the key | 1.9 s | 2.45 s |

One shot of the Typist moves for 0.13 s; quicker than that and the next one cuts it off.

**Sound:** no takes of their own, no credits used: an old bang, lower for the Magistrate, higher and shorter for the Typist. The Night Owl always gives the dull puff of a silencer. Not listened to.

**Looked at** at 14:00 in the garage: hip, aimed, one shot each, moments of loading, and each from close by on the workbench. Weakest things, repaired and seen again:

1. While he loaded the Magistrate his sleeve covered half of the picture, even the cross in the middle. The hand now comes from below and the gun is held lower; the cross stays free. The sleeve is still big for half a second.
2. The Typist's left hand stood away from the wood with a stiff thumb. It lies round it now.
3. The wood under its barrel was a block with steps; it has a round nose and finger hollows now.

**Still weak:** the six fired cases of the Magistrate still have their bullets, as those of the old revolver do. The knob of its loader shows through the glove for a moment as he lets go. Running, vaulting and carrying with these guns were made but not looked at one by one.

**No pieces to buy for them yet** (the first four got theirs later). So `nr.Bench magistrate` only shows the gun from close by, and `nr.Bench magistrate barrel` does nothing.

`NRHandsCheck` outside of Unreal: 181,465 right, 0 wrong, with all eleven guns. 16 tests ran: 15 clean, the known warning, 0 failed. Picture: `pc_pictures/s36_three_guns.jpg`.

## Repair 4, the end of a hunt (`7b3bb71`), in Unreal (2027-01-01, 5:33 to 5:40)

Built, 16 tests. Then three hunts at 3 pm, normal, in which the clock was set by a tester command, so nobody had to run for four minutes first. **One try each.**

| What was tried | What happened | Repair |
|---|---|---|
| An officer shot with the pump gun from 9 m, clock at 285.6 s (giving up begins at 270 s) | the clock stood at 120.6 s half a second later, a second car came, officers round him, arrested 18 s after the start | **right** |
| Hidden in place 3 with the mask on, clock at 275 s | over 13 s later, both cars gone. Then he came out and stood there masked: no new hunt for 50 s | over: **right**. The mask: the nearest officer was 32 m away, so this says little about the 45 s of mercy |
| Officers getting out and in again | their number on foot went up when a car arrived and down when it left, nothing in between | **nothing wrong seen**, in these three hunts only |

**Not tried:** thrown out of his car in the last seconds. In the run meant for it he was arrested before I set the clock.

**New for testers:** `nr.Hunt 1` writes twice a second how the hunt stands and how near the police are, `nr.Wanted 285` begins a hunt that is already that old, `nr.Officer 9` puts him nine metres in front of the nearest officer, `nr.Officer` only turns him there. Not in the finished game.

**Seen on the way, repaired and seen again:** in the hiding place he held the long gun up across the narrow gap through which he looks out. He puts it down now and takes it up again as he comes out (place 3; the other places were not looked at again).

## The two camera checks that failed (reported in `PROGRESS.md`): repaired (5:54)

**My fault, not the alley pieces themselves.** `Art/view_shapes.py` put everything it gets from `signs()` into the eye's list without its turn. All signs of the way stand straight, so nobody noticed. The posters on the boards of the side streets are turned by a quarter, and became walls of 4.5 m across the street that nobody could see; the camera behind the car went round them or stood in them.

- Every piece now goes into the list with its own turn and mirror. Posters are left out: they lie flat on a wall the rules know.
- `trial_check`: 1 of 18,286 places inside something (35 before, 18 are allowed), 10,447 passed, 0 failed.
- `game_check`: in and out of the car at 1,500 narrow places, never through anything (2 before in my run), 27,454 passed, 0 failed.
- Both run here now. I run them, with `check_ways`, whenever something new hangs in the streets.

## Empty cases, and the last three of the ten new guns (2027-01-01, 5:59 to 6:30)

**Empty cases:** old revolver and Magistrate now throw out open cases without bullets. Seen at the Magistrate. At the old revolver they fly behind his hand, so the one picture I took does not show them.

**The last three, models and hands only.** Numbers in the hands 11, 12, 13. All ten exist.

| Gun | What it is | Rounds | Loading | Empty |
|---|---|---|---|---|
| Stevedore | automatic shotgun; its magazine is a small crate of pale boards, its bolt a cargo hook | 8 | 3.3 s | 4.0 s |
| Ridgeback | hunting rifle with a lever and a folding ladder sight; the case flies out, he puts one cartridge in | 1 | 2.2 s | 2.2 s |
| Foundry | automatic rifle of cast iron with ribs and a red knob, which the left hand pulls | 25 | 2.9 s | 3.5 s |

**Looked at** at 14:00 in the garage: aimed, moments of loading, running; then vaulting and carrying with all six new guns. Weakest things, repaired and seen again:

1. His right glove covered the picture as he aimed the Stevedore and the Ridgeback. Sights higher, eye further forward.
2. The lever of the Ridgeback turned the wrong way.
3. Loading the Foundry and the Ridgeback happened below the picture.

**Still weak:** his left thumb is a brown spot in the lower half of the ring of the Ridgeback. One shot each was not looked at. Their sounds are old takes at another pitch, no credits used, **not listened to**.

`nr.Gun <gun>` now also knows `vault`, `carry` and `draw`. Before, it showed him standing still and said nothing.

Picture: `pc_pictures/s37_last_guns.jpg`.

**For the Creative engineer:** the crate and the box go in whole, not shell by shell, so an interrupted load gives nothing. The Ridgeback has no glass: "a sight" is a ladder sight; a telescope could be a part to buy. With one round in it every shot is followed by a load.

## The cafe at night (2027-01-01, 6:20 to 6:35)

- **Guests:** three in the evening: a man at the counter, a couple in the booth by the window. One in the forenoon, five at noon, one late at night. Who sits there is settled while he is further than 36 m away.
- **A waitress** with a white apron. She does what the rules of the till say: "Nobody is looking" and she stands at the urn with her back to him, "Eyes on you" and she looks over the counter. So he sees it now and need not read it.
- Masked and with a gun in the room: all of them put their hands up. They calm down as soon as he puts it away or leaves.
- **The neon sign** said CAPER. All texts of the game say Comet, so the sign does too.
- Only a picture (`NRPeopleRooms.h`), no people of the rules: he can walk through them, they cannot be hit, they call nobody. Not during a job.

Picture: `pc_pictures/s38_cafe.jpg`.

**For the Creative engineer:**

- **The lamp before the door of the bank is not moved.** It comes from the loop over `segments()` in `Art/district.py` and stands at (88.54, -17.06), the middle of the bank is x 89.44. The rules know it as solid, so I cannot move it in the picture alone, and the list says not to change `district.py` yet. Please take it along with the split: in that loop go on while `abs(lx - (C[1] - 9.5)) < 6 and abs(ly - (S[1] + 3.14)) < 1`. I then build the town again.

**Tests after all of this:** 16 ran, 15 clean, the known warning, 0 failed. `NRHandsCheck`: 183,429 right, 0 wrong, with 14 guns. `trial_check`: 10,447 passed, 0 failed. `view_shapes.py check`: right. `game_check` was not run again; nothing solid changed.

## Round on my own parts: the small robberies can be seen and understood (2027-01-01, 6:35 to 7:05)

Looked at in the free walk at 19:30: hotel and newsstand. **The three weakest things:**

1. **Hotel and newsstand were as empty as the cafe had been.** Now a clerk in a red suit stands at the desk, one or two men read the paper in the armchairs, and a man stands in each newsstand.
2. **Nothing said that the small robberies exist.** At the till, the desk, the newsstand, the truck and the telephone no word and no key stood on the screen. Now: "Empty the till" with its ring, or "The till. Wait until she turns her back" while somebody looks.
3. **"Nobody is looking" came in the hotel and meant the cafe next door.** Each place has its own words now ("The waitress turns her back", "The clerk leaves his desk"), and only within 6 m, the truck 11 m. The hotel tells it everywhere, because one telephones from the street.

**Seen in one go, 21:30:** telephone, the clerk walks round his desk to the elevator and is gone, the cash drawer, "Easy money $90", and he stands at the desk again. Then the cafe and the newsstand with their words. **Not seen:** the till and the newsstand emptied to the end, the newsagent with a customer, the truck.

**The cafe is open all night now**, as its sign says: waitress and newsagent are there whenever the store is open or the rules let him rob it, so only between five and six nobody. One guest until two. (This replaces what the part above says about closing time.)

**A cash register** stands on the end of the counter. `check_solid` found that whoever climbs over the counter there went through it with his eye. It is let into the counter now: ALL PASSED.

**Still weak:** at the thigh of some guests on the stools a small piece of leg shows through the coat.

**Tests:** 16 ran, 15 clean, the known warning, 0 failed. `check_solid`: all passed. `check_ways`, `view_shapes.py check`: right. `trial_check` and `game_check` were not run again.

Picture: `pc_pictures/s39_small_jobs.jpg`.

**For the Creative engineer:**

- **From the open front of the phone booth he can not telephone.** `Drive::SmallScores` and `Hidden` measure 1.7 m to (8.9, -2.0), which is behind the booth. The booth stops him in front at 1.75 m. It works from the side and from behind. 2.3 m would do, or the place at (8.9, -3.6).
- After a robbery `bEyes` stays as it was until the store is ready again, up to seven minutes. In the picture I bring them back after nine seconds.
- `StoreHours`: cafe until 23:00 and newsstand until 20:00, but both can be robbed until five with somebody's eyes on him. I put people there. If you want them shut at night, the robbery there needs no eyes.

## The Comet has one dark hour (2027-01-01, 7:10 to 7:50)

The list of 6:55 said: shut at eleven, sign TILL ELEVEN. That was built and seen, then the list took it back. **What stays of it:** the cafe has a house of its own (`SM_House_Cafe_Comet`), and what is only there while it is open or shut is apart: `SM_Store_Comet_Open` (lamps, neon, cups) and `SM_Store_Comet_Shut` (the same lamps dark, chairs on the table, a small lamp at the till, a card CLOSED, FIVE TO SIX, a mop). The signs say ALL NIGHT again. Made by the set `cafe` of `make_town.py`.

- **When:** `nrt::CafeDoor` in `NRTownStores.h`. Open while the store is open or the rules let him rob it, so dark only from five to six. A change of `StoreHours` or `RobTo` is enough to move it. It never changes while he stands within 13 m, so nobody vanishes before his eyes: seen at eleven with the first version, he stayed in it until 23:10, went across the street, came back and it was dark.
- **No word about the waitress** while nobody is there.
- The lamps of all shops are now hidden instead of switched off, because dusk switches the same lamps. Looked at: cafe 5:20, 13:30, 21:30, 23:30; hardware shop 5:20 and 13:30.

**Tests, with the chase repair of `main` (be69ff2):** 16 ran, 15 clean, the known warning, 0 failed; `check_solid` all passed; `trial_check` 10,447 and `game_check` 27,454 passed, 0 failed. The chase repair itself was not played.

Picture: `pc_pictures/s40_comet_shut.jpg`.

## Your list, point 1: the whole loud job, played in Unreal (2027-01-01, 8:01 to 8:43)

**How:** `nr.Play <skill 0..2> [style] [folder]`. Your test player (`Tests/job_bot.h`, `Tests/drive_bot.h`) sits at the keys of the real game: he presses keys, turns the head, drives, and the rules, the screen and the sound do not know that it is not a person. The log says what he sees (`NR_PLAY`), and one picture is taken of every kind of moment. New file `NRTownPlayer.cpp`, empty in a finished game. For it one line came into `NickelRain.Build.cs` (the folder `Core` for the tests' own includes).

**Three jobs, 22:00, from the door to the end:**

| | Level, skill | Ended | Bags | What happened |
|---|---|---|---|---|
| 1 | easy, 1 | lost after 357 s: "Caught on the way home" | 8 | three waves, marksman, last push, one partner traded back. Caught beside the car in Canal Street. The driver of the tests was counted in pictures instead of steps, my fault, repaired |
| 2 | normal, 2, text 160 | **paid $1,740 after 400 s** | 8 | four waves, drill stuck twice, gas, arrested partner traded back, 60 s behind two squad cars, lost them, garage |
| 3 | normal, 2 | **paid $1,740 after 365 s** | 8 | to look at the repairs below |

**Your questions:**

- **People in the loud start: yes.** The clerk and the customers stand on the floor, none in a counter. Through the window one sees the clerk at once, through the door a woman in red.
- **The two new steps: yes.** They fit at 160, three lines at most, and the key is filled in (V, E).
- **The sign: yes, calm.** In job 2 it changed 75 times, never in under a second, mostly after 2.5 s or more. In job 1 it stood three times for under a second because the drill jammed, in job 3 twice (0.3 and 0.0 s), each time before "Fill up your ammunition". After a trade it says "Keep them in the shop" for 1.2 s although nobody can be seen who runs: that one is superfluous.
- **The reasons of a loss: yes.** The four longest (gas, Bulldog, partners fell, handcuffs) looked at with text 160: two lines in the banner, two in the newspaper, nothing cut off. `nr.Lost 1..11` shows any of them.
- **The telephone: yes,** by the list of sounds (`nr.Hear 1`): it rings at 0.44 to 0.50, his own gun is at 0.8 to 1.3, and Augie says it ("It rings. You or me?"). Nobody has listened with his ears yet.
- **The two patrolmen in the pauses: not seen.** The test player looked elsewhere in the pauses. Still open.
- **The marksman: partly.** Banner "A rifle, high up. Watch for the glint", Dot's words, red sign and glint came every time. A hit through the glass was not photographed.
- **The safe is not filmed** while police are near: right, in all three jobs.
- **"1 seconds"** is repaired in the part of the screen.

**Weakest in my own parts, repaired:**

1. **The gunstock turned white** under the lamps while he aimed. What lies at his cheek is now in the shadow of his head. In job 3 this was not in yet, because Unreal had kept the old material (see the disguises below). Seen after that in the shop under its lamps, twice: no white.
2. **When everybody fired in the back room it turned white.** All flashes together now have a limit. Seen in job 3: no white room.
3. **Up to seven small signs for bags** stood over each other at the edge of the picture. Bags that lie together are one sign: "5 bags". Seen in job 3.
4. **"Nobody knows this car"** came while "They know this car" stood at the speedometer. It is told only if it is still true after a second and a half. Not seen wrong in job 3, but the moment itself was not photographed.

**For the Creative engineer:**

- On the way home the driver of the tests stands or creeps often (0 to 3 m/s with full gas wanted, in each of the three jobs). He may be stuck at something: whether it is his steering or the street I do not know yet.
- **The ring in the lower right picture of `s40_comet_shut.jpg`:** only the direction he looks in. That word and its ring always stand in the middle of the picture, wherever the till is.

Picture: `pc_pictures/s41_loud_job.jpg` (jobs 2 and 3; below on the right still the old "Nobody knows this car").

## The chase before a squad car (point 1, 9:02 to 9:13): not proven

- `nr.Wanted 272` with nobody near: over after 11 to 15 s, three times.
- **Before a squad car: not reached.** In two tries a real hunt (`nr.Wanted`) brought two officers on foot who arrested him after 8 to 11 s, while the first car was still 66 m away. He was back at the garage before the circle began. I need a way to set a squad car before him, for example `nr.Wanted 272 20`, a car 20 m away.

## Parts to buy for the six new guns (point 3, 7:55 to 8:30)

- **51 new models** (`Art/kit/arsenal7.py`), two kinds for every place where your list asks for them: barrel, sight, magazine, grip or stock. Night Owl, Magistrate, Typist (a silencer among its barrels), Stevedore, Ridgeback (its telescope), Foundry.
- The front sights moved onto their barrels, so that a longer or shorter barrel takes its sight along.
- Seen on the bench, each gun with both kinds; aimed through all twelve sights; four fitting moves with their cards. The bench steps back for the long rifles.
- **For the rules:** `View.bScoped` must become true for the Ridgeback with its telescope. Until then the glass is black when he aims.
- Not looked at: whether the loading hand passes through the telescope.

Picture: `pc_pictures/s42_gun_parts.jpg`.

## Five disguises (point 4, and point 9 of step 3, 8:36 to 9:20)

`nr.Suit 0..5`, with your numbers: 0 own coat, 1 watchman, 2 telephone man, 3 waiter, 4 policeman, 5 second coat. `nr.Suit 3 2.1` sets him 2.1 m before himself, as in a tall mirror.

| | Whole figure | In the first person |
|---|---|---|
| 1 watchman | black coat, black cap with a shining peak, railroad lantern | black sleeves, brown wool gloves |
| 2 telephone man | work jacket, blue bib and trousers, soft cap, leather bag of 62 cm for the Typist | tan sleeves, tan leather |
| 3 waiter | white jacket, bow tie, long apron, tray with bottle and two glasses | white sleeves, white cotton |
| 4 policeman | blue coat, cap; the small star has no words | blue sleeves with gold braid, black leather |
| 5 second coat | light trench coat, flat tweed cap | light sleeves, brown leather |

- **The watchman and the policeman at 10 m by day: can be told apart,** black against blue, and the lantern. At night: see the section on the lantern.
- **The second coat at 15 m: yes,** light against dark.
- **Weakest, repaired, seen again:** his hair came through the flat cap; his knees came through the apron; the colours of bottle and cap were mixed up. That last fault was old: the modelling tool numbered the faces wrongly as soon as a piece had a ball in it. All worn pieces were made again, also helmet, gas mask and tank of the police. Those were not photographed again.
- The suit now has trousers of its own colour (`Art/kit/characters.py`).
- **A fault of my import, repaired:** changed recipes of the hands' materials were skipped. Now a changed recipe is noticed.
- **The mirror in the garage** shows him only in films. Whether the clothes appear there was not looked at.
- **Left for step 3:** the hooks on the mask wall. The bare hands of the figures 1, 2, 3 and 5 wear no gloves.
- **For the rules:** the one number is `nrp::Borrowed` in `NRPeopleLook.h`. When the rules know his clothes, only that has to be set.

Picture: `pc_pictures/s43_disguises.jpg`.

**Tests after all of this:** 16 ran, 15 clean, the known warning, 0 failed. `trial_check` 10,447, `game_check` 27,693, hands 183,480, people 9: all passed, 0 failed. `check_solid` and the list of shapes passed.

## The cells of the police station (point 5, 9:30 to 9:55): looks only

`nr.Cell 1` puts him in the middle cell, `nr.Cell 0` back in the street. Art: `Art/cells.py`, 41,800 triangles in three models, at (400, 300), far outside the town. Nothing of it is seen in the normal game.

**How a tester walks there:** your rules let nobody leave the town. So he stands on the pavement at (60, -19), and only his eye is in the cell, as many metres away. He walks as on the street; walls and bars do not stop him. The hands are not seen there. The two markers of the city are still on the screen.

**Sizes for the rules** (x along the corridor, y into the cells, floor at 0; they stand at the top of `Art/cells.py`):

| Thing | Where |
|---|---|
| Corridor | x 0 to 8.4, y 0 to 2.08, 3.1 high |
| Three cells, inside | x 0.3 to 2.7, 3.0 to 5.4, 5.7 to 8.1; y 2.2 to 5.3 |
| Bars and doors | y 2.2; each door 0.90 wide, its hinge 0.55 from the left wall of the cell, it opens into the corridor |
| Red line on the floor | y 1.78 to 1.84: nobody stands nearer to the bars |
| Bunk | on the left wall, 0.69 wide, y 3.25 to 5.18, 0.55 high |
| Basin, bucket | on the right wall at y 3.55; the bucket at y 4.17 |
| High window | middle of the cell, 1.0 wide, from 2.20 to 2.78, in a wall of 0.45. The street outside lies at 1.78 |
| **The loose brick** | middle cell, back wall, 1.77 from the left wall, 0.68 above the floor, 23.5 by 7.5 cm, the hole behind it 20 cm deep. A model of its own (`SM_Cell_Brick`), so it can be drawn out |
| Sergeant's corner | x 8.4 to 12.8, y 0 to 5.3 |
| His desk | x 10.3 to 11.05, y 1.5 to 3.9, 1.14 high, with the open bail book, pen, bell and lamp |
| Keys 1, 2, 3 | on the board behind him, x 12.8, y 2.5 to 2.9, 1.77 high |
| Bench | x 5.9 to 8.0, y 0.06 to 0.41, 0.48 high, with a ring to lock somebody to |
| Doors | the steel door at x 4.0 to 4.9 in the wall y 0; the captain's door at y 4.05 to 4.95 in the wall x 12.8 |

- **Seen at 23 o'clock:** the cell from the bars, from the window, the broken plaster near, the corridor, the desk from both sides.
- **The eye finds the brick:** the plaster came off there, one brick sits askew and stands out, and crumbs lie below it.
- **Weakest, repaired, seen again:** the edge of the broken plaster faced the wrong way; the street lamps shone through the wall; the sergeant's window had no frame; the window threw no light. Now a lamp across the street throws the window with its bars on the wall over the bunk.
- **Not good yet, tried twice: the rain in the window.** It does fall out there, but through the small window one can not make it out. The light is there, the rain is not seen.
- **Not done:** no sergeant sits there, and nothing sounds: no rain, no steps, no drip.
- Speed in the cell: 28 to 31 ms at 1920 by 1080.

Picture: `pc_pictures/s44_cells.jpg`.

**Tests after it:** 16 ran, 15 clean, the known warning, 0 failed. `trial_check` 10,447 and `game_check` 27,693 passed, 0 failed. `check_solid`, `check_doors` and the list of shapes passed.

## Watchman or policeman at 10 m, at night (point 9 of step 3, 9:57 to 10:05)

You asked me to say early if they can not be told apart. Canal Street, 23 o'clock, rain, both at 10 m:
- **Before: no.** Both were black shapes, even at 4 m almost.
- **Now: yes, by the lantern.** Its glass burns and it throws a warm pool on the wet stones, one small light without shadow (`NRPeople.cpp`). At 20 m one still sees the spark. Of several watchmen only the nearest throws light.
- So for the rules: **the light is what people know him by at night.** A watchman who has put his lantern away should be worth no more than a stranger in a black coat.
- The second coat is light enough at 10 m without help. Waiter with a mask and a gun at night: looked at once, nothing wrong.
- In the first person the lantern is not seen and throws no light yet.

Picture: `pc_pictures/s45_lantern.jpg`. Tests: 16 ran, 15 clean, the known warning, 0 failed; people check 9 of 9.

## Round on my own parts: the town at noon (2027-01-01, 10:06 to 10:30)

Almost all my looks were at night. So: twelve places at 12 o'clock, from the height of his eyes, in all seven streets. The three weakest:
1. **The cafes were black holes by day**, under a sign that says ALL NIGHT. All lamps of the town go out with the sun, theirs too. Now their globes and tubes burn all day, and the two cafes next to him have a light inside (no shadow, off at night). The Comet keeps its own lamps and its dark hour.
2. **The backs of the large boards were empty**: a small street name on cream. Now a dark green field, the banner of the harbor week, and the name as large as the board. The three on Foundry Road and the one on Union Avenue looked at; the one on Quay Road is made the same way, not looked at.
3. **The far landmarks behind the ends of the streets shone pink**: their paint is lit from below for the night, and by day it went on shining. Boards and landmarks now know the day (number 7 of each); the chimneys have hoops and soot, and the bridge is no longer see-through. Still a little pink in full sun.

Besides: the chimneys of the power house are dark brick with hoops, soot and a ladder; only their tops were seen, from far off.

Night looked at again at the same four places: as before. Speed at noon: 30 to 31 ms at 1920x1080, before and after the paint. I have no number from before the light in the cafes. Tests: 16 ran, 15 clean, the known warning, 0 failed; check_solid and check_doors pass.

Not good yet: the streets are almost empty at noon (point 14 of step 3), and nobody sits in the cafes but the Comet. To know for next time: `make_town.py -- city` throws out SM_Range_Old, which another set makes; I took only the power house from it.

Picture, before on the left, after on the right: `pc_pictures/s46_noon.jpg`.

## Repair 5: hostage, loss reasons (2027-01-01, 10:30 to 10:35)

Picture `s47_trade.jpg`. Tester commands: `nr.Trade 1` (the watchman lies tied before him), `nr.Trade 2` (the trade happens), `nr.Lost 1..14`.

- **Seen:** he kneels tied; after the trade he stands within about 0.3 s, his hands are free, he walks out past the crew and is gone. "Traded" comes, Sal says "Nobody's a hero today, okay? Okay."
- **Seen:** the longest of the new hints (reason 13) fits at the normal and at the largest text size, and so does the newspaper.
- **Seen (11:06 to 11:08, picture `s50_partner_first.jpg`, `nr.Floor <partner> [seconds left]`):** a partner comes before the car. With 13 s left and the van in the way the sign says "Help your partner up" the whole time, and "Clear the way for the car" only once Dot stands again. With 22 s left and Sal already on the way to her, the sign keeps the van: that is the rule (somebody is helping), not a fault.
- **Not seen:** the trade from a quiet start and with the telephone line cut (I set him with the command).

## The chase before a squad car (10:33 to 10:42): proven

Picture `s48_squad_cell.jpg`. `nr.Wanted <seconds> <metres>` sets one squad car that far before him, no others come. Level Easy, crouched, walking in a circle, the car 20 m away.

| Age of the hunt | What happened |
|---|---|
| 272 s | all had given up already; "You lost them" after about 10 s. On Easy the last car leaves at 240 + 30 s, on Normal at 270 + 30, on Hard at 300 + 30 |
| **242 s, tired, the last car stays** | it came to 1.9 m, "Surrounded"; his circle took him behind parked cars after 12 s; "They are giving up"; **over after about 20 s** |
| **200 s, fresh** | two officers got out and **had him after about 6 s**; "Let go. They had nothing on you", back at the garage |

## The cell window and the waiter's apron (10:45 to 10:50)

- The glass behind the bars is a model of its own (`SM_Cell_Pane`, material `M_TwnCellPane`): small drops that sit, and drops that run down and leave a trail. The first try looked like confetti; the second is calm. It always rains there: the cell does not know the weather yet.
- The apron is tied behind his back; nothing hangs in his lap any more.

## Step 2, begun: the page of every counter, and the three shops (10:50 to 11:03)

Picture `s49_shop_page.jpg`. `nr.Desk guns`, `nr.Desk tools`, `nr.Desk row <n>`, `nr.Desk page <n>`, `nr.Desk shut`.

- **Point 1, done:** the bench already stood in `NRHandsBench.cpp`. New: `NRScreenShop.h`.
- **Point 6, made for the eye:** one page for all counters, at the right; he turns his head a little, so the man behind the counter stays in sight. List with price, kind of money, "Yours", "On" or a lock; card with picture, plus and minus, six old and new numbers with an arrow (green better, red worse), the price, and one press or the reason why not. Clean money is a round coin and the word, dirty a creased note and the word. Works at text size 1.0 and 1.6. All prices on it are made up by me for looking (`Sample()`), and go when the rules fill the page.
- **Not done:** keys, mouse and controller do nothing on it yet; it is not connected to `M.Game.Desk`, which does not exist here yet.
- **Shops, three weakest things, repaired:** the lamp burnt the gun seller's hat white; the "Closed" card of the hardware shop could not be read at night (it has a lamp of its own now and is larger); the scrap dealer wore a fine suit (now a flat cap and overalls).
- Speed before the hardware shop at noon: 30.9 ms without the page, 31.4 ms with it. 16 tests: 15 clean, 1 known warning, 0 failed. `check_solid`, `check_doors` and the check of the people passed.

**For the Creative engineer:** the page needs from each `Offer` what `struct Goods` in `NRScreenShop.h` holds: name, plus, minus, price, clean or dirty, state, the words of what is missing, what one press does ("Buy", "Fit it", "Take it off"), the gun (for its picture), and for each of the six numbers its word, old, new, how many digits, and whether less is better. From `Desk`: name of the counter, one line he says, names of the pages, page, row. The mouse gives back `Wish` (row, page, take, leave).

## Round on my own parts: the map, the brick, the names (2027-01-01, 11:10 to 11:21)

No new list and no "split of step 2" on `main` at 11:09. Looked at nine places (Union Avenue from both ends and the middle, Quay Road, Railway Avenue, Chandler Street, an alley on Cannery Street), at 11 pm and 6:30 pm, and at the map. Picture `s51_map.jpg`.

Weakest three, repaired and looked at again:

1. **The map had no names.** Now: the seven streets, the railway with its sleepers, Lantern Square, Meridian Bank, and at the edge what one sees from afar (Radio Sorrow, Ferry House, Pier 9, Sorrow Electric). The paper shows the town a little smaller for that. Seen by night, by day and in a hunt with the search circle. A pin that stands on a street name still covers part of it.
2. **The brick was as red as lipstick up close.** `M_Brick` and `M_BrickDark` are browner (numbers in `Art/nr_mesh.py` and the town's manifest; nothing compiled).
3. **Names of the marks were lost before bright posters.** The names of goals and hiding places have a soft dark ground now.

Speed on Canal Street at 2 pm: 30.4 ms without the map, 31.1 ms with it. 16 tests: 15 clean, the known warning, 0 failed. `check_solid` and `view_shapes` passed. Not looked at in this round: the drive, the tools, the menus.

## Round on my own parts: the seat of the car, the photo on the board, the garage at dusk (2027-01-01, 11:22 to 11:45)

No new list, no "split of step 2" on `main` at 11:22. Looked at: a drive at 7:10 pm from the seat and from behind (Canal Street, Union Avenue, Chandler Street), the pause, the board, the garage. Picture `s52_seat_photo.jpg` (seat before and after, board before and after).

1. **The seat:** the needle on the board never moved, and the round mirror at the door was a grey plate. The needle follows the speed now (0 to 80, as on the screen; compared at 0, 2 and 20), and the door mirror shows the outer part of the same look back as the one inside, so it costs no second look (`NRHandsMirror.cpp`, `M_Hands_Mirror` with `Side`). The painted needle has the material of the still steering wheel, which is gone for an eye right before it: five car bodies made again.
2. **The photo of the shop on the board:** its wet road looked like snow, by day and in the evening. The camera takes it with a share of the sky's light, and longer at night. Seen at 10 pm, 7:10 pm and noon; at noon the road is still pale.
3. **The garage window** was white at 7:10 pm with night behind it. It follows the evening now. Seen at 7:10 pm, 10 pm and noon.

Speed at 7:10 pm in the parked car: 30.2 ms from behind, 30.5 ms from the seat. 16 tests: 15 clean, the known warning, 0 failed. `check_solid` and `view_shapes` passed.

**Not seen:** the needle in the lorry (its place is worked out from the model; its door mirror stays plain). The photo in the newspaper, which goes through the same camera. The pages of the settings.

**For the Creative engineer (`Trial/`, the driver's eye):** from the seat the windscreen is a narrow strip, about a quarter of the height, under much roof. An eye a hand's breadth further ahead would show more street. I did not touch it, the file is yours.

**For testers:** hold keys in menus only for `.01` s (`tap Enter .01`). The console's `+key` presses anew with every picture; a longer tap went from "To the garage" straight through the board into a loud job. A real keyboard was not tried.

## Step 2, the first five points after the split (2027-01-01, 11:46 to 12:22)

Built on `6d39d98`. Picture `s53_page_bench_guns.jpg`. 16 tests: 15 clean, the known warning, 0 failed; `check_solid` passed; hands check 183480 right, 0 wrong.

1. **The page is connected to `M.Game.Desk`: seen with test goods, not with real ones.** `FromDesk` in `NRScreenShop.h` turns every `Offer` into a row and a card; what an Offer does not say (gun for the picture, digits, what one press does, how much money is missing) follows from what it says, so `Offer` needs no new field. `DeskHand` keeps the mark: up, down, Enter or Space, Page up, Page down, left, right, Escape; the same on the controller (its buttons go the same way through `Keys.Pick`, but no controller was in hand); mouse: written, **not tried by hand**. He calls only `DeskPick`, `DeskTurn`, `DeskShut`; also for what is too dear or locked, so that the rules can say why. Cost: 30.9 ms without the page, 31.2 ms with it, before the gun seller at 10 pm.
2. **All eight guns everywhere: seen.** Name, picture and rounds at the bottom right; flash, weight of a bullet and the empty case by gun; the hands hold `S.Gun` 0 to 7; a figure holds the real model, gripped where the first-person hands grip it. The board shows the four new ones only when he owns them. `nr.Arm 0..7` gives him one until the next night.
3. **The pictures of all eight guns come from the models** (`Art/unreal/screen/gun_shapes.py` writes them into `NRScreenWords.h`), not only the Courier's.
4. **The bench follows `Desk.Bench`: seen** with the clock of a tester in place of the rules (`nr.Desk bench`, `nr.Desk work 0 1`). While the page is open the gun lies at the left, while he works (`T` from 0) the page is gone. Words from `nr::PartSays`. What is on a gun: from `S.Fit` for the gun in his hands, for the others from `EOwn::Fitted` and `PartOff`.
5. **The three shops ask `CityClock`** (`StoreOpen`), their own numbers are gone.

Also repaired: the photo on the board was taken in the first instant; coming from the title it caught a street half day, half night. It is taken again for six seconds.

**For the Creative engineer, HOME. I tried the page with these two changes in `NRGameFlow.h` and took them out again, the file is yours:**
- `Menu()` must be true while `Desk.Open()`: then the mouse pointer comes.
- In `Frame`, before `if (Keys.Hit(EAct::Pause))`: `if (Desk.Open()) { World.Hold(0, 0.f, 0.f); Time_(Dt); World.Advance(Dt); View.See(World, Opt, Keys, Dt); return; }`. Without it Escape opens the pause, and W walks him away. His look should be held still too: the mouse moves the pointer now.
- `BenchShow` needs what is on that gun, `Fit[5]`: I know it only for the gun in his hands.
- `DeskShow` needs the names of its pages ("Guns", "Barrels"); until then the tabs say "Page 1".
- `Leave()` should clear `Desk`.

**Not seen:** single shots of the four new guns through the rules (flash and case), a gun on the back of a partner.

## Step 2, points 6 to 15 (2027-01-01, 12:22 to 12:47)

Pictures: `s54_page_after_job.jpg`, `s55_garage_five_steps.jpg`, `s56_signs_garage.jpg`, `s57_money_map_lane_safe.jpg`, `s58_pieces_in_picture.jpg`. 16 tests: 15 clean, the known warning, 0 failed; `check_solid` passed; hands check 183480 right, 0 wrong.

**Everything below was seen with the numbers and events of a tester. The rules send none of them yet**, so the whole way from a real job to this page is not proven. New commands: `nr.Purse carried dirty clean name home business` (without numbers: the rules again), `nr.Own RankUp 3` (any event of step 2: name, value, who), `nr.Places 1`, `nr.Desk after|range|safe|lift`.

- **Point 3, more: the small picture of a gun shows its pieces.** Each of the 80 pieces is drawn from its model; the piece one is about to buy is red on the gun. Seen: ten cards, six guns in the hands.
- **Point 7, signs: seen at all 17 places.** `Hud::Place` has a word for every `ENear`. Doors only show where they lead, without a key. Who of the three stands there comes from `HomeAt`. The gate and the front door say Quay Road, because that is the street in front of them.
- **Point 8, the page after a job: seen**, with normal and with the biggest text. Left the money, the three ways to share, what is new; right the name with its bar, the goals, the bonds with the marks at 30 and 70. Left and right choose, Enter goes home. The mouse is built, not tried by hand. That it is read in ten seconds only a person can say.
- **Point 9, money in play: seen.** In the pocket low at the right, only while there is some; what comes counts for three seconds above it, what is lost in red (red not photographed). The five piles in the safe follow `Purse.Dirty` and `Purse.Clean` while `EDesk::Safe` is open.
- **Point 10: the card of a new rank is seen, the lines for a shop on the map too.** Goal, bond, gift and half rank use the same line; their words were not each photographed. All wait while he is loud, hunted, hurt, in the car, in a film or on a page. The swell of the music is not built: a rank has three notes of its own instead.
- **Point 11, the garage grows with `Purse.Home`: all five steps seen.** 30.3, 31.0, 31.0, 30.9 and 30.6 ms on average (limit 33); the slowest of a hundred is 47 ms at every step, also at the first. The small film `EScene::HomeGrows` is not built.
- **Point 12: the slate in the lane and the car on the lift are seen.** A `RangeHit` with `Who` 0 to 2 lets that man fall for 1.6 seconds: built, the fall itself not photographed with an event. The lift takes its parts from `S.Drive.CarParts`; the vest on the body is open.
- **Point 13: the car wash follows `Purse.Business`** (1 his, lit; dark from rank 6): built, not looked at again with the new number. The photo in the Comet is open.
- **Point 14, shops on the map: seen**, green and "open until 6 pm" or grey and "shut until 9 pm". Hours from `StoreHours`.
- **Point 15, sounds: built from what exists, not listened to.** Nobody has heard them yet.

**For the Creative engineer, HOME:**
- **The page after a job** wants `Desk.Kind = After` and in `Desk.Offers` first the three ways to share in the order of `SplitNames` (fair, generous, greedy), `Price` = his own part; after them, if you like, one Offer for each thing that is new, only its `Name`. With fewer than three Offers it shows no choice. Enter calls `DeskPick(Row)` and then `DeskShut()`. So the page must not pay before `DeskPick`.
- **The money rows** I add up from `MoneyIn`, `Cleaned`, `MoneyLost`, `TinTaken` and `Costs` between `EOwn::Begin` and the page. Please send them before the page opens, and the share as `MoneyIn` only once. If he shares another way, the first row still shows the old sum: better send his share after `DeskPick`, or give me the sum in an Offer.
- **The map** knows a shop from `ShopFound`. After loading a save it knows nothing: please send `ShopFound` again at the load, or put the bits into `PurseShow`.
- `Near` is still only Home and Bed; the other words wait for it.

## The vest on his body (point 12, 2027-01-01, 12:49 to 12:56)

Picture `s59_vests.jpg`. **Seen from the front and from behind:** the coat with a band of cartridges and four pouches, the padded vest of canvas, the steel vest of four strips. Models by `Art/unreal/people/make_people.py` (`SM_P_VestCoat`, `SM_P_VestPadded`, `SM_P_VestSteel`), 3,400, 16,800 and 9,400 triangles; he alone wears one, and only one. They follow `S.Vest`; under borrowed clothes nobody sees them. Tester: `nr.Vest 0..3` with `nr.Suit 0 1.5`, from behind `nr.Suit 0 -1.5`.

First look: the padded one was shiny like an air mattress, the straps cut into the coat, the pouches were green. Repaired, looked at again. **Not seen:** with the mask and a gun in his hands, and while he runs.

The three things that were still open of step 2 are in the next part.

## Step 2, the last three things (points 10, 11 and 13, 2027-01-01, 12:57 to 13:15)

- **The crew on the wall of the Comet: seen**, from the door and from close by (`s60_the_crew_in_the_comet.jpg`). It is a real picture of the game: Sal, he, Dot and Augie before the garage, turned brown and grainy by `Art/unreal/crew_photo.py`. It hangs there only while `Purse.Business` has the bit of the cafe. To see it: `nr.Purse 0 100 100 27 3 2`. First look: the four were too small in it, cut closer and looked at again.
- **The small film when the garage grows, `EScene::HomeGrows`: seen at all four steps** (`s61_the_garage_grows.jpg`). First the whole room, then what is new: stove, shelves and tyres, trophies, floor and neon name, with a lamp on it. To see it: start with `-nrscene=7`, then `nr.Purse 0 100 100 27 2` to `5`. First look: at step 5 a man and then the hoist stood before the neon name; the eye stands elsewhere now. With "less movement" the eye stays still: built, not looked at.
- **The music of a new rank: built, nobody has heard it yet.** Two short calls and one bright chord by the players who exist (`ESting::Name`). While no music plays the band stays silent and only the small sound of a goal comes.
- New for testers: `nr.Bare 1` takes signs and words off the picture, `-nrlineup=3.1 -nrlinewho=2` lets the four stand together.
- **Checks after it:** 16 tests, 15 clean, 1 with the known warning, 0 failed, none not run. `check_solid`, `check_doors`, `check_ways` and `view_shapes` fine.

**For the Creative engineer:** the rules never start `EScene::HomeGrows` yet. It wants `Purse.Home` to be the new step already when it starts. With this every point of step 2 is drawn; what it still needs is the rules.

## Step 3, point 1: Ackerly, Coats and Furs (2027-01-01, 13:16 to 13:35)

Picture `s62_ackerly.jpg`. **Seen by day and at night, from the street and from inside:** a house of its own at (24, -20.2), black glass with gold letters, the window of 3.5 x 2.2 m with three figures and a fur on a stand, a real room of 8.4 x 6.7 m: counter, shelves of hats and boxes, two rails of coats, a table of hats, a round mirror, four furs with price tags, Mrs. Ackerly behind the counter, behind a curtain the workroom up to the back wall. At night a grating before the window, the globes dark, a card "Closed". Models: `Art/coats.py`.

- **The four furs go one by one:** `nr.Back coats 2`, seen with two gone.
- **Speed inside, 1920 x 1080:** 31.0 ms on average looking at the door, 31.5 ms looking through the whole room at the window; the slowest of a hundred 47 ms. So the room may stay (limit 35).
- **First look:** the red coat shone like plastic, the chair was broken, the panes over the window glowed at night, the light was orange. Repaired, looked at again twice.
- **Not as in the list:** no second small window left of the door, because the hiding doorway (27.92, -20.2) of `NRNooks.h` stands right before it. The mirror does not show him.
- **Nobody sees it in the normal game yet.** The map still has the stoop of the old house there, and he would run into air (`check_solid` found it). So the shop comes by itself as soon as the map knows its room; testers set `NR_STEP3=1` before the import. To look inside without the rules: `nr.At 26.4 -17.6`, then `nr.Eye 0 -5.2`.

**For the Creative engineer:**
- The room is ready for the map: `Art/district.py`, `ROOMS["coats"]`, and the switch `STEP3`. Set it to True and run the script; the picture follows. I tried it with a map of my own and put the old one back: he can walk in, `check_solid` only complains about the locked door, because **the rules must shut the door at night** (x -3.05 to -1.75, y .81 in the frame of the house), as well as the back door.
- The back of the newsstand (21.6, -17.0) hides the right half of the window from across the street. Four metres further west would be better; it is a place of the rules, so I left it.
- `nrt::StoreOpen` takes 9 to 19 of my own until `StoreHours` has the two new stores.

**Checks:** 16 tests, 15 clean, 1 with the known warning, 0 failed; `check_solid` all passed with the normal map.

## The last look at step 1: a loud job to the end and the way home (2027-01-01, 13:40 to 14:10)

Picture `s63_way_home.jpg`. One whole loud job played by the test player (normal, skill 2), and the end of it several times with two new words for testers: `nr.Away [beaten waves] [bags]` puts all four with the bags into the car during a loud job, `nr.Wreck` finishes the engine of the car he sits in.

| Asked for | In Unreal |
|---|---|
| Danger money on the screen | **seen**: "You broke them. Danger money: $350 for you, once the loot is home" |
| Danger money in the newspaper | **seen**: "you beat back 3 police charges. $394 of your share is for that" |
| "One car is after you" | **was never readable, repaired.** It was said while the film of the last door ran and was gone before the film was over. What is said while a film begins now waits for its end. Seen twice |
| The partners run with the bags | **drawn now** (`NRPeopleRun.h`): they jump out one after the other, each takes his own way around walls and cars, away from police cars, a bag on the shoulder of as many as there are bags, and they are gone once nobody sees them. All three seen. Nobody sits in the lost car any more. Sal shouts "Run! Run like it's rent day!", doors and three pairs of feet |
| "Caught, but paid" | **seen**, $866 with 6 bags brought home by the partners. The played job ended that way too, by itself: caught after 403 seconds, $326 |
| `nr.Lost 15` | **seen**, banner and newspaper |
| A partner's name over "Hold on, they have you." | **repaired**, seen: whoever kneels over him has no name for that time |
| Partners who fire from the car | in the played job two police cars were behind him, but no picture of a shot was taken: **not seen** |
| `PocketFull`, `PocketEmpty` | words and sounds are in ("$22 in your pocket", "$22 into the safe", after an arrest "They emptied your pockets"). **I guessed what `Value` is:** the dollars that go in or out. Not seen, the rules do not say them yet |

**For the Creative engineer:** the car of the test player crept again at 1 to 2 m/s with full gas for 20 seconds, this time in Quay Road from (-101.5, 19.7) to (-99, 34), health of the car 0.28, two police cars behind him. And `nr::Job::Lose` has two parameters now, so my test player did not build any more; repaired on my side.

## Canal Hardware had two doors (repaired)

The cafe house brought its own closed door along. So in the open shop a shut door stood in the middle of the counter, and at night two doors stood in each other. Taken away (`tools_front` in `Art/stores.py`).

## Step 3, point 1: Canal Hardware as a real room (2027-01-01, 14:00 to 14:25)

Picture `s64_hardware.jpg`. `Art/hardware.py`. A shop of 9.4 x 7.1 m in the cafe house at (-68.94, -20.2): a rack of paint, garden tools, a wall of drawers with the tools above it, a table, three kegs of nails, the counter with the till. Through the window one sees the street. A way in the back wall leads to the storeroom, where the back door will be.

- **Seen** in Unreal by day (walked in, to the counter, into the storeroom) and closed at 22 h from outside. **30.8 ms** towards the counter, **30.6 ms** towards the window (limit 35).
- The till and three boxes go one by one: `nr.Back hardware 0..4` (2 seen). The same word takes `coats`, `radio` and `scrap`; radio and scrap have nothing to show yet.
- Repaired while looking: it rained inside both new shops, the walls of both storerooms were made of window glass and dark, two bright tiles lay in the doorway, and the neon of the cafe hung over the name.
- **It is not in the normal game yet**, as with Ackerly: models, lamps and the man behind the counter wait until the map has the room. To try it: `NR_STEP3=1` before `Art/district.py` and before the import.
- **Not done:** the back doors themselves (point 2), day customers, the sound of a shop door.

**For the Creative engineer:** the map of both rooms comes with `STEP3 = True` in `Art/district.py` (`SHOPS`, `ROOMS["hardware"]`, `ROOMS["coats"]`). The rules then have to: shut the front door while the shop is closed (hardware x -3.05 to -1.75, y .81; the check of the walls only fails at these two doors), shut the back door, and count both rooms in `World::Roofed`, or his steps sound wet in there. The man stands at (-70.24, -26.62) as soon as the floor at (-70.14, -24.65) is free.

**The places of the goods in `Core/NRStores.h` are not those of my rooms.** Where he can really stand (measured against the boxes of the rooms, at least .38 m free; he needs .27):

| | Room (x0, y0, x1, y1) | The four pieces, in the order in which `nr.Back` takes them |
|---|---|---|
| Canal Hardware | -73.63, -27.6, -64.25, -20.5 | till (-68.79, -24.8), box (-70.56, -24.8), box (-71.08, -24.8), box (-71.64, -24.8): all on the counter |
| Ackerly | 21.8, -27.2, 30.2, -20.5 | furs on the wall: (29.5, -24.75), (29.5, -25.0), (29.5, -25.65), (29.5, -26.3): mink, fox, mink, fox. There is no fur in the window |

The storerooms behind are x -68.04 to -64.34, y -31.9 to -27.75, and x 24.9 to 28.6, y -31.9 to -27.35. If you want the pieces elsewhere, say where, then I move the things.

## Step 3, point 1: Halloran Radio and Camera (2027-01-01, 14:30 to 14:45)

Picture `s65_halloran.jpg`. `Art/halloran.py`, in the cafe house at (26, 48.24), front on Chandler Street: a blue shop with an open door and a counter in it. In the window six sets, one of them plays and is the only light in the shop at night, twelve cameras on dark cloth, a camera for portraits, a small mast. Halloran stands behind the counter, his boy repairs a set at the bench and turns his head now and then. 9 to 19. **Seen** by day and at 22 h. **30.4 ms** before the window.

- It comes into the normal game together with the two rooms (`STEP3`), since nothing can be bought there yet.
- No point `shop_radio` or `shop_coats` of kind 9 is in `Art/district.py` yet: the rules have the places themselves (`StoreDef::Front`). Say if you need them in the map too.
- Repaired: all dials shone (a name of a material was used twice), the floor was plain orange.
- **Not done:** the four sets at the back door (point 2). The left window is narrow, one hardly sees the camera on its three legs.

With this **point 1 is done**, as far as it can be seen without the rules.

**Checks for both parts (14:20 to 14:28, normal map, with the new rule files of step 3 merged):** the 16 tests: 15 clean, 1 known warning, 0 failed, none left out. `check_solid`, `view_shapes`, `check_doors`, `check_ways`: passed. `Content/Python/nr_town_check.py`: **not run**, it makes a link to a folder and Windows does not allow that here.

**Again at 14:50 with Halloran:** the 16 tests 15 clean, 1 known warning, 0 failed; `check_solid`, `view_shapes`, `check_doors`, `check_ways` passed.

## Step 3, point 2: the four back doors (2027-01-01, 14:55 to 15:25)

![Halloran pried with the bell wire whole, the lock at Ackerly, the storeroom behind Ackerly, the yard with one piece gone](pc_pictures/s66_backdoors.jpg)

Seen in the game at 22 and 23 h, on the trial map (`NR_STEP3=1`). In the normal game nothing has changed yet: the doors and the holes in the walls appear together with the rooms.

| Door | Middle of the door | What is behind it |
|---|---|---|
| Canal Hardware | (-66.54, -32.2) | the real storeroom, then the shop with till and boxes |
| Ackerly | (26.4, -32.2) | the real workroom, then the shop with the four furs |
| Halloran | (28.4, 36.24) | a store room 1.2 m deep: two table radios, two walnut sets |
| Low Tide Salvage | (69.0, -37.32) | a store 1.2 m deep: car lamp, coil of copper, ship's bell, starter |

- Each door has three states: shut, pried (a hand wide open, the lock hangs, torn wood at Ackerly and Canal Hardware, bright scratches on steel at the other two) and open. Above each a window that lights up. At Halloran the bell right above the door, its wire left of the door at 1.4 m, whole or cut.
- To try: `nr.Back hardware|coats|radio|scrap GONE DOOR AWAKE WIRE`. GONE: 0 to 4 pieces. DOOR: 0 shut, 1 pried, 2 open; left out: open as soon as a piece is gone. AWAKE: 1. WIRE: 1 cut, only for radio.
- Cost where he stands (limit 35 ms): Ackerly 31.0 then 28.4, hardware 31.0, Halloran 31.7, yard 30.5, in front of the furs 31.2.
- Repaired after looking: the splinters were large yellow triangles, the cartons glowed white, the pipe of an old lamp ran over the windows, both real storerooms were black at night (now a bulb stays on and a weak one over the goods), the sheet of the gate had gaps, a shelf of the garage stuck through the back wall of the yard's store.

**For the Creative engineer:**

- The four goods of the yard stand in this store behind the gate, as the list says. `Core/NRStores.h` has them outside around the building: (65.2,-36.3), (72.6,-36.3), (76.2,-39.4), (76.2,-47.4). One of the two has to change. With the store, he takes all four from (69.0,-36.4).
- Halloran the same: he stands at (28.4, 35.2) for all four. `NRStores.h` has (28.4, 35.6), which is 0.64 m from the wall; that also works.
- Who tells the picture about it: `TryDoor`, `TryAwake`, `TryWire` and `TryLeft` in `Game/NRTownHome.cpp` wait for the numbers of `StoreBreak` (door, who is awake, wire, what is left).
- The two real rooms cannot be entered from behind yet: the map has no opening there. That needs a gap of 1.0 m in the back wall at the two places above, only while the door is open.

Not seen: Halloran's shelf again after the new cartons; the yard by day with the gate. Nobody has walked through a back door, only the eye was put there.

Checks on the normal map at 15:22: build and import passed, 16 tests: 15 clean, 1 with the known warning, none failed, none left out. Solid shapes, the eye's list, doors and ways passed.

## Step 3, points 3 to 5: the dog, the ticket box, the newsstands (2027-01-01, 15:25 to 16:00)

![The dog barks under his lamp, the newsstand with its boards, the cashier looks up, the theater with its booth](pc_pictures/s67_dog_box.jpg)

Seen in the game on the trial map (`NR_STEP3=1`) with the tester commands. In the normal game the dog, the booth and the boards do not show yet, looked at again at 2 h.

**The dog, `nr.Dog 0..5`** (`Art/dog.py`, `Game/NRTownDog.cpp`). He lies, lifts his head, stands, barks, eats the sausage, sleeps. All six seen by day and at 23 h. He walks back to his blanket before he lies down. The chain hangs from a ring in the wall (first at (74.99, -43.4), since 16:50 beside the gate, see below). Without a number he goes by distance: under 8 m he lifts his head, under 3.4 m he stands. **30.8 ms** while he barks by day.

**The ticket box, `nr.Box 0..2 [people who wait 0..3] [1: money gone]`** (`Art/ticketbox.py`). A booth in the mouth of the lobby. The cashier sells, looks up when he stands before her, or counts at the shelf with her back to the street. Seen: all three, the queue of three, the board with 8 PM and 10 PM, the money gone. **30.1 ms** before the glass. The old painted ticket window beside it is shut with a blind.

**The newsstands, `nr.News 0..2`**: open, boards up with a padlock, one board pried off. Both stands use the same boards; the three states were seen at (66.34, -30.8), the shut one also at the corner. **31.0 and 29.9 ms.**

Repaired after looking: the booth was far too bright, one saw the lit magazines through the gaps of the boards, the dog stood in the dark (now a lamp over his name), he lay down beside his blanket.

**For the Creative engineer:**

- The list says to look at the dog from (67, -36). From there the corner of the garage hides him. He can be seen from about (79.8, -42.2).
- The dog waits for the rules to say: asleep, hears, barks, eats. `TryDog` in `Game/NRTownDog.cpp` is the place.
- **The newsman still stands there at 2 h.** The joined rules let the stand be robbed until 5 (`CityClock::MayRob`), so the picture keeps him, in a dark stand. `NewsmanThere` in `Core/NRStores.h` (until 1) is not used anywhere yet. When it is, `NewsOpen` in `Game/NRPeopleRooms.h` has to ask it; then the boards come by themselves.
- Times of the cashier (18 to 24) and her counting stand in `Game/NRTownStores.h` (`BoxDoes`, `BoxWaits`) until the rules say them. Her booth makes the lobby narrower: a solid box x 13.1 to 14.3, y -0.36 to 0.86.

**Not done, not seen:** the dog makes no sound. The till drawer stands open behind the till, from the street one sees little of it. The cashier counting and the queue coming by the clock, and the newsman on the square serving somebody, are written but were not watched.

Checks on the normal map at 15:57: build and import passed, 16 tests: 15 clean, 1 with the known warning, none failed, none left out. Solid shapes, the eye's list, doors and ways passed.

## Step 3, points 6 and 7, and the rest of 3: the camera, the tap, the sausage (2027-01-01, 16:00 to 16:35)

![The sausage in his left hand, the camera in both hands, the view through the finder with the finished photo, the clips go on the line](pc_pictures/s68_camera_tap.jpg)

Seen in the game with the tester commands. Nothing of it shows in the normal game unless a tester asks for it; looked at again on the normal map.

**The camera, `nr.Camera 0..6 [ring 0..1] [pictures left]`** (`Art/pocketcam.py`, `Game/NRHandsHeld.*`). In both hands, at the eye, it takes a picture, he turns the film. At the eye one sees a 4:3 frame with soft corners, the ring that fills, the pictures left. Seen by day and at 22 h.

**The photo is real**: what stands before him is drawn once more, 256 x 192, grey, and comes up as a card at the lower right. Drawn in every frame, which never happens in play, it costs +0.2 and +1.1 ms by day, +1.1 and +2.5 ms at night. So it stays real.

**The telephone tap** (`Art/phonetap.py`). On both walls of `TapSpots` a pipe, the open box of the line and an empty hook. `nr.Tap 0..2`: nowhere, behind Moreau's, behind the bank. `nr.TapWork [0..1]`: five seconds with both hands, the box goes up, the right hand sets two clips. `nr.Listen 1`: in the booth at (8.9, -3.9) he takes the receiver, the hook of the telephone is then empty. **30.3 ms** at the wall, **30.3 ms** in the booth.

**The sausage, `nr.Sausage 1`**: in butcher paper in his left hand.

All of these only show unmasked, on foot and without a gun.

Repaired after looking: the lens looked the wrong way, one hardly saw the hands on the camera, the corners of the finder were wrong, the photo was first too dark and then white, map signs lay over the card, the sausage looked like a lipstick and then stood on its head, his right hand closed beside the clips, the receiver was held too low.

**For the Creative engineer:** one thing feeds all of it, `nrh::Pocket_` in `Game/NRHandsHeld.h`.

| From `SpyShow` | To `Pocket_` |
|---|---|
| `Camera` | `Want` (0 away, 1 in hands, 2 at the eye) |
| `Film`, `Ring` | `Left`, `Ring` |
| a picture is taken | `Snap()` |
| the film is turned | `Wind()` |
| `Tap` (part of the 5 s) | `Work` with `bStill = true`, below 0 when he stops |
| where the tap hangs | `TapAt` (0, 1, 2) |
| `Talk`, he listens | `bListen` |

**Not done, not seen:** no sounds for shutter, film, clips or receiver. The tap at the second wall was not photographed, only its empty hook. The behaviour behind the clips was seen at a still moment and once in the running five seconds, not frame by frame. His glove at the clips is close to them, it does not pinch them exactly. By day the wet road is light like snow in the photo. The last change to the grip of the receiver was seen as a trial, not photographed again after the build.

Checks on the normal map at 16:33: build and import passed, 16 tests: 15 clean, 1 with the known warning, none failed, none left out. Solid shapes, the eye's list, doors and ways passed.

## The dog at the gate, and parked cars that roll (2027-01-01, 16:40 to 16:50)

- **The dog lies at `DogAt` (71.5, -36.5)**, the ring is in the wall at (73.0, -37.27), the lamp over it. Looked at by 15 h and 23 h: he lies, barks and sleeps there and nothing stands in his way. One can see him from the alley at (74.5, -33.6) and (69, -35.9). 30.8 ms while he barks. **`DogAt` can stay as it is.**
- **Parked cars.** A taxi pushed two parked cars in a row (28.4 and 35.2 on its lane). When the gas was let go all three rolled on for 3 to 4 m, straight, and stood still. No sliding sideways, no shaking.

## Step 3, point 8: the pin board (2027-01-01, 16:40 to 17:10)

![The page with five pins, two facts joined by a string, the empty board with its newspaper, the board over the planning table](pc_pictures/s69_pin_board.jpg)

One drawing, two places: 1.6 x 1.0 m over the planning table (`Art/pinboard.py`) and the same as a page (`Game/NRScreenBoard.h`). `nr.Board bits [which card] [-1: only the board in the garage]` uses the rules' own `nr::Notebook`.

- Twelve places, photographs or lined notes each with a small drawing, five red pins, grey ones for what is known but not chosen, strokes for the nights that are left or "tonight only", a string with its name between two facts that belong together, and one line "With this: ...".
- Empty it has a newspaper cutting about Moreau's safe and the line "Tonight as always."
- It is drawn again only when something changes. At the table **30.1 ms**.
- Repaired after looking: a word ran off its card, the newspaper was blank behind the cards, the board in the garage was first empty and then much too bright.
- Seen with the normal letters and with the bigger ones (`nr.Text 1.4`). From the table one reads which cards hang there and which are pinned; the small print needs the page. A click on a card pins it or takes it down; that was not tried by hand. **Not looked at in 1280 x 720, and the darker paint was not photographed again.**

**For the Creative engineer:** `BoardShow::Of(Notebook, night)` fills it, `Pins.Under(mouse)` says which card, `Board.Pick` is the one that is marked; the rules decide whether it may be pinned. E at the table opens it. Until then it only shows on the trial map (`NR_STEP3=1`) and with the command.

## Step 5, point 1: the gray house of the bank (2027-01-01, 17:00 to 17:06)

![Stairs, the view over the rail, behind the counter, the two corridors that look the same, the roof](pc_pictures/s70_gray_bank.jpg)

Built from your drawing and section 15: 511 plain boxes, `Content/Python/nr_rope_gray.py`, map `/Game/NickelRain/Trial/L_RopeGray`, no part of the game. Walked from the cellar to the roof and back down one floor. **How:** the walking man of version 1, set to 0.54 m wide, eye at 1.62 and 0.98 m, led by a script. The rules did not run there, nobody had a bag in the hand, and the others were dolls that stand still.

**1. Are stairs of 2.5 m wide enough? Yes, but only just.**
- A lane is 1.25 m, less a 5 cm rail: 1.20 m. With a doll 0.54 m wide at the wall the man of 0.54 m gets past, 12 cm are left. Tried on both stairs.
- With 0.68 m instead of 0.54 he is stuck, on both. So **a bag must not make anybody wider on stairs**, and whoever comes the other way must walk or stand at the wall. In the middle of the lane he shuts it.
- If that cannot be promised: 2.8 m instead of 2.5.

**2. Is the rail right at 1.0 m? Yes, keep it.** Tried at 0.9, 1.0 and 1.1.
- Standing one sees the whole hall but for the 3 m just below. At 1.1 a man in the middle of the hall is gone, at 0.9 one sees him to the chest, at 1.0 his head.
- Crouched (eye 0.98) one sees nothing of the hall, only the tall windows, and from the hall nobody sees him. It is cover like the counter.

**3. Does one always know where one is? No: not in the two corridors at the back stairs.** Ground floor and upper floor give the same picture: the same doors, the same cupboard at the end. Hall, gallery, cellar and roof are clear at once. I can paint a big floor number on each landing and give each floor its own colour up to the hip. It would help if one of the two corridors had its first door on the other side.

**What else shows only when one walks it**
- **A hole is missing upstairs at the west stairs.** Over the lane that goes up, the plan has floor (u 0.35 to 1.6, w 7.45 to 11.65). Then only 1.4 m are left over the landing and he hits his head. I left it open, with a rail at w 7.45. In the tables: nobody can walk there.
- **Behind the counter** the way between counter and desks is 1.6 m, good to move in. But from the door at the east end one man shoots down its whole length, and of the three desks only the last is high enough to hide behind. Please raise the middle one (u 5.2 to 6.6) to 1.1 as well.
- **Gallery:** beside the two cupboards 1.0 m is left, so two men do not pass there.
- **Cellar corridor:** 1.4 m, no trouble. From its door one sees the thick wall and the buttress, not the vault; the door of the vault comes as a surprise four steps later. I would keep that.
- **Under the west stairs in the cellar** is a dark corner, 1.25 m wide and 4.2 m deep. It is a hiding place by itself, or it must be walled up.

Checks on the normal map at 17:12, with the dog and the board: build and import passed, 16 tests: 15 clean, 1 with the known warning, none failed, none left out. Solid shapes, the eye's list, doors and ways passed.

## Step 3, points 10 to 12: doubt, hot streets, three buyers (2027-01-01, 17:15 to 17:50)

![A man turns his head, his body, then steps; an officer with a hand at the belt](pc_pictures/s71_doubt.jpg)
![Shutters half down, two officers together, the squad car at the curb, the strokes on the map](pc_pictures/s72_hot_street.jpg)
![Mrs. Pell waits and looks through her glass, Captain Rourke, Otto](pc_pictures/s73_buyers.jpg)

| Point | Seen | How |
|---|---|---|
| 10 Doubt | Yes | `nr.Doubt 0` to `3`, with a `1` behind it an officer. Head, then body, then one step; the officer waits, follows and stops 2.4 m away. Half a circle at .5, full and red at 1. On the picture of stage 1 only the head has turned |
| 11 Hot streets | Yes | `nr.Heat 4 60`, `nr.Heat 4 90`. Notices, squad car, two officers on the beat of `BeatAt`, the cafe and the newsstand half and fully shut, three shades and one to three strokes on the map. The notice shows a hat and a question mark, no face |
| 12 Three buyers | Yes | `nr.Buyer 0` to `2`, a second number for what they do. Seen: all three waiting, looking at the piece and counting, Mrs. Pell also nodding and shaking her head |

**Cost:** Canal Street at 15 h from the curb by the shop, 31.4 ms calm and 30.3 ms hot: no difference that counts. The buyers and the doubting man are one body each; not measured.

**Three weakest things, repaired and looked at again:** the fur looked like a cactus and the notes were white; the captain wore a stovepipe; Otto stood in the dark, because the lamps of the city are off by day. Now he has a lamp of his own while he is there.

**Not seen:** the ticket box half shut (on this map its blind is down already), the second newsstand on the square, a hot street at night, Rourke at his real hours in the dark, hands up before a gun. One more officer of the usual ones stood with the two in one picture, so it was three there.

**For the Creative engineer**
- People, screen and town read `nrt::Doubted` and `nrt::Hot` in `Game/NRTownCity.h`. Please fill them from `nr::Doubts` and `nr::HotStreets` and set `bHot`; then the tester commands are no longer needed.
- Mrs. Pell sits at (69.50, -25.12) and looks to +x. Your place for him, (69.54, -24.2), is beside her end of the bench. Better (70.7, -25.1), in front of her.
- Otto's door is at x 13.42 and his rack at 12.15, because a stack of crates stands at 14.4.
- The squad car and the shutters have no boxes in the rules: one walks through them.
- Stage door, rack and the buyers by the clock come with the map of step 3. On today's map only the tester sees the buyers.

Checks at 17:49 on the normal map: build and import passed, 16 tests: 15 clean, 1 with the known warning, none failed, none left out. Solid shapes, the eye's list, doors and ways passed.

## Step 3, points 13, 14 and 16: small scenes, the street in the evening, the parcel (2027-01-01, 17:50 to 18:53)

![A hood that steams, two drivers who quarrel, the tow truck at night, the street whose lamps fail](pc_pictures/s74_chance.jpg)
![He holds the parcel, it lies in the dark doorway, people in front of the theater at 21 h](pc_pictures/s75_parcel_evening.jpg)

| Point | Seen | How |
|---|---|---|
| 13 Small scenes | Yes, all twelve of `nr.Chance 0..11`, a second number for what he chose | New: `Art/chance.py` (car with an open hood, tow truck 6.3 m, crate whole and burst, purse), envelope, papers, bundle, sailor's hat. In the dark street the glass of the street lamps goes dark too, not only their light |
| 14 The living street | In part | `nr.Crowd 24`, `30`, `36`: pairs on both pavements who stop at the lit windows, groups at the theater. That people step **out of a door** I did not catch in a picture. It is only my stand-in: `nr::LiveStreet` is not connected to the walkers yet |
| 16 The parcel | Yes | `nr.Nook 3`, then `nr.Stash 1` and `nr.Stash 0`; a second number 0 to 1 holds the hand still. 1.5 s. It then lies behind the crates or in the doorway. Seen at places 3 and 10, not at the other eleven |

**The three numbers of point 14.** Canal Street in front of the theater, 21 h, 1920 x 1080, medium, sharpness fixed at 75 percent, 9 seconds each, in changing order:

| People asked for | Bodies drawn | First round | Second | Third |
|---|---|---|---|---|
| none more | 14 | 32.4 ms | 32.0 | 31.9 |
| 24 | 24 | 33.5 ms | 32.3 | |
| 30 | 30 | 33.6 ms | 32.6 | |
| 36 | 36 | 32.8 ms | 32.8 | 32.6 |

5 to 20 of them were before him, the rest behind him. **36 holds** (limit 35 ms); the people cost about 1 ms. With the sharpness at 60 percent, the lowest the game goes to at medium, it is 25.3 ms with 36. So I raised how many bodies are drawn while he walks without a mask: 30 at medium (was 20), 36 at high (was 24). With a mask nothing changed.

**A correction to my own numbers.** The game lowers the sharpness by itself as soon as a picture takes longer than 32 ms. So an average of 28 to 32 ms without the words "sharpness fixed" only says that the game keeps its speed there. It does **not** say that a new thing costs nothing. That is true for most speeds written down in this file, also for "no difference that counts" at the hot street. Also, "slowest of a hundred: 47 ms" was wrong: my stop watch only knew steps of 15.6 ms. It is exact from today. Measured again with the sharpness fixed at 75 percent, Canal Street, 21 h, two rounds:

| | First | Second |
|---|---|---|
| Nothing special | 32.9 ms | 31.3 ms |
| Stalled car | 29.1 | 29.3 |
| Two drivers quarrel | 28.3 | 29.5 |
| Tow truck | 31.3 | 31.5 |
| Boy with papers | 31.6 | 31.0 |
| Hot street | 31.1 | 31.7 |

None of them is slower than the empty street. Two are faster, I do not know why; perhaps what drives by was different. The parcel was not measured this way.

**Three weakest things, repaired and looked at again:** the bulbs still glowed in the dark street; the steam was too thin; the amber lamp of the tow truck did not show. The lamp is still small from behind.

**Pin board:** the quote on "What he says at the clock" stays inside its card now. Seen with `nr.Board 4095 11`.

**For the Creative engineer**
- Fill `nrt::Chanced` (`Game/NRTownCity.h`) from `ChanceSay`: who, where, which way, choice, and T from the moment of the choice. Fill `nrt::StashAt` with the number of the hiding place, -1 for none; start the hand with `nrh::Pocket_.Stash = 0` and `bTakes`.
- `LiveStreet::Full` may stay at 30. 36 would hold too.
- The sailor looks for a post within 7 m. At (-36.4, -1.5), (-36.4, -69.9) and (-88, -45) there is none within 4 m.
- Traffic does not go round the cars of these scenes, and they have no boxes: one walks through them. The car with the motor running has no sound.

Checks at 18:52 on the normal map: build and import passed, 16 tests: 15 clean, 1 with the known warning, none failed, none left out. Solid shapes, the eye's list, doors and ways passed.

## Step 2 joined: the first career in Unreal (2027-01-01, 18:55 to 19:40)

Played with the keys of the real keyboard, not with the keys of my tool: an old save, the hardware shop, the bench, the lane, the lift, one whole loud job (the test player, easy), the page after it, the paper. Picture `pc_pictures/s76_career.jpg`.

**It did not build.** `Core/NRJob.h` 134 joined a bool and an int with `|`; this compiler calls that an error (C4805). Repaired there, one line.

**What I saw**

| Point of the list in UNREAL_GAME.md | Seen |
|---|---|
| 1 old save | $1,741 is there as clean money, $0 dirty, the old file lies beside it as `.v2`, nothing was asked |
| 2 the pages | all twelve at home and in the shops open, nothing runs over its edge. Keyboard only; mouse and controller not by hand. Escape shuts the page and does not pause |
| 3 buy, fit, see | tall sight for the Alderman, $30, in the hardware shop by day; fitted at the bench. Gun seller after nine and the scrapyard by car: not yet |
| 4 the bench | the piece goes off, the new one sits, the page comes back with "On" |
| 5 the page after a job | paid $853, 7 bags, 14 rows one by one, Enter shows all. Another share was not tried |
| 6 to 11 | not yet |

**Repaired**
- **The lane had no gun in his hands.** He shot and hit, and one saw nothing: everything that shows a gun asks for the mask. `Game/NRGameRun.h` 184 (yours, one line): at the line he counts as masked for what is shown. With that the hands, the sights, the rounds and the answer to a press are right.
- "Step up to the line" stood there while he was at the line. Now the row of keys says: Step back, Aim, Load, Another gun, Parts on or off.
- The targets jumped to another place when he stepped up. The three that fall stand there always now.
- **The scrapyard said "dirty" and took clean money.** Car parts, vests and what one learns say "dirty or clean" now, with both marks.
- The page after a job cut its top row in half, and told the sum in the safe before anything was counted.
- **"Back to the garage" led to the planning board.** It leads into the garage now. In the first menu: "Plan the next job" and "To the garage".
- The mark for few rounds counts with the magazine that is on the gun.
- The command `nr.Desk` with a number opens the real page (1 bench to 14 car wash), `nr.Desk pick 2` presses a row. New: `nr.Now`, only to read, which screen is up.

Checks at 19:28: build passed, 16 tests: 14 clean, 2 with a warning, none failed, none left out. Solid shapes, the eye's list, doors and ways passed. `Tools/check_game.py`: GAME CHECK OK, with the change below.

**For the Creative engineer**
- `Core/NRJob.h` 134 and `Game/NRGameRun.h` 184, see above.
- `SameKeys` says: the rules have changed since `trial_path.txt` was written. Please write it again. Furthest apart is 2 mm.
- `Tools/check_game.py` 69: Windows allows no `os.symlink`. `nr_town_check.py` has `link(a, b)` for it now; with `town.link` instead of `os.symlink` in that line the check runs here.
- The bench opens on the gun he carries and says "Nothing new lies here", while the new sight for the other gun lies there. Open it on the gun that has something new.
- `Dollars()` in `NRGameShop.h` 49 writes $1741, the head of the page $1,741.
- What is on already ("You have it on", "Leave it here") has a blue button that does nothing.
- For `BALANCE_LATER`: on easy 84 officers were beaten in eight minutes with 89 shots.

## Where I stopped (2027-01-01, 19:40 Eastern)

Points 1 to 8, 10 to 13 and 16 of step 3 and the gray house of step 5 are done. Point 14 is measured and waits for the rules. Of point 9 the hooks of the mask wall are open. **Now:** the rest of the first career with step 2 (gun seller, scrapyard, points 6 to 11). **Next:** point 15 (pieces for the three guns), the hooks, then the small jail of step 4.

## Still open

- By the owner: playing a loud job with their own hands and ears. The test player has played three whole ones.
- The two patrolmen who watch in the pauses. A trade from a quiet start and with the line cut.
- By me: what part 6 names as weakest.
- Unreal keeps writing its section `AndroidFileServerRuntimeSettings` into `Config/DefaultEngine.ini`; it is not committed.
