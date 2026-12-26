# Building a believable wilderness floor: professional biome and landscape research

**The Unwritten Lands · Verdant / Verdant II · Hanami / Rosewater Hollow**
**Research date:** 2026-12-26 · **Revision:** 1
**Status:** Research and engineering direction. Not a declaration that the new forest is finished, or a change to normal Wildwood.

## Executive conclusion

Our problem is not that we need another noise algorithm or more saturated material. The previous forest floor reads as a painted surface with individual objects on it. At a normal play camera, pale earth, repeated dark ledges, and isolated large ferns dominate. A detailed photograph of a blade, leaf or flower does not establish that the landscape itself is successful.

The strongest common lesson from professional environments is to establish a hierarchy of **landform → habitat → material → parent assembly → small detail**, with shared spatial information driving the related stages. Tree roots, rocks, fallen branches, moisture, grass, litter and flower colonies should be related to one another. Distinct ground variation emerges from landform, water, soil, exposure, light and real authored source forms, not a second independent random scatter mask.

Hanami must not become Wildwood with pink tree meshes. It should be a spring valley in which dark mixed woodland opens into connected cherry groves, petals collect against roots and rock, water has clear geographic meaning, and a lush sunlit meadow reveals the island and falls. A player looking down should encounter increasing layers of real three-dimensional detail: irregular soil, curled litter, root shoulders, twigs, individual petals and small botanical colonies.

Keep the existing deterministic adaptive terrain and ecological owners. Borrow professional workflows and tests, not proprietary code or assets. Make material and vegetation decisions agree; retain genuine physical support and actual authored geometry. Manage performance through distance, residency, and measured frame work.

## 1. What professional projects do

### 1.1 Unity's Book of the Dead: hierarchy of physical detail

