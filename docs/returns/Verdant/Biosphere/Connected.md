# Uplands openings and connected woodland

**Opening • Core source integrated.** The editor-only change is 1f2601af on b3c02b41, included unchanged in Core 4178896a. Tests are cdea2b9d. **Wider planting • portable PASS, inactive.** 88fe522f is a separate fresh-world proposal. No other population writer, save upgrade, map or asset change.

## What to look for in the game

Core's Uplands editor route uses a new standalone world with `-VerdantGenesis -ValleyUplands -ValleySeed=205` (also 207 and 222). Use Core's unattended offscreen WaymarkTest and its footing, watershed, escarpment, fracture, reach and isolated save switches per 4178896a Tests/Verdant/Genesis.py. Compare the same walk with and without `-ValleyPilot -ValleyForest`. No Cove, West, supports or saved arrival. Expect mixed birch and maple above a richer forest floor on the 205 bench, a more open, wetter 207 approach, and a stronger meadow component near 222. These are predictions. Native capture, travel, packaged play, co-op and human acceptance are **NOT RUN by Biosphere for this increment**.

The existing FPilot checks the exact seed, producer 54530104, digest, dimensions, original trees, two distinct registered stone groups in either order, 1,200 scarps and original creek length. Core grants each physical trunk. The portable replay includes the fitted stream, supported boulders, flow obstacles (1 / 3 / 0), tidal tail, generated shingle, all original floor methods and the same 31 plant slots. Island stock is distinct from the opening index.

|Seed / terrain|Firs / rocks / shingle|Course / with tail|Indexed|Trees / bodies / herbs|Forms|IDs / trunks / full|
|---|---|---|---:|---|---:|---|
|205 / 1d843395|5953 / 1286 / 1073|162 / 170|1715|55 / 48 / 1010|5|a9003f56c38e9b49 / a013381e8894b023 / 01d4c212a12331f8|
|207 / bf9257ba|3476 / 1250 / 1338|127 / 136|1376|45 / 31 / 700|6|dc5f0f852d7265f8 / 867af61d24268f53 / a8b6ce1995114ac7|
|222 / 88e632a1|5915 / 1436 / 1578|155 / 163|2034|70 / 62 / 934|6|3769caf02939f0a5 / 531aeebca7c613aa / d47448c031f37e0e|

Projected clearance to proposed rotated proxy disks after subtracting a 44 cm movement radius, in metres. Walk east along Y=0 to X=47.718, turn to Y=3.463 and continue 8.84 m. The centreline was screened to the full 56.558 m.

|Seed|Origin|Eight starts, minimum|Centreline|Turn|Lateral|Entire Y=0..3.5 strip|
|---|---:|---:|---:|---:|---:|---:|
|205|7.298|4.200|2.926|3.193|1.929|−0.574|
|207|15.317|14.339|2.685|5.487|5.581|2.685|
|222|12.974|8.787|2.777|6.341|5.938|2.777|

On 205 the Lantern birch at (15.357, 3.484) overhangs the centreline. The root disk clears it by 2.46 m. A move to Y=3.5 at that trunk would intersect its proxy. Keep the recorded turn. Inspect the live sightline and terrain-relative overhead clearance. Cost review should pair `VERDANT_PILOT peak` with whole-step `VALLEY_PILOT commit_ms` since preparation excludes registration and append.

## Connected region

The fresh revision retains the original opening [0,144) × [−48,48) and its 17 m dependency halo. Over the next 22 m it blends into multi-scale bands of shelter, recruitment, glades and seepage. Existing Terra soil, talus, slope, water and exposure shape these bands. Mosaic and Arbor keep their suitability limits, competition and canopy feedback. Maturity is an artistic proxy. Sheltered older stands favor maple, exposed breaks favor pioneers, and sedge and reed replace part of the dry floor on moist ground. No clock or camera participates in the key.

44 contiguous 48 m patches per seed cover X −3..2, Y −2..2 plus columns 1 and 2 extended from Y −6 through 5, in signed patch coordinates. Each patch has sixteen half-open 12 m tiles. The following comparison excludes the six opening patches. Each pair compares the original regional suitability with the new pass against the same frozen inventory. Maple counts Vault and Reach, birch counts Lantern, saplings include both young forms. Wet counts sedge and reed.

|Seed|Trees|Physical|Maple|Birch|Saplings|Herbs|Wet|
|---|---|---|---|---|---|---|---|
|205|237 → 265|180 → 197|46 → 85|66 → 65|57 → 68|5722 → 5423|458 → 677|
|207|115 → 122|92 → 107|31 → 62|32 → 30|23 → 15|5012 → 4654|169 → 310|
|222|112 → 146|92 → 124|18 → 39|45 → 41|20 → 22|4862 → 4612|193 → 313|

