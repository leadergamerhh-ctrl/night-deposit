"""The guard dog of Low Tide Salvage (phase 4, step 3): a heavy black and tan yard dog, shoulder .60 m. Metres, nose to -y.
He is built in parts, each with its joint at 0, and Game/NRTownDog.h turns them: so he lies, stands, barks, eats and sleeps without clips. The parts overlap in the joints.
JOINTS says where each joint lies when he stands; the same numbers stand in Game/NRTownDog.h."""
import math
import random
from kit import buildings  # its materials
from kit import props as P
from nr_mesh import MATS
MATS.setdefault("TwnDogBlack", (None, (.022, .018, .016), .62, 0, 0)); MATS.setdefault("TwnDogTan", (None, (.20, .095, .035), .72, 0, 0)); MATS.setdefault("TwnDogEye", (None, (.55, .30, .06), .12, 0, .5)); MATS.setdefault("TwnDogTongue", (None, (.34, .085, .075), .35, 0, 0)); MATS.setdefault("TwnSack", (None, (.060, .052, .042), .97, 0, 0)); MATS.setdefault("TwnBlanketRed", (None, (.10, .018, .014), .97, 0, 0)); MATS.setdefault("TwnSausage", (None, (.105, .026, .013), .38, 0, 0))  # as in Art/unreal/make_town.py
MATS.setdefault("TwnPaper", (None, (.34, .25, .15), .88, 0, 0))
B, T, E, TG, NOSE = "TwnDogBlack", "TwnDogTan", "TwnDogEye", "TwnDogTongue", "PR_Ink"
ball, pipe, bez, PM = P.ball, P.pipe, P.bez, P.PM
JOINTS = {"Body": (0, .28, .47), "Neck": (0, -.25, .53), "Head": (0, -.385, .70), "Jaw": (0, -.43, .675), "Tail": (0, .35, .55), "Tip": (0, .46, .44), "Arm": (.080, -.20, .44), "Fore": (.088, -.135, .29), "Paw": (.088, -.165, .065), "Thigh": (.072, .27, .45), "Shank": (.090, .18, .27), "Foot": (.090, .335, .145)}


def hair(m, r, pts, mat, n, L, lean=(0, 1, -.3)):
    """Thin tufts that lie along the coat, so that his outline is not smooth. pts: points of the surface with its normal."""
    for _ in range(n):
        p, q = r.choice(pts); s = r.uniform(.6, 1.3) * L; w = .0035; d = [lean[k] * s + q[k] * s * .06 + r.uniform(-.14, .14) * s for k in range(3)]; a = [p[k] - q[k] * .004 for k in range(3)]; side = (q[1] * d[2] - q[2] * d[1], q[2] * d[0] - q[0] * d[2], q[0] * d[1] - q[1] * d[0]); l = math.sqrt(sum(c * c for c in side)) or 1; side = [c / l * w for c in side]
        k = mat(*p) if callable(mat) else mat; m.face([[a[k_] - side[k_] for k_ in range(3)], [a[k_] + side[k_] for k_ in range(3)], [a[k_] + d[k_] for k_ in range(3)]], k); m.face([[a[k_] + side[k_] for k_ in range(3)], [a[k_] - side[k_] for k_ in range(3)], [a[k_] + d[k_] for k_ in range(3)]], k)


def part(name, blobs, pick, tris, voxel=.008, tufts=0, L=.03, lean=(0, 1, -.3), where=lambda p, n: True):
    m = PM("SM_Dog_" + name); V, F = P.skin_over(blobs, voxel, tris, 5); P.add_skin(m, (V, F), pick)
    if tufts:
        pts = []
        for f in F:
            a, b, c = (V[k] for k in f[:3]); u, v = [b[k] - a[k] for k in range(3)], [c[k] - a[k] for k in range(3)]; n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]); l = math.sqrt(sum(q * q for q in n)) or 1; n = tuple(q / l for q in n); p = tuple(sum(V[k][i] for k in f) / len(f) for i in range(3))
            if where(p, n): pts.append((p, n))
        hair(m, random.Random(name), pts, pick, tufts, L, lean)
    return m


