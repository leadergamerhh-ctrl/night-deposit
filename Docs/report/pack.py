"""Makes the report's store documents. Usage: pack.py name=assetid ...   (only the data files that were uploaded again)"""
import datetime, json, sys, os
T = dict(summary=("Where the build stands", "The current phase in one line."), phases=("WORLDFORGE phases", "The ten phases, what each must prove, and its state."), gameplay=("The gameplay plan", "The owner's wishes and the suggestions for phase 4."), unreal=("In Unreal on the owner's PC", "Written by the chat that builds and runs the game there."), work=("Work going on now", "Each part of the current work and its state."),
         numbers=("Checked numbers", "Counted from test runs and project files."), problems=("Known problems", "Faults found so far and what happens to them."), pictures=("Latest pictures", "Pictures from the running game and from the art tools."), log=("What changed", "Main steps, newest first."))
os.makedirs("store", exist_ok=True); now = datetime.datetime.now(datetime.UTC).strftime("%Y-%m-%dT%H:%M:%SZ")
for a in sys.argv[1:]:
    n, i = a.split("="); json.dump(dict(title=T[n][0], description=T[n][1], fixed=True, schedule="Uploaded again by Claude at each milestone", updated=dict(at=now, by="Claude"), source=dict(kind="file", url="/_blob/" + i, name=n + ".json", format="json")), open(f"store/{n}.json", "w"))
json.dump(dict(text=open("page.html").read()), open("store/index.json", "w")); json.dump(dict(title="Night Deposit build report", lang="en"), open("store/meta.json", "w"))
