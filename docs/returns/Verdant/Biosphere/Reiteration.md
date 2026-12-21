# A112 independent upper growth trial

Source only for Core 4fa68f99f. Add Arbor's Reiteration.h from 321d41751 and PalmarRelease.h from 525dbe8ff alongside the three V3 headers. The test inherits WoodlandFixture.h from Core. No edits to the stock generator, renderer or saves. No authoring requested.

## Portable test

In a separately admitted output directory with assertions enabled, compile Tests/Verdant/Biosphere/Reiteration.cpp as C++20 with /EHsc /fp:precise and Source/UnwrittenLands on the include path. No arguments checks swept paths, pose drift, opening thresholds and stale revisions. For each arm use a fresh process. Example with the receipt directory in CANOPY and the original stock ForestLight171Bend.log path in BEND:

```powershell
& .\Reiteration.exe wildwood $env:CANOPY $env:BEND 11201 cells
& .\Reiteration.exe wildwood $env:CANOPY $env:BEND 11202 cells
```

Omit `cells` for compact output. Budget up to 192 MiB per verbose ASCII stream (double for UTF-16 redirection). The test opens no output files. Verify the input hashes before running.

| Input | SHA256 |
|---|---|
| WildwoodMixedLate.csv | 8df8b9d7afba6047e48176ed82b01bea83bf77852e0e9c81a70f7bc2fbee1e33 |
| WildwoodMixedWood.csv | 4857d4980687429f44dcb8e14b42e286f203e0e83f0fc48ece92c7f8f1203c25 |
| WildwoodMixedFloor.csv | c9d9fe259a2e406f160f6a1829032c17c7275b2945079bab1e7a99b13fd210d7 |
| ForestLight171Bend.log | 15f18cb6f38b55dd2f0c6477ec59b7ecbf7468f6c66ac9b87ffa5f65388b6758 |

Both arms derive seed 204, ground 845b1ddb, original forest version 2, canopy 7a44f0a524e30890 and display 2f28620e5b94821d from the same generator. Keep the full 8,922 original trees and 8,594 bodies. Only 305 slope Reach and 955 slope Vault can grow. 11201 assumes A34 Scaffold and A30 Bankwood. 11202 requires A34 and A109 Palmate across the entire 955 group and removes the old directional Vault bounds even on neighbours. It uses radial slabs for these. No A107, A111 or combined fallback. The exported Bend poses describe the old control, never a registered A109 or A112 field.

* R112_CELL gives donor ID, local sector 0 to 7, tip flag, signed X Y in metres, Meadow, Clearing, clamped float sum, Opening, StemsHa and clear bit. All eight sectors include every distinct touched closed 2 m cell, including vetoes. A cell shared with the shaft counts as tip. R112_WET with the same first five fields withholds submerged land.
* R112_BLOCK gives donor, sector and the first old blocker ID or zero for a lower veto. R112_ROW gives ID, group, original row, carrier, sector, composite, light score, priority and result. Results 0/1/2 mean opening/ground/owner veto, 5 lost competition and 6 provisional. All 10,080 directions use the same test across the map. The best structurally clear direction is frozen before V5, ground, map and conflict tests. No second choices. Compete simultaneously against all higher nominations, even those that themselves lose.
* R112_XY_ONLY gives donor, sector, count of intersected unmeasured floor discs and least guarded height available above the old terrain at their anchors. The survey checks the real 262 midstory bands, 2,617 tilted low woody holds and 3,667 nursery plus 896 fringe logical poses, keeping the 75 mm gap plus pose allowances. 8,922 exact adult roots remain with the original canopy. The other 86,151 records lack a plant height. Include the 75 mm gap and both registration allowances when testing potential horizontal overlap. Brakes, bank rows, exact upper water, occupied routes and other current claims still require a complete owner read. Unknown never certifies. R112_SURVEY_ONLY always reports live=0.

## Owner seam

Use `namespace R=Verdant::Biosphere::Woodland::ReiterationTrial`. Keep one immutable R::Baseline alive for the full transaction. Supply the actual World, frozen Canopy, corresponding BeltMix, ready V5 LivingCanopy::Index, exact Profiles, source Version and source Display in that order. R::Ticket requires Recipe (R::Rule or R::Palmar), Generation, Claims, Surface, Water, Habitat, Assets, fresh Edition >2 and SurveyOnly. Those nonzero stamps are owner receipts covering exact inputs, transforms, access, art, lower holds and edits. Never use the test constants in a host. Invalidate on any change. Distinguish all revisions and roles in persisted identities.

