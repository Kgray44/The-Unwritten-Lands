# 93 · Stillwater · Qualification and field evidence

[Charter](88-STILLWATER.md) · [Hydrology](89-STILLWATER-HYDROLOGY.md) · [Living shores](90-STILLWATER-SHORES.md) · [Engineering](91-STILLWATER-ENGINEERING.md) · [Stillwater 01](92-STILLWATER-01.md) · **Field tests** · [Launch](94-STILLWATER-LAUNCH.md)

**Test plan · All new outcomes start as NOT RUN.** Use [Odyssey field tests](86-ODYSSEY-QUALIFICATION.md), [performance qualification](26-PERFORMANCE-QUALIFICATION.md) and [playable delivery](34-TANGIBLE-PLAYABLE-PROGRESS.md). Reference shared evidence once. Record PASS, FAIL, NOT RUN or OWNER ACCEPTED LIMITATION for each scope. Only the owner can accept a limitation.

## Freeze the comparison

Start with Odyssey development controls 17437, 204 and 232. Record the actual entry each supports. Freeze at least two unseen seeds, the selection method, generator settings and one deliberate negative case before inspection. Keep one off-route check on each seed. A world without a suitable basin should remain coherent and dry where appropriate. Keep the first failures. Retire a holdout from independent testing once used to tune generation.

Record build and revision, seed, world and body IDs, terrain and water versions, edit state, start, path, server time, camera, weather and hardware. Capture baseline and candidate under matched conditions. For changed terrain identify the nearest common valid viewpoints. Set tolerances before the run from bed quantization, collision spacing, time step, solver precision and the target platform budget. Report measured errors and the thresholds used. A visually quiet result cannot excuse missing data.

## First mission

| ID | Exercise | Evidence required |
|---|---|---|
| SW01 · Basin | Generate twice, reverse tile order and cross a tile seam. Check a real exit, a closed bowl and an unresolved boundary. | Same identities and graph on repeat. Preserve dry holes. Reject invented outlets and duplicate components. |
| SW02 · Shore | Follow the dry–wet–dry walk, inspect a shelf, steep bank, island and cove. Check shallow and deep water from both perspectives. | Ground, collision and rendered contact align within declared error. Show depth, stage, wet mask, normal, supported access and safe retreat. |
| SW03 · Connected water | Trace inlet, waterfall, impact, open lake, sill and receiving channel. Recheck on return. | Identify seam owners and supported flow direction, level and source at each transition. List every unknown downstream span. No false route to sea. |
| SW04 · Variety | Visit both woodland ponds and the high tarn. Inspect a separate off-route hollow. | Three independent bodies beyond the lake. Compare shelter, bed, origin, shoreline and scale. Retain negative results on other seeds. |
| SW05 · Motion | Walk, turn, crouch if available, back away and look across the water. Compare calm and wind, then rain or low sun where supported. | Time-ordered first- and third-person evidence of readable reflections, local disturbances, wave shelter and stable shore contacts. Record clipping, ghost trails, popping and audio discontinuities. |
| SW06 · Consumers | Compare the same water samples through contact, controlled hull queries and the site handoff. Inspect the creek and coast again. | Valid body kind and ID, common time and bed, dry versus missing behavior, no coastal fallback or duplicate forces. Document missing flux separately. |
| SW07 · Continuity | Save, leave the region, return from a different side, restart and reload. Open an earlier save separately. | Preserve island, bank, stage, body identity, edits and route. Account for elapsed simulation time. Old worlds keep their approved recipe. |
| SW08 · Cost | Repeat a forest approach, whole-lake overlook, fast turn, shoreline walk and cold return. | Paired timings, memory, streaming behavior and worst visible defect. Show that distant hydraulic state survives quality reductions. |
| SW09 · Ordinary play | Start through the normal entry, find the shore, visit the fork and outlet, choose a landing and retrace the walk. | Reproducible play card, named revision, real controls, continuous approach and return, no required relocation or debug camera. Distinguish editor from ordinary package. |

## Small fixtures with known answers

- **Flat tank.** A 10 m × 10 m vertical-sided fixture holds 100 m³ per metre of depth. Start at 1 m. With 0.30 m³/s entering and 0.10 m³/s leaving for 60 s, end at 112 m³ and 1.12 m. With the ports closed, 10 mm of direct rain adds 1 m³. Count the receiving store separately.
- **Twin bowls.** Give two hollows a shared saddle and a higher external lip. Fill one below the saddle, cross it, then drain below it. Track both stores through connection and separation. No remote wet patch before hydraulic contact. Repeat with the saddle on a tile boundary.
- **Island and notch.** Put a raised dry patch inside a basin with two competing rims. The lower connected rim controls escape. Perturb the high rim, reverse enumeration and test equal saddles. Dry interior ground must survive triangulation.
- **Missing tile.** Remove a neighbor that may contain the true lip. The candidate remains unresolved until the boundary can be proven. Reload the tile and compare with a fully resident solve.
- **Still water.** Disable forcing on an explicit level test surface. Verify zero prescribed transport, zero drift thrust and stable probe depth. Repeat with orbital motion only. A missing velocity field remains distinguishable from measured zero.

## Additional claims need separate runs

| ID | Test | What it establishes |
|---|---|---|
| SW10 · Co-op | Host and peer stand on opposite banks at different quality settings. Compare matching IDs and times, swap sides, join late and reconnect. | Agreement on stage, wetness relevant to gameplay, depth, grounding, barriers and recovery. Show correction error. Solo evidence leaves co-op open. |
| SW11 · Storage | Compare dry-down, storm, first spill, reverse head, offscreen advance and restart at two time steps. | Report initial and final volume, all signed boundary terms, residual, worst stage error and any unmodeled flow. Distinguish fixed scenery from an evolving store. |
| SW12 · Navigation | Board, cross, touch bottom, recover and return. Check the outlet independently. | Actual vessel, draft, obstructions, current and safe landing on the tested segment only. |
| SW13 · Engineering | Repeat the [power fixture](91-STILLWATER-ENGINEERING.md), close the gate, replay a receipt and test drawdown and removal. | Water and energy balance, exactly-once effects, protected sites and no free power during closed flow. Record remaining rotational energy. |

## Report what the player will notice

Use the same route and capture duration for each timing pair. Record actual internal and output dimensions, upscaler, graphics preset, hardware, weather, warm-up, sample counts and repeats. Separate cold entry from steady travel. Report game, render and GPU milliseconds, frame-time median, p95, p99 and worst hitch, peak RAM and VRAM, active bodies, query count and water-update time. Attribute large changes. If a metric is unavailable, say so.

Return a concise play card with the entry, exact controls, landmarks, expected observations and limits. Attach the per-seed table, evidence locations, commands, tested revision, integration status and first failing station. Distinguish isolated fixture, editor, integrated, packaged, multiplayer and human acceptance. Preserve the last working route while a failure is corrected.
