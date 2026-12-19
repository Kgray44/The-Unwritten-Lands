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

## First two deliveries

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
- A fixed effective radius is acceptable initially. Model layer growth, remaining capacity, gearing, inertia, clutch, fatigue or replaceable line only when qualified. Expose tuning through native data. Do not import a 125 N bench limit as a human lifting specification. Test a representative explorer against weight, acceleration and losses.
- A redirect changes direction. An ideal moving block with two supporting falls trades approximately two metres of take-up for one metre of lift. Charge real sheave losses and block mass. General routes use actual geometry and reactions. Never multiply force and preserve full lifting speed.

## Contact and cost

Use bounded swept checks along the actual line, including moving obstructions. Before T05, brake further pull and detach safely if the path cannot remain valid. Never pull through a wall. For T05 add stable ordered contacts, local-space anchors, clearance, hysteresis for insertion/removal and a bounded contact count. Recompute length and point velocity on moving supports. Reject impossible routes without a burst of energy. Distinguish a smooth wrap from a rated pulley. Removing a contact cannot silently wind the drum.

Never use visible segment count to set force. Sleep settled spans and wake on motion, changed length, contact, load or invalidation. Preserve authoritative contact and tension off screen, including for another player. Use bounded steps with a defined hitch policy. Keep transient caches local and pool only if measured. Qualify against [the original rig and free movement](66-TETHER-QUALIFICATION.md).
