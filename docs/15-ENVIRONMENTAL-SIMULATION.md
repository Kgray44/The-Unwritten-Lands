# Shared environmental simulation

[One shared environment](SYSTEMS.md#the-landscape-from-seed-to-return-visit) · [Solstice](Solstice/README.md) · [Weatherglass](Weatherglass/README.md) · [Zephyr](57-VERDANT-II-ZEPHYR.md) · [Resonance](Resonance/README.md)

[World generation](03-WORLD.md) · [Water](06-WATER.md) · [Visual tests](13-VISUAL-FIDELITY.md)

A gust crosses the ridge. Tall grass responds first, branches bend more slowly, and wind noise rises on the exposed side. The water inside the cove stays calmer than the open sea. Build that small sequence before attempting a full weather simulator.

> **Canopy shelter.** Feed local air, wetness, airborne material and sound from shared stand, terrain and weather signals. Under [79](79-FOREST-INTEGRATION.md), separate stable growth inputs from time-varying shade and player-local visual responses. A passing cloud cannot regenerate the stand.

## Project Weatherglass · 22 December 2026

[Weatherglass](Weatherglass/README.md) extends this contract into local weather, storm consequences and forecasts. Preserve the shared clock and horizontal wind convention. Add [height-dependent exposure](Weatherglass/Atmosphere.md), quiet intervals and traveling gusts before tuning individual renderers. The [first walk](Weatherglass/Approaching-Storm.md) compares simultaneous crown, floor and open-air responses. Separate physical values, [instrument readings](Ingenuity/Instrumentation/Instruments.md) and [forecasts](Weatherglass/Forecasting.md). A calm visual fallback for an unavailable field cannot become a valid sensor reading.

## Radiance · local response to shared conditions

[Atmosphere](71-RADIANCE-ATMOSPHERE.md) consumes the existing clock, sun, cloud movement, shelter, local wind, wetness, rain, habitat and surface state. Correlate a moving cloud gap with its ground lighting and a gust with airborne seeds. Per-view density, scattering quality and [display calibration](72-RADIANCE-SPECTRUM.md) may vary without changing the shared simulation, visibility rules or authoritative contacts. Keep detailed debris with Zephyr.

## First implementation

1. Give the world one editable environment profile, a clock and an authority-owned weather state. Start with a wind vector, one travelling gust and a constant sun. Standalone owns its own state. Keep instances scoped to their Unreal world so separate PIE worlds cannot overwrite one another.
2. Expose a sample query with world position and simulation time. Provide an explicit calm default when a layer is unavailable. One adapter publishes bounded, interpolated parameters to materials. Other adapters feed foliage, water, audio, particles and lighting as those systems arrive.
3. Demonstrate a shared gust in grass, trees and surface ripples. Add matching wind and surf audio when assets are available. Include a sheltered patch and an exposed crest. Keep existing systems working if one consumer is absent.
4. Add gradual weather transitions, rain accumulation, drying and local shelter in later passes. Keep the first ocean playable throughout.

## Proposed sample contract

| Input or output | Units and convention | Ownership |
|---|---|---|
| Position, time | Convert Unreal centimeters to meters once at the boundary. Simulation seconds since a shared epoch | World adapter |
| State identity | World ID, weather profile revision, event seed, start and duration | Authority |
| Wind | Preserve XY in m/s **toward** travel. Living Air adds optional vertical velocity in m/s positive up, explicit validity and a separate normalized gust envelope in [0,1] | Weather model |
| Local exposure | [0,1] shelter factor, with 0 fully sheltered and 1 exposed | Terrain and canopy field |
| Precipitation and cloud | Normalized intensity and coverage in [0,1] | Weather model |
| Wetness | Accumulated surface response in [0,1], distinct from instantaneous rainfall | Surface model |
| Light and air | Direction to sun, normalized cloud attenuation, optional temperature in °C and fog profile | Atmosphere |
| Water forcing | Local wind over the surface, open-water exposure and elapsed forcing time | Weather supplies inputs, water owns wave state |

Use an editable Data Asset for defaults and response curves. Keep scenario overrides in a development profile, outside authored world content and player saves. An artist should be able to tune grass stiffness without changing wind speed or boat behavior.

## Response model

- **Travel.** For nonzero horizontal wind, evaluate the gust at simulation time minus the distance projected onto the gust direction divided by positive travel speed. Choose a fixed world-space origin. At zero speed disable travel and retain a stable direction. Avoid dividing by zero or restarting phase at tile edges.
- **Shelter.** Sample a coarse exposure field from terrain and vegetation. Smooth boundaries across cells. Apply local variation in world space. Nearby blades should move together without identical timing. Use stable per-instance variation. Keep roots stationary and reduce high-frequency motion in the distance.
- **Lag.** Smooth each response with a blend weight of `1 - exp(-dt / tau)` for positive response time tau in seconds. Snap deliberately for zero tau. Grass reacts quickly, trunks more slowly, and swell can continue after wind dies. Expose each response time independently.
- **Wetness.** Integrate rainfall and drying over elapsed time, clamp to the valid range and vary drainage by surface. Rain can end while rocks remain damp. Drive roughness, darkening, droplet effects, footsteps and ambience from the appropriate input. Avoid puddles on vertical walls.
- **Sea.** Let wind influence short ripples and whitecaps before large swells. Blend profile changes without phase jumps. Use the water system for wave height, current and buoyancy queries. Wind speed alone does not define currents.
- **Sound and visibility.** Blend sheltered and exposed audio using listener location. Keep cloud lighting, precipitation, fog and spray consistent with the same event. Camera switching must preserve weather phase.

## Wind and water as performers

[Cadence environmental instruments](Cadence/Machines.md#music-made-by-the-landscape) use the same timed wind, exposure, rain and flow as nearby trees and machinery. Compare an exposed harp with a sheltered one. Drive from local crosswind and retain decay through calm. Publish one positioned source for Resonance. A muted listener changes no excitation, water exchange or mechanical work.

## Authority and cost

Replicate compact event parameters, profile identity, authoritative time and any persistent gameplay state needed on join. Reconstruct cosmetic motion locally. A late joiner needs current accumulated wetness or sufficient history to reproduce it. Gameplay reads authoritative samples regardless of graphics preset. Persist the weather epoch or elapsed simulation time with an explicit pause and reload policy. Avoid a network update per leaf or per frame.

Start with shared low-frequency updates, spatial caching and interpolation. Bound cache lifetime by active regions. Compare costs with wind disabled for diagnosis, then restore full effects for acceptance. Measure the difference in the forest, at the ridge and over water. Increase update frequency only where motion or gameplay requires it.

## Rehearsal

| Scenario | Expected observation |
|---|---|
| Calm, then one directional gust | Grass leads branches, sheltered trees respond less, ripples align, sound follows exposure |
| Rain begins and ends | Lighting and visibility transition smoothly, surface wetness persists and fades |
| Cross a tile, change camera and return | No spatial seam, duplicate event or phase reset |
| Replay at two frame rates and on two presets | Comparable large-scale event timing and unchanged gameplay samples |
| Reload or join mid-storm | Shared event and elapsed phase agree within recorded tolerance, local particle details may vary |

Record which consumers exist, which were observed and which are pending. Multiplayer remains a separate test, with solo progress allowed under the [project policy](04-PLAYER-NETWORK.md).

## 2026-12-18 · Tangible playable progress

Make shared weather physically legible in normal play: coherent grass, branch, hair/cloth, ripples/waves, rain, surface wetness and drying, light and spatial sound. Differentiate sheltered versus exposed wind, stream/rapid/shore/wave sounds and rain by supported surface; no independent cosmetic weather clocks. Compare calm to gust to rain and recovery across the Five Faces in moving captures, with observable feedback and measured costs. Preserve history across camera-away/return and quality changes; no fake data or inferred physical state. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Shared environment now has consumers for habitat/activity, garment exposure, shelter/interior sound/light/rain, lanterns, wind-powered machines, waterborne craft and field instruments. Use one authoritative time and query; declare available measured vs inferred quantities, preserve forcing/history while unseen. Landscape owns proposed exposure/vegetation/geology, Core approves environmental/shelter hooks; wildlife and machinery do not create independent weather clocks. Compare Five Faces and actual relevant interactions. See [guide 43](43-EXPANSION-INTEGRATION.md).

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Wind devices consume actual shared Core environment samples, not independent weather; machine fluids, exposure, load/reactive motion and shelter remain physically and visually consistent, with bounded supported fidelity and no invented generation.

## 2026-12-19 · The Living Wilderness

Separate persistent habitat and historical disturbance from current rain, gusts and local motion. Use [58](58-VERDANT-II-INTEGRATION.md) to bind shelter, foliage, listener and water contacts. One source per event, with invalidation on travel and bounded recovery after pause. A local effect cannot move an authoritative object or create wildlife.

## Air above the canopy

[Living Air](Weatherglass/Living-Air/README.md) is the local atmosphere within Weatherglass. Use its [sample contract](Weatherglass/Living-Air/Sample.md) for height, frame, density, age, source revision and unavailable layers. Return the composed vector and separate explanations. A missing layer falls back explicitly. No second gust, shelter, weather clock or consumer-specific lift field.

[Kestrel](96-KESTREL-FLIGHT.md) uses the existing horizontal wind toward travel in m/s. Add an optional vertical velocity, positive up and zero when absent. Keep the existing horizontal contract for other consumers. Resolve gust and exposure once at shared position and time. Compare the same windward face before and after wind reversal. Client mist, foliage animation and effect quality never supply pilot forces.

## When weather leaves something behind

For [Artisan](130-ARTISAN-CULTIVATION.md), only an accepted event changes finite stock, exposed sediment or a growth interval. Deduplicate debris across streaming boundaries. Supply the same local wind and shelter to the [ridge harp](131-ARTISAN-MANUSCRIPT.md) and nearby foliage. A quiet instrument must decay naturally and respect personal mute.

## Calendar, local conditions and listening · 22 December 2026

[Solstice](Solstice/README.md) derives sky and season from the shared clock. Weather supplies actual local conditions. Feed the same sheltered sample to [Vitality](Vitality/README.md), [Harvest](Harvest/README.md), [Ember](Ember/README.md) and [Succession](Succession/README.md). [Resonance](Resonance/README.md) renders wind, rain and propagation using real openings and listener position. Test a storm outside, under canopy and through a cottage door while the clock and admitted water volumes remain consistent.
