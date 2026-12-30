"""The crew's gloves as the player sees them all evening: black driving gloves of thin leather with seams, stitches, creases, knuckles and a strap at the wrist.
Same bones and the same hand as glove() in arsenal.py, so every grip still fits. Finer shape, and one picture of its own (colour, slope, roughness and dark corners) that both hands share.
Used by Art/unreal/hands/make_hands.py. Metres; x along the fingers, y to the thumb, z out of the back of the hand, wrist at 0."""
import numpy as np
import bpy
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
from kit import arsenal as a, characters as c

K = .001
TRIS = 8800
SIZE = 2048
NAMES = ("thumb", "index", "middle", "ring", "pinky")
STRAP = (-.0345, -.0165)                                                    # the strap runs round the wrist between these two
SNAP = V((-.0255, -.0045, 0))
RIBS = {"index": 11, "middle": 3, "ring": -5, "pinky": -12}                 # where the three points on the back begin
sin = np.sin


def frames():
    """Of every finger: its joints, its radii, and for each link the way ahead and the way up (out of the back)."""
    F = {}
    for k in NAMES:
        P = np.array([[*(q * K)] for q in a.BJ[k]]); r = np.array(a.TH_R if k == "thumb" else a.FING[k][3]) * K; X = np.diff(P, axis=0); L = np.linalg.norm(X, axis=1); X /= L[:, None]
        up = np.array([0, 0, 1.0]) if k != "thumb" else -np.array(a._p[:]); U = up - X * (X @ up)[:, None]; U /= np.linalg.norm(U, axis=1)[:, None]; F[k] = (P, r, L, X, U)
    return F


F = frames()


def along(k, p):
    """Every point beside finger k: metres from its first joint, angle round it (0 on the back, positive to its left side) and distance from its middle line."""
    P, r, L, X, U = F[k]; best = np.full(len(p), 9.0); s, t = np.zeros(len(p)), np.zeros(len(p)); at = 0.0
    for i in range(3):
        d = p - P[i]; u = d @ X[i]; uc = np.clip(u, -.03 if i == 0 else 0, L[i] + (.02 if i == 2 else 0)); e = d - uc[:, None] * X[i]; h = np.linalg.norm(e, axis=1); m = h < best; Y = np.cross(U[i], X[i])
        best[m] = h[m]; s[m] = at + uc[m]; t[m] = np.arctan2(e[m] @ Y, e[m] @ U[i]); at += L[i]
    return s, t, best


def field():
    old, P = a.glove_field()

    def f(x, y, z):
        d = old(x, y, z)
        for k in NAMES[1:]:                                                 # the knuckles of the fist stand out of thin leather
            q = P[k][0]; r = a.FING[k][3][0] * K; d = c.smin(d, c.ell(x, y, z, (q.x - .0005, q.y, q.z + r * .66), (r * 1.05, r * .80, r * .72)), .0045)
        w = np.minimum(np.minimum(x - STRAP[0], STRAP[1] - x) / .0009, 1.0); d = d - .0011 * np.clip(w + .5, 0, 1)   # the strap lies on the leather
        ax = np.abs(x + .0135 - .0045); vent = c.smax(ax - .0075, np.abs(y + .0045) - .0016 - .16 * np.maximum(-(x + .004), 0), .001); return c.smax(d, -np.maximum(vent, .0010 - z), .0008)  # the slit on the back, which the strap closes
    return f


def noise(p, size, seed=0):
    q = p / size + seed * 17.31; i = np.floor(q); f = q - i; f = f * f * (3 - 2 * f); i = i.astype(np.int64)
    def h(o): n = (i[:, 0] + o[0]) * 73856093 ^ (i[:, 1] + o[1]) * 19349663 ^ (i[:, 2] + o[2]) * 83492791; n = (n ^ (n >> 13)) * 1274126177; return ((n ^ (n >> 16)) & 0xffff) / 65535.0
    r = 0
    for o in np.ndindex(2, 2, 2): r = r + h(o) * np.prod([f[:, k] if o[k] else 1 - f[:, k] for k in range(3)], axis=0)
    return r * 2 - 1


S = lambda lo, hi, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - lo) / (hi - lo), 0, 1))   # noqa: E731
bump = lambda x, w: np.exp(-(x / w) ** 2)                                    # noqa: E731
wrap = lambda x: (x + np.pi) % (2 * np.pi) - np.pi                           # noqa: E731


