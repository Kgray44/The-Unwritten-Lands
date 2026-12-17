# O05 · Rain contact bounds

Optimization · `codex/optimization-release-window`, Core 070 `48bab62` and 071 `906db1f`. [Campaign](README.md) · [O05](O05.md). Offline qualification of Core's existing early rejection, no change to the query, the weather field, player state, timing or render path.

**PASS** for 17 rain reader tests including five new rejection and paired controls. [WetRain](../../../Tools/Performance/Qualification/WetRain.py) accepts 069 triples and 070 quartets. Each issued opportunity is blocked for lack of two free fragments, skipped before the query or probed. Verification still probes rejected tickets. Per-world counter deltas must leave enough non-rejected attempts for every observed creek and ocean contact. Spare pairs after expiry limit additional successful pairs. They do not limit the number of missed probes. Diagnostics reject stale, missing, mixed or contradictory records.

## What changed on the same deterministic route

The candidate skips queries on rejected tickets. Its control uses `-VerifyWaterBounds` and executes those queries. Bind by command and compare every cumulative checkpoint in both directions, including frames, capacity, peak quads, ground, character, rejected, blocked, recoverable and contact counts. The sky route additionally matches walking distance, pitch and wetness readings. The tidal pair is a five-view screenshot review. Keep both pairs outside the FPS series.

| 070 recordings | Reports per arm | Active samples | Queries candidate / control | Skips | Creek / ocean | Peak beads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Sky / FullSky | 10 | 981 | 1,029 / 1,282 | 253 | 0 / 0 | 0 |
| Water / Control | 13 | 1,370 | 1,325 / 1,325 | 0 | 484 / 714 | 29 |

Sky avoided 19.73% of probes and kept 5,417 ground and 200 character contacts. No verified query triggered the visible-contact assertion. Tidal avoided none. Neither pair exercised both skips and positive water contacts. All four had zero blocked requests. Do not infer GPU savings, identical pixels or a sustained rate from counts.

For 070-Host, the last enclosed host and peer checkpoints were at raw 455 and 453, active sample 360. Host used 552 queries out of 605 and peer 543 out of 596. For 071-Host (132526), raw 604 and 603 at active sample 480 gave 604 out of 662 and 594 out of 652. All four had zero water hits. These counters are cumulative through a checkpoint, not a complete CSV interval. Keep 071-Trace excluded, including its positive post-stop records.

## Reproduction and next test

Run from the source root with each pair of closed logs.

```text
python -B -m unittest Tools.Performance.Qualification.TestBoundPair Tools.Performance.Qualification.TestWetRain Tools.Performance.Qualification.TestRainFrames
python -B -m Tools.Performance.Qualification.BoundPair sky <Sky> <FullSky>
python -B -m Tools.Performance.Qualification.BoundPair tidal <Water> <Control>
```

**NOT RUN** for mixed positive-contact and skyward rejection on one matched route, visual equivalence, independent clients, per-query costs, memory savings and packaged performance. Core can repeat an identical shoreline walk with a pitch sweep through the water envelope in both arms, then measure without screenshots or verification queries. Withdraw these offline readers for rollback. No setting or production asset changes.
