# What is the air doing here?

[Living Air](README.md) · [Local flow](Flow.md) · [Runtime](Runtime.md) · [World responses](Consumers.md)

**Owner contract.** Field names describe meaning. Reuse the existing types and units at integration boundaries. Core approves the native interface. No class, save version or replication change is implied by this document alone.

## One coherent query

1. The authority resolves world and generation, accepted simulation tick and seconds, clock epoch, atmosphere model version, weather and rule revisions, and the terrain, canopy and structure revisions needed for this tile. Use stable identities across rebases.
2. Supply a finite world position in metres with the frame and vertical datum. Convert Unreal centimetres once. Use the physical wing, sensor, crown or sail location, independent of camera, animation detail and rendering. Batch nearby points against one snapshot. A moving sample carries its accepted point velocity separately.
3. Resolve local land or water support, height above it, surface normal, broad gradient, canopy, shelter, incoming fetch and heating. A datum height is not ground clearance. A bridge deck for collision and the terrain supporting a thermal can differ. Identify each surface and time.
4. Sample the prevailing air, exposure, terrain deflection, convection, traveling gust and wake contributions using the same weather phase. Return the composed velocity and an identity that can reproduce it. Diagnostic layers explain that total. Never sum them onto the returned velocity a second time.
5. Give consumers read-only values and per-channel validity. Consumers return accepted forces, observations or cosmetic response to their own systems. A second reader cannot advance a gust, consume a thermal or register work.

| Channel | Convention | Required interpretation |
| --- | --- | --- |
| Identity | World, generation, field version, source revisions, simulation tick, sample position and age | Same point and time in an accepted revision yield equivalent values independent of query order. Include the requested and effective time if interpolated. |
| Velocity | World XYZ, m/s **toward** motion, +X north, +Y east, +Z up in the parent frame | Preserve the horizontal API. Distinguish upstream reference wind from the resolved local vector. Use a named adapter for existing XY readers. |
| Exposure and gust | Exposure 0–1, normalized gust envelope 0–1, resolved perturbation in m/s | Name the reference height and direction. The envelope is not a speed. Identify whether upstream forcing already includes the gust. |
| Layer diagnostics | Ridge, thermal, channel, wake and turbulent contributions in m/s | Record raw, limited and composed values including any clamp residual. Mark approximations and unavailable layers. |
| Thermodynamics | Local static pressure Pa, temperature °C at boundary, relative humidity fraction 0–1, density kg/m³ | Distinguish station pressure from sea-level reduction. Use Kelvin internally for gas relations. Mark measured, modeled or fallback provenance. |
| Moisture and light | Wetness and cloud attenuation fractions, accepted heating proxy and its interval | Surface wetness, rain rate, humidity and solar input are distinct. Rendered brightness never supplies heat. |
| Confidence and coverage | Availability per channel, source time, expiry, supported height, degraded reason | A valid exact zero, missing layer, stale observation and absent world have different outcomes. Keep solver diagnostics out of ordinary discovery. |

## Coordinate checks

Store vectors in the shared world frame. Rotate island-local normals and gradients to that frame before taking a dot product. Shift origins consistently across tiles. Compare a rotated copy of the same slope. Convert wind bearings to **from** only when presenting a vane or weather report, using chart north. A calm vane has no reliable direction.

A wing moving east at 12 m/s with a 4 m/s eastward wind travels through air at 8 m/s east. Its relative airflow arrives from the east. A stationary vane sees air moving east and reports wind from the west. A moving sail samples the local velocity minus the velocity of its pressure point, including rotation. By convention the flight solver takes the opposite vector, velocity of the body through the air. A sign conversion belongs at the named boundary.

## Failure is part of the interface

| Condition | Required behavior |
| --- | --- |
| True calm | Return valid zero horizontal wind. A separate heated thermal can still rise. For the still-air test disable all forcing and let residual motion settle. |
| No vertical layer in an older world | Preserve accepted XY, supply zero vertical through the compatibility path and label the layer unavailable. No invented evidence of calm or lift. |
| Missing thermodynamics | Use the configured reference density if the rig supports it. Mark it as a fallback. Instruments cannot report that constant as a measurement. |
| Briefly missing optional tile | Use bounded, same-world continuity within the declared age limit. Blend to the supported lower-detail field, expose degradation and stop extrapolating expired gusts. |
| Cross-world, stale generation, invalid units or nonfinite result | Reject the invalid data before physics. Keep the last valid movement state under its owner. Never carry wind across worlds, grant lift, write a new recovery point or fold solely for missing optional air. |
| Missing physical support or collision coverage | Escalate to the existing movement and streaming safety path. Air availability cannot certify a landing surface. |

Set age limits, blend times, continuity tolerances and maximum batch size per model revision before comparisons. Test conflicting timestamps, duplicate source IDs, missing neighbours and invalid density. Neither a client nor a sensor may supply its own authoritative velocity.

## Migration checkpoint

Trace [island sampling](../../../Source/UnwrittenLands/ExplorerSample.cpp), [wind fronts](../../../Source/UnwrittenLands/WindFront.cpp) and the existing [environment contract](../../15-ENVIRONMENTAL-SIMULATION.md) before switching any reader. Identify each legacy multiplication by shelter or gust. Compare shadow reads first, then switch one path and retire its duplicate modifier. Keep a horizontal-only replay available. No recursive terrain → weather → terrain query. Supply physical geometry and surface facts upstream without querying the full atmosphere again.
