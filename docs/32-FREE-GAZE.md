# 32 · The Free Gaze — natural local perspective and camera coordination
Status: owner-authorized target, 2026-12-17. [Campaign](30-ART-OF-DISCOVERY.md) · [Field Camera](31-FIELD-CAMERA.md) · [Embodiment](20-EMBODIMENT.md) · [Wayfinder](21-WAYFINDER.md).

> **Forest perspective.** Check the [Wildwood walk](80-FOREST-QUALIFICATION.md) in both perspectives with a moving cape, low branches and a quick turn. Preserve camera clearance, exposure continuity and view history resets without clearing a broad corridor through the trees.

## Goal and architecture
Make every second of exploration feel better. Same pawn, collision, authoritative movement and network prediction; camera is a local presentation system, not authoritative gameplay. Preserve existing stock V toggle, RMB inspection, body view, input, save, shoreline return, animations, environmental sampling and co-op behavior. Discover current actual controller/pawn/camera code, spring arm and movement changes; measure before touching. Keep stock fallback and native editable tuning; no forced engine/plugin upgrade.

One local coordinator resolves base perspective (third/first), look input, target pose, collision, transition, local post-process and equipment override token into one final camera view. Use native APlayerCameraManager/component/spring arm or equivalent appropriate to current project. Separate immediate aim/look orientation from damped follow translation, optional bounded rotation effects and skeletal motion. Aim must not be delayed for cinematic smoothing. Never tie raw mouse input to frame rate, add accidental second damping or accumulate unbounded lag. Distinguish delta mouse counts from time-scaled analog rates. Reset history on teleport/possession/world switch, not each toggle. Use monotonic/appropriate local update time, finite dt, bounded substeps or analytic integration; test varying frame times and hitches. Third person and first person can use distinct targets but one composed output and one collision path.

## Third person
Independent orbit while idle and moving; configurable free look and natural body orientation policy (face travel, align on move or relevant aim state via existing movement authority). No instant forced body rotation on mouse movement, no altered control vector unless deliberately defined and tested. Adjustable distance, shoulder left/center/right, pitch limits, FOV and pivot height. Smooth positional follow, optional bounded look-ahead, stabilized vertical follow on uneven ground, optional subtle sprint FOV and controlled character fade near obstruction. Use appropriate capsule/sphere sweep and probe size/trace channels; prevent camera in terrain, boulders/trunks/walls, near clipping and sudden snapping when leaving cover. Compress arm promptly for safety, extend with smooth bounded recovery/hysteresis; handle starts inside geometry, thin obstacles, corners, steep terrain and fast turns. Do not ignore relevant authored collision or mutate it. Local fade only; remote appearance/shadows preserved as supported.

Frame-independent exponential alpha = 1 − exp(−lambda dt); critically damped spring x'' + 2 omega x' + omega²(x−target)=0 is optional when validated, not a requirement to invent a solver. Separate translation, vertical, collision recovery and optional rotation parameters with sensible clamps and no oscillation. Derive damping from settling time, log effective lag and input-to-view response. Match at 30/60/90/120/165 Hz and variable dt; distinguish camera lag from input latency and engine frame intervals. Aim orientation directly reflects input; smooth cosmetic framing, never hide sluggish control under a nice blend.

## First person
Stabilized eye anchor derived from capsule/posture and bounded evaluated pose influence, rather than raw animated head transforms. Natural torso, legs/boots when looking down and contextual hands with correct grip. Local head/hair/cloth hiding or clipping solution scoped to this view, preserve remote full mesh and appropriate shadows. Avoid seeing inside skull or shoulders, hands intersecting camera, or body disappear abruptly across transition. Track posture/eye height, slopes and landing; optional subtle breathing/step/sprint/landing response with adjustable amplitudes and off switch, horizon comfort, near-plane/collision review, no permanent roll/head bob. Keep real locomotion and water contacts. Lean is optional future, not new authoritative mechanic. Free look/head-body behavior should be deliberate and compatible with movement prediction.

## Perspective transitions and equipment
Proposed default 0.3–0.5 s smooth reversible transition, adjustable to instant/reduced motion. Blend from actual current pose, not stale endpoints; solve obstruction along path, handle reversal and rapid toggles. Blend FOV/position/orientation with consistent projection and avoid passing visibly through head; coordinate local mesh visibility and post-process. No respawn, teleport, velocity reset, forced body rotation or network change. Works idle, walking, strafing, sprinting, jumping, falling, landing, slopes, near obstacles, wading and recovery. Define safe fallback if obstructed. Camera requests from physical equipment use coordinator ownership token: accepted/rejected, current phase, effective view/projection, release/cancel. Preserve underlying desired V perspective, inspection lens policy, UI context and exact photographic override ownership, even if user changes settings mid-override. Modal and travel recovery deterministic. No competing tick writers or global view state.

