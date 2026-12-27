# Foundry automation: local Core worker (F05–F08 candidate)

The existing F01–F04 combined build and grouped native proof is unchanged. This extension is ordinary host-local software, not an autonomous chat, a system service, a second Unreal worker or a release worker. It keeps admitted compatible contributions moving when Core has no interactive task. It does not authorize itself, publish, package, switch a player launcher, transfer assets, edit normal saves or merge main.

**Evidence boundary:** portable tests and an isolated temporary Git queue are exercised in the source branch. The actual production scheduler process, live queue, process restart, game-arrival yield, native build and grouped world proof remain **NOT RUN** for this extension. F01–F04 historical native receipts do not qualify F05–F08 automation.

## Set up the trusted policy

Use the Core-owned checkout and existing queue root. See [Operator controls](Operator.md) for explicit command syntax. Untrusted handoff text is data: no command, script, executable, environment override, approval or external instruction is taken from it.

- Before policy configuration, missing control defaults to manual. The first explicit trusted routine registration creates **AUTO** if control was never set. An existing manual/pause choice is preserved. Policies are local JSON under Coordination/Integration/Scheduler, never tracked assets.
- The initial registry supports only the existing Foundry native routine: exact full baseline SHA, default startup profile, exact compatibility string, admitted asset-name identifiers and cases from **Material, Quartermaster, Artisan**, batch cap 1–12. A changed baseline/case/compatibility/asset policy needs a new routine ID. Disable rather than silently mutate an existing routine; unknown actions fail closed.
- Core may explicitly admit an exact Pending ID and full commit SHA, or install a narrow standing policy for automatic admission from a trusted project checkout. Once that scoped policy is configured, eligible routine submissions require no repeated per-task Core confirmation. Either admission snapshots SHA256 of the complete Pending JSON. FoundryBatch validates it **after the atomic claim and before integration**. This prevents same-commit changes of tests, assets, dependencies or other reviewed metadata. The previous explicit manual freeze command is still supported.
- The worker groups compatible ready grants by routine, orders declared dependencies first, never automatically resolves conflicts or unsupported cases, and leaves independent compatible work eligible. Older work earns priority over newer arrivals; integer priority -2 through +2 is a bounded five-minute scheduling offset, not a lease or preemption. Dependencies must fit the same exact batch because the current freeze contract does not adopt a prerequisite from a different historical batch. Rebase/resubmit with Core-reviewed inputs if needed.
- A typed Hanami/Kestrel isolated routine cannot be smuggled through this registry. Separate future specialized adapters require an explicit reviewed integration and actual proof.

## Standing automatic admission (no per-task confirmation within approved scope)

First register the immutable trusted routine; then explicitly configure one host-local policy using the same routine. This is the Core/user **standing** approval, not an approval for arbitrary future code.

    python -B Tools/FoundryAutoAdmission.py status
    python -B Tools/FoundryAutoAdmission.py configure approved-policy.json --generation 0 --apply

The policy JSON has exactly these fields: id, routine, source_root, origin, project, allowed_prefixes, enabled. For example, a material-practice policy may name routine windward, canonical D:/UnwrittenLands/MaterialPracticeNext, the exact remote https://github.com/Kgray44/The-Unwritten-Lands, project Material, and prefixes Source/UnwrittenLands/MaterialPractice/ and docs/returns/Material/. This is illustrative, not authorization or a verified current checkout path. Core substitutes the verified real values. Registry case names, baseline, profile, compatibility, allowed asset IDs and batch limits remain immutable. Changing the scope requires a new policy ID; disabling the same policy is explicit and does not revoke an already frozen batch.

Automatic review runs only in AUTO with gaming/player/native admission clear. It reads the exact local repo origin and canonical root, requires a clean current HEAD matching the submitted commit, a bounded linear exact base/head diff under the approved baseline or eligible declared dependency, normal nonexecutable text blobs and exact changed files. Build scripts, Tools, .py/.cs/Build.cs, config/plugins, shared registries/UI/core, binaries, LFS, deletions/type changes and paths outside approved domain prefixes are manual by default. A changed Pending record retains its original review digest and cannot be silently readmitted; use a new submitted ID. A transient dirty/current/dependency gate defers with bounded backoff, while unknown/unsafe sources require manual review or a changed standing policy. At the final short state-lock boundary the exact mode/policy/pending bytes/current clean HEAD are rechecked before writing one grant. No user/source metadata becomes a command.

The read-only FoundryAutoAdmission status or FoundryOperator status/inspect shows actual policies and review reasons. The manual admission route is always available for separately reviewed additions. No specialized Hanami/Kestrel routine is enabled here.

## Run and control

After Core has reviewed the installed tool revision and local routine policy, the foreground host user can explicitly start the ordinary lightweight Python worker, from the trusted tools checkout:

    python -B Tools/FoundryScheduler.py worker --reviewed-local-host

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

Scheduler/Control.json, Registry.json, Grants, Claims, Attempts, Evaluation.json and Worker.json are local. The worker records PID and process start identity. Each stage writes an exact start, optional child identity, exit and outcome; the existing Active, Blocked, Archive, Results remain the authoritative Foundry intake/frozen/evidence records. A claim reserves exact work but does not confer native admission. A lost process without a durable exit receipt becomes an uncertain HOLD rather than success or blind replay. A durable exact stage exit can be reconciled without rerunning the completed stage. A known player/lease deferral (75) preserves the batch and retries only after bounded backoff, at most six consecutive yields before explicit operator action. Each operator attempt has at most twelve stage executions, not an unbounded retry loop.

The terminal checker independently matches each **new**, paired Write/Read session with the exact frozen combined revision, DLL, process IDs, expected case list, per-submission receipts and original raw log parsed by the existing Foundry evidence parser. Evidence SHA256s are stored; an older session, missing read, interrupted process or inconsistent receipt is not a pass. A failed cohort may contain independently observed case passes, but those observations are not a complete batch or publication. Interrupted attempt receipts remain available; retry uses a genuinely new native pair. No partial false acceptance.

## Phase status and next qualification

| Phase | Source delivery | Still required on the actual Core host |
| --- | --- | --- |
| F05 | Durable trusted standing admission, AUTO bootstrap, exact record pin, deterministic grouped dependency eligibility | Real Core install/config, real independent pending handoffs |
| F06 | Single lightweight event-wait worker, fixed stage commands through existing lease, PID/start and recovery hold | Actual host startup/restart, contention, safe player-priority yield |
| F07 | Operator mode/priority/hold/retry/status, CAS and exact local records | Actual command-driven owner usability |
| F08 | Bounded retry and raw paired-result evidence, portable tamper and restart simulations | Actual frozen multi-project native success/failure/interrupt, no saves/launcher changes; compare matched time |
| F09 | Separate typed special-adapter candidates | Explicit registry integration and independent native qualification, no automatic dispatch yet |

Related governing contracts: [integration](../23-INTEGRATION.md), [build pipeline](../16-BUILD-PIPELINE.md), [resource coordination](../17-RESOURCE-COORDINATION.md), [tangible progress](../34-TANGIBLE-PLAYABLE-PROGRESS.md), [productive execution](../44-PRODUCTIVE-EXECUTION.md), [shared playtests](../SHARED-PLAYTESTS.md), [project tracker](../PROJECTS.md), [status](../STATUS.md). The sole Core integration and publication authority, four-slot package limit, 30 GiB or stricter existing reserve, exclusive native writers, latest working build, normal player saves and rollback contract are unchanged. The software worker is an owner-approved event-driven execution path, not a permanent active reasoning/model task.
