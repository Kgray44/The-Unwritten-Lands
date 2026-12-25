# Studio biome recipe authoring

The data-authoring CLI edits **new, versioned recipes** accepted by the existing
`StudioBiomeRecipe.h` format. It is not a second ecology engine, a destination
editor, or a way to change live saves. Climate, terrain contact, ecological
families, population seeds, asset admission and placement remain owned by the
existing native systems. A named region proposes a continuous influence;
it does not force a particular species or ground coverage.

## Start with an authored example

From a source checkout, create an independent working directory and use fresh
output filenames. Existing files are never overwritten.

```powershell
python -B Tools/StudioBiomeAuthor.py import Tests/WildwoodStudio/hanami-sheltered-shore-study.txt D:/UnwrittenLands/Evidence/hanami-author.json
python -B Tools/StudioBiomeAuthor.py inspect D:/UnwrittenLands/Evidence/hanami-author.json
python -B Tools/StudioBiomeAuthor.py families
```

The JSON contains each stable region ID, name, background/local mode, center
and inner/outer radii in **metres**, boundary jitter in metres, climate normal,
optional named family overrides and optional signature lineage. Edit the JSON
directly or use commands, each writing a new file. For example:

```powershell
python -B Tools/StudioBiomeAuthor.py region-edit D:/UnwrittenLands/Evidence/hanami-author.json D:/UnwrittenLands/Evidence/hanami-revised.json sheltered-blossom --geometry 32 24 20 86 8
python -B Tools/StudioBiomeAuthor.py family-set D:/UnwrittenLands/Evidence/hanami-revised.json D:/UnwrittenLands/Evidence/hanami-moss.json sheltered-blossom hardwood moss=75
python -B Tools/StudioBiomeAuthor.py export D:/UnwrittenLands/Evidence/hanami-moss.json D:/UnwrittenLands/Evidence/hanami-population.txt
```

The optional family override starts with the **actual current native source
catalogue**, not a copied default table. Its four tree-group percentages
(conifer, hardwood, pioneer, wetwood) sum to 100. The other fields are independent
0–100 target controls, not percentage-of-world coverage or water cells.
`family-reset` restores the canonical default family. The 16 existing families
are shared with Verdant/Ecoregions. No new family enum or C++ per-biome branch is
required.

## Start a different biome

```powershell
python -B Tools/StudioBiomeAuthor.py new D:/UnwrittenLands/Evidence/ridge-map.json ridge-and-meadow --background woodland --id 1
python -B Tools/StudioBiomeAuthor.py region-add D:/UnwrittenLands/Evidence/ridge-map.json D:/UnwrittenLands/Evidence/ridge-local.json exposed-ridge 2 --geometry -100 80 20 80 6 --climate -1.3 .43 -.6 -.8 .84 40
python -B Tools/StudioBiomeAuthor.py export D:/UnwrittenLands/Evidence/ridge-local.json D:/UnwrittenLands/Evidence/ridge-population.txt
```

Climate arguments: temperature offset °C, regional rainfall 0–1, **downwind**
unit X/Y vector, storminess 0–1, local treeline metres. They are climate normals,
not live weather. One background is required. Up to seven local regions can
overlap; each has a unique stable positive 32-bit ID and lower-case name.
An outer radius must exceed the inner radius and jitter may not exceed half
the blend width. Current volumes are radial with seeded irregular boundaries;
future texture/polygon influences belong to the same field owner, not this CLI.

For faster iteration, copy a named zone's climate, family overrides and
signature proposal into a *new* stable ID/name with explicit local geometry;
remove only local zones. Both operations create new files, never mutate the
source recipe or copy an existing stable region ID:

```powershell
python -B Tools/StudioBiomeAuthor.py region-clone D:/UnwrittenLands/Evidence/hanami-author.json D:/UnwrittenLands/Evidence/hanami-two-hollows.json sheltered-blossom second-hollow 17 --geometry -40 50 12 55 4
python -B Tools/StudioBiomeAuthor.py inspect D:/UnwrittenLands/Evidence/hanami-two-hollows.json --half-extent-m 256
python -B Tools/StudioBiomeAuthor.py region-remove D:/UnwrittenLands/Evidence/hanami-two-hollows.json D:/UnwrittenLands/Evidence/hanami-single-hollow.json second-hollow
```

The optional explicit square terrain half-extent checks a geometric bound from
the actual native radial influence: edge jitter is bounded by its amplitude,
so positive influence is impossible beyond Outer+jitter, guaranteed strictly
inside Outer-jitter (geometry only), and full core is certain within
Inner-jitter when nonnegative. The report warns if a region cannot possibly
influence the selected domain, may cross its edge, potentially overlaps another
local region, or one guaranteed full core can cover the whole domain and
suppress the background. Pair overlap is conservative: the circle intersection
may itself be outside the map. The geometric audit is NOT an ecology sample,
actual coverage, native fingerprint or asset/terrain qualification. It does not
change exported bytes. Choose native comparison stations on both sides of
the reported blend band and actual physical terrain; evaluate retained
influences using the existing native sampler/visualization. This follows the
[Ecoregions authoring and evidence rules](../55-VERDANT-II-ECOREGIONS.md) and
[world identity contract](../03-WORLD.md), without introducing a second
generator or requiring the experimental PCG Biome Core plugin.

## See the authored transition layout before native sampling

