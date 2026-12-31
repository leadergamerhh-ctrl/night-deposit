"""One piece for each kind of hiding place (ENook). The wall is at y 0, everything looks towards -y; x -1.1 to 1.1, y -1.2 to 0.
A man of 1.8 m stands at STAND behind it and walks in at the right end, from x 1.1. make_town.py -- nooks writes them."""
import random
from kit.props import PM, V, ash_can, cb, circle, canvas, hexnut, nails, pipe, prism, rad, rect, sheet, text, turn, sin, cos, pi

STAND = {"Doorway": (-.42, -.38), "Bins": (-.35, -.32), "Crates": (-.40, -.32), "Yard": (-.40, -.45), "Awning": (-.35, -.50)}


def doorway():
    """A deep porch before a house door that nobody uses. Its left storm door is shut, the right one folded in: he stands behind the left one."""
    m, G, D = PM("SM_Nook_Doorway"), "PR_WoodGreen", "PR_WoodDark"
    for s in (-1, 1):
        cb(m, s * 1.08, s * .90, -1.12, 0, .14, 2.40, G, .012); cb(m, s * 1.10, s * .86, -1.18, -1.02, 0, 2.40, G, .014); cb(m, s * 1.10, s * .84, -1.20, -1.00, 0, .26, G, .014); cb(m, s * 1.10, s * .84, -1.20, -1.00, 2.20, 2.40, G, .014)
        for z0, z1 in ((.36, 1.10), (1.24, 2.10)): cb(m, s * 1.092, s * 1.07, -.92, -.14, z0, z1, D, .01)
    cb(m, -1.10, 1.10, -1.18, 0, 2.40, 2.56, G, .014); cb(m, -1.10, 1.10, -1.20, 0, 2.56, 2.62, "PR_WoodDark", .014); m.box(-.90, .90, -1.0, 0, 2.36, 2.40, "PR_Void")
    cb(m, -1.0, 1.0, -1.16, 0, 0, .05, "Stone", .012)
    cb(m, -.48, .48, -.05, -.01, .05, 2.12, D, .008)  # the house door with its frame, two panels, a knob and a slot for letters
    for s in (-1, 1): cb(m, s * .90, s * .48, -.04, 0, .05, 2.36, "PR_RedDeep", .008); cb(m, s * .56, s * .47, -.085, 0, .05, 2.20, G, .010)
    cb(m, -.56, .56, -.085, 0, 2.12, 2.22, G, .010); m.box(-.46, .46, -.03, -.01, 2.22, 2.36, "GlassDark")
    for z0, z1 in ((.22, .92), (1.10, 1.96)): cb(m, -.36, .36, -.062, -.045, z0, z1, D, .012)
    cb(m, -.13, .13, -.068, -.05, 1.0, 1.05, "PR_Brass", .004); turn_x(m, .40, -.075, 1.02, .03)

    def leaf():  # .86 wide from its hinge at x 0, .04 thick; slats at the height of his eyes, he looks out between them
        for x0, x1, z0, z1 in ((0, .86, .06, 1.42), (0, .86, 1.92, 2.36), (0, .14, 1.42, 1.92), (.72, .86, 1.42, 1.92)): cb(m, x0, x1, -.02, .02, z0, z1, G, .006)
        for y in (-.026, .026): cb(m, .10, .76, y - .007, y + .007, .22, 1.02, D, .006)
        for k in range(7):
            with m.at(.43, 0, 1.455 + k * .072, rx=-32): cb(m, -.30, .30, -.026, .026, -.005, .005, D, .003)
        for z in (.34, 1.24, 2.08): pipe(m, [(0, -.03, z - .06), (0, -.03, z + .06)], .012, "PR_Rust", 8)
        cb(m, .79, .83, -.05, -.018, 1.02, 1.20, "PR_Brass", .006)
    with m.at(-.86, -1.05, 0): leaf()
    with m.at(.83, -1.02, 0, rz=97): leaf()
    prism(m, rect(-.16, .16, 2.44, 2.53, .008), -1.192, -1.176, "PR_Brass", .003); text(m, "17", 0, 2.452, .066, "PR_Ink", -1.1955, 0, .2, .55, .2)
    return m.done()


