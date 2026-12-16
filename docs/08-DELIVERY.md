# Builds, performance, verification and local workflow
Deliver frequent playable checkpoints, not reports claiming completion. No reliance on a second human as mandatory gate. Never conflate a proposal, compile, PIE, standalone and packaged run.

## Local bootstrap
Check installed engine version/path via launcher manifests or available installations, UnrealEditor executable, template assets, Visual Studio/MSVC/Windows SDK if C++ required, Git LFS, GPU driver and disk. Record verified paths locally (avoid personal paths in public repo). Keep one existing install and one primary project checkout; no engine source build unless owner explicitly requests. Use data drive for large build/cache outputs if sufficient space. Maintain >=30 GiB free on relevant drives, or higher owner rule; estimate peak cook/cache growth first. If reserve threatened, pause heavy work and report; clean only explicitly safe project-generated outputs with no loss of authored source or last good build.
Suggested ignore rules (implement after inspecting layout): Binaries/, Intermediate/, Saved/, DerivedDataCache/, .vs/, IDE generated solution files, staged/package outputs, logs; plugin binaries only when rebuildable, never ignore required third-party dependencies or source. Track Config, Source, Content, .uproject, relevant Build and Plugins. LFS for permitted .uasset/.umap and large binary source assets; configure before adding. Public license review first. Never commit caches, full engine, credentials or restricted raw content.

## Build and launch
P0: native editor Play. Standalone game from editor when useful; can use UnrealEditor.exe <uproject> <map> -game -log for suitable development testing, not equivalent to packaged delivery. Configure GameDefaultMap and editor map, game mode and maps to cook. Windows Development package using editor Platforms > Windows or UAT. Illustrative command (adjust installed engine/options and target paths):
RunUAT.bat BuildCookRun -project="<absolute .uproject>" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="<output>"
Verify actual version/flags and package success; launch executable in complete folder, not standalone exe copied away from Paks/IoStore files. Exit cleanly. Provide actual path, launch instructions, engine version, revision and control bindings; distinguish tested from merely built. Keep last working package until next passes smoke. No need to package every edit; do minimal first package then significant integrated checkpoints.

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
Use stat fps, stat unit, stat gpu, ProfileGPU and Unreal Insights as appropriate; record resolution/upscaler, scalability, hardware, cold vs warmed shader state, test seed and route (avoid spoiling hidden world in player UI). Measure frame time (median, p95 if sampling available), generation time, game/render thread, GPU cost, memory and VRAM where exposed. 60 FPS =16.67ms total frame target, not per subsystem; no unsupported precision. Reduce resolution and expensive shadows/GI/clouds/foliage/water independently. Profile first before redesign. Avoid multiple UE renders/cooks simultaneously on laptop; use serial desktop verification and bounded background tasks. Respect current human session, do not steal focus or launch competing heavy jobs.

## Delivery status
Maintain docs/STATUS.md or equivalent with latest playable checkpoint, local launch path (redact private parts publicly), build evidence, actual elapsed times, limitations, next step. Use small commits; no unnecessary CI before native build works. Later CI can run source/asset checks and configured Windows runner with installed engine, not downloading engine every run. Keep logs/screens local or permitted artifacts; no public restricted content.
