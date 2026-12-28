"""The four crew masks: free gifts of Port Sorrow's Harbor Week, 1952. Pressed card, printed in flat inks, elastic string.
Each was the mascot of a local firm: Heron Air, the Moonlight Drive-In, Hearthmate oil heaters, Sorrow Electric.
Loaded by arsenal.py, whose toolkit it uses; drawn in the same head space (millimetres, eyes at y 119)."""
import math
import numpy as np
from mathutils import Matrix, Vector as V
from kit import arsenal as a
from kit.gadgets import TAU, ball, cr, fil, lathe, loft, sweep, torus
from nr_mesh import MATS

SPAN = (124.0, 82.0)
EY, EZ = a.EYE
WRAP = 100 * math.atan2(EZ, 90)                                             # an eye in mm of arc on the masks that follow the face
MATS.update({
    "M_Card": (None, (.42, .33, .20), .85, 0, 0), "M_Cream": (None, (.64, .56, .40), .42, 0, 0), "M_Teal": (None, (.025, .215, .225), .30, 0, 0), "M_TealDark": (None, (.010, .070, .085), .34, 0, 0),
    "M_Coral": (None, (.56, .105, .045), .32, 0, 0), "M_CoralDark": (None, (.24, .030, .016), .4, 0, 0), "M_Night": (None, (.014, .026, .080), .34, 0, 0), "M_Butter": (None, (.68, .42, .095), .36, 0, 0),
    "M_Orange": (None, (.62, .185, .018), .34, 0, 0), "M_Chrome": (None, (.62, .63, .64), .16, 1, 0), "M_Gilt": (None, (.62, .40, .13), .26, 1, 0), "M_Ink": (None, (.012, .012, .016), .38, 0, 0),
    "M_Elastic": (None, (.50, .46, .38), .9, 0, 0), "A_Glow": (None, (.95, .30, .035), .6, 0, 1), **{"A_Paint_" + k: (None, (.4, .4, .4), .40, 0, 0) for k in a.TILE},
})
loop = lambda p, k=5: [tuple(v)[:2] for v in cr([(*q, 0) for q in p], k, True)]
line = lambda p, k=6: [tuple(v)[:2] for v in cr([(*q, 0) for q in p], k)]
at_eye = lambda s, z, p: [(z + s * u, EY + v) for u, v in (p if s > 0 else p[::-1])]
SHADES = [(-20, 4), (-20, -5), (-12, -13), (2, -15), (16, -10), (24, 0), (31, 14), (27, 15), (14, 11), (-4, 10), (-14, 9)]   # winged glasses round one eye


class Card(a.Mask):
    def rim(self, r=1.25, mat="M_Card"): self.hem(r, mat)

    def elastic(self, s, y):
        """Thin cord, knotted through a hole and round the back of the head."""
        A, B = self.off(s, y, -1.5), self.off(-s, y, -1.5); bk = [(24, y + 2, 85), (-30, y + 5, 86), (-76, y + 8, 66), (-102, y + 10, 30), (-109, y + 10, 0)]; f = 1 if A.z > 0 else -1
        self.p.add(sweep(cr([A] + [V((x, h, f * z)) for x, h, z in bk] + [V((x, h, -f * z)) for x, h, z in bk[-2::-1]] + [B], 5), 1.15, 6), "M_Elastic")
        for w in (s, -s): M = self.on(w * .97, y, 0); self.p.add(torus(2.9, .8, 14, 5), "M_Gilt", M); self.p.add(ball(1.9, 8, 6), "M_Elastic", M)

    def blade(self, pts, w, t, mat, up, scale=None):
        self.p.add(sweep(pts, [(-t * .5, -w), (t * .5, -w), (t, -w * .4), (t, w * .4), (t * .5, w), (-t * .5, w), (-t, w * .4), (-t, -w * .4)], up=up, scale=scale), mat, None, sharp=50)


