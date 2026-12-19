# Vale understory, revision 1

**Portable geometry PASS. Native assets, rendering, GPU cost, traversal and game acceptance NOT RUN.** Original procedural models for the fresh world. No previous plant geometry, anchors, distribution, saves, meshes, textures or maps are inputs. Reuse the existing project herb material. No new plugin, generator at runtime, scatter, plant writer, physics or world selection. Core owns placement and the Unreal window. Arbor owns tree art.

## Forms and cost

Four authored tiers per model retain the same axes and contact points. Use [Vale.json](Vale.json) for exact package names, triangle counts, unit-scale envelopes and float32 buffer hashes. Names are fictional forms, habitat strings are artistic cues. The same static form may occur in several communities.

|StemClass|Forms|Character|
|---|---|---|
|3|SpringVase, HollowVase, CopperCurl, ForkedFan|Arching vase, low broad shelf, warm ledge fern, forked stipes. Separate pinnae, sori on fertile fronds and curled new growth.|
|1|HoneyRay, AmberRay, MistBell, TideBell, VioletSpire, SnowStar|Gold and orange rays with disc florets, two drooping bells, palmate leaves under a spiral of bicolour flowers, low alpine rosette.|
|2|SilverAir, AutumnAir, SeaComb, PaleComb, BronzeDrop, GreenDrop, HillTuft, LowTuft|Airy branching heads, pale folded strand blades with awned spikes, wet-margin pendant seed heads, two short tufts.|

At one copy of each model, triangles are 50715 / 18741 / 7174 / 4039 and source vertices 41010 / 17459 / 7205 / 4534. The four packed source buffers combined are 4,899,676 bytes at 14 float32 attributes per vertex and three uint32 indices per face. No instance, native buffer, shadow, draw or frame cost inferred. High-detail SpringVase reaches 7654 triangles, LowTuft reaches 456. Use the measured budgets when choosing HISM groups. Screen thresholds 1 / .135 / .053 / .018 need matched native checks in motion. All surfaces have real geometry, one intended two-sided section per mesh, no billboards, collision or navigation.

## Placement inputs for Core

Use only authorized new-world identities. Model root at ground (0,0,0) cm and local Z up. The fitted surface normal determines the up axis. Wind rotation is about (0,0,−8) cm. Wildwood 3a920f0f uses scale (Size,Size,Tall) with Size .54…1.4384, Tall / Size .84…1.19 and seat grade ≤.61. No negative scale. Horizontal lengths below multiply by Size and vertical by Tall. Convert cm to metres by .01. Recheck outside this range.

* minCm and maxCm enclose all four rest tiers. extensionCm pads both signs of L0 for the complete tier union and material motion. radiusCm describes rest, sweptRadiusCm covers motion on a level surface. tiltedRadiusCm conservatively covers every yaw, lean direction and surface grade through .61. These are visual extents. A fixed .44 m stone veto cannot guarantee full frond clearance, especially for the two large vase ferns.
* rootRadiusCm covers buried endpoints. buriedCm is their minimum depth after motion relative to the fitted tangent plane. Minimum 5.9 cm before scale, enough for the existing 5.6 cm non-flat seat input. supportCm encloses faces approaching within 1 local cm of that plane, with a maximum radius of 28 cm. Verify the actual floor, bank, rock mask, seat and slope at every root. The plane test cannot establish native contact.
* Use one approved material per group. /Game/UnwrittenLands/Landscape/M_HerbWind at 3a920f0f has asset blob 9bc5948c960ab56e5d8a72be6fcc70682f97bbab. Set StemClass explicitly per form on existing shared weather and contact MIDs. Continue Wind, Epoch, Response, Wetness and FootGrass inputs. LivingLandscape currently assigns Motion only to old paths with M_Woodland. New meshes need explicit admission for M_HerbWind and WPO or default StemClass zero holds them still. ValeAuthor checks the original 51,282-byte package against the SHA-256 in the catalog and requires its 36 cm displacement bound. Do not enable motion by a broad path wildcard. Keep existing land and palette gates separate.
* UV0 U .02–.98 stays in the solid mask range. UV1 U encodes Arbor tissue (0 stem, 4 fern, 6 fertile, 20 leaf, 24 petal, 26 grass, 28 awn) plus UV0. V follows growth. Vertex linear RGB holds pigment. Alpha carries flex for compatible surfaces. M_HerbWind rotates the whole clump around the buried pivot, preserving flower and leaflet joins. VioletSpire is a separate static option. Do not double up Core's existing procedural lupine.
* Stage via the existing owner with stable form keys. Only visibility and authored LOD may depend on view. Retain the approved fresh-world fallback until all chosen native models and material parameters are verified. Keep deferred entries out of the palette. To roll back, omit the new binding and keep the recipe and its receipts intact.

## Reproduce offline

In this directory run Python 3.12 without optimization. No editor modules or third party dependency for the first two commands.

```text
python -B ValeAudit.py
python -B TestVale.py
python -B ValeProfiles.py <new-output.png>
```

The audit checks 72 meshes, triangle and UV areas, normals, winding, valid edges, pigment, sizes, burial, 250 shared growth markers and hashes in shuffled order. TestVale checks selection, yield and malformed mesh vetoes and directly rotates 1,684,992 vertex samples across eight directions and three aspect ratios. Peak sampled displacement at maximum scale was 18.4741 cm. The analytical bound also fits the material's 36 cm limit.

Optional profile study uses Pillow 12.2.0. It projects generated triangles at six headings, omitting faces entering the buried base, with one scale per form. L3 occupied pixels summed over those views ranged from .787 to 1.016 of L0. The far fern tiers keep deep notches where individual pinnae merge. The labelled sheet shows one of the six directions with approximate face ordering and vertex pigment. This is a shape diagnostic. Check silhouette, wind, edge aliasing, WPO culling, light, crossfade, shadow and actual costs at fixed exposures on the native walk.

## Later native window only

Core can use ValeAuthor.py as the full editor Python script in an isolated project with Geometry Script and the reviewed material. Use the existing lease, reserve preflight and UNWRITTEN_REVIEW_YIELD path. Flags are `-ValeHerbs -unattended -RenderOffscreen` plus optional `-ValeForms=SpringVase,HoneyRay,SilverAir` to bound an initial authoring pass. Without the subset the script selects all 18. The script only creates new /Game/UnwrittenLands/Verdant/Biosphere/SM_Vale_* meshes, verifies levels, triangle counts, one section, UV channels, material and collision counts, then saves. An interruption can leave a saved subset. Inspect receipts and select only missing names without replacing owner work. Verify actual UV1 retention, material response, loaded geometry and cooking before adoption. No native command was launched in this return.

## Wildwood 118

See [the matched editor review, tests and integration limits](../../../docs/returns/Verdant/Biosphere/Wildwood118.md). Copse now has four native assets. ValeEdge and Lowbush are separate optional recipes. Use `python -B ValeEdge.py --test`, `python -B Lowbush.py --test` and `python -B ../../../Tests/Verdant/Biosphere/LowbushCheck.py` from this folder. The approved authoring window uses the existing editor lease and immutable input for each group. Display changes must retain the original population and exclusions.
