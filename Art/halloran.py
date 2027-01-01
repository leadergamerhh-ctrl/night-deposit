"""Halloran Radio and Camera (phase 4, step 3): the cafe house at (26, 48.24), its front on Chandler Street. Metres, in the frame of the house: the front looks to -y, the door is at x -2.4.
An open door with a counter in it, as the hardware shop of Art/stores.py, not a room one walks into. house: what always stands there. opened, shut: what changes with the hour. The four sets that go one by one stand at the back door (point 2)."""
import math
import random
from kit import buildings as B
from nr_mesh import MATS
import stores as S
from stores import card, join
for k, c in {"TwnNavy": (None, (.014, .024, .056), .55, 0, 0), "TwnTune": (None, (.15, .105, .05), .35, 0, 0), "TwnTuneOn": (None, (1, .50, .14), .3, 0, 5)}.items(): MATS.setdefault(k, c)  # as in Art/unreal/make_town.py
T, put, M, PI = B.T, B.put, B.Mesh, math.pi
NAVY, WOOD, DARK = "TwnNavy", "BldWalnut", "BldVitro"
Y0, Y1, F, C = .31, 3.3, .052, 3.34
LAMPS = ((-2.4, 1.55), (-.2, 1.9), (2.0, 1.9), (3.9, 1.9))


def wireless(m, k, x, y, z, a=0, lit=False, s=1.0):
    """A radio set of B.radio. Only one in the window is switched on."""
    r = B.radio(k); r.mats = [("TwnTuneOn" if lit else "TwnTune") if q == "BldDial" else q for q in r.mats]; put(m, r, T(x, y, z, a, 0, 0, s))


def cam(m, x, y, z, a=0): put(m, B.camera(), T(x, y, z, a))


def bulb_tube(m, x, y, z):
    """A radio valve in its box: a cardboard cube with a stripe."""
    m.box(x - .03, x + .03, y - .03, y + .03, z, z + .11, "BldCreamInk"); m.box(x - .031, x + .031, y - .031, y + .031, z + .04, z + .07, "PaintRed", "b")


def tripod(m, x, y, z):
    """A plate camera on three legs, the sign of everybody who takes portraits."""
    for a in (90, 210, 330): u, v = math.cos(math.radians(a)), math.sin(math.radians(a)); m.tube([(x + .03 * u, y + .03 * v, z + 1.02), (x + .25 * u, y + .22 * v, z)], .012, "BldOak", 6)
    m.box(x - .07, x + .07, y - .07, y + .07, z + 1.0, z + 1.03, "Brass"); m.box(x - .14, x + .14, y + .02, y + .07, z + 1.03, z + 1.30, WOOD); m.box(x - .09, x + .09, y - .14, y - .10, z + 1.06, z + 1.25, WOOD)
    for k in range(5): q = .115 - .008 * k; m.box(x - q, x + q, y - .008 - .022 * k, y + .008 - .022 * k, z + 1.165 - q, z + 1.165 + q, DARK)
    B.turn(m, [(.042, 0), (.042, .05), (.034, .055), (.030, .04), (0, .04)], "Brass", n=18, M=T(x, y - .14, z + 1.16, 0, 90))


def mast(m, x, y, z, h):
    """A small radio mast with rings, painted on the board and standing in the window."""
    for g in (-1, 1): m.tube([(x + g * h * .16, y, z), (x, y, z + h)], .010, "BldGold", 5)
    for k in range(1, 5): w = h * .16 * (1 - k / 5.2); m.tube([(x - w, y, z + h * k / 5.2), (x + w, y, z + h * k / 5.2)], .007, "BldGold", 5)
    for r in (.10, .18, .26):
        for g in (0, 1): m.tube([(x + h * r * math.cos(g * PI + q), y, z + h + h * r * math.sin(g * PI + q)) for q in (-.6 + .2 * i for i in range(7))], .008, "BldGold", 5)


