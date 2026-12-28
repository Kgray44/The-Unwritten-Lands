# World Rules · Settings and shared consequences

[How the systems work together](../SYSTEMS.md) · [Depth by category](Gameplay-Depth.md) · [Existing settings contract](../23-INTEGRATION.md#standing-owner-direction--settings-and-help) · [Wayfinder III](../82-WAYFINDER-III-INK-AND-EARTH.md)

**Part of [Project Compass](../Compass/README.md).** This guide governs shared consequences. Use [world creation](../Compass/World-Creation.md) for the recipe and rule inventory, [profiles](../Compass/Presets.md) for reusable choices and [persistence](../Compass/Persistence.md) for role checks, recovery and reconnect. Existing links to World Rules remain valid.

**Design scope.** Keep one searchable settings registry. A player who opens Navigation from a chart sees the same value, help, pending changes and reset as someone who enters through Settings. Existing controls retain their tested behavior until an adapter is qualified.

## Four independent choices

| Player question | Scope | Example | Invariant |
| --- | --- | --- | --- |
| How much do I see? | Personal settings view | Simple, Advanced or Expert (formerly Quick, Detailed or Engineering) | Switching views keeps every value and override. The side panel explains the selected field in every view. |
| Which steps do I do myself? | Personal gameplay depth by category | Manual celestial navigation, assisted sail trim, one-action crafting and Studio music | An activity can offer its own number of choices. [Studio](../Cadence/Performance.md) is the fourth Music choice. It adds no fourth settings view. |
| How do I perceive or control it? | Local profile or device | Imperial lengths, nautical speed, larger text, reduced motion, keybinds, optional mouse steering, SDR or HDR | [Measurements](../Keystone/Measurements.md) never round a physical fit. Display calibration stays with the display. Inspection depth is independent of settings visibility. |
| What may actually happen here? | Authorized shared world rule | Conserved supply, simulated seasons, allowed excavation, permitted navigation aids or experimental gravity | Everyone observes the same consequences under one rules revision. Personal accessibility, private content and consent stay personal. |

**One example.** [Earthworks](../Earthworks/World-Rules.md) describes a Landscaper preset that combines a wide brush with unlimited material. Offer the brush as personal help within the allowed limits. Treat the material source as a separate shared decision. In a conserved world, show the stock required and where spoil will go. A guest choosing Landscaper gets the available help. No extra stone appears. Apply the same distinction to route building, crafting, farming and blueprint placement.

[Echoes](../Echoes/Rules.md) separates a new world's history preset from live salvage, protection and property aging. Keep investigation and restoration assistance independent per player. Turning off hints never removes a settlement. Protect homes unless their authorized owners explicitly opt in to aging.

## The settings page

Use the [Field Manual](../Compass/Field-Manual.md) in every view and the [same definition](../Compass/Architecture.md) for all entry points. Search by activity, control, common name or unit. Keep a short default path to play. In the side panel show the current and proposed value, default, example, scope, permissions, interactions, performance cost if relevant, save effect, effective time and reset. Give a disabled control a reason and an accessible alternative. Support controller focus, keyboard, readable text, reduced motion and a screen-readable description of any visual preview.

A preset previews each affected field and identifies custom overrides. Let the player apply selected changes, cancel the draft or reset one field, one category or one scope. Changing a settings view never silently applies a preset. Personal presets exclude private relationship permissions. Global changes cannot silently enable recording, romantic contact, page sharing or a new recipient.

## Apply and recover

For [construction](../Architect/Rules.md), separate personal editing depth from shared supply, territory, structural model, aging and destructive failure. Survey affected buildings before a rule change. Free-origin material stays ineligible for paid salvage, including after a preset change or [Atelier](../Atelier/Exchange.md) import.

1. **Register once.** Each domain supplies a stable key, version, units, supported range, default, dependencies, help, storage scope, migration and application timing. Reject conflicting definitions. An unsupported feature stays out of the usable control list.
2. **Resolve locally.** Apply the [category order](Gameplay-Depth.md) and keep the requested value alongside any effective restriction. Keep key conflicts visible by input context. On leaving a host, restore the personal choice without rewriting the profile.
3. **Preview safely.** A draft never cuts ground, spends materials, advances time or reveals unexplored landmarks. Preserve the running state across Cancel. Revert an unconfirmed display change. Identify controls that require restart, reload or a new world before applying.
4. **Admit shared changes.** Only the standalone authority or an authorized host can commit shared rules. Check the previous revision, permissions, supported ranges and effects on live tasks. Reject a stale request with the current values. If a change cannot be applied safely now, explain the safe boundary and offer cancellation. Never leave half a preset applied without telling the player.
5. **Persist by scope.** Store personal preferences locally and shared changes in the world record with the effective tick and rules revision. Rejoining players receive the effective world rules. Keep private choices off the network except for the minimum permitted action result. Preserve older worlds' existing behavior on migration.

## Experimental physics

See the [Earth Standard reference and experimental library](../Compass/Physics.md) and [isolated laboratory](../Compass/Laboratory.md). A single reset removes physical overrides while preserving unrelated rules and history.

Use realistic physical defaults. Keep **Experimental physics** separate from ordinary help and expose **Restore realistic physics** beside it. A world owner can preview a supported change such as gravity on a sample trajectory. Show the affected systems, current value, proposed value, realistic baseline and whether the change can be reversed in place. Warn guests before joining a modified world.

A live glider, loaded rope and turning wheel must never use different gravity revisions in the same interval. For an initial trial, defer an unsafe change until landing and unloading. At the accepted boundary update affected solvers together. Record any external energy adjustment through [Equilibrium](../Equilibrium/README.md). Label measurements across the boundary. Restoring realistic physics starts a new revision and leaves completed work, terrain, memories, personal settings and earlier observations intact. A setting that would invalidate generated geography requires a compatible migration or a separate world.

## Acceptance

In two profiles, change only Navigation, switch the settings view twice, cancel a preset and reload. Then join a conserved world, attempt an unlimited build, inspect the disabled option and leave. Compare the original profile, world stock and accepted commands. Repeat a safe experimental change, restart and restore realistic physics. Inspect the rules revisions and repeat a baseline jump with the same load. [Shared tests](../SHARED-PLAYTESTS.md) cover the related routes. No end-to-end result is claimed here.

## A common wind for every pilot

A host can change supported environmental parameters through the shared registry. Record the effective tick, old and new revision and transition policy. Personal units, cue volume, reduced motion and independent sailing or gliding assistance cannot turn off another player's wind. Defer unsafe changes during flight.

[Living Air · runtime and rules](../Weatherglass/Living-Air/Runtime.md)

## Aether · shared laws

[Project Aether · design](../Aether/World-Rules.md) — Keep Natural available and preserve pre-Aether saves. Offer Whispers, Awakening, Arcane, Mythic and Custom at creation. Spellcraft depth is personal. Source limits, permitted physical effects and the effective change tick are shared. A guest can always decline targeting. Land a supported craft and lower a suspended load before disabling the field.
