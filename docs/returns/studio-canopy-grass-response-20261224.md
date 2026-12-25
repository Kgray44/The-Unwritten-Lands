# Studio canopy-aware forest-to-field ground ecology

**Status: actual source equation tests PASS; portable C++ physical-field fixture prepared, NOT RUN; native compile/render NOT RUN.** The ordinary V1 preview remains unchanged.

The existing terrain canopy-potential field estimates a favorable forest habitat, not the actual overhead tree crown. The previous ground-mass rule weighed ferns by canopy potential and assigned most remaining cells to grass even beneath closed trees. That can flatten the distinction between dense forest, woodland margins and grassy openings.

One optional private flag, -StudioCanopyGroundResponse, computes a smooth projected crown transmission surrogate from the same deterministic admitted mature and midstory positions, actual measured native mesh width/depth, orientation and uniform scale. Each crown has a smooth compact influence that fades to zero before the next tile halo; actual existing canopy gaps therefore receive greater projected light, including openings within otherwise forest-favorable terrain. This is not measured lux, optical cover or physical PAR. No tree cut, trunk relocation, terrain change, new seed, water change, material replacement, weather change or default activation.

Absolute rooted mass probability now differentiates categories rather than treating every live ground plant as grass:

- Grass increases monotonically with crown transmission at fixed other conditions, favoring broad genuine grass tufts in openings. Grass remains sparse but possible in deep shade; exposed rocky, steep, wet or infertile ground is not automatically a green field.
- Shade-tolerant ferns gain probability in moist sheltered ground and recede in bright openings.
- Flowers prefer more open ground.
- Mid-layer shrubs have a distinct intermediate-light response, favouring thinning edges over both dark cores and fully open fields. Existing physical midstory trees and their placements remain unchanged.
- Moist, shaded nettle fringes and genuine moss sources have their own separate local curves; ground moss micro-colony trial retains independent source and support rules.
- Unadmitted rooted probability leaves the existing soil/litter surface visible. Existing loose litter/contact owner is unchanged.

A representative held-condition engineering response (moisture .62, rock .10, slope .08, exposure .45, fern potential .75, patch .74, local .70) from arithmetic extracted from the actual C++ source:

| Crown-light surrogate | Grass | Fern | Flower | Shrub | Nettle | Moss |
|---:|---:|---:|---:|---:|---:|---:|
| 0.00 | .023 | .379 | .000 | .150 | .785 | .195 |
| 0.35 | .183 | .295 | .009 | .750 | .707 | .156 |
| 0.55 | .457 | .152 | .024 | .949 | .573 | .091 |
| 0.75 | .680 | .036 | .036 | .340 | .464 | .037 |
| 1.00 | .722 | .014 | .038 | .150 | .444 | .027 |

Grass, fern and flower are absolute admission probabilities for a shared candidate cell, not normalized percentages. Shrub/nettle/moss are separate relative eligibility curves for their distinct existing candidate generators and not added to the grass probability. The actual streamed proportions will differ because existing physical clearance, signed habitat fields, generator density and the unchanged 320/tile cap still govern. Continuous local patch noise breaks uniform grass carpets. Stable mass-cell keys remain deterministic, but the visual low rooted composition is intentionally changed only during the opt-in trial. Existing physical tree/obstacle IDs and far layer are not altered.

Actual native tile logs separately count sampled mass opportunities, unplanted by rule, grass, fern, flower, shrub, nettle and moss in dense/transition/open light bands; separate evidence parser retains unique signed tile and repeated deterministic counts. No optical/lux claim and no claim a given regional observed ratio is an unconfounded ecological experiment.

Research motivation, not numeric calibration: Dormann et al. (2020), [temperate forest understory light availability](https://pmc.ncbi.nlm.nih.gov/articles/PMC7392730/) found herbaceous cover related to canopy opening, canopy cover and region. [Boreal understory canopy structure study](https://pmc.ncbi.nlm.nih.gov/articles/PMC7233138/) distinguishes litter/moss, shrubs, graminoids and site fertility, and shows significant within-site variation. Epic UE5.9 [PCG Biome Core reference](https://dev.epicgames.com/documentation/unreal-engine/procedural-content-generation-pcg-biome-core-and-sample-plugins-reference-guide-in-unreal-engine?lang=en-US) describes substrate/point-density filters and distinct generator subtype weights. These suggest category-specific response and smooth patch filters; particular curve coefficients here are engineering-tunable choices, not claimed measured ecological response coefficients.

Next: one authorized portable strict C++ run verifies actual adaptive-field neighborhoods and exact preservation of physical/far IDs, then actual paired forest interior, thinning edge, existing open meadow/gap renders on the same native DLL with recorded crown-response metrics. Ordinary V1 remains the prior baseline. If the current world lacks sufficient openings, that is a separate geography/tree-placement design choice rather than a reason to silently delete existing trees.
