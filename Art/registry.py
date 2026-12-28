"""Collects every asset. Files in Art/kit/ each define assets() -> [objects]; they override same-named base assets."""
import importlib
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


# Assets measured to hold a few closed parts whose faces point inwards; Unreal would show those as holes.
TURN = {"SM_Bld_Cafe", "SM_Bld_Hotel", "SM_Bld_Tenement", "SM_Bld_VelvetHour", "SM_Gadget_SleepGas", "SM_Sewer_Shaft_6m", "SM_Counter_Glass", "SM_Mailbox"}


def outward(me):
    """Turn every closed part with negative volume the right way round. Parts are joined by position, as caps are separate."""
    import bmesh
    key, idx = {}, [None] * len(me.vertices)
    for v in me.vertices:
        idx[v.index] = key.setdefault(tuple(round(c, 5) for c in v.co), len(key))
    par, edges, vol = list(range(len(me.polygons))), {}, {}
    def root(a):
        while par[a] != a:
            par[a] = par[par[a]]; a = par[a]
        return a
    for p in me.polygons:
        q = [idx[v] for v in p.vertices]
        for a, b in zip(q, q[1:] + q[:1]):
            edges.setdefault((min(a, b), max(a, b)), []).append(p.index)
    for l in edges.values():
        if len(l) == 2:
            par[root(l[0])] = root(l[1])
    loose = {root(p) for l in edges.values() if len(l) != 2 for p in l}
    for p in me.polygons:
        c = [me.vertices[v].co for v in p.vertices]
        vol[root(p.index)] = vol.get(root(p.index), 0) + sum(c[0].dot(c[i].cross(c[i + 1])) for i in range(1, len(c) - 1)) / 6
    bad = {r for r, x in vol.items() if x < -1e-9 and r not in loose}
    if bad:
        bm = bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table()
        bmesh.ops.reverse_faces(bm, faces=[bm.faces[p.index] for p in me.polygons if root(p.index) in bad])
        bm.to_mesh(me); bm.free()
    return len(bad)


def modules():
    return sorted(f[:-3] for f in os.listdir(f"{HERE}/kit") if f.endswith(".py") and not f.startswith("_"))


def collect(only=None):
    """name -> object. A rigged asset is returned as its armature, with meshes as children."""
    import bpy
    import nr_kit as K
    out = {}
    def add(objs):
        for o in objs:
            name = o.name.split(".")[0]
            old = out.pop(name, None)
            if old:
                for c in list(old.children_recursive) + [old]:
                    bpy.data.objects.remove(c)
                o.name = name
            out[name] = o
            if name in TURN:
                outward(o.data)
    if not only:
        add(K.street_buildings() + K.props() + [K.sedan(), K.sedan("SM_Sedan_Maroon", "PaintMaroon"), K.elevated(), K.ground_tile(), K.citizen(), K.citizen("SM_Citizen_Dark", "ClothDark")])
    for m in [only] if only else modules():
        add(importlib.import_module(f"kit.{m}").assets())
    return out
