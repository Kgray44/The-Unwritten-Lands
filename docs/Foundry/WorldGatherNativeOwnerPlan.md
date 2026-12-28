# Natural-source owner — prospective implementation plan

**Status: design and prospective acceptance criteria. Related implementation has undergone separate source/model review outside this public snapshot; this document does not establish a shipped feature, native execution, physical contact, paired play, persistence, or owner acceptance.**

## Implementation boundaries
1. Give each admitted natural source a stable schema and provenance from the procedural world authority; include exact source identity, geometry, material and current state.
2. Resolve the target only through mapped ordinary interaction on a real world object. A preview, unrelated collider, procedural seed or readback alone does not authorize acquisition.
3. Prepare an individual inventory transaction against the live source and inventory authority. Commit or refuse atomically; preserve the source on failure and make recovery idempotent.
4. Reconcile material history, actual mass/moisture, transformation output and losses across Artisan, Quartermaster and durable return. Retired source cannot be replayed.
5. Keep private modeled stock and experimental workshop material out of the natural/measured route. Independent provider admission, multi-process cold validation, and real ordinary observations are separate.

## Qualification
Require positive real source pickup, inaccessible and already-retired negatives, inventory exhaustion, interruption and replay denial, and same-source restoration from a fresh process. Keep existing ordinary input, controls and world mutation ownership. Use test fixtures only to check contracts, never to mint a production grant. Native activation requires its own verified implementation and authorized operating context.

[World gathering](WorldGatherBoundary.md) · [F10](F10-Wet-Twig.md) · [Foundry](README.md)
