# Foundry · Native qualification and integrated journeys

[Overview](README.md) · [Operator handoff](Handoff.md) · [Automation](Automation.md) · [Acceptance](Acceptance.md)

**F09 and F10 · Planned expansion.** The verified pilot runs Material, Quartermaster and Artisan in solo Windward on a private Win64 Development Editor build. Fault is a deliberate negative control. [Pilot evidence](../STATUS.md#foundry) describes the checks that ran. An unsupported request has no passing evidence.

## F09 · Reuse a build, then decide which checks can share a process

### Adapter contract

Each approved adapter needs a stable, versioned case ID, project and owner, target and engine configuration, map, startup flags, renderer, asset identifiers, input context, network topology, profile and save requirements. Declare dependencies, setup, ordinary controls, actions, expected assertions, timeouts, cleanup checks, evidence, cold recovery needs and whether sharing is safe. State which checks are required. Default unknown cases to separate review.

Update the trusted registry, [Python selection](../../Tools/FoundryNative.py), [result parser](../../Tools/FoundryResults.py) and [C++ dispatch](../../Source/UnwrittenLands/Integration/FoundrySession.cpp) together. Today the native runner requires the default profile and supports at most four entries including Fault. Expansion needs validation of limits, deadlines, world travel and save pairing. Preserve existing standalone routes. Never label an unknown test with a supported name just to get a green result.

1. Validate deterministic logic, data, math and source contracts cheaply before Unreal. Select only necessary regressions.
2. Freeze the candidate and test plan. Verify the actual DLL and startup profile. Give each case its own timeout, result and cleanup evidence. Match PID and start time when claiming a shared session.
3. For independent checks, start from known state. Release keys, input mode, focus, camera and HUD. Clear temporary actors, components, delegates, timers, captures, settings, profiles, pending async tasks and world state. Verify teardown and fresh world identity where required. If cleanup is uncertain, end the session and isolate remaining checks.
4. Run compatible writes together. Close the process completely. Reopen the matching private profile in a fresh process for successful writes only. Maintain one unique pair ID. Keep complementary evidence from both phases.
5. Use separate sessions for incompatible startup settings, rendering, foreground input or save ownership. Require real peers for network assertions and the exact package for packaged acceptance. Verify the actual renderer. A new map load cannot prove a process restart.

### First environmental extension

Continue the active [Hanami work](https://github.com/Kgray44/The-Unwritten-Lands/pull/153) and Verdant assignments at safe boundaries. Coordinate shared terrain, optical comparisons and asset ownership with the environmental art lead. Reuse grouped phase handoffs. Keep private art local and the owner preview intact. Select a focused compatible source contribution or a separately reviewed environmental baseline. Do not submit a whole stacked branch as a small delta.

| Check group | Evidence to collect on the admitted candidate |
| --- | --- |
| Terrain and water | Seeded geography, connectivity and route planning, bank continuity, cliff and rock placement, mesh grounding, water geometry and contact, collision and named sites |
| Living landscape | Cherry variants, grass and understory distribution, ecological suitability, forest floor, actual rooted instance counts, bound ground materials and visible coverage |
| Ordinary travel | Menu entry, traversal, camera, streaming boundaries, return and re-entry. Record unfinished routes and timeouts at the last confirmed action. |
| Appearance and cost | Matched lighting, wind, motion and water captures, exposure response, frame times, low percentiles, memory and visible defects such as repetitive ledges and bare slopes |

Use one compiled candidate across compatible checks. Hold baseline, seeds, camera transforms, render dimensions, resolution, renderer, exposure, settings and route constant unless explicitly varied. Identify cold and warm conditions. Preserve reference captures. Report placement correctness, visual quality, performance and KG's acceptance separately. If the Windward runner cannot admit a profile, retain the proven standalone route and describe what still needs an adapter.

Prioritize later adapters by real submissions. Examples include Kestrel with Living Air and Weatherglass, Compass with Wayfinder, Embodiment with Traverse, and Homestead with Ingenuity. Verify each pairing before grouping. No project gains coverage from being listed here.

## F10 · One object across systems

Use [one wet twig](../SHARED-PLAYTESTS.md#start-with-one-wet-twig) as the first continuous journey toward [The First Homestead](../Waypoints/01-The-First-Homestead.md). Declare the state carried across steps and its owner. Keep this journey separate from the independent pilot fixtures.

| Step | Observable proof |
| --- | --- |
| Find a tree and gather | Record source tree, twig ID, material, moisture and initial custody. |
| Store and choose | Confirm the stack count. Open the variants through ordinary inventory controls and explicitly choose that twig. |
| Craft | Observe the exact input being consumed once. Record the new item's own ID and provenance linking to the twig. Check remaining stock. |
| Carry and place | Follow the crafted object through transport, placement inside the structure and transfer of custody. Verify position, physical state and journal history. |
| Save and exit | Save to the isolated world. Record the durable identity and verify process exit. |
| Return | Reopen in a fresh process. Recover the same crafted item, ownership, placement and history. Check that the consumed twig has not reappeared. |

Never synthesize a missing intermediate state to finish the route. Record the first unavailable or failed action, skip dependent assertions and continue safe unrelated work. For a later shared mill outing, add real peer ownership and next-morning persistence evidence before claiming co-op success.

## Evidence and throughput

Keep per-attempt results discoverable by submission ID and exact revision. Include project, base and head, batch, combined SHA, build and binary fingerprint, engine target, case order, session and pair IDs, PID and start time, map, profile alias, seed, renderer, actual resolution, duration, expected and observed behavior, outcome, cleanup, evidence paths, failure and next action. Record absent measurements as unknown. Preserve earlier failures and interrupted observations.

Verify required case coverage against the frozen plan. Missing, duplicated, stale, out-of-order, unclean or wrong-process records cannot confer a pass. Check logs for errors even after a zero exit. Distinguish passing checks from an overall completed attempt. Report what KG can actually try, controls, first visible change and limitations.

| Measure | Calculation and interpretation |
| --- | --- |
| Throughput | Count submissions, compatible batches, contributions per batch, full and incremental builds, verified build reuses, launches and executed checks per launch. Separate retries and control cases. |
| Time | Record submission, eligibility, claim, build, startup, gameplay, recovery and completion times. Split collection, dependency waits and resource deferral. Report elapsed wall time separately from summed phase times. |
| Reliability | Report first-attempt passes over eligible completed first attempts, repeated failures over retried failures, isolation time, player interruptions and unverified or skipped cases with denominators. |
| Resources | Record peak RAM, VRAM when measurable, free storage before and after, temporary footprint and slow frames. Keep unavailable counters explicit. |
| Savings | Compare equivalent checks, coverage, build, route, machine settings and cache conditions. Subtract grouped time from separate time and divide by separate time for the percentage. Label estimates separately. |

The [pilot](../STATUS.md#foundry) saved 32.892 seconds across matched leased test phases. It did not measure compile savings. Prefer normal development evidence over repeated benchmarking. Report actual fixes, remaining defects and playable outcomes before operational statistics.
