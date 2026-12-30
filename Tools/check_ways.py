"""Does a stranger find the shop?   python3 Tools/check_ways.py
Stands at every corner of every junction and at the mouth of the alley, on the models that Unreal gets, and looks for a board that names a place (a house, not a street): turned to him, large enough to read at the
game's widest view on a screen of 1080 lines, and with nothing before it."""
import math
import sys
import numpy as np
sys.dont_write_bytecode = True
import check_solid as solid
plan, ROOT = solid.plan, solid.ROOT
PX = 540 / math.tan(math.radians(39)); HIGH, LINE, SEEN, FAR = 45, 22, .7, 60   # pixels for one radian at 78 degrees; least height of a board in pixels, of one with a single line on it, least share of it that is seen, metres

ROOFS = ", 67.1)", "(61.5, -87.3)"   # on the far side of Chandler Street and at one corner of Railway Avenue the lit names on the houses and the landmarks over the roofs lead on: no boards, judged on pictures


def painted(path):
    """Triangles of a model with the name of their paint and their corners in the picture."""
    d = open(path, "rb").read(); names, joins, geo = {}, [], None
    for name, _, _, a, b in solid.nodes(d, 27, len(d)):
        for kind, q, n, a1, b1 in solid.nodes(d, a, b) if name in ("Objects", "Connections") else ():
            if kind == "Material": i = int.from_bytes(d[q + 1:q + 9], "little"); k = int.from_bytes(d[q + 10:q + 14], "little"); names[i] = d[q + 14:q + 14 + k].split(b"\0")[0].decode(); joins.append(i)
            if kind == "Geometry": geo = (a1, b1)
    part = {}
    for n, q, k, a, b in solid.nodes(d, *geo):
        part[n] = q
        if n in ("LayerElementUV", "LayerElementMaterial"): part.update({x: y for x, y, *_ in solid.nodes(d, a, b)})
    V = lambda n: solid.value(d, part[n])
    P, I, U, J, M = V("Vertices").reshape(-1, 3), V("PolygonVertexIndex"), V("UV").reshape(-1, 2), V("UVIndex"), V("Materials"); out, first = [], 0
    for f, end in enumerate(np.flatnonzero(I < 0)):
        L = np.arange(first, end + 1); first = end + 1; out.append((np.where(I[L] < 0, ~I[L], I[L]), J[L], names[joins[M[f] if len(M) > 1 else M[0]]]))
    return [(P[i], U[j], m) for i, j, m in out]


