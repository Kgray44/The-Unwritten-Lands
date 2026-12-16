# Visual fidelity and environmental art

[Environment direction](05-ENVIRONMENT.md) · [Shared environmental state](15-ENVIRONMENTAL-SIMULATION.md) · [Performance protocol](14-PERFORMANCE.md)

**First test of beauty:** would someone stop halfway down the path to look at the water? Then keep walking. The view must hold together from the ground, around a turn, through a camera switch and in motion.

## The coastal walk

Choose one repeatable development seed with a sheltered clearing, exposed ridge and shore. Record the map, start transform, waypoints, heading, sun angle and weather profile. If the generator lacks one feature, use the available segment and mark the missing test. Keep the development route distinct from a player's undiscovered world.

| Stop | Inspect while moving | Failure to look for |
|---|---|---|
| Forest floor | Crouch near a trunk, then walk through a patch of grass | Floating roots, repeating color tiles, grass in boulders, foot sliding, black shadows |
| Canopy gap | Walk from shade into direct light, then turn back | Exposure pumping, white sky, flat foliage, leaf shimmer and shadow flicker |
| Ridge | Pan slowly across near branches and the horizon | Missing mid-distance detail, repeating mountain shapes, abrupt foliage changes, horizon seam |
| Cove | Descend diagonally toward the water and trace the edge | Foam painted across dry land, moving geometry without normal response, detached reflections |
| Return path | Face into the wind, turn away, switch views beside a rock | Camera penetration, sudden sound cuts, synchronized tree motion, weather resetting on view switch |

## Art direction by scale

- **Kilometers.** Compose broad ridges, valley openings and a legible coastline. Separate near silhouettes, middle ground and distant layers using atmospheric depth. Keep enough contrast to identify a destination across the water.
- **Tens of meters.** Cluster related species with clearings, canopy gaps and recognizable transitions from sheltered soil to exposed rock. Let moisture and slope affect material blending. Keep a traversable route through the vegetation.
- **Arm's reach.** Check real-world scale, surface roughness, contact shadows, rock edges, sand and soil transitions. Blend broad color variation with finer normals. Look down in first person before approving a ground surface.
- **Over time.** Vary branch stiffness and gust timing. Anchor roots, fade high-frequency movement with distance, and keep the broad motion visible. Wet surfaces should change roughness and color plausibly without turning every rock into a mirror.

## Lighting and motion pass

1. Establish an exposure reference in shade, open sunlight and facing the sun. Tune directional and sky contribution before grading. Check clouds and fog against the light direction. Keep the sky readable when leaving the forest.
2. Compare direct light, ambient fill, contact shadows and reflections independently. Move the sun to a low angle. Check for light leaks, missing contact and elongated shadow instability.
3. Drive wind, water, vegetation, mist and sound from the [same weather sample](15-ENVIRONMENTAL-SIMULATION.md). Check a sheltered and exposed location during the same gust. Preserve different response times.
4. Walk and sprint in both perspectives. Inspect motion at normal speed, then review a short recorded pan frame by frame for ghosting, crawling edges, popping and animation discontinuities. Record actual unsupported cases.
5. Review Balanced first. Inspect Performance for lost navigation cues and High or Cinematic for added detail. A core visual cue, such as where the ground meets water, must survive scalability changes.

## Native controls

Prefer material instances, light actors, editable curves, biome profiles, Niagara and MetaSounds parameters. Group controls by purpose with units, ranges, useful defaults and a reset path. Expose wind strength, gust response, canopy shelter, material wetness, foam reach, fog density and exposure where implemented. Document actual Content Browser paths. Keep shared parameter writes under one owner. Preserve hand-placed exceptions across preview regeneration.

## Return to Core

Supply a short before/after sequence from identical settings and camera positions, plus a second seed or weather state to catch tuning that only works in one scene. Include a change summary, exposed controls, changed paths, performance delta or **unmeasured**, visible tradeoffs, known issues and rollback. Preserve original captures without external color grading. Use screenshots for composition and moving footage for temporal claims. Never substitute a concept render for gameplay evidence.

When quality costs too much, first localize the cost. Try simplifying distant motion, reusing samples or narrowing expensive effects to the area where a player can see them. Compare again with Optimization on the integrated revision. Preserve the last good look until the tradeoff is understood.