def sewn(off, s, pitch=.0030, gap=.0015, groove=.00042):
    """A seam at off = 0 that runs along s, a row of stitches on each side -> height, how much thread, how dark."""
    h = -groove * bump(off, .00055) + .00016 * bump(np.abs(off) - .0009, .0006); st = np.zeros_like(off)
    if gap: row = np.abs(np.abs(off) - gap); on = S(.16, .26, np.abs((s / pitch) % 1 - .5)); st = (1 - S(.00028, .00046, row)) * (1 - on); h = h - .00010 * bump(row, .0007) + .00030 * st
    return h, st, bump(off, .0006)


def skin_of(p, n):
    """What the leather does at each point: height in metres, thread 0..1, dark 0..1, worn 0..1."""
    N = len(p); h, th, dk, wr = np.zeros(N), np.zeros(N), np.zeros(N), np.zeros(N); x, y, z = p.T; D = {k: along(k, p) for k in NAMES}
    which = np.argmin([D[k][2] - F[k][1][1] * 1.0 for k in NAMES], 0); back = S(.1, .5, n[:, 2])
    def add(q, m): nonlocal h, th, dk; h, th, dk = h + q[0] * m, np.maximum(th, q[1] * m), np.maximum(dk, q[2] * m)
    for i, k in enumerate(NAMES):
        s, t, e = D[k]; P, r, L, X, U = F[k]; me = which == i; lo = .014 if k != "thumb" else .012; m = me * S(lo - .004, lo + .002, s); rad = np.interp(s, [0, L[0], L[0] + L[1], L.sum()], r)
        for side in (-1, 1):                                                # the strips between the fingers: a seam on both sides, a little to the back
            add(sewn(wrap(t - side * 1.02) * rad, s, gap=.0014), m * (1 - S(L.sum() - .001, L.sum() + .004, s)))
        for j, q in ((0, 0.), (1, L[0]), (2, L[0] + L[1])):                 # creases where the finger bends: fine over the knuckle, deep in the palm side
            if j == 0 and k == "thumb": continue
            u = s - q + .0011 * noise(p, .006, i * 3 + j) + .0005 * noise(p, .0022, i + 5); top = S(-.1, .7, np.cos(t)); w = .0068 if j else .0075
            h += me * bump(u, w) * (-.00026 * top * S(.05, .9, .5 + .5 * sin(u * 2350)) - .00055 * (1 - top) * bump(((u + .0021) % .0042) - .0021, .0006))
            dk = np.maximum(dk, me * (1 - top) * .6 * bump(u, w) * bump(((u + .0021) % .0042) - .0021, .0007)); wr = np.maximum(wr, me * top * bump(u, .0062) * S(.45, .95, np.cos(t)) * .8)
        wr = np.maximum(wr, me * S(L.sum() - .010, L.sum() + .002, s) * .9)
        h += me * .00016 * noise(np.stack([s * 1.0, t * rad * .28, e * .3], 1), .0024, i + 9) * S(-.3, .9, np.abs(sin(t)))   # leather that hangs a little across
    for k, y0 in RIBS.items():                                               # three points: a ridge between two rows of stitches
        q = a.BJ[k][0] * K; A = np.array([.020, y0 * K, 0]); B = np.array([q.x - .015, q.y * .97, 0]); d = (B - A)[:2]; l = np.hypot(*d); d /= l; v = np.stack([x, y], 1) - A[:2]; s = v @ d; o = v @ [-d[1], d[0]]; m = back * S(-.002, .001, s) * (1 - S(l - .001, l + .002, s))
        if k == "ring": continue
        row = np.abs(np.abs(o) - .0021); st = (1 - S(.00028, .00046, row)) * (1 - S(.16, .26, np.abs((s / .0030) % 1 - .5))); h += m * (.00062 * bump(o, .0009) - .00016 * bump(row, .0007) + .0003 * st); th = np.maximum(th, st * m); dk = np.maximum(dk, m * .5 * bump(row, .0008))
    edge = np.minimum(x - STRAP[0], STRAP[1] - x); ang = np.arctan2(z, y); s = ang * .0275; on = S(-.0004, .0004, edge)
    row = np.abs(edge - .0021); st = (1 - S(.00030, .00048, row)) * (1 - S(.16, .26, np.abs((s / .0031) % 1 - .5))) * on; h += .0003 * st - .00012 * on * bump(row, .0008); th = np.maximum(th, st); dk = np.maximum(dk, bump(edge + .0005, .0007) * .9)
    th_ = S(.0, .02, x) * (1 - S(.03, .055, x)) * (z > -.02); m = which == 0; s0 = D["thumb"][0]; add(sewn(s0 + .001 + .004 * sin(D["thumb"][1]), D["thumb"][1] * .0165, gap=.0015), m * (D["thumb"][2] < .024) * S(-.4, .2, -np.cos(D["thumb"][1]) + .5))   # the thumb is set in with a round seam
    add(sewn(z + .0015 + .002 * sin(x * 60), x, gap=.0014), (y < -.020) * S(-.012, -.008, x) * (1 - S(.066, .072, x)))        # the seam down the outer edge
    palm = S(.1, .6, -n[:, 2]) * (x > -.01) * (x < .10)
    for x0, sl, bend in ((.078, .10, 9), (.060, -.25, 14), (.030, -.9, 10)): u = x - x0 - sl * y - bend * y * y + .002 * noise(p, .012, 3); h -= .00045 * palm * bump(u, .0011); dk = np.maximum(dk, palm * .4 * bump(u, .0013))
    pull = noise(np.stack([x * .35, y, z], 1), .0048, 2) * S(-.015, .0, x) * (1 - S(.02, .06, x)); h += .00022 * pull * (1 - .5 * palm)
    fold = bump(x + .006, .010) * (1 - on) * S(.2, 1, .5 + .5 * sin(x * 1500 + 3 * noise(p, .012, 4))); h -= .00030 * fold
    g = np.abs(noise(p, .00105, 6)) * .6 + np.abs(noise(p, .00052, 7)) * .4; quiet = (1 - th) * (1 - .55 * wr); h += .000050 * (g - .3) * quiet   # the grain itself
    wr = np.clip(wr * (.65 + .6 * noise(p, .0045, 8)) + .10 * S(.2, .8, noise(p, .017, 9)), 0, 1); return h, th, np.clip(dk, 0, 1), wr


