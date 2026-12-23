# Project Evermore · World endurance and qualification

**Design · 22 December 2026 · EV01–EV06** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

Select a valley in the developer toolkit and advance a disposable copy by twenty years. Inspect forest density, available water, wildlife, terrain edits, structural condition, energy production, depleted resources, save growth and simulation cost. Select the first day on which a downstream mill consumed more water than its intake received. Replay the interval with the gate, reservoir and wheel visible.

**The useful result is the smallest repeatable failure with its first wrong value.** A long test without a known reference or an exercised feature gives limited assurance.

## A campaign with several clocks

| Trial | Exercise | Inspect |
| --- | --- | --- |
| 24 simulated hours | Day, night, weather and quiet intervals | Phase, sky, light, rest and boundary events |
| 7 simulated days | Ordinary work and travel | Resource renewal, full storage, ownership and route continuity |
| 1 simulated year | Complete seasons under the active calendar | Freeze, thaw, harvest, migration, erosion and timestamps |
| 10 simulated years | Settlement and ecological change | Tree cohorts, infrastructure condition and persistent edits |
| 100 simulated years | Long-run population and data growth | Bounds, dormant state, history retention and numeric drift |
| 1,000 save cycles | Rotate, interrupt, migrate and reload | Logical equality, previous generation, growth and duplicate events |
| 1,000 regional crossings | Walk, sail, fly, descend and reverse course | Borders, collision lead, cancellation, stale actors and memory |
| Repeated multiplayer sessions | Join late, separate, disconnect and transfer | Ownership, grants, privacy and idempotent replay |
| Extended real-time operation | Actual sustained game and server workloads | Leaks, frame pacing, queues, file handles, audio voices and degradation |

Run the smallest relevant case during development. Reserve long campaigns for changed risks and agreed qualification windows. Advancing a century analytically cannot qualify real-time memory behavior. A thousand serialization loops cannot establish playable cold launches. Report measured duration, simulated duration, actual counts and excluded systems.

## Build a reference world

Use isolated fixtures through the same domain commands as ordinary play. Pin build, content, generator, world profile, clock policy, trial seed, rule overrides and scripted inputs. Retain a pristine copy and a known initial ledger. Label any synthetic forcing. Never accelerate the player's only world, modify an active hosted session, publish private journal data or overwrite authored assets.

| Fixture | Observable invariant | Fault to inject |
| --- | --- | --- |
| Wheel and sawmill | Finite supply, wood balance, useful work and rack capacity | Shut the upstream gate during sleep |
| Greenhouse | Admitted water, heat and crop yield | Break a probe, freeze supply or fill the harvest bin |
| Sailing loop | One hull, crew and cargo, continuous pose | Cross a seam while the helm disconnects |
| Gearbox | Input, output, stored kinetic energy and losses | Disconnect under load and restore the assembly |
| Hydroelectric charger | Reservoir change, generator input, battery charge and rejected energy | Full battery, blocked discharge and an outage |
| Harvested woodland | Cut trees, derived timber, regeneration and clearances | Reverse tile order after construction |
| Automated workshop | Materials in, products, scrap and remaining work | Interrupt a transfer during a save |

## Catch the first disagreement

Run identical starting copies with full reference steps, reduced steps, distant analytical advancement and save/reload boundaries. Reapply weather, commands and random streams at the same logical times. Compare at all discontinuities and selected milestones. Include a deliberately broken fixture to prove that the detector fails for the intended reason. Freeze the first divergent checkpoint, narrow the interval by replay and repeat with more detailed tracing. Do not silently tune tolerances after observing an error.

For quantities, record opening store plus admitted inputs minus outputs, explicit losses and closing store. Account for cross-region transfers at both ends and name external sources. A pump can move water uphill only with an admitted head or energy source. Reject unexplained creation, negative stock, invalid numeric state, duplicate IDs and broken links. Require exact equality for discrete commitments and permissions. Set absolute and relative tolerances per physical model and interval before a run. Compare cohort distributions across seeds where individual trajectories legitimately differ.

Compare terrain and occupancy to catch trees inside buildings, orphaned wires, unusable support and missing vessels. Measure bytes by record family against changed entities and pinned history. Separate intended retained history, transient cache high-water marks and unbounded repeated growth. Compare post-warm-up performance with the same route and hardware under [performance qualification](../26-PERFORMANCE-QUALIFICATION.md).

## Developer toolkit and reporting

Use [Quill](../102-QUILL.md) where available, with the same runner accessible unattended. Select region, snapshot, duration, clock, reference, scenarios, fault and stop conditions. Display time-series overlays, before and after maps, budgets and event details. Cancel at a safe checkpoint and resume from recorded state. Expose skipped capabilities and missing dependencies directly.

Record revision, mode, platform, actual seed reference, expected and observed values, tolerance, first divergence, reproduction steps, resource use and link to sanitized evidence. Use PASS, FAIL, NOT RUN or OWNER ACCEPTED LIMITATION. Distinguish portable tests, editor, package, local multiplayer, LAN, internet and owner judgments. Respect [productive execution](../44-PRODUCTIVE-EXECUTION.md), storage limits and Core publication. Long trials do not hold unrelated playable work.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| EV01 | Reference runner | Clone a disposable fixture, replay a day and reproduce an intentional accounting error. |
| EV02 | Campaign fixtures | Exercise all seven installations through a week with at least one detectable failure each. |
| EV03 | Season and century | Compare continuous and accelerated checkpoints, then record 1, 10, 20 and 100-year observations. |
| EV04 | Persistence stress | Run 1,000 saves and 1,000 crossings as separate campaigns. Retain first failing and last valid states. |
| EV05 | Shared and real-time soak | Repeat admissions under loss and interruption. Measure a real-duration session separately from fast time. |
| EV06 | Toolkit review | Select a twenty-year change, locate its cause, reproduce it from a saved checkpoint and verify the correction. |

## Revisit a moving front

Compare a continuous run with save, unload, catch-up and reconnect during a thermal and a gust-driven mill cycle. Record remaining lifetime, drift, power, corrections and invalidated geometry. Repeat across the day boundary and an expired source.

[Living Air · runtime and rules](../Weatherglass/Living-Air/Runtime.md)
