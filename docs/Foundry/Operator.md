# Foundry operator controls

This is a local operator surface for the shared development worker. It is not
release authority, an approval service, a Windows startup task or a second
Unreal scheduler. All submissions still require exact trusted routine
admission, compatible closed batches, and the existing worker lease.

Run from the integrated source checkout with Python 3.12 or the project's
existing Python. Status is read-only:

    python -B Tools/FoundryOperator.py status
    python -B Tools/FoundryOperator.py --format json status
    python -B Tools/FoundryOperator.py --format html status

HTML is a static, escaped snapshot printed to stdout; it contains no external
scripts, controls, background polling or service. Redirect to an explicitly
chosen report file if desired. An alternate queue root is explicit:
`--root ".\YourIsolatedFixture"` before the subcommand. No control mutation
occurs without `--apply`.

## Control modes

Read status first. Use the exact current **control generation** printed there;
stale generations are refused. For example, with generation 7:

    python -B Tools/FoundryOperator.py auto --generation 7 --apply

- `auto`: the actual running scheduler may admit the next trusted compatible
  batch when the native lease and resource gates allow it.
- `manual`: no automatic new claim; an explicit run request is required.
- `pause`: no new claim or next stage; never forcibly interrupt writes.
- `drain`: allow the current claimed cohort to finish at native safe phase boundaries; prevent new claims, then switch to manual. Held work remains visible.
- `resume --mode auto|manual`: explicitly choose the desired mode; no guessed
  prior setting.

A control command does not start a worker. The scheduler process is separately
started by Core using its documented bounded invocation; there is no hidden
service, auto-publication, or machine-wide startup registration.

## Queue and trusted routines

Register only an exact typed routine JSON authorized by the operator:

    python -B Tools/FoundryOperator.py register routine.json --generation 0 --apply

Here the generation is the separate **routine registry generation**, not the
control generation. The first valid trusted registration installs auto mode
only if no explicit control file previously exists. Later registrations
preserve the chosen mode.

