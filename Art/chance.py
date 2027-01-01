"""Small things that happen in the street (phase 4, step 3, point 13). Metres, cars drive to +x, 0 is the ground under their middle.
stalled: the sedan with its hood open and a motor under it. tow: the delivery truck's cab with a crane behind it, 6.3 m with the hook. crate: as it falls; burst: as it lies there. purse: open on the pavement."""
import math
import random
import numpy as np
from kit import buildings as B
from kit import vehicles as V
import nr_mesh
from stores import card
T, put, M, PI = B.T, B.put, B.Mesh, math.pi
nr_mesh.MATS.setdefault("TwnBeacon", (None, (1.0, .36, .04), .2, 0, 6))
for _n, _c in (("TwnKraft", (.245, .140, .062)), ("TwnKraftDark", (.190, .105, .045)), ("TwnTwine", (.46, .36, .20))): nr_mesh.MATS.setdefault(_n, (None, _c, .85, 0, 0))
nr_mesh.MATS.setdefault("TwnStraw", (None, (.50, .36, .12), .9, 0, 0))
nr_mesh.MATS.setdefault("TwnPine", ("Wood", (7, 12.5, 16), 1, 0, 0))
BAY = (1.0, 2.14, .66)        # the opening: from, to (along the car), and how far to the side on the shape of the body


