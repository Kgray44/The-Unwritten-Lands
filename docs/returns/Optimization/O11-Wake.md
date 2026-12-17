# O11.6 and O11.8 · Weather reconstruction on wake

**PASS for 12 offline tests.** Core 070 `48bab626f31809b18927bc1703a9a422669d239c`, closed 070-Host and 070-Sky references. Run `python -B -m unittest Tools.Performance.Perception.TestWake` from the repository root. No runtime changes or new game mechanics.

**NOT RUN** for an engine dormancy trial, physical or audio continuity, per-connection traffic, independent clients or dedicated server. This is supporting evidence for P11/P12/P14. It does not qualify any of them or establish an optimization.

## What survives a gap

`Wake.py` evaluates a subset of Core's existing weather transition from an immutable snapshot on authority time. It uses the nominal scripts in `Content/Python/Companion.py` and `RainWalk.py`. The paired Tempest clock starts at face selection. Sky uses its separate game clock. Neither uses wall time, camera heading or CSV row numbers.

- **Analytic phase.** `CoastClimate.cpp`, `CoastClimate.h` and `WindRamp.h` integrate a smooth wind ramp from the stored CloudTravel and WindEpoch. Retargeting snapshots the current wind and accumulated travel, leaving the independent swell epoch intact. Nominal Tempest uses an 8 s face transition, 4.4 s initial wind ramp, 14.4 s sea response and 2 s wind adjustments at 4.8 and 7.8 s. The fixture reaches calm and then 17.709 m/s with swell 1.8148 at 12 s, consistent with both logged 17.709 / 1.815 samples. Integrated travel is 21.24 equivalent seconds. Multiplying final wind scale by time would give 33.6. An independent integral over the cubic segments checks the phase.
- **History-dependent moisture.** `CoastRain.h` advances wetness in up to 64 midpoint bins per changing front, then applies the settled exponential tail. A reversal preserves moisture at the command and starts a new ramp. The six Sky targets are .52, 1, 0, .52, 1 and 0. At 24 s the synthetic sample is dry overhead with wetness .68244. The archive reports .683. The seven wetness checks allow .002 absolute error for rounded observations and scheduled versus actual command times. This tests the shared rain envelope, excluding local shower noise and visible droplets.
- **Insufficient endpoint data.** The O05 `RunupClock.step` mirror of `Island.cpp` gives 83.2 cm after targets of 84 and 21 cm at one-second intervals from 21 cm. One two-second update with just the final target gives 21 cm. Preserve intervening high water in a trusted state or keep advancing it. This synthetic counterexample concerns a cosmetic wet line only.

The continuous reference consumes commands as they occur and samples at 10 Hz through 1,800 simulated seconds, with extra fractional checkpoints. At twelve checkpoints per script a dormant receiver applies only due commands in sequence and evaluates once. Both paths use the same equations and agree exactly within this Python model. The tests also exercise zero elapsed time, a shifted clock, an independent drying constant and an independent travel integral. Python uses O05 float rounding for rain and wetness with double-precision interpolation elsewhere. This is neither native bit parity nor a real-time soak.

## Authority and repair

The existing engine replicates transition snapshots. The fixture's ordered delivery tests model a possible recovery contract for missing history. They do not add a second replication system. A trusted snapshot includes the active ramps, history, world lifetime, slot, reconnect generation, time and last included command sequence. Authority supplies the new completed sequence separately. A receiver cannot detect a missing final command from the received list alone.

`wake` sorts by contiguous sequence, tolerates exact duplicates, ignores committed deliveries and rejects conflicting pending duplicates. Missing interior or tail events, stale sessions, future commands, declining times and batches over 32 deliveries require a fresh authority snapshot. The prior snapshot remains unchanged. Do not retire safety-critical state while repair is pending. The bound is a fixture limit. It provides no evidence of live packet capacity.

`interest` converts trusted, already classified integer region pairs into the 32 connection bits used by the Perception channel contract. It is bounded to 256 entries per input set. It covers negative coordinates, overlapping players, disconnect and causal regions with no viewers. A region present with mask zero remains required by authority. Full recipe, overrides, world identity, active session validation and swept physical tests remain upstream. No client camera or graphics setting enters this union.

**Next check for Core.** Record authority transition epochs, travel and moisture immediately before a permitted diagnostic pause and after resuming a local cosmetic observer. Compare both roles at the same server timestamp across a reversal and late join. Keep the authoritative simulation, collision, audio, contact events and persistence live throughout.
