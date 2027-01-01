"""What hangs out of the fronts of the houses, as a few boxes, for the eye behind the car in Unreal: the rules know only walls, but awnings, canopies, bays and stairs are drawn before them, and the boards that show the way hang over the pavements.
Run after every change of a model on a front, of a board or of the plan:  python3 Art/view_shapes.py          (needs no Blender; reads the .fbx files that Unreal gets, writes Source/NickelRain/Trial/NRViewShapes.h)
With the word check behind it nothing is written: it fails when the file is older than the models. Tools/check_solid.py asks for that every time."""
import json
import os
import sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE); sys.dont_write_bytecode = True; sys.path[:0] = [ROOT + "/Tools"]
import check_solid as drawn
CX, CZ, CY, Z0, Z1, LEAST = .5, .25, .2, .8, 6.6, .12       # cells along the front, up and out; heights an eye can have; what sticks out less than LEAST is wall


def model(n): return drawn.triangles(f"{ROOT}/{MAN['meshes'][n]['folder']}/{n}.fbx")     # as Unreal gets it


def front(name, out=None):
    """How far the model comes out in front of its wall, cell by cell."""
    T = model(name); T = T[(T[:, :, 1].min(1) < -LEAST) & (T[:, :, 2].max(1) > Z0) & (T[:, :, 2].min(1) < Z1)]
    if out is None: out = np.zeros((44, int((Z1 - Z0) / CZ) + 1))
    for t in T:
        n = int(max(np.linalg.norm(t[1] - t[0]), np.linalg.norm(t[2] - t[0]), np.linalg.norm(t[2] - t[1])) / .1) + 2; u, v = np.meshgrid(np.linspace(0, 1, n), np.linspace(0, 1, n)); k = u + v <= 1.0001; p = t[0] + u[k][:, None] * (t[1] - t[0]) + v[k][:, None] * (t[2] - t[0])
        p = p[(p[:, 1] < -LEAST) & (p[:, 2] > Z0) & (p[:, 2] < Z1)]; np.maximum.at(out, ((p[:, 0] / CX + 22).astype(int).clip(0, 43), ((p[:, 2] - Z0) / CZ).astype(int)), -p[:, 1])
    return out


def boxes(o):
    """The cells as few boxes from the wall outwards: x0, x1, out, z0, z1."""
    q = np.ceil(o / CY).astype(int); L = []
    for i in range(q.shape[0]):
        for k in range(q.shape[1]):
            d = q[i, k]
            if not d: continue
            a, b = i, k
            while b + 1 < q.shape[1] and q[i, b + 1] == d: b += 1
            while a + 1 < q.shape[0] and (q[a + 1, k:b + 1] == d).all(): a += 1
            L.append(((i - 22) * CX - .1, (a - 21) * CX + .1, o[i:a + 1, k:b + 1].max() + .12, Z0 + k * CZ - .12, Z0 + (b + 1) * CZ + .12)); q[i:a + 1, k:b + 1] = 0
    return L


def grains(T, low=Z0):
    """Triangles as few boxes made of cells of a quarter of a metre, above a height: x0, x1, out, z0, z1, from where on out."""
    full, row = set(), []
    for q in T[(T[:, :, 2].max(1) > low) & (T[:, :, 2].min(1) < Z1)]:
        n = int(max(np.linalg.norm(q[1] - q[0]), np.linalg.norm(q[2] - q[0]), np.linalg.norm(q[2] - q[1])) / .1) + 2; u, v = np.meshgrid(np.linspace(0, 1, n), np.linspace(0, 1, n)); k = u + v <= 1.0001
        p = q[0] + u[k][:, None] * (q[1] - q[0]) + v[k][:, None] * (q[2] - q[0]); p = p[(p[:, 2] > low) & (p[:, 2] < Z1)] - (0, 0, low); full |= set(map(tuple, np.floor(p / CZ + 1e-4).astype(int)))
    while full:                              # each box grows from the first corner as far as it can
        a = min(full); e = [*a]
        for i in (2, 1, 0):
            while all(c in full for c in [tuple(e[j] + 1 if j == i else c[j] for j in range(3)) for c in cells(a, e) if c[i] == e[i]]): e[i] += 1
        full -= set(cells(a, e)); row.append((a[0] * CZ - .1, (e[0] + 1) * CZ + .1, -a[1] * CZ + .1, low + a[2] * CZ - .1, low + (e[2] + 1) * CZ + .1, -(e[1] + 1) * CZ - .1))
    return row


def cells(a, e): return [(x, y, z) for x in range(a[0], e[0] + 1) for y in range(a[1], e[1] + 1) for z in range(a[2], e[2] + 1)]


