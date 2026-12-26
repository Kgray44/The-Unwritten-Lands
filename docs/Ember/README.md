# Project Ember · Heat, combustion and thermal engineering

**Design · 22 December 2026 · EM01–EM06** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

Build two cabins with the same footprint and fireplace. Give each the same dry fuel on a cold evening. Improve one roof, insulate the walls and replace its single-pane windows. The occupants should feel the difference and the owner should be able to measure where the heat went.

## Fire rules

**Start with contained Decorative fire.** Offer Controlled as the second everyday choice. Both preserve a peaceful cottage. Spread and structural damage require deliberate settings. Show whether a change affects an existing flame, unattended regions and shared buildings before applying it.

| Mode | What fire can affect |
| --- | --- |
| Decorative | Intended sources, visible flames, warmth and supported cooking. Nearby curtains and homes stay safe. |
| Controlled | Explicitly designated combustible targets, approved appliances and fuel. Preview exposed targets. |
| Realistic | Eligible materials under local heat, moisture, shelter, wind and world damage permissions |
| Extreme | Optional structural consequences, embers and landscape-scale spread with bounded regional propagation |

Provide one-action ignition, tending, extinguishing and fuel feedback. At greater depth expose temperatures, draw, heat paths and instrument readings. A decorative flame without modeled fuel cannot power a furnace or produce unlimited mechanical work. Distinguish visual ambience from a metered heat source. Allow useful heat under safe containment without enabling wildfire. Offer a test world and [Continuum](../Continuum/README.md) snapshot before enabling destructive modes.

## The thermal model

Use [standard material properties](../Keystone/README.md) with instance mass, contact area, moisture, surface and construction geometry. Store energy or an equivalent unambiguous state, phase fractions, fuel, operating state and timestamp. Derive temperature using the active material range. For a single phase with approximately constant heat capacity, **Q = m cₚ ΔT**. A 2 kg test mass with cₚ = 500 J/(kg·K) needs 10,000 J for a 10 K rise before losses. At 100 W of net heating that takes 100 physical seconds. A nail warms faster than a block receiving the same net power.

| Exchange | Game approximation | Accounting check |
| --- | --- | --- |
| Conduction | Conductance times temperature difference through a contact or wall | Equal loss and gain across the pair |
| Convection | Air or water motion changes surface exchange, open windows change air replacement | No second draft applied to the same flow |
| Radiation | Exposure, area, emissivity and absolute temperature, with shielding | A wall can block direct warmth |
| Combustion | Available fuel, moisture, air and appliance limits bound useful heat | Record fuel spent, exhaust, stored and rejected heat |
| Phase change | Allocate latent energy to melting, freezing and evaporation | Preserve remaining liquid, ice and transported vapour |
| Expansion | Use temperature-dependent length or fit only at meaningful tolerances | Avoid destabilizing sleeping scenery |

Use Kelvin for absolute thermal calculations, SI energy and power and one declared physical interval. When gameplay accelerates a process, scale the entire modeled exchange consistently. Bound steps or solve coupled temperatures implicitly to prevent overshoot. Use far-field room and device aggregates validated against detailed cooling curves. Split at ignition, fuel depletion, freeze, overflow and thermostat events. Persist unresolved work during interruptions.

## A cabin as an instrument

Use [Architect’s room test](../Architect/Services.md) to compare a sheltered porch, closed room and greenhouse. A section view changes no heat flow. Recompute the affected boundary after a real shutter, glazing or chimney edit.

Represent connected rooms with effective heat capacity, envelope conductance, glazing, openings, ventilation, stored warmth and an outdoor boundary from [environment](../15-ENVIRONMENTAL-SIMULATION.md). Roof, floor, walls, insulation and drafts contribute separately. A chimney routes exhaust and buoyant airflow. A hearth warms nearby surfaces before the far corner. Moving a wet coat changes its exposure. A player should see a warmer room, drying cloth and reduced fuel demand without a compulsory maintenance routine.

Compare the reference cabin against one change at a time. Log inside and outside temperature, useful heat, fuel, window state, time to comfort and overnight cooling. Avoid double counting solar input through glazing. A greenhouse and a conservatory use the same envelope as a cabin with different properties.

## A workshop as an instrument

[Physical engineering](../45-PHYSICAL-ENGINEERING.md) supplies power and fluid networks. Heat a pot, dry clothing, process stock in a furnace or warm a greenhouse. A loaded motor rejects its losses as heat. A radiator transfers heat to its surroundings. Refrigeration removes heat from one region and rejects it plus consumed work elsewhere. Steam machinery draws from admitted water and heat, produces bounded shaft work and accounts for condensate and exhaust. A frozen exposed line depends on actual water and temperature. Report unmodeled boundaries and disable unsupported output.

Under optional spreading fire, preheat eligible neighbours, consume bounded fuel and re-evaluate wetting, shelter and wind. Deduplicate cross-border ignitions. The host applies damage policy before modifying a structure. Respect protected offline intervals, allow extinguishing and restoration, and preserve a safe exit. Reduced effects and light sensitivity settings must not change thermal outcomes.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| EM01 | Heat bench | Reproduce the 10 kJ case, two connected masses and a cool-down with a recorded energy residual. |
| EM02 | Contained fire | Light a candle beside a curtain, cook, warm a coat and extinguish. Check the four permission profiles. |
| EM03 | Cabin comparison | Change glazing, insulation and an open door separately under the same weather. |
| EM04 | Phase and devices | Freeze and thaw a known volume. Compare motor loss, radiator, refrigeration and a bounded steam load. |
| EM05 | Spread boundaries | Test a wet break, unloaded border, protected home and offline return in a disposable copy. |
| EM06 | Long operation | Compare a detailed and distant furnace through fuel exhaustion, saving, sleep and reconnect. |

## Smoke at the roofline

Use local flow at the plume and ember. A smoke trail can curl around an eave without granting a thermal to the aircraft above. Fuel, heat, ignition and spread permissions remain with Ember. Verify the same outcome with smoke rendering reduced.

[Living Air · world responses](../Weatherglass/Living-Air/Consumers.md)
