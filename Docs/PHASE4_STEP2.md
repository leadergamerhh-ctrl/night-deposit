# Phase 4, step 2: money and the climb
Written 2026-12-31 as the contract of five builders and the Game designer (GD). It starts when step 1 has passed its testers. The plan is row 2 of `Docs/PHASE4.md`, the owner's wishes are `Docs/JOB_SPEC.md` 13 to 16. **Only the split is built** (section 7, points 0 to 2; what it brought and what it is called stands at the end of section 7). Numbers marked "measured" were measured; all others are first values, and BOTS may change them in the tables of section 3 only. What the lead decided without asking is listed in section 10. **In one paragraph.** He begins as Nobody with a revolver, $80 dirty and $40 clean. A job pays dirty money. Guns, barrels, magazines, car parts and bribes cost dirty money; sights, grips, tools and the garage cost clean money, and Bell and Son turns one into the other, a set amount with every job. Parts are bought at three places in the city and put on by hand at the workbench. His name rises in ten ranks, each opens something real. No job leaves him with less than one bar moved, and never do three jobs in a row pass without something new.
## 1. What exists and what is missing
Files without `NR` and `.h`; read again on 2027-01-01 at commit `a8d6ca3`, before the split.
- **Pay:** `Job::Pay` in JobPeople, `Share` is a quarter, `Flow::Finish` adds it to `Owned.Cash`. Missing: dirty and clean, split, buyers, costs.
- **Small robberies:** `SmallScores` in Drive: cafe $55, hotel $90, newsstand $30, truck $120 (150 brought home), back after 420 s, straight into `Owned.Cash` (`Flow::Hear`). They can be farmed today. Missing: carried money, once a night.
- **"Only four guns"** is gone from rules, flow, view, options, save and bridge, and `FireRay` has the `EGun` as a number of its own. The sound knew all guns already. **Still four, in files of the GD** (they compile and stay within their tables): ScreenHud `clamp(..., 0, 3)` and its gun shapes, ScreenMenu `I < 4`, ScreenWords `GunTexts[4]`, FxSums `Big[G]` clamp 0..3, People.cpp `GunKind < 4`. A new gun shows as the Longshore or not at all there.
- **Prices** stand once now, in `NRMoney.h`. **Tricks:** all eight work in the rules (`ETrick`), sold in the menu of the board.
- **The start with the revolver only was never tested:** the constructor of `Job` (JobPlayer) turns "Alderman" into a Riveter, and `job_sim` always takes a long gun. Section 2. **Car, drill, vest:** one sedan in `AutoDefs` (Drive:55), `Bit.Seconds`, `Armour` 60; no parts. **Name, goals, bond, shops:** nothing.
- **Hideout:** 17 places (kind 8), `HomeNear`, `EOwn::HomePlace`, `Flow::HomeAt`; only `home_table` and `home_bed` do anything (`Shop::At`, asked by `Flow::Look`). **Save:** `Profile` in GameProfile, "nickelrain 2", checksum, three copies.
- **Bench seen from close by** (GD): `NRHandsBench.h`, 5 slots, a move of 2.9 s, both new pieces in all five slots for all eight guns of this step (`nrh::Made`). Missing: a start from the rules.
## 2. What was measured before the numbers were set
**Pay** (step 1, whole nights, test players with a long gun): a loud night that gets home pays about $406 easy, $609 normal, $543 hard; a quiet one $425, $670, $1,070. Home with the loot: loud 68, 55, 35 %; quiet 88, 88, 40 %.
**Start with nothing** (throwaway copy of the rules; away with the minimum, in %, without the way home; loud / quiet / mixed / greedy):

| | easy (aim 70 to 90) | normal (55 to 75) | hard (35 to 60) |
|---|---|---|---|
| Revolver as it is, 40 jobs a plan | 65 / 85 / - / 48 | 48 / 85 / - / 32 | 20 / 52 / - / 25 |
| Revolver as below, 60 jobs a plan, other seeds | 80 / 95 / 87 / 68 = **82** (police damage 0.85) | 70 / 93 / 58 / 52 = **68** | 47 / 65 / 50 / 28 = **48** |

So today's revolver is too weak for the start, and two things belong to this step:
1. The Alderman becomes: Body 58, Head 135, 48 spare rounds, rate 2.8, reload 1.9 s, Near 22, Far 44. It is his only gun and stays useful as the second one.
2. **"Difficulty rises with what the player has"** (JOB_SPEC 15): `JobTune::ForRank(level, rank)` multiplies `CopDamage`. Ranks 1 to 3: 0.85 on easy (measured above), 1 on normal and hard. Ranks 4 to 6: first value 1.1, 7 to 10: 1.2, both unmeasured; without them bought guns would lift normal over its 75 %. BOTS settles them first of all, before anybody balances a part.
**Each gun as the first one** (same copy, loud, normal, 60 jobs, about 6 points either way; away in %, dollars a job): Alderman 70, $267; Sparrow 67, $324; Courier 65, $290; Doorman 70, $230; Harbor 87, $486; Riveter 83, $468; Canal 85, $447; Longshore 62, $291. The test players do not use the reach of the Longshore yet.
**A career** (throwaway script, 2,000 careers of 25 jobs for each player, 40 % quiet, with the pay and the chances above and the prices, ranks, tin, gift and costs below. It plays no fights. Guessed in it: what he owns lifts his chance to get home by at most 10 points, the revolver alone lowers it by 6, a goal is met one time in three. Left out: other splits than fair, buyers, the tin over its edge):

