# Daedalus · The drawing board

**Owner direction · 22 December 2026 · Design · 0% · Playtests NOT RUN**

[Stories](../Stories.md) · [Ingenuity](../41-INGENUITY.md) · [Assembly rules](../45-PHYSICAL-ENGINEERING.md) · [Equilibrium](../Equilibrium/README.md)

The drafting table gives an inventor somewhere to ask “what if?” before spending the last length of oak. It also gives them a way to keep, reproduce, improve and teach a design. Daedalus is the chosen name for the earlier Workshop proposal. Ingenuity continues to own the physical workbench, live component graph and simulation.

## The first drawing

Approach a desk scattered with a straightedge, dividers, a protractor, pencils and rolled drawings. Sit or use the same tools standing. The camera settles, a sheet opens and ink traces the current assembly. Preserve first-person comfort, readable scale, keyboard, controller and a quick reduced-motion route. Keep a field notebook option for measuring a mill far from home.

Capture a shaft, supports, gears and guard. The original keeps running. Mark an outside waterwheel and saw as boundary connections. Set a different ratio on the sheet, test a load, discover that the new gear hits the guard and move its bearing. Compare against the original, sign the drawing and build one copy. Hang a dimensioned view above the machine.

## Three entry points

- **Capture.** Select by assembly, room, region or individual component. Highlight inclusions, excluded neighbors, transforms, live loads and dangling interfaces. Use a consistent authoritative snapshot and an approved local origin. Exclude private inventory, people, pets, unauthorized internals, terrain ownership and transient simulation state.
- **Draw.** Start with a blank sheet or known template. Place actual parts, specify dimensions, assemble joints, route lines, section a view, label datums, undo and redo. Snapping and automatic routing remain optional. Unknown dependencies are visible placeholders.
- **Revise.** Open an immutable revision into a working copy. Fork an experimental branch, alter parameters or replace a module. Save notes, the reason, expected benefit, test conditions and migration plan. A revision cannot silently alter machines already built.

Support mechanical assemblies, cranes, engines and winches, electrical circuits and control panels, fluid systems, buildings and barns, boats, gliders and carts, rail and bridge modules, garments, harnesses, sails, furniture, instruments, survey equipment, greenhouses and irrigation. A greenhouse can include the structure, actuators, temperature sensors, water connections and controls as individually replaceable modules.

## What a design contains

| Record | Contents and validity |
|---|---|
| Design and revision | Stable family, immutable revision, parent revisions, creator credit, permitted use, schema, dependency versions, declared unit and coordinate conventions |
| Component | Local ID, allowed type and revision, geometry parameters, orientation, required material and ratings. Exclude world instance IDs and live payloads |
| Connection | Typed port pair or exposed boundary, routing, slack or clearance, direction, domain, limits, fastener and installation sequence |
| Parameters | Units, valid ranges, dependencies, calculated dimensions, symmetry and constraint rules. Only bounded supported expressions |
| Documentation | Title block, scale, view, dimensions, exploded assembly, callouts, parts list, maintenance access, signatures and revision notes |
| Test case | Isolated initial state, loads, forcing, rule set, expected result, solver revision, observations, failure and limitations |
| Built instance | Separate world record with construction ID, actual substitutions, installed revision, repairs and subsequent custom changes |

Pin dependencies transitively. Flag cycles, duplicate IDs, missing hardware, unsupported old revisions and unresolved material substitutions at the exact component. A physical feedback loop is valid when the solver supports it. Recursive inclusion of the same design as its own subassembly is invalid. Show a readable outline even if a part is unavailable. Keep original bytes for migration and never silently replace rated parts.

## Parametric design

[Architectural drawings](../Architect/Drawings.md) apply this model to buildings and infrastructure. Resize a covered bridge from 20 to 28 metres, recheck the site, supports and schedule, and print the revision. [Atelier](../Atelier/Exchange.md) carries a bounded design between worlds. Keep both the live structure and the prior revision intact.

Select a 12 m timber bridge. Expose span, clear width, support spacing, deck thickness, stock sizes, material, rail style and truss configuration. Change the span to 18 m. Regenerate the supports and cut list, then check the actual river bed, foundation suitability, headroom, rated connections and imposed loads. If 3 m is the permitted bay length, the simple equal-bay example goes from four to six bays and five to seven support lines including end bearings. More supports may be impossible at this site. Offer a different design or a shorter crossing.

For a single simply supported span under the same uniform load per length, the illustrative peak bending moment scales with span squared. Increasing 12 m to 18 m multiplies that demand by 2.25. Do not apply this single-span comparison to the supported multi-bay option. Structural qualification belongs to the structural model. A regenerated drawing can still be unsafe in game.

Repeat the approach for staircase rise and run, cabinet width, pipe layout, circuit ratings, greenhouse rows, garment sizes and sail corners. Maintain authored exceptions or show exactly which dimensions conflict. Disable fabrication of an unresolved configuration while preserving editing, explanation and undo.

