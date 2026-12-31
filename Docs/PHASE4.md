# Phase 4: the plan

The lead's order of work for gameplay. What each part is stands in `Docs/JOB_SPEC.md` sections 9, 11 and 13 to 16, with the owner's words; this file only says in which steps it is built. It starts when phase 3 has passed its testers. Unreal only (`CLAUDE.md`, rule 16). Built by both chats, split as in `CLAUDE.md` rule 17; the contract of each step names whose part is whose.

**The aim:** "payday meets gta and cop and Robber", with spying as in Hitman, work by hand like a simulator, a jail in the spirit of Prison Break, and progress all the way. Robbers only.

Phase 4 is too large for one swarm, so it has seven steps. Each step is played by bots and three testers before the next begins, and each leaves a game that works from start to end. Loud play and the free city stay the heart: when a new part slows them, the new part changes.

| Step | What the player gets | Proof before the next step |
|---|---|---|
| **1. The heist and the hunt** | The pawnshop job as a full Payday style heist: every change of section 11 checked in the code and what is missing built. The hunt after it as a game of its own: police search, block roads, follow, lose sight, look again. No more chases of 20 minutes, no standing boxed in, no spot where nobody arrests. The player for cinematic sequences, with those of the heist. The clock of the city: day and night, the pawnshop robbed only at night, sleeping in the hideout | The targets of the balance bots (easy 70 to 90 %, normal 55 to 75 %, hard 35 to 60 %, 60 jobs each); the longest chase and the longest stand have a limit the tests hold; skipping the drill earns clearly less |
| **2. Money and the climb** | Cash with its seven rules, a gun seller to buy guns from, the first four of ten new guns, parts for every gun, bought in the city and fitted by hand at the workbench, the same for car, drill and vest; tricks; the hideout does what its 17 places promise; ten ranks, goals, bond with the crew; everything saved | Careers of 25 jobs with bots of three skills that own nothing, half and everything; no job without progress; no build best everywhere; old saves still open |
| **3. The city between the jobs** | Three more new guns. Every store with its opening hours, by day a place to look around and buy, at night a place to rob. Small robberies (café till, hotel desk, shops), streets that stay hot, patrols that remember, buyers with tastes, bribes, things that happen by chance, hiding places. One lively street lit by neon and shop fronts at night, with big shop windows and people in long coats and hats by day (looks are finished in phase 5). Spying: watch, photograph, tap, disguises; what was seen lands on the planning table and changes the next job | A spied job is clearly easier or pays clearly more; a player who only does heists is never held up; nothing pays when it is only repeated |
| **4. Jail, small** | An arrest goes on in the cell of the police station: serve the time, bail, one escape by hand, or the crew comes. Change over to Dot, Sal or Augie outside while he sits. Cinematic sequences for the arrest, the first night and getting out | No save without a way out; one way always free; getting arrested on purpose never pays; an escape can be won with nothing bought |
| **5. The bank** | The last three new guns. Rooms on more than one floor in the rules (height first, tested alone), then the bank with its vault, guards, several ways in, quiet and loud | The old jobs run exactly as before with the new height; the bank reaches the same targets as the pawnshop |
| **6. The big prison** | A real place in the harbour of the same city: fixed day, prisoners who bring and want something, hidden tools, a way prepared piece by piece, the night it all has to work, robbing outside meanwhile. Its own cinematic sequences: ride, gate, breakout | At least three ways out, each won by a bot; what goes wrong changes the plan and never ends it |
| **7. The hotel and Meridian Bank** | The hotel as the second big building: guests, staff, safes in the rooms, several ways in. Then Meridian Bank as the last and biggest target, opened by rank and by what was found out. Both stand in the report and had no step until 2026-12-31. The hotel gets finished before Meridian begins | Both reach the same targets as the pawnshop; Meridian can be won quiet and loud; all earlier jobs still run as before |

**Who works in a step:** one who writes the contract first (data, files, who owns what), builders side by side on their own files (rules, police, money, city, screens and words, Unreal), one who joins, three testers who built nothing, repairs until it passes. Every step brings its own Unreal version and its own run on the owner's PC.

**Progress from the first step on** (the owner: "there has to be progression as well"): no step may add something that does not move name, things, crew or city forward.

**Cinematic sequences** (the owner, 2026-12-30: "with the jail, and just cinematic sequences that are needed"): short, played by the game itself, always to be skipped, never in a fight. The list stands in section 16.

**Day and night** (the owner, 2026-12-30): stores are open to customers by day and robbed at night only. Rules, lengths and tests stand in section 16. The clock comes in step 1, because opening hours, routines, hot streets and the jail all run on it.

**Taken over from phase 3**
- Chases that last too long (up to 1,845 s seen), police beside him without an arrest, a car boxed in for 105 s before the shop, the spot (-70, 68).
- A decent driver gets home on normal in about 50 to 56 % of the loud chases, hard 36 to 44 %.
- From the last testers (2026-12-31): a loud job by keys on normal is hard for the test player and a quiet one on hard is lost; running in circles keeps officers off; three officers arrest within a second; the view from behind forgets driven vans and jumped 5 m in 2 loud jobs; the box of a pushed parked car does not turn with it; at the shop door 4 s and 25 s without much to do need a feel test.
- Light of the day, measured on the PC at 1920 x 1080, medium: night 33.2 ms, noon 28.1, late dusk 35.1, the dearest. So the sun throws no shadows while more than half of the lamps are on (`Docs/PC_RUN_4.md`, section 9).
- A car he leaves in the middle of a crossing blocks it for minutes. Keep it as a trick against the police and let a tow truck come for such a car.
- Policemen at arm's length fill the picture in the alley. Swinging leaves do not push anybody.

**References of the owner** (2026-12-30), sorted by the first six steps: `Docs/REFERENCES.md`. Read it before writing the contract of a step.

**For the owner to decide, with what is done until then**
- The ten general ideas (the city remembers you, photographs become the plan, inside man, talk your way out, rival crew, chance events, police radio, hiding places, own style, a grand finale at Meridian Bank): those that already stand in section 16 are built, the others wait for a yes.
- Which big building comes first: the bank, as proposed.
