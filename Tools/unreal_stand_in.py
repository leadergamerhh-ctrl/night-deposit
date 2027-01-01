"""A stand-in for the `unreal` module, so that Content/Python can be run to its end where there is no Unreal.
It knows the names, arguments and types of the classes the scripts use, taken from the Python interface of Unreal 5.5.4
(Tools/unreal_api.json), and refuses everything else. It reads real FBX files. It draws nothing and proves nothing about looks or speed.
Used by Tools/check_street.py."""
import json
import math
import os
import struct
import sys
import types
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
SPECIAL = {"SkyLight": "SkyLightComponent", "PointLight": "PointLightComponent", "SpotLight": "SpotLightComponent", "DirectionalLight": "DirectionalLightComponent"}
INPUTS = {"Max": ("A", "B"), "Distance": ("A", "B"), "Subtract": ("A", "B"), "CameraPositionWS": (), "Multiply": ("A", "B"), "LinearInterpolate": ("A", "B", "Alpha"), "StaticSwitchParameter": ("True", "False"), "Constant": (), "Constant3Vector": (), "ScalarParameter": (), "VectorParameter": (), "WorldPosition": (),
          "VertexNormalWS": (), "CameraVectorWS": (), "TextureCoordinate": (), "ComponentMask": ("",), "Saturate": ("",), "OneMinus": ("",), "Abs": ("",), "Power": ("Base", "Exp"), "Panner": ("Coordinate", "Time", "Speed"),
          "Fresnel": ("ExponentIn", "BaseReflectFractionIn", "Normal"), "TextureSampleParameter2D": ("UVs",),
          "Custom": ("P", "N")}


class Refused(Exception):
    pass


# ---------------------------------------------------------------- FBX
def fbx(path):
    """The tree of a binary FBX file as [name, values, children]."""
    data = open(path, "rb").read()
    if data[:20] != b"Kaydara FBX Binary  ":
        raise Refused(f"{path} is not a binary FBX file")
    wide = struct.unpack_from("<I", data, 23)[0] >= 7500
    head, size = ("<QQQB", 25) if wide else ("<IIIB", 13)

    def value(p):
        t = chr(data[p]); p += 1
        if t in "YCIFDL":
            f = {"Y": "<h", "C": "<?", "I": "<i", "F": "<f", "D": "<d", "L": "<q"}[t]
            return struct.unpack_from(f, data, p)[0], p + struct.calcsize(f)
        if t in "SR":
            n = struct.unpack_from("<I", data, p)[0]
            return data[p + 4:p + 4 + n], p + 4 + n
        n, packed, length = struct.unpack_from("<III", data, p); raw = data[p + 12:p + 12 + length]
        return struct.unpack(f"<{n}{ {'f': 'f', 'd': 'd', 'l': 'q', 'i': 'i', 'b': '?', 'c': 'B'}[t] }", zlib.decompress(raw) if packed else raw), p + 12 + length

    def node(p):
        end, count, _, n = struct.unpack_from(head, data, p)
        if not end:
            return None, p + size
        name = data[p + size:p + size + n].decode(); p += size + n; values, kids = [], []
        for _ in range(count):
            v, p = value(p); values.append(v)
        while p < end:
            k, p = node(p)
            if k is None:
                break
            kids.append(k)
        return [name, values, kids], end
    p, out = 27, []
    while p < len(data):
        n, p = node(p)
        if n is None:
            break
        out.append(n)
    return out


