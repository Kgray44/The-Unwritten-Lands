# Meridian integration · One record of each observation

[Meridian](README.md) · [Expansion contracts](../43-EXPANSION-INTEGRATION.md) · [Gameplay depth](../World-Rules/Gameplay-Depth.md) · [Field tests](Field-Tests.md)

## Division of work

These are design boundaries. Inspect actual adapters and admitted revisions before changing code. A proposal link identifies the intended collaborator even when the work is still outside main.

| Owner or proposal | Exchange |
| --- | --- |
| [Explorer’s Journey](../37-EXPLORERS-JOURNEY.md) and Meridian | Journey owns discovery, reveal, observed tracks, landmarks and readings. Extend those records with reductions, plans, chart layers, fixes and dated editions. Reuse EJ01–05 and EJ07–08. EJ06 keeps physical world interactions. |
| [Wayfinder](../53-WAYFINDER-II.md), [Ink & Earth](../82-WAYFINDER-III-INK-AND-EARTH.md) and [Headway](../Headway/README.md) | One native map, one existing journal backing store and one Field Journal. Link dated observations, optional ambitions, comparisons and prints. No compulsory discovery score. |
| [Field Camera](../31-FIELD-CAMERA.md), [Free Gaze](../32-FREE-GAZE.md), [Touchstone, Traverse and Embodiment](../Touchstone/README.md) | Validated photo references, shared equip/aim/stow and restore path, hands, body, cooperative table and book poses. No second view or consent system. |
| Core, Atlas and Continuum | World identity, coordinates, readiness, authoritative mutation, shared saves, clock, travel breaks and recovery. The Atlas world project supplies geography. Meridian’s atlas is the reader’s knowledge. |
| Odyssey, Verdant, Living Landscape, Living Wilds and Echoes | Stable features, ground, vegetation occlusion, visible wildlife evidence and dated historical clues. No hidden resource or ruin positions. |
| [Earthworks](../Earthworks/README.md) and [Causeway](../Causeway/README.md) | Share benchmarks, physical stakes, terrain revisions, road profiles and proposed corridors. A route suggestion cannot commit earthworks. |
| [Confluence](../33-CONFLUENCE.md), [Stillwater](../88-STILLWATER.md), [Driftwood](../42-DRIFTWOOD.md) and [Under Sail](../106-DRIFTWOOD-II.md) | Water, bed, current, time and vessel frames. Marine charts use the same measured conditions as the hull. |
| [Kestrel](../95-KESTREL.md) and Traverse | Flight envelope, launch and landing observations, mobility constraints and control priority. Never grant unexplored collision knowledge to the plotter. |
| Solstice, [Weatherglass and Ingenuity instrumentation](../Weatherglass/README.md) | Sky, calendar, visibility, station orientation, calibration, sensor time, signal quality and forecast uncertainty. Track prediction separately from measurement. |
| [Physical engineering](../45-PHYSICAL-ENGINEERING.md), [Keystone](../Keystone/README.md), [Artisan](../123-ARTISAN.md) and [Quartermaster](../115-QUARTERMASTER.md) | Standard parts, physical properties, common quantities and conversions, fabrication, repair, cargo, real light mechanisms and power. Reuse one instrument identity at the bench and in the field. |
| Fellowship, World Rules and accessibility | Independent profiles, local preferences, permitted co-editing, authorized installations and per-category assistance. Never replicate private settings to make a group chart. |
| Optimization, Radiance and audio | Bounded reveal, chart draw and export work, readable paper, phase-correct distant lights, spatial bells and equivalent nonflashing or silent cues. |

## Record and coordinate rules

