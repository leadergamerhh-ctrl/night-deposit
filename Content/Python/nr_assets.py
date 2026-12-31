"""Brings textures, materials, models, people and sounds from the repository into /Game/NickelRain.
Every asset remembers the file it came from, so a second run only imports what changed and never makes copies."""
import glob
import hashlib
import json
import os
import traceback
import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
EXPORT = os.path.join(ROOT, "Art", "export")
GAME = "/Game/NickelRain"
RECIPE = "2"  # change it when an import setting or a material graph changes: everything is then made again
EAL, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
report = {"engine": unreal.SystemLibrary.get_engine_version(), "checks": {}}


def check(name, ok, detail=""):
    report["checks"][name] = {"ok": bool(ok), "detail": str(detail)}
    (unreal.log if ok else unreal.log_error)(f"NR {'PASS' if ok else 'FAIL'} {name} {detail}")


def tally(name, total, wrong):
    """One line for a whole family: how many are right, and the names of those that are not."""
    check(name, total and not wrong, f"{total - len(wrong)} of {total}" + (": " + "; ".join(wrong[:12]) if wrong else ""))


def step(name, work, *args):
    """An error in one step is reported and the next step still runs."""
    try:
        return work(*args)
    except Exception:
        check(name, False, traceback.format_exc(limit=-3))


def put(o, **values):
    for k, v in values.items():
        o.set_editor_property(k, v)
    return o


def load(path):
    return EAL.load_asset(path) if EAL.does_asset_exist(path) else None


def sign(asset, mark):
    EAL.set_metadata_tag(asset, "NRSource", mark)
    EAL.save_loaded_asset(asset, False)


def signed(asset, mark):
    return asset and str(EAL.get_metadata_tag(asset, "NRSource")) == mark


def bring_in(file, folder, options=None, finish=None):
    """Imports a file under its own name and returns the asset. Raises when nothing came of it."""
    name = os.path.splitext(os.path.basename(file))[0]
    path = f"{folder}/{name}"
    with open(file, "rb") as f:
        data = f.read()
    if data.startswith(b"version https://git-lfs"):
        raise RuntimeError("only a placeholder, run: git lfs pull")
    mark, old = hashlib.md5(data + RECIPE.encode()).hexdigest(), load(path)
    if signed(old, mark):
        return old
    task = put(unreal.AssetImportTask(), filename=file, destination_path=folder, destination_name=name, automated=True, replace_existing=True, replace_existing_settings=True, save=False, options=options)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    new = load(path)
    if not new or (old and not task.get_objects()):
        raise RuntimeError("the importer refused it")
    if finish:
        finish(new)
    sign(new, mark)
    return new


def family(name, files, folder, options=None, finish=None, kind=None):
    """Imports many files. Returns name -> asset for those that worked."""
    out, wrong = {}, []
    for file in files:
        key = os.path.splitext(os.path.basename(file))[0]
        try:
            a = bring_in(file, folder, options, finish)
            if kind and not isinstance(a, kind):
                raise RuntimeError(f"came in as {type(a).__name__}")
            out[key] = a
        except Exception as e:
            wrong.append(f"{key} ({e})")
    tally(name, len(files), wrong)
    return out


# ---------------------------------------------------------------- textures and materials
def textures(files=None):
    def finish(t):
        kind = str(t.get_name())[-2:]
        if kind == "_N":  # made with green pointing up; Unreal expects it pointing down
            put(t, srgb=False, compression_settings=unreal.TextureCompressionSettings.TC_NORMALMAP, lod_group=unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP, flip_green_channel=True)
        elif kind == "_R":
            put(t, srgb=False, compression_settings=unreal.TextureCompressionSettings.TC_MASKS)
    files = files or sorted(glob.glob(os.path.join(ROOT, "Art", "textures", "T_*.png")) + glob.glob(os.path.join(EXPORT, "T_*.png")))
    return family("textures", files, f"{GAME}/Textures", finish=finish, kind=unreal.Texture2D)


HELM = 80.0  # cm: the eye of the driver is at most 72 from any part of the wheel, somebody at the window at least 90