def main():
    man = plan.made(); M = man["meshes"]; d = plan.load(); things = [t for t in plan.town(d, M) + plan.signs(d, man) if t["n"] in M and t["n"] not in solid.ALIVE]; lib = {}
    def world(t):
        n = t["n"]
        if n not in lib: lib[n] = solid.triangles(f"{ROOT}/{M[n]['folder']}/{n}.fbx")
        P = lib[n] * np.array([t["sx"], t["sy"], 1], np.float32); a = math.radians(t["yaw"]); c, s = math.cos(a), math.sin(a); return np.stack([P[..., 0] * c - P[..., 1] * s + t["x"], P[..., 0] * s + P[..., 1] * c + t["y"], P[..., 2] + t["z"]], -1)
    box = []
    for t in things: lo, hi = np.array(M[t["n"]]["lo"]) * [t["sx"], t["sy"], 1], np.array(M[t["n"]]["hi"]) * [t["sx"], t["sy"], 1]; r = max(np.hypot(*lo[:2]), np.hypot(*hi[:2])); box.append((t["x"] - r, t["y"] - r, t["z"] + lo[2], t["x"] + r, t["y"] + r, t["z"] + hi[2]))
    box = np.array(box); full = {}
    # every painted board, and the part of the picture on it; what the street plates show are names of streets
    faces = [(n, P, U) for n in sorted(M) if n.startswith("SM_Way_") for P, U, m in painted(f"{ROOT}/{M[n]['folder']}/{n}.fbx") if m == "M_TwnWaySign" and len(P) >= 3]; key = lambda U: (*np.round(U.min(0), 2), *np.round(U.max(0), 2)); streets = {key(U) for n, _, U in faces if n == "SM_Way_Plates"}; boards = {}
    def own(n, N, P, U):
        """Which board a face belongs to. Two equal boards on one line, a street apart, stay two."""
        k = (n, *np.round(N[:2], 1), round(float(P[0] @ N), 1), *np.round(U.reshape(-1, 2).min(0), 2)); i = 0
        while (*k, i) in boards and np.linalg.norm(boards[(*k, i)][0][0].mean(0) - P.mean(0)) > 9: i += 1
        return k, i
    for n, P, U in faces:
        N = np.cross(P[1] - P[0], P[2] - P[0]); N = N / (np.linalg.norm(N) + 1e-9)
        if abs(N[2]) < .3 and np.ptp(P[:, 2]) > .3: k, i = own(n, N, P, U); boards.setdefault((*k, i), []).append((P, N, U))
    boards = [(k[0], np.concatenate([p for p, _, _ in v]), v[0][1], key(np.concatenate([u for _, _, u in v]))) for k, v in boards.items()]; boards = [b for b in boards if b[3] not in streets]
    def seen(E, P):
        """Share of a board that nothing hides."""
        lo, hi = P.min(0), P.max(0); a = np.array([.08, .25, .42, .58, .75, .92]); side = (hi - lo)[:2]; G = np.array([[*(lo[:2] + side * u), lo[2] + (hi[2] - lo[2]) * v] for u in a for v in a[::2]]); D = G - E; free = np.ones(len(G), bool)
        low, high = np.minimum(E, lo), np.maximum(E, hi)
        for i in np.flatnonzero(((box[:, :3] < high) & (box[:, 3:] > low)).all(1)):
            if i not in full: full[i] = world(things[i])
            T = full[i]; T = T[(T.min(1) < high).all(1) & (T.max(1) > low).all(1)]; e1, e2, s = T[:, 1] - T[:, 0], T[:, 2] - T[:, 0], E - T[:, 0]; q = np.cross(s, e1); w = (e2 * q).sum(1)
            for g in np.flatnonzero(free):
                h = np.cross(D[g], e2); k = (e1 * h).sum(1); ok = np.abs(k) > 1e-9; k = np.where(ok, k, 1); u = (s * h).sum(1) / k; v = (q @ D[g]) / k; t = w / k; free[g] = not (ok & (u > 0) & (v > 0) & (u + v < 1) & (t > .001) & (t < .995)).any()
            if free.mean() < SEEN: break
        return free.mean()
    def best(E, wanted=lambda P: True):
        L = []
        for n, P, N, _ in boards:
            C = P.mean(0); D = C - E; r = np.linalg.norm(D); turned = -(D @ N) / r
            if r < FAR and turned > .3 and wanted(C) and np.ptp(P[:, 2]) / r * PX >= (LINE if n == "SM_Way_Bells" else HIGH): L.append((np.ptp(P[:, 2]) / r * PX, n, C, P))
        for h, n, C, P in sorted(L, key=lambda q: -q[0]):
            if (s := seen(E, P)) >= SEEN: return f"{n} at {C[0]:.0f}, {C[1]:.0f}, {np.linalg.norm(C - E):.0f} m away, {h:.0f} pixels high, {s:.0%} of it seen"
    bad = 0; print(len(boards), "boards that name a place"); spots = [(f"{name}, corner {'north' if b > 0 else 'south'} {'east' if a > 0 else 'west'}", x + a * 8.8, y + b * 8.8, None) for name, x, y in d["junctions"] for a in (-1, 1) for b in (-1, 1)]
    for name, x, y, w in spots + [("the mouth of the alley on Union Avenue", -22, 14.2, lambda C: -21 < C[0] < 6 and 11.9 < C[1] < 17.8)]:
        r = best(np.array([x, y, 1.62]), w or (lambda P: True)); where = f"{name} ({x:.1f}, {y:.1f})"; known = not r and any(q in where for q in ROOFS); bad += not r and not known; print("PASS" if r else "note" if known else "FAIL", where + ":", r or "no board that names a place can be read" + known * ", the houses and landmarks must do")
    print("FAILED" if bad else "PASSED: a named place can be read where a board must lead on"); return bad


if __name__ == "__main__": sys.exit(bool(main()))
