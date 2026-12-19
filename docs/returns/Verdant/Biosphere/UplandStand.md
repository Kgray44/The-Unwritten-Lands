# First opt-in 205 patch • adapter return

**Ready for Core.** 156357f0 on top of [the connected replay](Connected.md). Core basis 242e454b. Use only the source diff for these twelve Biosphere headers.

- Connected.h, ConnectedPlan.h, PilotMasks.h, PilotWork.h, Regional.h, Succession.h
- PilotProof.h, RegionalUE.h, UplandTicket.h, UplandStand.h, UplandWork.h, UplandStandUE.h

### WHAT YOU WILL NOTICE IN THE GAME

**Prediction for the editor trial.** Compare the same fresh Uplands 205 route with `-ValleyPilot -ValleyForest` and those switches plus `-UplandStand`. From the origin look southwest into X and Y [−48,0) m, then return to the east walk. Mature maples at (−4.75, −7.58) and (−7.92, −10.25) are only 5.6° apart in projection. Inspect their silhouettes, ground contact and the opening edge. The group adds one Spire, two Whips, seven Vaults, three Switches, four Lanterns and 271 understory roots. The twelve larger trees require carriers. The 55-tree, 48-body, 1,010-herb opening retains revision 1.

### Core handoff

1. Grant one fresh editor development standalone trial after StrandPass, before any opening registration or append. Require complete original stock, early uploads matching their retained prefixes, both registered rock groups, no edits, other populations or pending footprints and the 17 m halo. Supply a unique nonzero build token and a nonzero footprint revision. Invalidate on changes even if all counts stay equal.
2. Under the existing stand owner create a heap-owned `Regional::FUplandStand`. Use `UplandPermit{Opening.Input,Token,FootprintRevision,CompleteStock,Unmodified}`. Advance with `Advance(S,*Job,Cleared,Permit,Start)` on existing visits. Keep the opening and stock frozen through pending states. On Ready borrow `Resolve(S,*Job,Cleared,Permit)` and consume the immutable result in this step. A null or failed extension preserves the original opening.
3. Only the separate RegionalBatch uses revision 2. Register its twelve transforms through the existing carrier loop with `TrunkCandidate(Region(Island),Row,*Art,Batch.Input)`. Keep the original three-argument opening call. Use the separate `Arbor::Pilot::StageUpland` from Arbor 4cb63837 with only these twelve verified ID-to-transform entries. Append extension herbs once after successful admission. Keep the carrier fallback during loads, Refresh on weather cadence and Retire before release. Core owns rollback, grants, scheduling and the writer.

### Evidence

**PASS** on the portable placement and display boundaries. Forward and reverse preparation each consumed 672 quanta over 16 tiles, 11,948 stock entries and 288 row validations. Five groups emitted IDs `1535f2d595dafd62`, trunks `431bdd1a25fec928`, full `eb94c5a86e079305`. Checks cover adjacent roots, habitat counts, changed tokens, masks, revisions, missing opening, malformed groups and poses, wrong proxy counts and late wet or unavailable contact on validation 287. No partial batch was exposed. The frozen opening resolved unchanged after each rejection.

Using the [connected replay environment](Connected.md), build UplandStand.cpp and run without arguments. On Ryzen AI 7 350 with MSVC /O2 /fp:precise, the forward run took 28.43 ms over 29 visits, peak 1.45 ms, and reverse took 22.86 ms over 25 visits, peak 1.10 ms. Job storage was 986,624 bytes. The 0.85 ms check is cooperative between quanta. These figures cover portable Advance loops only. Also overlay Arbor 4cb63837 UplandInputs.h and build its UplandDisplay.cpp with the Biosphere test include directory. **NOT RUN** here for Unreal compilation, in-game visuals, actual body registration, upload, package or network play.

**Separate terrain control.** With Terra dbff2d11 Ravines.h, RavineStock.cpp reproduced 205 producer 54530105, terrain 2d098083, 5,959 firs, 1,287 supported boulders, 1,073 shingle, 11,946 retained plants, 1,699 inside the opening index and 162 course points (170 with tail). The Uplands opening and extension gates rejected this different producer as intended. No terrain or save changes.
