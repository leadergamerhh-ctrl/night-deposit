# The whole game in Unreal

Owner's order, 2026-12-29: "transfer everything into Unreal Engine. Pause phase 3 for right now. Just have everything transferred over. And then resume the phases."
Everything the browser game does and shows is written for Unreal, driven by the same rules in `Source/NickelRain/Core/`. What is not moved or is simpler stands in section 8 with its reason.

**State, 2026-12-31:** the joined rules of phase 4, step 1 (`f2fa3f5`) were built in Unreal on the owner's PC with 14 tests, 0 failed (`Docs/PC_RUN_4.md`). Repair 1 after the first testers (gas, length of the waves, reasons of a loss, shorter hunts; `PROGRESS.md`) is checked outside Unreal only.

**State, 2026-12-30:** the whole game with the new city of phase 3 and its repairs up to `72ebb43` was built, run and measured in Unreal 5.8.2 on the owner's PC: 14 tests, 0 failed (`Docs/PC_RUN_4.md`; earlier runs `PC_RUN_2.md`, `PC_RUN_3.md`). Repairs after that commit are checked outside Unreal until the PC builds them. Still for a person: a whole loud job, and the sound.

## 0. Steps for the owner

1. Fetch: `git pull` and then `git lfs pull`.
2. Close the browser and other large programs, then run `powershell -ExecutionPolicy Bypass -File Tools\setup.ps1 -NoOpen`. A problem of the game shows as a yellow note `whole_game`.
3. Start the game: `powershell -ExecutionPolicy Bypass -File Tools\play.ps1` (`-Start loud`, `look`, `roam` or `board` skips the menus, `-Room` opens the test room, `-Measure` shows how long each picture takes). The first minutes stutter and look gray in places, because shaders are made. Judge it after that.
4. Play one whole loud job until you are home, and listen. The speed is measured already (`Docs/PC_RUN_4.md`): medium is the quality for this PC.
5. If something is wrong, send `Saved\game.json`, `Saved\Logs\NickelRain.log` (lines with `NR_GAME`) and `Saved\TestReport\index.json`.

What to look at first, because nobody could see it here: colours of the cards and signs (if far too bright or dark while letters are right, type `nr.ScreenLinear 1` in the console), brightness of people, hands and shop, whether the windows and bricks of neighbouring houses differ (section 7, doubtful), rain on the panes when sitting in the car, size of people (a line `came in at ... of its size` in the log), lamps that pop in, rain at low, medium and high quality, loudness of music against guns.

## 1. How it fits together

`ANRPlayController::PlayerTick` does everything once per picture, in this order: keys → `nrg::Flow::Frame` (menus, rules at a fixed 60 steps a second, view) → eye → town, people, hands, effects, sound, screen → events are cleared → save.

