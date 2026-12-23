# Compass · Profiles, presets and history

[Compass](README.md) · [Field Manual](Field-Manual.md) · [Authority](Persistence.md)

A profile holds a person's choices. A preset is a named, versioned selection of settings. A complete configuration can reference multiple independent presets by immutable revision. Keep a local snapshot of applied values so removing or updating a library item cannot change a working profile or existing world.

## Compose a configuration

1. Start blank, duplicate a built-in recipe or capture selected fields, sections, categories or a whole eligible configuration. Create, name, annotate, rename, duplicate, edit as a new revision, compare, revert, export, import, share explicitly or delete. Warn about references and keep built-ins recoverable.
2. Choose modules, then show every old and proposed value, its module, preserved overrides, conflicts, timing, cost and authority. Resolve overlaps explicitly. Show omissions and dependencies. Do not infer a winner from import order.
3. Pin for quick access or **protect** a value from preset and advisor changes. These are separate actions. Keep locks visible. A lock cannot bypass safety or host policy. Earth restoration clears experimental overrides even if a preset tried to protect one. Show this before applying.
4. Select fields or categories. Include required companions with permission or decline the dependent change. Offer **Keep my overrides** or **Use preset exactly** within eligible fields. Show a Custom result when locks or restrictions prevent a full match.
5. Apply through the registry, or cancel with the current state intact. Keep the personal, device and world portions explicit. Recheck permissions on each application. No template silently subscribes an existing world to future updates.

### Example comparison

| Field | Before | The Floating Lands | Decision |
| --- | --- | --- | --- |
| Gravity | 9.80665 m/s² | 2.4516625 m/s² | Host accepts for the test copy |
| Reference air density | 1.225 kg/m³ | 2.450 kg/m³ | Host accepts a labeled override |
| Wind | 4 m/s | Unchanged | Keep |
| Mechanical losses | Realistic | Unchanged | Keep |
| Fall damage | Current world rule | Optional separate change | Skip |
| Hardware GI | Enabled | Outside physics scope | Keep protected |

## Starter library

| Module | Recipes and intent |
| --- | --- |
| Graphics | Cinematic for photography, Expedition for travel, Performance for frame rate, OLED Showcase for a calibrated display, Developer for diagnostics and Custom. |
| Device and presentation | Stable 90 FPS target, Headphone Immersion, Landscape Photography, Reduced Camera Motion, Flight Stick Controls with optional Thrustmaster mapping and a separate mouse fallback. |
| Region and climate | Vermont Wilderness, Golden Autumn, a sheltered valley with a lake, a nautical archipelago. Keep climate and current weather distinct. |
| Personal activity | Relaxed Exploration, assisted sailing with manual navigation, Full Engineering Detail. |
| World | Wanderer for peaceful discovery, Homesteader for domestic play, Engineer for physical experimentation, Expedition for greater preparation, Mariner for sailing, Architect for building, Naturalist for ecological detail and Unwritten for custom choices. |
| Physical laws | Earth Standard and the [experimental library](Physics.md#experimental-library). Require explicit experimental admission. |

**Shared cottage.** Combine Vermont Wilderness, Golden Autumn, long sunsets, realistic weather, peaceful wildlife, forgiving exertion, optional food and drink, automatic rescue, shared building, full photography and no offline deterioration. Keep Earth physics and detailed engineering. One person chooses calibrated HDR and headphones while the other chooses a lighter device preset. No preset grants social consent or photo access.

**Friends' workshop.** Combine detailed mechanical and electrical behavior, material properties, structural failure, physical cargo, realistic sailing, dynamic storms and diagnostics. Add unrestricted test stock only through an explicit shared change.

**Engineering laboratory.** Use an isolated world, unlimited test materials, instant construction, controllable time, adjustable atmosphere and gravity, detailed simulation, graphs, force overlays and export. Opening the template alone never changes the source world.

## Exchange and recovery

Use a bounded data-only manifest with format version, module ID, revision, scope, stable field IDs, canonical units, values, dependencies and optional nonpersonal description. Export only reviewed, portable fields. Omit hardware identifiers, credentials, filesystem paths, player identities, private content, relationships, recording permissions, network endpoints and diagnostic traces. No scripts, console strings or arbitrary files. Validate types, finite ranges, names, sizes, nesting and versions before presenting a diff. Imported locks never grant rights. Quarantine unknown entries for review and keep supported choices available. Preserve the original on migration failure.

History records time, source, scope, old and new values, revision, result and reason on the appropriate device or world. Show edits from presets, the advisor, migrations and direct changes. Keep viewed history separate. Bound retention and offer clear personal history. Undo and redo change a draft. Restoring a confirmed value, preset revision or last known good configuration creates a new request under today's constraints. Reset one field, a category, selected categories, one scope or the applicable factory set. Distinguish inheritance from an explicit factory override. Restoration never rewinds spent stock, issued permissions, past simulation or recorded observations.