def node(m, kind, **values):
    return put(MEL.create_material_expression(m, getattr(unreal, "MaterialExpression" + kind), 0, 0), **values)


def wire(a, b, into="", out=""):
    if not MEL.connect_material_expressions(a, out, b, into):
        raise RuntimeError(f"cannot connect {a.get_name()} to {b.get_name()} {into}")
    return b


def feed(a, prop, out=""):
    if not MEL.connect_material_property(a, out, getattr(unreal.MaterialProperty, "MP_" + prop)):
        raise RuntimeError(f"cannot connect {a.get_name()} to {prop}")


def times(m, a, b, out_a="", out_b=""):
    x = node(m, "Multiply")
    wire(a, x, "", out_a)
    return wire(b, x, "B", out_b)


def scalar(m, name, value, **more):
    return node(m, "ScalarParameter", parameter_name=name, default_value=value, **more)


def picture(m, name, texture, kind):
    return node(m, "TextureSampleParameter2D", parameter_name=name, texture=texture, sampler_type=getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_" + kind))


def surface(m, tex):
    """The parent of everything solid: texture x colour, roughness map x roughness, metal, normal, glow."""
    colour = node(m, "VectorParameter", parameter_name="Color", default_value=unreal.LinearColor(1, 1, 1, 1))
    feed(times(m, picture(m, "BaseMap", tex["T_Flat_C"], "COLOR"), colour), "BASE_COLOR")
    feed(times(m, picture(m, "RoughMap", tex["T_Flat_R"], "MASKS"), scalar(m, "Roughness", 1.0), "R"), "ROUGHNESS")
    feed(picture(m, "NormalMap", tex["T_Flat_N"], "NORMAL"), "NORMAL")
    feed(scalar(m, "Metallic", 0.0), "METALLIC")
    # A lamp follows its circuit: the director writes 1 or 0 into custom primitive data 0.
    power = node(m, "StaticSwitchParameter", parameter_name="OnCircuit", default_value=False)
    wire(scalar(m, "Power", 1.0, use_custom_primitive_data=True, primitive_data_index=0), power)
    wire(node(m, "Constant", r=1.0), power, "False")
    feed(times(m, times(m, colour, scalar(m, "Glow", 0.0)), power), "EMISSIVE_COLOR")
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE)


def wet(m, tex):
    """The ground in the rain: darker and smoother everywhere, and standing water where the map says so. Same names as in surface()."""
    def mix(a, b, out_a=""):
        x = wire(a, node(m, "LinearInterpolate"), "", out_a)
        wire(b, x, "B")
        return wire(water, x, "Alpha")
    # The roughness map of the asphalt is near 0 in its puddles. Laid over the town at 14 m a tile it breaks up every repeat.
    place = wire(wire(node(m, "WorldPosition"), node(m, "ComponentMask", r=True, g=True, b=False, a=False)), node(m, "Multiply", const_b=1 / 1400))
    dry = wire(wire(place, picture(m, "PuddleMap", tex["T_Asphalt_R"], "MASKS")), node(m, "Multiply", const_b=5.0), "", "R")
    level = wire(wire(node(m, "VertexNormalWS"), node(m, "ComponentMask", r=False, g=False, b=True, a=False)), node(m, "Saturate"))
    water = times(m, wire(wire(dry, node(m, "Saturate")), node(m, "OneMinus")), wire(level, node(m, "Power", const_exponent=12.0)))
    colour = node(m, "VectorParameter", parameter_name="Color", default_value=unreal.LinearColor(1, 1, 1, 1))
    base = times(m, picture(m, "BaseMap", tex["T_Flat_C"], "COLOR"), colour)
    feed(mix(wire(base, node(m, "Multiply", const_b=.7)), wire(base, node(m, "Multiply", const_b=.35))), "BASE_COLOR")
    rough = times(m, picture(m, "RoughMap", tex["T_Flat_R"], "MASKS"), scalar(m, "Roughness", 1.0), "R")
    feed(mix(wire(rough, node(m, "Multiply", const_b=.65)), node(m, "Constant", r=.04)), "ROUGHNESS")
    feed(mix(picture(m, "NormalMap", tex["T_Flat_N"], "NORMAL"), node(m, "Constant3Vector", constant=unreal.LinearColor(0, 0, 1, 1))), "NORMAL")
    feed(scalar(m, "Metallic", 0.0), "METALLIC")
    feed(times(m, colour, scalar(m, "Glow", 0.0)), "EMISSIVE_COLOR")
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE)


