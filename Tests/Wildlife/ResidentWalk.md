# Ordinary Wildwood pine squirrel

## Find it

Enter solo Wildwood from the Valleys menu. Switch to first person, look
about 22 degrees left and 9 degrees down and watch the pale trunk about
ten metres away. Early arrivals may see the animal cross from a dark
trunk farther left. Raise the field camera, zoom in, take a photograph
and then walk towards the birch. Wind, time and your approach matter.

## What changed

The palette now points to the original PineBody squirrel from the
[Saddle import](Saddle.md). PineResident.py moves only a private copy of
the imported skeletal mesh, skeleton and opaque short coat into Wildlife/Pine,
and sets PineClimber on a copy of the current palette with the existing
stag preserved. The imported model's relative source name PineReturn-147.glb
refers to the reviewed PineSaddle bytes staged under that filename. Do
not reimport the earlier return variant. No movement clips, scripted path
or staged study asset is required by gameplay.

The native mesh has 43 bones and 4,128 triangles. Live climbing,
excursions, effort, attention and the existing ground and bark targets
drive it. The two pairs of paws share shoulder and hip travel, then each
limb folds independently. The original identity, observer centre and
distance fade remain. The mesh has no collider. Clear PineClimber, set a
custom species tint or pass -NoPineClimber to use the original drawing.
The shared palette applies to other populations too. Only solo Wildwood
was reviewed. There is one mesh detail level. The existing distant
update cadence still applies.

## Reproduction

Use a fresh Development Editor standalone profile at 1280×720, fixed
24 Hz, 1,370 CSV frames, 59 seconds. Keep -unattended -RenderOffscreen
-BookRoute -CoveMenuReview -WaymarkTest -VerdantRoam -WildsAudit
-WildTravel -LivingWilds -FieldCamera -FreeGaze. Follow the usual
Wildwood menu sequence through Enter at 528. The following CSV suffix
only steers the camera and uses player controls. It does not reposition
the pawn or change wildlife. Use the same suffix with -NoPineClimber
for the original. Record separate logs.

```
566:Input.+key V,568:Input.-key V,580:Genesis.BookRoute SecondTrunk,591:Input.+key B,593:Input.-key B,596:Shot,606:Shot,616:Shot,623:Input.+key RightMouseButton,625:Input.-key RightMouseButton,626:Shot,636:Shot,646:Shot,651:Input.+key MouseScrollUp,653:Input.-key MouseScrollUp,656:Input.+key MouseScrollUp,656:Shot,658:Input.-key MouseScrollUp,661:Input.+key MouseScrollUp,663:Input.-key MouseScrollUp,666:Input.+key MouseScrollUp,666:Shot,668:Input.-key MouseScrollUp,671:Input.+key MouseScrollUp,673:Input.-key MouseScrollUp,676:Input.+key MouseScrollUp,676:Shot,678:Input.-key MouseScrollUp,681:Input.+key MouseScrollUp,683:Input.-key MouseScrollUp,686:Input.+key MouseScrollUp,686:Shot,688:Input.-key MouseScrollUp,696:Shot,706:Shot,716:Shot,726:Shot,736:Shot,746:Shot,756:Shot,766:Shot,776:Shot,786:Shot,796:Shot,806:Shot,816:Shot,826:Shot,836:Shot,846:Shot,856:Shot,861:Input.+key LeftMouseButton,863:Input.-key LeftMouseButton,872:Input.+key RightMouseButton,874:Input.-key RightMouseButton,866:Shot,876:Shot,885:Input.+key B,886:Shot,887:Input.-key B,896:Shot,906:Shot,916:Shot,921:Input.+key W,926:Shot,936:Shot,946:Shot,956:Shot,966:Shot,970:Input.-key W,976:Shot,986:Shot,996:Shot,1006:Shot,1016:Shot,1026:Shot,1036:Shot,1046:Shot,1056:Shot,1066:Shot,1076:Shot,1086:Shot,1096:Shot,1106:Shot,1116:Shot,1126:Shot,1136:Shot,1146:Shot,1156:Shot,1166:Shot,1176:Shot
```

Run `python -B Tests/Wildlife/ResidentWalk.py ORIGINAL.log PINE.log`.
The full comparison needs equal census clocks. The distinct
`--encounter` comparison checks only resident 644628634 from the
36-second shutter through the end. Both require actual photographs.

* Red156C, first native pass. Peak reach miss 2.155 cm.
* Red156D, revised native pass. 38 home sites and 4,950 samples of five
  nearby squirrels. No measured reach residual at five decimals in cm.
  Shot 26 shows the head-down hold. The actual field print is shot 30.
  Red156E and F, original controls, started the census three frames
  earlier and six frames later respectively. Full comparison refused.
  D and E matched on 3,839 of 4,950 common samples. Both controls
  matched D on all 560 samples of the single encounter, including the
  alarm from 39.16667 through 42 seconds.
* Red156G, replace the Shot commands with one every frame from 644 to
  1,027 for the 16-second film. All 4,950 path samples match D. The
  capture occupied the shutter, so G cannot establish photography.
* The worker checks both arrival residents on the native body as well
  as the existing glade leader before publication. The two activation
  lines alone cannot demonstrate continuous tracking.

A mathematical sole target can disagree with actual fur, claws or the
displayed tree. Check close contact and shadow from another angle.
No whole-skin, GPU cost or multiplayer qualification is implied.
