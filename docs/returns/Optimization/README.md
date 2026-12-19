# The Living Horizon · engineering returns

## 093 · Perceptible performance

[Packaged Windward reference and measurements](O11-Play093.md) covers uncapped rendering, frame tails, startup and the terrain experiment. The route and pressure tools are isolated. A measured change in ordinary Play still needs a paired candidate.

Base `3bee5ce`, Windward v7. Optimization lead owns packaged capture, route validation and handoff in Qualification. For the same 093 route, Observatory owns `Tools/Performance/Qualification/FrameTails.py` and its test. Fidelity examined the real cameras and controls. The adaptive investigation checked pipeline pressure and owns any proposed terrain work in `Tools/Performance/Perception/IslandWork*.py`. The shared route starts at Windward spawn, walks, turns through 360°, sprints out and returns, with separate image and timing passes. Core retains gameplay and package ownership.

**075 · O11.2 and O11.8.** [Screen bounds and authority](O11-Screen.md) `82c027b` passed both pixel-domain checks on 1,085,800 synthetic point samples and 63,504 synthetic interest decisions. Live costs, visible equivalence and replication remain **NOT RUN**.

**072 · O11.4, O11.5 and O11.9.** The [indirect and occlusion fixtures](O11-Indirect.md) `ccfd663` passed with no sampled false hints. [Warm bytes](O11-WarmBytes.md) `dcad092` reduced modeled matches from 81 to 77 with variable sizes and to nine with half the cap. No production culling or reuse is enabled. Live effects remain **NOT RUN**.