| 40 % of the nights quiet | easy, clumsy | normal, decent | hard, expert |
|---|---|---|---|
| Income of 25 jobs | $8,531 | $11,904 | $8,410 |
| Owned after 1, 5, 10, 15, 20, 25 jobs, % of the value | 3, 14, 27, 41, 53, 65 | 4, 18, 36, 54, 70, 86 | 3, 12, 26, 39, 52, 65 |
| One gun complete, job (fast tenth, middle, slow tenth) | 3, 4, 5 | 3, 4, 5 | 3, 5, 7 |
| Rank 10, job (the same) | 17, 19, 21 | 15, 17, 20 | 18, 22, after 25 |
| Jobs that open nothing new; longest row | 7.3 %; 2 | 7.4 %; 1 | 11.4 %; 3, in 0.1 % of careers |

So: nobody owns everything after five jobs (most in 18,000 careers, also all loud and all quiet ones: 60 % of the value), nobody was broke with nothing owned, and $5,789, $6,434, $3,582 were cleaned (15 % of it kept by Bell and Son). Dirty money lies unused only at the end of all-quiet careers on normal ($2,563 in the middle after job 25); six more guns follow in steps 3 and 5.
## 3. Money (`Core/NRMoney.h`, one table for rules, screen and bots)
**1. Dirty and clean.** Two numbers in one safe. Dirty: jobs, small robberies. Clean: $40 for every job from honest repairs, $25 for a goal, the business, what was cleaned. *The tin:* with every job played, won or lost, Bell and Son cleans what he put in, most $250, 350, 450, 600, 800 by step of the garage, and keeps 15 %. *Over the edge:* he may put in up to twice as much; the page shows the risk first, 12 % for each $100 over, at most 60 %, a quarter less for each job without; if it goes wrong only the part over the edge is gone (`TinTaken`). The roll comes from the seed of the job, so opening the save again changes nothing.
**2. Carried money.** Small robberies go into the pocket (`Carried`), into the safe when he comes home. Arrested: the pocket is empty, the safe never. Shops take from the pocket first, then from the safe without a walk ("Dot brings it"). Each small robbery pays once a night; the second of a night 60 %, the third 30 %, the fourth 10 %. So a night of small robberies brings about $195 ($225 with the truck driven home) and no job is left out for it.
**3. The split,** on the page after a job, his choice stays for the next: *fair* a quarter each, bond +3; *generous* 80 % of that for him, bond +6; *greedy* 130 %, bond -4. Below 0 a partner says so; below -10 he refuses greedy. Nobody leaves in this step.
**4. Buyers.** Every night one of jewels, silver, furs is wanted: 125 % for it, 90 % for the two others, cash as ever; never the same twice running. The table shows it before the job. More than four bags of one kind in the last two jobs: 10 % less for it.
**5. Bribes,** at the table before a job, dirty, one a job, each beside a free way: *a tip* $40: which places tonight differ (free: a visit by day); *the watchman* $60: his first round starts 40 s later (free: his clock); *the desk sergeant* $90: the squad cars come 12 s later (free: cut the line).
**6. Costs after a bad job:** doctor $15 for each fall, most 45; the wrecked car $90; new plates $20 if they knew the car. Together never over a fifth of what lies in the safe, never into debt.
**7. A business:** the *car wash* behind Bell and Son (rank 6, $600 clean): $60 clean a job and $150 more in the tin. The *cafe* (rank 8, $900 clean): $80 and $200, and a hiding place in the hunt. No night club. **After an arrest** the long gun he had is with the police: for a quarter of its price the gun seller gets it back, with its parts. Before rank 3 Sal hides it in time. The Alderman and all parts are never lost.
**Prices.** *Gun seller, dirty:* Sparrow 90, Courier 180, Harbor 220, Doorman 260, Riveter 380, Canal 520, Longshore 600. Barrel 1, 2: 70, 80; magazine 1, 2: 70, 60, times the share of the gun.
- *Hardware shop, clean:* sight 1, 2: 45, 70; grip 1, 2: 45, 55; action 1: 80, times the share. Drill: cradle 90, bit 120, motor 160. Bigger doctor's bag 150. *Made at the bench:* action 2: 40 clean, times the share, and 2 scrap.
- *Share of the gun:* Alderman, Sparrow .7, Courier .85, Doorman .9, Harbor 1, Riveter 1.15, Canal, Longshore 1.25; rounded to $5.
- *Scrapyard, dirty first, clean too:* tyres 140, boot 160, plates 220, engine 280; vests: coat 110, padded 140, steel 180.
- *At home:* tricks as today (150, 300, 250, 250, 350, 150, 300, 400), dirty first; garage steps 2 to 5: 120, 250, 450, 700 clean. All together 112 things for $13,980 (parts 4,810, guns 2,250, tricks 2,150, garage 1,520, business 1,500, car 800, vest 430, drill 370, bag 150). *Scrap:* 1 for each job won, 1 for each truck.
## 4. Guns and parts (`Core/NRGuns.h`, new `Core/NRParts.h`)
`Fitted(EGun, const Fit&)` gives (an unchanged copy until MONEY fills it) a changed copy of a `GunDef`. Everything that reads `Def()` for the player's gun reads that copy: magazine, spare rounds, reload, spread, kick, hits. `Fit` is one byte for each of five slots, in the GD's order: barrel 0, sight 1, magazine 2, grip 3, action 4; value 0 the old piece.
New guns, in the order of `GunDef` (name, magazine, reserve, body, head, rate, near, far, least, reload, pellets, shells, auto, spread, aim, move, shot, most, kick up, kick side, loud, aim in, ready); the rounds and loading times are those the GD has drawn:
- **Sparrow** 7, 63, 34, 88, 5.0, 14, 32, .40, 1.5, 1, no, no, .024, .007, .012, .012, .06, .016, .006, 30, .10, .08. Use: quickest to the hand, least loud; hidden under a disguise in step 3.
- **Courier** 8, 64, 48, 118, 4.2, 22, 44, .45, 1.75, 1, no, no, .023, .005, .018, .014, .07, .024, .008, 45, .14, .11. Use: eight quick shots, the better pistol beside a long gun.
- **Doorman** 2, 40, 34, 50, 3.0, 8, 22, .10, 2.0, 9, no, no, .085, .070, .010, .010, .12, .085, .020, 60, .13, .11. Use: ends a fight within eight metres, then he has to load (2.0 s; the GD has drawn 2.4, his clip follows the clock).
- **Canal** 15, 105, 38, 98, 5.2, 28, 60, .55, 2.1, 1, no, no, .028, .003, .026, .010, .07, .017, .007, 48, .20, .17. Use: good in the middle, best at nothing.
Two hands, two guns: slot 2 takes Alderman, Sparrow, Courier or Doorman; from rank 9 any gun. New: `JobSetup::Gun2`, `Fits[2]`; `Gun2` equal to `Gun` means that the second hand is empty (so he begins, and so it was measured): `SwitchGun` does nothing then.

