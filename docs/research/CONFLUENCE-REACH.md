# Confluence C2 | Reach storage and incoming momentum

**Decision under test.** Can an inexpensive reach calculation carry storage and reverse flow through mild channels, with a separate diagnostic for jet position through successive bends? [Reach.h](../../Tests/Confluence/Reach.h) contains the candidate equations. [Reach.cpp](../../Tests/Confluence/Reach.cpp) drives controlled comparisons. This standalone experiment changes no production query, encoding, save, mesh, terrain or package. It does not promote a faster current.

## Reproduction

After the project storage preflight, run from a developer shell at the repository root with a pre-existing `Local` scratch directory. The example assumes PowerShell 7.4 or newer so native stdout redirection preserves UTF-8 bytes.

```powershell
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /W4 Tests\Confluence\Reach.cpp /FoLocal\Reach.obj /FeLocal\Reach.exe
if ($LASTEXITCODE -eq 0) { & .\Local\Reach.exe }
if ($LASTEXITCODE -eq 0) { & .\Local\Reach.exe --svg > .\Local\Reach.svg }
```

The default invocation runs always-on checks and emits measurements. The optional SVG compares the same 80 straightened stations in three rows. Flow goes right, positive lateral motion points up, red indicates signed return flow, navy through cyan encodes forward speed up to 1.7 m/s, and white arrows show sampled vectors. Gold marks the strip with highest downstream velocity, including discontinuous switches between competing peaks. Purple shows the existing peak mixing proxy and green shows integrated signed discharge. All rows share the same raster scale. Mixing is inherited from the game for context and has no claim to measure turbulent kinetic energy.

## Select the least costly adequate model

