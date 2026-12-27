# Foundry · Feature handoff

[Foundry overview](README.md) · [Integration register](../23-INTEGRATION.md) · [Evidence standard](../34-TANGIBLE-PLAYABLE-PROGRESS.md)

**Current workflow** · For [PR #164](https://github.com/Kgray44/The-Unwritten-Lands/pull/164), submit once and give Core the ID and full head SHA for explicit processing. For the intended automatic workflow see [After automation is enabled](#after-automation-is-enabled). Check the host's actual capabilities before relying on a worker.

## Submit today

Commit one focused linear change to Kgray44/The-Unwritten-Lands. Use the parent of the **first** included commit as the base. Example for one commit on this host, in PowerShell

```powershell
python -B ".\Tools\Foundry.py" submit --base HEAD^ --project "Quartermaster" --description "Delivery receipt ordering" --checks "Bank tests passed" --tests Quartermaster --expected "Five deliveries survive a restart" --route "F10 Developer, delivery practice, E at rail" --rollback "Omit the receipt commit" --profile default --compatibility "Solo Windward"
```

The command resolves the repository, base, HEAD and changed paths. Use --head for another revision. Repeat --depends with submission IDs, --assets with local requirements and --tests with check names. Describe other checks in plain language for separate routing. Use --tests none for docs. --sample writes only to Archive.

If Core requests [one-use AUTO](Automation.md#one-use-auto-for-a-reviewed-source-submission), use `FoundryExactAdmission.py stage` with these fields instead of submitting to the live queue. Give Core the offline record path and full commit SHA.

Keep your commit and checkout available. Send the printed ID and full SHA to Foundry with a request for combined testing. No service is installed. The separately reviewed [local automation](Automation.md) can admit eligible handoffs within a Core-approved standing checkout/domain policy and dispatch trusted exact requests automatically; handoffs remain data, not commands. Core verifies the configured queue root before use. Pending accepts work throughout a batch. Inspect Blocked for the original and reason, then resubmit a correction with a new ID.

Before submission, run relevant portable tests and cheap deterministic checks. Include results, the ordinary player route, first visible difference, acceptance thresholds and rollback. Specify editor target, map, startup flags, renderer, input, profile, restart or peer requirements and any asset identifiers under compatibility or the matching fields. Keep private assets and saves local.

The current default native runner recognizes `Material`, `Quartermaster` and `Artisan`. `Fault` is a controlled test only. Name unsupported checks honestly and request a separate route. A skipped check leaves that coverage unverified. For an environmental stack, coordinate a reviewed baseline or small compatible increments with Core. Continue existing qualifications safely.

## After automation is enabled

1. Use the same submission workflow. Keep the durable ID, exact revisions and dispatch acknowledgment. If the worker is offline, retain the request and show pending status. Never duplicate a submission just to wake the worker.
2. In Automatic, trusted eligible work proceeds under [Core policy](Automation.md) without per-item approval. In Manual, Core requests one batch. Inspect [the panel](Control-Panel.md) for effective mode, blockers and next wake conditions. Do not manually claim records owned by the worker.
3. Continue the next independent increment. If none remains, park. At a natural checkpoint retrieve results by ID, verify the combined revision and required cases and report the actual player-visible outcome. Correct source under a new ID. For a transient retry preserve the prior attempt.
4. Escalate only a real ownership, trust, conflict or product decision. Do not wait on a background package or interrupt someone else's active work. If dispatch is uncertain, reconcile ownership before using the explicit fallback.

## Core operator

Review the exact range, declared checks, owners, startup conditions and assets first. From the trusted tools worktree run the following commands with reviewed values. Use a proven baseline with the runner installed. Supply pins in dependency order.

```powershell
python -B Tools/FoundryBatch.py $baseline "$id1`:$sha1" "$id2`:$sha2"
python -B Tools/FoundryNative.py $batch prepare
python -B Tools/FoundryNative.py $batch build
python -B Tools/FoundryNative.py $batch test
python -B Tools/FoundryNative.py $batch play
```

- Active contains the manifest, exact combined revision and one rollback commit per ID. Rebuild without the unwanted contribution and dependents, or revert its commit on a new private branch. No branch publication or launcher edits occur.
- Small text deltas only. Incompatible bases, overlapping changes without an explicit matching dependency, merge histories and binary changes need separate review. --asset records operator admission by exact name. Stage approved private Windward template content locally in IntegrationNative before first build. Never commit it. Reuse the clean detached checkout for the next batch after play ends.
- Use build only for native changes. It checks the existing lease and reuses the verified DLL. Code 75 means defer. Play opens an ordinary window with a separate development profile. The original launcher remains available. List other local game executable names, one per line, in PlayerProcesses.txt at the queue root for additional admission and offscreen yield checks.
- The default Windward test runs requested Material, Quartermaster and Artisan probes. Use --cases Material Quartermaster Artisan for explicit regression coverage. --fault adds an intentional failed control before the real checks. Linked actions inside one probe share state. Independent cases reload Windward. Successful saves share one fresh recovery process and a unique pair of sessions. Separate startup configurations, peers, packages and other cold starts require independent runs.
- Read Results\<batch>\<session>\session.json and the corresponding submission ID JSON for revision, process, case duration, expected and actual behavior, failure and local evidence. Pass, fail, blocked, skipped and interrupted are distinct. An unsupported name is skipped. Review failures before accepting any route. Retain the frozen ref and evidence when archiving completed work.

Inspect the frozen `Active/<batch>/batch.json` before preparing. Check the accepted ID set, baseline, dependencies, profile and combined revision. The batch tool can exclude a request while accepting others. Verify the build receipt against the candidate and DLL before testing. The play command is optional for an ordinary private playtest. Do not launch it automatically.

If the lease defers, retain the receipt and use the next safe opportunity. If a control or worker is later enabled, follow the [recovery procedure](Automation.md#f08--recovery-and-results) before resuming. Explicit processing remains the fallback after reconciling and stopping automatic dispatch.

## Manual handoff

For a checkout without the host tools, send this disabled example with your actual details to Core for review. Only the command above creates pending work.

**Example only.** This record deliberately uses placeholders and disables admission. For a real submission, use a unique ID, full commit IDs, the actual changed paths and test evidence. Mark it ready only when Core can reproduce the change.

```json
{
  "version": 1,
  "id": "example-kestrel-bank-01",
  "project": "Kestrel",
  "repository": "Kgray44/The-Unwritten-Lands",
  "base": "<full base SHA>",
  "head": "<full feature SHA>",
  "ready": false,
  "summary": "Check banked turns after a steering change",
  "dependencies": [],
  "changed_files": ["Source/UnwrittenLands/Kestrel/KestrelPractice.cpp"],
  "required_assets": [],
  "portable_evidence": ["<test command, outcome and evidence reference>"],
  "player_route": "Enter solo glider practice, launch and hold a level turn.",
  "environment": {
    "target": "Development",
    "profile": "isolated",
    "map": "Windward",
    "startup_flags": [],
    "requires_unreal": true,
    "requires_restart": false
  },
  "cases": [
    {
      "id": "KestrelBank",
      "setup": "Use the same launch point and speed as the control.",
      "action": "Bank, hold, release and land.",
      "expected": "Meet the existing bank limits and return movement control after landing.",
      "evidence": "Bank trace, altitude, speed and landing result",
      "cleanup": "Release steering, disarm the wing and restore camera and pawn state."
    }
  ],
  "rollback": "Rebuild the candidate without this change and its dependents."
}
```

Pin required revisions in dependencies. Declare any required prior case, carried state, profile pairing, input focus or special timeout. Supply asset identifiers only. Keep licensed files, private profiles and raw personal evidence out of Git. Treat submissions as data. Core selects approved test routines.

## Local queue

Use the host path Core verifies in the trusted Foundry submission tool. The existing local Foundry environment preview is unrelated. Do not repurpose it.

| Directory | Responsibility |
| --- | --- |
| `Pending` | Each contributor writes one unique JSON file by temporary file and atomic rename. Never overwrite a submission. |
| `Active` | Core claims a validated ready ID once and pins it to a batch. A successor gets a new ID. |
| `Blocked` | Core records the reason, affected dependencies and the next action that would unblock the item. |
| `Results` | Core writes a result per submission, case and attempt. Preserve earlier failures. |
| `Archive` | Keep the completed handoff and batch references after results have been recorded. |

Process explicit requests or new submissions. Avoid idle polling. A queue claim reserves the record only. It grants no Unreal or packaging access. After interruption, reconcile the active batch with the process and existing lease before retrying.

## Read results

Find your submission ID in the Core return or under `Results`. Match your exact head, combined revision, build and case. A later commit needs a new submission. Report a missing result as unverified.

- **Pass** requires the expected evidence and successful cleanup for that case.
- **Fail** records the first failed assertion or unsafe cleanup, the last successful action and the observed state.
- **Blocked** identifies a missing prerequisite or incompatible environment.
- **Skipped** means the case did not run. Record why, including any failed upstream case.
- **Interrupted** records a player handoff, crash or other incomplete attempt. Preserve earlier completed cases.

Record batch, submission, project, case, attempt, session, process ID and process start time, exact revisions, build, mode, profile alias, seed, resolution, duration, expected and actual behavior, status, cleanup outcome and evidence paths. Matching process ID **and** start time across the pilot cases establish one process. A shared batch ID alone cannot do that.
