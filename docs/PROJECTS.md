# The Unwritten Lands · Project overview

**Reviewed 22 December 2026** · [GitHub baseline 9ab66fb1](https://github.com/Kgray44/The-Unwritten-Lands/commit/9ab66fb1a58a67a515265eebaae1be8833cb5d92) · [Game revision ce02ae559](https://github.com/Kgray44/The-Unwritten-Lands/commit/ce02ae5592b303178172d13d325e3f020dd7ea56) · **Windows 180 published** · [How to play](../README.md) · [Delivery log](STATUS.md)

**96 entries** · 18 playable · 27 partial · 1 integrated preview awaiting a playtest · 24 local tests, prototypes or private previews · 24 designs · 2 ongoing responsibilities

Windward supports a solo outing with photography, outfit changes, camp building, wiring and paddling. The next question is what survives a restart. [Windows 177](STATUS.md#windows-177) restored a waymark and took a new photograph. That test leaves the camp, machinery and cargo to be checked separately.

| What to check next | What would count as progress |
| --- | --- |
| Can you see under the Highwood canopy? | Repeat the same walk from the clearing into deep shade and back. Keep bark legible and preserve the original Hardware GI sunlight. |
| Can you finish a trip and come back? | Reopen a saved outfit, photograph and camp after a cold restart. Record any temporary equipment separately. |
| Can you discover the First Valley falls? | Walk from a normal start, hear the water before the reveal and find the way back without a survey shortcut. |

[Foundations](#foundations) · [World](#world) · [Forest teams](#forest-teams) · [Player and interface](#player-and-interface) · [Building and travel](#building-and-travel) · [First outings](#first-outings) · [Rendering and tools](#rendering-and-tools) · [Performance missions](#performance-missions) · [Living world designs](#living-world-designs) · [How to update](#how-to-update)

**How to read the tables** · The phase column counts planned milestones in the linked scope. “Open” means the guide gives no fixed sequence. Progress estimates how much of that scope works, rounded to 5%. Rows include parent projects, named missions and continuing responsibilities. A phase can be partly working while later experiments are already running. “Playable” means a player can try a real part of the project. “Partial” means the evidence spans working pieces and unfinished integration. “Local test” and “Prototype” cover isolated work. Private previews and untested entries stay outside the playable count. Parent and child estimates overlap, so never average them into one game score.

## Foundations

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Genesis Core · First Footsteps](01-GENESIS.md) | Playable | 8 · P0–P7 | 90% | Seeded Windward, movement, both views, coast and saves work. Recheck the [shared walk](04-PLAYER-NETWORK.md) on the current package and record the sunset review. |
| [First Expedition](35-FIRST-EXPEDITION.md) | Partial | 7 tracks | 45% | Wildlife, outfits, camp, machinery and paddling have individual routes. Join them with a named discovery and a photograph on one continuous outing. |
| [Procedural world generation](03-WORLD.md) | Partial | Open | 50% | [Windward regeneration](STATUS.md#082--regenerated-windward) kept seven placed actors and reloaded generated surfaces. Recreate the same seed in editor and package, then compare terrain, collision and authored overrides. |
| [World saves and return](03-WORLD.md) | Playable | Open | 60% | [Windows 177](STATUS.md#windows-177) loaded an earlier waymark and saved again. Check upgrades and explicitly separate visits, photos and persistent worlds. |
| [Co-op · First Companion](04-PLAYER-NETWORK.md) | Local test | 5 pair scenarios | 30% | [Host and peer](STATUS.md#crosswind--2026-12-16) agreed on wind and rejected a guest override. Repeat on two matched Windows installs, then disconnect and rejoin over the internet. |
| [Field actions and shared gestures](20-EMBODIMENT.md) | Local test | Open | 30% | [Two editor worlds](STATUS.md#windward-103--from-spring-to-sea--18-december-2026) completed a handshake and high five. Repeat in a packaged pair, decline an invitation, then interrupt contact and check both players regain control. |
| [Build and delivery](16-BUILD-PIPELINE.md) | Operational | Ongoing | — | Four Windows slots held 177–180 at review. For each release, reconcile the running identity, smoke results and fallback before changing the headline. |

## World

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Living Landscape](36-LIVING-LANDSCAPE.md) | Playable | 6 · LL01–06 | 55% | [Survey waterfalls](STATUS.md#fractured-waterfall-cliffs), valleys and the Windward coast are visible. Connect landforms, contact, sound and discovery on one walk. |
| [Procedural wilderness](76-PROCEDURAL-WILDERNESS.md) | Partial | 5 field passes | 35% | [Windows 165](STATUS.md#crest-spray-and-mist) showed a waterfall crest and drifting spray in survey. Follow a tributary from the forest to the bank without shortcuts and identify the same outcrop on the way back. |
| [World survey · rivers and terrain](76-PROCEDURAL-WILDERNESS.md#starting-evidence) | Playable | Open | 60% | [Windows 160](STATUS.md#surveying-three-rivers-in-windows-160) visited three seeds. [177](STATUS.md#windows-177) repeated the bank approach on 204. Compare terrain signatures on all three with a checker that works outside the editor. |
| [Verdant · reference landscapes](46-VERDANT.md) | Playable | 4 · V0–3 | 60% | Verdant Valleys offers multiple destinations. Compare new seeds and older saves for placement, visual variety and cost on return. |
| [Verdant II · Living Wilderness](54-VERDANT-II.md) | Partial | 3 · P0–2 | 40% | [Wildwood, Ridge and High Corrie](VERDANT-PROGRESS.md) have distinct stands. Prove a continuous transition with shelter, debris and animal activity. |
| [Living Canopy](https://github.com/Kgray44/The-Unwritten-Lands/pull/91) | Partial | 5 settings | 35% | [Highwood](STATUS.md#highwood-and-winch) adds an upper layer. Measure sustained overhead cover while walking, including the largest gap and the return to open sky. |
| [Lantern Hollow · visual standard](https://github.com/Kgray44/The-Unwritten-Lands/pull/96) | Private preview | 4 stages | 15% | The separate art walk sets the reference. Rebuild Wildwood’s trees, ground and rock ledges on unchanged geography, then compare collision, frame time and saves. |
| [Living Wilds](39-LIVING-WILDS.md) | Partial | 8 · LW01–08 | 40% | Gulls, squirrels, a stag and [rabbits](STATUS.md#a-rabbit-below-the-birches) have evidence. The [beaver](STATUS.md#swimming-through-wildwood) is an editor study. Verify habitat use across a revisit. |
| [Odyssey · landscape composition](83-ODYSSEY.md) | Prototype | Open | 15% | [Seed 204](STATUS.md#odyssey-intake) has two terrain paths and three proposed homesites. On an unfamiliar seed, recognize one summit from two approaches and compare buildable sites for access and flooding. |
| [Odyssey 01 · First Valley](85-ODYSSEY-01-FIRST-VALLEY.md) | Integrated preview | 5 · A–E | 20% | The [solo entry](../README.md) uses two groves. Its [1,459 m route](STATUS.md#windows-174) passed offline terrain checks. Walk from spawn to the falls and back in a package, hear the water before seeing it and verify the exit. No journey save yet. |
| [Ocean and shore](06-WATER.md) | Playable | 6 · W0–5 | 45% | Windward has changing swell, breakers and shoreline response. Check the same landing in calm and storm conditions with the canoe. |
| [Confluence · connected water](33-CONFLUENCE.md) | Partial | 8 · C0–7 | 35% | Creek and hull queries support local play. [Hydraulic trials](returns/Confluence/Expedition.md) still need a live storage and flow balance across connected reaches. |
| [Stillwater · lakes and ponds](https://github.com/Kgray44/The-Unwritten-Lands/pull/94) | Design | 4 + extensions | 0% | Trace a generated lake from inlet to outlet. Show why a forest pond and an alpine tarn have different shores. A waterfall pool alone cannot pass this test. |
| [Stillwater 01 · The First Waters](https://github.com/Kgray44/The-Unwritten-Lands/blob/601ae43541de14ec77491a7c91e9f3e03ec4bf08/docs/92-STILLWATER-01.md) | Design | 4 · A–D | 0% | [#94](https://github.com/Kgray44/The-Unwritten-Lands/pull/94) proposes a reachable shore. Walk there from an ordinary start, follow the lake outlet and compare access at a pond and a tarn. |

## Forest teams

These seven assignments contribute to Verdant. Their numbers identify workstreams, while the phase counts below come from each team’s own guide.

| Team | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [V1 Terra · landforms](47-VERDANT-TERRA.md) | Partial | 4 · T1–4 | 45% | [Corridor and bank checks](STATUS.md#odyssey-intake) reached main. [Bedrock masks](https://github.com/Kgray44/The-Unwritten-Lands/pull/82) remain a separate proposal. Verify drainage and fallen-tree support across a tile boundary. |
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
| [The Art of Discovery](30-ART-OF-DISCOVERY.md) | Playable | 2 tracks | 60% | [PhotoWalk](STATUS.md#094--following-the-creek-by-ear) combined independent look, walking, focus, capture and field-of-view recovery in PIE. Repeat after a seated view change with a controller and check the original framing returns. |
| [Free Gaze](32-FREE-GAZE.md) | Playable | 10 · FG01–10 | 65% | Both perspectives and independent look are available. Repeat a moving switch under branches and at a wall, then raise and lower the camera. |
| [Field Camera](31-FIELD-CAMERA.md) | Playable | 10 · FC01–10 | 65% | Equip, focus, shoot, review and [capture after reload](STATUS.md#windows-177) work. Reopen a wildlife image with its original settings after travel and test privacy with a peer. |
| [Explorer’s Journey](37-EXPLORERS-JOURNEY.md) | Prototype | 8 · EJ01–08 | 20% | The journal supports photo notes. A private landmark prototype reached `7a5a6f5fe`. Verify naming a real place, revealing only visited ground and reopening the linked photograph. |
| [Explorer’s Journal · field notes and photographs](37-EXPLORERS-JOURNEY.md) | Playable | Open | 55% | [Windows 098](STATUS.md#windward-098--quick-settings-and-field-observations--18-december-2026) supports private observations. [#80](https://github.com/Kgray44/The-Unwritten-Lands/pull/80) proposes linked browsing. Reopen a long note from its photo and return to the same entry after travel. |
| [Wayfinder II · native UI](53-WAYFINDER-II.md) | Partial | 7 · WII-00–06 | 50% | The [Windows 145 gate](STATUS.md#windows-145-published--windward-live-fitting-and-field-systems) verified the ordinary Wardrobe route after the missing creator fix. [Issue #88](https://github.com/Kgray44/The-Unwritten-Lands/issues/88) remains open. Check controller focus, large text and owner visual approval separately. |
| [Settings, keybinds and help](23-INTEGRATION.md#standing-owner-direction--settings-and-help) | Playable | Open | 60% | [Quick settings](../README.md) support Apply and unsaved changes. [Highwood](returns/Radiance/Highwood179.md) exercised confirmation, cancellation and restart. Rebind a field action, check its hint, reset and reopen the profile. |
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
| [Kestrel · gliders](https://github.com/Kgray44/The-Unwritten-Lands/pull/95) | Local test | 7 · K01–07 | 25% | [Draft #104](https://github.com/Kgray44/The-Unwritten-Lands/pull/104) includes an editable [Flight Lab](https://github.com/Kgray44/The-Unwritten-Lands/blob/b44d7212ff8f32e16782b34ff8d1ce9cf7f9de21/docs/returns/Kestrel/ComponentLab-20261222.md). [12 MSVC tests](https://github.com/Kgray44/The-Unwritten-Lands/blob/b44d7212ff8f32e16782b34ff8d1ce9cf7f9de21/docs/returns/Kestrel/WindowsThird-20261222.md) passed at `f8095cd`. A powered tow released at 11.60 m/s in simulation. Verify real wing clearance and landing contact in Unreal. |
| [Artisan · gathering and crafting](https://github.com/Kgray44/The-Unwritten-Lands/pull/102) | Local test | 7 · AT01–07 | 25% | [Draft #103](https://github.com/Kgray44/The-Unwritten-Lands/pull/103) builds on #101. [12 MSVC tests](https://github.com/Kgray44/The-Unwritten-Lands/blob/591759e40d9a7cbe69cdf75ee701fd1ec89929d6/docs/returns/Artisan/WindowsThird-20261222.md) passed at `7480cce`. The [workshop prototype](https://github.com/Kgray44/The-Unwritten-Lands/blob/591759e40d9a7cbe69cdf75ee701fd1ec89929d6/docs/returns/Artisan/ProvenanceLab-20261222.md) displays individual materials. Craft from two stacks in Unreal and verify the finished object and leftovers after a restart. |
| [Quartermaster · inventory, materials and transport](https://github.com/Kgray44/The-Unwritten-Lands/pull/100) | Local test | 6 · Q01–06 | 25% | [Draft #101](https://github.com/Kgray44/The-Unwritten-Lands/pull/101) covers custody, packing, cutting, cargo and resupply. [31 Linux tests and 7 focused MSVC tests](https://github.com/Kgray44/The-Unwritten-Lands/blob/047e6df0dbc65d457c83db73bbcc47d2c40bf82e/docs/returns/Quartermaster/WindowsThird-20261222.md) passed at `c7060f4`. Interrupt a shipment in Unreal, then reload and reconcile every item with the ledger. |
| [Individual material history · Quartermaster Q04](https://github.com/Kgray44/The-Unwritten-Lands/blob/047e6df0dbc65d457c83db73bbcc47d2c40bf82e/docs/returns/Quartermaster/IndividualHistory-20261222.md) | Prototype | Open | 20% | A portable test split and recombined 100 twigs with separate identities. Trace a selected part through [crafting](https://github.com/Kgray44/The-Unwritten-Lands/blob/591759e40d9a7cbe69cdf75ee701fd1ec89929d6/docs/returns/Artisan/RecipeReceipt-20261222.md), [installation](https://github.com/Kgray44/The-Unwritten-Lands/blob/047e6df0dbc65d457c83db73bbcc47d2c40bf82e/docs/returns/Quartermaster/InstallationReceipt-20261222.md) and [glider exchange](https://github.com/Kgray44/The-Unwritten-Lands/blob/b44d7212ff8f32e16782b34ff8d1ce9cf7f9de21/docs/returns/Kestrel/ExchangeReceipt-20261222.md) in one world save. Reject a stale swap without duplicating the part. |
| [The Art of Effortless Realism](https://github.com/Kgray44/The-Unwritten-Lands/blob/e9f0c3fa9e01fef85b0612a757bfb43792380c9c/docs/114-EFFORTLESS-REALISM.md) | Design | Open | 0% | [#100](https://github.com/Kgray44/The-Unwritten-Lands/pull/100) proposes a shared interaction standard. Compare one-action loading with manual placement. Confirm both change the same boat’s trim and count how often a new player has to open a menu. |

## First outings

These are end-to-end tests of the projects above. The percentages credit only the parts of each outing that have evidence. None has a verified complete Unreal trip.

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Quartermaster · First Delivery](https://github.com/Kgray44/The-Unwritten-Lands/blob/e9f0c3fa9e01fef85b0612a757bfb43792380c9c/docs/122-QUARTERMASTER-PLAYTESTS.md) | Prototype | 6 steps | 25% | The [boathouse fixture](https://github.com/Kgray44/The-Unwritten-Lands/blob/047e6df0dbc65d457c83db73bbcc47d2c40bf82e/docs/returns/Quartermaster/FirstDelivery.md) includes an optional Unreal component. Run the crate-to-bench route from empty hands, restart and find one hung coil and one spare fitting in the drawer. |
| [Artisan · From Tree to Water](https://github.com/Kgray44/The-Unwritten-Lands/blob/e680f7f89dc9b73623a350f4935c8daaec4c8fc5/docs/132-ARTISAN-TREE-TO-WATER.md) | Local test | 3 · AT01–03 | 20% | [Portable tests](https://github.com/Kgray44/The-Unwritten-Lands/blob/591759e40d9a7cbe69cdf75ee701fd1ec89929d6/docs/returns/Artisan/WindowsQualification-20261222.md) cover paddle and dugout work. Shape a billet, propel the canoe with that paddle, then reopen the same paddle and offcut after travel. |
| [Kestrel 01 · First Flight](https://github.com/Kgray44/The-Unwritten-Lands/blob/753e675a4ef5e213ccb6d0d608d7f992f9d27cd3/docs/99-KESTREL-01-FIRST-FLIGHT.md) | Local test | 4 · A–D | 20% | The [Windows simulation](https://github.com/Kgray44/The-Unwritten-Lands/blob/b44d7212ff8f32e16782b34ff8d1ce9cf7f9de21/docs/returns/Kestrel/WindowsQualification-20261222.md) glided 739.8 m from a 100 m drop. Compare a flat hop with a ridge launch in Unreal, choose two landings from the same lip, flare and walk away. |
| [Driftwood II · First Voyage](https://github.com/Kgray44/The-Unwritten-Lands/blob/0455cb9dc7a4e3a2b5479fc43383eb0d4db7fa11/docs/113-UNDER-SAIL-FIRST-VOYAGE.md) | Design | 5 route stops | 0% | The [crewed boat proposal](https://github.com/Kgray44/The-Unwritten-Lands/pull/99) calls for a trip around a wooded island. First leave a sheltered berth, tack, land and recover under oars if the wind dies. |

## Rendering and tools

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Radiance · rendering and display](69-RADIANCE.md) | Partial | 6 · R1–6 | 45% | [Ten comparison scenes](74-RADIANCE-QUALIFICATION.md) cover the three workstreams below. Check cape edges, dark bark and sunlit water in one walk at a recorded render size and frame rate. |
| [Radiance · Clarity](70-RADIANCE-CLARITY.md) | Partial | R1 | 35% | [Native capture checks](STATUS.md#motion-and-terrain-checks) found zero blur on 162 shots after the fix. Compare moving cape, grass and wires at normal speed. A zero blur setting alone cannot rule out ghosting. |
| [Radiance · Atmosphere and shaders](71-RADIANCE-ATMOSPHERE.md) | Partial | Open | 40% | [Wildwood in the editor](STATUS.md#golden-light-in-wildwood) combines shafts, cloud shadows and light-sensitive particles. Follow one cloud across a clearing and test whether a shower suppresses dry dust. |
| [Radiance · Spectrum and HDR](72-RADIANCE-SPECTRUM.md) | Partial | R5 | 30% | [Calibration controls](returns/Radiance/Highwood179.md) exist. Captures were SDR. Verify effective HDR output on the OLED, near-black steps, highlights, UI white and fallback after reconnect. |
| [Radiance II · Golden Forest](23-INTEGRATION.md#radiance-ii-and-on-foot-controls) | Partial | Open | 45% | The [moderated response](STATUS.md#golden-light-in-wildwood) ran in ordinary standalone Wildwood. Compare shafts and grass detail on the same route at 60 Hz, then measure cost without captures. |
| [Radiance III · Physical Light](https://github.com/Kgray44/The-Unwritten-Lands/blob/6fb8b434a67ecc0f5d999ac22623af0b0ec2dce9/docs/77-RADIANCE-III.md) | Partial | R1–3 extension | 35% | [Highwood](STATUS.md#highwood-light) verified the optional traced sun and fog setting after restart. Two experimental modes hung the device and were removed. [Forest eye](returns/Radiance/ForestEye.md) reached +3.95 EV in SDR. Repeat the dark walk and check that the sunlit edge stays unchanged. |
| [Visual Fidelity](13-VISUAL-FIDELITY.md) | Ongoing review | Ongoing | — | Check a matched walk at ground level and on the horizon. Review moving grass, cloth and cable edges at the recorded render size. |
| [Weather and environmental motion](15-ENVIRONMENTAL-SIMULATION.md) | Playable | Open | 50% | Wind, rain, vegetation and water respond in Windward. Trace one gust from exposed ridge to sheltered shore and compare sound, motion and spray. |
| [Environmental audio](15-ENVIRONMENTAL-SIMULATION.md) | Partial | Open | 40% | [ListenB](STATUS.md#094--following-the-creek-by-ear) captured creek, cover and shore responses in the editor. Approach the First Valley falls behind rock, turn away and confirm the source stays anchored to the water. |
| [Native Unreal Editor authoring](02-EDITOR.md) | Partial | Open | 45% | [Windward 082](STATUS.md#082--regenerated-windward) regenerated and reopened in the editor. Change a parameter on a disposable copy, preserve a hand-placed actor and verify the result after reopening in PIE. This predates Quill. |
| [Quill · UE5 toolkit](https://github.com/Kgray44/The-Unwritten-Lands/pull/97) | Design | 1 mission | 0% | Seven workspaces and twelve checks are specified. Start by previewing tree cover, cancelling, applying, undoing and reopening a disposable map in the editor. |

## Performance missions

[Living Horizon · optimization](24-OPTIMIZATION-CAMPAIGN.md) has [twelve missions](returns/Optimization/README.md). An offline comparison can establish that two methods agree. A speedup needs comparable timings from the running game.

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Living Horizon · optimization](24-OPTIMIZATION-CAMPAIGN.md) | Partial | 12 · O00–11 | 35% | [Packaged measurements and experiments](returns/Optimization/README.md) exist. Compare worst frames, memory and visible detail on the same cold arrival and repeat visit. |
| [O00 · Performance Observatory](returns/Optimization/O00.md) | Partial | Open | 40% | Opt-in collection and editor log parsing were tested. Compare hidden, visible and disabled telemetry on the same walk and measure its overhead. |
| [O01 · Canopy](returns/Optimization/O01.md) | Prototype | Open | 20% | Replaying shadow logs exposed overflow and material failures. Repeat the worst turn under current trees and compare shadow coverage and GPU cost. |
| [O02 · Living Horizon streaming](returns/Optimization/O02.md) | Prototype | Open | 25% | An isolated chunk queue budgets preparation and retirement. Cross a tile edge at sprint speed and verify collision comes first, with no visible gaps or long frames. |
| [O03 · Atmosphere](returns/Optimization/O03.md) | Local test | Open | 15% | Two deterministic light checks passed. Measure cloud, fog and sky costs during sunset and compare shadow movement before changing update frequency. |
| [O04 · Ocean](returns/Optimization/O04.md) | Local test | Open | 20% | The standalone wave experiment matched 9,540 queries. Compare shoreline, hull response and frame cost in a live crossing. |
| [O05 · Environmental motion](returns/Optimization/O05.md) | Local test | Open | 20% | [Rain trial #29](https://github.com/Kgray44/The-Unwritten-Lands/pull/29) saved about 22% of terrain queries but ran slower. Keep the current path and measure total cost during rain and spray. |
| [O06 · Resource Governor](returns/Optimization/O06.md) | Prototype | Open | 20% | A read-only preflight recommended deferring work under load. Verify the recommendation clears when pressure falls and respects the existing worker. |
| [O07 · Character and interface](returns/Optimization/O07.md) | Local test | Open | 20% | Menu replay checks passed. [#27](https://github.com/Kgray44/The-Unwritten-Lands/pull/27) identifies a gap between requesting and drawing the chart. Verify actual submission before timing the overlay. |
| [O08 · Adaptive Fidelity](returns/Optimization/O08.md) | Prototype | Open | 15% | Offline policy and renderer inventory exist. Replay a sustained load spike and check recovery without oscillation, lost reflections or overwritten preferences. |
| [O09 · Seamless Arrival](returns/Optimization/O09.md) | Local test | Open | 20% | Seven offline checks and three historical logs cover startup. Repeat cold and warm arrival on one build and time the first controllable frame and first turn. |
| [O10 · Qualification](returns/Optimization/O10.md) | Partial | Open | 40% | The reader rejects invalid samples. [Packaged 093](returns/Optimization/O11-Play093.md) provides a reference. Repeat a matched route with frame tails, memory and a separate image pass. |
| [O11 · Living Lens](29-LIVING-LENS-QUALIFICATION.md) | Prototype | 12 · O11.0–O11.11 | 25% | [Perception code](../Source/UnwrittenLands/Performance/Perception) and grass timing studies exist. Prove a faster ridge turn without missing vegetation, shadows or interaction. |

## Living world designs

[Design guide and decisions](Living-World/README.md) · [The First Week](Living-World/First-Week.md) · 22 December 2026

The following rows measure the new extensions only. First Companion, waymarks, environmental audio, existing wildlife and the other earlier routes keep their own evidence above. The 102 phases below are planned demonstrations. None has been credited merely for having a guide.

| Project | Status | Phases | Roughly done | Evidence and next check |
| --- | --- | ---: | ---: | --- |
| [Continuum · Persistence and world history](Continuum/README.md) | Design | 7 · CT01–CT07 | 0% | Restart with a loaded canoe, wired mill and the same camp. Compare identities and quantities. |
| [Atlas · Continuous geography and streaming](Atlas/README.md) | Design | 6 · AL01–AL06 | 0% | Cross a watershed seam by foot, glider and boat. Check collision before arrival. |
| [Fellowship · Cooperative worlds](Fellowship/README.md) | Design | 6 · FS01–FS06 | 0% | Reconnect mid-build and recover a shared camp without duplicating supplies. |
| [Solstice · Astronomy, calendars and seasons](Solstice/README.md) | Design | 6 · SO01–SO06 | 0% | Sleep across dawn and compare sun, snow and mill work with continuous play. |
| [Succession · Ecosystems and natural trails](Succession/README.md) | Design | 6 · SU01–SU06 | 0% | Revisit a cut clearing and compare it with a protected control plot. |
| [Undertow · Swimming, diving and water rescue](Undertow/README.md) | Design | 5 · UT01–UT05 | 0% | Fall overboard, swim to the ladder and board a moving boat in both views. |
| [Hollow · Caves and underground exploration](Hollow/README.md) | Design | 6 · HO01–HO06 | 0% | Descend on a line, follow water through a mountain and exit behind the falls. |
| [Silverfin · Aquatic life and fishing](Silverfin/README.md) | Design | 6 · SF01–SF06 | 0% | Observe one pool, land and release a fish, then check the population. |
| [Vitality · Exertion, comfort and optional survival](Vitality/README.md) | Design | 5 · VI01–VI05 | 0% | Climb in rain and recover by a fire without mandatory food or meters. |
| [Lifeline · Recovery and rescue](Lifeline/README.md) | Design | 5 · LF01–LF05 | 0% | Recover a grounded, loaded boat twice and verify one boat and one manifest. |
| [Hearth · Life at home](Hearth/README.md) | Design | 5 · HE01–HE05 | 0% | Return to a decorated cottage, cook together and share one album page privately. |
| [Harvest · Gardens and agriculture](Harvest/README.md) | Design | 5 · HV01–HV05 | 0% | Irrigate two plots from one finite tank and compare uptake across a reload. |
| [Ember · Heat, combustion and thermal engineering](Ember/README.md) | Design | 6 · EM01–EM06 | 0% | Warm two cabins with equal fuel and compare insulation, cooling and safe fire limits. |
| [Resonance · Acoustics and mechanical sound](Resonance/README.md) | Design | 6 · RS01–RS06 | 0% | Hear the same waterfall around a cliff and through a closing door. |
| [Prologue · First Arrival](Prologue/README.md) | Design | 5 · PG01–PG05 | 0% | Enter a new world, take a first photograph and return without repeated lessons. |
| [Open Doors · Accessibility](Open-Doors/README.md) | Design | 6 · ODR01–ODR06 | 0% | Complete an outing with remapped controls, reduced motion and directional captions. |
| [Babel · Localization and measurements](Babel/README.md) | Design | 5 · BB01–BB05 | 0% | Read one fitting in two locales and change units without altering its geometry. |
| [Evermore · World endurance and qualification](Evermore/README.md) | Design | 6 · EV01–EV06 | 0% | Compare accelerated and continuous histories and reproduce the first divergence. |

## How to update

**Update the affected row when the work changes.** A new project, scope change, verified milestone, regression, blocker, integration, release or owner decision is a reason to edit. A routine commit alone is not.

1. **Find the scope.** Follow the project link. Use the guide’s own delivery sequence. Label tests, teams or settings explicitly where they stand in for phases. Use **Open** until a sequence exists. For a new project, add a row immediately and link its guide or proposal.
2. **Check what works.** Use the [delivery log](STATUS.md), [integration record](23-INTEGRATION.md), relevant return and build evidence. State where it ran. A private prototype stays private until integrated. A package smoke test covers only the route it exercised. Record visual approval separately.
3. **Estimate the scope.** Use 0% for ideas and design alone, about 10–25% for isolated implementation, 30–50% for working parts, 55–75% for a repeatable main loop and 80–95% for broad coverage with specific gaps. Reserve 100% for all required checks and acceptance. Use **—** for continuing responsibilities. Reduce estimates when scope grows or evidence fails.
4. **Leave one testable next step.** Update the review date, summary counts and relevant evidence link. Change the build line only with a matching publication record. Put long test results in the delivery log. Use Git history for earlier estimates.

### Evidence notes · 22 December 2026

- **Draft implementations.** [Quartermaster #101](https://github.com/Kgray44/The-Unwritten-Lands/pull/101) at `047e6df`, [Artisan #103](https://github.com/Kgray44/The-Unwritten-Lands/pull/103) at `591759e` and [Kestrel #104](https://github.com/Kgray44/The-Unwritten-Lands/pull/104) at `b44d721` include newer transaction records than their linked Windows test runs. The test counts belong to those earlier revisions. The three drafts still need an Unreal build, a shared save and a multiplayer check. Artisan targets the Quartermaster branch. Kestrel tests their shared exchange separately.
- **Windows 180.** The publication record carried forward from [#98](https://github.com/Kgray44/The-Unwritten-Lands/pull/98) reports `Published 180 ce02ae559`. The verified and published receipts, slot 180 and launcher pointer agreed. The [earlier source log](STATUS.md#forest-eye) still names 179 as the last verified build. The +3.95 EV result was measured in the SDR editor. Hardware GI → Highwood shade, one step left from zero, enables the optional adjustment.
- **Private work.** The Lantern Hollow handoff uses `f3b19a54`. The Wayfinder III report at `553264e74` distinguishes its tested control from newer manuscript source. These local references explain why the estimates differ from what players can open in Windows 180.
- **Scope.** [First Expedition](35-FIRST-EXPEDITION.md) groups seven additions. [Art of Discovery](30-ART-OF-DISCOVERY.md) connects Free Gaze and Field Camera. Wayfinder II supersedes the original [interface plan](21-WAYFINDER.md). Living Lens belongs to Living Horizon, sailing to Driftwood and physical engineering to Ingenuity.
- **Open design references.** The Kestrel qualification guide in [#95](https://github.com/Kgray44/The-Unwritten-Lands/pull/95) and Lantern Hollow in [#96](https://github.com/Kgray44/The-Unwritten-Lands/pull/96) both use number 100. Resolve the numbering and cross-links when integrating them. A proposal link identifies scope, independently of any working prototype.
