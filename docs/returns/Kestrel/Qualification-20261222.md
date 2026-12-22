# Kestrel portable qualification — 22 December 2026
Tested implementation source: `07535dbf909d8ccb24cc062cfe362e7885ecc63c`. Base ce02ae5592b303178172d13d325e3f020dd7ea56. GCC 14.2 C++20 -O2 -Wall -Wextra -Werror UBSan. All seven portable suites passed; existing Tether TestGroundPull also passed (optimized strict flags; existing fixture only). No Codex, Unreal editor, package, live pawn, native save, or multiplayer claim.
Run: UBSAN=1 Tests/Kestrel/Run.sh /tmp/kestrel-qualified

## What has actually been verified
- K01/K02: production force function with signed incidence, induced drag once, bounded high incidence/reverse/spanwise behavior; explicit timed opening and replay-safe intent; numerical fixture standing jump 1.019 s vs 1.022 s with wing, 100 m drop 60.637 s and 739.8 m forward; mirrored bank destinations y=±56.5 m. 120 Hz vs 240 Hz and 30/60/120/165 Hz presentation comparisons passed declared test tolerances. Residual 1.6499 J max in still-air fixture. Not game travel evidence; ideal flat ground, no trunks, runout, native jump, actual elevation route or landing clearance.
- K03: bounded deterministic ridge/thermal contribution, exposure and real sample timing, separately tested moving-air endurance; no built-in weather owner, no live Zephyr sampling.
- K04: read-only accepted span, hinge, load, flutter and wind feedback; no native mesh/audio/animation proof.
- K05: six individually identified assembly roles, actual parts and cloth compatibility, mass/CG/inertia, derived roll response, strength and moment estimates, computed polar. Sparrow/Albatross/Peregrine best L/D 7.22 / 9.37 / 8.62; min sink 1.68 / 1.08 / 1.44 m/s. Simplified fictional structural load estimate, no aircraft certification, not a dynamic aeroelastic or torsion solver.
- K06: existing Transmission::Work and LineV1 readbacks, ratio change shows speed-qualified steady envelope and energy bound; confirmed release retains supplied velocity without impulse. Existing Tether test passed. Full powered launch through swept movement/ground and actual line admission NOT RUN.
- K07: bounded movement-frame proposal (cm/s²), no gravity credit, stale-frame rejection, safe folded recovery descriptor and conservative readiness radius. Actual replication, editor collision, persistence, foliage coverage, native game timings NOT RUN.
- Lab: backend invokes compiled C++ scenario, 768 samples observed for Albatross initial test; controls adjust real model inputs, replay and pin trace, local presets, CSV/JSON. Browser visual review and Windows execution unverified.

## Run the local lab
Linux/macOS with C++20 compiler and Python 3:
```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror Tools/Kestrel/FlightLab.cpp -o /tmp/KestrelFlightLab
python3 Tools/Kestrel/serve.py /tmp/KestrelFlightLab
```
Open http://127.0.0.1:8765 locally. Windows: from VS Developer PowerShell, compile with cl /std:c++20 /EHsc /O2 /W4 Tools/Kestrel/FlightLab.cpp to a designated D: scratch folder, then pass the absolute executable path to Python serve.py. No network service/account, no game package. Configuration override 0 uses derived archetype. Experimental controls and traces are game-fixture calculations, not flight advice.

Core next: wire movement proposal in current CharacterMovement physics/prediction owner (one application and one gravity per step); consult Horizon WindAt/GustAt and exact world stamp; use real swept wing envelope and existing gear/camera/consent; save equipment under existing Journey owner; select real meadow and ridge, record F01–F08, then qualified tow/thermal and native performance. Never substitute numerical tests for gameplay.

## Raw portable output
```text
PASS Kestrel aerodynamic force, relative flow, stall, folding, finite boundaries
PASS Kestrel assembly and polars: best L/D 7.22 / 9.37 / 8.62, min sink 1.68 / 1.08 / 1.44 m/s
PASS Kestrel authority, opening, duplicate suppression, obstruction and control rate
PASS Kestrel living air: wind direction, finite thermal, shelter, physical lookahead
PASS Kestrel movement boundary, stale-frame rejection, presentation, safe folded recovery
PASS Kestrel scenario: flat 1.019→1.022 s, ridge 60.637 s / 739.8 m, banks 56.5 / -56.5 m, max energy residual 1.6499 J
PASS Kestrel tow: shared transmission, insufficient speed, corrected gearing and exact release readback

```
