# Confluence C3 | Local shallow-water experiment

**Scope.** [Patch.h](../../Tests/Confluence/Patch.h) and [Patch.cpp](../../Tests/Confluence/Patch.cpp) form a standalone CPU laboratory. The game, world recipes, saves, water queries, velocity codec and rendering remain unchanged. This experiment asks whether a limited region can accumulate water, reverse flow and carry momentum around a blockage while balancing its volume. The [river study](RIVER-PHYSICS.md) explains why those responses matter. Production use remains unqualified.

## Reproduce

Compile the single translation unit with C++20 and exceptions enabled. For example, from an MSVC developer shell at the repository root, with an existing scratch directory under `Local` and after storage admission, use

```powershell
cl /nologo /std:c++20 /EHsc /O2 /W4 Tests\Confluence\Patch.cpp /FoLocal\ConfluencePatch.obj /FeLocal\ConfluencePatch.exe
if ($LASTEXITCODE -eq 0) { & .\Local\ConfluencePatch.exe }
```

The program exits nonzero on a failed check even in optimized builds. It reports cumulative simulated seconds, step count, maximum directional Courant number, storage, signed boundary exchange and per-interval volume residual. Save the actual stdout, compiler flags, revision and wall-clock conditions with any qualification claim. There is no dependency on Unreal, an asset, a character, a camera, a frame rate or a random seed.

## Physical and numerical contract

The horizontal axes point downstream and left. Bed elevation increases upward. Square cells of side `Dx` in metres hold bed elevation, Manning roughness in s/m^(1/3), a fixed solid mask and the depth-averaged shallow-water state `(h, hu, hv)` in m and m²/s. Surface stage is bed plus depth. Pressure per unit density integrates to `P(h) = g h² / 2`, with `g = 9.81 m/s²`. The solver carries both horizontal momentum components through every step. It supplies no separate foam velocity, wave phase, orbital motion, turbulence or aeration measurement.

