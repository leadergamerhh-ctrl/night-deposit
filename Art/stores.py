"""The three shops of phase 4, step 2, as one sees them from the street: a hardware shop, the gun seller's back door, a scrapyard behind a gate. An open door with a counter in it, not a room one walks into.
house_*: the house with its goods, always there. *_open and *_shut: what changes with the hour. Metres, the front looks to -y.
Hardware: frame of the cafe house. Gun seller: middle of the back door, seen from the alley. Scrapyard: middle of the gate."""
import math
import random
from kit import buildings as B
from nr_mesh import MATS
MATS.setdefault("TwnRubber", (None, (.02, .02, .021), .8, 0, 0))
T, put, M, PI = B.T, B.put, B.Mesh, math.pi
STEEL, WOOD, DARK = "BldTin", "BldOak", "BldVitro"


# ---------------------------------------------------------------- goods
def hammer(m, x, y, z):
    m.tube([(x, y, z), (x, y, z + .28)], .013, WOOD, 6); m.box(x - .065, x + .055, y - .016, y + .016, z + .27, z + .31, STEEL); m.box(x + .05, x + .085, y - .007, y + .007, z + .275, z + .305, STEEL)


def spanner(m, x, y, z, h=.3):
    m.box(x - .012, x + .012, y - .007, y + .007, z, z + h, "Chrome"); m.box(x - .032, x + .032, y - .009, y + .009, z + h - .01, z + h + .025, "Chrome")
    for g in (-1, 1): m.box(x + g * .022 - .010, x + g * .022 + .010, y - .009, y + .009, z + h + .025, z + h + .06, "Chrome")


def saw(m, x, y, z, w=.5):
    B.slab(m, [(x, z), (x + w, z + .09), (x + w, z + .14), (x, z + .15)], y - .004, y + .004, "Chrome", back=True); B.frame(m, x - .11, x + .01, z + .01, z + .15, .035, y - .013, y + .013, WOOD, skip="")


def shovel(m, x, y, z):
    m.tube([(x, y, z + .3), (x, y, z + 1.3)], .016, WOOD, 6); m.box(x - .06, x + .06, y - .014, y + .014, z + 1.3, z + 1.33, WOOD); B.slab(m, [(x - .11, z + .32), (x - .11, z + .08), (x, z), (x + .11, z + .08), (x + .11, z + .32)], y - .008, y + .008, STEEL, back=True)


def tin(m, x, y, z, mat, r=.085, h=.19):
    B.turn(m, [(r, 0), (r, .01), (r - .004, .014), (r - .004, h - .014), (r, h - .01), (r, h), (r - .02, h)], STEEL, (x, y, z), 14); B.turn(m, [(r - .001, .03), (r - .001, h - .03)], mat, (x, y, z), 14, top=False)


def bucket(m, x, y, z, s=1.0):
    B.turn(m, [(.11 * s, 0), (.15 * s, .27 * s), (.157 * s, .28 * s), (.14 * s, .27 * s), (.10 * s, .02 * s), (0, .02 * s)], "BldGalv", (x, y, z), 16)


def coil(m, x, y, z, r=.16, mat="BldLinen", up=False):
    for k in range(4):
        q = r - .018 * (k % 2); P = [(q * math.cos(a * PI / 9), q * math.sin(a * PI / 9)) for a in range(19)]
        m.tube([(x + u, y - .02 - .024 * k, z + v) if up else (x + u, y + v, z + .02 + .03 * k) for u, v in P], .015, mat, 6)


def toolbox(m, x, y, z, mat="PaintRed"):
    m.box(x - .24, x + .24, y - .11, y + .11, z, z + .2, mat); m.box(x - .245, x + .245, y - .115, y + .115, z + .145, z + .155, STEEL); m.tube([(x - .1, y, z + .2), (x - .09, y, z + .25), (x + .09, y, z + .25), (x + .1, y, z + .2)], .010, STEEL, 6); m.box(x - .02, x + .02, y - .125, y - .11, z + .12, z + .17, "Brass")


