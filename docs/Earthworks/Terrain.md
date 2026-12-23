# Terrain, saves and shared edits

[Earthworks](README.md) · [Material accounting](Materials.md) · [Living ground](Living-Ground.md) · [Qualification](Field-Tests.md)

## One question for the first prototype

Can an explorer stand on a trail directly above a second explorer inside a player-cut passage, cross a region boundary with a loaded barrow and return after a restart to the same floors and supplies? Test this before selecting the long-term terrain backend.

A single elevation per horizontal coordinate cannot represent a roof, a tunnel floor and the trail above it. Keep the existing surface path for compatible queries. Introduce an explicit three-dimensional contact query for modified ground. Do not silently reinterpret the old height as the only floor.

## Decide by experiment

Compare candidates on the same seeded hillside, edit trace, hardware and camera route. Hold world scale, material quality, contact precision and viewing distance constant. Capture a no-edit baseline.

| Candidate | What to try | Risk to measure |
| --- | --- | --- |
| Existing surface terrain | Keep an unmodified control and try a shallow surface cut | Establish normal cost and surface fidelity. Cannot alone qualify the through-cut. |
| Hybrid terrain | Preserve distant and untouched surfaces. Convert affected areas and a border to sparse, editable volumes. | Handoff at the seam, removal of the old collider and surface, new holes at distance, transition cost and save complexity |
| Tiled volumetric terrain | Derive a solid field from the same geographic recipe, use sparse bricks, material fractions and adaptive detail | Memory, small features, meshing, contact cooking time, far silhouettes and authoring |
| Existing licensed Unreal solutions | Evaluate eligible tools against the same edits, persistence, networking and packaging tests | Version support, source access, redistribution, offline use, authoring, cost, exportability and vendor dependence |

The hybrid is a first candidate. No vendor, cell size, skill requirement, runtime dependency or migration is selected. A density or signed distance field can represent shape. Keep measured material composition separately. Smoothing a field value is insufficient to prove conservation. Compare sharp ledges and clean masonry cuts as well as rounded earth. Choose the least costly candidate that passes the through-cut, conservation, visual, save and editor checks. If none passes, retain the existing world and report the failing cases.

## What constitutes ground

1. **Original geography.** Use [world generation](../03-WORLD.md) and [Terra](../47-VERDANT-TERRA.md) for the original surface and fields. Bind the world ID, recipe, generator, terrain producer, datum, axes, extent, material catalogue and authored revision. A seed alone cannot identify a world.
2. **Authored overrides and rights.** Preserve native editor work, landmarks, region protections, build claims and protected volumes. Distinguish a protected feature from an ordinary editable formation. Keep runtime changes separate from source assets.
3. **Committed changes.** Compose ordered regional modifications over that base, including removed solids, placed strata and their provenance, soil state and support changes. Suppress replaced generated objects by stable ID. A tunnel through an authored rock needs an editable representation of the rock or an honest limitation before work begins.
4. **Derived state.** Generate render meshes, collision, contact surfaces, occlusion, habitat, navigation, maps and distant views from a consistent revision. Rebuilding a cache never awards supplies, regrows removed plants or resets a filled cut.

Use world-space metric coordinates with explicit conversions at Unreal boundaries. Define ownership of shared samples, vertical ranges, negative coordinates, seams, halos for normals, and edge transitions between different resolutions. Use a single canonical volume for accounting where two regions overlap. Mask replaced base triangles and old collision exactly once. Preserve an untouched control outside the affected neighbourhood.

### Queries and contact

A caller supplies position, direction, reach, query purpose and any previous support or water-body handle. Return the relevant solid and void intervals or ordered hits, surface point, normal, material, inside/outside state, support ID, revision and validity. Distinguish missing data from open air. Sampling from the sky remains useful for rainfall, while a footstep, boat keel, ceiling test, grapple or underground pool needs its own local interval.

Sample the same geometry for feet, wheels, tools, rope anchors, post holes, water beds, home support and placement previews. Revalidate headroom, entry, exit and recovery inside the cavity. A dry cave below a lake stays dry until a real hydraulic connection or permitted seepage exists. Camera cuts and quality changes cannot move a player to another stratum.

## From intent to one committed edit

These are proposed data responsibilities under [shared integration](../43-EXPANSION-INTEGRATION.md), not existing APIs.

| Record | Required facts |
| --- | --- |
| Intent | World, command ID, actor, tool and mode, target, footprint or guided reference, visited revisions, source/destination choices and rule revision |
| Resolved proposal | Actual bounded shape change, affected regions, protected intersections, layer quantities, selected members/lots, support and hydraulic effects, capacity and work cost |
| Durable result | Authoritative sequence, before/after revisions, changed solids and dependencies, material transfers, parent history, water and support changes, reason for any partial result |
| Client response | Accepted extent and receipt or refusal reason, committed revisions, pending regions, safe continuation and correction eligibility |

