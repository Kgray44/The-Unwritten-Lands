# Builds, performance, verification and local workflow
Deliver frequent playable checkpoints, not reports claiming completion. No reliance on a second human as mandatory gate. Never conflate a proposal, compile, PIE, standalone and packaged run.

## Local bootstrap
Check installed engine version/path via launcher manifests or available installations, UnrealEditor executable, template assets, Visual Studio/MSVC/Windows SDK if C++ required, Git LFS, GPU driver and disk. Record verified paths locally (avoid personal paths in public repo). Keep one existing install and one primary project checkout; no engine source build unless owner explicitly requests. Use data drive for large build/cache outputs if sufficient space. Maintain >=30 GiB free on relevant drives, or higher owner rule; estimate peak cook/cache growth first. If reserve threatened, pause heavy work and report; clean only explicitly safe project-generated outputs with no loss of authored source or last good build.
Suggested ignore rules (implement after inspecting layout): Binaries/, Intermediate/, Saved/, DerivedDataCache/, .vs/, IDE generated solution files, staged/package outputs, logs; plugin binaries only when rebuildable, never ignore required third-party dependencies or source. Track Config, Source, Content, .uproject, relevant Build and Plugins. LFS for permitted .uasset/.umap and large binary source assets; configure before adding. Public license review first. Never commit caches, full engine, credentials or restricted raw content.

## Build and launch

Use Play In Editor for the first walk and standalone editor runs for additional testing. Configure the startup and game maps, game mode and maps to cook. Hand every player-ready checkpoint to the [background packaging worker](16-BUILD-PIPELINE.md). Core immediately resumes editing. Neither Core nor its delegated refinement agents wait for a package, including the first Windows executable.

The worker uses the installed engine's Windows Development tooling against an isolated revision. Configure the actual staging destination inside one reserved slot. Validate platform-specific output layout and flags before use. Publish the staged tree in place with its dependencies. Avoid an additional archive copy. Keep four slots maximum including the candidate. At capacity retire the oldest before generation, deferring the package if that slot is busy.

The worker records build, cook, stage, executable launch and input smoke separately, then publishes only a verified result. Return the full local launch path privately along with revision, controls, limitations and elapsed time. Preserve the latest verified package during failures. Track missing assets or tooling as separate repair work.

## Acceptance evidence matrix
- Native project opens, default map and assets load, no missing required references.
- PIE move/look/jump, two cameras when implemented; report actual observations.
- Terrain same seed repeat and different seed variation; dry spawn, collision traversal; test multiple seeds, edges, reload.
- Water/lighting seen in engine, no obvious alignment issue; distinguish visual only vs simulated.
- Editor edit/save/replay and non-destructive preview regeneration.
- Save/continue restores descriptor and valid position.
- Package build/cook/stage and executable smoke independently.
- Co-op tests per network doc, explicitly nonblocking with owner-approved solo progress.
- Performance samples and storage reserves; actual CPU/GPU frame times when available.

Status enum PASS/FAIL/NOT RUN/OWNER ACCEPTED LIMITATION; include revision, config, command or manual procedure, observed outcome, evidence path, remaining risk. A screenshot verifies a rendered view only; don't assert movement without input/test evidence. Never simulate successful human signoff.

## Profiling

Use [the matched performance protocol](14-PERFORMANCE.md), [visual review](13-VISUAL-FIDELITY.md) and [resource coordination](17-RESOURCE-COORDINATION.md). Identify competing workloads, preserve the player's interactive session and keep preliminary observations separate from repeatable comparisons.

## Delivery status
Maintain docs/STATUS.md or equivalent with latest playable checkpoint, local launch path (redact private parts publicly), build evidence, actual elapsed times, limitations, next step. Use small commits; no unnecessary CI before native build works. Later CI can run source/asset checks and configured Windows runner with installed engine, not downloading engine every run. Keep logs/screens local or permitted artifacts; no public restricted content.

## 2026-12-18 · Tangible playable progress

Add the [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) maturity ladder and `WHAT YOU WILL NOTICE IN THE GAME` handoff to existing evidence records. Include normal launcher build/SHA, activation, inputs, route, weather/preset, expected visible or experiential result, actual matched captures/recordings where relevant, test coverage, limitations and rollback. Keep editor, package smoke, feature playtest, human approval and multiplayer modes separate. No new package or extra capture for each trivial internal change; no substitute of numerical evidence for ordinary gameplay.

## 2026-12-18 · The First Expedition expansion (current scope)

Extend ordinary acceptance with First Expedition feature paths: new landmark and map reveal/photo, real instruments and stone/float interaction, creator/outfit save/restore, wildlife observation/state, campsite/build/edit/reload, real machine input/output and canoe boarding/paddling/exit; sailing later as qualified. Follow [guide 43](43-EXPANSION-INTEGRATION.md) matrix, [guide 35](35-FIRST-EXPEDITION.md) slice goals and guide 34 evidence ladder. Record actual controls, asset/licensing, limitations and current published activation, not smoke-test-only or simulated success.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Verify new engineering actions in native play, then ordinary Core package when admitted; use matched screenshots/video, actual controls, connection preview/runtime agreement, energy accounting, persistence and useful outputs; reuse matched prior evidence or record missing coverage instead of redundant builds.
