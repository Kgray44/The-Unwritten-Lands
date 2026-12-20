# From a fallen spruce to a standing tree

## What changed

The original six-action crossing ends on the bank. The extended squirrel
turns 88 degrees in place, bounds four times, springs onto the neighbouring
spruce and pauses to look. In the interrupted run the walker appears
during the first leap. The existing hearing and sight decisions control
the two departures. The path after landing is fixed. A failed sweep
withdraws the preview. No new home is registered.

This is an unattended standalone Development Editor test at Wildwood
845b1ddb. The same 22 ground plants, fallen tree 9537249463941399647,
living 101 parent 876185976927 and existing population of 38 are required.
The camera is fixed across the escape path. The original visibility probe
still identifies the log. The second camera remains over that log, so
these views cannot serve as a paired optical test.

## Evidence and controls

* PineBack156A failed before motion. The base Spire model is absent at the
  registered parent. SpireFor splits the 1,183 lowland stems into 399
  Pennon, 396 Drape and 388 Saddle instances. This parent is Saddle 255.
  Require the exact visible component and transform against the physical
  tree during the entire return.
* PineBack156B used the original animation on the actual display. The
  closest points around the hind joints were 3.786 and 1.821 mm away.
  The retained original in PineContinuation is the negative control.
* PineBack156C used the adjusted catch. The two hind targets move inward
  by 3.1 and 1.1 mm. The 24 Hz run exactly matched the 247 held samples
  on the fallen tree, all previous player cues and the two takeoffs.
  The smallest sampled terrain clearance during the return was 0.204 mm.
* PineBack156D uses 60 poses per motion second on the same 24 Hz clock.
  The 190 poses include the original 95. This is slower playback with no
  walker. The smallest sampled terrain clearance was 0.193 mm. Both runs
  measured 0.638, 0.595, 0.826 and 0.743 mm at the four paw regions on
  the tree. Each reader refused 27 damaged records.
* PineBack156E repeated D with r.MotionBlurQuality 0 for this capture
  only. Both runs logged identical poses, skin and grip measurements,
  cameras and ground plants. At frame 151 of the screenshot sequence
  disabling motion blur made the legs and brush discernible mid-bound.
  The coat is still very bright in direct sun. The capture dimensions
  are 1280 by 720. No internal resolution or cost claim.

For each return frame the diagnostic skins the 2,150 imported vertices and
reads the island floor at their XY. During the final rest it measures the
nearest vertex within 4 cm of each paw joint against the loaded Saddle
LOD0 triangles in the grip band. These are unsigned CPU distances. The
source test checks the full skin for triangle crossings against the lower
Saddle section at the catch and two glances, including half keys. This
does not verify all rendered tiers, GPU deformation or intervals between
samples. The 24 Hz camera can miss the exact instant of foot plant.
These measurements are unsuitable for performance comparisons.

## Repeat

1. With the same Live133B and Fringe146C inputs as PineWindfall, run
   `python -B Tests/Wildlife/TestSaddle.py Live133B Fringe146C.log --export`
   with Tools/Verdant/Arbor and Tests/Wildlife on PYTHONPATH. SaddleBase.csv
   contains all 1,519 local float32 A31 Saddle faces intersecting the
   interval from -5 through 110 cm. TestSaddle.extract optionally rebuilds
   the same section from the original Arbor Canopy source. Never replace the source GLB in place.
2. Generate the two signed right-hand motion files with
   `PineContinuation.Link(PineWindfall.read(folder,log)).tape(rate,1)`
   for 24 and 60. Store as Local/Fauna/PineReturn-147.24frames and
   PineReturn-147.60frames. Do not use the contact-aligned timing variant.
3. Copy only the fitted PineSaddle-147.glb into an unused private Fauna
   project as Local/Fauna/PineReturn-147.glb. Follow PineSpring.md with
   -PineWindfallReview -PineReturnReview -SavePineDraft. Native156E
   validated 1,067 source poses and the same number of compressed poses
   with a 0.002502 cm maximum transform error bound. Keep the retained
   unapproved PineReturn147 folder separate from PineWindfall147.
4. Mount the private PineReturn147 folder at the corresponding Wildlife
   staging path. Use the PineGladeMotion flags from PineSpring.md, add
   -PineReturn and run each of the following in a new profile.

   * Add -PineChoice -PineApproach -PineListen and generate the CSV with
     `PineChoice.py --mode Interrupt --film --returning`. Check with
     `PineChoice.py --mode Interrupt --returning --check QUIET LOG` and
     `PineListen.py INTERRUPTED_CONTROL LOG 13 --returning`.
   * Add only -PineGladeDetail to the common flags and generate the CSV
     with `PineScene.py --detail --returning`. Append `--check LOG SHOTS`
     after the run to verify each rendered frame.
   * Run `TestReturnRead.py LOG` on each closed log.

Keep the next 50 cm of vertical travel out of this fit. The bole tapers.
The same offset cannot establish higher contact. Persistent occupancy,
selection of a natural return, upper trunk support, multiplayer and
ordinary Windows play remain unverified.