def signal(index, colour, glow):
    """A lens of a traffic light. The game switches it with custom primitive data."""
    def graph(m, tex):
        on, lens = scalar(m, "On", 1.0, use_custom_primitive_data=True, primitive_data_index=index), node(m, "Constant3Vector", constant=unreal.LinearColor(*colour, 1))
        lit = times(m, lens, on)
        feed(wire(lens, node(m, "Multiply", const_b=.08)), "BASE_COLOR")
        feed(node(m, "Constant", r=.2), "ROUGHNESS")
        feed(wire(lit, node(m, "Multiply", const_b=glow)), "EMISSIVE_COLOR")
        MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_NANITE)
    return graph


def glass(m, tex):
    """See-through, two-sided and clearer face on than at a slant."""
    put(m, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, two_sided=True, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING, screen_space_reflections=True)
    colour = node(m, "VectorParameter", parameter_name="Color", default_value=unreal.LinearColor(.05, .07, .065, 1))
    feed(colour, "BASE_COLOR")
    feed(scalar(m, "Roughness", .05), "ROUGHNESS")
    feed(scalar(m, "Metallic", 0.0), "METALLIC")
    feed(times(m, colour, scalar(m, "Glow", 0.0)), "EMISSIVE_COLOR")
    mix = wire(scalar(m, "Alpha", .1), node(m, "LinearInterpolate", const_b=.7))
    feed(wire(node(m, "Fresnel", exponent=5.0, base_reflect_fraction=.0), mix, "Alpha"), "OPACITY")


def helm(m, tex):
    """The still steering wheel in every car. Close before the eye it is not there: the driver holds one that turns, and two at once look like loose rods."""
    put(m, blend_mode=unreal.BlendMode.BLEND_MASKED)
    feed(node(m, "VectorParameter", parameter_name="Color", default_value=unreal.LinearColor(.035, .035, .038, 1)), "BASE_COLOR")
    feed(scalar(m, "Roughness", .25), "ROUGHNESS")
    feed(scalar(m, "Metallic", .4), "METALLIC")
    away = wire(node(m, "WorldPosition"), node(m, "Distance"), "A")
    wire(node(m, "CameraPositionWS"), away, "B")
    feed(wire(away, node(m, "Subtract", const_b=HELM)), "OPACITY_MASK")
    MEL.set_material_usage(m, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)


def plate(m, tex):
    """Digits of a number plate. The model carries 0 to 9 in each of the four places (which digit and which place is in its picture point); the car says its number, everything else is cut away."""
    put(m, blend_mode=unreal.BlendMode.BLEND_MASKED)
    feed(node(m, "VectorParameter", parameter_name="Color", default_value=unreal.LinearColor(.006, .007, .010, 1)), "BASE_COLOR")
    feed(scalar(m, "Roughness", .3), "ROUGHNESS")
    feed(scalar(m, "Metallic", 0.0), "METALLIC")
    ins = []
    for n in ("P", "N"):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", n)
        ins.append(i)
    shows = node(m, "Custom", inputs=ins, description="plate", output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1,
                 code="float k = floor(1.0 - P.y), w = k < .5 ? 1.0 : k < 1.5 ? 10.0 : k < 2.5 ? 100.0 : 1000.0; return abs(fmod(floor((floor(N + .5) + .5) / w), 10.0) - floor(P.x)) < .5 ? 1.0 : 0.0;")
    wire(node(m, "TextureCoordinate"), shows, "P")
    wire(scalar(m, "Number", 4471.0, use_custom_primitive_data=True, primitive_data_index=4), shows, "N")
    feed(shows, "OPACITY_MASK")


