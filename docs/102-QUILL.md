# 102 · Project Quill — The Unwritten Lands Developer Toolkit

**21 December 2026 · Owner-requested editor feature · Design and implementation assignment**

[Native authoring](02-EDITOR.md) · [Integration](103-QUILL-INTEGRATION.md) · [Acceptance tests](104-QUILL-QUALIFICATION.md) · [Codex launch prompt](105-QUILL-LAUNCH.md)

The owner should be able to stand at a forest edge in the Unreal Editor, change the slope above the trail, grow a stand of trees there, try late light after rain, compare two photographs and decide which version to keep. The same project should open tomorrow with ordinary Unreal controls, even if Quill is disabled. No external service, paid toolkit, generated script or AI session is required to use the result.

**Success is a decision the owner can make in the viewport.** The proposed labels below become instructions for actual use only after editor verification. This assignment covers all seven workspaces. Delivery can proceed in small working increments.

## The first five minutes

1. Open the project normally. Choose **Window → Unwritten Lands → Developer Toolkit** or the **Quill** toolbar button. Dock beside Details. The header shows the map, active world, selected island or profile, scope and pending changes. Opening it changes nothing.
2. In Windward select **Cape • Island and tide**. Pin a view beside the trees, place an ordinary test actor and mark a small patch that excludes the path. Start on an editable recipe. Keep signed destinations intact.
3. Choose **Verdant → Tree cover**. See the actual baseline and valid range. Make one change, press **Preview selection** and switch between **Original** and **Candidate** from the same eye height. Inspect the edge of the patch. A new seed is unnecessary.
4. Press **Cancel**. The actor, trail, map dirty state and view are as they were. Repeat and choose **Apply to…**. Inspect the exact target and diff. Undo once, redo once, save manually on a disposable authoring copy and reopen. Walk the patch in Play In Editor (PIE).
5. Save a local preset and a pair of matched captures. A colleague should be able to reconstruct the test from the settings and route without a copy of the owner's saves.

The first delivery can use a supported whole-island preview with that scope clearly visible. Selected-region work, protected masks and the walkable round trip remain required. Never call a full rebuild a patch preview.

## The panel

Use a native dockable Unreal panel with normal menus, focus rings, search, compact sections and keyboard operation. Keep the viewport dominant. A narrow dock collapses navigation to a switcher. Show the current target and action bar while scrolling. Include a short **Start here** path, favourites, reset per field, typed values beside sliders, meaningful units and a direct route to the source actor, asset or Details property. Explain the visual effect and rebuild cost in each tooltip. Do not make the owner learn console commands.

Separate **Current**, **Candidate** and **Observed**. Mark controls as viewport, editor session, new-world input, authored asset or read-only inspection. Show global effects, restart requirements, conflicts and unavailable measurements beside the affected control. Distinguish zero from missing. Preserve unsaved drafts when switching sections. Prompt before discarding a draft on a target change. Never retarget a pending edit silently.

The persistent actions are **Pin baseline**, **Preview**, **Compare**, **Cancel**, **Apply to…** and **Save preset**. Expensive operations show bounds, count or cost estimate where known, progress and cancellation. Disable only the affected action and explain the next step. Save preset writes a named local recipe. Apply writes only the reviewed authored fields. Saving the level remains a distinct owner action.

## Seven connected workspaces

### 1. World generation — choose what may change

- Inspect the active generator, recipe version, extent, relief, source and data dependencies. Hide the seed by default. Allow a deliberate reveal, exact entry, random candidate, pin and replay. Keep a history of local candidates with comparable fingerprints.
- Offer a new scratch world, whole editable island, selected bounds and layer-only regeneration. Draw the footprint in the viewport in metres. Allow a box, brush or selected volume, with include, exclude and feather masks. Show protected actors, authored edits, trails, banks, access clearances and adjacent tiles affected by a proposed change.
- Preview terrain, water, canopy, understory and ground separately or together. Show invalidated downstream layers before regeneration. Preserve unrelated results and stable IDs. Same inputs must reproduce a candidate after reopening. A new recipe must never silently migrate Continue.

### 2. Verdant — grow an actual forest

