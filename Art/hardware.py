"""Canal Hardware as a shop one walks into (phase 4, step 3): the cafe house at (-68.94, -20.2). Metres, in the frame of the house: the front looks to -y, the door is at x -2.4.
house: the walls, the window and everything that stays. opened, shut: what changes with the hour. till, box: the four pieces that go one by one, PIECES says where.
The boxes for the rules are Art/district.py, ROOMS, "hardware". The window and the front are those of Art/stores.py, where the shop was only a counter in the door."""
import random
from kit import buildings as B
import stores as S
from stores import card, join, tin, bucket, coil, toolbox, hammer, saw, spanner, shovel
T, put, M = B.T, B.put, B.Mesh
X0, X1, Y0, Y1, F, C = -4.69, 4.69, .31, 7.4, .052, 3.34   # the room: inner walls, floor, ceiling
BACK = (-3.1, -1.9)                                       # the way to the storeroom in the back wall
WORK = (-4.6, -.9, 7.55, 11.7)                            # the storeroom, up to the back door
WOOD, DARK = S.WOOD, "BldWalnut"
PIECES = [(-.15, 5.36, 1.045, 180, "SM_Hard_Till"), (1.62, 5.38, 1.045, 172, "SM_Hard_Box"), (2.14, 5.40, 1.045, 185, "SM_Hard_Box"), (2.70, 5.37, 1.045, 178, "SM_Hard_Box")]
LAMPS = ((-3.1, 2.6), (1.6, 2.65), (-3.1, 5.6), (1.3, 5.35))


