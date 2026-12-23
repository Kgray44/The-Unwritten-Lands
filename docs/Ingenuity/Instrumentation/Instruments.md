# Instruments and measurements

[Instrumentation and Control](README.md) · [Signals](Signals-and-Control.md) · [Observatory](Observatory.md)

## One measurement from source to hand

A thermometer under an eave reports conditions at its bulb. The player reading it indoors does not move the bulb. A journal remembers where it was when the observation was made, even if someone later moves the instrument.

1. Resolve world, installation, component, sensing element, attachment and reference frame at capture time. Use a footprint for an opening, path or area sensor. For a moving instrument use the sensing point's velocity, including rotation.
2. Request the correct physical quantity at that location and interval. Validate availability, time and reference. A buried rain gauge or a detached shaft pickup should explain the obstruction or lost contact.
3. Apply real transduction effects supported by the part, such as thermal lag, shielding, bias, vane inertia or minimum starting torque. When the sensing element is already physically simulated, reuse its response once.
4. Apply calibration, quantization, bounded repeatable noise and range checks in the order declared by the instrument. Mark saturation. Persist calibration and response state. Two displays reading one sensor share the same sample.
5. Publish a typed observation. The dial may damp its needle further. Controller, chart and receiver must identify the input and their own processing. A smoothed display cannot erase a trip already registered by its controller.

### Minimum shared records

| Record | Required information |
| --- | --- |
| Quantity definition | Stable ID and version, physical dimension, scalar/vector/event/counter, canonical unit, display conversions, sign, datum or frame, valid range and aggregation method |
| Part definition | Geometry, sensing location, power or mechanical demand, accuracy, resolution, response time, sample period, noise model, calibration method, operating range, ingress protection, compatible ports |
| Installed instance | World and component IDs, mount, orientation, site revision, calibration and settings revision, energy state, permissions, topology revision and service history |
| Observation | Channel and source IDs, sequence and reset epoch, capture time/window, location, unit, frame, measured value when present, status, uncertainty, expiry and processing provenance |
| Reception | Original observation ID, arrival time, receiver, path or last hop, delivery health and age. Retain capture time across relays. |
| Record or action | Input observation IDs, calculation and version, time, result, decision and actuator acknowledgment when applicable |

Separate **measurement health** (valid, warming, obstructed, saturated, floating, invalid, unavailable), **transport** (connected, disconnected, delayed, stale), and **power** (passive, powered, brownout, unpowered). Preserve original status and a bounded last-good value with timestamp. A stale 0 m/s reading is not permission to restart a rotor. Missing channels are absent, never fabricated. A frozen needle can look convincing, so inspection also reports age and supply.

## Catalogue

Each row is a design target. Enable a part only when its source or a clearly labeled estimate exists. Unsupported quantities remain unavailable. Provide unit conversion at the display boundary and preserve source precision. Do not invent precise values from an artistic effect.

### Air, light and precipitation

| Instrument | Output | What changes the reading |
| --- | --- | --- |
| Liquid thermometer, resistance probe, radiation shield | Air temperature °C or °F | Sun-warmed housing, ventilation, nearby roof, thermal inertia |
| Hygrometer and wetness strip | RH %, surface wetness or wet contact | Air saturation and leaf water use separate channels |
| Aneroid barometer and barograph | Station hPa or inHg, tendency over time | Elevation and aperture pressure. Label any reduced reference separately. |
| Cup or propeller anemometer | m/s, knots, km/h or mph, peak gust | Rotor height, obstruction, starting friction and averaging interval |
| Vane and windsock | Wind from degrees or compass sector | North alignment, inertia, mast motion and calm validity |
| Pyranometer and light meter | Irradiance W/m² and illuminance lux | Tilt, canopy shade and spectral response. Lux and W/m² need separate sources. |
| Collector, tipping bucket and rain switch | Total mm or inches, rate mm/h, wet contact | Catchment area, tilt, blocked funnel, overflow and drop timing |
| Visibility meter and cloud observer | Path visibility m or km, sky fraction | Smoke, mist, obscuration and available sky model |
| Lightning detector | Event time, count and approximate distance | Supported discharge events, range and uncertainty |
| Snow stake, depth probe and load plate | Depth cm, load N or pressure Pa | Drifts, density, roof support and thaw |
| Airborne particle sampler | Count or mass per volume | Modeled concentration and sampled volume. Never count rendered sprites. |
| Evaporation pan and dew collector | Change in depth or collected amount | Exposed area, rain input, overflow, evaporation and temperature |