def turn_x(m, x, y, z, r):
    with m.at(x, y, z, rx=90): turn(m, [(r * .5, -.03), (r * .5, 0), (r, .012), (r, .03), (r * .6, .045), (.002, .05)], "PR_Brass", 16)


def bins():
    """Boards of a building site that was never finished, with dustbins before them."""
    m, q = PM("SM_Nook_Bins"), random.Random(4)
    for x in (-1.06, -.30, .50): cb(m, x - .045, x + .045, -.60, -.51, 0, 2.0, "PR_WoodDark", .008)
    for z in (.32, 1.02, 1.72): cb(m, -1.10, .55, -.625, -.595, z, z + .10, "PR_WoodDark", .006)
    x = -1.10
    while x < .50:
        if -.42 < x < -.24: x += .055  # a board is missing its neighbour: he looks out here
        w = q.uniform(.145, .19); h = q.uniform(1.93, 2.12); a = q.uniform(-.8, .8); e = min(x + w, .56)
        with m.at((x + e) / 2, -.642, 0, ry=a): cb(m, -(e - x) / 2 + .004, (e - x) / 2 - .004, -.013, .013, q.uniform(.02, .05), h, q.choice(["PR_WoodGrey", "PR_WoodGrey", "PR_Pine", "PR_WoodGreen"]), .005); nails(m, [(d, -.0135, z) for z in (.37, 1.07, 1.77) for d in (-.04, .04)], "PR_Rust")
        x = e
    for x, y, s, lid, sc in ((-.80, -.93, 1, 1, 1), (-.25, -.95, 2, 1, 1.04), (.31, -.93, 6, 0, .98), (.84, -.90, 8, 1, 1)):
        with m.at(x, y, 0, rz=q.uniform(0, 360), s=sc): ash_can(m, s, lid)
    with m.at(-.52, -.90, .20, rx=4, rz=20):  # a flat box squeezed between two of them
        cb(m, -.14, .14, -.02, .20, -.20, .42, "PR_NewsEdge", .006)
    prism(m, rect(-.98, -.36, 1.18, 1.62, 0), -.664, -.658, "PR_PrCream"); text(m, "POST NO BILLS", -.67, 1.42, .085, "PR_Ink", -.6655, 0, .2, .55, .2, .52); text(m, "HARBOR HOUSING CO.", -.67, 1.27, .05, "PR_PrRed", -.6655, 0, .2, .55, .2, .50)
    return m.done()


