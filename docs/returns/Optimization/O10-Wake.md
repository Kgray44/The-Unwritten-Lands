# O10 · B06 Windward wake diagnostic

Reference 036 `ddfbcc0`. Core captured this separate **037 working tree** run with CreekReview's WakeProfile route. The 036 Step screenshot log fails timing validation as intended. The 037 log and profile remain private. Neither log establishes a matched control.

**PASS** for the independent offline check of one closed single-world Windward PIE run, recipe 1166/v3/512/84. The private CSV ID, capture length, stop and all six W events agreed. Each of down, up and return logged a positive footfall burst, ring and four observations. Two warnings were present, from TextureGraph serialization and the Model Context Protocol licensing notice. No screenshot, yield or recognized fault was detected.

| Case | W press/release raw rows | Window rows inclusive | Depth cm | Drops | p95 ms | Maximum ms |
|---|---|---|---:|---:|---:|---:|
| Down | 120 / 132 | 120–212 | 26.79 | 18 | 16.6778 | 16.8311 |
| Up | 334 / 345 | 334–426 | 26.79 | 22 | 16.7219 | 17.9000 |
| Return | 548 / 559 | 548–640 | 10.44 | 17 | 16.6768 | 16.7371 |

Windows start on the raw input row and include whole intervals until reaching 1.55 s, the route's delay before repositioning. Each contained 93 intervals. The harness stages the pawn at each crossing and briefly presses W. Labels report scripted direction. Water velocity and reported emissions cannot verify the player's actual heading or visible quality. The checker requires the expected current sign for this seed, four ordered observations within 150 ms of their scheduled times and at most 50 ms disagreement between inter-event CSV times and accumulated frame intervals.

The largest of 643 raw intervals was 172.6966 ms at row 0. With the standard five rows trimmed per edge, 633 intervals spanned 10.585 s at 59.80 engine Hz. Median, p95, p99 and peak were 16.6670, 16.6807, 17.2531 and 40.1393 ms. Row 318, between steps, was the only retained interval above 33.3 ms. The retained GPU SingleLayerWater and depth prepass p95 values were 0.3458 and 0.1182 ms with 633 positive readings each. These broad scopes can overlap. The measurements include PIE work and cannot isolate wake cost or establish causality.

## Recheck

```powershell
python -B -m unittest Tools.Performance.Qualification.TestWake
python -B -m Tools.Performance.Qualification.Wake $ClosedWakeLog $MatchingProfile
```

Four in-memory tests passed, including negative cases for screenshot events, missing flags, mismatched IDs, malformed observations, implausible bursts, event drift and incomplete exits. **NOT RUN** for an independent replay, matched repeats, presented timing, packaged checks and full B06 qualification. Core can repeat the same route under matched conditions and compare water-specific instrumentation separately. Removing this reader and its tests leaves gameplay and scheduling unchanged.
