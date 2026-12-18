# Wren on Windward

Character return for Genesis Core and Wayfinder, 18 December 2026. See [the earlier resting pose](Rest.md), [boot placement](Footing.md) and [the running cape](RunningCape.md).

## WHAT YOU WILL NOTICE IN THE GAME

The route below is for the candidate after Core combines the relevant changes. The verified publication through build 095 predates both Character returns. No ordinary packaged result for these changes has been established.

1. At the Windward arrival, wait for control of Wren, stand still and use **Field actions** in the Wayfinder candidate. Use the displayed shortcut, normally **E** in the combined controls. **Wave** and **Point** should return to a free walk. Choose **Sit down** on dry, supported ground. Wren should rest on the slope with one knee higher. Reopen the menu for **Stand up**, or move. An obstructed, steep, unsupported or submerged spot should remain unavailable. An automatic rise is intentional after 12 seconds. The gameplay capsule remains upright.
2. With a second explorer nearby, try **Share the view** while facing a distant, visible point ahead. Check both views. The other player can decline. On acceptance, one explorer points and the other looks. Try **Pose together** with the view ahead of both players. **High five** and **Shake hands** require facing each other roughly one metre apart with a clear reach. Either player can end the action. Neither should be repositioned or lose control of their camera. The approach in the local contact test is staged. Real two-machine play remains open.
3. With the separate motion candidate, look from an angle where the face is visible for several seconds. Watch the eyes move first, the head follow, and the shoulders settle. During a mutually accepted handshake watch for a brief glance at the approaching hands. Use **V** to switch views and back. The local first-person head should stay out of frame.
4. With the default follow camera, walk with **W**, add **Left Shift**, jump with **Space**, release to brake, then use **S** and **D**. Watch the planted boot and the opposite knee. Check for skating, snapping, hovering or clipping during reversal and landing. From a fresh arrival with default heading, hold **S+A** about two seconds, then **A** alone about 2.6 seconds to reach the creek on the reference route. Watch the two boots pick up water and examine the return to third person. The route depends on the reference world and camera heading.

## Integration order