1. **Balance.** At each face raise both bed references to the higher bed, truncate the reconstructed columns at zero and retain velocities. Compute one local Lax–Friedrichs (Rusanov) flux in the face frame with signal bound `max(|u_normal| + sqrt(g h))` across the reconstructed pair. Both cells use the same mass and tangential flux. The normal momentum update subtracts each side's reconstructed pressure from the common momentum flux. This is [Audusse et al. hydrostatic reconstruction](https://publications.pik-potsdam.de/pubman/faces/ViewItemOverviewPage.jsp?itemId=item_12221_1) expressed relative to each cell's own pressure, which cancels between its opposite faces. At rest equal reconstructed depths produce zero net force, including a dry bank higher than both water columns.
2. **Positive depth.** Each call advances one explicit substep by at most `0.20 Dx / maxSignal`, including open boundary states, truncated at the requested event time. At zero signal it may consume the whole interval. The outward contribution of one Rusanov face is bounded by the original cell depth times the signal bound. Four faces therefore export at most 0.8 of that depth per step. Walls export nothing and prescribed upstream supply only adds water. A negative depth or nonfinite conserved state rejects the substep before committing it. No volume correction or depth clipping follows the update. Momentum is zeroed in films at or below 0.1 micrometre, while their volume stays on the books.
3. **Drag.** After transport divide both momentum components by `1 + dt g n² |U| / h^(4/3)` using the transported velocity magnitude. This local semi-implicit Manning treatment dissipates speed without reversing the vector. See [Delestre et al., FullSWOF, §§4.2–4.3](https://arxiv.org/pdf/1401.4125). Time and space are first order. Numerical diffusion broadens shocks and weakens eddies. Where a face bed step approaches the shallower water column, flag the reach for resolution study before trusting computed depths. [Delestre et al. demonstrate a slope bias](https://arxiv.org/abs/1206.4986) in hydrostatic reconstruction on coarse steep beds.
4. **Exchange.** Positive supply imposes uniform unit discharge `Q / width` and zero tangential momentum at the upstream edge. Supply zero closes that edge. A prescribed feed depth supports supercritical tests. Otherwise the momentum flux uses the greater of local and critical depth. The optional downstream stage constructs one ghost state from stage minus bed, retaining interior velocity. Signed flux may reverse. Omitted stage means a closed end. These are laboratory forcing conditions with possible reflections. Require characteristic boundary treatment and a dry-inlet policy before operational coupling. Backflow at the upstream edge is outside this setup.
5. **Obstacles and gate.** Solid cells remain dry with reflected normal velocity at adjacent fluid faces. A control at one interior column blends the open flux with independently mirrored wall fluxes in proportion to open width. The same signed water transfer debits one side and credits the other. The opening parameter describes an idealized permeable width. A calibrated vertical sluice, overtopping and pressurized pipe flows need separate closure laws. Bed elevations can describe submerged features. The solid mask cannot move while storing water.

## Verification targets

Each interval checks `abs(Δstorage − signed boundary exchange) < 1e-10 × max(1 m³, initial storage)`. Gate transfer is an internal diagnostic and never contributes a second time to boundary exchange. A 10,000-step limit per interval detects stalled progress. These thresholds are laboratory acceptance criteria.

| Fixture | Independent check and purpose |
|---|---|
| Lake over uneven bed, 32 × 12 | Wet surface remains at 0.6 m, dry high ground remains dry. Maximum depth change below 1e-11 m and speed below 1e-10 m/s after one second. |
| Dry dam break, 200 × 2 | A 0.4 m reservoir spreads for 0.8 s before the front reaches the boundary. Compare cell centres with [Ritter's fan in SWASHES](https://www.idpoisson.fr/lucas/wp-content/uploads/sites/33/2018/12/DeLuKsDaLaVoJaCo13-IJNMF-complements.pdf#page=20). Mean absolute depth error below 0.015 m over the transect and speed error below 0.15 m/s in the fan interior. |
| Barrier, 40 × 4 | Feed 0.10 m³/s for 2 s behind a closed gate, verify upstream head rise and unchanged downstream stage. Change supply to 0.04 m³/s at 30% opening, then zero at full opening. Compare measured downstream volume gain with integrated transfer. |
| Stage reversal, 10 × 3 | Raise water from a dry outlet to 0.08 m tail stage, ebb to zero for 20 s and rewet at 0.04 m. Check upstream propagation and drainage below 2 mm at the last cell. A residual film is allowed. |
| Emergent block, 48 × 16 | Flow over a rough floor must build upstream head, keep the block dry and generate oppositely signed symmetric transverse currents around it. This checks deflection, leaving wake timing and vortex strength open. |
| Hydraulic jump, 120 × 3 | Initialize conjugate depths for a rectangular channel. Equating momentum flux `q²/h + P(h)` on both sides gives `h2/h1 = (sqrt(1+8 Fr1²)−1)/2`. For `h1=0.1 m` and `Fr1=2`, require the subcritical crossing within four cells of the initial jump and mean depth error below 1 cm after 1 s. This tests preservation of a transition, without claiming to resolve a roller. |
| Submerged bar, 32 × 4 | Advance a stage pulse over a 45 mm raised rough bed for 1 s in 30 and 120 equal delivery intervals. Require downstream response and mean absolute transect differences below 5 mm depth and 0.03 m/s speed. These are two time-partition tests, leaving rendered frame pacing and long-run agreement open. |

## Recorded C3 CPU run

**PASS, seven synthetic fixtures.** The lead's 2026-12-17 standalone run in `Local/Patch078.txt` recorded a maximum directional CFL of 0.200000. The largest absolute interval volume residual was 5.97 × 10⁻¹⁴ m³ in the obstacle case. The measured layout used 48 bytes per cell and 24 bytes per scratch state. The receipt has no timing, compiler flags or source hash, so it does not qualify production performance or identify a shipped binary.

| Fixture | Observed result |
|---|---|
| Lake | Zero measured depth error, maximum speed 5.67 × 10⁻¹⁶ m/s |
| Ritter | Mean absolute depth error 4.294 mm and interior speed error 0.115973 m/s |
| Gate | 0.200000 m³ added while closed, 0.008822 m³ transferred during partial opening, 0.051007 m³ transferred overall |
| Stage | 0.046214004 m³ at high stage, 0.000231662 m³ after ebb and 0.009334408 m³ after rewetting |
| Block | Bow and lee depths 0.3571 and 0.2499 m, respective right and left lateral velocities −0.2408 and +0.2408 m/s |
| Jump | First subcritical cell 60 of 120, mean absolute depth error 3.047 mm, conjugate depth 0.237228 m |
| Bar | 118 and 120 substeps for 30 and 120 delivery intervals. Mean absolute differences 0.169 mm depth and 0.000820 m/s speed |

## Coupling proposal and cost

A patch would temporarily own a precisely delineated subset of a server reach. Transfer cross-section storage and signed momentum into its cells at a common simulation time. Solve for a common wet stage against actual fine bed elevations to match each transferred volume. Preserve overlap cells during migration and return vacated cells by area-weighted restriction. Initialize new cells only from debited coarse storage. At deactivation add the exact final inventory and integrated momentum back once. Any unresolved velocity variance is a dissipation term to measure. Reject activation if the fine geometry and transferred inventory cannot be reconciled. Cosmetic visibility must never gate these exchanges.

Each shared edge needs a single signed, time-integrated face transfer. Reconcile fine substeps to the coarse step using the sum of their actual transfers in place of a provisional coarse flux. The reach loses exactly what the patch gains. The present uniform inlet makes its transfer known from Q and elapsed time. The downstream transfer equals that inlet volume minus the measured change in `Ledger.Net`. No production handshake exists yet. A future multiport version should expose a per-edge register and derive net exchange from it. Split steps at control changes, synchronize to authoritative time and retain any unsimulated time debt when the work budget expires.

The dense lab grid is limited to 256 × 128 cells. The two allocated arrays hold one cell and one scratch state per site, typically 72 bytes together, about 2.25 MiB at maximum before container overhead. Work scales with faces and substeps. At constant domain and wave speed, halving spacing roughly quadruples cells and doubles steps per simulated second. No allocation is required in a valid substep. This is a work estimate. Native CPU time, GPU time, frame percentiles, migration latency and memory peaks require measurement.

For sparse regions, compare compact wet tiles plus one wettable neighbour ring against the dense reference. Include incoming sources and rising-stage boundaries in activation even when dry. Exchange one ghost layer per first-order substep and reconcile shared face fluxes exactly once. Test moving tiles across a gate, late joins, different client cameras, 30/60/120 Hz delivery schedules, and long wet/dry cycles before promotion. A candidate GPU path should batch enough tiles to amortize dispatch, use face buffers and an on-device CFL reduction, and keep visual state resident. Compare equal geometry, precision, controls and time horizons against the CPU residuals and profiles. No synchronous gameplay readback. Server gameplay continues from its CPU authority until an asynchronous alternative can meet the same timing and agreement requirements.

## Alternatives and rights

| Technique | Application, complexity and qualification |
|---|---|
| [Chentanez and Müller, 2010](https://matthias-research.github.io/pages/publications/hfFluid.pdf) | Their staggered height field and local detail particles offer an economical approach to spray, foam and breaking crests. Grid plus active particles scales more gently than a full 3D volume. Integration needs surface classification, pooling, collision and handoff. The paper reports volume loss during coupling and overshoot reduction. Start with cosmetic particles and compare tracked foam paths, crest location, allocations and conservation under repeated impacts before considering physical mass exchange. |
| [Chentanez and Müller, 2011](https://matthias-research.github.io/pages/publications/tallCells.pdf) | A thin band of cubic surface cells above tall depth cells can depict a plunging pool with vertical motion. Cost includes surface layers, particles and iterative multigrid pressure projection. Hybrid topology, changing layer heights and GPU synchronization make integration substantial. Their divergence approximation permits water gain. Compare drift, pressure residuals, surface shape and worst GPU frames against a cheaper coherent falling sheet with bounded spray. Keep this option local to cases where a single-valued hydrostatic surface fails, including overturning breakers and strong vertical circulation. |
| Hydrostatic finite volume, semi-implicit drag and analytic references above | Low dependency cost for a CPU oracle. Coupling, interface conservation and convergence on steep beds carry most of the integration risk. Compare with refined grids and independently gauged flumes before adopting derived currents. A reach calculation may remain cheaper for uniform straight channels. |

This lab implements equations independently. No external source, paper figures, example data, binaries or NVIDIA assets are bundled. The cited publications are research references. Check publisher permissions, software licenses and redistribution terms separately before importing any implementations, figures or datasets. The [FullSWOF project](https://www.idpoisson.fr/fullswof/) is a separate research package and is not a game dependency.