def tyre(m, x, y, z, flat=True, r=.33, lean=0.0):
    A = T(x, y, z) if flat else T(x, y, z + r, 0, 90 - lean) @ T(0, 0, -.085); B.turn(m, [(r * .60, .02), (r * .78, 0), (r * .96, .02), (r, .06), (r, .11), (r * .96, .15), (r * .78, .17), (r * .60, .15), (r * .58, .085), (r * .60, .02)], "TwnRubber", n=22, M=A, top=False)


def hub(m, x, y, z, r=.19, lean=12):
    B.turn(m, [(r, 0), (r * .92, .02), (r * .6, .028), (r * .3, .05), (0, .055)], "Chrome", n=20, M=T(x, y, z, 0, 90 - lean))


def scale(m, x, y, z):
    m.box(x - .17, x + .17, y - .09, y + .09, z, z + .07, "BldVitro"); B.turn(m, [(.03, .07), (.015, .10), (.015, .32), (0, .34)], "Brass", (x, y, z), 10); m.tube([(x - .2, y, z + .30), (x, y, z + .32), (x + .2, y, z + .30)], .009, "Brass", 6)
    for g in (-1, 1): m.tube([(x + g * .2, y, z + .30), (x + g * .2, y, z + .17)], .003, "Brass", 4); B.turn(m, [(0, .15), (.07, .16), (.085, .18), (.07, .17), (0, .165)], "Brass", (x + g * .2, y, z), 14)


def long_gun(m, x, y, z, L=1.05, drum=False):
    """Lies on two pegs against a wall, muzzle to the left."""
    m.tube([(x - L * .5, y, z), (x + L * .1, y, z + .004)], .011, DARK, 7); m.box(x - L * .02, x + L * .16, y - .018, y + .018, z - .03, z + .028, DARK); m.box(x - L * .32, x - L * .05, y - .017, y + .017, z - .03, z - .002, WOOD)
    B.slab(m, [(x + L * .16, z + .02), (x + L * .5, z - .035), (x + L * .5, z - .15), (x + L * .22, z - .05), (x + L * .16, z - .03)], y - .018, y + .018, "BldWalnut", back=True)
    if drum: B.turn(m, [(0, -.03), (.085, -.03), (.085, .03), (0, .03)], DARK, n=18, M=T(x + L * .03, y, z - .11, 0, 90))
    for q in (-.3, .25): m.box(x + L * q - .008, x + L * q + .008, y - .03, y + .05, z - .07, z - .05, "Brass")


def pistol(m, x, y, z, a=0):
    """Lies flat on a counter."""
    s = M("p"); s.box(-.11, .05, -.012, .012, 0, .026, "Chrome"); s.tube([(-.16, 0, .016), (-.10, 0, .016)], .008, "Chrome", 8); B.turn(s, [(.021, 0), (.021, .034)], "Chrome", (-.02, .002, 0), 10)
    s.face([(.02, -.015, .024), (.055, -.015, .024), (.085, -.10, .024), (.045, -.105, .024)], "BldWalnut"); s.box(.03, .075, -.105, -.012, 0, .023, "BldWalnut"); put(m, s, T(x, y, z, a))


def card(m, x, y, z, rows, w, h, mat="BldLinen", ink="BldInk", size=None):
    m.box(x - w / 2, x + w / 2, y, y + .01, z - h / 2, z + h / 2, mat); n = len(rows)
    for k, t in enumerate(rows): s = min(size or h / n * .55, .88 * w / (.84 * len(t) - .2)); B.letters(m, t, x, y - .002, z + h / 2 - h * (k + .5) / n - s / 2, s, ink, w=s * .6, gap=.4, t=s * .15)


def shade(m, x, y, top, z):
    """A green enamel shade with its bulb: the lamp of a workshop."""
    m.tube([(x, y, top), (x, y, z + .16)], .008, "Iron", 5); B.turn(m, [(.04, .16), (.06, .12), (.20, .02), (.21, 0), (.19, .015), (.05, .105)], "PaintGreen", (x, y, z), 18); B.ball(m, .045, (x, y, z + .03), "BldBulb", 10, 6)


