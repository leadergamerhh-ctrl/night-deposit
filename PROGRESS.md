# PROGRESS

Nickel Rain is built through the ten phases of `Docs/WORLDFORGE.md`, in order. A phase starts only when the gate before it is passed. Status rests on evidence, not intent. The gates are judged on the browser version of the pawnshop job, its street and the district; everything in Unreal stays **unverified** until it runs on the owner's PC. Record of version 1: `Docs/PROGRESS_V1.md`.

**Current step (2026-12-29):** phase 2 only. The owner asked for the phases strictly in order.

| Phase | Gate for version 2 | Evidence | Missing |
|---|---|---|---|
| 1 Vision | **Passed** 2026-12-28 | `GAME_CARD.md` version 2 written from the owner's answers. `DESIGN.md`: hook, loop at three scales, three pillars, world, palette, sound, 16.7 ms budget; every scope item names its pillar | Nothing |
| 2 Movement, camera, controls | In progress | 2026-12-29, browser: player rules 171 of 171, world rules 3954 of 3954, car rules 604 of 604, rules on foot among cars and people 199 of 199, browser checks 338 of 338 (`Web/tests/phase2/run.sh`): metrics below, camera never in or behind anything that is drawn, doors in motion, shop fronts and standing cars included, every car that is drawn is solid and every solid one is drawn, hands in the picture for every job, every input answered in the next picture, whole loud job to the hideout with keys and with a make-believe controller. The inside of the shop is clearly visible | A person has to play it: feel is judged from pictures and numbers only. A real controller and a real graphics card were not available. See "Still weak" below. Unreal **unverified** |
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
Measured on 2026-12-28 in the browser version's rules, by `Tests/player_tests.cpp` and `Tests/drive_tests.cpp` (`bash Tests/run.sh player_tests`, `bash Tests/run.sh drive_tests`). The browser checks repeat the main ones with real keys in the gray room (`?room`). Design spaces for phase 3 from these numbers. There is no jump: running at anything up to 1.1 m climbs it.

