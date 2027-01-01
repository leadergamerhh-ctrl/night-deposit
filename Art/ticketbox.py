"""The ticket box of the movie theater (phase 4, step 3): a booth of its own in the mouth of the lobby, as the picture palaces had it. Metres, in the frame of the house at (13.7, 0); he stands at y -1.2.
booth: what always stands there. opened: lamps, the drawer with the money and the tickets. shut: a blind behind the bars. The cashier stands at (0, .30) and counts at the shelf behind her, y .64."""
import math
from kit import buildings as B
from kit import props  # its ink
from nr_mesh import MATS
from stores import card
MATS.setdefault("TwnNote", (None, (.085, .115, .055), .85, 0, 0)); MATS.setdefault("TwnCopper", (None, (.36, .13, .055), .3, 1, 0))  # as in Art/unreal/make_town.py
T, put, M, PI = B.T, B.put, B.Mesh, math.pi
RED, GOLD, BLACK = "BldVitroRed", "BldGold", "BldVitro"
PLAN = ((-.56, .86), (-.56, -.02), (-.30, -.30), (.30, -.30), (.56, -.02), (.56, .86))      # the walls seen from above, from back left round the front to back right
DESK = 1.02


def out(d):
    """The same plan, d metres bigger all round."""
    return ((-.56 - d, .86), (-.56 - d, -.02 - d * .42), (-.30 - d * .42, -.30 - d), (.30 + d * .42, -.30 - d), (.56 + d, -.02 - d * .42), (.56 + d, .86))


def band(m, d, z0, z1, mat, inside=False, lids=True):
    p = out(d)
    for (ax, ay), (bx, by) in zip(p, p[1:]): f = [(ax, ay, z0), (bx, by, z0), (bx, by, z1), (ax, ay, z1)]; m.face(f[::-1] if inside else f, mat)
    if lids: m.face([(x, y, z1) for x, y in p], mat); m.face([(x, y, z0) for x, y in p][::-1], mat)