def rain(m, tex):
    """Falling streaks for upright sheets of 8 x 8 m."""
    put(m, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    move = wire(node(m, "TextureCoordinate", u_tiling=3.0, v_tiling=2.2), node(m, "Panner", speed_x=0.0, speed_y=-2.6))
    drops = wire(move, picture(m, "Streaks", tex["T_Rain"], "COLOR"))
    tint = node(m, "VectorParameter", parameter_name="Color", default_value=unreal.LinearColor(.045, .058, .08, 1))
    feed(times(m, drops, tint), "EMISSIVE_COLOR")


def sky(m, tex):
    """Low cloud over a city: near black above, a dull glow of street lamps along the roofs."""
    put(m, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, is_sky=True)
    up = wire(wire(node(m, "CameraVectorWS"), node(m, "ComponentMask", r=False, g=False, b=True, a=False)), node(m, "Abs"))
    mix = wire(node(m, "VectorParameter", parameter_name="Horizon", default_value=unreal.LinearColor(.034, .026, .024, 1)), node(m, "LinearInterpolate"))
    wire(node(m, "VectorParameter", parameter_name="Above", default_value=unreal.LinearColor(.0045, .0085, .017, 1)), mix, "B")
    feed(wire(wire(up, node(m, "Power", const_exponent=.45)), mix, "Alpha"), "EMISSIVE_COLOR")


def asset(name, folder, kind, factory):
    return load(f"{folder}/{name}") or unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, kind, factory)


