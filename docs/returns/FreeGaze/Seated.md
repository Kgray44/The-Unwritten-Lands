# Seated observation and shared views

## WHAT YOU WILL NOTICE IN THE GAME

The changes below are for a private review of #76. The published 096 camera supports sitting and the third-person orbit. This return adds a lower sitting frame, a seated first-person look to either side and optional framing of two people during an accepted greeting. It does not add a seat, a boat, a tool, a new menu or a new input.

1. Use the normal Windward arrival, facing the sea on dry ground. The test assumes the default 90° lens. On a fresh profile press E, or open Field actions from F10. Select Sit down. The third-person pivot follows the seated torso. The capsule stays upright.
2. Press V. Hold Left Alt and turn the mouse toward the trees. Looking can reach 82° each way while seated without turning the walker. Release Alt to return. Stand up through Field actions. Standing first-person input keeps its normal behavior.
3. In third person, face a second player about one metre away. Use Together → Shake hands and let them accept. Hold Left Alt and turn roughly 75° to one side. A softly adjusted midpoint and closer camera should make both participants easier to see. Release to return to the original frame. Looking directly over the shoulder can still hide the other player. This is a voluntary view. An invitation alone never moves it. Reduced motion and instant horizontal response skip the automatic adjustment. Normal obstacle sweeps retain veto power.

## Scope and integration

- Base c01c0ded8f45d6b28a33f38c3672f4ea5f319974. Native camera 160b6f9afbb865f9f44d08b9fdc8b6b4258977a3. Report checks 04f3ffa8820c23e832348712ceba82f1fd7b3d85. The isolated test keeps the 096 camera base so the sprint change can ship separately. A clean source merge against the 097 camera in fe1420c7bce6fea2de9b266e9548edc735d6f1fb preserved the newer sprint posture and braking code. Genesis Core owns integration and publication.
- Only Source/UnwrittenLands/Camera, Tests/FreeGaze, Tools/FreeGaze and docs/returns/FreeGaze. No profile, world identity, character, controller or binary asset edits. No packages issued here.
- For a moving seat the occupied pawn's registered local component can call `SubmitSeat(Provider, SupportUp, Weight, EyeDropCm, Pull)` before camera update each frame. Stop submitting on exit. The view consumes this frame or the previous one, with the last seated anchor retained during a modal screen. A fresh provider excludes other components. No writes to possession, look input, replicated transforms or the character's collision shape.
- Supply a measured world up vector of unit length with Z at least 0.35, a 0–1 occupancy, a 0–76 cm eye drop before weighting and signed stroke effort within ±1. Blend the larger of the posture and seat drops to avoid lowering twice. The support suppresses gait and running response to hull speed. Side sway scales paddle motion and Head pitch scales induced tilt. The native horizon property defaults to level. At its opposite limit the camera can take up to 2° pitch and 3° roll, filtered in world space and relative to the current gaze. Stabilization fades over at least 250 ms for a full-range change. No Wayfinder horizon option is advertised.
- A seat does not own the lens. Equipment uses the existing Request, Observe, Update and Release methods. Magnification waits for the seated orbit to align. Raising the optical view damps out induced lean. Living Lens gets the resulting view and a bounded forecast. Seat entry and exit signal discontinuities. This path does not request world generation or add collision traces.

## Checks on 18 December 2026

- PASS MSVC C++20 `Tests/FreeGaze/SeatMotion.cpp` at 24, 30, 60, 90, 120 and 165 Hz. Tests include invalid samples, filtered occupancy, stabilization, paddle release, a zero-duration V setting with a natural gaze return and a lens held until alignment. An initial native attempt failed C4456. Fix 6bba92c8 removed the shadowed local. 160b6f9a corrected an instant-switch return and bounded predicted pitch.
- PASS 39 Python checks including negative controls for incomplete logs and incorrect profiles. These checks exercise the evidence readers.
- PASS FG-SeatedBuildB Win64 Development Editor UE 5.9.0. UBT log SHA256 4fc4d9f40c1f49961978c98fa4f6d73d2f9cd983b12e8e72a454faf003323c16. Editor module 900fe0b0e9dbae5e6fb03d55724b12ff5582825488620fb61282be97b6b423f3.
- PASS FG-SeatedRest solo Windward 84a44bd3 with the fitted character. Check using `python -B Tools/FreeGaze/RestReport.py Local/FG-SeatedRest.log`. SHA256 c99342f71bbe91cc4e15bf3e2df279211180ac596236ccf7dba1d019b7e86fec. Real ground sit and stand, no pawn placement. The third-person height relative to the character went from +46.492 to −0.628 cm. In first person the difference between settled sit and recovered stand was 75.514 cm including breathing. The voluntary look reached 68.600° and returned to zero. Heading readings stayed within 0.05° throughout. The recording shows the mountain on the right during the turn. Rapid V motion shows some blur. Local Rest.mp4 has 165 sampled frames at 30 fps, 5.5 s. SHA256 ff43a5788a0f9b9e590d6dcbb238ca1c7322c14b9d47b3e7037fdff2090aec74.
- PASS a separate synthetic support sequence in the same session, frames 330–650. The optical handshake used native test requests. A 48 cm drop with a tilted support produced zero roll at default, −3° at maximum transmission, and zero roll for the 18° and 7° lens readings. A request at 82° stayed at 90° FOV with 65.5° of turn remaining. Release restored 90°. Checked competing ownership, improper release and stale token rejection. ReadFrusta forecasts at +100 ms missed the held yaw by 0.000° and the dismount height by 0.0092 cm. No watercraft and no physical optical items were used in this section.

### Reproduction

Obtain admission through the shared Unreal lease for each operation, with separate reserve checks. FG-SeatedBuildB used 24 GiB C and 2 MiB D. FG-SeatedRest used 12 GiB C and 2 MiB D. Use an isolated editor, the default Windward map and fresh local preferences. Invoke Tests/FreeGaze/Rest.py with `-WaymarkTest -FreeGaze -GazeProbe -GazeRest -GazeFilm -WayfinderSkipFront -unattended -RenderOffscreen -NoSound -NoAutoRecompile -Deterministic -benchmark -fps=60`. The script uses normal posture and perspective functions plus key input. It does not operate the menu. Do not select a course or an alternate body installation.

## Remaining work and rollback

NOT RUN on this revision yet are the two-world Greeting.py view, a fresh Grove.py recording, moving canoe, occupied raised chair, multiple rendered machines, a package and matched performance tests. The capture clock cannot show hardware latency. Player comfort needs human evaluation.

Core can withdraw the optional seat provider and then revert the scoped return. Keep subsequent sprint, camera and identity changes. No profile migration, save edit, world edit or asset rollback is needed.
