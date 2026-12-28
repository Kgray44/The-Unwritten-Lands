# The Unwritten Lands

**[Project overview](docs/PROJECTS.md)** · Current status, planned phases, rough completion and the next playable test for each project. [Delivery log](docs/STATUS.md) · [Roadmap](docs/09-ROADMAP.md)

**[Waypoint 01 · The First Homestead](docs/Waypoints/01-The-First-Homestead.md)** · Our first shared gameplay goal. Find a ruined watermill together, make it home and return the following morning. [First test](docs/Waypoints/01-The-First-Homestead.md#start-with-one-repaired-beam)

**[Project Architect](docs/Architect/README.md)** · Design a room, carve its openings and edit the individual joints. Try a drawing in [Atelier](docs/Atelier/README.md) and bring the plan home to [the mill](docs/Architect/Willowbend.md). Both projects are at design stage.

**[Project Aether](docs/Aether/README.md)** · Optional magic, from a cherry walking staff to a working observatory. In [First Light](docs/Aether/First-Light.md), guide a golden light across the millstream and leave it in a lantern. Design only. [Natural worlds](docs/Aether/World-Rules.md) keep the ordinary route.

**[How the systems work together](docs/SYSTEMS.md)** · [Compass settings design](docs/Compass/README.md) · [World Rules](docs/World-Rules/README.md) · [Ink & Earth](docs/82-WAYFINDER-III-INK-AND-EARTH.md) · [Cross-project playtests](docs/SHARED-PLAYTESTS.md)

[Branch evidence and earlier designs](docs/BRANCH-EVIDENCE.md) collects implementation reports, diagrams and historical water research. Check the named revision before applying any result to a playable build.

**[Project Foundry](docs/Foundry/README.md)** · [Hand off a change to Core](docs/Foundry/Handoff.md#submit-today) for combined development builds and shared Unreal testing. The local queue accepts committed work now. Core processes submissions explicitly. See the planned [automatic queue](docs/Foundry/Automation.md) and [development control panel](docs/Foundry/Control-Panel.md).

[Project Soundtrack](docs/Soundtrack/README.md) · [Five volumes and 47 compositions](docs/Soundtrack/Catalogue.md) · [Where the Ink Begins](Soundtrack/README.md) · Approved main theme, orchestral score and editable MIDI.

## Windward build notes

These entries describe particular builds. Check the running version before following a route. The tracker separates the main game from private practice builds.

**[Forest eye](docs/returns/Radiance/ForestEye.md)** · In the Windows 180 candidate, choose Hardware GI, then Light → Highwood shade → one step left of 0.0000. Apply and restart if switching hardware rays. Walk west beneath the Wildwood canopy and wait fifteen seconds before turning toward the sun. One step right restores the original. Windows 179 retains the previous fixed limits.

**[Highwood light and display](docs/returns/Radiance/Highwood179.md)** · In Windows 179, F10 → Settings → Graphics → Scene → Scene preset. Hardware GI retains the original sun. One step right selects Ray sun + mist · zero. Neither adds skylight. To try exposure alone, choose Light → Highwood shade and move left from 0.0000. Apply and restart when changing Hardware rays. Use Highwood.cmd for the separate solo profile. Check the published build number before looking for the controls.

**[Highwood shelter](docs/STATUS.md#shelter)** · In the separate Highwood profile choose F10 → Explore Verdant Valleys → Wildwood. Turn around at arrival, walk west about 23 metres and wait six seconds. Face the clearing and walk back out. Press T for the evening transition.

**[Highwood and winch update](docs/STATUS.md#highwood-and-winch)** · After publication, `Highwood.cmd` opens a separate solo profile. Choose **F10 → Explore Verdant Valleys → Wildwood**. Look up as you walk the path into sunlight. Keep using `Play.cmd` for your existing world. Both launches include the daylight and movement changes.

**[Windows 177](docs/STATUS.md#windows-177)** · Launch with `Play.cmd`. In Wildwood, walk toward the sunlit clearing and press **T** to see light through the trees. For the waterfall choose **Survey a world → Enter a seed → 204 → Walk the terrain**, then **F** for the bank and **E** to walk. Escape returns to the survey. These visual changes are enabled by default.

[Odyssey 01 · The First Valley](docs/85-ODYSSEY-01-FIRST-VALLEY.md) follows the engineering field trial. Its first test is a continuous walk from an ordinary start through forest to a waterfall and back. The first [two approaches](docs/STATUS.md#odyssey-intake) pass offline terrain checks. The Windows build includes a solo walking preview with two forest areas and a sparse middle stretch. Save your current visit first. In Windward choose **F10 → Explore Verdant Valleys → First Valley → Walk into First Valley**. Confirmation starts on Cancel. Use **Down**, then **Enter**. Walk with **WASD**, look with the mouse and switch view with **V**. Follow the tributary upstream around its head and back toward the falls on the opposite bank. Use **F10 → Return to Windward → Leave First Valley**. The preview has no journey save. Native traversal remains unverified.

**[Field cable joints](docs/ENGINEERING-ON-FOOT.md#join-two-runs-or-add-a-branch) after Windows 175** · In solo Windward, stop the drive. Use **E** on a coloured tip, select a core with the arrows and press **E** on another cable tip. Keep the first selected and use **E** on a third tip to branch. Wiring lasts for the visit.

**Field winch after Windows 174** · In solo play stand on solid ground with empty hands. Press **6**, aim at a solid trunk, rock, ground or ledge within 24 m and **click left mouse once** to fire and pull. Hold **right mouse** to check range. Click again to brake or resume. **S** lowers, **7** detaches and **6** stows after recall. At a wall the hook holds you up. A clear, walkable top can trigger a vault. Moving objects and decorative foliage cannot hold a hook. The Wildwood practice beam still uses hold to wind and **W** to step onto its deck. See [test status](docs/STATUS.md#field-winch-travel).

**[Wildwood maple update](docs/STATUS.md#wildwood-hillside-maples)** · In the new editor checkpoint, choose **F10 → Explore Verdant Valleys → Wildwood** and press **V** for first person. Look up near hillside sugar maples for wider branches, lobed leaves and visible leaf stalks. Tree positions, climbing holds and saves stay the same. Large sky openings remain.

**Windows 172 release notes.** See the [ground rig, cable, cutter and two-stop winch instructions](docs/ENGINEERING-ON-FOOT.md). This release carries the hillside maple update. The hand reel, broader placement and hands-free inspection are in the [next engineering trial](docs/STATUS.md#engineering-field-trial). Launch the managed Windows build, enter Windward solo and open **F10 → Workshop**. Winch guide teaches the two cutoff switches. Cable design lets you choose two to six cores. On foot, click to lay the line, tap a span to insert a pivot, or hold for a quarter second and drag to adjust slack. Press **U** to finish the run. These installations last for the visit.

**Engineering on the ground** · In solo Windward press **8** on foot. Use the left and right arrows to choose a crank, generator, switch or lamp. Aim at dry level ground and press **E** to mount. Repeat with **8**. Use **E** on each of two posts to connect them. In the [new editor trial](docs/STATUS.md#ground-rig-entry) you can also choose **F10 → Workshop → Ground rig**.

**Handheld cutter in Windward.** Stow the roll with **/**, press **Shift+8**, and aim at a stopped laid section. Use **E** or left click to split. **Delete** shows the length, **Enter** removes that section, and **Backspace** keeps it. **/** puts the cutter away. Build 172 excludes direct post jumpers. [The next cutter trial](docs/STATUS.md#field-meter-under-load) covers post wires on the ground rig. The hand motion can fall short of ground wires.

**[Field wiring and canopy comparison](docs/STATUS.md#field-wiring-and-canopy-comparison)** · Solo Unreal tests passed for the dual-limit winch, fitting switches on foot and laying wire or multicore cable. The forest placement test produced a sparser stand than ordinary Wildwood, so existing worlds retain their trees.

**[Living Canopy](docs/STATUS.md#pines-maple-comparison)** · The hillside maple trial reduced visible sky at all five stops on the Pines walk. Three passed the separate adult-tree comparison. At the evergreen stop, overhead closure rose from 76.85% to 78.70%. A [second editor comparison](docs/STATUS.md#low-maple-leaves) replaces low diamond-shaped leaves and reconnects a visible stalk. The five checks showed less than 0.005 percentage points of further cover change. At [the western bend](docs/STATUS.md#at-the-bend), the new crowns increased cover at every stop. All four mature plots still fell short of 70%.

**[Wildwood grip and electric winch](docs/STATUS.md#woodland-grip-and-workshop-winch)** · A short pull on a mature Bower maple passed in both perspectives in the standalone editor. A slope change may release the grip. In solo Unreal testing, **F10 → Workshop → Winch guide** led through charging, gearing, wiring a working upper limit and lowering 4 kg. Open Run at the bed to save the battery. These features are not in Windows 167.

**[Golden light in Wildwood](docs/STATUS.md#golden-light-in-wildwood)** · Windows 167. F10 → Explore Verdant Valleys → Wildwood. Walk past the white trunks, turn left and look up through the spruce. Ordinary screenshots now keep your walking blur setting.

**[On-foot controls in Windows 167](docs/STATUS.md#on-foot-controls)** · Tap **C** to crouch or stand. **B** equips or stows the field camera. **V** switches first and third person. **F5** goes back to earlier waymarks. Builds through 166 use C for the camera and B for earlier saves. The Workshop keeps its own C crank control.

**[Mist over the pool](docs/STATUS.md#mist-over-the-pool)** · Windows 166. In a fresh solo survey enter 17437, choose Walk the terrain and press F. Watch the low spray lift from the impact and drift against the dark wall. Try 204 for the other bank.

**[A believable wilderness from any seed](docs/76-PROCEDURAL-WILDERNESS.md)** · Research, Unreal Engine workflows and field tests for procedural mountains, sharp cliffs, rivers, tall and stepped waterfalls, forest ecology and shared physical interactions.

**[Crest, spray and mist](docs/STATUS.md#crest-spray-and-mist)** · Windows 165. The upper water holds together over the brink. Spray keeps its point of impact and the wind carries fine mist across the pool. Try 17437 or 232 on a fresh survey.

**[Free fall into the pool](docs/STATUS.md#free-fall-into-the-pool)** · Windows 164. Start a fresh solo survey with F10 → Survey a world → Enter a seed → 17437 → Walk the terrain. Press F for the river. Water now clears the edge and splashes directly into the pool on suitable drops. Saved views keep their earlier treatment. [Three matching walks](Tests/WayfinderII/PlungeWalk.md).

**[Rockfall below the cliffs](docs/STATUS.md#rockfall-below-the-cliffs)** · Windows 163. Try the riverbank on 17437 and look to the right of the water. The foot of the wall flares into stone with smaller blocks among the grass. Seed 204 has a longer exposed wall on the left. Use the route below.

**[Fractured waterfall cliffs · Windows 162](docs/STATUS.md#fractured-waterfall-cliffs)** · In solo play choose F10 → Survey a world → Enter a seed → 232 → Walk the terrain. Press F for the river and E to walk. Try 204 and 17437 for different wall profiles. [Repeatable route](Tests/WayfinderII/CragWalk.md).

**[On foot at the riverbank spruce](docs/STATUS.md#on-foot-at-the-riverbank-spruce)** · Standalone editor. On the survey route below press E at ground level to walk as your character, V to switch perspective and E to resume surveying. At the river press T for a spruce where available. K saves a viewpoint. Reopen it through **Open view → Return to saved view**. The original journey stays separate.

**[Photograph the falls · Windows 160](docs/STATUS.md#surveying-three-rivers-in-windows-160)** · F10 → Survey a world → Enter a seed → 232 → Walk the terrain. Use WASD and the arrows. Press F for the upper bank, O to take a clean photograph, Space for the overhead view and Escape to return to the map. Try 204 and 17437 for two more valleys. Windows 160 uses a survey camera with the character at home.

**[Walking a surveyed island](docs/STATUS.md#walking-a-surveyed-island)** · Windows 159 passed the launch smoke test. F10 → Survey a world → Enter a seed → 232 → Walk the terrain. Use WASD, arrow keys and Space. Press F to visit the river and again to return. Escape takes you back to the map. This temporary survey leaves your saved journey unchanged.

**[Grazing in Wildwood · Windows 158](docs/STATUS.md#grass-and-the-grazing-rabbit)** — Walk a few metres toward the white birch and pause. Look left into the grass. A resting rabbit can turn its head toward a green blade and chew. Watch how it holds its nose higher when it finds nothing within reach.

**[A rabbit below the birches · Windows 157](docs/STATUS.md#a-rabbit-below-the-birches)** — From the Wildwood entrance, follow the white birch down to the grass. Watch a rabbit lower its head, listen and spring away as you approach. The [walk](Tests/Wildlife/RabbitWalk.md) uses the same residents as the previous version.

**[Pine squirrels in Wildwood · Windows 156](docs/STATUS.md#pine-squirrels-in-wildwood)** — Choose F10 → Explore Verdant Valleys → Wildwood in solo play. From the entrance, look a little left and down towards the nearest white birches. Watch for a rust-coloured tail curling away from the bark. Raise the camera with B and right click, then zoom with the wheel. Photograph first and walk closer afterwards. The animals can move to a different trunk.

[A squirrel listens on a fallen spruce and bounds back to a living tree](docs/STATUS.md#a-route-onto-the-fallen-spruce) · A separate Unreal Editor encounter with a scripted approach.

**[The stag in the glade · Windows 155](docs/STATUS.md#the-stag-in-the-glade)** — In solo play choose F10 → Explore Verdant Valleys → Wildwood. Look down the opening between the birches. Try V for first person, B for the field camera and right click to raise it. Focus with F and take one picture with left click before walking closer.

**[Wildwood Riverbank · Windows 154](docs/STATUS.md#a-birch-leaf-lands)** — K saves your current place. In solo play choose F10 → Explore Verdant Valleys → Wildwood Riverbank beside Cancel. Walk a couple of steps forward, turn left a quarter turn and walk about 35 m towards the creek. Listen for the creek as you crest the rise, then look downstream for birch and maple leaves settling on the current. Original Wildwood is still photo 07.

**[Windward canoe · Windows 150](docs/STATUS.md#cedar-canoe-in-solo-windward)** — In solo Windward, open F10 → The Explorer’s Journal → Find the canoe. Walk to the bank and release E to board. Tap Left and Right to paddle, Up to brake and E to step ashore.

[One fallen spruce · Wind reversal, eleven plants and two source trees](docs/STATUS.md#maple-leaves-on-the-current) · [Wildlife stance trials](docs/STATUS.md#hooves-on-the-wildwood-hillside) · Development Editor and recorded terrain studies

[Windows 149 · Island surveys and stored power](docs/STATUS.md#windows-149) · [Wildwood shelter and wind trials](docs/STATUS.md#wildwood-in-the-development-editor) · [Following one fallen spruce through the forest](docs/STATUS.md#one-fallen-spruce)

[Windows 146 and the fourteen requested outcomes](docs/VERDANT-146-DELIVERY.md) · [Current grapple, wildlife and world integration](docs/STATUS.md#147-source-integration) · [Standalone C++ checks](docs/STATUS.md#147-standalone-c-verification)

**Forest direction · 21 December 2026** · [Radiance III · Physical Light](docs/77-RADIANCE-III.md) · [The Living Canopy](docs/78-LIVING-CANOPY.md) · [Integration](docs/79-FOREST-INTEGRATION.md) · [Matched walks](docs/80-FOREST-QUALIFICATION.md) · [Current chat addenda](docs/81-FOREST-ADDENDA.md)

The next Wildwood walk should make the explorer feel small beneath overlapping spruce and hardwoods. Compare a [person and the original trees](docs/78-LIVING-CANOPY.md#what-we-measured), then try [a taller, layered stand](docs/80-FOREST-QUALIFICATION.md#compare-tree-size-before-lighting) under the same light. [Windows 177](docs/STATUS.md#windows-177) is the published baseline. The taller forest is an owner target.

[Project Radiance · Motion clarity, sunlight and HDR](docs/69-RADIANCE.md) · [Ten test scenes](docs/74-RADIANCE-QUALIFICATION.md) · [Original launch](docs/75-RADIANCE-LAUNCH.md)

[Latest Radiance checks](docs/STATUS.md#147-radiance-checks) · [Cloud movement during wind changes](docs/returns/Radiance/Cloud.md) · [Internal resolution](docs/returns/Radiance/Resolution.md) · [Workshop wire trails](docs/returns/Radiance/After.md)

[First Radiance comparison](docs/returns/Radiance/R1.md) follows the moving cape in Wildwood and restored Workshop wiring. Windows 145 keeps its original camera and cloth. In the next Development build, walking and Workshop cameras default to zero blur. You can still set a blur amount. Reduced motion suppresses it. The solo Development cape now supplies previous vertex positions to the renderer. Launch with `-StockCapeMotion` to compare the original wool. Surviving Workshop wires keep their shape during deletion and Undo. The new wire material remains experimental. See the [measurements and limitations](docs/STATUS.md).

**Windows 147 Wildwood lift** · Solo **F10 → Explore Verdant Valleys → Wildwood**. Stand still where you arrive and press **6** to draw the winch. The training pier appears overhead. If you walked away, follow the winch's distance and direction back to the landing. Hold **RMB**, look up at the brass diamond on the beam and hold **LMB** through the catch to climb. Release **LMB** to brake, hold **S** to lower, or hold **W** at the lip to step onto the deck. **7** recalls the hook and **6** stows it. Only the beam supports a powered climb.

**Workshop in development** · Drag right mouse to orbit and middle mouse to pan. Scroll over the board to zoom. Hold right mouse while scrolling to zoom during adjustments. **Home** resets the view. **R** selects Belt. Pick two compatible wheels and confirm Fit, or select a fitted wheel and Cut to detach its belt. **Delete** on a component removes attached belts and leads. **U** restores the assembly.

[Verdant II · The Living Wilderness](docs/54-VERDANT-II.md) · [Launch prompts](docs/60-VERDANT-II-LAUNCH.md) · [Existing chat updates](docs/61-VERDANT-II-ADDENDA.md) · [Progress against twelve priorities](docs/VERDANT-PROGRESS.md) · [Verified changes and test limits](docs/STATUS.md)

[Project Tether · Grappling hook](docs/62-TETHER.md) · [Shared rope physics](docs/63-TETHER-ROPE.md) · [New chat prompt](docs/67-TETHER-LAUNCH.md) · [Core and Ingenuity addenda](docs/68-TETHER-ADDENDA.md)

*A world not yet discovered. A story not yet written.*

An Unreal Engine 5 cooperative open-world exploration game. Seeded worlds, grounded cinematic landscapes, optional engineering and companionship, and genuine discovery even for the people creating it.

**Use Play.cmd for managed Windows builds.** It opens the latest verified build and keeps saves, photos and preferences in the separate Player directory. Starting a build executable directly can put those files inside the build and prevent rotation.

**Windows 145 published · live Wardrobe** · Check the build under Settings → Developer. In solo Windward, resume play in third person with the field camera stowed. Open **F10 → Wardrobe**. Use **Page Up** for Appearance, **Page Down** for Outfits, or the controller bumpers. Drag the explorer and scroll to inspect, or use the right stick. Compare presets, try clothing and save a named outfit. **Apply Look** returns to play. **Esc** offers to discard outstanding changes. Visual review is ongoing. [Verified routes and gaps](docs/STATUS.md)

**Workshop carried forward from 144** · In solo Windward open **F10 → Workshop** on clear ground. Fit the starter with **S**, then place a switch and lamp from the tray. Press **W** and follow the highlighted terminals. Confirm each lead with **Enter**. Keep wiring to branch another lamp from the same posts. With no endpoint selected, point directly at the switch and press **Delete**. The switch and its leads come off together. One **U** restores them. Click the wooden crank grip and the switch to light the lamp. The starter drives two parallel lamps. A third trips the circuit. Brake, wait for the wheel to stop, then remove the extra lamp before restarting. **F** opens reel refitting when no placement or connection is pending. [Build availability and test results](docs/STATUS.md)

**Windows 143 · grapple refit** · Start solo Windward. On clear dry ground, open **F10 → Workshop** and press **F** with the board idle. Press **T** to try the stock reel against 2,100 N. Open the plate with **O**, choose the replacement gears with **1**, press **Enter** to review and **Enter** again to install. Retry with **T**. The 18/72 pair pulls the carriage to the half-metre mark. Refit 30/60 to reproduce the stall. Use **2** for drums or **3** for line. **Q/E** cycles replacements. **Esc** returns to the board. Exit with **F10** and save with **K**. The reel, loose parts and remaining energy travel with the save. The wiring board is temporary.

**142 Windows preview** · In Workshop, click the wooden grip on the left wheel to start or brake. The bottom bar shows rpm and lamp watts. The keyboard toggle still works. The optional **Tether.cmd** launcher requires a verified build with the preview enabled. Enter Wildwood solo, press **6**, hold **right mouse**, then click **left mouse**. Aim at a dry, exposed rock lip. Misses return automatically. Press **7** to release and **6** to stow. Use first person for the clearest view. This line cannot lift you yet. Standard Play.cmd keeps its normal controls.

**Windows 141 published** · Open **F10** in solo Windward. Journeys contains the nine-photo valley gallery. Field Kit includes **Workshop** for this visit. On dry open ground press **S** to fit the starter drive, pick a switch and a lamp from the tray, then place them on the free half of the board. Press **W**, join G0 to S0, S1 to L0 and L1 to G1, confirming each wire with **Enter**. After confirming the third wire, tap **C** once or choose **Crank** at the top. **Esc** cancels an active tool and exits the workshop when idle. When you see **Turning crank**, click the switch body to light the lamp. Tap **C** again to brake before editing. **F10** leaves the board so you can walk through the hanging lines. Workshop parts are temporary. [Scope and test evidence](docs/STATUS.md)

**Also in 141** · Use **Play.cmd**. Open **F10 → Settings → Developer** to see the running build. Hold **E** for Gestures. In solo play choose **F10 → Explore Verdant Valleys → Wildwood**. Walk off the trail and look between the trunks for foraging squirrels, then approach one. Look for sunlit seeds and pollen in clearings. Wayfinder II includes all nine destinations. [Walking results and limitations](docs/STATUS.md)

**Deepwood · in development after 140** · Wildwood comes first. The next [forest walk](docs/STATUS.md) checks what you can see between the trunks, how much sky shows through the crowns and how the forest sounds between a clearing and the stream. [Current assignments](docs/61-VERDANT-II-ADDENDA.md#deepwood--wildwood-first)

**Canopy wind · Windows 138** · Choose **F10 → Explore Verdant Valleys** and enter Wildwood, High Corrie or Wildwood Ridge. Press **V**, look up under a tree and tap **Y** to raise the wind. Tap **Y** again to ease it. Mature spruce, maple and birch crowns now sway more, with finer movement at the tips. [Matched Wildwood views and test results](docs/STATUS.md) show stronger movement. Young trees can still appear late on return. The standalone tests use the same solo menu as the Windows builds.

**Young woodland groups · included in the 138 request** · In a solo visit through **F10 → Explore Verdant Valleys**, step away from the trail. Look for beech in Wildwood, fir and white pine in High Corrie and young yellow birch in Wildwood Ridge. Use **V** for a first-person view and **Y** to change the wind. [Unreal standalone results](docs/STATUS.md) include 9,028 new decorative trees across three valleys. Some stands still have long sightlines. The four young species keep their original placements in 139.

**Earlier woodland on return · included in the 137 request** · Fir, hemlock and yellow birch were ready before walking on all three [Unreal standalone return tests](docs/STATUS.md). Wildwood, High Corrie and Wildwood Ridge retain 262, 221 and 276 decorative young trees respectively. These counts exclude the smaller young woodland groups.

**Branch structure · included in the 135 request** · In Wildwood, look at the maple against the slope to the right of the trail. Lower forks now connect to the main crown. Young fir and hemlock have fuller lower branches across all three mixed forests. [Editor results and performance limits](docs/STATUS.md) include the saved return. Earlier saves retain their original terrain.

**Fuller shrubs · included in the 135 request** · The editor walk and saved return now use fuller blueberry, garnet, greywand and hazel shrubs across all three mixed forests. The [contact comparison](docs/STATUS.md) follows a blueberry bush as the character brushes past. Windows 131 was the verified build at that checkpoint.

**Young woodland · editor trial** · Three species of young trees fill some gaps beneath mature crowns. The [matched views and timing results](docs/STATUS.md) cover all three forests. The trial leaves existing saves unchanged.

**Underfoot · editor tested** · On Wildwood Ridge a blueberry bush now bends as a boot passes its outer branches. Walk over dry leaf litter and spruce needles to hear the additional sounds. See [contact tests and Windows delivery](docs/STATUS.md).

**Windows 131 verified** · Save on dry ground with **K**. In solo play select a new **Wildwood**, **High Corrie** or **Wildwood Ridge** visit from **F10 → Explore Verdant Valleys**. Hold **W**, toggle the view with **V** and look up beneath the spruce. Broader boughs fill more of the sky. Pause to look for drifting leaves and seeds. Try **Y** for wind and **R** for rain. [Matched comparisons and limits](docs/STATUS.md) include a separate Wildwood squirrel approach and tests after a shower. Older saves retain their earlier forest.

**Windows 130 verified** · Save with **K** on dry ground and start a new solo visit through **F10 → Explore Verdant Valleys**. Look for maple crowns in **Wildwood**, pale birch trunks on **High Corrie** and wind-shaped spruce on **Wildwood Ridge**. Follow the trail with **W**, change view with **V** and step among young trees and shrubs. Listen for differences in wind and footfalls. The larger forests retain the same trunk locations as 129. Existing saves keep their earlier tree mix. [Measured limitations](docs/STATUS.md) include open sightlines, exposed slopes and uneven frame pacing.

**Windows 129 verified** · New solo visits to Wildwood, High Corrie and Wildwood Ridge grow much larger forests. Look for grass and fern colonies below the canopy and for squirrels, rabbits and deer farther from the path. Tree crowns respond more strongly in ordinary breezes. To see the new forest in an updated build, save on dry ground with **K**, then select the destination again from **F10 → Explore Verdant Valleys**. Returning to a previous save keeps its original trees.

**Windows 128** at `a02042bb`. Save your current journey with **K** on dry ground. In solo play press **F10**, open **Explore Verdant Valleys** and choose **High Corrie**. Look left under the canopy for young firs and hemlocks. Wildwood and Wildwood Ridge have different mixes of the same four forms. Each new visit saves on arrival. Walk with **W**, switch views with **V** and look under the trees. **F5** returns to the previous saved journey.

The [woodland comparison notes](docs/STATUS.md) cover forest floors, wildlife and shallow water. In all three woodland destinations, look down beneath the trees for twigs, moss and broken litter. WhiteRun now breaks up reflected light over fast, shallow gravel runs in all three woodland destinations. The spray, cliff and dry understory studies remain experimental.

**Wildwood Ridge** takes you through mixed woodland towards the coast, with glacial spurs rising on the right. Look for deer among the trunks. **Wildwood** has a dense mixed forest above the shore. **High Corrie** opens into a glacial valley with a separate forest, an exposed high wall and a gravel stream. Look for three distinct young spruce crowns against the sky, fuller low blueberry bushes and a softer transition from stream gravel to grass. Cones, bark, moss and seedlings gather beneath the trees. Deer and squirrels respond to the player. Travel can still pause while collision and planting finish. In High Corrie, one tested stretch lies about 16 metres forward and 40 metres left of the arrival point. The finer rock relief remains experimental. See the [delivery log](docs/STATUS.md) for performance and test limits.

**Windows 116** added Glacier Shelf, Tidal Sound and River Gorge to the solo valley menu. All three passed standalone editor entry, walking, save and return at 03dff7b8. N and existing journeys keep their original generation rules. Check the launcher for the current Windows version.

**Verdant Valleys 114** passed Windows testing at `40f5f726`. In solo play, F10 → Explore Verdant Valleys opens a choice of Verdant Cove, Birch Strand and Amber Bluff. Save with K on dry ground first. Choosing a valley starts a new journey and saves the arrival. Existing journeys keep their original geography.

**Windows 115 PASS** at `b90a3d10`. Five additional maple and birch shapes appear across Birch Strand and Amber Bluff. All three valleys passed Windows entry, walking and saving.

**Cove 112** passed the standalone editor walk and return at `14a1cd47`. The verified Windows package is available from the local launcher. In solo Windward, save with K on dry ground, then open F10, choose Explore Verdant Cove, confirm and select Return to the world. Walk forward with W and tap V after two seconds. The maple on the left has a branching lower crown, the spruce by the water holds more needles and the cliff on the right has stronger surface relief. The new valley is solo only. [Build evidence and current trials](docs/STATUS.md)

**Verdant Cove 111** passed Windows verification at `e156c11d`. In solo Windward, open the book with F10 and choose **Explore Verdant Cove**, confirm and select **Return to the world**. It opens a separate mountain valley and writes an arrival waymark. Save your current spot first with K on dry ground. Windward and other journeys keep their original terrain. Check the launcher for the published number.

**Windward 109** passed the Windows route. Hold W toward the sea, tap V after three seconds and look to the right as the meadow opens. The red spruce now cover 6,497 of the original 7,666 tree positions. That release uses the previous terrain generator. See [the route, comparisons and limitations](docs/STATUS.md).

**Windward 108** introduced 46 red spruce along the opening woodland and 296 added plants along the trail, meadow and ford. The existing island geography is preserved.

**Windward 106** adds an understorey clearing, forest soil and stone treatments, plant motion under wind and footsteps, trout escapes and six shoreline variations. Hold W from the opening view and switch perspective with V. See [release evidence](docs/STATUS.md).

**Windward 105** adds Wardrobe under F10 in third person and varying gull turns on the east coast. See [validation and controls](docs/STATUS.md) and the [Verdant scope register](docs/23-INTEGRATION.md).

**Genesis • 2026-12-16** · Windward runs in Unreal Engine 5.9. Walk downhill through the spruces to the cove, switch into first person and follow the beach. See [test evidence and limitations](docs/STATUS.md).

## Project Kestrel · The Art of Flight

**Planned traversal.** Carry a folding glider up a mountain, step off and choose a landing in the valley. The same jump in the meadow should barely extend a hop. Start with [First Flight](docs/99-KESTREL-01-FIRST-FLIGHT.md). Later, refit the wing at a workbench or launch from a water-powered winch.

[Seven missions](docs/95-KESTREL.md) · [Flight and wind](docs/96-KESTREL-FLIGHT.md) · [Workshop and tow](docs/97-KESTREL-ENGINEERING.md) · [Integration](docs/98-KESTREL-INTEGRATION.md) · [Field tests](docs/100-KESTREL-QUALIFICATION.md) · [Launch prompts](docs/101-KESTREL-LAUNCH.md) · [Actual build status](docs/STATUS.md)

## Visual standard · 21 December 2026

[Lantern Hollow](docs/135-LANTERN-HOLLOW.md) sets the minimum level of visual craftsmanship for the whole game. The first comparison keeps Wildwood's geography and changes the visible forest, ground and rock. This is owner direction. See the [delivery log](docs/STATUS.md) for what is actually available in each build.

## Design direction

**[Project Earthworks](docs/Earthworks/README.md)** · Design for a fully editable landscape. Dig a pond, save the soil for a garden, turn rock into a path and divert a stream. [The Garden by the Stream](docs/Earthworks/Field-Tests.md#the-garden-by-the-stream) describes the planned playtest.

**Design · [Project Weatherglass](docs/Weatherglass/README.md), [Living Air](docs/Weatherglass/Living-Air/README.md) and [Ingenuity · Instrumentation and Control](docs/Ingenuity/Instrumentation/README.md)** · Follow a gust from a meadow into shelter, measure it with a wind station and use the signal to protect a working mill. Start with [the storm walk](docs/Weatherglass/Approaching-Storm.md) or [the workshop observatory](docs/Ingenuity/Instrumentation/Observatory.md).

**[Project Keystone](docs/Keystone/README.md)** · Design for shared materials, parts and [personal measurement settings](docs/Keystone/Measurements.md). Follow one wet twig from forest to workbench in the [first proposed test](docs/Keystone/Field-Tests.md).

**[Stories to build toward](docs/Stories.md)** · Seven design scenes connect [Menagerie](docs/Menagerie/README.md), [Keepsake](docs/Keepsake/README.md), [Tailor](docs/Tailor/README.md), [Expedition](docs/Expedition/README.md), [Equilibrium](docs/Equilibrium/README.md) and [Daedalus](docs/Daedalus/README.md). Each pairs a moment in the world with an engineering test. Gameplay verification remains open.

**[Wayfinder III · Ink & Earth](docs/82-WAYFINDER-III-INK-AND-EARTH.md)** sets the manuscript identity and interaction priorities. [Wayfinder II](docs/53-WAYFINDER-II.md) retains native controls, gameplay contracts, accessibility and separate visual acceptance. Both describe one interface team.

**[Project Echoes · A history the player can leave alone](docs/Echoes/README.md) · Design.** Find a lost mill, learn why the road fell silent and choose whether to restore the drive, build elsewhere or keep walking. [First outing](docs/Echoes/Forgotten-Mill.md) · [Candidate architecture library](docs/Echoes/Assets.md)

**[Project Hanami · The Blossom Valleys](docs/Hanami/README.md) · Design.** [Rosewater Hollow](docs/Hanami/Rosewater-Hollow.md) is a proposed cherry forest around a mountain lake. The first walk follows fallen flowers from evergreen shade to a stream. [Blossomfall](docs/Hanami/Blossomfall.md) describes the seasonal showers. [Field tests](docs/Hanami/Field-Tests.md) cover all twelve phases.

**Project Verdant II · The Living Wilderness.** [Seven assignments](docs/54-VERDANT-II.md) bring distinct communities, forest layers and weather-driven life to continuous playable terrain. [Terra](docs/47-VERDANT-TERRA.md), [Arbor](docs/48-VERDANT-ARBOR.md), [Biosphere](docs/49-VERDANT-BIOSPHERE.md) and [Aesthetica](docs/50-VERDANT-AESTHETICA.md) work with [Ecoregions](docs/55-VERDANT-II-ECOREGIONS.md), [Relics](docs/56-VERDANT-II-RELICS.md) and [Zephyr](docs/57-VERDANT-II-ZEPHYR.md). Core [integrates](docs/58-VERDANT-II-INTEGRATION.md) and publishes independent improvements. [V01–V05](docs/51-VERDANT-QUALIFICATION.md) and [V06–V15](docs/59-VERDANT-II-QUALIFICATION.md) describe the tests. See the delivery log for what actually shipped.

**Productive work only.** [Guide 44 — execution and parking](docs/44-PRODUCTIVE-EXECUTION.md) requires every specialist to deliver real independently actionable work, then safely stop when ready/blocked/complete with no further worthwhile increment. Core integrates promptly; no busy polling, redundant audits, repeated unchanged builds/tests or invented work. All authorized tracks, including the seven Verdant tracks, need not run continuously.

**Project Tether · 19 December 2026.** One additional specialist will build the handheld grapple using Ingenuity's shared line. Build the [first refit](docs/63-TETHER-ROPE.md#first-refit) alongside catch and recall. Swap gears, drum and rope on the same device, retry the load and carry the results into the first powered climb. [Handling](docs/64-TETHER-GAMEPLAY.md) · [Integration](docs/65-TETHER-INTEGRATION.md) · [Test routes](docs/66-TETHER-QUALIFICATION.md). Planned work. Consult [verified builds](docs/STATUS.md) before looking for controls in Play.

**Physically assembled engineering.** [Guide 45 — Ingenuity physical construction](docs/45-PHYSICAL-ENGINEERING.md) extends [Project Ingenuity](docs/41-INGENUITY.md): individually placed gears, shafts, bearings, chains, belts, ropes, pipes, conductors and devices; free placement or optional snap; geometry-based valid/imperfect/invalid connection previews, actual energy networks, working lights, pumps and machinery. A real workshop and player-built functional assemblies are the intended next experiences, **not claimed available** until Core verifies and publishes ordinary builds. See [guide 34](docs/34-TANGIBLE-PLAYABLE-PROGRESS.md) and [the delivery log](docs/STATUS.md).

## The First Expedition · 18 December 2026

[Seven new implementation tracks](docs/35-FIRST-EXPEDITION.md) join the original six. Landscape, Journey, Identity & Wardrobe, Wilds, Homestead, Ingenuity and Driftwood are active assignments. Check [actual evidence](docs/STATUS.md) before assuming any feature is in Play.

### Earlier Windows builds · 096–104

**Windward 104 · verified Windows Development** · At release, Play selected 104. Watch the same trout travel upstream and downstream past the rocks at the ford. Nearby plants appear earlier in the clearing. [See matched observations and test limits](docs/STATUS.md).

**Windward 103 · previous release** · Follow the stream to the ocean. Water gathers from the surrounding hillside and accelerates through steep reaches. Look for ferns and flowers under the spruces, follow a rabbit as it changes direction, and watch the trout move between feeding spots. Hold Left Alt while walking and switch views with V. [See the route, flow measurements and remaining limits](docs/STATUS.md). From a fresh start, hold S+A for two seconds and A alone for another 2.6 seconds to reach the ford.

**Windward 102 · previous release** · In solo play open F10 → Settings → Developer → World tuning → Streams & rain. Adjust the two spray sources, stream foam, wading trails or rain impacts. Restore section resets the five temporary controls. The menu checks ran in the editor. [See evidence and the open ankle foam issue](docs/STATUS.md).

**Windward 101 · previous release** · Press V at the clearing and hold W toward the cove. Watch the grass to the right before you reach the trees. A rabbit lifts its head and moves away. See the [wildlife comparison and limits](docs/STATUS.md).

**Windward 099 · verified Windows Development** · At the clearing, press E and sit. Press V, hold Left Alt and turn your head without rotating your explorer. Release, stand up, then use B, right-click and left-click to take a photograph. Page Up reviews the full print with the conditions at capture when space permits. Look beside the creek boulder for widening foam on slowing water. See [delivery status and limits](docs/STATUS.md).

**Windward 098 · verified Windows Development** · Press F10, open Settings and use the right arrow to reach Quick settings. The categories stay visible while you edit. Apply saves the change. Leaving with an unsaved change asks what to do. Open Journal and choose Record conditions to start a private note with your bearing, wind and rain. Add your own words and save. See the [delivery log](docs/STATUS.md) for the separate menu and package checks.

**Windward 097 · verified Windows Development** · Face the water through the firs and press V. Run with W and Left Shift, then release both to see the view settle. Try Space before braking. At the creek, the small foam patches following the boots are more translucent. See the [delivery log](docs/STATUS.md) for test scope and release status.

**Windward 096 (verified Windows Development)** · At arrival press E for Field actions, sit or wave and reopen to stand. F10 also works if E was already assigned. Raise the camera with B then right-click, hold F to lock focus, left-click and wait for the save. Page Up with the guide visible opens review. Wheel up inspects the centre, wheel down restores the frame. Backspace closes review. Lower and stow, then open the Journal for details, favorites and image-only export. In the creek watch foam turn at the boots and listen to the timing of each step. See [verification and limitations](docs/STATUS.md).

### Project Artisan · gathering and crafting

[Project guide](docs/123-ARTISAN.md) · [Effortless crafting](docs/124-ARTISAN-EFFORTLESS-CRAFT.md) · [From Tree to Water](docs/132-ARTISAN-TREE-TO-WATER.md) · [Playtests](docs/134-ARTISAN-PLAYTESTS.md)

A fallen billet becomes a paddle. A tree you remember becomes a canoe. Choose the result in one gesture or take over the grain, cut and balance. Seven proposed phases, beginning with a working handmade paddle at an existing canoe. Design only.

### Expansion design and specialist index

The owner has authorized the following new independent implementation tracks **now**, alongside the six existing chats. The [First Expedition mandate](docs/35-FIRST-EXPEDITION.md) and [shared integration contracts](docs/43-EXPANSION-INTEGRATION.md) supersede prior scope deferrals; they do not imply features have shipped. Core alone integrates and publishes ordinary playable releases. Preserve one canonical world, existing player saves and one coordinated resource/packaging domain.

| New track | Active goal |
|---|---|
| [The Living Landscape](docs/36-LIVING-LANDSCAPE.md) | Diverse scenic geography, richer vegetation/geology, waterfalls and atmospheric beauty |
| [The Explorer's Journey](docs/37-EXPLORERS-JOURNEY.md) | Real discovery/cartography, field instruments, expeditions and physical environmental interaction |
| [Project Identity & Wardrobe](docs/38-IDENTITY-WARDROBE.md) | Character creator, modular clothing and saved outfits |
| [The Living Wilds](docs/39-LIVING-WILDS.md) | Ambient birds/fish and larger realistic animals, habitat and ecology |
| [Project Homestead](docs/40-HOMESTEAD.md) | Campsites, building, furnishing, persistent homes and docks |
| [Project Ingenuity](docs/41-INGENUITY.md) | Hydraulics, mechanical/electrical systems, energy conversion and player-built machines |
| [Project Driftwood](docs/42-DRIFTWOOD.md) | Physics-based canoe, boarding/paddling, future verified sailing and marine exploration |

The following designs extend the original seven assignments.

| Related design | Scope |
|---|---|
| [Project Cadence](docs/Cadence/README.md) | Planned playable music, automatic duets, expressive performance, Studio MIDI, composition and musical machines. [Songs Around the Fire](docs/Cadence/Field-Tests.md) is the first target. |
| [Ingenuity · Audio Engineering](docs/Ingenuity/Audio/README.md) | Planned pickup, amplifier, effects, loudspeaker design, recording and sound systems. [The listening bench](docs/Ingenuity/Audio/Bench.md) tests a powered cabinet. |

The milestone is exploring newly beautiful places, recording a discovery, observing wildlife, customizing an explorer, building a campsite or home, operating an actual functioning device and paddling a canoe. Deliver each qualified slice independently, without a global completion gate or mandatory grind. All existing specialist missions remain active and extend to their new consumers. See [actual status](docs/STATUS.md) for implementation evidence; existing play instructions below are not a claim that future features are installed.

## Earlier priorities · tangible playable progress (2026-12-18)

The [shared playtest contract](docs/34-TANGIBLE-PLAYABLE-PROGRESS.md) makes the next integrated release's noticeable improvement the focus of all thirteen development chats. Core continues environmental quality and Confluence, Embodiment improves the explorer, Optimization improves smoothness and readiness, Free Gaze improves camera feel, Field Camera improves the photography loop, and Wayfinder exposes real controls and interactions. Each substantial integrated delivery will identify **WHAT YOU WILL NOTICE IN THE GAME**, exact build/revision/activation, where to go, actual controls, expected result, actual evidence and limits. Build 093 is the intended comparison anchor when reproducible; [status](docs/STATUS.md) and the live launcher, not this design direction, establish what is available. Existing integration, resource, licensing and verification rules remain in force.

**Windward 095** · Press V and turn on a sunny beach to check the first-person shadow. Hold Shift downhill and release to feel the new camera response. Adjust running motion, sway, acceleration and pitch in **F10 → Settings → Camera → First person → Stride and balance**. **Settings → Audio → Surf & streams** controls the coast and creek together. The [delivery log](docs/STATUS.md) separates editor walkthroughs, packaged checks and pending work.

## Genesis Core, delegated refinement and parallel player experience

**Free Gaze and Field Camera, Development build 084 onward** · Launch Play or start the packaged game directly. Press B to equip, tap the right mouse button to raise, click the left button for one picture, then tap the right button to lower and B to stow. F focuses on the subject. Hold Left Alt to look around in third person. Remap controls in Settings → Keybinds under View and Field camera. O still takes quick photographs. Use Stock Camera.cmd or `-StockCamera` for the previous view. The Five Faces showcase retains its reference cameras. Editor trials and packages 080–083 use `-FreeGaze -FieldCamera` for the combined camera walk.

**Taking and reviewing photographs in 088** · Centre your subject for autofocus. Z and X hold a manual focus distance as you zoom. F resumes autofocus. Tab cycles the two control guides and a clean view. After “Photograph saved”, keep the camera raised with a guide visible.

| Key | In the finder | While reviewing a photograph |
| --- | --- | --- |
| Page Up | Open the last field photograph | Return to the finder |
| I | Show or hide the last photograph’s histogram | Toggle strong edges in cyan and saturated channels in red |
| Left mouse | Take a photograph | Close the review |

For older pictures, open **F10 → The Explorer’s Journal → Photographs**. Select a print to view it or write a field note. **Settings → Camera → First person** adjusts walking, breathing and landing. **Settings → Camera → Camera movement** adjusts the follow camera. Review and histogram keys are in **Settings → Keybinds → Field camera**.

[Project Confluence](docs/33-CONFLUENCE.md) tracks river flow, wave interaction and local water effects. The [camera handoff](docs/23-INTEGRATION.md) records the current experimental controls and who owns each integration point.

[Project Stillwater](docs/88-STILLWATER.md) plans **lakes, woodland ponds and alpine tarns**. [The First Waters](docs/92-STILLWATER-01.md) joins [Odyssey’s first valley](docs/85-ODYSSEY-01-FIRST-VALLEY.md) at the waterfall and follows the lake to its outlet. See [living shores](docs/90-STILLWATER-SHORES.md), [future dams and hydropower](docs/91-STILLWATER-ENGINEERING.md) and [implementation prompts](docs/94-STILLWATER-LAUNCH.md). See the [delivery log](docs/STATUS.md) for playable availability.

**Living Lens in Windward** · In solo play, sprint away from the creek, turn around and retrace your steps. Nearby grass can reuse its original placement for up to 11 seconds after leaving the active area. Starting a fresh patch along the creek also reuses nearby riverbed samples while fitting roots. Both paths keep the same plant density and draw range. Use `-MeadowStock` for a comparison with both disabled. See the [measured scope](docs/STATUS.md) for route details.

**Following the creek by ear** · From a fresh Windward start, leave the camera facing ahead. Hold **S + A** for two seconds, then release **S** and keep holding **A** for about 2.6 seconds. Stop in the shallows. This route uses default keys and walk speed. From a saved position, follow the sound to the channel. Compare the quiet bank and the current splitting around a boulder. Turn slowly with the mouse. The sound should stay with the water. Follow it towards the sea, then step into the wash. Try R in solo play and compare rain in the open with rain under the trees.

In Windward, stop in moving water and look down across the stream. Small flecks peel off each shin and drift downstream even when you stand still. On land, look for temporary pressure in grass and tread marks on damp sand. [River research and measured profiles](docs/research/RIVER-PHYSICS.md) explain the limits of the current simulation.

Stand still in the current, turn sideways and watch small bubbles break away from either side of each shin. Follow them downstream while the pressure crest stays beside the boot. Walk out in the rain, then turn your back to the wind to see the wet wool darken and the cape edges lift. For authoring, the island's **Hydrology → Stream Foam** controls the local patch budget. Set it to zero to isolate the underlying water.

Hold forward, add a strafe key and then release it while continuing forward. The keyboard turn eases in and out. In the stream each immersed leg keeps its own ripple timing through changes in pace and direction.

In third person on Windward, run downwind, jump and turn back into the gusts. Try the same route after rain. The cloak follows the tunic across the shoulders and hem. Watch the ends of the hair at the collar as wet strands settle together.

**[Start the lead chat](docs/18-REFINEMENT-MISSIONS.md)** · [Run a slice](docs/12-CONTINUOUS-DEVELOPMENT.md) · [Deliver a playable build](docs/16-BUILD-PIPELINE.md)

One persistent Genesis Core chat owns implementation and integration. At every playable slice it delegates Visual Fidelity and Optimization to its own Codex subagents using the same stable revision, queues a background package, and immediately starts the next slice. The subagents return focused changes to Core for integration. No separate user-managed refinement chats are required. Five additional scoped implementation tracks, Embodiment, Wayfinder, the owner-authorized Optimization Campaign, Field Camera and Free Gaze, may run concurrently under Core's integration authority; see [parallel delivery](docs/22-PLAYER-EXPERIENCE-DELIVERY.md) and [The Living Horizon](docs/24-OPTIMIZATION-CAMPAIGN.md). Packaging runs independently, with a strict limit of **four versions including staging**.

The Woods and Meadows Windows Development build passed automated launch and movement checks. Trunks and boulders have simple collision. Grass and branches remain cosmetic. The host checks shared island identity before a second player joins.

| Guide | Use it to |
|---|---|
| [12 · Continuous development](docs/12-CONTINUOUS-DEVELOPMENT.md) | Assign a slice, exchange revisions and integrate late returns |
| [13 · Visual fidelity](docs/13-VISUAL-FIDELITY.md) | Review lighting, motion and composition on a coastal walk |
| [14 · Performance](docs/14-PERFORMANCE.md) | Compare frame pacing, CPU, GPU and memory with the same scene settings |
| [15 · Environmental simulation](docs/15-ENVIRONMENTAL-SIMULATION.md) | Connect wind, foliage, waves, weather, light and sound |
| [16 · Build pipeline](docs/16-BUILD-PIPELINE.md) | Queue, rotate, smoke-test and publish a Windows build |
| [17 · Resource coordination](docs/17-RESOURCE-COORDINATION.md) | Protect play sessions, editor work, disk space and benchmarks |
| [18 · Refinement missions](docs/18-REFINEMENT-MISSIONS.md) | Launch the single lead chat; use the two internal delegation templates |

## Player experience design (new parallel tracks)

These guides define intended development, not completed features. World development continues independently.

| Guide | Scope |
|---|---|
| [19 · Game design and feel](docs/19-GAME-DESIGN-FEEL.md) | Exploration, emotional experience, visual identity and shared discovery |
| [Project Headway](docs/Headway/README.md) | Natural progression, personal mastery and a [Field Journal](docs/Headway/Field-Journal.md) for discoveries, ambitions and memories. Design, HW01–08. |
| [20 · Embodiment](docs/20-EMBODIMENT.md) | Shared animation library, body, contacts, expression and [paired playtests](docs/Embodiment/Shared-Playtests.md) |
| [Touchstone](docs/Touchstone/README.md) | Physical interaction, ambient responses, [companionship](docs/Touchstone/Companionship.md) and continuous shared activities |
| [Traverse](docs/Traverse/README.md) | Locomotion, obstacles, climbing, moving supports, recovery, general emotes and poses |
| [21 · Wayfinder](docs/21-WAYFINDER.md) | Original UI contracts, extended in guides 53 and 82 |
| [53 · Wayfinder II](docs/53-WAYFINDER-II.md) | Native functional controls, recovery, accessibility and acceptance tests |
| [82 · Wayfinder III](docs/82-WAYFINDER-III-INK-AND-EARTH.md) | Current manuscript direction, interaction priorities and ink motion |
| [22 · Player experience delivery](docs/22-PLAYER-EXPERIENCE-DELIVERY.md) | Independent milestones, source/asset ownership, integration and resource coordination |
| [24 · Optimization campaign](docs/24-OPTIMIZATION-CAMPAIGN.md) | O00–O11 parallel performance missions and evidence |
| [25 · Performance architecture](docs/25-PERFORMANCE-ARCHITECTURE.md) | Canopy, streaming, atmosphere, water, particles and adaptive quality |
| [26 · Performance qualification](docs/26-PERFORMANCE-QUALIFICATION.md) | B01–B16 benchmarks and native performance observatory |
| [27 · The Living Lens](docs/27-LIVING-LENS.md) | Perception-driven realization and one authoritative world |
| [28 · Visibility and realization](docs/28-VISIBILITY-AND-REALIZATION.md) | Culling, streaming, simulation LOD and resource strategy catalog |
| [29 · Living Lens qualification](docs/29-LIVING-LENS-QUALIFICATION.md) | O11.0–O11.11 delivery and P01–P16 stress benchmarks |
| [30 · The Art of Discovery](docs/30-ART-OF-DISCOVERY.md) | First gameplay activity, parallel ownership and shared acceptance |
| [31 · The Field Camera](docs/31-FIELD-CAMERA.md) | Physical equipment, photography, optics, capture and journal |
| [32 · The Free Gaze](docs/32-FREE-GAZE.md) | Independent orbit, natural first person and camera transitions |

The owner has prioritized physical photography and a natural camera experience as the next gameplay work, alongside ongoing world/fidelity/optimization. These are targets, not yet verified gameplay; existing quick photography remains supported.

## Founding documents

- [The Art of Effortless Realism](docs/114-EFFORTLESS-REALISM.md) · Game-wide interaction and pacing principles
- [Project Quartermaster](docs/115-QUARTERMASTER.md) · Future inventory, materials, equipment, cargo and supply networks

- [AGENTS.md](AGENTS.md): binding implementation rules.
- [Genesis delivery plan](docs/01-GENESIS.md): start playing immediately; do not wait for all systems.
- [Vision and scope](docs/00-VISION.md)
- [Native Unreal authoring](docs/02-EDITOR.md)
- [World generation](docs/03-WORLD.md)
- [Character and co-op](docs/04-PLAYER-NETWORK.md)
- [Environment and rendering](docs/05-ENVIRONMENT.md)
- [Ocean and water](docs/06-WATER.md)
- [Architecture and persistence](docs/07-ARCHITECTURE.md)
- [Builds, performance and verification](docs/08-DELIVERY.md)
- [Roadmap and parallel work](docs/09-ROADMAP.md)
- [Project Causeway · civil engineering and transportation](docs/Causeway/README.md) · Design for eleven divisions, from a staked footpath to connected ports, railways and utilities. [The Workshop Road](docs/Causeway/Field-Tests.md#the-workshop-road) is the first proposed outing.
- [Technical references and asset policy](docs/10-REFERENCES.md)
- [Codex launch mission](docs/11-CODEX-MISSION.md)
- [Tangible playable progress — shared owner playtest contract](docs/34-TANGIBLE-PLAYABLE-PROGRESS.md)
- [The First Expedition — thirteen-track expansion](docs/35-FIRST-EXPEDITION.md)
- [Shared expansion contracts and qualification](docs/43-EXPANSION-INTEGRATION.md)

## Non-negotiables

Use a normal editable UE5 project, not a custom renderer or editor replacement. Start with the installed compatible UE5 version and standard template. Deliver playable checkpoints before polishing. Support first- and third-person in one character. Design for authoritative co-op from day one; a successful second-player connection is **not** a mandatory advancement gate when the owner accepts solo progress. Preserve all manual authoring. Keep the world capable of surprising its creators.

The first goal is walking around in a generated coastal wilderness, not finishing an RPG. Multiplayer, ocean improvements and art may advance independently.

## Field book

Press **F10** or the controller menu button to open the field book. Esc backs out of a menu in standalone play. In the editor, Esc still ends PIE. Choose **Settings → Keybinds** for 29 actions in Travel, View, Journeys, Environment and Five Faces. Select an action, then press a supported key or mouse button. Confirm any proposed swap. Menu navigation and F10 stay available for recovery. The **H** field guide reflects your bindings.

Use **Settings → Camera → Daylight exposure** and **Apply** to adjust the brightness of daylight on this device. The default is −0.5 EV. The correction fades out under moonlight. Photographic exposure compensation is temporary. **Settings → Developer** groups temporary world controls including the host's wading limit.

When browsing with the keyboard, **Back** returns to the selected photograph, note or keybinding. Canceling a photo note takes you back to the print or viewfinder where you started it.

### Reading the creek

On a fresh Windward island, turn left from the arrival clearing and walk about 19 m on a bearing of 250°. Follow the channel downhill to see the grassy cut give way to gravel bars and a sandy outlet. Earlier waymarks keep their original routes. Other islands need a downhill path to open water for a creek to form.

In **Showcase.cmd**, press **period** eight times from the walking view to face the river mouth. Use **2** for the falling water in Golden Coast, then **4** for Ocean Tempest. Watch where the outgoing current parts the foam and the next wave pushes back up the channel. Press **period** again to return to walking.

Use **Settings → Interface → Field display → Expedition**, then **Apply**. The three gust bars sample the air 15 m upwind, at your position and 15 m downwind. Standing in the creek also shows water speed and depth. The arrow shows wind direction.

As host, press **R** to start a shower and **P** to hide the instruments. Look down at a bend from the bank. Watch the ripples spread and drift past a submerged stone, then compare them with a sheltered patch where the current turns back. As the rain continues, watch the water creep up the gravel.

Wade upstream, then turn and follow the current. Watch where the spray leaves each foot and how it drifts downstream. At the outlet, watch incoming foam split around the outflow as the waves recede.

### Measuring a crossing

**F10 → Settings → Developer → Performance → Show FPS** saves a small engine frame counter for this player. It updates about four times per second while walking. Clean view and photographs hide it. Capture can stay off.

To check a stutter, choose **Start capture**, close the menu and walk normally. Reopen Settings, stop the capture and choose **Frame report**. **Before menu** shows the mean and 1% low just before the most recent menu opening during capture. The first FPS row includes time spent navigating back to the report up to the moment you stopped. The windows can overlap. Start a new recording after taking a photograph.

In the frame report, **1% low** converts the average interval of the slowest 1% of frames to FPS. **p99** is the time in milliseconds that 99% of frames took or beat. At 86 FPS the full 512-frame window covers about six seconds. The six slowest frames determine the low. One long stall can make it drop while p99 barely moves. Repeat a walk without taking photographs and compare the counts over 33 and 50 ms to check for recurring hitches.

Windward now wears the Wren portrait, Ridge tunic, cloak and leather boots when the local set is installed. Press **V** to enter first person and look down at the ford to see the boots in the current. The two skeleton-bound meshes are private dependencies. Keep them out of Git. The integration machine checks their SHA-256 hashes with `Tools/LocalOutfit.py` before staging. An editor checkout without the bindings keeps the template body. Use `-ClassicWalker` for the original presentation.

Wren’s hair responds to head movement, wind and rain. Use `-ExplorerLegacyHair` to compare the prior hair motion on the same outfit.

At the ford, look down with **V** and turn across the current. Visible boot strikes use the animated foot in both camera views. The ring starts at contact and drifts with the water as the boot moves on. Between 35 and 60 cm of water, the splash moves from the toe toward the point where the leg breaks the surface. Wade deeper to see water part around your waist in two low fans. The game falls back to movement when the pose is unavailable. Crossing the wading limit still returns you to safety.

For a clearer view of the spray, walk out from the beach in third person and watch either side of the cloak. As the water gets deeper, each stride releases droplets along your path for up to 155 ms. Once airborne they follow their own trajectory under wind, drag and gravity.

In a Development build, open **Settings → Developer → Performance**. Choose **Start capture**, enable **In-game graph** if desired and return to the field. Walk through the creek in both directions. Return to **Performance**, choose **Stop capture** and open **Frame report**. The report covers up to 512 recent engine frame intervals. Display refresh and input latency require separate measurements. Capture is off by default. Keep photography separate from timing runs.

## Getting started

Use Windows, Git LFS, UE 5.9.0 CL 61469031 with templates installed, Visual Studio 2022 C++ tools, Windows SDK 10.0.26100 and .NET Framework SDK 4.8.1. From the checkout in PowerShell, point `$Engine` to the directory containing Engine and Templates.

```powershell
git lfs pull
./Tools/Setup.ps1 -Engine $Engine
$project = (Resolve-Path ./UnwrittenLands.uproject).Path
& "$Engine/Engine/Build/BatchFiles/Build.bat" UnwrittenLandsEditor Win64 Development "-Project=$project" -MaxParallelActions=2 -NoHotReloadFromIDE
& "$Engine/Engine/Binaries/Win64/UnrealEditor.exe" $project
```

Press **Play**. Move with WASD, look with the mouse, jump with Space, hold Shift to sprint and press V to switch cameras. Esc ends PIE. The starting map is under `/Game/UnwrittenLands/Worlds/Maps`. The fallback `/Game/ThirdPerson/Lvl_ThirdPerson` uses Epic’s original controls. For the native character, inputs and course, Setup copies the required assets locally from the installed template. It refuses to overwrite modified assets.

In solo play, **K** saves a spot on dry ground. **N** creates a new island with a hidden seed and saves its arrival point. **L** continues the latest save. **F5** steps back through earlier saves. **H** shows these controls. Save your current position before leaving it. Each save creates a separate small file. Opening the map starts at the authored clearing until you choose a save. Incompatible saves stay on disk.

**T** moves the sun down over the inlet over ten seconds. Press it again to return to afternoon. The host controls daylight in multiplayer. **G** cycles Performance, Balanced, High and your original scene settings. These presets affect shadows, post-processing, effects, reflections and global illumination. They leave resolution and textures alone. In a single-editor multiplayer test all windows share the same renderer.

Hold the **right mouse button** to narrow the field of view and inspect the far shore. Release to return to the original lens. Tap **V**, **T** or **G** to change the view, daylight or graphics on key release.

**P** hides or restores captions locally. **H** restores the help card. **O** takes a viewport screenshot and logs camera location, rotation and field of view. Look under the active user directory in Saved/Screenshots. Edit **MI_RiverSurf** for wind sea relief, crest lace, ripple damping and GaleResponse. Adjust **EdgeFeather** to thin the last few centimetres of foam. Assign **MI_Swash** for the 029 water shader.

In **Play.cmd**, stand near the beach with grass and firs in sight. Tap **R** for showers, again for heavy rain, and once more to clear. This works while exploring your island and in Showcase. The host controls rainfall in multiplayer. Tap **Y** for a stronger wind. Keep still as gusts pass across the grass and treetops. The wind builds over seven seconds and the swell takes eighteen. Look along the shoreline for spray peeling off the crests. Press **Y** again to ease the wind.

Press **J** to follow a gust where you stand. The arrow points downwind relative to the camera. The number gives mean wind speed. The three bars show relative gust strength 15 m upwind, here and 15 m downwind. Watch for a rise on the left, then in the middle, then on the right as the gust passes. Gusts can also fade or grow between samples. In a fixed showcase view the center sample follows the camera. Press **J** again to hide the display. Each player controls their own display.

For a wind comparison, use **Showcase.cmd**. Press **4**, then **period** once for the river bend and again for the shoreline. Give the swell 18 seconds to build. Watch for streaks of foam and spray leaving raised crests. Press **period** two more times for the clearing. Watch patches of tall grass bend beside the path. The next two views show boughs and the forest edge. Switch to **1** without moving the camera and watch the trees settle before the sea.

On the island actor, **Water → Spindrift** sets the onset speed, burst density and spray material. Spray is cosmetic and local to the camera. Clear the material to disable it. **M_StoneGrass** and **MI_NaniteNeedles** have separate bending controls. Narrow tufts along rocks bend less under the same gust. For the earlier grass response use **M_FieldGrass**. To revert the foliage, restore the grass and spruce overrides to **M_GaleGrass** and **MI_GaleFir**.

Gusts move across the island in overlapping patches with different speeds and directions. Nearby plants share the broad gust but recover individually. **Gust At** takes world coordinates, server time and a response delay in seconds. It returns a normalized gust envelope. **Wind At** returns the mean wind vector in m/s. Wind strength controls the amount of movement.

The optional **Showcase.cmd** launcher uses the same game with `-FiveFaces` and a separate user directory. Showcase uses the same Windward creek as a fresh game and disables waymarks. Append `-ClassicCoast` to `-FiveFaces` for the original version 2 comparison route. Press **P** for a clean view, then **period** to cycle eight cameras and return to the player. The top number row selects the first lighting and weather profiles. **1** Morning Stillness, **2** Golden Coast, **3** Passing Squall, **4** Ocean Tempest, **5** Moonlit Waters.

Press **3** and **comma** to see the wind pick up before rain arrives. Press **4** for heavier rain. Tap **Y** to let the drops fall straight down, then again to see them slant with the wind. Press **1** to clear the shower and **comma** to walk. Each profile's Rain level scales a moving shower pattern. **Rain At** queries local intensity using a world position and server time. **Set Rain Intensity** retargets rain over three seconds without resetting wind or light. Set **Weather → Sound → Showers** to change the local rain loop. Look down at the water beside the camera to see individual strikes. Return to shore and walk through the shallows for a foamy wake. Ground moisture follows the shared weather profile and dries gradually. Droplets and small splashes are local visual effects.

For **Moonlit Waters**, press **5** and look across the inlet. Let the sky darken and your view adapt. Try **period** once for the reflected moon and four more times for the firs. Press **1** to return to morning. Edit the island's **Weather → Night** settings for moon direction, illuminance, exposure and material. The Moon value in each profile controls the transition. A fixed star field and a gibbous disk share M_NightSky. The same moving water reflects the sun and moon.

In the showcase, **comma** takes you straight to a low view across the wind. Press it again to walk. After choosing weather, **Y** calms the wind and restores the profile speed on a second press. The **[** and **]** keys adjust the target by 2 m/s, limited to four times the island's base speed. Try **4**, **comma**, then **Y**. The air settles while larger swells keep rolling. Selecting a profile resets the wind target.

Edit the island’s **Showcase → Faces**, **Transition Seconds**, **Wind Adjustment Seconds**, **Windward Crosswind** and **Windward Views**. **Crosswind View** and **Reference Views** retain the original comparison route. Wind and cloud changes take 55% of the profile transition duration. Larger swells and surf take 180%. Adjusting wind speed separately takes two seconds by default and leaves light, cloud coverage and swell on their own clocks. For developer testing on ordinary islands, start with `-FaceControls`. Only the host can select weather or adjust wind in multiplayer. Weather is session state. Ordinary play keeps its usual controls and saves.

Tap **Y** to raise the wind and again to ease it. Watch the trees and ripples first, then the larger swells. Try reversing halfway through. The host controls the transition. In **Weather → Front**, change the wind and swell multipliers or their separate rise times. **Wind At** and **Swell At** expose the current transition to Blueprints using server time. Wind direction stays fixed during the change. Weather is session state and is not saved with a waymark.

**[Project Quill · UE5 Developer Toolkit](docs/102-QUILL.md)** is planned for the Unreal Editor. The first requested workflow is to preview a forest change, compare it at the same viewpoint, undo it and walk the result in PIE. See the [full implementation assignment](docs/105-QUILL-LAUNCH.md) and [acceptance walkthrough](docs/104-QUILL-QUALIFICATION.md). The native controls below remain available independently.

Select **Cape • Island and tide** in the Outliner. The map displays a transient preview on open. In Details, expand **Island**, edit the Recipe seed, radius or relief and use **Preview**. **Clear Preview** removes the generated surfaces. Play rebuilds the region with collision. Terrain is procedural mesh geometry and cannot be sculpted with Landscape tools. The master materials are under `/Game/UnwrittenLands/Environment`.

The **Spruce** mesh slot holds **SM_FirNanite**. Open that asset in the Static Mesh Editor to inspect Nanite, the fallback detail levels and simple trunk collision. Edit **MI_NaniteNeedles** to tune needle density, light transmission and bark contrast. For the prior conventional fir, restore **SM_Fir** and **MI_NeedleSprays** together. Rebuild the preview after changing the slot.

New Windward islands use **New World Version** 7 in **Grove**. Seed 1166 retains the familiar cove. Inland crests use the rounded profile introduced in version 6. The submerged bed now eases through river grade changes. Walk down the open path through the meadow or explore inland to find stands of firs. Moisture, slope and elevation vary the mix of open woodland, dense stands, meadow and bare beach. **Meadow Range** controls grass distance. Grass is generated in 12 m tiles prioritized by the local camera, with a margin for turning. Terrain, sea, trees and rocks remain island-wide. The editor preview shows grass near the arrival. The current fir material fades motion from 85 to 135 m. Keep **Canopy Motion Distance** above the end of this fade or set it to zero to disable the engine cutoff. Earlier waymarks retain their terrain and placement. Use `-FiveFaces -ClassicCoast` for the version 2 reference island and cameras. Press **N** for a new island in solo play.

For stone shading, edit **MI_StoneDetail**. Open **SM_BoulderFit** to inspect its fitted convex hull. In **Grove**, adjust **Grass Cover** and **Follow Grass Slope**, then rebuild the preview. **SM_Marram** has three detail levels. Grass placement follows local stone hulls and stream banks. **Grass Wind Clearance** reserves 43 cm for moving blade tips. Match it to the maximum displacement when changing the grass shader. Use **SM_Grass** with cover 1 and slope following off to restore the earlier tufts. Edit **MI_Riverbed** on islands with a creek and **MI_Afterwash** on dry islands for sand, soil exposure, grain relief, tint and loose cover. Adjust **FilmSheen** for broken reflections just behind a retreating wave. Assign **MI_StrandSand** to **Terrain Material** for the 029 surface. Neither choice changes collision.

Select **Marine cloud layer** for altitude, thickness and sampling. The directional light controls cloud shadow strength and resolution. In play, **Cloud Drift** on the island scales the layer's horizontal motion. The island looks for the actor tag **WindwardCloud**. Remove it to manage that layer yourself. The cloud material comes from the installed engine.

When hosting multiple views in the same editor process above Balanced shadow quality, Windward caps the five scene groups at Balanced for both views. Lower settings stay as they are. This keeps the cloud shadows and reduces scene effects. **G** in either view changes the shared preset. Ending play restores the previous settings. Add the **KeepPIEQuality** actor tag to the cloud layer to opt out. Solo and packaged games keep their original settings.

Walk into the shallows to leave rings and hear splashes. Beyond **Wade Limit** (145 cm by default, measured from mean sea level to your feet), the host looks for the last safe spot on the beach and falls back to the clearing. Release forward movement when you return. Save on dry land.

On a new solo island, follow the opening in the meadow toward the sea. Pause near the foam and watch the wet line for 15 seconds. The land generator shapes coves, short and long strands, exposed shelves and bluffs. Vary **SandBlend**, **SandMineralTint**, **SandPebbles** and **SandRippleRelief** on **MI_Afterwash**. A shore mask in terrain vertex alpha blends sediment into turf and rock. The wet band follows swell intensity and dries slowly after a storm. The Blueprint query **Trace Creek Course** returns downhill points to an open ocean outlet when a suitable path exists.

**Rain and runoff** · Check **Settings → Keybinds** for the rain control (default R). Water rises as the ground gets wet and recedes as it dries.

Under **Hydrology**, **Creek Material** uses **M_RiverOutlet** for rain rings, footfalls and current. Its outlet follows the same wave clock as the strand. Restore **M_Rill** for the 032 surface. **Bank Material** uses **MI_StreamDeposits** for the entire island when a creek is present. Its second UV channel blends gravel and saturated sediment into the surrounding soil. Clear Creek Material and rebuild to restore the original slope. **Water At** reports **Is Creek**, depth, surface height and velocity where the channel is above the tide.

In **Showcase.cmd**, press **period** once for the bend, three times from walking for a view down the hillside, or eight times for the outlet. Press **period** again after the last camera to walk.

At the outlet, select **4** for Ocean Tempest. Watch the sides of the current as the wave rises, then follow the rain rings back upstream as it recedes. Select **2** for Golden Coast to inspect the waterline in clear light.

In the island's **Water → Spindrift** settings, **Mouth Spray** controls how often the crest emitter looks for rising waves beside the current. **Rain Impact Rate** sets the maximum number of local water samples per second at full rain. Set it to zero to disable the extra airborne droplets while keeping the rings, ground and character splashes. On **M_RiverSurf**, **Outlet Foam Join** softens incoming foam at the crossing and **Outlet Lace Break** controls how the current breaks it into streaks.

New islands trace a downhill route to an open outlet where one is available. Bends follow steep falls more closely than gentle slopes. The steady current uses the wet cross section to estimate how fast the water must travel, including local reverse currents. Rain raises the channel by up to 3 cm. Waves interact with a localized outflow in the shallows. This approximates mixing and does not simulate individual obstacles, sediment transport or a full fluid volume. Small loose stones are cosmetic. Earlier waymarks retain their original generator versions and channel layouts.

Under **Water**, edit **Swell Gain**, **Choppiness** and **Shore Detail Depth** and rebuild the preview. The default 5 m band doubles wave mesh resolution in the shallows and extends across the dry edge. **SwashReach** on **MI_Lace** controls the advancing and retreating waves. Set it to zero to disable runup. Set the depth to zero for the original grid. Land, collision and saved world identity stay the same.

Open **MI_Lace**, the island's Single Layer Water instance. Adjust **CrossChopRelief** for wind chop and **WakeGain** for wake foam. Experiment with **ScatterPerCm**, **AbsorbPerCm**, **PhaseG**, **SeabedLight** and **WaterSpecular**. Its parent is M_Lace. It shares 16 long waves with gameplay water queries. M_ShoreWash keeps the three waves and foot ripples on an opaque surface. M_BreezeInlet restores the previous flat surface. In play, **Water At** approximates the long waves at a world point and server time. Signed depth follows the terrain triangles. **Valid** can change as waves flood or uncover a beach. **Mean Depth** remains zero above mean sea level. Cosmetic ripples and the horizon skirt are excluded. There is no swimming, buoyancy or water collision.

For a dedicated unattended test with the interactive editor closed, append `-unattended -NoLiveCoding -ExecCmds="py PIE.py" -HorizonTest -GenesisMetrics` to the editor command. The test ends its own editor session. Look for `GENESIS_PIE` in the project log.

In the island actor's **Weather** settings, change **Wind Velocity** in m/s or adjust **Ambience** and the sound references. The native Sound Waves live in `/Game/UnwrittenLands/Audio`. The game uses the imported assets directly. To reproduce the source WAVs for reimport, run `python Tools/CoastSound.py` with NumPy installed and an empty `Local/Audio` directory. The Boughs and Swash waves loop. Four different footfalls play according to distance travelled on the ground.

To try two players locally in Unreal Editor, choose **Play As Listen Server** and **Number of Players 2** in Play options. Return to **Standalone** and one player for solo saves. For the unattended loopback test, use `-unattended -NoLiveCoding -ExecCmds="py Companion.py" -CompanionTest -MULTIHOME=127.0.0.1` in a dedicated editor. Look for `GENESIS_JOIN` and `GENESIS_PAIR PASS`. This tests one machine, one editor process and the authored island. There is no online lobby.

This public repository must not contain restricted assets, engine source, personal information, secrets, or unlicensed third-party content. A project-specific license decision remains with the owner.
