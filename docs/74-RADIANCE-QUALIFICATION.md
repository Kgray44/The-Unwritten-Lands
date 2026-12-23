# 74 · Radiance qualification and acceptance

[Priorities](69-RADIANCE.md) · [Motion experiments](70-RADIANCE-CLARITY.md) · [Visual fidelity](13-VISUAL-FIDELITY.md) · [Performance](14-PERFORMANCE.md) · [Verdant routes](59-VERDANT-II-QUALIFICATION.md)

Use the existing Windward and Verdant route where possible. RQ identifiers refer to comparisons on those routes. Keep a solo result useful even if hardware, a second view or multiplayer evidence remains open.

> **Extend the existing scenes.** Apply [80](80-FOREST-QUALIFICATION.md) to the approach and turn. Compare each pose with itself. Record light alone, trees alone and the combination against the control. Include movement, off-route canopy, recovery, measured cost and active hardware passes when claimed.

## Ten repeatable scenes

| ID | Action | What must hold up |
| --- | --- | --- |
| RQ01 | Third person in Wildwood. Stand in crosswind, sprint, reverse, stop and wait for the cape to settle. | One moving hem, continuous folds, no lingering border or bright silhouette. Check arm lift, pack, wetness and shadow. |
| RQ02 | Orbit past high-contrast branches. Turn quickly, stop, switch first and third person and raise and stow the field camera. | Stable foliage, hair and horizon. No residual view, uncontrolled blur, exposure pop or persistent lens change. |
| RQ03 | Solo Windward on open dry ground. Open Workshop, fit starter, switch and lamps, connect red and blue leads, remove a switch, Undo, wait, crank and brake. | Trace each installed lead through flex and rest. Keep preview separate. Check contact seating, crossings, post selection, topology reset, settled width, front and side cameras. Repeat against a static board and verify field rope behavior. |
| RQ04 | Face low sun through a gap in occupied canopy. Walk across and past the beam, turn until the sun is off screen and repeat under cloud. | Branches occlude shafts. Leaf transmission, dust and shade respond. No halo, leakage or camera-following beam. |
| RQ05 | Walk from dense shelter into a meadow, hold, turn and return. Repeat at matched sun with fixed then normal metering. | Readable bark, grass, skin and sky. Adaptation settles without pulsing, crushed shadows or lost texture. |
| RQ06 | At a high overlook, let broken cloud cross a ridge, valley and water. Repeat with cloud shadowing isolated. | Ground illumination travels consistently with cloud openings. Check horizon stability, shadow edge swimming and first transition cost. |
| RQ07 | Follow a shoreline at golden hour through glints, silhouettes and wet rock. | Warm light, cool shade, detailed sky, stable specular response and legible reflections. Preserve water readability. |
| RQ08 | Observe a sheltered crown and nearby open ground before, during and after rain. Walk through grass and stop for a quiet interval. | Rain suppresses dry material. Drips, wet sheen, seeds, footfall dust and local insects have credible timing and sources. |
| RQ09 | Walk in moonlit woods, look down at roots, then open the menu, wardrobe and journal. | Near-black steps remain readable. No daytime bloom, flashing motes, overbright UI or lost focus. |
| RQ10 | Compare calibrated SDR and actual HDR on the relevant display. Cancel, confirm, relaunch and switch to an SDR-only path when available. | Confirm effective output, black steps, highlight gradations, diffuse white, UI brightness, fallback, profile persistence and correct preview handling. |

## First return

Run RQ01 and RQ03 first. Reproduce the original low-resolution case and a verified native reference. Change one variable at a time following [70](70-RADIANCE-CLARITY.md). Capture enough preceding motion, the disturbance, first frames after it and the settled state. Include a locked-camera comparison before the moving camera. Recheck RQ02 for shared camera edits. Record any missing action explicitly.

For RQ01 track a high-contrast hem against fixed background. For RQ03 track the midpoint of a single isolated lead and a nearby stationary fitting. Annotate the same frames relative to the action. Record apparent width perpendicular to the lead, visible duplicate edges and persistence after the real silhouette leaves a pixel. Report both frames and elapsed milliseconds at actual cadence. Use object masks or a clean reference when available. Exclude intentional shadows, occlusion and genuinely moving background. Mark subjective observations as such. A still or lossy clip alone cannot close motion quality.

## Evidence and performance

- Match build, map and route, seed identity without revealing it, weather time, wind, camera, focus, settings, driver, power, warmup and background load. Record output and input rectangles, secondary scale, UI scale, active AA, history, dynamic scaling, final blur, exposure and effective HDR. Mark unavailable fields unknown.
- Keep visual captures, diagnostic overlays and clean timing runs separate. Save a short original-resolution sequence or lossless crops plus normal-speed footage. Label slow motion, conversion and image scaling. Review the ordinary player view at normal speed first. Distinguish deterministic simulation steps from measured wall-clock performance.
- Compare baseline, isolated candidate and integrated result. Repeat material differences. Report sample counts, exclusions, p50/p95/p99 and worst frame in ms, stalls, game/render/GPU times, relevant GPU passes, RAM and VRAM peaks, cold first use, steady walk and repeated return. Measure shader and buffer costs, transparency and two-view pressure when relevant.
- Use guide 14 targets. At 60 rendered fps the whole frame has 16.67 ms. Establish available headroom with Optimization before adding cost. If a gain is too expensive, isolate a less costly variant or make it a qualified opt-in. No invisible resolution cuts, frame generation masking or extrapolation from 720p to the OLED.
- Log the actual before and after result per route as pass, partial, fail or untested. Preserve negative results. Separate build, editor, packaged, hardware and owner review evidence. No change ships solely on a synthetic score.

## Compact return template

~~~text
Change and owner | base and candidate revisions | exact files | dependencies
Route and action | observed failure | competing explanations | variable changed
Actual input/output, AA, camera, display, weather, cadence | capture IDs and action frames
Before and after | trail duration or other observation | regressions and limits
Clean timing samples and percentiles | pass costs | memory | missing measurements
Editor / package / physical display / owner review | player instructions
Rollback | responsible integrator | next useful test or park trigger
~~~