Use a fresh SVG output to compare named region shapes and potential transition
cells before spending a native test slot:

    python -B Tools/StudioBiomeAuthor.py layout-svg D:/UnwrittenLands/Evidence/hanami-author.json D:/UnwrittenLands/Evidence/hanami-layout.svg --half-extent-m 256 --resolution 64

This authoring map uses whole-cell minimum/maximum distance and the existing
radial jitter bounds, not a new ecology sampler. Pale cells cannot intersect
any local support; a tint means a single local support is possible somewhere
in that cell, saturated cells are guaranteed full core throughout the cell
with no other possible local support, and hatching indicates a cell meets
multiple possible supports (not necessarily actual overlapping influence).
Labels preserve signed coordinates, region IDs/names, background and canonical
recipe SHA256. Native seed-dependent noise, physical terrain, ecology and
populated assets are deliberately not sampled. Choose a suitable grid
resolution (16-128 per side); use existing native CSV and route evidence
to qualify actual regional weights and V15 continuous traversals. The SVG
is a disposable authoring view, never part of gameplay UI, a native save,
or a new asset palette. The example retains explicitly unbound Hanami
signature proposals. It does not depict cherry trees or realized geography.

## Reuse palettes between biome maps

A map and the ecological character of a zone are separate. The same authored
climate normal and sixteen-family override palette can be reused in another
map without reusing a placement seed, region ID, geometry, or save. Keep recipe
files as a small palette library; the tool reads either native TXT or editable
JSON donor documents. Importing a local zone requires an explicit new ID/name
and five spatial parameters in the destination coordinate system. Applying a
palette to an existing region instead preserves its stable ID, name, mode,
geometry and all other regions, including the required background.

```powershell
python -B Tools/StudioBiomeAuthor.py region-import D:/UnwrittenLands/Evidence/ridge-map.json D:/UnwrittenLands/Evidence/ridge-with-hollow.json Tests/WildwoodStudio/hanami-sheltered-shore-study.txt sheltered-blossom spring-hollow 21 --geometry -60 36 18 72 6 --signature keep
python -B Tools/StudioBiomeAuthor.py region-palette D:/UnwrittenLands/Evidence/ridge-map.json D:/UnwrittenLands/Evidence/ridge-woodland.json Tests/WildwoodStudio/hanami-sheltered-shore-study.txt sheltered-blossom woodland --signature clear
```

When the donor carries a signature lineage, choose explicitly: `keep` preserves
the same proposed botanical lineage (including across regions), `clear`
removes the proposal, or `remap --lineage-id 2001` assigns a *new unused*
lineage. A new ID is not an asset and does not create a species. This avoids
silent reuse of a botanical identity when combining independently authored
recipes. The result contains only the existing native grammar; CLI output
reports base and donor canonical manifest SHA256, the chosen donor region,
and signature policy. Inputs are immutable and existing output paths are never
overwritten.

Run `inspect --half-extent-m 256` on the resulting map before exporting; native
terrain, site suitability, continuous regional blending, population identity,
and admitted species remain authoritative. Neither palette transfer nor a
geometric preflight qualifies a biome's actual appearance.

## Hanami / Rosewater Hollow constraints

The included **hanami-sheltered-shore-study** is a new proposed recipe using the
known Studio Bank vicinity only as a trial center. It is **not** the Hanami
destination Rosewater Hollow, which requires a real mountain lake, island,
waterfall, safe bank and dark woodland approach. Its background remains the
canonical mixed woodland. It nominates a sheltered flowering region with age,
shrub, moss, litter and deadwood structure, and preserves a more exposed
meadow transition. Actual terrain contact, shelter, physical soil/substrate
evidence, canopy gaps and suitable drained benches still determine feasibility.
No tree is fabricated or replaced by conifer to satisfy an unavailable
signature. Lineage 1001 is an unbound proposal, not a cherry material or asset
ID. No blossom particles, seasonal deposits, lake or island is claimed.

The governing Hanami README and Rosewater Hollow briefs require genuine
near/far silhouettes and botany, dark conifer breaks, safe branch clearance,
varied age and forest floor, true wet bounds and no artificial colored water,
rock or lighting. This authoring format cannot certify those art/hydraulic
requirements. They remain explicit native acceptance criteria on a fresh
recipe/destination and admitted species palette. Existing player worlds and V1
remain untouched.

## What qualification means

The CLI validates bounded ASCII native grammar and JSON, canonicalizes region
and family ordering, refuses duplicate IDs/names/rows/unknown fields and
round-trips exported text. It reports a manifest SHA256 for file identity, never
pretends it is a native biome fingerprint. The existing C++ reader, terrain
recipe fingerprint and world seed remain the native authority.

Python source/CLI tests:
`python -B Tests/WildwoodStudio/TestStudioBiomeAuthor.py`.

Native-parser portable replay fixture:
`Tests/WildwoodStudio/StudioBiomeAuthorReplay.cpp`. Compile separately using
the project's strict portable runner and invoke with original TXT plus
exported TXT. It requires the real C++ reader, identical terrain recipe
fingerprint, and identical continuous region, family and proposed lineage
samples. It does not start Unreal, certify actual collision, or certify
visual appearance. Native rendering and physical contact are tested by the
separate named-biome disposable game route, which uses the frozen map and
independent population seed and records actual near/far placements/reentry.
The prior 77ea named trial passed this technical route; the new Hanami recipe
is not qualified until independently tested. No live-world mutation or
publication is included in the CLI.
