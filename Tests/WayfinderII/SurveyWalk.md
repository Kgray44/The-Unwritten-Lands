# Exploring a seed from the survey map

See also [Waterfall cliffs](CragWalk.md) for registered wall checks and saved views.

Choose **Survey a world** in solo play. Use **Enter a seed**, type `232` and press Enter. Once the survey finishes choose **Walk the terrain**. Walk with WASD and look with the arrows. Space raises the viewpoint above the same ground. F switches between the grove and a surveyed upper bank if the second site passed its contact checks. Press O or the right shoulder button to photograph a view. Escape returns to the map. The survey releases the draft when closed. A saved viewpoint rebuilds the landscape from its seed and checks it before opening. The survey begins with the character at home. E transfers the same character onto checked ground until you leave the visit.

## Repeatable check

Use a clean, isolated Development Editor solo BookRoute with `-ProvincePassage`. Run `python -B Tests/WayfinderII/SurveyWalk.py 232` to get the CSV commands. Use the same arguments plus `--check LOG` after exit. The seed list `232 204 17437` exercises three different drafts. Allow 2,980 frames for one, then 1,760 frames per extra seed at 24 Hz. For cancellation add `--cancel` to both commands and allow 70 extra frames per seed. The first entry is interrupted after 15 frames of terrain work, then reopened from the same retained map. Preserve failed attempts. Frame commands use the game viewport with Slate so an obscured scene or a missed menu entry is visible.

Check species totals against component hits, dry travel against the triangle used for collision, the eye at both heights and the previous view target on return. Examine close trunks, branches against sky, banks and the transition to coarser ground. Check the frames that open and leave the scene separately from walking cost. The shortcut is a site change within one survey. It provides no evidence of an unbroken walk between sites.

For the three-seed regression add `--compare Valley160J.log` to the checker. This requires the full ordered sequence of IDs, growth, tree poses and mesh sizes, grass counts, terrain, bank visits, steps and final positions from the original run. It ignores the number of frames on the loading screen. Keep full-frame timing separate from the batched work timer and from screenshot frames.

For the current three-seed build include `--foam` in the checker. Disable foam with `-NoProvinceFoam` for a control and omit that argument from its checker. This requires an eligible drop on every seed. Follow the paths along the steep surface and check the contact with the pool. The existing particle material draws only visual streaks. The speed estimate from local head loss supplies no water state, new depth or velocity to gameplay.

For an isolated camera comparison pass `--photos PATH` to both commands. PATH is the profile's `Saved/Screenshots/WindowsEditor` directory. The route requests one clean photograph of the starting grove, another from above, and one of the river. The verifier reads the three named PNGs per island and checks closure and dimensions. Compare to the neighbouring shots to check the actual composition and absence of the bottom caption.

Use `-ProvinceFloorAudit` for the editor readback, after the first 24 frames of each walk. Run `node Tests/Landscape/SurveyFloor.mjs Valley160J.log Valley160N.log` with the same photos and cancellation schedule. To reproduce a control disable the extra plants with `-NoProvinceFloor`. For the original tree and cliff comparison also add `-NoProvinceBranches -NoProvinceRiverSpruce -NoProvinceCliff`. Use the dedicated SurveyBranches.py reader for changed tree geometry. The old 159 wall-clock route has different step counts.

## Riverbank spruce and saved viewpoint regression

In a fresh private profile add `--portrait --bookmark` to the three-seed cancellation and photo route and its checker. Keep `-ProvincePassage -ProvinceFloorAudit -WaymarkTest` and the 6,710 frame budget. After F, T selects a dry view of a real bank spruce if one is available. O photographs the branches. K explicitly saves this view. T returns to the precise spot before the spruce visit. F returns to the original grove. The second site can also be left with F directly.

Use SurveyGrid.cpp with SURVEY_RIVER to check the chosen individual. SurveyBranches.py compares the original Valley160I control with that native proof and the candidate. The subject must be the same model in the same location and use its closest mesh. Compare a separate run with `-NoProvinceRiverSpruce` for the unbent branches. The selected view only checks the lower physical trunk. Inspect leaf occlusion in the image.

After a full process exit, preserve the first log, images and hashes of the three files in the profile's `Saved/Wayfinder/Player0/SurveyProbe` directory. Launch a second solo process on that profile with the same flags and `python -B Tests/WayfinderII/SurveyReturn.py` commands, 2,600 frames at 24 Hz. The commands open the latest view, choose **Return to saved view**, photograph it, then take both return shortcuts. Run `python -B Tests/WayfinderII/SurveyReturn.py --check FIRST_LOG SECOND_LOG SURVEY_PROBE_DIRECTORY` and verify unchanged file hashes. The live profile uses SurveyPlaces, separate from these probes. TestSurveyReturn.py covers only the reader format and the order of inputs. Neither a generated file nor an editor restart establishes a saved player journey.

## Packaged comparison

Use fresh private profiles for each process. Repeat the three-seed cancellation and photo route on Windows Development with the same input times, resolution, fixed 24 Hz and controls as the editor. Run `python -B Tests/WayfinderII/SurveyWindows.py EDITOR_LOG WINDOWS_LOG WINDOWS_SHOT_FOLDER`. For the 161 route include `--portrait --bookmark` in the input generator and `--portrait` on SurveyWindows. Compare like for like, including whether E moved the walker before the river photograph. The first 160 comparison has nine photos and no saved views.

For an independent repeat with the same package, substitute a Windows log for the first log and add `--repeat`. This checks the same generator signatures, counts, sites and shutter poses between processes. It cannot establish agreement with the editor, identical pixels, first-person camera placement, or individual GPU poses.

## Character visit

Use a fresh solo profile with the same three-seed route and add `--body` to both commands. Use `--body` on SurveyWindows if comparing this run. The camera-only control can disable the character action with `-NoProvinceExplorer`. E or gamepad A at ground level uses the possessed character. WASD moves, V or right stick click switches views, and right mouse drag looks around. E restores the character and continues the camera survey. Escape from the second visit returns directly to the map. Check the same controller, measured floor, different camera distances, forward travel and exact home return. Check native occlusion, held pointer release, turning, the far edge of the dry terrain and the unmodified journey after closing F10 separately.

For the obstruction control only, add `-ProvinceBlockHome` in unattended Development Editor and `--blocked-home` to the reader. A transient box occupies the old capsule centre. The character can return to a checked dry stance near the same spot or an alternate landing on the island. Require a verified alternative landing instead of the original position on each exit. Keep player saves separate from this test. TestSurveyBody.py uses synthetic input to check the reader. This check cannot establish real movement.

## Limits

The contact test uses the survey's static water heights and dry land only. A trunk hit checks a coarse body and identity. It cannot establish branch or bark grip, safe loads, squirrel support, storm failure or navigation by canoe. The environment around the survey uses the existing island's light. The start clearing and upper-bank approach reserve ground before forest competition. The connecting strip may contain impassable slopes or water. Full island streaming, a new saved journey and cooperative play require separate checks.
