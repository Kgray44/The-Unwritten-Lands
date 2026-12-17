# O01 · Meadow coverage through turns

Optimization fidelity review | `codex/optimization-meadow` | 034 reference `33f2cfb` | [B05 budget trial](O02-Meadow.md) at `bfa20a9`, export `26182db`. The accompanying [offline reader](../../../Tools/Performance/Meadow/Coverage/Sections.py) compares stock and paced resident keys. Core owns rollout. Rollback is to omit this reader.

**FAIL** for equivalent geometric coverage across all cases. Keep pacing off by default. In the expensive 48 m case the centre count improved from 88 to 84 missing observations, yet the number of ticks with an absent section inside the 90° sector increased from 36 to 45. On 17 of those 45 ticks the original centre tests found nothing missing. At 62 m with the same costs the longest continuous sequence rose from 10 to 14 samples and was 16 at 110°. A sequence may involve several different tiles.

**PASS** for six tests and replay of the recorded resident sets. The two original centre counters agree with the budget report. All 48 and 62 m cases returned zero missing centres within 27.5 m. Yet at tick zero, tile (-3, -1) behind the camera reached 24 m despite its centre being 30.594 m away. There were 19 fixed-route or 18 variable-route samples per trial with some missing tile area inside that all-around buffer for either scheduler. None reached the near zone within the 45°, 65°, 90° or 110° directional sectors. The closest directional approach over all cases was 30.29 m at 110°.

## 90° horizontal field of view

Pairs read stock → paced. The two area columns sum potential absent ground area over time in m²·s. The fade band spans 80–100% of range. Each square contributes only its intersection, with no opacity weighting. Fixed costs are scan/add/retire in simulated microseconds. Variable trials use the same spike sequence on both paths.

| Range and cost | Missing centre observations | Affected ticks | Nearest section, m | Before fade, m²·s | Fade band, m²·s |
|---|---:|---:|---:|---:|---:|
| 48 m 50/200/60 | 38 → 38 | 18 → 18 | 33.94 → 33.94 | 17.3 → 17.3 | 255.2 → 255.2 |
| 48 m 50/300/120 | 69 → 38 | 27 → 18 | 33.43 → 33.94 | 50.1 → 17.3 | 606.8 → 255.2 |
| 48 m 50/700/300 | 88 → 84 | 36 → 45 | 33.43 → 33.94 | 59.0 → 35.3 | 763.2 → 761.0 |
| 48 m variable | 63 → 35 | 29 → 28 | 33.60 → 33.94 | 74.5 → 27.4 | 718.7 → 478.5 |
| 62 m 50/200/60 | 366 → 234 | 54 → 45 | 33.43 → 33.94 | 868.9 → 379.6 | 3,139.9 → 2,239.1 |
| 62 m 50/300/120 | 366 → 234 | 54 → 45 | 33.43 → 33.94 | 868.9 → 379.6 | 3,139.9 → 2,239.1 |
| 62 m 50/700/300 | 534 → 668 | 95 → 118 | 33.43 → 33.94 | 1,099.4 → 1,130.1 | 4,418.2 → 5,809.9 |
| 62 m variable | 381 → 342 | 71 → 72 | 33.60 → 33.94 | 1,038.4 → 716.7 | 3,499.9 → 3,356.3 |

In the 62 m expensive case at 45°, 65°, 90° and 110°, affected samples were 58 → 77, 67 → 95, 95 → 118 and 129 → 161. At 90°, 1,280.26 of the paced 6,940.04 m²·s came from keys whose centres lay outside both original tests. Totals alone obscure timing. Both fixed-cost methods added 600 keys and retired 578 after initial settlement at 62 m. At 48 m each added 420 and retired 408.

## Repeat

Use the [budget replay](O02-Meadow.md) compile command in an admitted developer shell with an ignored private Local directory. Allow space for the TSV before exporting. From the repository root run

```powershell
.\Local\BudgetReplay.exe --coverage | Set-Content -Encoding ascii Local/Resident.tsv
if ($LASTEXITCODE) { throw "Export failed" }
python -B -m unittest Tools.Performance.Meadow.Coverage.TestSections
python -B -m Tools.Performance.Meadow.Coverage.Sections Local/Resident.tsv
```

The 31,668,685-byte private export included 22 trials. Count the 16 at 48 and 62 m. The 20 m cull distance is inside the 27.5 m comparison buffer. Each trial starts settled with 600 post-update samples on a 10 Hz horizontal route. Run along +X for six seconds and reverse for six, five times at 7.2 m/s fixed or 7.6 m/s variable. Fold each absent 12 m square about the centre line, then integrate the portion under the view boundary and circular arc. Summing a full tiled plane reproduced the analytic sector area for shifted cameras. Near area is included in the pre-fade area. Zero-area tangencies are excluded.

**NOT RUN** for live B05 or perceptual equivalence. These XY sections cannot establish visible grass loss. Resident keys include water and bare ground. Terrain height, habitat, bank and stone fitting, grass overhang, camera pitch, HISM bounds, material fade, occlusion and actual update timing can all change the result. For Core's matched in-motion review, first inspect each reversal from tick 60 in the expensive 62 m case at 90° and 110°. Check occupied tile transitions and evaluate blade continuity separately from performance capture.
