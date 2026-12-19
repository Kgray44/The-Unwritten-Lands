# 66 · Project Tether qualification

[Charter](62-TETHER.md) · [Shared mechanics](63-TETHER-ROPE.md) · [Handling](64-TETHER-GAMEPLAY.md) · [Integration](65-TETHER-INTEGRATION.md) · [Performance](26-PERFORMANCE-QUALIFICATION.md)

**Test plan, 19 December 2026.** All native Tether cases start as **NOT RUN**. The [isolated T00 bench](https://github.com/Kgray44/The-Unwritten-Lands/tree/eae357f25f53314858bb266b58c5290d68f07a70/Tests/Tether) passed 40 checks under MSVC 14.44 in both optimized and runtime-checked builds on 19 December. It establishes a candidate calculation and edit path only. Record actual results in existing returns and the Core delivery log. Preserve PASS, FAIL, NOT RUN and OWNER ACCEPTED LIMITATION by case and mode. A design decision, branch, clip or compiler result alone cannot pass gameplay.

## First ten minutes

Use an ordinary solo journey from the current launcher or record the actual editor route. Select a repeatable shallow-bank crossing with a low landable shelf, one smooth obstruction, a walkable exit and a second viewpoint. Capture the route and supported world version without exposing private save data. Keep test-only maps separate.

1. Walk, jump, switch views, equip the camera and stow it. Confirm a baseline without the grapple.
2. Draw, raise and aim above cover with the muzzle blocked. Fire once. Check the near obstruction wins. Retry at the smooth surface and beyond range. Confirm immediate control recovery.
3. Catch a legitimate lip. Move closer, observe slack, turn away, turn back and switch perspective. Confirm one stable hook, one line, no pull on slack and no lost support. Recall twice. Repeat from the other perspective. Stop here for T01 and report traction unavailable if appropriate.
4. Catch again, wind until clear of the ground and release the trigger. Look down. Open and close settings. Confirm the brake holds and no buffered wind begins. Pay out a little and wind to a clear landing. Check the capsule, feet, reel and accepted line length together.
5. Repeat against blocked headroom. Verify safe refusal, controlled descent and immediate manual release. Turn a corner behind a rock and test the current obstruction policy. Stow, walk, photograph the view and return to the initial bank.
6. Travel and reload from an admitted save. Confirm no stale attachment, orphan visual, lost input, extra tool or unsafe spawn. Record the exact steps a second person can follow.

## Evidence matrix

| Case | Positive control | Failure or comparison |
| --- | --- | --- |
| T00 | [Refit bench](63-TETHER-ROPE.md#first-refit) on the same device. Change one assembly at a time, restore stock and reproduce the stall. | Invalid mesh, duplicate ID, stale version, loaded edit, insufficient energy, weak brake, cord overload, spool overflow, exact stall and adjacent loads. |
| T01 | Normal shot follows real muzzle to validated support. Shared span feeds and retracts. | Miss, obstructed muzzle, fast moving blocker, repeated input, stale acceptance, range limit, cancel in flight and missing support. |
| T01R | On the ordinary work surface, change matched gears, drum and rope, retry a marked load, leave, use the same field tool and reload. Verify installed geometry, drive costs, inventory conservation and two observers. | Cancel, incompatible swap, stale peer edit, missing part, old save, interrupted transfer, stow, disconnect and retry. No duplication, lost item or energy refill. |
| T02 | Tension lifts a representative explorer. Brake holds, payout descends and a cleared lip accepts a landing. | Insufficient drive, overload, stalled pull, low ceiling, step hitch, release while winding and menu focus loss. |
| T03 | Time a free swing at two lengths. Release near the bottom and later on the arc. Compare velocity before and after. | Walking inward gives slack. A brake does not freeze lateral motion. No unexplained speed gain over repeated passive cycles. |
| T04 | Same line pulls a free load. An offset hit rotates it. With both endpoints free, both respond. | Swap mass, anchor and friction independently. Block the load, reverse the offset and check torque sign and duplicate impulses. |
| T05 | Wind around a trunk, reverse, unwrap and repeat with a moving support. | Thin edge, grazing contact, route cap, repeated crossing, disappearing collider and invalid route. No wall penetration, contact chatter or energy spike. |
| T06 | Compare actual first-person hands, third-person silhouette and remote pose at catch, stall, brake and release. | Low and high field of view, reduced motion, captions, HUD hidden, controller only, remap conflict, view toggle, photo and gesture recovery. |
| T07 | Host and peer trade rescue roles, accept, stop and release. Record both views and authoritative line. | Refusal, expiration, revoke under load, simultaneous offers, late join, packet delay and loss, disconnect, duplicate request and stale target. |
| T08 | Bank to loose hull, secured onboard to bank, two free hulls, bow versus centre pull, then cross-current. | Ground the same hull, reverse side, leave seat and unload support. Verify yaw and no second water or character force. |
| T09 | Direct pull stalls. Same drive and load succeed with a moving block and valid return. | Under-rated mount, changed permissions, removal under load, interrupted transfer and route edits. No duplicated tool or energy. |
| T10 | Vary one part at a time and measure spool capacity, speed, pull and cost. Restore mounted device, unmount and use it in hand. | Old save, missing part, stale schema, disconnected drive, interrupted restore and repeated inventory transfers. |

## Engineering controls

- Run relevant original `Tests/Ingenuity/TestStrand.cpp`, `TestSpanBudget.cpp`, `TestTackle.cpp` and `TestReeving.cpp` against the exact dependency revision. Read the fixtures before comparing. [Earlier Forge evidence](https://github.com/Kgray44/The-Unwritten-Lands/blob/b8f84e9435b461ab4b5e38b1bcca94eedbf47347/docs/returns/Ingenuity/Forge.md) reported 166.921702 N for the 16 kg single fixed sheave case, 99.886657 N with the 2 kg moving block, and 1.20 m take-up for 0.60 m lift. These are historical fixture results, never grapple tuning or evidence of a new run.
- Define tolerances before running. Include unit conversion, zero separation, slack approach, static loaded hold, sudden catch, controlled payout, zero power, mirrored attachment, duplicate steps and destroyed endpoints. Bound finite values, convergence, penetration, impulse, slack, extension, drift, work residual and release latency. Compare 30, 60 and 120 Hz, mixed frame intervals and a hitch. Record time step and substep policy.
- In a frictionless two-body fixture, compare total momentum before and after internal impulses. Include external reactions for fixed supports. Close the energy balance over a complete lift, brake and lowering cycle. Compare passive swing period with the small-angle reference `2π√(L/g)` only for a fixed, taut, nearly ideal pendulum. Do not treat a driven swing as passive.
- Test old and new worlds, two different generated sites, looking behind the player, authored and procedural supports, stream boundaries, camera cuts, quality changes, long travel, repeated cancellation and re-entry. Verify no identity jump to another tree with the same local instance index.

## Cost and promotion

Match revision dependencies, route, profile, view, resolution, graphics, weather, input sequence and capture overhead. Compare feature disabled, stowed, firing, taut, slack, obstructed, many visible and offscreen lines. Separate steady state from shader work, startup and capture. Record duration, sample count, median, p95, p99 and worst frame in milliseconds, game/physics/render/GPU time where available, memory, allocations, traces, active spans, sleep/wake counts and replication traffic. Link spikes to events. Compare to the approved baseline and budgets. No FPS claim from a fixture, and no blanket improvement from a single average.

Use isolated results to qualify mechanics, actual native movement to qualify controls, integrated play to qualify interoperability and an ordinary launch to establish availability. Real co-op claims require observed participants and environment. Distinguish local PIE, separate processes, LAN and internet. Keep visual, usability and owner acceptance separate. Core can release an independently verified solo increment with unsupported paths unavailable and disclosed. Regressions in movement, saves, authority, consent or collision block the affected path. Retest after combined integration.

For the handoff include **WHAT YOU WILL NOTICE IN THE GAME**, current build or revision, mode, activation, controls, route, observation, evidence link, failures, untested cases, performance deltas and the smallest next action. If the build lacks the feature, say exactly that.