| Slot, kind | Plus (words on the card) | Minus | Numbers, times unless said |
|---|---|---|---|
| Barrel 1 long | Hits farther away | Slower to raise | Near 1.25, Far 1.2; AimIn, Ready 1.2 |
| Barrel 2 short (Alderman, Harbor, Riveter, Longshore, Doorman) | Quick in the hand | Hits less far | AimIn, Ready, SpreadMove .8; Near .8, Far .85 |
| Barrel 2 silencer (Sparrow, Courier, Canal) | Hardly heard | Hits less hard | Loud .35; Body .9, Near .9, Ready 1.1 |
| Sight 1 tall | Faster on the mark | Wide from the hip | AimIn .75; Spread 1.15 |
| Sight 2 fine | Steady far away | Slower to aim | SpreadAim .55, SpreadShot .9; AimIn 1.15 |
| Magazine 1 long | More rounds | Slower to load | Sparrow, Harbor, Longshore +2, Courier +4, Canal +5, Riveter +10; Reload 1.15 |
| Magazine 1, Doorman, Alderman | Hits harder | Fewer spare rounds | Near 1.4 (Doorman), Body 1.12 (Alderman); Reserve .8 |
| Magazine 2 quick | Loads faster | Fewer rounds | Reload .8; Magazine .85, down; where it would be under 6: Reserve .85 instead |
| Grip 1 broad | Kicks less | Slower to draw | KickPitch, KickYaw .75, SpreadShot .85; Ready 1.15 |
| Grip 2 slim | Steady on the run | Kicks more | Ready .75, SpreadMove .8; Kick 1.2 |
| Action 1 light | Fires faster | Kicks more | Rate 1.15; Kick, SpreadShot 1.15 |
| Action 2 heavy | Hits harder | Fires slower | Body, Head 1.1; Rate .9 |

