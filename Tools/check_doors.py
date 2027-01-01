"""Every cafe and hotel of the town that cannot be entered shows a shut door, and every one that can be entered shows none.   python3 Tools/check_doors.py
Asks what the browser draws (Web/data/district.json) and what is placed in Unreal (Content/Python/nr_plan.py)."""
import json
import os
import sys
sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0] = [ROOT + "/Content/Python"]
import nr_plan as plan
J = json.load(open(ROOT + "/Web/data/district.json")); N = list(J["models"]); B = json.load(open(ROOT + "/Art/kit_data/district.json"))["buildings"]
ALL = {(f"SM_Shut_{b['kind']}", round(b["x"], 1), round(b["y"], 1), round(b["yaw"]) % 360) for b in B if b["kind"] in ("Cafe", "Hotel") and not b.get("room")}; bad = 0
M = plan.made(); M = M["meshes"] if "meshes" in M else M; UE = [(t["n"], t["x"], t["y"], t["yaw"]) for t in plan.town(plan.load(), M) if t["n"] in M]   # only what has a model


def tell(name, got, free=()):
    global bad
    WANT = ALL - {w for w in ALL if (w[1], w[2]) in free}
    got = {(n, round(x, 1), round(y, 1), round(a) % 360) for n, x, y, a in got if n.startswith("SM_Shut_")}; gone, more = WANT - got, got - WANT; bad += bool(gone or more)
    print(f"{'FAIL' if gone or more else 'PASS'} {name}: {len(WANT)} houses that cannot be entered, {len(got)} shut doors" + (f"; missing {sorted(gone)[:4]}, too many {sorted(more)[:4]}" if gone or more else ""))


tell("browser", ((N[q[0]], q[1], q[2], q[4]) for q in J["inst"])); tell("Unreal", UE, {(round(q[5][0], 1), round(q[5][1], 1)) for q in plan.STORES if q[0] == "Tools"})     # the hardware shop has a counter in its doorway
sys.exit(bool(bad))
