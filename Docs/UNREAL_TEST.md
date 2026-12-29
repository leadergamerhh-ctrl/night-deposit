# The small Unreal test

The owner said yes on 2026-12-29: "prepare the Unreal test while phase 3 is built". Work on it starts when phase 2 has passed, beside phase 3, on its own files. It does not replace the ten phases and it does not hold them up.

**Question it answers:** does this project compile, import and run on the owner's PC, with the same walking and the same car as in the browser? A small answer now is better than a surprise after phase 10.

## What it holds

1. **The pawnshop street**, by day-one means: the kit pieces placed from `Art/kit_data/district.json`, the wet road, the lamps and neon as lights, rain if it is cheap. Only the block of the shop and the streets around it. Beyond that, plain blocks.
2. **Walking** in first person: walk, sprint, crouch, jump, slide, climb, look. The rules in `Source/NickelRain/Core/` move the body, as in the browser. Unreal shows it and never decides it.
3. **One car** to enter, drive and leave, from `NRDrive.h`, with the chase view and the view from the seat.
4. **Keys on screen**, a controller, pause, mouse speed, and a line with pictures per second that can be switched off.

Not in it: crew, police, guns, the job, menus beyond pause, music.

## Rules for the work

- Do not change `Source/NickelRain/Core/`, `Web/` or `Tests/` for it: phase 3 works there. If a rule is missing for Unreal, write it down here and use what exists.
- New Unreal code goes to `Source/NickelRain/Trial/`. The older code in `Heist/` and `Player/` belongs to version 1; reuse what fits. What of it could not compile lies in `Heist/unfinished/`, see "Joined" below.
- Rules use metres, x east, y north, z up, angles in radians, and turn to the left. Unreal uses centimetres, a left-handed world and degrees. One file does the conversion, both ways, and a test in plain C++ proves it.
- The rules step at a fixed rate. Pictures between two steps are blended.
- No `.uasset` or `.umap` as text. `Content/Python/nr_setup.py` makes them, with a second script for this street if that is clearer.
- `Art/export/` is not in git, so the PC would have no models. The pieces this test needs go to `Art/unreal/` through Git LFS: only those, and the total size is written here.
- `Tools/setup.ps1` stays the one command. It says what is missing in plain words, and ends with the street open and ready to play.

## What can be proven where

| Check | In the cloud | On the owner's PC |
|---|---|---|
| Conversion of places and angles | Plain C++ test | |
| The bridge code gives the same path and the same car run as the browser, for the same keys | Plain C++ test of the part without Unreal in it | Automation test in Unreal |
| Every model named by the street exists, with its size and its materials | Script | Import report |
| Unreal code compiles | **Cannot be checked** | `Tools/setup.ps1` |
| Street, walking and car work, look right and run smoothly | **Cannot be checked** | The owner plays it for five minutes |

Nothing here counts as working until it ran on the PC. Until then every Unreal line stays **unverified**.

## Run 1 on the PC: what it proved

2026-12-29, Unreal 5.8.2, simple lighting. The whole report is `Docs/PC_RUN.md`.

**The question at the top is answered with yes:** it compiles, imports and runs, and walking and driving feel right to the owner.

| Doubt | Settled |
|---|---|
| Does the code compile in 5.8 | Yes, after one repair (`ToRawPtr` in `NRThief.cpp`) |
| Classic FBX importer in 5.8 | Works. 58 of 58 models with the right size, place and materials |
| Slot names, lenses of the traffic lights, map, game mode, collision-free street | All 15 checks of `nr_street.py` passed, 526 of 526 things stand |
| `setup.ps1` on Windows PowerShell 5.1 | Runs to its end |
| Same keys, same path (`.SameKeys`) | Passed: 0.8 cm apart on foot, 0.6 cm in the car |
| Speed and direction of turning with the mouse | The owner: feels right |
| 11.8 GB of memory | Enough with `-Jobs 2` |
| Simple lighting is smooth enough | 25 to 40 pictures per second for the owner, 49 standing still |

