# 91 · Stillwater × Ingenuity · From a gate to a working reservoir

[Charter](88-STILLWATER.md) · [Hydrology](89-STILLWATER-HYDROLOGY.md) · [Living shores](90-STILLWATER-SHORES.md) · **Engineering** · [Stillwater 01](92-STILLWATER-01.md) · [Field tests](93-STILLWATER-QUALIFICATION.md) · [Launch](94-STILLWATER-LAUNCH.md)

**Future gameplay with an immediate foundation.** [Ingenuity](45-PHYSICAL-ENGINEERING.md) owns physical components and conversion. [Confluence C7](33-CONFLUENCE.md) owns accepted water transfers. Core owns edits to the shared world. Stillwater supplies basin geometry, stage and storage relationships through those owners.

## The player experiment

Build a wheel below a small sluice. Hold the load constant and open the gate. Watch the upstream gauge fall, listen to the shaft accelerate and compare the power delivered to a workshop load. Close the gate. The machine coasts on stored inertia. Walk downstream and look for the released water.

Later, build a barrier at a narrow valley throat. As the reservoir rises, a former landing submerges and a low saddle becomes a spill route. The machine has more head, but the player must decide how much water to keep, release or send through the turbine. The downstream consequences make that decision matter.

## Preserve these interfaces in Stillwater 01

- Stable body and link IDs, a common vertical datum, a stage–area–volume relationship with error bounds, and a versioned connection to the downstream reach.
- A distinction between a fixed scenic stage, a measured water sample and a finite store that accepts transfers. The first two cannot supply a machine by themselves.
- A way to query upstream and tailwater stages at the same authority time. Leave unknown head and capacity unavailable. A waterfall's apparent height in a photograph cannot power a device.
- A proposed inundation footprint and inventory of protected ground. Keep existing saves and constructed sites intact while testing a new recipe. Live terrain alteration is a later admission.

## From workbench to valley

| Increment | Player action | Required boundary |
|---|---|---|
| E1 · Finite rig | Connect a raised tank, a gate and a receiving tank. Adjust opening and inspect both levels. | Two finite stores, verified port connection, bounded accepted transfer and one receipt. |
| E2 · Useful load | Place an intake, pipe sections, fittings, turbine, shaft, generator, wire and load. Change one component. | Actual routing, seals, losses, head, torque, inertia and electrical demand. Trace energy through each conversion. |
| E3 · Controlled basin | Use an isolated basin fixture with an explicit downstream store. Change a gate and trigger a spill. | Volume inversion, head-dependent flow, tailwater, shore migration and reload. Keep the test independent of world edits. |
| E4 · First live impoundment | On an eligible new-world site, construct, operate and remove one supported barrier. | Core-approved terrain and water changes, structural support, flooding checks, ownership, recovery and multiplayer replay. |

Keep individual components selectable, replaceable and persistent. Allow free placement and optional snapping. Preview connection candidates and gaps. A shaft can be misaligned, a pipe can leak and an unseated barrier can pass water. Only model a failure when the simulation supports it. Explain unsupported configurations before committing them.

## One transfer, one source of power

1. Resolve the actual inlet and outlet, orientation, world, device, link, opening and state versions. Distinguish an open spillway from a pressurized penstock.
2. Use the appropriate gate, weir, pipe or pump model with upstream stage, tailwater, resistance and capacity. Bound the request by available water, receiver conditions and the common time step. A passive device cannot lift water against head.
3. Core accepts, reduces or rejects the request. Atomically book the signed amount at both ends, including any intermediate storage. Apply the receipt once. Replayed, stale, cross-world or partially saved transfers must not create water or energy.
4. Use the actual accepted volume over elapsed time for mean flow. Count available head or energy on the same interval. Integrate across changes in head and load. Account explicitly for friction, heat, spill and stored energy. Do not deduct a loss already included in a receipt.
5. Drive the shaft with a bounded torque–speed model, implement stall and coast-down, then apply generator and load limits. Never divide power by zero speed. A pump draws power and follows its operating curve. A closed loop cannot return more energy than it receives.

### Worked design check

For constant net head H at the turbine, accepted flow Q and combined turbine-to-load efficiency η, the expected steady electrical output is

```text
P = ρ g Q H η
  = 1,000 kg/m³ × 9.81 m/s² × 0.15 m³/s × 8 m × 0.75
  = 8,829 W
```

In 60 seconds at those conditions, 9 m³ passes the turbine. The hydraulic input is 706,320 J, the delivered energy is 529,740 J and the remaining 176,580 J is conversion loss. These are fixture expectations. A draining reservoir with falling head requires integration. Bypass flow does not count toward turbine output.

## A barrier changes a watershed

Before placing the first live barrier, solve the proposed footprint, abutment leaks, crest, gate, spillway, alternate saddles and tailwater against the real bed. Preview inundation and downstream changes. Reject unresolved terrain, unauthorized edits and unsafe changes to protected structures or player recovery points. Include a supported removal path. A wall mesh by itself cannot seal a valley.

On acceptance, version the topology and redistribute existing water conservatively. Filling takes time and reduces downstream supply. Route overflow through supported paths. Update ground wetness, vegetation eligibility, collision, boat routes, landmarks and safe access. Keep underwater terrain and submerged structures persistent. Removing a full barrier must route the release over time or be refused until a supported drawdown is possible.

Test simultaneous gate changes, blocked outlet, dry intake, backflow, full receiver, leaks, high inflow, unload, restart, late join and interrupted construction. Compare total water and energy before and after each event. Record where the model stops. Structural breach and destructive flood simulation require separate proof before admission.
