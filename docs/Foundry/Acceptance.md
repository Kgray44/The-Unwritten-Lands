# Foundry · Acceptance tests and rollout

[Overview](README.md) · [Automatic queue](Automation.md) · [Control panel](Control-Panel.md) · [Native qualification](Qualification.md)

**Planned tests, not a record of passes.** Keep the [F01–F04 pilot](../STATUS.md#foundry) reproducible. Record each new result by revision and host. Track design, implementation, portable validation, native verification and operator acceptance separately.

## Commissioning order

1. Keep explicit Core processing available. Run the new scheduler against a disposable queue, controlled clock and simulated lease. Include mismatched inputs and interrupted writes. Do not consume real pending requests in fixtures.
2. Compare proposed batches with reviewed decisions without launching Unreal. Examine exclusions, ordering, starvation, ownership and trust. Fix incorrect admissions before enabling dispatch.
3. Admit a small trusted development batch. Demonstrate automatic intake through evidence return on a real host with no per-step approval. Validate safe deferral and resume under the existing lease. Show the controls on the same live queue.
4. Enable Automatic as the normal preference for qualified work on that host. Keep unsupported profiles separate. Add adapters incrementally from real handoffs. Do not delay independent development while a new profile is unavailable.
5. If recovery or admission becomes uncertain, pause dispatch, settle active writes, preserve all IDs and reconcile owners. Stop the worker before returning control to the [explicit operator](Handoff.md#core-operator). Retain evidence and rollback commits. Resume after verifying the affected gate.

## Queue acceptance matrix

Use lightweight tests for scheduling and faults. Repeat representative dispatch, recovery, panel and process-isolation checks on the admitted host. Record the fixture, expected and observed transitions, IDs, evidence and unresolved limitations for every row.

| ID | Exercise | Required observation |
| --- | --- | --- |
| Q01 | Submit a trusted eligible change | One receipt, one automatic dispatch and retrievable result without a manual Run action |
| Q02 | Submit compatible independent changes | One frozen candidate and build, grouped checks when safe, distinct rollback and results |
| Q03 | Submit while compiling | Active manifest and DLL inputs stay unchanged, later request remains queued |
| Q04 | Mix incompatible profiles or overlapping edits | Separate compatible groups, precise exclusion reason and no loss of independent work |
| Q05 | Omit a prerequisite or introduce a cycle | Only the affected chain blocks, with the exact missing edge or cycle |
| Q06 | Admit the exact missing dependency | Waiting work is rechecked automatically, wrong SHA remains ineligible |
| Q07 | Repeat a wake signal or race two workers | One durable claim and no duplicate build or test |
| Q08 | Supersede a pending revision | Preserve unique changes, history and pinned dependents. Never rewrite a frozen batch. |
| Q09 | Use Manual and Run Next | No spontaneous launch, exactly one authorized batch, still Manual afterward |
| Q10 | Pause, resume and drain | Pause stops new phases, resume restores preference, drain finishes only the current batch |
| Q11 | Change priority during sustained arrivals | Eligible order changes, dependencies remain ordered and older work receives a turn |
| Q12 | Hold and release | Held item survives restarts and Run Now, release requires fresh admission |
| Q13 | Cancel pending and active work | Acknowledge request separately from completion. Protect writes and report dependent effects. |
| Q14 | Enable explicit Gaming Mode | Shared admission blocks heavy work, including cooking and packaging, after game exit and worker restart |
| Q15 | Start a game during a private run | Yield safely, release resources, preserve prior evidence and leave the player untouched |
| Q16 | Restore resources or exit the last game | Observe grace and fresh checks. Resume only if still eligible. A returning player prevents dispatch. |
| Q17 | Restart worker or simulate reboot mid-claim | Reconcile PID and start time, lease and artifacts. Preserve queue and modes without double execution. |
| Q18 | Repeat a deterministic compiler failure | Stop identical retries, isolate the cause and allow unaffected work |
| Q19 | Interrupt an operation or exhaust retry limits | Bound transient retries, verify the checkpoint and surface the next recovery action |
| Q20 | Fail one case deliberately | Preserve unrelated passes, skip dependent assertions and verify cleanup before continuing |
| Q21 | Substitute a stale SHA, DLL or process log | Reject mismatched evidence. Correct records resolve by immutable submission and attempt. |
| Q22 | Request an unknown case or omit a required result | No false pass even when the process returns zero |
| Q23 | Submit untrusted build logic or request publication | Route for review. No arbitrary execution, merge, launcher replacement or release. |
| Q24 | Leave the queue idle | Measure idle CPU, memory and wakeups. No continuous polling, model turns or Unreal launches. |
| Q25 | Submit concurrently and interrupt a record write | All acknowledged records survive exactly once. Partial records cannot dispatch. |

## Control panel walkthrough

F07 requires a working local visual interface connected to the real queue. A command-line demonstration or static mockup alone is insufficient.

- Open the panel on an empty queue, submit two compatible changes from separate checkouts and observe them without refreshing. Compare IDs, priority, worker state and blocker explanations with the CLI.
- Hold one item, reprioritize the other and use Run Now. Inspect the frozen batch, real progress, resource owner and next action. Release the held item and verify it cannot enter the frozen batch.
- Exercise Pause, Drain, Manual, Automatic, Gaming Mode and Full Development. Verify the displayed effective mode after an external game exits. Confirm no mode overrides a lease or safety check.
- Request cancellation during a safe fixture, inspect its acknowledgment, retry a transient failure, skip an optional test with a reason and inspect both attempts in History.
- Disconnect and reconnect the panel. Restart the worker, submit while offline and replay a stale command. Verify durable state, visible staleness, rejection of conflicting commands and no false confirmation.
- Navigate by keyboard at laptop and external-display scales. Check long IDs, accessible status text, visible focus, readable errors and no focus stealing during play. Retain screenshots and command receipts without personal data.

## Native expansion checks

**F09** requires the first additional real adapter to prove both standalone behavior and its admitted group. Verify the same binary where compatible, reverse independent case order, force a controlled failure and test teardown. For Hanami, include comparable environmental captures, traversal and frame data. Report unresolved visual defects.

**F10** requires one real [continuous journey](Qualification.md#f10--one-object-across-systems) with recorded identities and a genuine restart. Break an intermediate step in a fixture and demonstrate dependent checks cannot pass. Record missing gameplay as a gap. A group of unrelated passing probes cannot satisfy this milestone.

Publish the tested worker version, supported profiles, operating controls, rollback path and outstanding issues in the handoff when they actually exist. Update the [tracker](../PROJECTS.md#foundations) and [delivery log](../STATUS.md#foundry) only from verified progress.
