# Wayfinder · Field actions and photographs

## WHAT YOU WILL NOTICE IN THE GAME

This is the playtest route for the joint candidate. The launcher gains these changes only when Genesis Core publishes a build containing this UI, the character API and the Travel shortcut.

1. Enter Windward. On dry, level ground press **E** or **F10 → Field actions**. The book stays live while the selected gesture explains what is possible. Choose **Wave**, **Point**, **Take in the view**, **Rest**, **Portrait pose** or **Sit down**. Use **V** to see your explorer in third person. Reopen actions to stop or stand. **Esc** backs out without starting anything.
2. In a connected session, choose the other explorer. Try **Exchange greetings** or **Share the view** facing a clear horizon. For **Pose together**, face the same direction a few steps apart. For **High five** or **Shake hands**, face each other about a metre apart. The other player gets a brief invitation and opens Field actions on **Back**. They must deliberately choose **Accept invitation**. Try declining, withdrawing and ending an accepted gesture from either side. Neither player should turn the other's camera or pause the shared world.
3. Equip with **C**, tap **right mouse** to raise, focus with **F** and press **left mouse** to shoot. On cameras with the #67 focus upgrade and capability marker `0792962c`, hold **F** to lock or use **Left Ctrl + Z / X** for fine focus. In the finder use **Page Up** and **I** for the last photograph and detail, then **Page Up** to return. Tap **right mouse** again to lower and stow with **C**. **Field actions → Camera controls** follows remaps. **O** and **Through the Lens** remain available.
4. Open **F10 → The Explorer’s Journal → Photographs**. Select a photograph. Add it to favorites, choose **Landscapes**, **Wild weather** or **Portraits**, write a note or **Export image only**. The original stays in place. The local copy goes in the platform screenshot directory under `Exports`. Use **Collection** and the left and right arrows to switch albums. Restart and check the favorite, album and camera details. Screenshots with no verified lens record still work.
5. In **Settings**, highlight a category to see what changes. In **Keybinds → Travel** assign Field actions to another key. Try a conflict first and cancel. **F10** and controller **Menu** remain recovery controls. Set master volume to 95%, enable high contrast and apply each page. Leave the menu, walk, restart and retest. With the companion camera update, try **Camera → First person → Stride and balance** and return to the game to judge running motion, lateral sway, acceleration and pitch.
6. The Journal lists waymarks in UTC. Highlight a saved position, inspect the timestamp in the confirmation and cancel. Earlier saves stay intact. Hosting and joining from the book, online service discovery and split-screen menu ownership are outside this change.
7. In a Development build, open **Settings → Developer**. Move between the world controls, local tools and read-only properties to see who each change affects. Use **World tuning** in solo play for waves, wind, light, sound and field book appearance. High contrast overrides the Slate and Paper preview. The wading limit has its own confirmation.

## Handoff

Wayfinder source starts at 093 (`3bee5ce`). The isolated development combination uses the production Character changes through `5b707a8f` from #64, the camera and UI adapter through `16cc823c` from #65 and Core’s 093b Travel binding patch (SHA-256 `49eab58cad35e5591667415412c1972425206928223cd73af9363bc35499cf1e`). Keep those respective owners' changes separate. Apply the UI with Core's matching logical key at integration. Preserve the Surf & streams changes in 095. For rollback, withdraw the shortcut and menu together and leave private profiles and photographs intact.

* The menu dispatches to the existing owning Hands component. Only replicated state triggers invitation notices. The peer, kind and ticket are checked on agreement. A focused availability check runs on selection and about three times per second while that menu is open. End requests keep the original ticket.
* Local notes, album tags and lens records are separate from world saves. Opening a photograph checks its numeric filename, PNG bounds and BLAKE3 hash. One image is decoded at a time. A private lens record is keyed by both filename and hash. Image export runs on a worker, compares decoded pixels and writes a new local file without private sidecars.
* The album index is limited to 8,192 filed photographs. Unsupported records are preserved. Collections are curated groups, not arbitrary folders. Only the selected photograph is hashed, so the list uses a last-modified timestamp as a fast check. The viewer checks the digest before showing the saved tags.

## Evidence on the 093 base

* **PASS** 19 original editor layouts at 1536 × 864. The Win64 Development Editor comparison module for UI `ff87c9b7` compiled with the dependencies above. Its SHA-256 is `5598f5243bccb3d969541857ac80c206a90ff04a7c1e1a3021d6e18621ea7980`. Fourteen offline checks passed. The unmodified 095 sound delta applies cleanly.
* **PARTIAL** Earlier editor walk on UI `c3df459e` and Character `5ddf8d20` reached the actions menu through both routes, including migration, Q reassignment, high contrast and a 1.000 to 0.950 mixer change. Wave worked. Sit down explained the refusal at the sloped arrival. The test stopped at step 16. Keep the landing unchanged to check the support correction.
* The album caches the directory listing for one visit. It refreshes when opened from the Journal. Each selected print is still read and checked against its image digest. No timing improvement is claimed.

## Repeatable checks

All editor routes require a shared window, an unused private `WayfinderTest-*` profile, `-SaveToUserDir`, `-WaymarkTest`, `-RenderOffscreen`, `-unattended` and the ordinary Windward map. Keep local logs and captures out of public Git. Use `-game -FreeGaze -FieldCamera -WayfinderReview` with the following additions for standalone editor sessions.

| Route | What it checks |
| --- | --- |
| `-WayfinderPages` | Layout pass of 19 pages. This calls pages directly. |
| `-WayfinderOptics` | Keyboard focus and back navigation, two shutter paths, photo to note, album, reopen and released controls. |
| `-BindingReview` | Rebind cancellation, conflict, swap, sprint release and default restoration. |
| `-WayfinderWalk -WalkInherited -WayfinderReel -FieldEvidence` | Seed the old private `Saved/Preferences/Keys-0-FieldCamera2.ini` with W=D and D=E, each followed by CRLF. The shortcut should inherit W. Rebind it to Q, then use it. Capture native frames between steps, including finder controls and omitting the real shutter window. |
| `-WayfinderWalk -WalkInherited -WalkRestart` | Reuse only the preceding disposable profile. Verify Q, high contrast, the actual mixer, favorite, album, lens details, point, cancellation, restored movement and first person. Check both logs with `UI/Tests/WayfinderWalkAudit.py` and Pillow. |
| `-GazePreferences`, then add `-GazeRestart` | Use the Free Gaze v5 fixture and 1280 × 720 profile. Validate focus, cancellation, v8 application, live camera, restart and reset with that track's SettingsReport. |

For paired editor evidence run `UI/Tests/WayfinderPair.py` in offscreen editor PIE with `-CompanionTest -WayfinderPair -WayfinderPairShots -MULTIHOME=127.0.0.1`. The script selects the two local players' actual Slate rows independently. It checks Back on an incoming invitation with the book already open and when opened after an offer. It stages a reachable facing pair between cases. Compare pelvis clearance on the host, guest and both simulated copies against the replicated ground plane. Direct row selection does not qualify physical input. Report physical controls, monitor, audible output, multi-device, packaged and internet evidence separately.