A card line has at most 24 letters. *Hide it* on the GD's example cards becomes true with disguises in step 3; until then these words. One part fits one gun. **Use of a gun:** `Used[gun]` rises by 1 for a job in which 25 fell to it, or a quiet job brought home with it, else by what fell / 25. Action 1 opens at 2, action 2 at 5. A part without a finished model is not for sale (`PartReady[gun][slot]` in NRParts.h, two bits): all 80 pieces are drawn now, so every bit is set.
## 5. Car, drill, vest, bag, tricks
- **Car** (only his sedan; on the lift; all four may be on): *tyres* Grip 1.10, Brake 1.08; Top -1.5. *Boot* a bag costs .010 instead of .018 of the pull; Grip .96. *Plates* Tough 1.4; Mass +180, Pull .94. *Engine* Pull 1.12, Top +2; Tough .9.
- **Drill** (at the bench, all three): *bit* time .90; mending +1 s. *Motor* time .88; one jam more. *Cradle* one jam less, never under 1; time 1.05. With Oiled Bit never under .70 of the level's time. `Flow::DrillTime` reads `Bit.Seconds`.
- **Vest** (at the shelves, one at a time): *padded* ArmourWait 2.2; Armour -10. *Coat* spare rounds 1.25; Armour -5. *Steel* Armour +25; walking .96, running .94. **Doctor's bag, bigger:** 4 instead of 3 uses; putting it down takes 1 s longer.
- **Tricks** keep numbers and prices, opened by rank: Soft Soles 2, Steel Lining 4, Quick Hands 3, Mule Straps 3, Oiled Bit 5, Spare Rope 2, Old Friend 5, Second Wind 6. Steel Lining with a steel vest: together at most +35 armour. No fitting. Learned from the partner whose thing it is: Dot Soft Soles, Quick Hands; Sal Steel Lining, Mule Straps, Second Wind; Augie Oiled Bit, Spare Rope, Old Friend.
- **Proof for all:** no build may bring more than twice the pay of the next, none more than 12 points more jobs won than owning nothing at the same rank, and no level is above its upper target even with everything.
## 6. Name, goals, bond (`Core/NRClimb.h`), and the shops
**Name.** A job won 10, +3 on normal, +6 on hard, +3 never loud, +2 nobody hurt; a goal +3; a secret +3 once; the first small robbery of a night +1. A lost job +4. Loud and quiet both climb.

| Rank | Name | Opens |
|---|---|---|
| 1 Nobody | 0 | revolver, hardware shop (sight 1, grip 1), table, bed, range; the way to the gun seller is on the first paper |
| 2 On the Corner | 4 | gun seller: Sparrow, Courier, Harbor, barrel 1; drill parts; Soft Soles, Spare Rope; three goals. *Reached even by losing the first job* |
| 3 Small Fry | 18 | Doorman; magazines, sight 2, grip 2; doctor's bag; Quick Hands, Mule Straps; garage step 2; bribes |
| 4 Known Hand | 36 | scrapyard: car and vest; barrel 2; action 1; Steel Lining; the split |
| 5 Safe Hand | 60 | Riveter; Oiled Bit, Old Friend; garage step 3 |
| 6 Talk of the Docks | 88 | Canal; action 2; Second Wind; car wash |
| 7 Front Page | 120 | Longshore; garage step 4 |
| 8 Night Name | 158 | a job can begin at the skylight or in the alley; the cafe |
| 9 Untouchable | 202 | any gun in slot 2; garage step 5 |
| 10 The Night Crew | 250 | a third gadget in the bag; Meridian Bank lights up on the table as the next big target (its job comes in step 3) |

Half way between two ranks from 2 on (11, 27, 48, 74, 104, 139, 180, 226): a look only: a mask, gloves, a colour for the car, a trophy. **The crew's gift:** if a job brought nothing new and the next one does not either, a partner puts the cheapest part he lacks for his gun on the shelf, or 2 scrap if he lacks none (`Gift`). "New" is: rank, half rank, goal, bond step, garage step, something bought or opened.
**Goals.** Three of his choice from twelve, chosen at the table, free to change; each has three grades. From `JobResult` and new counters: no shot of his; nobody hurt; bags home 5, 7, 8; under 7, 6, 5 min; waves broken 1, 2, 3; no fall of his; nobody of the crew falls; drill never stands over 8, 5, 3 s; heads 5, 10, 20; with the Alderman or another pistol only; the hunt shaken off in 120, 80, 50 s; never seen until the safe opens. A goal pays name, $25 clean and 1 bond with all.
**Bond,** each of the three, -20 to 100: the split, +1 for a goal, +2 for helping him up, +1 for a lost job that both came through. At 30 one skill each and new lines (as text), at 70 the skill grows. *Dot* tells the side of the next wave 4 s (6 s) earlier. *Sal* carries 15 % (25 %) faster with a bag and the car comes 8 s (14 s) sooner. *Augie* mends the first jam (first two) alone. At 100 a photograph on the wall. **After every job one page** in this order: money, costs, split; name with the bar and what the next rank opens; goals; bond; use of the gun; "new in the city".
**The three shops.** Houses and doors exist in `Art/kit_data/district.json`; the ground in front of each was tested free and reachable on foot from the garage (boxes of the district, 0.38 m wide man).

