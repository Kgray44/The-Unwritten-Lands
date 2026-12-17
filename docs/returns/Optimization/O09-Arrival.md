# O09 · Windward staging and shorter buffer lifetimes

Optimization lead on `codex/optimization-arrival`, [Core 049](https://github.com/Kgray44/The-Unwritten-Lands/commit/515261b7098910bd5dde2fc4fb11cd3fc1280e81). This scoped return owns Source/UnwrittenLands/Performance/Arrival, Tools/Performance/Arrival/Scratch and the offline Tools/Performance/Ground/Archive reader carried forward from #14. The register remains on #9. Core alone owns Island.cpp, GroundProbe.h, engine integration, native testing and publication.

## Integrated staging

Core integrated the [ocean staging order from #14](https://github.com/Kgray44/The-Unwritten-Lands/blob/62660b847cccdb55f2961a75fc6af0efa5c7ff5c/docs/returns/Optimization/O09-Ground.md). The current control is `-GroundImmediate` on a Development target. Staging is on by default. The 049 probe starts before earlier setup and stops in its destructor after local arrays unwind. The interval also includes log work. Subtracting the inner island time does not isolate cleanup.

**PASS** for matching ground and sea section fingerprints across immediate and staged builds in both preview and solo PIE. The keys cover section-local bounds, positions, normals, tangent and handedness, colors, UV channels and indices. Independently the bed and channel samples matched in all six launches. The game physics state went from created at registration (1) to created and valid after section submission (3). This does not prove walkability or first safe control. The separate existing Ford and Pair routes cover gameplay. Neither is the diagnostic route.

**PASS** for repeatable array reductions on Windward v3. Both roles and both orders gave the same values. These selected CPU array capacities are instantaneous readings at three separate points inside the same build.

| Before | Immediate bytes | Staged bytes | Decrease | Relative |
|---|---:|---:|---:|---:|
| Ground section | 28,359,408 | 25,717,448 | 2,641,960 | 9.32% |
| Ocean section | 29,254,248 | 12,039,912 | 17,214,336 | 58.84% |
| Vegetation placement | 29,254,248 | 1,585,176 | 27,669,072 | 94.58% |

Never add the reductions. The readings exclude the overlap during shoreline subdivision, the color conversion buffer, engine components, allocator overhead, collision cooking, GPU memory and process peak. The final 1,585,176 bytes are the 66,049 positions still needed by Populate.

| Solo PIE diagnostic | Immediate ms | Staged ms | Staged minus immediate ms |
|---|---:|---:|---:|
| Scope, staged first | 232.5694 | 273.6128 | +41.0434 |
| Scope, immediate first | 243.3606 | 233.9062 | −9.4544 |
| Ground section, staged first | 52.9995 | 61.2179 | +8.2184 |
| Ground section, immediate first | 55.3815 | 57.3694 | +1.9879 |
| Ocean interval, staged first | 7.67 | 9.51 | +1.84 |
| Ocean interval, immediate first | 7.37 | 9.23 | +1.86 |

**FAIL** for a consistent time saving. Ground section intervals increased both times. The ocean interval now includes constructing the offshore inputs. Four diagnostic launches cannot isolate these differences or establish a load-time regression. Keep the timing and memory conclusions separate. Recheck with at least three quiet alternating pairs, including standalone Development. Preserve the original collision and landing gates.

### Reproduce the evidence

Use [Staging](../../../Tools/Performance/Ground/Archive/Staging.py) from the repository root with private paths. The 049 control and candidate verification logs are Early and Staged. The control and candidate audit pairs are EarlyAudit and LateAudit, then EarlyRepeat and LateRepeat. The actual launch order was staged, immediate, immediate, staged. Verification durations never enter cost aggregates. The reader matches preview and game separately, rejects reused starts and orders cost pairs by map load.

```powershell
python -B -m Tools.Performance.Ground.Archive.Staging $early $staged $earlyAudit $lateAudit $earlyRepeat $lateRepeat
python -B -m Tools.Performance.Ground.Archive.Ground --current $pair048 $smoke048
python -B -m unittest Tools.Performance.Ground.Archive.TestGround Tools.Performance.Ground.Archive.TestStaging Tools.Performance.Arrival.Scratch.TestTrial
```

The six diagnostic logs contain two warning records each. They carry CoastShots but exit on BedFingerprint before image capture. Actual screenshot markers invalidate these runs. Treat them as fixed 30 Hz build diagnostics only. For ordinary timing the screenshot veto still includes capture flags. **PASS** for 15 offline tests and 26 closed ordinary logs across 037–049 Pair and 037–049 Smoke. Use `--current` for 047 onward with the revised current reversal count of 301. Only the editor route logs the layout. Packaged smoke checks authority movement and floor samples separately. The metadata in a filename cannot establish a binary revision.

For B11, the 049 Pair inner island times were 118.28 ms in preview, 239.03 ms for the PIE host and 263.83 ms for its local peer. The separate 049 packaged Development smoke recorded 690.44 ms including 423.89 ms in ground mesh creation. The latter accounts for 61.4% of that one build. Investigate the packaged ground interval first with separate registration, copy and collision timings. Do not attribute the difference between modes to the staging change.

## Follow-up trial 14f318c

The [generator](../../../Tools/Performance/Arrival/Scratch/Trial.py) prints a Development Editor experiment for the reviewed Island.cpp and GroundProbe.h. Pass `--engine` pointing at the installed Engine directory and `--root` pointing at the target checkout. It validates the installed UE 5.9 implementation files against the reviewed copies. The diff includes the new [helper](../../../Source/UnwrittenLands/Performance/Arrival/Scratch.h) when missing. No engine source or raw capture is distributed.

| Switch in addition to the 049 staging route | Change | Windward element payload under test |
|---|---|---:|
| -ArrivalControl | Original staged buffers with equivalent observation | Reference |
| -ArrivalNormals | Let the ocean section use the reviewed default upward normal | 1,948,608 bytes at ocean creation |
| -ArrivalPoints | Release terrain positions immediately after Populate returns | 1,585,176 bytes for the rest of Build |
| -ArrivalBoth | Apply the two independent changes | Separate moments |

The installed ProceduralMeshComponent.cpp passes the normal stream unchanged through its linear-color entry point. The section writer supplies positive Z when there is no complete normal stream. The installed UnrealMath.cpp defines double and float UpVector with the same components. The staged path already empties the previous normals before the ocean work. An unexpected nonempty array forces the original fill and invalidates the diagnostic. Never use this shortcut for terrain. The mesh still stores a normal per vertex. No reduction in GPU vertex storage or draw count is proposed.

The other trial releases P only after the synchronous vegetation pass. The following editor meadow work reads a component-owned section. P remains alive throughout the shoreline, vegetation and collision calculations. The change affects lifetime only. Recheck all references before carrying this diff forward on changed source.

**PASS** for a dry application with and without the new header. MSVC x64 C++20 /O2 /W4 /WX portable replay covered 20 modeled allocations, 1,391,570 bitwise normal comparisons and two unexpected-input fallbacks. It checks the helper against the reviewed engine behavior using stand-ins. The CLI checks the real engine files. These tests cannot prove what the running renderer consumed.

**PASS** for MSVC x64 C++20 `/Zs` on a private copy of the generated Island.cpp against the installed UE 5.9 headers and editor module definitions. Linking, loading and running this new experiment remain **NOT RUN**.

### Core experiment and rollback

Use the ordinary staged BedFingerprint route, unattended and GlintSaved. Omit GroundImmediate. Enable exactly one Arrival switch and exactly one of GroundVerify or GroundAudit. Use GroundVerify first on the control and each candidate. The destructor emits GENESIS_ARRIVAL after the existing ground receipt. Missing or mixed receipts invalidate the comparison. Compare each candidate with its dedicated control. For audits add control and candidate paths in pairs after the verification logs. The tool sorts by map load, checks adjacency and shows every signed difference.

```powershell
python -B -m Tools.Performance.Ground.Archive.Staging $control $normals --scratch normals
python -B -m Tools.Performance.Ground.Archive.Staging $control $points $controlAudit $pointsAudit --scratch points
python -B -m Tools.Performance.Ground.Archive.Staging $control $both --scratch both
```

Before any broader trial, confirm all four fingerprints, the independent role counts and the corresponding normal and point allocations. Continue coverage through moving coast views, wet ford, actual floor traces, paired input and older recipes before adoption. Neither a valid physics state nor a matching geometry digest establishes safe control. **NOT RUN** for live candidate observations, display or movement parity, instrument overhead and total process memory. Omit the flags for the existing staged behavior. Remove the generated Island.cpp changes and only the helper introduced by this trial for complete rollback.

## 052 · Keep version and water material together

The 051–052 Island.cpp revision broadens world eligibility to the new recipe. The measured array lifetimes and matching GroundProbe remain unchanged. [Core 052](https://github.com/Kgray44/The-Unwritten-Lands/commit/07444595d0def9d441040e4679dbcf886512a801) keeps the staged ocean path. The print-only trial now accepts this exact additional blob. Use the exact `-StormGlintSaved` selector with the newer material and `-GlintSaved` for historical Glints controls. Select one. Both observation roles must agree on world version. A v4 fingerprint requires Storm. The comparison rejects mixed water materials, mixed recipes and additional camera, channel, pipeline or index diagnostics.

**PASS** at b559ff7 for 16 offline tests, dry applications to both 050 and 052 with and without the helper, and the original six 049 diagnostics. The installed 5.9 engine pins matched. A combined source rehearsal with #9 and #19 passed 148 tests after correcting a nested Git lookup and reviewing the new source pin.

| Closed reference builds, ms | Recipe | Editor preview | PIE host | PIE peer | Packaged Development smoke |
|---|---:|---:|---:|---:|---:|
| 049 | 3 | 118.28 | 239.03 | 263.83 | 690.44 |
| 050 | 3 | 129.09 | 238.27 | 260.08 | 648.41 |
| 051 | 4 | 118.13 | 259.58 | 261.27 | 695.46 |
| 052 | 4 | 126.15 | 239.42 | 221.90 | 637.47 |

These are existing island build observations with no new scratch trial. Each row uses a paired editor log and a separate mounted Development smoke. 050-Control, 051-Margins, 051-Repeat and 052-Lenses failed ordinary admission as intended. This table does not measure cold startup, time to player control, frame pacing or a candidate gain. **NOT RUN** for live scratch variants. Use the matching material on the fingerprint route and omit all Arrival switches to return to Core's staged behavior.

## 056 · Keep archive experiments on their measured recipes

At `1f650b7`, the new river parameters and revised grass fit retain the order of ground section creation, normal release, ocean section creation, final terrain point use in Populate and audit reporting. The default world is now v5. Its construction is outside this archive experiment. Keep the timer declaration before temporary arrays. Activate only for v3 or v4 after the preview sets the recipe and the validity check succeeds. V5 uses the ordinary fill and point lifetime, even with a stray diagnostic switch.

**PASS** for four offline tests and six dry applications across the original branch, 055 and 056, with and without the helper, using the installed UE 5.9 engine pins. **NOT RUN** for live equivalence or new v5 scratch measurements. Keep the v5 route in #9 separate until a dedicated fingerprint and role check exists. Omit the optional patch to roll back.

## 057 · Recheck the last terrain point use

The updated Island.cpp at `552d4c0` calls FitGrass without the old proximity output on layer 3. The change is internal to Populate. No caller reads points after their proposed release. **PASS** for four scratch tests and dry application on 056 and 057 with and without the helper, against the installed engine pins. V5 remains outside this archive trial. **NOT RUN** for game timing.

## 060 · Outlet construction precedes the scratch trial

At `42e1187` depth reads, subdivision and the outlet edge lookup finish before the trial can prepare normals or release points. The v3/v4 activation guard stays in place. No v5 cost or memory claim. **PASS** for the pinned UE 5.9 sources, dry patch on Core 060 and four standalone tests. **NOT RUN** for editor integration. The local outlet lookup expires before AtOcean and is excluded from that reading. Keep the independent row cache trial off.

## 065 · Preserve fitted river levels

**PASS** on `b0f7d54` for four isolated source and fixture checks. The helper keeps the new UV1.y level calculation byte-for-byte after subdivision and before ocean normals, preserves RiverMouth.b and still activates only on the original v3/v4 diagnostic route. **NOT RUN** for engine memory or timing. Do not use this as a v5 savings estimate. Omit the optional helper for rollback.