def boards():
    """The signs of the way as Unreal gets them (SM_Way_*): what hangs together is one board. And what the rules leave out of the things on the street, from the height on where they stop knowing them."""
    man = MAN; b = P0["bounds"]; out = []
    for t in drawn.plan.signs(P0, man):
        if t["move"] or t["n"] in ("SM_Way_Corners", "SM_Way_Chalk") or t["n"].startswith("SM_Bill_"): continue     # far roofs, and what lies flat on a wall: chalk and posters
        T = model(t["n"]) * np.array([t.get("sx", 1), t.get("sy", 1), 1], np.float32) + np.array([0, 0, t["z"]], np.float32); G = []; c, s = np.cos(np.radians(t["yaw"])), np.sin(np.radians(t["yaw"]))     # in its own frame; its place and turn go into the list
        for q in T[(T[:, :, 2].max(1) > Z0) & (T[:, :, 2].min(1) < Z1)]:
            g, lo, hi, rest = [q], q.min(0) - .15, q.max(0) + .15, []
            for h in G:
                if (h[1] <= hi).all() and (h[2] >= lo).all(): g += h[0]; lo, hi = np.minimum(lo, h[1]), np.maximum(hi, h[2])
                else: rest.append(h)
            G = rest + [(g, lo, hi)]
        for g, lo, hi in G: x, y = np.round((lo + hi)[:2] / 2, 2); out.append((round(float(t["x"] + x * c - y * s), 2), round(float(t["y"] + x * s + y * c), 2), t["yaw"], grains(np.array(g) - np.array([x, y, 0], np.float32))))
    for n, low in ABOVE.items():
        new = n + "_New" if n + "_New" in man["meshes"] else n
        for sx in sorted({p.get("sx", 1) for p in P0["props"] if p["n"] == n}): row = grains(model(new) * np.array([sx, 1, 1], np.float32), low); out += [(p["x"], p["y"], p["yaw"], row) for p in P0["props"] if p["n"] == n and p.get("sx", 1) == sx and p["z"] < 1]
    h = next(q for q in P0["buildings"] if q.get("id") == "hideout"); T = model("SM_Bld_Hideout_New"); out.append((h["x"], h["y"], h["yaw"], grains(T[T[:, :, 1].max(1) < .6]))); out.append((h["x"], h["y"], h["yaw"], grains(model("SM_Hideout_Lane"), 2.2))); print("front of the hideout", len(out[-2][3]), "boxes, its lane", len(out[-1][3]))     # the wall with the gate, as cells, so that the gate stays open
    return [q for q in out if q[3] and b[0] < q[0] < b[2] and b[1] < q[1] < b[3]]


ABOVE = {"SM_StreetLamp": 3.3, "SM_TrafficSignal": 3.6, "SM_StreetClock": 4.1, "SM_Elevated_Bay": 4.0, "SM_WaterTower": Z0}


def posts(name, z=1.45):
    """The posts of an open front at the height of the eye: from where to where along it each goes, and how deep they stand in the room."""
    T = model(name); T = T[(T[:, :, 2].min(1) < z) & (T[:, :, 2].max(1) > z) & (np.abs(T[:, :, 0]).max(1) < 5.01)]; P = [(q[:, 0].min(), q[:, 0].max(), q[:, 1].max()) for q in T if .2 < q[:, 1].max() < .5 and np.ptp(q[:, 1]) < .001]; deep = max(p[2] for p in P); out = []
    for a, b, _ in sorted(p for p in P if p[2] > deep - .01):
        if out and a < out[-1][1] + .02: out[-1][1] = max(out[-1][1], b)
        else: out.append([a, b])
    return out, deep


P0 = json.load(open(HERE + "/kit_data/district.json")); MAN = drawn.plan.made()
B = json.load(open(HERE + "/kit_data/district.json"))["buildings"]; name = lambda b: "Hideout" if b.get("id") == "hideout" else b["kind"]; kinds = sorted({name(b) for b in B}); rows, first = [], [0]
for k in kinds:
    o = front("SM_Bld_" + k) if k != "Hideout" else np.zeros((44, 24))     # he drives in there
    if k != "Hideout" and "SM_House_" + k in MAN["meshes"]: front("SM_House_" + k, o)     # the one with its doors taken out
    for i in range(3): front(f"SM_Name_{k}_{i}", o) if f"SM_Name_{k}_{i}" in MAN["meshes"] else 0
    rows += boxes(o); first.append(len(rows)); print(k, first[-1] - first[-2], "boxes")
rows.append((-7, 7, .1, 0, 5)); first.append(len(rows)); kinds.append("Room"); POST = posts("SM_House_Cafe"); H = [(b, name(b)) for b in B] + [(b, "Room") for b in B if b.get("room") and name(b) != "Hideout"]     # no car goes in, so the eye does not look in through the open front either
N0, BOARDS = len(rows), boards(); kinds_, spots = [], []
for x, y, a, q in BOARDS:
    key = [tuple(round(v, 2) for v in r) for r in q]
    if key not in kinds_: kinds_.append(key); rows += key; first.append(len(rows))
    spots.append((x, y, a, len(kinds) + kinds_.index(key)))
