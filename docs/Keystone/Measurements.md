# Measurements, inspection and world settings

[Keystone](README.md) · [Settings and help](../23-INTEGRATION.md#standing-owner-direction--settings-and-help) · [Handbook](Field-Journal.md) · [Tests](Field-Tests.md)

**Design target.** Open **Settings → Measurements** from the main menu or pause menu. Choose **Metric**, **US customary**, **Imperial (UK)**, **Nautical** or **Mixed**. The preview on the right redraws a ruler, a thermometer, a chart scale and a tank gauge. One Apply updates every supported surface. No reload, host permission or world conversion is needed for a personal preference.

A player can use feet for construction, millimetres for machining, knots at sea, Fahrenheit for the air, AWG for wire and RPM for a lathe. The other player can keep everything metric. They can still cut and install one shaft together.

## Three depths in one settings system

| View | What the player sees |
| --- | --- |
| Quick | Preset, temperature, secondary units, inspection detail, live examples, Apply and Cancel |
| Detailed | Searchable groups for travel, construction, workshop, weather, fluids, electricity and instruments. Override one row, inherit the group again, or save a named mixed profile. |
| Engineering | Precision, fraction resolution, quantity-specific scaling, measurement uncertainty, original instrument units, standard designations, raw SI alongside converted values and optional formula annotations |

Changing depth preserves advanced choices. **Casual / Detailed / Engineering** inspection depth is independently selectable. An engineer can keep a quiet HUD. A casual player can open one precise reading temporarily.

### Presets are starting points

| Preset | Land / speed | Small parts | Mass | Air | Liquid capacity | Boat travel |
| --- | --- | --- | --- | --- | --- | --- |
| Metric | m, km / km/h | mm | g, kg | °C | L | km, km/h |
| US customary | ft, mi / mph | in | oz, lb | °F | US gal | mi, mph |
| Imperial (UK) | ft, mi / mph | in | oz, lb | °C | imp gal | mi, mph |
| Nautical | m, km / km/h | mm | kg | °C | L | nmi, kn |
| Mixed | Inherited base with individual overrides | e.g. mm | e.g. lb | e.g. °F | e.g. L | e.g. nmi, kn |

Proposed first-run default is Metric with a visible choice. Preserve existing explicit preferences on upgrade. Search for “imperial” or “English” should surface both inch-based profiles with a gallon comparison. The UK temperature choice is a convenience and can be changed. Language, number formatting and units are independent. Selecting a different language must not silently change the length of a cut.

### Override catalogue

| Group | Independently selectable quantities and examples |
| --- | --- |
| Travel and maps | Land distance, altitude, depth, contour interval, coordinate readout, boat distance, speed over ground, speed through water, vertical speed and wind speed. m, km, ft, mi, nmi, m/s, km/h, mph, kn, ft/min |
| Construction and crafting | Dimensions, rulers, cut lists, grid labels, terrain volumes, area, thickness, clearances. mm, cm, m, decimal or fractional in, ft plus in, m², ft², m³, ft³, yd³ |
| Stock and cargo | Mass, density, bulk volume, capacity and flow. g, kg, t, oz, lb, kg/m³, lb/ft³, L, mL, US or Imperial gallons, L/s, m³/s, explicitly qualified gallons/min |
| Mechanics | Force, torque, energy, power, angular speed, angular position, frequency, stress and spring rate. N, lbf, N·m, lbf·ft, J, Wh, W, kW, qualified horsepower, rad/s, RPM, degrees, radians, Hz, Pa, MPa, psi, N/mm |
| Weather and water | Air, water and process temperatures, temperature difference, pressure, precipitation depth and rate, humidity, gusts, wind direction, current direction. °C, °F, K, hPa, kPa, bar, psi, inHg, mm, in, %, compass or degrees |
| Electrical and instrumentation | V, A, Ω, W, Wh, prefixes, conductor area in mm², optional AWG series, shaft speed, graph axes, original dial units and sample time. Keep signal range and sensor calibration separate. |

Maintain separate wind and boat overrides. State the direction convention, such as wind **from** and flow **toward**. Distinguish pressure relative to atmosphere from absolute pressure. Label mass and force separately even with custom gravity. Show an explicit coil or wire designation only if known. A nearest gauge suggestion must show the mismatch and require a new physical choice.

## One interaction model

- Each setting has a stable key, scope, effective value, inherited source, choices or bounds, default, search terms, dependency, persistence, owner and reset action. Register these with the common settings system. Wayfinder renders the controls. Avoid a second settings store.
- The side panel states what changes, where it appears, whether it affects other players, known cost, unavailable reason, example before and after, and how to undo it. Use keyboard, mouse and controller, visible focus, text alongside colour and readable spoken unit names.
- Preview changes locally as a draft. Offer **Apply**, **Cancel**, **Reset row**, **Reset group** and **Restore measurement defaults**. Confirm before discarding unsaved edits. Preserve a named custom profile when previewing another preset. Report save failure and keep the prior applied profile. On reopen restore the committed values by stable IDs.
- Resolve per-quantity override before group, preset and default. Show inherited values distinctly. A one-off unit entered into a field affects that entry only. Validate a profile as a whole. Migrate obsolete keys and recover invalid rows visibly without dropping valid overrides.
- Allow primary plus secondary readouts, compact or expanded symbols, automatic or fixed decimals and fractional inch denominators such as 2, 4, 8, 16, 32 and 64. Never show more measurement certainty than the source supports. Show an approximation mark or interval when rounding can hide a mismatch.
- Carry preferences through HUD, inspection, stock, recipes, rulers, blueprints, graphs, workshop, weather station, cargo, boat, map, Field Journal, help and shared previews. Keep a physical dial's face, engraved stamp, handwritten prose and photographed pixels intact. Offer a calibrated translated overlay or caption. Personal formatting cannot rewrite evidence.

## Input that protects the piece

For a nominal 20 mm shaft, the display may read **0.7874 in**. With coarse fractions the nearest 1/64 in is **25/32 in** (19.84375 mm). Display it as approximate. The shaft stays 20 mm. If someone deliberately types **25/32 in**, preview the 0.15625 mm difference and reassess the fit before committing a cut.

1. Keep the exact underlying quantity and a separate edit buffer. Focusing, changing preset, cycling units, saving or closing an unedited field must never parse rounded text back into simulation state.
2. Accept explicit compatible suffixes such as **20 mm**, **0.5 in**, **1 3/8 in** and **5 ft 3 in**. A bare number uses the shown field unit captured when editing began. Preserve the original interpretation on a mid-edit preference change. Show the interpreted value before a destructive operation.
3. Respect locale decimal separators, spaces and supported prime marks. Reject ambiguous separators, mixed signs, zero denominators, invalid dimensions, unknown suffixes, non-finite values, overflow and out-of-domain input. Require explicit US or Imperial capacity where context cannot resolve “gal”. Explain the correction and retain the draft.
4. Convert once at the boundary, validate resolution and operation limits, show any quantization, then submit a typed quantity and expected revision. The authority checks the actual fit, material budget and permissions. A display preference never changes snap spacing, tolerances, catalogue sizes, trigger thresholds or the result of a recipe.
5. For deliberate physical grid changes, distinguish **show grid in inches** from **set grid step to one inch**. Only the latter changes a tool parameter. Shared plans preserve design intent, canonical dimensions and nominal standards.

## What changes the world?

| Scope | Controls | Rules |
| --- | --- | --- |
| Personal profile | Units, secondary display, precision, inspection layers, material hints, warning visibility beyond essential feedback, journal equations and comparison aids | Private, immediate on Apply, independent of host |
| World Rules | Wear and corrosion, decay, wetting and drying, temperature effects, structural overload consequences, component damage, repair and salvage assistance, material discovery and handbook access | Host-authorized, saved with world, replicated and explained to joiners |
| Experimental physics | Gravity, friction response, environmental rates and qualified material response multipliers | Separate opt-in group. Validate ranges, show affected systems, log revision and offer **Reset to realistic**. |
| Developer tools | Property overrides, accelerated exposure, diagnostic overlays, fixture selection and provenance inspection | Disposable tests by default. Explicit reviewed authoring required to publish a definition. |

Starting proposals for World Rules are **Realistic** for the physical baseline, **Gentle** for warnings and forgiving consequences, **Experimental** for deliberate altered laws and **Custom** for edited combinations. Reuse the common world presets where they exist. Show exactly which fields a preset changes. Let people choose realistic behaviour with reduced damage. Assistance must remain visible and consistent across connected systems.

Apply world changes at an authoritative simulation boundary. Preview impacts on loaded bridges, stored items, boats and live machines. Require confirmation for consequential changes. If the change cannot be reconciled safely, defer to a safe reload or a copied world. Recalculate dependent caches consistently for unloaded areas. Keep baseline definitions immutable. Reset restores the realistic rules prospectively, preserves personal units and does not reverse prior damage or manufacture missing stock.

## Engineering contract

Use dimension-checked quantities at system boundaries. Common bases are m, kg, s, K, A, rad, rad/s, N, N·m, J, W, Pa, V, Ω, Hz and kg/m³. Retain distinct semantic types for torque and energy, angular speed and frequency, mass and force, and absolute temperature and temperature difference. Explicit adapters cover Unreal centimetres, existing integer millimetres, grams, parts per million and other versioned formats. A storage scale is not a player preference. Do not rewrite established records merely to change units.

| Reference fixture | Expected relationship |
| --- | --- |
| Length | 1 in = 25.4 mm. 1 ft = 0.3048 m. 5 ft 3 in = 1.6002 m. |
| Capacity | 1 US liquid gal ≈ 3.785412 L. 1 Imperial gal = 4.54609 L. Keep distinct identifiers. |
| Nautical | 1 nmi = 1,852 m. 1 kn = 1,852/3,600 m/s. |
| Temperature | 32 °F = 0 °C = 273.15 K. A rise of 18 °F is a rise of 10 K. |
| Rotation | 60 RPM = 2π rad/s, one revolution per second. Device events per revolution are separate. |

Use exact defining ratios where available. These displayed fixtures are checks, not the conversion implementation. Use [NIST SP 811, Appendix B.8](https://www.nist.gov/pml/special-publication-811/nist-guide-si-appendix-b-conversion-factors/nist-guide-si-appendix-b8) for conversion review. Test both directions at full supported precision and through deliberately coarse displays.
