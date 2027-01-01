# From the streets-and-stores builder: what has to be wired (2027-01-01)
Line numbers are those of `/tmp/claude-0/s/936695750120/scratchpad/p4s2/repo` at 18:50 UTC (step 2 not yet joined): look for the quoted text. After the split of section 12 the small robberies are in NRSmallJobs.h, the walkers in NRDriveWalk.h. Nothing below is done, nothing below was compiled in place.

## 0. Three things to know first
- **The class is `nr::HotStreets`, not `Streets`.** `class Streets` is taken by the map of the walkers (NRDrive.h:184, `Streets Map`). Everybody writes `D.Hot.Add(Where, EHeat::...)` and `D.Hot.Band(Where)`.
- **One number of the night:** `NightOf(Day, Hour)` (NRStreets.h) equals `SpyNight` (NRSpy.h), changes at seven; streets_tests compares them. The streets themselves cool at five (`HotStreets::Tick`). The flow counts nights a third way, `City.Night()` (jobs and rests), for `RobbedNight`, NRGameFlow.h:163 and :275. Please use `nr::NightOf(Clock.Days, Clock.Hour)` in both places. Old saves: a wrong `RobbedNight` only means that one night pays again. When all is joined, one of the two functions should go into NRDay.h and the other call it.
- **`Drive::StreetShare()` must not count break-ins** (NRDrive.h:277): `for (uint32_t B = Robbed & 0x3Fu; B; ...)`. The same in `StreetPay`, NRClimb.h:139: `Score > 3` becomes `Score > 5`, and it is not called for break-ins (they come as `GoodsTaken`).

## 1. Core/NRDrive.h (STREET)
1. Top, with the includes: `#include "NRStreets.h"`, `#include "NRStores.h"`, `#include "NRChance.h"`. NRDrive.h already takes NRDay.h and NRMoney.h; no circle.
2. :51 `EWant`, at the end: `Watch, Beckon, Talk, Queue, Serve`. `Pose()` needs no new case (0, 1, 2), the GD draws them by `Want`.
3. :54 `EScore`, at the end: `NewsEast, TicketBox, BreakHardware, BreakCoats, BreakRadio, BreakSalvage`. These are the numbers of `ERobbed` (NRStores.h). Add `static_assert(int(EScore::BreakSalvage) == int(ERobbed::Salvage));`
4. :38 cues after `PocketEmpty`: the names of section 11.
5. Class Drive, beside `Robbed`: `HotStreets Hot; Stare Eye; StoreBook Book; BreakIn Break; Chance Luck{1}; BeatMan Men[6]; int MenCount = 0; int NightNo = 1, DayNo = 1; float Hour = 22.f;`. The flow sets `Hot`, `Book`, `Luck.Last` from the save after making the streets, and the clock in `Weather()` (NRGameFlow.h:177, twice a second): `D->DayNo = Clock.Days; D->Hour = Clock.Hour; D->NightNo = nr::NightOf(Clock.Days, Clock.Hour);`.
6. :263 `Score Scores[4]` becomes `Scores[6]`, :268 `bShutScore[4]` becomes `[6]`, and every `K < 4` in `Tonight`, `SmallScores`, :616, NRGameRun.h:140, NRScreenHud.h:239. Only 0 to 5 are `Score`; break-ins are `Break`.
   :135 `ScorePays` and `TruckHome` go: `Smalls[K].Pay`, `.Need`, `.At`, `.Name`, `.Idea`, `TruckHomePay`.
7. `SmallScores`:
   - Pay: `Gain(K, Dollars)`: `Dollars * StreetShare()` becomes `SmallPays(Book, K, NightNo, Hot.Band(S.At), StreetShare(), bPried, bHome) * part taken`, then `Book.Took(K, NightNo)`. Ask for the pay BEFORE `Took`.
   - Ready only if `SmallOpen(K, Hot.Band(S.At), Hour)` and `Book.Full(K, NightNo) > 0`.
   - Heat, once for each robbery, when it ends: `Hot.Add(S.At, SmallHeat(K, bSpoiled, bLoud))`. In `Spoil`: also `Book.Caught(K, NightNo, Dress, Me.bMasked)`.
   - K == 0 and K == 2: `S.Turn = Book.AwayFor(K, NightNo, Rng.In(3.6f, 5.4f))`. K == 1: `38.f` the same way, `ClerkLetsRing(Book, NightNo)` seconds before he goes, once a night.
   - New K == 4: the block of K == 2 with its own place. After one (`!NewsmanThere(Hour)`) no eyes, `PryBoards` seconds first, `bPried`.
   - New K == 5: `S.bEyes = !CashierCounts(Hour, Book.Sharp(5, NightNo))`. `TicketQueue(Hour)` people in `EWant::Queue`.