| File in `Source/NickelRain/Game/` | What it is | Unreal in it |
|---|---|---|
| `NRGameState.h` | `State` (every number of the browser's `s` and `d` under the same names, plus `People Cars Things Horses`), `Event` | no |
| `NRGameRun.h` | `Run` steps the rules exactly as `Web/bridge_job.cpp`, blends pictures; `Memory` is what the city knows | no |
| `NRGameProfile.h` `NRGameShop.h` | what is kept between nights, as text for the save; buying, tricks, gadgets, the places of the garage and the open page (`Shop`, owned by `Flow`) | no |
| `NRGameOptions.h` `NRGameControls.h` | all settings and their text; the 29 acts, their keys, changing them, sticks, aim help | no |
| `NRGameView.h` `NRGameFlow.h` | the eye in all situations, rumble; screens, start and end of a night, orders, dial, buying; `Moment` | no |
| `NRShopBoxes.h` | the 252 boxes of the shop's models: what a shot meets, how near the eye may come | no |
| `NRGamePart.h` | `FNRPart` (Begin, NewJob, Show, End), `FNRParts`, `NRPlace` (places and turns into Unreal, models by name) | yes |
| `NRGame.h/.cpp` | `ANRPlayMode`, `ANRPlayController`, `ANRPlayPawn` | yes |
| `NRTown NRPeople NRHands NRFx NRScreen NRSaveFile NRSound` | one part each, for the builders below | yes |

Rules for every part: change nothing in the rules; no own Tick, no collision, no physics; load assets in `Begin`, make components once and reuse them; keep no reference to a `Moment`; ask `Parts->X` for null; a missing asset gives one log line `NR_GAME ...` and a plain stand-in, never a crash. In `NewJob` everything goes back to how a night begins. When `M.Extras` is not empty, those people are drawn instead of `S.People`.
Engine-free sums (which clip, which colour, which slot) go into a header without Unreal, so that a plain check can prove them. 5.8 returns `TObjectPtr` from many getters: write `ToRawPtr(...)`. Look up every signature you are not sure of.

## 2. Units, names, maps

- Rules: metres, x east, y north, z up, radians, yaw 0 looks north, left counts up. Unreal: `(x, -y, z) * 100`, only through `NRPlace` in C++ and `nr_plan.unreal_place` in Python. A model points along its own +x. Asphalt lies at z -0.13. `Eye.Up` and `Options::Fov` are the HEIGHT of the view in degrees; the pawn turns them into Unreal's width.
- Folders of assets: `/Game/NickelRain/Models Materials Textures` (as before), new: `Town People Hands Screen Audio`. Names: `SM_ SK_ A_ M_ MI_ T_ S_`. Sources in git: `Art/unreal/{town,people,hands}`, `AudioSource/unreal`, through LFS; `Art/unreal` at most 120 MB in all, sound at most 40 MB. `Art/export` is not in git: what the PC needs is copied or made smaller into `Art/unreal`.
- Maps: `L_PortSorrow` = whole town, shop inside and hideout, made by `nr_town.py`. `L_TestRoom` = the plain test room, an almost empty map made by `nr_town.py`; `ANRTown` builds the boxes at run time from `graymap::Boxes`. `L_TrialStreet` stays the small test, untouched. World Settings of both new maps: `/Script/NickelRain.NRPlayMode`.
- Actor tags: every actor made by a script `NRGame` (that is what is thrown away on the next run); `NRStart`; `NRSignal` + `J<n>` (junction); `NRRain NRSky NRMist NREye` as in `UNREAL_TEST.md`; new:
  - `NRMover`, right behind it the name of the piece (section 3, T6), then `A:<axis> O:<open> K:<hinge|slide|turn|loot> On:<what it hangs on>` · `NRPane` + `P<n>` + `On:` or `In:` (glass that can break)
  - `NRLamp` + `L<n>` (seven lamps of the shop) · `NRPower` + `C<0|1>` (circuit) · `NRDust` (dust in a light cone) · `NRNeon` (may flicker) · `NRCityLight` + kind · `NRNight` (dome) · `NRMoon`
  - `NRSign` + `Bell|Wheel|Hour|Minute` · `NRHome` + place name from phase 3 (`home_table` ...). The train is made by the code, not in the map
  - Not a tag of a thing but of a material: `NRCopies` on `M_NR_Surface M_NR_Wet M_NR_Glass` says that they can be drawn in groups. Whoever rebuilds one of the three takes the tag off
- Names for `Fx->Burst`: listed at the top of `NRFx.cpp`. Names for `Sound->Click`: `click dud paper tick`.
- Python: each part is `nr_<part>.py` with one function `build()`, reporting with `check`/`tally` under names that begin with `<part>_`. `nr_game.py` runs them all and writes `Saved/game.json`; its class `Level` opens, places and saves maps. Never import `nr_street`: it runs at once.

## 3. Checklist with owners

Browser source in brackets (`Web/src`). **Every line below was checked without Unreal first; what has been seen in Unreal stands in `Docs/PC_RUN_2.md` to `PC_RUN_4.md`.** Where the mark (simpler) stands, section 8 says what is simpler.

**LEAD**
- L1 every rule step, cue and number (bridge_job.cpp, rules.js) · L2 blending of pictures · L3 all acts with two keys and a button, foot and car, later key wins, hold or press for aim/crouch/run, clash search, key names for three controller families (core.js, input.js) · L4 dead zones, curves, zoom, faster turn at the edge, aim help, inverted axes, swapped sticks, order wheel by mouse and stick
- L5 the eye on foot: steps, lean, slide, climb, fall, breath, recoil that the hand pulls against, hits, shake, train, wall guard (simpler), a calmer head in narrow places, sights and scope; at the dial; waiting in the car; chase view and driver's seat; in and out through the door (camera.js, drive.js) · L6 rumble (thump)
- L7 opening shots with the four walking, title view, shop photo view, skip, fade (main.js, title.js) · L8 start of a job loud or quiet, walk, test room, pause on lost window and when the controller he plays with is unplugged (`PadGone`), end after 1.6 s or 2.6 s, newspaper facts, share, best, jobs, pocket money from small robberies, buying guns and tricks, gadgets, lie low, begin again · L9 orders by tap or wheel and what a tap means, dial repeats, changing guns, horn, answers to presses that cannot be done (`Wait`), hit stop · L10 options and profile as text with a check sum and a copy before it; the title says whether the copy could be read

**TOWN** — files: `Content/Python/nr_plan.py nr_town*.py`, `Game/NRTown*`, `Art/unreal/town`
- T1 houses, streets, yards, alleys, props, signs, names, posters from `Art/kit_data/district.json` (street.js); never fixed numbers, both towns; no parked cars in the map: ALL cars come from `S.Cars` · T2 lamps, window light, neon, garage bulbs, moon, mist, wet road, puddles · T3 night sky, city glow, clouds
- T4 (simpler) rain 0/2600/5200/8000 drops by quality, dry under roofs (`dry`), splashes, drips; in a job and a walk only while `S.Rain`, in opening, title and board always · T5 lightning and thunder every 16 to 46 s (`Bolt()`; off with `Opt.bFlash`), neon that flickers, elevated train when `S.Train`, steam, traffic lights from `World.Lamp(J, bNorthSouth)`
- T6 the shop from room.json, gear.json (shop.js): rooms, shelves, goods, cage, desk, safe with money, seven lamps with light cones and dust; power levels `S.Power S.PowerBack`; movers: `S.Leaf[0..7]` = door_office door_stock door_connecting back_door street_door_l street_door_r fusebox_door safe_door; skylight_sash (`Skylight`), grate_cover (`Grate`), safe_bolts and safe_handle (`SafeOpen`), safe_dial (`DialAt` x pi/50), fusebox_lever, safe_cash_0 safe_cash_1 safe_rings cage_cash (`Took[0..3]` hides them), glass cases (`Shelf`: 0 whole, 1 smashed, 2 empty), steel shutter when bit 11 of the counters is set (phase 3)
- T7 (simpler) panes that break where they are hit and stay broken until the next night (the line of every `Shot` that crosses one, `GlassSmash`, `FrontSmashed`; only a picture, the rules do not know the holes; fx.js Panes) · T8 (simpler) cars: six models, wheels, steering, springs, roll-over, brake lamps, headlights, siren lights, dents of light smoke below 35 %, wreck, bags in the trunk, own car from inside (steering wheel, dash, rain running down the panes: `M_TwnPaneRain` takes the place of the glass, also in the waiting car) (camera.js Cabin, drive.js); use `ANRTrialCar` with `nrg::ShowOf(Car)` · T9 roadblock horses, broken ones too · T10 pigeons and alley cat · T11 brightness: the plan of `NRTrialLight.h`, given back by `Stops()`
- T12 test room: boxes, seven lamps at 7 m, measures on the floor, cones the car knocks over, targets (`EThing::Target`), hits shown (room.js) · T13 for phase 3: hideout with its places, landmarks (bank, ferry, power, radio, pier), street name signs and boards that show the way. Placed since the join of phase 3 (2026-12-29), because the town data names them now

**PEOPLE** — `Content/Python/nr_people.py`, `Game/NRPeople*`, `Art/unreal/people`
- P1 man and woman, three steps of detail, coats, hats, uniforms, skin and cloth colours by id, police kinds, watchman, marksman, bulldog with steel and tank (people.js) · P2 the four with masks heron, moon, furnace, clock; bare faces before · P3 all 22 `EPose` with blends, walk and run by `Speed` without sliding feet, aim by `Aim`, head by `Look`, `PoseTime` · P4 (simpler) guns in hand, torch, umbrella, bag, telephone, tied hands, hands up · P5 (simpler) falling, wounded, helmet and steel that come off, flinch on a hit, a tell before a shot · P6 people of the street: talk, wave, flee, cower, call · P7 (new, the browser shows nobody in cars) drivers in the seats of near cars, the crew in ours · P8 hidden closer than 0.4 m, beyond 85 m not drawn · P9 `Muzzle` and `Head` for the others · P10 the four of the opening from `M.Extras`

**HANDS and effects** — `Content/Python/nr_hands.py`, `Game/NRHands*`, `Game/NRFx*`, `Art/unreal/hands`
- H1 arms with gloves and sleeves, four guns with every moving part (hands.js, arsenal.json) · H2 clips of each gun: idle walk sprint draw away fire dry reload reload_empty (Harbor shell by shell, Longshore out and in) melee point carry in/out/throw vault · H3 free hands: mask on and off, use, smash, key, revive, drill, bag lift and throw, rope, toss, steer · H4 sights exactly in the middle (`View.Ads`), sway, weight, kick, drawn in at walls (`View.Ahead`), low hold, scope with bars and glass · H5 own view angle 54 (height) so that the world's angle does not stretch them · H6 hidden when `!View.bHands`; in the driver's seat the hands on the wheel turn with `Steer`
- H7 (simpler) things: bags cash/silver/jewels/furs, drill with turning bit, smoke when it jams, kits, crates, grenades, time clock, gadgets lying, flying and working (`GadgetPlaced`, `GadgetFired`; stay 1.5 5 11 9 1.5 .8 8 1.5 s) (props.js, job.js)
- F1 muzzle flash with light, tracers from `Muzzle`, eight for a shotgun (`bFirst`), near misses · F2 (simpler) hits by material wood brick stone steel plaster glass flesh: sparks, dust, chips (160), marks (220) · F3 brass 48 and hulls 16 with a delay per gun · F4 smoke bombs, gas, tank burst, drill sparks, exhaust, tyre smoke, spray, splashes of steps · F5 glass shards, wounds, blood drops · F6 numbers lower with `Opt.Quality`

**SCREEN** — `Game/NRScreen*`, `Game/NRSaveFile*`, `Content/Python/nr_screen.py`
- S1 opening: nickel falls 3.3 s through the rain into a puddle, sign NIGHT DEPOSIT wakes in the ripples (until 6.4 s nothing else is seen), "Port Sorrow, 1952", "Any key skips" (title.js) · S2 title with its five lines and save note · S3 board: job, loud or quiet, what Moreau knows (16), found things, difficulty, guns, kit, gadgets, tricks, lie low, photo of the shop (menu.js, words.js) · S4 settings: Sound, Picture (add brightness), Comfort, Play; back to the usual · S5 keys: two tables, new key by pressing it (`Player->Pressed()`), clash question, page for mouse and controller with a live picture of the sticks · S6 pause · S7 newspaper with headline, picture taken in the job (`M.bPhoto`), tally, what they saw · S8 mouse, keys and controller work in all menus (`Keys.Pick`)
- S9 goal, alarm and wave card, three crew cards, notes (four, 4.2 s), drill card, bags, life and armour, gun card, cross by `Spread`, hit mark, six arcs of damage, eye of the quiet way, prompt with ring, keys line, 14 signs in the world, banner, down card, order wheel, speed and heat card, dial, map with way home, pictures per second (hud.js) · S10 every text of cues, notes, tips, banners (job.js `on...`, driveCue, panel, prompt_) with key names of the device in use · S11 subtitles through `Say`; text size, strong contrast · S12 moods: hurt, near death, black and white film (red stays), focus, mask going on, wet eye, speed, scope (gfx.js) · S13 save files with a copy before the last one

**SOUND** — `Content/Python/nr_sound.py`, `Game/NRSound*`, `AudioSource/unreal`
- A1 every sound of `def('...')` in audio.js, made once by its own code and kept as files; loops seamless · A2 guns with near layer, tail by place, far version, passing bullets · A3 steps by `S.Under()`, own and others (`Step`, `StepOther`) · A4 (simpler) six nearest engines by `Rpm` and `Throttle`, skids, crashes, horns, sirens (9 s, then gone) · A5 rain by what is above (street, tin, glass, cloth), thunder after `Town->Bolt()`, city, train, hum of the lamps, drill, gas, bell, telephone (14 s) · A6 (simpler) space: street, alley, shop, back room, car; walls muffle (`World.Walls`) · A7 music by state: title calm tense warning assault pause urgent chase paid lost, short stings · A8 (as far as recorded) voices from `Web/data/voice`, who says what and when, captions with `Screen->Say` · A9 heart and dull hearing when hurt · A10 volumes master music effects voice ambience and mute, menu clicks (`Click`)

## 4. What to ask for

`M.S` picture state, `M.World.Latest()` last step, `M.Events` with `E.Is(nr::EJobCue::Shot)`, `E.Is(nr::EDriveCue::Horn)`, `E.Is(nrg::EOwn::Step)`; `M.View` eye, `Ads`, `bScoped`, `Ahead`, `bHands`, `bCabin`, `bSwitch`, `Into`; `M.Opt`, `M.Game.Screen`, `Near`, `WheelOpen()`, `WheelAt`, `DrillTime`, `Armour`, `Paper`; `M.Dt` (0 in pause), `M.WorldDt` (slower after a kill), `M.bStill`, `M.bPhoto`; `M.Game.bRelief` (draw less for now, section 5). Ids: 0 player, 1-99 watchmen, 100 Dot, 101 Sal, 102 Augie, 200+ police, 400+ people of the job, `Key()` = 10000 + id for walkers, cars of the job 10000 + id. `Who` of `StepOther` is a `Key()`; `Who` of a cue is the plain id.
`EOwn`: Begin Step StepOther Stage MyKill LetGo Ordered NoTool Wait Horn PadReady, and since phase 4 HomePlace SceneStarts SceneEnds DayPart StoreOpens Slept NotNow. The first cue of a step is the oldest. A shotgun is eight `Shot` cues of one `Who`: bang and flash only for `bFirst`.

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
| particles | 300, 600 or 900 clouds and lights by quality | instanced meshes moved by `Show`; no Niagara |
| voices of sound | 32 | |
| time of the rules | 1 ms a picture | measured in the cloud, keys and eye included: 0.12 ms a picture, worst 2.1 ms, with 44 people and 100 cars in the lists |

**When it is too slow by itself** (`Flow::Pace`): under 27 pictures a second for four seconds of play the game draws at most 14 people, 14 cars and one shadowed lamp of each kind, whatever the quality, and gives it back after 20 seconds above 50. The second time it stays. The log says so (`NR_GAME too slow`). The numbers are guesses until the PC has been measured.

Quality 0 and 1 have the simple light the owner approved (light, reflections, shadows, effects at level 0 or 1), but at 1 surfaces and distances stay sharp as they were on the PC. `r.LightMaxDrawDistanceScale` is set by the game (.6, .8, 1), because Unreal's plainer shadows would also let lamps vanish early. Quality 0 and 2 may halve and double effects, rain, shadowed lights and distances. Simple is allowed: far houses as blocks, far people without face and fingers, mist instead of a far city, a mirrored sky instead of real reflections, window rooms as pictures. Not allowed to be simple: the shop, hands, guns, masks, the safe, faces within 5 m.

## 6. How it starts

1. `Tools/setup.ps1` as always. With line 1 of section 7 applied it also builds the game. Alone, after the street: `UnrealEditor-Cmd.exe NickelRain.uproject -ExecutePythonScript=nr_game.py -unattended -nosplash -stdout`.
2. `UnrealEditor.exe NickelRain.uproject /Game/NickelRain/Maps/L_PortSorrow -game -windowed -resx=1280 -resy=720`. With `-nrstart=title|board|loud|look|roam|gray` it begins there. Test room: map `L_TestRoom`.
3. Anything on the owner's PC needs the owner's yes.

## 7. How each part is proven without Unreal, and how it is hung in

- Rules, keys, eye, screens: `Source/NickelRain/Tests/game_check.cpp` (command in its first lines), against this town and the one of phase 3. After a change of the rules or of `Web/bridge_job.cpp` run it again; `NRGameRun.h` has to follow the bridge. The small test: `trial_check.cpp`, `Tools/check_street.py`.
- Every part: its engine-free header with a guarded check (`Game/NR<Part>Check.cpp`, `#ifdef NR_<PART>_CHECK`); its C++ against pretended headers (finds slips, proves nothing about Unreal); its Python with `Tools/unreal_stand_in.py` run twice, the second time without copies; sizes and places against the data files; pictures of its models with `Art/bl`; sound files by length, peak, seam of loops and total size.
- Known: `NRHandsCheck` held against the browser's recorded hands passes with seed 9 and ends with 1 wrong of about 600,000 with seeds 7, 8 and 10. Seed 7: one elbow in one picture of 40,000 is 5.7 mm off, the limit is 4; seed 10: an elbow 14 mm; seed 8: a joint 5.7 mm and 0.009 rad, muzzle 3.9 mm. The limits were left as they are.
- In Unreal: `Automation RunTests NickelRain` has `NickelRain.Game.Flow` and `.Save`; each part adds one test `NickelRain.Game.<Part>` that every asset name in its C++ exists.
- The whole of it: `python3 Tools/check_game.py [another checkout]` makes everything twice as `setup.ps1` does (setup, street, game) and looks for every name the C++ loads. `Tools/check_street.py` proves the small street and that a broken game is told.
- **How the game is hung in.** `nr_street.py` calls `nr_game.py` in its last line, after its own report is written. If Unreal stops in the middle of the game, `setup.ps1` still finds the street's report, with `whole_game` as not through.
- **Proposals for `Tools/setup.ps1` (the owner approved it line by line: ask first).** Only after the PC has shown the new map:
  1. line 14: `$map = "/Game/NickelRain/Maps/L_TrialStreet"` becomes `$map = "/Game/NickelRain/Maps/L_PortSorrow"`, so that it opens the game;
  2. in `$words` one line more: `whole_game = "Parts of the whole game are missing"`;
  3. in the list of folders searched for placeholders of Git LFS, `$_.Extension -in '.fbx', '.png', '.wav'` becomes `... '.wav', '.jpg', '.bin'`, because the game also needs those.
  4. line 231, in the condition of the last `exit 1`, after `$passed -eq 0`: `-or @($wrong | Where-Object { $_.Name -eq 'whole_game' })`. Today a game that was not built ends with READY and the number 0, and only the yellow note tells.
  Together with 1: `EditorStartupMap` and `GameDefaultMap` in `Config/DefaultEngine.ini` to `L_PortSorrow`.
- **Doubtful until the PC has shown it**
  - Speed and memory: nothing of the whole game is measured. The street alone had 25 to 40 pictures a second; that a loud job at quality 1 holds 30 is not likely.
  - Numbers of single copies (glow of windows, tone of bricks, `each` in `nr_town_looks.py`) go through a `VertexInterpolator` on Nanite models. If all houses look the same: build those models without Nanite.
  - `M_TwnPaneRain`: node `TransformPosition` was checked against the names of 5.6, the picture was only calculated here. If the drops swim instead of sticking to the car, this node is the reason.
  - `IPlatformInputDeviceMapper` (module `ApplicationCore`) for the unplugged controller is written from Unreal's documented signature and never compiled against Unreal.
  - Python names were checked against 5.5 and 5.6, not 5.8. Hands with the seeds 7, 8 and 10, see above; of the recordings only one is left here.
  - Which events have an answer was counted with a fixed crowd beside the player: about 134 of 157 of the job, 46 of 60 of driving, 10 of 11 of our own give a picture, a sound or words (sounds are partly chance, with the town of phase 3 it was 139, 47 and 10). The rest were held against `Web/src`: the browser gives nothing there either, or the answer stands where this count does not look (`NearMiss` shakes the eye, `BellStops` ends a sound, `WaveEnd` and `HeatDown` are proven in `NRScreenCheck`). The count says that something happens, not that it is the right thing.
- **Phase 3 is in (2026-12-29).** The new town, the garage and its 17 places come from `Art/kit_data/district.json`; `HomeOnFoot` is found by itself. New in the code: `Game/NRGameHome.h` (`HomeNear`: the place he stands at, the same as `Web/src/hideout.js`), `Flow::HomeAt` and the event `EOwn::HomePlace` for phase 4, "Plan a job" only at `home_table`, "Get to Bell and Son" when he has no car, "All the way in, and stop" at the gate, the drill card only during the loud job, and no name of a crew member on top of another. `game_check` walks from Quay Road to every place of the garage with the game's own keys. `SM_Way_*` and `T_WaySigns_*` were exported again. It ran in Unreal on the PC on 2026-12-30 (`Docs/PC_RUN_3.md`, `PC_RUN_4.md`)
- **Added after the join, for the hideout:** no drop falls below the roof of the garage, the shop, the hotel or the café, nor in the car he sits in; every column of rain knows its four nearest roofs, so it rains right up to the open gate (`NRTownPlan.h` Rain, `M_TwnRain`). Before, whole columns near a roof were left out or fell through it. In the garage: rain on tin overhead, the city and thunder muffled, dry steps, no drops on the eye, no splashes. The marks "Moreau's Loans" and "Bell and Son" are gone while he is at home. The lamp over the place he stands at grows brighter (at most two of the garage's lamps cast shadows). Dot, Sal and Augie really stand at their places on a walk (`Job::CrewHome`); before, they stood in the alley behind the shop, in both versions. The bank, the Ferry House, the power station and the radio tower have models of their own
- **Added in the first repair of phase 3 (2026-12-30):** shut doors with a card "Closed" for every café and hotel nobody can enter (`SM_Shut_Cafe`, `SM_Shut_Hotel`, placed by `nr_plan.py`, checked by `Tools/check_doors.py`). The eye behind the car also knows what hangs from the fronts: `Trial/NRViewShapes.h`, made by `Art/view_shapes.py` from the house models; make it again when a front changes. Inside the garage the task box says "Stay inside" while the police stand at the gate. A place that is no number no longer stays in what the eye remembers (`NRGameView.h`). The rules send one number more (`Indoors`, 81 instead of 80)
- **Added in the second repair of phase 3 (2026-12-30):** `Tools/check_solid.py` walks the rules through the town and holds his eye and body against every triangle of the models Unreal gets (about 25 seconds; run it after every change of `Art/district.py` or of a model). It also compares the size of every model with the manifest. `Tools/check_game.py` fails when a file of the game takes a header of the rules past `Trial/NRTrialRules.h` (`rules_by_one_door`). Each file is compiled for itself (`bUseUnity = false` in `NickelRain.Build.cs`), but the rules of version 1 and 2 share short names, so one file must never take both. `Trial/NRViewShapes.h` now also knows signs, lamps, signals, posts and the front and lane of the garage; `Art/view_shapes.py` reads them from the models of Unreal, so run it again when one of them moves
- **Added in the third repair of phase 3 (2026-12-30):** two lit boards, `SM_Way_Boards` (`Art/bl unreal/make_town.py boards`); `Tools/check_ways.py` asks whether a named board can be read from every corner of the crossings and the mouth of the alley. The eye goes round what stands in the way when he gets out of or into a car (`Fly` in `NRGameView.h`), and the head stops 21 cm before what the rules know (`HeadTo`). `check_solid.py` now also leans and climbs, and takes a good minute. `Art/view_shapes.py` was run again because of the new boards; run it after each new model on a front
- **Added after test round 5 (2026-12-31):** `Tools/check_solid.py` fails when `Trial/NRViewShapes.h` is older than the models or the plan; then run `python3 Art/view_shapes.py`, which now reads the .fbx files that Unreal gets. The eye on its way into and out of a car asks for the cars as they are drawn (`CarGap` in `NRGameView.h`), his own too, and the view behind the car also stops before a van that has only just been left. At closing time who stands in the shop door is asked once more after 4 seconds and shown out; who is locked in without a mask has 25 seconds in which nobody minds him, and E at the front door lets him out (`JobTune::DoorWait`, `GuestTime`).
- **Added in the fourth repair of phase 3 (2026-12-30):** rules only, and one number more in the result of a job (`JobResult::Lost`). No model, sound or material changed, so building the C++ is enough. What to look at on the PC stands in `Docs/PC_NEXT.md` under "From the Creative engineer".
- **Added for phase 4, step 1 (2026-12-31), not run in Unreal yet:** the start words `-nrhour=12.5`, `-nrday`, `-nrscene=2` (`NRGame.cpp`, compiled here only against pretended headers), new numbers at the end of the state (`NRGameState.h`) and the hook `Flow::Camera`. To check on the PC: does it build, do the 14 tests pass, does `-nrstart=roam -nrscene=2` play a sequence and give the eye back without a jump, does an old save open with cash and jobs unchanged. What to look at: `Docs/PC_NEXT.md`, phase 4, step 1; the contract is `Docs/PHASE4_STEP1.md`.
- **Added for phase 4, step 1, the clock and the sequences (2026-12-31), not run in Unreal.** Ran here: `game_check` (also `./game_check city`, only this part), `trial_check`, `check_game.py`, and the C++ against pretended headers.
  - *The clock runs* in the free walk and in a visit; it stands in a job, a hunt, a sequence, the bed and every menu. `-nrhour=12.5` stops it there, with `-nrday` it goes on. A job planned by day begins at eight in the evening; after a job it is seven in the morning.
  - *The shop's door* (`Flow::Near`): `Shop` a job begins here, `Store` he goes in as a customer (`Flow::Visit`, `Visiting()`), `Shut` not now (`ShutTill`: the hour, or -1 while police look for him; the use key then sends `EOwn::NotNow`). The cafe, the hotel and the newsstand cannot be robbed by day. The bed: `Bed`, `BedTo` is the hour he wakes at. While he is a customer the street waits with his car (`Run::Visit`, `Back`).
  - *Sequences begin by themselves* (`Flow::Direct`). In a job the rules stand still meanwhile (`Run::Still`). `FitShot` turns or draws in a shot until the eye is free; a shot without a place is left out. He himself is person 990 in `M.Extras`. Setting `films`: 0 never, 1 the first time, 2 always.
  - *Marks of the map* as data: `Game/NRGameMarks.h`, `nrg::MarksOf(M.Game, List)`.
  - *Cars:* the van in the way of the crew is car 10600. Headlamps go on one after the other at dusk and are off by day (`CarPic::Lit`).
  - *Only the PC can show:* 1. a day and a night with `-nrstart=roam -nrhour=6 -nrday`: headlamps, people and rain change without a jump. 2. In at Moreau's at noon and out again: how long the picture stops while the shop is made, and whether the car still stands there. 3. The clerk and two customers through the window from the street, feet on the floor. 4. All six sequences in a real loud job: his own mask and body seen from outside, no wall, no flash of black at the wrong moment, skip by keyboard and controller. 5. The bed. 6. Into a hiding place and out: the eye goes down without a jump, the controller beats when an officer comes near. 7. An old save: money and jobs unchanged, ten in the evening of day 1. 8. Milliseconds at noon, at late dusk and at night.
- **Added when the five parts were joined (2026-12-31), not run in Unreal.** What changed in the rules: `Docs/PHASE4_STEP1.md`, section 6.
  - *Hiding places:* `Core/NRNooks.h` holds all thirteen. `nr_plan.py` (`nooks()`) reads the eight with a piece and stands `SM_Nook_...` there, so the town has to be made again (`nr_town.py`). `check_solid.py` walks round them. In a piece the eye cuts to a standing look through its gap; at the other five he goes down behind what the town has.
  - *Tools:* the stand-in for Unreal knows `MeshNaniteSettings` (`Tools/unreal_api.json`). `Trial/NRViewShapes.h` is written anew.
  - *Only the PC can show:* 1. Into each of the eight pieces and out: is the cut clear, can he see the street through the gap, does he come out at the open end and not in a wall? 2. Shoot at a policeman in the city: they answer at once, one falls after two hits. Fair or too hard? 3. Knock the watchman down quietly: while he strikes he must not press the button, and one sees that. 4. All four down: one of the crew gets up, once, with a gun in his hand and not through a wall. 5. The last car door in the sequence: camera height. 6. A police car he has taken stays his. 7. Bullets on the street, on foot, hit cars and people. 8. A gasser's bottle bursts when it is shot. 9. A long loud job by a person on normal: is the first minute great, and is there always something to do?
- **Added for phase 4, step 2: money, parts, shops, the page after a job (2027-01-01), not run in Unreal.** `Game/NRGameShop.h` fills `M.Game.Desk` for 14 pages (`EDesk`); the flow has `DeskPick`, `DeskTurn`, `DeskPoint`, `DeskShut`, `DeskOpen`; `Flow::NearSays()` has the words for every place and counter. `EScreen::After` is the page after a job, before the newspaper. Save version 3 in `Game/NRGameProfile.h`; the first write over an old save keeps it as `NickelRain.save.v2`. Checked here with `./game_check home` (money, pages, places, old saves), `./game_check home 20 1` (20 days through the keys), `./game_check home 4 9 play` (the job is played too) and the screen check. **Only the PC can show:**
  1. Start with the save from before this step: all money is there as clean money, guns and tricks too, `NickelRain.save.v2` lies beside it. Start again: nothing is asked twice.
  2. Each of the 17 places at home with keyboard, mouse and controller: one page, no key reaches the street behind it, Escape shuts the page and does not pause.
  3. Hardware shop by day, gun seller after nine in the evening, scrapyard by car: buy, drive home, fit it, see it in the hand in the lane.
  4. At the bench the piece comes off at 0.72 s and sits at 2.42 s with the hands; the use key cuts it short and it is still on.
  5. The page after a job: rows one by one with their sounds, one press shows all, another way to share changes the first rows and the safe at once. Can it be read in ten seconds?
  6. A new step of the garage: the small film shows the new step, no wall before the eye.
  7. Alt-Tab with a page open: pause, and the page is still there afterwards.
  8. His own sedan stands in the yard at (-58, 31.2) after coming home; bought parts show on it and never on a stolen car.
  9. Two guns: with an empty second hand no second gun is shown and the key does nothing. The parts of each gun are seen in the hands after changing.
  10. The steel vest walks a little slower, the boot and the big bag can be felt: does a person notice?
  11. A parked car that is pushed rolls a few metres and stops.
- To look at on the PC: `nr_setup.py` and `nr_town.py` again, then `-nrstart=roam`: in at the gate from Quay Road, round the garage, out at the back. Read the seven new boards: Cannery Street at Union, at Railway Avenue and at Quay Road, the end of the Cut, two in the loading yard, the mouth of the alley on Union Avenue
- **Only the PC can show this of phase 3.** Start each with `Tools\play.ps1 -Start roam` unless something else is named:
  1. The log says `NR_GAME town: ... 6 at home` when the map opens. 0 means the lamps of the garage were not found.
  2. Rain at the gate: stand inside, look out, then walk out slowly. Rain begins at the edge of the roof, no drop inside, no dry strip in front. The same from the driver's seat with the car at the lift, and once at picture quality low and high. If it rains inside, `M_TwnRain` does not get its numbers (custom primitive data 0 to 21).
  3. Lamps: stop at the planning table and at the workbench. A lamp that hangs over the place comes up in about half a second and goes back. No shadow may jump. Is the garage bright enough to read its signs?
  4. Dot, Sal and Augie at their places, feet on the floor, not inside furniture. Push one: he gives way and steps back.
  5. Sound: drive in from the street. The rain turns to tin overhead, the city goes quiet, steps are dry. Does the change come at the gate, not metres before or after?
  6. Landmarks from the street: bank clock, Ferry House, power station, radio tower, the bell of Bell and Son. No flicker of surfaces, no lamp that pops in, letters readable. Then from the crossing of Canal Street and Quay Road read both street signs.
  7. The ground under Railway Avenue and beyond the last houses: no black holes. The browser bench has some, the Unreal map lies on its own ground.
  8. Speed with `-Measure`: in the garage, on Railway Avenue under the track, on the square. Nothing of it is measured.
  9. Drive close along the hotels and cafés and swing the view with the mouse: the eye may not go into an awning, a canopy or a bay window. Then walk to three closed cafés or hotels: a shut door, no open doorway.
  10. Come home with the police close behind and stay inside: after about 8 seconds they lose sight of him, and the night ends.
  11. Walk up to the double doors of the Velvet Hour beside the shop, to three closed cafés, along the front of the power station (east end of Canal Street) and to the barricades at both ends of Railway Avenue. He reaches what he sees, stops at it, and never looks through it. No rain falls in the doorway of the Velvet Hour beside the shop.
  12. In the report of the import (`model_bounds`) neither `SM_Shut_Cafe` nor `SM_Shut_Hotel` may be named as so many cm off. (Repaired on 2026-12-30.)
  13. Stand at the four corners of Cannery Street and Quay Road and at the mouth of the alley on Union Avenue: a lit board with a hand and the name Moreau's reads from each. No lamp in front of it, no flicker.
  14. Park close beside a street lamp, a railway post and a steam vent, get out and in again with E held: the eye goes round them, not through them, and does not jump. Lean and turn at the gate of the garage and at the café window: no iron or frame is cut open.
  15. The whole way: loud job, home by car, all the way in at the gate, out of the car, to the back of the garage. Then the same on foot.

## 8. Lists

**For the rules (proposals, nothing waits for them)**
1. `NRJob.h` and `NRDrive.h` both define `nr::YawOf` with the same meaning: keep one, in `NRWorld.h`. Until then `Trial/NRTrialRules.h` renames the second.
2. Done 2026-12-30: `NRRoom.h` and `NRWorld.h` include `<functional>` themselves.
3. `Profile::Finds` ("Found so far" on the board) is read by the browser but nothing ever fills it. A cue for the four things of `FINDS` in words.js would. `Flow::Found(n)` is ready.
4. Steps of others are guessed from distance walked (1.5 m, as in the browser). A cue per step would fit the feet better.
5. `HitBody HitHead HitPlate HitMate`: the place of the one who shot in `ToX ToY`, for the right flinch and fall. Now it is taken to come from the front when somebody else than the player shot.
6. A flag for the clerk, for example `FlagClerk = 128`. Now he is known by his number, 400.
7. A `const` version of `City::Counters()`. Now `Setup.Counters` is read.

**For the browser version (seen on the way, not changed)**
- `Band.fill` in audio.js: fills of a whole bar are not sorted, so bass and kick come late; `.sort((a,b)=>a[0]-b[0])` is missing. The Unreal band copies it as it is.
- The sounds `knock` and `neon` and the lines `spotted` and `hum` are called but do not exist. Unreal has the two sounds.
- No line is written for StayBack, CallingCar, PhoneRings, TheyBreak, LastPush, PutItThere, FromFront, FromAlley, NotTheCivilians.

**Moved, but simpler than in the browser or than planned**
- T4: drops fall in columns that repeat every three metres; drips are splashes below the edges of roofs, not falling drops.
- T7: a pane that is hit goes as a whole, with splinters; no cracks. T8: no bags in the trunk (its lid is shut, the browser shows none either); the truck has no steering wheel.
- P4: no rope is seen on tied wrists. P5: see proposal 5. Feet of people farther away than 14 m slip a little, because they are bent less often.
- H7: the time clock stands nowhere; its model `SM_T_timeclock` exists, but the browser does not place it either.
- F2: inside the shop the kind of surface comes from 252 boxes. About one shot in five finds none and leaves no mark.
- A4: the full engine only for the own car and the nearest one or two. A6: Unreal's own reverb instead of the recorded echoes, so rooms sound different. No limiter at the end, but room is left for peaks.
- A8: 48 of 306 lines are recorded, the others are read as captions. More voices cost credits: the owner decides.
- Rules run at fixed 60 steps a second instead of the time of the picture. The point of an order at a wall is set back along the view, not along the wall.

- L5: the guard of the eye asks the boxes of the rules (walls, furniture, doors where they stand, cars) and the boxes of the shop's models, behind the car also what hangs from the fronts (`NRViewShapes.h`), not every drawn thing as in the browser: outside, thin or round things can come closer. From the view behind the car to the feet the eye goes straight where the way is clear, otherwise in the smallest bend round what is there (up to 1.4 m aside or up); through the door of a car it takes the browser's curve.
- L3: which family of controller it is (Xbox, PlayStation, Nintendo) is not recognised, because Windows hands every controller on as an Xbox one; the setting `padFamily` chooses the words. The controller itself is not affected.
- A second controller that is unplugged also pauses the game, if he plays with a controller.
- T8: rain on the panes also when he drives from the seat. The browser has it only in the waiting car.

**Not ready: a packaged game (for the launcher, later).** The game runs from the editor's program, as in section 0. A packaged one also needs, as plain files, `Content/Slate/Fonts` and `AudioSource/unreal/band` (both are in `Config/DefaultGame.ini` now, unverified) and `Web/data/district.json` (only for rain on tin, glass and cloth; not staged yet, because its folder is large).

**Not moved, with reason**
- Touch controls and phone layout: this is the PC version.
- Loading bar with a retry, picture memory of the browser, "click to look around", lost graphics context: Unreal does this itself.
- Changing the number of dots by itself when it is slow (main.js adapt): Unreal's own screen percentage takes its place; the screen part offers it as a setting.
- The setting "raw mouse": Unreal always gives the raw mouse here.
- Links with `?job ?roam ?room ?seed`: replaced by `-nrstart=`.
- The save of the browser is not carried over; both keep their own.
- What the places of the garage do (workbench, safe, bed and the rest): phase 4. Now only the planning table does something.
