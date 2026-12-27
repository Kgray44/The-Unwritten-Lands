# Project Hearth · Life at home

**[Local test · 27 December 2026](#willowbend-mill--he01-and-he02) · HE01–HE05** · [Living world](../Living-World/README.md) · [Tracker](../PROJECTS.md) · [Shared contracts](../43-EXPANSION-INTEGRATION.md)

Come home in a rainstorm, hang a damp coat, light the fire, prepare two mugs and look through a sailing album together. The room is recognizable because of the way its owners arranged it. Tomorrow the photograph is still leaning against the window frame, the kettle is where it was left and the visitor's private pages remain private.

## Willowbend mill · HE01 and HE02

**Local test · 27 December 2026** · [First Homestead W01-07 and W01-09](../Waypoints/01-The-First-Homestead.md) · [Integration register](../23-INTEGRATION.md) · [Source](../../Source/UnwrittenLands/Hearth) · [Tests](../../Tests/Hearth)

A pair of ordinary chairs faces the fire with the table between them. An optional suggestion follows the table's orientation. Each placement still goes through Homestead. When a preview takes away standing space, the existing setting stays in place. A reader can stand even if the door closes. The chair offers recline only with a supported backrest and a confirmed body fit.

### Repeat the local test

Use an x64 Visual Studio developer shell from the checkout. The first command runs the independent cases. The second also needs the listed owner commits in the local Git object store. It reads selected headers into a temporary directory and prints their full revisions. It does not switch checkouts, start Unreal or load player data.

```powershell
python -B Tests/Hearth/Run.py
python -B Tests/Hearth/Run.py --touchstone 102592ad --continuum ca305e8e --tailor caf631bb --keepsake c87b516c --embodiment 5775fdee --fellowship 70b1f454 --echoes 63d1fbed
```

| Trial | Observation |
| --- | --- |
| Mill | Two simultaneous requests for one chair yield one claim. A reserved seat, stale ghost, blocked door, lost hand reach and blocked aisle all prevent unsafe edits. An ordinary chair lacks a recline offer. |
| Return | A quarter turn left only 22 cm at a 42 cm radius stand and was refused. A half turn with a small move carried the book from (−13, −18) to (66, 29) cm. The 38 cm album failed a 29 cm gap until the owner chose another shelf. |
| Revisit | Two fresh processes read the same synthetic HomeSave v1 through Continuum. Both restored nine placements and identical 841-byte Hearth data, including a −1.5° setting and 16% curtain gather. Each started unseated. Missing porch support prevented both claims. Closing the door allowed Stand and blocked a new Sit. The same bytes restored after reopening. |
| Working mill | The dry Echoes fixture exposed collisions between table and gear, and chair and saw. One proposed 360 cm bay upstream retained the west approach and both 42 cm radius routes to a north landing. Taking out that landing blocked access. Moving the fire from 255 to 240 cm put its eastern edge at 298 cm, just inside this fixture's 300 cm wet line. |
| Separate visitor | With Fellowship and Continuum, a host read the synthetic save and sent eight display updates by pipe to a second process with an empty working directory. Nine placements agreed on reconnect. Removing access to a supporting book withheld its two dependents. A closed door preserved the visible contents and occupied chair. A revoked visit, departed player or old connection received an empty view. |
| Window | Tailor measured the cloth and supplied the folds. The test checked reduced motion, a different rod, loss of visibility and stale window or gather data. |
| Company | Touchstone ran both perspectives with a Use key and a controller key in four simulated contexts. Focus loss and cancellation prevented entry. Keepsake released the selected print only after acceptance. Other pages, subjects, tickets and snapshots failed. A withheld print got a neutral mount. The reader kept reading after the visitor stood. |
| Supper | Quartermaster moved 600 g of stock and served one existing 220 g portion exactly once. Supplied interval data balanced 600 to 510 g in 300 ticks, rejected an 89 g debit and kept the paused amount unchanged. No live burn, heat, cooking or elapsed game time was measured. |

The case inputs substitute for the room, authority, physical probes, clock and network. MSVC also passed `/TP /Zs` on [NativeSyntax.inl](../../Tests/Hearth/NativeSyntax.inl) with the editor module's UE 5.9 definitions and generated includes, including Touchstone's optional `HEARTH_TOUCHSTONE` field route and Fellowship's `HEARTH_FELLOWSHIP` controller and island types. This checks types only. No game build or playthrough is implied.

### Site and guest admission

[WorkingMill.inl](../../Tests/Hearth/WorkingMill.inl) tests a proposed support layout against the Echoes dry reach. It reuses local settings on a copy. It never moves the existing bay or persists an extension. The proposal assumes new floors, a west window and a north exit. The machine room keeps both its gear and its weathered upstream opening. The first mapped seed failed Echoes' site checks on both tested terrain exports. Core needs an admitted reach or explicit dry fixture and fresh checks of the whole footprint, protected paths, actual fuel and fire clearances, shore, structure and machinery before placing anything.

[VisitMill](../../Source/UnwrittenLands/Hearth/NativeVisitors.h) needs Fellowship's authenticated controller, connection and current host grant. Resolve the site mapping, world generation, Homestead serial and public appearances from the same committed read. Deliver the complete replacement only to that visitor. Clear on denial, exit, travel and disconnect. All transforms are relative to the existing window. Frames have no image and books have no page on this path. Keep the page invitation separate. The pipe tests this disclosure boundary only. A real peer transport and a mounted in-game view are pending.

### Core's next playthrough

1. Use a private Windward world with the repaired mill. Resolve its real site and piece GUIDs into `Links`. Homestead and Embodiment must admit ordinary Chair and Shelf, the chair pose and the intended duration. The base camp filter excludes both pieces, the chair provider is absent and the base use expires after 12 seconds. Keep the optional solo visit.
2. Suggest one chair at a time. Supply current body reach, the moving assembly and real floor sweeps through `FLevelPassage`. Feed `Seats` to Touchstone's field sample and commit. Keep one focused Use action, remapping, controller glyphs and an independent Stand. Wayfinder can show `Guidance` beside the actual ghost. Run expensive passage checks on changed proposals and contact, outside paint. Recheck after movement or a change to obstacles, claims or the ledger.
3. Try Sit, cancel, stand, rotate the other chair into the escape lane and back out. Try both views. Pair `PreviewChair` with `ConfirmChair`, and `MoveTable` with `ConfirmTable`. Try the album in the low gap, cancel, then deliberately place it on the shelf before moving the table. Resolve every prop through its real support, custody, clearance and edit rights.
4. Bind the admitted Tailor item and material to the actual window. Use `Hang`, `Weave` and `DressWindow` again when the mounting changes. Keep the optional Hearth record inside the owner's world transaction with outer integrity protection. Retain unresolved bytes for retry. Homestead owns piece transforms. Seats, grants and photos stay out of the record.
5. Start with an extinguished fire. New Homestead fires start lit. Route the focused light action through `CanLight` and `Light` in standalone. This calls Homestead's existing switch. Ember and inventory owners still owe a real burn receipt and authoritative elapsed time. Compare their before and after amounts on return.
6. Record the eye-level room in motion at dusk with readable prompts, clear sightlines, hand contacts and reduced motion. Walk out, come back, then cold-reload a private copy. Compare the same angles and local poses. Separately use two authenticated peers for contention, independent release, reconnect and a selected spread revoked mid-turn. Keep one personal reader when the visitor leaves. Actual networking, input hardware, visuals, audio, timing and owner acceptance remain open.

## Use the furniture

[Architect interiors](../Architect/Interiors.md) can propose a fitted bookcase or window seat. Keep local object positions, household permissions and the exit route when a builder changes its size. Try a tall album that no longer fits and verify a safe alternative before accepting the edit.

[Homestead](../40-HOMESTEAD.md) owns construction, support and edit rights. Hearth describes activities on those objects. Use Touchstone for reach and cancellation, [Embodiment](../20-EMBODIMENT.md) for approach, posture and contact, and Wayfinder for focused choices. A chair offers sitting directly. An extended action can rotate it, move it or offer a nearby seat to a friend.

| Place | Everyday actions | Interaction detail |
| --- | --- | --- |
| Sitting room | Sit, recline on a couch, rock in a chair, read, share a book | Separate adjacent seats, reachable hands and safe stand-up space |
| Bedroom and porch | Lie on a bed, rest, sleep or swing in a hammock | Verify anchors, allow gentle motion reduction and distinguish resting from advancing time |
| Entry and storage | Hang coats, open drawers and cabinets, place books and display collections | Preserve contents relative to moving furniture and keep damp clothing state |
| Window and hearth | Open windows, shutters and curtains, light candles, tend a fireplace | Change admitted shelter, light, sound and heat through a shared opening |
| Kitchen and table | Arrange places, pour drinks, serve meals, clean up or leave a setting | One cup and serving per actual transfer, reachable from the seated pose |
| Garden edge | Tend pots, arrange cut flowers, sit outside and watch weather | Connect planted containers to [Harvest](../Harvest/README.md) |

Reserve occupied slots before approach. Never trap someone because a chair moved, a door closed or the roof was edited. Offer a safe exit, prevent removal under an occupant and release reservations on disconnect. Reading can continue if the other person stands. Companionship remains opt-in under the [shared activity design](../Touchstone/README.md). Sleep uses [Solstice](../Solstice/README.md) agreement. Sitting alone can last as long as desired.

## A windowsill worth saving

Place a flowerpot, stack three books beside it, lean a framed print against the jamb and rotate a candle into the remaining space. Provide quick surface placement, optional snapping, fine translation and rotation, visible fit feedback and undo. Retain deliberate small angles. Validate support area, swept clearance for drawers and actual overlap. Let a player choose stable display placement or ordinary free physics. Opening a door must not wake every ornament in the house.

Save the support identity, local transform, order, attachment type, chosen stability and relevant container state. Moving a shelf previews dependent items. Move them together, explicitly pack them or cancel. A failed load keeps missing decoration recoverable. A guest who may sit cannot thereby move a collection. Keep sleeping decorative assemblies cheap at distance. Verify their restored silhouettes from the original camera position.

## The album on the coffee table

Select photographs through [Field Camera](../31-FIELD-CAMERA.md), arrange prints by hand, crop non-destructively, add captions, choose borders and turn physical pages. Offer framed prints, postcards, a scrapbook, wall collages and illustrated expedition journals. The same original can support several layouts. Use small previews before loading a full image. A missing original leaves its caption and layout intact.

Invite a second reader to a selected spread. Indicate exactly what is visible, allow either person to leave, and require permission before showing another private spread. Never synchronize a gallery path or reveal unrelated thumbnails. An unavailable or revoked image gets a neutral mount. A readable text view and reduced page motion retain the same content.

## Food and ordinary evenings

Place a pot over a valid fire, add compatible ingredients and choose a known meal or experiment. Support one-action preparation, guided timing or manual stages. Bake bread, brew coffee or tea, make soup, prepare travel portions, save personal recipes and set a table for several players. Save substitutions and yield. Reserve actual ingredients once and return only unused portions on interruption. A finished portion becomes an item before serving. Two guests cannot take the same last slice.

[Ember](../Ember/README.md) supplies heat. [Vitality](../Vitality/README.md) receives bounded comfort or recovery benefits. Protect unattended meals under the selected rules. Allow housework, music listening, letters, reading, watching storms, changing curtains and sharing a quiet fire to stand on their own without chores, experience quotas or mandatory nutrition.

## Delivery and evidence

| Phase | Deliverable | Demonstration required |
| --- | --- | --- |
| HE01 | A place to sit | Sit, recline, swing, stand and cancel around obstructed furniture in first and third person. |
| HE02 | The windowsill | Build the four-part arrangement, operate a nearby door, move the support and compare after restart. |
| HE03 | The first supper | Cook together, interrupt a recipe, serve the last portion concurrently and check inventory. |
| HE04 | Shared pages | Read a selected photo spread, revoke a print, leave the seat and verify privacy after a visitor joins. |
| HE05 | Night at home | Return wet, close shutters, heat the room, agree to sleep and reopen the same home the next morning. |