**Found:** the street was too dark (made brighter on the PC the same day, and the owner keeps the new light); people cannot be imported at the right size; the setup's own files show up in git. The last two are worked on in round 2.

**Still open:** `-Full`, `-Low` and `-Play` were never tried; the controller; the town beyond the start; playing longer than a minute or so; why playing was slower than standing still; the pause when the window loses the keys.

## Round 2: what was changed

Everything in this section was checked in the cloud only, as far as that goes. **How it looks and whether Unreal takes the new calls is unverified until run 2.**

### Light

**Simple lighting, third plan.** On the PC the first light was too dark and the second, seen again later, a little too bright: the owner wants night. The numbers at the top of `nr_street.py` are now `EXPOSURE` 1.45, `SKY` 3.4, `MIST` .026 .032 .053 (60 % as bright as the second light, the owner's number), reckoned from the two pictures of the PC and **not yet seen in Unreal**. The game changes nothing of them, `Tools/check_street.py` fails if they are changed by accident.

**Brightness** is new in the pause menu, first line after "Go on": -2 to 2 in steps of 0.25. **0 is exactly the light of the map**, 1 is twice as bright. A change is seen at once and kept between plays, and while this line is chosen the menu no longer darkens the street.

**Full lighting gets its own numbers**, because the simple ones make up for things that full lighting has by itself. **Nobody has seen this yet; it is reckoned, not measured.**

| Number | Simple | Full, a guess | Why |
|---|---|---|---|
| Exposure, in stops | 1.45 | 0.95 | our surfaces throw back only about 4 % of the light, so Lumen adds little but the light of windows and neon |
| Sky | 3.4 | 1.4 | a little under the first plan |
| Mist, times that of `nr_street.py` | 1 | 0.6 | a little under the first plan; then the real mist shines round the lamps |

They stand in `FullLight` in `Source/NickelRain/Trial/NRTrialLight.h`. The game asks Unreal in every picture: full is quality 2 or more **and** `r.Lumen.DiffuseIndirect.Allow` not 0. Lumen alone would not tell, because Epic's guide says that newer versions keep a cheap form of it at quality 1, where the owner chose the light. In doubt it counts as simple. In the editor, before Play is pressed, the street always has the numbers for simple lighting.

**To try other light while playing**, open the console of Unreal and type for example `nr.Light.Exposure 1.4`, `nr.Light.Sky 3`, `nr.Light.Mist 0.5`; `-99` goes back to the plan. It works with both kinds of lighting. What looks right goes into `nr_street.py` for simple and into `FullLight` for full.

| If | Turn |
|---|---|
| all of it is too dark or too bright | the owner's Brightness; if it stays away from 0, add it to the exposure |
| lamps and neon burn out | exposure down by 0.5, sky up by half |
| wet road looks milky | sky down |
| the distance is gray | mist down |

**One thing to know about the sky light.** Reports in the Unreal forum say that the lower levels of effects, which `setup.ps1` chooses for simple lighting, switch `r.SkyLight.RealTimeReflectionCapture` off, and that a sky light like ours then gives nothing. If that is so in 5.8.2, `SKY` does nothing with simple lighting, and it would become much brighter if somebody switched it on. So it is left alone. The log says it: `live picture of the sky 0` or `1`.

### People

`setup.ps1` recommended `rig_all` because its scale was right, although it was 2 cm high. Now scale, height and animation have to be right in the same file.

- **A third test file, `Art/proof/SK_Proof_cm.fbx`** (`cd Art && ./bl pipeline_proof.py cm`): metres are turned into centimetres in the bones, the mesh and the scene itself, so nothing is left to scale. `Art/build_assets.py` has always exported the real figures this way; only the proof never tested it.
- Read back here: unit 1, scale 1 on the armature, on every bone and in every key, height 200, bones 20 and 80 long, 1 second of animation. The same reading explains what Unreal measured in the two old files (100 and 200; 1 and 2), so there is good reason to hope for 1 and 200. **Unverified** until run 2.
- `people()` in `nr_assets.py` had the fault that `Docs/PC_RUN.md` describes for the proof: when a figure is changed and imported over itself, Unreal leaves its animations out, and the old ones stayed. Now the old ones go and the new ones come in by themselves. Tried here with a stand-in that behaves like the PC (8 of 8 movements new, before the repair none); **unverified** in Unreal.
- `nr_setup.py` tests all three, says what it measured in each, and gives only the best one the name that `setup.ps1` recommends. If none fits, `rig_for_people` fails and the setup ends with BUT, as before.

### Files

- `Content/NickelRain/` is made by the setup and is now in `.gitignore`. Nothing in git lies there.
- **Never commit the section `AndroidFileServerRuntimeSettings`.** Unreal writes it with a security token into `Config/DefaultEngine.ini` by itself. `git restore Config/DefaultEngine.ini` takes it away, and `Tools/check_street.py` fails when it is there.

## Who makes what: names the code and the street script share

Written first by CODE (`Source/NickelRain/Trial/`). STREET (`Content/Python/`, `Art/unreal/`) builds to it; whoever needs a change edits this section in the same step and says so at its end.

| Thing | Agreed |
|---|---|
| Map | `/Game/NickelRain/Maps/L_TrialStreet`. Its World Settings name the game mode `/Script/NickelRain.NRTrialGameMode` (pawn, controller, HUD and clock come with it). The gray room keeps `NRGameMode`, which has only the walking man of version 1 and no HUD |
| Place | Unreal cm = (x * 100, -y * 100, z * 100) of the rules. A turn of `a` degrees in `district.json` (art and buildings, counterclockwise) is Yaw = -a in Unreal. A direction angle of the rules (0 looks along +y) is Yaw = -(angle + 90) |
| Meshes | `/Game/NickelRain/Models/<name of the FBX>`, one Unreal unit = 1 cm, model axes as in Blender with y turned round: what points along art +x points along Unreal +X |
| Cars | **The script places no cars, neither parked nor moving.** The code shows all of them from the rules, because every one can drive away. It needs five cars and three wheels: `SM_Sedan_Body`, `SM_Taxi_Body`, `SM_PoliceCar_Body`, `SM_DeliveryTruck_Body`, `SM_Sedan_Maroon` (this one with its wheels, there is no body alone), and `SM_Wheel_Sedan`, `SM_Wheel_Truck`, `SM_Wheel_TruckDual`. A body that is missing falls back to the whole car (`SM_Sedan`, ...), then to a plain box, and the HUD says which name was missing |
| Tag of everything the script places | `NRStreet`, so that a second run can take it away again |
| Start | One `PlayerStart` with the tag `NRStart`. The code reads its place and yaw and puts the body of the rules there. Without one: in front of the pawnshop, x 2.2, y -3.0, looking at the door |
| Shop doors and shutter | Not built: the shop is shut (`OpenFor` 0) and stands there as the whole house `SM_Bld_Pawnshop`, so no `NRLeaf` actors exist. The doors of The Caper (cafe) and Hotel Lantern stand open, as the rules have them |
| Traffic lights | **Changed by STREET.** Each `SM_TrafficSignal` is a movable StaticMeshActor tagged `NRSignal`, `J<junction>` (as `j` in `district.json`). Its lenses glow by custom primitive data on the mesh component, 1 on, 0 off, already turned to world directions: 0 = red for traffic north-south, 1 = green north-south, 2 = red east-west, 3 = green east-west. Amber is red and green together, as in the browser. No light components: the glow of the lens is enough. The code writes `World::Signal(J, bNorthSouth, Clock)` with `SetCustomPrimitiveDataFloat` when it changes |
| Collision | Not needed on anything: the rules carry the body and the cars. `NoCollision` on all placed meshes saves time |
| Light, fog, exposure, rain, wet road | The script. Exposure is fixed by one unbound `PostProcessVolume` with the tag `NREye`. **Changed in round 2:** the camera of the code adds the player's Brightness to it, and with full lighting the code corrects exposure, sky light (tag `NRSky`) and mist (tag `NRMist`); see "Round 2". Rain that follows the view: an actor tagged `NRRain`, which the code keeps above the camera |
| Player's part of the light | The code: headlamps and tail lamps of cars near the view, and the Brightness of the pause menu |
| Input | The code makes its input actions itself. No input assets |
| Start map | `Config/DefaultEngine.ini` names `L_TrialStreet` for game and editor (CODE writes it) |
| Rain | One movable actor with the tags `NRStreet` and `NRRain`, mesh `SM_Rain`: open tubes round the origin, 12 m high, middle at the eye. The code moves it to the camera and never turns it. Under a roof (`World::Wet` false) the code may hide it |
| Height of the road | The asphalt lies about 13 cm below the pavement (0), so cars and wheels stand at z -0.13, as in the browser |
| What is detailed | x -40 to 72, y -36 to 72 of the rules, Nickel Street to both ends, and the ground of the whole town. Beyond that every collision box of the rules stands as a plain block, so what is solid is also drawn. The same goes for a thing of the town that has no model in `Art/unreal/` yet |

People on the pavement are switched off in this test: no models for them come along, and a person who cannot be seen would still be solid. Traffic runs (12 cars), police stay away.

## The street: what was made and what was proven

**Made.** `Content/Python/nr_plan.py` (what stands where, no Unreal in it), `Content/Python/nr_street.py` (imports and builds the map), `Art/unreal/` (58 models and their list, made by `Art/unreal/make_pieces.py` with `cd Art && ./bl unreal/make_pieces.py [names]`), `Config/DefaultEngine.ini` (shader model 6, no baked light, the classic FBX importer), `Tools/setup.ps1`.

**Size.** `Art/unreal/` is **18.0 MB** in Git LFS. The street also reads 36 pictures (38.2 MB) from `Art/textures/`, which were in Git LFS before.

**Cost by design, not measured.** 526 models, 501 plain blocks, 143 lights of which 6 cast shadows, at most 91 lights within 55 m of any place, each switched off beyond that distance. Everything opaque uses Nanite; cars have glass, so they get two simpler versions for the distance.

**Proven in the cloud** by `python3 Tools/check_street.py` (a few seconds, no Unreal, no Blender):

- each of the 58 models exists, is a real file, and has the size, triangles, slots and axes its list gives;
- the plan has the same 802 boxes as `NRDistrictMap.h`; every one except the four that close the edge of the map is drawn, by a model or a plain block, none of the plain ones near the shop;
- all 34 houses that can be reached are solid, all lamps stand on their posts, all roads are paved, the start is free;
- `nr_setup.py` and `nr_street.py` run to the end, twice, with a stand-in for Unreal (`Tools/unreal_stand_in.py`). It knows the names, arguments and types of the Python interface of Unreal 5.5.4 (`Tools/unreal_api.json`) and refuses others. The same run passed once against the interface of 5.6;
- `Tools/setup.ps1` was run in PowerShell on Linux with a pretended Windows and Unreal. The version now in the repository: 11 situations, 9 of them with something wrong, each ended with the right words. An earlier version: 32 situations;
- when a part of the street breaks off, `setup.ps1` hears of it under a name it knows. Each of the six parts was made to fail, alone and all together. Houses, things or the start missing: it stops. Blocks, lights, sky or rain missing: it says so and goes on. A lens of a traffic light that is not found costs only that lens (`street_signals`). Before this repair a street without most of its houses was called READY.

**A stand-in proves names and order, not Unreal.** The import and `setup.ps1` on Windows were proven by run 1; see there.

**Look here first if something is wrong on the PC:**

| What is seen | Doubtful call | Where |
|---|---|---|
| Whole street too dark or too bright | See "Round 2", with the numbers to turn for each kind of lighting | `NRTrialLight.h`, top of `nr_street.py` |
| Models mirrored, lying down or 100 times too big; `model_bounds` fails | Unreal 5.5 and later may import FBX with Interchange. The switch to the classic importer is `Interchange.FeatureFlags.Import.FBX` | `DefaultEngine.ini`, `classic()` in `nr_assets.py` |
| Gray or checkered surfaces | Slot names after import (`imported_material_slot_name`), names of material inputs, material use with Nanite | `nr_assets.py` |
| Houses missing or coarse | Nanite needs DX12 with shader model 6. `r.Nanite 0` in the console shows whether that is it | `DefaultEngine.ini` |
| Traffic lights all on or never change | Custom primitive data on a Nanite mesh; or slot names, then setup says `street_signals` | `lens()` in `nr_street.py` |
| Light looks flat, lamps have no halo in the mist | Expected with simple lighting, which a graphics card with less than 6 GB gets: Lumen is off or in its cheap form, and shadow quality 1 most likely switches the volumetric fog off (a published list of Unreal 5.4's settings says so, not checked in 5.8). Do not change `EXPOSURE` in `nr_street.py` because of such a picture. For one honest look: `-Full`, however slow | `$look` in `setup.ps1`, `air()` in `nr_street.py` |
| Sky light black | Real-time capture of a sky sphere instead of a sky atmosphere; or the capture is switched off, see "Round 2" | `air()` in `nr_street.py` |
| Cars blocky from near | Screen sizes of the simpler versions | `distances()` in `nr_street.py` |

## The code: what was made and what was proven

**Made**, all in `Source/NickelRain/Trial/`. The first five files have no Unreal in them.

| File | What it does |
|---|---|
| `NRTrialRules.h` | Takes in the rules, with exact float arithmetic for the Windows compiler |
| `NRTrialMath.h` | The one conversion between rules and Unreal, both ways |
| `NRTrialRun.h` | Steps Job, World and Drive 60 times a second as `Web/bridge_job.cpp` does for a walk without a job, and blends the picture between two steps |
| `NRTrialControls.h` | The one table of keys, which also feeds the help on the screen; dead zones, holding and tapping; pictures per second |
| `NRTrialView.h` | The eye on foot, behind the car and in the seat; sizes of the cars |
| `NRTrialStreet` | Shows the cars, their lamps, the traffic lights and the rain |
| `NRTrialGame` | Game mode, camera, controller, pause and settings, screen |

**Keys.** The screen shows them (K). W A S D or arrows, Shift run, C crouch or slide, hold E to get in, E to get out, Space handbrake, B look behind, Q seat or outside, H horn, P or Esc pause, O pictures per second. In the editor Esc ends the play, so use P there. The controller has a button for everything except O.

**The first car stands close behind another.** Reverse a little, then steer left and drive off.

**Proven in the cloud** by `Source/NickelRain/Tests/trial_check.cpp`; the command stands at its top, about half a minute:

- places and angles are the same in both worlds, there and back, against the documented rotation of Unreal;
- the same keys give the same walk and the same car run as the real `Web/bridge_job.cpp`, compiled as plain C++: equal to the last bit in 97,200 steps on foot and in cars, with and without traffic, a third of them with people and police. Both with the committed rules and with those phase 3 is working on;
- pictures between the steps never move a car further than the rules did; the view from behind never stood inside a wall in 14,240 pictures;
- no key does two things at once, a short tap counts once, a key that is still held does not put him back into the car.

Once, by hand and with the town as it was before the bank came, the browser's own build (`Web/build/job.js`) was given 44 seconds of keys: at most 1 cm apart from the plain C++, with people and traffic.

The Unreal files themselves were only read by a C++ compiler with **pretended** Unreal headers, and played for some seconds that way: in, drive, both views, pause, out. That finds slips of the pen, and less than "without a warning" sounds like: in the pretended engine everything is public and every header brings everything, so it **cannot** see a forgotten `#include` or a call the engine does not allow from outside. Both were only looked for by eye. It does not show that the real engine takes the calls. Run 1 did, with one repair; the calls that came with round 2 are **unverified** again.

**Tests inside Unreal**, run by `setup.ps1`, passed in run 1: `NickelRain.Trial.Places`, `.SameKeys` (the path in `Tests/trial_path.txt`; within 2 cm for 28 seconds, then within half a metre, because a skid makes last digits grow), `.Car`, `.Names`. The path belongs to the rules as committed on 2026-12-29 (`a847e95d`). After a change of the rules `.SameKeys` only warns that it compared nothing: run `trial_check --write` and commit the new `trial_path.txt` together with the rules. Phase 3 has such a change under way. If something new stands in the way of the written walk, `trial_check` says so and the keys in `NRTrialScript.h` need a small change.

**Missing in the rules**, so missing here: a jump on foot. Point 2 above asks for one, but `Core/` has none and the browser has none either. Running into something low climbs it. Leaning round corners belongs to aiming and is not in this test. There is no sound.

**Look here first if something is wrong on the PC:**

| What is seen | Doubtful call | Where |
|---|---|---|
| Turning with the mouse is far too fast, too slow or upside down | `UPlayerInput::GetRawKeyValue` is taken to give plain counts of the mouse, up counting up | `Collect()` in `NRTrialGame.cpp` |
| The picture is too narrow or too wide | `AspectRatioAxisConstraint` of the camera | `ANRTrialPawn` |
| It pauses by itself or never when the window loses the keys | `FApp::HasFocus` | `PlayerTick()` |
| A PlayStation controller does nothing | Unreal reads Xbox controllers by itself, others need a plugin or Steam | |
| `.SameKeys` fails although the rules are the same | Perhaps nothing is wrong: the maths library of Windows may round last digits differently, and a skid makes that grow. Read the distances in `Saved\TestReport\index.json` first. A few centimetres more: widen `Close()`. Metres: `#pragma float_control` | `NRTrialScript.h`, `NRTrialRules.h` |
| An older file does not compile | `bUseUnity = false`: each file must now name everything it uses | `NickelRain.Build.cs` |
| Headlamps too strong or too weak | 160 candela, chosen beside the 24 of the street lamps | `ANRTrialStreet::ANRTrialStreet` |
| Cars are plain boxes | A model was not imported; the screen names it | |

## Joined: what changed when code and street were put together

- **The module could not have compiled.** `Heist/NRHeistDirector.h` had been rewritten, while its `.cpp` and `NRHud.cpp` still belonged to the older header; about 35 functions had no body. The four pairs `NRHeistDirector`, `NRHud`, `NRGuardActor` and `NRStory` now lie in `Source/NickelRain/Heist/unfinished/` with `.txt` behind their names. Nothing in them was changed or deleted, and a `README.txt` there says how to bring them back.
- So `ANRThief` keeps walking, running, jumping and sneaking, and lost its calls to the job. The gray room has no HUD. The test needs neither.
- Things of the town without a model no longer stop the street. In the town of phase 3 these are the bank, the ferry, the power station, the radio house and the rug rack. When that town is settled: `cd Art && ./bl unreal/make_pieces.py SM_Bld_Bank SM_Bld_Ferry SM_Bld_Power SM_Bld_Radio SM_RugRack`, then `python3 Tools/check_street.py`.
- `nr_setup.py` switches to the classic FBX importer itself, as `nr_street.py` did.

**Checked again after joining**, with the committed town and with the unfinished one of phase 3: `trial_check` and `check_street.py` pass with both. All files of `Trial/` and `Player/` and `NRTrialTests.cpp` were read by a compiler with pretended headers, without a warning. `NRTests.cpp` was only read by eye. The numbers in this document are those of the committed town.

**Unreal 5.8.** The PC has 5.8.2 (`Docs/PC_CHECK.md`), while everything was checked against 5.5.4. What that left open before run 1, which settled the first three rows:

| Doubt | What is known |
|---|---|
| Calls renamed or removed since 5.5 | Python: all 59 names the scripts use, and every member of them, still exist in the public list of 5.6; there is no public list of 5.8. C++: no list could be had, only the compiler on the PC decides |
| Stricter compiler settings | The two `.Target.cs` files ask for `Latest`, which in 5.8 may turn more warnings into errors. They stay so, because an older setting can clash with an installed engine. If only warnings stop the compile, lower their level in `NickelRain.Build.cs` |
| Classic FBX importer | A user of 5.8.2 in the Unreal forum and another public project report that the switch still works. If not, `models` or `model_bounds` fails and setup stops with that reason |
| `NickelRain.uproject` names 5.5 | `setup.ps1` names the engine itself, so it should not matter there. A double-click on the project may ask for a version. If Unreal offers to convert, choose the copy or cancel, and use `setup.ps1` |
| Built-in graphics, little memory | `setup.ps1` then takes simple lighting and fewer files at once. The speed is not measured |

**The first compile on the PC was the real test** (see "Run 1"). One round of repairs after it is likely enough to plan for; it needs only `Saved\build.log`.

## Repaired after the review

- The names of broken parts (see "The street", proven in the cloud), with cases for it in `Tools/check_street.py`. The old script fails these cases.
- `NRThief.cpp` names `Engine/World.h`, and `NRTrialRules.h` brings `<functional>` before the rules, because `NRRoom.h` and `NRWorld.h` use `std::greater` without naming it. Whether Visual Studio would have refused is not known. `Core/` was not touched; its owner may add the line there.
- Run again with the committed town and with the unfinished one of phase 3: `trial_check` and `check_street.py` pass. With the rules of phase 3 `trial_check` says that `trial_path.txt` has to be written anew when they are committed, as expected.

## What the owner does: run 2

About a quarter of an hour, less than the first time: what was imported stays. How long exactly is not known.

1. Close Unreal, the browser and other large programs.
2. Open PowerShell in the project folder and run, one after the other: `git restore Config/DefaultEngine.ini` (takes Unreal's token away, which would block the next step), `git pull --ff-only`, `git lfs pull`.
3. `powershell -ExecutionPolicy Bypass -File Tools\setup.ps1 -Jobs 2`. It compiles, tests the people, builds the street anew, runs the tests and opens the street. The last word should be READY. Before it there may be THE STREET IS BUILT, BUT with one note, that Unreal 5.8 is newer than the versions the scripts were checked against: that is harmless. If there is another note, or no READY, or STOPPED, send what is named below.
4. Wait until Unreal has finished its shaders (shown at the lower right), click into the picture and press Play (Alt+P).
5. The street should look **exactly as you approved it**. Then P, arrow down to **Brightness**, a few steps to the right and to the left: does it change at once? Leave it where you like it best and remember the number.
6. Play a few minutes, further away from the start than last time. Esc ends the play; the number is kept. Play once more and see whether it is still there.
7. **One look with full lighting:** close Unreal, then `powershell -ExecutionPolicy Bypass -File Tools\setup.ps1 -Jobs 2 -Full`. It will be slow and may stutter badly; that is no fault. Look at the street for a minute from the start: too dark, right or too bright? The Brightness counts here too, so set it to 0 first. Then close Unreal. If the picture stands still for minutes, end `UnrealEditor` in the Task Manager.
8. If simple lighting runs badly: the same command with `-Low`, or with `-Play` to start it as a game without the editor. Neither was tried so far.

Needed: Unreal Engine 5.5 or newer, Visual Studio or its Build Tools 2022 with C++, Git with Git LFS. All of it is on the PC. `-Check` at the end of the command only looks and changes nothing. If no new line has come for two hours **and** the Task Manager shows the whole processor almost idle, it probably hangs: end `UnrealEditor-Cmd` there. (Two hours is a careful guess, not measured.)

## What to send back

- `Saved\setup_report.txt`; if it stopped while compiling also `Saved\build.log`, if a test failed `Saved\TestReport\index.json`, if it stopped later also `Saved\street.json`. They contain folder names of the PC.
- From `Saved\Logs\NickelRain.log` the lines with `NR_TRIAL light` and `NR_TRIAL brightness`: they say which lighting Unreal really used, and whether the sky gave light. From `Saved\pipeline_proof.json` the lines with `rig_`.
- Whether simple lighting looks as approved at Brightness 0, and the Brightness you like best with simple and with full lighting.
- One picture of each, at Brightness 0, from the place of `Docs/pc_run_street.jpg` if possible (x -9.0, y 4.2), and the size of the window.
- Pictures per second (O), with simple and with full lighting.
