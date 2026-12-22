# 133 · One world from source to assembly

[Artisan](123-ARTISAN.md) · [← 132](132-ARTISAN-TREE-TO-WATER.md) · [134 →](134-ARTISAN-PLAYTESTS.md) · [Playtests](134-ARTISAN-PLAYTESTS.md) · Design proposal · 22 December 2026

Read [the contract](../AGENTS.md), [Genesis](01-GENESIS.md), [shared ownership](43-EXPANSION-INTEGRATION.md), [Quartermaster integration](https://github.com/Kgray44/The-Unwritten-Lands/blob/5854b20839ad9215f4c0a7ea215bae2bced5673c/docs/121-QUARTERMASTER-INTEGRATION.md) and [productive execution](44-PRODUCTIVE-EXECUTION.md). This design adds no second economy, save, machine clock, rope solver or vessel. Genesis Core admits shared interfaces, world changes, native assets, migration, integration and publication.

## Who decides

| Owner | Authoritative question | Artisan hands over |
|---|---|---|
| Verdant, Living Landscape and Core | Which source exists, where does it touch the world, and what changed? | A requested section, cut plane, clearance and source revision. Receive accepted geometry, removal and regrowth facts |
| Odyssey, Wilds and environmental simulation | Where does the water lead, what happened here and what habitat is protected? | Observed samples and permitted disturbance. Use common watershed, shelter, weather and event history |
| Quartermaster | Who may use the material, where is it, and what remains? | A feasible layout and operation request. Consume, move, claim, install and record through one authoritative inventory transaction |
| Artisan | What can this piece become and how will it differ? | Versioned pattern, measured profile, material requirements, safe alternatives, yields, work and resulting physical descriptors |
| Homestead | Can a rest, fixture or beam carry its use? | Support interfaces, fit, loads, clearance, proposed removal or replacement |
| Ingenuity and Tether | Is the connection valid and how much work or pull occurs? | Measured load, path, attachments and requested operation. Use actual shared line, power and brake state |
| Confluence and Driftwood | Where is water and how does this body move? | Approved hull, distributed mass, supported paddle, cargo and immersion geometry. One force application per effect |
| Wayfinder, Embodiment, Free Gaze, Field Camera and Journey | Who owns focus, hands, view, pages, maps and private media? | World-space targets, accessible verbs, drawings, outcomes and permitted attachment references |
| Living Lens, Optimization and Fidelity | What can be realized or simplified without changing facts? | Stable piece descriptions, contact bounds, sparse changes and repeatable before/after scenes |

Other proposals remain separate. [Under Sail](https://github.com/Kgray44/The-Unwritten-Lands/pull/99) may consume spars, knees and panels. [Kestrel](https://github.com/Kgray44/The-Unwritten-Lands/pull/95) owns actual flight. [Stillwater](https://github.com/Kgray44/The-Unwritten-Lands/pull/94) may add water sites. [Quill](https://github.com/Kgray44/The-Unwritten-Lands/pull/97) may inspect authored data. A future feature's absence cannot block a useful shore trial.

## Versioned information at the seams

Reuse admitted types. These are required facts, not new classes.

- **Source section** carries world, stable member, growth generation, revision, local frame, usable intervals, bounded cross sections, revealed defects, ownership and protection references. Keep unexplored truth server-side. Equivalent views share the same section across LODs.
- **Pattern revision** carries scale, roles, orientation restrictions, tolerances, supported operations, substitution policy and expected test. A shared copy contains no private observations or claims. Pin the exact revision for active jobs.
- **Transformation proposal** references exact items or allowed lots, expected revisions, geometric partitions, supporting tools, dry and moisture budgets, output supports, work bounds, losses, temporary custody and an expiry. A preview is disposable.
- **Work checkpoint** references the Quartermaster job, current stage, accepted work, intermediate form, active support, stop reason and last result. One physical piece can have only one active destructive operation. The final component stores its physical descriptor and sparse ancestry in the existing records.
- **Evidence** includes units, conditions, approximation range and source revision. Do not present measured, inferred and unknown as interchangeable. Use bounded integer inventory quantities with explicit residual handling, checked conversions and SI solver inputs.

## A cut, including interruption

1. Resolve actor, world generation, target, focus, distance, source access, tool availability, supports and known revisions on the authority. A client sends intent with a unique request identity. Standalone uses the same validation. Reject nonfinite geometry, excessive subdivisions, negative work, overlap, impossible fits or mismatched units.
2. Produce a preview. Recheck actual clearance, rights, reservations, job and destination at commitment. Acquire related claims in a stable order. Protect marked pieces. Stale requests get one updated permitted alternative. No automatic reduction or substitution beyond the player's policy.
3. For an immediate cut, atomically retire or revise the source, create remaining segments, record removed material and losses, install custody and write a receipt. For a longer job, commit the actual intermediate and its single custody at each physical checkpoint. Begin independent motion only from a durable supported transition. Never deduct the same material again on completion.
4. Publish visible consequences from the committed result. Exact retries return that receipt after checking access. A different payload reusing the identifier fails. Use a persisted replay boundary for old requests when receipts expire. Recovery restores the last consistent transaction. Never combine a restored standing tree with its harvested trunk.
5. Rebuild presentation, support and solver state from the accepted record. Revalidate safe continuation. A suspended load requires confirmed supports. Otherwise recover at the last valid support or a disclosed recovery hold. Do not pay out an entire machine order on reconnect.

| Interrupted here | Expected after reconnect or cold load |
|---|---|
| Template only | Original piece, no consumption, reopen or recalculate |
| After committed separation | New sections only, correct stump and loss, no second cut |
| During a fall or tow | One detached body under a qualified restore or safe recovery path, no dangling duplicate line |
| During a batch | Completed units plus one real intermediate, untouched stock released or reserved as agreed |
| After launch | One vessel and one paddle under their current owners. Occupancy revalidated separately |

## Compatibility and scale

The [First Delivery return](https://github.com/Kgray44/The-Unwritten-Lands/pull/101) reports a bounded fixture and selected C++ checks. Its private crate, fixed record and test stock are not a general inventory API. Reinspect the Core-admitted head. Reuse shared length, claim and replay semantics where available. Preserve [the original crate test](https://github.com/Kgray44/The-Unwritten-Lands/blob/5854b20839ad9215f4c0a7ea215bae2bced5673c/docs/122-QUARTERMASTER-PLAYTESTS.md) without expanding its grants. If the live transaction boundary is missing, isolate a portable geometry and conservation test and state exactly what remains unbound.

Keep untouched members procedural. Persist sparse deltas for changed sources, active jobs, meaningful history and occupied locations. Realize nearby supported sections on demand. Use bounded cross sections, simplified distant contacts, sleeping settled pieces and aggregate small debris. A camera cut cannot change physical readiness. Run off-screen work only to a provable checkpoint. Stagger reconstruction outside the immediate contact region. Keep native editable profiles, tools, visual variants and fallback assets. Protect artist-authored changes and current packaging policy.

Old saves without Artisan remain valid with no granted stock. Preserve original generator identity and explicit migrations. Unavailable definitions retain identity and custody in a recoverable inactive form. Reject corrupt records without overwriting the last valid save. Compare a clean profile, migrated copy, cold reload, late join and an interrupted write. Measure changed bytes, active bodies, frame distribution, replication and recovery time against the same untouched route.

## Admission

For a future authorized implementation, select one complete return in [guide 132](132-ARTISAN-TREE-TO-WATER.md), identify the actual editable leaves and ask Core only for necessary shared interfaces. Keep the existing boat route, photography and unrelated development usable. Report the source SHA, scene, controls, what functioned, what was simulated in isolation and the first missing integration. Do not start seven parallel assignments from this guide.
