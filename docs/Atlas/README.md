# Project Atlas · Continuous geography and streaming

**Design · 22 December 2026 · AL01–AL06** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

Stand above an old-growth forest and pick a distant waterfall. Glide into the valley, reach the pool on foot, paddle down the gorge and sail to an island seen from the estuary. Return weeks later from another direction. The ridge, falls, channel and island should still line up. **A visible destination is a promise of real geography.**

## Make distance worth travelling

Choose a temperate coastal forest, mountain lake, cherry blossom valley, small maritime island, alpine wilderness, ancient woodland, tropical coastline, northern fjord or rolling countryside as a starting preference. These are locations in one geography. Offer only suitable, reachable candidates with safe ground, useful nearby materials and a first outing. If a requested combination cannot fit, explain and offer another start or profile before creation. Never relocate an existing home to satisfy a new preference.

| Profile | Nominal square extent | Total area including water | Use |
| --- | --- | --- | --- |
| Development | 4 × 4 km | 16 km² | Prove the continuous route |
| Small | 8 × 8 km | 64 km² | Neighbouring communities and short trips |
| Medium | 16 × 16 km | 256 km² | Multiple catchments and launches |
| Large | 32 × 32 km | 1,024 km² | Longer river and coastal journeys |
| Continental | 64 × 64 km | 4,096 km² | Major divides and inland seas |
| Grand | 128 × 128 km | 16,384 km² | Long ocean passages and continental exploration |
| Frontier | Expandable | Grows with exploration | Later region extension trials |

These are proposed scale tests. Unlock a profile only after measuring it. At a steady five knots, 64 km takes about 6.9 real hours without stops or tacks at physical travel speed. Show typical local outing and crossing times. Configure island spacing, landmark density, navigable channels, landing spacing and nearby useful destinations independently of total extent. Offer a short satisfying loop near home as well as an expedition. Preserve genuine stretches of wilderness and hidden clearings.

## Generate from the watershed down

1. Pin the [world descriptor](../03-WORLD.md), extent, scale, authored overlays and coordinate convention. Generate continental masses, oceans, archipelagos, ranges, divides and outlet elevations first.
2. Establish regional climate, rain shadows, watersheds and drainage to lakes, inland seas and coasts. Give shared channels stable identities across borders. Retain basin storage and real spill points.
3. Use altitude, exposure, moisture and soil to place ecotones, forests and meadows. Reserve cave volumes, passes, historical sites, travel corridors and recognisable silhouettes. [Odyssey](../83-ODYSSEY.md) directs memorable reveals. Verdant realizes the forest.
4. Resolve detailed terrain, authored landmarks and regional edits before foliage and collision. Preserve a tunnel under a road and a bridge above it. Apply changes downstream to visibility, water and habitat with one authority.
5. Build a coarse skyline from the same geography. Keep cliffs, passes, water levels and landmark bearings stable through successive levels of detail. Hide distant areas on the map until actually observed. Discovering a silhouette need not reveal its far side.

Finite worlds come first. Define their limits honestly on charts and give a graceful warning and safe turn at the boundary. Frontier later expands using versioned regional constraints, fixed shared borders, river outlets and upstream commitments. Reserve sufficient surrounding context before revealing an edge. Never reroll visited cells to make a new neighbour fit. Declare the actual supported extent rather than promising infinite precision.

## Keep ground ahead of the player

Use stable integer regional keys and local offsets. Convert metres to Unreal centimetres at the boundary. Verify origin changes with a rope, moving vessel, attached cargo and two observers. Prioritize a swept corridor based on velocity, possible turns, descent, stopping distance and measured request-to-collision latency. A glider needs feasible landing fans, a boat needs bed and shoreline, a cave descent needs vertical space. Reserve emergency headroom for sudden reversals and a second distant player.

Stage data generation, validation, collision, navigation, interaction and visuals separately. Bound work on the game thread, cancel obsolete requests and check generation IDs before installation. Prevent duplicate trees, actors, bodies and sound sources on shared edges. Keep both sides of active constraints resident or transfer them together. Flush changed records to [Continuum](../Continuum/README.md) before eviction. Adapt visual density via [Living Lens](../27-LIVING-LENS.md) without changing physical truth.

If readiness fails, use early route feedback and a controlled safe hold or diversion with momentum accounted for. A glider cannot simply freeze in a dive. Maintain validated fallback landing space. Never allow the player through absent collision, spawn them inside an unloaded cabin or teleport them silently. Log lead time, hitches, peak memory, queue depth and fallback use alongside the actual route.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| AL01 | Regional contract | Generate three fixed seeds in reversed tile order. Compare ridges, channel beds, stable IDs and spawns. |
| AL02 | First continuous valley | Walk from canopy to falls, lake, meadow and estuary without a scene picker. Revisit the same rock. |
| AL03 | Horizon and travel | Compare distant bearings to arrivals by sail and glider. Deliberately slow loading at a sharp turn. |
| AL04 | Living seams | Excavate a boundary, leave a wired bridge and return after eviction and a cold restart. |
| AL05 | Separated players | Watch two distant regions and cross by boat during reconnect. Measure memory and admission for each. |
| AL06 | Scale and Frontier | Qualify each extent separately. Extend a test border and prove existing regions remain unchanged. |
