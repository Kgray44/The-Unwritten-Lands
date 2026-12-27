# Foundry · Automatic queue and scheduling

[Overview](README.md) · [Submit today](Handoff.md) · [Control panel](Control-Panel.md) · [Qualification](Qualification.md) · [Acceptance tests](Acceptance.md)

**F05, F06 and F08 · managed source merged; controlled AUTO qualified · Genesis Core**

The [submission tool](../../Tools/Foundry.py) persists a request. [#167](https://github.com/Kgray44/The-Unwritten-Lands/pull/167) merged managed scheduling and one controlled actual AUTO qualification. The requirements below still govern standing policy and rollout; until Core verifies and enables a host, follow the [operator procedure](Handoff.md#core-operator).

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


---

## Historical implementation candidate (source-only evidence)

**Later actual result:** [27 December checkpoint](../returns/Development-20261227.md#development-infrastructure-foundry) records 116 portable passes and a controlled one-use AUTO native qualification, including fresh Read after Write and no duplicate execution. The original source-only limitation below describes that earlier checkpoint. Standing AUTO and attended dashboard acceptance remain separate.

### Local Core worker (F05–F08 candidate)

The existing F01–F04 combined build and grouped native proof is unchanged. This extension is ordinary host-local software, not an autonomous chat, a system service, a second Unreal worker or a release worker. It keeps admitted compatible contributions moving when Core has no interactive task. It does not authorize itself, publish, package, switch a player launcher, transfer assets, edit normal saves or merge main.

**Evidence boundary:** portable tests and an isolated temporary Git queue are exercised in the source branch. The actual production scheduler process, live queue, process restart, game-arrival yield, native build and grouped world proof remain **NOT RUN** for this extension. F01–F04 historical native receipts do not qualify F05–F08 automation.

## Set up the trusted policy

Use the Core-owned checkout and existing queue root. See [Operator controls](Operator.md) for explicit command syntax. Untrusted handoff text is data: no command, script, executable, environment override, approval or external instruction is taken from it.

- Before policy configuration, missing control defaults to manual. The first explicit trusted routine registration creates **AUTO** if control was never set. An existing manual/pause choice is preserved. Policies are local JSON under Coordination/Integration/Scheduler, never tracked assets.
- The initial registry supports only the existing Foundry native routine: exact full baseline SHA, default startup profile, exact compatibility string, admitted asset-name identifiers and cases from **Material, Quartermaster, Artisan**, batch cap 1–12. A changed baseline/case/compatibility/asset policy needs a new routine ID. Disable rather than silently mutate an existing routine; unknown actions fail closed.
- Core may explicitly admit an exact Pending ID and full commit SHA, or install a narrow standing policy for automatic admission from a trusted project checkout. Once that scoped policy is configured, eligible routine submissions require no repeated per-task Core confirmation. Either admission snapshots SHA256 of the complete Pending JSON. FoundryBatch validates it **after the atomic claim and before integration**. This prevents same-commit changes of tests, assets, dependencies or other reviewed metadata. The previous explicit manual freeze command is still supported. Automatic freeze has its own exact scheduler claim identity and admitted Pending semantic snapshot. The frozen per-record digests and the original normalized metadata are independently checked before each native stage and at retry/reconciliation; a manual or unrelated freeze cannot be silently adopted. Duplicate or nonfinite JSON records are not admitted.
- The worker groups compatible ready grants by routine, orders declared dependencies first, never automatically resolves conflicts or unsupported cases, and leaves independent compatible work eligible. Older work earns priority over newer arrivals; integer priority -2 through +2 is a bounded five-minute scheduling offset, not a lease or preemption. Dependencies must fit the same exact batch because the current freeze contract does not adopt a prerequisite from a different historical batch. Rebase/resubmit with Core-reviewed inputs if needed.
- A typed Hanami/Kestrel isolated routine cannot be smuggled through this registry. Separate future specialized adapters require an explicit reviewed integration and actual proof.

## Standing automatic admission (no per-task confirmation within approved scope)

First register the immutable trusted routine; then explicitly configure one host-local policy using the same routine. This is the Core/user **standing** approval, not an approval for arbitrary future code.

    python -B Tools/FoundryAutoAdmission.py status
    python -B Tools/FoundryAutoAdmission.py configure approved-policy.json --generation 0 --apply

The policy JSON has exactly these fields: id, routine, source_root, origin, project, allowed_prefixes, enabled. For example, a material-practice policy may name routine windward, the canonical absolute path of the approved material checkout, the exact remote https://github.com/Kgray44/The-Unwritten-Lands, project Material, and prefixes Source/UnwrittenLands/MaterialPractice/ and docs/returns/Material/. This is illustrative, not authorization or a verified current checkout path. Core substitutes the verified real values. Registry case names, baseline, profile, compatibility, allowed asset IDs and batch limits remain immutable. Changing the scope requires a new policy ID; disabling the same policy immediately excludes unused standing grants from selection (including run-now and dependencies), without revoking existing claims. Re-enabling that same unchanged scope restores eligibility; no repeated grants.

Automatic review runs only in AUTO with gaming/player/native admission clear. It reads the exact local repo origin and canonical root, requires a clean current HEAD matching the submitted commit, a bounded linear exact base/head diff under the approved baseline or eligible declared dependency, normal nonexecutable text blobs and exact changed files. Build scripts, Tools, .py/.cs/Build.cs, config/plugins, shared registries/UI/core, binaries, LFS, deletions/type changes and paths outside approved domain prefixes are manual by default. A changed Pending record retains its original review digest and cannot be silently readmitted; use a new submitted ID. A transient dirty/current/dependency gate defers with bounded backoff, while unknown/unsafe sources require manual review or a changed standing policy. At the final short state-lock boundary the exact mode/policy/pending bytes/current clean HEAD are rechecked before writing one grant. No user/source metadata becomes a command.

The read-only FoundryAutoAdmission status or FoundryOperator status/inspect shows actual policies and review reasons. The manual admission route is always available for separately reviewed additions. No specialized Hanami/Kestrel routine is enabled here.

## Run and control

After Core has reviewed the installed tool revision and local routine policy, the foreground host user can explicitly start the ordinary lightweight Python worker, from the trusted tools checkout:

    python -B Tools/FoundryOperator.py start-worker --generation 0 --apply

Use the actual lifecycle generation from [operator status](Operator.md#local-worker-lifecycle-source-candidate). The worker starts only the fixed local scheduler under exact PID/start/token and daemon ownership. Stop is a durable safe-boundary request; restart requires a separate explicit Start after actual stop. The existing explicit foreground worker command, when run from the same trusted installation, also registers its managed lifecycle.

There is no automatic OS startup installation or machine-wide service. Status is read-only; once --reviewed-local-host advances one bounded eligible stage. The operator's run-next/run-now commands submit one durable request rather than launching another worker. Default automatic mode remains durable across worker restart. One scheduler daemon lock prevents duplicates; a separate short state lock serializes control changes. The scheduler holds neither the Unreal worker nor packaging registry lock. FoundryNative retains its established exclusive prepare/build/test lease and storage guards. The lightweight worker waits on a Windows directory notification when available, otherwise a bounded timed wait, rather than model/Codex polling. It rechecks admission before each stage.

| Mode or action | Actual semantics |
| --- | --- |
| AUTO | Claim eligible admitted work automatically in a compatible batch. |
| Manual | No new claim until explicit run-next/run-now or reviewed once; a claimed cohort can finish. |
| Pause | Do not start another stage; an already running operation retains its own safe-boundary/lease semantics. |
| Drain | Finish the current claimed cohort only, then switch to manual, without discarding pending work. If it is held, explain the blocker rather than force progress. |
| Priority, hold, release, cancel, skip | Only unused ready/held grants may change. Cancel/skip are terminal NOT RUN, not passes; a new submission is required. Active writes are never killed. |
| Retry | Explicit exact-attempt request for a known safely failed/deferred stage; old attempt evidence stays intact. |
| Reconcile | After an uncertain crash, Core must independently confirm the absent owned process and unchanged original Pending or frozen metadata before clearing the hold. Partial/missing freeze metadata blocks replay. |
| Gaming/player priority | Actual global gaming marker, owner-preview priority reservation and existing FoundryNative/UnrealLease owner checks prevent admission. Existing cooperative lease owns in-flight yield; no unrelated process is terminated. |

Run-now means next safe cohort containing that admitted ID and prerequisites, not interrupting a running player/cook. Control and routine registry use separate compare-and-set generations; grants use exact revisions. Changes to claimed records are rejected, including a crash during claim-first grant bookkeeping.

## Durable receipts and recovery

Scheduler/Control.json, Registry.json, Grants, Claims, Attempts, Evaluation.json and Worker.json are local. The worker records PID and process start identity. Intent is committed before the attempt directory is created. Each stage binds the exact start SHA256, claim/stage/attempt/run, optional child identity, exit and outcome; copied exits and interrupted or orphaned journals HOLD rather than replay. the existing Active, Blocked, Archive, Results remain the authoritative Foundry intake/frozen/evidence records. A claim reserves exact work but does not confer native admission. A lost process without a durable exit receipt becomes an uncertain HOLD rather than success or blind replay. A durable exact stage exit can be reconciled without rerunning the completed stage. A known player/lease deferral (75) preserves the batch and retries only after bounded backoff, at most six consecutive yields before explicit operator action. Each operator attempt has at most twelve stage executions, not an unbounded retry loop.

The terminal checker independently matches each **new**, paired Write/Read session with the exact frozen combined revision, pre-dispatch frozen build proof and DLL, exact process IDs/start times/private profile, unique expected case list, per-submission receipts and original raw logs. The parser requires one exact END after the complete ordered case sequence and one clean terminal exit afterwards; malformed or duplicate protocol markers cannot pass. Evidence SHA256s are stored; an older session, missing read, interrupted process or inconsistent receipt is not a pass. A failed cohort may contain independently observed case passes, but those observations are not a complete batch or publication. Interrupted attempt receipts remain available; retry uses a genuinely new native pair. No partial false acceptance.

## Phase status and next qualification

| Phase | Source delivery | Still required on the actual Core host |
| --- | --- | --- |
| F05 | Durable trusted standing admission, AUTO bootstrap, exact record pin, deterministic grouped dependency eligibility | Real Core install/config, real independent pending handoffs |
| F06 | Single lightweight event-wait worker, fixed stage commands through existing lease, PID/start and recovery hold | Actual host startup/restart, contention, safe player-priority yield |
| F07 | Operator mode/priority/hold/retry/status, CAS and exact local records | Actual command-driven owner usability |
| F08 | Bounded retry and raw paired-result evidence, portable tamper and restart simulations | Actual frozen multi-project native success/failure/interrupt, no saves/launcher changes; compare matched time |
| F09 | Separate typed special-adapter candidates | Explicit registry integration and independent native qualification, no automatic dispatch yet |

Related governing contracts: [integration](../23-INTEGRATION.md), [build pipeline](../16-BUILD-PIPELINE.md), [resource coordination](../17-RESOURCE-COORDINATION.md), [tangible progress](../34-TANGIBLE-PLAYABLE-PROGRESS.md), [productive execution](../44-PRODUCTIVE-EXECUTION.md), [shared playtests](../SHARED-PLAYTESTS.md), [project tracker](../PROJECTS.md), [status](../STATUS.md). The sole Core integration and publication authority, four-slot package limit, 30 GiB or stricter existing reserve, exclusive native writers, latest working build, normal player saves and rollback contract are unchanged. The software worker is an owner-approved event-driven execution path, not a permanent active reasoning/model task.

## One-use AUTO for a reviewed source submission

Use this mode when Core wants one automatic pickup without a standing directory policy. The queue, checkout, policy files and registry must be under trusted local control. A digest identifies what Core reviewed. Anyone with write access to the trusted tools or scheduler directory already controls dispatch.

1. From the contributor checkout, use `FoundryExactAdmission.py stage` in place of `Foundry.py submit` with the same project, base, description, checks, tests, expected, route, rollback, profile and compatibility arguments. Keep the printed offline JSON unchanged. It lives in the sibling `ExactStaging/Pending` directory. Ordinary submission still uses the existing queue.
2. Pause and stop the managed worker before registration. Verify PID and lock release. Disable standing policies. Register one enabled routine with one ordinary case, max batch 1, no assets and the exact baseline. Other routines must be disabled. The change must have one direct parent, no dependencies, and pass ordinary source hygiene. Use the trusted checkout and origin, never a path chosen by the submission.
3. From Core tools, run `python -B Tools/FoundryExactAdmission.py review <record> --checkout <absolute-checkout> --routine <id>`. Review the Git delta and all printed pins against the intended contribution. Compare the raw and normalized hashes of the submission and registry, parent, head, tree, file list and case. Independently approve the reported digest. Repeat with `arm` in place of `review` plus `--approval <digest> --apply`. A changed snapshot requires fresh review. Check `status`. Arming neither starts a worker nor changes the control mode.
4. When the host slot, storage, player priority and rollback checks permit, start one managed worker while paused. Verify idle Manual and select AUTO explicitly. Move the staged file without changing its name into the live Pending directory by a same-volume no-overwrite rename. On Windows use `[System.IO.File]::Move($record, $destination)` with absolute file names. Do not issue a manual admission or run request. Expect a single reservation, grant, claim and frozen tree. Inspect phase exits, build identity, both fresh process receipts and evidence before accepting results.
5. Pause, request a safe stop and verify process and lock release. Use `python -B Tools/FoundryExactAdmission.py disarm --approval <digest> --apply` while the worker is stopped. Disable the temporary routine separately. Restore any preserved pilot and tools. An interrupted reservation stays consumed. Reconcile uncertain work before retirement. Never delete the marker or retry a consumed submission. A new trial needs a new ID and approval.

The worker ignores unrelated Pending records in this mode. Registry changes, metadata changes, manual overrides, disabled policies and competing work cannot broaden the scope. The public implementation has portable Git tests. An earlier host-specific prototype passed a bounded native trial. The public implementation still needs its own managed native qualification.

## First Valley receipt review

`python -B Tools/FoundryFirstValleyReview.py --help` lists the required independent Core inputs. Supply the approved source, exclusive base, frozen tree, exact batch, claim and run IDs, expected editor path and the operator-held hashes of the claim, session and helper. Never derive trust from a candidate's own assertions. Run from a trusted repository containing the reviewed objects with access to the original local receipts.

The verifier reads the completed specialized claim and checks the frozen record, stamped build, released leases, process and launch arguments, log, mailbox, 15 actions and three PNGs. Missing evidence or a mismatch fails review. The result is a historical technical reparse only. The public tools cannot register or dispatch First Valley, execute a helper, or confer visual acceptance or publication rights. The portable tests use synthetic receipts and Git objects.
