# Compass · Adding a setting to any project

[Compass](README.md) · [Cross-project owners](../SYSTEMS.md) · [Integration register](../23-INTEGRATION.md#standing-owner-direction--settings-and-help) · [Tests](Qualification.md)

## Division of work

| Owner | Contract |
| --- | --- |
| Core and Compass | Registry, identity, scope resolution, Apply transaction, binding contexts, authoritative validation, migration coordination and effective readback. Core retains final integration and release. |
| Wayfinder | Native controls, Field Manual, settings entry points, search, previews, focus, hints and accessibility. Preserve working behaviors during migration. |
| [Continuum](../Continuum/README.md) and [Fellowship](../Fellowship/README.md) | Durable shared state, permissions, effective ticks, rejoin, recovery and stale edit handling. |
| [Keystone](../Keystone/README.md) and [Equilibrium](../Equilibrium/README.md) | Canonical units, physical definitions, tolerances, provenance and mass or energy accounting. |
| Physical and gameplay domains | One owner per fact. Declare actual capabilities, provide adapters and tests, report measured effects and defer unsafe changes. |
| Rendering, audio and performance | Device capabilities, controlled visual or audible comparisons, telemetry, cost and rollback. |
| [Quill](../102-QUILL.md) and [Evermore](../Evermore/README.md) | Inspect ownership, effective values and faulty definitions. Exercise migrations and long-running revisions. Keep developer access separate from shared authority. |

## Before adding a control

- Find the existing key, consumer and original test. Reuse a setting when the choice is already represented. Identify what is configurable and what is better automatic. Internal constants need an owner and a reason for exposure.
- Define the player intent, supported modes, realistic default, units, bounds, scope, rights, dependencies, cost, activation, fallback, storage and migration. Supply the [registry fields](Architecture.md) and a complete [information panel](Field-Manual.md).
- Identify personal help, world consequences, simulation accuracy and visual detail separately. Declare what changes immediately, on restart or only in a new world. Specify handling of running tasks, inactive regions, shared sessions and saved objects.
- Register with one category and expose any contextual shortcuts through that key. Include keyboard, controller, remapping, search terms, localization, readable previews and accessible alternatives. No console-only player control. Keep developer routes visible to authorized users.
- Provide observation of the actual result, negative cases, reversal, old profile and cold restart evidence. A changing label or a stored number alone proves no behavior.

## Safe migration of existing features

Inventory current native owners before replacing any page. Map old fields, defaults, saved locations, shortcuts and known evidence to stable IDs. Wrap one current working control. Compare old and new reads without running two writers. Test Apply, Cancel, reset, interrupted confirmation and reopening an older profile. Promote only after parity and keep a rollback path. Retire duplicate storage only after verifying migration and recovery.

### Three proving cases

**Kestrel.** Open steering through Settings and the equipment shortcut. Bind primary deploy or fold to the chosen action with left mouse as the intended desktop default in its active context. Mouse steering takes pitch and roll exclusively while active. Disable conflicting WASD steering there. Test auto-centering on and off, the retained angle, smoothing strength and altitude in both cameras. Ensure a click in a menu or camera never folds the wing. A shared aerodynamic parameter belongs to the physics revision.

**Highwood.** Preserve the chosen hardware GI path when applying a performance preset. Compare deep shade, sunlit edges and sky at identical exposure conditions. Record which path actually ran, rollback and cold launch. A local graphics change cannot change the world wind or the host's vegetation.

**A shared voyage.** Use [Meridian](../Meridian/Settings.md) with assisted sailing, [personal measurement units](../Keystone/Measurements.md), changing weather and a conserved cargo hold. A guest can select their own help. A host change to stock or gravity crosses the shared transaction. Do not transmit private preferences.

## Developer inspection

Expose a searchable read-only listing of keys, writers, dependency paths, current source, pending timing, schema version and readback status. Highlight undeclared player controls, conflicting writes, obsolete aliases, absent translations, empty help and unverified effects. Route intentional test writes through the same checks. Preserve clean photography and avoid recording private values. Until automated discovery exists, compare the changed domain's menu, input and configuration definitions manually.