On 1166, 31 and 109 the same **test-only** comparison outside the opening gave 277 → 225, 199 → 244 and 175 → 141 trees. The production grant rejected all three Coves. The original 96-tile receipts on all six seeds and the existing 1166 West receipt matched, including the separate legacy regression in [CoveCanopy](CoveCanopy.md). Its unsupported outer skirt and one 1166 near-sea hold remain unchanged.

**PASS** for reverse section and tile order with the 1 m presentation key versus 4 m, exact retained candidates and poses, cross-edge competition, spacing, tile herb mix, removal of one body and one herb separately with surviving rows unchanged, and unavailable results after veto or stale grants. No 1 m terrain deformation was tested. Independent disk checks against retained plants, boulders, shingle, fir and the 4.35 m stream buffer including tidal tail all passed. Across the three fields their minimum margins were 0.109, 5.146, 21.534, 0.518 and 1.633 mm respectively. These are mask margins. Compare native transforms, particularly 205, before qualifying placement. All 703 tree rows including openings matched the three CSVs reviewed by Arbor byte for byte.

|Seed|Stock entries|Work bytes|Advance calls|Total ms|p99 / worst µs|
|---|---:|---:|---:|---:|---:|
|205|11948|986432|21628|652.806|309.9 / 7148.4|
|207|10734|947584|20391|403.104|198.9 / 778.8|
|222|12703|1010592|20640|629.166|299.6 / 782.2|

One idle-priority x64 MSVC pass per seed on Ryzen AI 7 350. Timing sums forward Advance calls for all 44 patches, including the initial index and portable live checks. Work bytes cover the job and vector capacities. External stock, snapshots, audit, native upload and display are excluded. Keep cooperative budgets. A single call exceeded 7 ms on 205. No frame-time, cold/warm residency or streaming performance claim.

## Integration boundary

1. For the wider pass take only the diff from 4178896a to 88fe522f under Source/UnwrittenLands/Verdant/Biosphere for Connected.h, ConnectedPlan.h, PilotMasks.h, PilotWork.h, Regional.h and Succession.h. This includes the defaulted retained-index parameter from aef816b3. Keep the opening independently runnable.
2. First candidate for a new trial is 205 patch (−1,−1), 17 trees, 12 proxy proposals, 271 herbs and five parent groups. Optional Arbor A4 after canonical approval gives eight display groups. Use one pre-append stock snapshot for the entire run. Avoid submitting any opening patch a second time. No support for upgrading a live world.
3. Core supplies a fresh authorized v8 Uplands ticket at tile (0,0), Expanded, Rules=2, live epoch, world, digest, edit revision and reserved serial range. RegionalGrant requires nonzero BuildToken and FootprintRevision, CompleteStock and NoOtherLayers. Retire on same-count movement, footprint, edits, origin, grant or world changes. Core must verify stock meshes and freeze all transforms. Unknown coverage, including the halo, cannot be declared clear.
4. Use one heap-owned Regional::ConnectedPlan. Call Advance(grant,patch,world,stand,owner,validate) within the existing owner budget. Each call handles up to 256 stock transforms, one growth step, one contact or one patch grouping. Cap the index at 32,768 and cumulative slot usage at 8,192 per herb type. Use FValleyOwner::CheckLive and the FPilot herb and asset checks. On Ready, copy Resolve before Next. Hold copies outside the live writer until the entire authorized set passes. Discard staged changes on failure. Keep original stock visible.
5. Retain grouped Form / Id order, habitat mix and placement IDs. Carry revision 2 for future regional candidates when connecting the display. The current three-argument TrunkCandidate tags revision 1. Require exact existing-body matches and fresh contacts before commit. Preserve the decorative-only status of 201 and 301. No shared caller, physical grant, persistence or renderer was added here.

## Reproduction

Use an isolated b3c02b41 header tree with the tests from this return, Arrival.h from ace610e5 and the six wider headers above plus UplandOpening.h. Follow [Passage](Passage.md) for WalkReplay.py --passage and x64 MSVC flags. The five retained methods and Windward map match 4178896a. The wider run used equivalent 73e4d959 headers with Uplands.h from 5e753032 and Broadleaf.h from b80beeb5. Keep assertions enabled. Build UplandOpening.cpp and run without arguments. Build Connected.cpp and run once per seed (205, 207, 222, 1166, 31, 109). Stdout is patch-ordered Arbor CSV and stderr reports counts and timing. CoveCanopy.cpp covers the original receipts. The portable fixtures never supply production occupancy.
