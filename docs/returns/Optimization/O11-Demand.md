# O11.3 · Which grass requests are worth starting early?

Optimization · `codex/optimization-meadow-demand` · [campaign](README.md) · `3302611` on [#53](https://github.com/Kgray44/The-Unwritten-Lands/pull/53) `c89d3fd` · reviewed Core 088 `dacd8ea`.

The [earlier prediction study](O11-Sprint.md) saw populated components after arrival. That left two blind spots. A bare tile still takes a placement attempt. A tile missing from the visible inventory may already be in the current scan's list. Each time Meadow.cpp scans, it sorts eligible keys, consumes at most four and stops after a 1.5 ms limit checked after each addition. It discards the rest of that list. On a later scan the same key might have a different priority or no longer qualify.

## Capture and checks

Use the complete [TurnWorkPatch](../../../Tools/Performance/Perception/TurnWorkPatch.py) instead of stacking two Meadow.cpp diffs. This remains an unapplied Development Editor proposal. Follow the [standalone work protocol](O11-Work.md) with a fresh optimization lease and a matched current world, editor and script. Add `-TurnDemand` to the `-TurnLens -TurnTrack -TurnWork` arm. Keep the proof and cost controls separate. Run the following against a closed log and released receipt.

```powershell
python -B -m Tools.Performance.Perception.TurnReceipt LOG LEASE --revision SHA --lens --track --work --demand
```

[The recorder](../../../Source/UnwrittenLands/Performance/Perception/TurnWorkUE.h) reads the local planar eye, normalized look and remaining sorted keys after the admission decision and stage clock. On a settled early return the list is empty. No terrain samples or HISM walks are added by this flag. The decision timestamp precedes final formatting and logging. The extra observation can affect future wall intervals. Do not use it to measure stock frame times.

[TurnDemand](../../../Tools/Performance/Perception/TurnDemand.py) checks the complete registered and bare key inventory from warmup onward. Reconstruct the native one-metre and heading thresholds, hysteresis, current desired set, order by priority and remaining list at each update. Equal priorities may appear in either order. When the native eye or heading disagrees with both the current and preceding independently sampled 60 Hz camera, withhold the result. A cut invalidates old predictions. Warmup provides the opening state. Release records are checked but never scored. No raw camera positions or tile identifiers are returned.

## Same route, three policies

[DemandForecast](../../../Tools/Performance/Perception/DemandForecast.py) considers only prior and current observations. It does not launch workers. Score every stock addition including bare keys, and report the populated subset separately. A hit needs a request ready by the beginning of that stock update. Precision divides hits by issues. Recall divides hits by all corresponding admissions. End-of-run unused, cancelled and late requests count as wasted starts. Each miss still runs original synchronous placement. With no reuse, starts must equal stock additions plus waste. At best prediction alone can move work earlier.

- **Sweep** uses the previous planar model at 200, 400 and 600 ms. Exclude live keys and the current pending list.
- **Waiting** considers only pending keys. Require two recent intervals and enough time for preparation plus a nominal 16.667 ms margin before the next estimated update. Use the shortest of up to three observed intervals.
- **Selective** prioritizes that same list. With an empty list, predict new entries beyond the readiness margin. Require projected demand both one recent interval before the 600 ms horizon and at the horizon. Reject large changes and invalid clocks. Never use a prediction for retirement.

The synthetic delay includes assumed dispatch through usable payload. It is independent of actual render readiness. Reserve up to 4,096 transforms at 96 bytes per job. A 1.5 MiB pool fits four, 768 KiB fits two. Hold cancelled slots through assumed completion. Allow at most two starts per update and recover one credit every 50 ms. These charges exclude worker scratch, metadata, uploads and engine allocations. No retention pool runs alongside them.

## Results on synthetic input

The 10 Hz [stock replay](../../../Tools/Performance/Perception/TestTurnDemand.py) at 48 m uses the current scheduling math, 50 µs per scan, 300 µs per attempt and 120 µs per removal. All keys in this comparison count as populated. This has different observations, capacity assumptions and deadlines from the earlier 60 Hz study. Each policy sees the same event order within each test.

| Sprint delay | Sweep hits / wasted | Waiting hits / wasted | Selective hits / wasted | Selective starts |
|---|---:|---:|---:|---:|
| 50 ms | 94 / 56 | 2 / 0 | 138 / 12 | 180 |
| 200 ms | 84 / 66 | 0 / 0 | 116 / 12 | 180 |
| 400 ms | 52 / 98 | 0 / 0 | 92 / 12 | 180 |

Stock started 168 additions. Eight updates had pending keys. There were 26 pending-to-added transitions and twelve pending-to-pending transitions. In all three selective rows eight requests were cancelled and four remained unused at the end. Zero waiting hits at 200 and 400 ms correspond to zero issues. Precision there is unavailable.

**FAIL** for fewer starts. On B05 at 200 ms the selective model had 292 timely arrivals and 440 starts versus 420 stock. On the smooth pan it had 80 timely arrivals and 91 starts versus 88 stock. On the changing-cadence route with repeated cuts and higher costs, 27 pending keys dropped out at the next update. At 50 ms the four-slot selective model recorded 62 timely and 59 wasted out of 121 starts issued early. The two-slot version reached 74 timely with 27 wasted. Both exceed 211 total stock starts once fallbacks are included. Keep speculative activation disabled.

## Verification, limits and withdrawal

**PASS** · MSVC x64 `/Zs` against installed UE 5.9 Development Editor headers on the full proposed Meadow.cpp. Zero warnings and errors. The first test of the parent proof arm encountered two outdated generated-body offsets after Core changed the river API. The staged 088 Horizon.h and Meadow.cpp matched the reviewed source byte for byte. With that revision's unmodified generated Horizon declarations, all twelve offsets matched and both the parent and this proposal passed independently. No engine or managed build files changed.

**PASS** · Source-only tree `7f742e3` with this return, [#41](https://github.com/Kgray44/The-Unwritten-Lands/pull/41) `8ed4ff0`, [#51](https://github.com/Kgray44/The-Unwritten-Lands/pull/51) `94e840b`, [#50](https://github.com/Kgray44/The-Unwritten-Lands/pull/50) `4e84ed2` and [#43](https://github.com/Kgray44/The-Unwritten-Lands/pull/43) `9f2fef9` passed 540 current checks across 91 modules, 124 historical checks and five shared budget simulations. Reproduce the seven new tests with `python -B -m unittest Tools.Performance.Perception.TestTurnDemand`. The complete mock exercises the 60 Hz callback, independent camera, two populated returns, bare tiles, warmup and 240 measured updates. Tests also cover phase mismatch, bad priority, capacity, deadline equality, generation changes, outstanding cancelled work and mixed controls.

**NOT RUN** · Fresh UHT or link, actual new editor observations, placement costs saved, GPU readiness, visible continuity, long soak, packaging, multiplayer or owner acceptance. No prediction runs in the game. No active memory pool, collision, world identity, settings, simulation, authoritative or save changes. The shared profiling check remained occupied. Core should first qualify the stock sprint, then capture a dedicated demand arm on the same input revision after rechecking all pins. Compare controls and actual pending lists before scheduling any speculative job. Omit the trial and flags to withdraw.
