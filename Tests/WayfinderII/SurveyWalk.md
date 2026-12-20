# Exploring a seed from the survey map

Choose **Survey a world** in solo play. Use **Enter a seed**, type `232` and press Enter. Once the survey finishes choose **Walk the terrain**. Walk with WASD and look with the arrows. Space raises the viewpoint above the same ground. F switches between the grove and a surveyed upper bank if the second site passed its contact checks. Press O or the right shoulder button to photograph a view. Escape returns to the map. The survey discards the draft when closed and never moves the journey pawn.

## Repeatable check

Use a clean, isolated Development Editor solo BookRoute with `-ProvincePassage`. Run `python -B Tests/WayfinderII/SurveyWalk.py 232` to get the CSV commands. Use the same arguments plus `--check LOG` after exit. The seed list `232 204 17437` exercises three different drafts. Allow 2,980 frames for one, then 1,760 frames per extra seed at 24 Hz. For cancellation add `--cancel` to both commands and allow 70 extra frames per seed. The first entry is interrupted after 15 frames of terrain work, then reopened from the same retained map. Preserve failed attempts. Frame commands use the game viewport with Slate so an obscured scene or a missed menu entry is visible.

Check species totals against component hits, dry travel against the triangle used for collision, the eye at both heights and the previous view target on return. Examine close trunks, branches against sky, banks and the transition to coarser ground. Check the frames that open and leave the scene separately from walking cost. The shortcut is a site change within one survey. It provides no evidence of an unbroken walk between sites.

For the three-seed regression add `--compare Valley160J.log` to the checker. This requires the full ordered sequence of IDs, growth, tree poses and mesh sizes, grass counts, terrain, bank visits, steps and final positions from the original run. It ignores the number of frames on the loading screen. Keep full-frame timing separate from the batched work timer and from screenshot frames.

For the current three-seed build include `--foam` in the checker. Disable foam with `-NoProvinceFoam` for a control and omit that argument from its checker. This requires an eligible drop on every seed. Follow the paths along the steep surface and check the contact with the pool. The existing particle material draws only visual streaks. The speed estimate from local head loss supplies no water state, new depth or velocity to gameplay.

For an isolated camera comparison pass `--photos PATH` to both commands. PATH is the profile's `Saved/Screenshots/WindowsEditor` directory. The route requests one clean photograph of the starting grove, another from above, and one of the river. The verifier reads the three named PNGs per island and checks closure and dimensions. Compare to the neighbouring shots to check the actual composition and absence of the bottom caption.

Use `-ProvinceFloorAudit` for the editor readback, after the first 24 frames of each walk. Run `node Tests/Landscape/SurveyFloor.mjs Valley160J.log Valley160N.log` with the same photos and cancellation schedule. To reproduce a control disable the extra plants with `-NoProvinceFloor`. For the original tree and cliff comparison also add `-NoProvinceBranches -NoProvinceRiverSpruce -NoProvinceCliff`. Use the dedicated SurveyBranches.py reader for changed tree geometry. The old 159 wall-clock route has different step counts.

## Limits

The contact test uses the survey's static water heights and dry land only. A trunk hit checks a coarse body and identity. It cannot establish branch or bark grip, safe loads, squirrel support, storm failure or navigation by canoe. The environment around the survey uses the existing island's light. The start clearing and upper-bank approach reserve ground before forest competition. The connecting strip may contain impassable slopes or water. Full island streaming, a new saved journey and cooperative play require separate checks.
