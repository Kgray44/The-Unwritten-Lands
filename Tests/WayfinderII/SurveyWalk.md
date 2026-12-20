# Exploring a seed from the survey map

Choose **Survey a world** in solo play. Use **Enter a seed**, type `232` and press Enter. Once the survey finishes choose **Walk the terrain**. Walk with WASD and look with the arrows. Space raises the viewpoint above the same ground. F switches between the grove and a surveyed upper bank if the second site passed its contact checks. Escape returns to the map. The survey discards the draft when closed and never moves the journey pawn.

## Repeatable check

Use a clean, isolated Development Editor solo BookRoute with `-ProvincePassage`. Run `python -B Tests/WayfinderII/SurveyWalk.py 232` to get the CSV commands. Use the same arguments plus `--check LOG` after exit. The seed list `232 204 17437` exercises three different drafts. Allow 2,820 frames for one, then 1,600 frames per extra seed at 24 Hz. Preserve failed attempts. Frame commands use the game viewport with Slate so an obscured scene or a missed menu entry is visible.

Check species totals against component hits, dry travel against the triangle used for collision, the eye at both heights and the previous view target on return. Examine close trunks, branches against sky, banks and the transition to coarser ground. Check the frames that open and leave the scene separately from walking cost. The shortcut is a site change within one survey. It provides no evidence of an unbroken walk between sites.

## Limits

The contact test uses the survey's static water heights and dry land only. A trunk hit checks a coarse body and identity. It cannot establish branch or bark grip, safe loads, squirrel support, storm failure or navigation by canoe. The environment around the survey uses the existing island's light. The start clearing and upper-bank approach reserve ground before forest competition. The connecting strip may contain impassable slopes or water. Full island streaming, a new saved journey and cooperative play require separate checks.
