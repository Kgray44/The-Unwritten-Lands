# Compass local profile lifecycle and reviewed restoration

Date: 2026-12-24. Source-only, gaming-mode work.

## Implemented
- Owner-identity-bound library containing up to 64 named local profiles. Create, rename, compare and duplicate are metadata actions; none switches an active profile.
- Duplicate preserves desired settings, immutable preset references, eligible pin/protection groups and explicitly retained unknown migration data. Existing history, recent views/searches and consent are not copied. Device/display/input calibration snapshots are copied only through explicit scope-identity selection.
- Owner selection is a reviewed ticket with expected library and target profile revisions and prior actual owner readback. Owner prepare, select, readback, rollback and durable persistence are mandatory. Stale tickets, different owner identities and unconfirmed operations do not activate settings. Unknown durability enters recovery rather than issuing another selection.
- Manifest uses two independently validated storage generations, bounded nested records and checksum, exact owner key, last-confirmed selection receipt, last-good readback. No activation occurs on startup from the manifest. Corrupt original pairs are preserved for recovery; optional expected generation rejects stale writers.
- Factory reset is distinct from returning to inherited preset baseline, even if an ordinary personal value numerically matches both. Category and history restoration generate review rows and stage selected values in one undoable draft; protected, private, experimental and world-rule values cannot be restored in bulk.
- Bounded named pin groups with duplicate/member/privacy validation, and private local change history for device-only controls without copying active native values into personal overrides or public export.

## Qualification boundaries
Portable Core.cpp and Profiles.cpp exercise owner-admission fakes with exact actual readback, wrong readback rollback, denied/stale tickets, uncertain durability, no auto-selection, duplicate isolation, alias quarantine/storage, corrupt/torn manifests, generation conflicts, history/pin controls and explicit inheritance semantics. Real native profile switching still requires a legitimate native per-player owner adapter and durable active-owner readback; the portable contract is not evidence that existing Wayfinder preferences have switched. No actual user preference files were read or changed by these tests.

Native Settings and owner adapters still require Unreal compilation, rendered/UI checks, persistence/restart and actual authority/capability verification after gaming mode.
