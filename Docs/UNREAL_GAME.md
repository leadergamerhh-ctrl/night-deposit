# The whole game in Unreal: contract of the move

Owner's order, 2026-12-29: "transfer everything into Unreal Engine. Pause phase 3 for right now. Just have everything transferred over. And then resume the phases."
Everything the browser game does and shows exists in Unreal afterwards, driven by the same rules in `Source/NickelRain/Core/`. What is not moved stands in the last section with its reason. **Unreal does not run in the cloud: every line about looks, sound or speed is unverified until the PC has run it.**

## 1. How it fits together

`ANRPlayController::PlayerTick` does everything once per picture, in this order: keys → `nrg::Flow::Frame` (menus, rules at a fixed 60 steps a second, view) → eye → town, people, hands, effects, sound, screen → events are cleared → save.

| File in `Source/NickelRain/Game/` | What it is | Unreal in it |
|---|---|---|
| `NRGameState.h` | `State` (every number of the browser's `s` and `d` under the same names, plus `People Cars Things Horses`), `Event` | no |
| `NRGameRun.h` | `Run` steps the rules exactly as `Web/bridge_job.cpp`, blends pictures; `Memory` is what the city knows | no |
| `NRGameOptions.h` `NRGameControls.h` | all settings, save texts; the 29 acts, their keys, changing them, sticks, aim help | no |
| `NRGameView.h` `NRGameFlow.h` | the eye in all situations, rumble; screens, start and end of a night, orders, dial, buying; `Moment` | no |
| `NRGamePart.h` | `FNRPart` (Begin, NewJob, Show, End), `FNRParts`, `NRPlace` (places and turns into Unreal, models by name) | yes |
| `NRGame.h/.cpp` | `ANRPlayMode`, `ANRPlayController`, `ANRPlayPawn` | yes |
| `NRTown NRPeople NRHands NRFx NRScreen NRSaveFile NRSound` | one part each, for the builders below | yes |

Rules for every part: change nothing in the rules; no own Tick, no collision, no physics; load assets in `Begin`, make components once and reuse them; keep no reference to a `Moment`; ask `Parts->X` for null; a missing asset gives one log line `NR_GAME ...` and a plain stand-in, never a crash. In `NewJob` everything goes back to how a night begins. When `M.Extras` is not empty, those people are drawn instead of `S.People`.
Engine-free sums (which clip, which colour, which slot) go into a header without Unreal, so that a plain check can prove them. 5.8 returns `TObjectPtr` from many getters: write `ToRawPtr(...)`. Look up every signature you are not sure of.

## 2. Units, names, maps

- Rules: metres, x east, y north, z up, radians, yaw 0 looks north, left counts up. Unreal: `(x, -y, z) * 100`, only through `NRPlace` in C++ and `nr_plan.unreal_place` in Python. A model points along its own +x. Asphalt lies at z -0.13. `Eye.Up` and `Options::Fov` are the HEIGHT of the view in degrees; the pawn turns them into Unreal's width.
- Folders of assets: `/Game/NickelRain/Models Materials Textures` (as before), new: `Town People Hands Screen Audio`. Names: `SM_ SK_ A_ M_ MI_ T_ S_`. Sources in git: `Art/unreal/{town,people,hands}`, `AudioSource/unreal`, through LFS; `Art/unreal` at most 120 MB in all, sound at most 40 MB. `Art/export` is not in git: what the PC needs is copied or made smaller into `Art/unreal`.
- Maps: `L_PortSorrow` = whole town, shop inside and hideout, made by `nr_town.py`. `L_TestRoom` = the plain test room, an almost empty map made by `nr_town.py`; `ANRTown` builds the boxes at run time from `graymap::Boxes`. `L_TrialStreet` stays the small test, untouched. World Settings of both new maps: `/Script/NickelRain.NRPlayMode`.
- Actor tags: every actor made by a script `NRGame` (that is what is thrown away on the next run); `NRStart`; `NRSignal` + `J<n>` (junction); `NRRain NRSky NRMist NREye` as in `UNREAL_TEST.md`; new: `NRMover` + name of the leaf or mover (section 3, T6), `NRLamp` + `L<n>` (seven lamps of the shop), `NRNeon` (may flicker), `NRPane` + `P<n>` (glass that can break), `NRHome` + place name from phase 3 (`home_table` ...), `NRTrain`.
- Python: each part is `nr_<part>.py` with one function `build()`, reporting with `check`/`tally` under names that begin with `<part>_`. `nr_game.py` runs them all and writes `Saved/game.json`; its class `Level` opens, places and saves maps. Never import `nr_street`: it runs at once.

## 3. Checklist with owners

Browser source in brackets (`Web/src`). A part is moved when every line of it is ticked in the builder's report or stands in section 8.

**LEAD, done and proven without Unreal**
- L1 every rule step, cue and number (bridge_job.cpp, rules.js) · L2 blending of pictures · L3 all acts with two keys and a button, foot and car, later key wins, hold or press for aim/crouch/run, clash search, key names for three controller families (core.js, input.js) · L4 dead zones, curves, zoom, faster turn at the edge, aim help, inverted axes, swapped sticks, order wheel by mouse and stick
- L5 the eye on foot: steps, lean, slide, climb, fall, breath, recoil that the hand pulls against, hits, shake, train, wall guard, sights and scope; at the dial; waiting in the car; chase view and driver's seat; in and out through the door (camera.js, drive.js) · L6 rumble (thump)
- L7 opening shots with the four walking, title view, shop photo view, skip, fade (main.js, title.js) · L8 start of a job loud or quiet, walk, test room, pause on lost window, end after 1.6 s or 2.6 s, newspaper facts, share, best, jobs, pocket money from small robberies, buying guns and tricks, gadgets, lie low, begin again · L9 orders by tap or wheel and what a tap means, dial repeats, changing guns, horn, answers to presses that cannot be done (`Wait`), hit stop · L10 options and profile as text with a check sum and a copy before it

**TOWN** — files: `Content/Python/nr_plan.py nr_town*.py`, `Game/NRTown*`, `Art/unreal/town`
- T1 houses, streets, yards, alleys, props, signs, names, posters from `Art/kit_data/district.json` (street.js); never fixed numbers, both towns; no parked cars in the map: ALL cars come from `S.Cars` · T2 lamps, window light, neon, garage bulbs, moon, mist, wet road, puddles · T3 night sky, city glow, clouds
- T4 rain 0/2600/5200/8000 drops by quality, dry under roofs (`dry`), splashes, drips; in a job and a walk only while `S.Rain`, in opening, title and board always · T5 lightning and thunder every 16 to 46 s (`Bolt()`; off with `Opt.bFlash`), neon that flickers, elevated train when `S.Train`, steam, traffic lights from `World.Lamp(J, bNorthSouth)`
- T6 the shop from room.json, gear.json (shop.js): rooms, shelves, goods, cage, desk, safe with money, seven lamps with light cones and dust; power levels `S.Power S.PowerBack`; movers: `S.Leaf[0..7]` = door_office door_stock door_connecting back_door street_door_l street_door_r fusebox_door safe_door; skylight_sash (`Skylight`), grate_cover (`Grate`), safe_bolts and safe_handle (`SafeOpen`), safe_dial (`DialAt` x pi/50), fusebox_lever, safe_cash_0 safe_cash_1 safe_rings cage_cash (`Took[0..3]` hides them), glass cases (`Shelf`: 0 whole, 1 smashed, 2 empty), steel shutter when bit 11 of the counters is set (phase 3)
- T7 panes that break where they are hit and stay broken until the next night (the line of every `Shot` that crosses one, `GlassSmash`, `FrontSmashed`; only a picture, the rules do not know the holes; fx.js Panes) · T8 cars: six models, wheels, steering, springs, roll-over, brake lamps, headlights, siren lights, dents of light smoke below 35 %, wreck, bags in the trunk, own car from inside (steering wheel, dash) (drive.js); use `ANRTrialCar` with `nrg::ShowOf(Car)` · T9 roadblock horses, broken ones too · T10 pigeons and alley cat · T11 brightness: the plan of `NRTrialLight.h`, given back by `Stops()`
- T12 test room: boxes, seven lamps at 7 m, measures on the floor, cones the car knocks over, targets (`EThing::Target`), hits shown (room.js) · T13 for phase 3: hideout with its places, landmarks (bank, ferry, power, radio, pier), street name signs, from the paused branch; built as models now, placed only when the town data names them

**PEOPLE** — `Content/Python/nr_people.py`, `Game/NRPeople*`, `Art/unreal/people`
- P1 man and woman, three steps of detail, coats, hats, uniforms, skin and cloth colours by id, police kinds, watchman, marksman, bulldog with steel and tank (people.js) · P2 the four with masks heron, moon, furnace, clock; bare faces before · P3 all 22 `EPose` with blends, walk and run by `Speed` without sliding feet, aim by `Aim`, head by `Look`, `PoseTime` · P4 guns in hand, torch, umbrella, bag, telephone, tied hands, hands up · P5 falling, wounded, helmet and steel that come off, flinch on a hit, a tell before a shot · P6 people of the street: talk, wave, flee, cower, call · P7 drivers in the seats of near cars, the crew in ours · P8 hidden closer than 0.4 m, beyond 85 m not drawn · P9 `Muzzle` and `Head` for the others · P10 the four of the opening from `M.Extras`

**HANDS and effects** — `Content/Python/nr_hands.py`, `Game/NRHands*`, `Game/NRFx*`, `Art/unreal/hands`
- H1 arms with gloves and sleeves, four guns with every moving part (hands.js, arsenal.json) · H2 clips of each gun: idle walk sprint draw away fire dry reload reload_empty (Harbor shell by shell, Longshore out and in) melee point carry in/out/throw vault · H3 free hands: mask on and off, use, smash, key, revive, drill, bag lift and throw, rope, toss, steer · H4 sights exactly in the middle (`View.Ads`), sway, weight, kick, drawn in at walls (`View.Ahead`), low hold, scope with bars and glass · H5 own view angle 54 (height) so that the world's angle does not stretch them · H6 hidden when `!View.bHands`; in the driver's seat the hands on the wheel turn with `Steer`
- H7 things: bags cash/silver/jewels/furs, drill with turning bit, smoke when it jams, kits, crates, grenades, time clock, gadgets lying, flying and working (`GadgetPlaced`, `GadgetFired`; stay 1.5 5 11 9 1.5 .8 8 1.5 s) (props.js, job.js)
- F1 muzzle flash with light, tracers from `Muzzle`, eight for a shotgun (`bFirst`), near misses · F2 hits by material wood brick stone steel plaster glass flesh: sparks, dust, chips (160), marks (220) · F3 brass 48 and hulls 16 with a delay per gun · F4 smoke bombs, gas, tank burst, drill sparks, exhaust, tyre smoke, spray, splashes of steps · F5 glass shards, wounds, blood drops · F6 numbers lower with `Opt.Quality`

**SCREEN** — `Game/NRScreen*`, `Game/NRSaveFile*`, `Content/Python/nr_screen.py`
- S1 opening: nickel falls 3.3 s through the rain into a puddle, sign NICKEL RAIN wakes in the ripples (until 6.4 s nothing else is seen), "Port Sorrow, 1952", "Any key skips" (title.js) · S2 title with its five lines and save note · S3 board: job, loud or quiet, what Moreau knows (16), found things, difficulty, guns, kit, gadgets, tricks, lie low, photo of the shop (menu.js, words.js) · S4 settings: Sound, Picture (add brightness), Comfort, Play; back to the usual · S5 keys: two tables, new key by pressing it (`Player->Pressed()`), clash question, page for mouse and controller with a live picture of the sticks · S6 pause · S7 newspaper with headline, picture taken in the job (`M.bPhoto`), tally, what they saw · S8 mouse, keys and controller work in all menus (`Keys.Pick`)
- S9 goal, alarm and wave card, three crew cards, notes (four, 4.2 s), drill card, bags, life and armour, gun card, cross by `Spread`, hit mark, six arcs of damage, eye of the quiet way, prompt with ring, keys line, 14 signs in the world, banner, down card, order wheel, speed and heat card, dial, map with way home, pictures per second (hud.js) · S10 every text of cues, notes, tips, banners (job.js `on...`, driveCue, panel, prompt_) with key names of the device in use · S11 subtitles through `Say`; text size, strong contrast · S12 moods: hurt, near death, black and white film (red stays), focus, mask going on, wet eye, speed, scope (gfx.js) · S13 save files with a copy before the last one

**SOUND** — `Content/Python/nr_sound.py`, `Game/NRSound*`, `AudioSource/unreal`
- A1 every sound of `def('...')` in audio.js, made once by its own code and kept as files; loops seamless · A2 guns with near layer, tail by place, far version, passing bullets · A3 steps by `S.Under()`, own and others (`Step`, `StepOther`) · A4 six nearest engines by `Rpm` and `Throttle`, skids, crashes, horns, sirens (9 s, then gone) · A5 rain by what is above (street, tin, glass, cloth), thunder after `Town->Bolt()`, city, train, hum of the lamps, drill, gas, bell, telephone (14 s) · A6 space: street, alley, shop, back room, car; walls muffle (`World.Walls`) · A7 music by state: title calm tense warning assault pause urgent chase paid lost, short stings · A8 voices from `Web/data/voice`, who says what and when, captions with `Screen->Say` · A9 heart and dull hearing when hurt · A10 volumes master music effects voice ambience and mute, menu clicks (`Click`)

## 4. What to ask for

`M.S` picture state, `M.World.Latest()` last step, `M.Events` with `E.Is(nr::EJobCue::Shot)`, `E.Is(nr::EDriveCue::Horn)`, `E.Is(nrg::EOwn::Step)`; `M.View` eye, `Ads`, `bScoped`, `Ahead`, `bHands`, `bCabin`, `bSwitch`, `Into`; `M.Opt`, `M.Game.Screen`, `Near`, `WheelOpen()`, `WheelAt`, `DrillTime`, `Armour`, `Paper`; `M.Dt` (0 in pause), `M.WorldDt` (slower after a kill), `M.bStill`, `M.bPhoto`. Ids: 0 player, 1-99 watchmen, 100 Dot, 101 Sal, 102 Augie, 200+ police, 400+ people of the job, `Key()` = 10000 + id for walkers, cars of the job 10000 + id. `Who` of `StepOther` is a `Key()`; `Who` of a cue is the plain id.
`EOwn`: Begin Step StepOther Stage MyKill LetGo Ordered NoTool Wait Horn. The first cue of a step is the oldest. A shotgun is eight `Shot` cues of one `Who`: bang and flash only for `bFirst`.

## 5. Budgets for this PC (Radeon 780M, 11.8 GB shared by everything)

The street alone ran at 25 to 40 pictures a second with simple lighting (Lumen off), 526 models, 501 blocks, 143 lights. Goal: 30 in the worst place of the whole game at 1280 x 720, picture quality 1. Unverified.

| | whole game | of it |
|---|---|---|
| draw calls in view | 1500 | town 900 (instances for everything that repeats), cars 200, people 200, hands 40, effects 40 |
| lights with shadows | 4 at once | street lamps 2, inside 2; none on cars, flashes, torches |
| lights without shadows | 40 within 45 m | the rest is glow in the material; cars two spots for the three nearest |
| triangles in view | 2.5 million | Nanite where nothing is transparent or skinned; other models with three steps of detail |
| textures | 700 MB in memory | 1K, only hands and own gun 2K; share the pictures in `Art/textures` |
| people with bones | 24 | 8 with full bones, the others fewer bones and half the rate |
| cars | 24 within 120 m | the others not drawn |
| particles | 600 instances | instanced meshes moved by `Show`; no Niagara |
| voices of sound | 32 | |
| time of the rules | 1 ms a picture | measured in the cloud, keys and eye included: 0.12 ms a picture, worst 2.1 ms, with 44 people and 100 cars in the lists |

Quality 0 and 2 may halve and double effects, rain, shadowed lights and distances. Simple is allowed: far houses as blocks, far people without face and fingers, mist instead of a far city, a mirrored sky instead of real reflections, window rooms as pictures. Not allowed to be simple: the shop, hands, guns, masks, the safe, faces within 5 m.

## 6. How it starts

1. `Tools/setup.ps1` as always. With line 1 of section 7 applied it also builds the game. Alone, after the street: `UnrealEditor-Cmd.exe NickelRain.uproject -ExecutePythonScript=nr_game.py -unattended -nosplash -stdout`.
2. `UnrealEditor.exe NickelRain.uproject /Game/NickelRain/Maps/L_PortSorrow -game -windowed -resx=1280 -resy=720`. With `-nrstart=title|board|loud|look|roam|gray` it begins there. Test room: map `L_TestRoom`.
3. Anything on the owner's PC needs the owner's yes.

## 7. How each part is proven without Unreal, and hand-over to the joiner

- Rules, keys, eye, screens: `Source/NickelRain/Tests/game_check.cpp` (command in its first lines), against this town and the one of phase 3. After a change of the rules or of `Web/bridge_job.cpp` run it again; `NRGameRun.h` has to follow the bridge. The small test: `trial_check.cpp`, `Tools/check_street.py`.
- Every part: its engine-free header with a guarded check (`Game/NR<Part>Check.cpp`, `#ifdef NR_<PART>_CHECK`); its C++ against pretended headers (finds slips, proves nothing about Unreal); its Python with `Tools/unreal_stand_in.py` run twice, the second time without copies; sizes and places against the data files; pictures of its models with `Art/bl`; sound files by length, peak, seam of loops and total size.
- In Unreal: `Automation RunTests NickelRain` has `NickelRain.Game.Flow` and `.Save`; each part adds one test `NickelRain.Game.<Part>` that every asset name in its C++ exists.
- The joiner owns all LEAD files and may change interfaces; builders write wishes into their report. Two hooks wait for the joiner:
  1. Last line of `Content/Python/nr_street.py`: `step("whole_game", lambda: __import__("nr_game").run())  # the whole game, after the street and its report`. Tried with the stand-in: the street's own checks stay as they are, `setup.ps1` shows a failure of the game as a note and goes on.
  2. When the PC has shown the new map: `Tools/setup.ps1` line 14 `$map = "/Game/NickelRain/Maps/L_TrialStreet"` to `$map = "/Game/NickelRain/Maps/L_PortSorrow"`, in `$words` add `whole_game = "Parts of the whole game are missing"`, and both start maps in `Config/DefaultEngine.ini`. **The owner approved setup.ps1 line by line: ask first.**
- After phase 3 is merged: run the export and `nr_game.py` again. The town, hideout and its places come from the data; `HomeOnFoot` is found by itself.

## 8. Lists

**For the rules (proposals, nothing waits for them)**
1. `NRJob.h` and `NRDrive.h` both define `nr::YawOf` with the same meaning: keep one, in `NRWorld.h`. Until then `Trial/NRTrialRules.h` renames the second.
2. `NRRoom.h` and `NRWorld.h` use `std::greater` without `#include <functional>`: add it.
3. `Profile::Finds` ("Found so far" on the board) is read by the browser but nothing ever fills it. A cue for the four things of `FINDS` in words.js would. `Flow::Found(n)` is ready.
4. Steps of others are guessed from distance walked (1.5 m, as in the browser). A cue per step would fit the feet better.

**Not moved, with reason**
- Touch controls and phone layout: this is the PC version.
- Loading bar with a retry, picture memory of the browser, "click to look around", lost graphics context: Unreal does this itself.
- Changing the number of dots by itself when it is slow (main.js adapt): Unreal's own screen percentage takes its place; the screen part offers it as a setting.
- The setting "raw mouse": Unreal always gives the raw mouse here.
- Links with `?job ?roam ?room ?seed`: replaced by `-nrstart=`.
- The save of the browser is not carried over; both keep their own.
- Job of phase 3 (new town, hideout in use, police out of the garage): paused. Its models come now, its rules when phase 3 is merged.
