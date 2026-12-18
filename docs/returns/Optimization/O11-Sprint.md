# O11 · Grass through three sprint reversals

Optimization · `codex/optimization-plant-recurrence` · [campaign](README.md) · Core `94f54cc` after 086. The [ford replay](O11-083.md) suggested that already populated grass could matter again on a sharp turn. An infinite planting column above an assumed floor cannot tell us how a live batch moves through the camera frustum. Measure that before changing admission or retention.

## One stock route, two measurements

Use the [standalone sprint](O11-080.md#core-trials-and-rollback) with its own `optimization o11-turn` lease and a fresh log per run. Use a reviewed primary revision and matching binary. Set `O11_TURN_REVISION` to that full revision and keep the same [TurnSurvey](../../../Tools/Performance/Perception/TurnSurvey.py) file through verification. Directly launch the editor through the primary lease. Do not use an existing editor. Keep `-DiscoveryKeys` on both arms.

* First collect the census alone. Verify with `python -B -m Tools.Performance.Perception.TurnReceipt LOG LEASE --revision SHA`.
* Add `-TurnLens` for the projection arm and append `--lens` to the verifier. The optional observer at `dad7fe2` uses no native patch. Wrong arm, legacy variant, mixed lease, partial sprint, missed game tick, stuck key and invalid camera samples fail the run. Both arms read back every local transform once on an observed arrival. That work can itself change admission timing.

Each of 1,441 observations uses the current eye, pitch and yaw before the next control request. Like FootSurvey, sample the engine's projected forward point and two lateral offsets. Keep both cross terms to respect roll. Test the measured perspective at two more depths. Reject unavailable or inconsistent projections and changing viewport size. Keep the whole player viewport, a one-pixel margin and positive depth without assuming a near or far distance.

Use cached world boxes for populated grass components only. Require the Windward marram and stone grass asset paths. Expand each world axis by at least 43 cm plus the small plane tolerance. The bound already includes the component's own scaling. Missing volume stays unknown. Asset names do not prove that a material is unchanged. Review edits and actual displacement before interpreting results. Cached positive volumes do not establish tree completion or freshness.

Counts are pairs of batches and instances accumulated over observations. `potential` means no single guarded plane excludes the entire box. `outside` covers geometric rejection only. `unknown` stays separate. At each reversal compare the last pre-turn inventory with the first aligned observation. `retained` requires the same key and path in every intervening census. `revealed` counts that group's outside-to-potential transitions. `arrived` counts potential batches without continuous presence. Neither number identifies a missing rendered frame, an occluded instance, a shadow or a reflection.

`total_ns`, `p95_ns` and `max_ns` measure elapsed Python calibration, classification, aggregation and cut bookkeeping. They exclude the base census, extra extraction of scalar box rows, validation of the material path, final summaries and logging. Compare full independent control and diagnostic runs for broader overhead. Engine frame cost, renderer submissions and actual visibility remain unknown. The observer retains one cut inventory and 1,441 durations. Each input snapshot is capped at 192 batches. No live memory cost has been measured.

## Verification and handoff

- **PASS** · Nineteen focused tests including the full mocked callback with and without projections. The five-plane test agreed with independent homogeneous eight-corner intersections for 2,400 boxes across four poses with off-centre and rolled lenses. Fixtures also reject a singular or orthographic projection, and distinguish an interrupted reappearance during a delayed cut.
- **PASS** · MSVC x64 C++20 `/Zs` parsed the remaining combined WayfinderReview.cpp, Meadow.cpp and Island.cpp in a disposable translation unit using installed UE 5.9 Development Editor headers, generated includes and UHT declarations. Zero warnings or errors. Same 086 C++ inputs and proposed UI and plant diffs as the [earlier two checks](O11-083.md#installed-header-checks-and-isolated-sprint-input). No UHT generation or link.
- **FAIL → PASS** · The additional partial wake control in `94f54cc` tripped the survey guard. Only three hunk offsets changed in the generated phase trial. `95b906a` recognizes the reviewed input tuple and excludes disabled and partial wake trials from signed leg phase evidence. Six current plant and controls tests passed. The historical 075 harness keeps its original input.
- **PASS** · Combined source tree `5cd472c` with [#51](https://github.com/Kgray44/The-Unwritten-Lands/pull/51) `9ad23da`, [#50](https://github.com/Kgray44/The-Unwritten-Lands/pull/50) `4e84ed2` and [#43](https://github.com/Kgray44/The-Unwritten-Lands/pull/43) `9f2fef9` passed 507 current and 124 historical tests and five two-view budget simulations.
- **NOT RUN** · Actual sprint, live projection counts, game-thread overhead, visual parity, savings, network or packaged qualification. Other editor activity excludes a new profiling lease. No change to gameplay, registration, world generation, simulation, replication, assets or saves. Core keeps integration and packaging. Omit the script for rollback. Measure the census and projection arms before attempting a change to tile scheduling.

## O11.3 and O11.9 · Test predictions against observed arrivals

The optional third arm at `ff0676b` adds `-TurnTrack` alongside `-TurnLens`. Verify the released receipt with both `--lens --track`. Use this arm for scheduling analysis only. It adds bookkeeping and is unsuitable as a control for the cost of the first two arms. [TurnForecast](../../../Tools/Performance/Perception/TurnForecast.py) runs outside Unreal and observes a fixed trace. Nothing is prefetched in the game.

Record one local eye XY in cm, heading and sorted populated-key changes per tick. Reject nonidentity actor rotation or scale, replaced batches, more than four additions after spawn and out-of-domain keys. The script caps encoded rows at 192 KiB before chunk framing and emits them only after observing released controls. The receiver checks the digest against RESULT, validates exact tick order and replays the population, reversal and return counts before scoring. Report only aggregates. The digest detects mixed or damaged chunks. It cannot certify an untrusted producer.

Run the existing [meadow forecast](O11-Meadow.md) with its 600 ms horizon, eight speculative slots, 24 retained slots and a 6.5 s retention window. Invalidate forecasts on requested and observed cuts. The queue of planned additions and bare tiles is unavailable. Model that queue as empty. Each deadline is the first observed populated component after absence. Same-tick order is unknown. Retirements use a deterministic XY order. An elapsed preparation assumption and matching key cannot establish equivalent payloads, registration, GPU readiness, frame cost or savings.

### Synthetic stress case

[The fixture](../../../Tools/Performance/Perception/TestTurnForecast.py) uses 760 cm/s constant-speed legs, a 325 cm trailing eye, a two-tick camera lag and 10 Hz modeled tile work sampled at 60 Hz. Each key is treated as populated. The stock model starts 168 additions after spawn, retires 154, sees 112 returns and peaks at 64 keys. The same trace feeds every alternative. Starts count speculative requests plus synchronous fallbacks. A cancelled speculative start still counts.

| Model | Assumed delay | Issued | Forecast hits | Late | Retained hits | Fallbacks | Starts |
|---|---:|---:|---:|---:|---:|---:|---:|
| Retain only | all | 0 | 0 | 0 | 36 | 132 | 132 |
| Predict | 50 ms | 274 | 138 | 16 | 0 | 30 | 304 |
| Predict | 200 ms | 274 | 32 | 122 | 0 | 136 | 410 |
| Predict | 400 ms | 274 | 25 | 129 | 0 | 143 | 417 |
| Both | 50 ms | 252 | 112 | 16 | 36 | 20 | 272 |
| Both | 200 ms | 252 | 23 | 105 | 36 | 109 | 361 |
| Both | 400 ms | 252 | 19 | 109 | 36 | 113 | 365 |

**FAIL** for fewer total starts with speculative work under every tested assumption. Even at 50 ms the combined policy issues 140 forecasts that do not become timely hits. Retention alone merits investigation. It reaches an illustrative 1.5 MiB at 64 KiB per entry. The combined model reaches 2 MiB. Both omit real queue ownership, cache copies, references and render resources. Do not activate either policy. First collect actual returns, verify pre-submission equality and bound the additional memory and lifetime cost.

### Archived waterline evidence

Core `0bbe7ac` introduced per-boot foam strength. `d227a59` binds this authoring source to the correct survey. A newer 087 Wade log had the same camera schedule and settlements as 083 Native, so the earlier column reader accepted both. At `e4a05ae` and `2ff59aa`, pass `--waterline` to [ColumnReplay](../../../Tools/Performance/Perception/ColumnReplay.py) for closed 086 Rim, 086 Edge and 087 Wade only. Check both 13-record builds, the clock and the exact shared history of 2,715 rim records. These identify the geometry experiment as a group. Maintain separate log, build and material provenance within it.

**PASS** for the seven private logs tested under both reader settings. 082 Windward and 083 Native passed only without the flag. The three waterline controls passed only with it. Neither 086 Contact nor 087 Partial passed either setting. The five controls agreed on every recorded key and population per settlement and all 14 calibrated views. All had 81 populated arrivals and 23 inferred removals. For the first high pose, the last of 19 arrivals occurred at simulation tick 332 on both 086 controls and 344 on 087 Wade and the two early controls. The 12-tick spread exceeds the six-tick [hindsight result](O11-083.md#hindsight-experiment). No causal performance conclusion follows across revisions.

**FAIL → PASS** · Seven checks initially failed in the four-draft rehearsal. The shared record decoder extracted by #50 had no access to the run identity. Moving the check to the reader before decoding fixed all seven. Tree `7c81441` combines `2ff59aa` on Core `0bbe7ac` with the three drafts listed above. It passed 515 current tests in 86 modules, 124 historical tests and five shared-budget simulations. The separate sprint run passed 24 focused tests. The later Core `f4088ce` v7 package smoke change was outside this source check.

**NOT RUN** for the live three-arm comparison, final renderer readiness, placement cost saved, native memory, visual comparison in motion, server or client qualification and packaged acceptance. The profiling lease remains busy. No opt-in forecast job or retention cache runs in production. Withdraw the extra recording with omission of `-TurnTrack`.

## 089 · Separate the waterline velocity correction

**FAIL → PASS** · The first combined rehearsal at Core `ea90478` rejected six proposal checks, including the separate P16 camera input. [MeadowReplay](../../../Tools/Performance/Perception/MeadowReplay.py) at `234c80d` accepts only the matching Horizon, creek, obstacle and foam revisions. The river now corrects sampled velocities near exposed rocks. Grass placement still uses the floor query with no stream output. It returns before the velocity correction. The cut proposal changed at one hunk offset, exactly two lines later. The key, stage, ordered plant and limb insertions are unchanged. Twenty-four focused checks passed. P16 has its own review in [#51](https://github.com/Kgray44/The-Unwritten-Lands/pull/51).

The earlier waterline classifier also accepted 089 Flow, which shares the same 2,715 foam rim records and five settlement frames as 086 Rim. [ColumnReplay](../../../Tools/Performance/Perception/ColumnReplay.py) now takes `--boundary` for 089 Flow alone. Require the consecutive packing and boundary records from the PIE build before the second drainage summary. The recorded 28,566 samples include 48 covered and 20 rim cases. Seventeen covered points had nonzero current before correction, with a 47.88453 cm/s peak. The corrected peak is zero. This signal is distinct from surface material colour and foam advection.

**PASS** · Across nine closed logs and all three settings, only 082 Windward and 083 Native passed the original check. Only 086 Edge, 086 Rim and 087 Wade passed the waterline arm. Only 089 Flow passed the boundary arm. 086 Contact, 087 Partial and 088 Flat passed none. File and build provenance remain necessary even with matching markers.

All six controls matched on 14 calibrated requests, population per key at five settlements, 81 populated additions and 23 inferred removals. At spawn, comparison against 089 found 4, 6, 2, 4 and 10 changed positions in the other runs in the order listed. Each was a swap between equal-priority mirrored keys at the settled eye. This does not prove a fixed eye throughout spawn. Preserve actual native order on ties. After spawn, the keys appeared in the same order. The last high-view arrival in 089 was at tick 332, twelve earlier than 087. Different builds and schedules prevent a speedup claim.

**NOT RUN** · A fresh observer run, validated renderer readiness, measured savings or owner acceptance. Keep all proposals off. Withdraw the diagnostic by omitting its patch and switches. Continue the stock-versus-observer comparison only under a free profiling lease.
