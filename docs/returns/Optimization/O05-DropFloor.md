# O05 — Fewer terrain samples during rain

Optimization owns `codex/optimization-rain-floor`. Core 063 `24200f9` and 064 `ec337fb` produce identical rain diffs. Their water and spray dependencies are accepted only in matching sets. The new 064 mouth effect uses its own stream. Foot contacts still draw from the rain impact stream. This branch prints isolated diffs and never writes game files. No plugin, asset, cvar or new tick. The observer and the speed trial are separate. Review changed dependencies before rebasing.

## Why test this

Core 063's Storm CSV has 578 retained wet rows. The game thread spends about 1.26 ms on average preparing rain and 0.15 ms submitting it. Two logged updates exceed 4 ms. The worst frame has only 1.57 ms of rain work. The new counters do not establish a cause for general hitches. See O05 on the campaign branch for route and build distinctions.

All 7,200 drops still move and wrap each wet frame. After the existing near-plane, cone and radius checks, the loop samples the supporting terrain triangle even for some drops that can neither appear nor trigger a strike. The two tests are disjoint.

* `below` skips only off-cone drops whose previous height in the wrapped trajectory is at or below the island base. A strike requires positive ground height above that base and a previous height strictly above that ground. An off-cone streak cannot draw.
* `fade` evaluates the existing opacity once before the query for distant drops only. At or beyond 820 cm no ground strike is possible, the earlier cone check has already run, and opacity strictly below .004 cannot draw. Keep the same comparison at the cutoff. Evaluate near opacity only at its original site.
* `both` enables both checks. Preserve the ordered RNG, water contact calls, streak sizing, bead integration, hidden padding, body impacts and mesh updates. Revisit the proof if sampling gains side effects. Camera, density, lighting, collision and replicated state are unchanged.

## Isolated checks

Use an admitted x64 MSVC developer prompt at the project root with space for 128 MiB of temporary compiler output and a quiet CPU. Use one process at a time. Run the unit tests with `python -B -m unittest Tools.Performance.Motion.DropFloor.TestDropFloor`. The module below reads the pinned sources. A changed blob stops the trial.

```text
python -B -m Tools.Performance.Motion.DropFloor.Trial verify
python -B -m Tools.Performance.Motion.DropFloor.Trial verify --fp fast
python -B -m Tools.Performance.Motion.DropFloor.Trial pairs-below
python -B -m Tools.Performance.Motion.DropFloor.Trial pairs-fade
python -B -m Tools.Performance.Motion.DropFloor.Trial pairs
```

The C++20 replay extracts the four loops straight from the proposed sources. It substitutes a sloped synthetic surface, contact oracle, PRNG, portable math, fake camera and shoulder input, color packing and arrays. It excludes the engine mesh submission. Every step compares all drop positions and attributes, active and padded vertex/color buffers, stream state, ordered contact and splash events, bead state and rebuilds. Ten sequences combine 30/60/120/165 Hz and irregular steps (including 110 ms), 64 and 2,048 starting quads, camera turns, lens changes, displaced bases, wet/dry transitions and growth. A very light first shower establishes the requested initial capacity before growth. A first version allowed that capacity to grow during creation and failed the fixture assertion.

PASS for the four Python checks, seven independent patch applicability checks and the MSVC precise replay. 1,740 steps included 1,548 wet updates, 2,484 ground and 98 body strikes, and 15 section creations or rebuilds.

| Arm | Terrain queries | Change from control |
| --- | ---: | ---: |
| control | 2,689,424 | — |
| below | 2,541,002 | −5.52% |
| fade | 2,246,698 | −16.46% |
| both | 2,098,276 | −21.98% |

The same query counts held with synthetic strides consuming ten draws per foot droplet on the shared ImpactStream. That second precise pass had 2,512 ground and 92 body strikes over another 1,740 steps. It tests the state handed to footfalls. It does not replay the live wading component or the shared 640-slot spray pool. A fresh fast-math replay of the final source passed both sequences with the same query, strike and rebuild counts. Each arm was compared within its own compiler mode.

## Timing decision

**FAIL** for a demonstrated speed benefit. Keep all changes opt-in. The replay times only a portable CPU loop with a cheap synthetic floor and no UE mesh work. In each batch, warm a control state for 48 frames, copy outside the clock, alternate control and candidate over the same 32 full-density frames at nominal 60 Hz, discard two warm pairs and retain 16. Times below are microseconds per step. Changes and interquartile ranges use within-pair differences, so the median change need not equal the difference of medians. Lower is better.

| Math / arm | Control | Trial | Median change | Paired middle 50% | Relative | Faster pairs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| precise / both | 209.572 | 226.958 | +23.961 | +4.311 to +54.398 | +12.03% | 2/16 |
| precise / below | 214.900 | 215.109 | +.606 | −5.073 to +12.073 | +.28% | 8/16 |
| fast / below | 219.783 | 217.189 | −2.214 | −12.999 to +7.931 | −1.02% | 10/16 |
| fast / fade | 212.300 | 227.297 | +10.452 | +1.267 to +20.485 | +4.97% | 2/16 |

The fast rows use the initial harness without the stride check. The timing route itself excludes strides in both versions. Host load rose above 30% during both below-only samples. The other listed samples ended below 30%. Treat these as noisy local screening observations. A human editor remained open. No time comparison across compiler modes. Fewer calls may be offset by extra alpha arithmetic on occluded drops, branches and code layout. Test the real sampler cost before promoting either skip. No inferred FPS change. The remaining precise fade and fast combined timing pairs were deferred for competing activity.

## Core handoff and rollback

Print the candidate, for example `python -B -m Tools.Performance.Motion.DropFloor.Trial both`. The tool writes a unified diff to stdout. Core can check and apply it in a clean disposable source context with a matching pin. For demand measurements only, add `--counts` independently to each arm including `control`. With RainAudit enabled this emits an arm code (1 control, 2 below, 3 fade, 4 both) and per-world update counts, query counts, quads, preparation and submission CPU ms. Use the matching `--rain-trial` selector in the O10 reader on the campaign branch. Counter overhead can change timings. Use the clean arms and stock 063 counters for final cost comparisons.

**NOT RUN** for linked Unreal, visual parity, GPU, live multiplayer or packaged cost. Core should alternate control and candidate in independent runs on a single approved recipe and build configuration. Match lens, weather, spawn, release route, resolution, frame cap and residency. Report absolute and paired relative CPU costs, tails, observer overhead, cold and warm runs separately. Check ground and body splash order, low-angle turns over tidal water, wet restart, both cameras and a forced small mesh in motion. Reject missing strikes, vertex drift, new warnings, hitches or gains inside run-to-run variability. Drop the printed hunk or reverse the exact reviewed patch on the matching source to roll back. No saved world or asset migration.