def heron():
    """Heron Air: the bird from the ticket counter, swept back like a hood ornament."""
    b = a.bump
    def rel(s, y): q = abs(s); return 2.0 + b(q, y, WRAP, EY, 17, 14, -2.6) + b(q, y, WRAP + 6, EY + 19, 26, 8, 4.2) + b(q, y, 0, 100, 19, 26, 6) + b(q, y, 48, 72, 28, 22, 4.5) + b(q, y, 0, 158, 30, 14, 3)
    M = Card("Heron", a.wrap_at(rel)); side = lambda y: a.c.key(y, (16, 26), (28, 50), (52, 74), (84, 96), (112, 112), (138, 114), (156, 98), (170, 66), (178, 30)); M.sheet(side, 16, 178, [a.ring_at(z, EY, 12, 24) for z in (-WRAP, WRAP)], 46, 48); M.rim()
    C = lambda x, y, hu, hd, w: [(x, y + (hu if math.cos(t) > 0 else hd) * math.cos(t), w * math.copysign(abs(math.sin(t)) ** .8, math.sin(t))) for t in (TAU * i / 24 for i in range(24))]
    bill = [(98, 97, 25, 6, 24), (110, 96, 21, 4, 21.5), (126, 93.5, 16.5, 3, 17), (144, 90, 13, 2.4, 13), (162, 85, 9.8, 2, 9.6), (178, 78.5, 6.4, 1.6, 6.2), (187, 73, 2.6, 1, 2.6)]
    M.p.add(loft([C(*r) for r in a.curve(bill, 4)]), "M_Coral", None, sharp=62); low = [(98, 91, 2, 13, 20.5), (112, 90.5, 1.6, 11, 18.5), (130, 88, 1.4, 8.4, 14), (148, 84.5, 1.2, 6, 10), (164, 80, 1, 3.6, 6.4), (173, 76.5, .6, 1.4, 2.4)]
    M.p.add(loft([C(*r) for r in a.curve(low, 4)]), "M_Butter", None, sharp=62)
    for z in (-1, 1):
        M.p.add(sweep(cr([(124, 104.5, z * 11), (131, 103.0, z * 9.6), (140, 100.0, z * 8.2)], 4), 1.3, 6, scale=lambda t: .5 + 1.2 * math.sin(math.pi * t)), "M_CoralDark")
        for k, (y0, L, w, m) in enumerate(((150, 1.0, 9, "M_Teal"), (134, .84, 8, "M_Cream"), (119, .66, 7, "M_Teal"))):   # three stepped feathers on each temple, like a wing badge
            q = cr([M.off(z * 84, y0 - 4, 2.2 + k * .5), M.off(z * 104, y0, 6), V((-22 * L, y0 + 11 * L, z * 94)), V((-86 * L, y0 + 36 * L, z * 88))], 6); M.blade(q, w, 1.0, m, (0, 1, 0), lambda t: .55 + .75 * math.sin(math.pi * min(1, .18 + .62 * t)) - .95 * max(0, t - .72) / .28 * .92)
        M.p.add(sweep([M.off(z * s, y, 1.6) for s, y in line([(6, 143), (30, 153), (58, 156), (84, 150)])], fil([(-1.2, -2.4), (1.2, -2.4), (1.2, 2.4), (-1.2, 2.4)], .8, 2), up=(0, 1, 0), scale=lambda t: 1.15 - .6 * t), "M_Chrome", None, sharp=50)
        M.bead(a.ring_at(z * WRAP, EY, 12.9, 26), 1.1, "M_Ink", .3, 6)
    M.p.add(lathe(fil([(0, 0), (8.5, 0), (7.5, 2.6), (0, 4.2)], .8, 2), 24), "M_Chrome", M.on(0, 143, .8), sharp=60); M.p.add(lathe([(0, 3.9), (4.6, 3.4), (4.2, 4.8), (0, 5.4)], 20), "M_Coral", M.on(0, 143, .8), sharp=60)
    M.elastic(108, 108); return M.build()