1. The standalone authority or listen host receives an intent. Validate finite numbers, size, reach, occlusion, tool state, ownership, protected boundaries and world rules. Clients may preview and predict cosmetic motion. Only the authority decides material yield.
2. Acquire affected regions and stocks in stable order. Check revisions again, including downstream effects, load paths, occupied spaces and destination access. Reject or re-preview stale work. Resolve identical retries to the original result. Reject a reused ID carrying a different request.
3. Stage the bounded change. Balance [materials](Materials.md), reserve destinations, agree changes with water and support owners, prepare collision and the matching visible surface. Failed preparation releases reservations. Keep the prior coherent world in use until the replacement is ready.
4. Commit one recoverable transaction covering all affected regions and supplies. Publish matching contact, geometry and authoritative dependencies at a safe boundary. A crash must recover the old or new complete state. Never let a newly dug hole retain the old invisible floor or pay the same cart twice.
5. Send ordered changed state to affected clients. Hold unsafe contact until the matching collision is ready. Reconcile prediction. On gaps or late join, apply a versioned snapshot plus the missing accepted changes. A repeated packet cannot harvest twice. A distant viewer gets a consistent lower-detail representation.

A long road is a succession of bounded sections. Display completed, pending and blocked work. Do not commit half of an indivisible tunnel seam, stock transfer or hydraulic opening. If a player moves into a proposed cut, stop before committing the unsafe portion.

## Save, stream and return

Use Core's [versioned save path](../07-ARCHITECTURE.md) and future Continuum region storage. Keep the waymark a bounded entry point. Do not put an unbounded world edit log in the existing position checkpoint. Persist a validated regional manifest, compatible snapshots and a bounded change tail, with a commit sequence shared by inventory, terrain, water and structures. Make backup and staged replacement part of the first prototype. A memory-only demo gets a separate status.

Compact only after verifying equivalent shape, layer quantities, membership, history links and resulting revisions. Keep history needed for active objects, corrections and ownership. Store the canonical outcome or pin the exact replay version. Never rerun historical tools with today's tuning. Validate lengths, references, quantities and version compatibility before admission. Preserve prior generations on failed migration or an unknown format. Offer explicit migration of a copy or the original supported world. No automatic seed regeneration under an old home.

Atlas or the existing region owner streams edits before admitting movement. Cover all players, moving machines, water connections, falling bodies and fast approaches from every direction. Keep unloaded parcels and analytical transfers accounted for. Use [Living Lens](../27-LIVING-LENS.md) for presentation. Seeing a place cannot control whether a dam exists. If coverage falls behind, hold the committed edge and signal pending work. Never expose an unedited replacement briefly.

## Undo is another validated change

Preview cancellation costs nothing. For a committed stroke keep a bounded inverse, affected revisions, exact stock references and ownership. Group a held gesture for convenience. Check every affected part before reversing it. Release the same material from the original destination and restore the original ground, water and support only if still compatible. Record the reversal and consume the right to apply it again.

If a companion has built on the fill, a rock has become bricks or water has left the basin, explain the conflict and offer a new repair plan using available supplies. Do not roll back someone else's work, recall used stone from a fireplace or delete downstream water. World backups are separate from ordinary undo. A reduced history limit must never erase the land or its material ancestry.

## Integration boundaries

| Partner | Responsibility |
| --- | --- |
| Genesis Core, Continuum, Atlas and Fellowship | One authority for identity, admission, regional change ordering, streaming, persistence and replication. Core controls integration and publication. |
| Living Landscape, Verdant, Odyssey, Underworld and Echoes | Original formations, placement, caves and historical context. Recompute affected facts while preserving a player's alterations. |
| Earthworks | Tool and grading intent, editable shape proposals, measured cuts and fills, exposed faces and terrain-specific checks. |
| Material Science, Quartermaster and Artisan | Shared definitions, custody and provenance, processing and recipe outputs. Never create a second inventory. |
| Confluence, Stillwater and Core Hydrology | Water identity, storage, connected flow, sediment, accepted boundary changes and consequences. |
| Homestead, Infrastructure, Ingenuity and Tether | Building supports, permanent routes, machines, power and anchors. Validate consequences before ground moves. |
| Touchstone, Embodiment, Traverse, Wayfinder and World Rules | Common input, contact, movement, survey presentation, accessibility, settings and permissions. |
| Succession, Solstice, wildlife, audio and rendering | Disturbance, growth, weather, habitat, acoustics, appearance and measured cost on the revised site. |

Future names identify intended collaborators. Where a system is absent, expose the missing dependency, keep the independent dry test viable and do not award integrated credit for a substitute.