def stalled():
    u0, u1, v1 = BAY; A, *_ = V.sedan_shapes(); bay = V.dense(V.rounded([(u0, -.02), (u0, v1), (u1 - .05, v1 - .03), (u1, -.02)], [0, .05, .06, 0]), .08)
    b = V.sedan_body("t", bay=bay); V.fittings(b); D = "VhChassis"
    # the lid: the same piece of the body, turned up round its back edge
    lid = V.VMesh("lid"); mk = lid.mark(); U, W = np.linspace(u0, u1, 11), np.linspace(0, v1 - .01, 8); uv = np.array([(u, w) for u in U for w in W]); P, N, *_ = V.frame(A, uv); n = len(W)
    F = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(len(U) - 1) for j in range(n - 1)]; lid.add(P, N, F, "body"); lid.add(P - N * .020, -N, F, D)
    rim = [i * n + n - 1 for i in range(len(U))]; lid.add(np.vstack([P[rim], P[rim] - N[rim] * .020]), np.repeat([[0, 1., -.3]], 2 * len(rim), 0), [(k, k + 1, len(rim) + k + 1, len(rim) + k) for k in range(len(rim) - 1)], "body")
    end = list(range((len(U) - 1) * n, len(U) * n)); lid.add(np.vstack([P[end], P[end] - N[end] * .020]), np.repeat([[1., 0, 0]], 2 * n, 0), [(k, k + 1, n + k + 1, n + k) for k in range(n - 1)], "body")
    for x in (1.28, 1.62, 1.95): q = V.frame(A, np.array([(x, w) for w in W])); lid.sweep(q[0] - q[1] * .022, -q[1], [(-.022, 0), (-.014, .016), (.014, .016), (.022, 0)], D)     # ribs under it
    lid.mirror(mk); h = A(np.array([u0]), np.array([0.]))[0]; a = math.radians(47); c, s = math.cos(a), math.sin(a); turn = lambda p, o: (o[0] + (p[0] - o[0]) * c - (p[2] - o[2]) * s, p[1], o[2] + (p[0] - o[0]) * s + (p[2] - o[2]) * c)
    lid.v = [turn(p, h) for p in lid.v]; lid.nm = {k: [turn(q, (0, 0, 0)) for q in r] for k, r in lid.nm.items()}; b.merge(lid)
    b.rod([(1.72, -.46, .88), turn((1.72, -.40, .93), h)], .006, "VhSteel", 6)
    # under it: the wall to the seats, two sides, the motor
    b.rbox(.97, 1.01, -.56, .56, .40, .99, D, .004); [b.skin([[(x, s * (y + t), z) for t, z in ((0, .36), (0, zt), (.012, zt), (.012, .36))] for x, y, zt in ((1.0, .60, .97), (1.5, .48, .93), (2.0, .385, .90), (2.20, .30, .86))], D) for s in (-1, 1)]; b.rbox(1.0, 2.20, -.56, .56, .33, .35, D, .004)
    b.rbox(1.22, 1.82, -.15, .15, .36, .70, "VhGreen", .02); b.rbox(1.20, 1.84, -.115, .115, .70, .765, "VhSteel", .018); b.rbox(1.26, 1.78, -.075, .075, .765, .795, "VhGreen", .014)     # block, head, cover
    for k in range(6): b.rod([(1.29 + .092 * k, .10, .765), (1.29 + .092 * k, .10, .80)], .010, "VhCream", 8); b.rod([(1.29 + .092 * k, .10, .80), (1.29 + .092 * k, .17, .83), (1.52, .24, .76)], .0045, "VhRubber", 5)
    b.rev([(0, -.02), (.045, -.02), (.045, .05), (.030, .065), (0, .068)], "VhBlack", (1.52, .25, .72), (0, 0, 1), 16)
    b.rod([(1.50, -.16, .72), (1.50, -.24, .74), (1.50, -.26, .82)], .030, "VhSteel", 10); b.rev([(.05, -.01), (.135, 0), (.145, .03), (.135, .065), (.04, .075), (0, .075)], "VhBlack", (1.50, -.26, .83), (0, 0, 1), 24); b.rev([(.018, .07), (.018, .09), (0, .094)], "VhChrome", (1.50, -.26, .83), (0, 0, 1), 10)
    b.rbox(2.02, 2.09, -.30, .30, .40, .82, "VhBlack", .012); b.rbox(2.00, 2.11, -.31, .31, .81, .86, "VhSteel", .014); b.rev([(.035, 0), (.035, .02), (0, .026)], "VhChrome", (2.05, 0, .86), (0, 0, 1), 14); b.rod([(2.02, .10, .83), (1.95, .09, .83), (1.84, .05, .77)], .026, "VhRubber", 9)
    for k in range(4): a_ = k * PI / 2 + .5; b.rod([(1.93, 0, .60), (1.93, .17 * math.cos(a_), .60 + .17 * math.sin(a_))], .022, "VhSteel", 5, scale=[.5, 1.2])
    b.rbox(1.07, 1.24, .27, .50, .52, .72, "VhBlack", .010); [b.rev([(.014, 0), (.011, .022), (0, .024)], "VhSteel", (1.155, y, .72), (0, 0, 1), 8) for y in (.32, .45)]; b.rod([(1.155, .32, .74), (1.12, .10, .80), (1.02, .05, .78)], .008, "VhRubber", 6)
    b.rbox(1.10, 1.30, -.50, -.36, .62, .78, "VhSteel", .03)
    paint = {k: "VhGreen" for k in ("body", "door", "roof", "fender", "dash")}
    return V.remapped("SM_Ch_Stalled", b, paint, None, V.wheel("SM_Wheel_Sedan"))


