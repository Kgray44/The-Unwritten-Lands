# Individual spruce and maple trial

Distinct fresh ecology only. No earlier registration is changed. This extends the paired A55-only control in [Flank](Flank.md). Use a new ticket covering both model revisions and GrowthLight revision 1. The host must pin the exact district response, terrain, high water, masks, art and procedural builds.

## Owner handoff

Start with Core `582c870f` and the V3 adult changes of `d75fa597`. Take the current `Biosphere/{ForestTiles,ProvinceIndividuals,ProvinceGrowthLight,ProvinceModels,ProvinceModelMesh,ForestPacking}.h` alongside the integrated ForestSurface and its dependencies. Spruce requires Arbor `63bc41e3` and `0c1d115a`. Maple requires Arbor `09be18b1` and `da01b267` plus its separate material. Only the model headers are needed by the placement planner. The optional updated ProvinceFlank additionally supports paired mixed batches.

Use `Verdant::Biosphere::ForestTiles::MixedModels::Plan` as the bounded work item. Begin, Step and Resolve have the same arguments as Individuals. Read back only complete batches. Copy both spans together and retain the same storage throughout use. Every accepted seat carries exactly one record.

| Seat | Plan | Scaled hold and crown at unit size |
| --- | --- | --- |
| Canopy101 | TreeModel | 1.15 m and 2.91 m |
| Bankwood 202 | MapleModel | 1.15 m and 3.75 m |
| Bankwood 203 | MapleModel | 1.15 m and 4.40 m |
| Every other seat including Escarpment 101 | monostate | Original profile and authorization |

The maple root art occupies 1 m. Keep 1.15 m for the protected seat plus the existing guard. Both use upright poses with their original shifted capsule, grade, absolute relief and full-crown clearance. A gentle offer that fails the complete support grade can only use the existing separately qualified A51 branch. No A55/A56 record survives that switch. Preserve full swept discs in every downstream reader where `MixedModels::FullDisc(row)` is true. Refuse all old band overrides on these seats. Use the model key and actual measured pose before granting play.

* `MixedModels::Verify(k,src,batch)` re-resolves all mandatory records against the same source. It supplements the host manifest check. Retain authenticated complete tiles, including empty owners.
* `MixedModels::Certified::Bind(k,src,batch)` runs that verification once. Feed the returned reader one modelled row and requested level with `Emit(k,src,index,lod,reusableMesh)`. It calls Arbor's own builder. A failed call clears any old buffer contents. Check the current generation again on async completion. Keep the actual vertex and index counts. Do not treat reserved capacity as generated data.
* Use the supplied phase for both species at every level. Its value is the low ten bits of the immutable key’s high word divided by 1024. Pass it once to UV3.y for wind on spruce and maple and use the same value for maple mask randomness in M_ProvinceMaple. Material or geometry failure withholds this generation.
* `RegisteredAt(k,src,index,meshKey,measurement)` checks the actual registration before reveal. Movement, water and event admission belong to the existing authority. Keep original nonprocedural rows on their own path.

## Environmental input and cost

A global 8 m lattice is sampled lazily using V5 potential enclosure, density and openness at the shared terrain vertices. The four bilinear neighbourhoods one spacing from each proposal are attenuated by the uphill horizon. Opposing light differences supply the world-space gap vector before competition. The gap remains zero for a level homogeneous site. A high east bank in an otherwise open site yields a westward signal. No prevailing wind is invented, so the lee vector stays neutral. This is a potential light cue for morphology, independent of later winners, weather, streaming and review poses.

The 64 m tile and its original three-cell halo fit a fixed 15 by 15 cache. The planner allows at most 225 extra site reads plus 225 face reads for otherwise blank water-edge nodes, only when needed. A single proposal can request up to 16 stencil corners before reuse. The independent batch verifier builds its own bounded cache. Each model record fits 56 bytes, up to 22,400 bytes for the 400 slots. The complete planner is capped at 224 KiB by a static assertion. A reusable Arbor L0 work buffer reserves 24,000 vertices at 60 bytes and 72,000 four-byte indices, 1,728,000 bytes before allocator overhead. Avoid retaining emitted buffers for all rows or duplicating them by worker. Actual cost needs measurement.

