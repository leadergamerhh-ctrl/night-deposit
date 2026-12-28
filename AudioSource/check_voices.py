"""Writes down what each recorded line really says, with ElevenLabs speech to text, and compares it with the script. About 1 credit for 6 s.
python3 AudioSource/check_voices.py [id ...]   results are kept in heard.json, so nothing is checked twice"""
import csv
import difflib
import json
import os
import re
import subprocess
import sys
import urllib.request
import voices as V
KEEP = V.HERE + "/heard.json"; heard = json.load(open(KEEP)) if os.path.exists(KEEP) else {}; used = 0
flat = lambda s: re.sub(r"[^a-z ]", "", re.sub(r"\[.*?\]|\(.*?\)", " ", s.lower()).replace("'", "")).split()


def hear(f):
    global used
    b = "----nickelrain"; body = (f"--{b}\r\nContent-Disposition: form-data; name=\"model_id\"\r\n\r\nscribe_v1\r\n--{b}\r\nContent-Disposition: form-data; name=\"language_code\"\r\n\r\neng\r\n--{b}\r\nContent-Disposition: form-data; name=\"file\"; filename=\"a.mp3\"\r\nContent-Type: audio/mpeg\r\n\r\n").encode() + open(f, "rb").read() + f"\r\n--{b}--\r\n".encode()
    with urllib.request.urlopen(urllib.request.Request("https://api.elevenlabs.io/v1/speech-to-text", body, {"xi-api-key": "x", "Content-Type": "multipart/form-data; boundary=" + b}), timeout=90) as r: used += int(r.headers.get("character-cost") or 1); return json.load(r)


for r in V.script():
    f = f"{V.OUT}/{r['id']}.mp3"
    if not os.path.exists(f) or (sys.argv[1:] and r["id"] not in sys.argv[1:]): continue
    if r["id"] not in heard:
        j = hear(f); heard[r["id"]] = {"text": j["text"], "end": max([w["end"] for w in j["words"]] or [0])}; json.dump(heard, open(KEEP, "w"), indent=0, ensure_ascii=False)
    a, b = flat(r["text"]), flat(heard[r["id"]]["text"]); k = difflib.SequenceMatcher(None, " ".join(a), " ".join(b)).ratio()
    if k < .9: print(f"{k:.2f}  {r['id']}\n      script: {r['text']}\n      heard:  {heard[r['id']]['text']}")
print(len(heard), "checked,", used, "credits this run")
if used:
    csv.writer(open(V.LOG, "a", newline=""), lineterminator="\n").writerow(["AudioSource/heard.json", "Check of the recorded words by speech to text", "", "scribe_v1", "none", "", V.datetime.date.today().isoformat(), "", used])
