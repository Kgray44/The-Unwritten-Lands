# O02 · Reuse completed river reaches

Optimization lead owns Source/UnwrittenLands/Performance/Reach and Tools/Performance/Reach on `codex/optimization-reach`. Reference [Core 047](https://github.com/Kgray44/The-Unwritten-Lands/commit/256f3d815918c95fe8b99b9be8238f530d952a58). Core owns any application of the optional integration diff. All production files remain untouched.

The 047 river build projects each of 68,465 Windward nodes onto its patch's range of reaches. Every projection recomputes heading. A wet node near a join can need another heading, grade and width gradient. These quantities depend only on the finished course. Store one record per reach for the duration of one build. Preserve endpoint order, strict tie behavior, nearest search range, blend arithmetic, density and water queries. Never carry a table across course changes.

## Correctness

**PASS** for the original 047 projection, the disabled wrapper and the opt-in projection on MSVC x64 C++20 with /O2 /fp:precise. The installed Development Editor module response also specifies /fp:precise. Commit `d73fe06` supersedes the earlier experiment in `2a2d096`. It leaves CoastRill.h unchanged and measures the original method directly. Five Python checks include source drift, dry application with and without the dependency and alternating-pair analysis.

The detached replay uses 25 v3 field inputs, including the three island radii 256, 512 and 1024 m. Thirteen produced channels and twelve produced none. It reuses the native patch walk, reproduces range selection and floor interpolation with standard containers, and compares each of the nine double fields by bits. The generated trial body comes from the same reviewed method and replaces projection and gradient calculations. No serialized world or mesh is involved.

| Sample | Observations |
|---|---:|
| Unique patch nodes | 855,789 |
| Candidate segments in their search ranges | 8,589,020 |
| Additional full-range queries across both banks and at joins | 24,765 |
| Mismatched fields | 0 |
| Windward nodes, including 9,733 wet | 68,465 |
| Windward candidate segments visited | 606,100 |
| Prepared records on Windward | 151 |

Each record stores two coordinates, length, two heading components, grade and width gradient. Windward needs 8,456 bytes of elements. At 511 reaches the ceiling is 28,616 bytes before container overhead and allocator rounding. The trial keeps the original search order and still evaluates every candidate. It replaces 606,100 heading constructions with 151 on Windward, saving 1,211,898 source-level heading divisions before compiler optimization. This is a count of mathematical operations. It cannot predict elapsed time.

## Local replay

From an admitted x64 MSVC shell with a private ignored Local/Reach output directory, use the following commands. The generator prints to stdout. Use binary-safe output for the comparison header.

```powershell
python -B -m unittest Tools.Performance.Reach.TestReach
python -B -c "from pathlib import Path; from Tools.Performance.Reach.ReachPatch import generate; Path('Local/Reach/ReachTrial.h').write_bytes(generate(replay=True).encode())"
cl.exe /std:c++20 /nologo /EHsc /W4 /WX /O2 /permissive- /utf-8 /fp:precise /ILocal/Reach /ISource/UnwrittenLands /FoLocal/Reach/Replay.obj /FeLocal/Reach/Replay.exe Tools/Performance/Reach/Replay.cpp
& ./Local/Reach/Replay.exe
& ./Local/Reach/Replay.exe --time | python -B -m Tools.Performance.Reach.Pairs
```

## Windward timing pilot

The x64 replay warms each path once. It then reverses order on every pair and swaps preallocated output buffers every two pairs. It checks both outputs against the original after each timed pair. Each prepared interval includes constructing and freeing the table. It excludes terrain generation, walking the lattice, creating the inputs, engine containers, water and ground mesh construction, collision, registration and rendering.

| Metric | Process 1 | Process 2 | Process 3 |
|---|---:|---:|---:|
| Original median | 8.597 ms | 7.646 ms | 8.322 ms |
| Prepared median | 7.557 ms | 7.035 ms | 7.743 ms |
| Median paired saving | 1.023 ms / 11.92% | 0.551 ms / 7.82% | 0.678 ms / 8.16% |
| Median saving with original first | 1.023 ms | 0.880 ms | 0.796 ms |
| Median saving with prepared first | 1.003 ms | 0.326 ms | 0.583 ms |
| Pairs faster | 14/16 | 14/16 | 13/16 |
| Range of savings | −0.482 to +3.637 ms | −0.440 to +1.493 ms | −0.671 to +1.505 ms |
| Median absolute deviation of the savings | 0.670 ms | 0.429 ms | 0.302 ms |

The prepared path was faster in 41 of 48 pairs. The measured difference varies with order and session. A single-pair result is unreliable. The median percentage and median time saved are computed independently from per-pair measurements.

One existing editor remained open. No game, additional editor or monitored compiler was observed at the timing boundaries. Run at idle process priority between other development sessions, without power or temperature controls. Treat the result as a preliminary CPU measurement. The archived 047-Pair creek build log showed 40.97, 40.81 and 35.29 ms before CSV start. Those are different scopes and circumstances. Subtracting the pilot delta from them would not forecast a native saving.

## Core handoff

[ReachPatch](../../../Tools/Performance/Reach/ReachPatch.py) prints a diff for the two reviewed source identities. Run it with `--root` pointing at the target checkout. If missing, the diff supplies the owned Terms.h as well as the Creek.cpp edit. It refuses to overwrite a different helper. The projection body is a generated derivative of Core's original for this experiment. If adopted, consolidate the methods after repeating the equality checks. The table borrows one course and is valid only after its final grade pass and until it changes. The generated code keeps both local to that single build.

In an admitted Development Editor build use the existing unattended CreekReview or PairAudit. Start with `-ReachVerify` alone. It computes both paths and uses the original for every downstream output. Require one GENESIS_REACH receipt per active build, 151 terms and 68,465 nodes for Windward, verify=1 and zero mismatches. Inspect capacity_bytes and the corresponding bed and channel digests. Do not time verification. Only after parity, alternate an unflagged run against `-ReachTerms` alone. Require verify=0 and compare the same world order, material, camera, load state and route. A zero mismatch count without verification proves nothing. Check the returning current, both banks, collision, motion and paired sample agreement. Never mix 047-Margins and ordinary controls.

**PASS** for MSVC C++20 syntax of the generated Creek.cpp against installed UE 5.9 Development Editor definitions and module includes. **NOT RUN** for UBT, a linked or running trial, physical frame pacing, visual and movement checks or multiplayer acceptance. No new renderer or package. Disable both switches to use Core's original method. Revert the proposed Creek.cpp diff and remove the new helper only if added by this trial for full rollback.

## Core 048 follow-up

[048](https://github.com/Kgray44/The-Unwritten-Lands/commit/9c77b3a37942d1730b31127ae6b97904547b2479) retains the exact CoastRill.h and Creek.cpp sources. **PASS** for dry application on 048 and five Python tests after `13fd85f`. The detached projection header matches the timed version byte for byte. This update adds the ±80% width samples to the earlier ±90%, ±50% and center checks. All 34,671 full-range samples matched, including 2,586 beyond two metres on either side. The minimum segment run across the full vertex-width allowance was 0.539410 m, above the 0.01 m fallback. The 855,789 patch results and 13/12 active and dry case split were unchanged. The timing table remains the earlier `d73fe06` measurement.

The generated Creek.cpp now places GENESIS_REACH after GENESIS_CREEK so trial-only logging is outside the creek timer. Logging still affects enclosing island timers. Verified the only generated change since the successful MSVC syntax check is relocation of that intact block. Use the matching [paired evidence reader](https://github.com/Kgray44/The-Unwritten-Lands/pull/9) after integration.

Retain 048's M_CreekGlints on both arms and the wider-bank assertions in Core's Rill test. The material uses interpolated normals inland. Check the transition in motion across the 0.69–1.45 m elevation strip and rain at the returning bend with the active trial. The original five stationary weather screenshots and the stock Tempest timing run cannot establish candidate appearance.
