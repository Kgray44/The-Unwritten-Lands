# O02 · Reusing meadow seeds on the return leg

Optimization on `codex/optimization-meadow` against 034 `33f2cfb`. Genesis Core owns rollout. This experiment is separate from the [submission budget](O02-Meadow.md) and stores pre-fit plant data from [SeedStage](O02-SeedStage.md). No asset, RNG, recipe or gameplay change.

## Experiment

The same 12 m cell can be completely reseeded on each reversal. Record the actual admissions of [MeadowReplay.h](../../../Tools/Performance/Meadow/MeadowReplay.h), including initial settlement. Keep the ordinary turn and retirement buffers. Five six-second outbound and return cycles cover 600 poses at 10 Hz and 7.2 m/s. Feed the same pre-captured snapshots in order to the uncached baseline and the [bounded cache](../../../Source/UnwrittenLands/Performance/Meadow/SeedCache.h). Fixed synthetic scan, addition and retirement costs of 50, 300 and 120 µs drive the order only. Repeat straight ahead for 431.28 m to expose the no-reuse case. This camera path can cross water and is not evidence of a playable traversal.

The first implementation at `a8b7a88` reserved 144 plant records for every slot. The revision uses one preallocated pool in eight-plant pages. Budget five pages per slot on average in Small or ten in Dense, with enough space for at least one full tile. A tile with no plants occupies a key only. Evict the least recently accessed keys until both a slot and enough pages are free. A hit copies only the valid prefix. Never inspect records past Count. No promotion moves the stored plants.

| Range | Requests | Plants before fitting | Bare requests | Slots | Hits | Fixed bytes | Pooled bytes |
|---|---:|---:|---:|---:|---:|---:|---:|
| 48 m | 470 | 14,739 | 25 | 80 | 20 | 933,864 | 268,272 |
| 48 m | 470 | 14,739 | 25 | 96 | 364 | 1,119,080 | 320,112 |
| 62 m | 670 | 19,952 | 55 | 112 | 22 | 1,304,296 | 371,952 |
| 62 m | 670 | 19,952 | 55 | 128 | 494 | 1,489,512 | 423,792 |
| 62 m | 670 | 19,952 | 55 | 160 | 518 | 1,859,944 | 527,472 |

These rows use class default cover 1.0. Both admission methods produced the same counts for these inputs. At 160 slots the pool saved 1,332,472 bytes per cache (71.6%). The numbers include the object and its requested backing allocation on MSVC x64. Exclude allocator overhead, snapshots, pending tasks, output batches, GPU data and components. These sizes say nothing about process working set. A smaller cache can waste work. At 48 m the hit rate rose from 4.3% to 77.4% between 80 and 96 slots. On straight routes all nine sizes missed every request (406 at 48 m and 502 at 62 m).

**PASS** for exact ordered results on MSVC across ten request sequences and eleven capacities each. Zero-count hits, serial replacement, cancellation, same-key epoch changes, isolated worlds, malformed counts, duplicate completions and eviction were tested. A separate pressure sweep cycled five sizes, both capacities, three epochs and plant counts from zero through 144. After extracting shared fixtures the old `Replay` test name collided with the new namespace. The repaired comparison and budget harnesses both passed again.

**FAIL** for uniform reuse at high cover. Cover 2.35 is an experimental fixture, not a verified authored map value. Keep both pool sizes explicit and never change vegetation in response to cache pressure. With 160 slots Small uses 527,472 bytes and Dense uses 1,045,872 bytes. The latter is 43.8% smaller than the original full-batch allocation. At 48 m, 112 Dense slots used 734,832 bytes and matched all 364 potential hits at 2.35 but only 20 at 4.0.

| Range | Cover | Requests | Plants before fitting | Small hits at 160 | Dense hits at 160 |
|---|---:|---:|---:|---:|---:|
| 48 m | 2.35 | 470 | 33,939 | 22 | 364 |
| 48 m | 4.0 | 470 | 50,062 | 6 | 364 |
| 62 m | 2.35 | 670 | 45,990 | 18 | 518 |
| 62 m | 4.0 | 670 | 67,202 | 0 | 484 |

## Lifetime and integration

Use one cache per island, game thread only. Invalidate before `Build` can return early, before replacing terrain, creek, recipe, overrides or cover, and on travel or teardown. Cancel the worker too. Clear any old resident tiles and settlement state with the owning build. Open with a fresh increasing epoch only once the replacement data are ready. Never share by seed across worlds. The 035 `BedAt` still returns the terrain-only height for a null stream output before evaluating weather. Include time or invalidate if that changes.

Issue a new monotonic serial for each request within an epoch. Only one miss may be pending in this prototype. Reject stale, canceled and duplicate completions including valid-looking bare batches. Cancel the exact ticket on preparation failure or loss of interest. Worker completion must go back to the owning game thread with a valid lifetime token, current interest and readiness. A hit rebinds to the new serial. Keep pending work separate from `MeadowTiles`. Rerun orientation, stone and bank fitting and all final HISM work. Collision remains independent.

## Repeat

After a local reserve check use a private ignored Local directory and an x64 developer shell.

```powershell
cl.exe /nologo /std:c++20 /O2 /EHsc /W4 /WX /permissive- /fp:precise /FoLocal\SeedReuse.obj /FeLocal\SeedReuse.exe Tools\Performance\Meadow\SeedReuse.cpp
if ($LASTEXITCODE) { throw "Compile failed" }
.\Local\SeedReuse.exe
```

[SeedReuse.cpp](../../../Tools/Performance/Meadow/SeedReuse.cpp) checks exact ordered records against uncached preparation and uses a separate digest over all ten doubles of every accepted plant. The optional `--time` mode alternates eight baseline and candidate pairs for the stock admissions at 112 and 160 slots. It includes preparation, lookup, copying and digest, and excludes allocation, fixture creation, snapshot capture, UE task dispatch and all post-processing. No actual renderer changes are warranted from cache hits alone.

**NOT RUN** for integration, live hit rate, copy and task cost, HISM stalls, appearance, travel or gameplay. Next measure the saved map's cover and count real re-entries before requesting a native trial. Reject persistent misses, memory pressure or any transform discrepancy. To roll back, use the original generation path, invalidate and release the isolated cache after draining tasks.
