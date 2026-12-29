# PC check for the small Unreal test

Checked on 2026-12-29 on the owner's PC, by reading only. Nothing was installed, compiled or started. `Tools/setup.ps1` was not run.

**Result:** the needed software is installed. One entry is missing that `Tools/setup.ps1` relies on, so today's version needs the engine folder given by hand. Memory and graphics are the weak points. Compiling and running are **unverified**.

## What was found

| Part | Found | Verdict |
|---|---|---|
| Unreal Engine | 5.8.2, in `C:\Program Files\Epic Games\UE_5.8`. The editor and build tool files are there. | OK, newer than 5.5 |
| Unreal in the registry | `HKLM:\SOFTWARE\EpicGames\Unreal Engine` has no 5.8 entry, only a leftover `4.0` whose folder does not exist. The Epic launcher's own list does have 5.8. | **Missing** |
| Visual Studio | Build Tools 2022, 17.14.41, C++ build tools workload | OK |
| MSVC | Folder `14.44.35207`, compiler file version `14.44.35229` | Expected OK. 5.8 bans 14.44 up to 35210; the compiler itself is newer. Only a compile proves it. |
| Windows SDK | 10.0.22621.0 | OK, the version 5.8 names as its main one |
| .NET Framework SDK | 4.8, and the 4.6.2 targeting pack | OK |
| "Game development with C++" workload | Not installed as such; this is Build Tools, without the Visual Studio editor | Not expected to block a command-line build |
| Graphics | AMD Radeon 780M, built into the processor, 4 GB set aside, driver 32.0.32031.5009 | Weak for Unreal |
| Processor | AMD Ryzen 7 8745HS, 8 cores, 16 threads | OK |
| Memory | 16 GB in one module, 11.8 GB usable by Windows | Low for Unreal |
| Windows | Windows 11 Pro, 64-bit, build 26300 | OK |
| Free space, C: (SSD) | 44 GB of 476 GB. Unreal and the project are here. | OK, above the 20 GB needed |
| Free space, E: (SSD) | 422 GB of 931 GB | Plenty |
| Free space, F: (USB) | 457 GB of 460 GB | Not suited to the project |
| Git / Git LFS | 2.56.1 / 3.8.1 | OK |
| Project copy | Up to date with `main` at `1dbf680`. All 188 LFS files are present; a sampled model is a real FBX file. | OK |

## What is missing, and the next step

| Missing or at risk | Next step |
|---|---|
| Registry entry for 5.8 | Cloud: let `Tools/setup.ps1` also read `C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat`. Until then, once the owner agrees to run it: `powershell -ExecutionPolicy Bypass -File Tools\setup.ps1 -Engine "C:\Program Files\Epic Games\UE_5.8"` |
| `NickelRain.uproject` names engine 5.5, the PC has 5.8 | Cloud: decide whether to set `EngineAssociation` to `5.8`. Opening the project by double-click may otherwise ask for a version. |
| Memory (11.8 GB usable) | Nothing to install. Close other programs for the first build. If it runs out of memory, limit the number of parallel compile jobs. More memory would help most. |
| Graphics (built in) | Cloud: plan low settings for this test, with the costly lighting (Lumen, hardware ray tracing) off or switchable. Measure pictures per second before promising 1080p. |
| Proof that it compiles and runs | Run the finished `Tools/setup.ps1`, after the owner says yes. |
