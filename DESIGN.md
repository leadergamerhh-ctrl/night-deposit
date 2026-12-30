# NIGHT DEPOSIT: design page, version 2

**Hook:** four masked thieves rob a rainy city that remembers how they work. Go loud through the front door twice, and the third shop has a steel shutter and a sergeant waiting.

**What players tell a friend:** "We were four minutes into the drill when the lineman cut the power. Sal held the door, I carried the silver to the car, and the next morning the paper knew about the drill."

## Core loop
- **10 seconds:** hold an angle, drop a patrolman, move a bag, shout an order, fix the drill.
- **5 minutes:** look around, mask up, get in, open the safe, hold out against a wave, load the car.
- **Session:** drive the district, pick a job or a small score, rob it, shake off the police, get paid, buy a gun or a trick, read what the city learned.

## Pillars
1. **The plan and the panic:** quiet play is rewarded, and going loud is a different good game, not a failure.
2. **The crew:** three people who fight, carry, revive and talk. You never feel alone or in their way.
3. **The city remembers:** what witnesses saw changes the next job, and the player can interfere.

## World
Port Sorrow, autumn 1952. Wren Calloway, a safecracker framed for a killing, puts together a crew to rob the five vaults that hold pages of the ledger naming who did it. Forces: private guards, the bought police, and the Meridian Bank behind both. Dry, tense, a little funny.

| Crew | Mask (free gifts of Harbor Week 1952, printed card with elastic string) | Good at |
|---|---|---|
| Wren Calloway (you) | The Heron, bird of Heron Air | Safes, gadgets |
| Dot Vance | The Moon, star of the Moonlight Drive-In | Marksman, spots threats first |
| Sal Pruitt | The Furnace, smiling oil heater of Hearthmate | Tough, carries heavy bags without slowing down |
| Augie Bell | The Clock, kitchen clock of Sorrow Electric | Fixes the drill, drives |

## The district as a graph
The rules frame is metres, x east, y north, the shop's front wall at y 0. `Art/district.py` lays it out, `Tests/world_tests.cpp` walks and drives every line below. The names are the ids in `Places()`.

**Streets.** East and west: Cannery Street (y -78), Canal Street (y -10), Chandler Street (y 58). North and south: Quay Road (x -96), Union Avenue (-28), Railway Avenue (53, under the elevated railway), Foundry Road (109). Every long view ends at something to steer by: Ferry House with its lit clock (west end of Canal Street, the way home), three chimneys of Sorrow Electric (east end), the mast of Radio Sorrow (north end of Union Avenue), the crane of Pier 9 (south end). The Meridian Bank stands higher than all houses on Lantern Square. A red neon tower means: the shop is next door. Where nothing of that is in sight, a board helps: "Moreau's, at the next corner" on Union and Railway Avenue north of Cannery Street, and street names with a hand at the end of the Cut and on two dark walls of the loading yard. Two lit Moreau's boards with a pointing hand hang high on Quay Road at Cannery Street and across the mouth of the alley on Union Avenue, and more of them on Foundry Road at Cannery Street and Chandler Street. Red boards lead to the shop, green ones and teal bells lead home, cream ones name a street.

| Area | What it is for | Joined to |
|---|---|---|
| Canal Street, `pawnshop` | Look, front door, street fight, getaway car on the street | The walkway, the Cut opposite, Bell's Court, both avenues |
| Walkway, east of the shop | The quiet way from the street to the back; first crate to climb | Canal Street, the alley, the ladder to the roof |
| Alley, `alley` | Back door, second getaway car, the waves' second side | Walkway, `yard`, Union Avenue, Railway Avenue |
| Loading yard, `yard`, `truck` | Room to give way from the alley, a small score | The alley and the alley to the north |
| The Cut, `cut` | Shortcut south through the houses, by car and on foot; a rug rack to slide under | Canal Street, the lane south of it |
| Bell's Court, `court` | Shortcut for the drive home, off Canal Street | Canal Street, the alley; on foot also the yard behind the garage |
| Yard behind the garage, `back_gate`, `home_range` | Second way into the hideout; shooting lane | By car the alley to the north, on foot Bell's Court too |
| Hideout, `hideout`, `home_...` | Home: plan, kit, masks, safe, bed, radio, car lift | Quay Road (`garage_door`, front door), the yard (gate, back door), the alley (side door) |
| Lantern Square, `square` | A quiet place to look at the bank; the bank job later | Canal Street, Railway Avenue, the lane south |
| Six blocks of alleys and yards | Ways round, places to lose the police | Two streets each, and one another through every yard |

```
 Quay Road          Union Avenue                                Railway Avenue        Foundry Road
    |                    |                                            |                    |
 HIDEOUT == yard         |            north alley ---- yard           |                    |
    |         |          |                              |             |                    |
    |--- alley+----------+------- ALLEY ---+------------+-------------+------ alley -------|
    |         |          |          |      |                          |                    |
    |    Bell's Court    |        SHOP  walkway     hotel   cafe      |                    |
    |         |          |          |      |                          |                    |
 Ferry House ------------+------- CANAL STREET ---------+-------------+--------------------- Sorrow Electric
                         |                              |             |  Lantern Square, BANK
                         |                           the Cut          |        |
                         +------------ lane ------------+-------------+--------+-----------
```

**Four ways into the shop.** Each has a lock and a price.

| Way | Lock | Good | Price |
|---|---|---|---|
| Street door | Shutter and lock, or the open hours | Nearest to the counter and the car on the street | Everybody sees it |
| Back door | Lock, in the alley | Nearest to the safe, the second car | The night watch passes, waves come from both ends |
| Skylight | The ladder in the walkway | From above, unseen from the street | Slow with a bag, one can be seen on the ladder |
| Cellar grate | The grate in the pavement in front | Under the room | It is on the street, in the light |

