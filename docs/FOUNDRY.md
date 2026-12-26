# Project Foundry

Foundry coordinates local development trials. Genesis Core owns shared-file decisions, admission, the Unreal lease and publication. The project owner retains their source, asset permissions and rollback instructions. A queue record grants no authority to build or merge.

## Submit from your checkout

Commit one focused linear change to Kgray44/The-Unwritten-Lands. Use the parent of the **first** included commit as the base. Example for one commit on this host, in PowerShell

```powershell
python -B D:\UnwrittenLands\IntegrationTools\Tools\Foundry.py submit --base HEAD^ --project "Quartermaster" --description "Delivery receipt ordering" --checks "Bank tests passed" --tests Quartermaster --expected "Five deliveries survive a restart" --route "F10 Developer, delivery practice, E at rail" --rollback "Omit the receipt commit" --profile default --compatibility "Solo Windward"
```

The command resolves the repository, base, HEAD and changed paths. Use --head for another revision. Repeat --depends with submission IDs, --assets with local requirements and --tests with check names. Describe other checks in plain language for separate routing. Use --tests none for docs. --sample writes only to Archive.

Keep your commit and checkout available. Send the printed ID and full SHA to Foundry with a request for combined testing. There is no polling service. The root is D:\UnwrittenLands\Coordination\Integration. Pending accepts work throughout a batch. Inspect Blocked for the original and reason, then resubmit a correction with a new ID.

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
- Use build only for native changes. It checks the existing lease and reuses the verified DLL. Code 75 means defer. Play opens an ordinary window with a separate development profile. The original launcher remains available.
- The default Windward test runs requested Material, Quartermaster and Artisan probes. Use --cases Material Quartermaster Artisan for explicit regression coverage. --fault adds an intentional failed control before the real checks. Linked actions inside one probe share state. Independent cases reload Windward. Successful saves share one fresh recovery process and a unique pair of sessions. Separate startup configurations, peers, packages and other cold starts require independent runs.
- Read Results\<batch>\<session>\session.json and the corresponding submission ID JSON for revision, process, case duration, expected and actual behavior, failure and local evidence. Pass, fail, blocked, skipped and interrupted are distinct. An unsupported name is skipped. Review failures before accepting any route. Retain the frozen ref and evidence when archiving completed work.

## Status

Local intake and isolated batch checks passed. Native Development Editor qualification is pending. The initial contributions adapt existing checks. No new player features, release or visual acceptance are claimed.
