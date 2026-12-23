# 22 · Parallel player-experience delivery

> **Wayfinder** · Use [Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) for presentation and interaction. [Guide 53](53-WAYFINDER-II.md) describes the same native interface assignment. Replace the rejected player-facing presentation, not the game systems. Fresh committed scope, no abandoned local WIP, distinct activity-specific native interfaces with actual screenshots/motion and separate visual, interaction, immersion, accessibility, functional, performance and owner gates. Core remains sole integration/publisher; guide 44 applies.

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · Include the seven assignments in guide 35. Route new equipment, poses, private records, contextual actions and remapping through the existing owners.

Owner-directed expansion, 2026-12-16. Applies alongside AGENTS.md and guides 12–18. Genesis Core remains the sole integration and packaging authority. The owner explicitly wants two additional launchable tracks, Embodiment (guide 20) and Wayfinder (guide 21), while world development continues. The previous single-user-facing-chat policy remains for the Fidelity and Optimization refinement loop; these additional scoped implementation tracks may be separate user-managed Codex chats or delegated by Core, not both simultaneously for the same work. Do not stop world progress to redesign orchestration.

## Immediate start and isolation

All tracks read current main and guides 19–22; if these docs are on an open design PR, fetch that branch for instructions without switching the live editor or replacing newer source. Core integrates the docs using normal Git, resolving concurrent README/status updates without losing work. Start from current implementation main, not the older design branch's source. Record immutable base SHA, task ID, owner, allowed paths, current resource leases and expected outputs. Do not create another engine install or full asset copy. Use a minimal isolated worktree/branch or approved source-only workspace, bounded caches and read-only local dependencies, respecting active Unreal editor and user sessions. One writer per binary asset; never auto-merge binary conflicts.

| Track | Owns | Must coordinate with Core |
|---|---|---|
| Genesis Core | World, climate, water, persistence, admission, current Horizon.*, default map, shared config, integration, packages | Any shared contract or integration slot |
| Fidelity | Existing environmental art and scoped motion passes | Character/UI visual review via Core; no competing writes |
| Optimization | Existing measurements and scoped efficiency work | Character/UI cost review via Core |
| Embodiment | Proposed Character source/Characters content, isolated test course, animation/appearance/presentation tests | Pawn selection, shared controller/input, environment queries, save/replication |
| Wayfinder | Proposed UI source/content, isolated UI test scene and tests | HUD/menu registration, command APIs, settings, project/module config |
| Field Camera | Equipment and photo optics/capture, isolated props and tests | Embodiment poses, Wayfinder bindings/journal, Free Gaze override, Core adapters |
| Free Gaze | Local camera coordinator and isolated camera tests | Embodiment body/pose, Wayfinder preferences, Field Camera override, Core adapters |

Core should expose narrowly scoped interfaces or accept small adapter patches for existing AHorizonController/AWaymarkHUD/AIsland and related classes. Reinspect actual current signatures. Do not split Horizon wholesale merely to begin work. Commands use authority checks and readiness, UI owns presentation, character consumes environmental samples. No duplicate world generator, separate climate, competing save system or per-frame RPC. Preserve prior keys, ordinary play, both views, showcase, local co-op, world IDs and saves. Input actions and settings are a shared contract: record current mappings, avoid conflicts, request Core integration for shared changes; document actual bindings.

## Delivery protocol

1. Each track starts its first bounded playable slice now (E01 / I01). Keep a branch with focused commits and a small assignment/return record (guide 12 template). Work through subsequent slices as safely available; not a mandate to finish all in one pass. When shared integration needed, return exact patch/commit, API shape, asset/dependency list and test steps to Core; continue next independent work rather than waiting.
2. Core checks new remote branches/PRs at natural checkpoints, not spin polling. Rebase or apply focused changes on current main after assessing drift; keep manual edits, existing features and other tracks. No independent merge, package publication or mutation of Core-owned files by new tracks without explicit scoped ownership transfer. Use PRs or focused commits with evidence. Core performs minimal combined smoke and schedules review for Fidelity/Optimization on same revision and route. No duplicate user relay requirement if actual agent coordination is available.
3. Native assets remain editable. Record local asset setup and license; public repo must not contain restricted assets, credentials, private data, machine-specific paths or large generated outputs. Save identity/version preserved; future schema migrations opt-in and recoverable.
4. Resource constraints from guides 16–17: one heavy compile/shader/cook by default, one foreground/GPU test window, one packaging worker, at most four managed packages including staging, floor at least 30 GiB on relevant volumes or stricter current owner reserve. Player sessions take priority. Acquire shared host-local leases, renew while active, release/reconcile real process/handles; do not steal focus, terminate game or modify active editor. Source, light tests, research and planning may overlap. Defer only the scarce operation. No heavy benchmark during competing cook or renderer.
5. Evidence per slice: base/head SHA, touched files/ownership, test route, native compile and actual PIE, ordinary world regression, paired PIE when feasible, actual screenshot/video/local trace IDs, matched timing where meaningful, asset rights and rollback. Separate solo, packaged, local pair, LAN/internet and human visual approval. Mark PASS/FAIL/NOT RUN/OWNER ACCEPTED LIMITATION. Core queues useful integrated builds through existing worker without waiting; protect latest verified build. Never claim a running agent or passing test based on a document.