| Player | Measured | Must stay in |
|---|---|---|
| Walking speed | 3.50 m/s | 3.45 to 3.55 |
| Walking sideways | 3.22 m/s | 3.15 to 3.30 |
| Walking backwards | 2.80 m/s | 2.70 to 2.90 |
| Sprint | 5.90 m/s | 5.80 to 6.00 |
| Crouched | 1.70 m/s | 1.65 to 1.75 |
| Aiming | 2.20 m/s | 2.10 to 2.30 |
| Aiming, crouched | 1.30 m/s | 1.20 to 1.40 |
| Crawling when hit | 0.70 m/s | 0.65 to 0.75 |
| Eye when hit | 0.50 m | 0.45 to 0.55 |
| First picture after the key (60 a second) | 12 mm | 8 to 30 |
| Time to full walk | 0.15 s | 0.10 to 0.20 |
| Distance to full walk | 0.34 m | 0.20 to 0.45 |
| Time to stand, from a walk | 0.17 s | 0.10 to 0.20 |
| Distance to stand, from a walk | 0.29 m | 0.20 to 0.35 |
| Time to full sprint | 0.60 s | 0.50 to 0.75 |
| Distance to full sprint | 2.56 m | 2.00 to 3.20 |
| Time to stand, from a sprint | 0.33 s | 0.25 to 0.40 |
| Distance to stand, from a sprint | 1.05 m | 0.80 to 1.20 |
| Time to turn round, walking sideways | 0.25 s | 0.20 to 0.35 |
| Drift in a right angle, sprinting | 0.71 m | 0.50 to 1.20 |
| Time for a right angle, walking | 0.12 s | 0.08 to 0.18 |
| Sprint in a bend of 115 degrees a second, never below | 5.90 m/s | 5.30 to 5.90 |
| Longest sprint | 8.7 s | 7.5 to 9.5 |
| Breath before the next one | 1.7 s | 1.2 to 2.0 |
| Eye, standing | 1.62 m | 1.61 to 1.63 |
| Time to crouch | 0.27 s | 0.12 to 0.30 |
| Eye, crouched | 0.98 m | 0.97 to 0.99 |
| Time to stand up | 0.28 s | 0.15 to 0.35 |
| Body width | 0.54 m | 0.50 to 0.56 |
| Height, standing | 1.77 m | 1.75 to 1.80 |
| Height, crouched | 1.14 m | 1.10 to 1.20 |
| Slide, length | 2.97 m | 2.70 to 3.20 |
| Slide, time | 0.65 s | 0.60 to 0.70 |
| Slide, top speed | 6.36 m/s | 6.20 to 6.60 |
| Slide, eye | 0.90 m | 0.88 to 0.92 |
| Slide on wet ground, longer by | 24 % | 20 to 30 |
| Climb over 0.9 m, time | 0.45 s | 0.40 to 0.50 |
| Climb, how far it carries a runner | 1.36 m | 0.90 to 1.60 |
| Speed after it | 3.64 m/s | 3.00 to 4.50 |
| Highest thing he climbs over | 1.1 m | 1.1 to 1.1 |
| Climb with a bag, time | 0.90 s | 0.85 to 1.00 |
| Highest block he gets onto | 1.1 m | 1.1 to 1.1 |
| Highest step | 0.30 m | 0.30 to 0.30 |
| Walking up a slope of 22 degrees | 2.94 m/s | 2.80 to 3.30 |
| Falling 2.38 m takes | 0.52 s | 0.45 to 0.60 |
| Speed left after it | 0.98 m/s | 0.00 to 2.00 |
| Lean | 0.35 m | 0.30 to 0.36 |
| Eye over low cover, aiming | 1.25 m | 1.23 to 1.27 |
| Walking with cash | 2.98 m/s | 2.92 to 3.04 |
| Throwing a bag | 5.85 m | 5.50 to 6.20 |
| Longest step of a flying bag | 0.23 m | 0.05 to 0.30 |
| Walking with silver | 2.10 m/s | 2.04 to 2.16 |
| Distance to stand with silver | 0.14 m | 0.08 to 0.30 |
| Walking with jewellery | 2.98 m/s | 2.92 to 3.04 |
| Walking with furs | 2.80 m/s | 2.74 to 2.86 |
| Sprints through a 0.9 m doorway, aimed up to 0.45 m beside its middle | 100 % | 95 to 100 |
| Walks through it at up to 34 degrees | 100 % | 95 to 100 |
| Along a wall, looking 30 degrees into it | 2.92 m/s | 2.90 to 3.50 |
| Reach to a bag | 1.30 m | 1.20 to 1.35 |
| Reach to a door | 1.10 m | 1.05 to 1.20 |
| Spread of the revolver, standing | 1.26 degrees | 1.24 to 1.28 |
|   aiming | 0.23 degrees | 0.21 to 0.25 |
|   time to the eye | 0.15 s | 0.14 to 0.18 |
|   from the sprint to the shot | 0.13 s | 0.00 to 0.16 |
|   climb of 6 aimed shots, held down by nobody | 8.0 degrees | 0.5 to 25.0 |
|   shots a second | 2.61  | 2.50 to 2.65 |
| Spread of the pump gun, standing | 2.87 degrees | 2.85 to 2.88 |
|   aiming | 2.06 degrees | 2.04 to 2.08 |
|   time to the eye | 0.22 s | 0.19 to 0.23 |
|   from the sprint to the shot | 0.18 s | 0.00 to 0.22 |
|   climb of 6 aimed shots, held down by nobody | 13.6 degrees | 0.5 to 25.0 |
|   shots a second | 1.10  | 1.06 to 1.12 |
| Spread of the submachine gun, standing | 1.49 degrees | 1.47 to 1.51 |
|   aiming | 0.57 degrees | 0.55 to 0.59 |
|   time to the eye | 0.18 s | 0.17 to 0.21 |
|   from the sprint to the shot | 0.17 s | 0.00 to 0.19 |
|   climb of 12 aimed shots, held down by nobody | 4.2 degrees | 0.5 to 25.0 |
|   shots a second | 10.51  | 10.08 to 10.71 |
| Spread of the rifle, standing | 2.29 degrees | 2.27 to 2.31 |
|   aiming | 0.05 degrees | 0.03 to 0.07 |
|   time to the eye | 0.27 s | 0.25 to 0.29 |
|   from the sprint to the shot | 0.23 s | 0.00 to 0.26 |
|   climb of 5 aimed shots, held down by nobody | 9.9 degrees | 0.5 to 25.0 |
|   shots a second | 1.30  | 1.25 to 1.33 |
| 30, 60 and 144 pictures a second: largest difference in place, 6.5 s, five scripts | 12.1 mm | 0.0 to 20.0 |
| Fastest he ever gets with wild hands, 12 minutes | 6.45 m/s | 5.00 to 9.00 |