def shape(path):
    """What Unreal's importer would see: corners in centimetres with y turned round, slots, triangles, axes. For files with one plain mesh."""
    top = {n[0]: n for n in fbx(path)}
    settings = {p[1][0].decode(): p[1][4] for n in top["GlobalSettings"][2] if n[0] == "Properties70" for p in n[2] if len(p[1]) > 4}
    geometry = [n for n in top["Objects"][2] if n[0] == "Geometry"]
    model = [n for n in top["Objects"][2] if n[0] == "Model"]
    if len(geometry) != 1 or len(model) != 1:
        raise Refused(f"{path} holds {len(geometry)} meshes")
    part = {n[0]: n[1][0] for n in geometry[0][2] if n[1]}
    v, scale, turn = part["Vertices"], [1.0] * 3, [0.0] * 3
    for n in model[0][2]:
        if n[0] == "Properties70":
            for p in n[2]:
                if p[1][0] == b"Lcl Scaling": scale = p[1][4:7]
                if p[1][0] == b"Lcl Rotation": turn = p[1][4:7]
    x, y, z = ([c * s for c in v[k::3]] for k, s in enumerate(scale))
    for k, t in enumerate(turn):  # first about x, then y, then z
        c, s, w = math.cos(math.radians(t)), math.sin(math.radians(t)), [x, y, z]; a, b = (k + 1) % 3, (k + 2) % 3
        w[a], w[b] = [p * c - q * s for p, q in zip(w[a], w[b])], [p * s + q * c for p, q in zip(w[a], w[b])]; x, y, z = w
    lo, hi = (min(x), -max(y), min(z)), (max(x), -min(y), max(z))
    tris, n = 0, 0
    for i in part["PolygonVertexIndex"]:
        n += 1
        if i < 0: tris += n - 2; n = 0
    slots = [n[1][1].split(b"\0")[0].decode() for n in top["Objects"][2] if n[0] == "Material"]
    axes = tuple(settings[k] for k in ("UpAxis", "UpAxisSign", "FrontAxis", "FrontAxisSign", "CoordAxis", "CoordAxisSign"))
    return dict(lo=lo, hi=hi, turned=any(abs(t) > .01 for t in turn), slots=slots, tris=tris, axes=axes, unit=settings["UnitScaleFactor"], normals=any(n[0] == "LayerElementNormal" for n in geometry[0][2]), uv=sum(n[0] == "LayerElementUV" for n in geometry[0][2]))


def rig(path):
    """The numbers of a file with bones: what is left to scale on the armature, the unit, the height as Unreal would see it, the bones and the seconds of its animation."""
    top = {n[0]: n for n in fbx(path)}; unit = next(p[1][4] for n in top["GlobalSettings"][2] if n[0] == "Properties70" for p in n[2] if p[1][0] == b"UnitScaleFactor")
    models, zs, seconds = {}, [], 0.0
    for n in top["Objects"][2]:
        values = {p[1][0].decode(): p[1][4:] for k in n[2] if k[0] == "Properties70" for p in k[2]}
        if n[0] == "Model": models[n[1][1].split(b"\0")[0].decode()] = dict(kind=n[1][2].decode(), scale=values.get("Lcl Scaling", [1.0] * 3), at=values.get("Lcl Translation", [0.0] * 3))
        if n[0] == "Geometry": zs = next(k[1][0] for k in n[2] if k[0] == "Vertices")[2::3]
        if n[0] == "AnimationStack": seconds = max(seconds, values["LocalStop"][0] / 46186158000)
    root = next(m for m in models.values() if m["kind"] == "Null"); mesh = next(m for m in models.values() if m["kind"] == "Mesh")
    return dict(unit=unit, scale=root["scale"], height=(max(zs) - min(zs)) * mesh["scale"][2], bones={k: m for k, m in models.items() if m["kind"] == "LimbNode"}, seconds=seconds)