- Tune tree cover separately from crown closure, height distribution, species mix, age, saplings, understory, grass, ferns, shrubs, moss, fallen wood, litter, stones and exposed ledges. Use ecological constraints for slope, wetness, shade, altitude, shoreline and path widths. Include irregular gaps and visible sun corridors.
- Pick native species palettes, meshes, materials and variants from the Content Browser. Inspect an instance to see its source, placement reason, layer and stable identity. Support local exclusion, pinning and promotion to an authored placement that survives rerolls without doubling.
- Expose relevant native procedural content generation (PCG) graphs and parameters where present. Add a bounded, editable graph example using permitted assets and the shared placement rules. Show whether the active producer is PCG, a game generator or authored content. Keep direct editing available.
- Provide height, density, canopy gap, ground contact, overlap, slope and missing-asset overlays. Compare at player height, including the view down and overhead. Use the [Lantern Hollow direction](135-LANTERN-HOLLOW.md) for material quality, layering and terrain contact. Preserve regional differences and private content boundaries.

### 3. Odyssey — shape the journey

- Shape relief, mountain forms, erosion, cliffs, outcrops, valleys, passes and trail gradients. Inspect contour, grade, walkability, drainage, sight lines and the sequence of reveals from an ordinary spawn.
- Generate and inspect streams, river channels, banks, falls, lakes, ponds, tarns, outlets and the handoff to the sea. Tune widths, depths, discharge inputs and basin levels through the shared hydrology model. Show flow direction, spill points, wet margins, invalid basins and downstream effects.
- Let the owner trace a walk from forest into a clearing, along a stream to a waterfall, then to a lakeside building site. Check reachable ground, water and return route. Compare candidate walks without moving an existing player.
- Provide a finite heightfield export with scale, origin, orientation and range, plus a native Landscape import or bake workflow on a new target. Clearly separate procedural surface, editable Landscape and runtime collision. Protect hand sculpting on regeneration.

### 4. Radiance — judge the light

- Pin **Original Hardware GI** from an identified working configuration. Record provenance. Never manufacture this baseline from guessed values. Compare global illumination, hardware ray tracing, sun shadows, volumetric fog shadows, sunlight shafts, skylight, exposure, adaptation, contrast and colour temperature independently. Show actual renderer support, effective settings and restart requirements.
- Offer a **Forest interior** comparison that preserves the clearing and edge. Inspect local canopy response, deep shade and recovery into sun. A global exposure lift is insufficient. Keep HDR and SDR observations separate and record the display path that was actually measured.
- Include viewport exposure compensation, anti-aliasing selection, screen percentage, FPS limit, lighting reference spheres, and explicit creation of a sky rig or post-process volume. Detect existing controllers first. Default to inspecting the existing rig. Keep reference objects temporary unless deliberately promoted. Provide a native viewport layout shortcut where the engine exposes it.

### 5. Weather — watch the whole place respond

Edit time of day, sun position, wind direction and speed, gusts, rain, humidity, cloud cover and density, mist, wetness and transitions. Preview a still morning, passing shower, clearing sky and windy ridge. Scrub, pause, resume and restore the original clock. Demonstrate coordinated crown motion, understory, water, sound and surface response where applicable. Make humidity drive a documented, testable response in the shared model. Keep overlapping sky, fog and wind inputs synchronized with Radiance.

### 6. Photography — return to the same shot

Bookmark the active view and lens. Create a native cinematic camera and Level Sequence from the view with a working camera cut, sensible framing and editable keys. Provide a short editable camera move, clean-viewport capture, named A/B pairs, split or blink comparison and repeatable routes. Lock or record time, weather, lens, focus, exposure, resolution, temporal warmup and quality settings. Flag mismatches. Keep editor exports local and separate from the player's album, saves and discovery records.

### 7. Performance — see the price of the change

Show sampled FPS, frame, game thread, render thread and GPU milliseconds, memory and VRAM usage/budget, draw calls, triangles, loaded and visible instances where measurable, streaming pressure, actual render size and generation time. Identify scope and source. Distinguish a viewport from the whole process. Compare baseline and candidate on the same walk with median, p95, hitch count and worst frames. Surface the heaviest measured layers and jump back to the responsible controls. Allow bounded local exports. Never silently lower quality to make a comparison pass.

## Whole-tool acceptance

A person should be able to design a valley, keep a chosen stand, restore the original sunlight, run a rain front, photograph it twice, explain the performance change and undo the authored edit without writing code. Use [guide 104](104-QUILL-QUALIFICATION.md) to demonstrate this. A feature list, attractive empty panel or collection of console shortcuts cannot establish completion.

## Read the ridge

Add a time-aligned section through terrain, canopy, sampled velocity, wake, heating, validity and clipping. Let a designer freeze the test phase, reverse wind and scrub a recorded flight beside the baseline. Preserve source and revision on export. Keep controlled overrides outside ordinary saves.

[Living Air · field tests](Weatherglass/Living-Air/Qualification.md)
