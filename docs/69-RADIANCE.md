# 69 · Project Radiance

**Owner direction · 19 December 2026 · High priority for ordinary play**

[Clarity](70-RADIANCE-CLARITY.md) · [Atmosphere and shaders](71-RADIANCE-ATMOSPHERE.md) · [Spectrum and HDR](72-RADIANCE-SPECTRUM.md) · [Integration](73-RADIANCE-INTEGRATION.md) · [Test routes](74-RADIANCE-QUALIFICATION.md) · [Original launch prompts](75-RADIANCE-LAUNCH.md)

Step from a shaded fir stand into an amber meadow. The moving hem of the cape stays distinct against the grass. Pollen becomes visible where a shaft of sun crosses the path. A gap in the clouds lights a distant ridge and travels down to the river. Detail survives in the grass, the dark bark and the sunlit water. Turn back quickly. The view should still hold together.

The same standard applies at the bench. Follow a thin red lead from terminal to terminal while it swings. Undo a connection, turn the crank and walk away. The wire should read as one strand, the finish as insulation and the metal as machined metal. All of this must work in the regular player cameras, at a sustainable frame rate, across SDR and supported HDR displays.

> **20 December 2026 · Radiance III.** [Physical Light](77-RADIANCE-III.md) and [Living Canopy](78-LIVING-CANOPY.md) extend R1–R3. Preserve the angled spruce view and recover the pale approach. Use [79](79-FOREST-INTEGRATION.md) for scheduling, [80](80-FOREST-QUALIFICATION.md) for comparison and [81](81-FOREST-ADDENDA.md) for continuation.

## Owner direction · Highwood forest exposure

Use the original Height179Cache Hardware GI for open sun, edges, shafts and silhouettes. Preserve its virtual directional shadows, volumetric fog, scattering and surface-cache indirect lighting. Traced sun and mist remain a separate choice. Keep the world lighting independent of each player's camera.

Recover visibility with the walking eye under shelter. Height179Eye3 is the interior reference. Approach three stops gradually. A slower fourth stop requires sustained, exceptionally dark surroundings and an unreadable path. Compare against Height179Eye4 only in those conditions. Release recovery when the player looks out, even when the sun itself is behind them. No added skylight, shadow gamma, ambient lights or bark changes. Retain dark recesses and the need for a light at night. Preserve manual photography and display calibration.

Use [the forest walk and measurements](returns/Radiance/ForestEye.md) to separate camera exposure, scene lighting and display effects. Retain the original evidence. Repeat with a new matched baseline in every future asset-based destination before enabling the response there.

## Delivery order

| Increment | First visible change | Evidence that earns the next decision |
| --- | --- | --- |
| R1 · Clarity | A clean moving cape and legible moving wires. Fix the first demonstrated cause and expose remaining failures separately. | Matched motion sequences, velocity inspection and real render sizes. A blur preference change alone cannot close this increment. |
| R2 · Exposure | Walk from canopy to meadow without losing grass or cloud detail. | Same crossing in both directions, with the meter and final image inspected separately. |
| R3 · Sunlight | A moving cloud opening illuminates the valley. A distinct shaft under the canopy reacts to branches. | Occlusion controls, ordinary player route and separate cloud and fog costs. |
| R4 · Living air | A gust brings seeds through a beam. A shower suppresses dry dust. | Lit and shaded comparisons, a quiet interval, counts, overdraw and time. |
| R5 · Display | Rich SDR and calibrated native HDR. Legible menus, dark bark and bright glints coexist. | Display path and fallback verified independently. Keep physical OLED acceptance separate. |
| R6 · Surfaces | Transmitted leaf light, woven cloth, worn metal and readable wet stone hold up in motion. | Matched distance, grazing angle, wind, wetness and material cost comparisons. |

Retain R1 and R2 as regression controls on the same walk while advancing the current forest comparison. Independent approved work may proceed when it has a concrete use. Promote useful changes separately through Genesis Core. A pending OLED session must never hold up a proven SDR, cable or forest improvement.

## Boundaries

- One Radiance lead coordinates three technical workstreams. Existing specialists keep their domains under [73](73-RADIANCE-INTEGRATION.md). Reuse their accepted work and current returns.
- One weather clock, world, camera stack, settings store, physics solution and publication path. Local presentation may scale. Lighting quality cannot alter gameplay visibility tests, cable mechanics, generated geography, hydrology, discoveries or saves.
- Maintain UE editor access, first and third person, controller and mouse, accessibility, stock camera, multiplayer consistency and intentional photographic optics. Preserve private photos and original assets.
- Measure against the player's RTX 5070 Laptop and the actual selected display when available. Keep viable lower-cost settings. Every proposed number is a trial until measured.
- [Playable progress](34-TANGIBLE-PLAYABLE-PROGRESS.md), [execution](44-PRODUCTIVE-EXECUTION.md) and [resource coordination](17-RESOURCE-COORDINATION.md) apply. This is scope and direction. Look in [STATUS](STATUS.md) for delivered builds and limitations.

## Starting observations and limits

The local review of the UE 5.9 Build 144 source snapshot (19f2d47f) and Workshop144E captures found faint duplicate leads following Undo. The 1280 × 720 scripted test used a fixed 24 fps simulation step. Its side view matches the supplied image. In the stored sequence, ScreenShot00009 shows wiring in progress, 00011 shows the front after Undo and 00012 the angled view. The views and actions differ. Reproduce with a locked camera before assigning cause. These local artifacts may rotate.

A separate Build 141 player log and saved settings showed a 2048 × 1280 output, Epic groups, dynamic resolution off and HDR output disabled. The game profile retained default blur and −0.5 EV daylight compensation. The reported display and configured output do not establish the internal resolution, active OLED, OS HDR state or current player settings. The 200% TSR history setting describes a history buffer. It cannot establish the primary render size.

The cape and strand both update procedural vertex positions. Per-vertex motion history is a high-value hypothesis. No controlled motion pass, display calibration or performance win is established by these observations. Recheck against the admitted revision.