| Shop | House | He stands, looks | Way | Open |
|---|---|---|---|---|
| **Hardware** `shop_tools` | cafe house (-68.94, -20.2) yaw 180, Canal Street south; its door lies back 0.78 m | (-66.54, -19.4), (0, -1) | 67 m | 8 to 18 |
| **Gun seller** `shop_guns` | back door of the cafe house (-67.94, -68.44), in the alley behind Cannery Street; the wall of that house has a door 1.1 x 2.3 m at x -64.94, y -56.44 | (-64.94, -55.5), (0, -1) | 105 m | 21 to 5 |
| **Scrapyard** `shop_scrap` | garage (62.94, -44.32) yaw -90, Railway Avenue east; gate 4.8 m wide, middle at y -41.32 | (61.9, -41.32), (1, 0) | 218 m, by car | 7 to 19 |

The *car wash* `shop_wash` is his own: free ground in the yard behind the garage, x -73 to -51, y 22 to 32; he stands at (-62, 27). All four are `Places()` of kind 9. A shop is a counter in the open door, not a room: the leaf open, a man behind it, his goods. No robbery of these three in this step (`Hours` gets `bRob`). Shut: `NotNow` with the hour. Wanted: "Not while the police look for you". The gun seller's page has "Try it": the gun without parts on the range at home, once each, free.
**The 17 places. Key: use (E), then arrows, Enter, Escape, Page Up and Down for pages; the controller through the same `Keys.Pick`. No new key.** While a page is open the clock stands and nothing else listens.
- `home_bench`: page Bench: gun, slot, piece; Enter fits: the GD's move, `Fitted` at 2.42 s, E or the left button cuts it short. Also drill parts and action 2.
- `home_range`: puts him in the lane; three targets at 6, 9, 12 m; hits, rounds a minute and spread on a slate, old and new fit side by side. No law, no use of the gun, rounds free. `home_lift`: car parts on and off, colour, mending after a bad job. `home_shelves`: vest, doctor's bag or ammunition crate, two gadgets (today in the board's menu). `home_masks`: mask and gloves, looks only.
- `home_table`: way, level, guns, wanted goods, bribe, start place; goals; garage steps; business. `home_safe`: dirty, clean, the tin and its risk; the pile grows in five sizes.
- `home_radio`: last night's news, music on and off. `home_bed`: sleep and save, as today. `home_dot`, `home_sal`, `home_augie`: talk about the last job (text), bond, their tricks. `home_gate`, `home_yard`: the gates for him and his car, `home_front`, `home_side`, `home_back`: the doors on foot, all as today; a sign says where each leads. **The garage grows:** 1 as it is; 2 light, stove, better bench lamp; 3 hoist and shelves; 4 radio corner, trophies; 5 everything polished, the fourth car stand. Each raises the tin (section 3). A step has its own sequence of 6 s, short 2.5 s (`EScene::HomeGrows`).
## 7. Who builds what
**Before the five begin the lead makes one commit with no change of behaviour (all tests as before):**
0. *Four guns no more:* every place in section 1 uses `size_t(EGun::Count)`; the tables of the four new guns come in; the number of the gun is handed to `FireRay`.
1. *Split:* `Profile` and its reading and writing out of `NRGameOptions.h` into `Game/NRGameProfile.h`. Buying, tricks, gadgets and what the places of the garage do out of `NRGameFlow.h` into `Game/NRGameShop.h` (a class `Shop` that `Flow` owns; `Flow::BuyGun`, `BuyTrick` and `ToggleGadget` stay and call it). Both price tables out of `NRJobTypes.h` and `NRGameFlow.h` into `Core/NRMoney.h`.
2. Empty `Core/NRParts.h` and `Core/NRClimb.h` with the types of this document, and all new names of section 9. GD: the bench is out of `NRHands.cpp` already (`NRHandsBench.cpp`); still to come, in his own commit: the pages of the shops into a new `NRScreenShop.h`, not into `NRScreenMenu.h`.

