# 82 · Project Wayfinder III — Ink & Earth

**The Unwritten Lands**  
*The world is yours to write.*

**Owner direction · 20 December 2026**  
Game-wide art direction, interaction design and implementation brief. The owner has chosen the direction. Each implementation still needs evidence and a separate visual decision.

[Opening](#the-first-minute) · [Visual identity](#a-line-that-becomes-a-river) · [Interaction](#how-the-game-feels-in-the-hand) · [Surfaces](#what-the-player-does) · [Chronicles](#one-world-one-chronicle) · [Delivery](#delivery-and-proof) · [Copy-ready Codex prompt](#codex-launch-prompt)

## What will you leave behind?

The wilderness has a history before the player arrives. Rivers have cut valleys. Trees have fallen and sheltered new growth. The blank space on the page belongs to the explorer. What will they notice, make, name, remember and share?

An explorer charts a pass. A naturalist spends a season observing one marsh. A photographer returns to the same shore at different times of day. A builder raises a workshop there. Two sailors set out together and disagree about what to name the headland. Each has a complete reason to play. Keep progression open. No compulsory campaign, crafting economy, settlement, combat, survival meter, account or companion.

**The signature image is a line of ink that becomes a real river.** It can run beneath the title, follow a canoe route on the map, become a dimension line on a drawing and return as the horizon in a photograph. Give that line a job each time it appears.

This direction succeeds [Wayfinder II](53-WAYFINDER-II.md) for visual identity, interaction priorities and the earlier caution around parchment. Keep its proven gameplay, accessibility, input, consent, privacy, ownership, performance and recovery contracts. Preserve the [founding vision](00-VISION.md) and [game feel](19-GAME-DESIGN-FEEL.md). One Wayfinder track continues the work. Genesis Core retains sole integration and packaging authority under [AGENTS.md](../AGENTS.md).

## The first minute

The opening belongs to the first playable arrival. The player can skip immediately and replay from the menu. Timing below is an editorial starting point. Let a quiet shot finish before adding another effect.

| Beat | Picture and sound | Exact on-screen text |
|---|---|---|
| 0–4 s | Black. Wind passes through leaves. A distant bird answers. A breath of warm paper emerges, then one drop of ink. | |
| 4–11 s | An engraved ridgeline gathers detail. The drawn edge catches dawn light and becomes a real mountain. | *The mountains have stood for ages.* |
| 11–18 s | Follow a river down through cliffs and past falling water. An ink tributary disappears into the current. | *The rivers have carved their paths.* |
| 18–25 s | Enter the canopy. Light moves across fern fronds. A deer lifts its head and retreats if a suitable native performance is ready. | *The forests have grown in silence.* |
| 25–33 s | The trees open onto an untouched coast. Hold the view. Let any score fall away until the wilderness fills the mix. | *And still, these lands remain unwritten.* |
| 33–39 s | Settle at the traveler's eye line. A first breath, water against the shore, room to wonder. | *What will you leave behind?* |
| 39–45 s | The wordmark resolves in ink. The lettering withdraws and control passes to the player in the same composition. | **THE UNWRITTEN LANDS**<br>*The world is yours to write.* |

The five sentences above are locked, in that order, including punctuation. Let environmental sound carry them. Keep the text legible for the full reading interval. Provide an ambience-only mix, captions for meaningful sound, adjustable reading pace, a still or low-motion alternative and accessible Skip. Spoken narration is optional production work. Avoid temporary synthetic narration in the default experience.

Author native, editable shots and camera paths. Use a genuine coast for the coastal introduction. When a chosen destination has a different arrival, bridge through the paper to its real horizon and spawn safely. Never send a player to a different world to satisfy a shot. Preload bounded resources, validate terrain and camera clearance, and wait for a valid playable handoff. Restore the selected perspective, FOV, sound mix, controls, HUD visibility and cursor state on completion, skip, cancellation, failed load or disconnect. Never advance a second simulation or hold another player captive. Continue and ordinary respawn bypass the prologue. Preserve replay without replacing a save.

The first playable frame offers open space, natural sound and freedom to move. Help remains available on demand.

## A line that becomes a river

### The title composition

On the left, warm ivory paper with visible fibers, wide quiet margins and a few contour lines. A small, spaced **THE** rests above a distinctive high-contrast **UNWRITTEN LANDS** wordmark. The U trails into a mountain and river. A gold nib rests against a tapered pine brushstroke at the active choice. A fine vermilion route passes through the drawing below.

Across the middle the paper breaks into engraved spruce needles, watercolor and real bark. Follow the same river bend from the drawing into moving water. Give the right two thirds of the screen to a living valley, glacial cliffs, mist, birches, a traveler in a pine cape and a canoe. Compose with actual available game assets. Preserve atmospheric depth, credible light and the feeling of distance. Keep the player's world photorealistic. Reserve illustration for the interface and deliberate transitions.

The proportions describe a composition at normal scale. Recompose for safe areas, wider displays, 16:10, large text and localization. Never bake the interactive labels into a background image.

### Materials and their jobs

Starting swatches are art direction for SDR authoring. Tune and measure their actual composited appearance in bright water, dark forest, SDR, HDR and high contrast.

| Material | Starting color | What the player reads |
|---|---|---|
| Warm vellum | `#EFE2C5` | Open space, folios, charts and studies. Keep reading areas quiet. |
| Carbon ink | `#20241F` | Permanent marks, titles, readable copy and recorded discoveries. |
| Pine | `#183F35` | Active brushstroke, deep ground and sustained selection with a shape cue. |
| Aged brass | `#C5964E` | Nib, instruments, action details and physical fittings. Use dark ink for small text on paper. |
| Vermilion | `#A13D2E` | Plotted paths, annotations and warnings distinguished by line style, symbol and wording. |
| Graphite | `#525853` | Dimensions, guides, tentative construction and mechanical studies. |
| Watercolor, leather and canvas | Sample original art | Place, memory, folio covers, fabric and equipment detail. |

Create an original master wordmark, small mountain–river nib mark, legible display serif, quiet text family with tabular numerals, remappable device glyphs and a consistent engraved icon set. Reserve handwriting for brief personal annotations with a readable text equivalent. Prepare light, dark, monochrome and small-size variants. Track type and art provenance, localization coverage and distribution rights. Carry the identity into loading, save covers, title cards, photography, promotional art, store treatments and future expansions. Prepare reusable source art. External publication remains a separate owner decision.

Avoid scorched edges, sepia over the world, distracting paper noise behind copy, fixed black rectangles, identical tile grids and decorative stamps on every control. A quiet forest can have no visible interface at all.

## How the game feels in the hand

**Input takes effect immediately.** The drawing follows the decision. A moving highlight can reverse course midway, a page can close before settling, and a player can cross seven options without waiting for seven animations.

| Interaction | Starting duration | Readable response |
|---|---:|---|
| Press and release | 45–80 ms | A slight impression in paper, crisp release and a restrained sound. |
| Hover | 80–120 ms | A short ink feather at the relevant edge. |
| Selection | 120–180 ms | The nib travels from its current position. One brushstroke follows it. |
| Toggle | 140–200 ms | The mark lands and the state label changes. |
| Help | 150–220 ms | A margin note resolves without moving the target. |
| Open / close | 220–320 / 160–240 ms | The page spreads from its origin and withdraws toward it. |
| Category | 180–280 ms | Stable heading and controls, changing study beneath them. |
| Character inspection | 300–500 ms | Camera eases toward face, shoulders, pack or boots, interruptible on drag. |
| Destination | 450–800 ms | A wash reveals the chosen landscape, with audio blended to match. |

Use elapsed real time for local UI that must work while solo gameplay is paused. Retarget from the displayed value. Direct manipulation stays attached to the cursor or stick. Keep hit targets and focus stable through animation. Distinguish pointer hover, keyboard focus, equipped item, draft, unavailable state and confirmed action by more than color. Provide reduced motion, immediate transitions, scalable text, configurable contrast, control remapping, hold/toggle alternatives and independent UI volume. Reduced motion preserves information, context and confirmation.

Build a small family of native cues from paper, graphite, pen, leather, cloth, brass, wood and mechanical catches. Limit overlapping voices and repeated navigation ticks. Give a failed connection a different sound and shape from a successful one. Keep every important cue understandable in silence. Let the field ambience survive a pause where appropriate.

## What the player does

### Start, pause and return

- **Title.** Offer Continue when valid, New Journey, Journey Together, Settings and Quit. Keep journal, lens, survey, developer and other existing routes discoverable where available. A first visit begins with the unfinished manuscript. On return, the menu can show the player's actual last safe view, their appearance, built features and recent changes as the settlement develops. Use a compatible saved view or private capture if live reconstruction is expensive. Use original neutral scenery if unavailable. An old photograph is a memory, never evidence of the current state.
- **Pause.** At normal scale try a quarter to a third of the screen for Resume, Character, Journey, Journal, Settings and Exit. Show the place and distinguish solo pause from a live shared world. Resume returns immediately. Continue loads an existing chronicle. Make the consequences unmistakable. Keep quick contextual access to gestures, construction, workshop, camera, survey and equipment with a discoverable alternative to shortcuts.
- **Settings.** Use the [Compass Field Manual](Compass/Field-Manual.md) for the three views, universal information panel, comparison, pins and contextual return. Keep the same [registry](Compass/Architecture.md) behind every route. Clear categories, responsive sliders, toggles, device illustrations, remap conflict resolution, graphical comparisons and real previews when safe. Preserve precise values, drag, keyboard and controller parity, validation, migration, Apply, Cancel and timed recovery from unusable display changes. Separate developer tools while retaining access and host permissions. Preview the effect in the game where possible. A generic landscape cannot prove a particular graphics setting.
- **Loading and saving.** Carry a single ink line across the transition. Show genuine progress only when known. A quill finishes its mark after durable success. An interrupted or failed save offers recovery and never appears complete.

### Choose a place, then discover it

Replace the equal-weight destination grid with a navigable atlas, one dominant landscape and a slim filmstrip of neighboring choices. Move focus by mouse, drag, wheel, keyboard or stick. Pan and zoom a geographical view where geography is known. Ink darkens under the chosen name, a route traces outward and watercolor opens into a full native scene with its own sound. Use distinct views that justify the names. Show a glacial wall at Glacier Shelf, a wooded ravine at River Gorge and tidal water at Tidal Sound.

Maintain every available destination including conditional variants. Use stable IDs and an explicit accessible alternative for browsing. Distinguish a curated destination, a temporary survey and a persistent journey. Keep unknown procedural geography hidden. A destination index must never invent adjoining terrain. Previews do not travel, discover, save, overwrite or advance the world. Require deliberate confirmation before a consequential journey change. Explain what happens to unsaved progress and put initial focus on the safe choice.

The **personal field map** starts mostly blank. Reveal observed coastlines, waterways, relief, vegetation, structures and landmarks through [Explorer's Journey](37-EXPLORERS-JOURNEY.md). Draw only supported detail. Preserve north, scale, elevation, zoom, local island coordinates and world identity. Break routes across travel, gaps and restarts. Allow naming, notes, waymarks, optional tracks, photographs and return to compatible visited places. A return to the same shore can show the first sketch beside today's photograph.

### Dress a living person

Give the character breathing room in the light, framed about two thirds of the way across the screen. Use a compact illustrated folio of real preset portraits, face and hair studies, fabric samples, garment thumbnails and named outfits. Show actual faces for face choices and actual garments for clothing choices. Color strips belong on dye and complexion choices. Keep the subject readable under a hat, against bright sky, beneath trees and near walls. Retain authored fill light, natural idle breathing, gaze and small weight shifts when available.

Let players rotate and zoom continuously, drag a garment onto a valid slot, preview on hover or focus without committing, inspect the rear of a pack, compare, undo, reset, shuffle, name, rename, save, apply, reopen and discard. Keep an equivalent select action for every drag. Preserve the chosen angle when switching facial details. Frame boots and hat brim without clipping. Outfit changes preserve facial identity. Keep draft, equipped, saved and pending states separate. Recover gracefully from blocked cameras, missing assets, an unavailable pack, rejected changes, interrupted previews and profile conflicts.

Coordinate expanded face shapes, hair silhouettes, complexion, build, garment fit, animation and cloth through [Identity](38-IDENTITY-WARDROBE.md) and [Embodiment](20-EMBODIMENT.md). Keep editable assets and stable IDs. Do not imply a new physical option by relabeling an existing one.

### Observe, photograph and remember

- **Naturalist's journal.** A first supported observation may add a field sketch, place, time, species, notes and photo links. Draw later observations as dated additions. Keep uncertainty visible. Never disclose an unseen animal through its hidden simulation state.
- **Photography.** Preserve the [physical camera](31-FIELD-CAMERA.md), its [single view owner](32-FREE-GAZE.md), capture settings and clean images. Compose in the finder, inspect a print, add a caption and pin it to a visited place or chronicle entry. Browse large prints with date, conditions and optional comparison. A missing image retains a recoverable reference. Preserve original files, orientation and privacy.
- **Gestures and companionship.** Keep a quick directional wheel with illustrated poses, responsive selection, hold or toggle, cancel and reachable alternatives. Show invitation, acceptance, refusal and unavailable footing clearly. Local actions never force a partner into participation.

### Make something from the wilderness

| Activity | Interaction and visual result |
|---|---|
| Crafting | Material studies show grain, fiber, finish, real quantities, available tools, requirements and the expected result. Select ingredients visually and confirm a valid operation through the actual recipe system. Keep crafting optional. |
| Homestead | Browse real object silhouettes and images. Let the folio retreat into a world-space preview. Rotate, move, inspect contact and support, select snap or free placement, confirm, cancel, repair and edit as supported. Invalid placement explains why. Extend the [builder’s fieldbook](Architect/Fieldbook.md) to measured room edits, section views, pinned exceptions and a remappable temporary snap bypass. |
| Workshop | Pick up a real part and drag it. Show compatible ports near the hand, occupied endpoints, orientation, meaningful misalignment and actual engagement. Route chain, belt, rope, pipe or wire between supported endpoints. The preview follows the pointer. Release, cancel and undo have explicit outcomes. |
| Engineering notebook | Pull an assembly apart visually while the authoritative machine stays intact. Graphite leaders, dimensions, cross-sections, schematics and calculations identify actual components. Select a replacement, inspect a proposed result, apply through a validated transaction, then demonstrate the changed machine. |
| Grapple | The sight responds to a valid target. A mechanical catch acknowledges attachment. Use the spool for line remaining, a calibrated needle for measured tension, a separate charge indication and distinct overload warnings. Teach the next legal action briefly. Keep exact joules, forces, limits and bindings available on inspection. |
| Canoe and sailing | Ink tracks, bearings, soundings, rigging sketches and instrument readings follow available systems. Keep the horizon, water and steering cues clear. Log a voyage only from observed travel. |

For [Ingenuity](45-PHYSICAL-ENGINEERING.md) and [Tether](62-TETHER.md), use the shared mechanics and [replaceable assembly](63-TETHER-ROPE.md). A workshop study should let a player compare gear ratio, shaft torque, winding radius, available line, line speed, load limits, stored energy and losses before and after a refit. At a fixed drum torque, a larger effective radius reduces line pull. At a fixed angular speed, it increases line speed. Show the actual operating point, units and constraints. Distinguish calculated estimates from live readings. Never duplicate the solver or promise an unsupported climb. Route highlighting follows verified connections and actual flow, including a zero-flow state.

### Leave the screen clear

With hands empty and no urgent event, let the wilderness occupy the frame. Use small world-relative interaction marks, remapped prompts near the relevant action, brief discovery lettering and instrument feedback. Prioritize danger, accessibility and essential controls. Keep diagnostic overlays available separately. Verify first and third person, aiming, mounted views, close-up tools, high contrast and a clean photograph. The object the player must see stays visible.

## One world, one chronicle

A chronicle is the illustrated history associated with a world. Preserve existing save slots, waymarks, snapshots and rollback semantics. A book cover can represent a world with several resumable moments. Make the selected moment, location, last play time, participants where permitted and consequences of load clear before a write.

Build the record from **validated events**. Examples include first arrival, a named discovery, a first photograph, a completed bridge, a first measured transfer of power, a successful grapple refit or a voyage. Mark each entry with its source and time. An example page might place a photograph of an empty bank opposite a later drawing of the waterwheel built there. The event and the player's words must earn that page.

- Use existing world GUID, generation fingerprint, stable entity and event identifiers, save lineage, observation time and actual location. Preserve the distinction between simulation time and real capture time. Associate photographs by validated reference. Keep free text separate from generated factual captions.
- Consume committed changes once. Handle retries, duplicate notifications, out-of-order completion, offline play, old saves, rollback, forked saves, missing media, load failure and partial writes. Never let a failed illustration or journal write corrupt a world. Bound growth, paginate, cache incrementally and support rebuild from available evidence. Avoid continuous movement logs by default.
- Keep solo observations, names, photos, notes and routes private by default. Two travelers can explicitly share selected discoveries into a common atlas, with a preview of exactly what will leave the device. Use per-author marks with accessible symbols. Independently explored views remain separate until sharing. Validate scope, contributor, world and version on the authority. Handle conflicting names, reconnect, withdrawal and retained copies honestly. Never expose hidden seed, unrelated terrain, raw file paths or another player's private media.
- Let a player export a chosen period or complete chronicle to a locally generated, paginated, print-ready PDF with a cover, maps, dated spreads, captions and photographs. Show inclusion and attribution choices before export. Omit unapproved contributions and sensitive metadata. Handle missing media, long captions, page breaks, cancellation and disk failure. Validate a real PDF offline. Keep the game save and source photographs untouched. Printing and external distribution stay with the player.

**The long-term test** is opening an old world and recognizing what happened there. A player should be able to find their first photograph, locate the place, see what changed and identify who helped without the game inventing a single memory.

## Delivery and proof

### Start from what the game actually opens

The December 19–20 review found the older list-based wardrobe in earlier captures and the live fitting route in the build 167 player test. The latter showed preset color strips and garment marks. The reviewed source and cooked trees lacked matching `T_Fit_` assets. The shared menu had a default 180 ms opacity reveal and immediate focus recoloring. Fitting had inspection motion but also rebuilt its layout and used instant scrolling. The picker gave nine previews equal prominence. The grapple overlay combined control instructions and telemetry. These are historical observations to reproduce against the current admitted build. They are not findings about every later revision.

Useful entry points, subject to current branch changes:

- [Menu state and focus](../Source/UnwrittenLands/UI/WayfinderMenu.cpp), [composition](../Source/UnwrittenLands/UI/WayfinderStyle.cpp), [pause](../Source/UnwrittenLands/UI/WayfinderII/PauseLayout.inl), [destinations](../Source/UnwrittenLands/UI/WayfinderII/FieldSpread.inl) and [settings](../Source/UnwrittenLands/UI/WayfinderSettings.cpp).
- [Live fitting](../Source/UnwrittenLands/UI/WayfinderII/LiveFitting.cpp), [fitting state](../Source/UnwrittenLands/UI/WayfinderII/Fitting.h), [layout](../Source/UnwrittenLands/UI/WayfinderII/FittingLayout.inl), [card recipes](../Source/UnwrittenLands/Identity/CreatorCardRecipe.h), [baker](../Source/UnwrittenLands/Identity/CreatorCardBake.cpp) and [loader](../Source/UnwrittenLands/Identity/CreatorThumbnails.cpp).
- [Workshop](../Source/UnwrittenLands/UI/WayfinderII/Workshop.cpp), [grapple](../Source/UnwrittenLands/UI/WayfinderII/GrappleHint.cpp), [gesture wheel](../Source/UnwrittenLands/UI/WayfinderII/GestureWheel.cpp), [packaged smoke tests](../Tools/Package.py) and [issue #88](https://github.com/Kgray44/The-Unwritten-Lands/issues/88).

Use native Unreal Slate, UMG, materials, animation and editable assets as appropriate. Keep typed commands, stable IDs, real view models and a local input/focus owner. Retain each screen's active widgets while changing small values. Invalidate what changed. Load asynchronously with cancellation and stale-result checks. Bound preview residency. Stop timers when settled. Do not run a separate scene renderer per option. Keep the interface crisp through changes in world resolution, exposure, motion and HDR. Retain the accepted path for rollback while promoting each replacement to its ordinary route.

### One assignment, incremental playable deliveries

The complete scope stays active across these increments. Advance independent work while another increment awaits integration. Use [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md) and [guide 44](44-PRODUCTIVE-EXECUTION.md). Keep [resource admission](17-RESOURCE-COORDINATION.md) and [packaging](16-BUILD-PIPELINE.md) with their current owners. Do not hold other game releases for the whole initiative.

| ID | Demonstration in the actual game | What would fail the review |
|---|---|---|
| IE01 | Pause → Character → Wardrobe → choose a coat → inspect → undo → apply → resume → reopen. Show actual portraits and garments, responsive focus, one material transition, audio and reduced motion. | Only a recolor, unresolved fallback imagery, or an isolated screen unreachable through ordinary input. |
| IE02 | Fresh arrival, skip at every beat, replay, continue, returning title, safe pause and settings rollback. | Forced prologue, hidden commands, wrong destination, camera snaps, input leakage or false save success. |
| IE03 | Browse and cancel destinations without side effects. Travel deliberately. Walk, name a place, photograph it, mark it and reopen the atlas after restart. | Unseen terrain, invented geography, save mutation during browsing or a broken photo reference. |
| IE04 | Use a gesture, observe wildlife, select materials, place an object, operate a supported assembly, inspect a refit and use the actual device. Exercise supported boating and field instruments. | Decorative telemetry, a second solver, fake crafting outcomes, mandatory text walls or obscured work. |
| IE05 | Two isolated profiles explore different areas, share only chosen entries, reconnect, load a prior moment, compare the same shore across time and export a readable chronicle. | Private data leakage, duplicate events, fabricated history, damaged saves or a mock export. |
| IE06 | Review all reachable player surfaces, transitions, unavailable states, controller paths, scale and performance in the ordinary package. Include title and brand assets and unresolved dependencies. | Passing tests presented as artistic acceptance, or a development-only showcase presented as the delivered game. |

Review the first moving sequence before proliferating its styling. Send it for owner feedback and keep independent implementation moving. If an underlying capability is missing, implement its authorized portion, identify the exact owning dependency and keep the corresponding experience open until exercised. An honest unavailable state protects players. It does not complete the missing feature.

### What counts as evidence

1. Record revision, active package, normal entry route, controls, profile, resolution, render scale and input device. Keep a small comparison with the prior implementation. Show unedited motion, fast reversals, cancellation, transitions and audible feedback where available. A still image proves composition only.
2. Test mouse, keyboard and controller, remaps, rapid device changes, drag outside the window, loss of focus, travel, disconnect and re-entry. Check 1280×720, 1920×1080, 2560×1600, a wide or windowed layout, large text, bright and shaded scenes, high contrast, reduced motion and muted audio. Record exactly which cases ran.
3. Compare cold and warm opens, input-to-first-visible-response, frame-time median, p95, p99 and worst hitch, game/render/GPU time, Slate work, memory, thumbnail residency and settled idle cost. Separate recording and screenshot overhead from clean performance runs. Compare the same route and hardware. Do not infer real-time smoothness from a deterministic capture.
4. Validate the real assets in source, cook, load and visible use. Check expected IDs, missing assets, cache recovery and readable fallback. Exercise failure paths, old-save migration, conflicts and multi-profile isolation using disposable saves. Report solo, paired editor, separate-process and network results separately.
5. Track **implemented, compiled, functionally tested, integrated, ordinary package verified, visually reviewed, owner accepted** independently. Use PASS, FAIL, NOT RUN or OWNER ACCEPTED LIMITATION for the relevant checks. Only the owner can grant visual acceptance. Keep the return concise and link actual evidence.

## Codex launch prompt

**Suggested chat name** · The Unwritten Lands — Wayfinder III | Ink & Earth

Copy the full block into one implementation chat. The assignment spans the entire guide. Keep the project on the Core-admitted implementation base even while this document is under review.

```text
You are the single Project Wayfinder III — Ink & Earth implementation lead for
Kgray44/The-Unwritten-Lands in native Unreal Engine 5. Take this as one continuous
implementation assignment covering ALL of Guide 82, IE01 through IE06. Begin real work now.
Carry the full scope across coherent playable increments in this chat. I want to open the
ordinary game and feel the difference with my first input.

Read docs/82-WAYFINDER-III-INK-AND-EARTH.md in full. If it is pending on GitHub, read that
file from docs/wayfinder-iii-ink-earth without switching the working project to the
documentation branch. Treat the five opening lines, title, tagline, player freedom and the
ink-to-living-world idea as my chosen creative direction. Read AGENTS.md and
docs/01-GENESIS.md, then the relevant parts of guides 16–17, 34, 37–38, 43–45 and 53. Carry
forward current gameplay, safety, privacy and project ownership. Use the current source for
capabilities and controls.

1. Establish the actual starting point. Identify the latest Core-admitted clean base, current
ordinary package, pending returns and existing Wayfinder writer. Continue the existing track
with one writer. Preserve unrelated edits and leave the abandoned redesign untouched.
Coordinate any shared files, binary assets, camera, input, save, network and Unreal lease
requirements with Genesis Core. Core alone integrates and packages. If another writer owns a
dependency, give Core the exact path, minimal contract and acceptance test. Continue other
authorized work. No second packaging queue, destructive resets, paid downloads or takeover of
another specialist's files.

2. Reproduce the old experience briefly. Inspect the real F10 menu, current live fitting,
title, settings, destinations, journal, workshop and grapple routes. Match evidence to
revision. Check issue #88 and the source pointers in Guide 82. Older screenshots may show a
different route. Diagnostic book or wardrobe flags cannot prove ordinary activation. Look at
what is visible on screen before judging a feature by its source.

3. Deliver IE01 first as an end-to-end quality reference. Open Pause, enter Character and
Wardrobe, move focus quickly, try a coat, rotate, inspect boots and pack, change a face
preset, undo, compare, name an outfit, apply, resume and reopen after restart. Also cancel a
dirty draft. Preserve clothing versus identity, focus and camera recovery. Prove the actual
live route in logs and images. Investigate the T_Fit_ recipe, bake, content inclusion,
asynchronous loading, actual resolved textures and fallback. Supply approved original face and
garment images in the ordinary build. Detect a missing expected image even when a fallback
hides it. Show the owner the sequence in motion before spreading its visual treatment. Keep
progressing on independent work while feedback or integration is pending.

4. Build only the reusable native pieces the work needs. Establish an original title wordmark,
river/nib emblem, legible typography, engraved glyphs, quiet ivory paper, pine brush
selection, graphite drafts, restrained brass, vermilion route and real material sounds. Use
editable assets with provenance. Keep the photoreal world visible. Make focus travel from its
current position, presses respond immediately, pages reverse mid-motion, and dragging stay
under the pointer. Use the timing table as a tuning baseline. Keep focus, selected, equipped,
pending and disabled states distinct. Preserve the live widget tree during small changes,
avoid forced scroll jumps and stop work at rest. Make mouse, keyboard, controller, high
contrast, reduced motion and muted use first-class from the first increment.

5. Implement IE02. Build the living title, returning-world composition, native opening and all
five exact lines, skip, replay and seamless safe control handoff. Make camera, audio, time,
HUD and input recover on every interruption. Preserve the real destination. Replace the pause
dashboard, expose existing commands with contextual shortcuts, and deliver responsive
settings, bindings, preview, apply, cancel, reset and timed display recovery. Keep developer
controls accessible and out of the normal play hierarchy.

6. Implement IE03. Replace the nine-tile picker with an illustrated atlas, one dominant
animated destination preview, compact browse controls and distinct ambient sound. Preserve
conditional choices and temporary survey semantics. Preview is side-effect free. Confirm
consequential travel separately. Draw the player's private observed map using genuine journey
data. Add pan, zoom, tracks, names, notes, waymarks, field studies, physical photography,
clean capture, print inspection, album and place-linked comparisons. Leave unknown terrain
blank.

7. Implement IE04 across actual gameplay. Make gestures expressive and cancellable, field
prompts sparse, crafting an illustrated material study and building a direct world-space
operation. Make Workshop parts draggable, connections readable and real snapping, free
placement, routing and failure states clear. Show the actual machine through an exploded
technical view and a before/after gear, drum or cord refit. Source numbers from Ingenuity and
Tether. Put ordinary grapple information on the device and sight, with precise engineering
details available on demand. Preserve essential warnings, usable alternatives and the true
limits of each supported action. Cover wildlife, sailing, canoe and instrument presentation
with their owners. Never simulate success just to fill a screen.

8. Implement IE05. Turn world saves into resumable illustrated chronicles without breaking
existing save identities. Use committed events and verified photo links for arrival,
discovery, construction, power, invention and voyages. Preserve personal writing. Handle
migration, rollback, duplicate events, missing media, disk errors and offline play. Keep
everything private by default. Prove voluntary per-entry sharing with two independent
explorers, authorship, conflicting names, reconnect and withdrawal. Build the local printable
PDF export and open a real exported book to check captions, maps, images, typography, privacy,
pagination and missing files.

9. Complete IE06 and challenge the result. Use normal input, a clean isolated profile, an
existing disposable profile and actual in-engine footage. Show quick reversals, hover, drag,
camera travel, audio, reduced motion and recovery. Compare 720p and native 2560×1600, standard
and large UI, sunlight and shade, both perspectives and the other cases in Guide 82. Measure
cold/warm latency, frame pacing, CPU/GPU, Slate and memory separately from screenshot and
recording overhead. Fix clipping, hitching, accidental actions, stale images and confusing
hierarchy. Inspect fresh results yourself. A compilation, screenshot count or menu-opening log
can never establish artistic quality.

10. Keep one lightweight IE01–IE06 checklist with the current revision, delivered behavior,
outstanding work and evidence. Submit coherent reversible changes through the existing Core
handoff as soon as each is useful. Keep working on the next independent item without waiting
for a package. Do not finish after a plan, a mockup, the first screen or a style library. If
blocked, isolate the dependency and continue the rest. At a true stop, preserve the exact
branch, commit, tests, integration needs, remaining IDs and next executable step. Never
idle-poll or claim owner approval.

For each playable return lead with WHAT YOU WILL NOTICE IN THE GAME. Tell me exactly where to
go, what to press or drag, what should move or sound different, what persists, which build I
can actually play, and what remains unverified. Keep source, integration, ordinary packaged
verification, visual review and my acceptance separate.

The player should be able to stand on an empty shore, record it, return after building
something with a friend, and open a book that remembers both visits. That is the standard.
Start now.
```

## Grimoire in the field journal

[Project Aether · design](Aether/Grimoire.md) — When Aether is available, let a new pattern appear stroke by stroke beside sketches and observations. Offer immediate completed ink, readable text and equivalent tuning cues. Return focus to the previous tool on dismissal and consume the closing input before casting can resume.