def moon():
    """The Moonlight Drive-In: a film star of a moon behind winged glasses."""
    C, R = 82.0, 99.0; es = EZ * 1.10; b = a.bump
    def at(s, y):
        r = math.hypot(s, y - C) / R; q = abs(s); x = 74 + .16 * (y - C) + 50 * max(0, 1 - min(1, r) ** 2) ** .55
        return (x + b(q, y, 0, 92, 9, 14, 7) + b(q, y, 0, 82, 8, 7, 7) + b(q, y, 48, 70, 21, 18, 7.5) + b(q, y, 0, 28, 17, 12, 6) + b(q, y, 0, 49, 20, 7, 5) - b(q, y, 0, 51.5, 24, 2.2, 3), y, s)
    M = Card("Moon", at); side = lambda y: max(6, math.sqrt(max(0, R * R - (y - C) ** 2))); slit = loop([(-13, 0), (-7, -4.5), (5, -5), (15, -1), (17, 3), (6, 4.6), (-6, 4.2)], 3)
    M.sheet(side, C - R + .4, C + R - .4, [at_eye(k, k * es, slit) for k in (-1, 1)], 48, 50)
    M.p.add(sweep([V((75 + .16 * R * math.sin(t), C + R * .998 * math.sin(t), R * .998 * math.cos(t))) for t in np.linspace(0, TAU, 72, endpoint=False)], [(-1.8, -1.8), (1.8, -1.8), (2.6, 0), (1.8, 1.8), (-1.8, 1.8)], closed=True, up=(1, 0, 0)), "M_Card", None, sharp=50)
    for k in (-1, 1):
        F = at_eye(k, k * es, loop(SHADES, 4)); M.p.add(sweep([M.off(s, y, 2.6) for s, y in F], fil([(-1.8, -2.5), (1.8, -2.5), (1.8, 2.5), (-1.8, 2.5)], 1.1, 2), closed=True, up=(1, 0, 0)), "M_Teal", None, sharp=55)
        for i, (u, v) in enumerate(((27.5, 12.6), (22.5, 12.0), (17.6, 10.7))): M.p.add(ball(2.0 - .3 * i, 10, 7), "M_Chrome", M.on(k * es + k * u, EY + v, 4.6))
        W = [M.off(k * es + k * 31, EY + 13, 2.6), M.off(k * 80, EY + 10, 3), V((48, EY + 3, k * 90)), V((10, EY - 1, k * 88))]; M.blade(cr(W, 5), 3.2, 1.1, "M_Teal", (0, 1, 0))
    M.p.add(sweep([M.off(s, y, 3.0) for s, y in line([(-es + 20, EY + 5), (-6, EY + 8.5), (6, EY + 8.5), (es - 20, EY + 5)], 5)], 2.3, 8), "M_Teal")
    for s, y, r, t0 in ((-20, 160, 15, .3), (6, 166, 16, .2), (32, 157, 14, .1)):                      # rolled fringe, pressed as one piece with a kiss curl
        P = [M.off(s + (r - 1.9 * r * t / 9) * math.cos(t0 + t), y + .72 * (r - 1.9 * r * t / 9) * math.sin(t0 + t), 2 + 5.5 * t / 5) for t in np.linspace(0, 4.4, 22)]; M.p.add(sweep(P, 5.2, 8, scale=lambda t: .45 + .75 * math.sin(math.pi * min(1, .15 + .8 * t))), "M_Night")
    M.elastic(94, 92); return M.build()


