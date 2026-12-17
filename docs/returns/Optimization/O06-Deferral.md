# O06 · Warning deferral at sprint release

Optimization, `codex/optimization-release-window` at `e5b4bf2`, Core 071 `906db1fffcd30a5244dcc9ff45670f9eca87287c`. [Register](README.md) · [O06 policy](O06.md) · [Offline reader](../../../Tools/Performance/Governor/Deferral.py)

**FAIL for selectivity.** The hypothesis was that an O06 warning could identify a narrow window for deferring optional preparation. Every usable retained local memory row in each Host capture was already in warning, including both smooth controls. No observed critical reading. In 070 the longest interval lacked a usable pair. Keep gameplay, readiness, user controls and production thresholds unchanged.

## Matched observations

**PASS** for archive validation and offline replay of three separate settled Wren Host pairs. **PASS** for rejecting 071-Trace. [Opening.check](../../../Tools/Performance/Atmosphere/Opening.py) binds the closed log, private CSV ID, controls, settled callbacks, recipe v5 and input markers. Trace flags, trace receipts and trace commands are excluded. The late CSV header supplies the gauge indices. A changed archive stamp invalidates the second read. A route match alone cannot prove build provenance or identical pixels across revisions.

The identity baseline keeps the original row order and frame times, with no interventions. The candidate adds only an advisory label on those same rows. One [LocalPressure](../../../Tools/Performance/Governor/Pressure.py) instance per archive starts after trimming five rows per end. It uses [ReplayBudget](../../../Tools/Performance/Governor/ReplayBudget.py) gauge conversion, cumulative frame intervals, 75% warning, 90% critical, five percentage points of margin and ten seconds per recovery step. The comparisons below are warning rows divided by all original rows in each range. Every remainder is unknown. There were zero normal or critical labels.

Raw ranges are zero-based and end-exclusive. The marker releases W and Shift and selects One. `released` includes this marker and stops before the first wind command. [Outlier](../../../Tools/Performance/Observatory/Outlier.py) defines `after_release` from the next full row through the first row crossing one second. These windows overlap.

| Host | Retained | Marker row, usage | Released | After release | After-release peak, raw row |
|---|---|---|---|---|---|
| 069 | [5,660) 655/655 | 103, 81.51% | [103,258) 155/155 | [104,158) 54/54 | 24.86 ms, 148 |
| 070 | [5,523) 455/518 | 78, 83.69% | [78,204) 109/126 | [79,116) 30/37 | 180.94 ms, 97 |
| 071 | [5,659) 652/654 | 105, 82.27% | [105,256) 151/151 | [106,159) 53/53 | 30.14 ms, 152 |

* The three first-second windows covered 1,006.87, 1,008.74 and 1,002.70 ms respectively. Usable local usage ranged from 81.53–87.42%, 82.16–85.75% and 82.27–89.03%. In 070 one interval over 33.3 ms had a warning and one was unknown. Neither other window had such an interval.
* The gauges can repeat across rows. Their age, write count and exact alignment with rendering are unverified. Missing, blank and zero values stay unknown. Do not infer recovery, eviction, a continuous pressure duration or a fresh DXGI reading per row. These process observations cannot assign cost to either player.
* **NOT RUN** for live deferral. There is no matching stream of eligible speculative requests, cancellation acknowledgments, drained bytes, deadlines or readiness outcomes. No work counts, saved time or quality changes can be inferred. A standing warning could suppress useful prefetch throughout the route. Next compare fixed-quality, read-only request and release receipts against an identity control, with fresh budget stamps, coarse coverage and reveal misses recorded. Leave authoritative and visible requirements untouched.

## Reproduce

Use one closed Host pair at a time, including the separate Trace negative control. The module must reject Trace with a nonzero exit. Omit the reader to roll back. No runtime hooks or policy changes.

```powershell
python -B -m unittest Tools.Performance.Governor.TestDeferral Tools.Performance.Governor.TestReplayBudget Tools.Performance.Observatory.TestOutlier Tools.Performance.Atmosphere.TestOpening
python -B -m Tools.Performance.Governor.Deferral $log $profile
```

**PASS** for 45 tests across these four modules, including six new in-memory tests for boundary alignment, single-history recovery, missing and invalid gauges, trace denial, route failure and changed input.
