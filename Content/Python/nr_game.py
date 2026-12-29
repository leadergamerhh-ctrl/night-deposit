"""Builds the whole game in Unreal: the town and the plain test room as maps, and everything the parts of Source/NickelRain/Game load by name.
Runs at the end of nr_street.py, or alone:  UnrealEditor-Cmd.exe NickelRain.uproject -ExecutePythonScript=nr_game.py
Safe to run again. Results: Saved/game.json, and one line for all of it in Saved/street.json. What belongs to whom stands in Docs/UNREAL_GAME.md.

Each part is a file of its own with one function build(). It reports with check() and tally() from nr_assets, under names that begin with its own: town_, people_, hands_, screen_, sound_.
A part that breaks off or is not there yet stops nobody else."""
import importlib
import json
import os
import traceback
import unreal
import nr_assets as art
import nr_plan as plan
from nr_assets import EAL, GAME, ROOT, check, put

PARTS = ("town", "people", "hands", "screen", "sound")
TOWN, ROOM, MODE = f"{GAME}/Maps/L_PortSorrow", f"{GAME}/Maps/L_TestRoom", "/Script/NickelRain.NRPlayMode"


class Level:
    """A map that is laid out anew by a script. What carries the tag NRGame was put there by a script and is taken away first; whatever somebody added by hand stays."""

    def __init__(self, path):
        self.path = path
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        if EAL.does_asset_exist(path):
            if not self.levels.load_level(path):
                raise RuntimeError(f"{path} exists but cannot be opened")
            old = [a for a in self.actors.get_all_level_actors() if "NRGame" in [str(t) for t in a.tags]]
            if old:
                self.actors.destroy_actors(old)
        elif not self.levels.new_level(path):
            raise RuntimeError(f"Unreal could not make {path}")

    def spawn(self, kind, x, y, z=0.0, yaw=0.0, label="", folder="", tags=()):
        """Place in metres of the rules, and the turn to the left in degrees of a model that points along +x."""
        a = self.actors.spawn_actor_from_class(kind, unreal.Vector(*plan.unreal_place(x, y, z)), unreal.Rotator(roll=0, pitch=0, yaw=-yaw))
        if not a:
            raise RuntimeError(f"{label} could not be placed")
        a.tags = ["NRGame", *tags]
        a.set_actor_label(label)
        a.set_folder_path(folder)
        return a

    def model(self, mesh, x, y, z=0.0, yaw=0.0, scale=(1, 1, 1), label="", folder="", tags=(), shadow=True):
        """A model that only stands there. The rules know what is solid, so nothing here collides."""
        a = self.spawn(unreal.StaticMeshActor, x, y, z, yaw, label, folder, tags)
        c = a.static_mesh_component
        c.set_static_mesh(mesh)
        c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        if not shadow:
            c.set_cast_shadow(False)
        if tuple(scale) != (1, 1, 1):
            a.set_actor_scale3d(unreal.Vector(*scale))
        return a

    def start(self, x, y, yaw, name):
        """A place to begin, so that Unreal is content; the code moves the eye at once. And which game runs here."""
        self.spawn(unreal.PlayerStart, x, y, 1.0, yaw, "Start", "Game", ("NRStart",))
        mode = unreal.load_class(None, MODE)
        if mode:
            put(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_world_settings(), default_game_mode=mode)
        check(name, mode, MODE if mode else f"{MODE} is not in the compiled code")

    def save(self, name):
        check(name, self.levels.save_current_level(), self.path)


def write(name, report):
    os.makedirs(os.path.join(ROOT, "Saved"), exist_ok=True)
    with open(os.path.join(ROOT, "Saved", name), "w", encoding="utf-8") as f:
        json.dump(report, f, indent=1)


def run(parts=PARTS):
    """Every part after the other. The report is written after each one, so that a crash of Unreal does not take the others with it."""
    before = art.report["checks"]
    mine = art.report["checks"] = {}
    done = []
    art.classic()
    for name in parts:
        unreal.log(f"NR ---- {name}")
        try:
            importlib.import_module(f"nr_{name}").build()
            check(f"{name}_finished", True)
            done.append(name)
        except ModuleNotFoundError as e:
            check(f"{name}_finished", False, "not there yet" if e.name == f"nr_{name}" else traceback.format_exc(limit=-3))
        except Exception:
            check(f"{name}_finished", False, traceback.format_exc(limit=-3))
        write("game.json", {**art.report, "checks": mine})
        if hasattr(unreal, "collect_garbage"):
            unreal.collect_garbage()  # hundreds of pictures and models were opened, and the PC has 12 GB
    bad = [k for k, c in mine.items() if not c["ok"]]
    art.report["checks"] = before
    if before:  # called by nr_street.py: Tools/setup.ps1 shows this as a note and goes on, the street itself is not touched by it
        check("whole_game", not bad, f"{len(mine) - len(bad)} of {len(mine)} checks" + (", wrong: " + ", ".join(bad[:12]) if bad else ""))
        write("street.json", art.report)
    return mine


if __name__ != "nr_game":  # started by itself, not fetched by nr_street.py
    run()