def parent(name, graph, tex):
    m = asset(name, f"{GAME}/Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not signed(m, RECIPE):
        MEL.delete_all_material_expressions(m)
        graph(m, tex)
        MEL.recompile_material(m)
        sign(m, RECIPE)
    return m


def materials(spec, tex, twins=True, ground=()):
    """Slot name -> instance. Glowing ones get a twin, <name>_Lamp, that goes out with its circuit. Names that begin with one of `ground` are rained on."""
    soaked = parent("M_NR_Wet", wet, tex) if ground else None
    solid, clear = parent("M_NR_Surface", surface, tex), parent("M_NR_Glass", glass, tex)
    still = parent("M_NR_Helm", helm, tex) if "M_VhHelm" in spec else None
    digits = parent("M_NR_Plate", plate, tex) if "M_VhPlateNo" in spec else None
    out, wrong = {"rain": parent("M_NR_Rain", rain, tex), "sky": parent("M_NR_Sky", sky, tex)}, []
    todo = [(n, v, False) for n, v in spec.items()] + [(n + "_Lamp", v, True) for n, v in spec.items() if twins and v["glow"] and "alpha" not in v]
    for name, v, lamp in todo:
        try:
            i = asset(name, f"{GAME}/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            base = still if name == "M_VhHelm" else digits if name == "M_VhPlateNo" else clear if "alpha" in v else soaked if soaked and name.startswith(tuple(ground)) else solid
            mark = RECIPE + str(base.get_name()) + json.dumps(v)
            if not signed(i, mark):
                MEL.set_material_instance_parent(i, base)
                MEL.set_material_instance_vector_parameter_value(i, "Color", unreal.LinearColor(*v["color"], 1))
                for key, k in (("Roughness", "roughness"), ("Metallic", "metallic"), ("Glow", "glow")) + ((("Alpha", "alpha"),) if "alpha" in v else ()):
                    MEL.set_material_instance_scalar_parameter_value(i, key, v[k])
                if v["texture"]:
                    for key, k in (("BaseMap", "C"), ("RoughMap", "R"), ("NormalMap", "N")):
                        MEL.set_material_instance_texture_parameter_value(i, key, tex[f"T_{v['texture']}_{k}"])
                if lamp:
                    MEL.set_material_instance_static_switch_parameter_value(i, "OnCircuit", True)
                MEL.update_material_instance(i)
                sign(i, mark)
            out[name] = i
        except Exception as e:
            wrong.append(f"{name} ({e})")
    tally("materials", len(todo), wrong)
    return out


# ---------------------------------------------------------------- models
def fbx(skeletal, skeleton=None, collision=True, nanite=False):
    o = put(unreal.FbxImportUI(), import_mesh=True, import_as_skeletal=skeletal, import_animations=skeletal, import_materials=False, import_textures=False, create_physics_asset=False, automated_import_should_detect_type=False,
            mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH if skeletal else unreal.FBXImportType.FBXIT_STATIC_MESH)
    common = dict(normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, normal_generation_method=unreal.FBXNormalGenerationMethod.MIKK_T_SPACE, convert_scene=True, convert_scene_unit=False, force_front_x_axis=False)
    if skeletal:
        put(o.get_editor_property("skeletal_mesh_import_data"), import_morph_targets=False, use_t0_as_ref_pose=False, **common)
        put(o.get_editor_property("anim_sequence_import_data"), animation_length=unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME, import_bone_tracks=True, convert_scene=True, convert_scene_unit=False, force_front_x_axis=False)
        if skeleton:
            put(o, skeleton=skeleton)
    else:
        put(o.get_editor_property("static_mesh_import_data"), combine_meshes=True, auto_generate_collision=collision, build_nanite=nanite, generate_lightmap_u_vs=False, remove_degenerates=True, **common)
    return o


def dress(a, mats, prop, missing, own=None):
    """Gives every slot the material of the same name. own: the materials the model has now; Unreal keeps a slot of an older version of it, empty."""
    slots, changed = a.get_editor_property(prop), False
    for i, s in enumerate(slots):
        slot = str(s.get_editor_property("imported_material_slot_name"))
        want, have = mats.get(slot), s.get_editor_property("material_interface")
        if not want and own and slot not in own:
            continue
        if not want:
            missing.append(f"{a.get_name()}:{slot}")
        elif not have or have.get_path_name() != want.get_path_name():
            changed = True
            if prop == "static_materials":
                a.set_material(i, want)
            else:
                s.set_editor_property("material_interface", want)
                slots[i] = s
    if changed:
        if prop != "static_materials":
            a.set_editor_property(prop, slots)
        EAL.save_loaded_asset(a, False)


def misplaced(m, lo, hi, slack):
    """Compares with the bounds measured in Blender. Unreal mirrors Y; a mirror in X, a turn or a wrong scale all show here."""
    a, b = m["lo"], m["hi"]
    want = [a[0], -b[1], a[2], b[0], -a[1], b[2]]
    have = [lo.x, lo.y, lo.z, hi.x, hi.y, hi.z]
    off = max(abs(h - w * 100) for h, w in zip(have, want))
    return f"{off:.1f} cm off, has {[round(h, 1) for h in have]}" if off > slack else ""


def models(man, mats):
    names = [n for n, m in man.items() if not m["rigged"]]
    return fitted(family("models", [os.path.join(EXPORT, n + ".fbx") for n in names], f"{GAME}/Models", fbx(False), kind=unreal.StaticMesh), man, mats)


def fitted(out, man, mats):
    """Dresses the models that came in and compares them with what left Blender."""
    missing, wrong = [], []
    for n, a in out.items():
        dress(a, mats, "static_materials", missing, man[n].get("materials"))
        box = a.get_bounding_box()
        off = misplaced(man[n], box.min, box.max, .6)
        if off:
            wrong.append(f"{n} {off}")
    tally("model_materials", len(out), missing)
    tally("model_bounds", len(out), wrong)
    return out


def clips(folder):
    every = (EAL.load_asset(str(p).split(".")[0]) for p in EAL.list_assets(folder, True))
    return [x for x in every if isinstance(x, unreal.AnimSequence)]


def bring_moves(file, folder, mesh, again):
    """Over a figure that is already there Unreal refreshes the mesh and leaves the animations out (seen on the PC, Docs/PC_RUN.md). Then the old ones go and the new ones come in by themselves."""
    old = clips(folder)
    if old and not again:
        return
    for x in old:
        EAL.delete_loaded_asset(x)
    o = put(fbx(True, mesh.get_editor_property("skeleton")), import_mesh=False, mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION)
    task = put(unreal.AssetImportTask(), filename=file, destination_path=folder, destination_name=f"{mesh.get_name()}_Anim", automated=True, replace_existing=True, replace_existing_settings=True, save=False, options=o)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not clips(folder):
        raise RuntimeError("its animations did not come in")


def people(man, mats):
    """All figures have the same bones, so they share the guard's skeleton. Returns name -> mesh and name -> {clip: animation}."""
    out, moves, wrong, missing, skeleton = {}, {}, [], [], None
    names = sorted((n for n, m in man.items() if m["rigged"]), key=lambda n: n != "SK_Guard")
    for n in names:
        try:
            folder, m = f"{GAME}/People/{n}", man[n]
            file, again = os.path.join(EXPORT, n + ".fbx"), EAL.does_asset_exist(f"{folder}/{n}")
            a = bring_in(file, folder, fbx(True, skeleton), finish=lambda mesh: bring_moves(file, folder, mesh, again) if isinstance(mesh, unreal.SkeletalMesh) else None)
            if not isinstance(a, unreal.SkeletalMesh):
                raise RuntimeError(f"came in as {type(a).__name__}")
            skeleton = skeleton or a.get_editor_property("skeleton")
            dress(a, mats, "materials", missing)
            b, found = a.get_imported_bounds(), {}
            off = misplaced(m, b.origin - b.box_extent, b.origin + b.box_extent, 5)
            if off:
                wrong.append(f"{n} {off}")
            for x in clips(folder):
                clip = next((c for c in m["clips"] if str(x.get_name()).endswith("_" + c)), None)
                if clip:
                    found[clip] = x
                    EAL.save_loaded_asset(x, True)
            for c, seconds in m["clips"].items():
                have = unreal.AnimationLibrary.get_sequence_length(found[c]) if c in found else None
                if have is None or abs(have - seconds) > .07:
                    wrong.append(f"{n} {c} " + ("is missing" if have is None else f"lasts {have:.2f} s, not {seconds} s"))
            out[n], moves[n] = a, found
        except Exception as e:
            wrong.append(f"{n} ({e})")
    tally("people_materials", len(out), missing)
    tally("people", len(names), wrong)
    if skeleton:
        EAL.save_loaded_asset(skeleton, True)
    if "SK_Guard" in out:
        step("guard_root_scale_1", root_scale, out["SK_Guard"])
    return out, moves


def root_scale(mesh):
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, 0))
    c = actor.get_editor_property("skeletal_mesh_component")
    c.set_skinned_asset_and_update(mesh)
    bone = c.get_bone_name(0)
    s = c.get_socket_transform(bone, unreal.RelativeTransformSpace.RTS_COMPONENT).get_editor_property("scale3d")
    actors.destroy_actor(actor)
    check("guard_root_scale_1", str(bone) == "root" and abs(s.x - 1) < .01, f"bone={bone} scale={s.x:.3f}")