### Water, soil and structures

| Instrument | Output | Required reference |
| --- | --- | --- |
| Staff gauge, float, level transmitter and switch | Stage m or contact | Fixed survey datum, direction and switch thresholds |
| Current meter and inline flow meter | Velocity vector m/s or volume rate m³/s, L/s | Position and orientation, signed section flow or accepted pipe transfer |
| Pressure tap and differential transmitter | Absolute, gauge or differential Pa | Identified ports, reference and elevation |
| Water temperature, salinity and turbidity probes | °C, declared salinity scale, calibrated clarity | Actual immersion, water body and supported fluid properties |
| Wave buoy and depth sounder | Height, period, direction, distance below transducer | Platform motion, bottom return, averaging window and local water level |
| Soil probe, surface thermometer and frost detector | Water content by volume, °C and frost state | Actual depth, thermal state, material and moisture |
| Ice thickness probe | Thickness at contact | Local ice model, gaps and invalid returns. A point observation says nothing about the whole lake. |
| Load cell, strain gauge and wind plate | Force N, strain, directional load N | Attachment, rated axis, geometry, preload and tare |
| Vibration pickup and accelerometer | Acceleration m/s², frequency Hz | Mount, bandwidth, gravity convention and time base |
| Gyroscope and inclinometer | Angular rate and angle | Body frame, reference axes, drift and calibration |

### Beyond the weather station

| Device | Example use |
| --- | --- |
| Shaft tachometer and torque pickup | Compare a loaded and unloaded gearbox using signed angular velocity and torque at the same shaft. |
| Belt speed, travel encoder and limit switch | Detect a slipping drive, stopped lift or gate that never reached its end stop. |
| Cable tension cell and drum encoder | Compare line load and paid-out length. A changing drum radius alters inferred length per turn. |
| Voltmeter, ammeter and power meter | Reference actual terminals and branch. Distinguish a floating point, reversed probes and an open path. |
| Temperature probe, thermostat and pressure switch | Regulate a greenhouse, furnace, hydraulic circuit or bearing from the owning thermal or fluid model. |
| Fuel, storage and battery monitors | Show actual remaining volume, energy or estimated state of charge with source and confidence. |

## Numerical checks for implementers

- **Lag.** For a first-order sensor use `y += (x - y) × (1 - exp(-Δt/τ))` for positive time constant τ. At one τ a step from 0 to 10 reads about 6.32. Use an explicit instantaneous mode for zero τ. Reject negative or nonfinite parameters. Preserve fractional sampling time through variable frame rates.
- **Accuracy and resolution.** A display stepping by 0.1 °C can still be wrong by 0.5 °C. Show those specifications separately. Ambient readings need no routine manual calibration. Optional zero, span, tare and reference comparisons change the device, never the world.
- **Wind.** World components point toward motion. Derive the meteorological direction from the opposite horizontal vector clockwise from north. A vector toward east reads *from west, 270°*. Average components, so equal 359° and 1° readings give north. Below a declared calm threshold mark direction indeterminate. A mechanical vane may remain at its last angle.
- **Rain.** An ideal collector with 0.01 m² opening receives 10 mL per mm. A 2 mL bucket gives 0.2 mm per tip. A 1.1 mm input yields five tips and 1 mL remaining. Retain residual water across reload. Tip counts give interval totals, while rate needs elapsed time. A wet switch has no such precision.
- **Derived measurements.** A shaft carrying 10 N·m at 60 rpm transmits about 62.8 W in the positive drive direction. Compare signed `P = τω` with load and loss ledgers. A voltage measurement alone cannot supply current or prove power delivery.

## Player experiment

Install two identical thermometers together in a ventilated shield. Move one beside a sunlit metal roof. Show the divergence and recovery after shade returns. Swap instruments to separate a placement effect from calibration bias. Keep time, placement change and quality visible in the trace. Repeat with two wind meters at crown and ground height. No forced maintenance or hidden permanent penalty for experimenting.

## An airborne receiver

Capture the moving point and reference frame. Provide a climb indication with a dead band, mute and visual alternative. Compare energy-compensated climb with a pull-up and a drifting core. Mark estimates and suppress them outside calibration. Ambient vertical flow is a separate quantity from aircraft climb.

[Living Air · soaring and instruments](../../Weatherglass/Living-Air/Soaring.md)