# ---------------------------------------------------------------- the module
class Engine:
    def __init__(self, project, api=None):
        self.project, self.touched, self.log, self.made = project, set(), [], {}
        self.api = api or json.load(open(os.path.join(HERE, "unreal_api.json"), encoding="utf-8"))
        self.assets, self.levels, self.world, self.path = {}, {}, None, ""
        self.systems, self.tags, self.wires = {}, {}, 0
        self.missing_classes = set()

    # ---- facts
    def line(self, name):
        while name in self.api["classes"]:
            yield name, self.api["classes"][name]
            b = self.api["classes"][name]["bases"]; name = b[0] if b else None

    def fact(self, name, what, key):
        for owner, c in self.line(name):
            if key in c[what]:
                self.touched.add(owner); return c[what][key]

    def is_a(self, name, base):
        return any(o == base for o, _ in self.line(name))

    def cls(self, name):
        if name in self.made: return self.made[name]
        if name not in self.api["classes"]: raise AttributeError(f"module 'unreal' has no attribute '{name}'")
        self.touched.update(o for o, _ in self.line(name)); E, spec = self, self.api["classes"][name]
        bases = tuple(self.cls(b) for b in spec["bases"] if b in self.api["classes"]) or (Thing,)
        self.made[name] = c = type(name, bases, {"_e": E})
        for k in spec["consts"]: setattr(c, k, Choice(name, k))
        for k, m in spec["methods"].items():
            if m["kind"] != "inst": setattr(c, k, classmethod(lambda cls, *a, _k=k, _m=m, **q: E.call(cls, None, _k, _m, a, q)))
        return c

    # ---- calls
    def call(self, cls, me, name, m, a, q):
        where = f"{cls.__name__}.{name}"; self.touched.add(cls.__name__)
        if len(a) > len(m["params"]): raise TypeError(f"{where} takes {len(m['params'])} arguments, got {len(a)}")
        got = dict(zip(m["params"], a))
        for k, v in q.items():
            if k not in m["params"] or k in got: raise TypeError(f"{where} has no argument '{k}'")
            got[k] = v
        lack = [p for p in m["params"][:m["req"]] if p not in got]
        if lack: raise TypeError(f"{where} needs {lack}")
        for k, v in got.items(): self.fits(v, m["ann"].get(k, ""), f"{where} {k}")
        for owner, _ in self.line(cls.__name__):
            f = getattr(self, f"do_{owner}_{name}", None)
            if f: return f(me, **got)
        return self.blank(m["ret"])

    def fits(self, v, t, where):
        t = t.strip()
        if t.startswith("Optional["): return v is None or self.fits(v, t[9:-1], where)
        ok = True
        if t in ("float", "double"): ok = isinstance(v, (int, float)) and not isinstance(v, bool)
        elif t in ("int", "int32", "int8", "uint8", "uint32", "int64"): ok = isinstance(v, int) and not isinstance(v, bool)
        elif t == "bool": ok = isinstance(v, bool)
        elif t in ("str", "Name", "Text"): ok = isinstance(v, str)
        elif t.startswith("Array["):
            ok = isinstance(v, (list, tuple))
            if ok: [self.fits(x, t[6:-1], where) for x in v]
        elif t in ("Class", "type(Class)") or t.startswith("Union[Class"): ok = v is None or isinstance(v, type) and issubclass(v, Thing)
        elif t in self.api["classes"]:
            if isinstance(v, Choice): ok = v.owner == t
            elif isinstance(v, Thing): ok = self.is_a(type(v).__name__, t)
            else: ok = v is None and self.is_a(t, "_ObjectBase")
        if not ok: raise TypeError(f"{where}: {v!r} is not {t}")

    def blank(self, t):
        if t in ("bool",): return True
        if t in ("float", "double"): return 0.0
        if t in ("int", "int32", "uint8"): return 0
        if t in ("str", "Name", "Text"): return ""
        if t.startswith("Array["): return []
        if t in self.api["classes"] and not self.is_a(t, "_ObjectBase"):
            c = self.api["classes"][t]["consts"]; return Choice(t, c[0]) if c else self.cls(t)()
        return None

    # ---- assets
    def split(self, path): return path.split(".")[0]
    def do_EditorAssetLibrary_does_asset_exist(self, _, asset_path): return self.split(asset_path) in self.assets or asset_path.startswith("/Engine/BasicShapes/")
    def do_EditorAssetLibrary_load_asset(self, _, asset_path):
        p = self.split(asset_path)
        if p.startswith("/Engine/BasicShapes/") and p not in self.assets:
            if p.rsplit("/", 1)[1] not in ("Cube", "Sphere", "Plane", "Cylinder", "Cone"): return None
            m = self.new_asset("StaticMesh", p); m._v.update(_lo=(-50,) * 3, _hi=(50,) * 3); m._v["static_materials"] = [self.slot("Default")]
        return self.assets.get(p)
    def do_EditorAssetLibrary_list_assets(self, _, directory_path, recursive=True, include_folder=False): return [f"{p}.{p.rsplit('/', 1)[1]}" for p in self.assets if p.startswith(directory_path + "/")]
    def do_EditorAssetLibrary_set_metadata_tag(self, _, object, tag, value): self.tags[id(object), tag] = value
    def do_EditorAssetLibrary_get_metadata_tag(self, _, object, tag): return self.tags.get((id(object), tag), "")
    def new_asset(self, kind, path):
        o = self.cls(kind)(); o._v["_path"] = path; self.assets[path] = o; return o
    def slot(self, name):
        s = self.cls("StaticMaterial")(); s._v["imported_material_slot_name"] = name; s._v["material_slot_name"] = name; return s
    def do_AssetToolsHelpers_get_asset_tools(self, _): return self.cls("AssetTools")()
    def do_AssetTools_create_asset(self, me, asset_name, package_path, asset_class, factory, calling_context=""):
        if f"{package_path}/{asset_name}" in self.assets: raise Refused("asset exists")
        return self.new_asset(asset_class.__name__, f"{package_path}/{asset_name}")
    def do_AssetTools_import_asset_tasks(self, me, import_tasks):
        for t in import_tasks:
            file, folder = t._v["filename"], t._v["destination_path"]; name = t._v.get("destination_name") or os.path.splitext(os.path.basename(file))[0]
            if not os.path.isfile(file) or open(file, "rb").read(20).startswith(b"version https"): continue
            path, o = f"{folder}/{name}", t._v.get("options")
            if file.endswith(".png"): a = self.new_asset("Texture2D", path)
            elif file.endswith(".wav"): a = self.new_asset("SoundWave", path); a._v["duration"] = 1.0
            elif o._v.get("import_as_skeletal"):
                a = self.new_asset("SkeletalMesh", path); a._v["_rig"] = r = rig(file)
                if r["seconds"]: self.new_asset("AnimSequence", path + "_Anim")
            else:
                s = shape(file); a = self.new_asset("StaticMesh", path); a._v.update(_lo=s["lo"], _hi=s["hi"]); a._v["nanite_settings"] = self.cls("MeshNaniteSettings")(); a._v["static_materials"] = [self.slot(n) for n in s["slots"]]
                a._v["_nanite"] = bool(o.get_editor_property("static_mesh_import_data")._v.get("build_nanite"))
            t._v["imported_object_paths"] = [path]; t._v["_objects"] = [a]
    def do_AssetImportTask_get_objects(self, me): return me._v.get("_objects", [])
    def do__ObjectBase_get_path_name(self, me): p = me._v.get("_path", ""); return f"{p}.{p.rsplit('/', 1)[-1]}"
    def do__ObjectBase_get_name(self, me): return me._v.get("_path", type(me).__name__).rsplit("/", 1)[-1]
    def do_StaticMesh_get_bounding_box(self, me):
        b, V = self.cls("Box")(), self.cls("Vector"); b._v["min"], b._v["max"] = V(*me._v["_lo"]), V(*me._v["_hi"]); return b
    def do_StaticMesh_set_material(self, me, material_index, new_material): me._v["static_materials"][material_index]._v["material_interface"] = new_material
    def do_SkeletalMesh_get_bounds(self, me): b = self.cls("BoxSphereBounds")(); b._v["box_extent"] = self.cls("Vector")(30, 30, me._v["_rig"]["height"] / 2); return b
    def do_SkinnedMeshComponent_set_skinned_asset_and_update(self, me, new_mesh, reinit_pose=True): me._v["_rig"] = new_mesh._v["_rig"]

    # ---- materials
    def do_MaterialEditingLibrary_create_material_expression(self, _, material, expression_class, node_pos_x=0, node_pos_y=0):
        x = expression_class(); x._v["_path"] = "/" + expression_class.__name__; material._v.setdefault("_nodes", []).append(x); return x
    def do_MaterialEditingLibrary_delete_all_material_expressions(self, _, material): material._v["_nodes"] = []
    def out_ok(self, x, out): return out == "" or "Texture" in type(x).__name__ and out in ("RGB", "R", "G", "B", "A", "RGBA")
    def do_MaterialEditingLibrary_connect_material_expressions(self, _, from_expression, from_output_name, to_expression, to_input_name):
        have = INPUTS[type(to_expression).__name__[len("MaterialExpression"):]]; self.wires += 1; to = to_input_name or (have[0] if have else None)
        if to is None or to not in have or not self.out_ok(from_expression, from_output_name): return False
        to_expression._v.setdefault("_in", {})[to] = from_expression; return True
    def do_MaterialEditingLibrary_connect_material_property(self, _, from_expression, from_output_name, property_): self.wires += 1; return self.out_ok(from_expression, from_output_name)

    # ---- the level
    def do_LevelEditorSubsystem_new_level(self, me, asset_path, is_partitioned_world=False):
        if asset_path in self.levels: return False
        self.path, self.levels[asset_path] = asset_path, []; self.new_asset("World", asset_path); return True
    def do_LevelEditorSubsystem_load_level(self, me, asset_path): self.path = asset_path; return asset_path in self.levels
    def do_EditorActorSubsystem_get_all_level_actors(self, me): return list(self.levels[self.path])
    def do_EditorActorSubsystem_spawn_actor_from_class(self, me, actor_class, location, rotation=None, transient=False):
        a = actor_class(); a._v["_at"] = location; a._v["_turn"] = rotation or self.cls("Rotator")(); a._v["_scale"] = self.cls("Vector")(1.0, 1.0, 1.0); self.levels.setdefault(self.path, []).append(a); return a
    def do_EditorActorSubsystem_destroy_actor(self, me, actor_to_destroy): self.levels[self.path].remove(actor_to_destroy); return True
    def do_EditorActorSubsystem_destroy_actors(self, me, actors_to_destroy):
        gone = {id(a) for a in actors_to_destroy}; self.levels[self.path] = [a for a in self.levels[self.path] if id(a) not in gone]; return True
    def do_Actor_set_actor_label(self, me, new_actor_label, mark_dirty=True): me._v["_label"] = new_actor_label
    def do_Actor_set_actor_scale3d(self, me, new_scale3d): me._v["_scale"] = new_scale3d
    def do_PrimitiveComponent_set_material(self, me, element_index, material):
        n = len(me._v["_mesh"]._v["static_materials"]) if me._v.get("_mesh") else 0
        if not 0 <= element_index < n: raise Refused(f"slot {element_index} of {n}")
        me._v.setdefault("_materials", {})[element_index] = material
    def do_PrimitiveComponent_set_default_custom_primitive_data_float(self, me, data_index, value): me._v.setdefault("_data", {})[data_index] = value
    def do_StaticMeshComponent_set_static_mesh(self, me, new_mesh): me._v["_mesh"] = new_mesh; return True
    def do_LightComponent_set_light_color(self, me, new_light_color, srgb=True): me._v["_color"] = new_light_color
    def do_UnrealEditorSubsystem_get_editor_world(self, me): return self.assets.get(self.path) or self.cls("World")()
    def do_World_get_world_settings(self, me): return me._v.setdefault("_settings", self.cls("WorldSettings")())
    def do_SceneComponent_get_bone_name(self, me, bone_index=0): return "root"
    def do_SkinnedMeshComponent_get_bone_name(self, me, bone_index): return "root"
    def do_SceneComponent_get_socket_transform(self, me, socket_name="", transform_space=None): t = self.cls("Transform")(); t._v["scale3d"] = self.cls("Vector")(*(me._v["_rig"]["scale"] if "_rig" in me._v else (1.0, 1.0, 1.0))); return t

    def module(self):
        E = self

        class Module(types.ModuleType):
            def __getattr__(self, name):
                if name.startswith("__"): raise AttributeError(name)
                return E.cls(name)
        m = Module("unreal")
        m.log = lambda x: E.log.append(("log", str(x))); m.log_error = lambda x: E.log.append(("error", str(x))); m.log_warning = lambda x: E.log.append(("warning", str(x)))
        m.get_editor_subsystem = lambda c: E.systems.setdefault(c.__name__, c()) if E.is_a(c.__name__, "EditorSubsystem") else E.raise_(f"{c.__name__} is not an editor subsystem")
        m.load_class = lambda outer, name, type=None: None if name in E.missing_classes else E.cls("GameModeBase")
        m.Paths = types.SimpleNamespace(project_dir=lambda: E.project, convert_relative_path_to_full=lambda p, base=None: p)
        return m

    def raise_(self, text): raise Refused(text)

    def run(self, script):
        """Runs a script as Unreal does with -ExecutePythonScript."""
        saved = {k: sys.modules.pop(k) for k in list(sys.modules) if k.startswith("nr_") or k == "unreal"}
        sys.modules["unreal"], folder, old = self.module(), os.path.dirname(script), sys.dont_write_bytecode
        sys.path.insert(0, folder); sys.dont_write_bytecode = True
        try:
            exec(compile(open(script, encoding="utf-8").read(), script, "exec"), {"__name__": "__main__", "__file__": script})
        finally:
            sys.path.remove(folder); sys.dont_write_bytecode = old
            for k in [k for k in sys.modules if k.startswith("nr_") or k == "unreal"]: del sys.modules[k]
            sys.modules.update(saved)


