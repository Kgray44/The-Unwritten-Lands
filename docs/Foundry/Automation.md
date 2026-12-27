# Foundry · Automatic queue and scheduling

[Overview](README.md) · [Submit today](Handoff.md) · [Control panel](Control-Panel.md) · [Qualification](Qualification.md) · [Acceptance tests](Acceptance.md)

**F05, F06 and F08 · Design approved for development · Genesis Core**

The current [submission tool](../../Tools/Foundry.py) persists a request. Core explicitly runs the batch and native commands. These requirements describe the worker to build. Until Core verifies and enables it on a host, follow the [operator procedure](Handoff.md#core-operator).

## The normal path

A contributor finishes a focused change, runs cheap checks and submits it once. A trusted, compatible change should reach a result without someone opening a chat, clicking Run or manually restarting a deferred job. KG can see why work is waiting and intervene at any point. An idle queue consumes no model turns and starts no Unreal process.

For example, two compatible fixes arrive for the inventory and crafting screens while KG is playing. Both get receipts immediately. When play ends, the worker waits through the configured grace period, checks resources and freezes one eligible batch. A third change arriving during compilation stays pending. If one feature fails, its owner receives the failed assertion while the other retains its verified results. A requested pause persists even if the game exits.

## F05 · One durable entry point

1. **Accept.** Preserve the existing submission ID, source checkout, full base and head, ordered dependencies, assets, test names, checks, expected result, route, compatibility, profile and rollback. Atomically publish the complete record before acknowledging it. Return the ID, revision, queue location and dispatch state even if the worker is offline.
2. **Wake.** Signal a single local coordinator after a committed write. Also wake on startup, an operator action, dependency or asset admission, a lease release, phase completion, player exit, relevant resource change or a bounded timer. Coalesce duplicate signals. Reconcile the durable queue on startup and after missed events. Avoid a busy loop, idle AI monitoring or an always-open editor.
3. **Validate.** Resolve the exact local Git objects again, check the repository and checkout against Core's trusted sources, verify authorship or other approved provenance, recompute paths and inspect the actual delta. Compare against a versioned policy. A repository URL, project name or self-reported passing check alone cannot confer trust.
4. **Route.** Resolve required test IDs through Core's approved [adapter registry](Qualification.md#adapter-contract). Treat all descriptions as data. Never execute submitted shell text. Review new build rules, scripts, plugins, build hooks, untrusted native code, executable test definitions and policy changes before automatic use. Compilation can execute code. Keep the worker implementation and authority outside the submitted candidate.
5. **Claim.** Persist an atomic conditional claim against the expected record generation. A second worker, delayed signal or repeated command must observe the existing claim. Use a unique attempt ID and a stable key covering source, baseline, configuration, assets and selected checks. Preserve distinct requests for different checks on the same code.
6. **Execute.** Apply [batch selection](#f06--batch-selection), prepare an isolated candidate, check the lease at each expensive step, build when necessary and run admitted checks. Use [F08 recovery](#f08--recovery-and-results) for unexpected exits. Write evidence and release resources even on failure. Reconsider the remaining queue immediately when useful.

Use a user-level process with explicit Start, Stop and Restart. Stop closes admission and settles the active operation safely. Restart first reconciles durable state. Integrate with the existing worker and registry locks. Do not create a second authority for heavy operations. No privileged service or machine-wide startup change is required. Document exactly how the chosen worker starts after sign-in or reboot and which steps need separate machine authorization. If it is offline, the panel must say so.

## F06 · Batch selection

**Selection order.** Resolve the dependency graph before applying priority. Detect cycles and identify the missing edge or conflicted file. A blocked item takes only its dependents out of consideration. Reevaluate waiting records when their prerequisites change. A result for an older SHA cannot satisfy a pin for a new one.

| Decision | Rule |
| --- | --- |
| Same candidate | Require a compatible Git baseline, clean application in dependency order, compatible shared interfaces, declared ownership, admitted assets, engine, target and configuration. Reject undeclared overlap. |
| Same process | Additionally match map or supported travel, renderer, startup flags, profile isolation, input, peer requirements, save pairing, resource budget and cleanup guarantees. A compatible build can serve several separate sessions. |
| Which goes first | Honor dependency order and operator holds. Among runnable items use explicit priority, age and fair turns between projects. Consider predicted duration and memory. Do not let a stream of short checks starve a long one. |
| When to close | Start a short collection window with the first ready item. Close on capacity, urgent eligibility, Run Now, the window deadline or the oldest eligible item's maximum wait. New arrivals cannot reset the oldest deadline. Dispatch a lone useful change. |
| If resources are busy | Preserve eligibility and accrued waiting time. Show the exact blocker and next wake condition. Never bypass a safety check because a deadline expired. |
| If a newer revision arrives | Supersede only an explicitly identified pending predecessor after verifying coverage of its work and resolving dependent pins. Retain history. Keep unique work and frozen batches intact. |

Make the collection interval, maximum eligible wait, maximum batch size, priority aging, grace period and retry policy configurable and visible. Record effective settings with each decision. Measure before tuning. The existing [batch tool](../../Tools/FoundryBatch.py) limits a batch to 12 pins and a contribution to 32 linear commits, 128 paths and 16 MiB of proposed file contents. Keep its file-type, asset and conflict checks. Choose lower limits when needed. Review larger stacks separately.

**Freeze once.** Record batch ID, known-good baseline with runner, ordered ID/SHA pairs, dependency graph, per-contribution rollback commits, combined revision, configuration, assets, test groups and order. Check what the batch tool actually accepted. A partial batch cannot inherit tests for excluded inputs. A change after freeze needs another candidate and evidence. Never restart a useful compile for a new arrival.

Use [FoundryNative](../../Tools/FoundryNative.py) in the clean isolated checkout. Reuse a build only with a matching combined revision and verified binary fingerprint plus matching build inputs. No compilation for documentation alone. For native changes prefer incremental compilation. Protect the installed launcher, working packages, real saves, KG's profiles and licensed content.

## Queue states

Keep scheduling, execution and evidence separate. The same batch can be completed with one failed check and two passes.

| State | Meaning and next transition |
| --- | --- |
| Pending | Intake is durable. Validate and classify before selection. |
| Ready | Prerequisites and policy pass. Select in a compatible batch. |
| Held | An operator has excluded the item. Release returns it to validation. |
| Blocked | A named dependency, trust decision, asset or correction is missing. Recheck on that change. |
| Deferred | The work is eligible but resources or mode prevent execution. Record the wake condition. |
| Active | A frozen batch owns the item. Show preparing, building, testing or recovering as the current phase. |
| Interrupted | An attempt stopped before evidence was complete. Reconcile before scheduling a linked attempt. |
| Cancelled or superseded | Retire from selection after safe cancellation or verified replacement. Retain reason and links. |
| Completed | All planned decisions are recorded. Show passed, failed, blocked, skipped or interrupted per case and compute required coverage separately. |

An attempt with a failed assertion stays failed even after a successful retry. A request to cancel is a pending command until acknowledged at a safe boundary. Track the next action and time spent in each state so Explain can identify the actual delay.

## Resource admission

Defer to [resource coordination](../17-RESOURCE-COORDINATION.md), [UnrealLease](../../Tools/UnrealLease.py) and the [package worker](../../Tools/Package.py). Check active games, human editors, asset writers, compilers, shader jobs, pending package reservations, CPU, RAM, GPU, VRAM, thermals where available and estimated peak storage on both drives. Keep the stricter existing reserves and four-slot policy. Report unavailable sensors honestly.

Recheck mode, holds, candidate identity and resources under the existing locks immediately before launch. Release locks while waiting. On player arrival close heavy admission, signal the private review to yield and protect writes until a safe boundary. Never terminate a player, human editor or unrelated process. Treat exit 75 as a deferral or interruption according to actual execution. Recheck after exit and grace, including other games and any manual restrictions. See [mode precedence](Control-Panel.md#mode-precedence).

## F08 · Recovery and results

Keep existing Pending, Active, Blocked, Results and Archive records readable. Add a versioned state journal or equivalent transactional store with monotonically increasing generations, command IDs, transitions, reasons, timestamps, owner identity, worker and child PID plus start time, lease reference, checkpoint and next wake condition. Record intent before irreversible transitions and reconcile the observed outcome afterward. Flush and atomically replace durable records. Keep failed attempts and successful evidence immutable.

| Observation | Required response |
| --- | --- |
| Worker crash, reboot or stale heartbeat | Compare process identity, lease, open handles, checkout, batch, logs and fingerprints. Reattach or observe a live owner. Reclaim only after verified release. Hold an ambiguous resource for Core and continue independent work. |
| Player interruption, timeout, resource loss or Unreal crash | Preserve completed records and mark inconclusive observations. Recheck the environment, clean isolated state and resume only the unverified work whose prerequisites still hold. Regenerate a paired write if the private save cannot be trusted. |
| Transient infrastructure failure | Use bounded, increasing backoff with a visible next retry and attempt ceiling. On exhaustion block with a reason. A lease refusal consumes no gameplay failure allowance. |
| Compilation error, reproducible crash or failed assertion | Stop identical retries. Isolate the smallest responsible set when useful, excluding its dependents. Preserve the original evidence and assign a new batch to a changed candidate. Require a corrective change or reasoned operator retry. |
| Missing asset, dependency, source, unsupported check or inconsistent evidence | Name the missing prerequisite and responsible owner. Reevaluate applicable events. A skipped case never satisfies a required check. |
| Partial writes or duplicate claims | Quarantine incomplete records, recover from the last committed generation and reconcile side effects before any redispatch. Never infer a pass from an orphan log. |

Publish [results](Qualification.md#evidence-and-throughput) indexed by submission ID and exact revision. Let contributors discover them at normal work checkpoints without polling or assuming a message was read. Route corrections under new IDs. The worker can test and report under Core's standing policy. Merge, release admission, packaging, publication, launcher changes and owner acceptance retain their existing separate authority.
