"""Is what stops the player where it is drawn?   python3 Tools/check_solid.py [folder for the working files]
Reads every model that Unreal gets (the .fbx files), stands them as Content/Python/nr_plan.py does, and lets Source/NickelRain/Tests/solid_check.cpp walk the town of the rules against the triangles:
the eye pressed against everything, the middle of the body in nothing, and nobody stopped where nothing is drawn. It also fails when the list of what the eye must not pass (Art/view_shapes.py) is older than the models."""
import math
import os
import struct
import subprocess
import sys
import tempfile
import zlib
import numpy as np
sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0] = [ROOT + "/Content/Python"]
import nr_plan as plan
TOP = 3.4                            # nothing above it touches anybody on his feet
ALIVE = ("SM_Pigeon", "SM_AlleyCat")  # they get out of his way


def nodes(d, p, end):
    """The parts of an .fbx file, version 7.4: name, where its values begin, how many, where its own parts begin and end."""
    while p < end:
        e, n, size = struct.unpack_from("<III", d, p); q = p + 13 + d[p + 12]
        if not e: return
        yield d[p + 13:q].decode(), q, n, q + size, e; p = e


def value(d, p):
    """The first value of a part: a list of numbers."""
    kind, count, packed, size = chr(d[p]), *struct.unpack_from("<III", d, p + 1); b = d[p + 13:p + 13 + size]
    return np.frombuffer(zlib.decompress(b) if packed else b, {"d": "<f8", "f": "<f4", "i": "<i4"}[kind])


def triangles(path):
    """Every triangle of a model in metres, as (n, 3, 3)."""
    d, out = open(path, "rb").read(), []; assert struct.unpack_from("<I", d, 23)[0] == 7400, path
    for name, _, _, a, b in nodes(d, 27, len(d)):
        for kind, _, _, a1, b1 in nodes(d, a, b) if name == "Objects" else ():
            if kind != "Geometry": continue
            part = {n: q for n, q, k, _, _ in nodes(d, a1 + 0, b1) if k}
            P, I = value(d, part["Vertices"]).reshape(-1, 3), value(d, part["PolygonVertexIndex"]); ends = np.flatnonzero(I < 0); first = np.r_[0, ends[:-1] + 1]; I = np.where(I < 0, ~I, I)
            for k in range(1, int((ends - first).max())): m = first + k < ends; f = first[m]; out.append(P[np.stack([I[f], I[f + k], I[f + k + 1]], 1)])
    return np.concatenate(out).astype(np.float32)


def write(folder, when="Open"):
    M = plan.made()["meshes"]; d = plan.load(); T = [t for t in plan.town(d, M) + plan.signs(d, plan.made()) if t["n"] in M and t["n"] not in ALIVE]
    T += [dict(plan.put(e["n"], e["x"], e["y"], e["z"], e["yaw"]), shop=1) for e in plan.shop() if e["n"] in M and not e["move"]]     # doors and drawers move: the rules know where they stand
    T += [t for t in plan.stores(plan.made()) if t["when"] == when]     # the three shops of step 2, as they are at that hour
    lib, names, bad = {}, [], 0
    with open(folder + "/town.bin", "wb") as f:
        for i, t in enumerate(T):
            n = t["n"]
            if n not in lib:
                P = lib[n] = triangles(f"{ROOT}/{M[n]['folder']}/{n}.fbx"); off = max(np.abs(P.min((0, 1)) - M[n]["lo"]).max(), np.abs(P.max((0, 1)) - M[n]["hi"]).max())
                if off > .02: bad += 1; print(f"FAIL {n} is not as large as its manifest says: {off:.2f} m")
            P = lib[n] * np.array([t["sx"], t["sy"], 1], np.float32); a = math.radians(t["yaw"]); c, s = math.cos(a), math.sin(a)
            v = np.stack([P[..., 0] * c - P[..., 1] * s + t["x"], P[..., 0] * s + P[..., 1] * c + t["y"], P[..., 2] + t["z"]], -1); v = v[v[..., 2].min(1) < TOP]
            r = np.zeros((len(v), 10), np.float32); r[:, :9] = v.reshape(-1, 9); r[:, 9] = i; r.tofile(f); names.append(f"{n} at {t['x']:.1f}, {t['y']:.1f}")
    open(folder + "/names.txt", "w").write("\n".join(names)); print(len(lib), "models,", len(T), "things"); return bad


if __name__ == "__main__":
    old = subprocess.run([sys.executable, ROOT + "/Art/view_shapes.py", "check"], capture_output=True, text=True); print((old.stdout.strip() or old.stderr.strip()).splitlines()[-1])     # new art does not slip past the eye
    own = tempfile.mkdtemp(prefix="nr_solid_") if len(sys.argv) < 2 else sys.argv[1]; src = ROOT + "/Source/NickelRain"; hours = ("Open", "Shut"); bad = 0
    for w in hours: os.makedirs(f"{own}/{w}", exist_ok=True); bad += write(f"{own}/{w}", w)
    subprocess.run([os.environ.get("CXX", "g++"), "-std=c++20", "-O2", "-Wall", "-Wextra", "-Wno-misleading-indentation", "-DNR_SOLID_CHECK", f"-I{src}", f"{src}/Tests/solid_check.cpp", "-o", own + "/solid_check"], check=True)
    runs = [subprocess.Popen([own + "/solid_check", f"{own}/{w}"], stdout=subprocess.PIPE, text=True) for w in hours]; said = [r.communicate()[0] for r in runs]; end = any(r.returncode for r in runs)     # side by side
    for w, t in zip(hours, said): print("the shops", w.lower()); print(t.strip()); os.remove(f"{own}/{w}/town.bin")
    print("ALL PASSED: with the shops open and shut" if not (bad or end or old.returncode) else "NOT PASSED"); sys.exit(bool(bad or end or old.returncode))