def tow():
    """Everything of the laundry's box goes: what lies behind the cab and above its frame."""
    _, body, front, back = V.trucks(); m = V.VMesh("bed"); I, W = "VhIronwork", "VhChassis"
    half = [(0, .64), (.69, .64), (.79, .75), (.81, .87), (.82, 1.10), (.81, 1.21), (.76, 1.29), (.74, 1.44), (.72, 1.54), (.69, 1.68), (.65, 1.80), (.60, 1.89), (.56, 1.96), (.50, 2.03), (.42, 2.09), (.30, 2.13), (.15, 2.15), (0, 2.15)]
    out = half + [(-y, z) for y, z in half[-2:0:-1]]; win = V.rounded([(-.40, 1.52), (.40, 1.52), (.36, 1.86), (-.36, 1.86)], .06); mid = (0, 1.69)
    def ray(poly, a):                                                    # how far the outline is from the middle of the window
        d, best = (math.cos(a), math.sin(a)), 0
        for (y0, z0), (y1, z1) in zip(poly, list(poly[1:]) + [poly[0]]):
            ey, ez, k = y1 - y0, z1 - z0, 0; k = d[0] * ez - d[1] * ey
            if abs(k) < 1e-9: continue
            t, s_ = ((y0 - mid[0]) * ez - (z0 - mid[1]) * ey) / k, ((y0 - mid[0]) * d[1] - (z0 - mid[1]) * d[0]) / k
            if t > 0 and -1e-6 <= s_ <= 1 + 1e-6: best = max(best, t)
        return mid[0] + d[0] * best, mid[1] + d[1] * best
    al = sorted([2 * PI * k / 72 for k in range(72)] + [math.atan2(z - mid[1], y - mid[0]) % (2 * PI) for y, z in out]); O, W_ = [ray(out, a) for a in al], [ray([tuple(p) for p in win], a) for a in al]; n = len(al)   # the cab is closed at the back, with a window
    for x, s_ in ((-.235, -1), (-.205, 1)): m.add([(x, y, z) for y, z in O] + [(x, y, z) for y, z in W_], [(s_, 0, 0)] * 2 * n, [(k, (k + 1) % n, n + (k + 1) % n, n + k) for k in range(n)], "VhMaroon")
    m.add([(x, y, z) for x in (-.235, -.205) for y, z in O], [(0, (y - mid[0]) / 1, (z - mid[1]) / 1) for _ in (0, 1) for y, z in O], [(k, (k + 1) % n, n + (k + 1) % n, n + k) for k in range(n)], "VhMaroon")
    m.rod([(-.237, y, z) for y, z in W_] + [(-.237,) + W_[0]], .012, "VhRubber", 6); m.add([(-.222, y, z) for y, z in W_], [(-1, 0, 0)] * n, [tuple(range(n))], "VhGlass", False)
    m.rbox(-2.96, -.30, -.98, .98, .665, .715, "VhBlack", .006)
    for s in (-1, 1):
        m.rbox(-1.12, -.34, min(s * .66, s * .97), max(s * .66, s * .97), .715, 1.06, "VhMaroon", .012); m.rbox(-1.02, -.44, min(s * .972, s * .982), max(s * .972, s * .982), .77, 1.01, "VhMaroon", .004); m.rbox(-.76, -.70, min(s * .98, s * .995), max(s * .98, s * .995), .88, .91, "VhChrome", .003)   # lockers for the tools
        A = np.linspace(0, PI, 15); ring = lambda r: [(-1.72 + r * math.cos(a), .42 + r * math.sin(a)) for a in A]; o, i = ring(.52), ring(.50); y0, y1 = sorted((s * .70, s * 1.06))
        for r, sg in ((o, 1), (i, -1)): m.add([(x, y, z) for x, z in r for y in (y0, y1)], [(sg * math.cos(a), 0, sg * math.sin(a)) for a in A for _ in (0, 1)], [(2 * k, 2 * k + 1, 2 * k + 3, 2 * k + 2) for k in range(14)], "VhBlack")
        m.add([(x, s * 1.06, z) for x, z in o] + [(x, s * 1.06, z) for x, z in i], [(0, s, 0)] * 30, [(k, k + 1, 16 + k, 15 + k) for k in range(14)], "VhBlack")
        # the crane: a boom of two beams, two posts under it, two stays
        m.rod([(-.62, s * .40, .74), (-3.12, s * .05, 2.02)], .040, "VhAmber", 8); m.rod([(-2.12, s * .46, .72), (-2.20, s * .175, 1.57)], .034, "VhAmber", 8); m.rod([(-.62, s * .40, .74), (-2.20, s * .175, 1.57)], .016, I, 6); m.rod([(-2.86, s * .62, .72), (-2.22, s * .18, 1.56)], .020, I, 6)
        m.rbox(-.74, -.50, min(s * .33, s * .47), max(s * .33, s * .47), .715, .75, I, .004); m.rbox(-2.22, -2.02, min(s * .39, s * .53), max(s * .39, s * .53), .715, .745, I, .004)
        m.rbox(-3.02, -2.94, min(s * .56, s * .80), max(s * .56, s * .80), .52, .70, "VhRubber", .01); m.rev([(.045, -.03), (.048, 0), (.03, .018), (0, .022)], "VhTail", (-2.97, s * .88, .62), (-1, 0, 0), 14)
    m.rod([(-2.20, -.20, 1.57), (-2.20, .20, 1.57)], .022, I, 8); m.rod([(-1.55, -.30, 1.215), (-1.55, .30, 1.215)], .018, I, 8)
    m.rod([(-1.18, -.36, 1.00), (-1.18, .44, 1.00)], .022, "VhSteel", 10); m.rev([(0, -.20), (.13, -.20), (.13, -.185), (.072, -.18), (.072, .18), (.13, .185), (.13, .20), (0, .20)], I, (-1.18, 0, 1.0), (0, 1, 0), 20); [m.rod([(-1.18 + .078 * math.cos(a), y, 1.0 + .078 * math.sin(a)) for a in np.linspace(0, 2 * PI, 13)], .006, "VhSteel", 4) for y in np.linspace(-.15, .15, 15)]   # the winch with its rope
    for s in (-1, 1): m.rbox(-1.27, -1.09, s * .27 - .012, s * .27 + .012, .715, 1.10, I, .004)
    m.rod([(-1.18, .44, 1.00), (-1.18, .46, 1.0), (-1.02, .46, 1.20), (-1.02, .58, 1.20)], .012, "VhSteel", 7)                                                              # its crank
    m.rod([(-1.20, 0, 1.085), (-3.10, 0, 2.085)], .007, "VhSteel", 5); m.rev([(0, -.03), (.075, -.03), (.055, 0), (.075, .03), (0, .03)], "VhSteel", (-3.14, 0, 2.02), (0, 1, 0), 18); m.rod([(-3.215, 0, 2.02), (-3.215, 0, 1.22)], .007, "VhSteel", 5)
    m.rev([(0, -.06), (.035, -.055), (.045, 0), (.03, .05), (0, .055)], "VhAmber", (-3.215, 0, 1.17), (0, 0, 1), 12); m.rod([(-3.215, 0, 1.12), (-3.215, 0, 1.06), (-3.175, 0, 1.01), (-3.205, 0, .955), (-3.265, 0, .965), (-3.285, 0, 1.01)], .014, "VhSteel", 8)   # and the hook
    def link(c, up): a = np.linspace(0, 2 * PI, 11); m.rod([(c[0] + (0 if up else .016 * math.cos(t)), c[1] + (.016 * math.cos(t) if up else 0), c[2] + .027 * math.sin(t)) for t in a], .0048, "VhSteel", 4)
    for s in (-1, 1):                                                                                                                                                   # two chains down to the bumper of the car behind
        for k in range(10): t = (k + .5) / 10; link((-3.21 - .03 * t, s * .30 * t, .955 - .15 * t - .05 * math.sin(PI * t)), k % 2)
    m.rod([(-3.24, -.34, .80), (-3.24, .34, .80)], .022, I, 8)
    m.rev([(.092, -.03), (.092, .04), (.082, .11), (.048, .150), (0, .160)], "TwnBeacon", (.30, 0, 2.175), (0, 0, 1), 16); m.rev([(.105, -.05), (.108, -.01), (.088, .006)], "VhChrome", (.30, 0, 2.175), (0, 0, 1), 16)     # the lamp on the cab: unlit
    for s in (-1, 1): V.text(m, "LOW TIDE", (.30, s * .832, 1.13), .135, "VhCream", (0, s, 0), .74); V.text(m, "TOWING DAY AND NIGHT", (.30, s * .832, 1.035), .060, "VhCream", (0, s, 0), .74)
    return body, front, back, m.finish()