Call Plan::Begin(key,base,host), then Step(key,positiveBudget,host) until Ready(). Preview(key,host) only stages. Call Verify(key,positiveBudget,host) over the entire staged list before any atomic reveal. Each unit is one host tree, nomination contest or paired winner read. Discard on false, missing result, stale ticket or failed current read. Certified(key,host) requires both reads for every winner and is always false for a survey. Host methods are const, with signatures in the test.

* Current binds this generation, exact frozen owners and all still-valid permissions. Original checks the actual original logical row, identity, group, canonical mesh, signed registration, physical proxy and prior rights. Old grants stay occupied in full. The only exemption in the new sweep is its own original donor, whose composite junction and unchanged original prefix need separate verification.
* Lower(key,offer,discs) must check all existing lower holds including unseen rows, full motion, original buffers and protected habitat. Return optional bool. Screen(key,offer,discs,phase) additionally requires actual ground, upper water, structures, paths, protected openings, remaining physical and habitat rights, budgets, donor junction and asset checks. Null in either invalidates a live transaction. Discs are absolute island metres with motion, before pose allowance. Reserve .024 m on each side in XY and Z, keep all stricter separations, reject tangency. The last disc is the full 2.85 m scaled head. Do not use the smaller hard radius. Subsequent lower layers must respect the same retained covers.
* Read returns optional Reading from each distinct Registered and Packed observation with measured island transform including scale and the actual upright capsule. Require identity, row, carrier, original group, sector, target mesh, actual parent name, original seat source, unchanged motion and all four verified seats. A109 maps to Bankwood seats only after actual A109 verification. Hold the full 2 mm pose limit on the new fork. Never infer a packed order from a logical HISM ordinal.
* CellsAt, Blocked and Report are diagnostic sinks only. No camera, eye, sun witness or raster enters nomination.

## Evidence and limits

A private arithmetic check covered 37,152 shaft samples across two species, eight directions, three scales and six chords with at most 195 discs in those cases. Around Bend, 37 donors without the final V5 weights or complete live permissions gave 121 versus 85 possible headings and 13 versus 9 provisional donors for A30 versus Palmate. All eight attempts for 876178440243 hit the retained round Palmate bound at 876178440241. Keep that negative. Check 876178571318 sector 2 and 876178636853 sector 5 in the full output. At (-310,-220), the latter needs Meadow plus Clearing below approximately .580346 as well as every other veto. These are diagnostics after selection. No sightline is guaranteed. C++ replay, complete current rights, actual motion, registration and rendered closure remain unverified.

## Integrated checks

Run `Tests/Verdant/Biosphere/BranchSurvey.py Canopy2e74 ForestLight171Bend.log FRESH_DIRECTORY` in a leased MSVC process. The runner checks the four hashes above before writing outputs, extracts the retained placement methods, runs the boundary case and runs each edition in a separate process. The new R112_BATCH records retain original display key, ordinal, stand row, carrier, tree ID, selected mesh and batch index in that order. R112_LAYOUT totals are observational. Only two baseline groups and up to sixteen directional additions are possible. The retained_shifted count tells how many original trees would get a different random-stream position even though their own mesh did not change.

### Original wind and leaf variation

Use `Tests/Radiance/AuthorCanopy.py OrdinalMaple Arbor172A` under the author lease. This duplicates only the pinned maple master in a scratch project. Keep any resulting M_OrdinalMaple outside package inputs. For a reviewed development editor trial the diagnostic master must be present at its corresponding Bough package path. Authoring, branch staging and ordinary play are independent.

Capture forward Pines with ForestLight.py using `--crossing A --regions --depth-stops ForestLight170Pines --canopy-wind --no-drift --palmate`. Repeat with `--hidden`, then make a second pair with `--ordinal-maple`. A repeat visible Palmate capture with unchanged switches provides the normal colour variation. Use fresh keys and the ordinary guard on every invocation.

* `Tools/Radiance/CanopyDepth.py VISIBLE HIDDEN --trial ORDINAL ORDINAL_HIDDEN --crossing --per-frame --crown-clock --ordinal-maple` requires the same 22 registrations, all seven original maple streams, identical hidden backgrounds and identical visible masks. Reject partial results.
* `Tests/Radiance/MapleColour.py PALM_KEY REPEAT_KEY ORDINAL_KEY` reports both differences per frame against the same first capture. Check the full image and both low-shoot details at f1133. The comparison covers RGB differences behind foreground foliage that a sky mask cannot measure. No automatic visual acceptance.
* `Tests/Radiance/MapleColour.py --geometry ForestLight171Lift ForestLight171Palm` is a sensitivity control only. Frames 1133, 1305, 1463, 1623 and 1784 had 471, 0, 10, 0 and 0 primary sky-mask differences. At 1133 the low-leaf rectangle had 5,859 pixels with a channel changing by more than eight code values. These figures include renderer variation. They say nothing about the unrendered ordinal material.

