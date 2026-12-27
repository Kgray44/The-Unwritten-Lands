# Foundry · Development control panel

[Overview](README.md) · [Scheduling](Automation.md) · [Panel tests](Acceptance.md#control-panel-walkthrough) · [Current handoff](Handoff.md)

**F07 · Local dashboard installed · Dynamic controls and interactive acceptance remain open**

KG should be able to glance at the panel, see what is using Unreal, stop new work before a game and find out why a contribution is waiting. A working, lightweight, local visual panel and a command-line interface must both operate the same durable queue. F07 requires both. The labels below describe the full interface contract, not proof of every control. [#167](https://github.com/Kgray44/The-Unwritten-Lands/pull/167) merged managed-worker controls and one controlled AUTO verification; a local dashboard is installed. [Current qualification and limits](../returns/Development-20261227.md#development-infrastructure-foundry) distinguish installed controls, dynamic gate work, explicit Core authority and standing rollout.

## What KG sees

| Surface | Information and interaction |
| --- | --- |
| Persistent header | Worker online, offline or reconnecting, last confirmed update, selected mode, effective restrictions and reason. Keep Gaming Mode, Pause or Resume, Drain and Run Now within reach. Show Start, Stop and Restart under worker controls. |
| Running now | Active project and batch, included contributors, combined revision, build identity, phase, elapsed time, actual completed steps and next operation. Use an indeterminate indicator when progress is unknown. Label an ETA as an estimate and show its basis. |
| Machine | Existing Unreal lease owner, player or compiler activity, CPU, RAM, GPU, VRAM, available C and D storage, reservations and limiting resource. Show unavailable readings explicitly. |
| Queue | Filter by project, state, priority and age. Show the next eligible group, collection deadline, dependency count, holds, blocked and deferred work. Explain the ordering and highlight only issues needing attention. |
| Selected contribution | Exact base and head, files, dependencies and dependents, asset names, owner, required and optional checks, route, expected result, compatibility, rollback and chronological decision history. Show actions valid for this item. |
| Results and history | Batches, attempts, successes, failures, interruptions and skipped checks. Link individual evidence and the exact playable candidate, when verified, with controls and limitations. Separate private editor, packaged and owner-reviewed evidence. Include measured savings and comparison conditions. |

**Example display, illustrative only**

| Submission | State | What happens next |
| --- | --- | --- |
| Quartermaster · delivery receipt | Ready | Joins Artisan when the collection window closes |
| Artisan · stock browser | Ready | Shares the Windward build and recovery pair |
| Hanami · field coverage | Blocked | Core must admit the environmental profile and asset set |
| Compass · settings | Held | Awaiting operator release |

Selecting Hanami opens the missing profile and asset requirements. Prioritize changes its place once eligible. It cannot make missing assets appear. If KG starts a game, keep the queue visible, show when the worker has yielded and explain the exact resume condition.

## Mode precedence

Keep dispatch preference, temporary stops and machine restrictions separate. Persist them across panel close, worker restart and host restart. Display both requested and effective state. The strongest applicable restriction wins.

1. **Safety and ownership** always apply. Unknown ownership, an active player, unsafe resources or an incompatible lease prevent heavy admission.
2. **Gaming Mode** explicitly suppresses new Unreal launches, heavy compilation, shader campaigns, cooking, packaging and GPU tests through the shared admission policy. Allow safe intake and lightweight checks. An explicit Gaming Mode lasts until KG turns it off or its displayed release condition occurs. Never infer that explicit mode ended from one game exiting.
3. **Pause** prevents new heavy phases. **Drain** finishes the current approved batch if safe, then pauses. If there is no active batch, drain pauses immediately. Player priority can interrupt either. Resume restores the underlying dispatch preference.
4. **Manual** accepts, validates and organizes work. Only a one-batch operator request may dispatch it. **Automatic** is the intended normal preference once the worker is qualified and enabled. It processes eligible work and sleeps when idle.
5. **Full Development** restores the normal resource policy after explicit Gaming Mode. It does not clear Pause, Manual, individual holds, an active player restriction or an external reservation.

A detected player session imposes a temporary restriction in every mode. After the last game exits, wait the configured grace period and recheck resources and current controls. Automatic resumes eligible work by itself. Manual remains manual. If a game returns during grace, cancel that release timer.

## Control reference

Use identical action names, validation and outcomes in the panel and CLI. These are interface requirements. The [operator commands](Operator.md) describe implemented backend actions; visual parity and actual lifecycle/control outcomes remain independently qualified.

| Action | Effect and acknowledgment |
| --- | --- |
| Status | Read effective mode, worker identity, queue counts, active operation, next eligible action and blockers. |
| Start / Stop / Restart | Manage the user-level worker. Reconcile prior ownership before dispatch. Stop prevents new work while settling active writes. Closing the panel alone leaves the worker unchanged. |
| Auto / Manual | Change future dispatch preference. Do not interrupt an active operation or remove restrictions. |
| Pause / Resume | Stop at the next safe phase boundary or restore prior dispatch. Show any phase still finishing. |
| Drain | Finish only the current approved batch before pausing. Show which batch is draining. |
| Run Next | Request one next eligible batch under normal collection rules, then retain the previous preference. |
| Run Now | Close the current collection window and request one eligible batch immediately. Show the blocker if admission fails. Never override Pause, Gaming Mode, holds or safety gates. |
| Prioritize / Deprioritize | Adjust future selection and preview the effect. Respect dependencies, fairness and frozen work. |
| Hold / Release | Exclude a pending submission or remove that hold. Explain dependent effects. Recheck eligibility on release. |
| Cancel | Cancel pending work or request a safe stop of an active operation. Explain affected dependents and immutable batch boundaries before confirmation. Never kill another program or delete a commit. |
| Retry | Create a linked attempt after verifying prerequisites and explaining why a rerun is useful. Preserve the previous outcome. |
| Skip | Require a reason and permit only optional checks. Record the omitted coverage. |
| Inspect / Explain | Show evidence and inputs, or the precise admission rule, missing prerequisite, next trigger and who can resolve it. |
| History | Filter transitions, controls, evidence and resource events by project, submission, batch, revision or attempt. |
| Gaming Mode / Full Development | Set the resource policy independently of dispatch. Show any remaining restriction. |

Expose settings for queue timing, limits and retry policy with units, validation, current effective values and reset to verified defaults. Show how edits affect future batches. Reject unsupported or unsafe values.

## Trustworthy feedback

- A control request carries a unique command ID, target ID and observed state generation. The worker returns accepted, pending, applied or rejected with reason and time. Repeating it is idempotent. A stale client refreshes before applying a conflicting change.
- Distinguish **Cancellation requested** from **Cancelled**, **Yielding** from **Idle**, and **Saved locally** from **Running**. A failed write or unavailable worker cannot produce a success toast. Show the last known snapshot with a stale indicator during disconnection.
- Use a single local authority for reads and writes. Restrict control to the authorized local user. Validate every request in the backend. Do not expose a public listener, arbitrary shell input, private save contents or licensed asset bytes.
- Routine eligible work needs no confirmation. Ask only when an action has consequential effects, such as cancelling work with dependents. Display affected items, consequences and safe alternatives. No JSON editing or repeated prompts.
- Support keyboard navigation, visible focus, scalable text, high contrast, text alongside color, readable long identifiers and copying IDs and paths. Preserve the selected item during updates. Avoid foreground focus theft and intrusive notifications during play.
- Verify usable layouts at laptop scale and on the external display. Keep the panel responsive without a GPU-heavy scene or constant polling. Report actionable outcomes at natural checkpoints. Quiet operation is the default.
