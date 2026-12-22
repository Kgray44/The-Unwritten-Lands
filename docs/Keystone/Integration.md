# Integration, migration and duplicate prevention

[Keystone](README.md) · [Registry](Registry.md) · [Expansion contracts](../43-EXPANSION-INTEGRATION.md) · [Field tests](Field-Tests.md)

## Reuse the work already underway

These are design inputs from open proposals at review time. Do not assume every path exists on main. Reconcile against the admitted revision before writing an adapter.

| Evidence | Required bridge |
| --- | --- |
| [Quartermaster Q04](https://github.com/Kgray44/The-Unwritten-Lands/blob/e9f0c3fa9e01fef85b0612a757bfb43792380c9c/docs/118-MATERIALS-AND-MEMORY.md) and [individual history](https://github.com/Kgray44/The-Unwritten-Lands/blob/ed779eff8b0d7e2d898195199caf1deb7de68d1a/Source/UnwrittenLands/Quartermaster/IndividualHistory.h) | Resolve the existing numeric material key through a pinned catalogue map. Preserve each ItemRef item/history pair, protection, reservation and stack revision. Page size cannot cap the world. |
| [Material moisture](https://github.com/Kgray44/The-Unwritten-Lands/blob/ed779eff8b0d7e2d898195199caf1deb7de68d1a/Source/UnwrittenLands/Quartermaster/MaterialMoisture.h) and [record codecs](https://github.com/Kgray44/The-Unwritten-Lands/blob/ed779eff8b0d7e2d898195199caf1deb7de68d1a/Source/UnwrittenLands/Quartermaster/QuartermasterRecords.h) | Preserve dry grams, dry-basis parts per million, time, energy budget and bounded record validation. Supply properties to the existing interval calculation. Never run a second drying clock. |
| [Artisan material choice](https://github.com/Kgray44/The-Unwritten-Lands/blob/ed779eff8b0d7e2d898195199caf1deb7de68d1a/Source/UnwrittenLands/Artisan/MaterialChoice.h) | Project qualified data into Family, DryDensityKgM3, AlongPa, AcrossPa, Workability and Damping where applicable. Preserve its bounds and directional comparison. That comparison alone cannot certify a load rating. |
| [Practice integration #105](https://github.com/Kgray44/The-Unwritten-Lands/pull/105) | Reuse the material journal and glider practice seams for comparisons. Keep practice data isolated. Require a separate ordinary-world save test. |
| [Earthworks](https://github.com/Kgray44/The-Unwritten-Lands/pull/109) and [Causeway](https://github.com/Kgray44/The-Unwritten-Lands/pull/111) | One geology and stock mapping. Preserve dry solids, pores, moisture, cut and fill, route standards, bridge limits and repairs. |
| [Weatherglass and instrumentation](https://github.com/Kgray44/The-Unwritten-Lands/pull/110) | Resolve effects from dated local conditions. Keep live signals, stale or missing readings, predictions and thresholds distinct. Changing units cannot actuate a relay. |
| [Touchstone and Traverse](https://github.com/Kgray44/The-Unwritten-Lands/pull/107), [Hanami](https://github.com/Kgray44/The-Unwritten-Lands/pull/108), [Headway](https://github.com/Kgray44/The-Unwritten-Lands/pull/112) | Use shared contact, grip, handling and species definitions. Keep decorative petals distinct from collectible stock. Link inspected evidence into one journal. |

## Boundaries

| Owner | Writes | Reads from Keystone |
| --- | --- | --- |
| Keystone | Versioned definitions, standard interfaces, quantity and response vocabulary, resolver and provenance | Reviewed source data and qualified measurements |
| Core and future Continuum | World identity, canonical entity, revisions, permissions, transactions, saving, migration and replication | Pinned manifest, compatibility and typed state |
| Verdant, geography, Echoes and Succession | Placement, deposits, parentage, growth, removed candidates and historic fixtures | Eligible forms, materials and generator constraints |
| Quartermaster and Artisan | Custody, reservations, member history, stock, processes, transformation receipts | Physical properties, usable state, form and dimensions |
| Ingenuity, Tether, Homestead and infrastructure | Working part catalogue, fitting, placement, support, graph, actual loads and devices | Interfaces, limits, materials, mounts and units |
| Confluence, Driftwood, Undertow and Kestrel | Water, displacement, flight and vehicle state | Resolved shape, mass, inertia, fabric and surface data |
| Weather, Solstice, fire, Hearth and environmental owners | Exposure, heat, decay or combustion intervals, admitted sources and sinks | Response models, applicability and energy basis |
| Touchstone, Embodiment, Traverse and Vitality | Reach, grip, animation, movement and effort | Dimensions, balance, contact pair and condition |
| Wayfinder, World Rules, Explorer’s Journey and Field Camera | Settings, accessible display, access rules, observation and media privacy | Quantities, inspection descriptors and supported choices |
| Radiance, Fidelity, Resonance and optimization | Rendering, sound, effects, representation cost and visibility | Surface and event associations with quality fallbacks |
| Quill and native editor | Authoring, previews and disposable experiments | Searchable catalogue, dependency graph and validation |

One writer per state field. If two domains need to change it, the authority coordinates one command. A component can reference the same instance from a graph, container history and rendered mesh. Exactly one active custodian can spend it.

## Request, response and commit

- **Read** by world, pinned manifest, definition or instance, expected revision, operation, source time, direction, relevant condition and requested quantity. Return a typed value or interval, unit, applicable domain, evidence, revision and validity. Use an explicit reason for missing, stale, restricted or unsupported results. Filter hidden facts before sending them to a client.
- **Preview** fit, placement, costs and likely effects from the same snapshot. Expire on a relevant edit. Cancellation releases transient resources and leaves no physical change.
- **Commit** through the existing authoritative owner with a unique command key, expected world, entity and graph revisions, authorized actor and operation. Revalidate inputs, limits, custody and permissions. Atomically update physical state, references, receipts, inventory and energy or mass budgets. A repeated command returns the prior result. A stale conflicting command changes nothing.
- **Replicate** stable references, canonical quantities, state deltas and revision. Check compatible manifests on join and rejoin. A mismatched peer cannot guess a definition or perform a physical action until synchronized. Free local formatting never participates in compatibility. Rebuild transient views on unload, disconnect and restart.

## Rollout and old worlds

1. Inventory hard-coded constants, numeric IDs, data assets, local units, visual bindings, recipes and save versions. Map each old key with its original domain and schema. Equal numbers in different systems may mean different things.
2. Bind the smallest shared slice behind read-only adapters. Compare old and new answers under identical conditions, including uncertainty, mass, dimensions, gear fit and invalid data. Explain intended differences and retire private copies after parity. Keep unresolved consumers visibly limited.
3. Pin the manifest in the existing world descriptor. Keep legacy worlds on their original recipe or offer a reviewed migration on a copy. Track semantic definition revision separately from format and localized labels. A cosmetic rename must leave physics untouched.
4. Decode into bounded staging records. Validate IDs, aliases, dependency graph, quantities, ownership, member references, history, permissions and totals before replacement. Preserve unknown records and explain missing content. Disable affected operations or decline loading safely. Never substitute a convenient material or delete the item.
5. Compare before and after counts, distributions, mass and energy receipts, transforms, loads and structural margins. Test interrupted writes, retry and rollback. Retain a known-good snapshot. A second migration must leave the result unchanged.
6. Publish through Core on an admitted revision. Reconcile aliases, tracker totals and links against any concurrent proposals. Follow [productive execution](../44-PRODUCTIVE-EXECUTION.md). Do not block independent deliveries on the entire programme.

## Proposed GitHub checks

Run fast catalogue validation locally and on applicable pull requests, including the proposed combined tree. Reuse the same validator for the editor and import preview. Treat all rules below as future implementation work.

| Result | Trigger | Feedback |
| --- | --- | --- |
| Fail | Duplicate canonical key, alias conflict or cycle, undefined reference, unregistered physical content, malformed schema, impossible bounds, missing required property or mismatched dimension | Point to both paths, field, expected unit or definition and nearest valid example |
| Fail | Contradictory interface, missing compatibility fixture, unmapped published ID, incompatible save without migration, orphaned live part, unbalanced transformation or duplicate payout | Show the failing action and before/after receipts |
| Fail | Unexplained physical value change, missing provenance or required impact record, unauthorized private definition in a controlled source | Identify owner, consumers and required version or justification |
| Review | Similar names, overlapping forms or property sets, suspicious copied constants, provisional values, unusually wide tolerances | Compare candidates side by side. Reuse, alias or document the distinct invariant. Do not auto-merge lookalikes. |

Check declared registries and generated bindings mechanically. Arbitrary numeric literals need contextual review. Include one test with two independently valid branches adding competing twigs. Fail an exact collision on combination. Flag a renamed lookalike for review. Keep validation scoped, deterministic and free of runtime network dependencies.
