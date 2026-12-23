# Project Babel · Localization and measurements

**Design · 22 December 2026 · BB01–BB05** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

Two players inspect one boat fitting. One measures the shaft in fractional inches and the other in millimetres. They agree about whether it fits. The sailboat still reports speed in knots, the workshop can show newton metres and the thermometer can read Fahrenheit. **A change in language or units changes presentation alone.**

## Translate from the beginning

Use stable text keys, complete localized messages, translator context and named parameters in every title, setting, prompt, field note template, item definition, diagram label, error, caption and recovery path. Use Unreal's native culture-aware text pipeline. Keep generated names, owner-written names and private notes distinct. Never key saved data, network requests, searches for an item ID or physical compatibility on translated strings.

Give translators context for ambiguous words such as bank, current, lead, fall, spring and port. Provide a glossary shared by equipment, journal, maps, engineering readouts and tutorial hints. Allow plural categories, grammatical agreement, reordered arguments and language-specific punctuation. Keep input glyphs separate from prose so a rebound controller action updates in every locale. Avoid baking instructions into parchment artwork. Offer readable type alongside illustrated lettering.

Choose interface language, subtitle language, locale and unit preferences independently. Fall back from region to supported parent to the source text per missing key. Retain available prompts and report missing translations in development. Load glyph coverage and shaping for the selected scripts. Allow right-to-left interface flow, bidirectional player names, wider numerals and long compound words. Mirror navigation controls where appropriate. A compass, gear orientation, chart coastline or signed measurement must retain its physical meaning.

## Measurements by quantity

| Quantity | Display choices | Interpretation |
| --- | --- | --- |
| Distance | m, km, ft, mi, nautical miles | Separate travel, chart and workshop precision |
| Small dimensions | mm, cm, decimal or fractional inches | Show tolerance and optional second dimension |
| Speed | m/s, km/h, mph, knots | Independent vessel, wind and land preferences |
| Temperature | °C, °F, K | Distinguish absolute values and differences |
| Pressure | Pa, kPa, bar, psi | Label absolute, gauge or differential |
| Torque | N·m, lb·ft | Treat the imperial torque factor as pound-force |
| Power | W, kW, hp | Declare horsepower convention, start with mechanical horsepower |
| Mass | kg, lb | Do not conflate mass with force |
| Volume | L, US gal, imp gal | Never leave gallon type ambiguous |
| Elevation | m, ft | Name datum and separate height above terrain |
| Angle | degrees, radians | Preserve rotation sense and wrap |
| Wind | Cardinal, numeric degrees or both | Label direction from, reference north and gust versus mean |
| Time | 12-hour or 24-hour | Label world date, clock and real elapsed durations separately |

Provide metric, imperial, nautical and mixed starting presets plus per-quantity overrides. Preview one familiar boat and workshop example in the settings side panel. Reset a field without erasing unrelated choices. Coordinate definitions and fit policy with [Keystone](https://github.com/Kgray44/The-Unwritten-Lands/pull/113). Use shared conversion functions and SI simulation values with explicit Unreal centimetre adapters. Retain full precision through display switches. Round only at presentation. A displayed match cannot override a failed tolerance check.

## Editing without surprises

A 25.4 mm reference reads 1 inch. A 12.7 mm part reads 1/2 inch. Zero Celsius reads 32 °F or 273.15 K, while a 10 °C increase reads an 18 °F increase. A nautical mile is 1,852 m, so five knots reads 9.26 km/h. Keep these as round-trip fixtures. Display enough digits to distinguish critical dimensions. Show exact underlying difference in inspection when two rounded values appear equal.

Parse a localized decimal or permitted fraction with its quantity and visible unit. Validate finite range, denominator and dimension. For ambiguous grouping, ask for correction with an example. Keep the last valid value until commit. If preferences change while editing, preserve the original unit and parsed draft or explicitly convert once. Never reinterpret an open 10 mm field as 10 inches. Send a canonical value with the domain revision. Machine thresholds, saved coordinates and schematic fit stay invariant.

## Language on the page

Format dates, separators, plurals and clock conventions around the [Solstice](../Solstice/README.md) calendar. Keep a fictional season distinct from a real-world date. A journal event can display in another language without rewriting its source. Preserve player-authored Unicode exactly. Never translate or export a private note automatically. Reflow native layouts at enlarged type. Captions allow independent reading speed and speaker placement. Avoid truncating the only distinguishing word in a warning.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| BB01 | Text audit | Collect player-facing keys, find hard-coded labels and exercise missing-key and missing-font fallbacks. |
| BB02 | Mixed units | Run every quantity through canonical conversion, randomized display switching and the reference fixtures. |
| BB03 | Input | Test decimal comma, grouping, fractions, invalid dimensions and a unit change mid-edit. |
| BB04 | Layout | Review pseudo-localized expansion, right-to-left, mixed scripts, controller glyphs and large subtitles. |
| BB05 | Shared fitting | Join in two locales, inspect, edit, save and reopen the same part. Compare geometry, torque, weather and journal identity. |
