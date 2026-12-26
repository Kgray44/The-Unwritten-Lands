# 121 · One set of possessions

[Quartermaster](115-QUARTERMASTER.md) · [Effortless Realism](114-EFFORTLESS-REALISM.md) · [Previous](120-SUPPLY-NETWORKS.md) · [Next](122-QUARTERMASTER-PLAYTESTS.md)

**Q01–Q06 · Proposed integration contract**  
Read [the implementation contract](../AGENTS.md), [Genesis](01-GENESIS.md), [architecture](07-ARCHITECTURE.md), [player authority](04-PLAYER-NETWORK.md), [shared contracts](43-EXPANSION-INTEGRATION.md) and [execution policy](44-PRODUCTIVE-EXECUTION.md). These are behavioral requirements and proposed records. Adopt existing type and command names after inspecting the admitted source. Core owns shared interfaces, authoritative integration, save migration and publication.

## One writer and many views

A rope can be on a hook, in a kit, on a drum or installed in a machine. One durable record supplies its identity and its remaining physical length. Equipment, workshop, ledger, carrier and line solver must agree on where it is. A blueprint, shortcut, drawing, component preview or distant shelf is a view or a request. It cannot grant the object.

| Proposed record | Minimum durable facts |
|---|---|
| Definition | Stable type and revision, permitted forms, units, allowed attachments, shape, mass rules, appearance references and fallback |
| Instance or interchangeable lot | World-scoped ID, definition revision, quantity in declared units, current form, condition, revision and optional individual properties |
| Custody | Exactly one parent edge with location or slot, pose, handling state, support and access policy reference. Roots include a person, container, world support, carrier, installed assembly or recovery hold |
| Container or rack | Shell, aperture and bays, load limits, restrictions, pinned arrangements, seal, local area membership and ordered filters |
| Claim | Project, item or lot, quantity or exact segment, authorized holder, state and version. Separate temporary interaction leases and inbound space holds |
| Plan and job | Versioned recipe, compatible substitutions, assigned inputs, permission scope, staged outputs, operation checkpoint, work consumed and cancellation result |
| Shipment | Container or bundle ID, route and leg, confirmed support, allocations, last safe checkpoint, destination, failure reason and revision |
| Memory | Chosen label, protected flag, sparse lineage, permitted place reference and private attachment handles |
| UI preferences | Local presentation, preset references, sorting, accessible actions and assists. Never a source of goods |

Use bounded integers for counts, grams, millimeters, square millimeters and declared liquid units when appropriate, with explicit conversions and deterministic residual policy. Derive SI solver values at the physics boundary. Validate finite numbers, positive dimensions, range, limits, compatibility and overflow before committing. Distinguish count, mass, length, area and envelope volume. Store usable segments and geometry when totals are insufficient.

### Invariants

- A live instance has one durable location. One object cannot be both held and mounted. An item cannot contain itself or an ancestor. Bound depth, children, payload size and traversal cost. Reject a cycle or impossible parent graph before mutation.
- A container's gross mass is its own plus descendants once. Its parent counts only its outer envelope. Recompute affected ancestor totals in a single revision before publishing loads. Derived caches must be rebuildable from the graph.
- Exclusive claims cannot overlap or exceed compatible stock. The same units moving from reserved to staged never acquire a second hold. Free quantities stay nonnegative. Destinations reserve capacity independently.
- An ordinary move conserves identity and quantity. A split retires or revises the parent with traceable children. Merge only fully equivalent unprotected goods. A cut, burn, sale if later supported, repair or recipe records inputs, outputs, explicit losses and relevant environmental exchange. An installed item is already accounted for.
- Creative supply is an explicit separate source. Preview items and isolated review grants cannot enter a finite economy. Converting a world requires a disclosed policy for existing creative builds and salvage. Preserve ordinary saves by default.

## Command and recovery

Use one authoritative execution path in standalone and listen-server play. Clients request intent and may preview a ghost. The authoritative world validates quantities, distance, access, collision, load, availability, energy and final disposition. A client cannot assert trusted mass, ownership, output or a completed route.

1. Submit a world and actor identity, unique command ID, operation, expected revisions, source, destination, relevant item IDs, requested amount, treatment of partial results and any approved alternatives.
2. Authenticate the actor and rights to see, withdraw, deposit, edit, operate or share separately. Resolve the current world and compatible records. A stale command receives a fresh permitted summary. Reject reused IDs with different payloads.
3. Acquire affected records in stable order or use equivalent optimistic revision checks. Validate all changed ancestors, destination space, local reach, mount and support. A transfer cannot deadlock two people swapping equivalent bins.
4. Produce a bounded proposed change set. Whole-crate moves, equipment swaps, unique cuts and assembly installation are all-or-nothing. A bulk deposit can commit a disclosed subset with one receipt. Before committing, recheck volatile support and permissions.
5. Persist the change and replay result together through Core's recoverable world path. Apply each solver handoff at one agreed boundary. Publish one revision and a filtered result including moved, skipped, remaining, reason and safe follow-up. Animation follows the accepted state.
6. Retry with the same identity returns the same outcome. Preserve sufficient deduplication state across save and reconnect. Reject expired unknown retries until state is refreshed. A lost reply cannot mint a second board.

**Long moves.** Do not hold a database-style lock through an entire trip. Commit explicit changes of support. A crane takes custody at lift, carries the real load and hands off only at an accepted landing. Persist the shipment, progress, energy already spent and last proven support together. Recover by resolving the current checkpoint exactly once. A rejected landing leaves the rig responsible. A cancel after departure is a controlled return, never rollback of distance and work.

