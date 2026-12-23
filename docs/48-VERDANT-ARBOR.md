# 48 · Verdant V2 — Arbor · Procedural botanical assets

[46](46-VERDANT.md) · [13](13-VISUAL-FIDELITY.md) · [15](15-ENVIRONMENTAL-SIMULATION.md) · [36](36-LIVING-LANDSCAPE.md) · [51](51-VERDANT-QUALIFICATION.md). PVE-style creation, not world placement. Existing native assets, rooted patch/meadow systems and wind are retained and consumed via grants. Arbor creates the plant; Biosphere decides its location; Core determines canonical interaction and other players' shared state.

> **First spruce.** At fixed accepted stems implement [directional crown architecture](78-LIVING-CANOPY.md#grow-a-convincing-crown). Compare live depth, interior sprays and tapered boughs under competition. Hand V3 an envelope and V4 a reference silhouette. Preserve signed support and compare tier coverage from below. Use the [maturity ranges](78-LIVING-CANOPY.md#tree-height-and-maturity). Return root-to-tip metres, diameter at a declared height, live base, crown depth, directional reach, sway allowance and trunk support separately for each form. Author taper, root flare and connected branches at mature scale. Retain leaf size and bark grain across tiers.

## Library and creation pipeline

Author native species-level parameters: botanical structure, proportions, growth habit, substrate, canopy/sun/moisture/exposure suitability, leaf/needle geometry and seasonal traits. Start with striking original temperate conifer, broadleaf and undergrowth families; expand to white pine/spruce/hemlock, sugar maple, birch, oak, willow, saplings, ancient/deformed/damaged/dead variants, fallen wood, rooted logs, shrubs, ferns, moss, lichens, mushrooms, reeds, grasses and flowers. Validate species plausibility visually using permissible reference sources; do not claim every species implemented at once. Age and annual appearance data need not imply simulation.

- Curved tapering trunk, bark detail with proper scale, root flare/irregular outward roots, branches with hierarchy, asymmetrical growth and variable canopy outline, realistic branch angles, fine branching, individual needles/leaves or appropriately efficient clustered representations.
- Reusable subcomponents and seeded variants with stable asset keys; native PVE/PCG authoring or Blender/native meshes where supported. Evaluate installed PVE and plugin status; no required engine upgrade, version-specific promises or wholesale enabling of experimental Nanite Foliage without Core.
- Physically plausible bark and leaf materials, leaf translucency/transmission, leaf front/back variation, roughness variation, no oversaturated plastic colors. Coordinate material interfaces with Aesthetica, unique mesh ownership. Groundcover and deadwood are assets, not random scattering.
- Wind uses shared environmental wind/gust/time; trunk sway, progressively flexible branches, flutter, species response, near-player cosmetic bending where validated; local animation tiers/rig or shader deformation with bounds, conservative shadows and fallback. No globally simulated every leaf, per-leaf tick or RPC. Interactable tree or harvest state only through Core-authorized physical/persistent definitions.
- LOD/representation family: source, production near/mid/far geometry, stable silhouette/coverage, instancing and fallback, optional impostor or virtualized geometry based on measured suitability. Collision proxy and footprint/root anchor stable independent of visual tier; no invisible obstacle/plant clipping. Monitor alpha overdraw/shader cost, vertex/skinning cost and texture bytes. Native assets editable and versioned with provenance and no duplicate large libraries.

## Slices

A1 demonstrate one clearly improved detailed, rooted species and a few seeded variants near the existing clearing; compare trunk/leaf detail at walking distance, silhouette and wind with the prior version.
A2 library for mature/juvenile/ancient, broadleaf/conifer/understory/forest floor with exact asset descriptors; repeat generation with seed, bounds, root/collision/LOD checks. Meaningful density/detail comparison.
A3 shared wind, shadows, native foliage/Nanite candidates and non-Nanite fallback; near/far capture, reversal/rapid rotation and moving foliage tests, measured cost.
A4 expand ecological variety and coastal/alpine profiles as needed by actual Biosphere and Living Landscape routes.

Return native assets/source, generation recipe, stable keys, before/after evidence, license/provenance, fallback and activation, matched measured cost, risks and intended Core consumer. No imported proprietary game assets, raw restricted assets, huge caches or manual copies. Follow guide 44.

## 2026-12-19 · The Living Wilderness

Prioritize contrasting growth stages, full crowns, credible sparse interiors and tapered needle clusters at several distances. Mature dominants can rise above 25 m where supported. Supply asymmetric juveniles, upright and fallen trunks, torn plates, usable cavities, mossy fragments, shed points and branch envelopes. Give [Relics](56-VERDANT-II-RELICS.md) real geometry and [Zephyr](57-VERDANT-II-ZEPHYR.md) valid parents. Keep visible and physical bounds explicit.

### Current comparison · More leaf area on the same anchors

Hold tree positions and lighting fixed. Compare the admitted silhouettes with a spreading mature maple, layered spruce or dense hemlock, then wide irregular brush and suppressed growth. Vary crown width, asymmetric lateral branches, lower live limbs, terminal shoots and overlap by species, age, exposure and neighboring crowns. Preserve the successful young birch and beech controls. Recheck the close fir and pine against both sky and shade for sawtooth edges, flat opaque slabs and gust separation.

Report the changed projected leaf area, visible sky, eye-level gaps, transparency overdraw, shadow cost and frame tails under [guide 59](59-VERDANT-II-QUALIFICATION.md#forest-comparison). Return bounds for all detail tiers, wind amplitude and roots to V3. If widening a crown changes physical rights, request a fresh version. Coordinate overturned wood attachment sites with V6 and real shed locations with V7.