| Technique and evidence | What it can answer | Limits, expected cost and validation |
|---|---|---|
| [Manning conveyance and section subdivision, USACE](https://www.hec.usace.army.mil/confluence/rasdocs/ras1dtechref/6.2/theoretical-basis-for-one-dimensional-and-two-dimensional-hydrodynamic-calculations/1d-steady-flow-water-surface-profiles/cross-section-subdivision-for-conveyance-calculations) | Solve normal depth for a given Q, slope, geometry and roughness. Initialize uniform reaches or build a monotone lookup. | Cheap scalar inversion, 64 bisections per station here. Uniform flow assumes friction balances gravity. Validate slope sign, roughness sensitivity, wetted perimeter and a known uniform channel. |
| Stage-discharge rating, including [USGS research on dynamic rating](https://pubs.usgs.gov/publication/sir20245129/full) | A stable control can map stage to discharge cheaply. The fixture inverts an analytic rating generated with Manning. | A calibrated rating needs gauging data. Flood rise, recession and tailwater can produce different Q at the same stage. Test both limbs before considering a single-valued table. |
| Steady gradually varied flow and the [Saint-Venant equations, USACE](https://www.hec.usace.army.mil/confluence/hmsdocs/hmstrm/channel-flow/channel-flow-basic-concepts-equations-and-solution-techniques) | A steady profile can propagate a known downstream control upstream. Full 1D continuity and momentum add storage and convective acceleration. | One sweep for smooth steady profiles. Full dynamic waves need conservative fluxes, time integration and wet/dry handling. Compare with independent backwater curves, abrupt changes and jump tests. The fixture exercises only a gentle subcritical profile. |
| Local inertia, [Bates, Horritt and Fewtrell](https://doi.org/10.1016/j.jhydrol.2010.03.027) and [de Almeida and Bates](https://doi.org/10.1002/wrcr.20366) | Keep unsteady pressure, storage, flow reversal and drag at one signed Q per face. | Linear cost per substep. Dropping convective acceleration biases wave speed and depth gradients, particularly as Froude number rises. Flag cases near or above Fr 0.5 for stronger comparisons. This is a screening criterion, with no universal validity threshold. |
| Bend redistribution informed by [Blanckaert and de Vriend](https://doi.org/10.1029/2009JF001301) and the [project river study](RIVER-PHYSICS.md) | Test a section-scale memory of incoming direction and position plus local bed steering. | One pass along the path and a few reductions per section. The present heuristic cannot resolve secondary circulation or predict separation independently. Compare peak tracks, lateral velocities and reverse volumes with measured flumes and a resolved 2D run. |
| [Local 2D shallow water](CONFLUENCE-PATCH.md) | Resolve horizontal paths and pressure buildup near obstacles where the reach assumption breaks. | More cells and a shorter stable timestep. Requires boundary ownership, conservative remapping, convergence checks and independent timings. Vertical jets and overturning rollers still need specialized treatment. |

The equations and tests are independent implementations. Published methods guide the design. The study links to sources without bundling papers, third-party solver code, figures or datasets. Review software, figure and dataset licenses before importing external implementations or benchmark material. The matched baseline directly includes the project's existing portable headers.

## Storage experiment

Use metres, seconds and cubic metres. Each station represents a rectangle of width B and length Δx with bed elevation z, water depth h, roughness n in s/m^(1/3), stage η = z + h, area A = Bh and hydraulic radius R = A/(B + 2h). The depth in Froude number is hydraulic depth A/B. The Manning rating uses `K = A R^(2/3)/n` and `Q = K sign(S) sqrt(|S|)`. For positive slope and supply, invert on 0 to 100 m. The steady backwater control marches upstream using `dh/dx = (S0 − Q|Q|/K²)/(1 − Fr²)` and excludes the near-critical branch.

The transient experiment stores h at centres and signed Q at shared faces. Use the smaller adjacent width and mean water depth reconstructed over the higher bed at each face. For a positive-downstream coordinate the proposed face update is

```
Qnew = (Qold + Δt g A (ηleft − ηright)/Δx)
       / (1 + Δt g n² |Qold|/(A R^(4/3)))
ΔV = Δt (Qleft − Qright + lateral + effectiveRain B Δx)
```

The local term retains temporal momentum. Convective acceleration, nonhydrostatic jets and explicit contraction losses remain absent. Effective rain is a supplied net rate in m/s over the rectangular footprint. The lateral term includes tributaries, springs and withdrawals in m³/s. It must exclude any runoff already represented by the rain term. The specified upstream Q enters once. Optional tail stage is supplied at a ghost station one full spacing beyond the final centre, with the same bed as the last physical cell. Missing stage closes that boundary.

Each substep is bounded by the time left to the control event, 0.5 s and a wave-plus-advection Courant estimate of 0.35. A donor scale limits the sum of outward fluxes and withdrawals to available storage. A limited face transfer updates both neighbours equally and oppositely. The budget compares the change in storage with the integral of actual signed boundary and lateral inputs. The limiter leaves a relative roundoff margin of 1e-12 in an emptied cell. A fixed-flow requirement at every section would preclude the measured temporary storage. A face whose flow reverses automatically swaps donors. The diagnostic maximum Froude estimate uses adjacent face magnitudes and cell area at substep start. It is approximate, especially at width jumps.

## Incoming bend momentum

The second experiment isolates distribution under fixed positive net Q. It uses 48 strips across each synthetic section with seed 1166, 0.4 m station spacing, nominal width 3.2 m and bed-derived water depth `0.38 (1 − 0.45 η²)` for normalized lateral coordinate η. A submerged bar reduces depth by up to 0.25 m and raises roughness by up to 0.02. The synthetic run uses grade 0.012, left then right curvature ±0.13 rad/m, and a common target of 0.68 m³/s. The same forcing applies in all three rows.

1. The production strip control calls [ChannelFlow](../../Source/UnwrittenLands/CoastCurrent.h) and [Discharge::Section](../../Source/UnwrittenLands/CoastDischarge.h), including the 1.975 m/s fitted vector ceiling. It uses synthetic input directly. The complete island path, bottleneck selection, rock solver, runoff and mesh encoding are outside this comparison.
2. A local alternative weights those signed velocities with relative strip conveyance `(h/meanDepth)^(2/3) × meanRoughness/n`. Dry strips lose velocity. The weight can duplicate some existing depth response, so it is evaluated separately.
3. The history experiment advances the incoming positive momentum centroid and heading into the next tangent frame. The relative angle subtracts the turn over the station interval. Extrapolate centroid position using that angle, then relax the influence of a displaced Gaussian core. The candidate retention `exp(−Δs [sqrt(g h)/(B U) + g n²/R^(4/3)])` combines an estimated cross-channel wave travel time and a friction decay time. Wider, faster sections retain more direction. The ±0.7 rad heading bound, ±0.48 width centroid bound and Gaussian shape are uncalibrated modelling choices. These values prescribe no universal lag distance.

Both candidate rows apply one positive normalization to both velocity components so the depth-weighted signed integral returns the target Q. Negative strips remain negative and count against the integral. Only positive downstream momentum contributes to the incoming centroid, weighted by `h u²`; the lateral direction uses `atan2(Σ h u v, Σ h u²)` over those same strips. The model inherits the production return pockets. It cannot establish their physical onset, shedding period or actual circulation. Individual candidate speeds are intentionally reported without enforcing the production codec. A candidate outside the codec range is unfit for direct integration. The transient and strip studies are separate controlled experiments. Transient reverse Q needs a reversed sweep or a different closure before coupling.

## Measured standalone results

**PASS, 2026-12-17.** The lead's CPU run produced `Local/Reach078.txt` and `Local/Reach078.svg`. The SVG parsed as XML and contained the three labelled comparison rows. No native-rendering test is implied. The stdout receipt reports numerical behaviour without a source hash, timings or build flags.

* At 0.56 m³/s in a 2.4 m wide channel on a 0.001 slope, increasing n from 0.035 to 0.055 raised normal depth from 0.511580 to 0.699498 m. The steady profile marched 100 m upstream from a tail depth 0.18 m above normal, reaching 0.637727 m. The staggered uniform equilibrium remained within 1.44 × 10⁻¹⁵ m in depth and 4.33 × 10⁻¹⁵ m³/s in Q over 60 s. This equilibrium includes the documented half-bed-step correction.
* At 24 s with the same 0.33 m³/s supply, upstream stage was 0.509364 m in the uniform control, 0.522105 m at the restriction and 0.496078 m at the pool. Flow through the throat was 0.293386 m³/s. The stage response appeared before appreciable water reached the downstream outlet. The restriction did not change the supplied hydrograph.
* Raising tail stage generated −0.287737 m³/s at the outlet after 10 s. Adaptive stepping and forced 30 Hz delivery differed by 1.721 mm in mean depth and 0.0347172 m³ in stored volume. Each run balanced its own signed flux. Their different numerical boundary transfers matter for synchronization. An authoritative simulation clock should be independent of client frame cadence.
* Rain plus lateral exchanges added 0.757200 m³ in 15 s. Two withdrawals exhausted the available 0.080000 m³ with two donor limits. Across the transient fixtures, the largest absolute budget error was 2.04 × 10⁻¹⁴ m³ and the largest reported early-step Froude estimate was 0.2349.
* Changing only the entering position and heading of a straight section moved the fastest strip from −0.3000 to +0.3000 m. Positive momentum centroids moved from −0.1988 to +0.1988 m. Across all 480 history profiles the largest net Q error was 6.66 × 10⁻¹⁶ m³/s.

The table compares the momentum-carrying profile with the depth-weighted local profile. Shift is the largest lateral change of fastest strip. The opposite count requires a sign change and a history peak more than 0.08 m off centre. Mean reverse Q is the station average of the sum over negative strips only.

| Geometry | Peak vector magnitude (m/s) | Max shift (m) | Opposite out of 80 | Mean reverse Q (m³/s) |
|---|---:|---:|---:|---:|
| Straight | 1.1925 | 0.0000 | 0 | 0 |
| Single left | 1.2072 | 0.9333 | 7 | −0.000973 |
| Opposing turns | 1.2078 | 0.9333 | 14 | −0.001901 |
| S-bend with bar | 1.9680 | 1.0667 | 7 | −0.002332 |
| Narrow exit | 1.9067 | 0.0000 | 0 | 0 |
| Broad pool | 1.1925 | 1.2400 | 0 | −0.001514 |

The broad pool has the greatest jump in the fastest-strip statistic even though the peak never changed sides under the stated criterion. Track the continuous momentum centroid alongside that discrete peak in future comparisons. The bar's 1.9680 m/s leaves only 0.0070 m/s below the production fitted ceiling. These six synthetic cases cannot establish safe velocity-encoding headroom under real island geometry, runoff and obstacles.

## Checks and decision gates

The suite compares normal depth, roughness, a 100 m steady backwater profile, uniform-flow preservation, a transient pulse through a restriction and pool, rising tailwater, two time partitions, rain and lateral terms, and a dry withdrawal. It also compares identical straight sections with opposite incoming vectors, then straight, single-bend, opposing-bend, bar, narrow-exit and broad-pool profiles. A peak changing sides establishes sensitivity, without proving which prediction is correct. A complete validation still needs simultaneous section surveys, arrival-time errors, independent downstream controls, convergence under finer station spacing, matched CPU timings and cross-resolution exchange. The current studies do not establish rendered fidelity, multiplayer agreement or long-session stability.
