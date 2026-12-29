"""Step 2 of 2: turns what render.js wrote into files for Unreal, measures them and writes what the code has to know about them.
python3 AudioSource/unreal/pack.py <folder of render.js>
Makes  S_<sound>_<take>.wav and S_voice_<line>.wav here, band/band.bin (every note of the band and the echo of the hall), Source/NickelRain/Game/NRSoundData.h and the lines of AudioSource/manifest.csv.
The rate of each sound is the lowest that keeps all but a thousandth of its strength. Loops are cut in a circle, so that the end runs into the start."""
import csv
import glob
import json
import os
import struct
import sys
import wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE)); RAW = sys.argv[1]
RATES, KEEP, SEND, VOICE, DAY = (16000, 22050, 32000, 44100), 1e-3, 10 ** (-66 / 20), 24000, "2026-12-29"
A = json.load(open(RAW + "/about.json")); wrong, table, sizes = [], [], {}


def read(name, channels=1):
    return np.fromfile(f"{RAW}/{name}.f32", dtype="<f4").astype(float).reshape(channels, -1)


def lowest(takes, sr, most=44100):
    """The lowest rate that loses nothing one would hear."""
    need = 0
    for d in takes:
        f = (np.abs(np.fft.rfft(d, axis=1)) ** 2).sum(0); f[0] = 0; left = np.cumsum(f[::-1])[::-1] / f.sum(); need = max(need, np.argmax(left < KEEP) * sr / d.shape[1] if (left < KEEP).any() else sr / 2)
    return next((r for r in RATES if r <= sr and need < .46 * r), min(sr, most))