**Locks of the district.** The shop's shutter and doors belong to the job. Both gates and all three small doors of the garage stand open. The bank's front, night safe and delivery door (`bank_front`, `bank_side`, `bank_back`), the till of the Caper (`cafe_till`) and the desk of Hotel Lantern (`hotel_desk`) are places for later jobs: one can stand there, nothing opens yet. The bank has three sides with three ways in, the hotel and the cafe lie wall to wall, so a door between them can be a later lock.

**Goals.** 0 the shop, 1 the hideout, 2 four small scores, 3 two police call boxes, 4 five secrets, 5 marks on the way, 6 the bank, 7 where one of the crew waits, 8 things in the garage. No street and no alley is a dead end. Two places are, on purpose: the shooting lane, and the rooms of the hotel and the cafe with one door each.

**Ways home by car.** From the street: Canal Street and Quay Road, wide, fast and seen by everybody, 138 m; or Bell's Court and the alley, narrow, 130 m; or up Union Avenue and through the northern alley and the yard, 118 m. From the alley: straight on through the next alley to Quay Road, or the northern alley, the yard and the back gate, 101 m with hardly any street; or Union Avenue and Canal Street, 157 m. With one way blocked there is always another. A dumpster and crates let feet but no car from Bell's Court into the yard, so nobody drives home in one straight line. Home counts when the whole car stands inside, so the gate stays free. The garage counts only for a car that nobody is following, so the short ways are for whoever has already lost them.

**How hard it presses, from 1 to 10.**

| Part | Where | Press | What the place does |
|---|---|---|---|
| Look | Canal Street, walkway | 2 | Open views, lamps lead to the shop and round it |
| In | Shop | 4 | Small rooms, one thing at a time |
| Loud, first wave | Shop and street | 7 | Cover every few metres, police start 21 to 75 m away |
| Between waves | Shop, alley | 4 | The walkway and the yard to breathe, reload, carry |
| Last wave with the bags | Alley or street | 9 | Police from both ends, marksmen in the windows opposite |
| Chase | Streets, alleys | 8, then 5 | Wide roads for speed, narrow turns to get out of sight |
| Home | Hideout | 1 | A closed yard, warm light, no enemies |

**Measures.** Main ways on foot leave at least 1.1 m. On the street, in the alley, the yard and the Cut cover is never more than 7 m away and 2.5 m on average. A back lane has room for the truck, no turn is tighter than 5.9 m in radius, the measured cars turn on 11.6 m across. No pocket holds a person who cannot walk or climb out, and `World::Rescue()` finds the way back for anybody who ends up outside the town.

## Police
| Type | First seen | What it asks of the player |
|---|---|---|
| Patrolman, revolver | At once | Basic target; shouts before shooting |
| Riot officer, pump shotgun, steel helmet | Wave 1 | Do not let him come close |
| Bulldog, steel breastplate, submachine gun | Wave 4 | Flank him, or hit the head and the back |
| Gasser, tear gas and a tank on his back | Wave 2 | Move out of the cloud, or shoot the tank |
| Lineman, wire cutters | Any wave while the drill runs | Cuts the power, so the drill stops. Kill him or throw the fuse lever |
| Marksman, across the street, scope glint | Wave 3 | Stay out of the window line, or let Dot take him |

## Art
| Use | Hex |
|---|---|
| Night | `#0A1220` |
| Wet stone | `#2B333D` |
| Sodium amber | `#FFB057` |
| Teal neon, sparingly | `#2FBFB8` |
| Signal red: danger and goals only | `#D3202A` |

Tall verticals, stepped Deco shapes, wet reflective ground under matte walls. One warm focal light per scene against cool ambient. 1950s signs: chrome, enamel, neon, early television sets in shop windows.

## Sound
Quiet: brushed drums, upright bass, muted trumpet, vibraphone. Loud: the same theme as a driving big band with tom-toms and brass stabs. Rain on tin, glass and cloth; distant trains. **When the rain stops, you can be heard.**

## The climb
From nobodies to the crew the city whispers about: ten ranks of name, cash and upgrades, a garage that grows in five steps, a bond with each crew member, police and streets that answer. Every session moves something, and the next step is always in sight. Details: `Docs/JOB_SPEC.md` sections 13 to 15.

## Budget for each frame (16.7 ms at 1080p, hardware to be confirmed on the owner's PC)
Rules and AI 2 ms, animation 2 ms, physics and cars 1 ms, drawing 10 ms, spare 1.7 ms.

## Genre module: heist shooter (written for this game, as the guide asks)
The plan is visible before it is needed. Every obstacle has a quiet and a loud answer. Loud pressure comes in waves with room to breathe between them. Objectives pull the crew apart, threats push it together. Greed is the player's own choice: the minimum is easy, the last bag is dangerous. Escape is part of the job.

## Scope (number = pillar served)
- **Areas:** first district blocks (3), pawnshop job (1, 2), hideout garage Bell and Son, a place to walk around in, upgrade and plan (2, 3). Later: jazz club, museum, police evidence room, Meridian Bank
- **Opponents:** watchmen (1, 3), six kinds of police (1, 2), squad cars in pursuit (1)
- **Abilities:** four guns (1), eight gadgets (1), safe by hand or by drill (1), shouting, tying and trading hostages (1), crew orders (2), driving (1)
- **Items:** loot bags (1), ledger page (3), newspapers (3), one currency, cash in 1952 dollars (2, 3), parts for four guns, upgrades for car, drill, vest and crew, tricks to buy (1, 2)
- **Events:** rain stops (3), blackout (1), passing train covers noise (1), police sweep (3), rival crew leaves the shop in a hurry (3)
- **Later, only if the owner asks:** online co-op for four