# ---------------------------------------------------------------- the hardware shop
def shop_front(clear, bare, paint, awning, title, old):
    """The cafe house without its room, in other colours and with another name. title: the letters, how high and how wide each. old: a faded line on the bricks above."""
    import bpy
    keep, B.letters = B.letters, (lambda *a, **k: 0)
    try: q = bare(B.cafe())
    finally: B.letters = keep
    me = q.data; name = lambda f: me.materials[f.material_index].name.split(".")[0]
    def wrong(f):
        c = f.calc_center_median(); return (-2.99 < c.x < -1.81 and .68 < c.y < .90 and .055 < c.z < 2.43) or (name(f) == "M_BldTile" and .3 < c.y < .9 and c.z < .1) or (.30 < c.y < 4.3 and c.z < 3.36 and abs(c.x) < 4.72 and not (-3.25 < c.x < -1.55 and c.y < .95)) or name(f) in ("M_NeonAmber", "M_NeonTeal") or (c.y < -.165 and 3.38 < c.z < 4.0 and abs(c.x - 2.02) < .4)
    clear(q, wrong)
    for a, b in (("PaintMaroon", paint), ("BldRedSeat", awning)):
        for i, m_ in enumerate(me.materials):
            if m_.name.split(".")[0] == "M_" + a: me.materials[i] = bpy.data.materials.get("M_" + b) or bpy.data.materials.new("M_" + b)
    m = M("front"); fas = 3.35
    B.letters(m, title[0], 0, -.20, fas + .15, title[1], "BldGold", w=title[2], gap=.46, t=.07, dep=.035)
    B.letters(m, old, 0, -.006, 11.02, .50, "BldGhost", w=.29, gap=.46, t=.075); return join(q, bare(B.done(m)))


def tools_front(clear, bare): return shop_front(clear, bare, "PaintGreen", "BldLeaf", ("CANAL HARDWARE", .44, .31), "TOOLS - LOCKS - ROPE")


