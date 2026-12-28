"""Records every short voiced line with ElevenLabs. Only makes files that are missing, so credits are never spent twice.
python3 AudioSource/voices.py            estimate only
python3 AudioSource/voices.py make [N]   record what is missing, at most N lines
python3 AudioSource/voices.py index      rewrite Web/data/voice/lines.json and the lengths in manifest.csv (needs ffmpeg)
The lines are in script.tsv. The service's proxy adds the key; none is stored here."""
import concurrent.futures
import csv
import datetime
import json
import os
import re
import subprocess
import sys
import threading
import urllib.request
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = HERE + "/../Web/data/voice"; LOG = HERE + "/manifest.csv"; LIMIT = 3300; RATE = .2174
CAST = {  # part: voice id, manifest name, stability, game character, name for the subtitle, style
    "dot": ("XrExE9yKIg1WjnnlVkGX", "Matilda: Dot Vance, the marksman. Forties, dry, unhurried until she is not", .5, "dot", "Dot"),
    "sal": ("SOYHLrjzK2X1ezoPC6cr", "Harry: Sal Pruitt, the muscle. Big, loud, tender about food and family", .5, "sal", "Sal"),
    "augie": ("iP95p4xoKVk53GoZ742B", "Chris: Augie Bell, driver and mechanic. Nervous, fast, loves machines", .5, "augie", "Augie"),
    "wren": ("CwhRBWXzGAHq8TQ4Fs17", "Roger: Wren Calloway, the player. Low, tired, in charge", .5, "wren", "Wren"),
    "cop1": ("cjVigY5qzO86Huf0OWal", "Eric: patrolman, by the book", .5, "cop", "Policeman"),
    "cop2": ("N2lVS1w4EtoT3dr4eOWO", "Callum: patrolman, hard-bitten", .5, "cop", "Policeman"),
    "cop3": ("nPczCjzI2devNBz1zQrb", "Brian: riot officer and Bulldog, deep", .5, "cop", "Policeman"),
    "sergeant": ("pNInz6obpgDQGcFmaJgB", "Adam: Sergeant Malloy, Port Sorrow police, on a bullhorn", .5, "sergeant", "Sergeant Malloy"),
    "man1": ("bIHbv24MWmeRgasZH58o", "Will: customer or passer-by", .5, "man", "Man"),
    "woman1": ("cgSgspJ2msm6clMCkdW9", "Jessica: customer or passer-by", .5, "woman", "Woman")}
MODEL = "eleven_v3"
# The first night's 32 lines, recorded with eleven_multilingual_v2: file, who, use, priority. Their words are in the manifest.
# Old lines that a policeman can say as well.
ALSO = {"a_spot1": "cop:stop", "b_spot1": "cop:spot", "p_spot1": "cop:spot", "b_body1": "cop:man_down", "b_lost1": "cop:lost", "p_lost1": "cop:lost", "p_search1": "cop:search", "b_search1": "cop:search", "p_in1": "cop:push"}
OLD = {"a": ("sully", "Sully"), "b": ("dobbs", "Dobbs"), "p": ("sergeant", "Policeman")}


def script():
    n, rows = {}, list(csv.DictReader(open(HERE + "/script.tsv", encoding="utf-8"), delimiter="\t", quoting=csv.QUOTE_NONE))
    for r in rows:
        k = r["who"] + "_" + r["use"]; n[k] = n.get(k, 0) + 1; r["id"] = f"{k}{n[k]}" if not k[-1].isdigit() else f"{k}_{n[k]}"; r["say"] = f"[{r['style']}] {r['text']}"
    return rows


lock = threading.Lock()


def record(r):
    vid, name, st = CAST[r["who"]][:3]; f = f"{OUT}/{r['id']}.mp3"; body = {"text": r["say"], "model_id": MODEL, "voice_settings": {"stability": st}}
    q = urllib.request.Request(f"https://api.elevenlabs.io/v1/text-to-speech/{vid}?output_format=mp3_44100_64", json.dumps(body).encode(), {"xi-api-key": "x", "Content-Type": "application/json"})
    with urllib.request.urlopen(q, timeout=90) as h: data = h.read(); cost = int(h.headers.get("character-cost") or round(len(r["say"]) * RATE))
    with lock:
        open(f, "wb").write(data)
        with open(LOG, "a", newline="") as fh: csv.writer(fh, lineterminator="\n").writerow([f"Web/data/voice/{r['id']}.mp3", f"Voice, {r['who']}: {r['use']}", r["say"], MODEL, name, json.dumps({"stability": st}), datetime.date.today().isoformat(), seconds(f), cost])
    return cost


