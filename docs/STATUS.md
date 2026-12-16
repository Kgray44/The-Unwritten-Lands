# Genesis delivery log

## First Breath • 2026-12-16

Source [397e774](https://github.com/Kgray44/The-Unwritten-Lands/commit/397e7740d9df6cf5ff46d65902f07d902fd052e8) · UE 5.9.0 CL 61469031 · Windows Development · /Game/ThirdPerson/Lvl_ThirdPerson

- PASS in an unattended Play In Editor session. The Enhanced Input W, MouseX and SpaceBar route produced 780 cm of travel, 2.62 degrees of yaw, 128 cm of rise and a grounded finish. First confirmed movement about five minutes after discovery started.
- PASS for package request 1. Windows PowerShell archive extraction failed before staging. The PowerShell 7 retry succeeded, with 105.94 s in BuildCookRun. Offscreen 1280×720 Development smoke loaded the course, applied W and traced the character from X 0 to 1615 cm, then exited normally. Test config lived outside the stage. Local evidence includes 001-PIE.log, 001-UAT.log and 001-Smoke.log. Play.cmd resolves the verified pointer under the private build root.
- NOT RUN for two-player, LAN, internet, manual visual review and matched rendering performance. The timing probe measures editor callbacks only.

| Slice | Agent | Input | Ownership and return | Status |
|---|---|---|---|---|
| First Breath | /root/fidelity | 397e774 | Tools/CoastMaterials.py, a82d993 | Integrated for Horizon, visual comparison deferred |
| First Breath | /root/optimization | 397e774 | GenesisMetrics.py and TestMetrics.py, d310454 | Integrated, six synthetic tests passed |

Both agents reviewed the same movement route from logs. No second renderer ran during the cook. Core owns the map, local asset installation, shared generation and package registry.

## Asset dependencies

Epic Games UE 5.9.0 CL 61469031, Third Person Blueprint template and High Characters, Input and LevelPrototyping packs, installed locally 2026-12-16. Provided by the licensed engine distribution under its applicable terms. Run Tools/Setup.ps1 with the matching local engine. Raw Epic assets stay outside Git. The template course and character require those files. The project does not redistribute the engine. Original project code and material definitions have no separate public license grant.

## First Horizon • 2026-12-16

Source 8a433f0, UE 5.9.0, L_Horizon, synthetic seed 31, radius 512 m, relief 84 m, afternoon sun at pitch −24°, yaw 132°.

- PASS for the native Editor build, map save and reload, and two-view PIE movement. Enhanced Input W, Shift, V, MouseX, Space and V produced 688 cm of travel, 116 cm of rise, 2.97° of turn and a grounded finish. The same character switched camera distances between 325 cm and 72 cm. A held synthetic key retriggered V, so the probe now uses one-frame taps.
- PASS for 66,049 height samples per grid on three seeds and a repeated first seed in the MSVC field test. Digests a010c204, 71dc999a, a98c8582 and a010c204. No cross-machine claim.
- PASS for package 2. The initial combined UAT build conflicted with Live Coding. Separate isolated editor and game builds followed by cook and stage passed. Windows Development smoke loaded L_Horizon, matched PIE terrain digest b7b9197a, drove forward 1,655 cm and exited normally. See 002-PIE.log, 002-UAT.log and 002-Smoke.log in local evidence.
- Foreground screenshots interrupted editor timings. The warm capture showed 38.46 ms for generation including 23.03 ms to install terrain and collision. The preceding diagnostic took 151.56 ms overall. No measured optimization claim.
- NOT RUN for network connections, player save restoration and equivalent-quality GPU comparisons. The host owns admission and movement, with a digest check before remote possession. Readiness timeout and cross-build compatibility need testing.

| Slice | Agent | Input | Ownership and return | Status |
|---|---|---|---|---|
| First Horizon | /root/fidelity | 8a433f0 | Tools/GroveArt.py, fc23dec | Native grove mesh and material setup integrated |
| First Horizon | /root/optimization | 8a433f0 | PIE.py and TestMetrics.py, 37ec6d4 | Shore route integrated, ten synthetic tests passed |
