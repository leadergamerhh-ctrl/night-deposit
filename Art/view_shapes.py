"""What hangs out of the fronts of the houses, as a few boxes, for the eye behind the car in Unreal: the rules know only walls, but awnings, canopies, bays and stairs are drawn before them.
Run after district.py and Web/export_district.py models:  python3 Art/view_shapes.py          (needs no Blender; writes Source/NickelRain/Trial/NRViewShapes.h)"""
import json
import os
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
CX, CZ, CY, Z0, Z1, LEAST = .5, .25, .2, .8, 6.6, .12       # cells along the front, up and out; heights an eye can have; what sticks out less than LEAST is wall


def front(name, out=None):
    """How far the model comes out in front of its wall, cell by cell."""
    d = np.load(f"{ROOT}/Web/build/district/{name}.0.npz"); T = d["P"].reshape(-1, 3, 3); T = T[(T[:, :, 1].min(1) < -LEAST) & (T[:, :, 2].max(1) > Z0) & (T[:, :, 2].min(1) < Z1)]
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


B = json.load(open(HERE + "/kit_data/district.json"))["buildings"]; name = lambda b: "Hideout" if b.get("id") == "hideout" else b["kind"]; kinds = sorted({name(b) for b in B}); rows, first = [], [0]
for k in kinds:
    o = front("SM_Bld_" + k) if k != "Hideout" else np.zeros((44, 24))     # he drives in there
    for i in range(3 if k in ("Cafe", "Hotel", "VelvetHour") else 0): front(f"SM_Name_{k}_{i}", o)
    rows += boxes(o); first.append(len(rows)); print(k, first[-1] - first[-2], "boxes")
rows.append((-7, 7, .1, 0, 5)); first.append(len(rows)); kinds.append("Room"); H = [(b, name(b)) for b in B] + [(b, "Room") for b in B if b.get("room") and name(b) != "Hideout"]     # no car goes in, so the eye does not look in through the open front either
f = lambda v: f"{v:.2f}".rstrip("0").rstrip(".") + ("f" if "." in f"{v:.2f}".rstrip("0").rstrip(".") else ".f"); wrap = lambda L, n: ",\n\t".join(", ".join(L[i:i + n]) for i in range(0, len(L), n))
open(ROOT + "/Source/NickelRain/Trial/NRViewShapes.h", "w").write(f"""// Made by Art/view_shapes.py, do not edit: what hangs out of the fronts of the houses, for the eye behind the car. The rules know only the walls.
#pragma once
#include "Trial/NRTrialMath.h"
namespace nrt {{
struct Hang {{ float X0, X1, Out, Z0, Z1; }};       // in the frame of a house: along the front, out of it, up
struct Front {{ float X, Y, Yaw; int Kind; }};
constexpr Hang Hangs[] = {{\n\t{wrap(["{" + ", ".join(map(f, r)) + "}" for r in rows], 5)}}};
constexpr int HangFrom[] = {{{", ".join(map(str, first))}}}; // {", ".join(kinds)}
constexpr Front Fronts[] = {{\n\t{wrap(["{" + ", ".join((f(b["x"]), f(b["y"]), f(b["yaw"]), str(kinds.index(k)))) + "}" for b, k in H], 8)}}};
// How far of the way from A to B nothing hangs, 0..1. What A itself stands in does not count.
inline float Hanging(nr::Pt A, float ZA, nr::Pt B, float ZB) {{
	float Best = 1.f; for (const Front& H : Fronts) {{ const float X = A.X - H.X, Y = A.Y - H.Y; if (X * X + Y * Y > 26.f * 26.f) continue;
		const float C = std::cos(H.Yaw * 0.01745329f), S = std::sin(H.Yaw * 0.01745329f), O[3] = {{X * C + Y * S, Y * C - X * S, ZA}}, D[3] = {{(B.X - A.X) * C + (B.Y - A.Y) * S, (B.Y - A.Y) * C - (B.X - A.X) * S, ZB - ZA}};
		for (int I = HangFrom[H.Kind]; I < HangFrom[H.Kind + 1]; ++I) {{ const Hang& G = Hangs[I]; const float Lo[3] = {{G.X0, -G.Out, G.Z0}}, Hi[3] = {{G.X1, 0.f, G.Z1}}; float T0 = -1.f, T1 = Best; for (int K = 0; K < 3 && T0 < T1; ++K) {{ if (std::fabs(D[K]) < 1e-6f) {{ if (O[K] < Lo[K] || O[K] > Hi[K]) T1 = -2.f; continue; }} const float U = (Lo[K] - O[K]) / D[K], V = (Hi[K] - O[K]) / D[K]; T0 = std::max(T0, std::min(U, V)); T1 = std::min(T1, std::max(U, V)); }} if (T0 < T1 && T0 > 0.f) Best = T0; }} }}
	return Best;
}}
}} // namespace nrt
""")
