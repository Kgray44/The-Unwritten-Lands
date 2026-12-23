# 38 · Project Identity & Wardrobe

> **Wayfinder** · Use [Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) for presentation and interaction. [Guide 53](53-WAYFINDER-II.md) governs a fresh, dedicated game-native creator/wardrobe with a large live character, direct visual presets/swatches/garment selection, orbit/zoom/framing, saved outfit visuals and transactional apply/discard. No generic text-stepper UI as primary, no invented morphs or pieces. Identity retains real fitting/catalog/persistence and Embodiment retains rig/cloth; Wayfinder owns presentation.

Owner authorization, 18 December 2026. Active assignment under [The First Expedition](35-FIRST-EXPEDITION.md). See [the delivery log](STATUS.md) for actual availability.

## First playable route

Enter through Wayfinder, preview an available face and garment on the existing explorer, cancel, then apply a different outfit. Save a named combination and wear it on a later walk.

## Integration

Own `Source/UnwrittenLands/Identity/`, corresponding isolated tests and original assets. Request a shared hook through Core. Use the `identity` role on the existing Unreal lease.

Embodiment owns fitting, masks, skeleton, hair, cloth, IK and the established authority validation. Request stable, allowlisted appearance and garment identifiers. Preserve Wren and the current outfit when a dependency is missing. Use Wayfinder’s local profile and Free Gaze’s single inspection override. Keep uncommitted previews private.

## Evidence and follow-through

Exercise cancellation, missing content, bad IDs and restart. Check silhouettes while seated and sprinting, boot and garment contact in rain, first-person visibility, shadows, cooked LODs and remote fitting. Report preview memory and handback of focus.

Expand compatible body and face options, layered clothing, dyes and saved sets. Confirm native authoring, redistribution and fitting before adding a choice.

Return the exact revision, dependencies and activation, ordinary gameplay evidence, measured cost and rollback under [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). Core publishes the combined build.

## Detailed design and milestone requirements

Owner-authorized, 2026-12-18; the former deferral is superseded. [Embodiment](20-EMBODIMENT.md) · [Wayfinder](21-WAYFINDER.md) · [35](35-FIRST-EXPEDITION.md) · [43](43-EXPANSION-INTEGRATION.md). Appearance and wardrobe design, not a claim of assets/controls already present.

### Character identity and customization

One human inhabitant of the shared world, believable diverse natural forms, practical timeless original clothing. Design data so future characters are not bound to a single mesh or vendor. Appearance descriptors have version, stable player/profile and catalog IDs, skeleton/rig family, validated parameter definitions, swatch/material values, hair/face/eye identifiers and current outfit reference. Separate durable player identity from replaceable presentation and authoritative collision/movement. Body proportions, physique, height within measured rig/collision and movement limits, face structure, eye shape/color, skin tones, hair style/color, facial hair, brows, other available facial details. No arbitrary morph slider promised without an actual compatible morph/mesh, skin weights, expression range, fit, preview and legal assets. Preserve current Wren/fallback, safe defaults, stable skeleton and local/remote appearance.

Evaluate native compatible original/appropriately licensed meshes, modular skin/material, morph targets, retargeting and skeletal compatibility. Document asset manifests, exact dependency hashes/install instructions and fallback; no paid asset purchase without authorization or private mesh export into public repository. Keep skin shading, face deformation, gaze and animation coordinated with Embodiment. Height/body modifications affecting capsule/collision require explicit Core authoritative policy, clearance and co-op tests; presentation-only changes do not alter capability or locomotion unfairly.

### Character creation interface and lifecycle

Wayfinder owns cohesive native customization interface; Identity supplies actual parameter schema, compatibility, preview/commit and persistence request. Real-time preview, rotate, zoom, face/full-body inspection, adjustable view via Free Gaze-compatible context, presets, valid randomization (seed local), reset, undo/cancel/apply, save/load, edit existing character. Use an isolated bounded preview or existing approved native view; avoid another full gameplay renderer and gratuitous heavy startup. Preview is local and transactional: don't mutate live player or replicated state until committed, failure preserves prior appearance. Loading ready/fallback/error state honest; no nonfunctional sliders. Original aesthetic with accessible keyboard/mouse/controller, readable contrast, motion reduction and focus restore; don't copy commercial creator UI.

### Modular clothing system and wardrobe

