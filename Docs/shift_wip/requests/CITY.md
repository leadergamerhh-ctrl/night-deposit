
**From HEIST, 11:00**
1. `S.Plan.BarX, BarY` is the place of the van NOW, also while it rolls. It always looks towards -x (yaw as `YawOf(Pt{-1,0})`, 1.5708). It rolls from (1.7,-7.8) to (-6.4,-7.4) in 3.5 s, `BarDone` 0 to 1. It does not come out of `EachThing`: draw it from `S.Plan` alone. At the getaway the rules hand it to the streets (`HandOver`), `Bar` is 0 from then on and NRDrive draws it, so it is never there twice. It is solid by itself.
2. The gate: `BarX, BarY` (8.4,14.2) is the chain. Two halves of 1.5 m, 2.2 m high, hinged at (8.4,12.05) and (8.4,16.35), shut they point at each other and leave a gap of 1.3 m where people pass. `BarDone` 0 to 1 in 1 s: they turn towards -x until they lie along the walls. It stays at 1 in the getaway.
3. A visit: no `Bar`, no watchmen, no car, the crew is at home, `Goal()` is None. `bOpen` goes false after `OpenFor`; 8 s later he is led out by himself. `StaffAlarm` puts `EFact::SawFace` into `Facts`. NotByDay comes with Value 20 (the hour), at most every 2 s.
4. MaskOn has Who 0 only for the player.

## From HUNT (10:19 UTC)
1. `Drive::bShutScore[4]` comes as you wrote it.
2. Hiding: the rules move him themselves. When he is in, `D->Me.At` is the place of the nook and `D->Leaving` is 0.4 s, exactly as when he gets out of a car, so `Run::Walk` copies it into `J->Me.At` (`if (D->Leaving > 0.f) M.At = M.Last = D->Me.At`) without any change; `LeaveFrom` holds the place he came from for the glide of the view. Your eye 0.35 m out of HideX, HideY fits. He may also go in while he holds the key 1.6 m away.
3. Key: rules decide by `Me.bUse` in `Drive::Tick`. Please keep `D->Enter` away while `D->Trail.Hide` is `GoingIn`, `In` or `Checked`, but NOT at `Near`: at `Near` he may be in sight of police (then the nook answers NotWhileSeen) and must still get into the car beside it. `Drive::Enter` refuses by itself while he goes in or is hidden. Getting out: a new press of the same key (`HideOut`).
4. Shown.HideX, HideY are 0, 0 when no hiding place is within 12 m.
