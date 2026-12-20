# Swimming between banks

Run `python -B Tests/Wildlife/BeaverWater.py` from the project root
with NumPy and the local [pinned source](BeaverMotion.md). The check
applies the original inverse bind matrices, all four weights after
normalization and the [swimming motion](BeaverPaddle.md) at 96 phases
to all 235,438 vertices. The leading centimetre of the muzzle in the
neutral pose identifies the same 274 vertices throughout. The paddle
test uses the distal portion behind Y = −35 cm, classified by strongest
influence. Neither region is an anatomical determination.

At zero pitch the lowest point of that muzzle group is 5.03 mm below
the highest rear foot over the cycle. A steady level waterline cannot
separate them. At six degrees nose up the gap is 82.36 mm. Placing the
water plane 37 cm above the model pivot leaves at least 39.18 mm of air
and 43.17 mm over the rear feet at these samples. The lowest skin is
36.05 cm below water. This supports screening for a 42 cm minimum
distance from the centre surface to the bed and at most 15 mm of
surface variation. It does not prove that the posture floats.

## Channel screen

In a standalone Development Editor run add `-WildsAudit -BeaverWater`.
On recipe 8, Survey reads at most 128 existing reaches and at most 27
points per reach from Confluence. The nine cross sections extend 168 cm
each way along a fixed heading through the midpoint. Each is 60 cm wide,
with samples at both edges and on the centreline. This allows room to
examine a two metre stroke. WILDS_WATERLINE records counts and
WILDS_POOL course rows also report residual and minimum depth relative
to a plane fitted through the centre with the two measured secant slopes.
Those readings are diagnostic only. The original level test still gates
the physical screen. WILDS_PADDLE lists at most five candidates. After the water test, a
single oriented box covers the full straight sweep from 40 cm below the
centre waterline to 18 cm above. It tests the same Pawn channel blocked
by the registered dugout hull. The count is valid for that instant only.
A future boat movement or a tree registered later would require a fresh
check. Exclude this diagnostic
from performance measurements. It has no effect on the population.

## Shorter stroke

Run `python -B Tests/Wildlife/BeaverShoal.py`. Reducing the rear swing
to 70 percent and setting the waterline at 34 cm left the sampled muzzle
and rear feet on opposite sides of the plane by over 35 mm each. At the
96 original and 96 intermediate phases the lower extent fell from 36.05
to 30.84 cm. Rear travel dropped from 13.07 to 9.86 cm. Thrust has yet
to be measured.

Hare157D sampled 128 Wildwood reaches. Five met the 42 cm centre
criterion and had all 27 water samples. None passed the flat screen.
Against the fitted plane only course 129 would clear 37 cm while keeping
surface error within 15 mm. Its reported depth was 37.83 cm and its
maximum residual was 6.5 mm. No tilted collision test ran in that build.

The follow-up WILDS_SHOAL screen retains the centre filter. It requires
a combined grade no higher than 0.11 and uses the measured plane normal
for the 37 cm minimum depth and 15 mm surface tolerance. Each qualifying
reach gets one additional Pawn overlap query along the sloping channel,
34 cm below to 20 cm above the plane. WILDS_SHOAL_SUM reports candidates
before and after that query. The evenly spaced measurements do not cover
every corner of the rotated volume.

With `-BeaverPassage` on the same route the first open short-stroke
candidate gets a second independent grid. Its 17 by 5 water queries
extend 1.74 m along and 35 cm across each side of the tilted plane.
Run `python -B Tests/Wildlife/BeaverPassage.py LOG` after closing the
editor. The reader recomputes the frame, bed and surface offsets, plus
the effort along and across the stream relative to the measured current
at all 85 points. Two 0.96 s strokes over 2 m define a trial speed.
There is no assumption that the animal can sustain that speed.

## Animation review

`python -B Tests/Wildlife/BeaverReach.py` prepares an in-memory
17,849,296-byte derivative of the pin in [BeaverMotion](BeaverMotion.md).
Only the swim loops and their recovery clips are selected, with the
original mesh and four influences per vertex. The 50 Hz grid carries
244 keys across four actions. A neutral endpoint is insufficient
evidence for climbing out onto any particular bank.

For an isolated editor review write the result of `assemble(source)` to a
new private project at `Local/Fauna/BeaverReach-158.glb`. Run NativeDraft.py
with `-WildDraft -BeaverReach -RenderOffscreen -unattended -SaveToUserDir`.
Require BEAVER_REACH for each role in both source and compressed modes,
BEAVER_RIG and BEAVER_DRAFT, with clean shutdown. The displacement bound
uses the furthest original vertex influenced by each joint. It assumes
unchanged weights, not yet verified after import. No game registration,
saved asset, visual review or movement authorization follows from this.

## Side view and channel replay

Native158A **FAIL**. UE 5.9 read the 48 intervals of each swim as
47.965 and omitted both loops. The private importer now aligns to the
closest frame boundary. It still checks the exact key count, joint
hierarchy and transforms at every source and compressed key.

Run BeaverViews.py in a fresh copy of the private review project with
the above flags and `-BeaverSide`. For the second copy, generate
`Local/Fauna/BeaverCoat-158.glb` using BeaverCoat.correct() from the
repository root, and add `-BeaverCoat`. The original file stays intact.
The correction redistributes some limb influence to the hips and chest
at 180,382 vertices. Positions, face order, materials, skeleton and all
four clips are unchanged. Preserve the derivative as an isolated study.
Verify each run with `python -B Tests/Wildlife/BeaverReview.py LOG FOLDER`
using Profile/Saved/BeaverViews for FOLDER. Only use PNG data through
the final IEND chunk. Unreal left extra bytes outside the image.

Native158B and C **PASS** for 44 joints, all 244 keys in both modes
and 60 distinct 1280 × 720 frames each. The two colours behind the
body show the water plane. No stream or water surface was rendered.
The control has a sharp fold under the belly and a dark split at the
shoulder. At the same two stroke phases the revised belly stays rounded.
Fur still streaks along the flank and the forefeet tuck tightly together.

```
python -B Tests/Wildlife/BeaverShoal.py --coat
python -B Tests/Wildlife/BeaverPassage.py FIRST_LOG SECOND_LOG
python -B Tests/Wildlife/BeaverLane.py FIRST_LOG SECOND_LOG
```

Browse158A and B used `-WildsAudit -BeaverWater -BeaverPassage`.
Both measured course 129 with 85 wet samples. The 258 screening reads
and 85 follow-up reads total 343 per survey, outside performance runs.
Only downstream travel was modeled. The flat screen passed
zero lanes. The inclined box cleared one. The minimum measured plane
depth was 37.089 cm and peak surface residual was 6.829 mm. Over two
metres in 1.92 seconds, estimated relative advance varies from 0.162 to
0.421 m/s with up to 0.079 m/s of transverse correction.

The offline skin replay uses both lateral conventions and the extreme
sampled heights at each cell's four corners. Under convex interpolation
the shorter stroke left 8.19 cm under the lowest vertex and 6.37 cm
above water at the muzzle group. The full stroke left 2.95 and 3.37 cm
respectively. This uses ideal source poses, measured samples and a fixed
speed. It cannot prove the actual stream follows that interpolation.

A passing sample is still missing continuous bed and surface clearance,
future obstacle checks, signed bank access, current-relative
travel and an occupied escape route. No habitat, litter, tree or terrain
change is implied.