def booth():
    m = M("SM_Ticket_Booth")
    band(m, .03, .02, .14, BLACK); band(m, 0, .14, DESK - .05, RED); [band(m, .012, z, z + .018, GOLD) for z in (.20, .86)]; band(m, .05, DESK - .05, DESK, GOLD)
    for x in (-.43, .43):                                  # a gold fan on each slanting side
        for k in range(5): s = M("s"); s.box(-.006, .006, -.012, 0, 0, .42 - .05 * abs(k - 2), GOLD, "b"); put(m, s, T(x, -.155, .30, 47 * (1 if x > 0 else -1), 0, 14 * (k - 2)))
    s = M("b"); B.lightboard(s, -.27, .27, .33, .80, -.03, ("TONIGHT", .085, .735), ("THE LONG WET NIGHT", .048, .640), ("8 PM", .095, .545), ("10 PM", .095, .410)); put(m, s, T(0, -.33, 0))
    for x, y in PLAN[1:5]: m.tube([(x * .985, y * .985 + .01, DESK), (x * .985, y * .985 + .01, 2.14)], .020, "Brass", 8)   # posts, the bars of the window and the hole to speak through
    for z in (1.30, 2.06): m.tube([(x * .985, y * .985 + .01, z) for x, y in PLAN[1:5]], .010, "Brass", 6)
    for k in range(7): x = -.24 + .08 * k; m.tube([(x, -.287, 1.30), (x, -.287, 2.06)], .006, "Brass", 6) if abs(x) > .05 else [m.tube([(x, -.287, a), (x, -.287, b)], .006, "Brass", 6) for a, b in ((1.30, 1.49), (1.71, 2.06))]
    m.tube([(.11 * math.cos(2 * PI * k / 20), -.287, 1.60 + .11 * math.sin(2 * PI * k / 20)) for k in range(21)], .009, "Brass", 6)
    for x0, y0, x1, y1 in ((-.55, -.02, -.30, -.285), (.30, -.285, .55, -.02)):
        for k in (1, 2, 3): u = k / 4; m.tube([(x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, 1.30), (x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, 2.06)], .006, "Brass", 6)
    band(m, .03, 2.14, 2.46, RED); band(m, .055, 2.12, 2.155, GOLD); band(m, .055, 2.45, 2.48, GOLD); s = M("t"); B.lightboard(s, -.29, .29, 2.19, 2.42, -.03, ("TICKETS", .15, 2.305)); put(m, s, T(0, -.34, 0))
    for d, z, mt in ((.066, 2.137, "NeonRed"), (.066, 2.465, "NeonAmber")): m.tube([(x, y, z) for x, y in out(d)], .010, mt, 6)
    B.turn(m, [(.50, 0), (.50, .05), (.40, .06), (.38, .13), (.26, .15), (.24, .22), (.07, .24), (.05, .33), (0, .35)], GOLD, (0, .26, 2.48), 24)
    # inside: red cloth, a shelf behind her, a small lamp over it
    B.wall(w := M("w"), -.55, .55, .02, 2.12, [], "BldVelvet"); put(m, w, T(0, .84, 0)); [m.face(f, "BldVelvet") for f in ([(-.55, .84, 0), (-.55, .0, 0), (-.55, .0, 2.12), (-.55, .84, 2.12)][::-1], [(.55, .0, 0), (.55, .84, 0), (.55, .84, 2.12), (.55, .0, 2.12)][::-1])]
    m.face([(x, y, 2.12) for x, y in PLAN][::-1], "BldRoom"); m.box(-.52, .52, .62, .84, .98, 1.01, "BldWalnut"); m.face([(x, y, .03) for x, y in PLAN], "BldOak")
    m.face([(x, y, DESK + .002) for x, y in out(-.03)], "BldWalnut"); m.box(-.12, .12, -.34, -.24, DESK + .001, DESK + .012, "Brass")   # the desk and the worn dish for the coins
    B.ball(m, .055, (0, .74, 1.90), "BldBulb", 10, 7); B.turn(m, [(.03, .07), (.09, .0), (.085, .0), (.03, .06)], GOLD, (0, .74, 1.90), 16)
    for k, (x, t) in enumerate(((-.36, "ADULTS 50"), (.36, "CHILDREN 20"))): card(m, x, .838, 1.55, [t], .28, .085, "BldCreamInk", "BldInk", .03)
    # the old window in the wall is shut for good: a blind and a card
    m.box(2.20, 3.30, .005, .030, .92, 2.16, "BldLinen", "b"); [m.box(2.20, 3.30, .0, .006, .92 + .155 * k, .93 + .155 * k, "BldOak", "b") for k in range(1, 8)]; card(m, 2.75, -.002, 1.45, ["CLOSED", "TICKETS IN FRONT"], .62, .24, "BldCreamInk", "PaintRed", .075)
    return m


def note(m, x, y, z, a, n): s = M("n"); s.box(-.075, .075, -.033, .033, 0, .004 * n, "TwnNote"); s.box(-.012, .012, -.0335, .0335, 0, .004 * n + .0006, "BldLinen"); put(m, s, T(x, y, z, a))


def opened():
    m = M("SM_Store_Box_Open")
    # the till at the left, side on: its drawer stands open towards her
    m.box(-.47, -.19, -.22, -.03, DESK, DESK + .10, "Iron"); s = M("t"); s.box(-.13, .13, -.06, .08, 0, .20, "Brass"); [s.box(-.11 + .045 * k, -.085 + .045 * k, -.09, -.06, .03 + .04 * j, .05 + .04 * j, "BldCreamInk") for k in range(5) for j in range(3)]; s.box(-.10, .10, -.02, .06, .20, .29, "Brass"); s.box(-.085, .085, .06, .062, .215, .275, "BldBoard"); put(m, s, T(-.33, -.12, DESK + .10, 180))
    return m


