# Blossomfall · Wind, water and the flowering year

[Hanami](README.md) · [Rosewater Hollow](Rosewater-Hollow.md) · [Field tests](Field-Tests.md) · [Zephyr](../57-VERDANT-II-ZEPHYR.md) · [Shared environment](../15-ENVIRONMENTAL-SIMULATION.md)

**Design direction.** Let players see a gust coming across a valley and feel how little of it reaches the ground beneath the branches. At peak bloom the air should be rich with motion. The pause between two showers should be beautiful too.

## The flowering year

Keep these choices in the shared world settings. **Extended Bloom** is the proposed starting preset. Show a brief preview of what changes, which world it affects, when the transition occurs and how to restore the preset. Personal effects and accessibility controls remain available on every world.

| World choice | What changes | What stays physical |
| --- | --- | --- |
| Eternal Bloom | Maintain flowering cohorts all year. Rotate fresh and spent clusters over time. | Wind, wetness, shelter, available petals and recovery still limit each shower. |
| Extended Bloom | Stagger early, middle and late cohorts across varieties, elevations and aspects for a long flowering season. | A particular branch can finish flowering. The grove changes gradually as neighboring trees take over. |
| Natural Seasons | Follow the local annual cycle with a concentrated flowering period. | Early buds, peak canopy, petal fall, green leaves, suitable fruit, autumn color, bare branches and snow where supported. |

An optional fictional everblooming variety can be explored for rare refuges. Keep its presence explicit in the world recipe so a natural seasonal world can have a genuinely bare winter.

Use the shared clock and weather history. Let a tree's stable identity vary timing within its cohort. Exposure, accumulated warmth and local conditions can shift the stage. Keep controls bounded and editable. Moving a slider, changing graphics, reloading a cell or reconnecting must never reset a harvest, replenish a spent shower immediately or duplicate fruit. Crossfade a rules change at an agreed world update. Preserve elapsed progress and explain any delayed effects.

Before seasonal simulation exists, expose clearly labeled fixed study states for art review. A playable spring study can ship independently. It establishes no evidence of a functioning year.

## The rare event

**Blossomfall** is a weather event in a ripe grove. Weather and flowering history determine eligibility even if nobody is standing there.

1. **Gather.** Many crowns carry mature, releasable flowers. Damp petals cling. A drying spell restores loft gradually. A thin scatter continues beneath ripe branches in light air.
2. **Approach.** A gust reaches the exposed ridge first. Upper branches flex, then a band of flowers strips from the windward faces. Delayed rustle and the advancing line reveal the direction before it reaches the player.
3. **Peak.** Successive gusts carry overlapping sheets of white and rose across gaps. Under cover, small eddies turn a few petals back against the larger flow. Keep recognizable dark bark, open sky and navigable sightlines between sheets.
4. **Settle.** Spent branches quiet down. The bank and lee of logs collect deeper drifts. The lake carries a pale band toward the outlet. Heavy rain can interrupt the event and leave dense wet deposits.
5. **Recover.** Remaining buds and neighboring cohorts determine the next event. Several in-game hours are a duration to try for the whole episode, with many quiet intervals. A finite season can end without another shower.

Expose event likelihood through ordinary observations such as open clusters, drying foliage and a rising breeze. Future weather instruments can report favorable conditions. Keep discovery optional. No countdown, compulsory notification or scripted arrival burst.

## Follow a single petal

| Stage | Response | Check against |
| --- | --- | --- |
| Attached | Sample an accepted, occupied flowering spray with a valid world identity and phase. A local brush can shed a small cluster once. | Bare branch, nonflowering neighbor, removed tree, repeated overlap |
| Released | Inherit branch motion. Vary face area, curl, drag, spin, flutter and settling speed. Show individual petals and occasional heavier whole blossoms. | Identical corkscrews, vertical rain, a cloud locked to the camera |
| Carried | Follow shared air at the current height. Use updrafts, canopy attenuation and short irregular eddies near gaps. Let sheltered ferns rest beneath moving crowns. | Uniform wind on the ridge, under leaves, behind a wall and indoors |
| Grounded | Collect in cracks, against roots, steps, fences and the lee of boulders. Dry deposits can lift again. Saturated ones darken, clump and move with runoff. | Piles on vertical walls, under a sealed roof or hanging over a cut bank |
| Disturbed | A boot, sprint, brush or landing transfers a bounded amount. Direction follows contact and travel. Wet flowers yield little spray. | Stationary repetition, duplicate bursts from two collision sources, infinite material |
| Afloat | Use the fitted water surface and local flow. Allow stranding, recirculation, pooling and gradual waterlogging. Wake and paddle contacts part a raft. | Motion across dry banks, a fast pond conveyor, drifting uphill or a second wake |
| Retired | Fold settled visual detail into local coverage or fade after capture, sinking, weathering or loss of valid contact. | Stale effects surviving travel, invalid surfaces or missing parent data |

