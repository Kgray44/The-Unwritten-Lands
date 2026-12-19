# Stand protection for the 1 m Cove trial

**READY FOR INTEGRATION** in the separate high-resolution trial. Core 642b9a75 and Terra 6bbc7009, including Terra's ValleyDetail.h, CovePatch.h, CoveSurface.h and CoveBoundary.h. Take only the CoveSurvey delta after 1fec8321. No activation, new plants, terrain edits, travel changes or save migration. Ordinary 110 stays independent.

## Capture in the existing stand owner

1. Include `Verdant/Biosphere/CoveSurveyUE.h` in the Editor Development test only. Use `Verdant::Biosphere::Regional`. Hold one `CoveCapture` per build. The owner supplies a nonzero uint64 BuildToken that never repeats across teardown, return or reload within the lifetime of any outstanding work. Advance the shared uint64 FootprintRevision before edits, movement or replacement of any covered population or external exclusion, even with equal counts. Never reuse the old ticket as the live check.
2. At the end of StrandPass inside `FStandTrial::Advance`, wait for the existing FPilot to reach Ready. Capture before Register, appending herbs, releasing the job or clearing any held arrays. Core must verify complete original stock and the absence of additional stand populations throughout the **closed** island-metre rectangle [31,113] × [−17,65], including intersecting objects centred outside it. The northern edge exceeds the pilot footprint. Never infer absence there from the 96 tiles. Unknown coverage rejects. Keep the source frozen.
3. Supply the current resolved origin ticket, Terra survey stamp and two explicit Core booleans on every visit. Take at most one quantum when the existing game-thread budget allows. Pending resumes at capture. Rejected abandons the detail proposal and preserves the ordinary stand path. Ready allows a single Take.

```cpp
const auto KeyNow = StandSurveyKey(Batch->Input, CurrentStamp, CompleteStock, NoAdditionalPopulations);
const auto Result = AdvanceCoveSurvey(Capture, KeyNow, *Job, S, Cleared);
if (Result == SurveyStage::Pending) return true;
if (Result == SurveyStage::Ready) PendingSurvey = Capture.Take(KeyNow);
```

4. Keep that result only after success of the same batch's carrier, display and herb commit. Discard on failure, retirement, terrain release or invalidation. Pass `Snapshot->Resolve(StandSurveyKey(CurrentTicket, CurrentStamp, CompleteStock, NoAdditionalPopulations))` into `Terra::Valley::Cove::SurveyInput::Stand` just before synchronous `BoundarySurvey::Evaluate`. Keep the snapshot alive until the call returns. Supply External independently, including other affected occupancy and the owner's treatment of streamed Meadow. Only a verified empty coverage may use a present empty span. The combined limit is 2,048. Never truncate. Core and Terra still own live water, full geometry identity, floor contacts, approvals, collision and rollback. Neither approval flag is issued by Biosphere.

The adapter reads the registered local boulder spheres with the same bounds transform as IndexRocks plus 20 cm. Stock tree protection takes the largest of 2.26 m, tilted Arbor support and projected capsule reach. The 31 held groups use RetainedRadius, with the original early prefixes counted once. Unexpected canopy or reef groups reject. Pilot roots protect support and offset proxy radii. Understory uses accepted spacing. All 96 habitat revisions and per-tile species counts must reconcile. Closed boxes remain full size, sorted without merging coincident objects. No actor, world, component or pilot pointer survives capture.

## Evidence

**PASS, portable MSVC C++20** with /W4 /WX /O2 /fp:precise and assertions enabled. Use a scratch tree of Core headers and Biosphere tests, the four Terra headers above, and this delta. Run `WalkReplay.py <scratch>/Tests/Verdant/Biosphere --pilot` from the checkout with the original history. Compile `Tests/Verdant/Biosphere/CoveSurvey.cpp` with include roots `Source/UnwrittenLands` and `Source/UnwrittenLands/Landscape`. The test accepts the ASCII output of Terra's CoveMask.cpp as an optional first argument. For the joint test place the unmodified prefix of Terra's Tests/Verdant/Terra/CovePatch.cpp up to but excluding `static void Verify(` in scratch Tests/Verdant/Biosphere/CoveBed.inl and define BIOSPHERE_TERRA_BED.

- The bounded replay read 4,123 inputs in nine visits of up to 512 transforms plus initial and final validation and one final sort. One local run took 0.1877 ms cumulative, 0.0744 ms peak, 65,808 bytes of snapshot storage and a 208-byte builder, excluding allocator overhead, input arrays, stack, Terra evaluation and rendering.
- All 743 boxes matched Terra's independent export exactly. Eight rocks, 60 stock trunks, 368 retained plants including 32 scarps, eight pilot trees and 299 pilot herbs lock 100 of 144 coarse cells. All 28 pilot trees and 872 herbs were considered. Reversing source order preserved the result. Four exact exterior touches entered, a near miss stayed out. Tests reject overflow, missing rows, unknown groups, invalid transforms, inconsistent habitat counts, changed grants, high-word-only token or revision changes, and replacement between completion and Take.
- Direct Terra evaluation over the reconstructed 129,673 vertices, 257,700 faces and 3,249 synthetic contact labels rejected absent external coverage, over-budget combined coverage and stale stamps. With a known empty external fixture, staging required both subsequent test approvals. The candidate had 130,042 vertices and 258,438 faces. The refined test station (57,40) was 37.09 m.
- The UE reader template also passed a separate local carrier check for prefix counts, lost and duplicate uploads, incomplete StrandPass, transformed rock centre, trunk and failed instance reads. This used stand-ins for the UE types.

**NOT RUN** in Unreal. The [prior pilot](Pilot.md) matched placement receipts despite different retained index counts (1,222 native and 1,245 replay). The portable counts, box list and synthetic contacts must never substitute for measured native coverage. Next trigger is Core's separate frozen capture and the live Terra gate. Inspect actual exclusions, time, station contacts, collision and matched traversal before promotion.