def body():
    def parts(t):                                          # 0 is the hip: y .28, z .47
        pipe(t, [(0, .075, .020), (0, .0, .035), (0, -.12, .020), (0, -.26, .010), (0, -.38, .005), (0, -.50, .015), (0, -.56, .025)], [.085, .112, .112, .130, .148, .138, .095], B, 20)
        ball(t, (0, -.43, -.035), .145, B, 18, 12, (.86, 1.15, 1.0)); ball(t, (0, -.16, -.03), .10, B, 16, 10, (.95, 1.5, .9)); ball(t, (0, .02, -.02), .105, B, 16, 10, (1.0, 1.1, 1.05)); ball(t, (0, -.52, -.02), .085, B, 14, 10, (1, .8, 1.15))
        for s in (-1, 1): ball(t, (s * .080, -.455, .0), .080, B, 14, 10, (.62, 1.0, 1.45)); ball(t, (s * .072, .0, -.01), .088, B, 14, 10, (.62, 1.1, 1.25))
    return part("Body", parts, lambda x, y, z: T if (y < -.545 and -.11 < z < -.02 and abs(x) > .018) or (y > .085 and abs(x) < .05 and z < .03) else B, 2200, .011, 620, .030, (0, 1, -.25), lambda p, n: -.54 < p[1] < .05 and p[2] > -.13 and n[2] > -.5 and abs(n[1]) < .6)


def neck():
    def parts(t): pipe(t, [(0, .05, -.045), (0, .01, -.005), (0, -.05, .065), (0, -.10, .125), (0, -.14, .175)], [.098, .104, .090, .079, .070], B, 18); ball(t, (0, .045, -.04), .100, B, 16, 12); ball(t, (0, -.14, .175), .070, B, 14, 10)
    m = part("Neck", parts, lambda x, y, z: B, 760, .010, 300, .028, (0, .8, -.75), lambda p, n: p[2] > -.01 and n[2] * .8 - n[1] * .0 > -.7 and abs(n[1] * -.62 + n[2] * .78) < .6)
    ring = [(.090 * math.cos(a), -.056 + .070 * math.sin(a), .066 + .058 * math.sin(a)) for a in (2 * math.pi * k / 24 for k in range(25))]
    pipe(m, ring, .0125, "BldHide", 8); [ball(m, ring[k], .010, "Brass", 8, 5) for k in range(0, 24, 3)]; pipe(m, [(.018 * math.cos(a), -.134, -.008 + .018 * math.sin(a)) for a in (2 * math.pi * k / 10 for k in range(11))], .004, "Chrome", 6)  # the collar and its ring under the throat
    return m


def head():
    def parts(t):                                          # 0 is where the skull sits on the neck
        ball(t, (0, -.035, .025), .078, B, 18, 12, (.98, 1.12, .92)); pipe(t, [(0, -.07, .010), (0, -.13, -.006), (0, -.19, -.016), (0, -.222, -.020)], [.058, .047, .041, .032], B, 16)
        for s in (-1, 1): ball(t, (s * .040, -.045, -.005), .046, B, 12, 8, (.85, 1.15, .95)); ball(t, (s * .030, -.082, .052), .020, B, 10, 8, (1.15, .8, .7)); ball(t, (s * .019, -.185, -.032), .024, B, 10, 8, (.9, 1.5, .95)); pipe(t, [(s * .046, -.020, .078), (s * .072, -.022, .088), (s * .094, -.046, .060), (s * .096, -.066, .016)], [.016, .023, .020, .006], B, 10)
    def pick(x, y, z):
        if y < -.105 and z < .012 + (-.10 - y) * -.10: return T
        if -.105 < y < -.075 and .052 < z < .078 and .018 < abs(x) < .045: return T  # the two spots over his eyes
        return T if y < -.05 and z < -.020 else B
    m = part("Head", parts, pick, 1500, .006, 160, .016, (0, 1, .1), lambda p, n: p[1] > -.06 and p[2] > 0)
    ball(m, (0, -.229, -.009), .018, NOSE, 12, 8, (1.15, .75, .85))
    for s in (-1, 1): ball(m, (s * .034, -.097, .036), .0115, E, 12, 8); ball(m, (s * .0355, -.1055, .0365), .0052, NOSE, 8, 6); ball(m, (s * .006, -.2415, -.011), .0035, NOSE, 6, 4)
    for s in (-1, 1): pipe(m, [(s * .021, -.212, -.044), (s * .021, -.213, -.064)], [.0055, .0012], "BldChina", 7); [pipe(m, [(s * .024, -.19 + .018 * k, -.044), (s * .024, -.19 + .018 * k, -.053)], [.0045, .0015], "BldChina", 5) for k in range(4)]
    return m


