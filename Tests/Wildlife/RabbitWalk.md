# A rabbit below the birches

Open Wildwood in solo play from Explore Verdant Valleys. From the arrival
point turn about 22 degrees left and look down about 9 degrees. Raise
the field camera before walking closer. Start at the squirrel and pan down
to the grass. One wild rabbit can feed just beyond the path. It also
browses elsewhere and flees an approaching person.

## Native body

RabbitResident.py stages the [BrushWalk](BrushWalk.md) original in a
fresh private UE 5.9 copy. The 21 study actions are checked during the
import. The game needs only the 27-joint skeletal mesh, its skeleton
and the opaque coat. The palette still carries both the Coastal leader
and the pine climber. The separate shelter study remains unapproved.

WildFooting uses the rabbit's own hop times, previous heading, current
ground triad, attention and feeding effort. Both ears respond to the
alarm. The forelimbs bend as the spine lowers to graze. On push-off,
resolve the old heading in the current sloping ground frame and swing
each hind limb laterally before solving the two links. Use a previous
grounded pose only on that same resident and takeoff, within 200 ms and
with compatible heading and bed. The slope under the head may already
have changed. The fallback projects the old direction on the current bed. Release the paws
into the tuck, then extend the front legs. A redirection in midair
skips the ground plant. This is a local visual response to the existing
animal, without new server decisions, population or colliders.

To restore the procedural rabbit, clear BrushRabbit on DA_WindwardFauna,
apply a custom species tint or launch with -NoBrushRabbit. The fitted
shelter trial has its own folded pose. The open-ground rig does not
override it.

## Looking for a blade

The native solo Wildwood rabbit uses the currently registered meadow
patches during a stationary feeding bout. It checks up to 16 instances
and 113 green blades per instance. Only rabbits within 12 metres of a player camera search.
The rabbit can turn its neck up to
0.34 radians toward a stem within 1.5 mm in model space at the predicted
jaw height in all three installed detail levels. Where none qualifies it makes
a shallower sniff. A moving or removed patch loses the chewing cue.
Local plant availability has no effect on movement, the number of
rabbits, food depletion or saves.

Repeat the native walk with `-RabbitBed -RabbitBlade -RabbitSward` for
the [mouth check](BrowseMouth.md). The matched old animation uses
`-NoWildBrowse`. For the longer watch, release W at frame 961. Aim
BirchSward at 1178, tap C at 1180, raise at 1208 and photograph at 1422.
Hold until 67 seconds. Keep the 24 Hz movement clock. Run
`python -B Tests/Wildlife/BrowseWalk.py LOG` on the closed trial log.
Look for WILDS_BROWSE followed by WILDS_NIBBLE on the same animal.
The latter measures the posed lower lip against the three resting
blade centrelines. Check the near view during a gust. The comparison
does not read the wind-displaced surface, shader visibility or a
player's view. An empty search can also mean missing meadow coverage.

`BrowseGrass.py` exercises the earlier 45-stem source model. The installed
reductions differ. `Sward.py` reconstructs 113 common green strips from
the live vertex and index records. `Forage.py` checks the searches and
`BladeContact.py` checks the selected strip at each jaw sample. For the imported
skin and the archived Wildwood 845b1ddb bed use the following local inputs.

```
python -B Tests/Wildlife/BrowseGround.py BrushWalk-147.glb WildwoodMixedCm.bin Red156D.log
python -B Tests/Wildlife/RabbitSoles.py BrushWalk-147.glb WildwoodMixedCm.bin Red156D.log --red
```

The first check uses both 8-bit and 16-bit weights, five neck angles
and 29 mouth samples over each of 63 recorded landings. The second
compares the moving ground frame with a held takeoff frame. Its cache
case assumes a valid previous pose at each launch. A short push can
fall entirely between two 24 Hz frames.

To check the terrain input in the Development Editor add `-RabbitBed`
to both routes, outside performance measurements. Use
`python -B Tests/Wildlife/BrowseBed.py WildwoodMixedCm.bin LOG`.
This compares the submitted body origin to the 4 m grid and uses a
separate live floor query below the posed lower lip. It measures one
jaw landmark. On the earlier Hare157D log add `--archived` for only
the centre comparison from rounded positions and effort. That grid
differed by up to 0.34 mm for the last approach of 712813770. Keep
the actual surface authoritative even for a difference this small.

## Checks

* Run `python -B Tests/Wildlife/RabbitReach.py`. The first sweep
  measures joint reach with the independent BrushRun solver. The second
  recomposes the loaded rear paws across straight and turning launches
  on planar ground. These checks omit skin and uneven triangle seams.
* Repeat the [ordinary walk](ResidentWalk.md) with pine and stag active.
  Move the shutter press and release from 861 and 863 to 808 and 810.
  Keep -WildsAudit -WildTravel on both runs. Use -NoBrushRabbit on the
  control alone. Run `python -B Tests/Wildlife/RabbitWalk.py CONTROL.log NATIVE.log`.
  Compare the same visit, positions, effort, alert, feeding and release.
  The limb residual compares submitted joint locations to pose targets.
  Inspect the visible coat and shadows separately. If visit clocks differ,
  retain the failed comparison. The separate --encounter option checks
  only the same rabbit from 36 seconds to the end, including the alarm.
* For close autofocus, replace SecondTrunk with BirchFoot and add
  -FieldFlock. The command only sets the player's viewing direction.
  Inspect FIELD_SUBJECT alongside the saved photograph.
* Use the [swimming screen](BeaverWater.md) separately from timings.
