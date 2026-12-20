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
