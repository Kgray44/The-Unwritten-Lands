# Cove arrivals on 31 and 109

**PASS** for the two isolated editor menu routes and the portable 96-tile proof. No change to the published geography, selection, writer, West, survey, or saves. Use Core 9a807b3b with its existing review guards. The earlier 3831ec02 stock controls admit no menu pilot for these seeds. Both tree manifests match the earlier offline runs byte for byte.

|Opening, v8 producer 54530103|31|109|
|---|---:|---:|
|Terrain|d18624af|0aeba0a3|
|Fitted points / with tide|129 / 145|137 / 152|
|Firs / supported boulders / shingle|5186 / 1329 / 1405|5117 / 1339 / 1246|
|Stock in 24 groups / indexed / indexed scarps|12306 / 1296 / 46|11699 / 1417 / 36|
|Trees / physical / decorative|48 / 41 / 7|26 / 24 / 2|
|Spire / Vault / Reach / Switch / Lantern|12 / 6 / 1 / 7 / 22|10 / 5 / 2 / 2 / 7|
|Herbs / resulting landscape total|761 / 13067|776 / 12475|
|Ordered IDs|73aab1c448ce0a5d|75e8bfa4b82b13aa|
|Trunks|dbcfbb8c1e1edb5e|fd56f9286e843ce5|
|Full|34d16217f1c865fc|cdc549b1e6e04569|

The replay uses Terra's signed one-obstacle discharge check, original course through the mouth, extended tide for shingle, float component subtraction in BedAt, fitted box masks and the original placement methods over all island cells including the 1,200-scarp limit. Every stock group matched 112-Passage31A.log and 112-Passage109A.log. Full retained scans independently found no overlap, including neighbours outside the occupancy rectangle. Minimum gaps in metres follow.

|Added roots and herb spacing against|31|109|
|---|---:|---:|
|Held floor / boulder / shingle|.001234 / .023011 / 1.954531|.003502 / .021569 / .772354|
|Stock trunk .50 m buffer / course 4.35 m buffer|.028954 / .141922|.013285 / .094228|
|Other herb / added root|.001104 / .004182|.006149 / .031385|
|Other pilot body|3.447528|3.651308|

## Route and failure limits

Use island metres and upright radius .44, half height 1.00. Each of eight starts tests the exact pilot capsule centres including yaw and scale, at triangle ground plus 1.12. All 328 and 192 pairs cleared. Projected segment gaps below subtract both radii and are conservative for every height. The path goes along +X to 47.718, then to Y 3.463 and 8.84 m further east. The centreline test extends to 56.558 m.

|Remaining metres at origin / eight starts / centreline / turn / continuation|31|109|
|---|---|---|
|Pilot|6.908 / 4.875 / 4.284 / 5.401 / 2.424|13.174 / 10.676 / 3.789 / 3.840 / 6.549|
|Stock rolled fir bound|9.317 / 6.901 / 2.348 / 5.759 / 5.941|9.837 / 5.395 / 8.509 / 12.901 / 16.168|
|Boulder bound|13.350 / 11.480 / 5.519 / 2.057 / 2.057|19.136 / 13.906 / 1.166 / 12.777 / 11.340|

The broader rectangle Y 0..3.5 clears added bodies by 2.387 and 1.162 m. It includes a held rock on 109 at (20.72652, 2.967999), bound radius 1.36168 m. Keep the turn at the waymark. Arbor independently reports a low stock Spire tip at the northern edge on 31, around (19.76, 3.883). Neither stock finding changes the planned route. Keep native collision sweeps, live water and original asset checks. These numerical envelopes cannot certify arbitrary detours or every wind pose.

## Evidence and integration

Core's editor logs 113-Menu31A.log and 113-Menu109A.log matched all receipts, held counts, quanta, storage and five visible groups with zero skips on arrival and B return after K and N. Both returned to (47.71753, 3.46336) with placed=1 and fallback=0. Native timings are aggregate cooperative work and peak slice in ms. Commit and asynchronous mesh readiness are separate. They do not establish whole-frame performance.

|Seed|Quanta / job bytes|Work first / return|Peak first / return|Commit first / return|Arbor elapsed s first / return|
|---|---|---|---|---|---|
|31|2839 / 380824|33.878 / 35.047|.817 / .851|1.562 / 2.049|.522 / .526|
|109|2831 / 375784|38.028 / 39.527|.877 / .853|1.784 / 1.229|.522 / .486|

For each seed the portable saturated forward and dry reverse runs agreed after 7,281 and 7,218 centre and rim reads respectively per pass. Swapped digest or seed, stale epoch, extension interpretation and changed scarp count reject. No separate launch. **NOT RUN** for a package, cold restart, multiple clients or human evaluation of either new geography. Preserve the [111 precision warning](111-FP.md) before admitting another target.

## Replay

In a fresh scratch extract of 9a807b3b Source/UnwrittenLands headers and Tests/Verdant/Biosphere, overlay the tests in this return. Include Biosphere/Arrival.h from ace610e5 for its pure body functions. Use WalkReplay.py from this return with the scratch test directory and --passage from a checkout containing Core history. Then run in the scratch root in an x64 MSVC shell. Keep stderr for the counts, mix, margins and timings. The CSV contains sorted tree rows for Arbor.

```bat
cl /nologo /EHsc /W4 /WX /std:c++20 /O2 /fp:precise /I Source\UnwrittenLands /I Source\UnwrittenLands\Landscape Tests\Verdant\Biosphere\Passage.cpp /Fe:Passage.exe
Passage.exe 31 > Pilot31.csv
Passage.exe 109 > Pilot109.csv
```