### Solid world
Measured on 2026-12-29 by `Tests/foot_tests.cpp` (rules) and `Web/tests/phase2/solid.js` (real keys, against what is drawn).

| On foot | Measured |
|---|---|
| Six minutes of running at traffic: inside a car, longest step | 0 pictures, 0.13 m |
| Crossing the streets without looking, 128 times: inside a car | 0 pictures |
| Police cars and the getaway car arriving where he stands, six places: inside, longest step | 0 pictures, 0.15 m |
| Nearest to a passer-by, to the watchman, middle to middle | 0.49, 0.50 m |
| Taps on fire or reload while the other gun comes up, 176 tries: lost | 0 (84 before) |
| Eye in a slide, fall in one picture in the open and near a wall | 122, 122 mm (260 before) |
| Places in front of houses where he stands inside something drawn, of about 40,000 | 0 |
| Holes in the ground pieces, near, middle and far, worst piece | 0.14 % (30 % before) |
| Car pressed into the outer corner of the town, 64 ways: stays there | 0 |
| Driver of the rules with his nose in a narrow yard, 31 ways: stays there | 0 (9 before) |
| Two minutes of shots in the shop, eight times: patrol cars and patrolmen of the streets that join in | 0 (before, a car and two men could stand across the back door for good) |
| One of the crew standing in a doorway: time until he is past | 1.5 s |
| Walking at everybody who stands about in a walk without a job, middle to middle | 0.50 m (he went through them before) |
| The job's cars in the traffic, five times two minutes loud: one car in another | 0 pictures (11 to 29 % of all pictures in six towns before) |
| The alley car when it gets loud | pulls out, brakes for him, gone by 88 m; before, a picture of it stayed that he could walk through |
| Cars he has driven and left, four tries: still drawn | 4 (0 before) |
| Pictures of a real browser run inside a drawn car: quiet, loud, walk | 0 of 6,800 (1,495 in the loud part before) |
| Q again at any moment of a gun change, 80 moments: not heard | 0 (in the browser 32 of 36 before) |
| Only gas, 200 starts close to walls: car stays stuck | 5 (27 before) |
| Arrested on a walk without a job | let go at the hideout after 2.4 s, traffic drives on; before, the town stood still for good |

### Camera
Checked by `Web/tests/phase2/camera.js` in about 13,000 pictures: on foot, climbing, sliding, leaning, in the car, in the shop, street and alley. `drawn.js` asks the same against the triangles that are really drawn, not the boxes of the rules, in about 33,000 more: shop, street, alley, corners, 24 passes through the swinging inner doors, and a sedan and a truck backed against the fronts.

