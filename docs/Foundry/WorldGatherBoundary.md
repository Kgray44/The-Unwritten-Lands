# First missing native journey boundary: fallen twig gathering

Reviewed main does not yet connect naturally occurring ground debris to a
persistent individual inventory. The existing field-use route
`AWayfinderHUD::UseFieldTarget` in WayfinderII/Construction.cpp delegates to
construction placement only. Native field inventory and bench presentation in
WayfinderMaterialPractice.cpp use `FMaterialPracticeState`, initialized with
100 seeded twigs and 10 seeded fibres, and a separate practice journal. Do not
extend that state as though it were the authoritative world inventory.

Verdant's existing WindfallScene.h has deterministic deposit slots under a
specific uprooted-tree event and validates ground contact and placement;
it is an environmental scene proposal, not a recoverable inventory source.
It does not establish an independently persistent, individually pickable wet
oak twig. Other debris and Zephyr twig visuals are not stock.

WorldGatherProposal.h introduces only the portable proposal boundary against
the **existing** Quartermaster MemberStack, ItemHistory and PackResult types.
The future native owner must resolve a stable individual world object and its
source tree, real species/material/condition and dry/water mass, ground contact,
wet habitat, local reach and authority, current world and inventory revisions,
unique allocated item/history/transaction IDs. The proposal preserves measured
mass in milligrams, avoids rounding unknown integer history facts, adds exactly
one member and gathered history, and proposes removal of only that source.

The caller must atomically commit the source removal, inventory update, exact
history, measured mass and idempotent transaction receipt to the existing
persistent owner. The proposal does not commit, handle replay, save or grant.
Do not add a second material ledger, use the practice journal, or treat static
mesh visibility as an inventory claim. If authority/identity/reach/physical source
is absent, the actual gather remains NOT_RUN. The explicit future
ObserveWorldGatherCommitted hook is only after an authoritative transaction.

Portable fixture Tests/Quartermaster/WorldGatherProposal.cpp tests the proposal
API against accepted and refused identities/revisions, physical evidence,
reach, duplicate histories/source and exact wet mass. Fixture source is prepared;
compiler and native outcomes remain NOT_RUN until an authorized slot.

## Authoritative gather-phase domain image

`WorldGatherInventory.h` owns a bounded immutable baseline and accepted gather
receipts. The current member stack, gathered histories and consumed-world-source
overlay derive from these receipts; no parallel mutable inventory or duplicate
physical object is stored. Exact retry of a recorded transaction returns Replay,
including after decoding a snapshot; reuse of a transaction for different
inputs conflicts. Failed validation leaves the entire input state unchanged.
Current source existence is not assumed from absence of a tombstone; an
invalid state is distinct from a valid non-retired source and must hold.

The baseline is an authoritative supplied world stock, not fabricated seeded
stock. It admits at most 64 prior history records and 24 additional gathering
transactions for this *bounded first qualification*. Full stock/segmented paging
and later craft/transport mutation are not yet implemented here. Existing
`EncodeMemberStack`, `EncodeItemHistory` and Quartermaster little-endian
`RecordDetail` codecs are used. The versioned image encodes the baseline and
exact source/intent receipts, reconstructs and validates all transitions on
decode, requires canonical unused bytes, and rejects wrong world identity.
No filesystem I/O or independent save service is introduced.

The actual Continuum/Waymark native owner is `UWaymark` in Horizon.h and
`Capture`/`Store`/`AHorizonController::SaveWaymark` in Waymark.cpp.
`Store` uses a unique slot and SaveGameToMemory, limits the *entire* image to
65,536 bytes, writes via SaveDataToSlot, and rereads for exact-byte validation.
Existing fields include full FGuid world identity, terrain/recipe, view, reel,
and HomeData. It currently has no authoritative material inventory field.
The new bounded material image is individually under that ceiling, **not**
proof that it fits beside actual HomeData. A future reviewed schema migration
must bind the existing 64-bit Quartermaster world ID to the complete FGuid
without lossy hashing; verify the aggregate size; validate all material,
terrain and home data before applying; publish the resulting source tombstones
before any pickable objects appear; preserve old waymarks with no invented
material stock; and require the existing unique-slot durable write, reread,
actual process exit and cold recovery. No production save changes are made.

The strict portable fixture `Tests/Quartermaster/WorldGatherInventory.cpp`
covers atomic apply, duplicate transaction replay and conflict, source retirement,
stale/denied modification, exact encode/decode and retry from recovered state,
malformed/trailing bytes, wrong world and invalid history lineage. No compiler
or native run was authorized for this source-only preparation.

Debug stack safety: rebuild uses one caller-owned bounded scratch view and boolean
internal guards, preserving canonical invalid public reads instead of creating
large return temporaries at each early failure. This does not raise the native
thread/portable executable stack limit and does not modify save/image semantics.

## Read-only accepted evidence and first missing native source

ReadWorldGatherCommittedEvidence projects one exact domain receipt, keyed by
authorized world, stack, accepted actor, transaction and world source identity.
It verifies the complete replayed image, current exact member and linked
gathered history, before/after world/stack revision/member counts and exact
dry/water mass/length/condition. The accepted actor is not a substitute for
proof of native custody ownership. DomainSourceRetired means that the
authoritative bounded gather image has a tombstone, **not** a rendered native
source removal or a durable disk write. Its key persists through this domain
codec without adding another mutable ledger. The separate portable fixture
does not imply native gathering, bench transfer or cold process save recovery.

Actual reviewed native UseFieldTarget is construction-only. Verdant Relics'
WindfallScene and Debris use event/ordinal stable scene identities and source
contact, but uprooted spruce and maple/spruce twig mesh codes 407/408 are not
fallen oak material. NurseLogUE displays grouped collision-free instances,
not a pickable, individually persistent stock node. Soil moisture is not
material water mass. Do not promote decorative HISM visibility, seeded practice
history or source geometry to native material authority. An actual oak twig
source (approved material/geometry, exact event + ordinal, real wet mass,
current registration, reach/permissions and persistent world/node mapping)
must land first. Bind the existing ordinary field interaction to that
source owner after proof, then atomically publish inventory/tombstone and
only then observe this receipt. The UWaymark full-world identity and aggregate
save migration remains gated by that actual owner. No production save change.
