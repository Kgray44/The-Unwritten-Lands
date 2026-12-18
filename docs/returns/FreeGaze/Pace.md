# Free Gaze • Running posture

## WHAT YOU WILL NOTICE IN THE GAME

Windows 095 has the **Stride and balance** controls and the updated third-person follow. This next change is a separate first-person trial. It requires Core integration to reach the ordinary launcher.

At the Windward start, look between the fir trees and the water. Press **V** for first person. Walk with **W**, hold **Left Shift** until you are sprinting and release both while still looking at the horizon. Try the same approach with a **Space** jump just before the stop. The view should ease forward and lower as you gain speed, relax in the air and settle once through the landing. The player controls the direction of the gaze throughout.

The best place to compare the two versions is the steady second before the jump. Focus on the treeline while running, then watch a nearby branch when coming to a stop. Try the defaults first. For the strongest effect use **F10 → Settings → Camera → First person → Stride and balance**. Raise Running motion and Head pitch to 100% and apply. At 0% Running motion the extra lean disappears. At 0% Head pitch the automatic nod disappears. Terrain changes, player look, landing and braking retain their independent controls. No extra key or preset.

## Why change the sprint?

The 095 version added a weight transfer, but the matched high-strength recording showed little change in steady running. On the same Windward solo walk, eight frame pairs during the sprint showed a median vertical difference of −1 pixel at 1014 × 550 between the older camera and 095. The corresponding walking frames measured −0.5 pixel. Airborne and recovery samples measured zero median displacement. This compares movement of visible details in the scene, not the frame rate or subjective comfort.

Tools/FreeGaze/LookReport.py measures five strips across the top half of the recorded image. It matches vertical translation over ±24 pixels, rejects flat areas, boundary hits and ambiguous correlations, and requires three valid strips for a frame. It requires at least six of eight frames in each section. Wind, lighting, depth and animation can move individual details. We compare only matched control, travel, body and lens tracks. Reproduce with the two logs FG-FullFilm2 and FG-HumanFull, then use FG-HumanFull and FG-PaceFull for the second comparison. Pass the shared WindowsEditor screenshot directory last.

## Implementation and rollback

The isolated branch codex/free-gaze-pace starts at Core 095, 1d2b61d8556e839f1aaf5d87060765c15078163f. Gameplay changes are 63765f38 and 9f54b66e7749a8f16ec30b3e3607b8e51429708f. The latter incorporates review feedback to measure actual horizontal movement and share the forward and vertical response with stopping and landing. The camera reads speed, travel, seat amount and grounded state. Normalized demand ramps between 430 and 760 cm/s. Two successive time-based responses let body load outlast a sudden stop. Airborne demand drops to 28%. The strongest sustained response adds up to 6 cm of forward reach, 3.8 cm of lowering and 1.1° pitch before inspection, optical and safety adjustments. None of those numbers assumes the full amount is visible on every stride.

Only Source/UnwrittenLands/Camera/FreeGazeCamera.cpp and GazeMotion.h affect gameplay. Tests/FreeGaze and Tools/FreeGaze contain validation. No additional sweep, skeletal tick, input, asset, streamed region, save change, network message or material. Keep both code corrections together and preserve later Field Camera and character changes. Reverting the pair in reverse order restores the 095 posture. Existing control values remain valid.

## Verification

PASS portable motion replay and native math checks across 24–165 Hz. PASS 38 local Python checks on this branch, including the screen displacement estimator. These are separate from the 39 checks on the recording branch.

PASS Win64 Development Editor compile and link at b42ef2dfd4baa80edc4a32a8d7dafc22ccb73c49 on the private branch. FG-PaceBuild UBT SHA256 6983cf3b333d8a78e4a799da7939a5f266fe67e34a0bb64f0e86d9e02d22eafa. Module SHA256 a1bcb3521b9e9519e6391f4a36c31aec17fbdab0f9e83ac1d391c3f690881544. Shared freegaze admission. Allow 24 GiB C for the build and 12 GiB for the capture with 2 MiB D for each receipt. Preserve the player and separate the fixed-step recording from performance tests.

Run Tests/FreeGaze/Steps.py in a private solo editor session with -WaymarkTest -unattended -RenderOffscreen -FreeGaze -GazeProbe -Deterministic -benchmark -fps=60 -GazeSteps -GazeFull -GazeFilm -GazeCheckStop. Windward digest 84a44bd3. Use Tools/FreeGaze/PaceReport.py against the two 720-sample logs. From samples 340 through 535 the check compares the actual deprojected corners with a perpendicular plane at the front of the capsule. This measures available clearance on that path. A physical wall can change the deceleration and needs a separate collision check.

## Windward result

PASS FG-PaceFull, b42ef2df. All 720 samples matched FG-HumanFull from 16cc823c in body position, velocity, grounded state, heading, yaw, roll, control rotation, FOV, lateral displacement, pelvis and feet at logged precision. The 600 uninterrupted pairs are 7683–8282 and 8883–9482. Local Sprint.mp4 decoded 600 frames at 60 Hz. SHA256 e9676bd65ae5f62c13db9b3df54d1ccee784d0b114822cbdb7135a9f1bd7dea1. New log e401eb37f34cedc17ee353cb5a204f5ecc5fd9fee727588541da4ab2f8591347.

| Moment | Forward change | Height change | Pitch change |
| --- | ---: | ---: | ---: |
| Full stride, frame 400 | +5.98 cm | −3.78 cm | −1.096° |
| Last airborne frame, 471 | +1.68 cm | −1.07 cm | −0.309° |
| Braking, 490 | +1.27 cm | −1.59 cm | 0.000° |
| Standing, 535 | +0.04 cm | −0.03 cm | −0.007° |

Both touched down at 472. The strongest nod was −2.349° at 479, followed by recovery without another dip through 491. Greatest reach 20.16 cm, 19.43 cm during braking. The closest of 784 deprojected corners had 10.582 cm left to the capsule-front plane at sample 401. This covers an unobstructed route. The visible difference is quick. Use 0.5× playback starting at 3.6 s, then compare the unmodified images at sample 400.

FAIL the supplementary vertical-only screen match on the new sprint. A single strip per sprint frame met the criteria. Three are required. The earlier 095 comparison passed, and the candidate's matched walking frames showed zero displacement. No aggregate pixel shift is reported for the new sprint. The pose, image pair and geometry checks above are independent.

NOT RUN for the revised lean are physical wall impact, new hardware timing, complete seated and accessibility regressions, combined build, publication and owner comfort. Production remains with Core.