def lids():
    """His eyes shut: for the sleep, and for a blink."""
    m = PM("SM_Dog_Lids")
    for s in (-1, 1): ball(m, (s * .034, -.097, .036), .0135, B, 12, 8); pipe(m, [(s * .024, -.1085, .032), (s * .035, -.1105, .030), (s * .044, -.1045, .032)], .0012, NOSE, 5)
    return m


def jaw():
    def parts(t): pipe(t, [(0, .005, -.012), (0, -.05, -.022), (0, -.12, -.028), (0, -.160, -.026)], [.034, .030, .024, .017], B, 14); [ball(t, (s * .020, -.02, -.012), .026, B, 10, 8) for s in (-1, 1)]
    m = part("Jaw", parts, lambda x, y, z: T, 360, .006)
    pipe(m, [(0, -.02, .002), (0, -.08, .000), (0, -.135, -.004), (0, -.155, -.008)], [.016, .018, .016, .008], TG, 10)
    for s in (-1, 1): pipe(m, [(s * .014, -.158, -.014), (s * .015, -.160, .008)], [.005, .001], "BldChina", 7); [pipe(m, [(s * .019, -.135 + .02 * k, -.010), (s * .019, -.135 + .02 * k, .002)], [.004, .0015], "BldChina", 5) for k in range(4)]
    return m


def leg(name, pts, r, pick, tris, extra=(), tufts=0, lean=(0, .5, -1)):
    def parts(t):
        pipe(t, pts, r, B, 14); ball(t, pts[0], r[0], B, 14, 10); ball(t, pts[-1], r[-1], B, 12, 8)
        for c, q, sc in extra: ball(t, c, q, B, 12, 8, sc)
    return part(name, parts, pick, tris, .006, tufts, .018, lean, lambda p, n: n[1] > .1 and abs(n[2]) < .7)


