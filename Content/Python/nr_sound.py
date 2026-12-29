"""The sounds of the game: brings in every file of AudioSource/unreal and gives it what a game needs of it. Called by nr_game.py, or alone.
Which sounds there are is read from AudioSource/unreal itself and held against the table that the code plays from (Source/NickelRain/Game/NRSoundData.h).
The files are made by AudioSource/unreal/render.js and pack.py. The band's notes stay a plain file next to the project, the code reads them there."""
import glob
import os
import re
import unreal
from nr_assets import EAL, GAME, ROOT, bring_in, check, put, tally

SOURCE, AUDIO = os.path.join(ROOT, "AudioSource", "unreal"), f"{GAME}/Audio"


def wanted():
    """What the code asks for: name of the asset -> whether it runs in a circle."""
    with open(os.path.join(ROOT, "Source", "NickelRain", "Game", "NRSoundData.h"), encoding="utf-8") as f:
        text = f.read()
    out = {}
    rows = text[text.index("SoundRow Sounds[]"):]
    for name, takes, loop in re.findall(r'\{"(\w+)", (\d+), \d+, [^{}]*?, (true|false), (?:true|false)\}', rows[:rows.index("};")]):
        for k in range(int(takes)):
            out[f"S_{name}_{k}"] = loop == "true"
    for name in re.findall(r'\{"(\w+)", "\w+", "\w+", "[^"]*", "(?:[^"\\]|\\.)*", \d+, [\d.]+f?, true,', text):
        out[f"S_voice_{name}"] = False
    return out


def settings(loop, unknown):
    """Loops stay as they are, because every way of packing leaves a small gap at the seam. All of it lies ready in memory, so that no shot comes late: it is under 40 MB.
    Only going round in a circle is a must, and the code sees to that too. A name that this Unreal does not know is noted and left out."""
    want = {"looping": loop}
    for key, kind, value in (("loading_behavior", "SoundWaveLoadingBehavior", "FORCE_INLINE"), ("virtualization_mode", "VirtualizationMode", "PLAY_WHEN_SILENT"), ("sound_asset_compression_type", "SoundAssetCompressionType", "PCM")):
        if key == "sound_asset_compression_type" and not loop:
            continue
        found = getattr(getattr(unreal, kind, None), value, None)
        if found is None:
            unknown.add(f"{kind}.{value}")
        else:
            want[key] = found
    return want


def build():
    want, have, wrong, set_ = wanted(), {}, [], 0
    for file in sorted(glob.glob(os.path.join(SOURCE, "*.wav"))):
        name = os.path.splitext(os.path.basename(file))[0]
        try:
            asset = bring_in(file, AUDIO)
            if not isinstance(asset, unreal.SoundWave):
                raise RuntimeError(f"came in as {type(asset).__name__}")
            have[name] = asset
        except Exception as e:
            wrong.append(f"{name}: {e}")
    tally("sound_files", len(have) + len(wrong), wrong)

    wrong, unknown = [], set()
    for name, asset in have.items():
        try:
            new = {k: v for k, v in settings(want.get(name, False), unknown).items() if asset.get_editor_property(k) != v}
            if new:
                put(asset, **new)
                EAL.save_loaded_asset(asset)
                set_ += 1
        except Exception as e:
            wrong.append(f"{name}: {e}")
    tally("sound_settings", len(have), wrong)

    gone, more = sorted(set(want) - set(have)), sorted(set(have) - set(want))
    check("sound_table", want and not gone, f"{len(want)} sounds and voices asked for by the code" + (f", {len(gone)} missing: {', '.join(gone[:8])}" if gone else "") + (f", {len(more)} never used: {', '.join(more[:8])}" if more else ""))
    check("sound_loops", sum(want.values()) > 0, f"{sum(want.values())} run in a circle, {set_} files given new settings this time" + (f", not known to this Unreal: {', '.join(sorted(unknown))}" if unknown else ""))

    band = os.path.join(SOURCE, "band", "band.bin")
    size = os.path.getsize(band) if os.path.exists(band) else 0
    with open(band, "rb") if size else open(os.devnull, "rb") as f:
        head = f.read(4)
    check("sound_band", head == b"NRB1", f"{size / 1e6:.1f} MB of notes" if head == b"NRB1" else "missing" if not size else "only a placeholder, run: git lfs pull")


if __name__ == "__main__":
    build()
