"""The world as it is drawn, as plain triangles in rules coordinates, for ground_sweep. python3 ground_dump.py [Web/data folder] [out]"""
import gzip, json, os, sys
import numpy as np
W = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__)) + "/../../data"; O = sys.argv[2] if len(sys.argv) > 2 else "world.bin"
J = json.load(open(W + "/district.json")); B = gzip.open(W + "/district_shapes.bin").read(); at = J["verts"] * 16
V = np.frombuffer(B, np.uint8, at).reshape(-1, 16); P = V[:, :6].copy().view("<i2").reshape(-1, 3); M = V[:, 6]; I = np.frombuffer(B, "<u2", offset=at)
models, inst = [], []
for n, m in J["models"].items():
    L = []
    for vo, nv, io, ni in m["l"]:
        ix = I[io:io + ni].astype(np.int64) + vo; L.append(((P[ix] / 32767 * m["s"]).astype("<f4"), M[ix[::3]].astype("<i4")))
    models.append((n, L))
c0, cn = J["cars"]
for i, q in enumerate(J["inst"]): inst.append((q[0], q[1], q[2], q[3], np.radians(q[4]), q[5], q[6], 1 if c0 <= i < c0 + cn else 0))
R = json.load(open(W + "/room.json")); rb = open(W + "/room.bin", "rb").read(); mats = list(R["materials"])
def soup(groups):
    T, K = [], []
    for g in groups:
        v = np.frombuffer(rb, np.uint8, g["nv"] * 20, g["v"]).reshape(-1, 20)[:, :6].copy().view("<i2").reshape(-1, 3) / R["scale"]; ix = np.frombuffer(rb, "<u4" if g["wide"] else "<u2", g["ni"], g["i"])
        q = v[ix]; T.append(np.stack([q[:, 0], -q[:, 2], q[:, 1]], 1)); K.append(np.full(len(ix) // 3, 1000 + mats.index(g["m"])))
    return np.concatenate(T).astype("<f4"), np.concatenate(K).astype("<i4")
n0 = len(models); s = soup(R["groups"]); models.append(("Shop", [s, s, s])); inst.append((n0, 0, 0, 0, 0, 1, 1, 0))
for k, m in R["movers"].items():
    s = soup(m["groups"]); models.append(("Mover_" + k, [s, s, s])); inst.append((len(models) - 1, *m["at"], np.radians(m["yaw"]), 1, 1, 2))
with open(O, "wb") as f:
    f.write(np.array([len(models), len(inst)], "<i4").tobytes())
    for n, L in models:
        f.write(n.encode().ljust(48, b"\0"))
        for t, k in L: f.write(np.array([len(k)], "<i4").tobytes()); f.write(t.tobytes()); f.write(k.tobytes())
    for q in inst: f.write(np.array([q[0], q[7]], "<i4").tobytes()); f.write(np.array(q[1:7], "<f4").tobytes())
print(len(models), "models", len(inst), "things", sum(len(m[1][0][1]) for m in models), "triangles;", O)