Small arithmetic review checked 9,912 signed lookup endpoints across all 32 tile positions along one axis and both jitter extremes. All translated into indices 0 through 14. This checks addressing only. The C++ survey still needs a coordinated build and test.

## Independent comparison

Add `V3_MODELS` to the [portable survey](Province.md) with assertions enabled. No thicket or optical flags are needed. The separate `ModelSurvey.h` entry `ForestSurvey::Mixed::Inspect(nextTicket,source,controlAtlas)` also works on a previously created immutable control. Compare the four tiles around each of Young and Hardwood against the same signed adult manifest. Check one-step versus 53-step budgets, light values across negative seams, mesh-key corruption, compressed holds, non-current data, actual first samples of each form at all four levels and a 3 mm synthetic capsule error. Missing forms remain an explicit evidence gap. This test does not replace native readback or gameplay. The paired A55 optical control remains isolated.

## Optional optical and trunk checks

* `V3_HERO` alone on ForestSurvey adds Landscape `12d45391` HeroGaps.h and SpruceFrame.h to IndividualSurvey. It measures the first verified A55 spruce on each predetermined owner, at most eight trees at all four levels. Empty and invalid tiles are distinct. This control uses the original neutral-gap plan. The signed-cell float experiment is an estimate of trunk error, never a registered body receipt.
* With both `V3_HERO` and `V3_MODELS` use Landscape `aa8b34b3` HeroGaps.h and SpruceFrame.h. In addition to the isolated A55 control, the mixed survey reads back the existing first four emissions of each of 101, 202 and 203. The 72 directions per level refer to nominal trunk clearance at 1.58 m. A missing species cannot pass. This also checks the phase of every sample against its plan key.
* For a separate paired sightline survey, add `V3_BRANCHES` to `V3_FLANK V3_COLONIES V3_OPTICS`. Keep the same command line, one seed per run and the same output bound as [Flank](Flank.md). The binary version marks a combined record set. The plan55 and owner55 lines include both maple and spruce when this option is enabled. Compare by the full ticket, mesh key, stable form and exact pose. In FlankEyes, compare A31 to A55light on spruce only. Compare A55light to A55+A56 for the maple effect at identical placements. Compare the two complete lower layers only with the same adult models. No raw mesh or instance is regenerated for a camera.
* The analytic maple mask uses the signed per-instance phase. Multiplying UV0 V by (4+phase)/4.5 before the static 4.5-frequency evaluator preserves the linear argument through barycentric interpolation. Opaque tissue ignores V. This is an optical diagnostic only. It does not modify the geometry export, texture coordinates or materials in the world.

### Lifetime across cell selection

Add `V3_CELLS` with `V3_MODELS` for the optional portable Landscape test. Use Living Landscape `edcdd932` including `Tests/Landscape/MixedCells.h`, MixedFrame.h and SpruceFrame.h, with the existing V3 and Arbor headers above. Keep the normal control without the flag. One roster replaces the successful direct Bind and owns immutable copies of every accepted row and model for that tile. The 16 m selection checks all cells, both material bindings, arrival of a second eye, withdrawal and a stale tier. Empty tiles are retained. The test cancels and frees the first temporary generator before the existing mesh emissions, measurement and identity checks. A second capture into the same roster must fail without invalidating the first grant. The independent 53-step result is used only for comparison.

This adds one roster for one tile at a time, no second successful Bind or extra mesh emissions. `MIXED_CELLS` uses synthetic observers for the retention checks. Keep `V3_HERO` for the separate signed geometry measurements. This is source only. No field survey, live observer, render fence or unpacked native movement is claimed.