Optimization owns only the new roots below. The campaign began on `codex/optimization-observatory` from `3ff8de637daa0b5d6be405aeb8d6c67054eacf55`. The design contract is [PR 6](https://github.com/Kgray44/The-Unwritten-Lands/pull/6) at `5a6ad3d`. Source-only checkout, no heavy window claimed. Core owns integration, the shared lease, all gameplay changes and publication. No default behavior change.

| Mission | Exclusive paths under Source/UnwrittenLands/Performance and Tools/Performance | Assignment |
|---|---|---|
| O00 Performance Observatory | Observatory/ | Native collector and replay tests |
| O01 Canopy | Canopy/ | Fir and shadow analysis |
| O02 Living Horizon | Streaming/, Meadow/ | Lead, chunk scheduling, seams and seed reuse |
| O03 Atmosphere | Atmosphere/ | Lead, light motion and pass costs |
| O04 Ocean | Ocean/ | Lead, coastal geometry and queries |
| O05 Environmental Motion | Motion/ | Lead, clock and sampling |
| O06 Resource Governor | Governor/ | Advisory pressure and contention checks |
| O07 Character and Interface | Experience/ | Lead, track cost evidence |
| O08 Adaptive Fidelity | Fidelity/ | Lead, local policy only |
| O09 Seamless Arrival | Arrival/ | Lead, readiness and hitch evidence |
| O10 Qualification | Qualification/, Meadow/Audit and Meadow/Route | Lead, route matrix, UE CSV metrics and comparisons |
| [O11 The Living Lens](O11.md) | Perception/ | Lead, world demand, O00 diagnostics and O10 P01–P16 qualification |

Each assignment includes its own Oxx.md here. PRs and records carry candidate revisions. No agent may change shared source, configuration, assets, tools, launcher or worker. Wayfinder owns settings, Embodiment owns the character and Fidelity reviews appearance.

## 083 · O11 meadow and Windward v7

[Camera columns and the paired observer](O11-083.md) · `5cb6df7`. Two dry PIE logs agree on 81 populated arrivals. Sixteen retained tiles could matter again after one camera change. The replay advances the last candidate by six simulation ticks at a 2 m margin with zero work saved. Live collection and visual acceptance remain **NOT RUN**.

## 080 · O11 camera return

[Terrain compatibility](O11-080.md#compatibility-with-the-new-bed-inputs) · `55ad079` and `59a5984`. **PASS** for 466 current and 124 historical tests plus four direct source checks on both reviewed combinations with [#43](https://github.com/Kgray44/The-Unwritten-Lands/pull/43) `9f2fef9`. No change to the recipe 5 restriction on the standalone study. Live qualification remains **NOT RUN**.

[Measured meadow re-entry and the optional cut experiment](O11-080.md) · `51ae5b4`, `8afd943`, `9795950` on `f6857b0`. Three separate closed PIE routes regenerated the same 48 populated keys and 4,295 plants after returning to the ford. The last generation landed 110–116 simulation ticks after the camera command. **PASS** for the bounded native replay, stage cadence repair and populated-key checks. The separate game-thread scheduling proposal remains off. **NOT RUN** for live gains, first visibility, exact transform re-entry, memory, multiplayer qualification or packaging.

## 17 December · first returns

Core merged PR 6 and granted the primary optimization lease role at `68ef625`. The first return incorporates the creek source at `de7674e`. Three parallel agents implemented O00, O01 and O06 while the lead handled O10 and the coastal clock. Follow-up assignments cover O02, O01 bank exclusions and O08. No work is implied by a slot alone.

| Record | Candidate | Verified scope | Remaining integration |
|---|---|---|---|
| [O00](O00.md) | `d8b79cf` | PASS native replay and SDK syntax | Core session, I01 sampling and overhead |
| [O01](O01.md) | `6adeae5` | PASS historical detector, FAIL historical overflow | B04 stress and soak |
| [O06](O06.md) | `76dc6bd` | PASS passive inventory and simulated handoff | Core review of unapplied lease patch |
| [O10](O10.md) | `7039fc3` | PASS fixture checks and archive replay | Controlled native baseline |
| [O05](https://github.com/Kgray44/The-Unwritten-Lands/pull/7) | `479131a` on `codex/optimization-coast` | FAIL current decay, PASS candidate math | Core and Fidelity to check the visible rate |

**NOT RUN** for integrated runtime, live contention and matched GPU tests. The player, resident editor and current Core work take precedence. Use only the primary shared lease with role `optimization` in approved quiet windows. Exit 75 defers. No additional build worker or slot, settings, binary, save or world identity edits. ReserveGuard preflights bound this work per volume. The guard cannot enforce other processes, cloud work or applications that never loaded the rule. No owner acceptance inferred.

## Second return · isolated trials

`codex/optimization-trials` builds on [PR 8](https://github.com/Kgray44/The-Unwritten-Lands/pull/8) at `0c64481` with production reference `de7674e`. Optimization lead owns O03 and O04. The three agents returned O01 bank and O09, O02, and O08 and O07 respectively. These are completed assignments. O05 remains a separate [clock return](https://github.com/Kgray44/The-Unwritten-Lands/blob/codex/optimization-coast/docs/returns/Optimization/O05.md).

| Record | Candidate | Actual evidence | Recommendation for Core |
|---|---|---|---|
| [O01 bank](O01-Bank.md) | `bf1e874` | PASS 351,863 decisions across 25 recipes | Try the opt-in broad phase first, check transforms and total build |
| [O02](O02.md) | `637e443`, `bd417db` | PASS legacy and current lattice, scheduling and seams | Keep full-island seam reuse separate from early blocks |
| [O02 creek](O02.md#033-creek-vertex-trial--78747a6) | `78747a6` | PASS 855,789 exact vertices, 12.7–16.4% shorter median vertex pass | Test whole B11 separately from the kernel |
| [O03](O03.md) | `41cb94a` | PASS direction replay, visible stepping risk | Keep existing lighting, compare transition traces |
| [O04](O04.md) | `13605fa`, `066c91a` | PASS coefficient replay, FAIL equivalent-detail geometry | Test only the coefficient proposal, keep geometry |
| [O07](O07.md) | `ce1ad86` | PASS menu replay, mixed timing results | Retain I01 ticker work, measure after integration |
| [O08](O08.md) | `313964b` | PASS advisory fixtures, no applied quality changes | Keep fixed benchmarks and settings locks |
| [O09](O09.md) | `5d430f7`, `0c02f13`, `2998bce` | PASS 030–034 log replay, recurring PSO misses | Trace the shutdown interval and verify stable cache contents |
| [O10](O10.md) | `699865c` | PASS seven ID-matched editor captures and hitch context | Trace the 033 cluster on a fixed route before attribution |

**NOT RUN** for production gains, fresh GPU timings or package acceptance. During this return the local 033 work introduced an estuary. Repeat O04's B06 contact checks at the outlet using both original ocean and carved bed depth. Core's new creek bounds in floor queries are independent of the O01 fir placement loop. Use the actual revision and asset identity on every run.

## 034 · Core adoption and follow-up

Core [33f2cfb](https://github.com/Kgray44/The-Unwritten-Lands/commit/33f2cfb37a1935202a13b0688bb2b5bab5ca6d25) selected the O00 headers, the O06 player handoff and [O05 elapsed clock](https://github.com/Kgray44/The-Unwritten-Lands/pull/7). Avoid reapplying the 032 lease and clock proposals. The closed offscreen 034 Observer log confirms 512 retained intervals. **NOT RUN** for real contention, interactive developer UI, matched overhead and long-duration stability.

[PR 9](https://github.com/Kgray44/The-Unwritten-Lands/pull/9) remains stacked on PR 8. The O01 shadow and fir proposals, O02 creek diff and O04 wave basis all passed applicability checks on the newer Core source. [PR 10](https://github.com/Kgray44/The-Unwritten-Lands/pull/10) independently builds on 034. Optimization owns its [O00 unit timing trial](https://github.com/Kgray44/The-Unwritten-Lands/blob/codex/optimization-units/docs/returns/Optimization/O00-Units.md), `0a44b35` on `codex/optimization-units`. **PASS** for portable tests, patch check and module syntax. **NOT RUN** for live unit collection. The 034 Observer session predates this trial.

**PASS** for the recession-rate check on Core's closed 034 Elapsed30 and Elapsed60 PIE logs, 0.8022 and 0.8000 cm per game second over 12.049 and 12.006 seconds. Base30 and Base60 measured 0.3098 and 0.1787. All four crested at 78.96 cm. **FAIL** for the earlier Control30 harness, which sampled before the sea blend settled. These screenshot runs measure a material parameter. Keep them out of frame comparisons. Visual acceptance, variable-step play and matched native engine overhead remain open.

## 036 and 037 · B05 turns and paired hitches

Optimization delivered [PR 11](https://github.com/Kgray44/The-Unwritten-Lands/pull/11) at `fd3edcb` on `codex/optimization-meadow` using Windward 034 `33f2cfb` for the common route. Core advanced through 035 and 036 `ddfbcc0` during the pass. The review diff dry-applied to all three. No shared code applied, no package operation and no changes to the owner session. The three agents returned detached seed sampling, the visual checks and log/route validation. The lead returned the scheduler, pool, integration diff and combined verification. The separate assignments finished.

| Mission and owner | Candidate | Result | Next action |
|---|---|---|---|
| [O01 firs](https://github.com/Kgray44/The-Unwritten-Lands/blob/fd3edcbf46b3ea57523ec6f81c9702bea941b5c8/docs/returns/Optimization/O01-Tiers.md) · Canopy | `f71e5b5` | PASS 7,342 fir count, FAIL 440-triangle silhouette criterion | Retain Nanite, compare fallback in motion |
| [O01 sectors](https://github.com/Kgray44/The-Unwritten-Lands/blob/fd3edcbf46b3ea57523ec6f81c9702bea941b5c8/docs/returns/Optimization/O01-MeadowCoverage.md) · Canopy | `a1dacb3` | FAIL equivalent coverage, 95 → 118 affected views at 62 m in the expensive case | Check occupied grass through turns with Fidelity |
| [O02 submissions](https://github.com/Kgray44/The-Unwritten-Lands/blob/fd3edcbf46b3ea57523ec6f81c9702bea941b5c8/docs/returns/Optimization/O02-Meadow.md) · lead | `ea493c0`, `26182db` | PASS 26 → 4 peak removals, FAIL universal time guarantee in simulation | Try diagnostics first, keep scheduler off |
| [O02 preparation](https://github.com/Kgray44/The-Unwritten-Lands/blob/fd3edcbf46b3ea57523ec6f81c9702bea941b5c8/docs/returns/Optimization/O02-SeedStage.md) · detached sampling | `cb6b026`, `41e9331` | PASS 6,530 ordered seeds from 233 jobs | Validate final transforms and copy cost |
| [O02 reuse](https://github.com/Kgray44/The-Unwritten-Lands/blob/fd3edcbf46b3ea57523ec6f81c9702bea941b5c8/docs/returns/Optimization/O02-SeedReuse.md) · lead | `41e9331` | PASS 110 comparisons, 518/670 hits at cover 2.35 in 1,045,872 bytes, zero hits straight | Measure map cover and single-pass costs before adoption |
| [O10 audit](https://github.com/Kgray44/The-Unwritten-Lands/blob/fd3edcbf46b3ea57523ec6f81c9702bea941b5c8/docs/returns/Optimization/O10-Meadow.md) and [input](https://github.com/Kgray44/The-Unwritten-Lands/blob/fd3edcbf46b3ea57523ec6f81c9702bea941b5c8/docs/returns/Optimization/O10-Route.md) · qualification | `bfa20a9`, `d43b998`, `fd3edcb` | PASS 24 tests across B05 and canopy, 033–036 logs contained no work samples | Core-only measured sprint and matched control |

On `codex/optimization-trials`, [O10](O10.md) `3ee7d37` now groups slow intervals and checks adjacent signals. **PASS** for 11 closed paired captures. The 036 sprint contained 12 slow intervals in two groups. Investigate end-physics waits and host scheduling. [O00 and O07](O07.md) `6939ab8` and `fa7cd5e` validate nine meter-cost windows. The 037 offscreen control review included screenshots and was excluded. The separate 037-Cost run retained 1,620 ticker deltas with no intervals above 33.3 ms. The median chart minus off p95 difference was +0.286 ms. **NOT RUN** for a quiet overhead series or independent multiplayer endpoints. All 55 Python tests in the trials roots passed after fixing two direct-script imports in `68b064f`.

The [seed reuse pilot](O02.md#re-entry-cpu-diagnostic--pr-11-at-fd3edcb) `f5f19a4` saved at most 8.91 ms of median preparation time across an entire synthetic minute. No consistent gain straight ahead. The concurrent compiler and resident editor limit the timing evidence. Prioritize HISM submission and retirement measurements before enabling reuse.

The primary working copy during 037 matched the combined [O02 creek proposal](O02.md#037-working-source-check). Treat working files and the closed 037-Pair log as provisional evidence. Do not reapply the creek edit to identical source. No supported FPS delta. Roll back offline readers by omitting their commits and leave all live behavior with Core. Guard checks bound owned local work only. They cannot stop external applications, cloud work or processes that never loaded the reserve instruction.

## 037–038 · Windward motion and memory pressure

Core integrated the exact O02 creek proposal in [037](https://github.com/Kgray44/The-Unwritten-Lands/commit/a7b1574c59c4d93482b8d65da55e9fae3a886f62). The new [038](https://github.com/Kgray44/The-Unwritten-Lands/commit/8f5d1771762353aff6ad8fc33b6c2d6b95a82604) changes shingle placement. The optimization checkout remains separate. The motion, canopy and qualification agents completed their first assignments against the common 036–037 inputs. On the next round they returned the motion reader, a review of UE mesh behavior and the capacity archive analysis. The lead delivered the coordinate and capacity probes, compatibility checks, budget replay and verification.

| Mission | Candidate | Evidence | Next decision |
|---|---|---|---|
| [O01 and O03](O01-Passes.md) | `4b8ee17`, `80019a0` | PASS 13 archived profiles including historical Five Faces. 038-Pair p95 ShadowDepths 4.856 ms and NaniteVisBuffer 2.045 ms | VSM occupancy remains unknown. Obtain current moonlit canopy and B04 soak evidence |
| [O02](O02.md#core-037-integration) | `78747a6` → `a7b1574` | PASS source match and Core creek checks | Measure end-to-end generation separately |
| [O05](O05.md) and [PR 12](https://github.com/Kgray44/The-Unwritten-Lands/pull/12) | `4284700` | PASS 20 tests, 72,835,200 axes per mode, 30,596 capacity cases, UE header syntax for combined motion and capacity. FAIL zero additional rebuilds on growth | Measure actual B07 submissions, hitch risk and appearance before any default change |
| [O06](O06.md#budget-threshold-replay--036038) | `80019a0` | PASS four pressure replays. FAIL warning discrimination. Four raw critical rows become 470 advisory critical rows in 037-Wake | Keep the policy offline. Validate against longer budget and allocation traces |
| [O10 wake](O10-Wake.md) and [038 pair](O10.md#windward-037038-follow-up) | `805a5be`, `80019a0` | PASS three actual step windows. 038 paired PIE retained 649 intervals, p95 20.870 ms, maximum 24.946 ms | Single-process observations only. Keep B06 and independent B13 open |

**PASS** for 68 trials tests with separate direct-script checks. **NOT RUN** for a new instrumented runtime, paired native comparison, linked motion build or visual acceptance. The passive advisory deferred with an active game and shared resources. The lead launched no Unreal renderer and acquired no heavy lease. No packager, map, production settings or gameplay changes. Omit the offline readers and proposals for rollback. Guard coverage is limited to participating local work and cannot stop external apps, cloud tasks or processes that never loaded the rule.

## 039–040 · Creek, rain and the first Tempest sprint

Optimization lead on `codex/optimization-trials`, `codex/optimization-channel` and `codex/optimization-motion`. Shared reference [040](https://github.com/Kgray44/The-Unwritten-Lands/commit/10c40719c39c91f851951c7f380f94e33bfdbaf3). The scoped reviews returned node reuse, fidelity constraints and build-clock evidence, then the paired timing, memory and cloud analysis. Core owns integration and all playable builds.

| Mission | Evidence | Decision |
|---|---|---|
| O02, O04 and B11 · [PR 13](https://github.com/Kgray44/The-Unwritten-Lands/pull/13) [evidence](https://github.com/Kgray44/The-Unwritten-Lands/blob/cb89558f1aa0661c76c919109eb31068a7d09b7e/docs/returns/Optimization/O02-Channel.md) `cb89558` | PASS 12 tests, 24 archived build records and 21 detached comparisons. Windward temporary lookups fell 93.75%. The node-only median fell from 90.468 to 60.643 ms with standard containers. FAIL for a reliable water-only CPU saving | Trial node reuse first. Leave water compaction off. Check exact native mesh digests separately from cost |
| [O03 and O10](O03-Opening.md) · `99d8dbc` | PASS ten capture and input matches. FAIL for all first 40 raw frames above 50 ms on the original 039 run. The repeat and 040 did not reproduce it | Retain the entire opening in a matched early GPU and render graph trace. No established cause |
| [O05](O05.md#core-040) · [PR 12](https://github.com/Kgray44/The-Unwritten-Lands/pull/12) `8a53454` | PASS 21 tests and 040 dry application. Ten recent records reported at most 1,250 drops | Keep the new lens behavior. Check growth and retirement under B07 before changing capacity |
| [O09](O09.md#packaged-development-observations-through-039) | PASS four additional packaged Smoke records. Ground mesh occupied 364–427 ms. FAIL 036 for a probe logged one frame after the exit request | Separate ground collision preparation, registration and materials in the next B11 capture. Preserve the exit check |

**PASS** for 72 trials tests. **NOT RUN** for a fresh linked build, native A/B, independent clients or visual acceptance. Player, renderer and compiler activity restricted local checks. No game launch, packaging, shared or binary edits. Omit the separate proposals and readers to roll back. Preserve the creek work already on main. The storage guard protects participating work only. It cannot stop external applications, cloud work or processes that never loaded the rule.

## 041–042 · Integrated node reuse and gameplay hitches

Optimization lead on `codex/optimization-channel` at [1f70082](https://github.com/Kgray44/The-Unwritten-Lands/blob/1f70082e6325f54dd55fb41ef66f0647dfe4b2b2/docs/returns/Optimization/O02-Channel.md#integrated-replay) and `codex/optimization-trials` at `7b9dd0a`. Fidelity and optimization reviewers checked the frozen 041 pair against 040. The qualification reviewer compared the closed Pair and Banks logs. The lead checked the exact source versions, extended both replays and isolated the recorded frame windows.

- **PASS** for [O02](O02.md#core-041-node-reuse). Core integrated node reuse in `3ff4675`. Leave water compaction off. 15 tests, 52 integrated and 21 experimental replay comparisons, and UE header syntax for the separate probe. [Archived B11 results](https://github.com/Kgray44/The-Unwritten-Lands/blob/1f70082e6325f54dd55fb41ef66f0647dfe4b2b2/docs/returns/Optimization/O10-Channel.md#core-041-integration) show 8.50–27.98 ms less in the creek phase. Two total build intervals were longer. Preserve the newer 042 gravel work.
- **PASS** for 75 trials tests, 12 stock paired captures and 33 island builds. **FAIL** for [041 and 042 frame outliers](O03-Opening.md#041-and-042--after-the-sprint). The input and timing evidence does not support a quality change. [O10](O10.md#core-041-and-042) separates the new gravel baseline.
- **NOT RUN** for an independent linked build, new live digests or causal CPU and GPU trace. Other game, editor and compiler activity constrained testing. Core owns all integration, admission and publication. Acquire quiet scheduling and GPU evidence before changing budgets. Omit the readers and probes to roll them back. Follow the 041 rollback separately if needed. No new packages, maps or player settings from this track. The reserve guard covers participating local work only. It cannot stop unrelated applications, cloud tasks or processes that never loaded it.

## 043 · Ground buffers and hitch timing

Optimization lead claims new Ground paths under the performance source and tool roots on `codex/optimization-ground` ([PR 14](https://github.com/Kgray44/The-Unwritten-Lands/pull/14), Core 042 `c8b3ec9`). Rechecked the printed sources on Core 043 `7f974b2`. No shared files, binaries, packaging or settings edits. Fidelity reviewed array lifetimes, materials and seam order. Optimization checked engine physics and supplied independent synthetic layout tests. Qualification supplied the archive reader and reviewed the latest paired intervals. The lead delivered the two independent proposals, replays, diagnostics, validation and reader `674552c` on `codex/optimization-trials`.

| Return | Status and evidence | Next action |
|---|---|---|
| [O02 layout](https://github.com/Kgray44/The-Unwritten-Lands/blob/62660b847cccdb55f2961a75fc6af0efa5c7ff5c/docs/returns/Optimization/O02-Ground.md) `1d6ebb9` | PASS 156 mesh comparisons and 75 synthetic layouts. Windward 326,628 → 263 region probes. 2.97 MiB less intermediate element payload after scratch. Detached ten-pair pilot 50.033 → 38.601 ms median | Verify exact native streams, collision and movement before any default change |
| [O09 staging](https://github.com/Kgray44/The-Unwritten-Lands/blob/62660b847cccdb55f2961a75fc6af0efa5c7ff5c/docs/returns/Optimization/O09-Ground.md) `62660b8` | PASS 90 ocean comparisons and x64 MSVC C++20 syntax for both final generated source files against UE 5.9 Development Editor headers. 2,641,960 bytes of ocean elements deferred | Compare independent clocks and actual peak memory under a quiet lease. Do not add the payload numbers |
| [O10 archive](https://github.com/Kgray44/The-Unwritten-Lands/blob/62660b847cccdb55f2961a75fc6af0efa5c7ff5c/docs/returns/Optimization/O10-Ground.md) `6d9a7fd` → `62660b8` | PASS 15 ground suite tests, 14 closed launches, 32 island builds. 041 packaged section plus material 441.96 ms | Keep stage, layout, cache and movement evidence separate |
| [O03 and O07](O03-Opening.md#043--loam-and-the-paired-stalls) `674552c` | PASS 77 trials tests and 14 paired CSV matches. FAIL pacing on 043 with 19 intervals over 33.3 ms, one on repeat. Duplicate 039 draw column unavailable | Capture scheduler and render fences across the actual controls. Keep the 043 material unchanged |

**NOT RUN** for a new linked module, controlled game timings, visual acceptance or separate client. Active editor, player and compiler use limited local work. All candidate switches default off. Omit the generators, private trials and diagnostics to roll back. Retain Core's previously integrated node walk. The guard covers participating local work and cannot stop external applications, cloud jobs or processes that never loaded it.

## 044–045 · Terrain and the recurring opening stall

Optimization lead on `codex/optimization-trials` and `codex/optimization-terrain-shading`. The new Soil directory under Tools/Performance belongs to O02, O08 and O10. Core remains the integration and packaging owner. Reviewed [045](https://github.com/Kgray44/The-Unwritten-Lands/commit/ba8e2d3756245c277e49ff6e4ed46d0c88309025) after following the 043 Loam and 044 sediment revisions. Visual, optimization and instrumentation subagents returned scoped reviews. No additional renderer, editor, worker or primary edit.

| Return | Status | Next action |
|---|---|---|
| [O02](O02.md#core-045-adoption) · #14 | **PASS** for Core adoption of the 1d6ebb9 layout, 15 reports and matching sampled bed digests. 326,628 → 263 region probes. Separate ocean staging remains a trial | Preserve 044 rollback and measure allocation and native cost on comparable runs |
| [O02 / O08 / O10](https://github.com/Kgray44/The-Unwritten-Lands/blob/2596c21c724c3cf1b707fe15dd4dbc38fe6cf1b4/docs/returns/Optimization/O02-Soil.md) · [#15](https://github.com/Kgray44/The-Unwritten-Lands/pull/15) | **PASS** for 13 offline checks, 303,504 numeric comparisons and two surviving conditional skips per reconstructed graph. Signed zero changed and the nearest path grew. **NOT RUN** for graphics or motion | Keep stock. Compare each parent against its own candidate under matched exposures and movement |
| [O00](O00.md#045--camera-specific-render-dimensions) · 365d9bc | **PASS** for bounded publication replay and UE 5.9 MSVC syntax. **NOT RUN** for live per-role sizes | Attach one fresh view extension per PIE world, verify coverage and measure overhead |
| [O03 and O10](O03-Opening.md#045--shadow-depths-and-cloud-residency) · aaf622a, 396b192 | **PASS** for 90 campaign tests and 19 paired capture identities. **FAIL** for opening pacing on 039, 044 and 045 first runs. Only 045 first had over 7 ms ShadowDepths for 209 retained rows | Collect a slow observed start and a smooth control. Compare the zero and five-second prelude arms with equivalent bounded traces through recovery |

Heavy work deferred on the live resource advisory. Hold production changes until matched review. No measured GPU speedup or owner acceptance. Optional source diffs are uninstalled. The local guard applies to cooperating writers and cannot control external applications, cloud tasks or processes that did not load the rule.

## 046–047 · Budget telemetry and excluded frames

Optimization lead on `codex/optimization-trials` and `codex/optimization-gpu-memory`. The new Memory directories under Source/UnwrittenLands/Performance and Tools/Performance belong to O00. Core [047](https://github.com/Kgray44/The-Unwritten-Lands/commit/256f3d815918c95fe8b99b9be8238f530d952a58) remains the reference for this return. Visual Fidelity and Optimization reviewed the same paired route on 046 and 047. Instrumentation review returned independent checks.

| Return | Result | Next action |
|---|---|---|
| [O00](O00.md#047--gpu-budget-probe) · [#16](https://github.com/Kgray44/The-Unwritten-Lands/pull/16) | **PASS** for the standalone replay, adapter queries and UE 5.9 syntax. **NOT RUN** for live Unreal overhead | Measure off, hidden and visible capture under Core |
| [O03](O03-Opening.md#046-and-047--excluded-opening-and-closing-frames) · de73dd9 | **FAIL** for smooth opening in 045-Cloud. 107.806 ms peak within the five excluded frames | Compare matched early frames, command timing and GPU scopes |
| [O06](O06.md#047--testing-the-sampling-interval) · 6fa5674 | **FAIL** for discriminating stalls with 75/90% thresholds in retained paired data | Keep advisory, verify worker delay and independent memory sources |
| [O10](O10.md#047--paired-diagnostics) · 01c58fb, bfc4c0f | **PASS** for 104 tests and 22 distinct paired identities. New probe tested synthetically | Verify CSV offset on a live Core trial |
| [O04](O04.md#047--river-motion) | **PASS** for sampled current agreement. No isolated shader gain | Test reuse of per-reach data without changing bed, motion or queries |

No change to a live module, gameplay settings, owner assets, main or packaging. Omit the diagnostics to roll back. Keep the 047 bank audit separate from timing controls. The storage guard covers cooperating local writes only. It cannot stop external applications, cloud tasks or processes that never loaded the rule.

## 048 · First river projection trial

Optimization lead on `codex/optimization-reach` owns the new Reach subdirectories under Source/UnwrittenLands/Performance and Tools/Performance. Campaign and reader updates are on `codex/optimization-trials`. Reviewed [Core 048](https://github.com/Kgray44/The-Unwritten-Lands/commit/9c77b3a37942d1730b31127ae6b97904547b2479). Both refinement reviews returned. Core retains shared source, asset, testing and publication authority.

| Return | Result | Next action |
|---|---|---|
| [O02 river projections](https://github.com/Kgray44/The-Unwritten-Lands/blob/43684c4f12b69891c3fc149a2b7e99cbff024231/docs/returns/Optimization/O02-Reach.md) · [#17](https://github.com/Kgray44/The-Unwritten-Lands/pull/17) | **PASS** for 855,789 nodes, 34,671 join samples and five tooling checks. The earlier identical projection code was faster in 41 of 48 detached pairs. Median paired savings across three processes were 0.551–1.023 ms, or 7.82–11.92%. Windward adds 8,456 bytes of elements | Verify original digests and look for a repeatable build-time difference using matched stock and active runs |
| [O04](O04.md#048--reflection-controls-and-generation-timing) | **PASS** for 048 stock route identity. **NOT RUN** for candidate visuals | Inspect Glints across the shallow transition and the returning bend with the active trial |
| [O03 / O07](O03-Opening.md#048--slower-opening-sprint) | No long cloud-shadow episode. Sprint p95 increased with lower GPU p95 in this observation | Capture a scheduler trace with UI, input and render fences |
| [O10](O10.md#048--river-trial-isolation) · 2abf55f, f2fba4f | **PASS** for 108 campaign tests, 23 paired log/CSV matches, real stock receipts and simulated diagnostics. **NOT RUN** for live trial receipts | Use three separate arms and keep all other load experiments out |

13,298 of 13,323 retained GPUMem rows had valid local data and remained in the experimental warning band. The earlier conclusion to keep those thresholds advisory still holds. No measured in-game saving, new game launch, owner acceptance or publication. Omit the diff to retain production behavior. Guard checks apply to participating local writes and cannot stop external apps, cloud tasks or already-running processes that never loaded the rule.

## 049 · Ocean staging and the first steps

Optimization lead on `codex/optimization-arrival` owns the new Source/UnwrittenLands/Performance/Arrival and Tools/Performance/Arrival/Scratch paths and the Ground/Archive reader. The arrival cohort and register are on `codex/optimization-trials`. Visual Fidelity and Optimization reviewed the same BedFingerprint route against the blobs published in [Core 049](https://github.com/Kgray44/The-Unwritten-Lands/commit/515261b7098910bd5dde2fc4fb11cd3fc1280e81). The Observatory review traced precompile counters and shutdown order on UE 5.9. Core retains all shared source, native integration, heavy testing and publication.

| Return | Result | Next action |
|---|---|---|
| [O04 / O09](https://github.com/Kgray44/The-Unwritten-Lands/blob/0e6f05530fd146d818b21e59d667339fb814292f/docs/returns/Optimization/O09-Arrival.md) · [#18](https://github.com/Kgray44/The-Unwritten-Lands/pull/18) | **PASS** for matching section geometry and 26.39 MiB less tracked capacity before vegetation in the integrated 049 staging change. **FAIL** for repeatable build-time savings. 15 tests and six diagnostics, plus 26 ordinary closed launches | Preserve Core's newer probe. Compare the optional normal and position changes independently before combining |
| [O09](O09.md#packaged-development-startup-and-exit) · 8bd47d2 | **PASS** for ten independent packaged Development smokes. 63 graphics and four compute miss keys recurred before exit. The ten later graphics keys first appeared at frames 45–119 | Trace first materials and outstanding work in separate phases. Test before changing PSO policy |
| [O10](O10.md#049--staging-and-arrival-isolation) · f6e4a25 | **PASS** for 114 tests and 24 paired log/CSV identities | Keep Ground and Arrival diagnostics out of ordinary captures |

**NOT RUN** for new runtime trials, controlled cold/warm starts, sustained frame pacing or owner acceptance. Omit the new diagnostic diffs to keep the integrated behavior. No active settings, builds, packages or shared assets changed. The free-space checks cover participating local writers only. They cannot control external applications, cloud tasks or processes that did not load the rule.

## 050 · Paired stalls and shutdown diagnostics

Optimization lead on `codex/optimization-trials` owns the Pipeline subdirectories under Source/UnwrittenLands/Performance/Arrival and Tools/Performance/Arrival. Fidelity and Optimization independently reviewed [Core 050](https://github.com/Kgray44/The-Unwritten-Lands/commit/e53fe364d568e5af688b13b981af7f1f1f6536b8) against 049 on the paired Tempest route. Both returned. The Observatory review checked engine lifecycle and pipeline counters. Core retains all shared edits, native testing and publication.

| Return | Result | Next action |
|---|---|---|
| [O03 / O07](O03-Opening.md#050--six-slowdowns-across-two-creek-materials) · 4a01b35 | **FAIL** for smooth pacing. Six distinct slowdowns and 28 slow rows across four launches. Game-thread waits increased before the first slow row in every run | Trace scheduler, TaskGraph and profiler work with both toggles and sprint included |
| [O04](O04.md#050--preserve-the-rain-response) | **PASS** for the earlier water fingerprints. Static weather evidence cannot show motion | Preserve the camera-local Storm response and verify movement across a rain edge |
| [O06](O06.md#050--brief-local-budget-excursions) | **FAIL** for dependable detection of three short critical rows at 1 Hz | Keep GPU budget bands advisory |
| [O00 / O09](O09.md#050--pipeline-work-at-shutdown) · c5377cc | **PASS** for optional observer syntax and reader tests. **NOT RUN** for a linked game or queue measurements | Collect a separate controlled Development smoke and trace the mixed shutdown interval |
| [O10](O10.md#050--in-memory-glints-control) | **PASS** for 121 tests, 27 paired captures in the archive suite and one separate Glints control | Record actual per-camera material parameters alongside the next trace |

No live code or material was changed by this return. Roll back by omitting the proposed integration and diagnostic switches. No packaged speedup, sustained qualification or owner acceptance. The local guard checks each drive for participating writes. External applications, cloud tasks and processes that never loaded the guard remain outside its control.

## 051 and 052 · Fine gravel and startup variability

Optimization lead on `codex/optimization-trials` owns the readers. The separate `codex/optimization-rill-pages` branch owns the Runoff subdirectories under both performance roots. Fidelity and Optimization returned independent reviews on [051](https://github.com/Kgray44/The-Unwritten-Lands/commit/cac59cef77def3fa1931961e137bce5a9bf4127d) and [052](https://github.com/Kgray44/The-Unwritten-Lands/commit/07444595d0def9d441040e4679dbcf886512a801) using the reference Tempest route. Core retains integration and all runtime decisions.

| Return | Observed evidence | Next action |
|---|---|---|
| [O02 / O05](O02.md#051--fine-grid-water-lookup) · [#19](https://github.com/Kgray44/The-Unwritten-Lands/pull/19) at fd269fb | **PASS** for 50 fields and 36 detached timing pairs. **NOT RUN** against a live Unreal map | Verify every corner first, then time original, reserved and paged storage separately |
| [O03](O03-Opening.md#051-and-052--cloud-stalls-and-low-gpu-hitches) · 4263068 | **FAIL** for consistent opening pacing. Severe cloud stalls appeared in 051-Pair and 052-Lenses. All five slow frames in 052-Pair had GPUTime below 15 ms | Separate the two profiles and isolate cloud shadows with per-world checks |
| [O04](O04.md#052--camera-local-creek-response) · b93b6f0 | **PASS** for distinct local material inputs after capture | Verify the gravel channel and wet highlights in motion |
| [O10](O10.md#051-and-052--separate-reference-worlds-and-camera-diagnostics) | **PASS** for 125 offline tests, 31 matched identities and the separate lens diagnostic | Carry the reference recipe, source revision and control flags into every comparison |

Omit the optional diffs to retain Core behavior. The offline readers change no runtime settings. **NOT RUN** for linked trials, controlled startup, sustained gameplay and owner acceptance. Storage admission checks cover participating local writes only. They cannot stop external applications, cloud jobs or processes that did not load the rule.

## 053 · Core integration and measured diagnostics

Optimization lead on `codex/optimization-trials` returned 7bb8419. Independent Fidelity and Optimization reviews covered [Core 053](https://github.com/Kgray44/The-Unwritten-Lands/commit/44029faa03bd4a4e996c82a98852f9b9d278049d) and 052 on the v4 paired Tempest route. Both returned. The flags changed. The Moonlit Waters issue remains open. Direct-night controls had zero runoff while the full sequence reached night with 0.677 runoff. Match the full sequence, local state and crop on each of the six night frames before assigning cause.

| Return | Evidence | Next action |
|---|---|---|
| [O02](O02.md#053--core-adopted-the-segment-table) · [#17](https://github.com/Kgray44/The-Unwritten-Lands/pull/17) | **PASS** for exact adoption of Terms.h and sampled v3/v4 comparisons. One PIE creek observation fell 3.35 ms, preview rose 0.07 ms | Keep Core's immediate control and collect alternating repeats |
| [O02 / O05](https://github.com/Kgray44/The-Unwritten-Lands/blob/ec2f709e9e49c09b0c64c48a2287902f0ab56683/docs/returns/Optimization/O02-Runoff.md#052--gravel-and-tidal-seams) · ec2f709 | **PASS** for 38,592 detached seam samples including 2,520 with a displaced corner | Preserve Core's new segment table when testing the page lookup |
| [O03 / O07](O03-Opening.md#053--shadow-pulse-and-a-separate-physics-wait) | **FAIL** for smooth pacing. The cloud stall did not recur. A separate five-frame hitch group coincided with physics waits | Capture worker and scheduling evidence at 6.5–7.6 s |
| [O09](O09.md#052--shutdown-recurrence) · [#18](https://github.com/Kgray44/The-Unwritten-Lands/pull/18) | **PASS** for 13 closed smokes and v4 material isolation. Shutdown remains slow | Isolate the 42-second teardown interval |
| [O10](O10.md#053--audit-and-pulse-isolation) | **PASS** for 130 offline tests and separate pulse, lens and ordinary readers | Retain uninstrumented controls and report actual onset and recovery |

Core owns publication and rollback. Omit the diagnostic switches to retain the integrated behavior. **NOT RUN** for sustained qualification, a linked grid trial or a repeatable game speedup. The local reserve check cannot control other applications, cloud tasks or processes that did not load it.

## 054 · Filtered fir detail, cloud recovery and rain drift

Optimization lead on `codex/optimization-trials` returned 5df5d29, 0b29433 and 0b64ca9. Fidelity and Optimization reviewed [054](https://github.com/Kgray44/The-Unwritten-Lands/commit/c073d33867695e666d85eef62187226884fd5d64) against 053 on the v4 paired Tempest route, with the after-capture camera readings separate. Both returned. Core retains the live map, script, assets and single package worker.

| Return | Evidence | Next action |
|---|---|---|
| [O01](O01.md#054--filtered-fir-trial) · [#20](https://github.com/Kgray44/The-Unwritten-Lands/pull/20) at ac0bc24 | **PASS** for 133,016 CPU cases and DXC path inspection. **NOT RUN** on the GPU | Test bark alone. Compare branch cost and real coverage with the marked control |
| [O03 / O09](O03-Opening.md#054--the-gpu-recovered-before-the-frame-interval) | **FAIL** for opening pacing. 36 of 428 retained frames exceeded 50 ms. Water held near 0.213 ms through the cloud episode | Trigger the existing diagnostic during a slow opening |
| [O04 / O05](O04.md#054--signed-drift-and-water-cost) | **PASS** for 1,400 retained fixed-view rows. Drift water median +0.026 ms against the two original controls | Alternate repeat runs and inspect directional motion across a reversal |
| [O10](O10.md#054--combined-observers-and-fixed-camera-replay) | **PASS** for 168 offline tests on 054 with #9, #18, #19 and #20 together, and five distinct real profiles | Retain the four observer checks separately from uninstrumented controls |

No new game default. Omit the trial and use Core's saved settings to revert. **NOT RUN** for a sustained before/after benchmark, native rendered improvement, GPU visual parity or owner acceptance. The local guard checks cooperative writes. Other applications, cloud processes and programs that did not load the rule remain outside its control.

### Cloud diagnostics after 054

52914f8 adds [command alignment](O03-Opening.md#command-timing-and-the-separate-055-pulse) to O03 and O10 on the same branch. **PASS** for 169 combined tests, five command timelines and the distinct 055-Pulse diagnostic. Both pulse runs began without the severe stall. **NOT RUN** for a shadow intervention during a reproduced slow start. Omit the diagnostic switches for ordinary play.

## 055 · Paired camera recorder and creek highlights

Optimization lead on `codex/optimization-trials` returned 12e3200 and 98fd10d. Fidelity and Optimization reviewed [055](https://github.com/Kgray44/The-Unwritten-Lands/commit/98bedba4afa19b7c0a275a68fa1017dc2719ff72) against 054 on the v4 paired Tempest route with post-capture lens readings and separate fixed-camera controls. Both returned. The camera work also had independent game-thread and render-thread source reviews.

| Return | Observed result | Next action |
|---|---|---|
| [O00](O00.md#055--bind-both-cameras-to-the-profile) · [#21](https://github.com/Kgray44/The-Unwritten-Lands/pull/21) b832366 | **PASS** for detached replays, synthetic paired evidence and UE header syntax | Core to link the opt-in adapter and compare with its disabled control |
| [O01](https://github.com/Kgray44/The-Unwritten-Lands/pull/20) 249be32 | **PASS** for the original fir assets and 053–055 trial patches | Keep the lens controls separate from the bark trial |
| [O03](O03-Opening.md#055--keep-the-excluded-first-row) | **FAIL** for opening smoothness. The first row took 229.472 ms. All 594 retained rows were below 50 ms | Preserve both edges and decline inconsistent log offsets |
| [O04](O04.md#055--facets-and-the-two-control-runs) | **PASS** for 700 paired fixed-view rows. The +0.00225 ms water median falls inside observed control variation | Repeat matched runs and inspect moving glints and transparency |
| [O10](O10.md#055--camera-evidence-and-material-selection) | **PASS** for 177 offline tests. The reader requires exact material selection and camera receipts where requested | Keep the observed measurements distinct from unverified native output |

Core retains the shared module, authoring and publication. The diagnostic changes are opt-in. Remove only the trial flags and integration edits to roll back. **NOT RUN** for actual #21 dimensions and overhead, sustained qualification or owner approval. Local storage checks cover participating writes and cannot stop unrelated applications, cloud tasks or processes without the rule.

## 055 · Creek rain qualification

Lead return [#22](https://github.com/Kgray44/The-Unwritten-Lands/pull/22) `6f5749d` from Core `98bedba4` on `codex/optimization-creek-rings` and [#9](https://github.com/Kgray44/The-Unwritten-Lands/pull/9) `e50283f` on `codex/optimization-trials`. Fidelity and Optimization independently reviewed the regular Tempest v4 return route, crater extent, grid rotation and divergence. Observatory checked the logged camera pose and missing shader inputs. All returned.

* [O04](O04.md#055--skip-empty-rain-layers) and [O05](O05.md#055--cosmetic-rain-and-signed-flow) · **PASS** for detached support checks. **NOT RUN** in the renderer. Preserve the live material. Core can inspect the proposed age gate on a duplicate after admission.
* [O10](O10.md#055--validate-camera-samples-before-trimming) · **PASS** for six existing profiles and 183 combined offline tests on 055 with #9, #18–22. No active shader trial or gameplay claim. Player priority held throughout.

Omit the experimental selector patch and duplicate to roll back. The shared checkout, human editor, gameplay session and packaging remain with their owners.

## Early 056 · Generation diagnostics on two worlds

Optimization lead on `codex/optimization-trials` at `1b31e63`. Fidelity and Optimization reviewed the same immutable 055 source and pinned pre-release Slope and Slope109 captures. Both returned. No version claim for the local v5 producer. [O02](O02.md#early-056--separate-preview-and-pie-drainage) and [O10](O10.md#early-056--b11-diagnostic-input) recorded three closed diagnostics, one interrupted setup and 186 passing offline tests. **NOT RUN** for matched terrain-section attribution. Core can separate section and soil cost with GroundAudit before any collision changes. No runtime hook, packaging change or rollout required.

## 056 · Follow the land

Optimization lead on `codex/optimization-trials` at `d13db1d` and `17856a8`. Both Fidelity and Optimization reviewed [Core 056](https://github.com/Kgray44/The-Unwritten-Lands/commit/1f650b7a6e75494f7644f4d4b9af0fe107b8a244) on the same CoastPair Tempest route after independent Pair checks. Both returned. **PASS** for 190 offline tests across #9 and #18–22.

* [O02](O02.md#056--20-m-river-extension) identified 19.74 / 11.93 ms of pre-capture discharge fitting on CoastPair. Investigate reuse on uncapped stations.
* [O10](O10.md#056--outlet-and-counter-coverage) measured 52.56 / 54.12 engine Hz in two editor captures. **FAIL** for 60 Hz and for render-thread attribution. Keep the anomalous counters visible.
* [O04](O04.md#056--keep-tidal-displacement-in-the-rain-comparison) returned [#22](https://github.com/Kgray44/The-Unwritten-Lands/pull/22) `7643e3c`. The new outlet selector is distinct from the v4 control. No GPU win established.
* [#18](https://github.com/Kgray44/The-Unwritten-Lands/pull/18) `0f16af1` leaves archived scratch variants off on v5. [#20](https://github.com/Kgray44/The-Unwritten-Lands/pull/20) `4b4b8b0` verifies version-specific fir populations in both worlds. **NOT RUN** for actual candidate launches or owner acceptance.

Core owns integration and packaging. Keep diagnostic switches off for ordinary play. No managed slot or shared content changed.

## Discharge reuse · independent result

Optimization lead on `codex/optimization-discharge-parity` returned [#23](https://github.com/Kgray44/The-Unwritten-Lands/pull/23) `8fc2120`. **PASS** for 193 combined offline tests on 056 with #9 and #18–23. The [O02 discharge experiment](O02.md#discharge-reuse--core-candidate) saved 6.6471 ms per Windward fit in the standalone comparison. The candidate was Core's local input at the time of testing. The initial performance prototype remains local. No competing implementation, shared change or package request. **NOT RUN** for controlled in-engine comparisons. Track separate host and peer fit times and island totals through the next outlet capture.

## 057 · Grass placement and paired pacing

[Core 057](https://github.com/Kgray44/The-Unwritten-Lands/commit/552d4c094055a7c24fe723006ae223e8afcb6e73) and `codex/optimization-trials` at `b16727c`. Fidelity and Optimization independently reviewed the same closed Tufts route and the committed Pair, Repeat and Control captures. Both returned. **PASS** for 200 combined offline tests on Core 057 plus #9 and #18–24 after resolving three rejected source checks. No editor, asset or package changes by Optimization.

* [O02](O02.md#057--grass-density-gate-and-discharge-in-pie) · Core incorporated the discharge change validated by [#23](https://github.com/Kgray44/The-Unwritten-Lands/pull/23). Local agreement passed. [#24](https://github.com/Kgray44/The-Unwritten-Lands/pull/24) `79f28ab` on `codex/optimization-meadow-chance` preserves every tested density result. Two fixtures won every timing pair. Keep the optional diff off pending full tile tests.
* [O03](O03-Opening.md#057--event-waits-and-pacing) and [O10](O10.md#057--separate-the-grass-override) · **FAIL** for pacing. The 057 two-world PIE frame p95 reached 30.78 ms versus 21.84 ms for 056-CoastPair. The material control still measured 30.54 ms and changed placement. Isolate wait causes and component submission before making a quality change.
* [O09 #18](https://github.com/Kgray44/The-Unwritten-Lands/pull/18) `90fef04` preserves archived scratch ownership. [O01 #20](https://github.com/Kgray44/The-Unwritten-Lands/pull/20) `256b106` rejects mixed overrides before any island edit in the proposed hook. Dry checks only.

**NOT RUN** for controlled live adoption, thermal or sustained qualification, or independent packaged performance. Omit trial diffs for rollback. Keep Core's working checkpoint. The 30 GiB per-volume guard covers participating writes and cannot stop external applications, cloud tasks or pre-existing processes without the instruction.

## 058 · Distinguish the grass trial and locate hitch bursts

Core `78e590a` with `codex/optimization-trials` at `54ea995`. **PASS** for 208 combined offline tests on #9 and #18–24 and for separate replay of Pulse and Baseline. Fidelity and Optimization returned both closed-route reviews. The recipe has fixed blade anchors, but each inspected group of 32 and 64 source vertices also contained moving vertices. The final GPU order is unknown. Keep the existing shader.

* [O10](O10.md#058--separate-visibility-from-ordinary-timing) separates visibility and wind events. [O00](O00.md#058--inspect-hitch-bursts) reports two hitch groups in ordinary two-world PIE. **FAIL** for 60 Hz. Capture an admitted trace before attributing the stalls.
* [O01 #20](https://github.com/Kgray44/The-Unwritten-Lands/pull/20) `7910bd0` guards against mixed fir and grass trials. [O04 #22](https://github.com/Kgray44/The-Unwritten-Lands/pull/22) `a2cb801` preserves outlet and footstep review. [O02 #24](https://github.com/Kgray44/The-Unwritten-Lands/pull/24) `9507be4` matches both reviewed rock envelopes.

**NOT RUN** for integrated trials, sustained or packaged performance. Revert the readers or omit the trial diffs. No changes to shared assets, primary checkout or build slots.

## 059 · Fixed projection loops and steady grass

Core `d1d6960` and `codex/optimization-trials` through `87ae4f4`. The two internal reviewers returned assessments on the exact Direct and Reverse scripts. **PASS** for 215 combined offline tests on #9 and #18–25 after reviewing the new stops in [#20](https://github.com/Kgray44/The-Unwritten-Lands/pull/20) `7b0b796` and discharge comparison in [#22](https://github.com/Kgray44/The-Unwritten-Lands/pull/22) `573895d`. No editor or package work by Optimization.

* [O02](O02.md#059--fixed-size-support-loops) · [#25](https://github.com/Kgray44/The-Unwritten-Lands/pull/25) `c3aceaf` preserved projection bits, face and fit. The speed comparison is preliminary.
* [O10](O10.md#059--steady-wind-in-both-orders) · Correct the population comparison. Direct had 8,269 patches, Reverse 8,361. Both orders show a GPU difference. **FAIL** for matched views and geometry. The final Reverse restoration did not reach the captured renderer counts. Keep grass and motion vectors unchanged.

**NOT RUN** for live adoption, stable 60 Hz, packaged comparisons or owner review. Preserve the working checkpoint. No changes to authoritative world state. Omit the optional patch and use ordinary route flags for rollback.

## 060 · Shoreline storage and fixed camera evidence

Core `42e1187` plus `codex/optimization-trials` through `1fdf7d6`. Both internal reviewers examined the same 060-Coarse route and source. **PASS** for 221 combined offline tests on #9 and #18–26 and seven closed capture replays on the same temporary source tree. This includes the reviewed arrival lifetime at [#18](https://github.com/Kgray44/The-Unwritten-Lands/pull/18) `5cdbd71` and saved outlet at [#22](https://github.com/Kgray44/The-Unwritten-Lands/pull/22) `3ef46a5`.

* [O04](O04.md#060--one-row-of-shoreline-indices) · [#26](https://github.com/Kgray44/The-Unwritten-Lands/pull/26) `56b5662` cuts the first-pass index array by 791,564 bytes with identical native replay on nine fixtures. **NOT RUN** for engine allocations or admissible timings. Preserve the second refinement pass and all visible detail.
* [O10](O10.md#060--fixed-outlet-and-moving-paired-route) · The moving two-world PIE run averaged 42.82 engine Hz. **FAIL** for the 60 Hz target. The fixed outlet pair changed mesh and foam together. Separate both in a future admitted window.

Keep the optional patches out of ordinary play pending Core integration. The primary checkout, human editor, player and package worker retain priority. No package or map changes by Optimization.

## 061 · Memory gaps and chart submission

Core `2090685` plus `codex/optimization-trials` through `ec6e61a`. Both internal reviewers inspected the frozen 061 lighting matrix and fixed Storm route. **PASS** for 232 combined offline tests across #9 and #18–27, eleven closed 058–061 replays and a standalone native chart replay. All optional hooks remain off.

* [O06](O06.md#061--missing-gpu-memory-observations) · Local readings covered only 58.52% of retained Storm time. Use the new separate write-count diagnostic before adjusting pressure policy.
* [O07](O07.md#061--verify-chart-submission) · [#27](https://github.com/Kgray44/The-Unwritten-Lands/pull/27) `f5757db` gives Wayfinder a print-only proposal to verify Canvas submission with wall timing. Live audit **NOT RUN**.
* [O04](O04.md#061--reflections-and-rain) · [#22](https://github.com/Kgray44/The-Unwritten-Lands/pull/22) `73e8738` protects 061 lighting during the optional rain experiment.
* [O10](O10.md#061--outlet-controls-and-frame-pacing) · 061 Host averaged 39.75 engine Hz. **FAIL** for the 60 Hz target. No measured speedup in Storm.

No shared UI, material, map or package changes. Core owns live integration, editor admission and publication.

## 062 · Runoff and the paired hitch

**PASS** for 238 offline tests on Core `4be7f60`, #9 through `3b29f8c` and the isolated contributions from #18–28. Thirteen closed replays from 058 through 062 passed. The first combined 062 run rejected seven tests on four outdated proposals. Updated [#18](https://github.com/Kgray44/The-Unwritten-Lands/pull/18) `52c3828` preserves weather updates, [#20](https://github.com/Kgray44/The-Unwritten-Lands/pull/20) `e52ec46` preserves both camera checks, [#22](https://github.com/Kgray44/The-Unwritten-Lands/pull/22) `3661203` accounts for wet material changes and [#26](https://github.com/Kgray44/The-Unwritten-Lands/pull/26) `8ea09d5` retains the dry and fully wet seam checks.

* [O00](O00.md#062--the-hitch-after-movement-release) · The 110.46 ms peak had 14.08 ms GPU time. Render-command delay and CPU-side work increased in adjacent rows. Trace cause remains open.
* [O04](O04.md#062--isolate-the-local-jet) · [#28](https://github.com/Kgray44/The-Unwritten-Lands/pull/28) `7d13bc5` offers two bounded shader experiments after the shared Jet review. Actual graphics savings **NOT RUN**.
* [O10](O10.md#062--storm-and-paired-wet-flow) · Host and peer wet-flow checks passed. **FAIL** for the paired 60 Hz objective at 39.39 engine Hz.

These are source and closed-capture checks. No active gameplay, asset, main or package changes by Optimization. Core owns integration and the next live profiling window.

## 063–064 · Rain, spray and pacing

Review against Core `24200f9` and `ec337fb` on the established Storm outlet and paired Host movement routes. The visual, optimization and observatory reviews returned on both snapshots. The lead verified source, fixtures and closed captures. No live Unreal or packaging session was started by Optimization.

* [O00](O00.md#063--check-for-recurrence-after-sprint-release) and [O10](O10.md#063064--validate-rain-demand-before-comparing-costs) · `963f55a`, `6686270`, `2e33cce` in [#9](https://github.com/Kgray44/The-Unwritten-Lands/pull/9). **PASS** for 251 tests on an isolated composition with the scoped returns through #29, 19 closed captures through 064 and two expected rejections of older rain evidence. The suite used #29 at `cb6fd9a` before a documentation-only fast-math update. **FAIL** for 60 Hz on the observed routes. The 064-Host peak followed wind restoration. Causation remains open.
* [O04](O04.md) · [#22](https://github.com/Kgray44/The-Unwritten-Lands/pull/22) `60d50f5` preserves the new review controls. [#28](https://github.com/Kgray44/The-Unwritten-Lands/pull/28) `9cc7b96` pins the updated package after checking the unchanged displacement expression.
* [O05](O05.md#063064--frame-level-rain-attribution) · [#29](https://github.com/Kgray44/The-Unwritten-Lands/pull/29) `c9f7f90` offers [two isolated rain trials](https://github.com/Kgray44/The-Unwritten-Lands/blob/c9f7f9025a7b6de70d8fb0139a79eb57a87739d4/docs/returns/Optimization/O05-DropFloor.md). **PASS** for output parity across 3,480 synthetic steps per compiler mode. **FAIL** for demonstrated speedup. Combined work avoided 21.98% of floor calls but took 12.03% longer in the first precise paired batch. Keep stock behavior. Measure actual floor cost and demand separately by world before considering any skip.

**NOT RUN** for live observer overhead, candidate visuals, packaged timing, remote play and owner acceptance. Core can omit all optional trial diffs and revert individual reader commits. No installed asset, save, gameplay default or package is required by these returns.

## 065–066 · Startup exposure and cloud recurrence

Core `b0f7d54` and `a31d225`, scoped work on `codex/optimization-trials`. Visual, optimization and observatory reviewers returned on both revisions. Core retains gameplay, shared source, material and package ownership. No live launch or configuration change by this track.

* [O00/O03](O03.md#065--cloud-passes-were-already-slow-at-capture-start) · `454fa46` retains the 207.55 ms incident and the unchanged repeat. A comparable cloud episode was present on 039. 066 verifies the shadow toggle in a separate diagnostic. Cause remains open.
* [O09](O09.md#065--frame-zero-and-slow-pipeline-creation) · `194d612` separates slow pipeline creations, wait warnings and movement. All 26 packaged 040–065 smoke logs showed a frame-zero Slate interval. Its median was 5.191 s. Investigate the render-command flush before assigning cost to fonts, menus or shaders.
* [O05](O05.md#066--separate-water-impact-demand) · `46c0eda` separates cumulative surface impacts by world. Storm had 737 hits from 809 probes over the enclosed 480 updates. Paired captures exercised dry ground. Keep #29 on the isolated source at Core's request.
* [O10](O10.md#065066--compare-matched-controls-and-preserve-failures) · **PASS** for the combined 065 and 066 tests and 27 closed editor captures. **FAIL** for 60 Hz. **NOT RUN** for causal or live qualification.

The initial 065 source composition refused seven stale trial checks. Reviewed updates in [#18](https://github.com/Kgray44/The-Unwritten-Lands/pull/18) `ed6afa3`, [#20](https://github.com/Kgray44/The-Unwritten-Lands/pull/20) `4be914e`, [#22](https://github.com/Kgray44/The-Unwritten-Lands/pull/22) `ca940bf`, [#26](https://github.com/Kgray44/The-Unwritten-Lands/pull/26) `a67def6` and [#28](https://github.com/Kgray44/The-Unwritten-Lands/pull/28) `63b7d45` preserve the native foam level, runoff and review controls. Omit each optional diff independently for rollback.

## 066 · Fixed-camera demand

[O05](O05.md#066--fixed-camera-wet-contact-windows) · [#30](https://github.com/Kgray44/The-Unwritten-Lands/pull/30) `3137830` proposes a Development Editor observer. Reader `6476879` resolved four 120-update intervals on stock Storm. The final two gave 166 and zero creek hits respectively. Compare contact types and elapsed time along with probe volume. No rain tuning or live editor change.

**PASS** for 268 combined tests with Core `a31d225`, including the new five source and five reader tests, exact agreement of all 14 observer fields, the same 27 closed editor captures and 26 packaged smoke logs. All three arm selectors rejected the uninstrumented archive. **NOT RUN** for a compiled observer or measured benefit. Keep Core's existing visual and gameplay evidence separate. The player retained priority.

## 066 · Opening passes and wait timing

[O03 and O00](O03-Opening.md#066--cloud-pass-comparison-before-sprint-release) · `65f24a8` on `codex/optimization-trials` compares the same first 14 retained sprint rows and the complete pre-release segment. Median cloud shadow cost exceeded the corresponding repeat by more than 100× in both incidents and both comparisons. Ordinary shadow, water and post-processing scopes showed much smaller changes. A separate test on 11 later runs found that 159/586 new slow rows followed elevated render waits in the same input phase.

**PASS** for 270 combined tests against `a31d225`, 27 closed timing captures, 26 packaged smoke records and independent recalculation of 14 scope medians for both windows on five runs. **FAIL** for opening frame pacing. **NOT RUN** for causal attribution, live profiling or an integrated speedup. Core retains the unchanged render controls. Next inspect the per-view cloud and wait paths before a quality change.

## Integrated test rehearsal before 067

[O10](O10.md#integrated-campaign-test-inputs) · On Core's local pre-067 integration `59b5135`, combined with [#11](https://github.com/Kgray44/The-Unwritten-Lands/pull/11) `25c067e`, [#30](https://github.com/Kgray44/The-Unwritten-Lands/pull/30) `3137830` and #9 `76ec9b5`, the current 318 tests and 56 historical executions passed. Use `python -B -m Tools.Performance.Qualification.CampaignTests` on the full composition. **FAIL** for naive discovery on a single revision. Three reviewers checked the integration and the 066 contact routes. **NOT RUN** for live timing or 067 acceptance. Later source changes need a separate run.

## 067 · Wren Host

[O10](O10.md#067--wren-at-the-ford) and [O07](O07.md#067--engine-fps-and-wren) · `0d1fee9` verifies Core `1d05797` using `Opening --wren`. Three read-only reviewers returned on the same Host route. Engine frame p95 was 31.07 ms and GPU p95 was 16.14 ms. The earlier cloud slowdown did not recur. The new FPS display measures engine intervals. No attribution to Wren, river changes or overlay.

**PASS** for 306 current and 73 historical executions using the combined 067 tooling rehearsal, plus 28 closed captures and 26 packaged startup records. `bc44dee` preserves 17 historical modules against their reviewed inputs. Keep [#11](https://github.com/Kgray44/The-Unwritten-Lands/pull/11) `25c067e` and [#30](https://github.com/Kgray44/The-Unwritten-Lands/pull/30) `3f5e338` with this return. **FAIL** for the 60 Hz target. **NOT RUN** for live qualification. Core owns the new controls, integration and publication.

## 068 · Isolating character work

[O07](O07.md#068--walker-cost-in-the-local-pair) · `ca318d1` separates the Wren and ClassicWalker controls. The local Wren pair averaged 1.307 ms in five named game-thread scopes, including 1.208 ms cloth. The observed frame p95 gap was +.048 ms over Classic. No quality change or causal FPS claim.

**PASS** for 312 current tests and 73 historical executions on `0769a37` with this reader and the same #11 and #30 revisions as above, plus the prior archive and both 068 captures. **FAIL** for 60 Hz mean. **NOT RUN** for sustained performance or equivalent repeated trials. Core and Embodiment own runtime changes.

## 069 · Walking, the settled pair and rain capacity

[O00](O00.md#069--check-the-stopped-frame-window), [O07](O07.md#069--settled-host-and-chestnut) and [O05](O05.md#069--rain-ticket-conservation) · Core `5c64199`. The screenshot-free recording retained 49.134 Hz low in both windows. Settled paired PIE reached 55.02 Hz mean after trimming. No rain ticket was blocked through the last reported checkpoints. Three read-only reviews returned on these routes. **FAIL** for 60 Hz paired mean. **NOT RUN** for owner-session attribution, sustained play and matched native solver timing.

**PASS** for 323 current and 79 historical executions on `5c64199` plus #9 `c3161c6`, [#11](https://github.com/Kgray44/The-Unwritten-Lands/pull/11) `25c067e`, [#20](https://github.com/Kgray44/The-Unwritten-Lands/pull/20) `e42e977` and [#30](https://github.com/Kgray44/The-Unwritten-Lands/pull/30) `21d5787`. Run CampaignTests on that composition. The new Companion callback first failed the old fir trial source check. The reviewed patch keeps the old ordinary start and excludes settling. The old water observer remains a historical source test. The archive, 069-Host, both Wayfinder reports and the five-face water review passed independently of a game launch.

## 072 · Host slowdown

[First retained second and updated boots](O00-Opening073.md) · `16b428b`, `a6c922b`, `d609633`. The 073 Host had ten retained intervals above 33.3 ms before the one-second cut and none later. The six-route boot solver replay passed twice with the reviewed #38 inputs. Combined isolated sources passed 544 checks. Keep the trial off pending actual overhead and motion checks.

[O00, O06 and O07](O00-Host072.md) · `bc86e21`, `73ff76c` on Core `4b79855`. All 20 retained intervals over 33.3 ms had a warning reading with critical held. Cloth rose 33% per recorded second. **FAIL** 60 Hz mean. No cause isolated. Keep graphics and scheduling unchanged pending a quiet repeat.

[Windows GT and cloth diagnostic](O00-Work.md) · `747521d` is a separate print-only proposal. The native math, local thread API and isolated overlay passed. [O07](O07.md) extends the solver replay through Embodiment `ae26c44`. Combined source checks passed 434 current and 79 historical tests. Unreal operation and overhead remain **NOT RUN**.

## 070–071 · Release timing, hidden solver work and waterline checks

Optimization on [#35](https://github.com/Kgray44/The-Unwritten-Lands/pull/35) based on Core `906db1f`. The [O00/O07 release reader](O00-Outlier070.md) at `05eda4f` separates the hidden solver. 070 peaked at 180.9366 ms, 071 at 30.1427 ms. **FAIL** 60 Hz paired mean. The cause remains unconfirmed. [O06](O06-Deferral.md) found every usable retained local gauge row already in warning across three runs. The [O00 trace stop proposal](O00-TraceStop.md) at `f30a33f` uses the existing PIE host on the instrumented route only. Core owns any actual integration.

[O05 rain bounds](O05-RainBounds.md), `8cc22a2`, reconciled 253 of 1,282 skipped probes on Sky, none on Water. [O04 waterline](O04-Waterline.md), `1137dcb`, verified 27 adjustments across 32 strikes in the two 071 views. No time or visual benefit inferred. **PASS** for 411 current and 79 historical executions on the isolated source merge tree `6305428` combining Core's local `3efae93` (including O11 `6c43bcc`) with `ec1387b`. An initial run had seven Git errors due to the Windows environment mock. This branch includes the one-file [#11](https://github.com/Kgray44/The-Unwritten-Lands/pull/11) fix `25c067e` without changing inherited Git settings. The historical groups use the exact reviewed inputs. **NOT RUN** for the patched trace in PIE, production scheduling, live perception, independent endpoints and packaged performance. Roll back with the individual scoped changes. Keep the untraced repeat separate.

## 072 · O11 key census

The [O11.9–10 return](O11-Keys.md) on `codex/optimization-meadow-keys` at `66e3e6a` adds a bounded read-only turnover experiment to the observer integrated from [#33](https://github.com/Kgray44/The-Unwritten-Lands/pull/33). Native math and Python checks passed. Actual in-engine results remain **NOT RUN**. Core owns the six-file diff and matched diagnostic. Omit the trial for stock behavior.

## 073 · Foot contact and root fit

[073 evidence](O11-073.md) · Core `35f0629`, Optimization through `76e1d67`. All ten retained slow intervals occurred during the first retained second. V5 key decisions remain comparable under fixed inputs. Placement changed. Combined isolated sources passed 446 current and 79 historical checks. Production caching and culling remain disabled.

## 074 · Meadow costs and wake history

[Stage accounting](O11-Stages.md) at `acb30bb` and `03b517b` adds an opt-in editor timing arm to [#36](https://github.com/Kgray44/The-Unwritten-Lands/pull/36). [Limb history](O11-Limbs.md) at `32cccb3` rejects a single delayed update and checks the previous flow at both feet. **PASS** for 539 isolated tests on 074 with the earlier character overlay. **FAIL** for four stale #37 inputs in the separate newer-character rehearsal. **NOT RUN** for either live diagnostic. Keep the stock update and the existing package owner.

## 075 · Sleeve and combined character controls

[Release evidence](O11-075.md) at `05b8afd` supersedes the earlier direction claim on 074. **PASS** for the 075 Sleeve archive and 547 isolated checks against the integrated character, including the four #37 checks previously blocked by changed inputs. **NOT RUN** for live stage or enhanced wake diagnostics. No production promotion.

## 076 · Plant recurrence and stream foam

Optimization · `codex/optimization-plant-recurrence` through `29d1eda` on Core `64ace97` with [#36](https://github.com/Kgray44/The-Unwritten-Lands/pull/36) and [#37](https://github.com/Kgray44/The-Unwritten-Lands/pull/37) integrated as offline tools. [O11.9–11](O11-Plants.md) tests exact ordered plant recurrence. [O04/O05/O11](O04-076.md) checks the Quiet/Froth timelines and preserves all 101,449 synthetic fleck states while reducing rainfall calls. Keep the two proposed diffs separate.

**PASS** 445 current tests in 72 modules and 104 historical tests via `python -B -m Tools.Performance.Qualification.CampaignTests`. The isolated source rehearsal adding nine perception files from [#39](https://github.com/Kgray44/The-Unwritten-Lands/pull/39) `82c027b` and the RootSweep fixture from [#40](https://github.com/Kgray44/The-Unwritten-Lands/pull/40) `007a4b2` passed 458 current and 104 historical tests. Core's group of 25 pre-foam checks still uses 075. Check the 076 proposals independently in TestPlants. **NOT RUN** for measured live performance, equivalence, network and packaged acceptance. Core owns launch and rollback. No shipping edits.

## 077 · Core wetness reuse and current evidence

[077 qualification](O11-077.md) · Optimization `1f59b56` on `8212cf4`. The [#39](https://github.com/Kgray44/The-Unwritten-Lands/pull/39) visibility fixtures are integrated. Core independently shares rainfall across each active foam pass. The 076 trial is historical. **PASS** 443 current and 119 historical tests and verification of 552,084 probes across Bubbles and Tide. **NOT RUN** for measured speedup, first-visible continuity and engine plant diagnostics.

## 086 · O11 paired controls

[Waterline input and receipt checks](O11-083.md#086--separate-the-waterline-evidence) · `9aa731e` separates the two v7 revisions and rejects mixed inputs. 501 current and 124 historical tests passed in the combined source check with #43, #50 and #51. Live paired observation remains **NOT RUN**.

## After 086 · O11.2 and O11.11 sprint

[Read-only grass bounds at camera reversals](O11-Sprint.md) · `dad7fe2` with Core `94f54cc` and survey guards `95b906a`. **PASS** for 507 current and 124 historical combined checks and the remaining installed-header syntax checks. The optional lens arm has no production hook. Live sprint and measured savings remain **NOT RUN**.

## 087 · O11 prediction and residency

[The sprint replay](O11-Sprint.md#o113-and-o119--test-predictions-against-observed-arrivals) at `ff0676b` scores bounded requests against populated arrivals. **FAIL** for fewer starts with prediction on the synthetic route. Keep it disabled. `2ff59aa` also separates 086 and 087 waterline controls from older captures. **PASS** for 515 current and 124 historical combined checks. Live collection, cost and equivalence remain **NOT RUN**.

## 088 · O11.9 and O11.11 grass memory and timing

[Grass placement and retention](O11-Work.md) · `4ff70ea` on `8ed4ff0`. Only 55 of 81 populated additions had placement times in each of five earlier editor runs. The proposed development-only recorder covers bare and populated additions, removals and both array capacities. **PASS** for the standalone C++ fixture, UE header syntax check, 529 current and 124 historical tests plus five budget simulations in a combined source rehearsal. **NOT RUN** for the live trial. Prediction and retention remain disabled.

[Ordered grass return check](O11-Work.md#ordered-placement-on-every-return) · `6a59e56` adds an optional correctness arm independent of the cost report. **PASS** for the three portable C++ fixtures, 533 current and 124 historical checks and five budget simulations. **NOT RUN** for the revised Unreal adapter and live exact placement.

## O11.3 · Pending grass and preparation deadlines

[Native pending lists and prediction](O11-Demand.md) · `3302611` on `c89d3fd`. **PASS** for isolated UE 5.9 syntax, 540 current checks, 124 historical checks and five budget simulations. **FAIL** for fewer total starts in the synthetic sprint. The selective rule wasted 12 starts at each assumed delay. **NOT RUN** for the live diagnostic. Keep prediction disabled.

## 089 · River boundary, grass and camera compatibility

[River correction and six matched controls](O11-Sprint.md#089--separate-the-waterline-velocity-correction) · [Placement coverage](O11-Work.md#089--timing-coverage-and-proof-check) · [Demand replay](O11-Demand.md). **FAIL → PASS** for six proposal checks after Core `ea90478`. Combined source tree `72a45cd` at `1569e20` with #51 `604631e`, #50 `4e84ed2` and #43 `9f2fef9` passed 542 current and 124 historical checks and five shared budget simulations. The initial diagnostics through `275f5d3` are in Core's local `84428f1`. The compatibility return is separate. A merge or an integration-only session cannot establish measured performance.

## 090 · O11.11 Windward in standalone PIE

[Clock and placement comparison](O11-Comparison.md) · Optimization `8dfabac` on #54, with two Core integration windows on `88b625b`. **PASS** for 108 exact populated returns, 8,532 plants, two bare returns and agreement on all 1,441 recorded camera samples and populated inventories. **FAIL** for identical native scheduling with 14 warmup differences and four changes in retirement order. **NOT RUN** for measured savings or rendered equivalence. The first trial on `10ee146` remains rejected.

## 090 · O11.9 and O11.11 standalone reuse trial

[Four-run comparison and motion review windows](O11-Comparison.md#090--standalone-cache-trial-at-68ec903) · Optimization `d7a2fd3` on #57, Core trial `68ec903`. **PASS** on 250 independently replayed cache reports including the separate placement proof. Reuse supplied 74 and 82 of 108 returning grass batches. Instrumented meadow update totals were 31.4% and 32.6% lower. **FAIL** for identical schedules. Both reuse runs had four later arrivals than either control. Inspect ticks 608–614 and 656–668. **NOT RUN** for visible equivalence and quiet frame time. Combined rehearsal passed 563 current tests, 124 historical tests and five budget simulations.

[Core 090 default](O11-Comparison.md#core-090-solo-default-and-replay-checks) · Core enabled solo reuse at `dd995fc`. The four-run evidence covers the explicit A/B trial on `68ec903`. Keep `-MeadowStock` available. The subsequent combined camera and comparison rehearsal passed 532 current and 157 historical tests plus five budget simulations. Rendered turn review, packaged behavior and long pressure testing remain open.

## 091 · O11.9 and O11.11 elapsed time on the sprint reversal

[Windward cache lifetime](O11-Residency.md) · Optimization `e8f17f5` on #57. **PASS** for 83 cache reports and 108 exact populated returns covering 8,532 plants in Core's 11 s standalone PIE proof at `f000cb0`. **FAIL** for a guarantee of full reuse at 60 Hz. Five fixed-schedule models retained 100–103 populated returns. Quiet performance, continuous visual equivalence and pressure remain open.

[Delayed grass and packaged sprint review](O11-Residency.md#090--how-close-were-the-four-late-batches) · All 18 delayed ticks per run checked on `68ec903`. No candidate center inside 48 m, one within an additional 43 cm. Keep visible coverage open. On the separate published 090 package, 268 floor samples matched and the scripted return reused 212 plants. The eight sampled frame pairs differ. Continuous motion and frame pacing remain unqualified.

[Matched placement costs and 091 package](O11-Residency.md#matched-placement-cost) · `f9a00d0` isolates 156 lower-cost hits across two instrumented pairs. Regeneration was mixed. Published 091 exercised two hits and matched all 268 floor samples. Compare the four common grass observations only. The final two observations were three ticks apart.

## 092 · O11.9 and O11.11 grass on new ground

[First visits](O11-FirstVisits.md) · Optimization `0ab61c3` on #58, Core `f6a6c34` proof. **PASS** for 84 matched cache reports and separation of all 104 uncached additions. Across 52 new populated arrivals, seating used 8.197 of 13.878 ms. Five batches accounted for 48.5% of that seating time. Combined checks passed 545 current and 157 historical tests plus five budget simulations. **NOT RUN** for a lookup optimization, quiet timing or visible equivalence.

[Creek lookup and late arrivals](O11-Roots.md) · Optimization `30d2507` over #60, Core `c633a31`. **PASS** for 107,860 Unreal reference checks and 44,602 portable synthetic probes. Placement on 52 visits to fine-path tiles was 15.8% and 24.1% cheaper in the two instrumented pairs. Control totals rose. **FAIL** for identical timing of arrivals. Fourteen later arrivals form seven six-tick intervals. Prioritize 500–505 for visible review. **NOT RUN** for quiet FPS and pixel equivalence.

## O11.3 · Grass at the edge of a settled scan

[Skipped updates](O11-Edge.md) · Optimization `6e18c98` on the diagnostics integrated at `689e45d`. **PASS** for a bounded portable watcher and synthetic Core trial. The estimated trigger covers all nine delayed windows from 090 and 092. **FAIL** for fewer starts. On the 092 route the model reduced incomplete updates from 42–44 to 9 at the standard assumed cost, with 21 additional searches. **NOT RUN** for the generated editor trial in Unreal, visible continuity or a frame-time benefit. The new passive check can run with the existing demand observer.
