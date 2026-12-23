# Wildwood — Lantern Hollow: private comparison candidate

**Base:** `e08d635873fd928b73f75fa8225dc7a802c85314` (GitHub main). **Status:** source implementation and portable qualification; private asset preflight completed with explicit dependency blockers; native comparison and owner visual acceptance remain separate. This is not a claim that the destination is already playable.

## Control and admission

Guide 135 and guides 03, 13, 46, 50, 58 and 59 govern the comparison. The ordinary `Verdant::CoveSelection::Wildwood` entry asserts seed **204**, digest **0x845b1ddb**, surface recipe 8, forest version 2, bank edition 0. Ridge's digest is `0xcdc194a5` and Riverbank uses a different bank edition. The new route enters the same `AIsland::Visit` and `PrepareWoodland` code, not a duplicate terrain generator. `UWaymark::LanternComparison` is a nonreflected ephemeral field. The static Store function, manual save/new/reopen paths, and the comparison pause menu refuse persistence; return reloads Windward. Its prior recipe and flag are restored on failed rebuild. No physical recipe, save ID, river, tree placement plan, collision query or random stream was edited. The original authored map is separately available if privately cooked.

## Actual source artwork

The preserved reference is Reach `f3b19a54bb05b75a874e9bd16bc3b515f380efd3`, `/Game/Foundry/L_LanternHollow`; previous private verification recorded 2,513 placements and 58 different meshes. `Tools/Verdant/Lantern/Palette.json` names only existing source package paths; `extended_preview_count` distinguishes variations actually used in that reference from additional compatible variations from the same asset library. No licensed binary is included in this branch. Source staging has 428 files and 6,245,258,531 bytes before derived surface assets; 430 packages and 6,306,386,285 bytes including both native-imported ORH textures. Each file is compared against the original with SHA-256. The original private Reach and earlier art studies are untouched. The private authored map and asset dependencies may be cooked into an owner-local build only through explicit admission; the ordinary public build must not include these roots or show a misleading unavailable choice.

| Role | Actual source | Variations admitted by source palette |
| --- | --- | ---: |
| Mature conifer | Norway spruce A/B/C skeletal Megaplant | 3 |
| Mature broadleaf | Black Alder SimpleWind Forest 01–09 | 9 |
| Young growth | Black Alder 01–06 saplings, seedlings 01–02, Norway spruce D skeletal | 9 |
| Grass | grass_medium_01 | 17 |
| Fern | fern_02 | 4 |
| Flower | dandelion_01 | 5 |
| Moss-rock | rock_moss_set_01 | 6 |
| Root | pine_roots a/b | 2 |
| Cliff, stone, stump, fallen trunk | xibjbg3, SM_xlnkecr, tree_stump_01, dead_tree_trunk | 1 each |
| Reference trail | vbhsfesga | 1; **not applied as an authored trail** |
| Floor and exposed rock | wjvpaff and xibjbg3 source scans | 2 scanned texture sets |

The source palette includes all compatible same-library variants, but native asset/class/quality admission determines which may truly load. No maple, birch, fungi, individual loose leaves, shrub, bilberry, sorrel or tall-reed scan has been established in this source library. Existing unsupported roles remain visible and are counted as explicit legacy gaps rather than misrepresented as flowers or grass. The physical tree carrier remains the original hidden `SM_FirNanite` batch; the rendered mature stock art is hidden only after replacement component counts match. Physical rock carrier and its masks are preserved. The actual visible stone/moss palette is selected using unchanged terrain moisture and exposed bedrock, with fit checks against the canonical rock envelope. Native source asset bounds measured during preflight, compared with the original GroveArt authoring geometry, suggest the bare stone and two moss-rock shapes fit the bounded aspect ratio; this is a screening result, not collision approval. Where an exact-width actual rock is geometrically incompatible and no bounded moss-covered scan fits, the visible stock rock remains and is logged. This preserves a visible obstacle rather than hiding it. Fitting bounding boxes is **not proof** of true collision/trunk/grapple surface alignment.

## Rendering and integration

