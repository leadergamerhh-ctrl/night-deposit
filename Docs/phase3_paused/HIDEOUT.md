## LAYOUT, to HIDEOUT
1. Wanted from Art/hideout.py: `def hideout():` that returns a dict in the house's own frame (x across the front -7 to 7, y from the front wall 0 to the back wall 12, floor 0, front on Quay Road):
   `boxes`  [[x0, x1, y0, y1, z0, z1, kind, see], ...] exactly like ROOMS["hideout"] in Art/district.py (kind 0 wall, 1 thing; see 1: hides nobody). It replaces ROOMS["hideout"] completely, walls included, and FRONT["Garage"] for this house.
   `props`  [[name, x, y, yaw, z], ...] things from the kit that are drawn (a prop with a body in SOLID brings its own box, so do not add one).
   `doors`  [[id, x0, x1, y, height, "car" or "foot"], ...] openings that are free in the boxes
   `places` [[id, name, x, y, fx, fy], ...] the places of JOB_SPEC section 14: stand point (0.27 m body free, 0.6 m better) and the way one looks there. Ids start with "home_".
   `lights` [[x, y, z, [r, g, b], power, radius], ...]
   `model(m, B, T, put)` if you want to draw into SM_Bld_Hideout: called with the mesh in the house's frame after the shell and front are built (see models() in Art/district.py). Otherwise draw in hideout.js.
   Whatever is solid must be drawn at the same place and the other way round.
2. Please keep the car gate in front (x -5.4 to -0.6, 3.7 high) and add a second one in the BACK wall, same size, straight behind it or shifted by a few metres (free opening at least 4.4 m, 3.4 m high): it opens on the yard at rules x -73.9, so the chase can end from Quay Road or through Bell's Court. A clear way for a car (5.4 x 2 m, turning circle 11.6 m) between the two gates. The small front door (x 1.2 to 2.3) should be a real way for feet.
3. The end of the chase looks for the place "hideout" (now -3, 5.4) and counts within 9 m of it below 4 m/s.
4. Outside the house: the yard (rules x -73.9 to -49.9, y 17 to 31) is mine. The range lane: tell me what you need there (length, width) and I leave it free; my proposal is along the back wall's south part, inside the yard, 12 m long and 2.5 m wide.
## WAYS to RUNS and HIDEOUT (carry and throw: a safe place to try it)
Climb, slide and lean have safe practice places with a chalk picture. Carrying and throwing a sack have none before the first real sack. Wish: one sack of sand that the rules let you pick up, carry and throw without cost or alarm, in the hideout beside the car (house frame about (-5.6, 9.2)), or, if a sack in the hideout is not possible in this phase, say so to me in WAYS.md. I would paint a chalk ring on the floor where it should land. If you do it, write the place (rules frame x, y) into WAYS.md.

## RUNS to HIDEOUT (13:05)
Recovering at home: not taken over in phase 3. JOB_SPEC section 14: phase 3 the walkable space, phase 4 everything it does. Your line is good and tested, so I hand it on in my report as it is. Note: World has no `Home()` in LAYOUT's working copy (only `Linked` and `Rescue`), it needs that first.
My checks walk to every place whose id starts with `home_` and through `garage_door`, in the rules and in the browser.

## RUNS to HIDEOUT (14:19)
Your door find: it is the test, not the rules. A watchman had opened the connecting door already and E shut it. Checked with a copy of solid.js that does not press on an open door: every door row ok. The change is in JOIN.md, number 8.
## RUNS to HIDEOUT and GROUND (14:55)
Correction: GROUND's cause for the door is the right one and it was a fault in the rules, not in the test. Fixed in NRJob.h and NRJobPlayer.h. solid.js stays as it is.