**Undo and interruptions.** Reverse a simple move if all affected revisions, permissions, nearby capacity and identities remain valid. After a cut or use, offer actual salvage. If a press is cancelled before commitment, remove only the preview. If a client disconnects, release temporary input ownership safely. Preserve persistent project claims. A consent-dependent handoff without acceptance leaves its source unchanged.

## Save protection and privacy

Extend the existing versioned world header and entity deltas. Use stable IDs independent of mesh instance index, streaming cell lifetime and UI order. Validate ownership, parent graph, unique membership, references, recipe version, coordinate frames and claims on a staged copy. Preserve the previous known-good save. Unknown newer versions open safely or fail with a readable reason. Do not silently rewrite a generator, remove unknown goods or manufacture compensation.

- Legacy homes, wardrobes, canoe visits, camera tools, workshop fixtures and reel kits retain their behavior. First attach inventory as an opt-in compatible addition. Resolve the existing equipment source and stable identity before importing anything. A repeated migration has zero extra grants.
- A missing mesh displays a substitute with exact item data. A missing definition keeps a protected opaque record until resolved. Quarantine ambiguity with the original record intact. Do not infer a duplicate merely because its mesh failed to load.
- For invalid placement, resolve to a validated nearby support, then the last safe same-area support, then an access-controlled recovery hold with the original identity and an audit reason. Grant a claim only after absence from other supports is verified. No remote recovery from a valid cache. Emergency vessel return reconciles crew, gear and cargo atomically.
- Persist authored names as bounded text. Share only permitted summaries and deliberately published copies. A photo handle, private note, undiscovered place, seed or machine-local file path must never leak in a manifest, replicated diagnostic or public artifact.
- Scope replication by authorized interest. Send changed revisions and visible summaries, fetching detail on permitted inspection. Reconnect with an authoritative snapshot and ordered deltas. Invalidate cached permissions and remove private details immediately on revocation.

## Integration map

| Existing surface | What crosses the boundary | Ownership to preserve |
|---|---|---|
| [Core](07-ARCHITECTURE.md), [co-op](04-PLAYER-NETWORK.md) | Commands, stable IDs, claims, permissions, persistence and recovery | One authoritative world and migration path |
| [Embodiment](20-EMBODIMENT.md), [Identity](38-IDENTITY-WARDROBE.md), [Field Camera](31-FIELD-CAMERA.md) | Mount, grip, pose, occupied hands, clearance, appearance and chosen photo | One character and equipment path. Cosmetic changes cannot move stock |
| [Wayfinder](53-WAYFINDER-II.md), [Explorer](37-EXPLORERS-JOURNEY.md) | Inspectable views, action mapping, remembered pack, pattern and discovery references | Local UI, journal privacy and known geography |
| [Verdant](54-VERDANT-II.md) and landscape composition | Persistent harvestable identity, valid source geometry, habitat exclusions, removal and regrowth | Canonical world edits. Geography informs optional routes |
| [Homestead](40-HOMESTEAD.md) and crafting | Supports, local work areas, material requests, [one installation receipt](Architect/Integration.md) and salvage that excludes free-origin stock | Placement, structure, building rights and recipe rules |
| [Ingenuity](45-PHYSICAL-ENGINEERING.md), [Tether](62-TETHER.md) | Configured parts, displaced equipment, line paid out, cargo mass, hooks and power | Existing reel and workshop authority, physical line and machine solvers |
| [Driftwood](42-DRIFTWOOD.md), [Confluence](33-CONFLUENCE.md) | Secured loads, support changes, body coordinates and emergency handoff | Vessel dynamics, water and grounding queries |
| [Kestrel proposal](95-KESTREL.md) | Back mount, harness compatibility, mass and center | One flight contribution. No new movement controller |
| [Performance](25-PERFORMANCE-ARCHITECTURE.md) and fidelity | Visible quantity bands, coarse envelopes, awake sets, cost and motion evidence | Readiness and stock independent of camera or graphics preset |

### A reel is the integration test

Inspect the existing reel kit before any migration. An installed line paid out from 30 m to a 12 m free span leaves 18 m on the drum in a simplified zero-slack fixture. It does **not** grant 12 m to the backpack. Actual usage includes routed and slack length as the existing solver defines it. Preview another drum, cancel, disconnect, reload and verify the old configuration exactly. A committed swap releases the old part only after validating destination space and safe unloaded state. Use existing authority for refit, tension, brake, torque and line state. Never monetize trial fixtures as harvestable goods.

## Cost, authoring and rollback

Expose type definitions, tolerances, assistance defaults, filters, comfortable loads and scenarios through native editable project assets. Keep ledger data small and consult indexed changes. Represent common piles with instances or bounded fill states. Wake individual bodies for handling, contacts and live machines. Sleep supported cargo, keeping collision and mass where gameplay requires them. A viewer or streaming transition must not advance an extra tick. Profile a quiet home, dense warehouse, active pier and moving network with zero, one and two observers. Capture frame time distributions, memory, save size, load time, actor counts and replicated bytes against matched baselines.

Admit each capability separately. If disabled, stop new related commands, finish or safely hold existing moves, retain all records and offer recovery inspection. Keep the last compatible reader and prior save. Preserve walking, building, existing workshop, paddle, camera and creative paths. Core coordinates shared changes and qualification. No engine fork, new service, independent publisher, worker startup or general release gate follows from this design.
