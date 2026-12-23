# 57 · Zephyr · V7

[Verdant II](54-VERDANT-II.md) · [Environment integration](58-VERDANT-II-INTEGRATION.md) · [Qualification](59-VERDANT-II-QUALIFICATION.md) · [Start V7](60-VERDANT-II-LAUNCH.md#v7-zephyr)

**Goal.** Stand still for a minute. A gust reaches a particular crown, a leaf breaks free, rolls edge-on, drifts behind a branch and catches near a log. In an exposed clearing, a few seeds ride the same gust farther. Quiet intervals are part of the effect.

> **Visible air.** Use [Physical Light](77-RADIANCE-III.md) to compare sheltered pollen and seed drift against an exposed edge and wet bank. Weight local sources by season where available, wind and humidity. Check shade, backlight, overdraw and trails before increasing density further. Compare lag and sway at the tip, intermediate crown and sheltered floor under the same gust. Check displacement bounds, anchored leaf release height and travel time from the taller source. Keep particles out of the foliage closure mask.

## Radiance collaboration

V7 keeps detailed debris, emission and source ownership. Compare the existing visible pool with a bounded fine layer under [guide 71](71-RADIANCE-ATMOSPHERE.md). Record visible density in light and shade, origin, quiet intervals, wet suppression and overdraw. Treat population ranges as experiments. Preserve natural pauses and avoid duplicate insects or a second weather simulation. Review [RQ04 and RQ08](74-RADIANCE-QUALIFICATION.md).

## Start with the current renderer

Inspect the admitted Zephyr, Drift, Blade and Underlight components, Arbor's shed points and any latest local return. Trace actual parent selection, material binding, wind, local weather, ground samples and residence limits. Preserve working procedural geometry. Evaluate Niagara for a specific capacity or appearance gain after checking installed support, native dependencies, cook, quality fallback and cost. Core admits any shared module, plugin or material changes. No mandatory renderer migration.

## Effects by setting

| Setting | Source and motion | Negative control |
| --- | --- | --- |
| [Hanami · Blossomfall](Hanami/Blossomfall.md) | Ripe sprays shed in waves. Compare crown wind with sheltered roots, boot scatter, wet clumps, bank capture and floating petals. | Bare or spent branches stay quiet. Changing detail cannot restart the shower or create inventory. |
| Hardwood grove | Parent-sourced leaves detach, flutter, turn edge-on, descend and settle against ground or wood | No broadleaf emission from a pure spruce crown |
| Conifer shelter | Occasional needle or short spray, localized shaft dust and small insects | Avoid permanent visible glitter or snowfall |
| Meadow | Seed heads lift in gusts, pollen follows air, brief pollinator visits and grass disturbances | Suppress dry loft during soaking rain |
| Humid clearing at dusk | Gnats, sparse fireflies and localized mist where appropriate | Bright, exposed midday should differ |
| Post-storm canopy | Interception on occupied crowns, delayed drips, occasional shedding after a gust or brush | Open sky and a dry crown cannot drip equally |
| River and pond | Insects over sheltered water, surface contacts, floating leaves, twigs and localized spray | Still water cannot inherit invented fast current |
| Exposed ridge | Dust, grit and windborne fragments in dry exposed pockets | Suppress where wet or sheltered. Reserve snow for supported climate |
| Footfall or brush | Nearby dry litter scatters once and loses energy, nearby insects scatter, wet leaves shed droplets | No repeat bursts while stationary or on distant tiles |

## Implementation sequence

1. **Z1 · V06/V11.** Contrast a sheltered parent crown with one open flowering patch. Read actual accepted species, stage and contact points, shared clock, wind vector, gust phase and available sunlight. Use bounded source slots and patch-relative anchors. Check motion in calm, wind and the return to calm. Track release frequency and visible lifetime.
2. **Z2 · V12.** Sample recent wetness at occupied points. Drive collection, retention and delayed release without a second weather simulation. Test dry, sustained rain, stopped rain, gust and dry recovery. Bound retained history and clear it on invalidation.
3. **Z3 · V13.** Use authorized fitted surface, wet bounds and local velocity. Carry floating litter with flow, allow bank capture and pooling, retire on invalid coverage. Reuse existing contact/ripple owners. Avoid duplicate foam, fictitious mass transport or changing water queries.
4. **Z4 · V15.** Blend responses with Ecoregions and realized canopy. Tie insect glints and seed loft to sheltered terrain or eligible flowers. A distant patch must not follow the player's head. Wilds retains persistent and interactive animals.

## Next field comparison

Use the existing branch fragments, droplets, gnats and surface drift as controls. In the optional lupine trial, show one weather-sensitive pollinator approaching an actual registered bloom, retaining the correct flower while it moves and departing when conditions change. Remove or invalidate the source and verify safe release. Coordinate persistent creature ownership with Wilds. Pair a flower patch with a flowerless site.

Capture an uninterrupted 30–60 seconds from an ordinary stationary camera for each changed setting, with a separate moving pass. Compare dry calm, moderate wind, gust, rain and recovery using a consistent timeline. Record source, trigger, first visible response, scale, contrast, drift and quiet recovery. Show a released leaf reaching cover, a lifted patch of litter or windborne seeds, and delayed canopy drip where relevant. A simulation counter cannot establish visibility. Repeat the timing section without capture, measuring the combined effect load, transparent overdraw, saturation and teardown.

## Resource and continuity contract

- Separate stable world inputs from local cosmetic realization. Two observers may see different individual specks. Shared weather, meaningful disturbances, habitat, contact and authoritative objects must agree. No network message, actor or independent tick per leaf.
- Set measured per-view and combined caps for active sources, burst rate, particles, updates, vertices, collision probes, sound events and retained bytes. Track attempted, admitted and dropped effects. Avoid per-frame asset loads and whole-world scans. Prefer batched updates and pooled buffers.
- Bound elapsed-time catch-up after a hitch, pause, travel or loading screen. Drop stale work. Do not replay missed bursts. Fade on cull where useful, reset on world replacement and release resources on teardown. Protect first-person sightlines, camera focus, photo framing and reduced-motion preferences.
- Compare identical conditions with the changed effect disabled. Record visual motion, overdraw, frame and GPU tails, resident memory, wind correlation and teardown. Test two views, rapid turns, return, invalid parent, exhausted pool, interrupted load and long idle. Preserve silence or still air as a valid result.
- Hand off source and effect dependencies, exact Core hook, capture and timing references, unresolved clipping or repeated trajectories, fallback and rollback. Label a source-only study separately from a visible packaged effect.

## A gust crossing a gap

Advect seeds and leaves with the local vector, drag and settling. Read a shared gust phase at the crown, gap and understory. Keep fine visual flutter separate. Fewer sprites must leave physical shelter, airspeed and machinery unchanged.

[Living Air · world responses](Weatherglass/Living-Air/Consumers.md)
