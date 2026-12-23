# Compass · One definition per setting

[Compass](README.md) · [Storage and authority](Persistence.md) · [Integration](Integration.md)

## Data flow

A domain registers a definition. The registry validates the complete collection and indexes localized labels, units, synonyms and related controls. A resolver combines the appropriate saved layers with current capabilities. A view binds to the resulting record. Only a successful Apply or a defined reversible preview may call the adapter. The domain reports what actually took effect.

Keep existing engine, input, rendering and simulation owners. Compass coordinates their reads, writes, migrations and readback. A menu, hotkey, command, developer tool, world creator or automation request must reach the same rules. Never maintain a second copy of a physical constant in a widget. Hot paths read immutable snapshots at their appropriate frame or simulation boundary.

## Definition contract

| Required group | Fields |
| --- | --- |
| Identity | Stable namespaced ID, schema version, domain owner, migration aliases, stable enum IDs. Labels are localized separately. |
| Meaning | Type, canonical units, precision, valid set or bounded range, increment, factory default, contextual recommendation, realistic source where applicable. Specify why a field is automatic. |
| Discovery | Category, activity, minimum view, experimental flag, synonyms, search examples, related IDs, quick access eligibility, accessible control and narration. |
| Help | Plain description, direction of effect, example, costs and evidence, interactions, conflicts, failure and fallback messages, optional diagram or calculation. Use explicit unknowns. |
| Scope | Storage owner, authority, replication policy, privacy class, portable fields, preset and lock eligibility, override and reset semantics. |
| Behavior | Availability and dependency predicates, expected side effects, valid transitions, timing, migration, preview, prepare, commit, cancel, rollback, readback and verification fixture. |

Support booleans, finite quantities, enumerations, bindings with context and device, colors, ordered lists and structured groups with per-field validation. Use atomic groups where values depend on one another, such as display mode and refresh rate. Bound collections and imported data. Reject invalid ranges, nonfinite quantities, unknown units, duplicate writers, missing owners, unresolved references and dependency cycles. Keep an invalid new control unavailable and explain the fault in diagnostics.

### Worked definition

Proposed data for an admitted bearing model. The identifier remains stable across menu changes.

```json
{
  "id": "World.Engineering.Mechanical.BearingFriction",
  "version": 1,
  "owner": "Ingenuity",
  "category": "MechanicalEngineering",
  "type": "enum",
  "values": ["disabled", "simplified", "material"],
  "default": "material",
  "view": "expert",
  "scope": "world",
  "authority": "worldAdmin",
  "timing": "safeSimulationBoundary",
  "requires": ["mechanicalSolver", "bearingModel"],
  "search": ["bearing", "friction", "drag", "resistance", "losses"],
  "help": "bearingLosses",
  "adapter": "bearingLossModel"
}
```

This is a definition excerpt. The registered help, adapter, migration and tests must resolve before exposure. Explain how lower losses affect input torque and heat. If the bearing has no material data, show why the material model is unavailable. Changing the law requires experimental authorization. An adapter cannot silently substitute a different model.

## Resolution and application

1. Resolve the correct scope. Begin with a versioned factory value, then an explicitly selected base preset, sparse saved overrides and permitted one-use choices. Apply host restrictions, actual equipment, hardware capabilities and safety constraints. A solver reads its world value directly. A personal layer cannot override it.
2. Keep requested, proposed, effective, pending and last confirmed values distinct. Record the winning source, restriction reason, revision and timing. An inherited value that happens to equal a deliberate override has different reset semantics.
3. Create a draft against the observed revision. Expand dependencies in order and compute the complete change list. Ask about conflicts. Merely focusing a row may never run a command, spend resources or disclose a landmark.
4. Prepare adapters and rollback snapshots. Validate again against current state. Preview only reversible effects, then apply the agreed group through its owner. Keep one Apply surface. Explicitly split unrelated transactions with different authorities or activation times before consent. No hidden partial success.
5. Read back actual values, persist the accepted group and notify subscribers once per revision. On failure restore the prior complete group or recover from the journal before resuming. Label queued values until confirmed. Revert previews on cancel, lost session, travel or disposal.
6. Report why a locked control is unavailable, what still works and how to reach its prerequisite. Do not render unsupported proposals as working toggles.

**Example.** A player requests automatic sail trim. The host permits manual controls only. Show the stored request and effective manual choice with the reason. Leaving restores the request. A stale host reply cannot overwrite the local profile or apply a delayed tack.