Unity's environment artist documented how a relatively conventional terrain could support a convincing scanned forest through material layering, terrain placement and large volumes of authored detail. The team's terrain shader used height information for material blending. For tiny twig and cone details, a tool settled objects against terrain and larger props using physics, then baked the results into cheaper render groups. Heavy placement colliders were distinct from the lighter runtime player collision representation. [Unity, Book of the Dead: Quixel, wind, scene building, and content optimization](https://unity.com/blog/industry/book-of-the-dead-quixel-wind-scene-building-and-content-optimization-tricks).

For The Unwritten Lands: accurate physical seating is more useful than giving every twig a persistent physics body. Generate coherent objects beside actual structural parents. Test their full footprint against real terrain before admission. Batch the result while using the existing lightweight player-contact system only where there is an interaction opportunity.

The Unity scene also benefitted from visual corridors, occluders, and carefully controlled distant detail and shadow cost. Natural compression and reveal should therefore matter as much as scatter density. The project used baked indirect illumination; we cannot simply adopt that approach as proof of dynamic weather or a day/night cycle. The transferable lesson is scene organization and detail placement.

### 1.2 Epic Electric Dreams: artist-authored assemblies, not just points

Epic explains how its PCG sample converts a hand-built collection of meshes, instance transforms, materials, tags and relationships into hierarchical point data. Related children can follow parent transforms and disappear if the parent is rejected. The sample also probes several points around a footprint and rejects unsuitable height or normal variation, including clover patches and large stone assemblies. [Epic, Procedural Content Generation in Electric Dreams, UE5.9](https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-in-electric-dreams).

Our existing deterministic planner already provides point generation, signed ownership, and stable identity. It does not need replacement just to adopt this method. Add richer authored assembly records:

- Actual source package, parent identity, source heel and source-relative dimensions.
- Individual authentic child assets with local transforms, permissible variation and role.
- Habitat rules, a footprint support test and collision clearance.
- A real accepted/rejected ledger; rejected or removed parents cannot leave attached children.
- Artist-defined, reusable assembly presets, then procedural distribution at appropriate habitat locations.

### 1.3 Avatar: Frontiers of Pandora: ecological parent-child relationships

Massive describes Snowdrop's node-based scattering tool linking objects spatially: trees can influence companion vegetation, river rocks can affect nearby flowers, and placement can span aquatic and cliff layers. Artists can refine important areas after the procedural first pass. [Massive Entertainment, Crafting Pandora's Breathtaking Landscape with Snowdrop](https://www.massive.se/article/crafting-pandoras-breathtaking-landscape-with-snowdrop/).

This is especially relevant because our world must ultimately be editable and interactive. Planted trees, removed branches, cleared passages and changed rocks should affect the actual nearby ecosystem rather than secretly respawning scenery for an image. An accepted real tree can contribute its crown-light estimate, solid footprint, shelter and stable identity for retained debris. The river provides genuine wet/dry support bands. An actual stone provides a distinct sheltered seam. These relationships should be reevaluated only when the owning state changes, not for each camera movement.

### 1.4 Frostbite: one classification for terrain and undergrowth

Johan Andersson's Frostbite chapter describes a procedural terrain shader pipeline and the problems with manually maintaining independent material and undergrowth index maps. Their approach reuses terrain material information to drive undergrowth generation and streams the resulting cells with controlled work. [Andersson, Terrain Rendering in Frostbite Using Procedural Shader Splatting, pp. 19–21](https://media.contentapi.ea.com/content/dam/eacom/frostbite/files/chapter5-andersson-terrain-rendering-in-frostbite.pdf).

A grass texture does not become living grass by virtue of this technique. The important principle is that surface appearance and opportunities for real plant assemblies should come from the same world-space classification. Retain separate species, root, clearance, and actual native support gates. A continuous surface role may extend farther than individual roots; it must never be misreported as measured rooted occupancy.

### 1.5 Horizon Zero Dawn: density and motion at appropriate detail tiers

Guerrilla's [2017 procedural-placement presentation](https://www.guerrilla-games.com/read/gpu-based-procedural-placement-in-horizon-zero-dawn) describes the pipeline from artist-defined placement rules to runtime world population. Its [2018 vegetation presentation](https://media.gdcvault.com/gdc2018/presentations/gilbert_sanders_between_tech_and.pdf) discusses separate trunk, branch and leaf motion, vegetation color informed by world/ecotope information, geometry and shader detail tiers, and separately engineered shadow representations.

The transferable principle is not to copy its older-device triangle counts. Instead keep stable authored populations and representations suited to their distance. Near plants retain source shape, contact and motion; coherent farther vegetation and materially consistent terrain preserve the sense of a continuous ecosystem. Independently examine costs of shadow passes, layered foliage and animation. Root movement, whole-tree wobble and leaf flutter are distinct visual phenomena, and should not be confused in validation.

### 1.6 Robert Berg: refine source content, placement and cost together

Environment artist Robert Berg's own [Procedural Forest](https://pixelgoat.artstation.com/projects/4bBad4), [Wind's Howling](https://pixelgoat.artstation.com/projects/L2nmaA) and [Procedural Forest Revisited](https://pixelgoat.artstation.com/projects/d8Z90w) show iterative forest construction. Structural items use procedural foliage volumes, smaller non-colliding items use grass-style placement, and subsequent versions improve scatter rules, motion, source assets, shader costs and distant representations. These works demonstrate that detail and spatial organization matter more than a single global density slider.

Berg explicitly describes Wind's Howling as a visual environment experiment, not a finished playable world. Our acceptance must additionally demonstrate walking, collision, persistent residents, responsive input and safe return.

## 2. Real ground geometry from near to far

The viewer should experience physical depth as the camera changes, including when looking diagonally across the floor. This does not mean modeling every individual microscopic soil grain.

| Scale | Visible feature | Representation | Physical truth |
|---|---|---|---|
| 10–200 m | Valley, terrace, shore, escarpment, meadow | Shared adaptive terrain, supported coherent rock formations | Actual registered terrain and water, not painted hills |
| 1–20 m | Hummocks, openings, root shelves, wet hollows | Signed relief on physical mesh, distinct plant and rock assemblies | Same collision terrain and protected drainage/passages |
| 5–100 cm | Logs, roots, rocks, low plants, compact debris beds | Genuine source meshes arranged around real structural parents | Actual placement support; appropriate light collision |
| 1–8 cm | Individual petals, curled leaf, twig, moss detail | Small authored meshes, batched, selectively contact-responsive | Physical initial seating and existing contact owner |
| Below useful silhouette resolution | Soil grains, pores, tiny material detail | Authentic normal, roughness, albedo and material-height data | Shader detail is not counted as collision geometry |

### Terrain topology and relief

Studio already uses a real adaptive mesh. Nanite is useful but does not simply increase a source heightfield's resolution. Epic distinguishes the virtualized rendering representation from original Landscape data and documents rebuild/streaming considerations. [Epic, Nanite-enabled Landscapes](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-nanite-with-landscapes-in-unreal-engine) and [Hybrid Nanite workflows](https://dev.epicgames.com/documentation/en-us/unreal-engine/hybrid-nonnanite-and-nanite-content-workflows).

Continue the adaptive mesh as our physical authority. In approved dry areas, compose broad relief, irregular centimetre-scale undulations and measured source material height fields before registration, rather than using camera-dependent offsets. Keep actual protected water faces, drainage and verified routes unchanged. Distinguish an intended hydraulic gorge from an unintended terrain split; do not blindly fill a real channel to improve a screenshot.

Earlier physical source work demonstrated the value of this process. A first continuous-terrace experiment addressed the severe meadow step but failed to improve the bank sufficiently. Later two-seed source qualification reduced meadow discontinuity from approximately 3.31/4.12 m to 0.00379/0.00336 m. A broader dry-valley source candidate reduced bank discontinuity from approximately 0.86/0.95 m to 0.027 m while retaining exact wet-face payload. These are portable topology results, not native optical acceptance.

A further meadow soil-relief source trial achieved real signed variation in two seeds: 137 and 12 features, 946 and 138 changed source points, and local maximum relief around 0.079 and 0.059 m. Original wet and physical limits remained intact. Such centimetre-scale variation has a meaningful role without making travel unnaturally bumpy.

### Terrain materials: make layers and plants agree

The ground material needs a nonzero underlying layer when overlays are absent, consistent normals, and genuine height-informed transition behavior. Epic documents dark seams from zero-weight height-blend combinations and recommends an underlying layer that prevents this failure. [Epic, Landscape Materials](https://dev.epicgames.com/documentation/en-us/unreal-engine/landscape-materials-in-unreal-engine).

Our Studio terrain has real CC0 grass, photographed leaf, soil and moss PBR sources. It evaluates a 129×129 world lattice at 4 m intervals and interpolates its material role weights onto terrain UV attributes. The meadow PBR uses Grass001 at about 1.4 m physical tiling. The rooted grass planner, however, separately evaluates canopy ecology and each original foliage material. This mismatch can leave grass sitting above a locally different-looking substrate even when both workflows use valid source textures.

Source candidate 1be4cb61c39c302655cd5783d0e5fc996d0d20d0 exposes a **single shared immutable lattice** for terrain role evaluation and an optional supplemental root opportunity. Exact existing terrain transfer equations remain unchanged; root eligibility and source seating are still mandatory. This is source-only pending physical and native optical proof, not an already deployed improvement.

Unity's [HDRP/URP terrain demo](https://unity.com/blog/games/experience-the-new-unity-terrain-demo-scenes-for-hdrp-and-urp) describes position-dependent foliage colors blended with the terrain underneath, and separately discusses physically calibrated daylight. For us, an optional modest root pigment correction could use the **actual unlit ground BaseColor** at the root while preserving the source's upper foliage, opacity, translucency, normals, roughness and wind. The source contract caps experimental influence at 20% and returns the original color if the ground sample or actual source root mask is unverified. Never blend in a lit screenshot or globally tint the plant family.

UE's [Runtime Virtual Texturing documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/runtime-virtual-texturing-in-unreal-engine) describes a supported shading-cache path. Our current project has no verified matching RVT owner, so a future RVT or equivalent exact shared shader needs its own transparent source-graph, cache, native and timing qualification. It must not become a disconnected alternative grass mask.

## 3. The forest floor is an authored ecosystem

### Parent-child grammar

| Existing parent or habitat | Coherent primary group | Smaller detail | Avoid |
|---|---|---|---|
| Mature rooted trunk | Root-shoulder soil, curled leaf beds, exposed earth | Twigs, bark, pale petals and low clover | The same circular decal around every trunk |
| Fallen branch/log | Elongated litter apron on lower or sheltered edge | Rotting wood, tiny leaves, selected shade plants | Duplicate structural wood or permanent collision per twig |
| Stable embedded stone | Moss pockets where damp, retained debris, small rocks | Petals in protected seams; low flowers on dry support | Identical shelf-bar rocks on every slope |
| Dry cherry core | Coherent pale/pink petal blankets with irregular margins, dark leaf ground beneath | Individual petals and low flowering stock | Fern dominance or turning every dirt texture pink |
| Canopy gap and meadow edge | True lush layered grass and clover colonies | Low flowering patches, occasional petals | Same density in deep canopy shade and open sun |
| Wet protected bank | Moss, selective ferns and riparian growth | Wet sheen, deposited debris near real support | Calling submerged dry litter a floating raft |
| Exposed ridge/rock | Real exposed mineral ground and sparse vegetation | Sheltered short growth | Painting vertical rock green to hide its structure |

### Implementing coherent physical assemblies

1. Plan actual structural parents from the existing rock, root and wood owner. Use authentic packages and dimensions, not a placeholder.
2. Select a partial apron, arc or strip from real parent orientation, local moisture, slope, shelter and concavity.
3. Build a mixed source cohort of appropriate genuine source assets. Preserve their authored size and pivots.
4. Check centre and multiple footprint points against the shared terrain; reject unsupported edges and real obstructions.
5. Match each planned parent ID to exactly one actual registered native source and original heel. A proposed tree or rejected stone cannot generate visible attached children.
6. Register batches only after physical admission. A group should remain a meaningful mixed cluster after child failures.
7. Retire through the existing terrain/ground-contact owner, preserving stable identity and the lifetime relationship with its parent.

The isolated native source apron candidate a4818994e61474876b9b4278beb320e732d0d317 implements this initial grammar in GroundLife. It uses actual broadleaf curls, lace leaves, torn leaves, forked twigs, bark and wood forms; it does not invent pinecones or relabel ordinary litter as cherry petals. The planner preserves existing litter stock, proposes at most 120 additional children and eight clusters per 16 m tile. The native path waits for actual near and canopy owners, matches real parent/source/heel identity, checks eight child footprint points and physical obstructions, and stages four child validations or one hidden instance group per allocated construction slice. Existing loose-debris ground contact and retirement are reused. Active additional residency is limited to nine tiles.

**Status:** authored source and static checks. Actual two-seed source tests, native compiler/registration, mixed occupancy, raster and frame timing still require verification. Nothing here claims the owner preview already includes these acres of detailed geometry.

## 4. Make Hanami's spring character distinctive

### Botanical scale is a requirement

Flora of North America's Yoshino description notes flowering before leaf emergence, with pink or white petals about 13–15 mm long. [Flora of North America, Prunus yedoensis](https://www.efloras.org/florataxon.aspx?flora_id=1&taxon_id=242341757). The US National Park Service describes genuine variation among cherry tree types, including pale and white blossom appearances and distinct weeping forms. [NPS cherry tree types](https://www.nps.gov/subjects/cherryblossom/types-of-trees.htm) and [Tidal Basin interpretation](https://www.nps.gov/featurecontent/cherryblossom/tidal-basin-loop-trail.html).

These are botanical references, not permission to label a game asset with a cultivar or age that it does not represent. Real extracted Yoshino petal geometry is approximately 3 cm in source size and roughly 14–15 mm at the verified 0.48 runtime scale. It should look delicate and individual at close range. At ordinary third-person distance, many petals accumulated into a coherent group should instead read as an irregular pale/pink drift.

A finite visual stock of 4,096 individual petals sounds large but cannot form a large homogeneous carpet by itself. Even approximating each petal as a generously sized 15 mm circle without overlap, their total projected area is only 0.72 m². Real extracted geometry covers less; overlap, vegetation occlusion and viewing angle reduce visibility further. This explains why prior sparse individual petals cannot color a 256 m² tile merely by being present.

The current art-overhaul source includes real vendor-derived fallen-petal assemblies to create multi-metre drifts in addition to the authentic individual Yoshino petals. Distinct source geometry, multiple physical support samples, bounded stock and original pigment matter. The previous isolated vendor tests did not prove enough pink optical occupancy at our real camera; the new grouped world must demonstrate it. Any added visual spring cohort is not a claim of biologically measured seasonal petal production.

### Real canopy variety

Earlier Owner04 native observations found 107 unique visited Yoshino A roots, mostly much closer than the broad reference crown width. Its native assembled reference envelope is approximately 13.68 × 13.85 × 8.46 m. A repeated overlapping broad silhouette is therefore unsurprising.

| Actual source | Approximate native assembled reference envelope | Appropriate status |
|---|---|---|
| Yoshino A | 13.68 × 13.85 × 8.46 m | Mature broad source; actual earlier world residency |
| Yoshino B | 9.69 × 9.00 × 7.32 m | Secondary crown; actual isolated source/proxy tests passed; mapped population still separately gated |
| Yoshino C | 3.93 × 4.20 × 3.83 m | True juvenile source; deterministic gap-stock result positive; native mapped registration and optics pending |
| Yoshino D | Distinct genuine young source | Source availability does not qualify every physical and world condition |
| Indy A | 9.90 × 8.98 × 8.32 m | Actual standalone source geometry and color; strict motion/world fit and alternative color admission pending |

A and B alone could give genuine variation without changing species. Use B in physically appropriate age gaps and transitions; retain mature A crowns. Establish C through genuinely compatible younger gaps rather than replacing unrelated native Aspen stock. The earlier independent C gap source test found 17 viable juvenile candidates across 14 tiles without manufacturing locations; native world qualification remains separate.

New scenic source candidate de9214f99364b1218f3cef61bfb894943fcb0dc1 chooses B secondary forms after canonical root reservation, conflict reduction and landmark admission. Its source opportunity preserves original root IDs, positions, yaw and reserve, protects the mixed approach, island and high meadow, and still passes the original exact B/C support and proxy checks before admitting a changed representation. Actual two-seed tests include full composed terrain and measured source geometry. Static checks alone do not establish positive mapped B occupancy.

The intended broad white island landmark is important. Our existing real A crown is a valid source form, not proof of a distinct white cultivar or ancient tree. The acquired Indy source family also contains genuine authored alternative flower-color instances, but those materials have only isolated source audit status; they are not silently substituted into the current world. No invented pink-to-white material tint, age designation, unowned weeping tree or snow-colored sapling.

### Seven scenic relationships

The [Rosewater Hollow design](../Hanami/Rosewater-Hollow.md) describes a reversible sequence. These are relationships in physical space, not a scripted camera sequence:

1. **Dark approach:** mixed woodland, mossy structural ground, dark leaf litter and the first few pale petals.
2. **Grove:** a distinctive overlapping but varied cherry canopy, legitimate younger growth, irregular sky openings and visibly coherent blossom ground.
3. **Shoulder reveal:** actual terrain and coherent rock form a revealing sightline; water and island become spatially meaningful.
4. **Water edge:** real inlet/basin/outlet relationships, wet substrate versus dry passage, genuine supported shoreline debris.
5. **Island:** one recognizable dominant crown and real terrain support. If landing or passage is unverified, present a truthful visible landmark instead.
6. **High meadow:** genuine lush grass mass, contrast from dark forest, irregular transition and a view toward falls.
7. **Ridge and return:** another higher perspective with a coherent return to the darker approach.

Each relationship needs real third-person and eye-level views plus off-route inspection. The contrast between a dark litter floor, pink drifts, green open meadow and damp shore makes the biome memorable. It is not necessary or desirable for every square metre to have pink petals.

## 5. What the actual observations and engineering results show

Earlier snapshots have different source revisions and scopes. They must not be flattened into a claim of a final qualified world.

| Actual observation or experiment | Honest implication |
|---|---|
| Owner-visible forest floor had pale bare earth, prominent ferns and little legible blossom carpet | User-facing art was rejected. Asset presence is not ecosystem composition. |
| Earlier rooted dry-ground sampling indicated only about 10% positive cells | Insufficient occupancy for lush areas. It is not an instruction to paint every cell green. |
| Compact grass optical test originally showed sparse/dark geometry | Actual visible mismatch; raw triangle counts or footprint sums do not measure rendered coverage. |
| Fixing stale native character interaction state visibly restored compact grass density | Verified isolated causal improvement, not yet a whole-landscape pass. |
| Standalone later 575-group turf measured 34.83% eroded interior visible coverage | Real improvement, but dense single-blade breeze evidence remained held; no blanket optical admission. |
| Actual petals passed isolated native both-side/scale tests | Authentic source proof, not proof of wide deposition or branching release. |
| Actual C-gap source preparation proposed 17 juvenile candidates across 14 tiles | Real deterministic ecological opportunity; mapped native seating/motion still separate. |
| Earlier 253.67 m composed walk reached its long-route terminal | Genuine native movement result, but separate geography/optical fixes and later performance holds followed. |
| Historical candidate field 1% low 28.568 fps, p95 25.547 ms; one worst near commit took 73.302 ms and its setup accounted for 68.083 ms | Walking stutter has a measurable game-thread cause distinct from GPU utilization. |

The art-overhaul run underway on this research date has not been declared visually accepted. No local absolute paths, licensed binaries, artwork, private screenshots or personal records are included in this document.

## 6. UE5.9 implementation and performance

### Appropriate native representation

Nanite matters, but complex layered vegetation is not automatically cheap. Epic shows aggregate-geometry overdraw in its [Working with Nanite-Enabled Content](https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-naniteenabled-content) guidance. The [UE5.9 Nanite Foliage guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-foliage) describes the contemporary assembly/voxel and animation approach; maturity and source compatibility remain important. We should qualify the actual supported engine path rather than assume every licensed material or source mesh automatically works.

- Retain exact native skeletal tree assemblies where supported, with genuine DynamicWind source, stable root geometry and appropriate collision.
- Batch real grass, petal and leaf models. Use a simplified original representation at greater distance only after comparing silhouettes and material continuity.
- Inspect masked foliage overdraw and shadow stages, not just original source triangles. Preserve visible foliage area across useful distances.
- Keep small/contact-responsive detail close to the player. Distant material continuity must not be misreported as rooted plant or interactive detail.
- Drive tree, branch, leaf and grass motion from the existing shared atmospheric owner. Do not create separate wind clocks or accept root drift as natural movement.

### Planning, registration and lifetime

Keep deterministic pure candidate computation on asynchronous workers. Actual UObjects, material creation, component registration and collision calls remain in the appropriate game-thread phase. Use measured world-scope resource retention for specific costly sources rather than silently reloading them while walking. Avoid introducing an unbounded cache to solve a local setup spike.

Registration should use bounded construction slices. A batch may need to prepare and verify several child support points and source transforms before being committed to visibility and contact ownership. The existing floor and stream owners should allocate those slices so multiple independent systems do not perform expensive work in the same frame.

Near detail needs explicit bounded residency and teardown. Reentry should preserve stable deterministic source arrangement; where the player legitimately disturbs a piece, the owning ground-contact system controls settled state. A second scenery actor must not recreate the original piece behind the player's back.

Actual measurements indicate that asynchronous preparation alone is not sufficient: the previous worst game-thread near commit was dominated by source and material setup rather than seating or instance registration. Thus cold admission, measured source retention, and limited native work all require separate tests. Startup loading-curtain cost and repeated walking cost are different problems.

### What actually qualifies a new ground system?

For major changes, use a grouped actual native test containing multiple relevant forest/field/water sites under one exact DLL, with matched controls where attribution is needed. Collect the following, rather than launching a game for every microscopic parameter change:

| Evidence | Required distinction |
|---|---|
| Matched wide and close gameplay views | Actual pose, time, lighting and exposure; camera-visible artwork, not only selected hero image |
| Lit and BaseColor/material readback | Actual color source versus illumination, shadow, AO and exposure |
| Physical mesh and water support | Dry/wet collision truth, no fake floating roots or new drainage defect |
| Ecological occupancy | Actual native rooted stock, loose source instances, source projected footprint and masked visible pixels separately |
| Parent/child registration | Exact verified source and parent IDs, support failures, native pose and stable re-entry identity |
| Canopy and opening distribution | Distinct age/role composition, clear meadow and approach, real off-route sightlines |
| CPU/GPU timing | Average, 1% low, p95, p99, worst walking hitch, actual setup/seat/register phases; startup distinguished from live movement |
| Life cycle | Contact and disturbance continuity, safe retirement, re-entry and return to menu; original gameplay remains untouched |

A scene with higher average FPS can still fail if it repeatedly falls from 60–70 fps to 5–15 fps. A scene with enormous source triangle or plant counts can still fail if its normal gameplay view is visually empty. We need both actual measurable support and compelling art.

## 7. Prioritized implementation sequence

| Priority | Work | Continue condition |
|---|---|---|
| A | Complete cohesive art-overhaul actual run: dark real PBR, authentic carpet, fewer ferns in inappropriate places, tall lush grass and actual shore/water | Actual grouped physical/raster result; visually compelling scene and smooth walking |
| B | Qualify coherent near-floor assemblies against real registered roots, wood and rock using existing GroundLife | Two-seed source pass, native actual support and meaningful mixed occupancy, controlled timing and close/wide image improvement |
| C | Unify terrain and supplemental grass classification; then prove material continuity | Shared lattice and physical exclusions, original source identity, exact unlit ground sample, actual source-mask and renderer evidence |
| D | Integrate genuine B secondary and C juvenile cherry forms with protected mature landmarks and passages | Positive current actual terrain opportunity, true source collision and wind plus real native mixed images |
| E | Qualify authentic white/deep-pink material alternatives and additional low flowering species | Exact owned donor graph, real source material and terrain fit, no invented cultivar or tint |
| F | Extend the entire distinct biome to continuous travel, not only the starting grove | Actual seven scenic relationships, multiple viewpoints/walks, coherent undergrowth, physical world and native pacing verified |

These systems should reinforce each other. Make the ground physically expressive, place plants that genuinely belong to it, give water and slopes physical meaning, and retain foliage source identity and material fidelity. Then use lighting to reveal all that work rather than compensate for its absence.

## Research and project references

The external sources throughout are originating developer articles, their published conference talks, the artist's own project pages or botanical/park authorities. Our implementation recommendations are original proposals. The cited older engine projects provide relevant principles, not measured performance targets for our device or UE5.9.

Relevant project source classes/files: ForestArt.h; StudioWorld.cpp; StudioGroundLife.h; StudioGroundLifeNative.h; HanamiTerrainSubstrate.h; HanamiSpringFloor.h; HanamiMappedBiome.h; HanamiSpringCarpetPlan.h; and the isolated candidate source files above. Consult the governing [Hanami overview](../Hanami/README.md), [field tests](../Hanami/Field-Tests.md) and [Rosewater Hollow](../Hanami/Rosewater-Hollow.md). No external project source code or source artwork is reproduced here.

## Later actual source-footprint diagnosis: why the petal carpet can still look sparse

An independent geometry projection used the actual three Fallen Petals source meshes at the authored 0.48 scale, not their bounding boxes. The summed projected triangle areas of the three cluster variants were approximately 0.00400, 0.00335 and 0.00244 square meters. At a native tile with 299 admitted groups, two nominal irregular drift envelopes (each approximately 2.9 by 1.9 meters) combine to about 8.655 square meters. The measured upper estimate of the total top projection was only 1.056 square meters: **12.20% of the nominal drift envelopes, or 0.412% of the tile**. These are conservative source-area sums; overlap, masked transparency and occlusion can reduce actual visible area, and eye-level projection differs. Five of seven captured native tile rows had positive geometry, and two were empty by ecological/support admission. No actual raster coverage was asserted.

This explains why a large instance/triangle count may still look like sparse petal scatter. Simply multiplying all near petals would spend a large triangle budget without ensuring a beautiful coherent drift. The proposed follow-up is a natural-scale, authentic Fallen Petals base-material deposit on the existing dark litter substrate, controlled by the same world-fixed admitted ecological drift positions, with genuine loose 3D petal geometry retained above it and physical ground relief unchanged. The source atlas must derive its PBR and opacity from the actual authorized albedo, normal and roughness assets and authored effective material controls, not from a global pink tint. The undercoat represents accumulated visual deposits, not another physical or harvestable inventory. It must disappear from invalid/wet areas, preserve existing terrain topology and blend naturally through drift boundaries. A visibly recognizable pink carpet at ordinary eye height and in motion, with close independent petal geometry and measured performance, is the native acceptance gate; this follow-up is not yet admitted.

## Later actual rendered landscape diagnosis

The first integrated rendered cherry canopy has much stronger direct light and shadow structure, but the adjacent slopes and distant hills are still visibly bare and beige. This is not acceptable as a living forest-to-meadow transition. A readback of the actual Bank view's same-frame material debug modes, matched by depth and normals, isolated 69,130 terrain-like opaque pixels in a 70–300 m distance range with normal Z above 0.5 and approximately unit role sum. The median decoded role weights were soil 0.0498, litter 0, broadleaf 0.0006, needles 0, rock 0.9705 and moss 0. These selected pixels are a diagnostic terrain-like sample, not a census of the whole map or a ground-truth surface classification. Nevertheless, the overwhelming rendered rock weight explains much of the desert appearance even at ground-like normals, independently of whether the sunlight is too warm.

The engineering target is to repair classification from real geology, soil depth, slope, water protection, moisture, habitat and canopy, not to tint rock green. Keep genuine exposed cliffs and thin-soil rock, but assign authentic soil/forest/meadow materials where the actual physical field supports them. Reconcile the far foliage and near grass owners with the same ecological boundaries. Compare identical rendered locations from the bank, raised slope, off-trail and meadow; measure actual material weights, real geometry, visible canopy density and upper-slope texture repetition. No distant habitat or substrate should be considered accepted from root counts alone.

### Actual physical landform and authentic petal source follow-up

On the first strict standalone seed, the physically rootable dry-land sample count rose from 3,653 to 7,100 out of 14,593, while the existing wet terrain and traversable route were preserved. The inlet slope threshold was still exceeded, so this is partial engineering evidence, not acceptance. The follow-up must distinguish the genuinely wet locked faces from a dry head transition, without moving protected water.

A native Unreal source export of the actual three Fallen Petals meshes and their authored material graph and diffuse/normal/roughness textures succeeded. Its FBX export contains the original rendered LOD0 tangent basis; this matters for transferring the correct shading orientation into a natural-scale PBR deposit atlas. Native source export is not the visual carpet, and the eventual CPU-derived textures must retain original alpha and effective material controls before independent native qualification.

### Strict two-seed terrain result and source-derived petal coverage

The revised opt-in field passed both independent seeds with the unchanged physical acceptance criteria. Seed one had 7,091 rootable dry sites versus 3,653 previously; seed two had 7,500 versus 3,944. Maximum dry inlet-head grade dropped from 43.135 to 0.492 and from 82.221 to 0.510 respectively, with zero samples exceeding the strict 1.5 grade limit in both new fields. Wet terrain and traversable routes were preserved. This is standalone C++ terrain evidence, not yet a native gameplay or visual result.

The subsequent source-derived petal atlas uses 784 authentic petal components and 87,808 projected triangles. The actual material-alpha-clipped area is 86.78% within the repeating natural-scale atlas, versus a geometry-only estimate of 88.6%. The native FBX tangent basis and original texture and material controls inform the color, normal and roughness textures. This is atlas-local coverage, not percent of the world or visible pixels. The original ecological drift mask and physical 3D petals remain necessary. Native independent material reopening and actual in-game appearance are separate gates.

### First combined native landscape and carpet observations

The new physical world successfully loaded with the new mapped ecology and passed 117 actual inlet-head collision samples. The maximum observed native grade was approximately 0.491993 versus source 0.491995, with maximum terrain-contact discrepancy near 0.000101 cm; the existing water mesh remained unchanged. Actual screenshots show the removed dry inlet wall, but many slopes and forest floor areas still read too pale and bare. This is a genuine physical improvement, not yet aesthetic acceptance.

The first eight settled forest tiles contained 1,731 genuine registered petal groups, yet their material deposit occupied only 51.94 of 2,048 square meters: 2.54% positive mask area and about 1.44% weighted area. The native binding of three authentic PBR maps and a resident 4,096-square mask is confirmed. The remaining problem is deposit spatial coverage, not a missing atlas or arbitrary lack of global pink tint. A subsequent model should use actual registered cherry crown footprint, seasonal conditions, substrate and water protection to represent prior shedding over a broader, heterogeneous area, with existing physical loose blossom geometry and stock semantics unchanged.

### Second combined native visual result, preliminary

The new crown-derived seasonal deposit ran on the actual registered cherry crowns, not an unanchored global mask. Across the first eight native applied Forest tile rows, positive deposited ground area rose from 51.94 to 532.64 square meters out of 2,048 square meters, approximately 2.54% to 26.0%. Its weighted area rose from 29.51 to 219.16 square meters. Within the 984 square meters of actual eligible crown area, 513.38 square meters received positive crown-derived deposit: **52.17%**, while natural bare gaps remain. Actual rendered forest frames show broad pink patches and a substantially darker authentic leaf substrate. The physical individual blossom stock remains unchanged. These figures refer to the sampled mask area, not a claim of complete biome coverage or optical particle counts.

The improved visuals are still not complete: near physical ground detail, off-trail vegetation, very low branches, and distant forest-to-meadow transitions need continued work. The full test was still running at this observation.

### Physical microgeometry prototype and actual two-seed qualification

The existing native terrain uses adaptive triangles, with a finest nominal quarter-meter cell. The new dry-only source-relative interior refinement uses the actual scanned height sources at an eighth-meter lattice. It retains original triangle outer edges, original source-face identification, the existing shared terrain/water geometry, and the same canonical terrain collision surface. It does not stack a second collision surface above the ground.

Strict standalone source-field tests on two independent seeds produced 85,173 and 84,656 new queryable interior contacts, with 170,346 and 169,312 new triangle-face contacts respectively. The spatially selected area was about 17,900 and 18,108 square meters across 648 and 640 tiles. Both preserved wet geometry, original shared edge equality and the traversable route. Maximum source-relative relief is about 22 mm, with 7.8–8.1 mm RMS; this is fine-scale geomorphic detail, not the larger roots, soil hummocks and moss-covered clasts that establish visible forest-floor depth. An additional ecological clast assembly planner uses authentic existing source bounds and physical terrain fit, but its portable fixture has synthetic cost and terrain controls; real native assets and contact must still be validated.

## Macro and meso terrain variance: the remaining smooth-sheet problem

The improved actual bank screenshot still has a largely smooth underlying surface. The new authentic grass, gravel candidates, leaf texture and broad blossom deposits do not by themselves create believable landforms. Nor is the independently verified 22 mm physical micro-refinement intended to solve decimeter- and meter-scale terrain structure.

Professional terrain authoring commonly separates scales and geological processes:

- [Epic's UE5.9 hydraulic erosion tool](https://dev.epicgames.com/documentation/unreal-engine/landscape-hydroerosion-tool-in-unreal-engine) physically modifies terrain elevation according to water erosion; [thermal erosion](https://dev.epicgames.com/documentation/unreal-engine/landscape-erosion-tool-in-unreal-engine) adds slope-dependent weathering and material movement.
- [SideFX heightfield patching](https://www.sidefx.com/docs/houdini/heightfields/patching) combines regions with different relief scales, then blends and erodes them into the larger landscape rather than overlaying identical noise everywhere.
- [SideFX erosion](https://www.sidefx.com/docs/houdini/heightfields/erosion) separates channel-feature scale, material transport, deposition and material hardness; [terracing](https://www.sidefx.com/docs/houdini/heightfields/terracing.html) explains the geological origin and conditional application of steps and ledges.

For our procedural physical mesh, the next explicit experimental landform layer should produce visible unevenness on several scales: small root and duff mounds, shallow hollows, drainage rills, eroded channel shoulders, bank toes and shelves, and broad irregular cross-slope changes. These are intended to modify the same authoritative terrain surface used by the character and ecology, not create a second visual-only collision shell. Use coherent slope, curvature, soil and drainage fields to decide where material can accumulate or erode. Preserve existing wet source faces, true traversable routes, and intentional field openings. Blend relief across ecological and terrain transitions; avoid uniform procedural bumps or arbitrary terracing across every hillside.

Acceptance must go beyond a source-wide vertex count: sample detrended height variance and slope distribution in fixed near-bank, forest, open-field and hillside windows at several horizontal scales, report actual new features and physical clearance, and look at matched rendered views from low walking height. A candidate should improve local dimensionality without making the player walk across a uniformly lumpy obstacle course. The physical source work is underway; no new native terrain appearance is yet claimed.

### Actual two-seed terrain-scale geomorphology pass

The revised analytical terrain grammar passed both independent deterministic terrain seeds. It uses world-scale structural lobes, medium-scale sediment morphology and fine foot-scale features, with actual shoreline distance, original source curvature, slope, soil/ecological roles and narrow traverse constraints. This is an analytical terrain-form model informed by professional erosion methods, not a full hydraulic erosion simulation.

| Actual source measure | Seed 31 | Seed 32 |
| --- | ---: | ---: |
| Maximum rise | 1.180 m | 1.122 m |
| Maximum cut | 0.651 m | 0.588 m |
| RMS elevation change across physical field | 0.221 m | 0.221 m |
| Vertices displaced at least 0.5 m | 38,061 | 36,979 |
| Changed physical faces | 1,120,561 | 1,127,354 |
| Measured affected elevation span | 25.23–76.42 m | 26.15–78.23 m |
| Existing wet geometry and route | Exact / passed | Exact / passed |

In the named eight-meter local windows, detrended physical height RMS increased from 0.156 to 0.192 m at Bank, 0.118 to 0.155 m in Forest and 0.163 to 0.234 m in Field for seed 31. For seed 32, the corresponding values are 0.126 to 0.156 m, 0.226 to 0.271 m and 0.217 to 0.279 m. These are nonplanar changes rather than a simple overall slope. Real fixed along/across-bank transects and the unchanged wet tie-in were captured as source samples. The native terrain, collision and bare/normal rendered view comparison remain necessary; a successful standalone physical test is not a completed playable build.


### Actual native physical relief, and why the current bank is still visually held

The combined native build logged 66 fixed XY contacts along and across the Bank, including 56 dry and ten wet contacts. The new signed terrain source had maximum rise 1.179592 m, cut 0.651073 m, and 38,061 vertices changing by at least half a meter. The actual maximum terrain contact discrepancy was 0.000110 cm, and wet contacts remained unchanged. Independently, the fine physical source refined 83,657 faces, increasing the real shared surface from 1,500,000 to 1,667,314 triangle faces. All 48 independent native complex contacts matched, with exact original edges and wet faces. The selected microgeometry reached 22 mm relief. Actual early registered clast samples included both roots and stones, bound to the same dry terrain.

Those measurements are not visual acceptance. The actual bank's 66 transect points change by only about 0.20 m at maximum in that particular neighborhood; the low camera still reads a smooth shelf. A separately scoped next proposal adds genuine asymmetric dry alluvial shoulders, cutbanks, mounds and cross-drain hollows alongside the protected walking corridor, with wet geometry and existing route contacts unchanged. It requires materially larger local detrended variation and a minimum 0.50 m off-route change in multiple windows, rather than another modest global RMS increment. This has not yet passed the independent source or rendered test.

The same native Bank material buffers also show why distant hills remain beige: under the central open hill at roughly 261 m camera depth, a screened terrain-like sample has median leaf role 0.515, moss/litter 0.125, rock 0.184 and grass/spring residual 0.032. On a far right bank around 144 m, median leaf is 0.723 while median rock is zero. These are diagnostic pixel subsets, not a world census. The current near/far grass geometry has a 145 m distance limit, so simply growing more nearby instances cannot correct the far hill's material. The source classification used a generic terrain canopy-potential field while the actual biome map stores both density and crown closure. The next isolated source aligns the ground-material canopy with those mapped values and protects existing genuine wet, steep and hard-rock areas and dense forest. Actual source-map replay and native optical comparison are pending.


### Next source qualification: bank relief and actual mapped meadow eligibility

The first aggressive bank trial produced large elevation changes but remained too planar once local slope was removed. It was held. The revised field preserves and amplifies existing signed terrain residuals while composing real dry sediment shoulders, cutbanks and drainage hollows around the unchanged walking corridor. Actual two-seed source tests passed. Eight-meter detrended Bank RMS increased from 0.192 to 0.313 m and 0.156 to 0.272 m; the 16 m window increased from 0.198 to 0.331 m and 0.211 to 0.414 m. Maximum local off-route elevation differences reached 1.098 m and 0.958 m within the larger windows. All 155/156 established route contact samples stayed exact, as did the wet geometry. This is new physical source evidence; actual low-angle rendering is pending.

The coherent open-substrate mapping also passed both exact terrain domains. In the actual first seed (834,682 mesh vertices, 14,581 valid dry grid sites), strong meadow opportunity increased from 782 to 2,098 sites, preserving all 2,328 dense woodland sites. The second seed increased from 691 to 1,898 strong sites, preserving all 2,181 dense sites. The fixture explicitly excludes the same outer 256 m boundary as native terrain queries. This is a material opportunity model, not a measured change in visible grass cover. Authentic near sward must complement it.

Measured native near Bank terrain illustrates why the earlier new grass still looked sparse: 77 tall clump units and 400 individual tall blades were registered, but the measured tall-source projected area sum was only 3.475 m2 across a 256 m2 tile. The connected meadow accent blades themselves are 0.482-0.822 m high at native scale, not a continuous low layer. The new explicit low stratum uses four real authorized optimized clumps (0.143-0.285 m high), whose root-connected source geometry is measured independently. Tall accent density is reduced, and original shared root/triangle/instance cost limits and canopy rules stay intact. Its strict synthetic selection policy passed; real native source geometry/root sampling, visual density and independent actual coverage remain required. The ground material plus actual layered low/tall plants should read as continuous living meadow without pretending complementary texture is physical grass.


### Current native bank and remaining whole-world visibility

The stronger bank field subsequently produced the same signed profile in the real Unreal surface. The 99 exact native terrain contacts include 73 dry world-blocking queries and 26 wet contacts, all on the unchanged shared collision owner. Maximum source/contact discrepancy was 0.000110 cm. Native screenshots now show a coherent dry lip and nearby hollows rather than the prior flat sheet. The opposite lower bank also has a more visible meadow material, but the far landscape is not visually accepted.

The remaining pale hillside has two different observed causes. An inverse reconstruction of the same primary view depth yielded millimeter-scale reprojection agreement; one central ridge has a screened visible surface slope median 0.593 with dominant rock material, while other pale far slopes have moderate grades near 0.31-0.34 and are predominantly litter. The latter locations are roughly 243-294 m from the camera, outside the existing 224 m canonical canopy tile radius and the ordinary mature native tree cull ending around 230 m. Consequently, some woodland may retain its correct litter material while its trees disappear at a distance. It would be ecologically incorrect to recolor all of it as meadow. A future bounded canonical outer woodland stock should use the same authoritative tree IDs and actual approved source LODs, preserve the existing near owner/collision, avoid double registration across the promotion boundary, and make source-cost and visible skyline coverage explicit.

The new low natural grass sources were loaded natively and registered real rooted specimens. However the combined native survey stopped at Raised: surrounding procedural terrain/canopy jobs settled but the mandatory medium grass ring did not. The primary shared instance ceiling of 1,280 could be exhausted by high-density near allocation, leaving required medium tiles unable to register. The corrective source reserves the mathematically bounded medium-ring unit demand before optional near density, rebalances genuinely oversized existing near tiles when necessary and retains existing true contact, source-root, per-ring and total resource limits. Its strict saturation and focus-transition fixture passed; a fresh actual walkthrough must validate that the grass now completes rather than merely waiting longer.

A parallel reusable biome ground-role contract passed a strict portable fixture covering all 16 existing named habitat families and continuous meadow-to-old-growth transitions. It consumes mapped community fields and physical moisture/grade/soil inputs rather than hardcoded destination labels, distinguishes a mapped canopy hypothesis from measured canopy cover, and emits normalized semantic soil, wet soil, grass, litter, moss and rock roles. Authentic native materials, population, collision, season/weather response and actual visual quality remain independent responsibilities.

### Native material integration and combined retest

A later complete eight-leg world survey passed 46 of 48 independent checks, including both actual rock registration checks and the previously interrupted terrain traversal. The remaining distant woodland budget transition and localized water-anchor defects were reproduced and corrected in focused portable replays. Those corrections, an independently reviewed grass-streaming scheduling change, and the next material combination are now being tested together. Technical completion does not imply artistic acceptance.

A separate fresh Unreal material-authoring and reload cycle verified two new living-surface derivatives. Both preserve every original material connection, consume real donor moss and grass texture inputs, and add a default-disabled living-surface role without changing the terrain geometry. This is a material-composition change, not a substitute for physical relief. The actual material graph and all original dependencies were checked before the additive integration. The new material must still be judged from matched gameplay location and ground-level images; native loading alone cannot establish improved forest-floor composition.

### Distributed human-scale relief and actual material comparison

A same-camera native comparison of the new living-ground material established that the change is real but uneven in effect. At the Raised open woodland view, the median leaf role fell from 0.509 to 0.195, while the combined living spring/meadow role grew from 0.231 to 0.661. The resulting slope is visibly greener. At the dense forest location the median leaf role fell from 0.723 to 0.533, but moss rose only from 0.076 to 0.082; the change is much subtler, reflecting the authentic olive moss source and its patchy habitat. Rooted vegetation remains insufficient. Actual source projected area in two 256 m2 forest tiles was only 0.427 and 0.693 m2, respectively; it is not optical coverage or a viable broad carpet.

The next physical landform model amplifies signed existing curvature in two/four-meter neighborhoods, rather than adding arbitrary random noise. Its independently executed two-seed source qualification passed. Forest four-meter detrended RMS averaged 0.0780 to 0.0915 m and 0.0747 to 0.0887 m across the sampled windows; open ground averaged 0.0610 to 0.0825 m and 0.0564 to 0.0739 m. A total of 698 forest windows and 86 open windows gained at least 1 cm of RMS across the two seeds. The maximum local rises were 0.365 and 0.351 m; the maximum cut remained 0.28 m. Existing wet geometry and protected route constraints passed unchanged. These are portable physical geometry results, not a rendered claim; final native shared contact and visuals remain to be checked.

The owned vegetation collection also contains 72 ground plant meshes and 96 flower meshes that were not audited as grass sources. Their 338 relevant mesh/material packages match the prior acquisition. These are actual native candidates for ground-layer diversity, not a declaration that every candidate is suitable for shaded forest. Their real geometry, native wind response, source cost and ecological role must be qualified as a group. Ten existing cherry-specific fallen blossom/leaf twig meshes are also promising broad, genuinely geometric litter sources.

### New ground-cover source characterization

The subsequent Unreal metadata audit read all 168 selected owned vegetation meshes and 169 actual material bindings without mutating the donor. One mesh had an engine-default grid material and was held; 167 had owned material chains, not yet physical or optical approvals. Nine candidate forms were then exported from their actual native mesh corner data and authentic opacity/albedo atlas inputs. The resulting CPU projection is explicitly not an Unreal rendered screenshot.

Two low native forms are broad serrated-leaf rosettes approximately 42–52 cm wide and 11–12 cm tall, with 258–285 input triangles. Their masked source top-projection unions are 0.05470 and 0.08234 m2 and the sampled covered source pixels are predominantly green (86.5% and 91.7%). These are approximately 11–17 times the mean projected source area per small grass object observed in the earlier forest tile. A tiny purple-blue flowering source is a separate habitat accent, not part of the grass layer. Botanical species identity is not established by the material atlas alone. One lower strawberry-like source is held pending its buried roots and source wind-cell relationship.

The proposed 4 by 4 m irregular patch contains 88 unit-scale source plants with natural openings and a minimum separation of approximately 0.374 m. Its summed projected area is an upper estimate of 6.03 m2 (37.7% before overlap). Actual native alpha coverage, real ground seat, root-tip bending, close/distant contrast, and shared gameplay instancing remain requirements. This is a practical way to increase coverage without simply multiplying tiny clumps or ferns.

### Physical woodland soil history rather than a decorated plane

The USGS [Potter County field study](https://www.usgs.gov/publications/surficial-geology-and-geomorphology-potter-county-pennsylvania) describes forest pit-and-mound microrelief caused by overturned roots, with mounds and hollows extending from centimeters to larger landforms. This is a physical and ecological feature, not a texture channel. The new experimental woodland soil-history stage follows coherent asymmetric mounds and hollows conditioned on the existing dry-canopy, soil, rock and slope fields; it is not a simulation of a particular historical treefall. It acts on the canonical terrain mesh while retaining the original protected traversal and drainage conditions. Its two exact-source portable cases passed: 1,123 and 1,321 vertices changed by at least 5 cm; maximum realized rise was about 9.5 cm and maximum cut about 7 cm, with 19,736 and 19,912 protected drainage queries remaining exactly unchanged after the bank and fine-relief stages. This is an engineering floor, not an aesthetic target or proof of native playable appearance. The changed global terrain identity must also be requalified independently against sediment placement; no prior native result is inherited automatically.

The subsequent native combined run reproduced the exact first source seed: 2,622 coherent soil-history features, 34,127 changed vertices, 1,123 exceeding 5 cm, and all 195,642 protected drainage vertices plus 1,572 route vertices remained protected. Unreal measured 16 positive and 16 negative physical collision contacts on the existing shared terrain component, with a maximum contact error of 0.000229 cm and unchanged source water stage. The revised sediment certificate independently preserved all 84 planned prior seats. This closes a physical correctness stage; it does not establish that the visual scale of the relief is sufficient. Close rendered ground and the larger scene remain aesthetic acceptance targets.

The same actual wide shoreline frame also clarifies the pale distant ridges: reconstructed native depth and rock-role readbacks show major exposed ridges at approximately 36–42 degrees, with median rock roles of 0.888 and 0.991, respectively. Adding uniform grass there would misrepresent the slope and rootable habitat. Moderate nonrock pockets are separate; evaluating their local geometric normals, moisture, soil and mapped grass eligibility can recover authentic real terrain coverage lost through four-meter coarse blending, but should not paint steep exposed bedrock. Steep geology instead needs broken ledges, surface-scale material projection, and coherent source geometry where physically supported.
