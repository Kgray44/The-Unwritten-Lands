# 63 · Shared rope mechanics for Project Tether

[Charter](62-TETHER.md) · [Physical engineering](45-PHYSICAL-ENGINEERING.md) · [Integration](65-TETHER-INTEGRATION.md) · [Tests](66-TETHER-QUALIFICATION.md)

## Start from working code

The reference inspected on 19 December is [codex/ingenuity at b8f84e94](https://github.com/Kgray44/The-Unwritten-Lands/tree/b8f84e9435b461ab4b5e38b1bcca94eedbf47347/Source/UnwrittenLands/Engineering). Reconcile its successors against the actual Core base before extracting a change. These files were absent at the same paths on [main at 336b4fa9](https://github.com/Kgray44/The-Unwritten-Lands/tree/336b4fa953826522e62597146d2be8ec9bb6ec2c). This is source evidence. The [Forge report](https://github.com/Kgray44/The-Unwritten-Lands/blob/b8f84e9435b461ab4b5e38b1bcca94eedbf47347/docs/returns/Ingenuity/Forge.md) distinguishes isolated tests from native play.

| Engineering file | Preserve | Boundary to address |
| --- | --- | --- |
| `Strand.h` | Free spans between known contacts, gravity, damping, bend, compliance, simple plane/sphere contact, sleep and wake | The owner supplies length and anchors. Particle motion never decides work, load, topology or a successful catch. |
| `StrandMesh.h` | Native tube geometry with local points and velocities | Transform between root and world once. A rendered curve has no authoritative collision or tension. |
| `Tackle.h` | Drive limits, brake, slack, losses, travel and moving block behavior | The fixture assumes board supports and a vertically guided hook. Its load, speed, limits and brake are fixture data. Do not put a player on that guide. |
| `Reeving.h` | Routing, tangent contacts and continuous spans | Known fittings are a foundation. Arbitrary moving contacts, world wraps and network identity require new work. |

**Ownership.** Ingenuity maintains one reusable implementation. Preserve specialized constrained rigs and their test vectors. Factor truly common drive, length, work and span behavior behind the smallest usable interface. Add free 3D constraints there. Tether provides device commands and hit candidates. Core and body owners validate contacts and integrate their own motion. A rendering-only fallback cannot qualify a pull.

## First refit

**Immediate owner priority, 19 December 2026.** T00 is the shared assembly foundation. Start T00 alongside T01, and use it for the first real powered pull. Deliver T01R, the first visible refit, alongside the first traversal work. Keep the default tool ready to use. No crafting gate or dependency on finishing the entire workshop.

[Run the isolated C++ bench](https://github.com/Kgray44/The-Unwritten-Lands/tree/eae357f25f53314858bb266b58c5290d68f07a70/Tests/Tether) · [Reel assembly proposal](https://github.com/Kgray44/The-Unwritten-Lands/blob/eae357f25f53314858bb266b58c5290d68f07a70/Tests/Tether/ReelAssembly.h) · [Checks](https://github.com/Kgray44/The-Unwritten-Lands/blob/eae357f25f53314858bb266b58c5290d68f07a70/Tests/Tether/Bench.cpp)

The review branch `review/tether-refit-bench` adds only three files under `Tests/Tether/` to Ingenuity `b8f84e94`. It uses the existing Spur mesh evaluation, Transmission ratios, reflected load, inertia and work, plus an independent Strand shape check. Review and adapt the narrow diff under the existing Engineering owner. Keep one implementation when promoted. Do not merge its full branch ancestry into main.

### T00 · Same device, different hardware

Treat the default tool as a preassembled machine. The first genuine swaps are a meshing gear pair, a drum and a rope. The frame fixes shaft spacing and carries an explicit drive and brake. Separate each physical gear's identity and placement when fitting the pair. Permit a matched pair to move in one transaction. Give the drive, clutch, brake, fairlead and hook defined interfaces for later replacement without requiring all of them to be editable now.

| Record | Minimum contract |
| --- | --- |
| Device and installed parts | Stable device and part instance IDs, slot, definition ID and version, attachment or mount, orientation, condition where meaningful, assembly revision. Default and modified equipment use the same record. |
| Authoring | Native editable definitions for teeth, module, face width, pressure angle, spacing, efficiency, inertia, drive curve, available work, brake torque, drum core, width, flanges, cord diameter, length and working limit. Use consistent units and expose assumptions. |
| Derived readout | Fit and rejection reason, actual ratio and direction, reflected inertia, pitch radius, stored and usable length, available drive pull versus allowed line load, brake holding limit, unloaded and loaded speeds, required work and losses. Recompute from parts on change. Never persist a trusted speed or strength bonus. |
| Runtime | Stamp each shot and drive request with device identity and assembly revision. T01 consumes actual reach and diameter. T02 consumes the same accepted torque-speed, radius, inertia, brake, rating and energy limits. No edits under load or swapping to erase spent energy. |

**Refit transaction.** At a usable work surface, reel home, detach, brake to rest and isolate power. Preview from actual parts with no inventory mutation. Validate actor rights, reach, current revision, compatible shaft geometry, tooth phase, load paths, drum fit and capacity, line length, existing stored energy and ownership of each replacement. Commit remove, return, fit and recalculate together once. Reject stale, loaded, duplicate or interrupted edits without consuming a part. Preserve the previous working build of the tool on failure. A low-rated compatible rope can be fitted but cannot authorize an excessive pull.

**Persistence.** Retrofit an old default tool once through the existing equipment schema. Save accepted part identities, versions, assembly revision, remaining energy and real wear if modeled. Load against trusted definitions and rebuild derived values. Protect the last valid record if a part is unavailable. Never recreate sold parts, refill the drive or restore a live airborne shot. The host validates inventory and serializes competing edits. Replicate accepted changes and reconcile peers on join. Do not create a second inventory or save format.

### T01R · The workshop retry

Use one identifiable device, a marked, resettable load and the same drive settings. Try the stock tool, observe the stall, physically change the gears and try again. Let the player change the drum and line individually, see the actual assembly and retry at once. Restore the original parts and reproduce the stall. Confirm the field tool is that exact assembly after leaving the bench. An isolated fixture is useful evidence while native integration progresses. Only a player-operated refit earns T01R.

| Bench setup | Drive stall pull | Free speed | Speed against 40 N | Mechanical work for 1 m |
| --- | ---: | ---: | ---: | ---: |
| 30 driving 60, 30 mm line-centre radius | 30 N | 1.80 m/s | Stalled | No travel |
| 18 driving 72, same drum and line | 60 N | 0.90 m/s | 0.30 m/s | 44.44 J in, 40 J useful |
| Same 4:1 drive, 20 mm line-centre radius | 90 N | 0.60 m/s | 0.333 m/s | 44.44 J in, 40 J useful |

These are isolated model outputs for a small test drive with a linear torque-speed curve and single wound layer, never explorer tuning. A 35 N cord refuses this 40 N pull. Changing cord thickness also changes the winding radius and capacity. The fixture uses catalog keys, a single pair definition, rest flags supplied by its caller and a constant-resistance work quote. It does not perform inventory transfer, integrate movement, exercise the game UI or prove a live save. Test the accepted force path separately.

## First two line deliveries

1. **Line without traction.** Offer one versioned read of a line with two validated endpoints, paid length, status and an ordered span for the existing renderer. Support create, feed, latch, idle, recall and destroy. A failed or unavailable dependency returns a reason. Prove `T01` without simulating fake acceleration. No workshop map, private input, or entire development branch dependency.
2. **Traction.** Extend that same line with reel, brake, payout and release driven by finite length, tension, force, speed, available work and limits. Begin with one fixed support and one moving body in 3D. Use the same contract with two moving bodies. A precomputed curve, impulse on attach or direct location interpolation cannot qualify `T02`.

## Minimum exchange

These are semantic requirements, not new class names. Reuse admitted equivalents. Stamp every exchange with world and revision, line ID and generation, simulation step and route revision. Use SI internally for mechanics, seconds for time and radians for rotation. Existing Unreal and Strand geometry uses centimetres. Convert distance, velocity, impulses and torque exactly once at the appropriate adapter and test against a known metre.

| Direction | Required data |
| --- | --- |
| Core to Engineering | Valid step duration, stable body/component or terrain identity, generation, contact in local space, authoritative transform, point velocity, effective mass or motion response, constraints, support and permission. Distinguish a fixed support from an unavailable body. |
| Tether via Core | Sequenced intent, latch or release, hold, reel or payout command, device profile, spool limits, brake and energy source. Clients cannot specify a successful catch, final velocity or accepted work. |
| Engineering to Core | Ordered contacts, paid and routed lengths, slack, tension by segment where needed, proposed impulses at world points, drive speed, work, heat, slip, status and explicit failure reason. |
| Body owners to Engineering | Accepted motion and applied transfer keyed to the same step. Reconcile blocked or clamped motion before closing the ledger. Suppress duplicates and defer or reject stale transactions coherently. |
| Shared read to presentation | Accepted anchors, line state, span lengths, drum phase/rate, load fraction and events for catch, stall, slip and release. Local detail may vary. |

## Constraint and drive behavior

Let `L` be unstretched line paid off the drum and `D` the resolved path length, including contact arcs. In the ideal inextensible case slack is `max(0, L − D)`. Allow free approach. At the limit constrain separating motion relative to payout. Tension must be nonnegative. A stationary loaded line can carry tension at `D = L`. A rigid constraint cannot be implemented solely by multiplying positive stretch by a spring constant.

- Resolve point velocity as `v + ω × r`. Apply force at the actual attachment. For a direct segment apply equal and opposite impulses along the line. Account for support reactions at bends and pulleys. Include rotational response at offset points. A fixed rock absorbs reaction without moving. Characters use the accepted movement and collision path.
- A brake fixes payout within its rating. It does not freeze the body or remove tangential velocity. Preserve momentum on release. Bound correction, reeling acceleration, catch shock and substeps. Avoid injecting energy while taking up slack. Define overload behavior explicitly. Stall winding under excess load, then hold, slip or release according to the brake and support limits. Always allow manual release.
- If modeling elasticity, separate rest length, stretch, stored energy and damping. Never count visual compliance again as mechanical stretch. Start simple. Record any approximations and residuals.
- For winding at effective drum radius `r`, ideal line speed is `ωr` and available pull is limited by `ητ/r` for drum input torque `τ` and remaining efficiency `η`. Apply torque-speed, power and capacity bounds together. Account for input, delivered work, potential and kinetic changes, stored energy and losses without double charging. Holding under a mechanical brake can exert force with zero line travel. Pay out against load with explicit heat or supported recovery. Never infer free generation.
- For the first slice derive a single-layer radius and capacity from the fitted drum and line, including retained turns. Gearing, inertia and replaceable line begin in T00. Qualify changing layers, clutch dynamics and fatigue separately. Expose tuning through native data. Do not import a 125 N bench limit as a human lifting specification. Test a representative explorer against weight, acceleration and losses.
- A redirect changes direction. An ideal moving block with two supporting falls trades approximately two metres of take-up for one metre of lift. Charge real sheave losses and block mass. General routes use actual geometry and reactions. Never multiply force and preserve full lifting speed.

## Contact and cost

Use bounded swept checks along the actual line, including moving obstructions. Before T05, brake further pull and detach safely if the path cannot remain valid. Never pull through a wall. For T05 add stable ordered contacts, local-space anchors, clearance, hysteresis for insertion/removal and a bounded contact count. Recompute length and point velocity on moving supports. Reject impossible routes without a burst of energy. Distinguish a smooth wrap from a rated pulley. Removing a contact cannot silently wind the drum.

Never use visible segment count to set force. Sleep settled spans and wake on motion, changed length, contact, load or invalidation. Preserve authoritative contact and tension off screen, including for another player. Use bounded steps with a defined hitch policy. Keep transient caches local and pool only if measured. Qualify against [the original rig and free movement](66-TETHER-QUALIFICATION.md).
