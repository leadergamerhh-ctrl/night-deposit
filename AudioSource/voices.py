"""Records the guards' short lines with ElevenLabs. Only makes files that are missing, so credits are never spent twice.   python3 AudioSource/voices.py"""
import csv
import datetime
import json
import os
import subprocess
import urllib.request
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = HERE + "/../Web/data/voice"; MODEL = "eleven_multilingual_v2"
CAST = {"a": ("pqHfZKP75CvOlQylNhV4", "Bill: Sully, the old night watchman", dict(stability=.42, similarity_boost=.75, style=.35)),
        "b": ("nPczCjzI2devNBz1zQrb", "Brian: Dobbs, the second watchman", dict(stability=.4, similarity_boost=.75, style=.4)),
        "p": ("pNInz6obpgDQGcFmaJgB", "Adam: Sergeant Malloy, Port Sorrow police", dict(stability=.45, similarity_boost=.75, style=.4))}
LINES = {
    "a": {"huh1": "Huh? Who's there?", "huh2": "What in the... did you hear that?", "look1": "Better have a look.", "clear1": "Rats. Always the rats.", "clear2": "Nothing. I'm gettin' too old for this.", "search1": "Come on out. I know somebody's in here.", "spot1": "Hey! You! Stay right there!", "spot2": "Thief! Moreau, we got a thief!",
          "lost1": "Where'd you go, you little ghost?", "phone1": "Operator! Get me the police!", "dead1": "Hello? Hello! The line's dead!", "dark1": "Aw, not the lights again.", "light1": "There. Let there be light.", "open1": "That door was shut. I shut it myself.", "body1": "Hey! Hey, wake up, pal! Who did this?", "wake1": "Ohh... my head...",
          "idle1": "Forty years of rain, and they pay me in nickels.", "idle2": "They say somebody's been hittin' the shops on Canal Street.", "idle3": "Moreau changed the combination again. Won't even tell me."},
    "b": {"huh1": "Hold it. What was that?", "look1": "I'm checkin' it out.", "clear1": "Just the pipes.", "search1": "You picked the wrong shop, friend.", "spot1": "There! By the counter!", "lost1": "He can't have gone far.", "dark1": "Somebody check that fuse box.", "body1": "Man down! He's in the building!", "idle1": "Boss says two of us now. After last night."},
    "p": {"in1": "Port Sorrow police! Nobody moves!", "spot1": "There's our ghost. Drop it!", "search1": "Check every corner. Every one.", "lost1": "Slippery. Real slippery."}}
os.makedirs(OUT, exist_ok=True); used = 0; log = HERE + "/manifest.csv"; have = open(log).read()
for who, lines in LINES.items():
    vid, name, st = CAST[who]
    for key, text in lines.items():
        f = f"{OUT}/{who}_{key}.mp3"
        if os.path.exists(f): continue
        q = urllib.request.Request(f"https://api.elevenlabs.io/v1/text-to-speech/{vid}?output_format=mp3_44100_64", json.dumps({"text": text, "model_id": MODEL, "voice_settings": st}).encode(), {"xi-api-key": "x", "Content-Type": "application/json"})
        with urllib.request.urlopen(q, timeout=60) as r: data = r.read(); cost = r.headers.get("character-cost") or len(text)
        open(f, "wb").write(data); used += int(cost)
        with open(log, "a", newline="") as fh: csv.writer(fh, lineterminator="\n").writerow([f"Web/data/voice/{who}_{key}.mp3", "Guard line", text, MODEL, name, json.dumps(st), datetime.date.today().isoformat(), "", cost])
print("credits used this run:", used)
