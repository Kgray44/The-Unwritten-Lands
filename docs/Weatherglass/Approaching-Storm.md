# The Approaching Storm

[Weatherglass](README.md) · [Atmosphere](Atmosphere.md) · [Forecasts](Forecasting.md) · [Observatory field trials](../Ingenuity/Instrumentation/Observatory.md)

**Playable target and evidence plan.** First prove the wind walk in ordinary play. The full demonstration follows as the other systems arrive. A controlled rehearsal may accelerate time, but record its factor and keep it separate from natural weather and published builds.

## First return · Can you hear the crowns from still air?

Pick a repeatable route across an exposed meadow, forest edge, dense interior, gap, lakeshore and the lee of a shelter. Prefer an existing asset-rich route with Lantern Hollow quality. If no route contains every feature, record separate named legs and show their connections honestly. Start from a normal spawn. Publish build, seed, actual directions, coordinates, time, settings and inputs.

1. Record calm, then an ordinary light breeze. Wait for prior wave and cloth motion to settle. No permanent wind loop, restless grass, constantly stretched cape or stream of particles.
2. Hold one exposed reference at 10 m/s. Observe simultaneous probes above the crowns, at the same tree's lower branches, at chest height beneath it and in the clearing. Log at least two simulated minutes at each point with the same timestamps. Repeat after rotating the wind.
3. Send one moving gust through the gap. Show a contiguous time-ordered shot of the grass, leaves, garment, wind sound and lake surface. Explain phase and lag. The moving crowns should remain visible when the player's clothing settles.
4. Move behind the building, open a window and then a second opening. Compare sheltered floor, roof and interior. Return to calm. Inspect roots, material motion, spray, hanging rope and instrument readings together.

For the [example forest](Atmosphere.md), compare open and sheltered means, peak speed, fraction below 1 m/s, directional variation and arrival order against the fixture. Include one quiet interval and one visible floor gust. A uniformly scaled copy of the crown signal fails. Regression checks include blade motion during complete calm, a wet forest full of dust and a gust that restarts at a tile seam.

## Full demonstration · about fifteen minutes

| Elapsed presentation time | What the player experiences | What to preserve |
| --- | --- | --- |
| 0–3 min | Photograph the ridge reflected in a calm lake. Hear birds, a distant fall and one leaf dropping. | Calm trace and original photograph |
| 3–5 min | A line of ripples crosses the lake. The meadow bends in patches. | World-space travel and local response times |
| 5–8 min | Clouds gather over the ridge. Walk into the forest. Hear crowns, feel a brief gust and reach the shelter. | Exposed and sheltered traces, original forecast issue |
| 8–11 min | Rain hits the roof. A branch falls across the trail. A gauge records increasing rainfall. | Wet and dry contacts, one branch ID, gauge increments and storm ID |
| 11–13 min | Rain fades. Water continues dripping. The creek responds to earlier runoff. | Catchment ledger, measured delay and flow, with any proxy labeled |
| 13–15 min | Golden light reaches wet bark and suspended mist. Pick up the branch, leave, restart and return. | No duplicated limb. Trace the same wood into a crafted part. |

The timings describe a directed test, not a required storm duration or an always-dramatic weather cycle. Also run a whole uneventful outing, a windy clear sail, rain with very little wind and a forecast that misses.

## Evidence gates

Use [LA06](Living-Air/Qualification.md) for the shared crown, clearing, sail and rotor comparison. A companion may fly the crest during the front. Repeat in still air and with the instrument link interrupted. Score coverage, interpreted forecast and the physical response separately. The first walk requires no glider.

| Risk | Required comparison |
| --- | --- |
| Plausibility | Sample many ordinary days, give duration-weighted wind bands, calm run lengths, rain versus humidity and joint conditions. Include site, season and seed count. |
| Shared authority | Two players at the same site agree within declared sampling precision. Separate sites differ for physical reasons. A guest cannot alter the front. Rejoin mid-gust, change camera and lower effects quality. |
| Streaming and travel | Walk, sail and glide across boundaries. Check phase, rapid vertical changes, detached cameras and unloading a station. Two active regions must retain their separate histories. |
| Persistence | Compare uninterrupted, saved, reloaded and dormant runs across a front. Track time, weather profile and state, perturbation history, wetness, water volumes, damage IDs, device state and bulletin issue IDs. No double rain, new forecast from an old issue or repeated damage. |
| World rules | Verify paused and permitted elapsed-time policies. Reload an old save with absent fields. Test protected homes, altered weather and return to realistic defaults without silently losing edits. |
| Failure | Missing air channels, unsupported water coupling, corrupt station records and disconnected links produce labeled gaps or conservative behavior. No invented sample, water, energy or award. |
| Performance | Compare matched calm, rain, dense canopy, debris and many stations. Capture game/render thread and GPU time, frame-time tails, per-tick query count, memory, save growth, network traffic and forecast work. Record the first budget exhausted. |

Keep bounded caches, update coarse fields independently of render rate, batch site queries and spread forecast work. Reconstruct decorative particles locally. When overloaded reduce cosmetic budgets and defer optional forecasts first. Preserve authoritative events, physical device behavior and observation timestamps. A host must not skip a trip because nobody looked at the mill.

Submit a matched before/after walk, synchronized traces with units and a short ordinary-play description. Separate portable math, editor evidence, packaged play, multiplayer verification and visual approval. Follow [Core integration](../43-EXPANSION-INTEGRATION.md) and [Radiance qualification](../74-RADIANCE-QUALIFICATION.md).
