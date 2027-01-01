# SPY: what must be wired into files of others
Built: `Core/NRSpy.h`, `Core/NRDress.h`, `Tests/spy_tests.cpp`, `Tests/dress_tests.cpp`. Nothing below is done. Line numbers are those of the working copy before step 2 was joined: go by the name of the function. `NRSpy.h` includes only NRDay, NRHeist, NRJobPlan; `NRDress.h` only NRDay. Both can stand beside NRJob.h or NRDrive.h.
Order that works: 1 tests, 2 JobSetup, 3 the job, 4 the flow, 5 the streets, 6 save and screen.

## 1. Tests/run.sh (BOTS), in `List`, after `front_tests`
```
spy_tests     |$Deep -O1|
dress_tests   |$Safe|
```

## 2. Core/NRJobTypes.h (HEIST), `struct JobSetup`, last members (after `From`, :81), and `#include "NRSpy.h"`, `#include "NRDress.h"` at the top
```
uint32_t Known = 0;              // bits of ESpied that hang on the board tonight: Notebook::ForJob
EDress Dress = EDress::Own; bool bDressWorks = false; // what he comes in, Dress::Works()
bool bInside = false;            // with Round and Key he chose to begin inside the back door
```
`struct Civ` (wherever step 2 leaves it): `bool bOwner = false;` for Moreau.
`NR_JOB_CUES`, at the end: `X(PinHelps) X(CashHere) X(DressDoubt) X(DressEnds)`. Say `PinHelps` with Who `ESpied` once, in the moment the fact works: the page after the job lists them.

## 3. The job (HEIST)
`Core/NRJob.h`, public in `Job`: `SpyHelp Spied;` set first in the constructor: `Spied = SpyHelp::From(S.Known);`. With `Known` 0 every line below does nothing. None of them may take a number from `Rng`, or proof 1 of section 13 breaks.

| Fact | Where | What |
|---|---|---|
| all | `JobPlan::Begin`, NRJobPeople.h:193 | take `const Tonight N = Tonight::Of(J.Setup.Seed)` instead of its own sums for Furs, Lever, Bar; `Front::Begin` (NRJobPolice.h:324) `Side = N.bFromStreet ? 0 : 1`. Then there is one place only. spy_tests compares both until then |
| 0 Round | `Job::EachBody` or GameMarks | the watchman is a mark while `Clock < Spied.RoundFor`, and for `RoundFor` after each `ClockPunched`. `bNow`: new `ELine::Now` from Dot when he comes to the front door and turns round (`G.At.Y > 2.5f && G.Face.Y > 0.5f`, before that `G.At.Y < 2.5f`), at most every 30 s |
| 1, 2 | GameMarks (HOME), `Job::ThinkMate` (NRJobCrew.h) | `bFurs`: both `Counters[3]`, `[4]` marked from the start. `bLever`: `H.Map.Fuse()` marked, and with no power Sal (Crew[1]) goes there at once |
| 3 Way | end of `JobPlan::Begin` | `if (J.Spied.bWay) { Bar = EBar::None; bClear = true; J.W.Fence({}); return; }` before `Bars(J)`. Without a cue |
| 4 Number | NRSafe.h, NRJobPlayer.h constructor | `SafeLock` needs `void Begin(int Done) { Stage = std::clamp(Done, 0, int(Combo.size()) - 1); LastDir = Stage % 2 ? 1 : 0; }`; after H is made: `if (Spied.DialDone) H.Safe.Begin(1);`. Tried in a throwaway program with 199 dials: from there counterclockwise to the second number, then clockwise to the third, opens. A slip may begin from nothing, he has the number on the board. Nothing for the drill |
| 5 Cash | `Job` constructor or `OpenSafe` (NRJobPeople.h:56) | `NewBag(EBag::Cash, {-2.4f, 9.3f})` at the start, state full, cue `CashHere`; `BagsLeft` counts it, `BagsNeeded` stays. The place is free and can be walked to (checked at one seed, shop shut); whether it is in the way of the drill is not checked |
| 6 Line | `StepWaves`, NRJobPolice.h:104, :111 | `Late = Spied.Later(H.bLineCut ? T.LineCutDelay : 0.f, sergeant bribed ? 12.f : 0.f)` in place of the single `LineCutDelay`: only the longest counts. The first wave needs the same plus where it does not follow from L |
| 7 Beat | Drive | nobody of the beat in front of the shop for `BeatFree` seconds (section 5 below) |
| 8 Side | `Front::Show`, table | side known on the table; first marker `SideWarn` s before; two crates as cover before that door (`W.Park` or a `Bar` of the map) |
| 9 Blocks | `Job::HandOver` to Drive | section 5 |
| 10 Key | `Nearby`, NRJobPlayer.h:286 | `T.PryTime` becomes `Spied.KeyTime > 0.f ? Spied.KeyTime : T.PryTime + ...`, and no `AddNoise` at :321. Keep `bool bKeyUsed`, set in `Finish` at `PryBack`: `Spy::JobDone` asks for it |
| 11 Clock | `StepClock`, NRJobPeople.h:53 | `int Answers = Spied.ClockAnswers;` at ClockMissed: `if (Answers > 0) { --Answers; ClockDue = T.ClockEvery; Dot speaks; return; }` |
| In by the back | constructor | `if (Setup.bInside && Spied.bInside)`: as after the back door, he at `BackIn`, the watchman at `pawnshop::Patrol[0]`, Leg 0 |
| The quiet side | `CallCar`, `JobPlan::CarStand` | `bQuietSide`: the car stops on the side that is not `Front::Side`, `CarIn -= CarSooner` |
| All is well | alarm through a missing or extra watchman | `FloorCalm` s long a body found or a watchman missed raises nothing (NRHeist.h:546, `FoundBody`) |