def crate():
    m = M("SM_Ch_Crate"); h, t = .24, .018
    for z in (0, .125, .25, .365):                                       # four boards on every side
        for s in (-1, 1): m.box(-h, h, s * h - t / 2, s * h + t / 2, z, z + .108, "TwnPine"); m.box(s * h - t / 2, s * h + t / 2, -h + t / 2, h - t / 2, z, z + .108, "TwnPine")
    for s in (-1, 1):
        for q in (-1, 1): m.box(q * h - .05 if q > 0 else q * h, q * h if q > 0 else q * h + .05, s * (h + t / 2), s * (h + t / 2) + s * .016, 0, .473, "TwnPine")
    [m.box(-h - .01, h + .01, -h + k * .122, -h + k * .122 + .112, .473, .491, "TwnPine") for k in range(4)]; m.box(-h, h, -h, h, 0, .012, "TwnPine"); card(m, 0, -h - .030, .24, ["BOSS", "JEWELERS"], .30, .15, "TwnPine", "BldInk", .05); return m


def burst():
    """It has come down on a corner: one side has gone, the lid hangs, straw and spoons on the road."""
    m, r, h, t = M("SM_Ch_Burst"), random.Random(6), .24, .018; c = M("c")
    for z in (0, .125, .25, .365): c.box(-h, h, h - t / 2, h + t / 2, z, z + .108, "TwnPine"); c.box(-h - t / 2, -h + t / 2, -h, h, z, z + .108, "TwnPine"); c.box(h - t / 2, h + t / 2, -h, h * (1 if z < .2 else .2), z, z + .108, "TwnPine")
    c.box(-h, h, -h - t / 2, -h + t / 2, 0, .108, "TwnPine"); c.box(-h, h, -h, h, 0, .014, "TwnPine"); put(m, c, T(0, 0, .03, 8, 7, 4))
    for x, y, z, a, b_, L in ((.10, -.55, .012, 24, 0, .48), (-.28, -.44, .012, -38, 0, .48), (.40, -.30, .03, 70, 6, .46), (-.06, -.36, .10, 8, -24, .48), (-.50, -.16, .012, 102, 0, .30)):
        p = M("p"); p.box(-L / 2, L / 2, -.054, .054, -.009, .009, "TwnPine"); put(m, p, T(x, y, z, a, b_, 0))
    lid = M("l"); [lid.box(-h - .01, h + .01, -h + k * .122, -h + k * .122 + .112, 0, .018, "TwnPine") for k in range(4)]; put(m, lid, T(.20, .18, .36, 14, 58, 0))
    for k in range(230):                                                 # straw
        x, y = r.gauss(0, .20), r.gauss(-.16, .22); inside = abs(x) < .2 and abs(y) < .2; z = (.06 + r.random() * .16) if inside else .006 + .02 * r.random(); a = r.random() * 2 * PI; l = .05 + .07 * r.random(); d = (math.cos(a) * l, math.sin(a) * l); m.tube([(x - d[0], y - d[1], z), (x, y, z + .012 * r.random()), (x + d[0], y + d[1], z * .9)], .0022, "TwnStraw", 3)
    for k in range(9):                                                   # spoons
        a = r.random() * 2 * PI; x, y = r.uniform(-.34, .36), r.uniform(-.62, -.30); q = M("s"); q.tube([(-.085, 0, .006), (-.02, 0, .010), (.05, 0, .006)], .0042, "Chrome", 5); B.ball(q, .020, (.070, 0, .007), "Chrome", 10, 5); q.v = [(u, v * (.78 if u > .05 else 1), min(w, .018)) for u, v, w in q.v]; put(m, q, T(x, y, .006, math.degrees(a)))
    return m


