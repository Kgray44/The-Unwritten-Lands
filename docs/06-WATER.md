# Ocean and water — staged technical design

> [The First Expedition](35-FIRST-EXPEDITION.md) · 18 December 2026 · Driftwood and Ingenuity can begin against Confluence v1 and bounded fixtures. Preserve the distinction between samples, displaced volume and accepted transfer.

[Project Confluence](33-CONFLUENCE.md) governs water authority, query semantics, representation and qualification from Windward 078 onward.

[Project Stillwater](88-STILLWATER.md) adds an inland-water design alongside the ocean stages. Use [basin and query rules](89-STILLWATER-HYDROLOGY.md) for depth and identity, [shelter and fetch](90-STILLWATER-SHORES.md) for surface response and [qualification](93-STILLWATER-QUALIFICATION.md) for creek and coast regressions.

Ocean should be visually and mechanically meaningful. Use Rare's published SIGGRAPH 2018 research as inspiration, not copied implementation or art. Their approach combined spectral waves, artist-directed scattering/foam, persistent foam and local shallow-water effects. See [references](10-REFERENCES.md). Our aesthetic is cinematic natural realism.

## Shared wind and review

Read the [environment sample](15-ENVIRONMENTAL-SIMULATION.md) in world space. Blend short ripples toward a gust before larger swells respond. Use the same event for exposed vegetation and coastal sound. Preserve local shelter and offshore swell. At each stage capture a [moving approach to the cove](13-VISUAL-FIDELITY.md) and [profile the ocean passes](14-PERFORMANCE.md) at matched settings. Return changes independently of packaging.

## W0 first visible ocean (Genesis)
Use native Water plugin/Water Body Ocean if compatible with terrain and installed UE, or a bounded tiled/grid ocean actor with editable native material and explicit sea datum. Native Water may expect Landscape workflows; don't spend hours forcing integration with procedural meshes. Fallback plane with animated normal maps and/or modest Gerstner displacement, coherent reflections and horizon fog. Distinguish animated shading from actual displacement in status. No swimming or boats required. Prevent falling through void: stable dry bounds, safe return or clear water boundary until swimming implemented. Do not add collision at wave height that pretends ocean is solid land.
Waves asset or material exposes amplitude, direction, wavelength, steepness, speed, roughness, absorption/scattering, foam and color. Use Single Layer Water when supported, simple material fallback otherwise. Configure as native BP_Ocean / DA_OceanProfile / M_Ocean_Master / MI_Ocean_Calm, MI_Ocean_Storm, MF_WaveDisplacement, MF_ShorelineFoam (proposed names). Visible sky/sun alignment, shallow-to-deep color, no obvious repeating pattern. Keep gameplay query interface independent of renderer.

## W1 Gerstner plus visual polish
Sum a small set of directional Gerstner waves with horizontal and vertical displacement; avoid overturning by bounding steepness across components. Separate swells, wind waves and small normal detail; compute analytic surface derivatives/normals, phase using shared epoch/time; consistent world coordinates across tiles. Include shore depth modulation, foam masks based on steepness and terrain depth, low sun glint, distance-based tessellation/mesh LOD or ring grid. No discontinuous phase on quality changes. Shore foam should respond to shoreline, not just texture coordinates. Use native Single Layer Water absorption/scattering, roughness, Fresnel and reflections; underwater treatment later. Distinguish actual flow from visual animation.

## W2 spectral FFT research (parallel later)
Model frequency domain h0(k) from seeded complex Gaussian coefficients scaled by wave spectrum (Phillips or JONSWAP-like; choose with documented units/normalization). Deep-water dispersion omega=sqrt(g*|k|); finite-depth later omega^2=g*k*tanh(k*d). Construct time-evolved Hermitian spectrum h(k,t)=h0(k)*exp(i*omega*t)+conj(h0(-k))*exp(-i*omega*t); ensure correct normalization and DC handling. IFFT -> height; derivative spectra and horizontal displacement -> normals/choppiness. Begin single 128/256 grid experiment, then independently scalable cascades for broad swells and near detail. GPU compute via Unreal RDG/global shader or appropriate native plugin; avoid engine fork. Validate against CPU reference small grid, finite values, real output, repeatable phase, energy/amplitude ranges and visual continuity. Measure GPU milliseconds, texture memory, seams and aliasing; no claim of superiority before measurement.
Foam: estimate compression via displacement Jacobian; J threshold/negative regions contribute to crest mask. Temporal accumulation/decay using bounded render targets; shore/obstacle intersection masks and local shallow-water effects are separate. Avoid per-frame CPU readback for whole surface. Artistic parameters govern foam lifetime/opacity/weather response; expose editable profiles. W2 is never required to ship W0.

