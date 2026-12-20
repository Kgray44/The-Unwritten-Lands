# Survey grove understory

Private V3 addition over `6b16133d`, for the solo SurveySpur route. The unchanged six Valley159Q grove signatures and existing meadow are the controls. No recipe, competition, save, camera, ground, water, collision, art or renderer changes.

## Core hook

Use `Verdant/Biosphere/SurveyPatches.h` from this return. Everything it includes is already in the indicated Core base. Alias `P=Verdant::Biosphere::ForestTiles::SurveyPatches`.

1. At both calls in `UI/WayfinderII/ProvinceSurvey.cpp`, pass the retained `Job->Relief->Grid` to `FSurveyGrove::Prepare` alongside the current fall. Keep the existing upper skip, all adult gates, `Fingerprint`, and the original 80 m field. On the existing worker, allocate one `P::Meadow(Focus)` and `P::Plan` on the heap per prepared grove.
2. In `SurveyForest.h`, at the existing successful `Field.Emplace` in `Understory`, also record `Meadow->Keep(X,Y,.88*Scale)` using the original contact centre, before any tilted mesh offset. A failed capture disables this addition for that window. Never stop or filter the existing field. After field completion, while Gate is in scope, require `Meadow->Seal(Field.Num())` and `Plan->Prepare(*Owners,Gate,*Selection,Grid,*Meadow)`. Keep only a complete plan. Require `Art::Art::Full` and the identical owner, layout, ground and ticket generation. No new rights on a failed read.
3. For reveal, re-create the same live gate using the retained objects. Require `Plan->Recheck(*Owners,Gate,Grid,*Meadow)`, the current installed grass and tree receipts, and current fine terrain and masks. Use the same occupancy key only while the frozen prior is unchanged. Gate.Test sees the whole protected sweep, including for HoldM readers. Missing coverage withholds the optional layer. Do not borrow a live transform or a grip from a different generation. No per-frame solve.
4. Landscape reads `Plan->Stamp()`, `Current(key)` and `Read()`. Each Plant carries Id, Parent adult id, Code, Pose and scaled RadiusM and SupportM. Pose is the island-metre pivot plus three scaled unit axes. No extra sink, body, terrain sampling by the renderer or nearest-asset substitution. Use Brushwood FiveNeedle 114 / Goldstem 314 upright, Vale CopperCurl 503 / ForkedFan 504 on the tangent, and Litter MapleCurl 401 / BirchGold 403 / NeedleCast 405 in a separate tail. Stem classes 1, 3 and 0 respectively.
5. `Aligned(key,index,id,code,frame)` tests one measured frame. `Validate(key,index,id,code,native,packed)` requires BOTH actual frames in that order. They bound displacement over the whole plant to 2 mm, or 0.4 mm on leaf litter. The plan checks the fine contact disc including 24 mm reserve on both physical and displayed float-cm parent heights, with an additional vertical reserve of 4 mm or 0.8 mm on litter. A game-thread transform alone does not qualify a packed mesh. The host still has to check live component identity, generation, logical-to-render mapping, mesh, support and all uploads. Withhold or remove the entire optional layer on a miss. Leave the base playable.

## Limits

One worker sweep looks for genuine openings near canopy edges on signed metre cells. Group leaders are shortlisted by their nearest accepted crown, stable local variation and room for roots. District, soil, slope, moisture and tree line are consulted before a leader starts a family. A second plant first tries a neighbouring free pocket. Staggered rays can add younger wood and ferns. Discard solitary leaders. No view, heading, screenshot, preset seed list or travel direction enters selection.

Each window checks at most 6,272 inexpensive locations, retains one per 4 m plot, tries at most 64 families with 11 probes each, then up to three litter probes per plot on that shortlist. At most 896 fit attempts and 48 living plus 24 litter instances. No density multiplier, change to the adult palette or individual mesh generation. Static size limits per window are 152 KiB meadow, 16 KiB plan, 36 KiB worker scratch. No timing or GPU claim. The adult bins include all four tiles. The outer edge is inset by the largest possible neighbouring crown plus both guards. The home disc is 8 m plus sweep, the whole Entry–Look segment and its ends retain 1 m plus sweep. Every new plant respects the other sweeps and prior grass fit discs at the roots. Grass blades can mingle. No grass is deleted. This applies to the static survey only.

## Evidence

The retained log contains 1,974 parent records and six complete 6901 grove totals. Q25 is stationary. Q06 is moving and falls between the recorded 1.674 m and 3.225 m eyes. Q45 is the stationary third-seed check. `node Tests/Verdant/Biosphere/SurveyGaps.mjs <Valley159Q.log>` reproduces the **horizontal diagnostic only**. Its functions ran in memory on the captured log rows. It brackets missing scale with the age/scale equation, uses actual seeded meadow jitter and size but a uniform hypothetical meadow retention threshold, and omits terrain, district vetoes and litter. It never supplies placements to the game.

At the larger crown end and .65 grass draw threshold, the number of candidate young stems inside the 83° horizontal sector from 5 to 20 m was as follows.

| View | Rays only | Neighbour first | Whole-window living rows after |
| --- | ---: | ---: | ---: |
| 204 Q25 | 0 | 2 | 13 |
| 232 both Q06 bounds | 1 | 2 | 35 |
| 17437 Q45 | 6 | 6 | 42 |

At .93 the joined result falls to 0, 0, 1 in those sectors. No visibility credit comes from the discs. The first two views can still fail in dense grass. Litter and actual plant acceptance are unmeasured.

`Tests/Verdant/Biosphere/SurveyPatches.cpp` is a standalone Core fixture for C++20 precise floating point with the module include root. It checks the six adult signatures and original meadow counts, repeated selection, peer and parent clearance, edge masks, negative readbacks, cancellation and a lost prior. Inspect PATCH_WINDOW and PATCH_ROW for actual accepted sites. Test input poses are synthetic readback controls only. The C++ fixture, live mounting, native packing, sightlines, shadows and performance are NOT RUN on this return.

For the actual match retain the original `SurveyWalk.py` 232, 204, 17437 route. Match the moving eye by position. Compare daylight through the trunks at 5–20 m separately from sky and terrain. Check both upper approaches, home restoration and unchanged grass/trunk counts. A zero-site or unchanged-looking pass fails the visual goal even when clearance succeeds. Rollback skips this optional hook and its draw only.