## Cross-track test matrix

- Arrival and walk: ordinary Windward, both perspectives, sprint/jump/landing, slopes/trees/shore, save/new/continue, existing controls. Character track owns feel; UI track owns focus/visibility; Core owns actual world.
- Five Faces: Morning Stillness, Golden Coast, Passing Squall, Ocean Tempest, Moonlit Waters, fixed views and moving player. Character silhouette, clothing/wind/rain response as implemented; UI contrast, clean captures and local instruments. Compare same route/profile, record actual scene limitations.
- Local pair: shared terrain/weather/admission, independent cameras, UI/settings/photography, movement and appearance/gestures if implemented; no host bypass or global menu pause. Separate process and internet remain separate tests.
- Failure recovery: missing or invalid save/asset, load cancel, lost possession, controller disconnection, settings reset, resource contention and rollback. Maintain playable fallback.
- Performance: native animation/UI costs, world generation and frame pacing, memory/VRAM and package integrity; no unmeasured optimization claims. Match resolution, profile, power, route and competing workloads; separate captures from timed runs.

## Sequence (independent milestones, not strict global gates)

| Embodiment | Wayfinder |
|---|---|
| E01 Physical Presence | I01 The Front Door |
| E02 Natural Motion | I02 Quiet Interface |
| E03 Embodied Perspective | I03 Personal Settings |
| E04 Uneven Ground | I04 Journey Management |
| E05 The Wanderer | I05 Explorer's Journal |
| E06 Weathered Clothing | I06 Environmental Instruments |
| E07 Equipment and Expression | I07 Through the Lens |
| E08 Shared Presence | I08 Journey Together |

The world continues its own milestones. Cross-dependencies: E03/I03 share camera preferences; E07/I02 share interaction prompts and input; E06/I06 consume the same world data; E08/I08 require actual authoritative interaction/session contracts. Agree on interfaces before integration, never build fake functionality to fill an unavailable dependency. Scope, art choices and implementation alternatives remain reversible proposals; record material deviations and owner decisions.

## Owner expansion: The Art of Discovery (2026-12-17)
[Guide 30](30-ART-OF-DISCOVERY.md) authorizes two additional independent workstreams now: FC01–FC10 ([guide 31](31-FIELD-CAMERA.md)) and FG01–FG10 ([guide 32](32-FREE-GAZE.md)). Start small playable slices in parallel; agree on the single local camera override contract first. E03/E07/I07 responsibilities are specialized, not duplicated. Existing world, refinement and optimization delivery and shared resource limits stay intact. Core remains sole integration/package authority and may fetch the design PR without checking out stale source.

## 2026-12-18 · Tangible playable progress

The original five scoped implementation chats (Embodiment, Wayfinder, Optimization Campaign, Field Camera, Free Gaze) and seven newly authorized specialists in guide 43 proceed alongside Core and its internal refinements. Their returns must describe what is accessible, activation, actual inputs/route, before/after evidence or meaningful player-level measurement, integration dependency, verification scope and rollback; Core alone combines, publishes and announces the playtest guide. Use [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) for maturity distinctions, common Windward routes and `WHAT YOU WILL NOTICE IN THE GAME`. Do not block the world on specialist completion, invent package readiness, or make the owner repeatedly bridge handoffs.

## 2026-12-18 · The First Expedition expansion (current scope)

The First Expedition authorizes seven additional scoped chats and twelve specialist tracks total. [guide 43](43-EXPANSION-INTEGRATION.md) is the active expanded ownership/contract matrix, complementing historical table above. Start independently useful source/asset/fixture and normal gameplay work immediately, coordinate small shared adapter requests with Core and maintain one package/admission domain. No duplicate implementation ownership, extra user relay or mandatory global completion gate.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Extend player-experience return with actual engineering select/place/rotate/snap-off/preview/connect/routing/inspection and restore input/focus, stable IDs and persistence. One coherent shared UI, host authoritative placement; park ready work if no worthwhile feature remains.

## Shared character delivery · 22 December 2026

The original E01–E08 sequence remains the baseline. [Embodiment](20-EMBODIMENT.md) adds E09–E14 and remains the single writer for the animation library, rigs, runtime pose composition, contact fitting and character presentation. [Traverse](Traverse/README.md) owns TR01–TR08 movement choices, clearance, locomotion requests, general emotes, deliberate poses and land transitions. [Touchstone](Touchstone/README.md) owns TS01–TS08 interaction selection, contextual action lifetimes, ambient responses and [companion policy](Touchstone/Companionship.md). These are scopes, not standing workers or asset leases.

Before concurrent changes, Core assigns exclusive paths. Keep character components with Embodiment. Proposed isolated leaves are Source/UnwrittenLands/Traverse and Source/UnwrittenLands/Touchstone with their own tests. Core reviews any change to existing hands, expression, movement, shared settings or network command surfaces with their current writers. Keep common input and menus with Wayfinder, identity with Identity and Wardrobe, cameras with FG and FC, and the journal with Explorer's Journey.

Start with the [ridge and journal](Embodiment/Shared-Playtests.md) using current assets. Independent evidence may advance separately. Record missing adapters and the exact point a substitute takes over. Keep vendor intake separate from ordinary movement, policy, cancellation and privacy checks.