- Bind personal records to local profile, world GUID and generation fingerprint. Include schema version, stable region, feature or station ID, observation ID, source class, observation time and relevant terrain, structure or water revision. Separate authored features, generated features and player marks. Keep identity through renaming and tile streaming.
- Use Journey’s island-origin metres, **north +X, east +Y**, vertical height positive up relative to a named datum. Use a versioned transform to regional coordinates when available. Rebase display positions only. Bearings use atan2(east, north) in degrees clockwise from north, wrapped to [0,360). A zero-length vector has no heading. Keep true, magnetic and grid readings distinct. East-positive variation adds to a magnetic bearing to obtain true. Do not invent variation or grid convergence.
- Keep raw and reduced observations linked. Store units, device and calibration revision, station, target, timestamp, valid range, pose, angular or linear resolution, reference frame, confidence, uncertainty, method, correction inputs and supporting observation IDs where applicable. Label a guess, derived value, measured value, report, forecast and current live reading distinctly.
- Each route holds ordered legs, transport, pins, intended departure, evidence references, estimate assumptions and gaps. Store the actual track in discontinuous segments. Each chart edition pins the selected observations and presentation at publication. Preserve a previous nickname or alignment where selected. Never recover hidden details by re-querying current world truth for an old page.
- Only the observation path can certify new geography. Validate equipment, vantage, visibility, target and time. Build a bounded reader-specific snapshot before contouring, drawing, deriving routes, searching, suggesting, exporting or estimating. Never pass an unrevealed heightfield, full seed manifest or private feature index into those operations. A player’s manual drawing may cross blank ground without revealing it.
- Staleness can follow elapsed time, a visible change, a subscribed station or an accepted report. A hidden revision may invalidate a live action server-side. It cannot expose a new dam, missing bridge or changed channel to an uninformed player. Revisit to confirm. Never overwrite dated observations with current values.

## Save, scale and recovery

Use the existing versioned journal adapter for personal records. Store public aids and permitted shared editions through Core’s authoritative world path. Refer to prints by validated ID. Keep large chart tiles and image bytes outside a waymark. Persist bounded observations and edits incrementally, regenerate disposable render caches and preserve explicit marks, named stations, track breaks and publication snapshots when simplifying old tracks. Warn before discarding saved work.

Use stable operation IDs for retries, idempotent merges, last-good recovery and explicit migrations. Old saves without Meridian start from proven Journey observations only. Quarantine incompatible worlds or malformed records, retain the original and offer safe recovery. A missing image keeps its caption and an unavailable indicator. Surface failed writes. Test rollback with the previous known-good profile and world copy.

Prioritize local marks, active sail legs and immediate camera input. Sample views in bounded increments. Cancel stale work after world changes. Clip before simplifying geometry, cache visible scales and invalidate touched cells only. A zoomed-out tile cannot join disconnected land across a gap. Size queues, old-history storage and frame budgets with Core using measured walking, gliding, co-op and long-journal runs. No blocking full-world scans, continuous second scene renderer or frame-by-frame replication of survey traces.

## Sharing and printing

1. Private by default. Choose recipients, region, date range, layers and fields. Offer a rough area instead of coordinates. Preview the exact outgoing content including names, precision, author attribution, timestamps and image references. Default off for personal notes, hidden camps, raw metadata and tracks.
2. Check world compatibility, ownership, read and write permissions, allowed bounds, finite values, text size, rates and revision on the server. Clip geometry and remove hidden attributes before sending it. A selected photograph requires separate permission and existing sharing support. Never send a local path or treat a private album ID as a public image.
3. Require acceptance. Record independent report provenance. Use per-stroke authorship, bounded temporary pointers and versioned operations. Merge independent strokes once. Surface concurrent renames and destructive conflicts with both drafts preserved. Reconnect with allowed committed edits only. A spectator sees the permitted public object, never a private sheet.
4. Leaving stops live pointers and edits. Revocation cuts future access to live material. Explain that a delivered copy, screenshot or printed sheet cannot be recalled. Check permissions again on reopening, gifting, copying or exporting. Strip hidden layers, metadata, comments, embedded paths and identifying fields outside the approved preview.
5. Render an approved snapshot in bounded tiles with cancellation, storage checks, safe filenames, collision handling and atomic finalization. Verify image dimensions, PDF page size, margins and calibrated scale at actual size. Include a scale bar for resized prints and warn about fit-to-page. On failure preserve prior editions, existing files and gameplay. No automatic upload.
