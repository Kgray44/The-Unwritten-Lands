# Background packaging and four-build retention

## Combined releases · 19 December 2026

Core groups compatible ready additions before the native build and verifies the combined result before enqueue. Keep separate rollback boundaries and name each visible route in the receipt. Queue one coherent revision per batch and keep only the newest pending request. An unfinished experiment stays separate. All existing rotation, admission and player protections remain in force.

[Delivery workflow](08-DELIVERY.md) · [Resource policy](17-RESOURCE-COORDINATION.md) · [Core handoff](12-CONTINUOUS-DEVELOPMENT.md)

**Packaging serves the player.** Core queues each coherent, player-visible checkpoint immediately, then continues development. Fidelity and Optimization start from the same saved revision. Neither the lead chat nor its subagents wait, poll to completion or condition their next task on a cook, smoke test or publication.

This is a worker specification. No queue, executable, installed service or cleanup job is implied by this document.

[Project Foundry](Foundry/README.md) extends this workflow to shared development testing before release admission. A frozen candidate can serve several compatible checks. Keep separate evidence for cold starts, peers and the actual packaged route. [Submit a change to Core](Foundry/Handoff.md#submit-today).

[Automatic development batches](Foundry/Automation.md) are planned under the same worker and lease. Freeze inputs before build, reuse only verified matching binaries and queue late arrivals separately. Keep individual contribution history distinct from latest-only package requests. A development pass alone never enqueues a release, occupies a package slot or replaces the launcher. Honor [Gaming Mode](Foundry/Control-Panel.md#mode-precedence) at shared admission when implemented.

## Dispatch and snapshot

- Submit a durable request containing a monotonic request ID, full commit SHA, required asset and local dependency identities, engine version, target, configuration, map, slice summary, controls and known limitations. Store machine-specific data outside the public repo. Include changes returned by either reviewer when integrated and playable.
- Accept one active job and retain the **newest coherent pending request**. Deduplicate identical input identities. Record superseded requests in lightweight history. Never silently change the active snapshot. Finish an active cook unless unsafe. New work cannot starve the active job.
- Return a request ID after durable enqueue. If the worker is unavailable, record a pending request or explicit dispatch failure and keep editing. Never report an unstarted job as running. Read status opportunistically at natural checkpoints.
- Use one reusable, isolated snapshot workspace. Materialize the exact revision and required LFS objects, approved local assets, plugins and configuration. Verify the manifest before cooking. Keep inputs stable until the job exits. Isolate writable build directories from the active editor. Never cook directly from the moving checkout or use writable hard links to it.
- Missing inputs, mismatched assets and insufficient space defer only the job. Report a concrete recovery action. Run the [storage and resource preflight](17-RESOURCE-COORDINATION.md) before pruning anything.

## Four slots, including the candidate

Count **every retained packaged version plus any reserved, staging, smoke-test or failed-but-uncleared candidate** within the managed build area. Maximum four at every transition. Keep one package tree per occupied slot. No extra archived copy, temporary fifth build, shadow backup or second output root. Source, nonplayable intermediates and small logs consume disk budget separately.

1. Take the exclusive worker lock and reconcile the registry with disk. Validate job ownership and configured managed root, canonical paths, build markers, sequence IDs, active processes and launch leases. Reject links, junctions, unknown directories and unsafe paths. Never infer ownership or age from names or modification times alone.
2. Before generating another package, if four slots are occupied, choose the **oldest by publication sequence**. Check it is unambiguously managed, inactive, unleased and not the only verified working build. Coordinate launch and deletion with the same registry lock. If the oldest is running, locked or uncertain, defer the new package and retain the newest request. Never kill the game or delete a newer build to jump the queue.
3. Remove only that verified package directory, record its ID and confirm removal. If deletion fails or is partial, keep the slot occupied, report the issue and defer. Never touch player saves, settings, authored assets, source, unrelated folders or the only good build. Keep saves and preferences outside every slot, including for Development builds. Verify their location before allowing automatic rotation.
4. Reserve the free slot durably **before** writing package output. Build, cook and stage into that one slot using the matching engine tooling. Avoid an archive step that duplicates a runnable staging tree. Keep partial output invisible to the launcher. Resource reservations remain in force while heavy work is active.
5. Smoke-test the candidate from the complete folder when a test window is available. Check startup map, required assets, possession, basic input, stable ground and clean exit. Use a disposable test save isolated from player data. Record exactly what was observed. If testing is unavailable, leave it pending and keep the current launcher target.
6. On success, publish in place by atomically switching the registry's latest pointer to the verified slot. A launcher resolves that pointer and starts the executable with its complete content. Record revision, build number, feature summary, quality changes, controls, known limitations, smoke evidence and status. Announce the playable result separately from the earlier dispatch.
7. On failure, keep the previous latest pointer. Remove only this job's verified, inactive candidate. Preserve a short log and diagnosis. If a full rotation preceded failure, three builds may remain. Never restore a fifth copy. Avoid retry loops on unchanged failing input. Resume with corrected inputs or the newest pending revision.

## Recovery and example checks

Persist state changes so restart can reconcile reservations with actual output. Treat incomplete deletion, orphaned processes or unknown ownership as occupied until verified. Recheck process identity before reclaiming a stale lock. If the latest pointer is damaged, resolve a known verified surviving entry before enabling launch. Never guess at cleanup.

| Starting condition | Expected outcome |
|---|---|
| Verified 7, 8 and 9 | Reserve slot four for 10, keep 9 playable until 10 passes |
| Verified 7–10, request 11 | Retire 7 first, reserve 11, publish 8–11 after smoke |
| 7 is running with four occupied | Keep 7–10, leave 11 pending, Core continues |
| 11 fails after 7 was retired | Clean only 11, retain 8–10, latest remains 10 |
| 11 cooking when 12, 13 and 14 arrive | Finish 11 against its frozen inputs, next request is 14 |
| Crash mid-stage, unexpected path or missing registry | Reconcile conservatively, no additional slot or speculative deletion |
| Disk reserve threatened | Defer the job and report peak-space shortfall, no emergency cleanup of unrelated data |

Before enabling deletion, exercise these cases against disposable fixtures and dry-run the planned paths. Validate peak slot count, active-game protection, save isolation, failure recovery and launch pointer correctness. Keep build history compact after pruning. The worker owns these checks in the background.

## 2026-12-18 · Tangible playable progress

Add concise player-facing release metadata to the existing request/publication record when substantial changes are queued: ordinary route, actual inputs, expected experience, activation/dependencies, feature verification mode and evidence IDs. Announce the `WHAT YOU WILL NOTICE IN THE GAME` summary only for a genuinely published verified revision, with pending/editor-only features labeled. A smoke test does not certify the complete route. [Guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) does not change the four-slot limit, latest-good protection, worker/admission policy, coalescing, nonblocking dispatch or cleanup authorization; no extra builds for comparisons.

## 2026-12-18 · The First Expedition expansion (current scope)

Thirteen development chats still share a single Core-owned package worker, one active + newest pending and four slots; no new package path, heavy operation or deletion permission. Publish coherent independently verified integrated slices of new systems, not all thirteen together; preserve normal fallbacks and record new features' exact activation/dependencies. See [guide 43](43-EXPANSION-INTEGRATION.md) and guide 34; no extra package just for comparisons.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

One admitted package worker can finish while chats park; no live model monitoring, repeated unchanged cooks/smokes, duplicate package copies or unsafe interruption, keep existing four slots/staging and verified latest. Core starts another useful increment or parks, never waits actively.