**Done on 2027-01-01. What is there and how to use it:**
- **`Core/NRGuns.h`:** eight guns. `Def(EGun)` and `GunFrom(int)` take any number, a wrong one gives the Alderman. `FireRay(Ray, Who, Body, Head, const GunDef&, EGun)`: the fifth may be a fitted copy, the sixth goes into the `Shot` cue.
- **`Core/NRParts.h`:** `EFitSlot`, `Fit` (`Kind[5]`), `Fitted` (still gives the old gun), `PartCode(gun, slot, kind)` with `PartGun`, `PartSlot`, `PartKind`, `PartReady`, `PartSays(gun, slot, kind)` with `Name`, `Plus`, `Minus` (instead of the three lists `PartNames`, `PartPlus`, `PartMinus`), `ECarPart`, `EDrillPart`, `EVest` (None, Coat, Padded, Steel), `GearShow`.
- **`Core/NRMoney.h`:** `TrickPrices`, `GunPrices` (the first four as before, so Harbor 0, Riveter 350, Longshore 500: MONEY sets those of section 3), `EGoods`, `ESplit`, `EBribe`, `EBusiness`. **`Core/NRClimb.h`:** `RankNames`, `RankFrom`, `RankOpens`, `RankOf(name)`, `GoalTexts` with the goals as `EFeat` (`EGoal` was taken: it is the sign in a job), `BondFrom`, `BondTexts`, `GiftTexts`, and `Career`: all lines of section 8 as one block, for MONEY to change, HOME to save, BOTS to play. Nothing uses it yet.
- **`JobSetup`:** `Gun2`, `Fits[2]`, `Rank`, `Vest`, `DrillParts`, `bBigBag`, `Skill[3]`, `Bribe`, `From` (`EBeginAt`). Only `Rank` (handed to `JobTune::ForRank`, which is still `For`), `Fits` and `Vest` (handed on to the state) are read. `Gun2`, and the Alderman that becomes a Riveter, are HEIST's.
- **State:** `Job::ShowGear()` fills numbers 188 to 195 for the game and the bridge alike; `Slot2` is 1 when he has a second gun, 0 when that hand is empty, and always 1 until HEIST frees the hands; `Skill`: 1 Dot, 2 Sal, 4 Augie. `Road::CarParts` and `Road::Carried` come from `Drive::CarParts` and `Drive::Pocket`: `Drive::Carried` was taken, it counts bags. `CarPic::bOwn` is there, HOME sets it.
- **`Core/NRDay.h`:** the three shops with their hours and `Hours::bRob`. The flow still tells the streets only about cafe, hotel and newsstand, because bit 3 of `Serving` is the truck. **`Core/NRScenes.h`:** `EScene::HomeGrows` plays, nobody asks for it, its eye is a first draft.
- **`Game/NRGameProfile.h`:** `Profile`, `Write`, `Read`, `Sum_`. **`Game/NRGameShop.h`:** `ENear`, `PurseShow`, `EDesk`, `EOffer`, `Offer`, `BenchShow`, `DeskShow`, class `Shop` (in `Flow`: `Store`, `Purse`, `Desk`). `Shop` never saves and never speaks itself: it sets `bKeep`, `bKeepOptions` and fills `Said`, and `Flow::Kept` does both after every call. `DeskPick`, `DeskTurn`, `DeskShut` work on an empty page. `Purse` shows the cash as clean money, rank 1, step 1.
- **Not in the split,** because it changes behaviour or needs a place on the map: the lane, the car wash, the hours of the Comet and the newsstand, the phone booth, the four places of kind 9 (all in the last section). `StoreOpen()` of the GD can ask `CityClock::Open` now.
- **New cues** are silent: three lines in `NRSoundHear.h` name them, the GD gives them a sound.

| Who | Files | Builds |
|---|---|---|
| **MONEY** | `Core/` NRMoney, NRParts, NRClimb, NRGuns; `Tests/` new money_tests, parts_tests, climb_tests | sections 3 to 6 as plain functions without a world: what a job pays and costs, the tin, buyers, prices, `Fitted`, name, goals, bond, gift |
| **HEIST** | `Core/` NRJob, NRJobTypes, NRJobPlan, NRJobPlayer, NRJobPeople, NRJobCrew, NRJobPolice, NRJobFront, NRHeist, NRGadgets, NRRoom, NRSafe, NRSenses, NRCrew, NRPolice, NRWorld, NRPawnshopMap; `Tests/` plan, heist, player, route, world, core, front, foot | fitted guns, two free slots, drill, vest, bag, skills, bribes, start places, counters for goals, the range as a gray lane |
| **STREET** | `Core/` NRDrive, NRDriveLaw, NRHunt, NRNooks, NRDay; `Tests/` hunt, drive, traffic, close, day | car parts, carried money, once a night, shops' hours and places, plates, the cafe as a hiding place |
| **HOME** | `Game/` NRGame*, NRSaveFile; `Core/` NRSave, NRScenes, NRGossip; `Trial/`; `Source/NickelRain/Tests/`; `Tests/` scene | save 3, pages (`Desk`), the 17 places, the page after a job, the flow of a night |
| **BOTS** | `Core/` NRJobTune, NRDriveTune; `Tests/` job_bot, job_sim, heist_bot, heist_sim, drive_bot, drive_sim, hunt_sim, new career_sim, run.sh | first the start with nothing (section 2), then careers and balance |
| **Lead** | `Web/bridge_job.cpp`, `trial_path.txt`, NRDistrictMap, `Game/` NRTownCars, NRShopBoxes, `Player/`, `Tools/` without setup.ps1, `Heist/`, the rest of `Docs/` | split, join, the four new places into the map from the GD's `district.py` |
| **GD** | `Game/` NRScreen*, NRHands*, NRFx*, NRPeople*, NRSound*, NRTown* without NRTownCars; `Art/`, `Content/Python/`, `Config/`, `Docs/` PC_RUN_4, pc_pictures, report/unreal.json | `Docs/PC_NEXT.md`, "Phase 4, step 2" |

