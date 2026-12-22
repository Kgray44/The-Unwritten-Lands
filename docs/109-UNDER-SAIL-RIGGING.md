# 109 · The working rig

[Under Sail](106-DRIFTWOOD-II.md) · [Engineering](45-PHYSICAL-ENGINEERING.md) · [Shared line contract](63-TETHER-ROPE.md)

## Give the boat a working stock rig

Start with a complete, usable boat. The sailmaker's drawing doubles as an optional parts view. Touch a block to see which line passes through it, where the load ends and how far it can move. Changes preview on the actual boat. Show compatible attachment points and the consequence of the edit. Cancel restores the previous working arrangement. Supply a **Restore stock rig** action at the berth.

| Part | Physical effect | Readable consequence |
|---|---|---|
| Main halyard and reef points | Constrain head height and active area, move the working tack and clew | Reefed cloth gathers at the boom and center of effort drops |
| Mainsheet and traveler | Limit boom travel and control sheet lead | Boom angle, leech tension and helm change together |
| Vang | Restrains boom rise as the main eases | Upper leech opens less with more vang tension |
| Outhaul | Changes lower chord tension and fullness | Lower panels flatten under tension |
| Cunningham | Changes luff tension and draft position | Luff wrinkles and draft stripe move |
| Jib sheets and fairleads | Pull the clew from either side, change foot and leech tension | Working sheet straightens, lazy sheet falls slack |
| Standing rigging | Carries mast reactions to deck and hull | Supported mast, credible fittings and load paths |
| Centerboard pennant | Changes pivot angle and immersed profile | Draft changes and leeway increases with reduced area |
| Cleat, drum and blocks | Hold, redirect and trade pull for travel | Rope pays out, hardware rotates and hands travel the right distance |

For the first crossing, expose main, jib, board and helm. Keep other fittings fixed with physically meaningful settings. Advertise a working adjustment only after changing it changes the corresponding load or shape. A locked stock mast is acceptable before standing-rig flex is modeled.

## Sheet length matters

A free boom pivots about the gooseneck. Solve its inertia, aerodynamic moment, sheet constraint, vang and bounded stops. The mainsheet controls available path length. It cannot push. In slack conditions tension falls to zero. The jib has an independently moving clew and two leads, so letting the old sheet run matters during a tack. Permit a deliberately backed sail in manual control.

Use the existing Ingenuity span, payout, contact, reeving and tension implementation when a line is active. A stock rig may initially use a bounded geometric travel constraint with a visibly identified approximation. Do not build another rope integrator. Upgrade a constraint by replacing its endpoint loads, never by layering a second force over it.

**Accounting rule.** For a single assembled vessel, sail pressure is external. Internal reactions between mast, boom, sheet and deck sum within the assembly. Either resolve separate bodies and transmit their reactions to the hull or apply equivalent external forces and moments to a single body. Do not do both. A painter tied to shore is an external constraint. For a tow between two free boats apply opposite endpoint loads to the correct bodies.

## First refit experiment

At the same berth compare a direct lead, a two-part purchase and a four-part purchase under a controlled 800 N load parallel to the supporting falls. This fixture isolates tackle, excluding boom lever geometry.

| Ideal supporting parts | Pull | Line hauled for 1 m travel | Input work |
|---|---:|---:|---:|
| 1 | 800 N | 1 m | 800 J |
| 2 | 400 N | 2 m | 800 J |
| 4 | 200 N | 4 m | 800 J |
| 6 | 133.33 N | 6 m | ≈800 J |
| 8 | 100 N | 8 m | 800 J |

Then add lead angles, moving mass, rope stretch, friction, cleat holding limits and finite haul speed. Measure the actual purchase from path-length change. More mechanical advantage should make a steady load easier to hold and a fast trim take more line. Record applied work, stored elastic energy, useful output and dissipation. Reject free line creation, compressive tension and energy gained through rerouting.

The next comparison exchanges rope material, block friction or winch gearing individually. A larger drum takes up more length per revolution and needs more torque for the same line pull. Present results as illustrated workshop notes. Preserve part IDs, material, topology, unstretched lengths, reef and cleat state. A missing part invalidates the affected operation with an offered repair, never the entire world.

## Cloth and line rendering

1. Build original panel geometry with luff, foot, leech, seams, battens, reef bands, clew patches, telltales and draft stripes. Keep attachment points coincident with the working rig across detail levels.
2. Drive the broad surface from the same deployed geometry, curvature, twist and pressure state used by [aerodynamics](108-UNDER-SAIL-DYNAMICS.md). Use lightweight local cloth or procedural residuals for wrinkles, loose edges and flutter. A rendering update cannot supply a second aerodynamic force.
3. At low pressure let gravity and line constraints dominate. Under load develop a smooth belly with tension radiating from corners. In a tack let the old shape soften, cross and fill on the new side. Avoid snapping a mirrored mesh through the mast or crew.
4. Bind telltales to local surface flow on each side. The masthead pennant samples apparent wind at height. A shore flag samples local ground-relative air. These directions can disagree for good physical reasons.
5. Derive line sag from available slack, cleat position and tension. Match sheave rotation to paid length. Preserve hand contact while hauling. Blend to a simpler curve at distance without shifting endpoints or affecting the simulation.

Check the sail from below against the sun, from the windward rail during a gust, in a photograph from shore and from a second client mid-tack. Hold one view with assistance off and ease the line. The sail, sound, load and boat must change together. Record any decorative approximation explicitly.