**By day, in a visit** (`bVisit`): Moreau himself (`bOwner`, KindNames stays Man) is in the office from 19 to 20; while `AtHisSafe(hour)` he stands at `pawnshop::SafeStand`, face to +y, and the office door (Doors[0]) stands open. Else he walks about the office. The clock already runs in a visit (NRGameFlow.h:138), but the job does not know the hour: add `float Hour = 12.f;` to `Job`, which the flow sets every step of a visit.
**What he can see** (fills `Spy::See` in a visit and in the street): a member of Job
```
void Views(std::vector<SpyView>& V) const { V.clear();
	for (int K : {3, 4}) V.push_back({ESpied::Furs, Counters[size_t(K)].At + Norm(Counters[size_t(K)].Stand - Counters[size_t(K)].At) * 0.35f});
	V.push_back({ESpied::Lever, H.Map.Fuse()}); for (const Civ& C : Civs) if (C.bOwner) V.push_back({ESpied::Number, C.At}); }
```
then for each: `V.bPlain = W.Sees(Me.At, EyeOfMe(), V.At, V.Z)`, five times a second is enough and only with the camera at his eye.

**Dress in the job** (only `Stage` Look and Quiet, no mask):
- `JobPlan::Staff` (:237): `if (bDressWorks && DressHelp::From(Setup.Dress).bWorksInside && he is within 1.5 m of LineBox or Fuse) ` he is not sent out. `Refuses` (:226) lets him at line box and lever then.
- Watchman's eyes (NRHeist.h, where `Visibility` is asked, :518): in the watchman's dress with the lantern and beyond `WatchmanFrom` the sight is 0. Every body that sees him goes into `Doubts` (section 5); `Doubts::Step` true: what being seen does there today (`StaffAlarm`, or `Suspicion::Alarm`), nothing worse, cue `DressEnds`.
- Waiter: offer at the front door while quiet, `MayPour`, then `SendTo(FrontIn, CoffeeLeft)`. New `EDo::Coffee` at the end of `EDo` and `DoNames`: "Bring him a coffee".
- Mask on: `Dress::Mask()`. `EFact::SawFace` is not given for a face seen in a dress that is not his own coat.
- CutLine in the telephone dress: nobody who sees it cares.

