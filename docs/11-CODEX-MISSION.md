# Codex mission — GENESIS

> **Core continuation.** Apply the [forest addendum](81-FOREST-ADDENDA.md#genesis-core) to the current playable head. Identify which changes reach ordinary Wildwood, schedule the next blocked comparison and report the exact route and fallback. Keep the rest of the game moving.

> [Project Tether](62-TETHER.md) · 19 December 2026 · Apply the [Core addendum](68-TETHER-ADDENDA.md#genesis-core) alongside current assignments. Admit one specialist, a reviewed shared-line dependency and an ordinary crossing through the existing integration process. Preserve independent deliveries.

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · Core coordinates thirteen tracks and remains sole integration and publication authority. Continue the two internal reviews separately.
Copy this mission into the implementation agent. It is an execution order, not a request for a design report.

You are lead Unreal Engine 5 engineer for Kgray44/The-Unwritten-Lands. Read AGENTS.md, docs/01-GENESIS.md, then relevant subsystem docs. Begin implementation immediately. The owner wants an actual playable game today, with first playable checkpoint as soon as possible and progressively better visuals. Do not wait for a complete phase to report a working build.

Run as Genesis Core, the sole integration and packaging authority. The owner authorizes the thirteen-track First Expedition under guides 35 and 43, including the earlier scoped Embodiment and Wayfinder tracks; continue world work in parallel. See [lead mission and internal subagent assignments](18-REFINEMENT-MISSIONS.md) and [continuous handoffs](12-CONTINUOUS-DEVELOPMENT.md). **Repeat steps 8–10 from the first playable scene onward.** Use Play In Editor and standalone development checks throughout. Deliver each player-visible checkpoint immediately and continue the next slice without waiting for packaging or either reviewer.

1. Inspect local existing Unreal installation, templates, compiler/SDK, disk and Git/LFS. Reuse compatible installed UE5; do not build engine from source or download another version just because newer exists. Preserve 30 GiB free minimum or stricter owner policy; avoid duplicate checkouts and large concurrent builds.
2. Create conventional native UE5 project using standard Third Person template or equivalent. Immediately open/play the smallest functional scene. Report exact verified .uproject path and controls. If compiler blocks C++, use a Blueprint-first native prototype to get movement working; record limitation. No custom framework first.
3. Same pawn first/third-person camera switch, native movement, safe spawn. Expose editor properties, use ordinary native assets. Keep a functional fallback map.
4. Implement actual deterministic seeded finite terrain with collision, different seeds producing different geography, dry safe spawn, editor configurable generation. Preserve architecture for manual authoring and Landscape bake later. Do not claim runtime meshes can be sculpted with native Landscape tools.
5. Integrate environment rapidly: coherent terrain material, instanced vegetation and rocks, sky/light/fog, coast and animated ocean using native Water or equivalent editable material. Use legal assets only. Ocean first pass must not wait on FFT; create clear profile/query boundary for later spectral simulation. Prioritize player-visible quality, not exhaustive systems.
6. Design multiplayer from first character: native replication, server authority, shared versioned descriptor, readiness and matching terrain, listen-server path as feasible. Do not make a second player successfully joining a mandatory gate. If owner accepts solo, continue, and label multiplayer not verified. Do not hold visual progression for remote players.
7. Add hidden random seed/new world, save seed and position, basic ambience/presets as feasible. Do not add combat/crafting/quests/romance/inventory now. Maintain playable checkpoints.
8. Submit a frozen Windows Development request under [the build policy](16-BUILD-PIPELINE.md). The worker handles packaging, smoke and playable publication. Keep one active job, newest pending only and at most four versions including staging. Retire the oldest before generating the next when full. If it is running, defer only the package. Report the actual worker state. Never block or poll until completion.
9. Delegate that same revision and route to two Codex subagents, Visual Fidelity and Optimization, with separate asset ownership. Use actual nonblocking dispatch when supported; record agent IDs/status and retrieve returns as they arrive. Do not ask the owner to launch separate refinement chats. If delegation is unavailable, retain the review queue and continue independent work. Keep the main map under Core. Integrate small reviewed changes into the latest head, retain human edits and retest together. Give particular attention to lighting, wind and linked environmental responses in motion. Profile at equivalent settings and protect the player's session.
10. Update README/status with actual implemented features, timings, evidence and blockers; commit source and permitted native assets to GitHub. Respect public-repo license constraints, no credentials/private data/engine source/restricted assets or generated caches. Do not invent proof or claim remote co-op tested when it is not.

First success is moving a character. Next success is a world worth walking around. Then better water, lighting and co-op. Deliver the first playable experience before doing anything unnecessarily elaborate. Continue iteratively without making optional future polish an acceptance gate. Report actual blockers promptly and use fallback paths rather than turning Genesis into a multi-day planning exercise.

## 2026-12-18 · Tangible playable progress

Current instruction supersedes the historical first-session sequence once a playable game exists: continue the latest verified implementation, do not start another project or repeat P0. Apply the [owner playtest contract](34-TANGIBLE-PLAYABLE-PROGRESS.md): choose the next ordinary Windward experiential slice, implement and integrate, hand off actual route/controls/observable result, queue only coherent versions through the existing background worker, and resume immediately. Read relevant specialist design and current status; preserve all existing ownership, test, packaging and resource requirements.

## 2026-12-18 · The First Expedition expansion (current scope)

The current owner mission is [guide 35](35-FIRST-EXPEDITION.md). Continue immediately from actual latest implementation, coordinate twelve scoped specialists plus internal reviewers through [guide 43](43-EXPANSION-INTEGRATION.md), execute world/Confluence and integration without waiting for each new branch or restarting initial Genesis. Deliver each verified ordinary-play slice; former deferrals no longer prohibit starting creator, wardrobe, wildlife, home, engineering and boating work.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

Lead mission: apply guide 44 to every track and internal reviewer now. Inspect existing returns at normal checkpoints; integrate ready work and explicitly park completed/blocked tracks without meaningful independent work. If no real chat control exists, identify exact owner actions and uncertain state.
