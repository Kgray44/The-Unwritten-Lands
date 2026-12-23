# Player, cameras and cooperative architecture

For expanded physical presence and interface targets, see [Embodiment](20-EMBODIMENT.md), [Wayfinder](21-WAYFINDER.md) and [parallel delivery](22-PLAYER-EXPERIENCE-DELIVERY.md). This guide retains the binding architectural constraints; new milestones do not replace the existing working pawn, authority or save contracts.

## Character
Start with UE template ACharacter/CharacterMovement, existing animations, capsule collision and Enhanced Input. Proposed controls WASD, mouse, Space jump, Shift sprint, Ctrl crouch, V toggle view, wheel third-person distance, Esc pause/quit, F6 hide HUD, F8 diagnostics. Basic movement first; add extras progressively and document implemented bindings. Make input mappings, sensitivity, movement speeds, sprint and camera config editable. Gamepad later or template support if already available.

Use one pawn and controller ownership; third-person spring arm with collision and camera; first-person camera near head with local mesh visibility/near-plane treatment. No pawn respawn on toggle. Local camera mode need not replicate; remote players see consistent body and animation. Avoid camera clipping into head; if full body awareness not ready, hide obstructing local mesh and label temporary. Keep camera feel responsive, allow FOV and camera distance settings. Test switching while walking, jumping, near geometry, and after reload. Pause should not freeze a networked world globally.

## Authority and sessions
Standalone behaves as authoritative local world; listen server owns authoritative world state; clients send validated intent. Use GameMode for server rules/spawn, GameState or dedicated replicated actor for world descriptor/time/weather, PlayerState for shared identity, PlayerController for local commands, CharacterMovement native replication. Avoid putting replicated state only in GameInstance (not replicated). GameInstance/subsystems manage local session/save orchestration. Start with listen-server/PIE and direct LAN joining, optionally OnlineSubsystemNull if compatible; later service-backed discovery/invites/NAT traversal. No third-party account requirement for solo. Internet join is distinct from LAN and requires separate evidence; do not automatically change firewall/router or expose services.

## Join contract
Host creates or loads descriptor, generation readiness and saved changes. Client connects, receives protocol/content/generator version and profile digest, builds or receives matching terrain, signals readiness with validated identity/digest; server spawns on safe ground, or holds in loading state. Handle timeout, cancellation and mismatch with readable errors. Late join receives durable state, not just past multicast events. Host authoritative geometry/collision, object state and time. Movement replication native; no per-frame RPC for cosmetic effects. Deterministic cosmetic placement is allowed only if collision/gameplay unaffected. Persistent resource interactions and building use server validation, stable IDs and replicated deltas.
Water and weather: host simulation epoch/parameters, client smooth time alignment; gameplay uses authoritative queries, cosmetics may be local. No per-vertex replication.

## Testing and progression
Track separately: solo PIE, standalone, packaged solo, 2-player PIE, separate-process local, LAN on two devices, internet co-op, late join/rejoin. For each mark PASS/FAIL/NOT RUN. Where feasible use 2 local clients and compare same seed/terrain samples/movement/camera toggle; check host/client spawn and disconnect. Owner-approved solo progress can advance roadmap without two-player verification. Record explicit acceptance and known limitations; do not invent sign-off or call untested co-op done. If underlying authority or deterministic world design is broken, flag and fix before building dependent shared-state features; independent art can continue. Design for at least four eventually; no MMO infrastructure.

## 2026-12-18 · Tangible playable progress

Prioritize naturally responsive walking, uneven-ground contact and first/third-person transitions in the actual released pawn; use Embodiment and Free Gaze for their respective responsibilities. Expose verified sit/stand, wave, point, voluntary invitations and paired gestures through Wayfinder, with actual authority checks, acceptance/decline, cancellation, obstruction and disconnect recovery. Compare ordinary solo and relevant local pair routes; do not claim network readiness from local editor tests. A second player must retain independent view/settings and the same canonical world despite Living Lens optimization. See [guide 34](34-TANGIBLE-PLAYABLE-PROGRESS.md).

