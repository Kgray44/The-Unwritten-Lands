# Resource coordination on one development machine

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · Use the existing Unreal lease for landscape, journey, identity, wildlife, homestead, ingenuity and driftwood. A role name grants no additional renderer, build or cook capacity.

[Packaging](16-BUILD-PIPELINE.md) · [Profiling](14-PERFORMANCE.md) · [Asset ownership](12-CONTINUOUS-DEVELOPMENT.md)

The player has first use of the machine. Interactive editing comes next. Dispatch background work immediately and schedule heavy steps around actual capacity. An unavailable resource blocks only the operation that needs it.

The [parallel player-experience tracks](22-PLAYER-EXPERIENCE-DELIVERY.md) share these same host-local resources, not separate budgets or packaging workers. Character and UI source/asset ownership is independent of heavy-operation admission. Coordinate through Core; never create duplicate workers or bypass existing leases.

The [Optimization Campaign](24-OPTIMIZATION-CAMPAIGN.md) shares this same admission and resource domain. O06 may propose extensions to the existing lease/launcher/worker, not an independent lock. Treat video memory exhaustion during overlapping renderers as contaminated evidence. Check managed and unmanaged launches, yield an active automated review at a safe boundary on player arrival, and honor current handoff grace. Never terminate player or human editor. Measure OS-reported GPU budget and memory where available; unavailable counters are explicit. Core owns shared changes and publication.

## Work that can overlap

| Work | Scheduling rule | Alternative if busy |
|---|---|---|
| Source, math, planning and evidence review | Concurrent on disjoint paths | Prepare the next assignment or test fixture |
| Native editor and asset writes | One writer per binary asset, including human edits | Use an isolated test map or propose parameter changes |
| Build, shaders, collision generation and cook | One heavy job by default, bound worker count and memory | Continue lightweight editing and inspect prior traces |
| Packaging | One active job, one replaceable pending request | Keep dispatching new playable revisions |
| Visible smoke test or GPU capture | One coordinated foreground test window | Keep staged result pending and review evidence |
| Performance comparison | Quiet matched window, no competing cook, renderer or heavy compile | Run a preliminary diagnostic and mark interference |
| Player launches a retained package | Highest priority, protect its files and interactive performance | Yield new heavy work and defer disruptive tests |

## Hand off a scarce resource

For [Foundry](Foundry/README.md) batches, Core schedules compatible checks within one admitted session. A [submission](Foundry/Handoff.md) uses no renderer capacity and creates no new lease. Yield the session safely on player arrival and preserve completed results.

The planned [queue worker](Foundry/Automation.md#resource-admission) rechecks resources under the existing locks before each heavy phase. Release them while deferred. Player exit triggers a grace period and fresh admission. It cannot clear explicit Gaming Mode, a pause, Manual dispatch or a hold. The [panel](Foundry/Control-Panel.md) shows owner, limiting resource, safe yield and the next trigger. No new independent heavy-operation authority.

Use a host-local record for each exclusive operation. Track resource, owner role, job ID, revision, process identity and start time, heartbeat, expiry and release outcome. Acquire atomically. Renew automatically while the owner is active. Release on completion or cancellation. A missed heartbeat alone does not prove a process stopped. Reconcile against the actual process and open handles before reassigning. When uncertain, hold only that resource. Avoid holding unrelated locks while waiting for a test window.

A launcher and packager share protection for each package slot. Check for launches outside the managed launcher as well. If a game starts during a cook, cap contention or yield at a safe phase boundary. Do not terminate the player's game, close a human editor, steal focus or interrupt a file write. Do not begin another heavy operation until contention subsides.

## Storage preflight

Apply the owner's current per-volume floor, at least **30 GiB** or any stricter existing reserve. Inspect all affected volumes, including the system temp/cache volume and the destination. For each, calculate

```text
usable headroom = free space now − required reserve − outstanding unspent reservations
new peak demand = additional snapshot bytes + cache growth + cook intermediates
                + single staged package + temporary files + uncertainty margin
```

Estimate from prior high-water marks, current content size and planned output. Account for a shared volume only once. Count bytes already written in actual free space. Never rely on speculative cleanup to make an unsafe job fit. When capacity depends on normal rotation, preflight with the verified oldest slot's reclaimable size, then remeasure after authorized rotation before writing. Unknown size or shortfall calls for a smaller bounded operation or deferral with the missing amount recorded.

Use one engine installation, one primary editor checkout and a reusable build input area. Prefer shared read-only asset storage where supported. Bound worktrees, trace files, logs, caches and preview outputs. Do not clone every asset set for every delegated agent. Restrict automated removal to verified managed package slots and the worker's own disposable output under the [four-slot policy](16-BUILD-PIPELINE.md).

## Measurement windows

Record the route, timestamps, power mode, background jobs, available CPU/GPU time, RAM, VRAM and disk headroom where observable. If the user starts playing or another workload contaminates a run, relinquish the window and repeat later. An editor trace can still identify expensive scopes. Keep contaminated results out of claims about frame-rate improvements.

Schedule short, bounded opportunities for both tests and packaging so neither monopolizes the device. After a long cook, verify a stable run state before capturing comparisons. Continue improving a substantive authorized next slice while the worker processes its queue if one is actionable; otherwise park without monitoring (guide 44).

## 2026-12-18 · Tangible playable progress

Owner-facing playtest captures and matched benchmarks use the same shared foreground/measurement admission. Prefer short deterministic routes, reuse valid bounded evidence, avoid additional renderer or full package copies, and keep photo/video capture separate from clean timings. Never interrupt owner play to complete an evidence matrix; mark blocked cases NOT RUN and continue source/offline work. No new leases, storage exceptions or desktop authority are implied by [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Seven new tracks share the very same primary checkout/install, host-local leases, player priority, >=30 GiB/stricter floor and four-slot budget. Parallel authorization means concurrent safe independent tasks, not thirteen heavy compilers/renderers. Reserve for actual peak, serialize/native exclusivity where needed, use bounded fixtures/asset preview and no duplicate large dependencies. Defer only blocked operation; no new deletion or desktop authority. See [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

Apply guide 44 in addition to machine leases/storage/desktop rules. Release safely held scarce leases on parking, retain branch/evidence/owner edits and do not terminate other processes or delete worktrees; continue only distinct valuable work if available. Classify observed status, not inferred from lease or branch. Model/reasoning use is also a finite resource.

## 2026-12-19 · The Living Wilderness

Use the existing lease for all seven [Verdant roles](58-VERDANT-II-INTEGRATION.md). Core verifies the named asset writer, project, branch, paths and safe handoff before native work. While one writer holds the lease, others can advance distinct independent work under guide 44. Preserve player priority, storage reserves and managed package limits.