Whoever needs a line in a file of another asks for it in his report; the lead puts it in. Nobody writes a number of section 3 to 6 anywhere but in the four files of MONEY in `Core/`.
## 8. The save, version 3
First line `nickelrain 3`, as long as before, so `At = 13` stays. The checksum and the three copies stay. New lines, all may be missing: `dirty`, `clean`, `carried`, `tin`, `risk`, `name`, `bond=d,s,a`, `split`, `goals=3 numbers`, `grades=12 numbers`, `own=list of gun*100+slot*10+kind`, `fit=8 groups of 5`, `used=8 numbers`, `scrap`, `things=bits` (car, drill, vest, bag), `on=bits`, `gone=gun or -1`, `home=1..5`, `business=bits`, `wanted=kind,last`, `sold=last two jobs`, `dry`, `seen=shops found`, `robbed=night,bits`, `tried=bits`.
- **Version 2** is read as before, then once: `cash` becomes clean, guns and tricks stay (also the free Harbor), name = 12 for each job played, at most 158, `home` 1. `Read` turns every negative number into 0 today: `bond` and `gone` need their own reading. **Nothing he owned gets locked.** The old game cannot read version 3; the first write of version 3 keeps the version 2 file once as `NickelRain.save.v2`. Nonsense numbers are clamped, a fit without the part is taken off, a part twice counts once. `BeginAgain` resets all but `Best`.
- Money, the tin and the roll are written in the same write as the result of the job. No page saves on its own while a job runs.
## 9. New names, all added at the end
- `EGun`: Sparrow, Courier, Doorman, Canal (4 to 7, the order of `nrh::GunNames`). `EStore`: Hardware, GunSeller, Scrapyard. `EScene`: HomeGrows.
- `EOwn` (what Who and Value mean stands beside each in `NRGameState.h`): MoneyIn (Value dollars, Who 0 dirty, 1 clean), MoneyLost, Cleaned, TinTaken, Costs, Bought (Who `EGoods`, Value number), TooDear, Locked (Value the rank), PartOff, Fitted (Who gun, Value slot*10+kind), RankUp, HalfRank, GoalDone, BondUp (Who 0 to 2), BondLow, HomeGrows, GunGone, GunBack, ShopFound, Gift, DeskOpen, DeskShut, RangeHit.
- `NR_JOB_CUES`: BribeWorks, SkillWorks (Who 0 to 2). `NR_DRIVE_CUES`: PocketFull, PocketEmpty. `EGoal`, `EFact`, `EAct` do not grow. `ENear`: Bench, Range, Lift, Shelves, Masks, Safe, Radio, Crew, Door, Hardware, GunSeller, Scrapyard, Wash.
- `Numbers`, after 188: `Fit[5]` (kinds of the gun in his hands), `Vest`, `Skill` (bits that work now), `Slot2`: 196. `Road`, after 97: `CarParts` (bits), `Carried` (dollars, from `Drive::Pocket`): 99. `Web/bridge_job.cpp` and `game_check.cpp` count along.
- `M.Game.Purse` (`PurseShow`, floats): Dirty, Clean, Carried, Tin, TinMost, TinRisk, Name, Rank, RankFrom, RankTo, Bond[3], Home, Scrap, Wanted, Business (bits: 1 car wash, 2 cafe), Goal[3], GoalDone[3].
- `M.Game.Desk`: `Kind` (`EDesk`: None, Bench, Range, Lift, Shelves, Masks, Table, Safe, Crew, Hardware, GunSeller, Scrapyard, After), `Row`, `Page`, and `Offers`: name, plus, minus, price, dirty or clean, state (Yours, On, Ready, TooDear, NeedsRank, NeedsUse, NeedsGun, NotReady) and six pairs of old and new numbers with their words. `Flow::DeskPick(row)`, `DeskTurn(+-1)`, `DeskShut()`; the bench tells `Bench.Gun, Slot, Kind, T` and stops the feet, the shot and the look. Texts: `RankNames`, `RankOpens`, `GoalTexts`, `PartSays`, `GiftTexts`, `BondTexts` beside their numbers. No new voices: the lines are text.
## 10. Proof
1. **money_tests:** every dollar has one source and one sink; the tin never over its edge without its risk; costs never into debt; 10,000 random nights leave no negative number; small robberies of one night under $230.
2. **parts_tests:** a bought part that is not fitted changes no number; fitting anywhere but at the bench is refused; every part makes at least one number better and one worse; all 3^5 fits of 8 guns stay within bounds; the Shot event names the right gun with any fit.
3. **climb_tests:** each rank opens at least one thing that works; a lost first job is rank 2; goals cannot be met twice in one job. **Save:** five real old saves (0, 1, 7, 40 jobs, one damaged) open, keep all, write version 3, open again.
4. **career_sim:** 25 jobs in the real rules, three players, beginning with nothing, half and everything: 20 careers each, `LIMITS=1`. Limits: something he feels bought after job 1; one gun complete between job 3 and 7; rank 10 between 14 and 24 for the middle career; no three jobs without something new; at most 65 % owned after five; no player stuck; no build over twice the pay of the next; the better start of the richest at most 12 points.
5. **Bots walk it:** one buys at each shop, drives home, fits, tries at the range, plays and comes home, through the keys, on 20 seeds. **Step 1's limits** (`job_sim --limits`, `hunt_sim`) hold for the player who owns nothing, with the Alderman alone.
**Decided by the lead without asking:** the prices and the 15 %; the counters in the open door instead of rooms; Dot brings the money from the safe; weaker police on easy at low rank, harder ones later; the gift; names of the ranks; tricks paid with dirty money too; only one bribe a job; buyers as "wanted tonight" (moving prices would lower the pay for good while there is one big target). **Left for step 3:** robbing these shops, disguises and what the Sparrow hides, spy tools for sale, more bribes, Meridian Bank. **Unsure:** the police shares from rank 4 on (section 2), which are guesses; whether the Longshore needs better numbers or a better test player; whether 218 m to the scrapyard is a trip or a chore.

