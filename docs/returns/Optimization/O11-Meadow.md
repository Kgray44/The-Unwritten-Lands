# O11.3 / O11.9 · Meadow preparation during movement and turns

Core 070 `48bab626f31809b18927bc1703a9a422669d239c` · Windward · offline only

**Decision — keep prediction inactive.** On a smooth turn it moved 23 modeled preparations ahead of demand. During repeated reversals at 48 m, prediction plus reuse started 519 preparations against 420 stock or 339 for reuse alone. Investigate immutable payload reuse first. There is no engine intervention or runtime setting here.

## What the two captures establish

[Meadow.cpp lines 170–228](../../../Source/UnwrittenLands/Meadow.cpp#L170-L228) flattens eye and look, then logs rounded eye centimetres and counts only when settled, at most once per 0.6 seconds per island. A key can represent water or bare soil. The receipts have no per-key changes, full camera history or view identifier. Both closed runs reported the same island digest `84252641`. [MeadowReplay.py](../../../Tools/Performance/Perception/MeadowReplay.py) embeds just these selected anchors for the experiment.

| Anchor source | Logged frames | Settled keys observed | Modeled at same indices |
|---|---|---|---|
| 070-Host paired Tempest, moving lane | 19, 51, 85 | 46, 52, 58 | 46, 51, 58 |
| 070-Sky standalone RainWalk | 70, 395, 527, 623, 677, 731, 881, 977 | 48, 50, 50, 50, 54, 56, 58, 58 | 48, 50, 50, 50, 54, 56, 58, 58 |

The moving Host lane is inferred from Y = 250 cm. Exclude the separate Y = 0 receipt and post-capture lens work. Spread 904 and 788 ms log timestamp gaps evenly over the corresponding frame intervals. Sky uses its own 60 Hz clock and includes pitch changes and camera travel. Interpolate rounded XY linearly, assume flattened +X and 48 m, initialize fully settled and exclude initial generation. This produces **67 and 908 modeled poses**, respectively. Host misses one key at the middle anchor. Unknown heading, rounding, prior retained keys, actual update costs and view identity limit reconstruction. Matching eight Sky totals cannot establish key identity or visible coverage. These runs are separate diagnostics. No measured accuracy or performance can be inferred from the interpolations.

## Independent ledger

[MeadowForecast.py](../../../Tools/Performance/Perception/MeadowForecast.py) mirrors the live stock rule for 12 m tiles. Preserve the settled movement gate, turn buffer, retention hysteresis, all removals before additions and post-add stop after four or over 1,500 µs. Use the [O02 replay](O02-Meadow.md) XY tie break and [TileBudget.h](../../../Source/UnwrittenLands/Performance/Meadow/TileBudget.h) 176-key ceiling. Engine equal-priority sort and hash iteration may differ. Pacing stays off. Scan, addition and retirement costs are fixed at 50, 300 and 120 µs unless specified.

1. After each unchanged stock step, project only previous and current motion to 0.2, 0.4 and 0.6 s. Rank desired keys by first predicted sample, then stock priority. This is a planar analogue of [FForecast::Predict](../../../Source/UnwrittenLands/Performance/Perception/Relevance.h#L102), using shortest yaw, 0.035 rad safety, 4 m/s² acceleration and 0.5 m translation margin. The fixed horizon stands in for a future measured readiness percentile. Reject cuts, history outside 0.1–250 ms, angle or swept bound above 1.57 rad, or travel above 256 m. Split world epochs. Forecasts can only request optional work.
2. Exclude live, waiting, cached and outstanding keys. Allow one request credit per 50 ms, burst two, eight slots. Cancel invalid or older-than-horizon jobs and retain their reservations through completion. Separately assume a FIFO of 24 retired CPU payloads, valid for 6.5 s in the same generation. These survive camera cuts. At an illustrative 64 KiB per slot the combined cap is 2 MiB. Actual payload sizes, copy costs, memory pressure and resource release are unknown.
3. Count a hit only if the assumed payload would be ready by the original tile admission, inclusive. A miss always uses original work immediately. The ledger never delays, drops, adds or reorders a stock key. `key_trace` hashes poses, ordered deltas including waiting keys and synthetic cost, and sorted residents. It excludes the ledger. The model never computes placements or asserts render readiness.

## Results with synthetic readiness

B05 starts at the origin at 7.2 m/s, +X for six seconds then reverse for six, five cycles at 10 Hz with nine cuts. Pan is two full turns at 75°/s from a fixed off-grid eye. All rows use the optional warm cache. Starts count every speculative request plus fallback, including duplicates and unfinished requests. Cache retention itself has no modeled work charge.

| Route and range | Assumed delay | Added / retired | Ready forecasts / issued | Warm hits | Fallback | Starts | Peak slots |
|---|---:|---:|---:|---:|---:|---:|---:|
| Host interpolation 48 m | 200 ms | 12 / 0 | 4 / 19 | 0 | 8 | 27 | 7 |
| Sky interpolation 48 m | 200 ms | 10 / 0 | 2 / 28 | 0 | 8 | 36 | 4 |
| Pan 48 m | reuse only | 88 / 77 | 0 / 0 | 63 | 25 | 25 | 18 |
| Pan 48 m | 200 ms | 88 / 77 | 23 / 24 | 63 | 2 | 26 | 19 |
| B05 48 m | reuse only | 420 / 408 | 0 / 0 | 81 | 339 | 339 | 24 |
| B05 48 m | 200 ms | 420 / 408 | 164 / 344 | 81 | 175 | 519 | 30 |
| B05 48 m | 500 ms | 420 / 408 | 154 / 344 | 81 | 185 | 529 | 30 |
| B05 62 m | reuse only | 600 / 578 | 0 / 0 | 17 | 583 | 583 | 24 |
| B05 62 m | 200 ms | 600 / 578 | 238 / 444 | 17 | 345 | 789 | 32 |
| B05 62 m | 500 ms | 600 / 578 | 200 / 444 | 17 | 383 | 827 | 32 |

At 48 m and 200 ms, 174 requests cancelled and six remained unused at the end. Ready precision was 47.7%, combined on-time coverage of admissions 58.3%. At 62 m, 537 warm payloads were evicted and increasing delay to 500 ms produced 38 late requests. With reuse disabled the 200 ms forecast alone started 600 and 806 preparations respectively. Starts count keys of unequal cost, including empty ones.

**PASS** for offline stock regression and ledger isolation. B05 retains peak removal bursts of 14 and 26 at 48 and 62 m. There were 32 and 68 ticks with additions waiting and 69 and 366 missing forward-centre observations beyond 27.5 m inside range. The 62 m stress input of 50 / 700 / 300 µs raises these last two counts to 155 and 534. All three runs have zero missing near centres. [Square coverage](O01-MeadowCoverage.md) explains why this metric can miss holes. No added coverage is credited for prepared keys.

## Reproduction and Core gate

From the campaign checkout, run the following. The CLI verifies newline-normalized SHA-256 pins for the stock source, O02 replay header and budget header, then prints JSON lines. Each replay is capped at 3,600 samples.

```powershell
python -B -m unittest Tools.Performance.Perception.TestMeadowReplay -v
python -B -m Tools.Performance.Perception.MeadowReplay
```

**PASS** for ten tests including deadlines, cancelled reservations, time and angle discontinuities, negative grid coordinates, epoch changes, caps, no-work denominators and source drift checks. **NOT RUN** in engine. No measured savings, perceptual parity or visibility claim.

Core should first collect a bounded **read-only** per-view trace on Host, Sky, reversals and a smooth pan. Join exact frame, role, camera, cuts, world generation, actual stock requests, retirements, empty keys, transform digests and cost. The [component observer](../../../Source/UnwrittenLands/Performance/Perception/MeadowTrace.h) counts populated registered bounds only. It cannot recover missing keys. Measure observer overhead separately. Calibrate queue-to-ready and upload delays, bytes, pressure, cleanup and deadlines before considering activation.

Reject stale results on recipe, grid, stone clearance, grass settings, material, generation or owner-edit changes. Preserve [placement and presentation](../../../Source/UnwrittenLands/Meadow.cpp#L230-L351) including exact transform order, fringe fit, random seed, WPO, bounds, fade, density and wind. Check moving near coverage, bank seams, occlusion reveals and fast turns from both views. Keep gameplay, collision, authority and every required addition independent of speculative availability. On uncertainty or pressure, discard optional work and use stock. Rollback today is simply to stop running the offline comparison.