All admitted mature display groups select actual visual variants from a separate stable hash of the canonical pose and form; all stock parent IDs, ordering and exclusion calculations remain untouched. Static art is HISM; skeletal spruce uses UE5.9 `UInstancedSkinnedMeshComponent` and its original asset user data, with the official `DynamicWind` provider fed the existing island wind vector. No new weather clock. BlackAlder SimpleWind source collection `MPC_GlobalFoliageActor` retains authored defaults at nominal wind speed; the comparison alone scales its speed/strength and vector direction where supported from the same existing WindAt. Seasonal defaults are untouched. Young conifers reuse the native Underwood registration/reveal lifecycle. The separate production Midstory, Nursery, and Riparian cohort writers also retain their signed stock receipts and replace only presentation with actual source spruce D or height-compatible Alder young art; companion visibility follows existing staged reveal, cancellation and retirement. This covers all active stock young-tree population writers; dormant private trials remain separately scoped. Source fill preserves canonical stock cull distances. Root scans add deterministic nonblocking decoration only on directly traced, gently sloping terrain near eligible mature roots. Meadow/Underwood/LivingLandscape retain their original site acceptance, habitat and wetness rules; visual fitting is separate. Actual near-ground grass, ferns, moss and young growth retain reference shadow casting (subject to native frame-cost qualification); global lighting settings are unchanged. Ground adapts the actual scanned base, normal, AO, roughness and height to the existing slope/soil/cliff/bank material graph; the underlying fitted terrain, surface and rainfall state stay intact. The ground uses the reference two-metre material scale; cliff texture pitch is initialized from the actual 546.8cm source cliff height and requires visual acceptance. The derived ground and cliff ORH textures is privately packed from original ORM and height (not treating the original metal channel as height). Untested native shaders, wind and visual fit must not be promoted merely because source compiles.

## Verification matrix

| Check | Status | Evidence |
| --- | --- | --- |
| Canonical identity guard incl. Ridge/Riverbank/older forest | PASS, portable | `Tests/Verdant/Lantern/Rules.cpp`, MSVC C++20 `/W4 /WX` |
| No-save guard and deterministic visual hash | PASS, portable | same test; 9 variants distributed 12,344–12,850 over synthetic full footprint |
| Native log/evidence parser regression | PASS, synthetic unit fixtures only | 9 parser tests including missing physical region cell, reentry mismatch, required-art gap, missing roots, unmatched camera, missing actual walk/run, save-byte mutation and exact route; not native gameplay proof |
| Exact binary staging and source permission boundary | PASS, file verification | private SHA receipt; source-only Git status |
| Native package class/dependencies/materials | PARTIAL, 60 mesh loads verified | Actual UE commandlet: all 60 authored art candidates loaded with intended classes, bounds and materials; 253 hard package dependencies, 2 mounted InterchangeAssets material lookups unresolved. Both derived textures saved. Stock template inputs absent in the initial clean clone and subsequently copied byte-matched from existing local base. Spruce A/B/C confirmed DynamicWindSkeletalData and ProceduralVegetationLink. |
| Geometry/producer/water/parent parity, native landing | NOT RUN | matched `Tests/Verdant/Lantern/Compare.py` log checker |
| World visual coverage, regional counts | NOT RUN | `LANTERN_REGION`, `LANTERN_DRAW`, `LANTERN_GAP`, `LANTERN_ROOT` counters; exact canonical tree and rock coverage per form and 128m tile must match control, first twin, and repeat entry |
| True collider envelope, grapple, cut, shelter, wildlife, camera | NOT RUN | Actual rendered/collision and interaction checks required |
| Save byte-level isolation, return, re-entry | NOT RUN | Snapshot exactly existing slots before and after; comparison route no writes |
| Motion, GI, fog, HDR, ray tracing and wind | NOT RUN | Private matched player-height captures and measured walking, running and 45-degree camera rotation; a collision-safe 24m corridor is chosen from the original world |
| RTX 5070 Laptop GPU frame timings, 1% low, memory and stream hitch | NOT RUN | `Tests/Verdant/Lantern/Profile.py` reads matched stable site windows and native GPU/CPU, draw-call and memory counters; 4 synthetic profile tests pass. Fixed-step proof does not count as FPS. Separate screenshot-free uncapped runs, generation/load wall timings and final GPU qualification remain. |
| Owner visual acceptance | NOT RUN | Owner must actually explore destination |

**Private build workflow:** run Stage.py against the read-only Reach root into a distinct D: checkout, then PreparePrivate.py in the UE editor commandlet with D: temporary data. Core owns the native compile/packaging lease and supplied receipt admission; no parallel writer. The staged private reference binary packages and matching screenshots/diagnostic logs stay local. Source branch can be built without private art; the new route is admitted only when complete required palette package availability is proven. The comparison is not a new journey or a promotion of the art standard to other destinations.
