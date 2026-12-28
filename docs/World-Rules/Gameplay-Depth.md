# World Rules · Independent gameplay depth

**Owner direction • 22 December 2026 • Cross-project design**  
[Compass](../Compass/README.md) · [World Rules](README.md) · [Settings and help](../23-INTEGRATION.md#standing-owner-direction--settings-and-help) · [Wayfinder](../53-WAYFINDER-II.md) · [Meridian example](../Meridian/Settings.md)

**Each gameplay category gets its own depth setting.** Someone can navigate by sextant, sail with easy trim, build machines by hand and gather firewood with a tap. Changing Navigation must leave every other category alone. Apply this principle to existing and future gameplay systems as they gain meaningful choices.

## One place to make the choice

Open **Settings → Gameplay → Depth by category** from the title or pause menu. Search by activity or instrument. Each row shows its current choice, a one-sentence preview and whether there are overrides. Selecting a row opens the category’s own page. Opening Navigation from the map points to the very same setting. A new player can leave every row alone.

| Example category | One-action assistance | Supported decisions | Hands-on play |
| --- | --- | --- | --- |
| Navigation | Point and observe | Choose sights, solve automatically | Plot bearings and reduce observations |
| Sailing | Let the crew trim | Choose course and sail plan | Trim individual controls |
| Crafting | Assemble a known recipe | Pick stock and process | Set up each operation |
| [Spellcraft](../Aether/Spellcraft.md) | Simple · cast a learned pattern | Advanced · choose strength, geometry and timing | Engineering · assemble triggers, bindings and energy paths |
| [Building](../Architect/Rules.md) | Quick room or assisted fitting | Architectural dimensions, offset, openings and finishes | Physical members, joints, datums and free placement |
| Engineering | Connect compatible parts | Set ratios and test | Specify and diagnose individual stages |
| Weather observation | Read a station summary | Compare trends | Interpret calibrated instruments |
| [Investigation](../Echoes/Rules.md) | Inspect a trace | Connect observed clues | Compare bearings, dates and testimony |
| [Restoration](../Echoes/Restoration.md) | Fit compatible stock | Choose a replacement and preview fit | Survey a joint and diagnose a drive |

Navigation is the first specified category. Other rows illustrate how owners can implement the rule. Register real supported behaviors before exposing a control. Leave straightforward actions straightforward. Use familiar names within each category, a shared ordering from more help to more manual control, and a Custom indicator. A global starter preset can fill selected rows on explicit request with a preview of every change. Never keep a hidden master level that rewrites them later.

## Keep these choices independent

| Choice | Scope and effect |
| --- | --- |
| Gameplay depth | Personal, per category. Changes which steps a player delegates and which tools open by default. |
| Settings view | Simple, Advanced or Expert. Migrate Quick, Detailed and Engineering respectively. Changes how many controls are visible. Hiding expert controls preserves their values. |
| Inspection, HUD, units and accessibility | Personal presentation. A precise instrument can have a quiet HUD, spoken feedback and measurements in feet. |
| Shared world rules | Authorized world changes such as simulation parameters, permitted aids or publication rights. Show effective scope and reason for limits before joining. |

Keep one [Compass registry](../Compass/Architecture.md) and one Apply transaction. [Preset protection and selective application](../Compass/Presets.md) apply to these choices too. A domain registers a stable category ID, versioned presets, field IDs, allowed values, defaults, dependencies, help, preview, scope, migration and reset behavior. Save the chosen base and sparse explicit overrides per local profile. Avoid label-based keys. Separate temporary assistance, profile preferences and world constraints. Preserve stored preferences when a rule limits a feature. Restore them on leaving. A server validates allowed shared actions. It never needs a peer’s private preference list.

**Resolution.** Load the category default, apply its selected preset and saved overrides, then a temporary choice for this action. Enforce permitted capabilities and actual equipment availability before performing it. Keep accessibility, consent and recovery available throughout. A disabled row explains who controls it, why it is unavailable and what still works.

**Example crossing.** A sailor asks for an automatic tack while a navigator solves drift by hand. Sailing translates the request into allowed helm and sheet actions. Navigation supplies the course estimate. Both read the same current, vessel and clock. Assistance cannot grant extra wind, alter cargo, see a hidden reef or alter another player’s controls.

## Changes that players can trust

- Show the current value, proposed value, default, examples, units, effect, cost if material, conflicts, scope, save impact, effective time and reset in the side panel. Include an accessible inline equivalent. Preview on labeled sample data without revealing local secrets.
- Allow a one-use assist or manual inspection without editing the profile. Changing depth mid-task keeps accepted observations and drafts. Finish an ongoing physical action safely or offer explicit cancel. Recompute only derived previews. Never perform a deferred world action merely by applying settings.
- Show which overrides will carry over when selecting a preset. Offer explicit **Use preset exactly**, **Reset this field**, **Reset category** and a separate confirmed **Reset selected categories**. Cancel restores the previous effective state. A failed save rolls the transaction back with an explanation.
- Migrate known old broad choices once into unset rows. Preserve explicit choices, keybinds and accessible defaults. Unsupported fields fall back locally with a review notice. Registering a future category initializes only that row. Keep physical laws and their world-level reset separate.
- Every category must test two opposite profiles together, switch one row, cancel and apply, restart, join and leave a restricted world, and reset only that row. Compare unrelated settings, controls, world outcome and saved evidence before and after. No mandatory per-category setup wizard.

The [navigation controls](../Meridian/Settings.md) and [paired field test](../Meridian/Field-Tests.md#independence-test) are the first worked examples.
