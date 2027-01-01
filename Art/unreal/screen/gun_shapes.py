"""The outline of every gun for the screen, from the models in his hands, so that a picture on a card is the gun he gets: the gun without its five pieces, and every piece by itself, old, first and second.

blender -b --python-exit-code 3 -P Art/unreal/screen/gun_shapes.py        rewrites the lines between "gun_shapes.py begins" and "ends" in Source/NickelRain/Game/NRScreenWords.h
A sheet is 148 wide and 66 high, the muzzle looks to the left. A hole, as in a trigger guard, is opened by cutting the gun there: the two halves overlap by a hair.
"""
import os
import re
import sys
sys.argv = sys.argv[:1]; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "hands"))
import numpy as np
import make_hands as h  # noqa: E402  only its models are read

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, "..", "..", ".."); WORDS = os.path.join(ROOT, "Source", "NickelRain", "Game", "NRScreenWords.h")
GUNS = ("Alderman", "Harbor", "Riveter", "Longshore", "Sparrow", "Courier", "Doorman", "Canal")  # the order of nr::EGun
FINE, WIDE, HIGH = 12, 148, 66  # dots for one unit of the sheet


SLOTS = ("barrel", "sight", "magazine", "grip", "action", "front")  # the order of nr::EFitSlot; the bead at the muzzle is the sixth: it moves with the end of the barrel


def slot(view, g):
    """What a model of the view is, as PieceOf in NRHandsBench.h says it: (place, kind), or None."""
    t, k = view[len(GUNS[g]) + 1:], 0
    if t[:4] in ("new_", "two_"): k, t = 1 + (t[0] == "t"), t[4:]
    t = {"stock": "grip"}.get(t, t)
    if g < 4: t = {"cylinder": "magazine", "drum": "magazine", "rotor": "magazine", "hammer": "action" if g == 0 else "", "slide": "action" if g == 1 else "", "bolt": "action" if g > 1 else ""}.get(t, t)
    return (SLOTS.index(t), k) if t in SLOTS else None


def triangles(g):
    """{None: the gun without its pieces, (place, kind): a piece} as triangles on a plane, metres, the muzzle to the left."""
    out, name = {}, GUNS[g].lower(); gone = ("shell", "spent", "loader", "rounds", "tips", "ejector", "new_ejector", "two_ejector")
    def walk(i, M, is_):
        for c in h.NODES[i].get("children", []):
            n = h.NODES[c]["name"]; K = M @ h.local(c)
            if n.startswith(name + "_") and n[len(name) + 1:] in gone: continue
            now = slot(n, g) if n in h.VIEW else is_
            if "mesh" in h.NODES[c]:
                for _, P, _, _, _, _, t in h.shapes(c, K): out.setdefault(now, []).append(np.stack([P[:, 2], -P[:, 1]], 1)[t])
            walk(c, K, now)
    walk(h.AT[name], np.eye(4), None); return {k: np.concatenate(v) for k, v in out.items()}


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


def drawn(t, lo, k):
    """The outline of these triangles, and how far it reaches: left, top, right, bottom."""
    t = (t - lo) * k; at = np.floor(t.reshape(-1, 2).min(0)) - 1; size = np.ceil(t.reshape(-1, 2).max(0)).astype(int) + 2 - at.astype(int); a = np.zeros((size[1] * FINE, size[0] * FINE), bool)
    for v in (t - at) * FINE:
        x0, y0 = np.maximum(np.floor(v.min(0)).astype(int), 0); x1, y1 = np.ceil(v.max(0)).astype(int) + 1; X, Y = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5); e = [(v[(i + 1) % 3, 0] - v[i, 0]) * (Y - v[i, 1]) - (v[(i + 1) % 3, 1] - v[i, 1]) * (X - v[i, 0]) for i in range(3)]; s = np.logical_and.reduce([q >= -.5 for q in e]) | np.logical_and.reduce([q <= .5 for q in e]); a[y0:y0 + s.shape[0], x0:x0 + s.shape[1]] |= s[:a.shape[0] - y0, :a.shape[1] - x0]
    a = grown(a, FINE // 4)  # thin things, a guard or a bead, stay to be seen on a small card
    num = lambda v: f"{v:.1f}".rstrip("0").rstrip(".").replace("-0", "0") if abs(v) < .05 else f"{v:.1f}".rstrip("0").rstrip("."); text, corners = "", 0
    for b in cut(a):
        if b.sum() < FINE * FINE * .6: continue
        p = straight(outline(b), .25) + at; corners += len(p); text += "M" + "L".join(f"{num(x)} {num(y)}" for x, y in p) + "z"
    lo, hi = t.reshape(-1, 2).min(0) - .25, t.reshape(-1, 2).max(0) + .25; return text, (*lo, *hi), corners


def shape(g):
    """The gun as it is bought fills a sheet of 144 x 61; its other pieces are drawn to the same scale and may reach beyond."""
    T = triangles(g); old = np.concatenate([v for k, v in T.items() if k is None or k[1] == 0]).reshape(-1, 2); lo, hi = old.min(0), old.max(0); k = min((WIDE - 4) / (hi[0] - lo[0]), (HIGH - 5) / (hi[1] - lo[1])); rows, n = [], 0
    for key in [None] + [(s, q) for s in range(len(SLOTS)) for q in range(3)]:
        if key in T: text, box, c = drawn(T[key], lo, k); n += c; rows.append((g, *(key or (-1, 0)), box, text))
    print("GUN", GUNS[g], f"{(hi[0] - lo[0]) * 100:.0f} cm, {n} corners, {len(rows)} pieces"); return rows, k


if __name__ == "__main__":
    all_ = [shape(g) for g in range(len(GUNS))]; s = open(WORDS, encoding="utf-8", newline="").read(); nl = "\r\n" if "\r\n" in s else "\n"; a, b = s.index("// gun_shapes.py begins"), s.index("// gun_shapes.py ends")
    reach = eval(re.search(r"Reaches\[GunCount\]\[3\] = (\{.*?\}\});", open(os.path.join(os.path.dirname(WORDS), "NRHandsBench.h"), encoding="utf-8").read()).group(1).replace("{", "(").replace("}", ")"))
    new = ["// gun_shapes.py begins: the outlines of the models in his hands, the muzzle to the left. Slot -1: the gun without its five pieces; 5: the bead at the muzzle, which goes along with the end of the barrel. A, B to C, D: how far it reaches", "struct GunLine { int Gun, Slot, Kind; float A, B, C, D; const char* Svg; };", "constexpr GunLine GunPictures[] = {"]
    new += [f"\t{{{g}, {q}, {k}, " + ", ".join(f"{v:.1f}f" for v in box) + f", \"{t}\"}}," for rows, _ in all_ for g, q, k, box, t in rows] + ["};", "constexpr float GunEnds[][3] = {" + ", ".join("{" + ", ".join(f"{-v * k:.1f}f" for v in reach[g]) + "}" for g, (_, k) in enumerate(all_)) + "}; // how far the end of each barrel lies from that of the old one", ""]
    open(WORDS, "w", encoding="utf-8", newline="").write(s[:a] + nl.join(new) + s[b:]); print("SHAPES OK", sum(len(x) for x in new) // 1000, "KB")
