# Compass · Persistence, permissions and recovery

[Compass](README.md) · [Registry](Architecture.md) · [Continuum](../Continuum/README.md) · [Fellowship](../Fellowship/README.md)

## Where a choice lives

| Scope | Examples | Storage and authority |
| --- | --- | --- |
| Device or output | GPU path, resolution, HDR, calibration, device-specific input curve | Local installation and matching display or input device. Retain a known working fallback for missing hardware. |
| Player profile | Controls, accessibility, category depth, camera, units, favorites | That player, including independent local seats. Keep private information outside the world save. |
| Character | Equipment presentation and gesture layout | Owning player by stable character ID. The world validates equipped objects and eligible actions separately. |
| World | Seed, creation recipe, seasons, supply, physical laws | World record under standalone or authorized shared authority. Persist a versioned rules snapshot and effective tick. |
| Server | Hosting, visibility, roles, admission, connection limits | Server or host policy. Replicate only the decisions and values a participant needs. |
| Session | One-use help, a photo override, temporary authorized test condition | Expire on action end, travel, leave or agreed boundary. Never promote silently. |
| Developer | Debug overlays and authorized fixtures | Local tooling or isolated test state. Shared effects still require authority. Strip unsupported actions from ordinary builds. |

A server can restrict an aid. It cannot rewrite personal units, controls, accessible presentation or social permissions. A private world cannot silently become public through a preset. Never send a guest's full profile to resolve one action.

## Durable choices

Store scope ID, schema and domain versions, base preset ID and revision, resolved baseline or recoverable reference, sparse explicit overrides and last confirmed revision. Keep presentation aliases outside stable identifiers. Retain the difference between inheriting a value and intentionally choosing the same number. Save canonical quantities at source precision. Include active laboratory conditions in a test checkpoint.

For older data, preserve existing behavior, migrate renamed IDs and units explicitly, map prior visibility names to the three choices once and fill only unset category rows from an older broad preference. New categories initialize themselves. Preserve valid bindings, display calibration and accessibility. Preserve unknown data for review without executing it. Refuse an incompatible shared simulation until its owner can migrate it. Explain local fallbacks.

Use an atomic replacement or recoverable journal per scope. Stage and validate before activating. Preserve the last confirmed revision. After interruption recover either the old or new complete record. Never pair a new physical state with old rules. If storage is full, tell the player what remains active, undo uncommitted changes and retain a safe retry path. Validate backup integrity before replacing a known working world.

## Shared transaction

1. Display the effective rules, permissions, modified-physics warning, experimental dependencies and material consequences before joining. Negotiate supported versions. A client unable to represent shared rules cannot silently simulate a substitute.
2. Submit a scoped diff with world identity, expected rules revision, operation ID and requested activation. Derive the actor from the authenticated session. Validate role, capabilities, dependencies and ranges on the authority. A guest may inspect an allowed value or request a change without committing it.
3. Reject stale edits with current values and offer a fresh comparison. Replaying an accepted ID returns its recorded result once. Reject the same ID paired with a different payload. Recheck authority if a role changes during preparation.
4. Prepare a checkpoint for consequential edits. Evaluate active tasks, sleeping bodies, distant regions and carried stock. Defer with an explanation or reject incompatible changes. A pending request can be cancelled before commitment.
5. Commit at the agreed tick. Persist the new revision, source, affected fields and accounting adjustments in the same recoverable transition. Broadcast the authoritative snapshot or ordered diff. Hold clients missing a revision until resynchronized. On lost acknowledgement, query the operation result before retry.
6. Rejoin with the latest accepted snapshot and pending state. Reject late replies from a previous world. Restore the visitor's own preferences on exit. Pause or resume time under the agreed policy exactly once.

## Timing and recovery examples

| Timing | Example | Required behavior |
| --- | --- | --- |
| Immediate | Music volume | Read back actual gain and restore on draft cancel. |
| Preview with confirmation | Output mode or HDR path | Keep a timed fallback. Revert on timeout, unsupported mode or startup after an interrupted trial. Never change OS or driver settings. |
| Safe tick | Bearing friction or gravity | Reconcile energy and affected tasks. Explain why a loaded mechanism prevents an immediate change. |
| Reload | Regional simulation or data rebuild | Preserve current behavior until reload succeeds. |
| Restart | Rendering backend capability | Mark requested versus active. Restore last known good if initialization fails. |
| Creation only | Land distribution | Offer a new recipe without rewriting an inhabited region. |
| Migration | State format or incompatible geography | Show affected records, make a verified backup and validate a compatible copy before adoption. |

When a display is unplugged, choose a verified safe output and preserve its previous calibration for return. When capacity shrinks, preserve every object and custodian. When a user revokes a paired gesture, stop the eligible interaction safely and require a new explicit choice. A previous preset or undo command cannot restore consent.
