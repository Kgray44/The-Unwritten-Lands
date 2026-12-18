# O11.9 and O11.11 · Windward cache lifetime

Optimization · `codex/optimization-windward-residency` · analysis `e8f17f5` over #57 `5a17fd8`. Core owns native code and all launches. This return changes only offline analysis. See [the four-run trial](O11-Comparison.md) for measured costs and drift.

## Can the cache cover the full return leg?

The native store expires retired grass transforms by elapsed time. The course fixes the game tick at 1/60 s. A fast editor run can compress several seconds of travel into less wall time. An 11 s lifetime can therefore cover the recorded run and still miss on a paced route.

**PASS** · Core's closed 091 Long standalone PIE proof on `f000cb0` matched all 83 addition reports, including cumulative hits, plants, array capacity and retired count. The engine reused 108 of 108 populated returns. The ordered placement witness matched all 8,532 plants on return against their first local submission, including transform bits, seed and order. Two empty returns remained empty. The longest recorded retirement was 9.986499 s elapsed and 11.8 s by game ticks. This is one instrumented integration run. It cannot establish savings or equality with a separate render.

The reported peaks at additions were 1,382,400 bytes of arrays, 4,432 bytes for the map and 44 retired entries. Replay reached 48 between reports, with no capacity eviction or refused array. The caps stayed at 48 retired slots and 1.5 MiB of array capacity. These figures exclude other allocations, component, GPU and OS memory.

| Native schedule | Longest wall gap in seconds | Longest game gap in seconds | Recorded spacing 6.5 s | Recorded spacing 11 s | Fixed 60 Hz 6.5 s | Fixed 60 Hz 11 s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 090 A1 stock | 10.077273 | 11.9 | 78 | 108 | 72 | 100 |
| 090 B1 reuse | 10.526177 | 11.8 | **74** | 108 | 72 | 103 |
| 090 B2 reuse | 9.677371 | 11.8 | **82** | 108 | 72 | 101 |
| 090 A2 stock | 9.796473 | 11.8 | 82 | 108 | 72 | 103 |
| 091 Long proof | 9.986499 | 11.8 | 80 | **108** | 72 | 103 |

**Bold** counts also have matching native observations. Other entries are counterfactual hit counts out of 108. The first four schedules came from `68ec903`. The fixed-rate model keeps every recorded addition, removal and capacity in order and substitutes the game clock only. It cannot predict changes to scheduling or pressure. At 11 s, 5–8 batches covering 276–429 plants would need normal regeneration on those schedules. **FAIL** for guaranteed full reuse. A miss still runs ordinary placement. No proposal to extend retention or remove coverage follows.

## Reproduce and integrate

Use the four-arm command in [the comparison](O11-Comparison.md) or run the following for an independent single arm in a checkout containing the exact Core commit.

```text
python -B -m Tools.Performance.Perception.TurnResidency proof LOG LEASE --revision FULL_CORE_SHA
```

Only explicit stock or reuse runs with matching Core windows are eligible. Verify the reviewed Island, Meadow and residency header Git blobs as a set. Reject unknown pairs and missing objects. Never select a policy based on which replay fits. The separate 24-slot experiment in TurnWork remains a historical comparison. Unflagged old comparisons model the original policy only.

**PASS** · 24 focused tests including policy selection, mixed sources, exact expiry boundaries, clock separation, forged reports and the existing comparison privacy checks. During development a microsecond constant contained a numeric key used by the privacy fixture. The exported lifetime now uses seconds and the original test remains intact.

**NOT RUN** · Quiet frame times, continuous visual review of the delayed arrivals, a paced full route, memory pressure, network behavior and long exploration. Core should compare a paced return with a matching control, logging wall time and any cache invalidation. This change has no simulation, collision, renderer, network or deployment effect. Revert the analysis commit to withdraw it. Core retains `-MeadowStock` for runtime rollback.