class Choice:
    """A value of an enumeration."""
    def __init__(self, owner, name): self.owner, self.name = owner, name
    def __repr__(self): return f"{self.owner}.{self.name}"
    def __eq__(self, o): return isinstance(o, Choice) and (o.owner, o.name) == (self.owner, self.name)
    def __hash__(self): return hash((self.owner, self.name))


class Thing:
    _e = None

    def __init__(self, *a, **q):
        object.__setattr__(self, "_v", {}); name = type(self).__name__; E = self._e; m = E.fact(name, "methods", "__init__")
        if a or q:
            if not m: raise TypeError(f"unreal.{name} takes no arguments")
            got = dict(zip(m["params"], a))
            if len(a) > len(m["params"]): raise TypeError(f"unreal.{name} takes {len(m['params'])} arguments")
            for k, v in q.items():
                if k not in m["params"]: raise TypeError(f"unreal.{name} has no argument '{k}'")
                got[k] = v
            for k, v in got.items(): E.fits(v, m["ann"].get(k, ""), f"unreal.{name} {k}"); self._v[k] = v

    def _prop(self, key, attribute):
        name, E = type(self).__name__, self._e; p = E.fact(name, "props", key)
        if p and attribute and not any(key in c["attrs"] for _, c in E.line(name)): p = None
        return p

    def _get(self, key, p):
        if key not in self._v:
            t = SPECIAL.get(type(self).__name__, p[0]) if key == "light_component" else p[0]; E = self._e
            self._v[key] = E.cls(t)() if t in E.api["classes"] and (key.endswith(("component", "import_data")) or not E.is_a(t, "_ObjectBase") and not E.api["classes"][t]["consts"]) else E.blank(t)
        return self._v[key]

    def __getattr__(self, key):
        if key.startswith("__"): raise AttributeError(key)
        name, E = type(self).__name__, self._e; m = E.fact(name, "methods", key)
        if key == "set_editor_property": return self._set
        if key == "get_editor_property": return self._read
        if m: return lambda *a, **q: E.call(type(self), self, key, m, a, q)
        p = self._prop(key, True)
        if not p: raise AttributeError(f"'{name}' object has no attribute '{key}'")
        return self._get(key, p)

    def __setattr__(self, key, v):
        p = self._prop(key, True)
        if not p or p[1] != "Read-Write": raise AttributeError(f"'{type(self).__name__}' cannot set '{key}'")
        self._store(key, v, p)

    def _set(self, name, value, notify_mode=None):
        p = self._prop(name, False)
        if not p: raise Exception(f"{type(self).__name__}: Failed to find property '{name}'")
        if p[1] != "Read-Write": raise Exception(f"{type(self).__name__}: Property '{name}' is read-only")
        self._store(name, value, p)

    def _read(self, name):
        p = self._prop(name, False)
        if not p: raise Exception(f"{type(self).__name__}: Failed to find property '{name}'")
        return self._get(name, p)

    def _store(self, key, v, p): self._e.fits(v, p[0], f"{type(self).__name__}.{key}"); self._v[key] = v

    def __repr__(self): return f"<{type(self).__name__} {self._v.get('_path', self._v.get('_label', ''))}>"

    def __sub__(self, o): return type(self)(*(self._v.get(k, 0) - o._v.get(k, 0) for k in "xyz"))

    def __add__(self, o): return type(self)(*(self._v.get(k, 0) + o._v.get(k, 0) for k in "xyz"))