8. Break-ins, after `SmallScores()` in `Step`: for the nearest of the four stores within 1.6 m of `StoreOf(H).Back`, on foot, E pressed, no job: `EDoor Q = Book.Door(H, DayNo, Hour, Heat > 0)`; if not `Opens` show `DoorSays[Q]`, else `Break.Begin(H, Book.Full(int(StoreOf(H).Score), NightNo), Hot.Band(Back), Book.Kit)`. Then each step `Break.Step(Feed, Book, NightNo, Say)` with
   - `GoodsTaken` -> `Pocket += Value`, cue GoodsTaken; `Calls` -> `Report(1, At)`, the nearest beat officer walks there, `OfficerComes(Hot.Band(At), Rng.Unit())` seconds; `LampUpstairs`, `DogHears`, `DogBarks`, `BellRings`, `WireCut`, `DoorPried` -> cues of the same name; `Over` -> `if (Break.Took > 0 || Break.bSeen) Hot.Add(At, Break.HeatNow());` and `Scrap += Break.Scrap` (HOME).
   - `Feed.bSeen`: a walker or officer with plain sight of him within 12 m (through the shop window only when a lamp is on or he runs), or the salvage man.
   - `Break.Stop(Say)` in `Take()`, when Heat rises above 1, and at five.
   - While `Break.Target(Feed) >= 0` the key E belongs to the break-in: do not call `Enter()`. `Break.Slow()`: pace of `EWant::Carry`.
9. People, :1179: `Folk < T.People` becomes `Folk < LiveStreet::Most(Hour, Hot.Rule(Spot()).Folk)`; not while `Hot.bJob` (then T.People as today, or proof 1 of section 13 fails). `Beat < T.Beat` becomes `Beat < MenCount`. Walkers with `LiveStreet::Belongs(number, Hour)` get their goal from `LiveStreet::Windows` and a pal; `LiveStreet::Out(seed, HourBefore, Hour)` gives the groups at the doors, `Hire` them only while there is room.
10. Beat: `MenCount = Hot.Beats(Hour, Men)` when a band changes, at eight, at five and when `Hot.bJob` changes. A man with `Street >= 0` walks to `HotStreets::BeatAt(Street, Clock, bSecond).At` (seconds of play), through `W.Nearest`, 0.3 % of the points have something on them. Where `RuleOf(S).bSquadCar`: one car without siren at `HotStreets::CurbAt`, taken away when the band falls or a job begins.

## 2. Core/NRDriveLaw.h (STREET)
1. `Crime` :104: when it counts, `Hot.Add(At, EHeat::CarStolen)` for CarTheft, `OfficerHurt` for OfficerHurt and RamPolice, but not again within 20 s (a burst is one deed).
2. Where a hunt ends (Heat falls to 0 by itself, and at an arrest): `Hot.Add(LastSeen, EHeat::HuntEnds)`.
3. Officer sees him (:141): `if (HotStreets::Worth(bRobbing, Heat > 0, Me.bGun, Me.bMasked)) Hot.See(Mine < 0 ? Dress : -1, Mine >= 0 ? int(Cars[Mine].Model) : -1, Spot());`
4. Stare, five times a second: if `Eye.Busy()` the officer `Eye.Who`, else the nearest within 16 m; `bKnown = Hot.KnownHere(O.At, D, Dress, Car)`; the line of sight only if that is true or he is busy; `bOff = Hot.bJob || Heat > 0 || Me.bMasked || Me.bGun || the man sits indoors`. Stares -> `EWant::Watch`, cue OfficerStares; Follows -> walks at `Eye.Speed()`; Whistles -> Heat 1, cue; Loses -> back to his beat, cue OfficerLoses.
5. `NewPlates()`: also `Hot.ForgetCar()`.

## 3. Core/NRDay.h (STORES)
`EStore` before `Count`: `Coats, Radio, Theater, NewsstandEast` (7 to 10, the numbers in `Stores[].Store`). `StoreHours`: `{9.f, 19.f, "the coat shop", false, false}, {9.f, 19.f, "the camera shop", false, false}, {18.f, 24.f, "the movie theater", true}, {6.f, 5.f, "the newsstand on the square", true}`. stores_tests then compares the hours of the two new shops by itself. `day_tests.cpp` counts stores: line with `EStore(S) != EStore::GunSeller` must leave out Theater too (shut at noon). `NRTownStores.h` keeps its three.
`StoreSpots`: two rows, `{EStore::Coats, "shop_coats", 26.4f, -19.2f, 0.f, -1.f}`, `{EStore::Radio, "shop_radio", 28.4f, 49.4f, 0.f, -1.f}`. Then `StoreBook::Open` and `Price` must be asked beside `CityClock::Open`.

