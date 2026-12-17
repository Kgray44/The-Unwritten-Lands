# Implementation contract
Status: owner-directed founding requirements, 2026-12-16. Read this file and docs/01-GENESIS.md first. Other docs describe target designs, not existing features. Owner's newer explicit instructions prevail.

## Priority
1. Get a native UE5 character moving immediately, using the installed engine and a standard template.
2. Keep a playable checkpoint available while improving world, visuals, ocean and networking.
3. Preserve native editor authorability, multiplayer-compatible architecture and world identity.
4. Deliver actual evidence, not screenshots masquerading as playable software.

Do not spend the first session designing an engine, writing elaborate governance, creating CI infrastructure, or inventing future mechanics. Use ordinary Unreal workflows. PIE is an acceptable first playable checkpoint; a packaged Windows Development build is the next delivery target, not a prerequisite for showing PIE. Never delay delivery for a custom FFT ocean, infinite terrain, menu polish, or a second human player.

## Continuous development requirements

- Follow [the three-role loop](docs/12-CONTINUOUS-DEVELOPMENT.md) and [lead mission and delegation templates](docs/18-REFINEMENT-MISSIONS.md). **Genesis Core is the sole integration and packaging authority.** The owner may launch scoped implementation chats Embodiment and Wayfinder under [guide 22](docs/22-PLAYER-EXPERIENCE-DELIVERY.md), and a separate Optimization Campaign lead under [guide 24](docs/24-OPTIMIZATION-CAMPAIGN.md); Fidelity and slice-level Optimization remain internal refinement roles. Core owns the integration map and current head. For each playable slice, dispatch two bounded Codex subagent tasks (Visual Fidelity and Optimization) on the same immutable revision and repeatable route, using nonblocking agent dispatch where supported. Reuse existing agents only when safe, or spawn new ones with explicit context. Do not require the owner to open separate refinement chats or manually relay their results. Start the next slice immediately. Integrate focused results as they arrive. Preserve newer features and human edits. Recheck the combined result.
- Treat [visual fidelity](docs/13-VISUAL-FIDELITY.md) and [optimization](docs/14-PERFORMANCE.md) as ongoing work from the first slice. Review in motion, compare like-for-like timings and record tradeoffs. Use [shared environmental state](docs/15-ENVIRONMENTAL-SIMULATION.md) so foliage, sea, light and sound respond coherently.
- **Never wait on packaging.** Test directly in Unreal. Queue each coherent player-visible revision immediately under [the packaging policy](docs/16-BUILD-PIPELINE.md). One background worker owns stable build inputs and publication. Keep only the newest pending request. No blocking wait, completion polling or dependency on a package for the next task.
- **At most four package slots including in-progress staging.** When full, retire the oldest verified managed package before writing a new one. If the oldest is in use or unsafe to remove, defer packaging alone. Protect the latest working build, saves, settings and unrelated files. No fifth copy. [Resource coordination](docs/17-RESOURCE-COORDINATION.md) gives the player priority.
- A document or queued request cannot establish a running worker, active agent or passing test. Discover and verify the actual local agent-dispatch and return mechanisms; report actual state. If delegation is unavailable or capped, retain both review assignments and perform bounded passes in the lead chat or dispatch when capacity returns. Do not block the next slice or invent concurrency. No separate user-managed refinement chats are required.

- Continue world development concurrently with the new player-experience tracks. Read [game feel](docs/19-GAME-DESIGN-FEEL.md), [Embodiment](docs/20-EMBODIMENT.md), [Wayfinder](docs/21-WAYFINDER.md) and [parallel delivery](docs/22-PLAYER-EXPERIENCE-DELIVERY.md). Separate source and asset ownership; Core owns shared interfaces, main and the single packaging worker. Do not block world slices on future character/UI polish.

- The [Optimization Campaign](docs/24-OPTIMIZATION-CAMPAIGN.md) is an additional owner-authorized track, not a new integration authority. Follow [architecture](docs/25-PERFORMANCE-ARCHITECTURE.md) and [qualification](docs/26-PERFORMANCE-QUALIFICATION.md). Coordinate new performance roots and shared changes with Core, preserve player priority, and keep world development moving. No independent packaging or duplicate resource locks.

- [The Living Lens O11](docs/27-LIVING-LENS.md) is an owner-authorized expansion of the existing Optimization Campaign, following [strategy catalog](docs/28-VISIBILITY-AND-REALIZATION.md) and [qualification](docs/29-LIVING-LENS-QUALIFICATION.md). Preserve one authoritative world independent of view, omnidirectional physical readiness, indirect perceptual effects and continuous fallback coverage. Coordinate with existing streaming, adaptive and observatory ownership; no independent publication or duplicate locks.

## Non-negotiables
- Unreal Engine 5; normal .uproject, native maps/assets/Blueprints. No alternate engine, external renderer, custom editor dependency, or generated-only asset pipeline.
- One character with local first/third-person switching. Standalone works without a network service or account.
- Authority-first co-op architecture, initially listen server, aim for 2–4 players. Two humans joining successfully is NOT a mandatory gate. Record actual test coverage; owner may accept solo-only progress. No claim of verified co-op unless tested. Do not block independent visual/world work on network testing.
- Real seeded geography, not a fixed map with random trees. Keep seed hidden by default. Deterministic generator and stable IDs; protect existing worlds against silent generator changes.
- Expose reasonable design settings via native editor properties, Data Assets, Blueprints, materials, PCG graphs, etc. C++/shaders for algorithms where useful. Preserve owner edits; no silent bulk regeneration or asset replacement.
- Realistic/cinematic natural world, not a clone of any referenced game. Ocean is a first-class environment; start simple, evolve toward spectral waves.
- No mandatory survival, combat, romance, crafting or story in Genesis. Future optional engineering, companionship and adventure share a common world.
- Do not commit engine source, restricted assets, credentials, local paths containing personal data or massive generated files to this public repo. See references for asset policy.
- Maintain one primary checkout/install, bounded caches and one packaging owner. Maintain at least 30 GiB free on relevant drives or stricter owner policy; preflight expected transient size. The owner authorizes the scoped four-slot rotation and failed candidate cleanup in guide 16. Other destructive cleanup and engine upgrades require owner authorization.
- Coordinate exclusive writers for binary maps/assets. Never open or overwrite a map concurrently with a human editor. Do not auto-merge binary conflicts.

## Execution and evidence
Start with actual installed-tool discovery, not assumed paths/version. Deliver first playable path/controls as soon as verified. Maintain explicit evidence statuses PASS, FAIL, NOT RUN, OWNER ACCEPTED LIMITATION. A successful compile is not a playable test. A standalone editor launch is not a packaged launch. Local PIE multiplayer is not internet co-op. Document blockers, dependencies, actual logs, revision, known issues, and smallest next action. No invented metrics. Keep the latest known working build until a replacement passes smoke testing. Respect active desktop sessions and avoid disruptive simultaneous launches. Update README and a brief status record as implementation progresses; do not let documentation become the critical path.

## Document precedence
Explicit owner decisions and this contract govern. Guides 12–18 and 22 define the continuous workflow, with guide 16 controlling package rotation. Genesis defines immediate scope. Subsystem designs describe intended architecture and the roadmap remains flexible. Proposed asset/class names and numeric defaults may be adjusted with a brief reason. Record material deviations, especially editor or multiplayer tradeoffs. No need for an approval ceremony for small reversible implementation choices.
