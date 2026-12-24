# D-only isolated native diagnostic source reservations

The exact canonical unexpected-input check correctly rejected native proof 313 when a prior diagnostic's Source/CanopyReview/Private/LanternAssemblyReadback.cpp remained in the shared snapshot. Do not weaken this check or delete the old source: a unique experiment may be present. New independent diagnostics must not override Package.SRC manually.

This source-only candidate adds a dedicated reservation helper under D:\UnwrittenLands\DiagSnap with purpose, SHA prefix, job ID and random exact-attempt suffix. The full 40-digit revision and fingerprint of the complete active job are checked in the reservation receipt. Canonical Source, snapshot.index and lantern-private-installed.json are never reused for an isolated diagnostic. Each isolated workspace has its own Source, Git snapshot index, and private-install ledger. The same worker lock, D-only storage preflight, player priority, active/slot/request verification, build header, unexpected-input scan, LFS/hash validation and native editor identity apply.

## Future wrapper usage (source-only example)

Retain the existing wrapper's exact commit, queue reservation, private ticket, nonpublishing slot, worker lock and terminal state requirements. Replace its manual P.SRC assignment with:

    with P.lock("worker"):
        # Existing wrapper: admit storage/player state, enqueue exact job,
        # move pending->active under registry lock, write slot receipt.
        with P.diagnostic_workspace(job, "living-ground") as workspace:
            P.snapshot(job)
            # Existing exact editor compile/qualification code uses P.SRC;
            # no launch by this helper, no cooking or publication.
            # On exception preserve workspace and active receipt.
            # After native termination and exact editor-only proof:
            P.retire_diagnostic_workspace(workspace,job,terminal_verified=True)
            # Existing wrapper: remove only the proven nonpublishing
            # reservation from its diagnostic slot under registry lock.
        # P.SRC automatically restored, even on exception.

Never call canonical LanternPrivate.cleanup against the diagnostic. Private installs use an isolated ledger; interrupted/modified copies are preserved. The helper itself never reclaims a diagnostic workspace. Only an explicitly supplied proven retired exact *empty* reservation may be reused (pre-snapshot abort, no index, private ledger, binaries, saves, or unique input); all other cases allocate a fresh revision-keyed attempt. Retiring records metadata, not authorization to delete user work. Populated retirement requires a separate evidence-based retention review; this intentionally errs on preserving unknown and unique files.

Current native 366 wrapper uses a manual revision-named source directory and is pinned to an independent source revision. Do not modify that running/pinned wrapper mid-flight. Adopt the helper on the next source-qualified wrapper revision and preserve 366's exact identity. The canonical worker/release snapshot remains unchanged.

## Evidence

Portable Python: 6 new synthetic isolation/admission/recovery tests, 2 snapshot incremental, 3 owner priority, 3 editor flight retirement and 11 synthetic private installer tests passed. No real private file access, native build, cleanup of existing copies, package, launch or publication. Actual next-wrapper integration and native proof remain separate.