def purse():
    m, r = M("SM_Ch_Purse"), random.Random(3); c = M("c")
    side = lambda x, k: [(x, .050 * k * y, .135 * z) for y, z in ((-1, 0), (-1.1, .35), (-.8, .8), (-.35, 1), (.35, 1), (.8, .8), (1.1, .35), (1, 0))]; c.loft([side(x, k) for x, k in ((-.105, .8), (-.096, 1), (0, 1.1), (.096, 1), (.105, .8))], "PaintRed")
    for s in (-1, 1): c.tube([(-.098, s * .020, .138), (.098, s * .020, .138)], .0042, "Brass", 8)
    B.ball(c, .008, (-.006, -.012, .148), "Brass", 8, 5); B.ball(c, .008, (.006, .012, .148), "Brass", 8, 5); c.box(-.090, .090, -.016, .016, .134, .137, "BldInk"); c.tube([(-.07, 0, .135), (-.085, .05, .19), (0, .10, .205), (.085, .05, .19), (.07, 0, .135)], .005, "PaintRed", 7)
    put(m, c, T(0, 0, .050, 24, 0, 86))                                  # it lies on its side
    for k in range(7): x, y = r.uniform(-.20, .22), r.uniform(-.34, -.15); B.turn(m, [(.0115, 0), (.0115, .002), (0, .002)], "Chrome" if k % 3 else "Brass", (x, y, .001), 14)
    for x, y, a, mat in ((.10, -.19, 30, "BldLinen"), (-.10, -.24, -50, "BldCreamInk"), (-.02, -.17, 8, "BldLinen")): p = M("p"); p.box(-.045, .045, -.019, .019, 0, .0015, mat); put(m, p, T(x, y, .003, a))
    m.tube([(.15, -.11, .012), (.21, -.09, .012)], .011, "Brass", 10); return m