For standing automatic admission, a separate local policy can bind an exact
trusted checkout/origin/project and restricted domain prefixes to an installed
routine. See [automatic scope and setup](Automation.md#standing-automatic-admission-no-per-task-confirmation-within-approved-scope).
After the one explicit policy authorization, eligible routine handoffs are
admitted without repeated per-submission review. Unknown, changed, dirty or
infrastructure paths remain manual. Use:

    python -B Tools/FoundryAutoAdmission.py status
    python -B Tools/FoundryAutoAdmission.py configure approved-policy.json --generation 0 --apply

This generation belongs to the standing policy registry, separate from control
and routine generations. No worker starts from these commands.

An ordinary contributor submits a handoff through `Foundry.py submit`.
Outside the approved standing policy, an operator separately admits the exact reviewed submission and commit to an
existing trusted routine:

    python -B Tools/FoundryOperator.py admit SUBMISSION_ID FULL_COMMIT_SHA ROUTINE_ID --priority 0 --apply

The scheduler state, not this CLI, verifies actual pending bytes, compatibility,
commit and routine identity. These are typed references, never arbitrary
shell commands.

A ready grant can be prioritized (`--level 1|2`), deprioritized
(`--level -1|-2`), held, released, cancelled or skipped. Supply its exact
current grant revision. For example:

    python -B Tools/FoundryOperator.py hold SUBMISSION_ID --revision 4 --apply
    python -B Tools/FoundryOperator.py prioritize SUBMISSION_ID --level 2 --revision 5 --apply

Cancelled or skipped means terminal **NOT RUN**, not a passing test or a
newly eligible item. Active claimed work cannot be edited or killed by these
commands. The operator can pause/drain the scheduler at its safe boundary.

Request one next safe batch (with the exact control generation):

    python -B Tools/FoundryOperator.py run-next --generation 8 --apply
    python -B Tools/FoundryOperator.py run-now SUBMISSION_ID --generation 8 --apply

Run-now is a durable request for the next safe compatible batch containing
that admitted ready target. It never preempts an existing owner or starts an
independent native process.

## Evidence, hold and recovery

    python -B Tools/FoundryOperator.py inspect EXACT_ROUTINE_GRANT_OR_CLAIM_ID
    python -B Tools/FoundryOperator.py history
    python -B Tools/FoundryOperator.py explain EXACT_ID

These report actual scheduler status, exact retained records and latest
evaluation. History includes active claims and does not infer a terminal
failure from a missing result.

Retry an exact safely held attempt only when no other claim is active and after the scheduler's reconciliation
and processing gates:

    python -B Tools/FoundryOperator.py retry CLAIM_ID --attempt 2 --apply

For an uncertain crashed phase, first independently verify the exact owned
process no longer remains. Explicit reconciliation verifies retained evidence
and moves the claim only to a hold; it never asserts that the interrupted
stage passed:

    python -B Tools/FoundryOperator.py reconcile CLAIM_ID --attempt 2 --reviewed-no-owned-process --apply

The scheduler can refuse stale generations/revisions/attempts, uncertain
recovery, disabled routines and changed queue bytes. A refusal is not a
success or permission to repeat blindly. Correct the actual condition first.

## Gaming mode

    python -B Tools/FoundryOperator.py gaming
    python -B Tools/FoundryOperator.py gaming on --apply
    python -B Tools/FoundryOperator.py gaming off --apply

This uses the one existing host gaming-mode.gate. On creates a complete,
exact Foundry-owned marker atomically without overwriting any gate. Off is
Windows-only and releases only that exact original Foundry marker by its
held file identity; it refuses an external or unknown owner's gate and
reports its observed owner/reason. If another owner asserts a new gate,
the status remains active. Omitting `--apply` is a read-only preview.

This persistent explicit gate does not change automatic actual player-session
detection, Windows settings, the scheduler mode or the player's normal
launcher. Both gates independently defer native admission. Foundry also uses the existing local external-player process registry during its owned phases; it does not mutate that registry. The current
owned review receives cooperative yield; the lease remains held until the
child is safely terminal, and a contended phase cannot qualify. An opaque
compile may finish its safe phase in place; do not kill arbitrary processes
or claim immediate interruption as a guaranteed behavior.

## Evidence boundary

The operator controls have isolated mock/state tests. Real automatic
qualification, native performance, authoring, packaging, merge and release
remain separate outcomes with their own exact receipts.


## Local worker lifecycle (source candidate)

The worker is ordinary local Python, never an OS service or automatic startup
installation. The explicit operator controls use the separate lifecycle
generation visible in status, not the queue control generation:

    python -B Tools/FoundryOperator.py start-worker --generation 0 --apply
    python -B Tools/FoundryOperator.py stop-worker --generation N --apply
    python -B Tools/FoundryOperator.py restart-worker --generation N --apply

Omit --apply for a non-mutating plan. Starting is restricted to the installed,
clean, trusted Core IntegrationTools checkout and actual Windows queue with an
enabled validated routine. The fixed scheduler command cannot be supplied by
a contribution. Start reports *starting* until the actual matching PID,
creation time and launch token acknowledge the exclusive daemon lock. Duplicate
or stale actions refuse. Existing mode (Auto/Manual/Paused/Draining) is not
changed by lifecycle controls. The read-only status uses the observed process
identity; lock admission is separately rechecked on each actual command.

Stop requests a safe boundary: no new stage begins after observation, an
in-flight native/build phase finishes in place, and its exact claim/receipts
remain intact. No process is killed. The state distinguishes stop requested,
stopping, actually stopped, stale and unknown. Restart requests a stop and
shows that a separate explicit Start is required; it never speculatively
launches a replacement. Start is possible only after the exact prior worker
has exited and the daemon lock and active-child gates are clear. Unknown or
stale ownership requires reconciliation and never means a successful run.

These controls are source/portable tested only until the independent actual
host commissioning. A lifecycle start is not native proof or release authority.