## 4. Core/NRMoney.h, NRClimb.h (STORES)
`EGoods`: `Kit, Dress` before `Count`. `PriceOf`: `KitTable[BitOf(N)].Price`, clean; `Dresses[N].Price` of NRDress.h. Nobody else writes these prices. Which store sells a dress: `Stores[].Dresses`.

## 5. Map, by the lead
- Rooms: hardware x -72.94 to -64.94, y -28.2 to -20.9; coats x 20 to 28, y -28.2 to -20.9 (`Stores[].Room`). Between the room and the back door (y -32.2) 4 m are missing: a passage 1.4 m wide, x -67.2 to -65.8 and x 25.7 to 27.1, y -32.2 to -28.2. Free floor is needed at the eight points `Goods[].Stand` and between them. If rooms or shelves come out otherwise, change only `Room` and `Stand`.
- Nine new places of kind 9 or 2: fronts and backs of `Stores[]`, `Smalls[4].At`, `Smalls[5].At`, `Buyers[].At`.
- A towed car stands at `TowYard` (82, -40), nothing solid within 1.2 m of its length. The dog lies at (78, -43.4).
- The contract had the man in the doorway at (28.3, -19.2): the hiding place of NRNooks.h stands there. He waits at (28.3, -18.5).

## 6. Game/ (HOME)
- NRGameFlow.h:175, after `Clock.Step`: `if (const uint32_t B = D->Hot.Tick(Clock.Days, Clock.Hour))` cue StreetCalm; also after `Sleep` and `Over` (both jump the clock). `D->Hot.Walk({L.X, L.Y})` twice a second. Buying the paper, and `EGain::Paper`: `Hot.Paper()`.
- A job begins: `Hot.bJob = true`. A job and its hunt are over: `Hot.Add(FrontDoor, bLoud ? EHeat::JobLoud : EHeat::JobQuiet)`, then `bJob = false`. During a job the heat lives in the flow, because `Run` makes new streets: copy `Hot`, `Book`, `Luck` out before `Leave()` and in after `World.Begin`.
- Save 4: `heat` = `Hot.Heat` rounded, `walked` = `Hot.Walked`, `coat`, `car` = `Sighting`, `stores` = `Book.Night`, `shutby` = `Book.ShutBy` (below 6: the last night in which that place watches twice as well; from 6 on: day * 16 + coat), `stock`, `buyers` = `BuyerDay`, `BuyerLast`, `bribed` = `Bribes`, `BribeNight`, `kit`, `chance` = `Luck.Last`. New line that the contract lacks: `looked=bits` (`Book.Looked`). After reading: `Hot.Mend()`, `Book.Mend(Clock.Days)`, `Luck.Mend(Clock.Days)`.
- Chance: `Luck.Step(Dt, W, Sees, Say)` in free roaming, `Luck = Chance(NightSeed)` only at the start, never every night. What each `EGain` asks for stands beside the enum. `ShowCalmest` -1: `Hot.Calmest(him)`. `WrongNumbers` + `WordFacts`: the pin of NRSpy. `Ends` comes exactly once: take away people and cars then. While the crate lies there the truck must halt at its next door within 30 m, or nobody can carry it after him.
- Bribes: `BribeBeat` Taken -> Heat 0, `Hot.ForgetCoat()`; Refused -> Heat 2. Men of `HonestMen` (1 and 4) get moustache and glasses from the GD. Sergeant: `Hot.Ease(Hot.Hottest(), SergeantEase)`.

## 7. Tests/run.sh (BOTS), after `scene_tests`
```
streets_tests |$Safe -O1|
stores_tests  |$Safe -O1|
chance_tests  |$Safe -O1|
```

## 8. For the Game designer, through PC_NEXT.md
`Hot.Strokes(S)`: -1 not known, 0 to 3 strokes; lines from `PieceOf(S)`, words `StreetNames[S]`, `BandRules[b].Says`. Ring of a break-in `Break.Ring()`, of an event `Luck.Ring()`; words at the key `Chances[E].Do[Luck.Offers(W)]`. The woman with the purse, the man at the hood, the sailor at a lamp post and the man in the doorway stand still: `EWant::Beckon`.
