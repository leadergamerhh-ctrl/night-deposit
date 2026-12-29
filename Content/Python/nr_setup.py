"""Builds everything that must exist as Unreal assets. Safe to run again.
Runs the pipeline proof, then makes the gray test room. Results: Saved/pipeline_proof.json"""
import json
import os
import traceback
import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SAVED = os.path.join(ROOT, "Saved")
EAL = unreal.EditorAssetLibrary
report = {"engine": unreal.SystemLibrary.get_engine_version(), "checks": {}}


def check(name, ok, detail=""):
    report["checks"][name] = {"ok": bool(ok), "detail": str(detail)}
    (unreal.log if ok else unreal.log_error)(f"NR {'PASS' if ok else 'FAIL'} {name} {detail}")


def bring_in(file, folder, skeletal=None):
    t = unreal.AssetImportTask()
    t.filename, t.destination_path = os.path.join(ROOT, file), folder
    t.automated, t.replace_existing, t.save = True, True, True
    if skeletal is not None:
        o = unreal.FbxImportUI()
        o.import_mesh, o.import_as_skeletal, o.import_animations = True, skeletal, skeletal
        o.import_materials = o.import_textures = o.automated_import_should_detect_type = False
        o.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH if skeletal else unreal.FBXImportType.FBXIT_STATIC_MESH
        t.options = o
    def run():
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
        # The task may name only the main asset; the folder also shows what came with it, such as animations.
        paths = [str(p) for p in t.imported_object_paths] + [str(p) for p in EAL.list_assets(folder, True)]
        return [EAL.load_asset(p) for p in dict.fromkeys(paths)]

    got = run()
    if skeletal:
        mesh = next((a for a in got if isinstance(a, unreal.SkeletalMesh)), None)
        if mesh and not any(isinstance(a, unreal.AnimSequence) for a in got):
            # Over a rig that is already there Unreal refreshes the mesh and leaves the animation out, so it comes in by itself.
            o.import_mesh, o.mesh_type_to_import = False, unreal.FBXImportType.FBXIT_ANIMATION
            o.skeleton = mesh.skeleton
            t.destination_name = mesh.get_name() + "_Anim"
            got = [mesh] + run()
        for a in got:
            EAL.save_loaded_asset(a, True)  # the task saves the mesh, not its skeleton and animation
    return got


def proof():
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cube = next(a for a in bring_in("Art/proof/SM_ProofCube.fbx", "/Game/NickelRain/Proof/Cube", False) if isinstance(a, unreal.StaticMesh))
    b = cube.get_bounding_box()
    size = [round(getattr(b.max, k) - getattr(b.min, k), 2) for k in "xyz"]
    check("cube_is_100_units", all(abs(s - 100) < .5 for s in size), size)
    choose_rig(actors)
    snd = [a for a in bring_in("AudioSource/proof_tumbler.wav", "/Game/NickelRain/Proof/Audio") if isinstance(a, unreal.SoundWave)]
    check("sound_imports", snd and snd[0].get_editor_property("duration") > .2, snd[0].get_editor_property("duration") if snd else "")
    return cube, snd[0] if snd else None


RIGS = ("cm", "none", "all")  # Art/proof/SK_Proof_<name>.fbx, the way build_assets.py exports people first


def measure_rig(variant, actors):
    """Imports one test rig. Returns whether people could be made that way, and what was measured."""
    got = bring_in(f"Art/proof/SK_Proof_{variant}.fbx", f"/Game/NickelRain/Proof/Rig_{variant}", True)
    mesh = next((a for a in got if isinstance(a, unreal.SkeletalMesh)), None)
    if not mesh:
        return False, "was not imported"
    actor = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, 0))
    comp = actor.skeletal_mesh_component
    comp.set_skinned_asset_and_update(mesh)
    bone = comp.get_bone_name(0)
    s = comp.get_socket_transform(bone, unreal.RelativeTransformSpace.RTS_COMPONENT).scale3d
    height, moves = mesh.get_bounds().box_extent.z * 2, any(isinstance(a, unreal.AnimSequence) for a in got)
    actors.destroy_actor(actor)
    fits = str(bone) == "root" and abs(s.x - 1) < .01 and abs(height - 200) < 12 and moves
    return fits, f"first bone {bone}, scale {s.x:.3f} (1 wanted), height {height:.1f} (200 wanted), animation {'yes' if moves else 'missing'}"


def choose_rig(actors):
    """Scale AND height AND animation have to be right in the same file. Tools/setup.ps1 recommends every rig_<name>_root_scale_1 that passes, so only the chosen one gets that name; the others are told as measurements."""
    seen = {}
    for v in RIGS:
        try:
            seen[v] = measure_rig(v, actors)
        except Exception:
            seen[v] = False, traceback.format_exc(limit=-2)
    best = next((v for v in RIGS if seen[v][0]), None)
    for v, (fits, words) in seen.items():
        if v != best:
            check(f"rig_{v}_measured", True, ("would do as well: " if fits else "NOT usable for people: ") + words)
    if best:
        check(f"rig_{best}_root_scale_1", True, seen[best][1])
    report["rig"] = best
    check("rig_for_people", best, f"use SK_Proof_{best}: scale, height and animation are right" if best else "no file has the right scale and height together: " + "; ".join(f"{v}: {w}" for v, (_, w) in seen.items()))


