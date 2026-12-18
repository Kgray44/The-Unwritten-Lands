# O11.7–8 · One reservation table for local views

Optimization · `codex/optimization-shared-view-budgets` · `22247bf` and `86333b2` on Core 077 `8212cf4`. The lead implemented the [shared replay](../../../Tools/Performance/Perception/SharedBudget.py). Fidelity reviewed camera swaps and locks. Optimization reviewed shared pressure, outstanding ownership and cancellation. Both checked the same synthetic meadow and beach split and return. [Previous per-view budget](O11-Budget.md).

## Why combine decisions?

Two cameras sharing one process and GPU can observe the same final queue slot. In the synthetic counterexample, seven of eight slots were already charged, with 6,142 MiB in use against an 8,192 MiB budget. Each independent decision admitted a different 1 MiB job. Accepting both would require nine slots and hit the 75% warning boundary. The combined replay selects one and blocks the second on both axes. Reversing input order gives the same result. No real allocator or queue was touched.

## What the producer must establish

* Use one trusted, complete O00 window and one O06 device history per local process, adapter and node. Supply one stable set of one to four local camera roles. Separate clients retain their own settings and resources. The caller must already union all authoritative, indirect and physical requirements, including those with no local camera.
* Bind O02 tickets and dependencies to globally unique, immutable ordinals within the world epoch. Preserve one entry per shared allocation, and separate entries for work actually repeated for each view. Never sum overlapping pass times. Work in the measured baseline cannot also be charged as a reservation. Limit the table to 256 items and each role to 256 claims of each kind.
* The strongest single discretionary interest score for a shared offer reaches [Budget](../../../Tools/Performance/Perception/Budget.py). Any required owner overrides discretionary claims. Keep outstanding jobs in the table until an explicit, trusted resolution confirms reclamation or transfer into the measured baseline. Missing, downgraded, reissued or prematurely removed draining jobs prevent spending. Re-entry during drain requires independent fallback coverage. The caller must revalidate the full live generation, serial, current owners and fences before acting on any advice.
* Scheduling is disabled by default. Separate quality advice requires unanimous opt-in, a common setting and current tier, intersecting bounds, no locks and a certified family-wide transition peak. Combine contextual protections across all views. Changing which camera sees the beach resets dwell even if the overall contexts are identical. A cut or gap withholds new advice. It cannot clear a warning or manufacture released bytes. Keep the existing O08 smoothing, pressure and cooldown policy.

## Results

**PASS** for 30 targeted cases, including 11 shared-view cases. Run `python -B -m unittest Tools.Performance.Perception.TestSharedBudget Tools.Performance.Perception.TestBudget Tools.Performance.Fidelity.TestAdaptive`. A reversing viewer retained its pending tile on the cancellation tick while the other optional job was nominated for cancellation. Required collision and shadow work stayed charged. The camera swap plus a missing receipt and a gap delayed the first allowed synthetic cloud-shadow step to 7 s and the next to 12 s. An opt-out vetoed quality advice while leaving explicitly requested preparation possible.

**NOT RUN** for real work or per-pass costs, released bytes, owner settings, user-visible changes, hardware speedup, network joins or multiplayer scale. The model retains at most one bounded outstanding table and one camera signature. No active engine state changes. Next connect measured O00 process totals to one read-only O02 ledger with distinct per-view draw costs and verified release receipts. Omit the two Python files for rollback.
