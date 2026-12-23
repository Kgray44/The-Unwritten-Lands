# Standard parts, manufacturing and reuse

[Keystone](README.md) · [Physical engineering](../45-PHYSICAL-ENGINEERING.md) · [Materials](Materials.md) · [Field tests](Field-Tests.md)

## The bearing from the old mill

Remove a bearing from an abandoned mill. Inspect the worn bore, carry it to the dock, try it on a shaft and install it in a steering assembly if the interface and condition allow. The old mill is now missing its bearing. The boat contains the same recovered item. A player can remove it again.

Keystone defines common dimensions, profiles, tolerances and material data. Ingenuity owns the working device catalogue, geometry checks, port compatibility, topology and solvers. Artisan owns manufacturing steps. Quartermaster owns custody and individual history. A compatible interface can be used by multiple devices without copying the component.

## Minimum interface vocabulary

| Part | Describe and test |
| --- | --- |
| Bolt, nut, threaded hole | Thread system, profile, major diameter, pitch or threads per inch, handedness, fit, engagement, head clearance and strength grade |
| Shaft, key and hub | Diameter, tolerance, length, axis, keyway or spline, engagement, shoulder, surface and torque transfer |
| Bearing | Bore, outside diameter, width, shaft and housing fits, alignment, speed, load direction, rating and condition |
| Spur and other gears | Module or declared pitch system, tooth count, pressure angle, profile, helix where applicable, face width, bore, centre distance and backlash |
| Pulleys, sheaves and belts | Pitch or working diameter, groove, profile, width, alignment, wrap, bend limits, tension and compatible line |
| Chain and sprocket | Pitch, roller, inner width, engagement, alignment and working load |
| Spring | Type, rate or curve, preload, free length, travel, end fittings, stored energy and limits |
| Pipe, hose and fitting | Nominal system, actual bore, wall, end profile, seal, fluid compatibility, pressure and flow direction |
| Rope, cable and termination | Construction, diameter, stretch, bend radius, end treatment, working limit and distinct breaking load |
| Hinge and mount | Axis and handedness, hole pattern, swept volume, stops, travel, supported load and surrounding structure |
| Wire | Conductive cross-section, material, stranding, insulation, temperature model, length, resistance and termination |
| Connector and port | Mating geometry, retention, keying, domains, pinout, polarity, quantity, signal range and applicable ratings |

A catalogue designation stays attached to a part in every language. Displaying a metric thread in inches cannot make it mate with the nearest inch thread. A nominal pipe size is a standard designation. An AWG designation selects a defined conductor series. Neither is a free numerical conversion of outside diameter.

### Fit is a sequence

1. Identify the actual instance, free interface and compatible standard revisions.
2. Check geometry, orientation, engagement and clearances across motion. Use actual dimensions where known. For uncertain dimensions compare tolerance intervals. Report *measure first* if only some realizations fit.
3. Evaluate material pairing, wear, load direction, speed, temperature, operating range and safety margin for the selected world rules. Separate **fits**, **works under this load** and **unknown rating**.
4. Preview without reserving or consuming parts. Show the first actionable reason, such as “correct bore, housing too narrow.” Offer a compatible part, machining, an adapter or a different mount when supported.
5. On confirmation revalidate world, permissions, revisions, stock and topology. Commit placement, ownership and graph together. Refuse stale actions without a ghost part, duplicated stock or partial connection.

A nominal 20 mm shaft may run through a compatible bearing and drive a keyed pulley in a winch, gearbox or waterwheel. It cannot transmit torque through an unrestrained loose bore merely because their labels match. Let a player cut it shorter, record the kerf and offcut, and use the remaining stock elsewhere.

## Composition and repair

A finished axe references a hickory handle, carbon steel head, oak wedge, leather grip and oil finish. Record component identity where detachable, quantity and origin for consumed materials, and each placement in a common local frame. A replacement handle retires that attachment and returns the old handle or its actual salvage. The axe keeps its history. Refining the head into new stock creates a transformation record.

For homogeneous, non-overlapping components at a common reference state, use **m = Σ ρᵢVᵢ**. Prefer measured component masses where authoritative. Compute **r₍CM₎ = Σ mᵢrᵢ / Σ mᵢ** in one coordinate frame for positive total mass. Include fasteners, liquids, coatings and water once. Exclude voids and removed stock. Never count both children and their assembly total. Recompute the mass distribution and applicable inertia after a swap.

Follow timber from tree to log, board, gear, worn gear, recovered piece, kindling and ash. Preserve rejected defects, chips, sawdust and unusable losses. Account for moisture separately. Combustion exchanges matter and heat with the environment. Respect contiguous sailcloth, seam allowances, winding length and permitted rope joins. A reversible installation and an irreversible cut require different receipts.

## Four decisions the player should feel

| Experiment | Change one thing | Expected observation |
| --- | --- | --- |
| Daysailer | Compare matched cedar and oak hull parts, spruce or aluminium spars, steel ballast and bronze fittings | Show mass and centre changes, then let Driftwood solve displacement, trim, draft, stability, acceleration and handling in the same conditions. A heavier part low down and one aloft have different effects. |
| Workshop supply | Change conductor length, cross-section, material or supply arrangement | For a uniform conductor at the stated temperature, R = ρL/A using the full current path. Show voltage drop IR and loss I²R at the solved current. Feed losses into heat once. Compare higher transmission voltage only with a compatible source, conversion losses and load. |
| Footbridge | Change section, span, grain, connections, aging or wagon load | Compare deflection, reactions and remaining margin. A plausible-looking bridge can have a weak connection. Show the weak point before optional overload consequences. |
| Kestrel wing | Change spar section, fabric layup, permeability, line tension or hinge limits | Compare mass, deployment force, flex, fabric tension on a gust and recovery. Kestrel supplies actual air loads and clearance. Animate the solved state. |

Use the same part in at least two consumers before claiming universal compatibility. These are game experiments. Real hardware certification is outside their scope.