def parcel():
    """What he hides: a parcel in brown paper, .25 x .15 x .085, x its long side, string both ways with a bow. 0 is its middle."""
    m = M("SM_Ch_Parcel"); a, b, h, e = .125, .075, .0425, .007
    c = M("c"); c.loft([[(x, y * k, z * k) for y, z in ((-b + e, -h), (b - e, -h), (b, -h + e), (b, h - e), (b - e, h), (-b + e, h), (-b, h - e), (-b, -h + e))] for x, k in ((-a, .93), (-a + e, 1), (a - e, 1), (a, .93))], "TwnKraft"); put(m, c, T())
    for s in (-1, 1):                                                    # the paper is folded in at both ends, one flap over the other
        for z0, z1, t in ((-h + .004, .010, .0022), (h - .004, -.012, .0012)): [m.box(s * (a + t) - .0006, s * (a + t) + .0006, -b * k, b * k, min(za, zb), max(za, zb), "TwnKraftDark" if t > .002 else "TwnKraft") for k, za, zb in ((.84, z0, z0 + (z1 - z0) * .33), (.68, z0 + (z1 - z0) * .33, z0 + (z1 - z0) * .66), (.52, z0 + (z1 - z0) * .66, z1))]
    m.box(-a + .012, a - .012, .010, .0112, h, h + .0008, "TwnKraftDark")
    r = .0019; m.tube([(-a - r, 0, 0), (-a - r, 0, h + r), (a + r, 0, h + r), (a + r, 0, -h - r), (-a - r, 0, -h - r), (-a - r, 0, 0)], r, "TwnTwine", 6); m.tube([(.018, -b - r, 0), (.018, -b - r, h + r), (.018, b + r, h + r), (.018, b + r, -h - r), (.018, -b - r, -h - r), (.018, -b - r, 0)], r, "TwnTwine", 6)
    B.ball(m, .0052, (.018, 0, h + .004), "TwnTwine", 8, 5)
    for s in (-1, 1): m.tube([(.018, 0, h + .005), (.018 + s * .018, .012, h + .012), (.018 + s * .034, .006, h + .008), (.018 + s * .030, -.008, h + .004), (.018 + s * .012, -.006, h + .006), (.018, 0, h + .005)], r, "TwnTwine", 6); m.tube([(.018, 0, h + .005), (.018 + s * .014, -.022, h + .004), (.018 + s * .022, -.040, h + .002)], r, "TwnTwine", 6)
    return m
