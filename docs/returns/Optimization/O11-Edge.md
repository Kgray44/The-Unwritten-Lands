# O11.3 and O11.11 · Newly eligible grass between scans

Optimization · `codex/optimization-meadow-edge` through `6e18c98`. Core integrated [the previous analysis](O11-Roots.md) at `689e45d`. This return contains an offline comparison, a passive check for the existing native demand observer and a **separate, unapplied editor trial**. No game behavior changes on merge.

## Why look between scans?

Settled meadow updates can skip the search after a move under 100 cm and a change in horizontal look vector with squared length below .008. On a 760 cm/s sprint, six ticks advance about 76 cm. The next row of tiles can enter range before the next search. Test waking the normal scan when that happens. No speculative generation, larger radius, quality adjustment or removal beyond the normal scan.

At a full scan, remember only absent rejected tile centers that could enter before another scan is mandatory. Distance can decrease by at most 100 cm. Ahead is the dot product with the horizontal look. A unit look changes by a chord under √.008. The dot product can increase by at most 100 + .09 × distance, and .15 × distance can increase by another 15 cm. The existing search square covers this padding because the first unexamined center is at least 600 cm beyond the distance limit.

The [bounded watcher](https://github.com/Kgray44/The-Unwritten-Lands/blob/f3888c14a4e8a918da66ae305473d0f6610d0a00/Source/UnwrittenLands/Performance/Perception/MeadowEdge.h) retains up to 16 signed keys. An invalid input, changed range, uninitialized list or overflow calls for a full scan. An initialized empty list can skip. On a potential skip, test the original eligibility predicate on the saved keys. One match wakes the original search. Stock still chooses priority, retirement, a maximum of four additions and its existing 1.5 ms stop check after each addition. The check cannot prevent an individual expensive addition from exceeding 1.5 ms.

## Recorded schedules

**PASS** · Reran both closed four-run series with `TurnCrossover --check-sites --edge-review` and the original receipt arguments, including the separate `--bed-proof` on 092. Both retained exit 2 for actual schedule drift. Reversed and duplicated timing windows were rejected.

Replay every observed skip independently. Retain the recorded state including bare keys. For both the last full scan and the skipped update, consider the current and preceding end-of-frame pose. Discard combinations that violate the skip gate or leave an already eligible key absent after a supposedly settled scan. The headings and coordinates are rounded. The exact native actor tick remains uncertain.

| Series | Observed skips | Retry in all consistent combinations | Retry in some | No retry | Unresolved |
| --- | ---: | ---: | ---: | ---: | ---: |
| 090 B1 | 118 | 30 | 5 | 80 | 3 |
| 090 B2 | 117 | 31 | 5 | 78 | 3 |
| 092 B1 | 117 | 29 | 5 | 80 | 3 |
| 092 B2 | 115 | 31 | 6 | 75 | 3 |

All consistent reconstructions found both delayed keys eligible in **every** review window on **both** candidate arms. The two 090 windows began at 608 and 656. The seven 092 windows began at 404, 452, 500, 512, 1310, 1358 and 1382. Each had two or four consistent combinations. Peak observed list length was four. No overflow. The three unresolved skips per arm remain outside the conclusion.

## If earlier searches change later searches

Replay the shared 092 path from a fully settled opening, updating the live set independently in each arm. Use 50 µs per scan and 120 µs per removal. Compare the existing 300 µs addition assumption with an 800 µs sensitivity case. Lag is the camera sample offset in ticks. An update counts as incomplete if any eligible key remains absent after that update. One missing tile at two updates counts twice in the final column. Bare keys count. No renderer or variable scheduling costs are modeled.

| Lag | Assumed addition | Scans, stock → trial | Incomplete updates, stock → trial | Missing tiles summed over updates |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 300 µs | 125 → 146 | 44 → 9 | 113 → 41 |
| 1 | 300 µs | 125 → 146 | 42 → 9 | 115 → 43 |
| 0 | 800 µs | 131 → 150 | 57 → 22 | 161 → 85 |
| 1 | 800 µs | 133 → 151 | 57 → 22 | 167 → 87 |

**FAIL** for fewer starts or complete readiness. All eight models added 164 keys, retired 150 and peaked at 64 resident keys. There were 18–21 additional scans. This could cost 0.90–1.05 ms across the route at the assumed scan cost alone. The watcher itself has no cost assigned. Neither earlier rendered coverage nor a real CPU improvement follows.

## Core integration and withdrawal

1. After integration of the tools, run the ordinary Core-leased Windward Development Editor demand survey. Use `-TurnSurvey -TurnLens -TurnTrack -TurnWork -TurnDemand` with the existing unattended route and no meadow override. `TurnReceipt LOG LEASE --revision FULL_SHA --lens --track --work --demand` now reports `demand.edge_shadow`. The passive check uses the native eye, look and all keys. It cannot change a recorded decision.
2. For a distinct, isolated trial revision, inspect the output of `python -B -m Tools.Performance.Perception.MeadowEdgePatch`. Only Core may apply it. The three files cover the native gate, launch validation and receipt validation. Keep them together. Use both control and candidate on this same compiled revision. Adding `-TurnEdge` requires the Core integration lease and the standalone v7 demand profile. Keep proof and both meadow override switches off. Candidate receipts must report `demand.edge_trial` with positive triggers. The verifier requires every extra scan and pending key to agree with an independent full enumeration. Read each earlier receipt with its original survey source.
3. Compare whole update costs including scan overhead, arrival order, missing keys and retirements. Review actual grass transforms and matched images at 499–506 first. Exclude diagnostic overhead from any claims about ordinary frame time. Keep gameplay, saves, weather, collision, authority, server behavior, networking and player preferences untouched. Omit the generated diff or remove the switch to withdraw the experiment.

## Checks and limits

**PASS** · MSVC C++20 portable watcher, 16,000 synthetic moves and turns across legal ranges, 3,376,000 key checks, 14,517 newly eligible keys, 9,240 wake decisions matching the full search. Peak length 11. Synthetic size 144 bytes before the optional weak actor reference. No retained component or transform references.

**PASS** · Combined source tree `8495a58` with Core `689e45d`, #51 `601635c`, #50 `4e84ed2` and #43 `9f2fef9`. The three-file proposal passed `git apply --check`. All 558 current and 157 historical checks plus five budget simulations passed. The 15 focused `TestTurnDemand` cases include the generated callback, closed mock session, independent native schedule, mismatched commands and ownership rejection. The full set fits the existing historical staging limit.

**NOT RUN** · Live trial, rendered continuity, quiet timing, packaged trial, pressure soak, multiplayer or owner acceptance. Keep activation disabled.

The trial pins 092 and deliberately refuses a newer admission implementation. Core is working on an outer distance ring for the reuse path. Do not stack both watchers. Compare the distance-only rule with this heading-aware rule on the same route before choosing a candidate.
