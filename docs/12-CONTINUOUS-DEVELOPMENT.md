# Continuous playable development

[Project index](../README.md) · [Three chat prompts](18-REFINEMENT-MISSIONS.md) · [Package worker](16-BUILD-PIPELINE.md)

**One slice is the smallest change a player can experience and a reviewer can repeat.** “Walk up a ridge and see the tide line” is a slice. “Finish all water systems” is too large. A slice may improve an existing experience.

## One pass through the loop

1. **Core** chooses the experience and a short test route. Establish the smallest useful interface and ownership boundaries. Implement, save the assets, and try the change in Unreal. Record what actually worked. Keep the existing playable map available.
2. **Freeze the checkpoint.** Commit the intended changes and identify the exact source revision, asset versions, engine, profile, map and required local dependencies. Exclude unrelated edits. Reproduce the checkpoint on a stable input set. If inputs are missing, record the missing items and continue independent work.
3. **Dispatch immediately.** For every coherent change worth playing, submit the checkpoint to the [background packager](16-BUILD-PIPELINE.md). Hand the same revision and route to Fidelity and Optimization at once. No one needs the package to start. Core starts the next slice immediately.
4. **Refine independently.** Fidelity returns the visual change and its measured or unknown cost. Optimization returns the bottleneck, comparison and quality impact. Both use focused commits based on the recorded checkpoint. Each may return a finding with no code if the evidence supports leaving the implementation alone.
5. **Integrate as results arrive.** Core checks each change against the latest development revision. Apply compatible changes individually. Resolve conflicting changes with their owners. Verify the combined effect, then offer the improved playable checkpoint again. A new feature can proceed while either review is open.

## How the three chats exchange work

Use a shared Git remote accessible to the chats. Core publishes a checkpoint commit and a short assignment in a follow-up commit on a coordination branch such as `coord/coast-003`. Keep the base SHA inside the assignment. Reviewers branch from the **base SHA**, for example `fidelity/coast-003` and `optimization/coast-003`. Each places its result in its own branch with a short report in the commit message or a sibling report file. Core records the disposition on the coordination branch. Use the existing repository workflow for publishing. Never include private logs, local paths, secret seeds from real saves or restricted art.

If all three chats share a host, separate per-role files in an agreed local handoff directory outside Content are also fine. Use one writer per record and atomic replacement. Share committed changes by SHA. Keep private captures locally with stable IDs. Do not switch the branch of another live editor. A shared record makes work discoverable. It cannot start or wake another chat. At startup and at each checkpoint, active chats check for new assignments and results. With one active chat, carry the outstanding records forward and handle independent passes when practical. Never wait for an acknowledgement.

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
role: "<fidelity or optimization>"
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
| Shared Blueprint, material graph, level, external actor or other binary | One named writer at a time | Second role proposes parameters or a focused change after release |

The person editing in Unreal has priority. Check for unsaved editor changes and locks. Never silently overwrite authored work, auto-resolve binary conflicts, or use another branch's entire project as a replacement. For a collision, retain the latest authored asset and reapply the intended edit in the Editor under one writer. If the base has drifted, compare the base, returned change and current head. Request a refreshed pass only for affected work.

For example, while Fidelity edits the cove and Optimization reduces mesh allocations, Core adds Continue. Integrate the mesh change first if ready. Retest the shore, spawn, both cameras and Continue. When the material arrives, recheck frame time in the combined scene. Separate improvements can cancel each other out. If one fails, isolate or revert that change and carry the evidence forward. Keep Continue.

## Progress without false completion

Track functionality, fidelity and performance separately. For each, use **open**, **in progress**, **returned**, **integrated**, **verified** or **deferred with reason**. Record the revision and evidence behind verification. Record package and multiplayer results separately using [delivery evidence](08-DELIVERY.md). A submitted request proves only dispatch. Owner-accepted solo play permits progress with multiplayer coverage clearly marked.

Every slice gets both reviews. Roll superseded reviews into the newest applicable revision with explicit carryover of open findings. Never discard a regression because the original package aged out. Idle reviewer capacity goes to the oldest unresolved player-visible issue. Keep the queue small enough to understand without building a new orchestration product.