def gray_material(name, color, rough=.8):
    path = f"/Game/NickelRain/Gray/{name}"
    if EAL.does_asset_exist(path):
        return EAL.load_asset(path)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, "/Game/NickelRain/Gray", unreal.Material, unreal.MaterialFactoryNew())
    lib = unreal.MaterialEditingLibrary
    c = lib.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 0)
    c.set_editor_property("constant", unreal.LinearColor(*color, 1))
    lib.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    r = lib.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 200)
    r.set_editor_property("r", rough)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(m)
    EAL.save_asset(path)
    return m


def gray_room(sound):
    path = "/Game/NickelRain/Maps/L_GrayRoom"
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if EAL.does_asset_exist(path):
        levels.load_level(path)
        for a in actors.get_all_level_actors():
            if "NR" in [str(t) for t in a.tags]:
                actors.destroy_actor(a)
    else:
        levels.new_level(path)
    cube = EAL.load_asset("/Engine/BasicShapes/Cube")
    floor, wall, prop = gray_material("M_GrayFloor", (.18, .18, .19)), gray_material("M_GrayWall", (.32, .33, .35)), gray_material("M_GrayProp", (.55, .33, .12))

    def spawn(cls, x, y, z, rot=(0, 0, 0), label=""):
        a = actors.spawn_actor_from_class(cls, unreal.Vector(x, y, z), unreal.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2]))
        a.tags = ["NR"]
        if label:
            a.set_actor_label(label)
        return a

    def box(label, x, y, z, sx, sy, sz, mat, rot=(0, 0, 0)):  # centimetres; z is the underside
        a = spawn(unreal.StaticMeshActor, x, y, z + sz / 2, rot, label)
        a.static_mesh_component.set_static_mesh(cube)
        a.static_mesh_component.set_material(0, mat)
        a.set_actor_scale3d(unreal.Vector(sx / 100, sy / 100, sz / 100))

    box("Floor", 0, 0, -20, 3000, 2400, 20, floor)
    for n, x, y, sx, sy in (("N", 1510, 0, 20, 2400), ("S", -1510, 0, 20, 2400), ("E", 0, 1210, 3040, 20), ("W", 0, -1210, 3040, 20)):
        box(f"Wall_{n}", x, y, 0, sx, sy, 500, wall)
    for i, h in enumerate((20, 40, 60, 80, 100, 120)):  # which heights can be stepped on or jumped
        box(f"Step_{h}cm", -900 + i * 160, -900, 0, 130, 130, h, prop)
    for i, gap in enumerate((150, 250, 350, 450)):      # jump gaps between platforms
        box(f"Gap_{gap}cm", -1000 + sum((150, 250, 350, 450)[:i]) + i * 200 + 100, 900, 0, 200, 220, 100, prop)
    box("Gap_end", -1000 + 1200 + 900, 900, 0, 200, 220, 100, prop)
    for i in range(6):
        box(f"Ramp_step_{i}", -1300 + i * 45, 650, 0, 45, 160, (i + 1) * 100 / 6, prop)
    for i, w in enumerate((80, 100, 120)):              # doorway widths, 210 cm high
        y = -300 + i * 300
        box(f"Door_{w}_l", 500, y - w / 2 - 50, 0, 20, 100, 300, wall)
        box(f"Door_{w}_r", 500, y + w / 2 + 50, 0, 20, 100, 300, wall)
        box(f"Door_{w}_top", 500, y, 210, 20, w, 90, wall)
    box("Crawl_roof", 950, -500, 125, 400, 200, 20, wall); box("Crawl_l", 950, -610, 0, 400, 20, 145, wall); box("Crawl_r", 950, -390, 0, 400, 20, 145, wall)
    for i, a in enumerate((20, 35, 50)):
        box(f"Slope_{a}deg", 1000 + i * 180, 300, -10, 160, 400, 20, prop, (a, 0, 0))
    for i in range(5):                                   # narrow corner, to catch the camera clipping
        box(f"Corner_{i}", -600 + (i % 2) * 90, -300 + i * 100, 0, 20, 110, 250, wall)
    spawn(unreal.PlayerStart, -1200, 0, 100, label="Start")
    sun = spawn(unreal.DirectionalLight, 0, 0, 900, (0, -48, 35), "Key")
    sun.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)  # fully dynamic: never asks for a lighting build
    sun.light_component.set_editor_property("intensity", 4.0)
    sky = spawn(unreal.SkyLight, 0, 0, 900, label="Fill")
    sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky.light_component.set_editor_property("real_time_capture", True)
    spawn(unreal.SkyAtmosphere, 0, 0, 0, label="Sky")
    if sound:
        s = spawn(unreal.AmbientSound, -1200, 250, 120, label="Proof sound")
        s.audio_component.set_sound(sound)
    check("gray_room_saved", levels.save_current_level())


try:
    os.makedirs(SAVED, exist_ok=True)
    # The options above are those of the classic FBX importer. Config/DefaultEngine.ini says the same.
    unreal.SystemLibrary.execute_console_command(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(), "Interchange.FeatureFlags.Import.FBX 0")
    _, sound = proof()
    gray_room(sound)
except Exception:
    check("script_finished", False, traceback.format_exc())
else:
    check("script_finished", True)
with open(os.path.join(SAVED, "pipeline_proof.json"), "w") as f:
    json.dump(report, f, indent=1)
