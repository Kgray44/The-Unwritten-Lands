# Project Solstice · Astronomy, calendars and seasons

**Design · 22 December 2026 · SO01–SO06** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

A sailor takes a star bearing over a dark ridge. At dawn the ridge casts a shadow across a frozen inlet. In spring the lake thaws and the first cherry petals appear. The sky, the map, the ice and the journal should all agree on where and when that happened.

## Set the pace

Start with a **90-minute real-time day** and offer **seven to fourteen game days per season** as the recommended range. Use seven as the initial short-year preset and fourteen as the slower alternative. Time values below assume equal seasons, no skipped time and a running world. With fourteen days the final two columns double.

| Full day | Seven-day season | Four-season year |
| --- | --- | --- |
| 30 minutes | 3.5 hours | 14 hours |
| 60 minutes | 7 hours | 28 hours |
| 90 minutes | 10.5 hours | 42 hours |
| 120 minutes | 14 hours | 56 hours |
| 180 minutes | 21 hours | 84 hours |

Show the resulting sunset duration, season and year before applying. Offer independent day and night pacing through a continuous mapping between civil time and simulated solar position. Preserve dawn and dusk and avoid a speed jump at twilight. Keep a photographic sunset long enough to frame, change lenses and try again. Changing pace starts at the current instant. Keep physics steps, network timeouts and real-time player controls independent of calendar speed. Declare game-time versus physical seconds for each process.

## One sky over every region

Core supplies one monotonic simulation timeline and a versioned calendar mapping. Derive date, day fraction, latitude and longitude convention, north, axial tilt, year phase and lunar phase from the world profile. Compute local solar altitude, sunrise and sunset azimuth, twilight and day length. Handle polar day or night without dividing by a missing sunrise. Expose direction vectors and time stamps to [environment](../15-ENVIRONMENTAL-SIMULATION.md), Radiance, cameras and [Meridian](../Meridian/README.md). Terrain can hide the sun earlier than the astronomical horizon. Show that distinction in a field observation.

Let the moon rise, set and present the illuminated face consistent with sun position. Rotate recognizable constellations and the Milky Way coherently for navigation. Schedule seeded meteor showers, occasional geometrically credible eclipses and seasonal auroras at appropriate latitudes. Cloud, moonlight, light pollution and exposure affect actual visibility. Atmospheric effects must not displace a star used for a bearing. Declare stylized orbital periods in the world profile. Give Confluence lunar forcing and phase. It computes admitted local tides with coast, lag and basin rules. Avoid a second moving water surface or a universal ocean tide on inland ponds.

## Seasons are conditions, not a texture switch

| Season | Local progression | Player consequences |
| --- | --- | --- |
| Spring | Mountain melt, temporary streams, rising rivers, thaw, mud, buds, flowers, nesting | Check crossings, wheel supply, bloom and soft paths |
| Summer | Long days, deep canopy, exposed ridges, warm water, dry spells, storms and fireflies | Find thermals, shade, variable discharge and available irrigation |
| Autumn | Vermont-like species-specific colour, leaf litter, rain-fed channels, frost, migration, stronger winds where appropriate | Revisit a photographic site, reef early and plan harvest |
| Winter | Snow load on branches and roofs, tracks, dormant vegetation, animal shelter, riverbank ice and frozen ponds | Inspect structural load, restricted hydraulic flow, new travel conditions and dock access |

Use accumulated warmth, moisture, altitude, exposure and species thresholds. Opposite slopes can thaw days apart. [Weatherglass](../Weatherglass/README.md) supplies local forcing and uncertainty. [Succession](../Succession/README.md) handles growth. [Hanami](../Hanami/README.md) progresses through isolated blossoms, peak pink and white canopy, gust-driven petal fall and green leaves. Offer permanent bloom through an explicit override. Snow and ice require mass, thickness and support checks before changing collision. Frosted artwork alone cannot support a crossing.

## Sleep, waiting and photography

Allow wait to an hour, sleep until morning, accelerated rest, solo pause and world season or time locks. Explain which processes advance and preview the arrival date, open-water hazards and affected machinery. Local photo previews never change other players' sun, navigation or simulation. A shared lock is an explicit world change. Require co-op agreement, permit cancellation, cancel an unresolved vote on departure and stop at a hazard with the last valid state intact.

Advance through ordered thresholds for weather, water, fire, crops, mill work, animals and storage. Persist the last processed instant through [Continuum](../Continuum/README.md). Resolve simultaneous changes in a stable order. A full output rack stops work during sleep. A missed frame cannot erase a thaw or pay twice for a harvest.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| SO01 | One clock | Verify each pacing preset over a complete year, pause and reload near midnight. |
| SO02 | Sky and bearings | Compare noon, solstice, moonrise and star bearings from two regions and two clients. |
| SO03 | Seasonal transect | Photograph the same woodland, high ridge, lake and blossom valley through all four seasons. |
| SO04 | Working seasons | Compare thaw, wheel output, sail load, thermal lift and snow response under matched conditions. |
| SO05 | Shared rest | Decline a vote, interrupt on a hazard and compare overnight stores with uninterrupted play. |
| SO06 | Rare sky and locks | Replay an eclipse and meteor night, pin bloom and verify photo previews cannot alter host time. |

## What heats the slope

Supply the accepted sun, time and season to Weatherglass. A shaded wet slope and exposed rock can warm at different rates. After a time skip reconstruct accumulated heating before evaluating convection. Renderer exposure, time-lapse playback and a camera pointed at the sun cannot start a thermal.

[Living Air · local flow](../Weatherglass/Living-Air/Flow.md)