def money():
    """What he takes: the notes and coins in the open drawer, and the piles on her shelf."""
    m = M("SM_Ticket_Money"); m.box(-.45, -.21, -.03, .17, DESK + .015, DESK + .02, "Iron"); [m.box(*q, DESK + .02, DESK + .07, "Iron") for q in ((-.45, -.445, -.03, .17), (-.215, -.21, -.03, .17), (-.45, -.21, .165, .17), (-.335, -.33, -.03, .17), (-.45, -.21, .07, .075))]
    note(m, -.39, .11, DESK + .022, 90, 7); note(m, -.27, .11, DESK + .022, 90, 4)
    for k in range(9): B.turn(m, [(.012, 0), (.012, .003 + .004 * (k % 3)), (0, .003 + .004 * (k % 3))], "Chrome" if k % 2 else "TwnCopper", (-.42 + .03 * (k % 5) + .05 * (k > 4), .0 + .035 * (k // 5), DESK + .021), 10)
    for k, (x, n) in enumerate(((-.16, 9), (.02, 6), (.19, 8))): note(m, x, .72, 1.011, 3 * k - 4, n)
    return m


def tickets():
    m = M("SM_Ticket_Roll"); m.box(.20, .46, -.22, -.04, DESK, DESK + .07, "BldVitroRed"); m.box(.20, .46, -.23, -.22, DESK + .01, DESK + .06, "Chrome")
    for k, c in enumerate(("PaintRed", "PaintGreen")): x = .265 + .13 * k; B.turn(m, [(.05, 0), (.05, .035), (.012, .036)], c, n=16, M=T(x + .018, -.13, DESK + .125, 90, 90)); m.box(x - .016, x + .016, -.27, -.15, DESK + .072, DESK + .074, c)
    return m


def boards(pried):
    """The boards before a newsstand after one at night; 0 is the newsstand, out to -y. pried: one is torn off below and hangs on a nail, and behind it is the dark."""
    import backdoors as bd
    import random
    m, r = M("SM_News_" + ("Pried" if pried else "Shut")), random.Random(8)
    m.box(-1.25, 1.25, -.528, -.526, 1.002, 2.30, "BldInk")
    for k in range(10):
        x = -1.116 + .248 * k; c = ("PaintGreen", "BldOak", "PaintGreen")[k % 3] if k in (3, 8) else "PaintGreen"
        if pried and k == 5: s = M("s"); s.box(-.118, .118, -.012, .012, -1.24, .03, c); bd.torn(s, 0, -1.26, -1.18, r, 1, .05, 0); put(m, s, T(x, -.60, 2.26, 0, -9, 24)); continue
        m.box(x - .119, x + .119, -.562, -.536, 1.002 + r.uniform(0, .01), 2.29, c); [B.ball(m, .008, (x + q, -.563, z), "Iron", 6, 3) for q in (-.07, .07) for z in (1.14, 2.14)]
    for z in (1.14, 2.14):
        for a, b in (((-1.24, .0), (.26, 1.24)) if pried and z < 2 else ((-1.24, 1.24),)): m.box(a, b, -.574, -.563, z - .025, z + .025, "Iron")
    if pried: s = M("s"); s.box(0, .28, -.011, 0, -.025, .025, "Iron"); put(m, s, T(0, -.563, 1.14, -38))
    m.box(.62, .70, -.60, -.574, 1.05, 1.13, "Brass"); m.tube([(.635, -.586, 1.12), (.635, -.586, 1.16), (.685, -.586, 1.16), (.685, -.586, 1.12)], .006, "Chrome", 6)
    card(m, -.62, -.577, 1.66, ["CLOSED", "BACK AT SIX"], .50, .22, "BldCreamInk", "PaintRed", .075); return m


def shut():
    m = M("SM_Store_Box_Shut")                             # a blind behind the bars, all round
    p = out(-.03)
    for (ax, ay), (bx, by) in zip(p[1:4], p[2:5]): m.face([(ax, ay + .02, DESK), (bx, by + .02, DESK), (bx, by + .02, 2.12), (ax, ay + .02, 2.12)], "BldLinen")
    card(m, 0, -.262, 1.50, ["CLOSED", "FIRST SHOW AT 8"], .46, .24, "BldCreamInk", "PaintRed", .07)
    return m