## Prepare materials

For **Riverside Waterwheel Mk III**, show the physical parts list before expanding manufacturing recipes.

| Component | Required | Available | Missing |
|---|---:|---:|---:|
| Oak beams | 12 | 18 | 0 |
| Hardwood boards | 24 | 21 | 3 |
| Iron shaft | 1 | 1 | 0 |
| Bearings | 4 | 4 | 0 |
| Steel fasteners | 48 | 72 | 0 |
| Large spur gear | 1 | 0 | 1 |
| Small spur gear | 1 | 2 | 0 |
| Copper wire | 15 m | 28 m | 0 m |

The player needs three boards and one large gear. Offer to produce only those deficits. Expand raw stock, tools, machine capacity, assembly order, waste, estimated labor, mass, expected input power and operating envelope. Count the same stock once across nested recipes. Report alternatives with their rating, fit and appearance differences. Preserve protected originals and private or reserved stock.

Quartermaster reserves approved supplies after review. Artisan owns production. Revalidate after concurrent changes, release unused reservations on cancellation and preserve genuinely completed intermediate work. Place a footprint with room for assembly and maintenance. Build by assisted sequence or individual operations. A saved drawing confers no items, energy, terrain rights, learned mastery or automatic construction permission.

## A laboratory behind the page

Run a disposable copy with isolated identities, stock and time. Test load, gear ratio, RPM, efficiency, battery endurance, heat, design force, stress where supported, pressure, flow, wind response, flight, stability, cargo balance, braking and failures. Let the player pause, step and sweep one or more bounded parameters. Keep unsupported analyses explicitly unavailable. No laboratory output, discoveries, items, damage or practice rewards escape into the world.

For a 2 m wheel at 0.100 m³/s and 1 m net head, B01's water assumptions give 981 W available. Candidate outputs of 480, 610, 745 and 790 W imply approximately 48.9%, 62.2%, 75.9% and 80.5%. These are illustrative targets. Compare real revisions only after matching head, flow, load, solver, initial state and interval. Calculate from [Equilibrium records](../Equilibrium/Benchbook.md), retain failed runs and show uncertainty. Surface overload, stall, cavitation only where modeled, disconnected ports and loss paths alongside the best result.

Plot torque against speed, efficiency against load, temperature against time and output against flow. Supply a table, units, cursor values, accessible series labels and a saved journal report. Separate predicted results from measured world performance. Retest on site with actual inlet, footing, wind and wear. A laboratory pass is never a guarantee.

## Versions, sharing and physical drawings

A Mountain Glider family might progress from 1.0 prototype to 1.1 reinforced spars, 1.2 reduced drag, 2.0 folding wings, 2.1 improved harness and 2.2 production. Compare topology, dimensions, mass, materials, dependencies, predicted performance and actual evidence. Reverting makes a new revision pointing to the previous content. A full rebuild and a compatible retrofit have different costs.

Preview the three-way difference between the installed base, field modifications and proposed target. Preserve personal patches when possible. Require a choice on conflicting edits. Isolate stored energy, passengers and cargo before a retrofit. Stage removals and additions, account for salvage, revalidate and commit once. If it fails, leave the old machine intact or expose a clearly recoverable interrupted job. Rejoining cannot install it twice.

- **Private.** Give a physical plan, lend view permission, permit manufacture, share editing or send a fork. Show who can read, copy or republish. Resolve concurrent edits by revision, compare and explicit merge. Never silently overwrite another drafter.
- **Community, later.** Search by category, compatibility, stock and expected performance. Preview, attribute upstream creators, fork and share an approved build photograph. Validate data before a sandbox preview with bounded sizes, nesting, solver work and allowed types. Reject scripts, executable content, external file paths, restricted meshes, hidden notes, personal records and unauthorized media. Keep unsupported dependencies visible. No publication occurs here.
- **In the room.** Roll a sheet, label a cabinet drawer, bind a technical manual, take a portable folder or mount a signed exploded drawing. A framed 1.0 print stays 1.0 when the working plan advances. Choose scale, callouts, date and title block. Make references readable without opening the editor.

## Delivery and proof

| Phase | Demonstrate |
|---|---|
| DD01 | Capture one loaded drive without copying stores. Draw from scratch and round-trip typed ports |
| DD02 | Branch a gear revision, catch a guard collision, compare and undo without changing the live shaft |
| DD03 | Prepare the waterwheel list, race a reservation and build only with real supplies |
| DD04 | Run an isolated comparison with one failing case. Verify zero world side effects |
| DD05 | Change bridge span and a sail parameter. Revalidate dependencies, loads and clearances |
| DD06 | Retrofit a field-modified assembly, cancel mid-operation, recover and preserve installed history |
| DD07 | Share a private plan, reject an invalid nested design, resolve concurrent edits and reopen a framed old revision |
| DD08 | Validate the future community exchange with an offline test catalog, credit chain, permission changes and missing dependencies before any publication decision |
