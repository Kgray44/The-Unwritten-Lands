# O00 · Paired camera measurements

Optimization lead on `codex/optimization-view-audit` owns the bounded CSV interval checker, editor-only view integration, detached tests and Core handoff under the two Observatory roots. This extends the [#9 view journal and adapter](https://github.com/Kgray44/The-Unwritten-Lands/blob/feab26aaae99cee577b53d08010e5985080cba22/docs/returns/Optimization/O00.md#045--camera-specific-render-dimensions). Two independent read-only assignments reviewed the game-thread CSV lifecycle and render-thread callbacks against [Core 054](https://github.com/Kgray44/The-Unwritten-Lands/commit/c073d33867695e666d85eef62187226884fd5d64) and the installed UE 5.9. Core owns all shared module edits, editor sessions and publication. No asset edits.

## Why this is needed

Paired PIE puts two cameras in one process. Both can be local player zero. Display metadata and configured screen percentage cannot establish either camera's internal raster. This adds the attachment, capture lifecycle and verifiable per-camera output missing from the initial journal. The [055](https://github.com/Kgray44/The-Unwritten-Lands/commit/98bedba4afa19b7c0a275a68fa1017dc2719ff72) module and rules match 054 byte for byte. The new Facets observers remain independent.

**PASS** at 2a69921 and fe99c3d for two detached x64 MSVC C++20 replays, five Python fixture tests and a syntax check of the generated module with installed UE 5.9 Development Editor definitions and headers. The initial isolated MSVC command hid SDK includes with `/X`. Restoring the normal toolchain includes allowed the translation unit to parse. Only the isolated module copy was compiled with `/Zs`. No shared source, binary map, engine install or generated build files were changed.

**NOT RUN** for UBT, linkage, actual callbacks, GPU work, camera dimensions, overhead, presentation, frame generation, long runs or a performance improvement. A matching flag is insufficient. None of 054-Pair, 055-Pulse or 055-Pair can supply these new measurements retroactively.

## Capture and validation

* 4b3222d carries the exact 045 journal and its replay forward. 2a69921 additionally checks the game viewport and client for the selected world. Reject hit proxies, non-rendering, multi-view, stereo, raw output and invalid rectangles. On the render thread record the unconstrained view, constrained output and quantized primary raster including their offsets, AA enum, upscale methods, secondary fraction, screen percentage flag, FOV, cuts and view-key continuity. A missing key is counted separately. Never export keys.
* In this UE 5.9 build, CsvProfiler.cpp broadcasts the first-frame delegate after assigning the CSV ID. The row callback runs before incrementing the CSV counter. LaunchEngineLoop.cpp advances GFrameCounter after the end-frame delegates. SceneRendering.cpp stamps view families on the game thread with that same counter. Record the first game tick B and require a contiguous sequence. The requested STOP row belongs to the capture. The extra end callback on the following tick lets the render thread catch up. Verify its identity and exclude that extra callback. Compare the resulting N requested rows to the completed file, STOP marker, reported count and one-based ULViewOrdinal column on every row.
* Read exactly [B+5, B+N−5) with a later published sample from each world. This uses the existing five-row exclusions at both edges, allowing teardown without holding PIE open. Two immutable single-writer journals retain at most 4,096 samples each. On this toolchain each took 294,936 bytes versus 196,632 before adding rectangle offsets and method flags. Capture at most 4,094 requested rows. A retry consumes one of eight subsequent begin-frame callbacks. No spin, render flush or GPU readback. Discard pending, missing, duplicate, changed or oversized captures. No verdict survives early teardown.
* Synthetic tests exercised the 438-, 604- and 637-row shapes, minimum and maximum windows, 64-bit tick origins, independent sizes, key and FOV changes, both trims, publication, overflows, swapped roles, pending and missing samples, malformed events, geometry and ordinals. These fixtures supply no game measurements.

## Core trial

Run `python -B -m Tools.Performance.Observatory.ViewTrial` to print the reviewed module and rules changes. The generator rejects changed input blobs. In a private Core session apply only those changes together with the four native headers. The helper requires a Development Editor build with standard CSV timings. There are no project startup or launch edits. Omit this patch on builds used for publication. Use a fresh dedicated unattended process for each capture. Avoid hot reload while any extension is active. The module unregisters before exit and at shutdown. Unreal can retain extension references for queued rendering.

Compare the same regular v4 paired Tempest route with and without `-ViewAudit`. Leave optional reach, pulse, camera, fir and cloud observers out of this initial cost test. No screenshots in the timed route. Use the updated #9 `Opening` reader with `--view-audit` for the enabled arm. Require the log and CSV to share a private capture ID, both receipts and counters to agree and both worlds to match their corresponding role on repeats. `ViewEvidence.verify` alone checks the camera contribution after the paired reader has bound the two inputs.

Run at least three alternating matched pairs. Report frame tails, GPU, game and render times and capture overhead separately. The first in-capture setup may allocate and affect early rows. Preserve the excluded edges. Only compare layouts, launch metadata and driver state that were actually verified. AA and upscale enums do not establish the active plugin, presentation, frame generation or native panel output. Discard findings on unsupported dimensions or drift. To roll back, omit the flag, remove only the integration diff and return to the stock Development Editor process.

```powershell
python -B -m unittest Tools.Performance.Observatory.TestViewEvidence
cl.exe /std:c++20 /O2 /EHsc /W4 /WX /permissive- /ISource\UnwrittenLands /FoLocal\Camera.obj /FeLocal\Camera.exe Tools\Performance\Observatory\IntervalReplay.cpp
.\Local\Camera.exe
```