## W3–W5 future
Weather-driven spectrum interpolation (smooth phase continuity), spatial storm cells, more convincing shore break, local wake/spray and shallow-water interactions; underwater view, buoyancy, currents, navigation and boats; rivers, waterwheels, reservoirs and hydraulic machinery. Local interaction simulation need not solve full ocean CFD. Use Niagara/MetaSounds and editable material functions. No copying third-party shaders/assets without rights.

## Gameplay interface
Proposed WaterSample(position, simulationTime) -> valid, bodyId, surfaceHeight, surfaceNormal, velocity, depth, quality/approximation flags. Separate mean flow vs wave velocity. Return invalid outside water; explicit units (cm, cm/s or documented conversion). Host owns gameplay parameters and authoritative sample; clients render from synchronized epoch/seed/profile. CPU analytic Gerstner sampler initially; for FFT use validated low-frequency approximation or bounded asynchronous sampling strategy, document error/tolerance. Buoyancy later samples multiple hull points, uses damping and mass properties, server-owned state. Avoid pretending GPU cosmetics and gameplay collision are identical.
Tests: calm/storm profiles; fixed coordinates/time consistency; shoreline blend; camera near/far; no NaNs; same host/client macro waves where tested; profile editing in native editor; measure cost. W0 acceptance is animated convincing water visible during a walk, not production ocean simulation.

## 2026-12-18 · Tangible playable progress

Prioritize observable creek and coast behavior: current-driven foam transport, obstacles, eddies, ripples, wave/current interaction, shoreline wash, water contact with moving and stationary legs, wetness/drying, and reflection/shading defects. Use Confluence's actual valid query and shared time; distinguish local approximation from conserved network physics. Driftwood now begins bounded canoe implementation using verified surface/depth/velocity data; promote actual boat gameplay only after relevant hull forces, torque, damping, stability, controls, recovery and authority are verified. See [Confluence](33-CONFLUENCE.md) and [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

The former canoe deferral is superseded. Driftwood ([guide 42](42-DRIFTWOOD.md)) now owns craft physics, boarding, paddling and sailing feasibility using Core Confluence's actual valid water and shared time. Ingenuity ([guide 41](41-INGENUITY.md)) begins signed hydraulic fixtures, devices and energy conversion; Core owns live storage, momentum and transfer. Landscape adds waterfalls/pools and water-associated features with visual vs conserved semantics. Maintain C0–C7 evidence; missing current/wave/discharge/pressure quantities stay unset; controlled buoyancy/mass/power and native safety/authority proofs gate each live feature, not unrelated work.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Engineering interfaces keep open-stage vs pressure domains distinct, finite reservoirs and signed single-use accepted volume/energy receipts. Physical pipes, valves, pumps and visible wheel/gates are real individually placed components; live diversion remains gated by Confluence and Core authority. No point-sample discharge inference.

## 2026-12-18 · Project Verdant (current owner priority)

[Terra](47-VERDANT-TERRA.md) provides proposed geographic/drainage/bed boundaries, and [Biosphere](49-VERDANT-BIOSPHERE.md) and [Aesthetica](50-VERDANT-AESTHETICA.md) consume actual moisture/wetness/water samples. Keep Confluence/WaterQuery, signed ledgers, old recipe, collision and ford/vessel/engineering semantics authoritative. Core approves changes to physical bed, banks, discharge and coast; never create a second water system or move a real river to fit cosmetic terrain.

## From air to waves

Use the local horizontal flow above the surface at a declared reference height. Keep fetch, historic forcing and wave propagation with water. A sudden wind shadow can quiet nearby ripples while longer waves still enter the cove. An updraft cannot add discharge.

[Living Air · world responses](Weatherglass/Living-Air/Consumers.md)
