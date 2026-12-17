# O05 · Water bead demand on the 066 fixed camera

Optimization owns this review tool on `codex/optimization-water-demand`. Genesis Core owns Rainfall, integration and any Unreal session. Reference main a31d225. Apply only to the reviewed source. No production or asset edit is included.

## Question

The closed 066-Storm sample 360 → 840 interval recorded 809 water queries, 275 creek and 462 sea impacts in 480 rain updates. The cumulative peak reached the 32-fragment limit. That alone cannot identify how often it bound. Land views also spent queries without producing any water contacts. How much of preparation time comes from sampling water, simulating fragments and filling their vertices? How much demand is lost to ticket and mesh limits? Preserve both wet materials, existing ground crossings and player splash priority.

## Reproduce

Run from the repo root with Python 3. Use `python -B -m unittest Tools.Performance.Motion.SurfaceDemand.TestTrial` and `python -B -m Tools.Performance.Motion.SurfaceDemand.Trial`. The second command prints one review diff to stdout. It checks the normalized Git blobs of Rainfall.cpp, CoastRain.h, Spindrift.h and Horizon.h first. Recheck those files immediately before a Core-owned application. Reject drift. Never apply this over the 063/064 DropFloor trial.

In a separate Core-approved Development Editor experiment with CSV enabled, run the unchanged fine-grid standalone PIE Ocean Tempest route used by 066-Storm. Keep the authored 108 impacts/s, resolution, fixed camera, cache, face and power state matched. Use the exact #9 OutletCost command through `-RainAudit`, then append exactly one of the following. Keep each run separate and rotate order across repeats.

| Last flag | Effective behavior |
| --- | --- |
| `-SurfaceDemand=zero` | Zero cosmetic water rate. Preserve rain streaks, ground and character impacts. |
| `-SurfaceDemand=hidden` | Normal probes, impacts, age and culling. Skip only water fragment Quad writes. |
| `-SurfaceDemand=visible` | Normal simulation and geometry with the same observer. |

First compare stock, compiled observer without a flag and visible observer for overhead. The two suppressed arms are diagnostics. Do not ship them or count either as equivalent quality. Do not combine with bead projection, stock hide, stat counts, coarse outlet or other experiments. Use the #9 Qualification.OutletCost reader with `--surface-demand` and the matching value. Require closed paired log and CSV, both wet sources on positive controls for visual comparison, and normal ground and character histories. A fixed view cannot qualify player motion, host or peer. Keep matching moving-camera, travel and network evidence separate.

## Accounting and rollback

Each wet update records one Set per field. Due is the integer credit before the four-ticket cap. Only the stock helper consumes credit. Probes stop when a pair cannot fit, even when one slot is free. A successful hit adds two fragments. Before counts the previous survivors, including those about to expire. Expired takes precedence over Evicted when both conditions hold. Eligible passes the near test. Submitted counts written water quads before transparent padding. It does not count visible pixels or GPU time.

LoopMs is a nested game-thread wall interval from immediately before the slot calculation through fragment writes. It includes observer work and possible scheduling delay, excludes mesh padding and section submission, and must never be added to preparation or frame time. CSV writes follow the stock rain timers. Check overall preparation, submission and pacing too, as hidden geometry changes padding work. Roll back by omitting the observer diff or reversing that isolated change on the matching files and rebuilding through Core. Omitting the flag alone leaves compiled instrumentation.

**PASS** Five structural tests on a31d225, including a dry application check, disabled-source equality and ordered stock calls. **NOT RUN** Unreal compilation, capture overhead, visual and gameplay parity, relative costs and live performance. A running player takes priority. No budget or tuning change is proposed from the cumulative peak.

## 067 · Wren and obstacle flow

**PASS** for six structural tests. Core `1d05797` changes only two private foot-contact fields among the four files this observer inspects. The extra reviewed Horizon.h blob and the earlier header generate identical Rainfall.cpp diffs. Other header edits remain refused. This proves applicability of the observer only. 067 changes current, water interactions and character behavior outside the patch. Start with a new matched baseline. The existing 066 fixed-camera reader expects the old outlet discharge. It must not qualify new 067 Storm captures until that separate route is measured and bound. The new `Opening --wren` reader covers Host only. **NOT RUN** for native runtime, hidden/visible parity and timing.

## 068 · Independent boot spray

Core `1a444b3` separates the boot stream from ImpactStream. The observer still addresses rain and water beads only. **PASS** for six structural tests covering exactly the 066, 067 and 068 header pairs and the same two rain blobs. Each produces the same one-file proposal. The unreviewed pre-Wren plus new spray combination and arbitrary edits to either header fail closed. Keep boot tests, paired captures, heavy storm measurements and hidden controls separate. **NOT RUN** for 068 fixed-view timing or live parity. Recheck inputs before adapting to Core's next audit. Do not add this observer on top of a new production counter without review.
