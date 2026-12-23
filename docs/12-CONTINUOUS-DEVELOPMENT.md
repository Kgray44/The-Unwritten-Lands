# Continuous playable development

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · Guide 35 extends the implementation roster without changing checkpoint reviews, shared admission or release custody.

[Project index](../README.md) · [Lead mission and subagent templates](18-REFINEMENT-MISSIONS.md) · [Package worker](16-BUILD-PIPELINE.md)

**One slice is the smallest change a player can experience and a reviewer can repeat.** “Walk up a ridge and see the tide line” is a slice. “Finish all water systems” is too large. A slice may improve an existing experience.

> **Forest iteration.** Under [79](79-FOREST-INTEGRATION.md), pair each frozen return with one decision, its consumer and the next safe comparison window. An independent improvement may advance during review. Record the restart trigger when access is the remaining dependency.

## One pass through the loop

1. **Core** chooses the experience and a short test route. Establish the smallest useful interface and ownership boundaries. Implement, save the assets, and try the change in Unreal. Record what actually worked. Keep the existing playable map available.
2. **Freeze the checkpoint.** Commit the intended changes and identify the exact source revision, asset versions, engine, profile, map and required local dependencies. Exclude unrelated edits. Reproduce the checkpoint on a stable input set. If inputs are missing, record the missing items and continue independent work.
3. **Dispatch immediately.** For every coherent change worth playing, submit the checkpoint to the [background packager](16-BUILD-PIPELINE.md). Delegate the same revision and route to the Fidelity and Optimization subagents at once, subject to actual agent capacity and resource ownership. No one needs the package to start. Core starts the next substantive authorized independent slice immediately if there is one; otherwise park under guide 44.
4. **Refine independently.** Fidelity returns the visual change and its measured or unknown cost. Optimization returns the bottleneck, comparison and quality impact. Both use focused commits based on the recorded checkpoint. Each may return a finding with no code if the evidence supports leaving the implementation alone.
5. **Integrate as results arrive.** Core checks each change against the latest development revision. Apply compatible changes individually. Resolve conflicting changes with their owners. Verify the combined effect, then offer the improved playable checkpoint again. A new feature can proceed while either review is open.

## Genesis Core orchestrates the refinement loop

Core is the sole integration and packaging authority and owns prioritization, package dispatch and integration communication. Twelve owner-authorized scoped implementation tracks may proceed independently under [guide 43](43-EXPANSION-INTEGRATION.md), building on [guide 22](22-PLAYER-EXPERIENCE-DELIVERY.md); the rules below concern the Core/Fidelity/Optimization refinement loop. Visual Fidelity and Optimization are bounded delegated tasks within its agent workflow, not independent user-managed sessions. The owner should never need to copy a checkpoint between chats or manually collect results.

At each slice, discover actual available Codex agent capabilities and dispatch the two internal assignments from [guide 18](18-REFINEMENT-MISSIONS.md). Prefer nonblocking dispatch and continue implementing. Keep a small durable ledger with slice ID, base SHA, role, task/agent identifier, ownership, state and result location. At natural checkpoints inspect available completions; do not block waiting on an agent or spin-poll. Process a completed result immediately when its files can be safely integrated. A result on an older slice must be compared with current head, not overwrite it. Reuse a live role agent when available and appropriate; otherwise spawn a fresh bounded task with the exact assignment, project instructions and baseline. Limit active refinement to one task per role by default, with newest applicable pending work and explicit carryover of unresolved findings. Do not recursively spawn uncontrolled subagents.

Git commits, isolated worktrees or approved local snapshots remain the source of truth for changes; agent messages alone are insufficient for binary assets. Use focused branches such as `fidelity/coast-003` and `optimization/coast-003` from the assigned base SHA, or equivalent safe isolation. Give each agent only the permitted writable paths, dependency identities and repeatable route. Never switch another live editor's branch or create unlimited full project copies. Shared local assets must be stable and licensed; no restricted art, private logs or machine-specific paths in public GitHub. Core verifies returned changes and owns final integration.

If the installed Codex environment lacks nonblocking subagent dispatch, agent returns, or safe isolated editing, record the limitation. Queue only still-useful bounded assignments and continue an actionable independent slice if present; otherwise park; run bounded fidelity and optimization passes in Core when feasible or delegate when capacity becomes available. Do not claim parallel execution that did not occur, and do not require manual relay through separate conversations. Packaging remains a separate local background worker; its availability is independent of subagent availability.

### Assignment template

