# 110 · Reading the water

[Under Sail](106-DRIFTWOOD-II.md) · [Water](06-WATER.md) · [Confluence](33-CONFLUENCE.md) · [First Voyage](113-UNDER-SAIL-FIRST-VOYAGE.md)

## One breeze, many witnesses

A player on shore sees the treetops move. A passenger sees the patch of rougher water travel toward the boat. The helmsman feels the load arrive. Make those observations agree in space and time. The one thing a gust should never do is follow the camera.

[WindFront.cpp](../Source/UnwrittenLands/WindFront.cpp) supplies a time-dependent background wind. Preserve existing callers. Propose a shared sample at world position, height and authoritative time for local air. Include validity, reference frame, revision, velocity in m/s and optional turbulence metadata. Distinguish an actual velocity pulse from a scalar already baked into that velocity. Apply each gust once.

### Build the field in layers

| Layer | First implementation | Check |
|---|---|---|
| Regional | Existing weather and front transition | Unobstructed mean tracks the existing climate |
| Terrain | Bake directional exposure by height from landscape and canopy occupancy. Interpolate adjacent sectors as wind veers | A wooded lee is softer than the exposed reach, with smooth boundaries |
| Local steering | Bounded deflection around a point or along a valley, tuned with terrain transects | No universal speed bonus in every gap |
| Passing gust | Seeded moving footprint with leading edge, core, falloff, direction change and lifetime | Two stationary probes see the same feature in order |
| Surface texture | Fine ripple normal and roughness response to local wind stress, with wake and longer waves kept distinct | The player sees the approach before sheet load rises |

Prefer a small queryable field and cached exposure over terrain raycasts at every cloth vertex. Blend edges at tile boundaries. Mark stale or missing exposure explicitly and fall back to regional wind. Keep turbulence bounded, reproducible and independent of frame rate. First Voyage can use a controlled, moving patch while the general terrain solution matures. Describe that patch as authored.

Share samples with vegetation, smoke, leaves, flags, windmills and future flight work through their owners. Each consumer may filter by inertia or exposure. A moving pennant and a flag on land see different relative velocities. Keep swell response slower than capillary ripples. Do not instantly rotate an entire sea when a gust passes.

[US Sailing's lake guidance](https://www.ussailing.org/education/adult/certification-courses-endorsements/racing-tips-resources/) describes local shifts and shelter. [Sailing World's wind-spotting article](https://www.sailingworld.com/how-to/inghams-insight-wind-spotter/) explains how reflections can mislead. Render a change of surface texture that survives different sun angles. A dark decal alone will confuse mountain reflections with wind.

## Make the lake navigable

For the showcase lake request a protected berth, exposed reach, wooded island, visible shoal, sheltered landing, waterfall reveal and a walkable outlet. Coordinate with the proposed [Stillwater work](https://github.com/Kgray44/The-Unwritten-Lands/pull/94). Use an existing supported sheltered reach until inland water is available. Keep coastal and lake evidence separate.

- Evaluate channels with the swept envelope of hull, board, rudder, rig, crew and current heel. Include headroom under branches and bridges. A connected blue line on the chart does not guarantee passage.
- Provide at least two plausible routes around the island. The inside line is shorter and sheltered, the outside stays powered longer. Try a wind reversal and different boat loads. Neither route gets a scripted reward multiplier.
- Keep a canoe route through the shallows or under cover. Allow landing and walking around an obstruction. Verify a return trip against the prevailing wind or by oar before promoting the route.
- Separate ground contact from visual foam. Validate wet edge, bed and clearance at departure, tack room and landing. Keep the first route out of unsupported rapids, active falls and unqualified surf.
- Across later seeds, test a high lake, long fjord, sheltered archipelago, exposed headland and an outlet to sea where the watershed permits. Record unreachable sites and intentional portages.

## The camera is another passenger

Use Free Gaze with a moving seat reference and independent look. Let the deck roll visibly below a partially stabilized horizon. Offer adjustable roll coupling, reduced head motion, field of view, side switching and a comfortable chase distance. Do not force the view to follow every short wave. Check the boom, sail, shoulder and camera against each other during a tack. The character ducks without forcing a camera roll.

Keep the near rail, hand, tiller and a useful sightline under or around the jib in first person. Let the player lean to see past cloth. In third person keep the bow and approaching patch legible. When the field camera is raised, preserve boat motion, hide operational clutter and return to the previous gaze. A photograph taken aboard should record a moving-world instant, never a frozen multiplayer boat.

## A hull at arm's length

Match the detail expected in an asset-built forest. Use shaped plank edges, realistic hardware scale, wet wood below the splash line, stitched reinforcement, weave transmission, translucent sail shadows, line fibers and shifting water bounce. Keep sunlit cream cloth readable beside a shaded cockpit. Compare SDR and actual HDR separately. Preserve approved lighting settings for matched comparisons.

Drive the bow wave, stern divergence, heel-dependent waterline, paddle rings, spray and foam from actual contact and velocity through water. A craft carried with the current should not lay a speedboat wake. Reserve spray for impacts and sufficient relative speed. Use correct historical deformed positions for motion vectors. Inspect ropes, pennants, sail edges and distant foliage frame by frame for ghosting on a moving camera. Never hide it with added blur.

## Sound and touch

| Trigger | Response | Suppression |
|---|---|---|
| Slack halyard near the mast | Occasional hardware tap | Stop when tensioned or secured |
| Local luff and refilling | Irregular flutter, then one cloth report | No looping crack at steady load |
| Line traveling under tension | Sheave and braid noise proportional to speed and load | A held line is quiet |
| Growing rudder torque | Hand posture and subtle directional vibration where supported | Avoid constant low-level buzzing |
| Re-entry after a crest | Spatial bow slap and short spray burst | Trigger on impact, once per event |
| Entering a lee | Air hiss drops, water rush follows more slowly | Keep distant falls audible without revealing them too early |

Support captions or subtle visual alternatives for meaningful cues. Mix for headphones and speakers. With the HUD hidden, ask a player when the sail luffs, when it fills and when the boat loses pressure. Then repeat with audio muted.

## A chart worth keeping

Reveal shorelines from observation. Store optional hand-drawn tracks, bearings, observed depth with water level and time, named anchorages and field photographs in the world's chronicle. Show uncertainty for old soundings. Separate observation from live navigation. Never auto-share private notes or photographs. An assisted route can draw two faint tack legs and erase them as wind changes. The chart stays optional.
