# 98 · Kestrel integration and ownership

[Charter](95-KESTREL.md) · [Flight model](96-KESTREL-FLIGHT.md) · [Workshop and tow](97-KESTREL-ENGINEERING.md) · **Integration** · [First Flight](99-KESTREL-01-FIRST-FLIGHT.md) · [Field tests](100-KESTREL-QUALIFICATION.md) · [Launch prompts](101-KESTREL-LAUNCH.md)

**Proposed handoff boundaries · 21 December 2026.** Read the [implementation contract](../AGENTS.md), [Genesis](01-GENESIS.md), [register](23-INTEGRATION.md), [shared contracts](43-EXPANSION-INTEGRATION.md) and [productive execution policy](44-PRODUCTIVE-EXECUTION.md). These responsibilities describe interfaces. Only Core can confirm live owners, paths, native asset leases and a playable integration.

## Where the work belongs

| Area | Contribution to flight | Boundary |
| --- | --- | --- |
| Kestrel | Deployment state, aerodynamic calculations, wing profiles, rig-specific feedback and reproducible flight tests | Return a bounded movement contribution. No second pawn, physics world or camera |
| Genesis Core and [player movement](04-PLAYER-NETWORK.md) | Validate intent, advance one movement path, resolve collision, network prediction, input, persistence and publication | Approve shared changes on the actual base. Keep a way to disable the feature and load old worlds |
| [Embodiment](20-EMBODIMENT.md) and [Wardrobe](38-IDENTITY-WARDROBE.md) | Harness clearance, garment conflicts, grips, suspended pose, foot contact and runout | Preserve chosen outfit and pack identity. Visual bones never move a physical attachment |
| [Free Gaze](32-FREE-GAZE.md), [Field Camera](31-FIELD-CAMERA.md) and [Wayfinder](53-WAYFINDER-II.md) | Independent look, view obstruction, optional cues, binding conflicts and cancel behavior | No new view stack, forced photograph, discovery leak or compulsory speedometer |
| [Environment](15-ENVIRONMENTAL-SIMULATION.md), [Living Air](Weatherglass/Living-Air/Sample.md) and [Zephyr](57-VERDANT-II-ZEPHYR.md) | Time-aligned wind, exposure, air layers and matching signs in grass, mist and cloth | Authoritative sampling remains independent of cosmetic quality |
| [Ingenuity](45-PHYSICAL-ENGINEERING.md), [Tether](62-TETHER.md) and [Homestead](40-HOMESTEAD.md) | Part identity, line generation, real work, support and release | Apply each impulse once. Preserve other players' consent and property |
| [Odyssey](83-ODYSSEY.md), [Verdant](54-VERDANT-II.md), [Water](06-WATER.md) and [Driftwood](42-DRIFTWOOD.md) | Existing geography, obstruction, shoreline, surface and moving hull queries | Water owns immersion. Landing near a vessel never auto-boards it or transfers authority |
| [Living Lens](27-LIVING-LENS.md), [Radiance](69-RADIANCE.md) and Fidelity | Predict descent, maintain distant coverage, review legibility in motion | Visual settings cannot change lift, collision, weather or a companion's existence |

## One accepted movement history

Use the [shared snapshot](Weatherglass/Living-Air/Runtime.md) for flight, flare, instruments and replay. Keep one force integration and physical sweep. A late optional weather tile cannot collapse a wing. Qualify actual long frames, sloped impacts and terminal restoration under [LA08–09](Weatherglass/Living-Air/Qualification.md).

1. Standalone acts locally as authority. For listen-server play send sequenced actions and bounded control axes. Resolve the pawn, rig ID and revision, world generation and movement frame. Reject stale, repeated, impossible or unauthorized transitions. Never accept a client-supplied lift value, position or touchdown.
2. Extend the admitted character movement prediction path. Save the phase, timing, attitude, relevant control edges, rig revision, environmental identity and line generation needed for replay. Do not combine moves across open, close, release or contact edges. Reconcile from authoritative state and replay outstanding moves without repeating mechanical sounds, work or rewards.
3. Replicate accepted phase and start time, rig identity and necessary attitude or load cues alongside ordinary movement. A late observer should see a wing halfway open or already loaded. Interpolate cosmetic fabric locally. A missing mesh can use a proxy while the shared envelope remains valid.
4. Derive the collision envelope from the accepted opening fraction, span and attitude. Sweep both pilot and wing through translation and rotation, including between low-rate samples. Check actual physical trunks, overhangs and player structures. Keep distant foliage cards and cloth animation out of authoritative contact. Prevent turning sideways through a gap narrower than the swept assembly.
5. Handle moving platforms, water entry, hard contact, world edges and unloaded destinations explicitly. Continue the existing safe movement or recovery path. Never create a new safe anchor over empty air. A menu can suppress local controls while network simulation advances. Clear held inputs on focus loss and require a fresh action on return.

## Save, reconnect and rollback

Persist the equipment identity, assembly version, location and last validated recovery point under existing save ownership. For K01, propose restoring a solo midair save at a known safe point with the rig folded until full flight restoration is supported. Make that limitation visible before relying on it. Revalidate footing and world identity. Preserve the original save on failure.

On a live server, rejoin the existing authoritative pawn if valid. Otherwise clear orphaned line and flight state exactly once and use normal recovery. Never replay a tow grant or duplicate carried gear. A late observer cannot cause the pilot to respawn. Existing saves without a rig load normally. If disabling Kestrel, preserve stored assembly data and recover active pilots before removing movement support.

## The view from above

Use a real ridge, forked river, lake shore and forest edge when available. From the high line, identify the landmark that guided the foot journey. On a second run follow another drainage, turn back and find the same clearing. Keep room for a failed route, a player-built obstruction and a different way home. Record missing terrain opportunities for Odyssey. No corridor cutting, forced crest, map reveal or world rewrite.

Estimate physical lookahead from speed, turn reach, descent and observed readiness latency. A first lower bound on forward distance is speed times high-percentile readiness time plus a margin. Expand for turns, aborted approaches and the swept wings. Track time to ground separately. A downward dive may need nearby collision sooner than distant scenery. Preserve all-direction fallback and union physical needs across players while each view manages its own shading and cosmetic detail.

Read the lake edge, river bends and forest mass at altitude. On descent keep trunks aligned with crowns, cliffs with collision and water with its actual shore. Test a fast bank away from the prepared path. If coverage fails, reduce optional detail first and report the route as unsafe until physical coverage is proven. Never hide a hole with fog, silently teleport to the route or slow a single client to disguise a streaming miss.

## Return through Core

Confirm an exclusive scope before implementation. Keep proposed interfaces separate from observed engine APIs. Supply a pinned change, dependencies, exact activation and rollback, ordinary route, controls, measured results, limitations and next useful step. Route the same playable revision and path through the existing Fidelity and Optimization reviews. Follow [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md). Independent releases keep moving.