def shape(quick=False):
    f = field(); rest, P = a.glove_field()
    def dense(p): return .30 + .42 * S(.070, .10, p[:, 0]) + .28 * S(.004, .014, p[:, 2]) * (p[:, 0] > .07) * (p[:, 0] < .11) + .55 * ((p[:, 0] > STRAP[0] - .014) & (p[:, 0] < .004))
    p = c.sculpt(f, (-.078, -.072, -.080), (.222, .118, .046), .0019 if quick else .0014, TRIS, "A_Glove", [], dense, None, ne=.0007)
    keep = a.glove_field; was = c.sculpt
    try:                                                                    # weights by the rule of the first glove
        c.sculpt = lambda *_, **__: p; _, W = a.glove()
    finally: c.sculpt = was
    assert a.glove_field is keep; return p, W


def flat(p):
    """Lays the leather out flat, cut where a glove is cut -> place on the picture for each corner of each triangle."""
    me = bpy.data.meshes.new("flat"); me.from_pydata(p.v.tolist(), [], [t[:3] for t in p.f]); o = bpy.data.objects.new("flat", me); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active = o; o.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.smart_project(angle_limit=1.12, island_margin=.004, area_weight=.4, correct_aspect=True, scale_to_bounds=False); bpy.ops.object.mode_set(mode="OBJECT")
    uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers.active.data.foreach_get("uv", uv); T = np.array([t[:3] for t in p.f]); assert (np.array([l.vertex_index for l in me.loops]).reshape(-1, 3) == T).all(); bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
    return uv.reshape(-1, 3, 2).astype(float), T