## 2026-12-18 · The First Expedition expansion (current scope)

Extend authoritative shared player/entity interactions for instruments, small physical objects, appearance/wardrobe, wildlife observation, construction, connected machines and watercraft; Embodiment owns movement/pose, Identity owns appearance/outfit data, FG owns local camera, WF UI and Core shared input/authority. Preserve independent privacy, voluntary interactions, valid board/seat/exit and permissions on shared homes/gear. Co-op actor/craft/machine state identical despite local discovery/quality; independent personal views/settings. See [guide 43](43-EXPANSION-INTEGRATION.md); no remote readiness claim from local PIE.

## 2026-12-18 · Productive execution and engineering expansion

[Guide 44: productive execution](44-PRODUCTIVE-EXECUTION.md) governs every assignment. Continue only a substantive authorized independent increment; publish the ready return and park (end execution) if none remains. No polling, redundant audits/builds/tests, speculative churn or busywork while awaiting Core; resume on a concrete trigger. Existing safety, verification, ownership and resource gates remain.

[Guide 45: physically assembled engineering](45-PHYSICAL-ENGINEERING.md) expands [Ingenuity](41-INGENUITY.md): independently placeable physical components, optional snapping, geometry-first evaluation, live multi-candidate connection feedback, and flexible transmission. Engineering commands distinguish local ghost/candidate highlighting from validated host placement/configuration/routing and authoritative state; two viewers/clients must agree on topology, stored energy and actual machine output regardless of camera/graphics settings. Preserve cancel/input restoration.

## Grapple movement and rescue

For [Tether](65-TETHER-INTEGRATION.md), verify the actual muzzle path, support ID, authority and line generation on the host. Route accepted tension through existing movement prediction and collision. Preserve tangential velocity, handle an obstructed landing and restore ordinary movement after release. Replicate bounded line state and attachment points. Peers reconstruct the curve. Test stale replies, rejoin, settings while hanging, deep-water recovery and both views. Require fresh mutual agreement for a rescue and immediate cancellation by either participant.

## Gliding on the same character

For [Kestrel](98-KESTREL-INTEGRATION.md), retain the pawn and the existing movement prediction path. Validate the equipped rig, deployment edge, clearance and contacts on authority. Reconcile opening and release without applying work twice. A late observer reconstructs the accepted phase while each pilot looks independently. Test rejoin, lost focus, stale actions and equipment recovery after water entry or load.

## Shared movement and social authority · 22 December 2026

[Traverse](Traverse/README.md) routes general emotes and poses and extends land movement through the existing authority and prediction path. [Touchstone](Touchstone/README.md) validates interaction intent through Core. [Embodiment](20-EMBODIMENT.md) presents accepted activity. Keep a single pawn, an independent view per player and the existing explicit invitation path.

[Companionship](Touchstone/Companionship.md) defines a narrow standing permission for automatic ambient poses after both players independently choose compatible activities. Romantic variations require bilateral per-identity and category approval. Keep individual choices private, fail closed on an unresolved identity or stale agreement and release immediately on withdrawal. No host override. Never infer journal access, camera control, property transfer or a manual invitation reply from proximity or relationship settings. Test [all three companion configurations](Embodiment/Shared-Playtests.md) in each claimed network mode.

## Shared living worlds · 22 December 2026

[Fellowship](Fellowship/README.md) extends First Companion from a shared walk to persistent homes, permissions, joint handling, reconnect and asynchronous visits. Use [Lifeline](Lifeline/README.md) for safe release and return, [Undertow](Undertow/README.md) for the swimmer-to-crew handoff and [Vitality](Vitality/README.md) for optional exposure. Keep [Open Doors](Open-Doors/README.md) preferences personal. Demonstrate one occupied boat, one cargo manifest and unchanged private media after a drop during boarding.

## A gust across two clients

Keep a common sample epoch and revision for movement prediction. Join during a gust, delay one tile and replay one control edge. Verify the pilot, observer and host return to one accepted trajectory with no second tow impulse, controller trip or private marker.

[Living Air · runtime and rules](Weatherglass/Living-Air/Runtime.md)
