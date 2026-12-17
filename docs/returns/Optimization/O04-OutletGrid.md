# O04 · Keep one row of shoreline edges

Optimization lead on `codex/optimization-outlet-grid` at `25004c0`. Based on published Core 060 `42e1187`. Scope is first-pass temporary CPU storage. The new river-mouth subdivision, authored surf, collision data and authoritative queries remain unchanged. Core gets a print-only patch. No live map or asset edits.

## Why this works

Island emits two triangles per square in row order, with a single diagonal convention. The old lookup holds three possible orientations at each of 257² vertices. A horizontal edge only needs to survive until the next row. The vertical edge becomes the next square's left edge. The diagonal has exactly two adjacent faces in the same square. Preserve the first encounter of each edge, including the sorted depth arguments and the order of insertion and triangle emission. Both paths share the original split predicate and ShoreFan.

The trial checks every index before emitting anything. Even a different final triangle order selects the full cache. An editor-only `-ShoreRows` request also requires standalone mode. Without it the full path remains active. Core can omit the diff or revert both files. Request the existing island audit to record the selected path and the allocator's byte count.

## Verification

**PASS** for three offline tool tests, dry patch application and isolated MSVC C++20 /O2 /fp:precise replay on all nine inputs. The original header, refactored generic path and row path agreed on all 5,086,914 first-pass calls. The comparison includes depth reads, exact midpoint bits, endpoint order, indices and emitted winding. Swapping the last two faces selected the generic fallback and produced the same transcript as stock for each fixture. The row path then ran Core's downstream native area, winding, internal incidence, perimeter and interpolation checks. All nine had 1,024 boundary edges.

| v5 seed | Radius m | Added vertices | Final vertices | Final triangles | Interpolation p95 cm before / after outlet |
|---|---:|---:|---:|---:|---:|
| 1166 | 512 | 2,147 | 83,339 | 165,652 | 6.750 / 0.188 |
| 109 | 256 | 1,341 | 83,890 | 166,754 | 2.589 / 0.170 |
| 31 | 1,024 | 2,209 | 82,775 | 164,524 | 9.915 / 0.168 |

Core's second pass accounts for the interpolation improvement. The row change preserves it. This is the analytic storm runup test over 24 phases and excludes horizontal swell and shader filtering. The fixture runs the outlet after the first pass. Production may interleave the callbacks, so ordered first-pass agreement matters.

**PASS** for a deterministic reduction in required cache elements from 198,147 to 256. With 4-byte indices the payload drops from 792,588 to 1,024 bytes, saving **791,564 bytes per active build**. This is transient storage. The 70,920 bytes logged for Windward's separate outlet edge map stay in place. Other streams, allocator slack, memory high water and process residency need engine measurement.

## Reproduction

Use a quiet preflighted x64 MSVC window. The script checks the reviewed headers, Island.cpp and native fixture. Generated source and compiler output use a temporary subdirectory in Local.

```text
python -B -m unittest Tools.Performance.Ocean.OutletGrid.TestGrid
python -B -m Tools.Performance.Ocean.OutletGrid.Trial --patch | git apply --check -
python -B -m Tools.Performance.Ocean.OutletGrid.Trial --verify
python -B -m Tools.Performance.Ocean.OutletGrid.Trial --pairs
```

The timing workload excludes terrain generation, outlet recursion and UE mesh submission. It includes cache allocation and initialization, full order validation on the trial, depth lookup and writes of simplified midpoint and triangle records. It reads the records back after the timed interval. Two warmup pairs precede twelve alternating pairs per input.

**NOT RUN** for comparable timings. A competing compiler was active in the available windows. The order scan has a cost and must remain in the measured candidate. **NOT RUN** for Unreal integration, memory high water, stable gameplay, in-motion review and owner acceptance. Do not enable by default.

## Handoff to Core

Run both paths with the same 060 material, outlet enabled and matching audit. Record cache bytes inside the allocation scope, total sea construction and submission separately. Match the ordered vertex, index, depth and UV streams before submission. Confirm Windward and the two alternate sizes. Revisit the 26.0 / 28.1 / 30.2 s camera route and the right-bank seam. The exposed mesh, weather clocks and phase must stay identical. The prior Base and Cost profiles changed shader and geometry together. Neither exercised this trial.

## 062 · Wet runoff

The new Island update drives RiverJet on both water materials after population. The optional patch preserves ApplyWeather byte for byte. The fixture requires a matching set of Island, CoastPlume and CoastRunoff sources and now repeats the original interpolation checks at both wetness endpoints.

**PASS** against Core `4be7f60`. MSVC reran all nine ordered callback transcripts, generic fallback and the 1,024-edge perimeter checks. At the three v5 radii 256 / 512 / 1,024 m the dry interpolation p95 after refinement was .170 / .188 / .168 cm. At full wetness and .3132945 m³/s it was .166 / .178 / .163 cm. These errors describe Core's refinement. The row cache retains the same input geometry. **NOT RUN** for UE allocations, live material synchronization, water queries or reliable speed differences. No player changes.

## 065 · River height after grid subdivision

**PASS** on `b0f7d54` for three isolated checks. Both grid implementations finish before Core computes the uncovered channel level for the final lattice. The trial preserves the source from the completed index buffer through the SignedUV.y assignment, runoff update and end of file. The row replay does not measure the new height pass. **NOT RUN** for live foam and level verification. Omit the optional switch and retain the full-grid fallback.