def paint(P, N, T, uv, size=SIZE):
    """Fills the picture triangle by triangle: colour (sRGB) with dark corners in it, slope with green up, roughness -> two pictures."""
    hit = np.full((size, size), -1, np.int32); bary = np.zeros((size, size, 3), np.float32); q = uv * size - .5
    for i, t in enumerate(q):
        lo = np.maximum(np.floor(t.min(0) - 1), 0).astype(int); hi = np.minimum(np.ceil(t.max(0) + 1), size - 1).astype(int); X, Y = np.meshgrid(np.arange(lo[0], hi[0] + 1), np.arange(lo[1], hi[1] + 1)); e1, e2 = t[1] - t[0], t[2] - t[0]; k = e1[0] * e2[1] - e1[1] * e2[0]
        if abs(k) < 1e-9: continue
        a_, b_ = X - t[0, 0], Y - t[0, 1]; u = (a_ * e2[1] - b_ * e2[0]) / k; v = (b_ * e1[0] - a_ * e1[1]) / k; m = (u > -.02) & (v > -.02) & (u + v < 1.02); m &= (hit[Y, X] < 0) | ((u >= 0) & (v >= 0) & (u + v <= 1)); hit[Y[m], X[m]] = i; bary[Y[m], X[m]] = np.stack([1 - u - v, u, v], -1)[m]
    ys, xs = np.nonzero(hit >= 0); t = hit[ys, xs]; b = bary[ys, xs].astype(float); C = P[T[t]]; p = (C * b[..., None]).sum(1); n = (N[T[t]] * b[..., None]).sum(1); n /= np.linalg.norm(n, axis=1, keepdims=True)
    e1, e2 = P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]; d1, d2 = uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0]; k = d1[:, 0] * d2[:, 1] - d1[:, 1] * d2[:, 0]; k = np.where(np.abs(k) < 1e-14, 1e-14, k); tan = (e1 * d2[:, 1:] - e2 * d1[:, 1:]) / k[:, None]; bit = (e2 * d1[:, :1] - e1 * d2[:, :1]) / k[:, None]
    smooth = np.zeros((len(P), 3)); [np.add.at(smooth, T[:, j], tan / np.maximum(np.linalg.norm(tan, axis=1, keepdims=True), 1e-9)) for j in range(3)]
    X = tan[t]; X = X - n * (X * n).sum(1, keepdims=True); X /= np.maximum(np.linalg.norm(X, axis=1, keepdims=True), 1e-9); Y = np.cross(n, X); Y *= np.sign((Y * bit[t]).sum(1, keepdims=True)); e = .00012
    h = lambda q: skin_of(q, n)[0]; H, th, dk, wr = skin_of(p, n); gx = (h(p + X * e) - h(p - X * e)) / (2 * e); gy = (h(p + Y * e) - h(p - Y * e)) / (2 * e)  # noqa: E731
    s = np.stack([-gx, -gy, np.ones(len(p))], 1); s /= np.linalg.norm(s, axis=1, keepdims=True)
    tree = BVHTree.FromPolygons([V(v) for v in P], T.tolist()); ray = np.random.default_rng(5).normal(size=(40, 3)); ray /= np.linalg.norm(ray, axis=1, keepdims=True); ao = np.empty(len(P))
    for i, (v, m) in enumerate(zip(P, N)):
        w = ray * np.where(ray @ m < 0, -1, 1)[:, None]; g = w @ m; o = V(v + m * .0006); ao[i] = sum(gg * (1 if tree.ray_cast(o, V(r), .035)[0] is None else 0) for r, gg in zip(w, g)) / g.sum()
    ao = (ao[T[t]] * b).sum(1); line = S(.35, 1, ao) * .5 + .5
    base = np.array([.0165, .0140, .0145]); worn = np.array([.050, .040, .035]); thread = np.array([.26, .185, .11]); col = base * (1 + .20 * noise(p, .009, 11))[:, None]; col = col + (worn - col) * (wr * .75)[:, None]; col = col * (1 - .75 * dk)[:, None]; col = col + (thread * (.85 + .3 * noise(p, .0012, 12))[:, None] - col) * th[:, None]; col = col * line[:, None]
    ro = .47 + .07 * noise(p, .006, 13) - .10 * wr + .28 * th + .22 * dk; C, R = np.zeros((size, size, 3)), np.zeros((size, size, 3)); C[ys, xs] = np.where(col <= .0031308, col * 12.92, 1.055 * np.maximum(col, 1e-9) ** (1 / 2.4) - .055); R[ys, xs] = np.stack([s[:, 0] * .5 + .5, s[:, 1] * .5 + .5, np.clip(ro, .2, 1)], 1)
    full = hit >= 0
    for _ in range(10):                                                      # a little over the edges, so that no seam shows from afar
        g = np.zeros_like(C); r = np.zeros_like(R); k = np.zeros((size, size))
        for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)): m = np.roll(full, (dy, dx), (0, 1)); g += np.roll(C, (dy, dx), (0, 1)) * m[..., None]; r += np.roll(R, (dy, dx), (0, 1)) * m[..., None]; k += m
        m = ~full & (k > 0); C[m] = g[m] / k[m][:, None]; R[m] = r[m] / k[m][:, None]; full |= m
    C[~full] = C[hit >= 0].mean(0); R[~full] = (.5, .5, .5); n3 = np.sqrt(np.clip(1 - (R[..., 0] * 2 - 1) ** 2 - (R[..., 1] * 2 - 1) ** 2, 0, 1)); print("glove picture", round(float((hit >= 0).mean()) * 100), "% used", flush=True)
    return C, np.stack([R[..., 0], R[..., 1], n3 * .5 + .5], -1), np.repeat(R[..., 2:], 3, 2)                                 # row 0 is the bottom of the picture (v = 0)