## Measuring what is below the fork

Run `python -B Tests/Verdant/Biosphere/TestBranchFloor.py ARCHIVE` with the complete Canopy2e74 directory. Then use `BranchFloor.py ARCHIVE --inspect 876178571318 876178636853`. This measures the available height over terrain at archived plant anchors. Each 25 mm or shorter segment includes half its horizontal length in the disc test and uses the lower endpoint for height. The first intersection matters on a rising stem. Across 10,080 headings, 10,020 have possible overlaps and the smallest height budget is 5.714 m. The two Bend examples have 11.049 and 11.277 m at sectors 2 and 5. These are measurements of terrain geometry only.

For an independent development editor measurement use the same visible first-person Palmate crossing command as the ordinal control, adding only `--clearance`. Read with `BranchFloor.py ARCHIVE --registered LOG --inspect 876178571318 876178636853`. Require all original actors, the complete landscape, 4,858 additional young trees, 955 slope Vaults and 305 slope Reaches. The game thread scans at most 4,096 lower transforms and 32 donors per tick and checks the component inventory, meshes, bounds and pose checksums at the end. Exclude the run from timing.

Every lower mesh box is transformed into island coordinates and expanded on each axis by 50 cm assumed movement, 7.5 cm gap and 4.8 cm combined registration allowance. Each 2 m cell stores the highest such top. Each new moving chord uses four enclosing boxes plus a separate full head. The eight results per donor are metres in local sector order, with 999 for no common cell. Refine zero and negative results. This wide screen cannot certify motion, packed transforms, habitat or permission to grow. No trial writes any plant or world state.

## GPU phase and position

Use `--phase-gpu` in two separate visible first-person Palmate depth runs, first with the original Sunleaf material and then with `--ordinal-maple`. Exclude both from timings. Keep `--clearance` and hidden comparisons separate. The editor reads only after tree building finishes and checks every logical row against a unique renderer slot, the same component and world, and the packed affine transform. Each read uses at most 512 instances. The decoder preserves the original axes and split translation while carrying three additional values in the otherwise unused axis w components. Read RandomID on stock and the single custom float on Ordinal. A zero fraction is valid.

Require seven WOODLAND_PHASE_GPU rows, covering 1,624 instances, each with exact original ordinal phase and checksum, at most 2 mm translation difference and .002 maximum axis difference. Require WOODLAND_PHASE_DONE only after the final slot recheck. This does not verify material output or authorize different grouping. The depth, RGB and wind comparisons above remain independent. The reader tests use a closed Palmate log with synthetic GPU rows and 18 negative cases. UE compilation, packed observations and rendered parity remain pending.

## Whole-stand editor comparison

Run the visible Palmate Bend control in a dedicated Development Editor session with `Default --palmate --crossing Bend --regions --canopy-wind --depth-stops ForestLight171Bend --no-drift --clearance --growth` after a successful compile. The control needs the existing Palmate mesh only. No proposed composite is loaded, shown or saved. Exclude this measurement run from performance comparisons. Repeat from Pines to check independence from the walking route. The live region index and plant measurements may disagree with the older archive.

The survey retains the exact channel and rock circles from PlantWildwood, arrival and approach exclusions, the current regional profile and all 22 registered adult groups. It measures every fork against the older canopy and the registered lower-plant grid. It picks one direction per donor from local light and free space only after those tests. The opening, terrain and map checks then either accept this direction for competition or eliminate the donor. The editor samples the 2 m habitat cells only for the chosen direction. The detached executable still measures all eight for diagnosis. Neither receives a camera or target tree list.

`BranchFloor.py ARCHIVE --registered LOG` checks all 1,260 proposed display memberships against the two original order and trunk fingerprints. It rejects omitted, duplicated or reordered instances, newly assigned parent indices, mismatched sector names, blocked selections and any assertion of live authority. WOODLAND_FORK results use the R112_ROW codes. WOODLAND_FORK_BATCH records include every retained row. WOODLAND_FORK_DONE is provisional until the lower-layer recheck emits WOODLAND_HEADROOM_DONE. A result of 6 describes competition alone. Water above the surveyed channel, other habitat and route rights, verified moving attachments and packed composite reads remain necessary.