## Added on 2027-01-01: what the PC has built before the split, and what the rules must know of it

Sources: `Docs/PC_RUN_4.md`, 2:41 to 4:12. The split takes these in; then the lane, the lift and the car wash can be shown in the normal game.

- **Shops:** the three stand (`plan.STORES` in `nr_plan.py`, `Game/NRTownStores.h`), open 8 to 18, 21 to 5 and 7 to 19. `CityClock` has `EStore::Hardware`, `GunSeller`, `Scrapyard` with the same hours now; `StoreOpen()` asks it and the numbers in `NRTownStores.h` go. At the hardware shop he can stand at about (-66.54, -19.9); the counter begins 68 cm behind the front.
- **Lane** (house frame of `hideout.py`): targets at (4.95, 19.95), (5.75, 22.95), (4.35, 25.95), each .68 wide and .1 deep, in place of "target 5, 10, 14"; the slate at (3.78, 16.7), .84 wide.
- **Car wash** (town): middle (-68.5, 27.12); six posts .24 square at x -71.4, -68.5, -65.6 and y 24.47, 29.77; a wall from x -71.4 to -65.6, y 29.84 to 29.92, 3.3 m high; pipes .07 thick at x -69.8 and -67.2, y 24.82 and 29.42; brushes .36 thick at x -71.4 and -68.5, y 24.8 and 29.44; 4.5 m free between them; roof at 3.45 m.
- **Safe:** edges of the piles in `nrt::PileOf(Dollars)`, `NRTownStores.h`. **Lift:** bits 1 tyres, 2 boot, 4 plates, 8 engine, the same order as `CarParts`.
- **The car:** `CarPic` tells his own car (a flag, or its number), so that bought parts do not show on a car he only borrows (`FitCar()` in `NRTownCars.cpp`).
- **The lamp before the bank's door:** in the loop over `segments()` of `Art/district.py` go on while `abs(lx - (C[1] - 9.5)) < 6 and abs(ly - (S[1] + 3.14)) < 1`. Then the PC builds the town again.
- **The Comet is open all night** (`StoreHours`: shut only from five to six), the newsstands as long as they can be robbed: both are quiet robberies under somebody's eyes, and need that somebody. After a robbery `bEyes` comes back after about nine seconds, as the picture shows it.
- **The phone booth:** from its open front he cannot telephone, `SmallScores` and `Hidden` measure 1.7 m to (8.9, -2.0) behind it. Measure from (8.9, -3.6) or 2.3 m.

## What the page of the counters needs (from the Game designer, 2027-01-01)

`Game/NRScreenShop.h` exists and is drawn: one page for every counter. HOME fills `M.Game.Desk`, MONEY gives the numbers. Each `Offer` must carry what `struct Goods` there holds: name, plus, minus, price, clean or dirty, state (for sale, yours, on, locked), the words of what is missing, what one press does ("Buy", "Fit it", "Take it off"), the gun for its picture, and for each of six numbers its word, the old and the new value, how many digits, and whether less is better. From the `Desk`: name of the counter, one line he says, names of the pages, page and row. The page gives back `Wish`: row, page, take, leave. By night people know the watchman by his lantern (rule of step 3).