| Camera | Measured |
|---|---|
| Eye height standing, crouched, sliding, hit | 1.62, 0.98, 0.90, 0.50 m |
| Pictures inside or behind a wall | 0 |
| Nearest solid to the eye, gray room | 13.6 cm |
| Nearest solid to the eye, shop, street, alley | 12.1, 11.2, 26.0 cm |
| Nearest solid to the eye, climbing, sliding, leaning | 26.9 cm |
| Nearest solid to the camera behind the car | 27.9 cm |
| Longest step of the eye beside a swinging door | 7.2 cm |
| In and out of sedans, taxi and truck, seen from the seat: car in the eye | 0 pictures (the truck's door frame before) |
| Camera behind the car at 59 places with standing cars: inside one | 0 of 2,006 pictures (80 before) |
| Camera behind the car when backed against a front, middle distance | 5.5 m |
| Longest step of that camera beyond the car's own | 0.73 m |
| Slide from a sprint at 30, 60, 144 and mixed pictures, largest difference | 0.04 mm |
| Middle of the picture hidden by the flash when aiming, worst gun | 4.5 % |
| Longest wait from an input to the picture that shows it | 1 picture |

### Cars
| Car metric | Black sedan | Getaway sedan | Taxi | Delivery truck |
|---|---|---|---|---|
| 0 to 40 mph, dry | 4.8 s | 3.8 s | 5.1 s | 9.8 s |
| 0 to 40 mph, wet | 4.8 s | 4.0 s | 5.1 s | 9.8 s |
| Top speed | 57 mph | 63 mph | 55 mph | 43 mph |
| Braking from 40 mph, dry | 15.8 m | 14.8 m | 16.1 m | 19.2 m |
| Braking from 40 mph, wet | 18.8 m | 17.9 m | 19.2 m | 21.8 m |
| Turning circle at 10 mph, wet | 11.6 m | 11.6 m | 11.6 m | 11.5 m |
| Turning circle at 25 mph, wet | 32.1 m | 30.6 m | 32.7 m | 36.4 m |
| Turning circle at 40 mph, wet | 75.1 m | 72.1 m | 76.5 m | 60.6 m |
| Handbrake turn from 25 mph, wet: angle | 171 degrees | 168 degrees | 173 degrees | 190 degrees |
| Handbrake turn from 25 mph, wet: time | 2.2 s | 2.1 s | 2.2 s | 2.5 s |
| Handbrake turn from 25 mph, wet: first 90 degrees | 1.00 s | 0.98 s | 1.00 s | 1.08 s |
| Handbrake turn from 35 mph, wet: angle | 209 degrees | 199 degrees | 214 degrees | 268 degrees |
| Handbrake turn from 35 mph, wet: time | 2.7 s | 2.7 s | 2.7 s | 3.1 s |
| Handbrake turn from 35 mph, wet: first 90 degrees | 0.98 s | 0.97 s | 0.98 s | 1.07 s |
| Speed kept 1 s after a wall at 15 degrees | 108 % | 112 % | 107 % | 100 % |
| Speed kept 1 s after a wall at 30 degrees | 93 % | 96 % | 92 % | 85 % |
| Speed kept 1 s after a wall at 45 degrees | 74 % | 78 % | 74 % | 67 % |
| Speed kept 1 s after a wall at 60 degrees | 30 % | 33 % | 30 % | 24 % |
| Back on the road, nose in a wall | 3.4 s | 3.3 s | 3.4 s | 3.6 s |
| Back on the road, wedged in | 2.7 s | 2.6 s | 2.7 s | 6.4 s |
| Back on the road, on its side | 1.6 s | 1.5 s | 1.6 s | 1.7 s |
| Back on the road, on its roof | 2.1 s | 2.1 s | 2.2 s | 2.3 s |

Getting into a car takes 1.2 s and works from 1.35 m.

### Getting home in the chase
The table is from before the third repair. The decent driver, 480 chases before and 480 after it: 67 and 65 % home, all levels and both starts together.

Make-believe drivers in `Tests/drive_sim.cpp`, 40 chases for each number, half the result from a street start and half from an alley start, with seeds that were not used for tuning.

| Level | New driver | Decent driver | Driver who knows the streets |
|---|---|---|---|
| Easy | 95 and 72 % | 92 and 90 % | 90 and 98 % |
| Normal | 44 and 44 % | 65 and 56 % | 68 and 62 % |
| Hard | 20 and 18 % | 60 and 32 % | 52 and 28 % |

First number: start in the street. Second: start in the alley. The row for normal was run again after the fronts got their steps and posts (80 chases each, 40 for the last number); the other rows are from before. The best driver was also taught to keep to his plan and not to turn back.

### Still weak
- The whole job was played by the test driver with 12 seeds on easy on 2026-12-29: 12 of 12 finished it with 3 bags in 142 to 226 s and never went down; 9 of 12 then got home.
- The key-tapping test driver of the browser check gets home in about half of his chases on easy (83 of 150, 75 of 150 before this repair), so `run.sh play` may need a second or third chase; it says so when it does.
- When a wall or an awning comes between car and camera at speed, the camera still moves in by up to 0.7 m in one picture.
- Aiming the revolver, the hand and sleeve cover the lower middle of the picture and the sight is small.
- On hard the best make-believe driver gets home no more often than the decent one, and less often than planned (55 %). Boxing in is what stops him.
- A long chase on easy can take ten minutes when the driver circles near the hideout without losing the police.
- Policemen can stand at arm's length in the alley and fill the picture.
- Reloading the revolver, the sleeve hides it for a moment; long guns float in a climb; the drum of the submachine gun fills the lower picture when aiming (phase 6).
- With only the gas a car stayed stuck in 13 of 1000 starts close to walls; backing up got it out in all 13.
- Beside the open shop door a black strip, the back of a wall face, can be seen from very close.
- Text on the screen is small at 1920x1080 unless the text size is raised in the settings (phase 8).
- "Take the car" can show while the car is behind the player.
- While the revolver is loaded, the loading arm still hides the gun for about a fifth of the time. That is in the animation clip (phase 6).
- A car with its nose against a wall needs reverse; gas and steering alone do not turn it out.
- Being down and very long fights were checked little on foot.
