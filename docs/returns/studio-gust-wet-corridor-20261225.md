# Actual gust station wet corridor correction

The 3e1e calm attempt engine exited zero but native step 250 failed:
stations 0 and 1 provided all four actual projected wet corners, station 2
only two corners at the fixed prior offset. Its actual owner contact rejected
the third corner. This is a real physical placement failure, not a parser
or renderer problem. Original failed result and raw log remain immutable.

The diagnostic now enumerates exactly 169 candidate origins, the original
(16m,8m) first, then signed two-metre Chebyshev rings to ±12m. Direction
3:1 and 8m station interval do not change. For each candidate, check actual
authoritative AIsland::WaterAt (existing Studio physical mesh contact,
inland creek/non-swell, >2.5cm actual depth) at a 0.25m lattice throughout
each of the three unchanged 3m square patches and a connected 3m-wide strip
between first and last stations. This gives 1352 actual contact probes for
an admissible candidate; reject on the first missing/shallow probe. This is
a physical sampled preflight, not a mathematical proof of unsampled
sub-cell interiors. Existing actual projected corner visibility and viewport
bounds remain exact and are checked before selecting; the actual camera does
not move to make a candidate pass. The renderer still needs the existing
start/end SingleLayerWater common mask, ≥70% pixel interior per projected
station and all previous temporal/cadence/owner checks. No water or terrain
change, no wind-driven station chase or simulated gust.

Freeze the first physical+visible candidate before quiet observations or
water mask capture. Native calibration, quiet witness and authoritative
telemetry all read the same immutable private process selection. Calm and
breeze must use the exact same candidate, direction, patches and fixed
camera. The driver gives the calm selected index to breeze and native
recomputes the first admissible candidate, holding rather than skipping if
different. Absence of any admissible origin or a paired mismatch produces
a bounded actual HOLD with no telemetry/optical claim. Candidate/rejection,
physical sample count, depth and selected origin logs are preserved; the
parser verifies the complete deterministic sequence and actual projected
station/telemetry coordinates. Old exact source parser behavior remains
supported only for historical raw logs, never as new corridor qualification.

Portable C++ geometry test is source-only pending the authorized compiler.
Python parser and source checks include forged/reordered/incomplete
candidate and terminal HOLD cases. Neither native route nor actual water
mask has been re-run. This correction never promotes a water material,
physical wave model, sail-load result or owner preview.
