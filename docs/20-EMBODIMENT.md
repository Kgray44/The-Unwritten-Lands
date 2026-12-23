# 20 · Project Embodiment — character, animation and physical presence

Status: owner-requested target design; milestone names, interfaces and visual direction are proposals until implemented. Read [game feel](19-GAME-DESIGN-FEEL.md), [player/network](04-PLAYER-NETWORK.md), [delivery](22-PLAYER-EXPERIENCE-DELIVERY.md), AGENTS.md and current STATUS.md. The existing single template-derived pawn, Enhanced Input, native CharacterMovement, camera toggles, controller sprint authority and wading recovery are the starting point. Discover the current code before assuming a class or API still exists.

## Shared animation foundation · 22 December 2026

**Current design direction.** Keep the original E01–E08 evidence and extend the programme through E14. The new phases below are design targets. The [project overview](PROJECTS.md) distinguishes the playable explorer and earlier local gesture trials from the planned additions. The split here refines earlier descriptions of action ownership.

| Decision | Owner | Example at a summit |
| --- | --- | --- |
| Where the player can move and which gait, maneuver or general emote to use | [Traverse](Traverse/README.md) | Ascend a bank, clear a trunk and wave before sitting |
| Which contextual action is intended, what is in reach and which paired choices are permitted | [Touchstone](Touchstone/README.md) | Sit, invite, open a book or withdraw |
| How all compatible requests inhabit one body | Embodiment | Plant hips, relax shoulders, keep one hand linked, turn a page with the other |
| What the world accepts and replicates | [Core](04-PLAYER-NETWORK.md) and the relevant domain | Validate the support, ticket and item. Record exactly one result |
| What the player sees and controls | [Free Gaze](32-FREE-GAZE.md), [Wayfinder](53-WAYFINDER-II.md), [Field Camera](31-FIELD-CAMERA.md) | Look away independently, adjust a preference or take an authorized photo |

**Start here.** Walk through [the shared playtests](Embodiment/Shared-Playtests.md). Build the first seated reading and travelling gesture cases with existing poses. Keep the intact Windward route available. No animation purchase, new skeleton, online service or engine upgrade is required to start.

## Baseline to preserve

