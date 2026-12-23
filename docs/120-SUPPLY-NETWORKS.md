# 120 · Supply networks

[Quartermaster](115-QUARTERMASTER.md) · [Effortless Realism](114-EFFORTLESS-REALISM.md) · [Previous](119-CARGO-AND-PASSAGE.md) · [Next](121-QUARTERMASTER-INTEGRATION.md)

**Q06 · When a familiar journey becomes an invention**  
A copper seam lies across a ravine. The first walk home with samples is worth taking. On the second trip a sled saves time. Later a handline and a short trail make the crossing easier. A player who loves machinery eventually builds an aerial tram. A player who loves hiking can still make useful things from a single trip.

## Let geography suggest the machine

| Place | First useful solution | What a larger settlement might choose |
|---|---|---|
| Dense forest | Mark a route, bundle branches, drag a log | Cleared narrow skid trail, landings, winch and timber sled |
| Broad valley | Wheelbarrow or handcart | Road, rail spur and receiving warehouse |
| River settlement | Downstream raft, canoe and sheltered landing | Barge, towpath, crane and mill |
| Mountain | Pack, switchback and hand hoist | Counterbalanced lift, aerial tram or inclined rail |
| Island | Waterproof kit and small sailboat | Harbor, cargo vessel, dry stores and shared supply runs |
| Workshop | A local shelf and one-action deposit | Gravity bin, powered conveyor, sorting gate and machine feed |

**Progression is a choice of scale.** Calibrate basic returns around completing a useful small project in one ordinary outing. A new path should unlock a larger shipment, a new approach or time for another adventure. Increasing every cost until a player builds a factory fails the design goal.

## A request is a promise to try

Start with **Keep stocked** on a compartment. Select a material or named kit, low point, desired amount and source. The simple version shows *Boathouse · refill below 20 m · up to 50 m*. Advanced controls expose compatible lots, minimum length, permitted alternatives, reserve floors, priority, route and pause conditions. A player may turn suggestions off entirely.

| Destination | Example intent |
|---|---|
| Workshop | Keep 20 iron ingots available from the forge |
| Boathouse | Refill to 50 m of rope when free stock falls below 20 m, including one continuous 18 m run |
| Hearth | Request a firewood bundle below ten pieces |
| Sawmill | Pause cutting at 80% output capacity, resume below 60% if there is demand |
| Forge | Request one compatible ore crate when less than 25 kg remains |
| Dock | Protect two empty crates for outgoing cargo |
| Expedition shed | Prepare one complete camping kit using approved equivalents |

A local store may use the [work-area rule](117-QUARTERMASTERS-LEDGER.md). Beyond that area a request needs a person, a known shipment or a working carrier. A route consists of a permitted source, loading point, connected transfer legs with capacity, compatible cargo, destination and fallback staging. A map line alone cannot move a gram.

### A request without double ordering

1. Count free, usable stock and valid confirmed inbound allocations once. Exclude protected, installed, incompatible and outbound goods. If below the low point, open a request to the target. An open order can remain partially filled above the low point.
2. Limit dispatch by actual source surplus above its floor, load rating, discrete bundle sizes and uncommitted receiver space. Reserve both goods and destination capacity once. If a required continuous run is unavailable, explain that before dispatch.
3. For 12 m free at the dock and 5 m already inbound, projected supply is 17 m. A 50 m target needs 33 m. If the source has 22 m of compatible surplus including a continuous 18 m length and the carrier accepts it, dispatch 22 m and leave 11 m outstanding. A retry cannot allocate another 22 m.
4. Honor explicit project claims first. Then resolve competing automatic orders by policy, waiting age and stable identity. Use a low point below the target, avoid immediate reverse shipments and disallow a route feeding its own request. Show a trace explaining a paused order.
5. Dispatch transfers the order's claim into cargo custody. Arrival transfers it into received stock in the same commit. Refresh open demand after genuine changes. Cancellation before dispatch releases both holds. Mid-route cancellation directs the existing cargo to a valid safe stop.

A packed crate can carry a label with source, destination, order and condition. **Follow shipment** shows the last observed authorized location, reason for a pause and a manual recovery option. A stale observation cannot approve a new withdrawal. Routine arrivals stay quiet unless requested.

## The mountain tram

Use two supported terminals, any necessary intermediate supports, rated line and carriers, sheaves, a drive shaft, gearbox, brake and optional generator. The player can place a tested assembly or build each part. Capture a load at the upper hopper, check a clear receiving pocket and secure the return carrier. Release only under valid control. At the foot of the mountain a chute fills a bin or a crane places an intact crate on the pier.

[Keane Wonder Mine](https://home.nps.gov/places/keane-wonder-mine.htm) illustrates the terrain a tram can cross. A [documented gravity tram](https://npgallery.nps.gov/GetAsset/14af9758-20c9-490e-a191-57fd3b981e81/#page=3) used descending loads to raise empties. The following numbers are illustrative game fixtures, independent of those installations.

**Energy check.** For balanced carriers with 100 kg net descending payload over 120 m, gravitational energy released is 100 × 9.81 × 120 = 117,720 J. Over 60 s, mean gross mechanical power is 1,962 W. At an assumed total conversion of 70% and sufficient electrical demand, the upper electrical result is 82,404 J, about 22.9 Wh or 1,373.4 W on average during this descent. Losses and any other work share that budget. Do not subtract losses twice.

Use actual changes in gravitational, kinetic and stored energy for both sides. Include loaded returns, rope and rotating inertia where represented. At equal mass and rest there is no continuing gravity supply. A heavier return needs power or counterweight. A full battery removes an electrical sink. A capable brake must control or stop the run before overspeed. Gear ratio changes speed and torque, never total available energy. A descending load cannot fund both full electrical output and full mechanical work.

| Disturbance | Response to show |
|---|---|
| Receiver full or unloading gate stuck | Stop dispatch, park safely, show the blocked bin and retain cargo |
| Source removed or access lost | Cancel unstarted collection, protect goods already moving and ask the route steward |
| Jam, slack, overload or obstacle | Stop safely under the qualified mechanism. Show the offending span, load or attachment |
| Power failure, saturated battery or lost control | Apply available fail-safe braking, isolate affected drives, require safe restart |
| Broken route, retired building or unavailable region | Retain the shipment at its last durable support or held route state. Offer an authorized reroute |
| Two observers or nobody nearby | Advance one route clock. Camera visibility changes presentation only |

## Engineering that gives time back

Use [physical engineering](45-PHYSICAL-ENGINEERING.md) for actual belts, gears, drums, generators, gates and wires. A limit switch can stop a carrier. A load cell can close a feed gate. A relay can call for another batch. An optional circuit view exposes signal, work, blocked destination and fault. The default label says *Waiting for an empty cradle*. Allow direct manual handling alongside a stopped system under the same permissions and locks.

Prefer bounded events between known checkpoints for unloaded regions. Advance only when route validity, elapsed world time, capacity and work can be established. Otherwise hold at the last proven state and say why. Cancelled jobs, reloads, observers and changes in time scale cannot produce duplicate deliveries or energy. No offline penalties. Measure labor saved on a repeated shipment with and without the route. Include fault recovery, system cost and how long it took to learn.
