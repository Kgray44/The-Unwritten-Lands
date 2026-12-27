# F10 — Wet twig: one identity across the journey

[Qualification](Qualification.md) · [First Homestead](../Waypoints/01-The-First-Homestead.md) · [Shared playtests](../SHARED-PLAYTESTS.md#start-with-one-wet-twig)

**Status: portable evidence contract only; native NOT RUN.** The original
Material, Quartermaster and Artisan cases are unchanged. This is not a new
trusted scheduler routine, a working continuous native case, a world save,
a multiplayer demonstration, or The First Homestead.

## Why the existing grouped pilot is insufficient

Reviewed main **64bda040413b3ce05577e1170a80ae99d1dd3a52**:

- [FoundrySession.cpp](../../Source/UnwrittenLands/Integration/FoundrySession.cpp)
  deliberately resets the world by non-seamless OpenLevel between independent
  cases, clears input and screenshots, and refuses lingering practice actors.
  A shared process is not a shared object journey.
- [MaterialPractice.h](../../Source/UnwrittenLands/Integration/MaterialPractice.h)
  labels its state local bounded practice, not the persistent world inventory.
  It initializes seeded twigs/fibres, uses actual recipe and history proposals,
  and can encode/decode its private practice state. A seeded item history is
  not evidence that the player gathered the item from a real tree.
- [QuartermasterPackageProbe.cpp](../../Source/UnwrittenLands/Quartermaster/QuartermasterPackageProbe.cpp)
  verifies physical practice-bank crate, bench, rail, coil and drawer custody,
  immutable receipt ordering and a resumed command. It does not transport
  the crafted output of the previous independent Foundry case.
- [ArtisanBasketPackageProbe.cpp](../../Source/UnwrittenLands/Artisan/ArtisanBasketPackageProbe.cpp)
  has real ordinary practice inventory/crafting UI and exact selected twig
  #103/tree #4003 to basket #800 provenance. That stock is seeded practice;
  it does not establish a previous real gather, cargo transfer or persistent
  placement in a world structure.
- [IndividualRecipe.cpp portable test](../../Tests/Artisan/IndividualRecipe.cpp)
  already connects exact selected recipe inputs to output provenance and
  recoverable installation, including receipt round-trip and stale-selection
  rejection. [CargoJourney.cpp](../../Tests/Quartermaster/CargoJourney.cpp)
  tests the actual domain support transitions, blocked landings and replay.
  These are useful domain foundations but do not establish the missing
  native bridge.

The first unavailable **continuous native step is world gathering**: obtain
the actual fallen oak twig from the wet patch, remove that real source once,
and retain its exact identity and custody into the actual inventory owner.
Do not copy a seeded practice ID into a new world owner to fake this handoff.

## Frozen contract

The reserved future case name is **Foundry.WetTwigJourney.v1**. It is NOT
registered in the trusted automation registry, C++ dispatcher or native
result parser. The portable checker is
[FoundryJourneyContract.py](../../Tools/FoundryJourneyContract.py).

Its version-1 record has the exact fields schema, case, observation_scope,
context and steps. The only currently admissible observation_scope is
portable_fixture. The checker **rejects a native label**, even for an otherwise
complete record; authentic native acquisition has not been implemented.
It always returns native_outcome NOT_RUN and peer_race_outcome NOT_RUN.

Context freezes world ID, seed, exact combined commit, DLL SHA-256, a unique
cold pair ID, matching isolated profile alias and owner identity. Each of the
eight steps must be explicit and ordered. OBSERVED means a portable fixture
contains the corresponding observation fields, not that an actual game ran.
FAIL and NOT_RUN require a reason. Once a step fails or is absent, all
dependent later steps must be explicitly NOT_RUN; a checker cannot fill in
missing states.

| Step | Exact expected observation; future native authority |
| --- | --- |
| gather | Fallen oak source, wet patch, stable tree/item/history/material identities, positive dry and water mass recorded separately, condition ppm, accepted world revision, source presence 1→0, one custodian, accepted transaction, write process identity. |
| store_select | Exact existing stack members before and after: add only the real twig; retain every other ID. Choose it through ordinary controls, verify unit display does not change its identity or material facts, split that one member and preserve the remainder. |
| craft | Separately observed pre-commit bench custody (`available_inputs_before`) must exactly match the consumed identity set. Unselected original stack stock cannot enter this set. A history ID stays bound to its original item; changing an existing item history requires a named observed transition from its exact current reference. Exact individually consumed inputs, each count 1→0, and output's ordered parent references. One distinct new output item/history. Dry mass exactly reconciles to output plus residue; water separately reconciles to output, residue and declared evaporation. Unrelated-stock digest unchanged. One accepted recipe transaction. |
| carry | Carry the exact crafted item, not a lookalike. Preserve item identity and link any new history to the prior history. Old support count 1→0, destination 0→1, same owner, exact cargo manifest and one accepted transaction. |
| place | Same crafted item transferred from the actual transport support into one real structure slot. New linked installation history, position in integer millimetres, one installed item and zero loose duplicate. Stale second installation rejected. Withhold reply after commitment as the controlled interruption. |
| save | Durable isolated snapshot, exact installed identity/history, owner, structure, slot and position. Same accepted transaction and one journal event for that transaction. No consumed twig or loose output, same unrelated stock and provenance digest. |
| write_exit | Independent Core process receipt of the exact write PID plus creation time, observed terminal time and exit code. A game log alone or a map change cannot establish process death. |
| resume | Fresh process identity and start time after the write terminal, same profile/pair/commit/DLL/world/accepted revision. Recover exact snapshot, installed item/history, position, owner, provenance and unchanged unrelated stock before replaying the transaction. Retry returns Replay, not a second install; no resurrected twig, duplicate loose item or extra journal event. |

Use source-owned unit conversion for dry/water mass. The portable contract
stores integer milligrams, condition ppm and integer millimetres; it does
not infer wet mass from a visual material. No approximate physical acceptance
threshold is silently introduced. A real native owner with non-integer
measurements must freeze a separately reviewed quantization/error contract
before converting to these units.

## Named future native adapter hooks (not implemented)

These are explicit integration boundaries, **not current API claims**.
Each future owner must return actual before/after evidence or a typed failure;
never synthesize the missing result.

| Reserved hook | Existing implementation anchor and missing binding |
| --- | --- |
| ObserveWorldGatherCommitted | World natural-source/gather transaction owner. Bind real fallen oak source removal and actual material facts. No current shared practice-to-world gather bridge. |
| ObserveInventorySelected | Actual Quartermaster member stack and ordinary inventory controls. [IndividualHistory.h](../../Source/UnwrittenLands/Quartermaster/IndividualHistory.h) defines immutable item/history references; MaterialPractice can choose recorded stock but is not persistent-world authority. |
| ObserveRecipeCommit | [IndividualRecipe.h](../../Source/UnwrittenLands/Artisan/IndividualRecipe.h), [IndividualRecipeReceipt.h](../../Source/UnwrittenLands/Artisan/IndividualRecipeReceipt.h) and [PhysicalCraftHistory.h](../../Source/UnwrittenLands/Artisan/PhysicalCraftHistory.h). Bind the actual consumed world stock and physical output to its provenance transaction. The existing pure proposals are not a second owner. |
| ObserveCargoCustody | [CargoJourney.h](../../Source/UnwrittenLands/Quartermaster/CargoJourney.h) and PackGraph actual world owner; obtain the exact crafted item manifest and support transfer. Do not create a new practice fixture with an arbitrary copied item ID. |
| ObserveInstallationCommit | [InstalledMembers.h](../../Source/UnwrittenLands/Quartermaster/InstalledMembers.h) and [InstallationReceipt.h](../../Source/UnwrittenLands/Quartermaster/InstallationReceipt.h). Actual structure acceptance, one slot, same physical output, linked event and stale rejection. |
| ObserveDurableSave | Continuum/Core authoritative isolated world save; one coherent accepted graph/history/install journal, actual snapshot digest. Neither MaterialPractice encoding nor a practice delivery receipt is a world save. |
| ObserveWriteProcessTerminal | Existing sole Core Foundry/Unreal lease, independent PID + creation time + terminal receipt. No synthetic process-success event from inside the game. |
| ObserveColdRestoreReplay | Fresh isolated world process through actual save owner. Verify initial loaded state before retry, then real accepted-transaction replay rather than a duplicated journal entry. |

Implementing the future case requires a dedicated deliberate journey owner and
typed profile, not weakening the independent F01–F04 cleanup rules. The write
phase must carry only the declared object state across its successive substeps
in one actual game world. Exit completely; use the same unique isolated pair
for the cold read. Core keeps exclusive scheduling and publication. Require
actual raw native logs, process and build receipts, exact snapshot bytes, real
world/actor identity, actual action/input evidence and a separately reviewed
native parser before reporting any native result. If gathering, custody,
installation or save owner is not available, stop at that step and retain later
NOT_RUN. An unrelated independent case can still run under the existing
qualified scheduler.

The two-player simultaneous-gather race, replay across reconnect, real
co-op custody and eventual mill restoration are separate later acceptance.
No solo portable record constitutes peer or full Homestead evidence.

## Cheap validation

    python -B Tools/TestFoundryJourneyContract.py

Eleven isolated synthetic tests cover complete portable records, native-label
refusal, missing/out-of-order records, dependency gaps, wet-source identity,
unit invariance and splitting, exact input consumption/provenance and separate
mass conservation, custody and fresh history, durable snapshot/exit,
cold process mismatch, resurrected twig, duplicate journal or replay that
applies twice. This checks the observation contract without starting an
Unreal process or modifying a live queue.

For a saved portable fixture record, compute its exact SHA-256 and run:

    python -B Tools/FoundryJourneyContract.py PATH_TO_RECORD --sha256 EXACT_SHA256

The checker is bounded to 64 KiB, reads only the specified file, outputs the
structural result and explicit NOT_RUN native status to stdout, and performs
no scheduler/registry, game, source, save or publication mutation.