def furnace():
    """Hearthmate: the smiling oil heater of the showrooms. White enamel, a chrome grin and a pompadour of fire."""
    b = a.bump
    def rel(s, y):
        q = abs(s); e = 1 / (1 + math.exp((q - 104) / 3)); return 3.0 + 3.6 * e + b(0, y, 0, 98, 1, 16, 5) * math.exp(-(q / 11) ** 2) + b(q, y, 0, 40, 62, 24, 6) + b(q, y, 52, 78, 20, 16, 4) + b(q, y, WRAP, EY + 20, 24, 7, 3)
    def side(y): return 114 - 26 * (max(0, 22 - y) / 24) ** 2.2 - 26 * (max(0, y - 146) / 24) ** 2.2
    M = Card("Furnace", a.wrap_at(rel), 1.6); mouth = loop([(-52, 47), (-49, 33), (-34, 24), (0, 21), (34, 24), (49, 33), (52, 47), (30, 48.5), (0, 49), (-30, 48.5)], 4)
    M.sheet(side, -2, 170, [a.ring_at(z, EY, 12.5, 24) for z in (-WRAP, WRAP)] + [mouth], 48, 48); M.rim(1.6, "M_Chrome")
    gl = M.part("glow"); o = [M.off(s, y, -7) for s, y in mouth]; gl.add(([M.off(0, 36, -8)] + o, [(0, i + 1, (i + 1) % len(o) + 1) for i in range(len(o))]), "A_Glow", None, flat=True)
    M.bead(mouth, 3.0, "M_Chrome", 1.4, 10)
    for y, w in ((42.5, 49), (36, 47), (29.5, 41)): M.p.add(sweep([M.off(s, y - 3.0 * (1 - (s / w) ** 2), 2.6 + 1.6 * (1 - (s / w) ** 2)) for s in np.linspace(-w, w, 25)], fil([(-2.2, -1.5), (1.6, -1.5), (2.6, 0), (1.6, 1.5), (-2.2, 1.5)], .6, 1), up=(0, 1, 0)), "M_Chrome", None, sharp=50)
    for s in (-17, 17): M.p.add(sweep([M.off(s, 47, 4.4), M.off(s, 34, 6.2), M.off(s, 24, 4.4)], fil([(-2.0, -3.4), (2.0, -3.4), (2.6, 0), (2.0, 3.4), (-2.0, 3.4)], .8, 1), up=(1, 0, 0)), "M_Chrome", None, sharp=50)   # two uprights, like a bumper
    for z in (-WRAP, WRAP): M.p.add(torus(15.2, 2.5, 30, 8), "M_Chrome", M.on(z, EY, .8)); M.p.add(torus(12.6, .8, 26, 5), "M_Ink", M.on(z, EY, 1.6))
    for k in (-1, 1): M.p.add(sweep([M.off(k * s, y, 1.8) for s, y in line([(4, 88), (5, 116), (13, 143), (44, 149), (78, 143)])], fil([(-1.2, -2.0), (1.2, -2.0), (1.2, 2.0), (-1.2, 2.0)], .8, 2), up=(0, 0, 1), scale=lambda t: 1.1 - .55 * t), "M_Chrome", None, sharp=50)
    D = M.on(76, 64, .6); M.p.add(lathe(fil([(0, 0), (12, 0), (12, 2.2), (9.4, 3.2), (9.0, 9), (0, 9.6)], .7, 2), 28), "M_Chrome", D, sharp=50); M.p.add(sweep([D @ V((0, -1, 10)), D @ V((0, 8, 10))], 1.0, 6), "M_CoralDark")          # thermostat
    F = [(-60, 150, 34, 13, -16), (-40, 157, 50, 17, -8), (-17, 160, 64, 19, 4), (9, 160, 70, 20, 18), (34, 157, 56, 18, 28), (57, 150, 38, 14, 34)]
    for i, (s, y, L, w, lean) in enumerate(F):                                                      # five tongues combed to one side
        for m, k, h in (("M_Coral", 1.0, 0), ("M_Orange", .74, 3.2), ("M_Butter", .46, 6.2)):
            p = [M.off(s * .97, y - 11, -1 + h * .5), M.off(s, y - 2, 4.5 + h)]; o = M.off(s, min(y + 6, 170), 6 + h); LL = L * (.45 + .55 * k)
            p += [o + V((-LL * .10, LL * .50, lean * .55)), o + V((-LL * .42, LL * .92, lean * 1.35 * (.5 + .5 * k)))]; q = cr(p, 6)
            M.p.add(sweep(q, [(w * k * math.cos(t), 3.6 * k * math.sin(t)) for t in np.linspace(0, TAU, 14, endpoint=False)], up=(1, 0, 0), scale=lambda t: max(.03, (.66 + 1.5 * t * (1 - t)) * (1 - max(0, t - .4) / .6) ** .9)), m, None, sharp=70)
    M.elastic(110, 104); return M.build()


