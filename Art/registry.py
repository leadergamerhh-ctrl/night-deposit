"""Collects every asset. Files in Art/kit/ each define assets() -> [objects]; they override same-named base assets."""
import importlib
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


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
    if not only:
        add(K.street_buildings() + K.props() + [K.sedan(), K.sedan("SM_Sedan_Maroon", "PaintMaroon"), K.elevated(), K.ground_tile(), K.citizen(), K.citizen("SM_Citizen_Dark", "ClothDark")])
    for m in [only] if only else modules():
        add(importlib.import_module(f"kit.{m}").assets())
    return out
