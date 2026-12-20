# Brush rabbit and the 454 approach

Private artwork on bc772835, no import or spawn. The [brush rabbit
account](https://animaldiversity.org/accounts/Sylvilagus_bachmani/) informed
the compact body, dark grizzled back, short pointed ears and subdued tail.
The game uses an existing sheltered retreat. These poses do not imply
excavation, new habitat or automatic concealment. Leave sight and movement
under the existing Wildlife and Relics checks.

## Reproduce

* `python -B Tests/Wildlife/BrushEnvelope.py` constructs the skinned study
  in memory. Four stationary clips, Listen, Duck, LowHold and Rise, with
  25 keys each. Ears fold before the neck fully lowers. Four foot markers
  stay in place. The recovery returns to the starting pose.
* `python -B Tests/Wildlife/BrushArch.py` also needs the exact V6 d139bcc9
  Git object already present. It reads the actual ArchBody.Chamber(0,0)
  definitions by pinned blob. No V6 files are copied or edited.
* In a separately admitted private trial, BrushBody.study(BrushBody.build())
  produces the glTF bytes for Core. It uses one vertex-colour coat and
  27 joints. BrushEnvelope.review(mesh, actions) checks already imported
  UE poses. Keep the studies out of ordinary play. Existing two- and
  four-action Pine bytes were identical before and after sharing the writer.

## Physical scope

At all 100 stored poses each of 1,660 weighted vertices was transformed
using the packed local rotation keys. 3,228 triangles. Maximum radial
extent 17.972 cm, maximum height 26.957 cm. LowHold reaches 20.52 cm.
For each scale, sweep a conservative enclosing box along the full axis
from feed at -160 cm to +52 cm, including every turn about local Z.
For each of the 20 capsule axes, the distance between the two enclosing
boxes less the capsule radius gives a lower bound on the gap. A positive
bound is sufficient for this check. Negative bounds refuse rather than
assuming clearance. The 19 cm rear ray also crosses the rear wood axis.
Introducing an extra obstacle at the lip, in the pocket or on the approach
refuses the passage.

| Existing candidate | Member scale | Minimum gap bound, cm |
|---|---:|---:|
| Wildwood 2712963596 | .961895 | 14.91 |
| Wildwood 1941026589 | .991051 | 14.38 |
| Wildwood 1394687182 | 1.005836 | 14.12 |
| Ridge 2388174875 | .967829 | 14.80 |

The full 1.06 scale cap still leaves more than 13.14 cm in this level
frame. This is a source geometry result. It excludes interpolation between
keys, locomotion lift, actual fitted tilt, observer occlusion, foliage,
support, world sweeps, live collision instances and physics. No Corrie,
vetoed Ridge, 451, old save or multiplayer grant. Verify the real routes,
backstop, blocked exits, re-entry and recovery in the V10 trial before
changing the active rabbit. A visible rabbit under a clear sightline
must remain visible.

## Curved motion and projected clearance

For the **original BrushBody only**, run
`python -B Tests/Wildlife/BrushPrism.py <RelicsBuild> <Live133B/Offers.csv>`.
This consumes the same signed claims as Relics d8110e14 and the d139bcc9
collision definition. It is an offline compatibility test for the low leg
from cc2a71f3. It supplies no host registration or animation selection.

WildMotion.h places the live pivot at 11.82 cm times resident scale, plus
0.12 cm bias and motion lift. Before mounting a trial, offset BrushBody's
neutral origin down by the scaled 11.82 cm **in the animal frame** from
that pivot. A floor-rooted rotation or using the current visual body
invalidates this test. No pitch, roll or yaw around that pivot changes
the distance to it. The largest sampled vertex distance is 18.030 cm.
For the unsampled part of a key interval add the worst chord bound of
each rotating ancestor, using its maximum link-chain reach and half
the rotation to the next key. Nonnegative normalized influences preserve
the maximum. The four resulting radii including 0.01 cm numeric allowance
span 17.799 to 18.768 cm. Same-size triangle interiors fit by convexity.

The check projects this sphere on each signed arch axis for every centre
from 63 cm outward to 52 cm inward. It includes both signs of lateral
error up to 1 mm, 18 mm terrain residual, and 0 to 1.56 cm of lift. The
20 wood capsules are checked separately. The minimum clearances in mm
for the uncompressed clips are

| Key | Guaranteed free region | Collision geometry |
|---|---:|---:|
| 2712963596 | 52.58 | 134.58 |
| 1941026589 | 39.84 | 121.84 |
| 1394687182 | 49.92 | 131.92 |
| 2388174875 | 26.08 | 108.08 |

A 7 cm offset stress case fails the region test. Each accepted low leg
starts within the tolerance and ends on centre. A halted leg retains its
current point. An interruption reversing to the pocket starts there and
also targets centre. Linear interpolation with travel in [0,1] preserves
that bound through repeated interruptions. A halted outdoor approach
has no low flag and returns to the ordinary admission checks.

Require actual stance, footprint and floor residual at every station,
source timing, centring, real obstruction checks, instance and generation
verification and actual player approach before activation. The bound
does not cover outdoor feeding or approach hops, changes to the art,
new motion clips, nonlinear blending, retargeting, fur, compressed
poses, other species or withdrawal into ordinary motion. Nor does it
establish ground contact, concealment, installed collision, save
restoration or network behaviour.
