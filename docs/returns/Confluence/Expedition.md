## Expedition adapter trials · 18 December 2026

These headers are proposed native interfaces on the integration branch. They have no effect on world state until called. All users must retain authority and existing clock and identity checks. Do not substitute an isolated hydraulic fixture for the island.

### Driftwood

Use `Hydrology/HullV1.h` on the game thread. Supply the expected WorldId and a bounded group of vertical columns, first four hull points and a separate blade observation. Bottoms use Unreal world centimetres and heights use metres. The adapter rejects a changed world, mixed time, missing geometry, invalid input or more than sixteen samples. A dry contact has a valid signed bed clearance, zero displacement and no submerged centroid. Wet overlap is the intersection of column and water, clipped at both bed and free surface. Weight by disjoint plan areas once, in square metres. Penetration must be resolved by collision. Particle motion remains distinct from net transport.

### Ingenuity

`Hydrology/PortV1.h` provides passive exchange for **two finite vented rectangular reservoirs**. A single authority orders each edge once per step and provides distinct IDs, a common world and floor datum, storage revisions, area in square metres, requested signed discharge, absolute limit, loss head and conversion efficiency. Positive flows from A to B. Reject invalid, stale, nonfinite and mixed requests. No flow at balance or against head. A rejected request is unset. An accepted no-op returns zero and does not change either revision.

For a step of at most one second, bound the transfer by the requested and rated volumes, available source, receiver space and the volume that equalizes the two levels after losses. Round down to whole microlitres. Keep fractions at source. Each capacity is at most 2^52 microlitres. Credit and debit exactly the same integer. Compute recoverable work from the **average** net head over the accepted volume, with water weight 9806.65 N/m³ and the supplied efficiency. Apply the receipt once to the matching device. This model supplies no pumps, pipe pressure, river withdrawals or water momentum exchange. Stored water and device energy need a common save and transaction boundary before ordinary play.

### Passage and identity

Use `Expedition/Geography.h` for stable observed features. Channel and outlet use distinct families with key zero in a single-channel recipe. The Landscape owner assigns reef keys. Require matching WorldId and compatible recipe, revision and digest before resolving an ID. Never advertise unobserved sites to the Journal.

`Expedition/ReefSweep.h` accepts a segment and conservative axis-aligned half extents in **unscaled reef-local decimetres**. First remove the site transform, then convert centimetres to decimetres. Enclose the entire turning motion including occupants and paddles. Transform the hit normal back using rotation. Check every candidate site in stable order. Treat invalid input as unknown. A time-zero hit reports a nearest face of a single prism. Recheck all overlaps before releasing motion. No automatic depenetration, site replication or draft test is supplied. Continue using the bed and water contacts. Do not enable collisionless scenery on a navigable passage.

### Reproduction

- Run Unreal automation `Genesis.Confluence` for identity isolation, wetted columns, finite energy, replay and reverse flow. Add `-HullSurvey` to the editor Ford route to exercise six wet observations and one dry bank. Require seven EXPEDITION_COLUMNS passes. This is a diagnostic footprint, not a paddled craft.
- Compile `Tests/Confluence/ReefSweep.cpp` as C++20 with Source/UnwrittenLands on the include path. The synthetic fixture uses three prisms. A separate local comparison uses Landscape’s actual seven arch and two stack prisms. Both need owner-visible physical and multiplayer checks before promotion.

### Joint clearance check after 097

The follow-up at 158501e4 adds `ReefPassage.h`. The caller validates the authority's world, generator version, revision, digest and approved nonempty site set. Pass island-relative keel endpoints in centimetres, signed travel in yaw degrees, and the occupied half-length, half-beam, depth and height. Enclose heel, pitch, oars and all occupants. The helper bounds horizontal extents over the complete yaw interval. It returns an island-space normal, a conservative contact fraction, initial penetration in centimetres and the site key. A long turn can stop early because the entire interval uses one bounding envelope. Subdivide curved travel and include the deviation from the chord. Never clear a grounded craft on the strength of a lateral sweep.

Compile `Tests/Confluence/Paired/PassageCheck.cpp` as C++20 with the Expedition directory and the isolated Landscape directory on the include path. Use the actual paired ReefClearance.h (SHA256 257817e559685d1bd59638aa4f16cc68062b76fdb7c3565bcc55841f492a3c91). The MSVC run passed 2,190 transformed cases including pier, centreline, half-turn and stack checks and 1,203,000 sampled support bounds. This dependency is supplied by the Landscape branch. No placement or vessel is enabled by the header.

### Curved keel travel after the 098 freeze

Set Passage.PathErrorCm to the bound on horizontal deviation from linear travel at the same instant. Defaults to zero for straight constant-speed travel. For circular motion at constant angular speed use ArcErrorCm(start, end, signed path degrees), independently of the yaw change. Split arcs larger than 180 degrees. For varying current or paddling use AccelerationErrorCm(maximum planar acceleration in cm/s², duration in seconds) over a smooth step. Split at impacts and discontinuities. Neither helper infers acceleration from a velocity sample. Invalid negative results must pass through unchanged to reject the sweep. Bound heave in BelowCm and AboveCm separately.

Linear interpolation error is bounded by acceleration times duration squared divided by eight. This covers timing differences along the chord as well as perpendicular displacement. Inflation can report contact early. Subdivide for tighter clearance.

PASS MSVC /std:c++20 /W4 /WX with the pinned Landscape geometry. 9,009 equal-time samples in both directions, including shallow turns and semicircles. The port-side prism at keel height 50 cm extends to −260 cm. A 90 cm occupied half-beam clears with 150 cm of deviation, touches at 170 cm and overlaps at 180 cm. The unpadded endpoint chord alone clears. The earlier transform and rotation fixtures still pass. Pending in-game boat, seabed and replicated site tests. No offshore obstacle is activated by this change.