def house(clear, bare):
    q = S.tools_front(clear, bare); m, r = M("hardware"), random.Random(11)
    S.tools_window(m, r)
    # the room: worn boards, green up to the breast, cream above
    B.reveal(m, X0, X1, F, C, Y1 - Y0, "BldPlasterWarm", Y0, False); m.face([(X0, Y0, F), (X1, Y0, F), (X1, Y1, F), (X0, Y1, F)], "BldOak"); B.wall(m, X0, X1, F, C, [(*BACK, F, 2.25)], "BldPlasterWarm", Y1)
    m.face([(X0, Y0, C), (X0, Y1, C), (X1, Y1, C), (X1, Y0, C)], "BldPlasterWarm")
    for a, b in ((X0, BACK[0] - .08), (BACK[1] + .08, X1)): m.box(a, b, Y1 - .03, Y1, F, 1.15, "PaintGreen"); m.box(a, b, Y1 - .05, Y1, 1.15, 1.20, WOOD)
    for x, s in ((X0, 1), (X1, -1)): a, b = sorted((x, x + s * .03)); m.box(a, b, Y0, Y1, F, 1.15, "PaintGreen"); a, b = sorted((x, x + s * .05)); m.box(a, b, Y0, Y1, 1.15, 1.20, WOOD)
    # the front from inside: the piers and a dark board over the windows
    for a, b in ((X0, -4.58), (-3.42, -3.18), (-1.62, -1.38), (4.58, X1)): m.box(a, b, .29, Y0 + .03, F, C, "BldPlasterWarm", "td")
    for a, b in ((-4.58, -3.42), (-1.38, 4.58)): m.box(a, b, .16, .20, 2.66, C, WOOD); m.box(a, b, .15, .30, 2.60, 2.66, WOOD)
    m.box(-3.12, -1.68, .89, .93, 2.52, C, WOOD)
    for y in (2.2, 4.1, 6.0): m.box(X0, X1, y - .07, y + .07, C - .16, C, WOOD)                     # beams, things hang from them
    # left wall: a rack of paint, lamps and buckets, its back to the wall
    s = M("rack"); L = 4.3
    for x in (0, L / 3, 2 * L / 3, L): s.box(x - .025, x + .025, 0, .42, 0, 2.35, WOOD)
    for k, z in enumerate((.12, .62, 1.08, 1.50, 1.90)):
        s.box(0, L, 0, .42, z, z + .03, WOOD); s.box(0, L, 0, .015, z + .03, z + .06, DARK, "b"); x = .14
        while x < L - .12:
            if min(abs(x - L / 3), abs(x - 2 * L / 3)) < .12: x += .12; continue
            if k == 0: bucket(s, x + .08, .22, z + .03, .95); x += .34
            elif k == 3 and r.random() < .4: B.turn(s, [(.07, 0), (.075, .03), (.05, .05), (.055, .17), (.035, .20), (.02, .26), (0, .26)], "BldGalv", (x + .02, .18, z + .03), 12); B.turn(s, [(.045, .055), (.045, .165)], "BldPrismDim", (x + .02, .18, z + .03), 10); x += .23
            elif k == 4: toolbox(s, x + .16, .2, z + .03, r.choice(["PaintRed", "BldDenim", "PaintGreen"])); x += .52
            else:
                c = r.choice(["PaintRed", "PaintGreen", "BldDenim", "BldCreamInk", "BldGold", "BldCreamInk"]); tin(s, x, .14, z + .03, c); tin(s, x + .01, .32, z + .03, c); (tin(s, x, .14, z + .22, c) if r.random() < .55 and k < 3 else None); x += .195
    card(s, L / 2, -.012, 2.19, ["PAINT AND OIL"], 1.3, .20, "PaintGreen", "BldGold", .12); put(m, s, T(X0 + .44, 1.3, F, 90))
    # right wall: long tools in a stand, a ladder, a wheelbarrow's tub full of handles
    s = M("long"); s.box(0, 3.2, .39, .42, 1.40, 1.50, WOOD); s.box(0, 3.2, .0, .04, 0, .12, WOOD); s.box(0, 3.2, .0, .42, 0, .03, DARK)
    for k in range(13):
        x = .16 + .24 * k; kind = (k * 5) % 4
        if kind == 0: shovel(s, x, .28, .05)
        else:
            s.tube([(x, .12, .03), (x, .37, 1.52)], .016, WOOD, 7)
            if kind == 1: s.box(x - .17, x + .17, .355, .38, 1.50, 1.53, "Iron"); [s.tube([(x - .15 + .05 * j, .365, 1.53), (x - .15 + .05 * j, .32, 1.62)], .005, "Iron", 4) for j in range(7)]
            elif kind == 2: B.turn(s, [(.03, 0), (.10, .02), (.13, .30), (0, .30)], "BldGold", (x, .33, 1.50), 9)
            else: s.box(x - .09, x + .09, .35, .39, 1.50, 1.68, "Iron"); s.box(x - .09, x + .09, .36, .38, 1.66, 1.70, "Chrome")
    card(s, 1.6, .405, 2.10, ["YARD AND GARDEN"], 1.5, .20, "PaintGreen", "BldGold", .12); put(m, s, T(X1 - .44, 4.55, F, -90))
    # a table in the middle with two steps, kegs of nails before the counter
    m.box(.2, 3.0, 2.25, 3.05, .70, .75, WOOD); [m.box(x - .04, x + .04, y - .04, y + .04, F, .70, WOOD) for x in (.28, 2.92) for y in (2.33, 2.97)]; m.box(.25, 2.95, 2.3, 3.0, .22, .25, WOOD); m.box(.45, 2.75, 2.48, 2.82, .75, 1.02, DARK, "d"); m.box(.42, 2.78, 2.45, 2.85, 1.02, 1.05, WOOD)
    for k in range(5): toolbox(m, .62 + .5 * k, 2.66, 1.05, ("PaintRed", "BldDenim", "PaintGreen", "PaintRed", "BldGold")[k])
    for k in range(7): [coil(m, .45 + .39 * k, y, .75, .13, ("BldLinen", "Iron", "BldGold")[(k + (y > 2.6)) % 3]) for y in ((2.36,) if k % 2 else (2.36, 2.95))]
    for k in range(6): bucket(m, .5 + .44 * k, 2.65, .25, .95)
    for k, c in enumerate(("Iron", "BldGalv", "Brass")): x = .48 + .55 * k; B.turn(m, [(.19, 0), (.225, .16), (.235, .30), (.225, .44), (.195, .58), (.175, .58), (.185, .46)], WOOD, (x, 3.62, F), 18, top=False); [B.turn(m, [(w, h), (w + .006, h + .02), (w, h + .04)], "Iron", (x, 3.62, F), 18, top=False) for w, h in ((.216, .10), (.216, .44))]; B.turn(m, [(.185, .50), (.10, .545), (0, .56)], c, (x, 3.62, F), 14); card(m, x, 3.40, .74, ["NAILS", ("2 IN", "3 IN", "4 IN")[k]], .20, .14, "BldCreamInk", "BldInk", .042)
    # the counter; behind it a hundred small drawers and a board full of tools
    m.box(-.6, 3.2, 5.06, 5.62, F, 1.0, DARK, "d"); B.rbox(m, -.66, 3.26, 5.0, 5.70, 1.0, 1.045, .012, WOOD); [m.box(-.5 + k * .74, .16 + k * .74, 5.045, 5.06, .2, .88, "PaintGreen", "b") for k in range(5)]; m.box(-.6, 3.2, 5.03, 5.06, F, .14, DARK, "b")
    S.scale(m, .52, 5.34, 1.045); m.box(.86, 1.26, 5.14, 5.44, 1.045, 1.052, "BldFelt", "d"); h = M("h"); hammer(h, 0, 0, 0); put(m, h, T(.98, 5.36, 1.07, 30, 0, 90)); B.turn(m, [(.10, 0), (.10, .30), (.03, .30)], "Paper", n=16, M=T(3.02, 5.60, 1.15, 0, 90)); card(m, 1.3, 5.04, .55, ["KEYS CUT WHILE YOU WAIT"], 1.5, .17, "BldCreamInk", "PaintRed", .075)
    a, b = BACK[1] + .2, X1 - .01; m.box(a, b, Y1 - .42, Y1, F, 1.5, DARK, "bd"); m.box(a, b, Y1 - .46, Y1, 1.5, 1.54, WOOD); m.box(a, b, Y1 - .035, Y1 - .005, 1.54, 3.1, "BldGhost", "b"); n = int((b - a - .1) / .31)
    for i in range(n):
        for j in range(5): x, z = a + .2 + i * .31, .14 + j * .27; m.box(x - .135, x + .135, Y1 - .435, Y1 - .42, z, z + .235, WOOD, "b"); m.box(x - .025, x + .025, Y1 - .45, Y1 - .435, z + .09, z + .125, "Brass", "b")
    for i in range(int((b - a - .3) / .205)):
        x, z, k = a + .2 + .205 * i, 1.78 + .62 * (i % 2), r.randrange(4)
        if k == 0: hammer(m, x, Y1 - .065, z + .05)
        elif k == 1: spanner(m, x, Y1 - .055, z, r.uniform(.22, .4))
        elif k == 2 and i % 4 == 0: saw(m, x, Y1 - .055, z + .1, .42)
        else: m.tube([(x, Y1 - .06, z), (x, Y1 - .06, z + .17)], .017, r.choice(["PaintRed", WOOD, "BldGold"]), 7); m.tube([(x, Y1 - .06, z + .17), (x, Y1 - .06, z + .4)], .006, "Chrome", 5)
    m.tube([(3.75, Y1 - .62, F), (3.83, Y1 - .44, 2.75)], .022, WOOD, 6); m.tube([(4.19, Y1 - .62, F), (4.11, Y1 - .44, 2.75)], .022, WOOD, 6); [m.tube([(3.77, Y1 - .60 + .02 * k, .35 + .3 * k), (4.17, Y1 - .60 + .02 * k, .35 + .3 * k)], .014, WOOD, 6) for k in range(8)]
    for k in range(7): coil(m, -1.1 + .78 * k, 4.1, 2.98 - .03 * (k % 2), .17, ("BldLinen", "BldGold", "Iron")[k % 3], True)
    for x, w in ((-3.9, .9), (-1.2, .8), (.4, 1.0)): bucket(m, x, 2.2, 2.72, w)
    # the way to the storeroom, and what one sees of it
    a, b = BACK; B.frame(m, a - .08, b + .08, F - .08, 2.33, .08, Y1 - .06, Y1 + .01, WOOD); B.reveal(m, a, b, F, 2.25, .15, WOOD, Y1)
    wx0, wx1, wy0, wy1 = WORK; B.inbox(m, wx0, wx1, wy0, wy1, F, 2.9, "BldPlasterWarm", "BldPlasterWarm", "BldOak", "BldPlasterWarm"); B.wall(w := M("wf"), wx0, wx1, F, 2.9, [(*BACK, F, 2.25)], "BldPlasterWarm"); put(m, w, T(0, wy0, 0)); m.f[-len(w.f):] = [f[::-1] for f in m.f[-len(w.f):]]
    for z in (.45, .95, 1.45, 1.95): m.box(wx1 - .45, wx1, 7.7, 10.6, z, z + .03, WOOD); [m.box(wx1 - .40, wx1 - .06, 7.80 + .36 * k, 8.10 + .36 * k, z + .03, z + .03 + r.uniform(.18, .34), r.choice(["BldLinen", "BldHide", WOOD, "BldCreamInk"])) for k in range(8)]
    for x0, y0, z0, h in ((-4.55, 8.3, F, .55), (-4.55, 9.1, F, .7), (-4.5, 8.4, F + .55, .5)): m.box(x0, x0 + .6, y0, y0 + .7, z0, z0 + h, WOOD); [m.box(x0 + .6, x0 + .615, y0, y0 + .7, z0 + g, z0 + g + .07, DARK, "l") for g in (.05, h - .12)]
    B.pendant(m, -2.7, 9.2, 2.9, 2.2)
    return join(q, bare(B.done(m)))