## Options and visual quality
Expose through Wayfinder actual supported settings: sensitivity/inversion/deadzone, independent FOV/distance/shoulder, orbit and free look, damping/follow strength, sprint response, head/body motion, shake, transition duration, collision recovery and reduced motion. Validate finite/range, apply/cancel/reset/persist per local profile and safe defaults. Existing daylight/photo exposure preferences unchanged. Maintain controller input and accessibility. Cinematic effects off or subtle by default; inspect natural motion in all Five Faces. No automatic graphic changes or arbitrary input delays.

## Performance and Living Lens
One final view per local player and per-view intent to O11. Predict orbit/switch/equipment raise/zoom frusta within conservative bounds; preserve indirect contributors and canonical world. Do not create a duplicate culling system, second renderer, expensive per-tick traces or per-frame RPC; budget collision probes, animation/IK and view update, profile actual overhead. If O11 unavailable, stock realization remains correct. Teleport and discontinuity reset prediction and request safe coverage, not camera-driven authority. Measure matched walk/sprint/orbit, UI hidden, no screenshot; separately measure transition and equipment capture. Record resolution, output/preset, frame timing (mean, 1% low, p95/p99, worst and threshold counts), game/render/RHI/GPU, camera math/collision cost, input-to-view where measurable, and memory. No FPS gain claim based on synthetic tests or comparison between unrelated builds. Investigate current hitches with Optimization, not speculative quality cuts.

## FG milestones

| ID | Deliverable | Evidence / gate |
|---|---|---|
| FG01 | Baseline and camera contract | Actual current source, input/pose/timing, normal walk and both views |
| FG02 | Independent local third-person orbit | Idle/moving body alignment, immediate aim, stock fallback |
| FG03 | Frame-independent follow and tuning | 30–165 Hz + variable-dt replay, native smooth walk |
| FG04 | Collision and recovery | Walls, rocks, trees, slopes, corners, no clipping/oscillation |
| FG05 | Stabilized first-person eye | Look/locomotion, horizon comfort and no unwanted lag |
| FG06 | Full-body visibility/clipping | Torso/boots/hands, head/hair, remote mesh/shadows |
| FG07 | Seamless reversible perspective transitions | Rapid V, moving/airborne/wading/recovery and near wall |
| FG08 | Equipment override and restore | FC integration, interrupted raise/capture, modal/travel |
| FG09 | Wayfinder camera options/accessibility | Persistence, reset, controller, reduced motion |
| FG10 | Matched performance, pair and package handoff | Five Faces, ordinary regression, local pair independence, Core smoke |

Deliver earliest playable FG02/03 and stock toggle, then collision, first person and blends. FG08 interface first so FC does not wait. Test local pair opposite views, independent switches and settings; distinguish shared-process renderer from separate process. Verify against the newest Core and Embodiment changes; no unapproved shared controller, movement authority, default map or assets edits. Return evidence per guide 30, with known limitations, rollback, and next action. Core alone merges and publishes.

## 2026-12-18 · Tangible playable progress

Prioritize directly noticeable natural camera motion from evaluated posture/foot support and acceleration, first-person walking/running/strafe/breathing/landing on slopes or water, and third-person sprint follow, braking, shoulder and independent orbit. Coordinate actual independent adjustable motion controls with Wayfinder; zero should genuinely reduce the relevant response, keep immediate aim and comfortable defaults. Qualify the isolated foreground foliage softening against overlapping needles/leaves/grass, solid geometry, rapid turns, wind/light, photo and perspective restoration; integrate only if visually/correctly/performance verified. Supply matched moving ordinary-game clips with inputs/settings, collision regression, measured cost and separate accessibility status; numeric amplitude alone is not visual proof. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Extend existing camera coordinator with bounded local observation contexts for binoculars/telescope/survey, lantern/inspection, construction preview, appearance preview coordination, sitting/resting, wildlife, canoe board/seat/paddle and eventual sail, horse riding feasibility. Natural moving hull and horizon comfort options, independent view; no rigid raw hull rotation or delayed aim, no new competing coordinator. Coordinate Embodiment poses, WF settings, FC/EJ optics and DW actual authority, Living Lens view prediction. Test focus/token restore, collision in interiors/foliage and recovery. See [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Maintain existing view coordinator during engineering placement/inspection, camera change/cancel/restore, both perspectives, obstruction/clearance and local preview; view must not affect compatibility or authoritative topology.

## Aiming and looking while suspended

Supply [Tether](64-TETHER-GAMEPLAY.md) the final local ray after view obstruction and the current equipment token. Keep the actual muzzle sweep authoritative. A perspective change must preserve attachment, hold and camera comfort. Allow looking down or away without detaching or retargeting. Test a blocked shoulder view, reduced motion, landing, cancellation and return to photography.

## Look across the valley

During [Kestrel](95-KESTREL.md), let a pilot look up through the spars, down past the boots or across at a companion without steering. Keep the horizon comfortable and touchdown visible under the wing. Test a perspective change during opening, a rapid bank near trees, reduced motion and a camera return after an aborted landing. Preserve manual framing and avoid forced FOV jumps.