| Change | Exact source | Dependency |
| --- | --- | --- |
| Starting point | `3bee5cec279109eb5943fbe39254c03a4e7525ab` | Local 093 character baseline |
| [Hands and support, #64](https://github.com/Kgray44/The-Unwritten-Lands/pull/64) | `5b707a8f17f3b905c9a1931d0064f0c08026bf64` | Character request surface first. Rebuild both ends for the new seat normal. |
| Field actions | Wayfinder return, separate ownership | Requires the Hands surface, the shared bindings and travel cancellation from Core. Verify decline, withdrawal, acceptance and ending in the UI. |
| [Presentation, #68](https://github.com/Kgray44/The-Unwritten-Lands/pull/68) | `3947bba83b4b0345fb5a68c7db2215742bd2e32b` | Stacked on #64. Review the tree difference from 5b707a8f. Preserve the newer Core, camera, UI and equipment changes. |

Only Character C++ and tests change in the runtime returns. #64 covers ExplorerHands, ExplorerExpression, ExplorerPresence and the two local multiplayer routes. #68 adds ExplorerDynamics, ExplorerMotion, ExplorerWardrobe and test changes including the slope, creek, portrait and movement comparisons. No new runtime assets, licenses, inputs, maps, save fields, engine plugins or third-party libraries. The existing Wren, Hill, Ridge, Welt and Chestnut assets remain. Only Core integrates and publishes. For rollback remove #68 independently, undo the UI dependency before removing #64, then rebuild compatible clients and hosts.

## What changed

- The regular authority installer creates one replicated Hands component. The local UI reads GestureIssue and PairIssue, then uses RequestGesture, RequestPair, AgreePair or EndExpression. The older sit, stand and handshake callers still work. Dispatch is distinct from confirmation. Display the replicated action and its ticket. The host verifies eligibility, ownership, invitation kind, companion, sightlines or reach and expiry. An old ticket cannot accept a replacement invitation.
- A stopped simulated proxy sometimes retains a unit direction in its acceleration field. Only the player and authority use input acceleration to veto a gesture. Ground, speed, montage and root-motion checks remain. The seat uses the plane below the centre of the capsule. Seven footprint probes measure residual height relative to that plane within 2.15 cm. The centre normal must still have Z of at least 0.997. Downhill patches check water as well. The hand, pelvis and heels use the same server-supplied normal. Seating adds no movement input.
- Gaze, neck, head and chest use one evaluated clock. Eye movement leads the neck by 145 ms in the source curve. The last turn eases out over 230 ms on departure. There is no new timer or role-specific network message. Close hand contact uses the existing editable GripGlance setting.
- The optional editor controls preserve a reference pose. The ordinary candidate enables terrain response on visible nearby boots. Both feet are sampled from the unmodified pose. Cached contact follows actual sole travel. Foot reach is limited to an 8 cm nominal correction, with up to 2.75 cm of hip compensation. The solver releases on unsupported patches, turns, reversal or discontinuous movement. Heel and tread on each foot use at most four additional traces per pose in total. The earlier motion component remains the sole source of step events. This corrects visible bones only. It cannot change capsule navigation or guarantee nonpenetration on all terrain.

## Evidence by revision

| Test | Result and limit |
| --- | --- |
| Human-pairB, 7487da60 | PASS UE 5.9 two local PIE worlds in one process. Ordinary installer without fitting overrides. Two owners, four copies, wave, point, greeting, shared observation, portrait, high five, handshake, consent, incorrect replies, independent camera yaw and cancellation. Frames 11160–11164. The rear view concealed the contact, so the later script uses a side view before offering. No menu or packaged claim. |
| Human-seats and Seat-alone before 5ddf8d20 | FAIL the client observer of the host showed a 96.77–96.78 cm pelvis and zero seat weight with speed 0 and acceleration 1. Three other copies measured 14.5 cm. This prompted the simulated-proxy fix. |
| Wren-arrival, 6ae95434 with test bfe652ae | FAIL at the ordinary arrival. Both seats rejected after landing. A diagnostic Python call also needed correction. The height condition alone rejected a 3.465 cm fall across the extended reach. |
| Portable C++ and geometry | PASS six clock rates and 75,712 reach cases, heel and swash checks, shared gaze curves at six rates and five phases. A separate local calculation used the default-radius terrain generator, six seeds, three arrival offsets and 360 headings. The earlier height check allowed 1,584 of 6,480 smooth samples. Plane residuals allowed 6,480 of 6,480 and rejected 4 cm local discontinuities. These are isolated measurements. |
| Wren-plane, 3947bba8 | UE 5.9 Win64 Development Editor child succeeded, DLL SHA-256 `A31122705DF57FFA3E1CB6C371F19514F884E4B99D2A97EBA2850BA6BD41E779`. Lease DEFERRED with code 75, player launched during compile. No timing credit. A Meadow.cpp warning about Z is outside Character. |
| Corrected arrival, matched looks, steps, ford, rain, performance, menus and ordinary package | NOT RUN on this combined revision at this checkpoint. Keep the earlier failures visible until separately retested. |

## Repeatable checks

Use the ordinary shared lease, private worktree, probe saves, Windows reserve preflight and player priority. Run the following Character/Tests scripts offscreen in the editor with `-unattended -RenderOffscreen -WaymarkTest -NoLiveCoding -NoAutoRecompile`. Confirm the script PASS marker, clean shutdown and uncontended receipt independently of process exit.

- `EmbodimentSocial.py` uses `-CompanionTest -MULTIHOME=127.0.0.1 -ExplorerShots -ExpectBalanced`. Quote the full loopback option in PowerShell. Do not enable the isolated fitting. Check both owners and both observers, including the stop after jumping and the normal-relative pelvis height. The UI route belongs to Wayfinder.
- `EmbodimentGround.py` uses `-benchmark -fps=24 -ExplorerShots`. Compare a run with `-ExplorerStockFeet` to one without that switch using `EmbodimentGroundCheck.py`. The separate 60 Hz fitting course requires `-ExplorerCourse` with the Wren trial fitting, adding only `-ExplorerFooting` for the candidate. Check segment length, capsule, air, reverse, low foot travel and landing separately.
- `EmbodimentAttention.py` uses the 24 Hz flags. Compare `-ExplorerStockGaze` against the default. The inspection camera is staged. The final view change restores the ordinary camera. `EmbodimentFordWalk.py` uses the same fixed rate and actual movement input from arrival. Match the 96 crossing frames to Core’s route as appropriate.
- Use `EmbodimentRain.py` and the [running cape route](RunningCape.md) for the seam, garment, boot, shoulder coupling and rain checks. Preserve the original body pose for a strict cape-only comparison.
- For real-time cost use `EmbodimentGround.py -GroundProfile -csvGpuStats` with and without `-ExplorerStockFeet`, omitting benchmark, fixed rate and shots. Use `EmbodimentAudit.py --footing` on matched CSV files. Check both the pose and the nested soles scope without adding them together. No measured frame rate follows from the fixed-step films.
