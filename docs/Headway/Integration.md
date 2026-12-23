# Integration, saves, co-op and world rules

[Headway](README.md) · [Progression](Progression.md) · [Field Journal](Field-Journal.md) · [Outings](Living-World.md) · [Playtests](Playtests.md)

Design contracts for future implementation. Names describe responsibilities, not shipped interfaces. Preserve [Guide 43](../43-EXPANSION-INTEGRATION.md), [native UI](../53-WAYFINDER-II.md) and the existing Core integration path. Keep solo play offline. Admit small additions through the current owners.

## Who decides what happened?

| Owner | Supplies | Headway may derive |
| --- | --- | --- |
| Genesis Core and world persistence | Stable world and entity identity, authoritative commands, versions, recovery and shared rule revisions | Event references, compatible history and a safe return |
| [Explorer’s Journey](../37-EXPLORERS-JOURNEY.md) | Personal observation, revealed cells, landmarks, trail breaks and instrument evidence | A possible question, visited link, comparison or trip |
| Wayfinder and [Field Camera](../31-FIELD-CAMERA.md) | One private journal adapter, native reading and editing, existing original image and capture metadata | Linked spreads, selected views, optional framing comparisons |
| [Homestead](../40-HOMESTEAD.md), [Ingenuity](../41-INGENUITY.md) and [physical engineering](../45-PHYSICAL-ENGINEERING.md) | Building identity, geometry, permissions, plans, actual loads and outputs | Milestones, experiment comparisons and revision links |
| [Driftwood](../42-DRIFTWOOD.md), [Tether](../62-TETHER.md), movement and flight owners | Effective configuration, conditions, relevant action, result and recovery | Familiar situations, route options and technique notes |
| Landscape, ecology, time, weather and history owners | Observed phenomena, dates where supported and authorized public changes | Seasonal comparisons, credible clues and historical context |
| Inventory, materials, terrain and crafting owners | Stable definitions, stock, location, manufacturing ability, receipts and actual yields | Estimates, material provenance and reproducible methods |
| Existing input, accessibility, character and co-op owners | Remapping, focus, equipment, compatible posture, audience, consent and recovery | Reversible reading, invitations, contributions and selected sharing |

Headway specifies how validated experiences become personal knowledge, optional familiarity, linked ambitions and memories. It owns no parallel physics, skill economy, map, item catalogue, photo library, save service, journal window, input stack or network authority.

### Related designs under review

Use the current admitted revision at integration. These references describe proposals and dependencies, independent of delivery status.

