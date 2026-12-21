# 86 · Odyssey field tests

[Charter](83-ODYSSEY.md) · [Composition](84-ODYSSEY-COMPOSITION.md) · [First Valley](85-ODYSSEY-01-FIRST-VALLEY.md) · [Field tests](86-ODYSSEY-QUALIFICATION.md) · [Launch prompts](87-ODYSSEY-LAUNCH.md)

**Evidence plan for [The First Valley](85-ODYSSEY-01-FIRST-VALLEY.md).** All tests begin **NOT RUN**. Use PASS, FAIL, NOT RUN or OWNER ACCEPTED LIMITATION with scope, revision and evidence per row. Only the owner can accept a limitation. Preserve failures alongside successful runs.

## Freeze the comparison before looking at pictures

Record the exact build, entry path, seed, world descriptor, terrain, forest and water versions, edit state, player start, route direction, camera, field of view, resolution, preset, sun, weather, wind and hardware. Retain a baseline before the intervention. Keep geometry fixed for presentation comparisons. When geography changes, record the changed support and compare both from the nearest shared valid position.

| Cohort | Use | Valid conclusion |
|---|---|---|
| 17437, 204, 232 | Development controls for existing surveys and ordinary traversal wherever available | What changed on known ground, with each shortcut disclosed |
| One complete featured valley | Full A–E walk and reverse in ordinary gameplay | One reproducible valley works on the identified revision |
| At least two unseen seeds | Freeze rule version, seed list and selection method before viewing results. Retain the first results including failures. | Initial evidence of transfer or a clear counterexample |
| A quiet or no-drop case | Include an open plain, obstructed parcel or reach with insufficient head | Valid restraint, no manufactured landmark or false power claim |

A holdout used for tuning becomes a development case. Replace it for the next independent evaluation. Keep a disjoint off-route location on each examined seed. Do not average away a broken route. Judge a valley-specific requirement on the featured valley and record eligibility separately elsewhere.

## Acceptance matrix

| ID | Procedure | Evidence and failure condition |
|---|---|---|
| O01 · Entry | Launch through the normal player path. Start a fresh eligible world. | Record real menu choices and inputs. A special launch flag, survey relocation or hidden setup fails ordinary entry. |
| O02 · Continuity | Walk 1–2 km outward and return on foot. Take a genuinely different branch. | Uncut capture plus trace of position, support, distance and time in each direction. Exclude repeated ground. Mark the first forced jump, hard stop, seam or missing collision. |
| O03 · Woods | Visit three stand conditions along the connected walk. Turn 180°, look up, move sideways and inspect a random patch off route. | Compare near ground, understory, crown closure and sight depth. Record repeated silhouettes, gaps that open only on approach and foliage clipping. |
| O04 · Navigation | Identify the same distant landmark before and after occlusion. Choose a return bearing at the fork. | Two distinct views, bearings and stable feature ID. Record a mistaken identification. An unbriefed observer's account is stronger evidence than a developer's known route. |
| O05 · Reveal | Walk normally through the bend, repeat from the side and reverse. Compare a continuously open view. | Time and position of hearing, first clear sight and sustained opening. Include raw visibility signals and normal-speed imagery. Reject a one-frame gap, a disappearing occluder or an unrelated sound source. |
| O06 · Water | Follow the same water from approach through drop, landing, receiving basin and outlet. | Identify connected reaches, support, elevations and observed breaks. Show lip and impact from reachable ground. Label downstream extent and unproven navigation. |
| O07 · Home | Reach and inspect three separated sites plus a tempting rejected parcel. | Dimensioned footprints, access and trade-offs. Reject duplicate points on one shelf, unsafe unsupported claims and sites visible only from free camera. |
| O08 · Power | Verify intake and return on a connected reach, quantify head and flow and vary supply. | Show units, source, losses, efficiency, low-flow and zero-flow cases. Reject uphill returns, double allocation or an invented discharge. |
| O09 · Camera | Traverse in first and third person at normal settings under neutral light, then revisit in changed conditions. | Record both runs with exposure and motion. Flag clipping, severe smearing, a reveal dependent on sunset or an artificially widened lens. |
| O10 · Persistence | Save during ordinary play, exit fully, reload, revisit from downstream and load a pre-change save. | Compare support and feature identities, water, stems and existing edits. Distinguish world saves from survey bookmarks. No reroll, overwritten edit or accidental migration. |
| O11 · Generality | Repeat the frozen evaluation on controls, unseen terrain and a negative case. | Per-seed table of eligibility, route shape, landmark, contrasts, sites and misses. Report repeated choreography and all exclusions. |
| O12 · Cost | Match baseline and candidate on a cold entry, warm walk, sharp turn and return with capture off for timing. | Report generation time, peak scratch memory, frame-time median/p95/p99, worst hitch and streaming stalls with sample counts. Investigate regressions against [existing budgets](26-PERFORMANCE-QUALIFICATION.md). |
| O13 · Shared world | Replay identical canonical inputs in reversed cell order and at different presets. Where supported, separate two players, return and join late. | Compare IDs, collision and edits. Record local, network and packaging scope separately. Any observed physical disagreement blocks the affected claim. |

O01–O12 and deterministic replay in O13 cover the solo mission. Keep unavailable two-player checks explicitly NOT RUN. Never generalize a solo pass to online play.

## Small automated checks before a costly walk

- Provide two candidate paths. Give the impassable path a perfect view. The reachable route must win. A one-way descent cannot prove a return.
- Compare constant openness, a short visibility spike and a sustained transition. Missing neighboring cells must not count as open. The same landmark seen twice remains one feature.
- Feed the evaluator a disconnected water reach, a duplicate parcel and a dry site with unknown flood data. Preserve rejection or uncertainty. Exercise cancellation after an edit.
- Reverse candidate order and shuffle cell arrival. Compare the selected IDs and reasons. A newer world revision must reject an old result.

## Evidence to send Core

Use the existing return mechanism. Keep the report short enough to play from.

1. **Try it** — revision and environment, actual entry, controls, directions from the spawn, expected cue, where to turn and how to get home.
2. **See it** — uncut outward and reverse footage with timestamps for the fork, first sound, first sight, shore and three sites. Include ordinary screenshots from both cameras. Retain media in the approved evidence location.
3. **Check it** — baseline and candidate traces, seed table, timing runs, persistence comparison, test commands and O01–O13 outcomes.
4. **Integrate it** — exact branch and commit, changed paths, dependencies, activation and rollback, first remaining failure, responsible owner and next retest.

A trace can prove travel distance. A moving image shows whether a gap reads naturally. A player explaining how to find the lake again answers a third question. Preserve all three kinds of evidence when available.