```yaml
slice: coast-003
base: "<full commit SHA>"
experience: "From the spruce gap, descend to the cove and turn back."
replay: "DevCoast | synthetic seed 31 | profile revision 2 | late afternoon | Balanced"
preserve: "dry spawn, silhouette of the point, both views, shoreline collision"
core_owns: ["integration map", "world descriptor", "package dispatch"]
fidelity_owns: ["coast material instance", "shoreline visual test map"]
optimization_owns: ["coast mesh generation source", "profiling harness"]
questions: ["Does foam stay attached to the shore?", "Which step stalls on approach?"]
package_request: "<request ID or explicit dispatch issue>"
```

### Return template

```yaml
slice: coast-003
role: "<fidelity, optimization, embodiment or wayfinder>"
base: "<same full SHA>"
changes: ["<ordered commit SHAs or no-change finding>"]
touched: ["<paths, including any changed binary or dependency>"]
result: "<observable change, comparison, cost and uncertainty>"
evidence: ["<route, settings, capture or trace ID, test status>"]
risks: ["<unverified cases, conflicts, visual or performance tradeoffs>"]
rollback: "<revert the focused commit or restore the named profile>"
```

## Ownership and integration

| Area | Default owner | Coordination rule |
|---|---|---|
| Project, game configuration, shared interfaces, default map and gameplay | Core | Agree on inputs and outputs before changing a shared contract |
| Materials, lighting profiles, motion, audio treatment and dedicated art scenes | Fidelity | Use editable instances and isolated test maps |
| Profiling, algorithms, hot paths and resource lifetime | Optimization | Preserve appearance, generator identity and networking semantics |
| Character-specific source/assets and tests | Embodiment | Core approves shared pawn/controller/input integration |
| Native UI-specific source/assets and tests | Wayfinder | Core approves shared HUD/controller/settings integration |
| Shared Blueprint, material graph, level, external actor or other binary | One named writer at a time | Second role proposes parameters or a focused change after release |

The person editing in Unreal has priority. Check for unsaved editor changes and locks. Never silently overwrite authored work, auto-resolve binary conflicts, or use another branch's entire project as a replacement. For a collision, retain the latest authored asset and reapply the intended edit in the Editor under one writer. If the base has drifted, compare the base, returned change and current head. Request a refreshed pass only for affected work.

For example, while Fidelity edits the cove and Optimization reduces mesh allocations, Core adds Continue. Integrate the mesh change first if ready. Retest the shore, spawn, both cameras and Continue. When the material arrives, recheck frame time in the combined scene. Separate improvements can cancel each other out. If one fails, isolate or revert that change and carry the evidence forward. Keep Continue.

## Progress without false completion

Track functionality, fidelity and performance separately. For each, use **open**, **in progress**, **returned**, **integrated**, **verified** or **deferred with reason**. Record the revision and evidence behind verification. Record package and multiplayer results separately using [delivery evidence](08-DELIVERY.md). A submitted request proves only dispatch. Owner-accepted solo play permits progress with multiplayer coverage clearly marked.

Every slice gets both reviews. Roll superseded reviews into the newest applicable revision with explicit carryover of open findings. Never discard a regression because the original package aged out. Idle reviewer capacity goes to the oldest unresolved player-visible issue. Keep the queue small enough to understand without building a new orchestration product.

## 2026-12-18 · Tangible playable progress

Extend each existing assignment/return rather than creating a separate reporting system: name the expected player-visible (or invisible-but-player-relevant) improvement, normal route, actual controls/activation and relevant Five Faces; return implementation maturity, actual evidence mode/coverage, observed before/after, costs and remaining limits. Core integrates compatible verified work and reports `WHAT YOU WILL NOTICE IN THE GAME` with exact revision/build and ordinary launcher state, per [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). An isolated success is not a player-facing completion. No waiting on all reviews or redundant reporting; unavailable evidence stays explicit. Retain latest verified package and continue independent slices.

## 2026-12-18 · The First Expedition expansion (current scope)

Core coordinates thirteen owner chats under [The First Expedition](35-FIRST-EXPEDITION.md) and [shared expansion contracts](43-EXPANSION-INTEGRATION.md); only Core integrates/publishes, no duplicate review or parallel authority. Extend existing assignment/return records with contract version, ownership, per-slice dependency/activation and test mode, no separate orchestrator. Keep heavy resources shared, continue offline/source work where blocked. Promote compatibility and ordinary play proof incrementally.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

Add ACTIVE / READY FOR INTEGRATION / BLOCKED / PARKED / COMPLETE (UNKNOWN if unverified) to the existing compact ledger, separating maturity/integration from execution. End bounded tasks after coherent handoff, safe release of leases and no actionable work; Core prioritizes ready returns and only resumes on an actual dependency/defect/integration result or authorized new increment. Existing nonblocking packaging is not a reason for a chat to remain active.