- [Ink & Earth #92](https://github.com/Kgray44/The-Unwritten-Lands/pull/92) informs ink, page motion and accessible presentation. “Continue” loads an existing journey. Reading Chronicle history never loads a save.
- [Kestrel #95](https://github.com/Kgray44/The-Unwritten-Lands/pull/95) and [Under Sail #99](https://github.com/Kgray44/The-Unwritten-Lands/pull/99) supply flight and sailing outcomes. Respect assisted controls, separate practice from a real journey and compare like conditions.
- [Effortless Realism and Quartermaster #100](https://github.com/Kgray44/The-Unwritten-Lands/pull/100) and [Artisan #102](https://github.com/Kgray44/The-Unwritten-Lands/pull/102) supply convenient actions, material custody and manufacture. Use a real authorized transaction for any stock change.
- [Touchstone and Traverse #107](https://github.com/Kgray44/The-Unwritten-Lands/pull/107) govern compatible reading poses. [Hanami #108](https://github.com/Kgray44/The-Unwritten-Lands/pull/108) supplies a potential seasonal photography route.
- [Earthworks #109](https://github.com/Kgray44/The-Unwritten-Lands/pull/109) owns terrain changes and displaced stock. [Weatherglass and instrumentation #110](https://github.com/Kgray44/The-Unwritten-Lands/pull/110) distinguish measured conditions, forecasts and confidence. [Causeway #111](https://github.com/Kgray44/The-Unwritten-Lands/pull/111) supplies routes and transport comparisons.

Until available, hide dependent actions, preserve historical links and use supported observations. Prototype or developer practice events remain separate from the live world's history. No requirement to integrate every proposal before the ford outing.

## Smallest useful data contract

Use the existing owners' versioned adapters. The following are conceptual records. Keep authored text apart from authoritative evidence. Carry format version, stable identity, revision, scope and provenance on every durable record.

| Record | Minimum meaning | Invalid or absent input |
| --- | --- | --- |
| Evidence | Source domain, stable event and subject, world GUID and generation fingerprint, sequence, outcome, eligible observer or audience, valid time and conditions if known | Reject wrong scope or malformed values. Keep absent measurements unknown |
| Observation | Profile, evidence reference, observed place or object, method, actual visit versus reported information, time basis, optional authorized print reference | Never infer a visit from a plan, a friend or the world generator |
| Technique or familiarity | Activity, meaningful situation, demonstrated or taught basis, remembered choice and relevant equipment revision | No passive entitlement. Recheck a preset against current equipment |
| Page | Owner, kind, ordered text and sketch blocks, optional links, source, visibility, creation and edit revisions | Retain text and unresolved references with a clear unavailable state |
| Ambition | Player intent, optional stages, linked site, design revision, collaborators, notes and estimate source revision | Stale estimates require refresh. A plan reserves nothing |
| Trial or plan | Design identity and revision, source, changed inputs, assumptions, conditions, units, outputs and validity | Refuse false comparisons. Preserve the earlier trial |
| Chronicle entry | Eligible event reference or manual memory, ordering, calendar if known, captions, image and historical snapshot references, author and visibility | Use chronology without invented dates. Respect removal |
| Shared selection | Explicit audience, allowed fields, selected revision, view or copy rights, author, expiry or revocation state | Deny missing permission. Never expand a link into private content |

A player may save a general design for reuse where allowed. Keep visits, locations, object references, personal history and local familiarity scoped to their profile and world by default. Import a portable design only by choice. Strip world references and revalidate definitions, physics settings and prerequisites in the destination. Importing cannot transfer custody, a visit or a demonstrated outcome.

## From an action to a memory

1. The domain validates the action on the host or in standalone and commits its change once. For a purely personal observation use the existing local observation path. Do not send private writing to the host.
2. Receive the smallest eligible fact. Check scope, supported version, source, sequence, access and audience **before** deriving text, thumbnails, search keys or map links. No client can claim shared output by editing a note.
3. Use stable source identity and event identity per world and recipient for duplicate suppression. A repeat delivery updates no counts. A later distinct experiment may link to the same subject. A repair after demolition must distinguish retained identity from a replacement.
4. Resolve references against authorized data. Keep observed, inferred, taught, planned and demonstrated facts distinct. Validate units and finite values. Reject stale revisions for mutations. Reconcile gaps from the responsible owner's snapshot without inventing missing history.
5. Derive only enabled suggestions and memories. Coalesce equivalent situations. A partial failure can create an observation, never a false success. Store private edits with conflict detection and a recoverable draft.
6. Persist through the existing boundary and refresh affected links. A journal failure cannot repeat or roll back a successful world transaction. Resume from the last safe sequence and handle redelivery idempotently. An offline gap with no evidence stays a gap.

**Example.** A host accepts a bridge completion once. A reconnecting builder sees one project change. A visitor can see the bridge when they arrive. Their first personal crossing has its own evidence. A distant friend sees no unexplored coordinates. A personal caption can be removed without removing the bridge, the builder's record or the fact that the bridge exists.

### Storage and compatibility

At the reviewed baseline the [journal reader](../../Source/UnwrittenLands/UI/WayfinderJournal.cpp) handles short Notes-v1 records. Its latest-note reader checks up to 1,024 bytes, 180 text characters and a single line. Preserve old records and cancellation behavior. Introduce versioned long-form blocks and stable links within that private adapter. Never squeeze an illustrated page into the legacy line, append image data to a waymark or assume an album filename uniquely identifies a photograph. The existing [editor fixture](../../Source/UnwrittenLands/Equipment/Tests/FieldJournalTest.cpp) is a starting regression check only.

- Read older notes without destructive conversion. Validate before writing, migrate with a recoverable original, and support repeat migration after interruption. Keep an unsupported newer record intact and read-only. Keep old unscoped material in a private legacy view until explicitly associated.
- Write recoverably with revision checks. Keep an earlier good version when interrupted or out of space. Preserve an unsaved draft with a clear retry path. Never discard edits silently. Handle Unicode, multiline text, extreme sizes, duplicate titles, broken links and missing images.
- Scope async reads and thumbnails to the profile, world and current view generation. Cancel on leave, profile change or close. Never display results from an old view. Paginate, cache bounded previews, index incrementally and avoid synchronous album scans or per-frame simulation logs.
- Keep compact event summaries and optional historical snapshots. Bound automatic capture and expose storage management. Preserve authored pages, original photos and selected keepsakes. Rebuilding a search index must honor deletion and suppression, including on restore. Never retain deleted private content as a public event.
- A rollback, world fork or changed recipe must never silently transplant facts. Preserve older private history with origin and an incompatibility notice. Reconcile valid references against the selected world revision. Keep missing subjects readable as history. A return link uses the existing safe travel rules.

## Co-op without catch-up

| Scope | Default | Example |
| --- | --- | --- |
| World development | Shared according to access and actual visibility | A dock stands for everyone who reaches it. Use and editing permissions remain separate |
| Knowledge and discoveries | Shareable by deliberate selection | A friend accepts a drawing or a reported landmark without receiving a personal visit |
| Mastery and memories | Personal | The guest records their own flight, learning and photos |

A new guest in a mature world can borrow a valid glider, enable assistance immediately and fly with a friend after ordinary fit and safety checks. A gardener, naturalist and engineer can collaborate without picking classes or repeating one another's work. Credit contributions from actual participation and invited attribution. A later visitor may have their own first. Never expose absent players' private activity through a shared summary.

Preview exactly what another reader will receive. Default to private. Choose an audience and fields independently for text, identity, location, drawing and image. Omit embedded metadata, hidden links, file paths, coordinates and thumbnails unless explicitly allowed and supported. A photo may visually identify a place even after metadata removal. Explain this before export. Ask before including another person's identity or private work. Never equate a relationship, pose, shared seat or host role with consent.

A temporary reading ends on dismissal, revocation or disconnect. Revalidate on reconnect and on every linked selection. A third player inherits nothing. Explain that a deliberate durable copy or export may survive revocation before allowing it. Resolve concurrent edits by revision and preserve both drafts on conflict. Revoking an invitation removes future access without deleting anyone else's independent work.

## Settings through one existing settings path

Offer discoverable presets, individual controls and optional detailed explanations in the shared settings system. These are suggested groupings. Show scope, effect, default, dependencies and a reset action. Resetting preferences preserves all work.

| Scope | Default direction | Available choices |
| --- | --- | --- |
| Personal guidance | Quiet, relevant observations | Silent, gentle or detailed help, pinning, topic suppression, optional achievements |
| Personal learning | Natural familiarity and convenient repeats | Disable recognition, manage remembered setups, choose manual or assisted handling per activity |
| Personal journal | Private, manual writing always available | Automatic firsts, optional comparisons and anniversaries, media retention, export choices |
| Presentation and access | Existing accessibility and input preferences | Scale, contrast, motion, sound, alternative input, text descriptions |
| World pacing | Generous natural play | Resource availability, preparation convenience, meaningful process duration and optional challenge |
| World consequences | Recoverable setbacks and protected lasting work | Disclosed expedition risk, damage, rescue, unattended simulation and construction permissions |
| Creative play | Explicit world choice | Unrestricted supported tools, materials and plans with appropriate shared editing controls |

The host owns shared rules and explains material changes before they take effect. Record the relevant revision for comparisons. A host cannot enable sharing of a private journal. Accessibility remains local and available at all times. Creative access never exposes private records or silently grants personal visits. Preserve authored work when switching rules. No preset should introduce timed attendance, XP requirements, forced combat or resets.
