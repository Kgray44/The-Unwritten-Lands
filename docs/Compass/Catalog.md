# Compass · Settings catalog

[Compass](README.md) · [Definition requirements](Architecture.md) · [Domain handoff](Integration.md)

This is the target inventory. A named feature earns a usable control only when its owner has a working path, complete help and readback evidence. Keep unavailable proposals in design. Explain an installed feature's temporary restrictions in place. Index a control under several relevant search terms but bind every route to one ID.

## Top-level destinations

| Section | Controls and ownership |
| --- | --- |
| Display | Device and monitor, window mode, resolution, aspect and scaling, refresh rate, sync, SDR brightness, HDR choice, calibration, paper white, black level and highlight peak per display. |
| Graphics | Overall quality and individual textures, geometry, distance, vegetation density and detail, particles, shadows, reflections, water, clouds, fog, sky, sunlight shafts, GI, hardware ray tracing, traced sun and fog shadows. Include motion blur, temporal filtering, upscaling, render scale, sharpening, depth of field, exposure and adaptation. Local foliage controls cannot remove shared obstacles. |
| Performance | Foreground and background frame caps, latency and frame generation options, dynamic resolution range, streaming and memory budgets, optimization, local simulation presentation, benchmark, live counters and protected quality targets. |
| Audio | Master, environment, weather, wildlife, machinery, effects, interface, music, instrument and voice mix where present. Device layout, spatial sound, acoustic detail, dynamic range, adaptive score, intro music and playback cues. Recording requires separate consent. |
| Controls | Keyboard, mouse, gamepad, HOTAS and supported devices. Context bindings, secondary bindings, conflicts, inversion, sensitivity by axis, dead zones, curves, vibration, hold or toggle and recovery actions. |
| Camera | First and third person, FOV, follow distance and shoulder, free look, bob, shake, smoothing, horizon, automatic return, flight and vessel cameras, photography lens defaults, overlays and capture preferences. |
| Interface | HUD elements, prompts, compass, map, journal, notifications, text and UI scale, safe areas, contrast, opacity, parchment detail, ink motion, language, regional formats and measurement profiles. |
| Gameplay | Independent category assistance, movement, traversal, interaction, recovery, item handling, crafting and inspection depth. Surface related host rules separately. |
| World Rules | Creation recipe, population, resources, progression, building, supply, damage, recovery and permissions. See [world creation](World-Creation.md). |
| Environment | Calendar, weather, climate, water, ecology and offline advance. Separate shared behavior from local rain effects and audio. |
| Simulation | Mechanical, electrical, thermal, fluid and material models, fidelity and tolerances. Keep the [experimental laws](Physics.md) separate from ordinary assistance. |
| Multiplayer | Hosting, invitations, discovery, player limit, join rules, roles, permissions, publication, synchronization status, reconnect and privacy. Keep personal choices personal. |
| Accessibility | Readability, contrast and color alternatives, narration, captions and directional cues, reduced motion or flashing, simplified gestures, remapping, sticky inputs, hold duration, focus and contextual guidance. Keep recovery available in every view. |
| Storage | Save and backup frequency, retention, recovery, migration, world copies, photo storage and format, available space, export and explicit removal review. Never evict a world to meet a budget. |
| Developer | Authorized test controls, frame and simulation diagnostics, weather and time overrides, overlays, sample scenes, experimental tools and export. Respect build and host restrictions. |
| Profiles | Personal and device selection, starter templates, modular preset library, pins, protections, comparison, history, import, export and reset. |

## Activity pages

A shortcut opens the same page from equipment, the chart or the workshop. Separate an individual's help and presentation from shared consequences. Example choices below depend on their owners admitting those mechanics.

