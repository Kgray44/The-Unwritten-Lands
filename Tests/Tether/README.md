# Tether · First refit

Isolated C++20 proposal for Ingenuity and Core, 19 December 2026. Based directly on codex/ingenuity at b8f84e9435b461ab4b5e38b1bcca94eedbf47347. Uses its actual Spur.h, Transmission.h and Strand.h unchanged. Only this test directory is new. Review this diff separately from game integration. Avoid merging the entire branch into main.

From this directory in a Visual Studio x64 developer shell, compile and run the test.

```powershell
cl.exe /nologo /std:c++20 /EHsc /W4 /WX /fp:precise /utf-8 /O2 Bench.cpp /Fe:Verify.exe
.\Verify.exe
```

Repeat with /Od /RTC1 in place of /O2 for runtime checks. MSVC 14.44.35207 passed 40 checks in each configuration. Values below are idealized bench predictions for a fixed 40 N resistance and a proposed 1 m draw with a 50 J input budget.

| Installed pair and effective radius | Stall pull | Unloaded | Loaded | Input / useful |
| --- | ---: | ---: | ---: | ---: |
| 30 driving 60, 30 mm | 30 N | 1.80 m/s | stalled | 0 / 0 J |
| 18 driving 72, 30 mm | 60 N | 0.90 m/s | 0.30 m/s | 44.444 / 40 J |
| 18 driving 72, 20 mm | 90 N | 0.60 m/s | 0.333 m/s | 44.444 / 40 J |

Both pairs fit the same 9 cm shaft spacing at 2 mm module. The 0.5 N·m linear drive has a free speed of 120 rad/s and 90% transmission efficiency. With less torque demanded relative to stall, the smaller drum pulls this particular load slightly faster despite its lower free speed. A 35 N cord rejects the same 40 N request. A thicker replacement also changes winding radius, winding capacity and reach. Reinstalling the original parts restores the stall on the same device. Test numbers are game fixtures, unsuitable for specifying real equipment or lifting people.

The assembly references catalog definitions, preserving device identity across revision-checked edits at rest. The owner must supply trusted part instances, availability, permission, detached state and zero stored motion before committing any actual swap. A valid preview does not transfer inventory or spend energy. The single-layer drum reserves one dead turn. Work is quoted at constant resistance. Stall means zero shaft travel and mechanical work, without modeling electrical heating. Inertia is reflected to the input but no acceleration is integrated. Strand receives centimetre inputs for a separate shape smoke test.

Next, Ingenuity should reconcile the proposal with the shared part catalog and winch, and Core should admit its narrow dependency. Feed the derived limits to the common line and movement owner. Preserve one canonical implementation. Native workshop UI, free 3D motion, save/load, replicated edits, and ordinary gameplay remain untested.
