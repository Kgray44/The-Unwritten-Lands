# O02 · Fixed-size rock and bank projections

Optimization lead on `codex/optimization-meadow-planes` at `ccc13f8`, from Core `78e590a`. Core `d1d6960` retains the same clearance header and test. Return for Core review only. No production source or asset edits.

## Hypothesis and control

058 doubled the rock directions to tighten grass contact while keeping eight bank planes. FitGrass projects eight transformed corners when a possible obstruction survives its broad check. IndexBank submits two points per capsule. Both enter a loop with a runtime bound. Test whether two fixed loops let MSVC simplify projection. Keep the first octagon in place, stop for a bank, otherwise continue in order. Preserve dot products, comparison order, axis tables, tie selection, wind limits, yaw, fit thresholds and all placement code. No approximation or new allocation.

Run from the repository root with x64 MSVC and Python. Preflight the two reserves first and use a quiet CPU window. The trial uses one compiler at a time and a disposable directory under Local. The patch command only prints a diff and refuses a changed header.

```text
python -B -m unittest Tools.Performance.Meadow.Planes.TestPlanes
python -B -m Tools.Performance.Meadow.Planes.Trial --patch | git apply --check -
python -B -m Tools.Performance.Meadow.Planes.Trial --verify
python -B -m Tools.Performance.Meadow.Planes.Trial --pairs
```

**PASS** for three tool tests, dry application and both copies of Core's native 100,000-pair assertions. Both reported 47,765 full, 25,638 trimmed and 26,597 excluded. The additional 120,000 outline comparisons checked identical double bits for all 16 limits after each projection, gap with and without a face, and final fit. They checked exact face indices, signed zeros, first-winner ties, offsets across tile boundaries, bank and rock inputs. This covers finite generated inputs with MSVC C++20 /O2 /fp:precise. UE build flags, actual meshes and ordered transforms need their own check.

## Isolated timing

Each input set contains 4,096 synthetic fixtures. Projection measurements include a checksum. The combined loop evaluates a face and fit against one rock per plant. Each pair alternates order after two warmup pairs. Each timing averages 24 capsule or eight plant batches. Values in ms per batch. Savings are the median paired stock minus candidate and the median percentage using each pair's stock time. The two independent duration medians can differ by a different amount.

| Run and workload | Stock | Candidate | Paired saving | Saving % | Paired range | Wins |
|---|---:|---:|---:|---:|---|---:|
| 1 · capsules | .05880 | .03605 | .02064 | 38.72 | −.00737 to .03592 | 11/12 |
| 1 · projections | .31404 | .26284 | .13558 | 36.12 | −.03426 to .19796 | 11/12 |
| 1 · combined | .70003 | .51182 | .17924 | 25.50 | −.04326 to .27791 | 11/12 |

One low-priority isolated run met the local sampling conditions. Endpoints saw the same resident editor, no additional editor, game, compiler or shader workers, 16.2% CPU over the timed interval and 7.78 GiB available at the end. A separate 53.4% CPU run was discarded. Further repeats deferred during competing work. The laptop was on its custom boost plan when checked nearby. No synchronized power or temperature trace. **PASS** for the direction of this sample only. All three ranges cross zero. Durations shifted within the run. Do not extrapolate to a tile, island, frame rate or total game performance.

**NOT RUN** for independent repeatability, UE builds, in-engine timings, multiplayer placement or owner acceptance. Repeat in quiet windows, then compare separate stock and trial Development builds with the same Meadow audit. Record registration and submission separately from mathematical placement. Confirm both banks, all touched tiles, ordered transforms, yaw, moving blade clearance and stable world identity. Keep the diff out of production until Core review. The density experiment in #24 is independent and should stay off for this comparison. Omit or revert this one header hunk to roll back.
