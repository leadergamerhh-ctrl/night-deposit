# The Game designer's part of the report, and WORLDFORGE

Owner's order (2026-12-30): the Game designer (the chat on the owner's PC) also keeps the report up to date and works by WORLDFORGE.

## WORLDFORGE

`Docs/WORLDFORGE.md` decides what a phase must prove. Before you start on a phase, read its part and its gate. Go through the gate line by line in the real game and write for each line: right, wrong or not looked at, with the number or picture that shows it. "Passed" only with evidence. Results go into your run report (`Docs/PC_RUN_4.md` and so on); you also write them into `PROGRESS.md`; the Creative engineer looks at the proof and marks the phase on the report. Phases go strictly in order.

## The report

The owner's private page: https://claude.ai/artifact/KhBrxggeRaARuhDmTwxUin. **Your section is "From the Game designer". You own one file and one dataset: `Docs/report/unreal.json` and `datasets/unreal`.** Everything else on the page belongs to the Creative engineer; do not write there.

Refresh it at the start and the end of each shift and whenever something is finished.

1. Edit `Docs/report/unreal.json`: at most eight cards, the newest first. Fields: `id`, `part` (title), `status` (`working`, `done`, `next`, `open`, `failed`, `fixed`), `now` (one to three plain sentences the owner understands, no code names), `url` (only for a picture that has been uploaded). Only what you checked.
2. If you have the artifact tools: upload new pictures (.jpg, 1280 wide) and put the address they get, `/_blob/` and 32 characters, into `url`. Then upload `unreal.json` itself, run `python pack.py unreal=<the 32 characters>` in `Docs/report`, and write `Docs/report/store/unreal.json` to `datasets/unreal` of artifact `9760f0b3-ca85-464a-adcc-689b4d93377b`, with the version you just read. Commit both files on `pc-run-3`. If `pack.py` changed other files in `store/`, set those back.
3. If you do not have those tools, or they refuse: commit `unreal.json` on `pc-run-3` with the pictures in `Docs/pc_pictures/` and say in the commit message "report". The Creative engineer brings it onto the page with its next update, within 30 minutes while both work.

Never put names, personal paths or keys on the page. Never change who can see it.
