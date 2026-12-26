# Foundry · Feature handoff

[Foundry overview](README.md) · [Integration register](../23-INTEGRATION.md) · [Evidence standard](../34-TANGIBLE-PLAYABLE-PROGRESS.md)

## Submit today

Run the smallest relevant portable checks and commit the exact change. Copy the example below into the existing Core handoff or PR description, replace the placeholders and report the handoff location to Core. If you need a shared file or binary asset, identify its owner before editing it. Keep useful independent work moving while Core reviews the submission.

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

## Queue after F01

The proposed Windows root is `D:\UnwrittenLands\Coordination\Integration`. Use the path Core verifies on the host. The existing local Foundry environment preview is unrelated. Do not repurpose it.

| Directory | Responsibility |
| --- | --- |
| `Pending` | Each contributor writes one unique JSON file by temporary file and atomic rename. Never overwrite a submission. |
| `Active` | Core claims a validated ready ID once and pins it to a batch. A successor gets a new ID. |
| `Blocked` | Core records the reason, affected dependencies and the next action that would unblock the item. |
| `Results` | Core writes a result per submission, case and attempt. Preserve earlier failures. |
| `Archive` | Keep the completed handoff and batch references after results have been recorded. |

Process explicit requests or new submissions. Avoid idle polling. A queue claim reserves the record only. It grants no Unreal or packaging access. After interruption, reconcile the active batch with the process and existing lease before retrying.

## Read results

Find your submission ID in the Core return or, once F01 is operational, under `Results`. Match your exact head, combined revision, build and case. A later commit needs a new submission. Report a missing result as unverified.

- **Pass** requires the expected evidence and successful cleanup for that case.
- **Fail** records the first failed assertion or unsafe cleanup, the last successful action and the observed state.
- **Blocked** identifies a missing prerequisite or incompatible environment.
- **Skipped** means the case did not run. Record why, including any failed upstream case.
- **Interrupted** records a player handoff, crash or other incomplete attempt. Preserve earlier completed cases.

Record batch, submission, project, case, attempt, session, process ID and process start time, exact revisions, build, mode, profile alias, seed, resolution, duration, expected and actual behavior, status, cleanup outcome and evidence paths. Matching process ID **and** start time across the pilot cases establish one process. A shared batch ID alone cannot do that.
