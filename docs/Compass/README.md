# Project Compass · Settings and World Rules

**23 December 2026 · Design · CP01–CP12** · [Tracker](../PROJECTS.md) · [Systems](../SYSTEMS.md) · [Qualification](Qualification.md)

Start playing with the defaults. Later, open the chart and choose to take a sextant sight by hand. Leave sail trim assisted. Turn on a large, high-contrast heading without changing either activity. Invite a friend who uses different units. Both should reach the same harbor.

Compass gives every setting one definition and every player one place to find it. [World Rules](../World-Rules/README.md) is the part that governs shared consequences. The original World Rules guides keep their addresses. This design expands that project. The playable Settings, Keybinds and Help entry retains its own evidence. No phase below claims a working build. The first [source candidate](../returns/Compass/Implementation-20261224.md) is under active development in [draft PR #135](https://github.com/Kgray44/The-Unwritten-Lands/pull/135). Portable tests and source owner integration are not native or owner-visual acceptance. See the ledger for exact phase evidence and the explicit Gaming Mode validation queue.

## Find the decision

| I want to… | Start here |
| --- | --- |
| Find a control, understand it or compare it in play | [Field Manual](Field-Manual.md) and [settings catalog](Catalog.md) |
| Mix graphics, audio, assistance and world templates | [Profiles and presets](Presets.md) |
| Set the depth of one activity | [Gameplay depth](../World-Rules/Gameplay-Depth.md) |
| Shape a new world or change a rule safely | [Creation and rules](World-Creation.md) and [authority](Persistence.md) |
| Change gravity and get Earth physics back | [Experimental physics](Physics.md) and [laboratory](Laboratory.md) |
| Tune an actual route for a target frame rate | [Performance advisor](Performance.md) |
| Add a feature, migrate a control or verify a release | [Registry](Architecture.md), [integration](Integration.md) and [qualification](Qualification.md) |

## What a choice changes

1. **Visibility** controls how many fields appear. Simple, Advanced and Expert correspond to Quick, Detailed and Engineering in earlier guides. Store one choice with three values. Allow a section to expand temporarily. Preserve every value and override. Experimental is an independent opt-in.
2. **Delegation** is personal and independent per activity. Music can have four playing modes including Studio. A player can inspect engineering details while crafting in one action.
3. **Presentation** covers input, accessibility, units, HUD, camera and local sound and picture. Keep calibrated display values with that device.
4. **World rules** determine shared outcomes. Separate physical laws, authoritative solver fidelity, convenience and consequences. Free materials, instant assembly, realistic loads, no survival chores and a detailed picture can coexist. An unlimited supply still has an explicit source.
5. **Privacy** stays with the person. A preset, host or imported profile cannot opt someone into a relationship, a recording or a shared page.

## Delivery sequence

| Phase | Deliverable | First observable result |
| --- | --- | --- |
| CP01 | Registry, typed definitions, ownership and adapters | One existing control reads back the same value from two routes. Reject a duplicate key. |
| CP02 | Scopes, migration, recovery and storage | Upgrade two profiles and an older save, interrupt a write and recover the last complete revision. |
| CP03 | Native Wayfinder Field Manual | Open from title and pause, operate a real slider by pad and keyboard, cancel and return to the same focus. |
| CP04 | Search, help, pins and history | Find a hidden field by symptom, inspect its panel, pin it and undo one edit. |
| CP05 | Display, graphics, HDR and previews | Compare a Highwood view and recover from an unconfirmed output change. |
| CP06 | Audio, controls, camera, assistance and accessibility | Rebind an action and see it reflected in context. Keep assisted sailing during hands-on navigation. |
| CP07 | World creation, rules and presets | Preview a landscape, create it once and reopen the exact recipe and permissions. |
| CP08 | Domain controls and physics | Preview an altered jump, coordinate consumers and restore Earth behavior in one action. |
| CP09 | Shared rules and reconnect | Reject stale and guest edits. Reconnect at the correct revision without leaking preferences. |
| CP10 | Modular libraries and exchange | Compose, compare, lock, selectively apply and round-trip a portable preset. |
| CP11 | Benchmark and advisor | Compare repeatable routes, preserve protected lighting and explain an unmet target. |
| CP12 | Developer tools, experiment copies and regression coverage | Reproduce a measurement in isolation, export it safely and return to an unchanged world. |

The phases identify evidence, not a requirement to wait for the entire sequence. Start with one proven control, its real owner and a reversible edit. Apply permission and recovery checks from the first relevant change. Core retains integration and publication. Wayfinder owns the in-game presentation.
