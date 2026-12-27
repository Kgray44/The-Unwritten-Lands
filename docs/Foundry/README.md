# Project Foundry · Shared builds and Unreal sessions

**27 December 2026 · F01–F04 local pilot · F05–F08 controlled AUTO qualification · F09–F10 expansion · Owner: Genesis Core**

[Project tracker](../PROJECTS.md#foundations) · [Submit a contribution](Handoff.md) · [Build pipeline](../16-BUILD-PIPELINE.md) · [Resource coordination](../17-RESOURCE-COORDINATION.md) · [Shared playtests](../SHARED-PLAYTESTS.md)

Combine compatible changes from several projects into one playable revision. Build it once, open Unreal once for each compatible group of checks and give each contributor a result they can reproduce.

**Use today.** [Submit your commit](Handoff.md#submit-today) for explicit processing. Three independently committed probe adapters combined in a local trial. The first session exposed a Slate text layout error while browsing material history. A second batch added the existing Wayfinder column correction and built incrementally. All three checks then passed, including recovery in a fresh process and a repeat in reverse order after a deliberate failure. [Native trial notes](../STATUS.md#foundry).

## What happens after submission

**Today** · [PR #164](https://github.com/Kgray44/The-Unwritten-Lands/pull/164) supplies the queue, batch builder, Windward runner and per-submission results. The original pilot used explicit processing. [#167](https://github.com/Kgray44/The-Unwritten-Lands/pull/167) merges managed automation and queue controls: 116 portable tests and one controlled native AUTO Write/fresh Read passed with no duplicate execution. The prior pilot was restored. Standing AUTO requires configured trusted scope and actual host rollout; a pending file alone is not launch authority.

**Target** · A trusted contribution should progress from a single submission to evidence automatically. KG can observe, pause, hold, prioritize or cancel from a lightweight development control panel. The visual interface is required alongside the CLI. The worker must yield to play and resume eligible work without requiring an active chat.

| Phase | Planned delivery | What proves it |
| --- | --- | --- |
| F05 | [Automatic intake and dispatch](Automation.md) | A trusted submission reaches a result once without a manual dispatch. |
| F06 | [Intelligent batching](Automation.md#f06--batch-selection) | Compatible work shares a build. Late arrivals, conflicts and dependencies remain correctly ordered. |
| F07 | [Development control panel](Control-Panel.md) | KG operates the live queue visually. CLI and panel agree through pause, play, cancellation and restart. |
| F08 | [Recovery and evidence distribution](Automation.md#f08--recovery-and-results) | Interrupted work reconciles safely and the contributor finds the right result by ID and revision. |
| F09 | [Expanded native coverage](Qualification.md) | A real additional adapter proves isolation and reports unsupported coverage honestly. Prioritize active Hanami and Verdant needs. |
| F10 | [Continuous integrated journeys](Qualification.md#f10--one-object-across-systems) | One identifiable object moves across gameplay systems and survives a real restart. |

Use the [commissioning sequence and 25 queue tests](Acceptance.md) before enabling routine automation. Keep existing development moving through the current handoff. The controlled worker proof does not install a standing host service. A local dashboard is installed; dynamic gate/interactive acceptance remain separate.

## Local automation candidate (F05–F08)

The [implementation candidate](Automation.md#current-implementation-candidate-source-only-evidence) and [operator CLI](Operator.md) extend the F01–F04 native pilot. This was the historical source-only stage. The subsequent [controlled native qualification](../returns/Development-20261227.md#development-infrastructure-foundry) is positive; standing operation and attended panel acceptance are not established by the one-use test.

## First useful delivery

| Phase | Deliverable | Evidence required |
| --- | --- | --- |
| F01 | Shared intake | Two contributors submit independently. Core can claim each item once, reject a duplicate and explain a blocked submission. Publish the tested path and instructions immediately. |
| F02 | Combined build | Combine at least two projects on a known-good base in an isolated worktree. Record the exact candidate and one incremental build. Open both features through ordinary controls and document how to undo each change. |
| F03 | Shared Unreal session | Run at least three real gameplay checks across two or more projects in one game process. Prove independent cases still pass in a different order. |
| F04 | Results and recovery | Save a result per case. Inject a controlled failure, block its dependents and demonstrate a clean unrelated check. Preserve completed results across interruption and compare elapsed time with equivalent separate runs. |

## Try the development build

Run the [play command](Handoff.md#core-operator) for the installed batch. In solo Windward, press F10 after entering the world. Choose **Field inventory** or **Field crafting** to work with individual materials and a physical bench. Under **Settings → Developer**, open **Material history workshop** or **Quartermaster delivery bank**. On level dry ground, use E to move the crate, build the rail, hang the coil and store the fitting. Practice data stays in the development profile.

## How a batch works

```mermaid
flowchart TD
    A["Feature handoffs"] --> B["Core checks compatibility"]
    B --> C["Freeze compatible revisions"]
    B --> D["Return blocked items with reasons"]
    C --> E["Build the combined candidate once"]
    E --> F["Run compatible checks in one session"]
    E --> G["Run isolated checks as needed"]
    F --> H["Record results by project"]
    G --> H
    H --> I["Core reviews the exact candidate"]
```

1. **Select.** Verify each base and head, required commits, shared files, asset availability, map, startup flags, profile, input mode and available resources. Resolve overlapping ownership with the contributors. Take a smaller compatible group when one item is blocked.
2. **Freeze.** Record a batch ID, ordered inputs, combined commit, configuration, build identity, case order and rollback boundaries. Keep later work for the next batch. A changed candidate needs its own evidence.
3. **Run.** Core uses the [existing Unreal lease](../../Tools/UnrealLease.py) and a private test profile. Give the player priority. Yield at a safe boundary, protect writes and keep the real save, launcher and working builds intact.
4. **Return.** Give each contributor the [case results](Handoff.md#read-results). If the combined build fails, isolate the smallest conflicting set. Mark unrun checks explicitly. Continue independent work under [guide 44](../44-PRODUCTIVE-EXECUTION.md).

Core remains the sole integration and publication owner. A test batch does not authorize merging, publishing, changing the normal launcher or allocating an extra package slot. Keep the [four-slot retention policy](../16-BUILD-PIPELINE.md#four-slots-including-the-candidate) and existing release checks.

## Which checks can share a process?

| Situation | Run it this way |
| --- | --- |
| Independent feature checks | Set up a known state, exercise the feature, verify the result, then restore and check the baseline. Reload the test map if needed. |
| A continuous journey | Carry only declared state between steps. For example, collect a branch, make a paddle and use that exact paddle. Skip dependent assertions if an earlier step failed. |
| Cold restart and recovery | Group compatible writes in process A. Close it fully. Start process B with the matching isolated profile and verify every read separately. A map reload cannot establish persistence across process exit. |
| Startup renderer changes, incompatible profiles or foreground input | Separate incompatible groups. Record the active renderer and actual input context for each run. |
| Multiplayer or packaged acceptance | Use real peers for network claims and the exact package for release claims. Keep owner review separate from automated results. |

## First native pilot

The pilot uses the material journal, Quartermaster bank and Artisan basket. Kestrel remains standalone. Keep resume cases for the cold restart pair. A later linked outing can follow [one wet twig](../SHARED-PLAYTESTS.md#start-with-one-wet-twig) through crafting and recovery.

[PracticeQualification.py](../../Tools/PracticeQualification.py) starts a child process per probe. [BookRoute.py](../../Tools/BookRoute.py) already sequences actions within one launch. The [Hanami grouped phases](https://github.com/Kgray44/The-Unwritten-Lands/pull/153) are a branch example. Reuse the sequencing idea without depending on private art.

In the Development Editor, adapted [material](../../Source/UnwrittenLands/UI/WayfinderMaterialPractice.cpp), [Quartermaster](../../Source/UnwrittenLands/Quartermaster/QuartermasterPackageProbe.cpp) and [Artisan](../../Source/UnwrittenLands/Artisan/ArtisanBasketPackageProbe.cpp) probes return a result to the runner in grouped mode. Preserve standalone exits and player-priority cancellation. Give every case a deadline and its own assertions. Restore held keys, focus, camera, actors, timers, delegates, temporary settings and test files. If cleanup cannot be verified, stop that session and isolate the remaining cases.

Measure launches, build time, elapsed test time, slow frames and memory growth under the same revision, settings, route and assertions. Report cold and warm runs separately. A faster run that skipped a check cannot establish a speedup.
