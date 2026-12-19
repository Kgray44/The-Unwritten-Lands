# Mixed canopy across three Coves

**Next playable comparison for Core** — try the single 48 m patch (-1,-1) on 109, from -48 m through zero exclusive on both axes. Face yaw −135° at the origin. This is the largest gain within 32 m of arrival in any new adjacent patch. Preserve the open seaward view. Keep this addition gated separately from the proven West and all saved journeys.

|Same patch|1166|31|109|
|---|---:|---:|---:|
|Trees / bodies / herbs|8 / 7 / 227|6 / 5 / 254|10 / 9 / 243|
|Mature maple / birch|4 / 1|1 / 3|3 / 5|
|Mature broadleaves within 32 m, west / −135°|1 / 1|1 / 2|1 / 6|
|Closest projected pilot body gap to eight starts, m|10.391|6.772|3.938|

The direction screen uses a 90° horizontal sector, eye at ground +1.65 m and a line to the centre of the vertical crown envelope sampled at most 1 m apart. It screens terrain only. Foliage, trunks, occlusion, lens and native LOD transitions still need camera evidence. Placement precedes all view checks. The next patch at (-1,0) adds just one Vault and 69 herbs on 109. On 31 consider (1,-2) on a longer inland walk, with seven mature broadleaves among 15 trees.

## Actual comparison

Local Core captures at the same scheduled W then V walk step, ScreenShot00008.png, traced frame 950, 1280×720. The 112-CoveMenuA reference shows conifers framing the ocean and pink bloom shoulders. In 113-Menu31A pale trunks and sunlit broadleaf crowns stand out against a heavier conifer foreground. The more open 113-Menu109A shows the bare slope on the right and low rounded crowns by the sea. These compare different geographies with the current opening active. The 1166 reference also predates 113. No new western trees are depicted. The [arrival proof](Passage.md) covers measured bodies, timings and return to the same waymark.

## Whole-island potential

**PASS** for offline comparison at 9a807b3b. Each seed uses a separate signed Terra field, supported rocks, tidal shingle, BedAt, the complete retained flora and original conifer shade. The figures below include the opening once. They describe proposed additions to the existing fir population. Only the opening and the isolated 1166 West have native evidence.

|Geography|1166|31|109|
|---|---:|---:|---:|
|Original fir transforms|5395|5186|5117|
|Mature maple / birch in opening|8 / 7|7 / 22|7 / 7|
|Mature maple / birch island-wide|109 / 167|105 / 146|91 / 189|
|Whip / Switch saplings|11 / 107|4 / 72|19 / 122|
|New spruce forms|179|158|203|
|All proposed trees / with fallback body|573 / 455|485 / 409|624 / 483|
|Understory in supported complete patches|20079|21387|18512|
|Complete patches / containing trees / mature broadleaf|323 / 75 / 64|324 / 73 / 57|324 / 68 / 53|
|Most mature broadleaves in one patch|15 at (-2,2)|29 at (2,-6)|21 at (2,5)|
|Tile ms p50 / p95 / p99 / max|.102 / .495 / .949 / 2.873|.108 / .554 / 1.214 / 8.920|.105 / .547 / 1.064 / 3.887|

Seed 31 is richest on the starting walk but has the fewest mature broadleaves overall. The 280 on 109 cluster in 53 patches. Seed 1166 distributes 276 over 64. Whole-island additions would still leave conifers dominant. Avoid deploying these amounts globally as a shortcut to a stronger first view.

Per geography 5,776 supported tiles passed uniqueness, ownership and seam checks. All 1,620 outer cells lacking the full 17 m contact halo remain unavailable. No positive terrain corners were found there. Incomplete 48 m edge patches withheld 72, 12 and 100 herbs respectively. On 1166 also hold patch (-1,8), two herbs and no trees. Rim 42530180697fff00 at (-1.039,423.397) is at 1.189 m, below the 1.2 m threshold for an inland-only observation. Require live tide at that site. No tree fell in any withheld patch. Opposite-order comparison used the original Pilot and matched every tree and herb field of all three 96-tile openings plus the 64-tile 1166 West, including all four signed proofs.

## Fallback and cost

- Keep original stock throughout. For a fresh unmodified 109 trial revalidate the frozen opening, exact owner, stock revision, body slots, 17 m halo, live contact and all exclusions. The patch adds five Lantern, three Vault, one Spire and one decorative Whip. Nine physical rows need registered, pose-matched carrier bodies. A missing grant, edit, incomplete contact or registration failure must leave the original opening intact. Never use a visibility decision to change a body.
- Existing Core carriers can show stock fir while a registered physical group waits for display or loses it. The Whip has no carrier. The baseline Arbor StandMeshes table sums to 191241 / 57139 / 22713 / 5236 triangles at the four forced tiers for the proposed patch. Verify the actual Cove Vault override with Arbor. No frame-time or resident-memory claim follows from those estimates.
- The isolated study uses the defaulted retained-index parameter of PilotMasks to supply a complete inventory. All game callers retain Occupancy. Timing covers each 12 m plan and dry checks in one idle-priority MSVC process per seed, excluding stock construction, seam audit and engine submission. A tile maximum of 8.92 ms reinforces keeping cooperative row budgets. This is a measurement fixture only. **NOT RUN** for native wider placement, dropped display, package or multiplayer. Current WestPermit, extension display guard and Core registration remain exclusive to the original trials.
- Follow [Passage](Passage.md) with this return's PilotMasks.h overlaid in the scratch source, build CoveCanopy.cpp using the same flags and run once per seed (1166, 31, 109). Stdout is the Arbor CSV for complete patches. Stderr reports controls, contacts, distribution, camera sectors and costs. No map, plugin, save or live world was changed.
