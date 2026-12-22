# Reverse material lineage, December 22

The existing exact member history now supports a reverse query against the same immutable archive. An item can be followed after leaving a virtual stack through subsequent crafting and custody. The query is bounded to the supplied authorized in-world archive; it fails closed on missing or conflicting parent records, validates exact item/event references and chronological order, and never fabricates an unused finding from incomplete data. No new ledger or item grants.

The temporary solo Material history workshop now exposes a collapsible used-material history view, including exact original gathered source, place, measured length where known, and a link to select the actual basket containing it. This is an opt-in practice profile, not the persistent world inventory.

Verification: red test reproduced missing reverse query; strict MSVC IndividualHistory and MaterialPracticePage passed, then all 85 Kestrel/Artisan/Quartermaster/Integration portable suites passed. Tests cover an exact consumed twig, unrelated member, transport ancestry, malformed and incomplete archives, authorization, deterministic archive order, and reverse trace after journal reload. Native actual menu qualification now requires clicking the used-history row, reading twig #103/tree #4003 and selecting basket #800 without altering stock; native result awaits package qualification.

Core tracker handoff: Artisan and Quartermaster are beyond portable-only qualification (Build 203, all ten native feature processes passed including exact stock history and physical bank/restart). Retain overall production estimates as provisional; next real native gate is the new reverse-history UI and broader world integration remains independent work.
