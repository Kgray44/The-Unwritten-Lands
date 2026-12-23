# 53 · Project Wayfinder II — native game interface overhaul

> [Wayfinder III · Ink & Earth](82-WAYFINDER-III-INK-AND-EARTH.md) now leads visual design and interaction. The acceptance checks, input behavior, data ownership, accessibility and recovery requirements below still apply. Use the manuscript treatment in guide 82 wherever the earlier art advice differs.

## Creator recovery and visual acceptance · 19 December 2026

[Track the owner decision and ordinary verification](https://github.com/Kgray44/The-Unwritten-Lands/issues/88). Record seven independent states for each substantial interface change.

1. Source implemented
2. Compiled
3. Functionally verified
4. Integrated
5. Verified in the ordinary packaged game
6. Visually reviewed
7. Owner visually accepted

Only the owner can close artistic acceptance. Continue clearly labelled work in progress and other game development. Supply real gameplay screenshots, before and after where available, interaction footage when practical, activation, build, revision and unresolved deviations.

Require the Identity creator at compile time. Prove F10 → Wardrobe with the field camera stowed in third person. Require SFitting activation, a rendered character, preview, undo, discard, apply, named outfit, restart and input recovery. BookRoute, IdentityReview and LegacyWardrobe only qualify diagnostics. Preserve profile conflict and guest authority checks. Cover both input families, 720p and 2560×1600, scale, contrast, light, shade and obstructed inspection.

Keep the live subject right of centre, choices grouped left, with pine gradients, amber selection, ivory type, independent focus and restrained cartographic details. Use real game assets for cached portraits and thumbnails. Expand head silhouettes, hair, features, complexion and build through compatible native assets and stable option IDs. Preserve the environment on pause with clear location and Resume. Carry this direction into expressive gestures, construction, engineering, journal, map, photography, settings and HUD. Core owns publication, Wayfinder II interaction, Identity profiles and customization, Embodiment representation, Optimization cost. Gameplay teams keep their mechanics.

**Owner-directed · 18 December 2026 · immediate high-priority redesign.** This is the governing design and delivery contract for Wayfinder II, the replacement player-facing interface of The Unwritten Lands. It supersedes conflicting presentation and interaction directions in [21](21-WAYFINDER.md), not the proven gameplay, privacy, persistence, accessibility or authority contracts. Verdant and other independently useful development continue in parallel. This design is not evidence that the replacement has been implemented or shipped.

## Radiance display and camera controls

Wayfinder retains UI, input, preview and persistence ownership. Coordinate [ordinary blur defaults and camera handoffs](70-RADIANCE-CLARITY.md) and [native HDR calibration](72-RADIANCE-SPECTRUM.md) with Core and the camera owners. Preserve explicit preferences, accessible controls and photographic intent. Test rollback, display changes, separate UI luminance, readable SDR fallback and restart using [RQ02 and RQ10](74-RADIANCE-QUALIFICATION.md).

> **Forest rendering options.** Follow [the Wayfinder handoff](81-FOREST-ADDENDA.md#wayfinder-ii) when measured capabilities are admitted. Show effective reconstruction, blur, output and supported hardware options with safe rollback. Check UI luminance across the shaded exit and preserve independent display verification.

## 1. Owner decision and starting point

The existing interface does not feel like a game. The owner rejects its visual and interaction direction, specifically Field Actions/emotes, Homestead, character creation and wardrobe, and requests a fresh, substantially better overhaul across the player experience. Do not treat the existing visual design as approved, nor simply repaint the existing menu.

**Discard the abandoned redesign as an implementation starting point.** The owner stopped the uncommitted local UI-improvement session and explicitly instructed that its work be ignored. Do not resume it, import its uncommitted files, salvage its radial/picker/fitting implementation, assume its designs are approved or silently merge it. Do not delete or reset anything in its worktree; preserve unrelated work and chats. Start a new, separately scoped clean branch/worktree from the latest verified GitHub integration commit admitted by Genesis Core. Read the current committed source and verify its actual availability. Do not restart the game itself or replace proven systems. If a later integration unexpectedly contains abandoned changes, identify provenance and ask Core to select a clean baseline rather than reverting unrelated work.

### Why the first UI failed

Audit reference: [main at 5bb9cf6c](https://github.com/Kgray44/The-Unwritten-Lands/commit/5bb9cf6c51c28971aa24f1c1bfa3782856cc617b), not necessarily the latest game source. [WayfinderStyle](https://github.com/Kgray44/The-Unwritten-Lands/blob/5bb9cf6c/Source/UnwrittenLands/UI/WayfinderStyle.cpp#L158-L323) composes most activities into one vertical text-row book with headings, separators, focus markers, generic steppers and instruction blocks; [WayfinderMenu](https://github.com/Kgray44/The-Unwritten-Lands/blob/5bb9cf6c/Source/UnwrittenLands/UI/WayfinderMenu.cpp#L90-L145) builds/recomposes generic rows; [Field Actions](https://github.com/Kgray44/The-Unwritten-Lands/blob/5bb9cf6c/Source/UnwrittenLands/UI/WayfinderActions.cpp#L260-L398) exposes gestures as commands in that list; [WardrobeBook](https://github.com/Kgray44/The-Unwritten-Lands/blob/5bb9cf6c/Source/UnwrittenLands/Identity/WardrobeBook.cpp#L263-L407) exposes real fittings through row-based choices and numeric view controls. Homestead's locally committed test picker and its F-key placement controls were an engineering harness, not a production interface, and were not in that audited GitHub main. Existing [PR 66](https://github.com/Kgray44/The-Unwritten-Lands/pull/66), [75](https://github.com/Kgray44/The-Unwritten-Lands/pull/75), [78](https://github.com/Kgray44/The-Unwritten-Lands/pull/78) and [80](https://github.com/Kgray44/The-Unwritten-Lands/pull/80) show meaningful functional progress, not owner aesthetic acceptance. The audit was of source and recorded evidence, not a new live visual playtest.

The failure is not that Slate is a web framework (it is native Unreal). The failure is a universal settings-list interaction model, text-first design, weak spatial context and poor hierarchy. Lists are valid for settings, logs or accessible alternate navigation, **not the default presentation for activities whose meaning is graphical, physical or spatial**.

## 2. Experience and original visual language

Design for a world worth inhabiting: cinematic naturalism, grounded adventure, calm discovery and expressive companionship. A professional native game experience, not an enterprise dashboard, website, generic RPG clone or decorative mockup. The art direction belongs to this game:

- Deep charcoal, slate/coastal and muted forest tones, warm ivory, restrained antique brass accents. Test actual backgrounds including snow-bright water, sunshine, rain and moonlit forest. Prefer adaptive local scrims with opaque/high contrast option to full-screen darkening on a quick action.
- An original readable text family and selective display type; deliberately chosen hierarchy, consistent spacing, carefully crafted engraved pictograms, recognizable silhouettes, restrained linework and materials. Use the ink and paper treatments in [guide 82](82-WAYFINDER-III-INK-AND-EARTH.md). Avoid ornamental overload, massive headings, excessive letterspacing, tiny text and repeated dividers.
- Use actual game environment, models, character and objects as the visual focal points. Original art or documented appropriately licensed assets only. Never copy a recognizable commercial game's UI, assets, characters, sounds, exact arrangement or proprietary visual identity. No paid assets or additional engine/plugin downloads without permission.
- Visual weight follows intent: quick interactions are lightweight, editing modes are spatial, richer reference/reading screens are allowed to occupy more of the display. Do not turn the journal aesthetic into a universal container. No redundant copy, breadcrumbs, giant headings for self-evident actions, badges for decoration, long control paragraphs, card grids for text-only data or permanently visible debug.
- Common tokens: semantic colors plus shape/text states, scale/spacing, icon grid/strokes, typography, focus and selection, hover/press/disabled, accepted/pending/rejected/unavailable, contextual glyphs, subtle fades, world-aware backdrop, optional sound/motion. Use motion to communicate focus/transition only; response starts immediately, no forced animation lock, reduced motion wins. Gentle native camera framing and soft consistent audio; verify if actually audible, respect volume/mute settings, no second renderer or costly permanent blur.

Build native UE5 presentation: use Slate and/or UMG and editable styles/assets as appropriate; evaluate installed CommonUI/input tools only if useful and approved. Prefer typed view models and shared commands to string comparisons as presentation identity. Tokens/widgets are reusable, **layouts and interaction patterns differ by task**. Do not sink time into a speculative general UI framework before first playable slices.

## 3. Surface map and concrete player experience

For the future [Quartermaster’s Ledger](117-QUARTERMASTERS-LEDGER.md), lead with the object, pack or place. Offer one-action sorting, optional direct manipulation, searchable detail and an equivalent path without dragging. Preserve existing actions and private journal boundaries.

| Surface | Target presentation | Interaction |
| --- | --- | --- |
| Start/front door | Cinematic live native world, clear original title and concise journey choices | Continue, new journey, together only where backed, settings, exit; never require account |
| Pause | Compact legible action menu with visible world | Esc/back and controller equivalents; solo pause if appropriate; co-op never freezes others |
| Exploration HUD | Minimal/default hidden, tiny contextual notices, optional compass/instruments | Real proximity/target/glyphs; fade/reveal as needed; clean view and accessibility |
| Gestures & social | Original radial gesture wheel plus contextual consent | Hold, aim and release; safe neutral cancel; accessible toggle/direct navigation |
| Physical interaction | Small world-adjacent or screen-safe prompt on relevant object | Direct use, contextual alternatives, target change/occlusion and authority feedback |
| Building | Visual catalog + actual world placement mode | Select thumbnail, preview, rotate/snap/free, confirm, cancel, inspect/edit |
| Creator | Full-sized live character focal point | Tabs, real presets/swatches/options, camera zoom/orbit and detail framing |
| Wardrobe | Visual outfit/slot browser with live fitting | Direct selection, equip/remove, saved sets, preview/apply/discard |
| Journal | Legible original field journal / facing pages | Actual entries, photos, discoveries, waymarks, paging/search where implemented |
| Map | Large cartographic surface | Pan/zoom, revealed contours, actual routes, pins and notes, no unseen geography leakage |
| Photography | Physical viewfinder/instrument-inspired composition | Lens controls, live framing, capture clean image, inspect/gallery |
| Ingenuity | In-world spatial assembly, optional diagnostic/schematic mode | Highlight candidates, route connections, inspect physical quantities, configure/edit |
| Settings | Familiar categorized game settings | Visible selection, sliders/toggles, key capture, apply/cancel/revert |
| Multiplayer | Focused session UI and ephemeral invitations | Honest availability, consent, status and recovery |

The table describes design, not availability. Hide unsupported catalog entries/options or explain meaningful blockers without fake enabled actions. Bind actual controls and valid underlying commands. Do not fabricate inventory, progression, health, quests, currency, weather, physical outputs, multiplayer services or unavailable morphs.

## 4. Priority A — gestures, quick actions and social presence

Replace the text list as the primary emote interaction. A native radial wheel centered in the game view, modest in size so the player sees the character and landscape. Use original clear action silhouettes, a distinctly highlighted selected sector, brief label and relevant availability feedback. No need to read a paragraph to wave.

- Hold a configurable gesture action, aim mouse/stick at a sector, release to choose; release in neutral dead zone / explicit cancel / Escape / Back returns without action. Let keyboard/d-pad step among sectors and offer toggle-to-open/confirm for accessibility. A pointer click is optional; avoid requiring precision at tiny targets. Maintain stable sector order while held; changing target/context must not cause accidental selection.
- Separate quick **gesture** intent from **use/interact** intent. Preserve existing remaps, camera/equipment keys, clean view, first/third person and movement ownership. Proposed new defaults are provisional until Core reviews collision and tests the actual input map; never silently steal existing E, V, C, movement, shutter or other keys. Contextual direct prompts should work without opening a book.
- Solo: wave, point, admire, sit, rest, pose where supported. Near a willing companion: greet, high five, handshake, pose/share view where supported. Near furniture: direct Sit if validated; already sitting: immediately obvious Stand action. Near a landscape/camp/camera: context-appropriate actual actions without filling the radial with unrelated settings or building categories. Consider separate categories/wheels if capacity/legibility demands it.
- Pair invitations maintain existing validated target, consent, range, response/withdrawal and safe rejection. Never perform paired action on hover/default focus, stale target, incoming invitation, release over neutral or menu opening alone. Incoming compact prompt with identity/intent and accept/decline; no global pause or unsolicited camera turn. Preserve cancellation/re-entry and movement restrictions.
- Acceptance: from normal gameplay wave, sit and stand without pause-book navigation; controller and pointer route; cancel on no action; unavailable footing explained; target changes, existing bindings, solo/peer invitations, focus restoration and photo clean view. Actual motion captured from ordinary input.

## 5. Priority B — Homestead, visual construction and contextual objects

Preserve Homestead's host-validated placements, supports, permissions, IDs, saves and existing test harnesses (developer-only), not its prototype F-key-heavy player-facing interaction.

**Catalog:** dedicated construction entry, not hidden several pages into gestures. Select Camp, Shelter/Foundations/Walls/Floors/Roofs, Doors/Windows, Structures/Stairs/Docks, Furnishings, Decorations or actual engineering components as admitted. Use real visual thumbnails/model silhouettes with readable names, direct selection, clear current category, selected/disabled state, recently used or favorites if real. Group smaller sets sensibly. Catalog supports mouse, keyboard, controller, scale; avoid huge static scroll lists and text steppers for physical pieces. Thumbnails derive from actual assets; cache and lazily prepare, no on-demand second world per tile. Don't invent unavailable catalog entries.

**Mode:** after selecting, catalog retreats and active game world takes center stage. Use actual ghost with orientation/transform, target/snap cue, support/contact highlights, clear valid/rejected state in color **and** icon/text, specific reason (slope, clearance, unsupported span, permission, occupancy, stale revision, etc.), compact control strip and optional recent-piece shortcuts. Optional snapping/free placement, fine adjustment, independent axes, rotate and cancel; highlight actual eligible connections. Never force snap-only assembly. Distinguish locally valid preview from server acceptance. Selection, alignment, confirm, rejection, edit and undo/redo where supported remain honest and transactional; no orphan ghost or hidden input capture on cancel/travel/disconnect. Protect removal of attached/supporting structures.

Suggested controls to validate, not fixed key assignments: click confirm, alternate click/cancel, wheel rotate, modifier for fine rotation, dedicated toggle for snap/precision, copy targeted piece shortcut; real controller equivalents. Resolve camera/photography/input conflicts with Core. Developer F6/F7/F8/F9 etc. may exist as isolated test tools, not the primary discoverable UX.

**Objects:** aim at chair → Sit; door → Open/Close; lamp → Toggle; targeted structure in edit mode → move/customize/remove when allowed. Safe world-space anchor or screen-space prompt, no overlapping stack of tooltips, no through-wall targeting, no global menus for routine interactions. Keep owner vs peer states and clear rejections. Use actual approved builder/interaction adapters; if backend absent, deliver bounded independently testable portion with explicit activation and blockers. Do not activate editor-only trial or release a new public gameplay contract yourself.

Acceptance: from normal available gameplay open catalog, choose real shelter/camp piece visually, move ghost, rotate/snap/free, reject invalid ground without losing mode, place, interact, move/remove as supported and cancel without placing; verify return/restart, two independent local users/host revalidation if supported and note exact coverage. Do not claim normal packaged availability from editor-only test.

## 6. Priority C — character creation and wardrobe

Preserve Identity's fitting/catalog, appearance/persistence and Embodiment's actual human presentation; no second inventory/account/save, custom skeleton or fake anatomy parameter. Identity owns schema/descriptors/validation/data; Wayfinder owns native experience. Free Gaze provides approved inspection context.

**Creator:** center a large live native character, full-body/face close-up with suitable readable lighting. Contextual categories (presets, face, eyes, hair, skin, body, details) only when backed by actual assets/parameters. Direct visual preset/hairstyle swatches, labeled skin/hair/eye color swatches, shape/texture/garment preview, real continuous sliders only for supported compatible morphs/parameters. Immediate real preview, drag/orbit and wheel/zoom or stick controls, sensible auto-reframe on category, explicit framing shortcuts, cancel/undo/reset/apply and clear dirty state. Keep controls out of face/body. Offer controller alternatives, non-color labels and high contrast. Avoid cycling every item through text arrows, numerical camera rotation as main control, and mandatory menu depth.

**Wardrobe:** centered live full-body fitting; visual slots/categories to one side, available real garments/variants or saved outfit combinations to another; responsive use of space, outfit tiles with actual images or honest meaningful visual previews, selection/fit/conflict status, equip/remove, undo, named saved outfits, direct outfit switching, apply/wear and return/discard. Show available vs equipped vs preview; compare prior look and fit across front/back/face/boots; don't duplicate wardrobe store. Preserve clothing-only saved combinations and appearance semantics. Local uncommitted preview must not change remote player or committed data; abort/recover on invalid pose, missing asset, permission rejection, travel and disconnect, preserve old profile. Coordinate any rendering/material/rig change with Identity/Embodiment. Reuse approved live preview rather than another full-scene renderer.

Acceptance: normal relevant entry → see character, inspect face, select actual supported appearance directly, rotate/zoom, change clothing, undo/discard with previous look intact; save named combination, wear another, restore first and restart. Capture before/after with real character, not concept art. Validate input return and approved pair distinction; no claim that new morphs or clothing exist if catalog does not support them.

## 7. Priority D — full-game navigation, exploration and settings

Use a living native scene as front-door backdrop when admission/startup cost allows, preserve ordinary current launcher and safe fallback. Avoid server-like text title and decorative kicker repetition. Clear continue/new/together/settings/exit hierarchy; accurate save/session metadata, confirmation before destructive actions, actual loading readiness rather than invented progress. Do not expose seed. Pause hides debug unless deliberately enabled. No always-on health/hunger/quest/resource overlay for a peaceful world. Preserve optional Immersive/Explorer/Expedition HUD, clean view, captions, accessibility and player-specific preferences. HUD modes differ by real information need. Contextual notices should queue/coalesce, not drown the view.

Settings is the legitimate place for organized conventional lists/tabs. Make categories/scannability, focus, sliders, toggles, selected state, actual values and Apply/Cancel/Revert discoverable. Preserve validation, migration, display rollback, remap/conflict, real keyboard/gamepad glyphs, audio options, contrast, text scale, reduced motion and safe defaults. Developer controls/performance graphs remain functional, deliberately separated from normal player experience. No unrelated world tuning or controls exposed to unauthorized player.

## 8. Priority E — Journal, map, camera

[Meridian’s living atlas](Meridian/Atlas.md) adds inked discovery, layered charts, a shared table and printable editions to this surface. Keep the same selected mark when moving between photograph, journal and chart. Render only approved evidence. Link the map to [Navigation](Meridian/Settings.md) in the central [category depth controls](World-Rules/Gameplay-Depth.md). Changing the settings view must preserve gameplay depth and individual overrides.

Make a genuinely legible original expedition journal, using real travel/observation memories and photography as visual content. Use facing pages, thumbnails, clear categories, selected record detail, concise dates/location and privacy states, paging/search where supported, actual save/waymark metadata and restoration. Journal is not global game navigation. Never share images/private notes by default, expose private paths/seed, invent discoveries or overwrite originals.

Use [Headway’s Field Journal](Headway/Field-Journal.md) for planned sections, questions, editable ambitions and Chronicle memories. Add supported pages to this same journal. Let readers return from linked prints to the same spread, reflow large text, skip ink motion and close immediately to their prior activity. Keep an explicit audience preview before sharing. Reading history must never trigger loading a journey or expose private links.

Map is an actual interactive cartography surface with native pan/zoom, scale, directional indicators and discovered geography/contours only where represented by validated survey data. Real markers and route/waymark/photo associations, clear missing/unknown state, readable labels and accessible input. No map reveal from generated seed; no new authority/data store.

Field Camera remains a physical tool: tasteful finder marks/reticle, focal length/aperture/exposure/focus/histogram as actual implemented, context-specific glyphs, efficient control changes, clean capture with no UI, immediate optional last-photo preview, dedicated gallery/export. Preserve existing hardware/optics assumptions, independent viewpoints, metadata/original images, reset/restore and player movement. Do not regress C/O and remapped bindings or load a second game scene unnecessarily.

## 9. Priority F — Ingenuity, in-world engineering workspace

Follow [45](45-PHYSICAL-ENGINEERING.md) and [41](41-INGENUITY.md); reuse Wayfinder II visual catalog/placement controls where suitable, Homestead support adapters, actual Ingenuity component/network state and Core hydrology. Keep mechanical experience physical, not a list of abstract connection flags.

Provide real part visuals, target/contextual overlays, allowable part geometry and ports/axes, multiple candidate highlights at both ends (type/geometry/validity plus non-color cues), free placement and optional independent snap/precision controls, contact/engagement feedback, belts/chains/ropes and pipe/wire routing with visible paths, actual configuration controls, cancel/undo where safely backed. Show physically simulated rotation/flow/direction, speed, torque, power, pressure/head, electrical values **only as available**, with units and clear unavailable/approximation/pending/rejected states. An optional readable schematic/diagnostic view reflects actual graph, not a substitute for manipulating real objects. Add contextual inspections, no mandatory crafting dependency, no fabricated energy, no second solver/authority/network stream. Multiple viewpoints and performance tiers must preserve actual physical state. Coordinate UI scope with Core, Ingenuity and Homestead; test ordinary assembly/edit/route and useful output before describing it as playable.

### Musical manuscript and signal tracing

Expose [Music depth](Cadence/Performance.md#personal-music-depth) through the shared settings registry. Keep Play beside Join on the equipment wheel. Reserve the [manuscript](Cadence/Studio.md) for composition and detailed performance tools. Keep recording scope and Stop visible. Use an independent Audio Engineering depth setting for [signal tracing](Ingenuity/Audio/Bench.md) on the actual assembly. Both routes require plain text, reduced motion, controller access and safe focus restoration.

## 10. Implementation architecture and contracts

- One cohesive Wayfinder owner with scoped code/assets; not one new chat per surface. Assigned paths only; Core grants paths and leases, shared controller/map/input/runtime registrations, persistence/network contracts, normal launcher, packaging/publication. Each gameplay owner supplies typed adapters/availability states; Wayfinder consumes them, no duplicate authority, core logic, pose/camera, physical simulation, identity, journal, settings or save format. Preserve proven transactions/events and test harnesses; refactor only where needed for meaningful player improvements.
- Separate front-door, pause, quick overlay, modal, full-screen, in-world interaction and construction/inspection modes. Explicit local-player input/focus ownership/state transitions, valid context, return path, cursor/mouse capture, cancellation on travel/possession/destroy/rebind/disconnect/pause, no stuck inputs or accidental action; local overlay never pauses peer. Split-screen limitations honest; no global UI-only input ownership where it breaks independent views. Preserve legacy functional fallback until individual replacement passes; do not show legacy panels as default merely because they're easy.
- Independent surfaces should render independently on shared style tokens, real view models, action IDs and commands; no universal text row renderer as primary. Changes use event-driven/throttled presentation and incremental invalidation rather than resetting page/rebuilding widgets on every minor action. Coordinate per-player state, bounded thumbnails/cache/focus, no persistent widget ticks/hidden polling, no scene-capture explosion, no duplicate full renderer, no speculative dependencies.
- Responsive layouts for 16:9, **16:10** (including 2560×1600), smaller/wide/windowed, safe zones, correct scaling and long labels. Genuine gamepad directional focus/responsive selection, keyboard and mouse alternatives, remapped glyphs, readable high contrast, no color-only cues, reduced motion, accessible quick-wheel toggle/confirm; text editing and other settings preserve existing input semantics.
- All tests use approved isolated profiles, existing Unreal lease and safe desktop admission, no visible launches without authorization, no extra packaging workers, no unauthorized engine downloads or bulk generated assets, maintain >=30 GiB or stricter reserve. Existing [17](17-RESOURCE-COORDINATION.md), [16](16-BUILD-PIPELINE.md), [44](44-PRODUCTIVE-EXECUTION.md) are mandatory. Native assets authorable, original/licensed, do not write restricted files, personal info or huge captures to public GitHub.

## 11. Delivery order, scope and acceptance

This sequence is prioritized, **not a global release gate**. Work on the highest useful independently actionable slice, hand off and park per guide 44 when none remains. No duplicate Wayfinder agent, no resumed abandoned redesign, no prolonged design-only churn, no busy waiting for unrelated Homestead/Identity/Ingenuity integration.

| Slice | Deliverable / testable outcome |
| --- | --- |
| WII-00 | Inspect actual committed base and owner feedback, baseline ordinary gameplay and screenshots, define original style tokens and interaction state plan, identify commands/adapters/inputs and real scope. Keep this short; start WII-01 in the same execution. |
| WII-01 | Native polished radial gestures + contextual interaction and voluntary social invitations. Real normal-input sit/stand/wave/target/cancel route. |
| WII-02 | Visual Homestead catalog + dedicated world placement/edit/select feedback with actual available pieces; preserve backend and optional snap. |
| WII-03 | Distinct character/wardrobe presentation with real live preview and direct selections; preserve all existing functionality/records. |
| WII-04 | Front door, pause, minimalist and optional HUD, conventional game settings/refinement. |
| WII-05 | Beautiful journal, interactive map, photo finder/gallery/preservation. |
| WII-06 | Shared engineering selection, spatial assembly/routing/config/inspect and diagnostic UX. |
| WII-Q | Repeat relevant visual, input, safety, accessibility, persistence, performance and multiplayer checks at every coherent slice; combined qualification as integrations allow. |

**Independent gate matrix (report statuses separately):**

1. Functional: actual ordinary inputs invoke validated commands. No fake UI, no misleading unavailable state; cancellation, re-entry, rejection, persistence and clean exit tested.
2. Visual: original authored layout and icons, intentional hierarchy, contrast in world backgrounds, actual rendered screenshots inspected for overlap/clipping, alignment, readability, composition and game feel. Review relevant Five Faces, full screenshots at 16:9 and 16:10 and smaller/wide scale, high contrast as appropriate; label untested modes. A complete UI test route or successful compile is not visual acceptance.
3. Interaction: fast, spatially relevant, discoverable. Gesture is directly reachable without pause-book; chair/door use near target; catalog selects visual piece; build uses actual ghost; character selection directly visible; no button maze. Measure action count/time and owner feedback before/after where comparable. Input response on next available render frame as target; measure actual latency and frame pacing without promising a fixed hardware result. Test mouse, keyboard and injected/physical controller separately, remapping, cancellation, focus and rapid reopen. No hover-only actions, automatic acceptance or UI-only traps.
4. Immersion: inspect in motion against real world and characters, keep world visible during lightweight modes, appropriate camera/re-entry, concise text and sound, optional accessibility. No dashboard treatment for physical actions. No screenshots or concept art masquerading as functioning UI.
5. Accessibility: scale, focus, contrast, keyboard/controller, alternate radial control, glyph mapping, reduced motion, text instructions for non-obvious actions and non-color validity. Note limitations, no fake support.
6. Performance: same-revision/route matched UI hidden vs active vs closed, widget/tick/update/texture/cache/draw/cpu/gpu/frame-tail/latency and startup where applicable; isolate photo/shader warmup, editor and package. Compare with current baseline under existing [25](25-PERFORMANCE-ARCHITECTURE.md)/[26](26-PERFORMANCE-QUALIFICATION.md) and [29](29-LIVING-LENS-QUALIFICATION.md). Keep preview cost bounded, release resources and restore normal traversal. Report measured results or NOT RUN, no invented speedup. Do not open parallel uncontrolled sessions.
7. Owner: separate human subjective approval. Owner rejects the previous UI even if functional PASS. Ask for visual/interaction judgment at a meaningful rendered milestone; record actual accepted changes/remaining feedback. Do not interpret screenshots, automated tests or publication as owner approval. Continue independent safe work until a genuine dependency; park rather than spin.

Use guide [34](34-TANGIBLE-PLAYABLE-PROGRESS.md) for every return: exact source base/head and assets, activation and dependencies, **WHAT YOU WILL NOTICE IN THE GAME**, controls, reproducible route, real before/after captures and brief ordinary input/motion recording where safe/feasible, functional/visual/interaction/accessibility/performance/owner statuses PASS/FAIL/NOT RUN or OWNER ACCEPTED LIMITATION, scope/rollback and next actionable step. Keep a last-known verified playable build/fallback, protect saves and profiles. Core integrates and packages verified slices; no independent main mutation or package slot; do not block world improvements on UI perfection. Keep evidence private when it contains player data or local paths; publish only safe summaries/approved original assets.

## 12. Copy-ready launch assignment

**Chat name:** Project Wayfinder II — Native Game UI & Interaction Overhaul

Use guide 82 for current presentation and interaction. Carry these functional requirements forward from the latest verified GitHub main admitted by Genesis Core. The owner rejects the existing game UI and explicitly stopped the previous uncommitted UI overhaul: ignore all its local WIP, do not resume or cherry-pick it, and do not destructively clean it. Do not continue the universal settings/list architecture or just change colors. Preserve the functioning gameplay backends, tests, save/profile formats, authority, consent, input bindings, camera, physical simulation, and developer tools; replace the *player-facing interaction and presentation*. Establish a distinctive original native cinematic-naturalist design system and dedicated game surfaces. Follow WII-00 (short baseline), then WII-01 gesture wheel/contextual interactions, WII-02 Homestead visual catalog and real-world build mode, WII-03 live character creator/visual wardrobe, then WII-04–06. Make meaningful independently playable progress now, not a design-only report. Verify actual UI in Unreal under the shared lease; render and inspect screenshots and input/motion; distinguish functional tests from visual, interaction, immersion, accessibility, performance and owner acceptance. Coordinate approved paths and typed gameplay adapters with Core, Homestead, Identity, Embodiment, Free Gaze, Explorer's Journey, Field Camera and Ingenuity. Core alone integrates and packages; protect the latest good build and do not slow Verdant or other independent work. Read AGENTS.md plus guides 19, 21, 22, 31–32, 34, 37–38, 40–41, 43–45, 53. Follow guide 44: return focused verified increments; continue only worthwhile independent work, then park. No idle polling or speculative framework building. Provide explicit WHAT YOU WILL NOTICE IN THE GAME, exact revision and scope, evidence and limits, rollback and next smallest useful action.

## Grappling hook interaction

[Guide 64](64-TETHER-GAMEPLAY.md) adds a contextual equipment action. Begin the [workbench refit](64-TETHER-GAMEPLAY.md#workbench-interaction-from-the-first-slice) now. Let players handle the gears, drum and cord in place and retry the same load. Display actual fit and limits with an accessible alternative to precise dragging. Let the tool communicate a catch, slack, tension, stall and release with minimal native cues. Keep the sight clear, support remapped glyphs and non-color alternatives, and distinguish hold from detach. Reuse the existing consent flow for voluntary rescue with a visible exit for both participants. Verify input isolation from photography, gestures, menus and camera distance.

## The maker's manuscript

Use [Artisan's five leaves](131-ARTISAN-MANUSCRIPT.md) for optional sketches, measured patterns, assemblies, trials and history. Keep ordinary making in context. Preserve light and dark ink cues, exact readable dimensions, controller placement, reduced motion and an equivalent to sound. Sharing a drawing excludes goods, private photographs and undiscovered locations.

## Touchstone controls and private settings · 22 December 2026

Use one gesture wheel for [Traverse emotes and poses](Traverse/README.md#general-emotes-and-poses) and [Touchstone](Touchstone/README.md) invitations. Keep direct Use for contextual activities. Expose Settings → Social → Companionship → Recognized Players with the shared settings definitions, Quick presets, Detailed categories, Engineering controls and an explanatory side panel. Default to Friendly for recognized friends. Support independent poses, accessible cancellation and persistent private per-player choices. Preserve every explicit invitation check above. Only [mutually permitted ambient variations](Touchstone/Companionship.md) can play without a fresh prompt after both players deliberately settle. Never expose one-sided preferences, start contact from a preview or take over the camera. Keep [Traverse](Traverse/README.md) assistance and [Embodiment](20-EMBODIMENT.md) motion comfort separately configurable.
