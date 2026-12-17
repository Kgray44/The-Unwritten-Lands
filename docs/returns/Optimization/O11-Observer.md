# O11.10 · Perception observer for Core

Optimization · `codex/optimization-perception` from Core 070 `48bab62`. [Campaign](O11.md) · [O00 view evidence](O00-Views.md). The implementation is a print-only patch and two isolated headers. It has no hook in any default build.

## Question

How many populated, registered Meadow batches are outside each actual game view, and what is the cost of obtaining that information? Establish this before evaluating a different preparation schedule. A populated batch can remain useful around a turn. Neither an empty source key nor a GPU-visible plant is a measured unit here.

## Controlled integration

1. Generate `python -B -m Tools.Performance.Perception.ObserverPatch` from a pristine source checkout. Inspect the four-file diff against the exact module, build rules, O00 engine view and capture blobs. Apply once in Core's isolated editor inputs. The diff includes the existing O00 ViewTrial patch. Recheck it if any pin changes. UE Development Editor only. No changes to Companion, world generation or Wayfinder.
2. Use the existing shared admission and disposable unattended paired session. Keep the exact 070 settled Wren Host launch and change only the observation flags. Order A = unchanged flags, B = add `-ViewAudit`, C = add `-ViewAudit -PerceptionAudit`. Repeat in counterbalanced order at least three times. Keep tracing and photography separate. Use a fixed gameplay camera, route, controls and engine version for every comparison. Abort on owner activity or resource contention.
3. Check A with the settled Wren reader. Check B with `python -B -m Tools.Performance.Perception.Receipt <log> <csv> --views-only` and C with that same command without the final switch. This dedicated reader requires the paired recipe, roles, quality, complete launch controls, CSV identity, all event markers and O00 view ordinal evidence. Existing timing gates remain unchanged. Compare full and trimmed frame distributions separately from observer self-time. Record O00 overhead separately from the extra meadow pass. Ordinary control A cannot certify internal raster dimensions by itself.
4. Keep the first test collection-only. Wayfinder can consume the optional local `FSnapshot` on the existing Developer page after checking opt-in, reference tick, clean capture and completion. The collector does not attach a camera or UI. A detached inspector must continue to use the reference view. Visible, hidden and disabled overhead and actual photo suppression still need P16.

## Measurement boundary

Installed UE 5.9 sets the main family in `GameViewportClient.cpp:2066`, stamps the full counter in `SceneRendering.cpp:5477` and calls the GT extension at `SceneRenderBuilder.cpp:512`. `SceneView.h:473` exposes the double-precision world-to-clip matrix. This avoids a second local-player projection query. Scale input position rows by 100 for metre-space boxes. Use each registered HISM's existing scaled bounds and pad again for the configured grass wind clearance. Limit all component visits to 512 per island. Require one island per world at discovery and one main mono game view per family. The observer does no per-instance geometry tests or synchronous GPU queries.

[MeadowObserver](../../../Source/UnwrittenLands/Performance/Perception/MeadowObserver.h) reads game-thread state once per main family. The clock covers selection, bounds and tests, excluding the journal append, setup, end logging and render-thread collector. Aggregate after the requested stop, retaining the O00 five-row trim at each end. [MeadowTrace](../../../Source/UnwrittenLands/Performance/Perception/MeadowTrace.h) checks full counters and per-role view keys against O00. Known boxes split into outside and potentially intersecting. Invalid boxes or projections increment unknown. Count sample occurrences, including repeat frames. Treat any incomplete interval or mixed view as unusable. Neither zero observed batches nor unknown bounds justify retirement.

**PASS** for native C++20 /W4 /WX portable trace validation. A fixed 4,096-slot trace occupies 163,848 bytes per world in MSVC x64 in addition to O00. The test rejects eight malformed variations, including a gap, missing trailing observation, swapped key and duplicate frame. **PASS** for four-file `git apply --check --whitespace=error` and 53 Python tests across Perception. A synthetic in-memory overlay on 070-Host exercised 518 joined rows per role for B and C. The real unmodified 070 control was correctly rejected as a diagnostic. No fabricated rows were written to the archive.

**PASS** for MSVC C++20 `/Zs` on the generated module, both patched O00 headers and isolated project headers against installed UE 5.9 and the Development Editor definitions. No shared build output or primary checkout changes.

**NOT RUN** for linkage, actual callbacks, renderer visibility, observer CPU overhead, game or GPU memory impact, motion quality, indirect effects, presentation, network and packaging. No display, saved camera or local overlays. Remove both audit flags to disable, omit the four-file patch to withdraw. No assets, package slots or saves change.

The optional [key census](O11-Keys.md) adds D to the same design. Its six-file proposal includes the four inputs above. Use only one generated diff per clean trial.