print(len(BOARDS), "boards of", len(kinds_), "shapes,", len(rows) - N0, "boxes")
f = lambda v: f"{v:.2f}".rstrip("0").rstrip(".") + ("f" if "." in f"{v:.2f}".rstrip("0").rstrip(".") else ".f"); wrap = lambda L, n: ",\n\t".join(", ".join(L[i:i + n]) for i in range(0, len(L), n))
TEXT = f"""// Made by Art/view_shapes.py, do not edit: what hangs out of the fronts of the houses, for the eye behind the car. The rules know only the walls.
#pragma once
#include "Trial/NRTrialMath.h"
namespace nrt {{
struct Hang {{ float X0, X1, Out, Z0, Z1, In = 0.f; }};       // in the frame of a house: along the front, how far out of it, up, and from where on out
struct Front {{ float X, Y, Yaw; int Kind; }};
constexpr Hang Hangs[] = {{\n\t{wrap(["{" + ", ".join(map(f, r)) + "}" for r in rows], 5)}}};
constexpr int HangFrom[] = {{{", ".join(map(str, first))}}}; // {", ".join(kinds)}, then the boards
constexpr Front Fronts[] = {{\n\t{wrap(["{" + ", ".join((f(b["x"]), f(b["y"]), f(b["yaw"]), str(kinds.index(k)))) + "}" for b, k in H], 8)}}};
constexpr Front Boards[] = {{\n\t{wrap(["{" + ", ".join((f(x), f(y), f(a), str(k))) + "}" for x, y, a, k in spots], 8)}}};
constexpr float CafePosts[][2] = {{{", ".join("{" + f(a) + ", " + f(b) + "}" for a, b in POST[0])}}};
// How far of the way from A to B nothing hangs, 0..1. What A itself stands in does not count.
inline float Hanging(nr::Pt A, float ZA, nr::Pt B, float ZB) {{
	float Best = 1.f; const auto Try = [&](const Front& H) {{ const float X = A.X - H.X, Y = A.Y - H.Y; if (X * X + Y * Y > 26.f * 26.f) return;
		const float C = std::cos(H.Yaw * 0.01745329f), S = std::sin(H.Yaw * 0.01745329f), O[3] = {{X * C + Y * S, Y * C - X * S, ZA}}, D[3] = {{(B.X - A.X) * C + (B.Y - A.Y) * S, (B.Y - A.Y) * C - (B.X - A.X) * S, ZB - ZA}};
		for (int I = HangFrom[H.Kind]; I < HangFrom[H.Kind + 1]; ++I) {{ const Hang& G = Hangs[I]; const float Lo[3] = {{G.X0, -G.Out, G.Z0}}, Hi[3] = {{G.X1, -G.In, G.Z1}}; float T0 = -1.f, T1 = Best; for (int K = 0; K < 3 && T0 < T1; ++K) {{ if (std::fabs(D[K]) < 1e-6f) {{ if (O[K] < Lo[K] || O[K] > Hi[K]) T1 = -2.f; continue; }} const float U = (Lo[K] - O[K]) / D[K], V = (Hi[K] - O[K]) / D[K]; T0 = std::max(T0, std::min(U, V)); T1 = std::min(T1, std::max(U, V)); }} if (T0 < T1 && T0 > 0.f) Best = T0; }} }};
	for (const Front& H : Fronts) Try(H); for (const Front& H : Boards) Try(H); return Best;
}}
// Metres to what stands inside or before a front and is not in the rules, never more than Most: the handrails of a stoop, higher than the rules have the stoop, and the posts between the windows of a cafe, 18 cm deeper than its wall. For the eye on foot.
inline float RailGap(float X, float Y, float Z, float Most) {{
	float D = Most; if (Z < 3.35f + Most) for (const Front& H : Fronts) if (H.Kind == {kinds.index("Tenement")} || H.Kind == {kinds.index("Cafe")}) {{ const bool bCafe = H.Kind == {kinds.index("Cafe")}; const float A = X - H.X, B = Y - H.Y; if (A * A + B * B > (bCafe ? 36.f : 9.f)) continue; const float C = std::cos(H.Yaw * 0.01745329f), S = std::sin(H.Yaw * 0.01745329f), U = A * C + B * S, V = B * C - A * S;
		if (!bCafe) D = std::min(D, std::hypot(std::max({{1.09f - std::fabs(U), 0.f, std::fabs(U) - 1.15f}}), std::max({{-1.14f - V, 0.f, V}}), std::max(0.f, Z - 1.46f)));
		else for (const auto& P : CafePosts) D = std::min(D, std::hypot(std::max({{P[0] - U, 0.f, U - P[1]}}), std::max({{-V, 0.f, V - {POST[1]:.2f}f}}), std::max(0.f, Z - 3.35f))); }} return D;
}}
}} // namespace nrt
"""
FILE = ROOT + "/Source/NickelRain/Trial/NRViewShapes.h"
if "check" in sys.argv: same = open(FILE).read() == TEXT; print("the eye's list of what hangs from the fronts is as the models are" if same else "FAIL Source/NickelRain/Trial/NRViewShapes.h is older than the models or the plan of the town: run  python3 Art/view_shapes.py"); sys.exit(not same)
open(FILE, "w").write(TEXT)