def house(clear, bare):
    q = S.shop_front(clear, bare, NAVY, NAVY, ("HALLORAN RADIO", .41, .30), "RADIOS - CAMERAS - REPAIRS"); m, r = M("radio"), random.Random(48)
    # the windows: a step with six sets, one of them playing; cameras on dark cloth
    for a, b in ((-4.6, -3.42), (-1.38, 4.6)): m.box(a, b, .15, .95, .60, .64, "BldOak", "b"); m.box(a, b, .93, .95, .05, .60, WOOD, "")
    m.box(.55, 4.45, .58, .93, .64, .94, NAVY); m.box(.52, 4.48, .55, .94, .94, .965, "BldGold", "b")
    for k, (x, n) in enumerate(((1.05, 0), (2.5, 0), (3.95, 0))): wireless(m, n, x, .75, .965, lit=k == 1)
    for x, n in ((1.05, 1), (2.5, 2), (3.95, 1)): wireless(m, n, x, .37, .64)
    for x in (1.05, 2.5, 3.95): card(m, x + .34, .30, .71, [("24.50", "39.50", "31.50")[int(x) % 3]], .22, .10, "BldCreamInk", "PaintRed", .05)
    for k in range(3): m.box(-1.25, .25, .30 + .2 * k, .50 + .2 * k, .64, .70 + .12 * k, "BldFelt"); [cam(m, -1.03 + .35 * i + .1 * (k % 2), .41 + .2 * k, .70 + .12 * k, (-12, 8, 0, 14)[i]) for i in range(4)]
    card(m, -.5, .285, .665, ["CAMERAS FROM 9 DOLLARS"], .9, .05, "BldGold", "BldInk", .034)
    tripod(m, -4.0, .58, .64); card(m, -4.28, .25, .76, ["PORTRAITS"], .48, .14, "BldCreamInk", "BldInk", .05); [bulb_tube(m, -3.62 + .075 * (k % 2), .38 + .09 * (k // 2), .64) for k in range(6)]; mast(m, .38, .60, .76, .9)
    B.inbox(m, -4.69, 4.69, Y0, Y1, F, C, "BldPlasterWarm", "BldPlasterWarm", "BldOak", "BldPlasterWarm")
    # the back wall: sets on shelves, boxes of valves between them, the cabinets below
    for k in range(6):
        x = -3.85 + 1.54 * k; m.box(x - .74, x + .74, Y1 - .46, Y1, F, .98, WOOD, "bd"); m.box(x - .76, x + .76, Y1 - .49, Y1, .98, 1.01, "BldOak", "b")
        for g in (-1, 1): m.box(x + g * .37 - .33, x + g * .37 + .33, Y1 - .475, Y1 - .46, .14, .90, NAVY, "b"); m.box(x + g * .07 - .012, x + g * .07 + .012, Y1 - .49, Y1 - .475, .48, .58, "Brass", "b")
        for z in (1.60, 2.15, 2.62): m.box(x - .74, x + .74, Y1 - .36, Y1, z, z + .03, "BldOak")
        for g in (-1, 1): m.box(x + g * .75 - .015, x + g * .75 + .015, Y1 - .36, Y1, 1.01, 2.80, WOOD)
        for z in (1.01, 1.63, 2.18):
            for g in (-1, 1):
                n = r.randrange(5)
                if n < 3: wireless(m, n if z < 2 or n else 2, x + g * .36, Y1 - .20, z, r.uniform(-8, 8))
                elif n == 3: [cam(m, x + g * .36 - .18 + .18 * i, Y1 - .22, z, r.uniform(-20, 20)) for i in range(3)]
                else: [bulb_tube(m, x + g * .36 - .24 + .07 * i, Y1 - .10 - .07 * j, z + .11 * h) for i in range(8) for j in range(2) for h in range(2)]
        [m.box(x - .66 + .19 * i, x - .50 + .19 * i, Y1 - .30, Y1 - .06, 2.65, 2.65 + r.uniform(.12, .24), r.choice(["BldCreamInk", "BldHide", "PaintRed", NAVY])) for i in range(7)]
    # the bench of the boy: a set without its back, a lamp, a meter
    m.box(.1, 1.9, 1.72, 2.25, .88, .93, "BldOak"); [m.box(x - .035, x + .035, y - .035, y + .035, F, .88, "BldOak") for x in (.18, 1.82) for y in (1.79, 2.18)]
    m.box(.72, 1.18, 1.86, 2.12, .93, .95, "BldTin"); [B.turn(m, [(.018, 0), (.024, .03), (.022, .07), (.008, .09), (0, .09)], "BldPrismDim", (.78 + .09 * i, 1.93 + .11 * (i % 2), .95), 10) for i in range(5)]
    m.box(1.38, 1.60, 1.90, 2.06, .93, 1.14, DARK); B.turn(m, [(.07, 0), (.07, .012), (0, .014)], "BldCreamInk", n=18, M=T(1.49, 1.90, 1.05, 0, 90)); m.tube([(1.44, 1.89, .97), (1.3, 1.84, .945), (1.16, 1.9, .955)], .005, "PaintRed", 5)
    m.tube([(.36, 2.12, .93), (.36, 2.12, 1.25), (.5, 2.02, 1.42)], .010, "Chrome", 6); B.turn(m, [(.03, .09), (.09, .0), (.085, .0)], NAVY, (.52, 2.0, 1.34), 14); B.ball(m, .028, (.52, 2.0, 1.36), "BldBulb", 8, 5)
    return join(q, bare(B.done(m)))


def opened():
    m, x0, x1 = M("SM_Store_Radio_Open"), -2.87, -1.83      # he can step 31 cm into the doorway: the counter begins behind that
    s = M("leaf"); B.door_leaf(s, 0, 1.16, .05, 2.42, 0, NAVY, .8, "Brass", hand=1); put(m, s, T(-2.94, .86, 0, 86))
    m.box(x0, x1, .72, 1.08, F, 1.0, WOOD, "d"); m.box(x0, x1, .68, 1.14, 1.0, 1.045, "BldOak"); m.box(x0 + .1, x1 - .1, .705, .72, .18, .88, NAVY, "b"); m.box(x0, x1, .705, .725, F, .14, DARK, "b")
    card(m, -2.35, .695, .56, ["OPEN", "9 TO 7"], .56, .34, "BldLinen", "PaintRed", .105)
    wireless(m, 1, -2.64, .92, 1.045, 8, True); m.box(-2.34, -1.92, .76, 1.02, 1.045, 1.053, "BldFelt"); cam(m, -2.20, .90, 1.053, 12); cam(m, -2.02, .88, 1.053, -14); bulb_tube(m, -2.38, 1.06, 1.045)
    for x, y in LAMPS: m.tube([(x, y, C), (x, y, 2.86)], .008, "Brass", 5); B.ball(m, .12, (x, y, 2.74), "BldGlobe", 14, 9)
    return m


def shut():
    m = M("SM_Store_Radio_Shut"); B.door_leaf(m, -2.98, -1.82, .05, 2.42, .81, NAVY, .8, "Brass", hand=1); m.box(-2.87, -1.93, .83, .84, .97, 2.30, "BldGhost", ""); card(m, -2.4, .80, 1.55, ["CLOSED", "OPEN 9 TO 7"], .74, .40, "BldLinen", "PaintRed", .10)
    for x, y in LAMPS: m.tube([(x, y, C), (x, y, 2.86)], .008, "Brass", 5); B.ball(m, .12, (x, y, 2.74), "BldLinen", 14, 9)
    return m
