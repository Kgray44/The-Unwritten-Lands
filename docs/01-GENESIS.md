# Phase 0 — Genesis / First Footsteps

> **First playable forest return.** [Physical Light](77-RADIANCE-III.md) and [the Living Canopy](78-LIVING-CANOPY.md) now share an ordinary Wildwood walk. Keep cape and Workshop tests as regressions. Follow [79](79-FOREST-INTEGRATION.md) for the next admission and [80](80-FOREST-QUALIFICATION.md) for evidence.

> [Project Radiance](69-RADIANCE.md) adds a high-priority rendering pass to ordinary Windward play. Keep the moving cape and restored workshop wiring in the comparison. Deliver independent improvements through Core and retain the existing playable checkpoint. See [ownership](73-RADIANCE-INTEGRATION.md) and [acceptance](74-RADIANCE-QUALIFICATION.md).

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · Continue from the current Windward checkpoint. Character creation, animals, construction, engineering and boats can proceed now alongside the founding scope.
Goal: a playable UE5 experience as rapidly as possible, followed by a visually compelling coastal world. Hours are a target, not an assurance; do not use the entire day for setup. Deliver checkpoints independently; continue after each instead of waiting for a polished release.

## Repeat for every playable slice

Test directly in Unreal. As soon as a change is worth playing, save a stable checkpoint, [submit it for background packaging](16-BUILD-PIPELINE.md) and [delegate the same revision to both refinement subagents](12-CONTINUOUS-DEVELOPMENT.md) within the single lead Codex chat. Core moves immediately to the next slice. Review and integrate returned changes into the current project as they arrive. Keep package smoke results separate from editor progress.

## P0 First Breath — critical path
Discover existing UE5 install/version, UnrealEditor, project-generation tools, available Windows SDK and compiler, Git/LFS, free disk and GPU. Reuse installed engine and template; do not download another engine unless necessary and authorized. Create conventional project at repo root or a documented subfolder. Use standard Third Person template (Blueprint or C++ as available); preserve native character and input assets. Ensure startup map and GameMode set. If compiler missing, use Blueprint-first PIE while documenting C++ requirement. No need for new plugins or custom menu.
Exit evidence: editor opens native map, local player can move, look and jump; record actual observed or unverified input, exact project path and launch method. Deliver now.

## P1 First Horizon
Add same-pawn first/third-person cameras and switch input, sprint, safe spawn and bounds. Build a small reproducible terrain (initial target 1–2 km across; shrink if needed). Prefer one deterministic height sampler and a modest mesh/heightfield with collision; a native Landscape preview/import is an alternative where quicker. A static fallback map may keep P0 playable, but does not count as random terrain.
Exit: multiple seeds produce different geography, same seed reproduces sample points, spawn on stable ground, walk across terrain without falling through seams. Report runtime vs editor-generated mode honestly.

## P2 First Forest / P3 First Shore / P4 First Light
Parallel tracks once stable shared contracts exist. Land uses elevation/slope material blending, trees/grass/rocks placed by seed, varied scale/density, clean collision. Coast has contiguous sea plane or native Water Body Ocean and animated waves; keep shore elevation consistent. Atmosphere uses native sky, directional sun, skylight, fog, clouds, exposure, Lumen where affordable. Aim for visual readability and composition, not maximal feature count. Use legally available assets only. If no asset library, choose modest native placeholders and replace them incrementally.
Exit: one walkable vista with vegetation, terrain, animated water, coherent lighting. No gross seams, ocean through hills, foliage floating or broken horizon. Capture truthful in-game screenshots and performance sample where possible.

## P5 First World
Random hidden seed, optional explicit seed for debugging, New World vs Continue behavior. Save seed, generator version and position; safe recovery on invalid spawn. Minimal menu or debug action accepted. Do not show full map/seed by default. A finite world is fine; do not implement infinite streaming before this works.

## P6 First Companion (parallel, not a progression gate)
Use native replicated movement and host-authoritative identity, with listen server and local PIE or direct LAN join path as feasible. Replicate world descriptor and prevent client spawn before matching terrain/collision ready. Record two-player status separately; no requirement to wait for a remote friend. Owner may explicitly accept solo progress. Keep architectural defects visible and prioritize fixing ones that threaten save/world consistency.

## P7 First Sunset
Polish one seed's naturally occurring vistas without manually hardcoding the seed's geography. Add wind, footsteps and ocean ambience; basic graphics presets; fix obvious visual issues. Queue this improved experience like any other. The worker reports Windows Development smoke results, controls, revision and build folder when ready. Continue editing regardless of worker status.

## First-session scope boundaries
No combat, equipment, NPCs, hunger, skill trees, quests, building, vehicles, romance, complex physics, elaborate menus, custom engine, complete spectral ocean, or production online services. A temporary placeholder is fine when it is clearly labeled, replaceable and doesn't compromise the architecture.

## Fast checkpoint cadence
Deliver P0 immediately. P1/P2/P3/P4 can overlap once interfaces fixed. Queue the first meaningful playable scene and all subsequent player-visible improvements. The worker coalesces pending requests. Prioritize movement, both cameras, seeded terrain, lighting and water. Record elapsed times separately for editor progress and delivery.

## 2026-12-18 · Tangible playable progress

Genesis first-session targets above remain historical foundation requirements, not an instruction to reset the project. Continue from the verified current launcher and 093 comparison anchor when reproducible; demonstrate tangible improvements on normal Windward routes. For each coherent slice identify the changed experience, controls, environment, actual test mode and expected observation, then queue via Core without blocking. [Guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) governs the post-Genesis playtest emphasis; initial equipment exclusions do not revoke the later Art of Discovery authorization.

## 2026-12-18 · The First Expedition expansion (current scope)

Founding phase exclusions apply only to the original first playable checkpoint. Continue the actual current game; [The First Expedition](35-FIRST-EXPEDITION.md) and [shared expansion contracts](43-EXPANSION-INTEGRATION.md) authorizes new content and mechanics now. Preserve movement/old saves/launcher, integrate independently qualified functions without restarting P0 or demanding all thirteen tracks finish.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Do not expand historical Genesis first-session gates. Promote the new engineering workshop and individual construction as verified independent later slices; a numerical fixture is not normal gameplay.

## 2026-12-19 · The Living Wilderness

Use [54](54-VERDANT-II.md) for the seven wilderness roles, [60](60-VERDANT-II-LAUNCH.md) for Core and new starts, and [61](61-VERDANT-II-ADDENDA.md) for existing owners. Keep releasing independent playable changes under the same worker. Preserve original saves and the previous working build.

## 2026-12-19 · Optional grappling hook

[Project Tether](62-TETHER.md) extends exploration with a handheld tool. Keep a walkable route and the same explorer in both views. Begin the [physical refit](63-TETHER-ROPE.md#first-refit) immediately with the stock assembly. Verify a catch and recall separately from a braked climb and descent. Use [Ingenuity's shared rope](63-TETHER-ROPE.md) and publish independent results through Core.
