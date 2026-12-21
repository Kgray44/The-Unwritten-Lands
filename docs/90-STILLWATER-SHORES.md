# 90 · Stillwater · Living shores

[Charter](88-STILLWATER.md) · [Hydrology](89-STILLWATER-HYDROLOGY.md) · **Living shores** · [Engineering](91-STILLWATER-ENGINEERING.md) · [Stillwater 01](92-STILLWATER-01.md) · [Field tests](93-STILLWATER-QUALIFICATION.md) · [Launch](94-STILLWATER-LAUNCH.md)

**Art direction and interaction brief.** Use [Living Landscape](36-LIVING-LANDSCAPE.md), [Biosphere](49-VERDANT-BIOSPHERE.md), [Zephyr](57-VERDANT-II-ZEPHYR.md), [Radiance](69-RADIANCE.md) and [Confluence](33-CONFLUENCE.md) together. Preserve a common waterline from the first dry step to the far shore.

## Three places to recognize without a label

### A pond under the canopy

Let the player nearly miss it. At eye level, a dark opening between roots catches a patch of reflected sky. A half-submerged log interrupts the reflection. The shallow end shows leaf litter and saturated soil through tannin-colored water. On the opposite bank a steeper root mat leaves little room for reeds.

Keep most of the surface quiet. A drip under an overhanging branch starts one expanding ring. Wind gathers loose leaves in the lee of the log. As the player backs away, stream noise and canopy movement reclaim the scene. Give a second pond a different light source, depth profile and approach so it cannot read as the same asset rotated.

### A lake below the falls

From the spur, the player can see a summit, its broken reflection, an island and a small opening in the far trees. Walking sideways separates the island from the bank. Close to the impact, the surface is bright, broken and loud. Move around the headland into a quiet cove and find a gravel landing. Crosswind ruffles the broad reach while the near bank remains sheltered.

Use a delta where sediment can settle, a rock wall where the valley steepens and dry open ground above the water. Keep a route to the outlet. A distant island should survive a change in detail level and resolve into supported terrain on approach. Let players choose the landing.

### A tarn above the trees

Leave the last spruce behind. The wind becomes easier to hear. Through clear shallows the player can follow a pale rock shelf to a sudden depth change. A narrow low point in the rim explains the stream below. Test the view back down to the valley. If the water carries glacial flour, show the suspended material where its source warrants it. Reserve the strongest turquoise for those conditions.

## Build the edge from the ground up

| Band | Inputs | Response and defects to catch |
|---|---|---|
| Submerged bed | Depth, light, exposure, material and slope | Readable stones, fine deposits or rooted plants. Catch empty cutaways and identical blue gradients. |
| Moving waterline | Instantaneous surface, accepted mean stage and local wave limits | Contact against bank, rocks and trunks. Catch hovering foam, z-fighting and a bright outline around every shore. |
| Recently wetted margin | Inundation history, drainage, substrate and shade | Darkening and drying, wrack lines and exposed roots. Suppress historical marks if no history supports them. |
| Saturated fringe | Moisture, shelter, substrate and water tolerance | Broken patches of rushes, sedges, reeds or floating leaves. Keep steep rock faces and useful landings clear where appropriate. |
| Dry bench | Flood envelope, support, access and canopy | Evaluate meadow, workshop and camp candidates independently of scenic appeal. Keep flood risk unknown when unmeasured. |

Use a single habitat and placement decision per object. Root plants in actual ground. Distinguish attached wood, submerged obstacles and freely drifting debris. Check support and collision before suggesting a log crossing. Show fish, frogs, beavers and other animals only through supported [Living Wilds](39-LIVING-WILDS.md) behavior. Cosmetic insects and rings stay bounded.

## Wind, motion and light

1. Sample the shared weather and server time. Estimate fetch as the open distance **upwind** to shore or an island. Cache directional distances per region, blend headings and account for terrain shelter. A tiny pond has little room for a swell to grow.
2. Let short ripples respond first. Broader waves build with fetch, wind duration and depth. Keep phase continuous across tiles. Apply the admitted wave envelope near shallow ground. Restrict whitecaps to supported rough conditions.
3. Use separated current, wave orbital motion and surface drift where available. Concentrate persistent flow near connected inlets and outlets. A floating leaf may circle in a sheltered pocket. A canoe must not accelerate at the speed of a passing crest.
4. Use depth, suspended material, bed color and viewing angle to shape transmission and reflection. Test a moving camera at grazing angles, around an occluding trunk and across offscreen reflections. Preserve the sky and summit without clipped glare, smeared crowns or doubled silhouettes.
5. Couple footsteps, paddle contacts, rain and falling debris to individual sources. Reuse a single contact event for sound and visual response. Reduce mist and foam away from the impact. Keep the sound of the outlet distinct from the falls. Do not loop surf on a calm pond.

## What can scale down

Pool ripples, contacts and surface debris. Reduce distant normal detail, reflection cost, mist samples and cosmetic density before changing the physical result. Keep reflected contributors in mind when culling behind the camera. Share work across visible water where practical. Avoid a separate always-on scene capture for every pond.

Compare a low bank, a moving walk, a look back, a distant overlook and a return after streaming. Repeat in sheltered calm, crosswind, rain and low sun where available. Keep lens, time, weather, output resolution and internal render scale matched for each comparison. Record unsupported conditions. Use [field tests](93-STILLWATER-QUALIFICATION.md) for evidence and release scope.