# ---------------------------------------------------------------- sound
def sounds():
    """Named after their files: the director finds them that way."""
    every = sorted(glob.glob(os.path.join(ROOT, "AudioSource", "**", "*.wav"), recursive=True))
    family("sounds", every, f"{GAME}/Audio", kind=unreal.SoundWave)
    family("voices", sorted(glob.glob(os.path.join(EXPORT, "voice", "*.wav"))), f"{GAME}/Audio/Voice", kind=unreal.SoundWave)


def classic():
    """The settings here are those of the classic FBX importer; the newer one reads them differently. Config/DefaultEngine.ini says the same."""
    unreal.SystemLibrary.execute_console_command(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(), "Interchange.FeatureFlags.Import.FBX 0")


def everything():
    """Imports it all and returns what the map needs. A step that fails leaves an empty shelf, not a stop."""
    classic()
    with open(os.path.join(EXPORT, "manifest.json")) as f:
        man = json.load(f)
    unreal.log(f"NR importing {len(man['meshes'])} models. The first run takes a while.")
    tex = step("textures", textures) or {}
    mats = step("materials", materials, man["materials"], tex) or {}
    meshes = step("models", models, man["meshes"], mats) or {}
    who, moves = step("people", people, man["meshes"], mats) or ({}, {})
    step("sounds", sounds)
    return dict(man=man, mats=mats, meshes=meshes, people=who, moves=moves)