def tools_window(m, r):
    # the window, big and small: a low stage with what is new
    for a, b in ((-4.6, -3.42), (-1.38, 4.6)): m.box(a, b, .15, .95, .60, .64, WOOD, "b"); m.box(a, b, .93, .95, .05, .60, "BldWalnut", "")
    for k in range(6): tin(m, -4.35 + .19 * (k % 3), .45 + .2 * (k // 3), .64, ("PaintRed", "PaintGreen", "BldDenim", "BldCreamInk", "PaintRed", "BldGold")[k])
    for k in range(4): tin(m, -4.25 + .19 * (k % 2), .47 + .17 * (k // 2), .835, ("BldCreamInk", "BldDenim", "PaintGreen", "PaintRed")[k])
    bucket(m, -3.68, .55, .64); shovel(m, -3.55, .84, .66)
    toolbox(m, -.98, .5, .64); toolbox(m, -.95, .5, .845, "BldDenim"); coil(m, -.35, .55, .64); coil(m, -.35, .55, .76, .145)
    for k in range(3): bucket(m, .2, .58, .64 + .075 * k, .95)
    B.turn(m, [(.14, 0), (.17, .16), (.14, .34), (.12, .34), (0, .30)], WOOD, (.72, .5, .64), 14); B.turn(m, [(.155, .05), (.16, .08)], "Iron", (.72, .5, .64), 14); B.turn(m, [(.165, .22), (.155, .26)], "Iron", (.72, .5, .64), 14)
    m.box(1.15, 1.95, .28, .78, .64, .70, "BldFelt"); [hammer(m, 1.25 + .15 * k, .5, .70) for k in range(5)]
    for k in range(4): x = 2.25 + .2 * k; B.turn(m, [(.07, 0), (.075, .03), (.05, .05), (.055, .17), (.035, .20), (.02, .26), (0, .26)], "BldGalv", (x, .5 + .1 * (k % 2), .64), 12); B.turn(m, [(.045, .055), (.045, .165)], "BldPrismDim", (x, .5 + .1 * (k % 2), .64), 12, top=False)
    m.box(3.22, 4.02, .35, .8, .64, 1.02, WOOD); card(m, 3.66, .345, .83, ["NAILS"], .6, .26, "BldCreamInk", "PaintRed", .13); toolbox(m, 3.55, .55, 1.02); coil(m, 4.28, .6, .64, .2, "Iron")
    for k in range(4): saw(m, .05 + 1.02 * k, .22, 2.16 + .02 * (k % 2), .52); m.tube([(.0 + 1.02 * k, .22, 2.3), (.0 + 1.02 * k, .22, 2.62)], .003, "Iron", 4); m.tube([(.55 + 1.02 * k, .22, 2.28), (.55 + 1.02 * k, .22, 2.62)], .003, "Iron", 4)


def tools_house(clear, bare):
    """The cafe house with another shop in it: only a counter in the door. Art/hardware.py is the same shop as a room."""
    q = tools_front(clear, bare); m, r = M("tools"), random.Random(7); tools_window(m, r)
    y0, yb = .31, 3.3; B.inbox(m, -4.69, 4.69, y0, yb, .052, 3.34, "BldPlasterWarm", "BldRoom", WOOD, "BldPlasterWarm")
    # back wall: a board full of tools over a hundred small drawers
    m.box(-4.68, 4.68, yb - .42, yb, .052, 1.5, "BldWalnut", "bd"); m.box(-4.68, 4.68, yb - .46, yb, 1.5, 1.54, WOOD, "b"); m.box(-4.68, 4.68, yb - .03, yb, 1.54, 3.0, "BldGhost", "b")
    for i in range(30):
        for j in range(5): x, z = -4.5 + i * .31, .14 + j * .27; m.box(x - .135, x + .135, yb - .435, yb - .42, z, z + .235, WOOD, "b"); m.box(x - .025, x + .025, yb - .45, yb - .435, z + .09, z + .125, "Brass", "b")
    for i in range(44):
        x, z, k = -4.45 + .205 * i, 1.72 + .62 * (i % 2), r.randrange(4)
        if k == 0: hammer(m, x, yb - .06, z + .05)
        elif k == 1: spanner(m, x, yb - .05, z, r.uniform(.22, .4))
        elif k == 2 and i % 5 == 0: saw(m, x, yb - .05, z + .1, .42)
        else: m.tube([(x, yb - .05, z), (x, yb - .05, z + .17)], .017, r.choice(["PaintRed", WOOD, "BldGold"]), 7); m.tube([(x, yb - .05, z + .17), (x, yb - .05, z + .4)], .006, "Chrome", 5)
    for x in (-3.9, 3.95): m.tube([(x - .2, yb - .55, .06), (x - .16, yb - .42, 2.7)], .022, WOOD, 6); m.tube([(x + .2, yb - .55, .06), (x + .16, yb - .42, 2.7)], .022, WOOD, 6); [m.tube([(x - .19, yb - .53 + .012 * k, .35 + .3 * k), (x + .19, yb - .53 + .012 * k, .35 + .3 * k)], .014, WOOD, 6) for k in range(8)]
    for k in range(5): coil(m, .9 + .62 * k, 3.0, 3.06 - .03 * (k % 2), .17, ("BldLinen", "BldGold", "Iron")[k % 3], True)
    for x in (.2, 2.6): m.box(x - .75, x + .75, 1.75, 2.25, .052, .95, "BldWalnut", "d"); m.box(x - .8, x + .8, 1.7, 2.3, .95, .99, WOOD); [tin(m, x - .6 + .2 * k, 1.95 + .05 * (k % 2), .99, r.choice(["PaintRed", "PaintGreen", "BldDenim", "BldCreamInk", "BldGold"])) for k in range(7)]
    return join(q, bare(B.done(m)))


def tools_open():
    m, x0, x1 = M("SM_Store_Tools_Open"), -2.87, -1.83   # he can step 31 cm into the doorway: the counter begins behind that
    s = M("leaf"); B.door_leaf(s, 0, 1.16, .05, 2.42, 0, "PaintGreen", .8, "Chrome", hand=1); put(m, s, T(-2.94, .86, 0, 86))
    m.box(x0, x1, .72, 1.08, .052, 1.0, "BldWalnut", "d"); m.box(x0, x1, .68, 1.14, 1.0, 1.045, WOOD); m.box(x0 + .1, x1 - .1, .705, .72, .18, .88, "PaintGreen", "b"); m.box(x0, x1, .705, .725, .052, .14, DARK, "b")
    card(m, -2.35, .695, .56, ["OPEN", "8 TO 6"], .56, .34, "BldLinen", "PaintRed", .105)
    scale(m, -2.60, .90, 1.045); toolbox(m, -2.08, .95, 1.045, "PaintRed"); hammer_flat = M("h"); hammer(hammer_flat, 0, 0, 0); put(m, hammer_flat, T(-2.50, .76, 1.062, 20, 0, 90)); B.turn(m, [(.045, 0), (.05, .012), (.04, .035), (.012, .05), (.008, .065), (0, .068)], "Brass", (-2.37, .84, 1.045), 14)
    for x, y in ((-2.4, 1.55), (-.3, 1.5), (1.5, 1.5), (3.3, 1.5), (-4.0, 1.5)): shade(m, x, y, 3.34, 2.62)
    return m


def tools_shut():
    m = M("SM_Store_Tools_Shut"); B.door_leaf(m, -2.98, -1.82, .05, 2.42, .81, "PaintGreen", .8, "Chrome", hand=1); m.box(-2.87, -1.93, .83, .84, .97, 2.30, "BldGhost", ""); card(m, -2.4, .80, 1.55, ["CLOSED", "OPEN 8 TO 6"], .74, .40, "BldLinen", "PaintRed", .10); return m


# ---------------------------------------------------------------- the gun seller's back door. Origin: middle of the door on the line of the back wall
def guns_room():
    m = M("guns"); B.inbox(m, -1.35, 1.35, .17, 2.3, .02, 2.55, "BldBrickSoot", "BldWalnut", WOOD, "BldTar")
    m.box(-1.35, -.50, .165, .20, .02, 2.55, "BldBrickSoot", "f"); m.box(.50, 1.35, .165, .20, .02, 2.55, "BldBrickSoot", "f")
    for z in (.42, 1.27, 1.52, 1.77, 2.02): m.box(-1.2, 1.2, 2.25, 2.3, z - .1, z - .06, WOOD, "b")
    for k, z in enumerate((1.24, 1.49, 1.74, 1.99)): long_gun(m, -.05 + .12 * (k % 2), 2.20, z, 1.1 - .1 * (k % 3), k == 1)
    for x in (-.98, .98):                                # shelves with boxes of rounds at both sides
        for z in (.5, .95, 1.4, 1.85): m.box(x - .32, x + .32, 1.5, 1.9, z, z + .025, WOOD); [m.box(x - .3 + .15 * k, x - .18 + .15 * k, 1.56, 1.72, z + .025, z + .1 + .03 * (k % 2), ("PaintRed", "BldCreamInk", "PaintGreen", "BldGold")[(k + int(z * 7)) % 4]) for k in range(4)]
    m.box(-.42, .42, .32, .76, .02, .92, WOOD)           # a crate for a counter
    for z in (.06, .36, .64, .88): m.box(-.43, .43, .305, .32, z - .05, z + .05, WOOD, "b")
    for x in (-.4, .4): m.box(x - .04, x + .04, .29, .305, .02, .92, WOOD, "b")
    m.box(-.40, .40, .34, .74, .92, .93, "BldFelt"); pistol(m, -.20, .52, .93, 20); pistol(m, .10, .60, .93, -25); m.box(.22, .34, .42, .50, .93, .985, "PaintRed"); m.box(.21, .33, .43, .51, .985, 1.03, "BldCreamInk")
    for k in range(6): B.turn(m, [(.006, 0), (.006, .022), (.004, .030), (0, .034)], "Brass", (-.02 + .022 * k, .43, .93), 7)
    # the steel door with a hole at the height of the eyes. The leaf itself never opens
    H = (-.34, .34, 1.02, 1.80); s = M("leaf"); B.wall(s, -.46, .46, .02, 2.21, [H], "BldDoorWorn"); B.reveal(s, *H, .05, "Iron"); put(m, s, T(0, .09, 0))
    for z in (.06, .55, .96, 1.86, 2.15): m.box(-.46, .46, .078, .09, z - .03, z + .03, "Iron", "b"); [B.ball(m, .012, (x, .078, z), "BldRust", 6, 3) for x in (-.42, -.21, 0, .21, .42)]
    m.box(.40, .44, .05, .09, .84, .98, "Brass"); m.tube([(.42, .05, .87), (.42, .01, .88), (.42, .01, .95), (.42, .05, .96)], .010, "Brass", 6)
    for x in (-.37, .37): m.box(x - .02, x + .02, .07, .09, 1.0, 1.82, "Iron", "b")
    return m


def guns_open():
    m = M("SM_Store_Guns_Open"); m.box(-.33, .33, -.09, .085, .985, 1.015, "Iron"); m.box(-.33, .33, -.095, -.09, .97, 1.03, "Brass"); pistol(m, -.12, .03, 1.015, 8); m.box(.12, .22, -.04, .04, 1.015, 1.06, "PaintRed")
    for x in (-.31, .31): m.tube([(x, -.08, 1.015), (x, .08, 1.30)], .005, "BldGalv", 5)
    m.tube([(.05, .95, 2.55), (.05, .95, 2.2)], .006, "Iron", 5); B.turn(m, [(.03, .07), (.10, 0), (.085, .005), (.02, .06)], "PaintRed", (.05, .95, 2.12), 14); B.ball(m, .035, (.05, .95, 2.13), "BldBulb", 8, 5)
    return m


def guns_shut():
    m = M("SM_Store_Guns_Shut"); m.box(-.345, .345, .070, .10, 1.02, 1.80, "BldDoorWorn"); B.frame(m, -.345, .345, 1.02, 1.80, .045, .060, .072, "Iron", skip=""); m.box(-.12, .12, .055, .07, 1.52, 1.58, "BldRust"); m.box(-.10, .10, .050, .056, 1.535, 1.565, DARK)
    for x in (-.27, .27): m.tube([(x - .05, .055, 1.06), (x + .05, .055, 1.06)], .016, "Iron", 7)
    return m


# ---------------------------------------------------------------- the scrapyard. Origin: middle of the gate, 4.8 m wide and 3.7 m high
def scrap_house(clear, bare, src):
    q = bare(src); me = q.data; name = lambda f: me.materials[f.material_index].name.split(".")[0]
    clear(q, lambda f: (lambda c: (-5.37 < c.x < -.63 and .10 < c.y < .27 and c.z < 3.68) or (c.y < -.108 and 4.0 < c.z < 4.58 and abs(c.x) < 6.4))(f.calc_center_median()))
    m, s = M("yard"), M("name"); s.box(-5.9, 6.3, -.112, -.108, 4.02, 4.56, "Enamel", "b"); B.frame(s, -5.86, 6.26, 4.06, 4.52, .03, -.13, -.11, "BldGold"); B.letters(s, "LOW TIDE SALVAGE", .2, -.13, 4.14, .31, "BldGold", w=.27, gap=.5, t=.055, dep=.02)
    r = random.Random(3); B.inbox(m, -3.1, 3.3, .352, 6.2, .015, 4.3, "BldBrickSoot", "BldBrickSoot", "BldTar", "Iron")
    m.box(-3.1, -2.4, .352, .40, .015, 4.3, "BldBrickSoot", "f"); m.box(2.4, 3.3, .352, .40, .015, 4.3, "BldBrickSoot", "f"); m.box(-2.4, 2.4, .352, .40, 3.7, 4.3, "BldBrickSoot", "f")
    for y in (1.9, 3.9): m.box(-3.1, 3.3, y - .08, y + .08, 4.02, 4.3, "Iron")
    # tyres in towers and a heap of everything
    for x, y, n in ((-2.72, 1.05, 6), (-2.70, 1.78, 4), (-2.05, 2.2, 7), (-2.68, 2.6, 8), (-1.3, 4.9, 5), (-.55, 5.2, 7)):
        for k in range(n): tyre(m, x + r.uniform(-.03, .03), y + r.uniform(-.03, .03), .015 + .172 * k)
    for k in range(90):                                  # the heap: a cone of pipes, plates, hubcaps
        a, d = r.uniform(0, 2 * PI), r.uniform(0, 1) ** .7; x, y, z = -1.25 + .95 * d * math.cos(a), 3.55 + .85 * d * math.sin(a), .1 + 1.05 * (1 - d); k_ = (0, 2, 1, 3, 4, 2, 1, 3, 2)[k % 9]
        if k_ == 0: hub(m, x, y, z + .12, r.uniform(.15, .2), r.uniform(10, 70))
        elif k_ == 1: u = r.uniform(0, PI); L = r.uniform(.3, .7); m.tube([(x - L * math.cos(u), y - L * math.sin(u), z), (x + L * math.cos(u), y + L * math.sin(u), z + r.uniform(-.1, .35))], r.uniform(.02, .045), r.choice(["BldRust", "BldRust", "BldGalv"]), 8)
        else: s_ = M("b"); w, h = r.uniform(.15, .42), r.uniform(.03, .18); s_.box(-w, w, -w * .6, w * .6, -h / 2, h / 2, r.choice(["BldRust", "BldRust", "PaintGreen", "BldDenim", "BldTin", "PaintRed"])); put(m, s_, T(x, y, z, r.uniform(0, 180), r.uniform(-45, 45), r.uniform(-30, 30)))
    B.turn(m, [(1.05, 0), (.8, .3), (.4, .7), (0, .9)], "Rubber", (-1.25, 3.55, .015), 11)
    # a wing and two doors of cars against the back wall, steel plates against the right one
    for k, c in enumerate(("BldDenim", "BldTin", "PaintRed")): s_ = M("d"); B.slab(s_, [(-.5, 0), (.48, 0), (.52, .75), (.36, 1.22), (-.28, 1.25), (-.5, .8)], -.03, .03, c, back=True); s_.box(-.32, .34, -.034, -.03, .78, 1.14, DARK, "b"); s_.box(.28, .44, -.05, -.03, .62, .66, "Chrome", "b"); put(m, s_, T(.75 + .55 * k, 6.0 - .12 * k, .02, 0, -8))
    for k in range(6): h = 1.9 - .17 * (k % 3); s_ = M("p"); s_.box(-.55, .55, -.008, .008, 0, h, ("BldTin", "BldRust", "BldGalv")[k % 3]); [s_.box(u - .02, u + .02, -.011, .011, v - .02, v + .02, DARK) for u in (-.45, .45) for v in (.12, h - .12)]; put(m, s_, T(2.92 - .05 * k, 2.1 + .24 * k, .02, 90, -9))
    for z in (1.5, 2.1, 2.7): m.box(-3.08, -2.72, 3.2, 5.9, z, z + .035, WOOD); [hub(m, -2.86, 3.4 + .42 * k, z + .22, .17, 4) if (k + int(z * 10)) % 3 else toolbox(m, -2.9, 3.42 + .42 * k, z + .035, "BldRust") for k in range(6)]
    # an engine on a chain
    m.tube([(1.55, 3.9, 4.05), (1.55, 3.9, 2.0)], .012, "BldGalv", 6); m.box(1.43, 1.67, 3.8, 4.0, 3.1, 3.35, "PaintRed"); m.box(1.2, 1.9, 3.68, 4.12, 1.05, 1.55, "BldRust"); m.box(1.25, 1.85, 3.74, 4.06, 1.55, 1.78, "BldGalv"); [m.tube([(1.3 + .16 * k, 3.66, 1.5), (1.3 + .16 * k, 3.5, 1.42), (1.3 + .16 * k, 3.5, 1.15)], .03, "BldRust", 7) for k in range(4)]
    m.tube([(1.3, 3.9, 1.78), (1.55, 3.9, 2.15), (1.8, 3.9, 1.78)], .012, "BldGalv", 6); B.turn(m, [(.16, 0), (.16, .06), (.03, .08)], "BldRust", n=14, M=T(1.2, 3.9, 1.25, 90, 90))
    card(m, 0.1, 6.17, 3.0, ["PLATES - TIRES - ENGINES", "CASH ONLY", "NO NAMES"], 3.6, 1.15, "BldSash", "BldCreamInk", .20)
    put(s, m, T(-3.0)); return join(q, bare(B.done(s)))


def roller(m, z0, n):
    for k in range(n): z = z0 + k * .165; m.box(-2.35, 2.35, .20 - .02 * (k % 2), .26, z, min(3.7, z + .16), STEEL)
    m.box(-2.35, 2.35, .15, .27, z0 - .02, z0 + .06, "Iron"); m.box(-.2, .2, .13, .18, z0 + .30, z0 + .36, "Brass", "b")


def scrap_open():
    m = M("SM_Store_Scrap_Open"); roller(m, 2.62, 7)
    for x in (-2.0, .05, 2.0):                           # a plank over three drums right across the gate: it stops him where the rules do
        B.turn(m, [(.27, 0), (.28, .02), (.27, .05), (.27, .41), (.285, .43), (.27, .45), (.27, .83), (.28, .86), (0, .86)], ("BldRust", "PaintGreen", "BldRust")[round(x / 2) + 1], (x, .50, .015), 18)
    m.box(-2.36, 2.36, .24, .78, .875, .93, WOOD); m.box(-.62, -.58, .235, .79, .87, .935, "Iron"); scale(m, 1.75, .5, .93); hub(m, .12, .55, .93, .17, 90); hub(m, -1.6, .5, .93, .15, 90); spanner_ = M("s"); spanner(spanner_, 0, 0, 0, .34); put(m, spanner_, T(.55, .40, .94, 30, -90)); tin(m, .95, .6, .93, "BldGold")
    card(m, 1.02, .22, .62, ["OPEN", "7 TO 7"], .8, .44, "BldCreamInk", "PaintRed", .14)
    for x, y in ((-1.2, 2.4), (1.2, 2.2), (.1, 4.6)): shade(m, x, y, 4.3, 3.15)
    return m


def scrap_shut():
    m = M("SM_Store_Scrap_Shut"); roller(m, .02, 23); card(m, 0, .165, 1.7, ["CLOSED", "OPEN 7 TO 7"], 1.1, .56, "BldCreamInk", "PaintRed", .15); return m


# ---------------------------------------------------------------- the Comet from five to six, the one hour it is shut. In the frame of the cafe house
UNLIT = {"BldGlobe": "BldChina", "BldShadeGlow": "BldChina", "BldBulb": "BldChina", "BldTube": "BldChina", "BldPrism": "BldVitro", "BldPrismDim": "BldVitro", "BldWallLit": "BldWalnut", "BldBlindLit": "BldGhost", "NeonTeal": "BldGalv", "NeonAmber": "BldGalv"}


def chair():
    m = M("ch"); m.box(-.20, .20, -.20, .20, .43, .46, "PaintMaroon")
    for x in (-.17, .17): m.tube([(x, -.17, 0), (x, -.17, .43)], .014, "Chrome", 7); m.tube([(x, .19, 0), (x, .18, .46), (x, .23, .86)], .014, "Chrome", 7); m.tube([(x, -.17, .16), (x, .19, .16)], .009, "Chrome", 5)
    m.box(-.18, .18, .20, .235, .64, .84, "PaintMaroon"); return m


def comet_shut():
    """Two chairs upside down on the table, a lamp at the till, a card in the window, a mop in its bucket."""
    m = M("SM_Store_Comet_Shut"); c = chair()
    for x, a in ((-4.36, 8), (-3.90, 176)): put(m, c, T(x, 1.80, .785 + .46, a, 0, 180))
    card(m, -.98, .10, 1.62, ["CLOSED", "FIVE TO SIX"], .64, .34, "BldCreamInk", "PaintRed", .088); m.tube([(-1.27, .105, 1.79), (-.98, .105, 1.96), (-.69, .105, 1.79)], .004, "BldGalv", 4)
    B.turn(m, [(.07, 0), (.072, .012), (.02, .022), (.010, .03), (.010, .20)], "Brass", (.10, 2.36, 1.05), 16); B.turn(m, [(.03, .255), (.085, .175), (.080, .173), (.028, .245)], "PaintGreen", (.10, 2.36, 1.05), 18); B.ball(m, .026, (.10, 2.36, 1.235), "BldBulb", 10, 6)
    bucket(m, 4.47, .52, .055); m.tube([(4.47, .54, .12), (4.64, .74, 1.42)], .013, WOOD, 6); B.turn(m, [(.02, .30), (.07, .22), (.10, .12), (0, .10)], "BldLinen", (4.47, .52, .055), 9)
    return m


def join(a, b):
    import bpy
    bpy.ops.object.select_all(action="DESELECT"); [o.select_set(True) for o in (a, b)]; bpy.context.view_layer.objects.active = a
    b.data.uv_layers[0].name = a.data.uv_layers[0].name; bpy.ops.object.join(); return a