| Activity | Personal controls | Shared dependencies and decisions |
| --- | --- | --- |
| Kestrel | Primary deploy and fold action, mouse pitch and roll or keyboard steering, auto-centering initially on, hold last angle when off, smoothing strength, flight camera, automatic deployment, stall and landing assistance, flare cues, persistent altitude, speed, thermal and force instruments | Wind, lift, structural limits, launch assistance, equipment, permitted recovery. Use the same measured air and wing as the solver. |
| Tether | Aim and anchor help, automatic braking, swing help, tension cues, retraction control and rope visualization | Physical anchors, motor and drum, elasticity, overload, release, rope damage and breakage. |
| Sailing and canoe | Assisted sail trim, tacking, bailing, mooring and crew, apparent wind indicators, navigation instruments, helm, paddling and camera | Wind loading, crew access, capsizing, hull, sail and rig failure, ingress, current and cargo. |
| Quartermaster and Artisan | Stacking view, sorting, permitted pickup, nearby storage, equipment selection, specimen and provenance inspection, recipe and operation assistance | Mass, volume, custody, access, stock, process, waste, duration, durability and repair. Hiding origin never erases history. |
| Touchstone, Traverse and Embodiment | Reach hints, highlighting, hand choice, placement aids, interaction timing, hold or toggle, requests, emote wheel, idle frequency, poses and first-person body visibility | Valid reach, collision, occupancy and paired action. Separate mutual, revocable personal permissions for close contact. |
| Meridian, Weatherglass and Keystone | Independent observation or plotting, forecasts, sensor readouts, metric, US customary, UK imperial, nautical, mixed, dual and per-quantity units | Same positions, local weather, observations, dimensions, physical fit and allowed aids. Display conversion never feeds rounded values back into a cut. |
| Cadence and Resonance | Effortless performance through Studio, instruments, playback, acoustic quality and mix | Shared timing and audible actions under session rules. Separate recording and publication permission. |
| Earthworks, Homestead, Causeway and Ingenuity | Brush, snapping, rotation step, alignment, precise entry, blueprint preview, assembly aids and diagnostics | Excavation, spoil, placement rights, resource source, support, forces and failure. |
| Journal, Field Camera and Keepsake | Guidance, discovery hints, private notes, lens, storage, album and sharing prompts | World discovery limits. Explicit per-recipient sharing, no inherited access to another page or original. |

## Five independent controls for a machine

Choose a bearing friction law under Physics, numerical tolerance under shared solver fidelity, auto-align under personal assistance, breakage under world consequences and gear detail under local graphics. Lowering gear detail must leave shaft speed and heat unchanged. A player can automate assembly and keep exact loads. Changing tolerance requires the same validated model limits for everyone.

## Simulation settings by discipline

Each solver publishes supported models and a recommended default. Offer validated accuracy presets before exposing expert tolerance, iteration, time-step or update-budget controls. Document the units, supported operating range, cost and convergence checks for each. A lower local frame rate never selects a different shared model.

| Discipline | Choices to expose when supported | Keep consistent |
| --- | --- | --- |
| Mechanical | Rotational inertia, ratios, gear efficiency, bearing friction, backlash, shaft flexibility, belts and slip, rope stretch and failure, wear, vibration and structural failure | Actual part geometry comes from equipment. A change of model may affect torque, heat and stored energy. |
| Electrical | Voltage and current detail, conductor and contact resistance, resistive loss and heating, motor and generator efficiency, torque-speed curves, battery discharge and degradation, overload, fuses, shorts, induction and circuit resolution | Currents and voltages are solved observations unless an explicit source sets them. A protective trip affects the same circuit and machine. |
| Fluid and flight | Buoyancy, displacement, currents, aerodynamic and hydrodynamic resistance, lift, wave interaction, hydraulic pressure, pipe friction, pumps, wheels, storage and leakage | Level, flow and power use the same fluid and geometry. A glider and a sailboat read the same weather field. |
| Thermal | Conduction, convection, radiation, ambient cooling, material temperature, insulation, combustion, phase changes and thermal expansion | Coordinate heat exchanged with electrical, mechanical and fluid work. |

Explain conservation checks and expose diagnostics for external sources. An idealized model can suppress selected losses. Keep accounting active and mark any deliberate exception. Avoid direct sliders for calculated outcomes such as a specific gear's torque when the correct control is a physical input.
