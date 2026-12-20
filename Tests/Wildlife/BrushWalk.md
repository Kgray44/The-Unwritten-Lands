# BrushWalk on the registered Wildwood 454

Single review slice against 175f5ccc, private and read only with respect to the game. This gathers the rabbit motion studies through d5dbe18c, extends them at the actual entrance and uses the centre reader from 587d6b6a. Take this slice alone for the original model. No Rear game patch or older motion branch is needed for this playback test. No imports, assets or registrations were made.

## Reproduce

Use Python 3.12 with NumPy for these offline readers. Supply the paired Wildwood Live133B files, unedited Den149G and Den149H logs, the original private BookRoute profile and its pre-load digest. The profile must still contain the restored saves. None of these are repository inputs.

```
python -B Tests/Wildlife/TestBrushWalk.py Offers.csv WildwoodMixedCm.bin
python -B Tests/Wildlife/ReplayBrushWalk.py Offers.csv WildwoodMixedCm.bin PROFILE PRE_LOAD_SHA Den149G.log Den149H.log
python -B Tests/Wildlife/TestBrushPass.py Offers.csv WildwoodMixedCm.bin
python -B Tests/Wildlife/TestBrushApron.py Offers.csv WildwoodMixedCm.bin
```

[InstalledWalk](InstalledWalk.md) and InstalledRestore.py describe the original editor route. First approach, step up while the rabbit is turning, move away, watch it resume. Travel back, approach again, change observer, withdraw the active cover and repeat the second visit after a real process restart. Keep the owner, player priority, explicit test switches, native bodies and running profile unchanged. Do not claim cover for 451 or any other 454 from this result.

## Bind only after review

Target key 2712963596, member 2218310907, event 10167019767438754, tree 876188467258. Require a fresh current registered 3303 instance, signed face 219108, unchanged authority and valid physical route. Bind to the existing RabbitPoint and RabbitYaw. Use the inward tangent, perpendicular and normal from RefugeGrade.support, with the relative signed heading applied **in that frame**. Keep the original size. Use the floor plus .12 cm and current lift along world up at the foot origin. Exclude the torso offset, additional pitch or clip root translation. The replay subtracts the 11.82 cm scaled torso offset from published centres. This is a model fit on collected gameplay data. No new behaviour is driving the pawn or rabbit.

* Two measured hops land 55 cm out, heading 22.7814° off inward. Use EnterFold over .12 s plus the actual .0329065 s turn. The rear pair steps while the front still carries weight. Forefeet follow as the head dips. For this turn, loading the front first left only .93 mm of spare limb reach. Reversing the order retained 9.35 mm or more, 8.96 mm over the independent angle checks. Chest yaw stays with the game.
* LowIn follows the .43 s 107 cm leg. LowHold is the folded support in the chamber. Only sample a pivot matching the signed half turn. At the recorded early visitor interruption, stop at the **previous** accepted pivot time 2/24 s, after 43.62°. Brace on that side over .12 s, hold, then Finish the remaining 136.38° over .26 s. Use LowOut over the next clear .43 s, then Recover. The signs are alternatives. The log cannot distinguish them. All frame decisions come from the current turn and host leg, never absolute log timestamps.
* The separate late cut at 15/24 s after departure uses Brake on its own .12 s settle. Only after the game verifies inward safety can it turn and take Retreat. If inward travel is vetoed and the game confirms the short exit instead, Attend in place through .26 s, then take LastStep over the remaining 6.595734 cm. These two cases are analytical until the separate Block and Rear game routes run. Keep the original presentation when timing, cut, angle, support, generation or resident differs. Withdraw before teardown. No persisted pose or hidden flag.

## Evidence

The original body has 27 joints, 1,660 weighted vertices, 3,228 triangles, 21 normalized rotation-only actions. In memory 1,965,340 bytes SHA256 8341b08fa9e0a8f6f3a773ea7f129371a46673aadb8ca0516587c3d912a913ac. Compared all previous tracks to pinned BrushPass and the four interruption clips to BrushGuard. 5,061 keys, 5,100 intermediate probes and 36 clock probes passed, with 28 joins within .041 mm. All names matched and three malformed rosters were rejected. Existing BrushRabbit and PineEscape reader controls passed on the local originals.

Over 961 samples, the new entrance reduced planted pad and tip motion from 25.809 mm with fixed feet to .0072 mm. The clearance lower bounds after interpolation allowances were 1.409 mm at the floor and 28.489 mm to other envelope edges. Entry, exit and turned retreat planted drift at original stance boundaries and independent times was .122 / .115 / .106 mm versus 2.025 / 1.957 / 1.991 mm on the planar motion. This does not prove grip forces or native compression.

The paired f1570e78 UE editor evidence passed the installed geometry, world, marks, profile digest, fresh generation and 24 Hz trajectory checks. At each **recorded** centre, deform all vertices offline including both possible turn signs. The 420 approach / hold / retry observations retained at least 1.384 mm floor and 29.43 mm other margin. Both 130-observation returns retained 1.404 and 31.57 mm. Five wrong clock or approach controls were rejected. The last external observation uses the start of Recover and static waiting uses neutral LowHold. The editor images show the existing game body. These results cannot establish installed skin clearance, optical concealment, recognition by the player, multiplayer behaviour or contact between observations.

## Native handoff

Only Core in an admitted study with the existing private Local/Fauna shelf can call BrushWalkImport.export(), then trial() in UE5.9 with -OriginalStudy147 on an empty destination or inspect(mesh,clips) on selected study assets. Use this single source instead of installing intermediate variants. Review SOURCE and COMPRESSED results, actual weights and bind, orientation, paw contact, fur material and silhouettes before a private resident binding. Then repeat the paired gameplay walk including the eye and side views. The open mouth can reveal the rabbit. Never switch visibility based on state. Keep normal escape on any missing grant.
