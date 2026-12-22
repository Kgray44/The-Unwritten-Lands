# One definition, many individuals

[Keystone](README.md) · [Material library](Materials.md) · [Integration](Integration.md) · [Tests](Field-Tests.md)

## The distinction that matters

| Layer | Example | Owns |
| --- | --- | --- |
| Material definition | `material.wood.oak` | A family or qualified grade, directions, property models, reference conditions and sources |
| Object definition | `object.natural.twig` | The form, applicable materials, dimensional rules, permitted variation, actions and representation choices |
| Individual | A particular curved piece from a particular tree | Its stable world identity, actual material revision, realized geometry, condition and history reference |

A component is a specialized object with interfaces. A composite references constituent parts or layers. A recipe describes a transformation. A mesh represents something. None of those roles grants a second inventory identity.

### Three twigs on the same page

These illustrative observations all resolve to `object.natural.twig`. Diameter here is a representative measurement along the taper. Moisture is water mass divided by dry mass.

| Property | A | B | C |
| --- | ---: | ---: | ---: |
| Material | Birch | Oak | Pine |
| Length | 180 mm | 240 mm | 150 mm |
| Diameter | 6 mm | 9 mm | 5 mm |
| Moisture | 12% | 47% | 8% |
| Curvature | Slight | Moderate | Slight |
| Bark coverage | 90% | 100% | 40% |
| Observation | Dry | Fresh | Weathered |

Twig B can dry without turning into a new type. A forked mesh can represent B if its geometry fits. Birch and oak can share the form while drawing different properties. A short piece of sawn dowel shares neither the growth history nor necessarily the handling rules of a twig.

## Contributor decision tree

1. Search by canonical ID, alias, localized name, family, silhouette, intended use, material and interface. Search open changes as well as the current branch. Record the nearest matches.
2. **Same thing, different appearance?** Add a mesh, finish or source mapping. **Same form, different species?** Bind an eligible material. **Different wetness, wear or dimensions?** Change instance state or the bounded generator. A recipe wanting dry kindling asks for suitable condition, never a private dry-twig class.
3. **Different function or geometry with lasting rules?** Propose one new definition with a distinct invariant. A log can be sawn into planks. A spur gear has a tooth profile. Give the new form a consumer and a test.
4. Reconcile simultaneous proposals on the combined Git tree. Pick one canonical ID. Remap both consumers and retain an alias for any published legacy spelling. Record why nearby definitions really differ. Never resolve collisions by load order.

## Proposed records

These are contract fields for implementation review. Keep one authored source and derive runtime tables, editor search and reference pages from the same revision.

| Record | Required information |
| --- | --- |
| Catalogue release | Schema revision, immutable manifest identifier, sorted entries and revisions, dependency versions, deterministic content digest, supported migrations |
| Definition | Permanent namespaced ID, kind, revision, owner, localization keys, bounded traits and allowed references, source and status |
| Property | Quantity kind, SI basis, applicability, method, range or model and valid domain, provenance, confidence and revision |
| Form | Geometry and mass method, material slots, scale and variation envelope, interface references, supported interactions, derived views, fallback presentation |
| Generator | Version, stable source key, distribution and correlations, exclusions, bound checks, fallback and promotion rule |
| Resolved instance | World and instance key, type and material revisions, shape or reproducible shape reference, state time and revision, custody and provenance references |
| Response binding | Surface pair or event, state inputs, rendering, audio and debris references, quality fallbacks, rights and asset revision |
| Migration | Old key and version, new key and version, transform, unknown handling, compatibility fixtures, recovery plan |

Use stable lowercase dotted IDs such as `object.natural.branch`, `object.natural.log`, `object.manufactured.plank`, `material.metal.copper`, `material.alloy.steel.carbon`, `component.mechanical.gear.spur`, `component.mechanical.bearing.ball` and `component.electrical.conductor`. Names are proposals pending reconciliation. No locale, asset path, team, array position or mutable balance value in a key. Never recycle retired keys. Resolve aliases to one terminal definition and reject cycles. Specialized grades inherit explicit defaults with field-level source traces. Reject contradictory inheritance and unbounded nesting.

### Worked resolution

For B, resolve the world's pinned definition and generator, then the source tree's qualified oak material, taper, bark and bend. Apply realized dimensions, grain, defects and recorded moisture. Query the property for the requested direction, temperature and operation. Return the value or interval, unit, method, validity and source revision. A missing grain assessment can support a rough mass estimate while leaving structural suitability unknown. Never invent a precise strength to fill an empty field.

A correction to the oak model affects eligible consumers through one revision. A historical instrument reading retains its recorded value and method. A change to a display label leaves the ID, saved state and simulation untouched.

## Natural generation that survives a return visit

- Use the world recipe, stable parent or deposit identity, local sample key and generator revision. Derive independent named random streams for shape and cosmetic detail. Player order, thread order, camera, frame time and foliage quality must not affect the physical result.
- Respect correlations. Source species constrains wood, the parent limb constrains diameter, growth guides the bend and grain, shelter and rain affect moisture, and exposure influences bark and decay. Reject impossible combinations. Bound retries and use a documented valid fallback.
- A distant scatter can be decorative and explicitly non-harvestable. A harvestable candidate carries a reproducible key. On first meaningful interaction the authority claims that key, records the realized properties and suppresses the original spawn in one transaction. Two simultaneous grabs yield one item.
- Pin the generator or bake necessary realized facts before an update. Persist changes, removals and regrowth events. Regrowth receives a new identity. Streaming, graphics changes and a new mesh cannot put yesterday's twig back on the ground.
- A bundle is a view over members. Retain selection, history, protection and reservations through sorting or splitting. Group by compatible materials and conditions. A summary such as “mixed moisture” must not average away the only dry piece. A wet member can move to a different group without losing its ID.

## Cost by use

| Situation | Work to perform |
| --- | --- |
| Distant floor | Instanced representation and sparse change records |
| Nearby candidate | Resolve needed fields lazily, cache by relevant revisions |
| Held or stored | Preserve realized identity and condition, sleep inactive bodies |
| Installed or stressed | Activate only relevant contacts, structure or circuit calculations |
| Burning or drying | Advance bounded environmental intervals with actual inputs |
| Unloaded region | Compact records and validated catch-up at meaningful events |

Downgrading detail must preserve authoritative outcomes. Compare nearby and distant paths at the same world time, including the instant a rack fills or a power supply stops. Budget and measure memory, query time, save growth and promotion spikes before increasing density.