def models():
    tan = lambda x, y, z: T; black = lambda x, y, z: B
    L = [body(), neck(), head(), lids(), jaw(),
         leg("Tail", [(0, -.02, .02), (0, .05, -.035), (0, .11, -.11)], [.032, .030, .027], black, 220, (), 120), leg("Tip", [(0, -.01, .012), (0, .05, -.08), (0, .075, -.16), (0, .085, -.19)], [.028, .027, .020, .008], black, 240, (), 160),
         leg("Arm", [(0, -.01, .05), (0, .02, -.03), (0, .065, -.15)], [.060, .058, .042], black, 560, (((0, .062, -.155), .040, (.9, 1, 1)),)),
         leg("Fore", [(0, .0, .01), (0, -.008, -.07), (0, -.025, -.17), (0, -.032, -.235)], [.041, .036, .026, .026], lambda x, y, z: T if z < -.07 or y > .03 else B, 520, (((0, .018, .0), .030, (.8, 1, 1)),)),
         leg("Thigh", [(0, .02, .03), (0, -.02, -.07), (0, -.085, -.18)], [.078, .078, .048], black, 640, (((0, .035, -.05), .072, (.72, 1, 1.25)),)),
         leg("Shank", [(0, .0, .01), (0, .05, -.045), (0, .12, -.10), (0, .158, -.128)], [.046, .042, .028, .022], lambda x, y, z: T if z < -.085 else B, 480)]
    # feet: each with four toes
    def toes(t, y, z): [ball(t, (x, y - .012 * (abs(x) < .02), z), .0185, B, 10, 8, (.85, 1.45, .95)) for x in (-.033, -.0115, .0115, .033)]
    for name, legpts, r, y in (("Paw", [(0, 0, .015), (0, -.006, -.03)], [.027, .027], -.045), ("Foot", [(0, .005, .012), (0, .0, -.05), (0, -.018, -.112)], [.026, .021, .025], -.065)):
        base = -.065 if name == "Paw" else -.145
        def parts(t, legpts=legpts, r=r, y=y, base=base): pipe(t, legpts, r, B, 12); ball(t, (0, y + .025, base + .030), .034, B, 12, 8, (1.2, 1.35, .82)); toes(t, y - .005, base + .0195)
        m = part(name, parts, tan, 460, .005)
        for x in (-.033, -.0115, .0115, .033): yy = y - .030 - .012 * (abs(x) < .02); pipe(m, [(x, yy, base + .022), (x, yy - .013, base + .008)], [.0045, .0015], NOSE, 6)
        L.append(m)
    bit = PM("SM_Dog_Chain")                                # .25 m of chain along x, 0 in its middle
    for k in range(7):
        c = -.1071 + .0357 * k; o = [(c + .024 * math.cos(a), .0095 * math.sin(a) * (k % 2), .0095 * math.sin(a) * (1 - k % 2)) for a in (2 * math.pi * j / 10 for j in range(11))]; pipe(bit, o, .0036, "Chrome" if k % 3 else "BldRust", 5, caps=False)
    L.append(bit)
    import stores as S; from kit import buildings as BB     # the ring in the wall, his sack to lie on, a bowl, a plank with his name. 0 is at the wall, out to +x
    BM = BB.Mesh; BM.done = lambda s: BB.done(s); y = BB.Mesh("SM_Dog_Yard"); y.box(0, .02, -.09, .09, .41, .59, "Iron"); y.tube([(.03 + .045 * math.sin(a), 0, .46 + .045 * math.cos(a)) for a in (2 * math.pi * k / 16 for k in range(17))], .009, "Iron", 7)
    BB.turn(y, [(.13, 0), (.15, .01), (.125, .085), (.115, .085), (.10, .02), (0, .018)], "BldGalv", (.42, .62, 0), 22); y.face([(.42 + .108 * math.cos(2 * math.pi * k / 20), .62 + .108 * math.sin(2 * math.pi * k / 20), .055) for k in range(20)], "BldVitro")
    BB.turn(y, [(.10, 0), (.115, .01), (.10, .07), (.092, .07), (.08, .02), (0, .018)], "PaintRed", (.42, .30, 0), 20)
    y.tube([(0, 0, 2.02), (.22, 0, 2.08), (.34, 0, 1.96)], .012, "Iron", 6); y.box(0, .02, -.03, .03, 1.97, 2.07, "Iron"); BB.turn(y, [(.02, .12), (.05, .08), (.13, 0), (.12, .005), (.04, .07)], "Iron", (.34, 0, 1.84), 16); BB.ball(y, .035, (.34, 0, 1.86), "BldBulb", 8, 5)  # a lamp over his name
    y.box(0, .025, -.40, .40, 1.02, 1.34, "BldOak"); s = BB.Mesh("w"); S.card(s, 0, -.03, 1.05, ["CAPTAIN", "KEEP BACK"], .74, .26, "BldCreamInk", "BldInk", .10); BB.put(y, s, BB.T(0, 0, 0, 90)); L.append(y)
    sack = PM("SM_Dog_Sack"); NX, NY = 44, 30; wave = [(random.Random(k).uniform(-9, 9), random.Random(k + 50).uniform(-14, 14), random.Random(k + 90).uniform(0, 6)) for k in range(7)]  # an old blanket, rumpled, with two stripes
    def spot(i, j):
        u, v = i / NX * 2 - 1, j / NY * 2 - 1; z = sum(math.sin(a * u + b * v + c) for a, b, c in wave) / 7; rim = min(1, (1 - max(abs(u), abs(v))) * 7)
        return (u * .66 + .030 * math.sin(v * 5 + 1) + .02 * z, v * .43 + .026 * math.sin(u * 6), .003 + rim * (.026 + .034 * z))
    i0 = len(sack.v); sack.v += [spot(i, j) for j in range(NY + 1) for i in range(NX + 1)]
    for j in range(NY):
        for i in range(NX): q = i0 + j * (NX + 1) + i; sack._f((q, q + 1, q + NX + 2, q + NX + 1), "TwnBlanketRed" if i in (4, 5, 38, 39) else "TwnSack", True)
    L.append(sack)
    L.append(sausage(False)); return L


