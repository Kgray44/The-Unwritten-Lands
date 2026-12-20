# Airborne waterfall

Use the same 24 Hz 1280 × 720 route as [the cliff walk](CragWalk.md) on 232, 204 and 17437 with the flared rockfall control. Use a fresh profile for each run. Keep grass, field, camera and rock checks active. Leave the optional bedding, erosion, water normal and facet trials off. The comparison changes only the survey water. The home ocean and the bed keep their original geometry.

Use `-NoProvincePlunge` for the old profile and no override for the new one. Keep foam on. Add `-ProvincePassage -ProvinceFloorAudit -ProvinceRockAudit` on the new visit. Add `--burst` to the SurveyWalk.py route to take five extra frames beside each falling-water photo. This preserves the ordinary shutter and walk inputs. Check the upper river coming off a short brink, a break between the falling water and the old slope, and the impact inside the pool. Check for exposed strips of the old reflection, dry holes, a straight lower ramp, flicker, repeated streaks or spray floating above the lower reach.

Run `python -B Tests/WayfinderII/PlungeWalk.py FLARED_LOG TRIAL_LOG TRIAL_SCREENSHOTS`. The check joins 48 updates to the original heads, stage, rock contacts, tree roster and both camera positions. Inspect the images separately. The diagnostic samples the registered procedural mesh on the CPU, with no GPU readback or timing inference.

The spray and foam begin on the intersection of the animated final strip with the pool. The test checks 56 midpoints per frame for 48 frames on each river. The maximum vertical residual must stay below 1 mm. The sheet ends 18 cm below the local free surface to keep the seam covered.

Save at the spruce and restart under the opposite launch option. Use `SurveyReturn.py --cliffs --talus --plunge --check FIRST RESTART SURVEY_PROBE` for a new visit, omitting `--plunge` when restoring an old view. Bit 20 records a successful split. A new site outside the supported drop, depth or clearance range retains its previous water treatment.

The primary sheet has 57 columns and 25 rows. Its travel time follows gravitational acceleration from the local head. Streaks break up in flight and separate splashes and foam spread on the receiving surface. The distinction between airborne breakup and aeration at the pool follows [Ervine and Falvey](https://www.usbr.gov/tsc/techreferences/hydraulics_lab/pubs/PAP/PAP-0512.pdf). The horizontal speed, breakup, rebound height and opacity are visual approximations. The static survey supplies no real discharge, current or boat forces.