On the [reviewed source revision](https://github.com/Kgray44/The-Unwritten-Lands/commit/a1f4e98242f9b0819b9497067646d3e4f609a3cc), relevant entry points include the following. Reconcile them against the admitted revision before editing. The table names existing files. The phase descriptions below define proposed extensions.

| Existing entry | First question |
| --- | --- |
| [ExplorerMotion](../Source/UnwrittenLands/Character/ExplorerMotion.h) and [ExplorerFoot](../Source/UnwrittenLands/Character/ExplorerFoot.h) | Which gait, grounding and contact values already drive Wren? |
| [ExplorerHands](../Source/UnwrittenLands/Character/ExplorerHands.h) | How does a submitted intent become a confirmed gesture or a ticketed offer, reply and end? |
| [ExplorerExpression](../Source/UnwrittenLands/Character/ExplorerExpression.h) | How are partner, seat plane, heel and palm samples and transition time represented? |
| [ExplorerSeat](../Source/UnwrittenLands/Character/ExplorerSeat.h), [ExplorerInteraction](../Source/UnwrittenLands/Character/ExplorerInteraction.h) and [ExplorerSupport](../Source/UnwrittenLands/Character/ExplorerSupport.h) | Can the current seat, handle, wrist and contact calculations fit the new support? |
| [ExplorerPresence](../Source/UnwrittenLands/Character/ExplorerPresence.h) and [ExplorerWardrobe](../Source/UnwrittenLands/Character/ExplorerWardrobe.h) | Which mesh, garment, face and attachment paths are actually visible in each view? |

Do not replace the expression component or rebuild the character around a vendor skeleton simply to add a new action. An existing native pose, an Animation Blueprint and a purchased sequence should each be usable through the same request. Keep the current procedural path available for comparison and fallback.

## Goals and non-goals

A responsive, believable explorer who looks at home on a rocky coast, in a fir grove, on a hill and in wind or rain. One pawn in both perspectives, same collision and authoritative movement. No forced survival, combat, body-stat simulation or full creator gate. Preserve native authorability and fallback character. Do not require MetaHuman, Motion Matching, new asset packs, a new engine or external service; evaluate them against simpler alternatives, actual installed features, rights, cost and fidelity.

## Architecture and ownership

Proposed writable areas: Source/UnwrittenLands/Character/, Content/UnwrittenLands/Characters/, dedicated character test assets and uniquely named tests/tools. Core owns Horizon.*, default maps, game mode/controller admission, common input actions, project/build configuration, shared save schema and packaging; request a small adapter/change instead of editing them concurrently. Prefer component/data-asset additions and a native ACharacter derivative or compatible template extension only where needed. Keep old pawn/anim path selectable until equivalent routes pass. Separate presentation (local/remote mesh, camera, animation), movement prediction/authority, appearance data and environment sampling. Avoid per-frame RPCs, duplicating environmental state or storing replicated truth in GameInstance. All relevant tuning exposed in native properties, data assets or Animation Blueprints; preserve owner edits.

## E01 · Physical Presence

Measure the baseline movement route and inputs, capsule/mesh offsets, speed, acceleration, braking, rotation, jump arc, grounding and camera offsets. Preserve walk/sprint, movement/jump, view switch, inspection lens, weather controls, saves, shoreline return and co-op admission. Implement configurable acceleration/deceleration, rotation response and camera follow; tune against current walk 430 cm/s and sprint 760 cm/s if still current, not fixed mandates. Start from working animation assets. Add a small isolated slope, stair, obstacle, wall and ground-height test course without changing the island. Camera switches never respawn, teleport, change authoritative collision or reset motion. Measure stopping distance, turn behavior and repeated jump/landing; compare intentional tuning changes, report defects.

## E02 · Natural Motion

Use native locomotion Animation Blueprint/state machine or blend spaces; idle, walk, run/sprint, start/stop, direction changes, turn-in-place, jump start, airborne, land and crouch when supported. Drive from actual velocity, acceleration, gait, grounded state and input; use anticipation/blending without delaying control. Evaluate stride/orientation warping, distance matching, animation curves, motion matching and Control Rig only if supported by assets and budget. Prefer in-place CharacterMovement for initial predictable networking; root motion only for bounded validated actions with prediction/authority tested. Avoid foot sliding, abrupt transitions and knee snapping. Footsteps should follow actual contacts where available; coordinate replacement of distance-driven sound so there are no duplicate events, and distinguish terrain/wading audio. Gamepad analog gait, dead zones and remapping cooperate with Wayfinder.

## E03 · Embodied Perspective

Third-person spring arm with collision, adjustable distance, comfortable shoulder framing, pitch limits, optional shoulder swap, smooth camera change with reduced-motion mode and no hidden input lag. First person near head, prevent head/hair/cloth clipping and self-occlusion; visible torso, hands and feet where feasible, documented local mesh hiding as fallback. Maintain remote full body and shadow as supported. Local camera/inspection/FOV changes never replicate or alter another player's view. Test rapid toggles while sprinting, jumping, crouching, near trunks/boulders and during wading recovery. Validate aim/look controls, focus release and UI focus; avoid permanent head-bob. Keep cinematic/photo camera separate from possessed character and return reliably.

## E04 · Uneven Ground

Use foot IK and pelvis adjustment with trace channels that respect authored ground and walkable collision; limit reach, filter noisy hits, fade on airborne states, sharp steps or insufficient support. Animation does not rewrite authoritative collision. Use slope-aware pose, stair handling, crouch collision clearance and obstacle avoidance; do not add automatic climbing or swimming without defined mechanics. Test cross-slope, steep slope, gravel, boulders, grass, ledges and shallow-water transitions, both camera perspectives, remote mesh and low animation update rates. Coordinate with Core's actual collision and wade limit. No foot traces at unnecessary distance or when mesh invisible; LOD/throttling based on measured cost.

## E05 · The Wanderer

[The traveler](116-TRAVELER.md) describes future visible loads, accessible pack release, mounting conflicts and recovery. Bind both perspectives to the same equipment. Preserve camera access and cosmetic wardrobe behavior.

Create/evaluate a realistic neutral explorer silhouette: human proportions, practical boots, layered weathered fabrics, subtle stitching, natural colors, face/hair, optional backpack and visible attachments. Avoid a committed historical period or lore. Modular mesh slots, compatible skeleton, material instances, attachment sockets, cloth/hair fallback, LOD, texture/VRAM budgets and stable appearance identifiers. Evaluate available licensed assets, original authoring, template retargeting and MetaHuman as a candidate only; prove rig/animation, packaged availability, memory, customization and redistribution terms before adoption. No restricted Epic/raw third-party assets or personal likeness in public Git. Keep local dependencies reproducible and versioned in documentation. Start with one good appearance and a small swatch/slot choice, not a giant creator; later body/face/hair/clothing variation, accessibility and diverse options. Authoring should remain editable in UE.

## E06 · Weathered Clothing

Consume authoritative world/environment samples through Core-approved read-only interfaces: WindAt(server seconds), GustAt(position, time, lag), RainAt(position, time), WaterAt(position, time), climate and terrain elevation as applicable. Re-read actual signatures and units; Unreal spatial distances cm, wind m/s where declared. No separate weather clock. Use spatially related gusts and character-specific delays for hair, coat and backpack straps; avoid exaggerated or repetitive movement. Start cosmetic and distance-limited, with stable fallback when data unavailable. Wading uses actual depth and recovery; no swimming claim or buoyancy until Core implements it. Local rain effects and wet material changes should be gradual, with no gameplay penalties. Proposed normalized wetness: dW/dt = kr*R*(1-W) - kd*W; clamp W, use bounded integration or analytic constant-input update, test large dt, dry/wet limits and frame-rate independence. R is local exposure, drying may later depend on wind/temperature/shelter. Do not assume roof interception or temperature exists. Coordinate with newest world wetness implementation rather than fork it; only replicate durable appearance state if necessary, never per-frame cloth. Consider waterline dampness, wet/dry textile variation and actual foot splash/audio. Evaluate Morning, Golden, Squall, Tempest and Moonlit with same character and shots in motion.

## E07 · Equipment and expression

Native sockets and modular gear; optional backpack, belt, handheld instrument and lantern placeholders only if backed by a real feature. Build reusable animation interfaces for pointing, waving, sitting, looking, and relaxed idle; cancel on movement when appropriate, protect collision and avoid snapping/forced camera. No inventory grind or compulsory needs. Interactions request validated intent via Core, not direct world-state mutations. Wayfinder can display real availability and input glyphs. Equipment appearance data can be independent of item persistence until inventory contract is approved.

## E08 · Shared Presence

A local companion can see the same believable movement, gear and gestures. Validate replicated animation/appearance state, joins/rejoins when supported and cancellation/disconnect cleanup. All paired choices are voluntary. Direct invitations require explicit acceptance. Only mutually enabled ambient categories can use standing per-player permission under [Companionship](Touchstone/Companionship.md). Preserve safe separation, immediate cancellation and independent photo permission. Do not block ordinary walking on future co-op features. Verify standalone, local pair, separate-process/LAN/internet separately. Never claim online-ready from PIE.

### Musical presence · E07 and E08

For [Cadence](Cadence/Performance.md#the-body-is-part-of-the-performance), solve hands against the moving instrument and feet against the supporting deck or ground. Preserve gait in the strap and case. Schedule visible contact to the musical timeline. Include seated listeners, optional consensual dance, interruption and first-person hand clearance. Check the same phrase in both cameras and through a helm handoff.

## Verification and performance

Every milestone: native compile and actual PIE route, baseline vs changed movement, view toggles, camera collision, falling/grounding, input and accessibility controls, no regression in ordinary Windward walk, package smoke via Core. Character tests isolated first; paired PIE when admitted; remote player mesh visibility, no duplicate footsteps, no movement corrections beyond baseline tolerance. Use deterministic inputs and record measurements, configuration, exact source and assets, screenshot/video paths (local), animation defects and rollback. Visual review in motion across Five Faces, close/medium/distant and first/third person. Profile animation game-thread cost, mesh draws, GPU, VRAM, cloth/hair/IK cost at matched settings and two players, with no contaminated performance claim. Explicitly mark PASS/FAIL/NOT RUN and human acceptance. If a feature is expensive or unstable, retain a simpler working version. Retain E01 as the regression route and promote small playable increments independently.

## Art of Discovery coordination (2026-12-17)
[Free Gaze](32-FREE-GAZE.md) is the dedicated implementation owner for E03 local camera coordinator, orbit, perspective blends and first-person view. Traverse chooses movement. Embodiment handles body and locomotion poses, hair and cloth, sockets, visibility collaboration and equipment animation. [Field Camera](31-FIELD-CAMERA.md) owns E07 equipment state and photographic instrument. Agree hand grip/IK, pose intent, local body visibility and remote mesh contracts; no competing camera or equipment implementation. Core owns shared integration. Full creator and wardrobe are now separately authorized under [guide 38](38-IDENTITY-WARDROBE.md); Embodiment retains body/rig/animation/physical motion responsibilities. See [guide 30](30-ART-OF-DISCOVERY.md).

## 2026-12-18 · Tangible playable progress

Next integrated increments: refine Wren's human anatomy, face/skin/eyes/hairline and clothing fit with original/licensed reproducible assets; preserve fallback. Reduce foot slide with continuous terrain-aware contacts, bounded knee/pelvis/stride adaptation and smooth locomotion transitions. Add subtle weight shift, breathing, gaze and expression; keep physically plausible wind, rain, inertia, wetness and drying hair/cloth with continuous state across views and LOD. Coordinate FG camera, FC grip/pose and Wayfinder ordinary sit, wave, point, shared observation, portrait/invitation/high-five/handshake controls; consent and authority checks remain binding. Compare matched portraits/full-body images, moving terrain and wind/rain clips, actual controls and local pair where feasible; mark isolated/opt-in versus normal package. Preserve collision, responsive movement, animation budgets and private asset provenance. Full creator/wardrobe development is separately authorized under guide 38. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Embodiment provides the physical poses for Touchstone's interactions and the following domain actions — natural grip and poses for binoculars, compass, lantern, anemometer, survey/telescope/notebook; pick/drop/throw/skip, inspect, sit on rocks/furniture, operate doors/placement or machine controls, board/exit, seated balance and paddling, future horse mounting and riding feasibility with Wilds. Coordinate [guide 38](38-IDENTITY-WARDROBE.md) appearance catalog/body variation, clothing fits/attachments, rig and physical pose/hair/cloth continuity; Identity owns customization data and catalog, not locomotion solver. Core physics/authority, FG camera and WF input/UI. Do not wait on every external adapter for useful pose fixtures; integrate actual moving game tests.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Coordinate actual hand/crank/lever, lifting/hoist, tool and machinery interaction poses; physical part placement and support remain Homestead/Ingenuity/Core. No fake transfer or new inventory/camera. Pose work only for concrete admitted or independently meaningful actions.

## Grappling poses

For [Tether](64-TETHER-GAMEPLAY.md) expose equip, brace, fire, take load, lean, hang, swing, controlled descent, landing and release through the existing pose owner. Follow the accepted pull and actual footing. Keep the muzzle, sight, grips and line clear of the face and wardrobe in both perspectives. Pose changes cannot move an authoritative anchor or bypass capsule collision. Test release during transitions and restore the current equipment pose.

## Weight under a wing

For [First Flight](99-KESTREL-01-FIRST-FLIGHT.md), fit the folded spine against the chosen clothing and pack. Show hinge travel, hands finding the grips, slack coming out of the harness and weight swinging under the wing. Recover the feet for runout using actual support. Interrupt opening against a rock and check the next walking pose. Keep cloth, hands and straps clear of both views.

## E09 · A shared animation library

Give every action a stable semantic key independent of asset paths. For example, a seated reading request can resolve to a ground, log or chair version. A left-handed version can differ from the right-handed one. Do not mirror equipment, writing, a partner role or a handed mechanism unless the result has been validated. Retain a known fallback at each layer.

| Proposed entry data | What it protects |
| --- | --- |
| Stable action and variant IDs, schema version, source, rig family, asset revision and rights record | Repeatable import, replacement, save compatibility and audit |
| Start and end posture, allowed base gaits, equipment, required and optional limbs, occupied channels | Avoid simultaneous incompatible uses of one hand |
| Entry, sustained loops, alternatives, exit, interrupt windows, contact and release markers | Enter and leave from the current posture without an unrelated standing reset |
| Local root convention, pivot, support frame, sockets, reach bounds, tolerances, warp budget and collision envelope | Fit a particular body and surface while preserving authority |
| Role A and B, common duration, phase correspondence, contact pairs, allowed successors, permission category | Preserve matching partners across transitions. Permission is checked again for each successor |
| First-person mask, remote version, pose cost, detail tier, fallback and dependency group | Keep a low-cost path when a close pose is unavailable |

Use an editable native catalogue or data assets with soft references and an import report. Validate duplicate keys, missing releases, incompatible rigs, root scale, unbounded loops, unsupported contacts, missing role partners, version drift, crossed permission categories and cyclic fallbacks before promotion. A loop needs a reachable exit. Reject the offending entry, retain the previous working set and explain why.

**Example entry.** A seated journal read needs a stable seat, a lap and one outer hand. Its optional second hand supports the cover. Entry begins when the book is available. Events identify grip, open, page, close and stow. Compatible shoulder contact may continue. If reach fails, use a supported lap rest. If no body pose fits, allow local reading while the player remains seated. Asset metadata never grants access to a page.

## E10 · Composing one body

Build a pose from accepted requests each update. Use one agreed time sample and support frame. The proposed order is deliberately inspectable in the editor.

1. Sample movement, support-relative velocity, gait, posture and accepted action phase. Traverse supplies gait and maneuver selection. Use an existing locomotion graph or native equivalent. Evaluate motion matching only after a measured benefit on the same route.
2. Choose a compatible lower-body base such as grounded, airborne, seated, hanging or braced. Match entry stride and phase. Keep the pelvis anchored to the physical seat or feet and avoid restarting the base for a new overlay.
3. Allocate spine, shoulders, arms, fingers, neck, face, eyes and prop contacts. A request identifies required and optional channels, priority, target frame, desired blend and release. Losing an optional channel reduces the pose. Losing a required channel changes or cancels that action.
4. Apply bounded turns or warps only inside the admitted movement envelope. Resolve reach through spine, clavicle, elbow, wrist and fingers. Use IK, Control Rig, curves or procedural controls where the rig supports them. Do not run two simultaneous solvers over the same final joint.
5. Apply breathing, gaze, expression, fabric and hair without dislodging contacts. Update props and contact cues once from the resulting pose. Preserve action timing across a camera or detail switch.
6. On interruption, release only reservations belonging to that request generation. Recompose from live state. Never restore a cached partner or an item that changed hands while an overlay was active.

| Competing requests | Expected resolution |
| --- | --- |
| Walk, carry lantern, wave | Walking keeps the legs. The occupied arm keeps the lantern. A short wave uses the free arm |
| Two-handed beam and incoming wave | Keep the load. Permit a chosen nod or show hands occupied. No delayed wave |
| Shared seat, shoulder lean, open journal | Keep the seat and shoulder where feasible. Let the outer arm work. Ease the contact if necessary |
| Point, then grab a ladder | End the point on acceptance. Transfer the hands to actual holds. Clear the point on refusal if already cancelled |
| Raise camera during a paired pose | Keep compatible footing. Release obstructing contact and honour the instrument. Never resume withdrawn contact |
| Lose support during a weather idle | Fall recovery wins. Clear stale feet, grip, partner and idle targets |

Safety, withdrawal and world corrections outrank committed support and load. Those outrank deliberate tool or social actions, which outrank incidental reactions. Resolve equal priority by current valid ownership, then stable request order. An action cannot lock out release, cancel or independent look. No clip completion callback mutates inventory, advances a machine or authorizes a gesture.

## E11 · Contacts that survive real geometry

Calibrate a rig profile for each supported set of proportions. Record sole thickness, knee and elbow bend preferences, hip limits, arm span, grip offsets, seated shoulder and eye heights and clothing clearance. [Identity](38-IDENTITY-WARDROBE.md) supplies appearance and proportions. Refit on a change of boots, pack or body. Keep gameplay reach and authoritative capsule dimensions within the admitted rules.

- **Feet.** Measure support beneath heel and forefoot. Keep a planted foot in the moving support's local space. Release on toe-off, lost support or an incompatible correction. Use bounded pelvis travel and a smoothed surface normal. Do not chase visual grass, waves or a disappearing contact.
- **Hands.** Fit the palm first, preserve safe joint angles, curl fingers around actual handles, and align tooling to grip frames. A lever, rope, oar or crank drives the target from real motion. When reach runs out, reposition through Traverse or release gracefully.
- **Seats.** Validate hip support, heel or dangling-leg clearance, resting palms, pack volume and space to stand. Fit a sloping bank and a horizontal bench separately. The body must never hover over a missing support. If the seat disappears, clear the seat witness and recover through movement.
- **Paired contacts.** Fit both bodies to a common frame. Choose a reachable meeting point in the intersection of their feasible volumes. Avoid pulling either root through the other. Solve the agreed point once per pair to avoid hands chasing hands. If a height difference makes a shoulder lean uncomfortable, choose another permitted pose.
- **Head and gaze.** Rotate eyes first, then head and upper spine within comfort limits. Look at the actual object, face, line of pointing or horizon. Let the player look elsewhere instantly. A presentation gaze must never aim the local camera.

Measure contact error in centimetres between the intended contact and the rendered grip or sole in the same reference frame. Track planted slip as accumulated tangential travel while support is stable. Log overstretch, penetrating frames and time to release separately. A visually pleasing idle cannot hide an entry snap.

## E12 · Voice without dialogue

Provide Relaxed, Energetic, Reserved, Adventurous, Playful, Thoughtful and Custom mannerisms. A player can preview and separately choose gait character, sitting preference, wave, laugh, greeting, idle activity, facial expressiveness, eye contact and reaction frequency. Store stable style IDs through the existing profile owner. Identity changes, equipment and permission remain separate. Do not infer personality or relationships from body shape, names or time spent together.

Use subtle breathing, blinks, shifts of weight and facial response. Vary pauses and which character adjusts first. A reserved person may acknowledge a view with a small glance, a more expressive one with a broad point when requested. Keep deliberate communication legible with reduced facial detail and avoid forced dialogue, fake emotes sent in the player's name or an idle that manipulates a real object.

Sample existing local wind, shelter, water, wetness and exertion. Hands warming by a fire, a raised forearm in a gust, wet sleeves or a shoulder brushing branches need an actual cue. Ease reactions in and out, apply cooldowns and suppress them during precision work or portrait hold. Keep subtle face and clothing movement visible without requiring camera bob. Offer Off, Reduced and Full independently of gameplay difficulty.

## E13 · Shared time and continuous activities

Use [Touchstone's permission and activity rules](Touchstone/Companionship.md). Only a current accepted role can request a paired clip. Use one authoritative variant and start time with matching role phases. A late observer enters the current safe interval instead of replaying the approach. Apply small time corrections within non-contact windows. Large mismatches use a neutral pose, revalidate and recover. Never warp a body across scenery to catch up.

Keep seat, shared contact, held item, attention and local interface as independent state. A player opening a book must never make a companion stand, open a menu or turn their camera. A partner leaving breaks only the paired parts. The reader can stay on the same page. A stale completion after cancellation cannot renew a grip.

For walking together, combine the two accepted reaches with individual stride phases. Each person can steer, stop and release. At a narrow passage loosen or break the link before an impossible pose. No towing through collision. For co-carrying, derive arms from the common load and gait from actual support velocity. The object belongs to the physics and custody systems. Both observers must see one object.

## E14 · Asset intake and field qualification

### Before either bundle arrives

Inventory existing clips, native motion and contact fixtures. Author a tiny substitute set for stand, step, seated rest, wave, head turn, reach, read and release. Use neutral stand-ins for paired timing and synthetic account labels for permissions. Keep every substitute visibly identified in tools. A placeholder cannot pass final body, emotional or contact quality review.

Expose a small editor exercise using the existing character course or an admitted developer toolkit panel. Scrub paired time, swap roles and rigs, vary seat slope and height, toggle boots and packs, preview both views, remove a clip, break a support and cancel at any phase. Display action, variant, required channels, contact error, fallback reason and support revision. Keep private preferences and journal contents out of displays and logs.

### Candidate libraries

| Candidate | Intended use | Check before relying on it |
| --- | --- | --- |
| [RBStudio Survivors bundle](https://www.fab.com/listings/35607cf2-00e2-40c1-944c-c6ceeefbfae1) | Six advertised groups encompassing gathering, camp, smithing, cooking, fishing and weather reactions | Inventory variations, prop dimensions, loops, transitions, overlap and available seated combinations |
| [RBStudio Romantic bundle](https://www.fab.com/listings/090c3594-8a8d-4ab9-8bf9-0fc60a2d7dac) | Three advertised groups with paired hugs and light kisses across standing, seated and reclining poses | Verify paired roles, entry and exit, contact heights and connected sequences. Gate each transition separately |

Both purchases are planned. No ownership, installation, import, compatibility or character fit is claimed. The advertised counts include clips and transitions. Do not assume walking hand in hand, friendly seated pairs, shared reading, specific shoulder rests, facial animation or traversal coverage. Track gaps by action and make the smallest missing motion or procedural adaptation. Friendly interaction must remain usable without the romantic library.

### After authorized acquisition

1. Verify access, permitted use, installed UE version, source package revision, skeleton, sample rate, axes, units, root convention, dependencies and redistribution restrictions. Keep restricted source content out of GitHub. Record reproducible references and permitted metadata. Follow asset terms including any AI restrictions.
2. In an isolated import area, map retarget chains and reference poses. Check scale, twist bones, fingers, feet, props, additive bases and root offsets. Preserve original files. Assign one writer to each binary. Test a seated transition and a paired entry on Wren before bulk conversion.
3. Align each partner to the common support and time base. Tag contacts, blend windows and interruptions by hand where needed. Preview different heights, swapped roles, footwear, capes and packs. Check first-person occlusion. Validate transitions individually even if a vendor sequence links them automatically.
4. Register working variants through the catalogue. Check cooking, dependencies, streamed loads, cold and warm starts and fallback with each pack absent. A client missing a paired variant must cause a mutually supported fallback before contact. No content download during a gesture.
5. Compare full, reduced and distant poses under the same route and recorded settings. Preserve authoritative progress when mesh evaluation is throttled or hidden. Record game-thread time, frame tails, memory, GPU cost and correction counts without simultaneous video encoding. Review separate real-time footage for jitter, blur, foot slide, contact and emotional tone.

Promotion requires the [shared playtests](Embodiment/Shared-Playtests.md) relevant to that increment. Retain the prior catalogue and feature-level fallbacks. Core alone admits shared changes and publishes packages.

## Moving through a gust

Compare walking, crouching, deployment and a sheltered landing in one event. Resolve apparent air in the attachment frame once for hair and cloth. Keep camera choice, loose straps and animated bones out of accepted aircraft forces.

[Living Air · world responses](Weatherglass/Living-Air/Consumers.md)