def clock():
    """Sorrow Electric: the kitchen wall clock with rays, always twenty past eight."""
    C, R = 84.0, 82.0; es = EZ * 1.08; b = a.bump
    def at(s, y):
        r = math.hypot(s, y - C) / R; x = 78 + .15 * (y - C) + 45 * max(0, 1 - min(1, r) ** 2) ** .5; q = abs(s); return (x + b(q, y, 48, 66, 18, 15, 5) + b(q, y, es, EY, 14, 13, 1.5) + b(q, y, 0, 24, 30, 20, 11) + b(q, y, 0, 46, 34, 12, 5), y, s)
    M = Card("Clock", at, 1.4); side = lambda y: max(5, math.sqrt(max(0, R * R - (y - C) ** 2))); grin = loop([(-33, 56), (-26, 43), (-12, 36), (0, 34.5), (12, 36), (26, 43), (33, 56), (16, 50.5), (0, 49), (-16, 50.5)], 4)
    M.sheet(side, C - R + .4, C + R - .4, [a.ring_at(z, EY, 10.5, 22) for z in (-es, es)] + [grin], 48, 48)
    P = lambda t, r, x=0: V((78 + .15 * r * math.sin(t) + x, C + r * math.sin(t), r * math.cos(t)))
    M.p.add(sweep([P(t, R + 1) for t in np.linspace(0, TAU, 72, endpoint=False)], fil([(-5, -3), (4, -4), (6.5, 0), (4, 3.6), (-5, 3)], 1.2, 2), closed=True, up=(1, 0, 0)), "M_Teal", None, sharp=50)
    M.p.add(sweep([P(t, R - 2.6, 4.6) for t in np.linspace(0, TAU, 72, endpoint=False)], .9, 6, closed=True), "M_Gilt")
    for k in range(24):                                                      # a burst of rays: long gilt spears, short coral darts
        t = TAU * (k + .0) / 24; long = k % 2 == 0; r0, r1 = R + 2, R + (31 if long else 17); u = V((.15 * math.sin(t), math.sin(t), math.cos(t))).normalized(); n = V((1, 0, 0)).cross(u).normalized(); w = 4.6 if long else 3.6; A, B = P(t, r0, -1), P(t, r1, -5); mid = A.lerp(B, .62 if long else .45)
        v = [A + n * w * .35, A + V((1.6, 0, 0)), A - n * w * .35, A - V((1.6, 0, 0)), mid + n * w, mid + V((2.0, 0, 0)), mid - n * w, mid - V((2.0, 0, 0)), B]; M.p.add((v, [(3, 2, 1, 0)] + [(i, (i + 1) % 4, 4 + (i + 1) % 4, 4 + i) for i in range(4)] + [(4 + i, 4 + (i + 1) % 4, 8) for i in range(4)]), "M_Butter" if long else "M_Coral", None, sharp=25)
    T_ = [M.off(s, y, -1.9) for s, y in loop([(-31, 54.5), (-24, 44), (0, 39), (24, 44), (31, 54.5), (0, 49.5)], 4)]; M.p.add(([sum(T_, V()) / len(T_)] + T_, [(0, i + 1, (i + 1) % len(T_) + 1) for i in range(len(T_))]), "M_Cream", None, flat=True)
    M.p.add(sweep([M.off(s, 44 + .009 * s * s, -1.3) for s in np.linspace(-28, 28, 15)], .5, 4), "M_Ink"); M.bead(grin, 1.0, "M_CoralDark", .3, 6)
    for z in (-es, es): M.bead(a.ring_at(z, EY, 11.6, 26), 1.2, "M_Ink", .3, 6)
    def hand_(L, w, t, h, m="M_Ink"):
        o = [(-1.2, -9), (1.2, -9), (w * .55, 4), (w, L * .45), (w * .62, L * .8), (0, L), (-w * .62, L * .8), (-w, L * .45), (-w * .55, 4)]; q = [(x * math.cos(t) + y * math.sin(t), y * math.cos(t) - x * math.sin(t)) for x, y in o]; k = len(q)
        M.p.add(([M.off(s, C + y, h + d) for d in (0, 1.3) for s, y in q], [tuple(range(k, 2 * k)), tuple(range(k))[::-1]] + [(i, (i + 1) % k, k + (i + 1) % k, k + i) for i in range(k)]), m, None, sharp=30)
    hand_(43, 4.6, math.radians(-248), 3.0); hand_(60, 4.0, math.radians(-120), 4.8); hand_(56, 1.0, math.radians(-10), 6.6, "M_Coral")
    M.p.add(lathe(fil([(0, 0), (8.5, 0), (8.2, 7), (6.2, 11), (0, 12.6)], 1.4, 3), 26), "M_Coral", M.on(0, C, 1.0), sharp=60); M.elastic(77, 90); return M.build()