def sausage(held=True):
    """A smoked sausage in butcher's paper, along y; 0 is where a hand closes round it, its end looks out at +y."""
    m = PM("SM_Dog_Sausage"); r = random.Random(2); N = 20
    path = bez((.004, -.115, 0), (-.004, -.04, 0), (-.004, .04, -.002), (.012, .128, -.010), 16); pipe(m, path, [.004, .0125, .0160] + [.0172 + .0007 * math.sin(k * 1.9) for k in range(11)] + [.0158, .0120, .0045], "TwnSausage", 16)
    (x1, y1, z1), (x0, y0, z0) = path[-1], path[-2]; d = [(x1 - x0), (y1 - y0), (z1 - z0)]; l = math.sqrt(sum(q * q for q in d)); d = [q / l for q in d]                # the twisted end with its string
    pipe(m, [(x1, y1, z1), tuple(q + e * .006 for q, e in zip((x1, y1, z1), d)), (x1 + d[0] * .016 + .003, y1 + d[1] * .016, z1 + d[2] * .016 - .003)], [.0042, .0024, .0046], "TwnSausage", 8); pipe(m, [(x1 + d[0] * .004 - .004, y1 + .004, z1), (x1 + d[0] * .004, y1 + .004, z1 + .0045), (x1 + .004, y1 + .004, z1), (x1 + .012, y1 + .010, z1 + .004)], .0011, "BldLinen", 6)
    # the paper: folds run along it, the upper edge is rolled back and torn, below it is twisted shut
    fold = [r.uniform(-.0022, .0022) for _ in range(N)]; rows = ((-.150, .012, 1.2, 0), (-.128, .0085, .8, 0), (-.108, .0185, 1.3, 0), (-.060, .0225, 1, 0), (.0, .0225, .9, 0), (.040, .0240, 1.1, .002), (.062, .0285, 1.6, .007), (.056, .0330, 1.8, .010))
    ring = [[((q + fold[k] * w + .0012 * math.sin(k * 2.4 + y * 60)) * math.cos(2 * math.pi * k / N), y + r.uniform(-e, e), (q + fold[k] * w + .0012 * math.sin(k * 2.4 + y * 60)) * math.sin(2 * math.pi * k / N)) for k in range(N)] for y, q, w, e in rows]
    for p, q in zip(ring, ring[1:]):
        for k in range(N): f = [p[k], p[(k + 1) % N], q[(k + 1) % N], q[k]]; m.face(f, "TwnPaper", True); m.face(f[::-1], "TwnPaper", True)
    for y in (-.072, -.066): pipe(m, [(.0238 * math.cos(2 * math.pi * k / 18), y, .0238 * math.sin(2 * math.pi * k / 18)) for k in range(19)], .0009, "BldLinen", 5)
    return m