def snap():
    """The press stud on the strap: metal, on the back of the wrist."""
    f = field(); z = np.linspace(.006, .04, 700); d = f(np.full(700, SNAP.x), np.full(700, SNAP.y), z); top = z[np.argmax(d > 0)]
    return c.lathe([(.0052, -.0012), (.0052, .0004), (.0046, .0010), (.0040, .0011), (.0034, .0008), (.0026, .0013), (.0012, .0016), (.0002, .0016)], "G_Brass", c.aim((SNAP.x, SNAP.y, top), V((0, -.08, 1)).normalized()), 18, None, 45)


# ---------------------------------------------------------------- at the wheel
def on_wheel(rim, tube, at=58, lean=60, cant=28, palm=(80, 2, -28)):
    """Right hand round the rim of a steering wheel, in the frame of the wheel (x right, y up, z to the driver; metres) -> where the hand is, and the bend of its fingers in degrees.
    at: how far from the top of the wheel; lean: how much the hand reaches over the rim from outside; cant: how much the knuckles turn along it."""
    t = np.radians(at); out, on, to = np.array([np.sin(t), np.cos(t), 0]), np.array([-np.cos(t), np.sin(t), 0]), np.array([0, 0, 1.0]); q, w = np.radians(lean), np.radians(cant)
    x, z = -to * np.cos(q) + out * np.sin(q), out * np.cos(q) + to * np.sin(q); x, y = x * np.cos(w) + on * np.sin(w), on * np.cos(w) - x * np.sin(w); H = np.eye(4); H[:3, 0], H[:3, 1], H[:3, 2] = x, y, z; H[:3, 3] = out * rim - H[:3, :3] @ (np.array(palm) * K)
    def off(p): p = np.asarray(p) @ H[:3, :3].T + H[:3, 3]; return np.hypot(np.hypot(p[..., 0], p[..., 1]) - rim, p[..., 2]) - tube  # noqa: E731
    pose = {k: list(v) for k, v in a.REST.items()}; gap = lambda k, i: min(float(off(np.array(J[i].lerp(J[i + 1], u)) * K)) - (r[i] + (r[i + 1] - r[i]) * u) * K for u in (.25, .5, .75, 1.0) for J, r in [(a.fk(pose)[1][k], a.TH_R if k == "thumb" else a.FING[k][3])])  # noqa: E731
    for k in NAMES[1:]:                                                      # each joint closes until its own link lies on the rim: the leather gives a millimetre
        for i, most in enumerate((80, 100, 62)):
            pose[k][i] = 4
            while pose[k][i] < most and gap(k, i) > -.0010: pose[k][i] += 1
    def thumb(q):
        pose["thumb"] = list(q); J = a.fk(pose)[1]["thumb"]; g = [gap("thumb", i) for i in range(3)]; e = J[3] - J[1]; way = float((H[:3, :3] @ np.array(e / e.length)) @ on); tip = float((H[:3, :3] @ np.array(J[3]) * K + H[:3, 3]) @ to)
        return sum((v + .0008) ** 2 * (w if v > -.0008 else 6) for v, w in zip(g, (0, .06, 1.2))) * 1e6 + 26 * (1 - way) + 900 * max(0, -tip) + .0009 * float(np.square(np.array(q) - (18, 0, 6, 16, 14)).sum())
    best = min((thumb(q), q) for q in ((u, v, f, 14, 12) for u in range(-20, 71, 10) for v in range(-40, 41, 10) for f in (-10, 5, 20)))   # the thumb lies along the rim, on the side of the driver
    for by in (6, 3, 1):
        while True:
            to_ = min((thumb(q), q) for q in (tuple(min(hi, max(lo, v + d * (n == m))) for m, (v, lo, hi) in enumerate(zip(best[1], (-20, -45, -14, 0, 0), (72, 45, 40, 58, 62)))) for n in range(5) for d in (-by, by)))
            if to_[0] >= best[0] - 1e-9: break
            best = to_
    pose["thumb"] = best[1]; return H, pose, best


def turns(pose, left=False):
    """The turn of every finger bone under the one before it, as the clips store it: {bone: (x, y, z, w)}."""
    B = a.fk(pose)[0]; out = {}
    for k in NAMES:
        for i in (1, 2, 3): m = B[f"{k}_{i}"].to_3x3(); q = (B[f"{k}_{i - 1}"].to_3x3().inverted() @ m if i > 1 else m).to_quaternion(); out[f"{k}_{i}"] = (-q.x, q.y, -q.z, q.w) if left else (q.x, q.y, q.z, q.w)
    return out
