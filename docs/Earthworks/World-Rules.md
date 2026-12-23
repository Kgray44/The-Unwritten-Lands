# Earthworks in World Rules

[Earthworks](README.md) · [Tool handling](Tools.md) · [Shared edits](Terrain.md)

Use the shared settings registry, save scope, search, reset and permissions of World Rules. Register each Earthworks option once. Tool wheels, the notebook and the world creation page all refer to that same value. Do not create a second settings file. The following defaults are design proposals to tune in playtests.

## Choose an experience

Apply the [shared rules](../World-Rules/README.md). The two columns below have separate scopes. A player can request handling help. Only the world authority can change supply or physical consequences. In a conserved world, keep the existing supply policy when a guest selects Landscaper.

| Preset | Hands-on experience | Material and consequence policy |
| --- | --- | --- |
| Landscaper | Wide brush, quick grading, forgiving correction and optional instant assisted sections | Unlimited marked supply, automatic routing, major destructive effects off |
| Pioneer · proposed default | Point, dig and shape. A nearby pile takes the spoil. A guided path is easy to finish. | Conserved supplies, assisted local handling, simplified stability and water, warnings and protected homes |
| Engineer | Inspect grades, quantities, load paths, pressure, drainage and equipment performance | Conserved supplies, measured hauling, advanced soil and groundwater where supported, deliberate confirmation for consequential work |
| Expedition | Remote worksites make logistics, weather and equipment choices consequential | Physical supply, manual logistics, greater resistance and environmental challenges. Destructive consequences remain an explicit choice. |
| Custom | Change any permitted setting and keep the rest | Show which baseline changed. Save named combinations and restore individual values. |

Changing preset previews a difference list and respects protected areas and players' existing rights. Keep the current world intact on cancellation. Opening an older world must never silently opt it into collapse, destructive flooding or faster erosion.

## Three depths in one place

**Quick** offers the preset, whether editing is allowed, supply assistance and undo. **Detailed** exposes tools, water, terrain response, protections and delivery. **Engineering** exposes units, valid ranges, simulation assumptions, dependencies and optional experimental overrides from the shared world physics configuration. All depths present the same effective state. The three handling modes in [Tools](Tools.md) stay available independently of settings depth.

Each entry has a stable key, owner, type, units, range, default, active value, change scope, persistence, replication, permissions and apply timing. Show a contextual side panel explaining the visual or gameplay effect, resource cost, affected systems, reason if locked and how to reset. Make search find terms such as *dirt*, *spoil*, *dig*, *soil*, *undo* and *landslide*. Distinguish unavailable features from disabled ones. Support keyboard, controller and mouse, screen-readable labels and motion reduction.

| Group | Controls to expose | Effect to make clear |
| --- | --- | --- |
| Rights | Disabled, limited or unrestricted terrain modification within world bounds. Per-player or group dig, fill, redirect water, operate machines, undo and manage-zone rights | Show the actual limiting permission and protected construction or authored zone, including indirect effects. |
| Tools | Excavation speed and tool effectiveness multipliers, footprint and depth limits, excavation precision, strength, smoothing and edge falloff | Speed changes cadence, effectiveness changes feasible work per stroke, precision changes adjustment increments. Never multiply material rewards. |
| Supplies | Physical, assisted or unlimited supply. Automatic collection, local transport, routing distance, destination and cut/fill balancing | Assisted movement still conserves material. Unlimited imports are labelled. Existing stock keeps its origin when rules change. |
| Ground | Soil collapse off, simplified or advanced. Geological stability model, structural undermining, tree failure, compaction and settlement | Show consequences separately from fidelity. Unsupported loads in a protected world block the unsafe cut. |
| Water | Waterway modification, groundwater, seepage, erosion rate including off, sediment and destructive flood permissions | A disabled water edit must prevent an indirect breach. Water already present needs a valid destination. |
| Ecology | Vegetation regrowth rate, path formation intensity, abandonment recovery, manual, natural or combined restoration | Separate visual regrowth from the permanent volume and history of placed material. |
| Correction | Terrain undo history, gesture grouping, confirmation sensitivity and restoration assistance | Show availability, storage impact and conflicts. History size limits correction, never the lifetime of a build. |
| Personal presentation | Input remaps, hold or toggle, preferred units, precision steps, preview opacity and patterns, reduced dust, motion, haptics and impact volume | Personal settings travel with the player. They never change shared contact or yield. |

## Who can change what

The host owns world simulation and authoritative permissions. Solo uses the same validation. A guest can set personal presentation and propose permitted work. A crew can share a material depot without granting access to private containers or another player's garden. A visitor may survey a site without gaining excavation rights. Validate the whole affected volume and consequences across property boundaries, including slopes, flood routes, underground supports and utilities.

Show **Survey allowed · digging protected** before contact. If a plan cuts across a boundary, offer to trim it or leave that section pending. Require renewed validation after permission changes or reconnect. A machine, natural chain reaction initiated by a tool or creative preset cannot bypass a protected area.

Apply personal controls immediately, authoritative tool changes at the next validated stroke and coupled simulation changes at a safe synchronized boundary. Record the rule revision. Preserve previous receipts and in-flight loads. Do not reinterpret an existing terrain field under a new resolution. Structural migrations require a compatible copy and recovery path. Experimental physics, if present, comes from the shared registry with realistic defaults and one restore action. Changing gravity must not rewrite a stock's mass or duplicate its source.

## Checks for the settings page

Switch Pioneer → Engineer → Custom, change one control and reopen the world. Check host and guest see the same world values and retain different local settings. Cancel a preset change. Revoke digging during a held action. Turn assistance off with clay already in a cart. Restore realistic physics while an implement is idle. Verify the old quarry, loaded cart, undo history and protected home retain their identities through each transition.
