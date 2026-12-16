# Phase 0 — Genesis / First Footsteps
Goal: a playable UE5 experience as rapidly as possible, followed by a visually compelling coastal world. Hours are a target, not an assurance; do not use the entire day for setup. Deliver checkpoints independently; continue after each instead of waiting for a polished release.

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
Polish one seed's naturally occurring vistas without manually hardcoding the seed's geography. Add wind, footsteps and ocean ambience; basic graphics presets; fix obvious visual issues. Package Windows Development with UAT or editor, launch actual executable, provide path to entire build folder, controls and revision. If packaging fails, preserve playable PIE/standalone and report reason; do not mislabel it.

## First-session scope boundaries
No combat, equipment, NPCs, hunger, skill trees, quests, building, vehicles, romance, complex physics, elaborate menus, custom engine, complete spectral ocean, or production online services. A temporary placeholder is fine when it is clearly labeled, replaceable and doesn't compromise the architecture.

## Fast checkpoint cadence
Deliver P0 immediately. P1/P2/P3/P4 can overlap once interfaces fixed. Package a minimal stable build as soon as practical and another after integration; do not cook every tiny edit. If time constrained, prioritize playability, both cameras, real terrain, attractive light and basic water before refinements. Document actual elapsed time, not forecasts dressed up as measurements.
