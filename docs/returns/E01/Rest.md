# A seat on level ground

Character return for E07 and E08. Base c7e26fc44aac04ac9d4366c37b3ebbd3d299f261, integrated in ef881be. Seat implementation be9f4a9, course 9be4408 and 60e77d5, refinements c384ac9 and 4b124f2. The garment changes are in [Rain](Rain.md). All code in this return lives under Source/UnwrittenLands/Character. Uses the existing UE 5.9 character, animation graph, wardrobe and gloves. No new animation clips, maps, controls, engine plugins or external assets.

## Behaviour

ExplorerExpression.h/.cpp, ExplorerSeat.h and ExplorerHands.h/.cpp append Sit without changing the standing Rest gesture. The wearer squats, slides one foot forward, brings the other knee up and braces beside the hip. The post-process layer solves the hip, knee, boot, shoulder and elbow chains against the evaluated rig, with no change to collision, movement prediction, possession or authoritative facing. The gesture clock gives 1.52 s to settle and 1.38 s to rise within 12 s. Stand cancels the ticket immediately and the visual return takes up to .48 s. Walking can begin immediately, with up to .28 s recovery. Jump, root motion, crouch and invalid footing can end the pose sooner.

The authority requires an idle owned walker, a walkable floor, the fitted capsule, animation graph and scale, seven ground samples within 2.15 cm of the central contact, no water reaching the seat and a clear low volume. Displacement, heading and floor changes can end the gesture. More expensive support checks repeat at most five times per second per seated owner. Support is intentionally conservative on natural inclines. The standing capsule stays tall, and there is no seat reservation, terrain deformation or furniture attachment.

ExplorerFraming.cpp lowers the local first-person socket with the evaluated pose. ExplorerWardrobe.cpp passes the supported floor to the cosmetic cloak while down. It leaves the underlying island sample alone. Other clients use the same replicated floor, time and ticket with their own local animation evaluations. The seated height and clothing are never replicated as per-frame geometry.

## Trying it and connecting controls

For the isolated standalone editor fitting, use -Embodiment -ExplorerOutfit -ExplorerExpression -ExplorerStride -ExplorerBody on the normal clothed route. After settling on level dry ground, try `Wanderer sit` and `Wanderer stand` in the console, or walk away. The commands in Tests/ExplorerPreview.cpp are editor-only. No new default player binding.

Core can install one replicated UExplorerHands on the authoritative character beside UExplorerExpression, following the editor trial in ExplorerPresence.cpp. Wayfinder can call RequestSit on the locally possessed character and RequestStand with its current Sit ticket. A successful request only means dispatched. Read Expression.Gesture and its ticket to display authoritative state. Do not enable stand for another gesture or reuse an old ticket. No shared prompt, preferences, controller or map changes in this branch.

## Evidence

PASS standalone MSVC Tests/ExplorerSeatTest.cpp with EXPLORER_TEST_MAIN. Six clock rates, 75,712 two-link reach cases and invalid inputs. This only checks the mathematics.

FAIL Bank-seat at 60e77d5 in standalone Windward PIE. Slope, ledge, wall and step refused. On the course the seated pelvis held at 14.5 cm and the cloak stayed at least 2 cm above the plane. No tunic or boot crossings in 157 sampled poses. Right heel 8.25 mm high, and the test orbit left a -5 cm offset in the first-person reading. Kept this failed log. Lowered both heel targets and restored the original camera pivot before switching views. The right hand rested on curled fingertips in the original front view. The revised wrist target is closer to the hip and the palm opens during the brace.

PASS Keel-seat on 881dab4, UE 5.9 standalone PIE. The four refusal cases, full timed rise, original arm pivot on view change, explicit stand, movement cancellation and both Wanderer commands passed. The fixed camera read 30 cm forward and 3.51 cm below the actor centre while seated. Tests/EmbodimentSeatAudit.py passed. During the hold the lower heel samples stayed 1.04 to 1.18 mm above the flat surface. The right tread goes as low as 1.60 mm below it near the end of the return. The lowest distal joint in the right index finger was 1.051 cm above the ground. The wrist ranged down to 6.564 cm. The cape stayed at least 2 cm above the floor. It spreads out quite flat behind the seated player. No sampled cape intersections with the tunic or boots across 157 checks. Local 08976 to 09287 show the full descent and rise on the isolated course. The deliberately level platform and orbit camera are test fixtures. Review 09032 from the side and 09180 from the front.

Use Tests/EmbodimentSeat.py on the Wren, Ridge and Welt fitting with -ExplorerCourse -ExplorerRequests -ExplorerSoleStudy -CheckExplorerSeams -CheckExplorerBoots -ExplorerShots -benchmark -fps=24 -WaymarkTest -unattended -RenderOffscreen. Add -SeatReel to capture the full 312-frame sit and rise. Run Tests/EmbodimentSeatAudit.py on the completed log. Measurements include actual boot tread vertices, chain lengths, pelvis, cloak, owner visibility and camera position. The distal finger joints are a guide to the glove pose, not surface contacts.

Tests/ExplorerCourse.cpp and Tests/EmbodimentExpression.py add -SharedSeatTest to the existing paired handshake test with -ExplorerRequests. Bind only to 127.0.0.1 as in [the local pair route](WindwardFace.md#local-network-scope). Stage both players on matching transient PIE ground only after the regular island handshake tests. Check owner-only sit and stand, a different ticket for each person, stale and cross-owner cancellation, separate views and rising independently. This is two voluntary solo gestures. No interaction moves a companion into a seat.

Rollback by omitting the optional request component and commands or reverting the seat-specific files and the seated floor branch of ExplorerWardrobe.cpp. Preserve the separate hair and garment changes. No save migration.
