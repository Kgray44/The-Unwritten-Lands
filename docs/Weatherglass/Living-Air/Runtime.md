# Shared time, performance and World Rules

[Living Air](README.md) · [Samples](Sample.md) · [Compass](../../Compass/README.md) · [Continuum](../../Continuum/README.md) · [Field tests](Qualification.md)

## One authoritative history

Standalone owns its local world. In co-op the host owns weather epoch, accepted environment changes, physical parameters, rule transitions, movement outcomes and event identities. Clients send pilot and device intents. Never accept client-provided lift, temperature, exposure, position correction or sensor truth.

Replicate a compact recipe, relevant revisions, stable event IDs, start and end times and bounded corrections. Reconstruct on a synchronized simulation clock where tolerances allow. Where exact reconstruction is unsupported, send accepted samples or corrections for the affected window. Never stream a dense 3D world field each frame. Use a common timestamp and snapshot for a batch of air, terrain and surface queries.

Prediction retains the rig, deployment edges, controls, line generation, environmental snapshot identity and point samples or replay inputs needed for each accepted step. Reconcile from the authoritative state. Avoid combining moves across a weather change, landing, tow release or deployment boundary. Replay cannot issue a second sound, work debit, harvest, equipment transfer or discovery. Late observers inherit an in-progress gust and wing phase without restarting either.

## Data lifetime

| Data | Retain | Rebuild or discard |
| --- | --- | --- |
| World and weather | Seed, generation, field schema, supported model version, rules revision, clock epoch, front phases, origin and accumulated heating or equivalent resumable state | Derived grids, transforms, expired cosmetic wisps and distant detail |
| Active influence | Stable ID, origin, timing, intensity history and drift sufficient to reproduce position and remaining life | Local lists and acceleration structures. Recover overlap before admitting neighbouring queries. |
| Physical surroundings | Accepted edits, structure and canopy revisions, door state and surface provenance with the relevant owners | Shelter masks, visibility traces and tile neighbourhoods |
| Player and machine | Existing equipment, line, safe recovery, controller, shaft and observation histories with their owners | Local UI animation, transient sound, variometer filter and speculative work |
| Personal options | Local units, steering, centering, smoothing, tone and cue preferences | Temporary debug overlays and forced weather in test profiles |

On reload, restore time and physical revisions before sampling. Preserve older horizontal-only worlds through a versioned compatibility adapter. If a feature is disabled, keep the legacy wind and preserve stored data for return. An airborne save uses the accepted movement recovery policy. Do not spawn a replacement wing, duplicate a basket, manufacture footing or reuse an old tow grant.

Split elapsed intervals at actual weather, geometry, power and rule events. Use [Continuum](../../Continuum/README.md) to advance remote machinery under the same history and limits. Do not multiply an average wind speed cubed by an entire season to settle turbine production. Compare integrated finite work and storage saturation against a stepped reference. A region becoming visible cannot trigger catch-up twice.

## Bounded work

- Cache low-frequency terrain derivatives, fetch and shelter by stable world-space cell, physical scale, direction band and input revisions. Interpolate across direction wrap, height and neighbouring cells. Keep a halo at least as wide as the relevant influence. Bound lifetime and total memory.
- A committed door, earthwork, canopy, water or structure change invalidates the footprint and affected lee, including neighbouring tiles. Rotate or rebuild the downwind dependency when direction changes. Discard stale asynchronous results. Until replacement, expose the documented degraded state. Never create a one-frame impulse at the seam.
- Separate the regional update cadence, local gameplay queries and cosmetic interpolation. Bound active events, candidate evaluation and samples per device. Retain gameplay resolution under visual load. Pool frequently used scratch storage. Avoid one scene trace per leaf, thermal or pilot per rendered frame.
- Request physical coverage for distance traveled over observed high-percentile readiness latency plus margin and wing reach. Include turn and abort envelopes, independent downward reach and rapid approach. Protect the union for separated players. [Living Lens](../../27-LIVING-LENS.md) may reduce optional visuals first. Hiding terrain, changing wind or silently slowing one pilot cannot fill a collision gap.
- Profile idle, one pilot, two distant pilots, grouped boats, a forest, gust front, many rotors and terrain edits. Report p50/p95/p99 query and frame cost, peak samples, cache hit/miss, stale rejections, allocation, memory, traffic, fallback duration and corrections against a pinned horizontal-only baseline. Set budgets on the target hardware before judging results. Offline throughput is not frame time.

## One settings definition

[Compass](../../Compass/World-Creation.md) owns registration, help, search, unit display and reset. [World Rules](../../World-Rules/README.md) governs shared effects. Keep the seven Weatherglass presets and independent category depth. Let the player use manual flying and assisted sailing together.

| Scope | Choices | Guardrail |
| --- | --- | --- |
| Basic shared | Existing weather preset, ordinary breeze and calm intervals, seasonal progression and storm exposure | Start at Living Seasons. Show who can change conditions and what companions will notice. |
| Detailed shared | Supported ridge response, thermal occurrence and strength, turbulence, shelter and gust variability | Show units, bounds, defaults, dependencies and a before/after site example. Preserve natural stillness. |
| Experimental shared | Controlled overrides of supported density, gravity, lapse behavior and lift limits through the existing physics registry | One effective value per quantity. Validate combinations atomically, flag altered worlds, retain provenance, offer Reset to realistic and restore a coherent revision. |
| Personal | Units, variometer, assistance and cue detail, smoothing, remaps, HUD, sound, contrast, reduced motion and particle budget | Preserve saved preferences. A preference cannot modify another player's weather or hide authoritative motion. |
| Developer | Field probes, replay, vector slices, controlled wind reversal, frozen time and thermal isolations | Private profile, explicit overlay and no ordinary progression, forecast, save or achievement writes. |

Authorize and validate a whole shared change before committing it. Reject unsupported values with an explanation and retain the prior state. Apply at a named simulation edge, blending compatible transitions and deferring incompatible ones to a safe boundary. Announce effects on airborne players, active machinery and forecasts. A reset restores the intended realistic rules, never rewinds spent energy or erases physical consequences.

## Integration and fallback

1. Pin the baseline, consumer list, file owners, data boundaries and control route. Keep test fixtures opt-in and preserve normal gameplay.
2. Compare the new query in shadow mode. Migrate Kestrel first with layer switches and one force owner. Retest the original calm, jump, cruise, bank, flare, low opening, stow and recovery paths.
3. Switch each additional reader only after its legacy shelter, gust and density path is accounted for. Compare lag, units, coverage and failures at the same revision. Keep unmigrated readers usable.
4. For rollback remove optional layers at a safe tick, settle pending impulses and controller work once, restore the compatible query and invalidate mismatched caches. Verify the prior world loads and resumes. Core retains integration, packaging and release authority.
