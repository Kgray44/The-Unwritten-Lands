# O11 · Detail requests for a local photograph

Optimization · `codex/optimization-shared-view-budgets` · implementation `3817c89` on Core 080 `c6a8bfb`. [Camera requirements](../../30-ART-OF-DISCOVERY.md) · [local reservations](O11-Shared.md) · [campaign register](README.md).

## What the existing prints tell us

Fidelity and Optimization reviewed the same closed 080-Pair run, with 080-Camera and 080-Faces as solo references. Core recorded two photographers in turn on loopback in one Unreal Editor. Each photographer used 39.60° with the other view at 90°. The 640 × 482 print verified in 246.6 ms and the 1623 × 1104 print in 1,565.2 ms. The solo logs contain two and thirteen verified prints respectively. These times include asynchronous verification. The longer result spans 42 frame IDs in [Core's analysis](../../STATUS.md). None of these captures measured O11, GPU execution, residency, first-focus sharpness or shutter lag.

A narrow view can put a distant object across many more pixels. A wider one can include other regions. Check both current and predicted projections at the intended output size. A stock shutter must remain usable with no O11 evidence and must never wait for a prewarm.

## What changed

* [PhotoWindow](https://github.com/Kgray44/The-Unwritten-Lands/blob/9f2fef934a10e75fdad3cb12ef312c5b40e3f80d/Source/UnwrittenLands/Performance/Perception/PhotoWindow.h) consumes one local Field Camera intent and Free Gaze's metre-space view pair. It checks up to 32 sorted region ordinals using the existing channel dependencies and projected bounds. The region list must include offscreen contributors. Unknown lighting protects all lighting channels and prevents both a recommendation and a coverage verdict. A predicted view can influence ranking only. No camera writes to simulation, collision, replication, the scheduler or the player's settings.
* Each preview can nominate at most one optional detail request per local view. The recommendation lapses at frame end or its earlier deadline. The first 350 ms hint bounds the entire speculative interval for a raise. Further 150 ms refreshes can support passive observations, including later zoom, without extending the interval. A turn or a zoom can replace the candidate. A late raise can therefore miss this window entirely. No resource is pinned by this code. Any real work would still require fresh admission and shared accounting through O02, O06 and O08.
* Only a fresh capturing edge can report local coverage, on the same frame, with matching unobstructed optics, output, full current dependencies and trusted detail evidence for every required region. A new output size, release, cut or missed expiry retires that raise. An incomplete survey, disagreement, pressure or uncertainty leaves the shutter on the ordinary path. A preview never certifies a photo. Keep the existing HUD, frame, optics, ticket, disk, write and decode checks.

## Evidence

**PASS** for standalone x64 MSVC C++20 with /W4 /WX and precise floating point. [CheckPhoto.cpp](https://github.com/Kgray44/The-Unwritten-Lands/blob/9f2fef934a10e75fdad3cb12ef312c5b40e3f80d/Tools/Performance/Perception/CheckPhoto.cpp) passed 237 assertions, including 35 fallback cases. It uses the production Free Gaze projection bridge and synthetic inputs. A 2 m square normal to the view at 10 m gave the following outward-rounded boxes. These are output estimates only. Raster and actual visible pixels remain unknown.

| Output | Horizontal angle | Projected box area in pixels |
| --- | ---: | ---: |
| 640 × 482 | 90° | 4,356 |
| 640 × 482 | 39.6° | 31,684 |
| 1623 × 1104 | 39.6° | 203,852 |
| 3840 × 2160 | 39.6° | 1,140,624 |

The first fixture failed when the no-camera player was left outside a region moved earlier in the test. The corrected test checks both outside and inside positions. CheckScreen repeated 1,085,800 point witnesses and CheckInterest repeated 63,504 decisions for one through four players. The x64 window measured 96 bytes, advice 88 bytes and each caller-supplied row 80 bytes, at most 2,560 bytes for rows. These sizes exclude UE objects, stack, allocator and renderer costs.

**PASS** for 465 current and 124 historical campaign tests in an isolated source rehearsal. Combined `3817c89` and [#41](https://github.com/Kgray44/The-Unwritten-Lands/pull/41) `347e101` as tree `8da5d67`, overlaying only the Character sources from [#49](https://github.com/Kgray44/The-Unwritten-Lands/pull/49) `4435d82`. No change to the primary checkout.

## Core hook and remaining work

1. [PhotoProbe](https://github.com/Kgray44/The-Unwritten-Lands/blob/9f2fef934a10e75fdad3cb12ef312c5b40e3f80d/Source/UnwrittenLands/Performance/Perception/PhotoProbe.h) is an unconnected Development Editor adapter. Core must first compile it. No flag alone activates it. Use a bounded unattended PIE experiment with FieldCamera, FreeGaze and PhotoLensAudit. On the game thread bind once before equip through `FPhotoProbe::Attach` with the owning local controller, component, stable main view key, role and fresh epoch. Release the handle on ownership changes and teardown. The weak delegate stores no image, transform or save data.
2. In the owning main viewport after camera cache commit, call `Pending()` and skip an empty stamp. Obtain fresh evidence for that exact stamp. Call `Observe` with the game-thread family before jitter. A different final projection, crop, unsupported pass, stereo or split view must fall back. The adapter checks the projection against all 16 final matrix entries. It has no independent render pass. Never mark a selected subset complete. Without authoritative dependency and detail evidence keep completeness false. Do not issue preparation work during this diagnostic.
3. Reproduce 080-Pair in both directions and matched solo walks with the probe absent, then collecting. Record rejection reasons during development, compare incremental CPU, memory and frame tails, inspect first focus, shadows, water reflections and clean captures in motion. Measure transitions without photography and keep the existing FieldLatency stages separate. Exercise cancellation during verification, obstruction, resize, low headroom, detached observation and ownership changes. Keep normal play unchanged. Roll back by omitting the adapter, flags and isolated sources.
4. **NOT RUN** for UHT, editor compilation, measured runtime overhead, actual prepared detail, visual equivalence, multiplayer with the adapter, sustained exploration, package or owner acceptance. The shared profiling lease was busy during review. No measured gain and no permission to cull, force streaming or drop indirect contributors follows from this return.