def box_of(m, q, x0, x1, y0, y1, z0, z1, words=None):
    """One shipping crate of pine: boards, corner posts, a slanting board on the long sides."""
    W = "PR_Pine"; X, Y, H = (x1 - x0) / 2, (y1 - y0) / 2, z1 - z0
    with m.at((x0 + x1) / 2, (y0 + y1) / 2, z0, rz=q.uniform(-1.6, 1.6)):
        m.box(-X + .035, X - .035, -Y + .035, Y - .035, .03, H - .03, "PR_Void"); n = max(3, round(H / .15)); s = (H - .03) / n
        for side in (0, 180):
            with m.at(rz=side):
                for i in range(n): cb(m, -X + q.uniform(0, .006), X - q.uniform(0, .006), -Y + .012, -Y + .034, .03 + i * s + .003, .03 + i * s + s - .003, W, .004)
                for e in (-1, 1): cb(m, e * (X - .045) - .045, e * (X - .045) + .045, -Y - .010, -Y + .012, .03, H, W, .005); nails(m, [(e * (X - .045) + d, -Y - .010, .03 + (i + .5) * s) for i in range(n) for d in (-.02, .02)])
        for side in (90, 270):
            with m.at(rz=side):
                for i in range(n): cb(m, -Y + .036, Y - .036, -X + .012, -X + .034, .03 + i * s + .003, .03 + i * s + s - .003, W, .004)
                for e in (-1, 1): cb(m, e * (Y - .08) - .04, e * (Y - .08) + .04, -X - .008, -X + .012, .03, H, W, .005)
        k = max(3, round(2 * Y / .14)); t = 2 * Y / k
        for i in range(k): cb(m, -X, X, -Y + i * t + .003, -Y + (i + 1) * t - .003, H - .012, H + .010, W, .004)
        for e in (-.6, .6): cb(m, X * e - .045, X * e + .045, -Y + .01, Y - .01, 0, .03, W, .005)
        for j, (T, h, row) in enumerate(words or []): text(m, T, 0, .03 + (n // 2 + row + .5) * s - h / 2, h, "PR_Ink" if j < 2 else "PR_PrRed", -Y + .0085, 0, .2, .55, .2, 1.5 * X)


def crates():
    """Freight that waits for a truck, two high, with a narrow way behind it."""
    m, q = PM("SM_Nook_Crates"), random.Random(11)
    box_of(m, q, -1.09, -.14, -1.18, -.66, 0, .98, [("PIER 9", .115, 0), ("KEEP DRY", .07, -1)]); box_of(m, q, -.11, .52, -1.17, -.68, 0, .92, [("TEA", .12, 0)])
    box_of(m, q, -1.07, -.46, -1.15, -.67, .99, 1.95, [("PORT", .10, 1), ("SORROW", .10, 0), ("FRAGILE", .06, -1)]); box_of(m, q, -.37, .50, -1.16, -.69, .99 - .05, 1.90, [("HALLORAN BROS", .08, 0), ("MACHINE PARTS", .06, -1)])  # between them .08 to look out
    box_of(m, q, .58, 1.09, -1.12, -.66, 0, .52, [("NAILS", .08, 0)])
    with m.at(.80, -.88, .535, rz=24): cb(m, -.17, .17, -.12, .12, 0, .20, "PR_WoodDark", .006); cb(m, -.18, .18, -.015, .015, .20, .212, "PR_Twine", .002)
    pipe(m, [(-.98, -.62, 0), (-.95, -.60, 1.3), (-.94, -.6, 2.1)], .014, "PR_Rust", 6)  # an iron bar somebody left there
    return m.done()


def yard():
    """The way into a yard: a brick wall with a stone top, a pier, and an iron gate that stands open."""
    m = PM("SM_Nook_Yard"); B, S, I = "BrickDark", "Stone", "PR_Cast"
    [m.box(a, b, -1.13, -.93, c, d, B) for a, b, c, d in ((-1.08, .06, 0, 1.52), (-1.08, .06, 1.70, 2.10), (-1.08, -.46, 1.52, 1.70), (-.22, .06, 1.52, 1.70))]; m.box(-1.08, -.88, -.93, 0, 0, 2.10, B)
    for x in (.10, .98): cb(m, x - .12, x + .12, -1.16, -.90, 0, 2.22, B, .006); cb(m, x - .12 if x > .5 else x - .15, x + .12 if x > .5 else x + .15, -1.19, -.87, 2.22, 2.31, S, .014)
    cb(m, -1.10, .0, -1.18, -.88, 2.10, 2.18, S, .014); cb(m, -1.10, -.83, -.90, 0, 2.10, 2.18, S, .014); m.box(-1.10, .0, -1.15, -.915, 0, .16, S)
    with m.at(.84, -.92, 0, rz=101):  # the leaf, .60 wide, folded into the yard
        for x in (.02, .58): cb(m, x - .018, x + .018, -.018, .018, .06, 2.0, I, .004)
        for z in (.10, 1.05, 1.92): cb(m, .02, .58, -.012, .012, z - .025, z + .025, I, .004)
        for k in range(1, 6): x = .02 + .56 * k / 6; pipe(m, [(x, 0, .10), (x, 0, 2.04)], .009, I, 6); turn(m, [(.009, 0), (.02, .02), (.002, .09)], I, 8, (x, 0, 2.03))
    with m.at(-.36, -1.135, 1.10): prism(m, rect(-.25, .25, 0, .28, .01), -.010, 0, "PR_Umbrella", .003); text(m, "NO THROUGH", 0, .165, .06, "PR_Cream", -.0130, 0, .2, .55, .2, .42); text(m, "WAY", 0, .055, .07, "PR_Cream", -.0130, 0, .2, .55, .2)
    pipe(m, [(-.70, -1.15, 2.15), (-.70, -1.17, .02)], .03, "PR_Rust", 10)
    for z in (.5, 1.75): cb(m, -.75, -.65, -1.165, -1.13, z, z + .03, I, .004)
    return m.done()


def awning():
    """A market stall, shut for the night: its cloth hangs down to the ground at the left and in front."""
    m = PM("SM_Nook_Awning"); R, C, I = "PR_CanvasGreen", "PR_CanvasCream", "PR_Cast"
    for x in (-1.05, 1.05): pipe(m, [(x, -1.08, 0), (x, -1.08, 2.12)], .020, I, 10); turn(m, [(.05, 0), (.05, .012), (.024, .03)], I, 14, (x, -1.08, 0)); pipe(m, [(x, -1.08, 2.10), (x, -.02, 2.52)], .014, I, 8); cb(m, x - .04, x + .04, -.02, 0, 2.44, 2.60, I, .005)
    cb(m, -1.10, 1.10, -.10, 0, 2.52, 2.60, "PR_WoodGreen", .01); canvas(m, 2.18, -.06, 2.54, -1.13, 2.13, 11, R, C, .20, .03)
    pipe(m, [(-1.05, -1.07, 2.09), (1.05, -1.07, 2.09)], .014, I, 8)
    pick = lambda n: (lambda u, v: R if int(u * n) % 2 == 0 else C)
    front = lambda a, b: lambda u, v: (a + (b - a) * u, -1.09 + .030 * sin(u * 33) * (.35 + v) + .012 * sin(u * 71 + 2 * v), 2.08 - 2.02 * v - .02 * sin(u * 33 + 1))
    sheet(m, front(-1.06, -.40), 36, 10, R, .006, pick=pick(3)); sheet(m, front(-.34, .42), 40, 10, C, .006, pick=lambda u, v: C if int(u * 4) % 2 == 0 else R); side = lambda u, v: (-1.065 + .026 * sin(u * 27) * (.3 + v), -1.06 + 1.03 * u, 2.10 + .36 * u * (1 - v) - 2.03 * v)
    sheet(m, side, 48, 10, C, .006, pick=pick(5))
    for i in range(9): x = -1.02 + i * .178; pipe(m, [(x + .018 * cos(t), -1.075 + .004, 2.085 + .018 * sin(t)) for t in [k * pi / 4 for k in range(8)]], .0035, "PR_Steel", 5, closed=True)
    cb(m, .46, 1.02, -1.0, -.60, .46, .50, "PR_WoodGrey", .005); [cb(m, x - .025, x + .025, y - .025, y + .025, 0, .46, "PR_WoodGrey", .005) for x in (.50, .98) for y in (-.96, -.64)]
    with m.at(.72, -.80, .50, rz=8):  # empty fruit boxes on the little table
        for k in range(2):
            z = k * .15
            for y in (-.15, .15): [cb(m, -.21, .21, y - .006, y + .006, z + a, z + a + .055, "PR_Pine", .003) for a in (.01, .075)]
            for x in (-.205, .205): cb(m, x - .008, x + .008, -.15, .15, z, z + .14, "PR_Pine", .003)
            for y in (-.09, 0, .09): cb(m, -.2, .2, y - .035, y + .035, z, z + .01, "PR_Pine", .002)
    with m.at(.72, -.985, .60): prism(m, rect(-.19, .19, 0, .20, .01), -.03, -.02, "PR_Ink", .003); text(m, "CLOSED", 0, .07, .07, "PR_PrCream", -.0325, 0, .2, .55, .2, .32)
    return m.done()


def all_of_them(): return [doorway(), bins(), crates(), yard(), awning()]
