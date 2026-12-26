# Choosing how much of the past to encounter

[Echoes](README.md) · [World Rules](../World-Rules/README.md) · [Depth by category](../World-Rules/Gameplay-Depth.md)

**Proposed starting point.** Sparse, visible history with quiet stretches of wilderness, optional help, no automatic tracking and protected player property. Names and tuning here are design proposals. Establish final defaults with playtests. Always allow a completely untouched seed.

## World creation presets

| Preset | What the first walk might reveal |
| --- | --- |
| Untouched | Wilderness without earlier civilization, its records or implied NPC errands. Player-built history still begins on arrival. |
| Whispers | A weathered sign, an orchard or an isolated stone arch, with long gaps between traces. |
| Forgotten Lands | Cottages, workshops, connected roads, abandoned settlements and a few large landmarks. |
| Fallen Kingdoms | Fortified cities, mountain keeps and surviving ceremonial buildings connected by old roads. |
| Age of Industry | Mills, mines, factories, canals, railways and engineered waterworks, where technology and resources support them. |
| The Drowned World | Former shorelines, wrecks, submerged settlements and beacons where changing water levels explain them. |
| Custom | Begin from a preset, override individual choices and inspect the effective result before creating the world. |

## One settings registry

Use the shared registry, search, contextual links, side panel, applies-to scope, validation, reset and change preview of World Rules. **Quick**, **Detailed** and **Engineering** determine which settings are visible. Gameplay depth, access needs and shared simulation remain independent. Expose controls only when their owner implements them.

| Group | Controls to register | Scope and safeguards |
| --- | --- | --- |
| Settlement | History on/off, density, wilderness spacing, civilization count, settlement size cap, regional architecture, contact and technology bounds | Generation profile. Zero density generates no settlements. Warn when a culture lacks a suitable kit or terrain. |
| Past events | Era span, years since departure, disaster types and frequency, flood or abandonment history, structural deterioration and ecological reclamation | Pin with recipe. A new preset cannot erase an existing site. Preview examples without exposing the actual seed's secrets. |
| Discoveries | Historical machinery, underground and maritime sites, monument frequency, document density, mysteries and music | Generation weights. Preserve viable routes, time consistency and age. No compulsory rare landmark per region. |
| World activity | Future residents and autonomous repairs, permissions, salvage availability, restoration difficulty, protected plots, player aging and elapsed-time policy | Host or standalone authority. Recheck roles and claims. Neither a visitor nor a convenience preset can turn on destructive aging for someone else's home. |
| Personal discovery | Hints, rumor prompts, journal suggestions, transcription, investigation depth and contextual repair help | Personal. Suppress prompts while retaining visible structures and free exploration. Opting into one opportunity never subscribes a player to every site. |
| Access and display | Units, text size, contrast, reduced camera motion and particles, captions, directional sound cues, remappable controls | Personal or device. Follow [Babel](../Babel/README.md) and [Open Doors](../Open-Doors/README.md). No effect on simulation or evidence. |

A side panel explains the selected value in plain language, preview, units and bounds where applicable, source preset and override, owner, consequences, dependencies, performance implications, effective time, who is affected, and reset or recovery. A disabled choice says why. Explain when a new world is required. Reject stale authority or unsupported combinations without changing a working world. Never silently regenerate occupied land or lose a placed structure.

## Personal depth examples

- **Investigation.** Offer contextual observations, assisted connections between already observed clues, or hands-on comparison of bearings, eras, testimony and maker's marks. Never reveal unseen records to fill a gap.
- **Restoration.** Offer one-action use of suitable stock, a choice of fitting replacement with visual assistance, or manual surveying, joinery and drive diagnosis. Keep Building, Navigation, Crafting and Engineering at their own selected depth. Show real costs, hazards and irreversible choices even in assisted play.
- **World consequences.** Conserved supply, alternative creative resources, physics, machine behavior, time and permissions belong to shared settings. A quick action still spends stock in a conserved world. A creative replacement has a declared source and cannot masquerade as an ancient original.

Use [Ink & Earth](../82-WAYFINDER-III-INK-AND-EARTH.md) for the field page. Sketched beams, a rubbing of a stamp, a dated map overlay and an optional ink path can animate into place. Offer immediate presentation with reduced motion. Keep free look, first-person reach, controller focus and cancellation usable while standing on a stair or beside turning machinery.

## Checks

Start with Untouched and verify no historical footprints, inherited prompts or phantom settlements. Switch personal assistance while a friend measures an opening manually. Confirm identical supply, different guidance and no unrelated settings changes. Reset only the selected category. Reject an unauthorized world change, then reopen the save and compare its effective rules revision. Protect the same home across a long real-world absence.