## 4. Flow (HOME)
- One `Spy Board;`, one `Dress Coat;`, one `Doubts Eyes;` in `Flow`. Put `nrp::Borrowed = int(Coat.On)` in one place only; `nr.Suit` stays for testers.
- **Seed of the night:** at seven (`Sleep`, NRGameFlow.h:99, and when the clock passes 7): `Seed = NightSeed(CitySeed, SpyNight(Days, Hour))`, save it, `Board.Dawn(SpyNight(...), Seed)`, `name += Coat.Dawn(...)`. All jobs, visits and the walk of that night use this seed. "Try again" keeps seed and `Known`. **Two counts of a night:** `NightOf` in NRStreets.h changes at five, `SpyNight` at seven. That is on purpose (the seed is drawn at seven), but a page must use one of them.
- **Starting a job:** `S.Known = Board.Book.ForJob(Night); S.Dress = Coat.On; S.bDressWorks = Coat.Works();`. A `bVisit` gets `Known` 0. **Ended, won or lost, not at "Try again":** `Board.JobDone(Known, bKeyUsed)`; after an arrest `Coat.Arrest()`. 0 + 10 on the board: the table asks "Begin inside?".
- **Each step of free walking and of a visit:** fill `SpyIn`, `Board.See`, `Board.Step(In)`. Keys: no new one. While `Board.bOut` the two mouse buttons, R and H go to the camera, not to hands or mask; `Board.Busy()` hides other offers. `bCamera`, `bTap` are `KitCamera`, `KitTap` of `StoreBook`. On cue `TapSet` take `KitTap` away ("Four nights, then gone").
- **The booth:** a short press of E listens, a long one (from 0.5 s) rings the hotel as today. So `SmallScores` (NRDrive.h:1095) must begin to count only after 0.5 s, and both measure from `BoothAt` (8.9, -3.9), not from (8.9, -2.0).
- Cues to `EOwn`: FactFound (Value is name to add), FactGone, StringDone, PhotoTaken, PhotoNothing (`PhotoTexts`), TapSet, Listened, LineQuiet (`LineQuietText`), BankQuiet, WayFree "Nothing stands in the way tonight.", OtherSide "Nothing here. Augie stops on the other side tonight.", PrintSpoilt "That is not your coat." (the waitress).
- **A picture in a store:** for everybody who faces him `Eyes.Add(E, Spy::StoreDoubt)`. In his own coat this counts too: at 1 he is shown out.
- **Changing:** mask wall: `Coat.Wear`, at once. Standing car or hiding place: `Coat.Change(D, true, bSeen, Dt)` while E is held, 6 s; then `Eyes.Clear()`.
- **Pages:** the board: `Facts[].Name`, `Board.Says(F)`, `Facts[].With`, `Book.Left`, `Strings`, `Book.Pin`, `EmptyBoard`. Not yet known: `Facts[].Where`. Dresses: `Coat.Offer(D)` gives price, kind of money and seller (half at Ackerly's after an arrest), `MayBuy(D, rank, seller)`, texts `Use`, `Risk`.
- Hotel clerk, $25: `Board.Learn(ESpied::Cash)`; false: he knows nothing, take no money.

## 5. Streets (STREET, NRDrive / NRDriveWalk / NRStreets / NRChance)
- **The watchman without a job:** from 20 to 5, while nobody works at Moreau's and he is within 30 m of the window: one person of kind `EKind::Watchman` at `RoundAt(seconds of play)`, feet by `At`, look by `Face`, with lantern. Only a picture, no walker. `See`: `{ESpied::Round, At, 1.5f}`. The PC draws him from the list of persons.
- **What stands in the way, before the job:** from 18 on, `Tonight::Bar`: van at `JobPlan::VanAt` (looks to -x), or the chained gate (`W.Fence` as in `JobPlan::Bars`). `See`: `{ESpied::Way, JobPlan::VanAt, 1.f, plain, 0}` and `{ESpied::Way, JobPlan::GateAt, 1.f, plain, 1}`, both always, also when nothing stands there.
- **Beat:** each officer on foot within 24 m: `{ESpied::Beat, his place, 1.6f}`. With fact 7 the round of the beat starts `BeatFree` s away from `BeatPasses` when the job begins: put him at the far end of `BeatPost`.
- **The list in call box 2:** `{ESpied::Side, RosterAt, RosterZ}`; from `BoxOpen(hour)` the sergeant stands there and telephones, small door open. It is photographed from the pavement **south** of the box. The same hours as the $75 bribe (23 to 24): he is there.
- **Comet:** his coat on the rack at `CoatAt` from 18:30 to 19:30, he himself on a stool. `bWaitress` is `!` of her turned back, the same as for the till.
- **Blocks (9):** `bBlocks`: all places `Drive` may choose are drawn from its first second and the map marks them; the crew's car starts on the side without one (`DriveLaw` :82).
- **Doubt:** five times a second, everybody within 14 m (at most 8): `DressEyes{Id, EEyes, distance, he faces him and W.Sees}`, then `Eyes.Step(0.2f, Coat, List, Coat.Look(L), 18 <= hour or hour < 5)`. `L.Ground`: Front is the pavement within 6 m of the doors of Comet and hotel; Works is within 1.5 m of a booth, call box, line box or the tap; `L.bSecondVisit`: the telephone man in Moreau's a second time since seven. True: `HowItEnds(...)`: ShownOut is `shutby` of that store until tomorrow (STORES); Whistle is heat 1 and `HotStreets::See(int(Coat.On), ...)`.
- `HotStreets` takes the coat as `int(EDress)`: a changed coat is a stranger without any other rule.
- Officer: E at a walker within 8 m, `MayPoint`: he leaves. Hunt: an officer farther than 10 m who would see him first asks `Coat.HuntLate(distance)` and is blind so many seconds.
- **The booth that rings (chance 4):** `F = Board.Book.Lacks(roll, Night, Board.Now)`, then `Board.Learn(F, Night)`.
- **Watchmen and officers as others see them:** `Dress::TakenFor(dress, distance, night, lantern)`. By night a watchman without a burning lantern is only a man in a black coat.

## 6. Save and screen (HOME)
`known`: `Book.Hung | (Book.bChosen ? 1u << 31 : 0)` (read it unsigned). `holds`: `Book.Pack(Night, Out)`. `cash`: `Book.CashNight`. `tap`: `TapAt, TapLeft()`. `film`: `Film`. `dress`: **ten** numbers, `Dress::Pack` (two more than the contract: lost to the police, photograph on the wall). Read: first `Board.Load(Night, Seed, film, tap, nights)`, then `Book.Unpack(Night, holds, known, cash)`, `Coat.Unpack(Night, dress)`. All of it clamps nonsense.
Screen: `Board.Show()` (`SpyShow`, 9 numbers), `Eyes.Level()`, `Coat.On`, `Board.TalkSays()`.

## 7. Game designer
Lantern goes down when `Dress::Lantern(...)` is false (bag, both hands at work, gun). The van and the gate by evening. Moreau in the office at 19. The list and the small door in the east call box, open to the south. Crates on the side of the first attack. The bag of cash beside the safe.
