# Provider boundaries for a shared household visit

**Status: design and prospective acceptance criteria. Related implementation has undergone separate source/model review outside this public snapshot; this document does not establish a shipped feature, native execution, physical contact, paired play, persistence, or owner acceptance.**

## Intended experience
The household owner supplies the current room, supports and occupancy; visit authority supplies authenticated principals and permissions; album owner supplies the exact approved edition; embodiment owns contact and pose. Presentation consumes those facts without granting them.

## Admission and acceptance
Require exact provider identity, generation, expiry, cancellation and current seat reservation. Reject missing or obsolete owner callbacks, duplicate attachment, inappropriate page grant and stale display. No persistent visit grant or second authority.

[Touchstone design](README.md) · [Companionship](Companionship.md) · [Integration register](../23-INTEGRATION.md)
