# 31 · The Field Camera — physical photography and reusable equipment

> **Wayfinder** · Use [Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) for presentation and interaction. [Guide 53](53-WAYFINDER-II.md) governs the camera's original viewfinder, instrument/glyph presentation, direct native camera controls, clean capture and visual review/gallery. Keep actual optics, physical equipment, private media/metadata and tested restoration; no universal menu for quick camera actions and no alternate camera system.
Status: owner-authorized target, 2026-12-17. [Campaign](30-ART-OF-DISCOVERY.md) · [Free Gaze](32-FREE-GAZE.md) · [Wayfinder](21-WAYFINDER.md) · [Embodiment](20-EMBODIMENT.md).

> **Forest captures.** Follow the [camera addendum](81-FOREST-ADDENDA.md#free-gaze-and-field-camera) when changing capture. Recheck actual shutter intent, redraws, continuous play and restoration against pale bark and moving branches. Separate optical intent from an unintended one-frame override.

## Player loop
One always-available camera. From normal exploration, a configurable key equips it with a natural reach, grip and chest-level hold. Raise to eye with two-handed pose, smoothly enter the viewfinder, compose, focus and expose, shutter with subtle audiovisual feedback, optionally review, lower or stow and continue. World and companions remain live. Prefer a real original editable camera mesh with lens, grip, dials, viewfinder and strap as warranted; grounded timeless field instrument, not copied branded design. First usable slice can use a simple authored prop and compatible pose, visibly improve animation later. Remote sees physical equipment and believable gesture; first-person sees suitable hands without obstruction. No menu dance for ordinary capture, no mandatory review, no inventory/grind.

## State and interaction
Stowed → Equipping → Held → Raising → Viewing → Focusing/Capturing → Viewing or Reviewing → Lowering → Held → Stowing → Stowed. Review optional, not a mandatory state after every shutter. Explicit cancellation at all appropriate points; movement policy configurable, preserve ordinary control unless pose needs bounded restrictions. Use state/event ownership, generation IDs for async callbacks, input edge handling and idempotent cleanup; repeated raise/lower and stow mid-transition are safe. Failed capture returns to usable viewing state. On menu, possession loss, travel, disconnect, deep-water recovery, missing asset or teardown unwind camera token, mesh/pose, input/HUD, capture work, focus/exposure and resource lease. Do not restore obsolete state after a newer action. Validate host shared equipment intent, not local optical settings. No extra network bandwidth for photos/settings by default.

Equipment abstraction: stable ID, mesh/material/LOD, attachment and hand sockets, grip/IK, equip/stow and action pose, local/remote presentation, movement policy, input context, camera override, supported capabilities, durable state only if needed. Explorer's Journey now begins binoculars, lantern, compass, anemometer and surveying instruments; other owners may reuse this same architecture for construction/engineering equipment. FC retains photography-specific equipment functionality, not competing implementations. Coordinate E07 and no competing inventory.

## Input and viewfinder
Suggested remappable bindings (not fixed): C equip/stow; RMB raise/lower; LMB shutter; wheel focal length; Shift+wheel compensation; Ctrl+wheel aperture; F autofocus; configurable manual focus/dials, Tab display cycle, cancel lowers, optional review binding. Inspect live input first: preserve RMB inspection lens outside equipment, O quick photo, V perspective, F10 menu, H/help, P clean view and existing controls. In PIE Esc may end play; support safe alternate action. Use Wayfinder action glyphs, conflict resolution, hold/toggle, keyboard/controller navigation and modal stack. Context prevents bleed-through. Photo mode can be entered from either view. V during equipment mode has explicit deterministic underlying-view policy, not two active controllers.

Viewfinder native UI with optical-style subtle dark framing, electronic full-frame and clean options; optional grid (thirds/center/golden ratio), focus reticle, horizon level, exposure meter, shutter/aperture/ISO/focal length, histogram, clipping warning and focus peaking. Show only actual available values and controls; never fake sensor measurements. Hide all viewfinder, developer HUD, captions and overlays in saved output; preserve previous local UI setting. Contrast against bright water/night, scale, accessibility, reduce motion, configurable/disable shutter sound/flash. Prefer one possessed view and final camera pipeline; secondary SceneCapture only for a proven need and bounded cost.

## Optics
Initial supported controls: simulated focal length/FOV, focus distance, autofocus (center ray with valid hit/distance, optional target), aperture/DOF, exposure compensation, basic white balance, grids/aspect, reset. Explicit sensor/filmback and horizontal/vertical FOV convention; for example horizontal FOV = 2 atan(sensorWidth/(2f)); 24–200 mm full-frame equivalent is a proposed range, not arbitrary zoom percent. Adjust interpolation smoothly, no stale focus or world mutation. Use UE-native post-process/CineCamera as suitable, inspect current engine facilities; consistent effective projection for viewfinder and image. Avoid duplicating camera coordinator. Local photographic exposure distinct from daylight preference and eye adaptation; save/restore exact override ownership, no shared renderer cvar changes affecting peers.

Progressive camera parameters: aperture f/1.8–f/16, shutter 1/8000 s–30 s, ISO 50–12800, compensation ±5 EV, near to infinity focus, automatic/manual Kelvin, matrix/center/spot meter, 3:2/4:3/16:9/1:1, optional distortion/vignetting. EV100 = log2(N²/t); sensitivity-adjusted setting EV = EV100 − log2(ISO/100). Sign convention: positive compensation makes intended exposure brighter; verify engine conversion/calibration rather than assuming EV setting is image brightness. Avoid double applying ISO/shutter/aperture/exposure; validate limits, finite values, stop increments, reset, focus and crop. Implement Auto, P, A, S, M progressively only where actual supported relationships work; unsupported controls disabled/labeled, no dummy sliders. Long exposure requires bounded temporal accumulation or validated approximation of actual motion over live time, not a changed label or global time dilation. Fast shutter should reflect actual capture integration where supported. Later tripod equipment and temporal capture: ensure stable viewpoint, world keeps running, cancellation and budget; no mandatory implementation in first release.

## Meridian · photographic survey

[Atlas entries](Meridian/Atlas.md) link the original validated print to a known station, observation time and supported pose and lens data. Compare landmarks or reoccupy a viewpoint without claiming distance from one unscaled frame. An image of a peak does not mark it visited. Keep the caption if the print disappears. A shared mark, map or [export](Meridian/Integration.md#sharing-and-printing) needs separate permission to include the image.

## Capture and persistence
Use existing Wayfinder/O capture and album foundations after inspection; extend through one agreed local photo record schema. Compose → validate local output path/space → request relevant readiness when applicable → capture clean output from final view → async bounded readback/encode/write as supported → atomic image and metadata commit or recoverable failure → optional preview. One in-flight request by default, bounded queue/resolution/VRAM and cancellation; don't block gameplay thread on arbitrary I/O or synchronous render waits. Capture normal resolution first, then quality/resolution presets and higher quality gated by measured resource limits. Never silently lower user graphics, save an incomplete frame as success, overwrite originals, or publish private images. Handle crash/partial/orphan cleanup conservatively. Export chosen photo explicitly without moving original. Keep notes, titles, albums, thumbnails and optional revisit waymark in existing journal; support old records and missing files. Revisit only valid world/position through Core safe travel, never forced teleport or reveal hidden seed.

Optional versioned metadata: stable photo ID, compatible world identity (no hidden seed exposure), world time and capture UTC, safe location, camera pose, weather, lens/FOV/sensor, focus/aperture/shutter/ISO/compensation/WB, image size/aspect, profile, title/notes/album; mark unavailable/unsupported fields. Local and private by default, no automatic upload or remote journal replication. Later frame player photos in homes, not part of this campaign.

## Living Lens interaction
Send effective frustum, projected detail and intended capture resolution; wide angle broad coverage, telephoto narrow but potentially high projected detail, predictive raise/zoom, bounded prewarm, priority for indirect shadow/reflection/GI and other contributors. Request photographic readiness from Optimization/Core if available; coarse safe fallback on unavailable/timeout with clear feedback, allow ordinary quick capture; never freeze multiplayer, force unlimited streaming or keep resources pinned after cancel/lower. Capture resolution may change screen-space LOD needs. Focus blur alone not a safe reason to drop authority or indirect contributors. Separate player views and readiness; no camera-driven simulation truth. Stock path remains usable before O11 live integration.

## FC milestones (independently testable)

| ID | Deliverable | Evidence / gate |
|---|---|---|
| FC01 | Equipment component, data and state/adapter contract | Transition/reentrancy/cancel tests; stock controls |
| FC02 | Original prop, attachment, hand grip, equip/raise/lower/stow | Real PIE from both views; matched pose and missing-asset fallback |
| FC03 | Coordinator token and physical viewfinder | No menu required; repeat/reversal/restore and input conflicts |
| FC04 | Real focal length, AF/MF, aperture/DOF, exposure and WB | Optical math and actual images, compare stops, reset |
| FC05 | Clean standard image capture, feedback, optional review | No HUD, bounded queue, disk/cancel failures |
| FC06 | Extend existing album/journal/export/metadata | Old record compatibility, restart, private persistence |
| FC07 | Quality/resolution, readiness/prediction hooks | Wide/telephoto transitions, timeout, cost, release |
| FC08 | Remote equipment presentation | Local pair, independent optics/capture, join/disconnect; separate process if admitted |
| FC09 | Advanced modes/metering/temporal capture | Real observed behavior; unsupported features remain labeled |
| FC10 | Accessibility, controller, performance and package handoff | Five Faces and common matrix, Core package smoke and owner review |

First vertical slice combines minimum FC01–03 and FC05 (simple optics); do not delay shutter until FC04/FC09 are complete. Run isolated offline tests and actual admitted native PIE, review animations in motion, compare exact baseline, record capture overhead separately from normal walk. Core sole publication authority. Follow guide 30 return contract.

## 2026-12-18 · Tangible playable progress

Prioritize the physically convincing held camera (model/materials, grip/hand pose, stow/equip/raise), ordinary controls, meaningful focal length/near/far focus and autofocus, real aperture/DOF/exposure/WB and shutter/ISO only when supported by validated optics. Show actual in-game wide/telephoto, focus and exposure comparisons and Golden Coast, Ocean Tempest, Moonlit Waters and portrait photos. Coordinate Wayfinder private persisted album/favorites/metadata/export and actual viewfinder feedback; omit fake readings. Preserve quick photo, single camera token, clean capture, asynchronous bounded writing, originals and photo/review after restart. Report normal-route controls and camera/album limitations; separate capture stalls from gameplay timings. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

FC remains photo-specific equipment/optics/capture, shared equipment adapter reusable by Explorer's Journey (binoculars, telescope/lantern/compass/anemometer/survey) with Core, FG and Embodiment. Coordinate actual location/photo IDs, map atlas and expeditions through EJ/WF, wildlife moving-subject AF/telephoto, custom character portraits and consent, selected framed photos in homes, aboard-craft grip/view/capture and cleanup. Keep one private store, quick photo and optical token; no extra camera/UI. See [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Field Camera should photograph actual original mechanisms, flowing water, lights and moving assemblies without altering authority, energy, motion or reuse of private captures. No duplicate camera subsystem; no mandatory photography work waiting on integration.

## Switching between the camera and grapple

[Tether](64-TETHER-GAMEPLAY.md) uses the existing equipment contract. Consume each input edge once. Protect the shutter, pending capture, exposure, zoom, focus and view ownership when handing over. Reject an unsafe handoff while loaded. After a supported landing and stow, verify an ordinary photograph and return to exploration in both views.

## 22 December 2026 · Design · Photographs that live in a room

[Keepsake](Keepsake/README.md) places existing capture references in albums, frames, lockets and expedition pages. Preserve original framing, capture metadata and the captured appearance through wardrobe and season changes. Store crops and print treatments separately. A missing original keeps its place. A revoked grant hides derivatives including thumbnails and reflections. A portrait, a private note and a precise map location require separate decisions. Test the [pink line](Stories.md#the-pink-line) from both seats and again as an uninvited visitor.