def seconds(f): return round(float(subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", f], capture_output=True, text=True).stdout or 0), 2)


def spent(): return sum(int(r["credits"] or 0) for r in csv.DictReader(open(LOG)))


def loud(f):
    """Level in the loudest 0.4 s and where speech starts and ends, so that lines can be matched and trimmed when played."""
    import numpy as np
    a = np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", f, "-ac", "1", "-ar", "16000", "-f", "s16le", "-"], capture_output=True).stdout, np.int16) / 32768
    h = 160; e = np.sqrt(np.maximum((a[:len(a) // h * h].reshape(-1, h) ** 2).mean(1), 1e-12)); w = np.sqrt(np.convolve(e ** 2, np.ones(40) / 40, "same")).max(); on = np.where(e > w * .06)[0]
    return 20 * float(np.log10(w)), 20 * float(np.log10(np.abs(a).max())), float(on[0]) * .01, float(on[-1] + 1) * .01


def index():
    rows = list(csv.DictReader(open(LOG))); by = {r["file"]: r for r in rows}; out = []; new = {r["id"]: r for r in script()}
    for f, r in by.items():
        p = HERE + "/../" + f if "/" in f else HERE + "/" + f
        if not r["duration_s"] and p.endswith((".mp3", ".wav")): r["duration_s"] = seconds(p)
        if not f.startswith("Web/data/voice/"): continue
        k = os.path.basename(f)[:-4]; s = new.get(k)
        if s: who, name, use, text, pri = CAST[s["who"]][3], CAST[s["who"]][4], s["use"], s["text"], int(s["priority"])
        else:
            m = re.match(r"([abp])_([a-z]+)\d", k); who, name = OLD[m[1]]; use, text, pri = m[2], r["prompt"], {"idle": 0, "spot": 4, "in": 5, "body": 4, "phone": 4}.get(m[2], 2)
        rms, peak, a, b = loud(p); out.append({"id": k, "who": who, "voice": s["who"] if s else m[1], "name": name, "use": use, "priority": pri, "text": text, "rec": True, "len": round(b - a + .06, 2), "at": round(max(0, a - .03), 2), "db": round(min(-16 - rms, -1 - peak + 7), 1), **({"also": ALSO[k]} if k in ALSO else {})})
    for r in script():  # not recorded yet: the subtitle still needs its words and a length
        if f"Web/data/voice/{r['id']}.mp3" not in by: out.append({"id": r["id"], "who": CAST[r["who"]][3], "voice": r["who"], "name": CAST[r["who"]][4], "use": r["use"], "priority": int(r["priority"]), "text": r["text"], "rec": False, "len": round(.5 + .058 * len(r["text"]), 2)})
    csv_out = open(LOG, "w", newline=""); w = csv.DictWriter(csv_out, rows[0].keys(), lineterminator="\n"); w.writeheader(); w.writerows(rows)
    open(OUT + "/lines.json", "w", encoding="utf-8").write("[\n" + ",\n".join(json.dumps(o, ensure_ascii=False) for o in out) + "\n]\n"); print(sum(o["rec"] for o in out), "recorded lines,", round(sum(o["len"] for o in out if o["rec"])), "s;", sum(not o["rec"] for o in out), "still to record")


if __name__ == "__main__":
    todo = [r for r in script() if not os.path.exists(f"{OUT}/{r['id']}.mp3")]; est = round(sum(len(r["say"]) for r in todo) * RATE)
    print(len(todo), "lines to record, about", est, "credits; logged so far", spent())
    if sys.argv[1:2] == ["index"]: index()
    if sys.argv[1:2] == ["make"]:
        todo = todo[:int(sys.argv[2])] if len(sys.argv) > 2 and sys.argv[2].isdigit() else [r for r in todo if r["id"] in sys.argv[2:]] if len(sys.argv) > 2 else todo
        assert spent() + est < 5000, "over the owner's limit"
        with concurrent.futures.ThreadPoolExecutor(2) as ex:
            used = 0
            for r, j in [(r, ex.submit(record, r)) for r in todo]:
                try: used += j.result()
                except Exception as e: print("not made:", r["id"], e, getattr(e, "read", lambda: b"")()[:200])
        print("credits used this run:", used)
