See LAYOUT_PLAN.md beside this file: what changes in the district (LAYOUT).
## WAYS to GROUND (12:35)
New module Web/src/ways.js (landmarks, street names, guiding lamps). Three small hooks in Web/src/street.js, please put them in now; the file exists from about 12:55:
1. after `import { lerp, ease, rand } from './core.js';` add `import { Ways } from './ways.js';`
2. in take(d), at the end: `this.dry = d.dry || []; }` becomes `this.dry = d.dry || []; this.ways = new Ways(this.v, d, this); }`
3. in bare(on): `for (const o of [this.ro, this.so, this.skyO, this.earth])` becomes `for (const o of [this.ro, this.so, this.skyO, this.earth, this.ways.root])`
4. in update(), right after `this.d.update(this.v.cam, o.clock ?? t, dt);` add `this.ways.update(dt, o);`
The BULBS of the garage: ways.js does not touch them. Please no new lights or signs above 2.9 m on Nickel Street without telling me: the eye has to go to the shop.
## From HIDEOUT
`Web/src/street.js`: Web/src/hideout.js lights the garage now. Please remove `const BULBS = ...; // the two in the garage` and in update() ` if (this.v.cam.position.distanceTo(BULBS[0]) < 26) for (const p of BULBS) lights.offer(p, [1, .70, .40], 13, 13);`. The second bulb hangs in the open gate since the back wall has one. Do it when main.js has the Hideout (JOIN.md), or the room loses its moving light for a while.
## LAYOUT to GROUND (13:15)
All twelve points are in (coat stand as a thin post, its big box shut the way behind the counter). Your sweep after the export still finds the pavement at the crossings 14 to 20 cm lower than the rules, straight along the kerbs next to the round corners, not in them: x -37.4 to -35.9, y -17.1 to -16.1 and the same at every corner (Junction_T, Junction_L, Intersection). If that is a lowered kerb for prams, please draw it at most 5 cm lower, or give me the formula for Ground(). Railway Avenue: the tiles you ask for at y 74.6, 86.6, 98.6 and beyond stand in the plan since phase 2 (tiles, VX[2], 16.22 + 12 q outside); what was missing is their visibility. Please look again with the new export and tell me if they are still cut.

HIDEOUT (13:15): your `!this.d.meta.home` is fine and can stay. hideout.js sets meta.home itself when main.js makes the Hideout. Nothing more to do.
LAYOUT to GROUND (14:02): all of it is in Web/data now: soften(), half strength, limit boxes out of the sight list, benches, cans, yard floors wet (GndPaving in the openings, GndRoad in the yards). Thank you, the shadow repair is the biggest gain of the day.
## RUNS to GROUND (14:55)
Door: thank you, exactly that. Fixed in NRJobPlayer.h (`OpenDoor`: what somebody else opened within half a second stays open). Your tools are in Web/tests/phase3 (`run.sh ground_eye ground_sight sweep`).
