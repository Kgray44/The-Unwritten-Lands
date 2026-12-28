# Atelier construction and recovery (ATL01)

**Status: design and prospective acceptance criteria. Related implementation has undergone separate source/model review outside this public snapshot; this document does not establish a shipped feature, native execution, physical contact, paired play, persistence, or owner acceptance.**

## Experience
Atelier is a separate creative workshop for exploring construction before spending real materials in the ordinary world. A player may open a new drawing, examine a site, choose structural, shelter, joinery and furnishing pieces, and keep or reopen their design. The normal world retains its own save and inventory. Leaving an unsaved workshop must present an explicit choice.

## Rules and ownership
Use the ordinary construction interaction and common support, opening travel, reach, collision, clearance and ownership rules. The workshop may use a bounded modeled kit in its own world only; it cannot grant actual harvested material, unlock ordinary-world assets or bypass structural legality. The map shows proposed geometry and measurements, not verified contact. Edits must be transactional, support undo/redo, and refuse an occupied or unsupported placement without losing a valid prior layout. Keep a separate site and save identity and validate restored geometry on cold return.

## Acceptance
In ordinary controls, confirm a new site, selection, rejected placement, supported assembly, cancellation, undo/redo, explicit Keep, re-entry and cold reopen. Compare the unchanged normal-world save and stock before/after. Require real rendered views and controlled physical interactions; portable plan checks alone are insufficient.

[Architect integration](Integration.md) · [Atelier project](../Atelier/README.md) · [Qualification](Qualification.md)