def paint(n=512):
    """The printed faces: flat inks with a dot screen, plates a little out of register, seven weeks in the rain. (2n, 2n, 3) in sRGB."""
    import nr_textures as nt
    keep, nt.N = nt.N, n
    try:
        noise, ss = nt.noise, nt.ss; xs = (np.arange(n) + .5) / n; s, y = np.meshgrid((xs - .5) * 2 * SPAN[0], SPAN[1] - (xs - .5) * 2 * SPAN[0]); q = np.abs(s); px = 2 * SPAN[0] / n; out = np.zeros((2 * n, 2 * n, 3))
        aa = lambda d, e=.3: np.clip(.5 - d / (2 * max(e, px * .7)), 0, 1); flat = lambda c_: np.ones((n, n, 3)) * np.array(c_); over = lambda I, c_, m: I * (1 - m[..., None]) + np.array(c_) * m[..., None]; disc = lambda u, v, r, S=q: np.hypot(S - u, y - v) - r
        def seg(p, r0, r1=None, S=q):
            d, r1, L = np.full(S.shape, 1e9), r0 if r1 is None else r1, len(p) - 1
            for i, (A, B) in enumerate(zip(p, p[1:])):
                A, B = np.array(A, float), np.array(B, float); e = B - A; t = np.clip(((S - A[0]) * e[0] + (y - A[1]) * e[1]) / max(e @ e, 1e-9), 0, 1); d = np.minimum(d, np.hypot(S - A[0] - t * e[0], y - A[1] - t * e[1]) - (r0 + (r1 - r0) * (i + t) / L))
            return d
        def poly(p, S=q):
            d, w = np.full(S.shape, 1e9), np.zeros(S.shape, bool)
            for A, B in zip(p, p[1:] + p[:1]):
                e = (B[0] - A[0], B[1] - A[1]); t = np.clip(((S - A[0]) * e[0] + (y - A[1]) * e[1]) / max(e[0] ** 2 + e[1] ** 2, 1e-9), 0, 1); d = np.minimum(d, np.hypot(S - A[0] - t * e[0], y - A[1] - t * e[1])); w ^= ((A[1] > y) != (B[1] > y)) & (S < e[0] * (y - A[1]) / (e[1] if abs(e[1]) > 1e-9 else 1e-9) + A[0])
            return np.where(w, -d, d)
        u, v = (s + y) * .7071 / 2.5, (s - y) * .7071 / 2.5; cell = np.hypot(u - np.round(u), v - np.round(v)) * 2.5
        dots = lambda tone: aa(cell - 1.62 * np.sqrt(np.clip(tone, 0, 1)), .22) * (tone > .02)                 # the printer's screen
        slip = lambda I, dx, dy: np.roll(I, (dy, dx), (0, 1))
        ink, cream, white = (.014, .014, .020), (.70, .62, .455), (.78, .73, .61); teal, coral, night, butter = (.022, .205, .215), (.58, .100, .045), (.014, .028, .088), (.72, .46, .115)
        def age(I, edge, seed, wear=1.0):
            """Sun-yellowed varnish, handling, creases where the card gave way, corners rubbed to brown board."""
            I = I * np.array((1.0, .965, .88)) * (.90 + .17 * noise(seed, 2.0, 3))[..., None]; I = I * (1 - .30 * ss(.52, .82, noise(seed + 1, 1.7, 5)) * ss(150, 0, y))[..., None]; rng = np.random.default_rng(seed); wb = (noise(seed + 2, 1.7, 6) - .5) * 9; c_ = np.zeros((n, n))
            for _ in range(4):
                A, an = rng.uniform((-95, 0), (95, 165)), rng.uniform(0, math.pi); L = rng.uniform(18, 52); d = np.abs((s - A[0]) * math.sin(an) - (y - A[1]) * math.cos(an) + wb); t = np.abs((s - A[0]) * math.cos(an) + (y - A[1]) * math.sin(an)); f = ss(L, L * .4, t); I = I * (1 - .30 * f * ss(2.4, 0, d))[..., None]; c_ = np.maximum(c_, f * ss(.75, .15, d) * ss(.42, .56, noise(seed + 3, 1.0, 12)))
            m = noise(seed + 4, 1.25, 10) + .42 * ss(7, 0, edge) * wear + .05 * ss(.6, .8, noise(seed + 5, 1.7, 3)); I = I * (1 - .18 * ss(.78, .84, m))[..., None]; return over(I, (.40, .31, .19), np.maximum(ss(.84, .87, m), c_ * .8))
        T = {}; ex = WRAP
        # Heron Air
        E = a.c.key; w_ = np.vectorize(lambda h: E(h, (16, 26), (28, 50), (52, 74), (84, 96), (112, 112), (138, 114), (156, 98), (170, 66), (178, 30)))(y); edge = np.minimum(w_ - q, np.minimum(y - 16, 178 - y)); I = flat(cream)
        I = over(I, coral, dots(.62 * np.exp(-(np.hypot((q - 58) / 1.25, y - 70) / 15) ** 2))); cap = poly(line([(0, 126), (10, 138), (26, 146), (52, 145), (76, 134), (96, 116), (112, 96), (140, 88)]) + [(140, 210), (0, 210)]); I = over(I, teal, aa(cap)); I = over(I, (.008, .075, .095), dots(np.clip((y - 146) / 46, 0, .85)) * aa(cap))
        for k in range(3): I = over(I, (coral, white, butter)[k], aa(seg(line([(62 + 7 * k, 98 - 13 * k), (88 + 3 * k, 90 - 14 * k), (118, 72 - 14 * k)]), 3.6 - .5 * k, 2.0)))
        almond = poly(loop([(ex - 21, EY - 4), (ex - 8, EY + 14), (ex + 12, EY + 17), (ex + 32, EY + 9), (ex + 22, EY - 10), (ex + 2, EY - 17), (ex - 14, EY - 13)])); I = over(I, white, aa(almond)); I = slip(I, 1, 1)
        I = over(I, ink, aa(np.abs(almond) - .8)); I = over(I, ink, aa(seg(line([(ex - 20, EY + 1), (ex - 7, EY + 15), (ex + 13, EY + 18), (ex + 34, EY + 10)]), 1.4, 2.6)))
        for k, (p0, p1) in enumerate((((ex + 34, EY + 10), (ex + 45, EY + 15)), ((ex + 31, EY + 5), (ex + 43, EY + 7)), ((ex + 28, EY + 0), (ex + 38, EY - 1)))): I = over(I, ink, aa(seg([p0, p1], 1.6, .3)))
        I = over(I, ink, aa(np.abs(cap) - .55)); I = over(I, coral, aa(seg(line([(0, 38), (12, 39), (24, 45)]), 1.7, .5))); T["heron"] = age(I, edge, 300)
        # Moonlight Drive-In
        r = np.hypot(s, y - 82); es = EZ * 1.10; I = flat((.74, .58, .235)); I = over(I, white, aa(np.hypot(s - 12, y - 88) - 80, 16) * .62); I = over(I, coral, dots(.75 * np.exp(-(np.hypot((q - 49) / 1.1, y - 69) / 13) ** 2)))
        sh = np.hypot(s - 26, y - 92) - 88; I = over(I, night, np.maximum(dots(np.clip((sh + 26) / 34, 0, .8)), aa(-sh))); hair = poly(line([(-99, 112), (-70, 140), (-40, 147), (-8, 152), (30, 146), (62, 143), (99, 120)]) + [(140, 210), (-140, 210)], s); I = over(I, night, aa(hair))
        lens = poly([(u_ + es, v_ + EY) for u_, v_ in loop(SHADES)]); I = over(I, (.012, .040, .036), aa(lens + .5)); I = over(I, (.10, .20, .18), aa(np.maximum(lens + 3, np.abs((q - es) * .8 - (y - EY) * .6 + 9) - 2.0)))
        rng = np.random.default_rng(8)
        for k in range(26):
            t, rr = rng.uniform(1.9, 4.5), rng.uniform(80, 95); A = (rr * math.cos(t), 82 + rr * math.sin(t)); R_ = rng.choice((.8, 1.0, 2.6)); an = np.arctan2(y - A[1], s - A[0]); I = over(I, white, aa(np.hypot(s - A[0], y - A[1]) - R_ * (1 + (1.2 * np.abs(np.cos(2 * an)) ** 6 if R_ > 2 else 0)), .3) * aa(-sh - 5) * aa(-(hair - 3)))
        lipU, lipD = poly(line([(-31, 57), (-18, 57), (-7, 62.5), (0, 60), (7, 62.5), (18, 57), (31, 57)]) + line([(31, 57), (14, 52.8), (0, 52.2), (-14, 52.8), (-31, 57)]), s), poly(line([(-30, 56.5), (-14, 51.6), (0, 51), (14, 51.6), (30, 56.5)]) + line([(30, 56.5), (16, 42), (0, 38.5), (-16, 42), (-30, 56.5)]), s)
        I = over(I, (.50, .030, .032), aa(np.minimum(lipU, lipD))); I = slip(I, -1, 1); I = over(I, ink, aa(seg(line([(-32, 58.5), (-15, 52.6), (0, 52), (15, 52.6), (32, 58.5)]), .8, S=s))); I = over(I, white, aa(seg(line([(6, 45), (13, 46.5), (18, 49)]), 1.2, .4, s)) * .8)
        I = over(I, ink, aa(seg(line([(14, 137), (30, 145.5), (48, 145), (66, 136)]), 2.3, .4))); I = over(I, ink, aa(disc(30, 67, 1.7, s))); T["moon"] = over(age(I, 97 - r, 330, .8), (.40, .31, .19), aa(97.4 - r))
        # Hearthmate
        I = flat((.72, .67, .55)); I = over(I, (.50, .43, .31), dots(np.clip((q - 78) / 60, 0, .7))); lower = 62 - y + 9 * np.cos(q / 34); I = over(I, coral, aa(-lower)); I = over(I, (.27, .026, .016), dots(np.clip((44 - y) / 60, 0, .8)) * aa(-lower)); I = over(I, butter, aa(np.abs(lower - 4.5) - 1.1))
        I = over(I, coral, aa(np.hypot(q - 62, y - 84) - 11.5)); I = over(I, white, aa(seg(line([(56, 88), (60, 92), (65, 92.5)]), 1.6, .6))); I = over(I, white, aa(disc(ex, EY, 25))); I = slip(I, 1, -1); I = over(I, ink, aa(np.abs(disc(ex, EY, 25)) - .6))
        I = over(I, ink, aa(seg(line([(ex - 18, EY + 30), (ex + 2, EY + 38), (ex + 26, EY + 31)]), 3.4, 1.2))); [I := over(I, ink, aa(seg([(90 + 0 * k, 116 - 6.5 * k), (106, 116 - 6.5 * k)], 1.3))) for k in range(5)]; I = over(I, ink, aa(np.abs(np.hypot(q - 76, y - 64) - 15) - .5) * (s > 0)); T["furnace"] = age(I, np.minimum(114 - q, np.minimum(y + 2, 170 - y)), 360)
        # Sorrow Electric
        s = -s; r = np.hypot(s, y - 84); an = np.arctan2(s, y - 84); es = EZ * 1.08; I = flat((.75, .68, .52)); I = over(I, (.12, .36, .33), aa(52 - r)); I = over(I, teal, dots(np.clip((r - 54) / 46, 0, .7)) * aa(52 - r)); I = over(I, coral, dots(.8 * np.exp(-(np.hypot(q - 47, y - 67) / 9) ** 2)))
        for k in range(12):
            t = TAU * k / 12; A = (66.5 * math.sin(t), 84 + 66.5 * math.cos(t))
            if k % 3: I = over(I, white, aa(seg([(59 * math.sin(t), 84 + 59 * math.cos(t)), (74 * math.sin(t), 84 + 74 * math.cos(t))], 1.2, 2.6, s)))
        D = {0: [[(-9, 5), (-6, 8), (-6, -8)], [(0, 4), (2, 7.4), (6, 7.6), (8, 4), (6, 0), (0, -7.6), (9, -7.6)]], 3: [[(-4.5, 6), (0, 8), (4, 6), (3.4, 1.6), (-1, .6), (4, -1), (5, -5), (0, -8), (-5, -6)]], 6: [[(4, 7), (-1, 5), (-5, -1), (-4, -6), (0, -8), (4.6, -5.6), (4, -1), (0, .4), (-4.4, -2)]], 9: [[(-4, -7), (1, -5), (5, 1), (4, 6), (0, 8), (-4.6, 5.6), (-4, 1), (0, -.4), (4.4, 2)]]}
        for k, ps in D.items():
            t = TAU * k / 12
            for p in ps: I = over(I, white, aa(seg([(65 * math.sin(t) + u_ * 1.05, 84 + 65 * math.cos(t) + v_ * 1.05) for u_, v_ in (p if k == 0 and len(p) == 3 else line(p, 4))], 1.7, S=s)))
        for k in range(60): I = over(I, ink, aa(np.abs(np.angle(np.exp(1j * (an - TAU * k / 60)))) * r - (.9 if k % 5 == 0 else .35)) * aa(76.4 - r) * aa(r - 79.4))
        I = over(I, white, aa(disc(es, EY, 15.5))); I = slip(I, -1, -1); I = over(I, ink, aa(np.abs(r - 52) - .55)); I = over(I, ink, aa(np.abs(disc(es, EY, 15.5)) - .7))
        I = over(I, ink, aa(seg(line([(es - 12, EY + 17.5), (es + 2, EY + 21.5), (es + 16, EY + 15)]), 2.3, .8))); [I := over(I, ink, aa(seg([(es + 15.5 * math.cos(t), EY + 15.5 * math.sin(t)), (es + 21 * math.cos(t), EY + 21 * math.sin(t))], 1.3, .3))) for t in (.02, .36)]
        I = over(I, ink, aa(seg(line([(33, 59), (37, 57), (38.5, 52)]), 1.1, .4))); T["clock"] = age(I, 81 - r, 390, .8)
        for k, (tx, ty) in a.TILE.items(): g = np.clip(T[k], 0, 1); out[ty * n:(ty + 1) * n, tx * n:(tx + 1) * n] = np.where(g < .0031308, 12.92 * g, 1.055 * np.maximum(g, 1e-6) ** (1 / 2.4) - .055)
        return out
    finally: nt.N = keep


MASKS = (("heron", heron), ("moon", moon), ("furnace", furnace), ("clock", clock))
