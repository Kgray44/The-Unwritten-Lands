# Project Weatherglass

**Design · 22 December 2026 · WG01–10**  
[Project overview](../PROJECTS.md) · [Environmental simulation](../15-ENVIRONMENTAL-SIMULATION.md) · [Ingenuity instruments](../Ingenuity/Instrumentation/README.md)

A walker should be able to answer “Is it always this windy?” by stepping off the path. The crowns still roar. Beneath them, a single fern shivers when a gap lets a gust through. A few metres farther on, the jacket hangs slack. At the lake, ripples are just beginning to cross the reflection of the ridge.

**Stillness is a feature.** A light breeze is the usual open-air experience. Make room for long stretches of calm, strong wind under clear skies, quiet rain, local storms and an aftermath that outlasts the clouds. An uneventful afternoon is a successful outcome.

## Find the right design

| Question | Read |
| --- | --- |
| What is happening at the mast, forest floor or riverbank? | [Atmosphere, shelter and consequences](Atmosphere.md) |
| How does one gust drive a glider, a sail and a mill? | [Living Air · field, instruments and ten tests](Living-Air/README.md) |
| What can an observer reasonably predict? | [Observations, forecasts and history](Forecasting.md) |
| How do we prove this in ordinary play? | [The Approaching Storm and qualification](Approaching-Storm.md) |
| What can I build, measure, transmit and automate? | [Instrumentation and Control](../Ingenuity/Instrumentation/README.md) |

## Three ways to enjoy the same afternoon

- **Wanderer.** Read the clouds, hear the canopy and open the journal for a plain-language local outlook. No station, wiring, calibration or survival upkeep required.
- **Explorer.** Take a barometer up a ridge, put a rain gauge upstream or carry a receiver aboard a boat. Compare sites, keep a field sketch and decide whether to travel.
- **Engineer.** Build an observatory. Receive remote observations, record a pressure trace and drive a gate from an upstream measurement. A player can bypass the circuitry with an assembled controller or open it and change the parts.

These are ways to interact, freely mixed in one shared world. A novice and an engineer can watch the same storm through the same window.

## Responsibility and starting point

[Guide 15](../15-ENVIRONMENTAL-SIMULATION.md) already defines a world clock, exposure, wind toward travel, local response and water forcing. [Horizon.h](../../Source/UnwrittenLands/Horizon.h) exposes island samples, climate transitions and wind/rain controls. [Confluence C0](../33-CONFLUENCE.md) identifies a wetness-based runoff proxy. Preserve those working paths while introducing each measured replacement. Existing motion, developer controls and local tests do not qualify the new phases.

| Owner | Gives and receives |
| --- | --- |
| Core and the shared clock | Own world identity, time, authority, save admission, replication and release. Take season, sun and calendar from the shared time system as Solstice arrives. |
| Weatherglass | Develop regional weather, precipitation and event history. Resolve local velocity and density through [Living Air](Living-Air/Sample.md). Publish one field and a separate forecast product derived from observations. |
| Terrain, Verdant, Homestead and world editing | Supply elevation, canopy structure, occluders and openings. Invalidate affected shelter when trees fall, doors move or terrain changes. |
| [Confluence](../33-CONFLUENCE.md), lakes and soil | Accept water once and report actual flow, levels, wetness and inundation. Air motion alone cannot declare a flood. |
| [Zephyr](../57-VERDANT-II-ZEPHYR.md), [Radiance](../71-RADIANCE-ATMOSPHERE.md) and audio | Render source-based particles, shafts, surfaces, sound and shelter. Preserve quiet intervals and a shared phase across quality levels. |
| Ingenuity and [Explorer’s Journey](../37-EXPLORERS-JOURNEY.md) | Measure the field through one instrument model. Journey owns the player’s observation and privacy. Ingenuity owns physical transducers, signals, recording and actuation. |
| Sailing, gliding, wildlife, characters and machinery | Sample at the actual sail, wing, animal, cloth or rotor. Apply their own response and limits. Return accepted physical effects through the owning system. |
| Wayfinder and World Rules | Present outlooks, instruments and editable settings with units, defaults, consequences and permissions. Keep visual preferences local. |

## Delivery sequence

[Living Air](Living-Air/README.md) is the shared local air system within these ten phases. [LA01–10](Living-Air/Qualification.md) are cross-project acceptance cases. Keep Kestrel 03 as the flight application. Prove one ridge and one sheltered mast before claiming wide coverage.

Each row has a separate proof. An earlier playable improvement can ship while later work continues. WG01–02 should be visible before the observatory exists.

| Phase | Deliverable | First proof |
| --- | --- | --- |
| WG01 | Shared state, light-breeze defaults and true calm | At rest, grass, cloth, probes and wind audio settle. Saved event phase survives a restart. |
| WG02 | Terrain, canopy, structures and traveling gusts | Compare crown, floor, gap, clearing and lee at one time. Follow one gust across the route. |
| WG03 | Temperature, moisture, pressure, fronts and cloud development | Explain two different outcomes from similar falling pressure. Show clear wind and still rain independently. |
| WG04 | Rain, snow, fog, wetness, surface response and particles | Walk inside, watch runoff outside, then see dripping, drying and settling after the shower. |
| WG05 | Catchment forcing, floods, damage and persistent debris | Upstream rain reaches a dry downstream crossing later. Recover one uniquely identified fallen limb. |
| WG06 | Authoritative sample access for instruments | Handheld and mounted instruments agree within their stated errors when co-located. Test a bad mounting site. |
| WG07 | Engineering responses | A measured gust protects a working mill. A broken signal is distinguishable from calm. |
| WG08 | Distributed observation coverage | A distant powered gauge reports before a local one. Losing its link changes available knowledge. |
| WG09 | Regional maps and probabilistic outlooks | Issue, freeze and score forecasts on unseen weather histories. Show uncertainty and missing coverage. |
| WG10 | Records, endurance, persistence and co-op | Rejoin mid-storm, cross a regional boundary, revisit the aftermath and compare historical records. |

## World creation and tuning

Offer **Tranquil Wilderness**, **Living Seasons** (default), **Maritime**, **Mountain Wilderness**, **Stormlands**, **Expedition** and **Custom**. A preset expands to visible settings with individual and full reset. Basic controls select a feel. Detailed controls expose ranges and frequencies. Experimental controls can override the physical model, clearly mark altered rules and offer **Reset to realistic**. Retain the world's rule revision with each event.

- **World settings.** Dynamic or fixed conditions, time progression while away, climate, season strength, mean wind, calm intervals, gusts, fronts, storm frequency and severity, precipitation, fog, snow, flood limits and drainage. Fixed weather still respects shelter.
- **Consequences.** Separate natural debris and tree failure from damage to equipment, vessels and buildings. Default to natural aftermath with player homes protected from catastrophic loss. Explain what a change affects before applying it. Lowering damage does not erase a storm or refill a reservoir.
- **Information.** Forecast horizon, assistance, units and instrument complexity. A wider outlook retains uncertainty. Local display settings control particle budgets, flashes, contrast, sound and motion independently of world forces.
- **Authority.** Only the host or an authorized role changes shared rules. Announce changes, blend transitions where practical and mark affected outlooks. Keep accelerated demonstrations and forced test weather isolated from ordinary saves.

Follow [shared integration](../43-EXPANSION-INTEGRATION.md) and [playable progress](../34-TANGIBLE-PLAYABLE-PROGRESS.md). A stage earns credit for what was tested, with its exact revision and route.