Garment catalog entries with stable ID/version, body slots/layer, rig compatibility, bounds, attachment/hand socket where appropriate, material/swatches, fit/masks, mesh and LOD, body morph compatibility, physical response and fallback. Include shirts/tunics, trousers, boots, jackets, cloaks/capes, gloves, hats/hoods, belts, backpacks and accessories. Support layer conflicts, fit across supported shapes, clipping tests, safe underlayer visibility, equipment sockets and detachable accessories. Evaluate mesh merge or modular draw costs as appropriate, not mandatory overhaul. Keep hair/hood interactions and restricted views consistent. Clothing should fit naturally in both still and moving scenes with the visual style of the game.

Wardrobe: browse actual available pieces; inspect, preview, equip/remove, view current pieces, save complete outfits, name/rename, switch, restore previous combinations, reset; version catalog and handle unavailable/old pieces with readable compatible fallback. No outfit unlocked by mandatory crafting, currency or grind. Future discoverable/craftable clothing can extend availability; no requirement to design full general inventory now. Shared availability policy and general equipment catalog must use Core-approved contracts.

Embodiment retains actual cloth/hair solver, face animation, IK, pose, body motion, sockets and environment response. Garment definitions carry physical parameters for inertia, wind/gusts, gravity, locomotion, contact, rain, immersion, wetness and drying. Avoid competing simulation clocks or per-frame network cloth. Validate layering under sprint/turn, sitting, instruments, throwing, rain, first-person body visibility, canoe boarding/paddling. Cosmetic LOD/state continuity while unseen, remote mesh/shadows and wetness history.

### Persistence, authority and performance

Personal appearance/outfit profiles version independently from world saves under Core-approved storage; protect original profiles, migration and prior Wren fallback. Validate finite ranges, slot/type, asset compatibility, missing/corrupt data, duplicate IDs, unknown version; no silent destructive reset. Replicate compact authoritative or validated allowed appearance identifier/values on changes/join, not per-frame cosmetic solver state. Independent player choice. Test two players at different quality tiers, rejoin, disconnect, travel, no remote appearance/camera ownership leakage. Support appearance changes in ordinary game and from appropriate creator flow with recovery.

Optimize modular component draw calls, material/texture sharing, streaming preparation on selection, bounded preview allocations, cloth/hair LOD and distant-player presentation with Living Lens. Retain actual visual parity and stable state; measure preview and normal gameplay separately. A change of outfit must not duplicate world renderer or spike traversal indefinitely. Keep current known-good assets until replacement passes.

### Delivery

Use Core-assigned Source/UnwrittenLands/Identity/ and negotiated Characters/Appearance/Clothing content. Embodiment owns rig, anatomy implementation and physical motion, Identity owns catalog/appearance and outfit composition; Wayfinder UI, Core input/pawn/kernel/save/replication/default map and package. Do not edit shared binary skeleton/rig concurrently.

| Slice | Playable proof |
|---|---|
| IW01 | Versioned descriptor, Wren fallback and more than one compatible appearance selection |
| IW02 | Meaningful facial/body/hair/skin/eye variation where actual assets support it; rendered portrait/full body |
| IW03 | Clothing modules, layers/fit and equip/remove with normal view |
| IW04 | Native creator and rotating/zooming preview, randomize/reset/apply/cancel |
| IW05 | Browse, preview, save/name/switch outfit and persistence across restart |
| IW06 | Wet/wind/locomotion response and equipment fit, prior poses and camera regressions |
| IW07 | Pair appearance agreement, missing dependency handling, bounded performance and ordinary package |

Start IW01/IW03, preview and asset inventory now. Do not wait for full anatomy or clothing catalog before publishing a working subset. Capture actual in-game portraits, before/after, locomotion and cloth/gear motion, exact controls and persistence observations. Mark unsupported morphs and limited license/setup, local pair vs remote, CPU/GPU/memory, rollback and owner acceptance separately.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Do not introduce new crafting/inventory/wardrobe dependency for engineering. Preserve independent creation/wardrobe delivery; coordinate real fitting/pose requests for construction tools through Embodiment only as actionable.

## 22 December 2026 · Design · Wear a pattern you made

[Tailor](Tailor/README.md) supplies validated cuts, material revisions, layer constraints and saved patterns. Apply Look still owns the personal selection. Resolve the physical garment and available equipment independently. Keep a private preview reversible when a backpack, harness, missing cut or body shape invalidates the fit. Check both camera views while reaching, running, rowing and reading. A later dye change cannot repaint an earlier photograph.
