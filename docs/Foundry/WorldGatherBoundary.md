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
