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
