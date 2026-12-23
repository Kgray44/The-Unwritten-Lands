# How a valley acquires a past

[Echoes](README.md) · [World generation](../03-WORLD.md) · [Atlas](../Atlas/README.md) · [Continuum](../Continuum/README.md)

Start with water, ground, seasons and resources. Before arrival, settle the large questions about the region. Decide which sites existed, what connected them, when they changed and what survived. Detailed construction and dressing can wait until needed. Do not run centuries of individual citizens, hydraulic ticks or leaves.

## Generate causes in order

1. **Pin the recipe.** Use Core's world descriptor, history profile, generator and rules revisions, regional technology, era bounds and authored overrides. Give each stage and stable site its own deterministic random stream. Canonically sort candidates and ties. Tile arrival order, thread count, graphics tier, device clock and player path must have no vote.
2. **Find viable ground.** Work from watershed, historic shorelines, gradients, substrate, floodplain, aspect, climate, underground voids, food potential, resources, harbors and mountain passes. Reserve spawn, safe exits, protected works, authored constraints and large stretches of unoccupied wilderness. Reject impossible foundations before scoring beauty. Never move a river to rescue a prefab.
3. **Choose a livelihood.** A mill needs usable flow and head plus supply and access. A quarry town needs stone and a way to move it. A fishing port needs shelter and navigable water. An orchard needs light, suitable soil and drainage. Check historical conditions at founding. A currently dry mill needs an explanation such as a changed channel. Keep a rejection reason for each discarded candidate.
4. **Grow a network.** Form clusters of households, occupations, shared services and stores around real demand. Compare travel cost over feasible road grades, river crossings, ferry landings, navigable reaches, mines and passes. Connect actual suppliers to users. A settlement without viable connections should stay small, adapt, relocate or disappear. Retain old alignments when trade moves.
5. **Give regions a character.** Use local materials, tools, roof pitch, joinery, openings, signs, practices and construction eras. A timber north, maritime trading coast, fortified mountain corridor and older monumental culture can coexist if resources, chronology and contact explain them. Trade can explain an imported bell. A purchased art style cannot create a civilization by itself.
6. **Advance in events.** Found, extend, trade, repair, invent, change governance, migrate, bypass, flood, burn, freeze, abandon or resettle. Track people, families, livelihoods, businesses, institutions and artifacts only to the detail needed for surviving evidence. Bound events per era and region. Use deterministic fallback to an uneventful period when no proposal fits.
7. **Reconstruct the last occupied state.** Fit streets, lots and buildings to the network, then apply dated losses and succession to produce the arrival state. Keep the undamaged plan, later repairs and observed remains distinguishable. Resolve the neighboring region's half of a bridge from one shared crossing record.
8. **Place evidence.** Anchor journals, signs, cargo, fragments, maps and remembered music to people, events and reachable targets. Give each a creation date and information available at that date. Decide where later movement or damage left the evidence. Fall back to independent environmental traces if paper is gone.
9. **Hand off the present.** Once initialized, live owners advance physical state. Future discoveries read that state and the original history. Never reroll an outcome because a player approached from the sea, changed language, installed new art or disabled hints.

## Worked seed narrative · the forge road

These dates are an illustrative fixture. They never prescribe an adventure for every world.

| Year | Earlier decision or event | What might survive at arrival |
| --- | --- | --- |
| 103 | Farmers settle a terrace above the river. | Dry foundations above a much lower flood line and a communal well. |
| 118 | Prospectors find iron under the ridge. | Test cuts, ore fragments and a cart trail to a real seam. |
| 126 | The community builds a water-powered forge. | Shaft seats, a millrace, slag and an upstream diversion. |
| 147 | A stone bridge connects the forge to the pass. | Paired abutments and wheel ruts on the same bearing. |
| 182 | Trade supports a growing town. | Larger storehouses, an inn and a second generation of stone additions. |
| 213 | A slide blocks the pass. | The old road terminates at a coherent scar and buried paving. |
| 227 | Carriers adopt a cheaper route elsewhere. | A newer road, declining shipments and redundant workshops. |
| 261 | The last households leave. | Portable goods are scarce. Heavy machinery and a few forgotten pieces remain. |
| 298 | A flood removes the lower span. | Downstream fragments, scour and high-water silt inside empty buildings. |
| 352 | The forge roof gives way. | Beams lie below their supports. Vegetation favors the new light. |
| 419 | Forest covers the old fields. | Boundaries and orderly fruit trees interrupt mixed woodland. |
| 487 | A player arrives. | The same site can be photographed, investigated, salvaged, repaired or bypassed. |

The flood cannot cause an exodus that happened 37 years earlier. A diary dated 250 cannot describe the flood. A later storyteller may conflate them, with that account recorded as belief. This is a useful negative test for the history generator.

## Stable records and region boundaries

| Record | Stable facts | Validation |
| --- | --- | --- |
| Region and culture | Region ID, contact edges, eras, resources, technology and negotiated border anchors | The road, pass and waterway agree on both sides. Mixed styles have a cause. |
| Person or group | ID, roles, relations, active intervals, residence and travel evidence | No eyewitness before birth, after death or in two incompatible places. |
| Site and works | Site ID, purpose, local frame, lots, component slots, service connections and prior plans | Keep identity across rename, collapse, conversion or a replacement mesh. |
| Event | ID, interval, participants, affected records, earlier causes, evidence and resulting changes | Causal links point backward. The prior state can sustain the change. |
| Trace | Source event, maker, creation time, medium, physical location history, reliability and discoverability | Distinguish a missing object from an invalid reference or an intentional false report. |
| Arrival snapshot | Pinned version, surviving structures, custody, ecology and cross-region commitments | Rebuilding in reverse order gives the same normalized result. |

For expandable worlds, commit a coarse network and boundary agreements before filling adjacent districts. Give each crossing one owner and stable endpoint pair. Extend beyond the frontier without revising already committed locations. A generated structure crossing a seam can have several streamed representations and only one stock balance.

For each decision, [Quill](../102-QUILL.md) should be able to show the reason, rejected alternatives, seed stream, dependency IDs and resulting evidence privately to developers. Compare the canonical records for the same seed with different scheduling and content quality. Compare distinct seeds for meaningful variation in routes, building plans and causes. Include a terrain where no settlement is viable. An empty valley is a valid result.
