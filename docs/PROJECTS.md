# The Unwritten Lands · Project overview

**Reviewed 22 December 2026** · [Game revision ce02ae559](https://github.com/Kgray44/The-Unwritten-Lands/commit/ce02ae5592b303178172d13d325e3f020dd7ea56) · **Windows 180 published** · [How to play](../README.md) · [Delivery log](STATUS.md)

**45 entries** · 15 playable or in playable preview · 16 partially implemented · 9 in local tests or prototypes · 3 in design or concept · 2 ongoing responsibilities

Windward has a playable solo loop. You can explore, take a photograph, change outfits, build a camp, wire a machine and paddle a canoe. Several activities still end with the visit. A good test of how far the game has come is to return to the same place tomorrow and see what survived.

| What to check next | What would count as progress |
| --- | --- |
| Can you see under the Highwood canopy? | Repeat the same walk from the clearing into deep shade and back. Keep bark legible and preserve the original Hardware GI sunlight. |
| Can you finish a trip and come back? | Reopen a saved outfit, photograph and camp after a cold restart. Record any temporary equipment separately. |
| Can you discover the First Valley falls? | Walk from a normal start, hear the water before the reveal and find the way back without a survey shortcut. |

[Foundations](#foundations) · [World](#world) · [Forest teams](#forest-teams) · [Player and interface](#player-and-interface) · [Building and travel](#building-and-travel) · [Rendering and tools](#rendering-and-tools) · [How to update](#how-to-update)

**How to read the tables** · The phase column counts planned milestones in the linked scope. Progress estimates how much of that scope works, rounded to 5%. A phase can be partly working while later experiments are already running. “Playable” means a player can try a real part of the project. “Partial” means the evidence spans working pieces and unfinished integration. Projects overlap, so adding percentages or averaging them into one game score would double-count work.

## Foundations

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Genesis Core · First Footsteps](01-GENESIS.md) | Playable | 8 · P0–P7 | 90% | Seeded Windward, movement, both views, coast and saves work. Recheck the [shared walk](04-PLAYER-NETWORK.md) on the current package and record the sunset review. |
| [First Expedition](35-FIRST-EXPEDITION.md) | Partial | 7 tracks | 45% | Wildlife, outfits, camp, machinery and paddling have individual routes. Join them with a named discovery and a photograph on one continuous outing. |
| [Procedural world generation](03-WORLD.md) | Partial | Open | 50% | [Windward regeneration](STATUS.md#082--regenerated-windward) kept seven placed actors and reloaded generated surfaces. Recreate the same seed in editor and package, then compare terrain, collision and authored overrides. |
| [Compass · settings and World Rules](Compass/README.md) | Source candidate (draft) | 12 · CP01–12 | ~25% | [Implementation ledger](returns/Compass/Implementation-20261224.md) and [draft #135](https://github.com/Kgray44/The-Unwritten-Lands/pull/135): initial portable contracts and actual native settings/Field Manual source. No native compilation or playable evidence during explicit Gaming Mode. Shared physics and world owners, full interactions, visual iteration and native qualification remain open; existing settings retain their own playable row. |
| [World saves and return](03-WORLD.md) | Playable | Open | 60% | [Windows 177](STATUS.md#windows-177) loaded an earlier waymark and saved again. Check upgrades and explicitly separate visits, photos and persistent worlds. |
| [Co-op · First Companion](04-PLAYER-NETWORK.md) | Local test | 5 pair scenarios | 30% | [Local peer](STATUS.md) wind and gesture trials exist. Repeat on matched packages, then test two devices, reconnects and internet play. |
| [Build and delivery](16-BUILD-PIPELINE.md) | Operational | Ongoing | — | Four Windows slots held 177–180 at review. For each release, reconcile the running identity, smoke results and fallback before changing the headline. |

## World

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Living Landscape](36-LIVING-LANDSCAPE.md) | Playable | 6 · LL01–06 | 55% | [Survey waterfalls](STATUS.md#fractured-waterfall-cliffs), valleys and the Windward coast are visible. Connect landforms, contact, sound and discovery on one walk. |
| [Verdant · reference landscapes](46-VERDANT.md) | Playable | 4 · V0–3 | 60% | Verdant Valleys offers multiple destinations. Compare new seeds and older saves for placement, visual variety and cost on return. |
| [Verdant II · Living Wilderness](54-VERDANT-II.md) | Partial | 3 · P0–2 | 40% | [Wildwood, Ridge and High Corrie](VERDANT-PROGRESS.md) have distinct stands. Prove a continuous transition with shelter, debris and animal activity. |
| [Living Canopy](78-LIVING-CANOPY.md) | Partial | 5 deliveries | 35% | [Highwood](STATUS.md#highwood-and-winch) adds an upper layer. Compare [tree sizes under fixed lighting](80-FOREST-QUALIFICATION.md#compare-tree-size-before-lighting) on the same walk. Measure sustained overhead cover, the largest gap and the return to open sky. |
| [Lantern Hollow · visual standard](135-LANTERN-HOLLOW.md) | Native comparison PASS; visual refinement active | 4 stages | 76% | [Wildwood art candidate](returns/Verdant/LanternTwin.md): Windows 251 exact private native comparison passed independently, 12 matched sites, 8,922 actual visual identities, 1,910 rock replacements, normal return/re-entry, unchanged saves, source material and wind, no supported fallbacks. Source-only ground and fern refinement pending native; physical scan contact, unsupported debris and uncapped performance remain unqualified. Whole combined build publication separately gated. |
| [Hanami · The Blossom Valleys](Hanami/README.md) | Design | 12 · HA01–12 | 0% | The [Rosewater Hollow walk](Hanami/Rosewater-Hollow.md) is proposed. Walk from evergreen shade to the cherry over the stream and back. Watch one petal drift with the current and another catch on the sheltered bank. |
| [Echoes · history and optional restoration](SYSTEMS.md#echoes-and-restoration) | Design | Open | 0% | Interface outline. Repair one element, leave the next ruin untouched and verify both histories after a season and a restart. |
| [Living Wilds](39-LIVING-WILDS.md) | Partial | 8 · LW01–08 | 40% | Gulls, squirrels, a stag and [rabbits](STATUS.md#a-rabbit-below-the-birches) have evidence. The [beaver](STATUS.md#swimming-through-wildwood) is an editor study. Verify habitat use across a revisit. |
| [Odyssey 01 · First Valley](85-ODYSSEY-01-FIRST-VALLEY.md) | Playable preview | 5 · A–E | 20% | A [solo walking preview](../README.md) and [terrain tests](STATUS.md#odyssey-intake) exist. Prove the full walk both ways with distance-based waterfall audio. Journey saving is open. |
| [Ocean and shore](06-WATER.md) | Playable | 6 · W0–5 | 45% | Windward has changing swell, breakers and shoreline response. Check the same landing in calm and storm conditions with the canoe. |
| [Confluence · connected water](33-CONFLUENCE.md) | Partial | 8 · C0–7 | 35% | Creek and hull queries support local play. [Hydraulic trials](returns/Confluence/Expedition.md) still need a live storage and flow balance across connected reaches. |
| [Stillwater · lakes and ponds](https://github.com/Kgray44/The-Unwritten-Lands/pull/94) | Design | 4 + extensions | 0% | Trace a generated lake from inlet to outlet. Show why a forest pond and an alpine tarn have different shores. A waterfall pool alone cannot pass this test. |

## Forest teams

These seven assignments contribute to Verdant. Their numbers identify workstreams, while the phase counts below come from each team’s own guide.

| Team | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [V1 Terra · landforms](47-VERDANT-TERRA.md) | Partial | 4 · T1–4 | 45% | Valley and bank relief exist. Verify drainage and support under a fallen tree across a tile boundary. |
| [V2 Arbor · trees](48-VERDANT-ARBOR.md) | Partial | 4 · A1–4 | 50% | [Maples](STATUS.md#wildwood-hillside-maples) and upper crowns are visible. Compare mature tree height, branch silhouette and wind at walking distance. |
| [V3 Biosphere · placement](49-VERDANT-BIOSPHERE.md) | Partial | 4 · B1–4 | 45% | Mixed ages and understory are present. Check duplicate trunks, forward sightlines and stable regrowth across reloads. |
| [V4 Aesthetica · materials](50-VERDANT-AESTHETICA.md) | Partial | 4 · F1–4 | 35% | Forest floor and rock treatments vary. Compare wet and dry close-ups to Lantern Hollow and inspect exposed soil between patches. |
| [V5 Ecoregions](55-VERDANT-II-ECOREGIONS.md) | Partial | Open | 35% | [Regional rules](../Source/UnwrittenLands/Verdant/Ecoregions) exist. Demonstrate three recognizable changes along one uninterrupted route without destination labels. |
| [V6 Relics · fallen wood](56-VERDANT-II-RELICS.md) | Partial | 3 initial | 35% | An [editor trial](STATUS.md#a-route-onto-the-fallen-spruce) put a squirrel on a fallen spruce. Prove a complete uprooting site, a usable refuge and a stable crossing. |
| [V7 Zephyr · weather effects](57-VERDANT-II-ZEPHYR.md) | Partial | 4 · Z1–4 | 35% | [Leaves on water](STATUS.md#maple-leaves-on-the-current) show local drift. Compare sheltered and exposed release, post-rain drips and settling when wind stops. |

## Player and interface

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Embodiment](20-EMBODIMENT.md) | Playable | 8 · E01–08 | 55% | Wren walks, gestures and carries equipment. Check foot planting on banks, hand contact on the canoe and cape motion during turns. |
| [Identity and Wardrobe](38-IDENTITY-WARDROBE.md) | Playable | 7 · IW01–07 | 55% | Live fitting, camera rotation and Apply Look work. Check every clothing layer after changing proportions, saving and restarting. |
| [Free Gaze](32-FREE-GAZE.md) | Playable | 10 · FG01–10 | 65% | Both perspectives and independent look are available. Repeat a moving switch under branches and at a wall, then raise and lower the camera. |
| [Field Camera](31-FIELD-CAMERA.md) | Playable | 10 · FC01–10 | 65% | Equip, focus, shoot, review and [capture after reload](STATUS.md#windows-177) work. Reopen a wildlife image with its original settings after travel and test privacy with a peer. |
| [Explorer’s Journey](37-EXPLORERS-JOURNEY.md) | Prototype | 8 · EJ01–08 | 20% | The journal supports photo notes. A private landmark prototype reached `7a5a6f5fe`. Verify naming a real place, revealing only visited ground and reopening the linked photograph. |
| [Wayfinder II · native UI](53-WAYFINDER-II.md) | Partial | 7 · WII-00–06 | 50% | Gestures, Wardrobe, Settings and Workshop are reachable. Repeat placement, cancel and return using both controller and mouse. Visual acceptance remains open. |
| [Wayfinder III · Ink & Earth](https://github.com/Kgray44/The-Unwritten-Lands/pull/92) | Private prototype | 6 · IE01–06 | 15% | Private editor control `7641afe41` exercised fitting and restart. Fix missing cards on first open, hover warnings and clipped controls at 130% scale. Review the manuscript pause screen in motion. |

## Building and travel

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Homestead](40-HOMESTEAD.md) | Playable | 8 · HS01–08 | 40% | Solo placement and use are available. Reopen a furnished shelter, remove a support and verify structural rules, permissions and recovery. |
| [Ingenuity](41-INGENUITY.md) | Playable | 9 · IN01–09 | 40% | [Ground rigs, wiring and the winch](ENGINEERING-ON-FOOT.md) work within a visit. Restore the same working assembly and its connections after reload. |
| [Physical engineering](45-PHYSICAL-ENGINEERING.md) | Partial | 8 tests · A–H | 35% | Gears, chains, belts and branching cables cover parts of the tests. Drive a lamp from a measured finite water supply and account for the losses. |
| [Tether · field winch](62-TETHER.md) | Playable | 12 · T00–10 + T01R | 40% | [Field pulls](STATUS.md#field-winch-travel), braking, lowering and refits exist. Repeat a climb with two gear sets and isolate the effect of powered assistance before testing moving loads. |
| [Driftwood · canoe and sailing](42-DRIFTWOOD.md) | Playable canoe | 8 · DW01–08 | 45% | [Solo boarding and strokes](STATUS.md#cedar-canoe-in-solo-windward) exist. Prove a packaged paddle out and back, then docking, persistent position and two paddlers. |
| [Sailing · Driftwood extension](42-DRIFTWOOD.md) | Local test | 2 · DW07–08 | 15% | Main has canoe sail controls. An [isolated C++ test](https://github.com/Kgray44/The-Unwritten-Lands/blob/0455cb9dc7a4e3a2b5479fc43383eb0d4db7fa11/docs/112-UNDER-SAIL-QUALIFICATION.md#what-is-known) showed drive at 10 kn and tripped the heel guard at 15 kn. Verify acceleration, tacking and loss of speed head to wind in a packaged canoe. |
| [Driftwood II · Under Sail](https://github.com/Kgray44/The-Unwritten-Lands/pull/99) | Design | 12 · DW-S01–12 | 0% | The crewed sloop is an open proposal. First repeat the sheltered canoe trip under paddle and sail, lower the lug and paddle back. |
| [Kestrel · gliders](https://github.com/Kgray44/The-Unwritten-Lands/pull/95) | Local test | 7 · K01–07 | 20% | [Draft #104](https://github.com/Kgray44/The-Unwritten-Lands/pull/104) passed seven portable C++ suites. The [Windows simulation](https://github.com/Kgray44/The-Unwritten-Lands/blob/1b3b11c7a5c79c9bc992a407251f0c267d887444/docs/returns/Kestrel/WindowsQualification-20261222.md) reproduced a 739.8 m glide from a simulated 100 m drop. Unreal play is untested. Compare a flat hop with a ridge launch, steer to two landing sites from the same lip, flare, fold and walk away. |
| [Kestrel 03 — Living Air](returns/Kestrel/LivingAir-20261223.md) | In progress | LA01–LA10 | 15% | Portable shared local air, mathematical ridge and thermal gain reproduced at 120/240 Hz; native integration and actual soaring qualification pending. |
| [Artisan · Gathering and crafting](https://github.com/Kgray44/The-Unwritten-Lands/blob/e680f7f89dc9b73623a350f4935c8daaec4c8fc5/docs/123-ARTISAN.md) | Local test | 7 · AT01–07 | 15% | [Draft #103](https://github.com/Kgray44/The-Unwritten-Lands/pull/103) builds on #101. [Eight portable C++ suites](https://github.com/Kgray44/The-Unwritten-Lands/blob/443fd018278307c2edaf44c88dce3c7ad1a3e76b/docs/returns/Artisan/Qualification-20261222.md) passed across AT01–07. Unreal play remains untested. In [From Tree to Water](https://github.com/Kgray44/The-Unwritten-Lands/blob/e680f7f89dc9b73623a350f4935c8daaec4c8fc5/docs/132-ARTISAN-TREE-TO-WATER.md), shape a paddle from a fallen billet, propel the canoe and recover the same paddle and offcut after reload. |
| [Quartermaster · inventory, materials and transport](https://github.com/Kgray44/The-Unwritten-Lands/pull/100) | Local test | 6 · Q01–06 | 20% | [Draft #101](https://github.com/Kgray44/The-Unwritten-Lands/pull/101) reports [25 passing portable suites](https://github.com/Kgray44/The-Unwritten-Lands/blob/47c4548bf794685a505cbad1b70e065e13ab6a27/docs/returns/Quartermaster/Qualification-20261222.md) covering transfers, stock claims, cutting, cargo and resupply. Unreal integration remains unverified. Run [First Delivery](https://github.com/Kgray44/The-Unwritten-Lands/blob/e9f0c3fa9e01fef85b0612a757bfb43792380c9c/docs/122-QUARTERMASTER-PLAYTESTS.md) on shore in the editor, then reload a journey save and check for one hung coil and one fitting in the drawer. |

## Rendering and tools

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Radiance · including III](69-RADIANCE.md) | Partial | 6 · R1–6 | 45% | [Forest eye](returns/Radiance/ForestEye.md) adjusts exposure under cover. Compare the dark approach, sunlit edge and moving foliage. [Radiance III](https://github.com/Kgray44/The-Unwritten-Lands/pull/91) extends R1–3. Physical HDR still needs a display test. |
| [Visual Fidelity](13-VISUAL-FIDELITY.md) | Ongoing review | Ongoing | — | Check a matched walk at ground level and on the horizon. Review moving grass, cloth and cable edges at the recorded render size. |
| [Weather and environmental motion](15-ENVIRONMENTAL-SIMULATION.md) | Playable | Open | 50% | Wind, rain, vegetation and water respond in Windward. Trace one gust from exposed ridge to sheltered shore and compare sound, motion and spray. |
| [Living Horizon · optimization](24-OPTIMIZATION-CAMPAIGN.md) | Partial | 12 · O00–11 | 35% | [Packaged measurements and experiments](returns/Optimization/README.md) exist. Compare worst frames, memory and visible detail on the same cold arrival and repeat visit. |
| [Living Lens · O11](29-LIVING-LENS-QUALIFICATION.md) | Prototype | 12 · O11.0–O11.11 | 25% | [Perception code](../Source/UnwrittenLands/Performance/Perception) and grass timing studies exist. Prove a faster ridge turn without missing vegetation, shadows or interaction. |
| [Quill · UE5 toolkit](https://github.com/Kgray44/The-Unwritten-Lands/pull/97) | Design | 1 mission | 0% | Seven workspaces and twelve checks are specified. Start by previewing tree cover, cancelling, applying, undoing and reopening a disposable map in the editor. |

## How to update

**Update the affected row when the work changes.** A new project, scope change, verified milestone, regression, blocker, integration, release or owner decision is a reason to edit. A routine commit alone is not.

1. **Find the scope.** Follow the project link. Use the guide’s own delivery sequence. Label tests, teams or settings explicitly where they stand in for phases. Use **Open** until a sequence exists. For a new project, add a row immediately and link its guide or proposal.
2. **Check what works.** Use the [delivery log](STATUS.md), [integration record](23-INTEGRATION.md), relevant return and build evidence. State where it ran. A private prototype stays private until integrated. A package smoke test covers only the route it exercised. Record visual approval separately.
3. **Estimate the scope.** Use 0% for ideas and design alone, about 10–25% for isolated implementation, 30–50% for working parts, 55–75% for a repeatable main loop and 80–95% for broad coverage with specific gaps. Reserve 100% for all required checks and acceptance. Use **—** for continuing responsibilities. Reduce estimates when scope grows or evidence fails.
4. **Leave one testable next step.** Update the review date, summary counts and relevant evidence link. Change the build line only with a matching publication record. Put long test results in the delivery log. Use Git history for earlier estimates.

### Evidence notes · 21 December

- **Windows 180.** The local worker recorded `Published 180 ce02ae559`. The verified and published receipts, slot 180 and launcher pointer agreed. The [earlier source log](STATUS.md#forest-eye) still names 179 as the last verified build. The +3.95 EV result was measured in the SDR editor. Hardware GI → Highwood shade, one step left from zero, enables the optional adjustment.
- **Private work.** The Lantern Hollow handoff uses `f3b19a54`. The Wayfinder III report at `553264e74` distinguishes its tested control from newer manuscript source. These local references explain why the estimates differ from what players can open in Windows 180.
- **Scope.** [First Expedition](35-FIRST-EXPEDITION.md) groups seven additions. [Art of Discovery](30-ART-OF-DISCOVERY.md) connects Free Gaze and Field Camera. Wayfinder II supersedes the original [interface plan](21-WAYFINDER.md). Living Lens belongs to Living Horizon, sailing to Driftwood and physical engineering to Ingenuity.
- **Open design references.** The Kestrel qualification guide in [#95](https://github.com/Kgray44/The-Unwritten-Lands/pull/95) and Lantern Hollow in [#96](https://github.com/Kgray44/The-Unwritten-Lands/pull/96) both use number 100. Resolve the numbering and cross-links when integrating them. A proposal link identifies scope, independently of any working prototype.