def bend(d, sr, to, circle=False):
    """Another rate, through the whole spectrum at once. A circle stays a circle."""
    if sr == to: return d
    n = d.shape[1]; g = np.gcd(sr, to); whole = n if circle else -(-(n + 400) // (sr // g)) * (sr // g); m = round(whole * to / sr); f = np.fft.rfft(np.pad(d, ((0, 0), (0, whole - n))), axis=1)[:, :m // 2 + 1]
    if m // 2 < whole // 2: f = f * np.clip((m // 2 - np.arange(f.shape[1])) / (m * .02), 0, 1)
    out = np.fft.irfft(f, m, axis=1) * m / whole; return out if circle else out[:, :-(-n * to // sr)]


def round_off(d, name, sr):
    """The browser's last filter starts from silence, which leaves a step at the start of a loop. Here it is taken off and laid on again as if the loop had always been running."""
    x = np.cumsum(d - .9985 * np.pad(d, ((0, 0), (1, 0)))[:, :-1], axis=1); f = np.fft.rfft(x, axis=1); w = np.exp(-2j * np.pi * np.arange(f.shape[1]) / x.shape[1]); d = np.fft.irfft(f * (1 - w) / (1 - .9985 * w), x.shape[1], axis=1)
    if name == "l_siren":  # its own filters start from silence too: begin after a tenth of a second, 22 whole swings, and run the end into what was before
        a, m = sr // 10, sr * 3 // 100; k = np.linspace(0, 1, m); d = np.concatenate([d[:, a:-m], d[:, -m:] * (1 - k) + d[:, a - m:a] * k], axis=1)
    return d


def cut(d, fade=.004, sr=44100):
    """Takes away the silence behind the last audible sound."""
    n = min(d.shape[1], np.nonzero(np.abs(d).max(0) > SEND * np.abs(d).max())[0][-1] + int(fade * sr) + 1); d = d[:, :n].copy(); m = int(fade * sr); d[:, -m:] *= np.linspace(1, 0, m); return d


def seam(d):
    """How large the step from the end to the start is, against the largest steps inside (99.9 of 100)."""
    s = np.abs(np.diff(np.concatenate([d, d[:, :1]], axis=1), axis=1)); return float((s[:, -1] / np.quantile(s, .999, axis=1)).max())


def write(name, d, sr):
    p = float(np.abs(d).max())
    if p >= .999: wrong.append(f"{name} would clip, {p:.3f}")
    q = np.round(d * 32767).astype("<i2"); f = wave.open(f"{HERE}/{name}.wav", "wb"); f.setnchannels(d.shape[0]); f.setsampwidth(2); f.setframerate(sr); f.writeframes(q.T.tobytes()); f.close(); return d.shape[1] / sr


for old in glob.glob(HERE + "/S_*.wav"): os.remove(old)
lengths, sounds, seams = [], [], []
for s in A["S"]:
    ch, sr = 2 if s["stereo"] else 1, s["rate"]; takes = [read(f"fx_{s['name']}_{k}", ch) for k in range(s["takes"])]
    if s["loop"]: takes = [round_off(d, s["name"], sr) for d in takes]
    to = lowest(takes, sr); to = min(to, 32000) if ch == 2 or s["loop"] else to; s["first"] = len(lengths)
    for k, d in enumerate(takes):
        d = bend(d, sr, to, True) if s["loop"] else cut(bend(d, sr, to), sr=to)
        if s["loop"]: seams.append((seam(d), s["name"]))
        sec = write(f"S_{s['name']}_{k}", d, to); lengths.append(sec); table.append((f"S_{s['name']}_{k}", f"{'Loop' if s['loop'] else 'Sound'} {s['name']}, take {k + 1} of {s['takes']}", f"{'stereo' if ch == 2 else 'mono'} {to} Hz 16 bit", sec))
gains = {}
for l in A["lines"]:
    if not l["rec"]: continue
    horn = l["who"] == "sergeant" and l["id"].startswith("sergeant"); d = read(f"voice_{l['id']}"); d = bend(d, A["voiceRate"], VOICE) * (1 if horn else 10 ** (l["db"] / 20)); p = np.abs(d).max(); g = max(1., p / .95); gains[l["id"]] = g; m = int(.02 * VOICE); d = d / g; d[:, -m:] *= np.linspace(1, 0, m); d[:, :48] *= np.linspace(0, 1, 48)
    sec = write(f"S_voice_{l['id']}", d, VOICE); table.append((f"S_voice_{l['id']}", f"Voice line for Unreal from Web/data/voice/{l['id']}.mp3", f"mono {VOICE} Hz 16 bit" + (", bullhorn in it" if horn else ""), sec))

# the band
notes, body, at = [], [], 0
for i in A["I"]:
    takes = [read(f"note_{i['name']}_{k}") for k in range(i["notes"])]; to = min(lowest(takes, i["rate"]), 32000); i["first"], i["to"] = len(notes), to
    for d in takes:
        d = cut(bend(d, i["rate"], to), sr=to)[0]
        if np.abs(d).max() >= .999: wrong.append(f"note of {i['name']} would clip")
        notes.append((at, len(d), to)); body.append(np.round(d * 32767).astype("<i2")); at += len(d)
hall = read("hall", 2); most = float(np.abs(hall).max()); os.makedirs(HERE + "/band", exist_ok=True)
with open(HERE + "/band/band.bin", "wb") as f:
    f.write(b"NRB1" + struct.pack("<iiif", len(notes), at, hall.shape[1], most)); f.write(np.array(notes, dtype="<i4").tobytes()); f.write(np.concatenate(body).tobytes()); f.write(np.round(hall / most * 32767).astype("<i2").T.tobytes())

# what the code has to know
name = lambda s: "".join(w[0].upper() + w[1:] for w in s.split("_")); num = lambda v: (lambda t: t + ("f" if "." in t else ".f"))(f"{v:.6g}" if "e" not in f"{v:.6g}" else f"{v:.6f}"); flag = lambda b: "true" if b else "false"; text = lambda s: json.dumps(s, ensure_ascii=True) if s else '""'
who = []; [who.append(l["who"]) for l in A["lines"] if l["who"] not in who]; BUS = {"music": 0, "fx": 1, "voice": 2, "amb": 3, "ui": 4}
with open(ROOT + "/Source/NickelRain/Game/NRSoundData.h", "w", encoding="utf-8") as f:
    f.write("""// Written by AudioSource/unreal/pack.py from Web/src/audio.js and Web/data/voice/lines.json. Do not change it by hand.
#pragma once

namespace nra
{
enum class EBus : int { Music, Effects, Voice, Ambience, Menu, Count };
struct SoundRow { const char* Name; int Takes, First; float Level, Reach; int Prio; float Jitter, Room; int Overlap; EBus Bus; bool bLoop, bStereo; }; // First: where its lengths begin
struct LineRow { const char *Id, *Who, *Use, *Name, *Text; int Priority; float Length; bool bRecorded; const char* Also; float Gain; };
struct PlayerRow { const char* Name; int Lo, Hi, Gap, Takes, First; float Seconds, Level, Pan, Room, Release, Lag, Loose; }; // First: his first note in band.bin. Seconds: as long as he can hold it
enum class ESound : int
{
""")
    for k in range(0, len(A["S"]), 12): f.write("\t" + " ".join(name(s["name"]) + "," for s in A["S"][k:k + 12]) + "\n")
    f.write("\tCount, None = -1\n};\ninline constexpr SoundRow Sounds[] = {\n")
    for s in A["S"]: f.write(f"\t{{\"{s['name']}\", {s['takes']}, {s['first']}, {num(s['level'])}, {num(s['reach'])}, {s['prio']}, {num(s['jitter'])}, {num(s['room'])}, {s['overlap']}, EBus({BUS[s['bus']]}), {flag(s['loop'])}, {flag(s['stereo'])}}},\n")
    f.write("};\ninline constexpr float Lengths[] = {\n")
    for k in range(0, len(lengths), 20): f.write("\t" + " ".join(num(round(v, 4)) + "," for v in lengths[k:k + 20]) + "\n")
    f.write("};\nstruct GunRow { float Level, Tail, Rate, Reach; };\ninline constexpr GunRow GunSounds[] = {" + ", ".join("{" + ", ".join(num(v) for v in g) + "}" for g in A["G"]) + "};\n")
    f.write("inline constexpr LineRow Lines[] = {\n")
    for l in A["lines"]: f.write(f"\t{{{text(l['id'])}, {text(l['who'])}, {text(l['use'])}, {text(l['name'])}, {text(l['text'])}, {l['priority']}, {num(l['len'])}, {flag(l['rec'])}, {text(l.get('also'))}, {num(gains.get(l['id'], 1))}}},\n")
    f.write("};\nenum class EPlayer : int { " + ", ".join(name(i["name"]) for i in A["I"]) + ", Count };\ninline constexpr PlayerRow Players[] = {\n")
    for i in A["I"]: f.write(f"\t{{\"{i['name']}\", {i['lo']}, {i['hi']}, {i['gap']}, {i['takes']}, {i['first']}, {num(np.ceil(i['sec'] * i['rate']) / i['rate'])}, {num(i['level'])}, {num(i['pan'])}, {num(i['room'])}, {num(i['rel'])}, {num(i['lag'])}, {num(i['loose'])}}},\n")
    f.write(f"}};\ninline constexpr int Notes = {len(notes)};\n}} // namespace nra\n")

# the list of all sounds of the project: a line for each new file
M = ROOT + "/AudioSource/manifest.csv"; rows = list(csv.reader(open(M, encoding="utf-8", newline=""))); end = "\r\n" if b"\r\n" in open(M, "rb").read() else "\n"; rows = [r for r in rows if not r[0].startswith("AudioSource/unreal/")]
own = "made by own code: AudioSource/unreal/render.js and pack.py from Web/src/audio.js"
for n, what, how, sec in table: rows.append([f"AudioSource/unreal/{n}.wav", what, "" if "voice" in n else own, "none", "none", how, DAY, f"{sec:.2f}", "0"])
rows.append(["AudioSource/unreal/band/band.bin", f"All {len(notes)} notes of the band and the echo of the hall", own, "none", "none", "mono 16 bit, 16000 to 32000 Hz", DAY, f"{sum(n / r for _, n, r in notes):.2f}", "0"])
csv.writer(open(M, "w", encoding="utf-8", newline=""), lineterminator=end).writerows(rows)

files = glob.glob(HERE + "/S_*.wav"); size = lambda g: sum(os.path.getsize(p) for p in g) / 1e6; voice = [p for p in files if "S_voice_" in p]
print(f"{len(files) - len(voice)} sounds {size(set(files) - set(voice)):.1f} MB, {len(voice)} voices {size(voice):.1f} MB, band {size([HERE + '/band/band.bin']):.1f} MB, together {size(files + [HERE + '/band/band.bin']):.1f} MB")
print("steps at the seams of loops (1 = as large as the sharpest steps inside):", " ".join(f"{n} {v:.2f}" for v, n in sorted(seams, reverse=True)))
wrong += [f"seam of {n} {v:.2f}" for v, n in seams if v > 1.05]; print("WRONG:", wrong) if wrong else print("nothing clips, no seam stands out"); sys.exit(1 if wrong else 0)
