# Does a registered blade reach the jaw?

**Earlier source recipe.** The old lower-lip distance test can
select a grass blade that stays clear of the jaw. This concerns the
visible bite. It says nothing about food, consumption or persistence.

## Isolated comparison

With the original unmodified BrushWalk-147.glb on the approved shelf,
use Python and NumPy from a checkout with the matching Marram source.

```
python -B Tests/Wildlife/BrowseMouth.py BrushWalk-147.glb
python -B Tests/Wildlife/BladeContact.py BrushWalk-147.glb
```

Rotate the actual patch so one green blade leans in the direction of
a settled rabbit's nose. Test horizontal support, 43 phases of a full
chew and the lower strip of each of the three grass levels at rest.
The target yaw is zero. Move the whole patch relative to the mouth
to exercise near and far contact. No resident or blade is moved in
any game. Normalize patch size and height to the resident scale.
The jaw has 36 vertices, each following its single bone.

| Scale and ground offset | Placements within the distance limit | Definite misses | Crosses at all three levels | Flagged by a forward limit |
| --- | ---: | ---: | ---: | ---: |
| 1.00 and 0 cm | 373 | 99 | 65 | 47 |
| .93 and +.23 cm | 294 | 101 | 53 | 49 |
| 1.09 and −.37 cm | 286 | 101 | 35 | 51 |

A miss requires a separating plane between all jaw and blade vertices
at all tested times and levels. A positive example requires a blade
through an actual triangle section of the lower jaw at all levels on
one common sample. Other configurations remain unresolved. In the
unit-scale case for blade 10 with a 1.95 cm maximum nominal gap, the
nearest plane still separated the blade from the jaw by at least
12.91 mm. This does not rule out brushing the nose or whiskers.

A comparison rejects only outward-leaning radial placements where
every level is ahead of 14 cm at 2 cm height and beyond. The greatest
sampled jaw reach was below 13.87 cm, with no jaw point below 2.21 cm.
It caught 147 of 301 clear misses while retaining every positive.
The second and third rows use different scales, soil offsets and reach
samples. These are deliberately challenging placements, never estimates
of natural encounter frequency. This screen is unsuitable as a general
gameplay filter for tilted or turning animals, moving plants and partial
bites. Keep the full selection and normal fallback until measured.

## Registered walk

Use the Development Editor audit with the existing [RabbitWalk](RabbitWalk.md)
route and add -RabbitBlade -RabbitSward -RabbitBed -WildsAudit
-WildTravel. Use the installed reductions and the 0.15 cm threshold. Keep both no-food and feeding samples. For a registered
current selection the optional line following WILDS_NIBBLE gives the
grass transform in jaw bind space. It follows the actual submitted
joint and component scales without altering playback. No added queries
in ordinary play, player control, placement, ownership or save edits.

```
python -B Tests/Wildlife/BladeContact.py BrushWalk-147.glb --grid WildwoodMixedCm.bin --log BROWSE.log
```

The reader retains the original site, floor and alarm checks. It pairs
each submitted chew with the same frame, resident, time, instance and
blade, then independently recomputes the lip distance within .002 cm.
Each code gives near, middle and far tiers in order. X means a proper
edge/triangle intersection, - a separating plane, ? unresolved.
An all-miss result should prompt review of that pose before promotion.
For a visible miss, prefer a sniff to an unsupported chew. Preserve
the player response. Eleven deliberately inconsistent records failed.
The triangle reader uses the source jaw with measured transforms and
the three installed grass meshes recorded by `-RabbitSward`. Before
using that result for a new cook, run `python -B Tests/Wildlife/Sward.py`
with the full LFS asset present. An asset or table change requires a
fresh capture, comparison of all three levels and review of the new
fingerprints. The check does not run inside the packaged game.
It cannot certify actual render detail, wind displacement, grass material,
GPU visibility, game frequency or a released build.
