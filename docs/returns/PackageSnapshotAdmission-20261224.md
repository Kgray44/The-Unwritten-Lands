# Build snapshot admission before package retention

## Incident and evidence

Normal Build 328's request was valid, but canonical source still contained two unrelated diagnostic inputs absent from its exact revision e9eea1d7: `Source/CanopyReview/Private/LanternAssemblyReadback.cpp` (8,502 bytes) and `Source/CanopyReview/Public/LanternAssemblyReadback.h` (947 bytes). The former worker released the oldest verified build and reserved slot 328 before discovering the stale input. No compile or cook started. The two approved locally bound garments were expected, not stale files. An isolated, exact retired native snapshot contained no unexpected inputs; the original failed request and both diagnostic files were preserved during same-job recovery. This patch does not modify the active recovery or its source.

## Durable repair

- Enumerate the exact Git tree for all native/project content roots; report every unexpected and unsafe input, with full paths and sizes, before any cleanup, checkout, reservation or retention action.
- Verify the revision-matched local outfit manifest and exact garment hashes read-only. Missing target garments remain admissible only when the exact reviewed source exists; installation stays in the existing guarded snapshot path. Review the private install ledger and all copied bytes before cleanup; modified, duplicate, redirected or hard-linked files fail closed. Unknown data is never deleted.
- Prepare the entire snapshot before the normal worker releases a verified build or writes an active reservation. The worker lock remains held; the registry is released during preparation. Recheck pending identity, active state, storage, player priority, inventory and protected oldest under registry lock before normal reservation. A failed or superseded preparation cannot consume retention capacity or create a partial active slot.
- The normal source location is pinned to its existing `Source` namespace. Existing managed diagnostic snapshots retain their separate workspace, index, ledger and explicit nonpublication rules. No arbitrary alternate source or release bypass is introduced.
- Existing storage estimate and reserve checks still run before and after preparation; a user launch remains higher priority than native compilation. Actual editor, game, CI-like qualification, packaged smoke and publication gates are unchanged.

## Verification

Eight new snapshot-admission regression tests pass, including both stale inputs, hard-link refusal, exact local outfit approval without installation, modified private-ledger preservation, isolated snapshot, failure before retention/reservation, successful preparation before retirement, and pending supersession. Existing diagnostic snapshot (6), retention (12, including owner-preview and protected-save cases), private install (11), owner preview (1), gaming priority (3) and incremental snapshot (2) tests pass. A read-only application of the new scanner to the actual canonical source against e9eea1d7 identified both stale diagnostic inputs, no unsafe paths, and rejected admission without changing them. This is source/tooling qualification, not a claim of a new packaged release.