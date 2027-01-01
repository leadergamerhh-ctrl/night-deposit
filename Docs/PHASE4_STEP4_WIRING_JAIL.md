# JAIL and OUTSIDE: what others must wire
New files: `Core/NRJail.h`, `Core/NRPartner.h`, `Tests/jail_tests.cpp`, `Tests/partner_tests.cpp`. Nothing existing was changed. Names of places below are from step 2's copy (`p4s2/repo`); look them up again after the join.

## Tests/run.sh (lead), after the line `dress_tests`
```
jail_tests    |$Safe|
partner_tests |$Safe|
```

## HOME
1. **The book.** `nr::JailBook Jail; nr::Crew4 Crew;` beside `Career` in `nrg::Profile` (`Game/NRGameProfile.h`).
   - `Profile::Write`: `S << Jail.Pack() << Crew.Pack();` (they end their own lines), before `city=`.
   - `Profile::Read`: for each line `if (P.Jail.Line(N, V) || P.Crew.Line(N, V)) continue;`, and once after the loop `P.Jail.Tidy(); P.Crew.Opened(P.Jail);`. Without `Tidy` a damaged file is not repaired. Give `Line` the text, not the number `K`.
   - Opened inside: clock to 21:00 of that night, `CellRoom(Ward, Jail.CellSeed(), Jail.Cell, Jail.Bars())`. If `Jail.bPaid`, the program ended between paying and leaving: call `Crew.Out(Jail, EOut::Bail, Night)` at once.
2. **The arrest,** `Run::Held` (`Game/NRGameRun.h`) and its caller (`NRGameFlow.h`, `EOwn::LetGo`), in a job after the page (`NRGameFlow.h`, `FactsOf` / `Settle`). Take pocket, gun and dress first, then
   `ArrestFacts{Days, Hour, Seed, bJob, TakeGun(..), int(Dress.On before Dress.Arrest()), dollars EmptyPocket returned}`, `Stay S = Jail.Arrest(F)`, and ONE write of the save for all of it, before the first sequence.
   - `Gun` must be what `TakeGun` returned this time (`Bill::GunGone` in a job), never `Career::Gone`: else a later bail would bring back a gun from an earlier arrest.
   - Hour is the hour of the handcuffs, before `Clock.Over()` moves it to seven.
   - Clock to `S.Day`, `S.Hour`; with `S.bMorning` a seven o'clock lies between: do what a new night does, but do NOT call `Jail.Dawn()` for that one.
   - Sequences: `Jail.Film(0..2)` says whether Arrest, Booked, FirstNight plays; a skip calls `Jail.Skipped()`. `S.Taken` is the line in the bail book, `S.Arrival` the line in the cell.
   - Option "straight to the morning": `Arrest`, then `Crew.Out(Jail, EOut::Served, Night)`.
3. **Every way out through `Crew.Out(Jail, Way, Night)`,** never `Jail.Leave` alone: it also brings the partners home and makes him Wren again. Then all of `Freed`:
   - `Nights`: so many mornings as the bed does them, one by one; he wakes at seven after the last.
   - `bCoat`, `bCar`: `ForgetCoat()`, `ForgetCar()` (`NRStreets.h`). `CoatNights` 3: his coat as a sighting with `Sure` 100 in every street (34 go each night, so it holds three).
   - `bGun`: `Career::Gone = -1`. `bDress`: `Dress::Buy(DressFrom(F.Dress))` gives it back without a price. Otherwise both stay as the arrest left them.
   - `Name` to `Career::Name`. `Heat` to the streets. `Fact` >= 0: `Spy.Book.Learn(ESpied(F.Fact), Night)` after the mornings; for `ESpied::Cash` `LearnCash(Seed, Night)`.
   - `At`, `Yaw`; `bAtWheel`: in the car that pulled.
4. **Seven o'clock,** wherever the player is, for each night that passes while he is inside: `Jail.Dawn()`. Every step while inside: `if (Crew.Ends(Jail, In)) Crew.Out(Jail, EOut::Served, Night)`. That covers the cell, the town, the end of a hunt and a partner who was just taken.
5. **The cell.** `ECellDo::Bunk` in `Room.Done`: Served. `Hobb`: `Jail.Pay(Clean, Dirty, true)`, then Bail, else `HobbLine(EHobbSays::Short, Jail.Bail(true))`. `Wall`: `Jail.Talk()`; while the last answer had `bAsks` the next E is `Jail.Tip(Career::Dirty)`. `Room.Found()`: `Jail.Cell = Room.Keep(); Jail.Found();` once. `Room.Out()`: Window; with `Room.Heard()` heat 2 on top, which `Freed` does not know. A cut done: `Jail.Cell = Room.Keep()` and write.
   - `CellShow` Nights, Bail, Who, Held = `Jail.Left, Jail.Bail(true), Jail.Who(), Jail.Held`; `Room.bMates = Jail.Held != 0`.
6. **Changing over.** Out of the cell: `Jail.Cell = Room.Keep()` first, then `Crew.Change(To, In)`, then write. While outside never copy `Room.Keep()` again: the file a partner passes lies in `Jail.Cell`. Back inside: `Crew.Change`, then `Room.Give(Jail.Cell.Tool)` and `Room.Dog(Crew.TakeDog())` when it is over 0. `bLooksIn = !Room.MayChange()`. When Wren is free the answer is `ENoChange::Free` and the key does nothing (JOB_SPEC 16: only while he sits).
7. **At the front door** bail and dog share the key E: for Dot a tap asks for the dog, holding pays; for the others E pays. Before `PayAtDoor` put the pocket into the safe (`PocketHome`), so that what was just robbed counts.
8. A partner is arrested: `Crew.Take(Jail, Career::Carried)` instead of `Jail.Arrest` and instead of `TakeGun`. It empties the pocket and returns what was lost.

## STREET
1. `PartnerSkills`: `SkillOf(Crew.Now).Looks` in the small places; `.Piece` on `StreetWork::PieceTime`, `DoorSeconds(Who, DoorTime, PickTime, bPicks)` in `StreetWork::Need` (`Core/NRStores.h`); `LoadSpeed(Who, free, loaded)` for the pace with goods; `.Start` on the time to get into a parked car. In a normal night Who is Wren and every factor is 1.
2. Chain: one `ChainPull(Jail.Cell.Cell, Crew.Now)` for each try. `Hook` only while `Crew.MayHook(Jail, where the partner stands, Bond)` is `Ready`. Each step of the car afterwards: position = `Keep(position)` and take away the speed along the chain, then `Step`. Throttle 0 to 1, reverse counts too. `Creaks()`, `Ring()` are for sound and screen.
3. Nobody takes the partner who stands, and no time passes in the world that stands still.

## Lead
- `StationFront`, `StationWindows` (`NRJail.h`) are the numbers of section 3. When `station_door` and `station_window` stand in NRDistrictMap, add them to `Places_()` in `partner_tests.cpp`, where the five places of the garage are compared already.
- Check when steps 3 and 4 are in one program: `Neighbours[].Fact` 1, 5, 9 = `ESpied::Furs, Cash, Blocks`; `TakenGuns` has as many as `EGun`, `TakenDresses` as `EDress`. True today (compiled once outside the repo).
