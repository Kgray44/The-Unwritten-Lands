# O10 · Windward ground build evidence

B11 archive review on `codex/optimization-ground` at source base `c8b3ec9`. The [reader](../../../Tools/Performance/Ground/Archive/Ground.py) reuses [VisitTiming](../../../Tools/VisitTiming.py) for the enclosing island and grove records. It specializes the checks from Channel Builds at `1f70082` and the fixed-tick shutdown boundary from Arrival at `eb822ae`. It takes one closed log or one Pair and one Smoke, in either order. It reads at most 1 MiB plus a length check per input and writes only an aggregate JSON report to standard output.

## Reproduce

Use the repository root and supply private paths in the two variables. Choose the same revision for both inputs. Roles come from the contents. Filenames alone cannot establish the revision or executable.

```powershell
python -B -m unittest Tools.Performance.Ground.Archive.TestGround
python -B -m Tools.Performance.Ground.Archive.Ground $pair041 $smoke041
python -B -m Tools.Performance.Ground.Archive.Ground $pair042
```

**PASS** · Seven [fixture tests](../../../Tools/Performance/Ground/Archive/TestGround.py) and twelve closed UE 5.9.0-61469031 Development archives. Pair covers 037 through 042 plus 039-PairRepeat. Smoke covers 037 through 041. Every Pair reported two warning records and every Smoke one. The reader rejects known fault, yield and screenshot markers. It does not certify a warning-free run.

- The Windward v3 target uses 1166, 512 m and 84 m. The reader matches the known terrain digest and checks 66,049 terrain vertices, 219.20 m of creek, 68,465 creek vertices, 21,505 triangles, 309 reverse samples, sea geometry and both grove counts. These are consistency checks. They cannot recover unlogged recipe fields or prove binary identity. Shingle counts differ despite the common terrain digest. Keep 037 (1,525), 038–041 (1,517) and 042 (1,507) separate. The reader refuses to combine mismatched counts.
- Pair requires the editor executable and Companion route. It locates preview at map load, host after the first PIE world starts listening and peer after the second world joins. Each build occupies one frame. It checks the joined inventory, balanced quality, swash, 152 nodes and 133 midpoints, runoff, paired pass, quality restoration and CSV closure.
- Smoke requires the game executable, mounted Windows IoStore and Pak content, the offscreen 1280 × 720 fixed 60 Hz four-second route, Windward load, authority pawn and forward travel. All five logs had 240 pre-exit floor samples and exceeded 150 cm before the first exit request. The reader tolerates repeated frame labels seen in 038 and 040. One optional last probe from the same pawn on the request frame is excluded from movement, even across a millisecond boundary. Additional or later probes, reordered records and incomplete shutdown fail.

## Observations in milliseconds

[Island.cpp](../../../Source/UnwrittenLands/Island.cpp) includes creek generation in sampling. Sampling also spans geometry hashing and component registration in game worlds. The `collision_ms` field spans ground mesh section creation and material setup. It has no separate collision-cook clock. Preview creates the section with collision disabled. Combined ground is sample plus mesh, both already inside island total. The other island work includes sea, grove submission and weather setup.

| Archive | Role | Creek inside sample | Sample | Mesh | Combined ground | Island total |
|---|---|---:|---:|---:|---:|---:|
| 040 Pair | Preview | 76.05 | 98.97 | 8.87 | 107.84 | 156.69 |
| 041 Pair | Preview | 48.07 | 71.58 | 8.30 | 79.88 | 127.46 |
| 040 Pair | PIE host | 69.33 | 93.42 | 53.55 | 146.97 | 263.32 |
| 041 Pair | PIE host | 49.04 | 71.42 | 53.03 | 124.45 | 237.55 |
| 040 Pair | PIE peer | 59.67 | 84.81 | 50.08 | 134.89 | 220.70 |
| 041 Pair | PIE peer | 51.17 | 76.93 | 50.44 | 127.37 | 221.99 |
| 037 Smoke | Development | 124.10 | 165.07 | 363.94 | 529.01 | 678.93 |
| 038 Smoke | Development | 105.34 | 144.79 | 372.51 | 517.30 | 694.81 |
| 039 Smoke | Development | 102.31 | 134.94 | 426.84 | 561.78 | 728.59 |
| 040 Smoke | Development | 133.19 | 175.29 | 451.20 | 626.49 | 763.77 |
| 041 Smoke | Development | 105.62 | 149.94 | 441.96 | 591.90 | 749.80 |
| 042 Pair | Preview | 45.26 | 65.20 | 7.31 | 72.51 | 115.56 |
| 042 Pair | PIE host | 47.76 | 70.75 | 56.18 | 126.93 | 237.30 |
| 042 Pair | PIE peer | 59.75 | 86.67 | 65.11 | 151.78 | 260.36 |

**NOT RUN** · New builds, wall-clock startup qualification, collision cooking attribution and controlled A/B trials. The 041 Smoke mesh interval warrants an isolated trace. The 040–041 reader comparison has one packaged observation per revision and unknown cache warmth, clock state and background load. The paired editor worlds share a process and the packaged route is offscreen. Their measurements cannot establish startup savings, cook savings or a causal effect of the node walk. Core can separate section creation, collision readiness and material work on an admitted matched run, retaining the current geometry key and collision behavior.
