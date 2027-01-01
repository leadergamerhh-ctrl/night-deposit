"""The outline of every gun for the screen, from the models themselves (Art/unreal/hands/SM_Gun_*.fbx), so that a picture on a card is the gun he gets.

blender -b --python-exit-code 3 -P Art/unreal/screen/gun_shapes.py        rewrites the lines between "gun_shapes.py begins" and "ends" in Source/NickelRain/Game/NRScreenWords.h
A sheet is 148 wide and 66 high, the muzzle looks to the left. A hole, as in a trigger guard, is opened by cutting the gun there: the two halves overlap by a hair.
"""
import os
import bpy
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, "..", "..", ".."); WORDS = os.path.join(ROOT, "Source", "NickelRain", "Game", "NRScreenWords.h")
GUNS = ("Alderman", "Harbor", "Riveter", "Longshore", "Sparrow", "Courier", "Doorman", "Canal")  # the order of nr::EGun
FINE, WIDE, HIGH = 12, 148, 66  # dots for one unit of the sheet


def triangles(name):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=os.path.join(HERE, "..", "hands", f"SM_Gun_{name}.fbx")); out = []
    for o in bpy.data.objects:
        if o.type == "MESH":
            me = o.data; me.calc_loop_triangles(); v = np.array([(-(q := o.matrix_world @ p.co).x, -q.z) for p in me.vertices]); out.append(v[np.array([t.vertices[:] for t in me.loop_triangles])])
    return np.concatenate(out)


def grown(a, n):
    for _ in range(n): b = a.copy(); b[1:] |= a[:-1]; b[:-1] |= a[1:]; b[:, 1:] |= a[:, :-1]; b[:, :-1] |= a[:, 1:]; a = b
    return a


def blobs(a):
    """The connected pieces of a picture, joined by rows of dots."""
    runs, rows, up = [], [], []
    def top(i):
        while up[i] != i: i = up[i]
        return i
    last = []
    for y in range(a.shape[0]):
        d = np.diff(np.concatenate(([0], a[y].astype(np.int8), [0]))); now = []
        for s, e in zip(np.flatnonzero(d == 1), np.flatnonzero(d == -1)):
            i = len(runs); runs.append((y, s, e)); up.append(i); now.append(i)
            for j in last:
                if runs[j][1] < e and runs[j][2] > s: up[top(j)] = top(i)
        last = now
    parts = {}
    for i, r in enumerate(runs): parts.setdefault(top(i), []).append(r)
    for p in parts.values():
        b = np.zeros_like(a)
        for y, s, e in p: b[y, s:e] = True
        yield b


def outline(a):
    """Walks once around a piece without holes, along the edges of its dots."""
    y, x = np.argwhere(a)[0]; at, way, path = (x, y), (1, 0), []; start = (at, way); is_ = lambda p: 0 <= p[1] < a.shape[0] and 0 <= p[0] < a.shape[1] and a[p[1], p[0]]
    ahead = {(1, 0): ((0, -1), (0, 0)), (0, 1): ((0, 0), (-1, 0)), (-1, 0): ((-1, 0), (-1, -1)), (0, -1): ((-1, -1), (0, -1))}  # the dot to the left and to the right of the next step
    while True:
        l, r = (is_((at[0] + o[0], at[1] + o[1])) for o in ahead[way])
        if l: way = (way[1], -way[0]); path.append(at)
        elif not r: way = (-way[1], way[0]); path.append(at)
        else: at = (at[0] + way[0], at[1] + way[1])
        if (at, way) == start: return np.array(path, float) / FINE


def straight(p, most):
    """Leaves out every corner that lies closer than `most` to the line without it."""
    far = np.hypot(*(p - p[0]).T).argmax(); keep = {0, int(far)}; todo = [(0, int(far)), (int(far), len(p))]; q = np.vstack([p, p[:1]])
    while todo:
        a, b = todo.pop()
        if b - a < 2: continue
        d = q[b] - q[a]; n = np.hypot(*d) or 1; o = q[a + 1:b] - q[a]; off = np.abs(o[:, 0] * d[1] - o[:, 1] * d[0]) / n; i = int(off.argmax())
        if off[i] > most: keep.add(a + 1 + i); todo += [(a, a + 1 + i), (a + 1 + i, b)]
    return p[sorted(k % len(p) for k in keep)]


def cut(a):
    """Pieces without holes."""
    for b in blobs(a):
        air = np.pad(~b, 1, constant_values=True); holes = [h[1:-1, 1:-1] for h in blobs(air) if not h[0, 0]]; big = [h for h in holes if h.sum() > 2.5 * FINE * FINE]
        for h in holes:
            if h.sum() <= 2.5 * FINE * FINE: b = b | h
        if not big: yield b; continue
        x = int(np.argwhere(big[0])[:, 1].mean()); l, r = b.copy(), b.copy(); l[:, x + FINE // 4:] = False; r[:, :x - FINE // 4] = False; yield from cut(l); yield from cut(r)


def shape(name):
    t = triangles(name); lo, hi = t.reshape(-1, 2).min(0), t.reshape(-1, 2).max(0); size = hi - lo; k = min((WIDE - 4) / size[0], (HIGH - 5) / size[1]); t = (t - lo) * k + (2, 2.5); a = np.zeros((HIGH * FINE, WIDE * FINE), bool)
    for v in t * FINE:
        x0, y0 = np.maximum(np.floor(v.min(0)).astype(int), 0); x1, y1 = np.ceil(v.max(0)).astype(int) + 1; X, Y = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5); e = [(v[(i + 1) % 3, 0] - v[i, 0]) * (Y - v[i, 1]) - (v[(i + 1) % 3, 1] - v[i, 1]) * (X - v[i, 0]) for i in range(3)]; s = np.logical_and.reduce([q >= -.5 for q in e]) | np.logical_and.reduce([q <= .5 for q in e]); a[y0:y0 + s.shape[0], x0:x0 + s.shape[1]] |= s[:a.shape[0] - y0, :a.shape[1] - x0]
    a = grown(a, FINE // 4)  # thin things, a guard or a bead, stay to be seen on a small card
    num = lambda v: f"{v:.1f}".rstrip("0").rstrip("."); text, corners = "", 0
    for b in cut(a):
        if b.sum() < FINE * FINE * 2: continue
        p = straight(outline(b), .22); corners += len(p); text += "M" + "L".join(f"{num(x)} {num(y)}" for x, y in p) + "z"
    print("GUN", name, f"{size[0] * 100:.0f} cm, {corners} corners, {k * size[0] + 4:.0f} wide, {k * size[1] + 5:.0f} high"); return text, k * size[0] + 4, k * size[1] + 5


if __name__ == "__main__":
    all_ = [shape(g) for g in GUNS]; s = open(WORDS, encoding="utf-8", newline="").read(); nl = "\r\n" if "\r\n" in s else "\n"; a, b = s.index("// gun_shapes.py begins"), s.index("// gun_shapes.py ends")
    new = ["// gun_shapes.py begins: the outlines of the real models on a sheet of 148 x 66, the muzzle to the left, by nr::EGun. GunWide, GunHigh: how much of the sheet each one fills", "constexpr const char* GunPictures[] = {"] + [f"\t\"{t}\"," for t, *_ in all_] + ["};", "constexpr float GunWide[] = {" + ", ".join(f"{w:.0f}.f" for _, w, _ in all_) + "}, GunHigh[] = {" + ", ".join(f"{h:.0f}.f" for *_, h in all_) + "};", ""]
    open(WORDS, "w", encoding="utf-8", newline="").write(s[:a] + nl.join(new) + s[b:]); print("SHAPES OK")
