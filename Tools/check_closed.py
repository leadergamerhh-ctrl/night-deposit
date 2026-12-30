"""Does the town close every view? From everywhere one can walk, looks go out level in all directions; each has to end at a house.   python3 Tools/check_closed.py
The plan is the same for Unreal and for the browser. Prints where looks get out, and how wide the way out is for the eye."""
import math
import os
import sys
import numpy as np
sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0] = [ROOT + "/Art"]
import district as plan  # makes the plan, writes nothing
P = plan.P; STEP, RAYS = 4.0, 1440


def sides():
    """The four walls of every house."""
    out = []
    for b in P["buildings"]:
        w = plan.WIDTH[b["kind"]] / 2; c = [plan.at(b, x, y) for x, y in ((-w, 0), (w, 0), (w, plan.DEPTH), (-w, plan.DEPTH))]
        out += [(*c[i], *c[(i + 1) % 4]) for i in range(4)]
    return np.array(out)


def eyes():
    x0, y0, x1, y1 = P["bounds"]; B = [b for b in P["boxes"] if b[5] < 1.7 and b[6] > .4 and not b[8]]; out = []
    for x in np.arange(x0 + 1.5, x1 - 1, STEP):
        for y in np.arange(y0 + 1.5, y1 - 1, STEP):
            if all(abs(u) > b[3] + .2 or abs(v) > b[4] + .2 for b in B for u, v in [plan.rot(x - b[0], y - b[1], -b[2])]): out.append((x, y))
    return out


S = sides(); A, D = S[:, :2], S[:, 2:] - S[:, :2]; a = np.arange(RAYS) * 2 * math.pi / RAYS; R = np.stack([np.cos(a), np.sin(a)], 1); E = eyes(); gone = {}; n = 0
for x, y in E:
    q = A - (x, y); den = R[:, :1] * D[None, :, 1] - R[:, 1:] * D[None, :, 0]
    with np.errstate(divide="ignore", invalid="ignore"):
        t = (q[:, 0] * D[:, 1] - q[:, 1] * D[:, 0])[None] / den; u = (q[None, :, 0] * R[:, 1:] - q[None, :, 1] * R[:, :1]) / den
    free = ~((t > 0) & (u >= -.001) & (u <= 1.001)).any(1)
    for k in np.flatnonzero(free):
        n += 1; dx, dy = R[k]; far = min(((95 if dx > 0 else -95) + 6.5 - x) / dx if abs(dx) > 1e-6 else 1e9, 1e9); x0, y0, x1, y1 = P["bounds"]
        far = min(((x1 if dx > 0 else x0) - x) / dx if abs(dx) > 1e-9 else 1e9, ((y1 if dy > 0 else y0) - y) / dy if abs(dy) > 1e-9 else 1e9); key = (round((x + dx * far) / 6) * 6, round((y + dy * far) / 6) * 6); g = gone.setdefault(key, [0, (x, y), 0]); g[0] += 1
print(len(E), "places,", len(E) * RAYS, "looks,", n, "get out")
for k, g in sorted(gone.items(), key=lambda i: -i[1][0])[:20]: print(f"  over the edge near {k[0]}, {k[1]}: {g[0]} looks, for example from {g[1][0]:.1f}, {g[1][1]:.1f}")
print("PASS the town closes every view" if not n else "FAIL the town closes every view"); sys.exit(bool(n))