def lamps(m, glow):
    for x, y in LAMPS:
        if glow: S.shade(m, x, y, C, 2.62)
        else: B.pendant(m, x, y, C, 2.62, .22, "PaintGreen")


def opened():
    m = M("SM_Store_Hardware_Open"); s = M("leaf"); B.door_leaf(s, 0, 1.14, .05, 2.42, 0, "PaintGreen", .8, "Chrome", hand=1); put(m, s, T(-2.94, .90, 0, 86)); card(m, -1.53, -.10, 1.55, ["OPEN", "8 TO 6"], .20, .17, "BldLinen", "PaintRed", .05); lamps(m, True); B.trough(m, -1.2, 4.4, .24, 2.58, 25); return m


def shut():
    m = S.tools_shut(); m.name = "SM_Store_Hardware_Shut"; lamps(m, False); return m


def till():
    """The till of the shop: nickel, round shoulders, a drawer. Front to -y, origin under its middle."""
    m = M("SM_Hard_Till"); B.rbox(m, -.20, .20, -.17, .17, 0, .13, .012, DARK); m.box(-.17, .17, -.182, -.17, .025, .105, WOOD, "b"); m.box(-.03, .03, -.195, -.182, .055, .075, "Brass", "b")
    m.loft([[(x, y, z) for y, z in ((-.15, .13), (-.15, .20), (-.05, .34), (.13, .38), (.15, .13))] for x in (-.19, .19)], "BldGalv"); m.box(-.15, .15, .02, .12, .37, .47, "BldGalv"); m.box(-.13, .13, .012, .02, .385, .455, "BldCreamInk", "b"); B.letters(m, "1.25", 0, .008, .395, .05, "BldInk", w=.032, t=.008, dep=.004)
    for i in range(6):
        for j in range(3): B.turn(m, [(.013, 0), (.013, .012), (0, .014)], ("BldCreamInk", "BldInk", "PaintRed")[j], n=8, M=T(-.13 + .052 * i, -.137 + .035 * j, .215 + .049 * j, 0, 55))
    return m


def box():
    """A steel box with the week's money and a lock on it."""
    m = M("SM_Hard_Box"); B.rbox(m, -.17, .17, -.12, .12, 0, .15, .01, "PaintGreen"); B.rbox(m, -.176, .176, -.126, .126, .15, .18, .01, "PaintGreen"); m.tube([(-.06, 0, .18), (-.05, 0, .215), (.05, 0, .215), (.06, 0, .18)], .007, "Chrome", 6); m.box(-.03, .03, -.14, -.12, .10, .155, "Brass", "b"); m.box(-.10, .10, -.1215, -.12, .035, .08, "BldCreamInk", "b"); return m