A petal already detached may finish its flight when a tree is felled. Stop new emission at once. Refresh ground and shelter where doors open, construction changes or a river moves. Keep contact plausible when the surface changes mid-flight.

## One season, many views

Use a bounded reserve of available blossom per cohort or patch. For each update, limit realized shedding to the available reserve after fresh flowers are added. Subtract that release once. Separate the world event from the number of decorative particles a particular machine draws.

If persistent deposits matter, update coarse patch quantities from shared release, local deposition, transport and loss. A contact can move material from the ground to the air or water once. Never create harvestable inventory from graphics density. Pickable blossoms, edible fruit, wood and saplings come from authoritative resource records. Their availability and ownership survive a graphics change.

Save the minimum needed to recover meaningful state, such as recipe and mode, phase or time anchor, cohort depletion, significant deposits, source edits and last update. Reconstruct purely visual scatter locally. Bound elapsed-time advancement after an absence. A returning player may find the shore covered, without a replay of every missed shower. Apply the existing world's offline time policy.

## Rich air without visual noise

| Layer | Where and when |
| --- | --- |
| Petals and loose leaves | Full silhouettes nearby, clustered motion between trees and broad waves across distant crowns |
| Pollen, seeds and small insects | Briefly legible in light shafts and flower patches. Reduce dry loft in rain. Leave shaded gaps clear. |
| Drips, mist and spray | Crown drip after rain, low morning haze in hollows, local mist by the falls. Reuse the existing water and atmosphere effects. |
| Fireflies | Small warm intervals at humid sheltered edges after dusk. Preserve dark adaptation and the view of the sky. |

Start with existing Zephyr sources and rendering. Compare a pooled Niagara GPU layer if it improves scale or motion at acceptable measured cost. Batch nearby contacts, simplify distant shapes and use ground material coverage plus selected loose forms. No actor, network message, physics body or independent tick per petal. Never force a renderer migration for this biome.

**Experimental stress ladder.** Try 1,000 / 4,000 / 12,000 / 35,000 / 75,000+ resident airborne petals for Low / Medium / High / Ultra / Cinematic studies respectively. These are workload probes across the surrounding view, never quotas, final settings, on-screen minimums or measured results. Stop stress escalation on budget pressure. Compare projected area, translucent overlap, readability and motion at equal weather. A smaller count with better silhouettes may win.

Offer reduced airborne detail and reduced motion independently of bloom timing. Prefer fewer close crossings, softer bursts and stable ground cover. Preserve movement cues in the crowns and readable water. Bound sound events and collision queries separately. During overload, thin distant effects first, then simplify secondary motion and contact work. Keep stable silhouettes, safe passage, real water, input responsiveness and the shared event.

## Light, sound and photography

Use [Radiance](../69-RADIANCE.md) to preserve warm directional light, cool shadows, rich greens, delicate transmitted pink and legible dark wood. Keep a neutral stone and pale bark in the comparison frame. Reject global magenta tint, clipped white clusters, self-lit trunks, washed-out shade, solid pink distant crowns and ghosting behind fluttering edges. Check moving petals against sky, dark bark and reflected highlights. Compare SDR and supported HDR separately on the actual output path.

Place birds in the canopy, pollinators near eligible flowers, quiet scuffs underfoot, frogs near water and crickets after dusk. Track wind through crowns, openings and doors. Let the stream, falls and rain retain their own direction. Mix broad rustle with sparse close details. Silence is useful. Optional original piano, warm strings, airy woodwinds or plucked notes can leave long spaces for the environment. Avoid a repeated musical cue at the edge of the grove.

Protect [Field Camera](../31-FIELD-CAMERA.md) focus, exposure and framing. A near petal can cross the photograph. It should not seize focus from a distant island, count as a new discovery or obscure the viewfinder continuously. The direction of a gust and the state of the grove should agree when switching views.
