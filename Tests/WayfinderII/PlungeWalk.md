# Airborne waterfall

Use the same 24 Hz 1280 × 720 route as [the cliff walk](CragWalk.md) on 232, 204 and 17437 with the flared rockfall control. Use a fresh profile for each run. Keep grass, field, camera and rock checks active. Leave the optional bedding, erosion, water normal and facet trials off. The comparison changes only the survey water. The home ocean and the bed keep their original geometry.

Use `-NoProvincePlunge` for the old profile and no override for the new one. Keep foam on. Add `-ProvincePassage -ProvinceFloorAudit -ProvinceRockAudit` on the new visit. Add `--burst` to the SurveyWalk.py route to take five extra frames beside each falling-water photo. This preserves the ordinary shutter and walk inputs. Check the upper river coming off a short brink, a break between the falling water and the old slope, and the impact inside the pool. Check for exposed strips of the old reflection, dry holes, a straight lower ramp, flicker, repeated streaks or spray floating above the lower reach.

Run `python -B Tests/WayfinderII/PlungeWalk.py FLARED_LOG TRIAL_LOG TRIAL_SCREENSHOTS`. The check joins 48 updates to the original heads, stage, rock contacts, tree roster and both camera positions. Inspect the images separately. The diagnostic samples the registered procedural mesh on the CPU, with no GPU readback or timing inference.

The spray and foam begin on the intersection of the animated final strip with the pool. The test checks 56 midpoints per frame for 48 frames on each river. The maximum vertical residual must stay below 1 mm. The sheet ends 18 cm below the local free surface to keep the seam covered.

Save at the spruce and restart under the opposite launch option. Use `SurveyReturn.py --cliffs --talus --plunge --check FIRST RESTART SURVEY_PROBE` for a new visit, omitting `--plunge` when restoring an old view. Bit 20 records a successful split. A new site outside the supported drop, depth or clearance range retains its previous water treatment.

The primary sheet has 57 columns and 25 rows. Its travel time follows gravitational acceleration from the local head. Streaks break up in flight and separate splashes and foam spread on the receiving surface. The distinction between airborne breakup and aeration at the pool follows [Ervine and Falvey](https://www.usbr.gov/tsc/techreferences/hydraulics_lab/pubs/PAP/PAP-0512.pdf). The horizontal speed, breakup, rebound height and opacity are visual approximations. The static survey supplies no real discharge, current or boat forces.

## Crest and spray comparison

For a Development Editor comparison, keep the three walks and add `-NoProvinceCrest -NoProvinceBreakup` only to the first run. The second uses the new default. Use the same `--burst` timing in both. Compare the first split waterfall against the second with `CrestFrames.py FIRST_LOG FIRST_IMAGES SECOND_LOG SECOND_IMAGES`. Check the unaltered screenshots as well. Each burst spans ticks 470, 473, 476, the photo, 482 and 484. The small boxes measure display contrast and motion and include other scenery. They cannot identify a material by themselves.

Against the original flared control, add `--crest --breakup` to PlungeWalk.py. Expect 22,896 fully covered inner crest vertices per site over 48 updates, 32,256 new or retained splash origins and some visible mist. Check new releases against the last strip at their individual birth times. A complete wet triangle has to match the installed water level and underlying bed. Missing and clipped triangles cannot support a release. Older foam keeps its launch point. The last splash on each stream responds to sampled wind and gust during flight. These calculations spend the existing quad budget.

Run the editor automation test `Genesis.Survey.ReturnToFalls`. It checks the two halves of one cell, a hidden interval near each of three release periods, a wind reversal, support loss and a missed release. A missing impact must stay absent until a fresh crossing.

### River spruce

Use `-ProvinceBranchAudit` with `-ProvincePassage` and `--needles` in PlungeWalk.py to measure the selected close spruce. At the verified trunk view, read only the changed, indexed needle tips from the tree's registered section. Search the registered water sections within 16 m and clip away the dry margin up to 2 cm of depth. Record the nearest point on the same reach and check the straight segment against the pawn collision channel. The gap is measured in the CPU rest pose. The branch movement in wind, airborne needle travel, current and actual wetting remain unverified. Seed 17437 is the negative control. Its selected spruce is on reach 1 while the waterfall is on reach 0.

### Whitewater listening trial

Run the same route separately with `-ProvinceRoar` and the split fall. Remove `-NoSound` and use `-NonRealtimeAudio` for an offscreen component check. `SurveyRoar.py LOG 232` checks for a single component through the switches to the walker and back, unpaused on-foot playback, distance, filtering and removal before returning to the grove. The source is the existing Riffle loop at the centre stream's pool impact. It follows the island ambience control. A camera-channel trace across the survey cliff and bed attenuates and filters the loop. An offline playback record cannot establish audible balance, direction or quality on speakers.
