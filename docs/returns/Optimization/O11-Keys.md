# O11.9–10 · Count tiles that actually return

Optimization · `codex/optimization-meadow-keys` · implementation `66e3e6a` on Core 072 `4b79855`. [Register](README.md) · [Observer](O11-Observer.md) · [Forecast](O11-Meadow.md).

## Why add a key pass

In the switchback model, reuse alone looked more promising than preparing ahead. The present observer counts populated grass components, so it cannot see bare tiles or distinguish a replacement from a steady population. The closed 072 Host reported 59 keys and 53 batches **after** capture. The retained interval has no matching key series. Establish how often recently retired coordinates return with plants before allocating any storage for their transforms.

## Core experiment

1. Print `python -B -m Tools.Performance.Perception.KeyPatch`. Review its six-file diff on clean inputs. It includes the complete four-file observer experiment. Apply just this one diff in a disposable Development Editor input under Core admission. It adds an unreflected editor accessor in Horizon and instruments the existing O00/O11 observer. Recheck UHT, build and launch separately.
2. Use the same settled Wren Host controls in the [observer procedure](O11-Observer.md) on a single revision. Compare the original A, views B, perception C and C plus `-PerceptionKeys` as D. Counterbalance repetitions. Avoid trace, photos, active play, competing cooks and additional renderers. Preserve complete and trimmed frame distributions. Compare D with C for cost, then D with A for total overhead.
3. Check D with `python -B -m Tools.Performance.Perception.Receipt $log $profile --keys`. Require two separate complete roles, input and view alignment and matching key and batch accounts. Stop on any rejected evidence. Treat the paired process as a single timing source. Do not pool role counts as unique world content.

[KeyAudit](../../../Source/UnwrittenLands/Performance/Perception/KeyAudit.h) checks a ready v5 island, identity, digest and authored revision on the game thread. A deliberately null handle is a bare key. Stale objects, duplicate pointers, wrong ownership or mesh, missing registration, different component or plant totals and an oversized map reject the observation. Component pointers stay on the stack. Key self-time covers sampling, verification, sorting and comparison through the second clock read. It excludes journal insertion, setup, reporting and the independent bounds pass.

[TileLedger](../../../Source/UnwrittenLands/Performance/Perception/TileLedger.h) starts from an observed set. Each delta compares two consecutive frames. Retirements enter a 24-key FIFO ordered by signed coordinates for ties. Returns consume earlier entries before new evictions. An entry expires after 6.5 real seconds. The trimmed report starts from the preceding frame and carries pre-roll history. `same_bare` separates empty returns from `same_populated`. `matched_plants` counts plant occurrences on equal-population returns. No payload is retained. Identical counts cannot prove transform identity. A same-world rebuild between observations can go undetected. A generation stamp and per-tile payload comparison are needed before any reuse.

## Evidence

* **PASS** for the isolated MSVC x64 C++20 math executable `CheckLens.cpp` using `/Od /W4 /WX /fp:precise /EHsc /permissive-`. This was a correctness run. It exercised bare keys, reordered input, the 176-key cap, simultaneous retirements, expiry and exact boundary, count changes, clock regression, trim, missing predecessor, duplicate or missing frames, nonfinite timing and overflow. The ledger and journal occupied 2,720 and 229,400 bytes per world. The existing 163,848-byte meadow trace, O00 storage, callback scratch, allocator overhead and engine objects are separate.
* **PASS** for 57 Perception Python tests including the six-file patch applicability check. In-memory overlays exercised both worlds for 518 retained rows each on the 070 Host file layout. The unchanged control was rejected as a key diagnostic. No synthetic telemetry was saved.
* **PASS** for MSVC C++20 `/Zs` on the expanded module with the six-file proposal at `a790da2`, isolated 072 headers, installed UE 5.9 Development Editor definitions and project-generated declarations. The first attempt shifted later `GENERATED_BODY` lines and failed against the pre-existing generated header. The accessor now sits inside the existing public editor block with all generated declaration offsets preserved. A regression check locks those offsets. All 57 Perception tests passed again.
* **NOT RUN** for a fresh UHT pass, the six-file editor build, live callbacks, actual turnover, visibility, measured overhead, saved time or bytes, motion equivalence, simulation, independent clients or packaged testing. No runtime, network, physics, collision, user settings, assets, saves or packaging changed.

Disable D by dropping `-PerceptionKeys`. Withdraw the optional patch to return to stock. Keep prediction and reuse disabled. If D yields meaningful populated returns, next measure placement identity and the generation, registration, retirement and memory cost of those same tiles in O02.

[073 compatibility](O11-073.md) includes the current v5 scheduling and placement input checks. Apply the same trial design to one revision at a time. Never reuse payloads across 072 and 073.
