# Coastal leader in a normal journey

Native155C imported and saved the private, unapproved draft in UE 5.9. Both levels passed the [recorded terrain replay](StagRim.md#after-mesh-reduction). After Glade155B, a separate reduced set at Wildlife/Coastal was assigned to the native palette. The existing leader keeps its identity. This updates the earlier isolated path in [Stag.md](Stag.md). Sole integration, asset custody and packaging stay with Core.

## Current solo check

Glade155C uses no stag switch. Use the Development Editor wildlife host
`-LivingWilds` with `-WildsAudit -WildTravel`, then
`python -B Tests/Wildlife/StagRim.py --log LOG --play`. The preview
reader stays separate. At 24 Hz enter Wildwood at frame 528, V at 889,
C at 908, right mouse at 942, F at 975, left mouse at 1005, right mouse
at 1050, C at 1080 and walk forward from 1105 to 1204. Hold until 1770.
Print 06 includes the leader. Glade155E repeats without wildlife logging.

For the unapproved private project use StagViews.py with
`-WildDraft -ReviewCoastal -RenderOffscreen -unattended -SaveToUserDir`
in a fresh user directory. Coastal155A did not advance every pose and B
caught stale single-node time. C reinitialized the animation node on each
sample and checked the time, requested level and ten different images.
These are stills and do not verify continuous motion.

## Native gate

1. Preserve both licensed files in Local/Fauna. The [Grab3D stag](https://grab3d.com/models/animals/red-deer-stag/) and [CC0 grant](https://grab3d.com/license/) match the pinned original. Use the 300,000-face rigged copy here, independent of other counts on the product page. The corrected input is CoastalStag-146.glb. In an admitted private UE 5.9 Development Editor session run StagImport.py with `-AuthorCoastal146 -CoastalStage=Coastal146` on a new stage. Keep both approvals false. The script can create packages. Use `-SaveCoastal146` only for that separate admitted save. It creates the five-clip derivative, new skeleton and material imports, duplicate SK_CoastalReduced with 46,000 / 10,500 triangle targets and an unapproved DA. It rejects wrong durations, landmarks, changed skeletons and sampled mismatches above 2.5 mm on the full raw and reduced compressed joint sets. Inspect the original skin, asymmetric rack, muzzle, eyes, neck and hair in motion. The source muzzle includes misweighted points. Keep the head moving as one unit.
2. With the unapproved draft loaded, run `Genesis.CheckCoastalLods Coastal146`. Require all eight STAG_SOLE passes and accepted=1. This checks indexed reference vertices, weights and built triangle counts only. Inspect in-motion toe support and slide through grazing, turning, slope, flight and braking. Check both shadow and full-color views and tune LOD screen sizes for the actual field lens.
3. After art review Core may check **Approved For Trial** and use `-WildStag -CoastalStage=Coastal146` in the standalone Development Editor. No copy to the game root is needed for a trial. Plain `-WildStag` keeps the older editor lookup. Use `-NoWildStag` for a fallback comparison.
4. For ordinary standalone play, after acceptance only, set **Approved For Play** on the native set and assign it to **Coastal Leader** on the existing DA_WindwardFauna in the native editor. The original default was empty. The palette is already referenced by ALivingWilds. The typed soft reference supports [asynchronous loading](https://dev.epicgames.com/documentation/en-us/unreal-engine/asynchronous-asset-loading-in-unreal-engine) without synchronous load in Draw. Verify the cooked reference chain includes the reduced body, skeleton, materials, textures and five clips, and excludes the 300k source. Check launch with no model switch. To revert, clear the palette field. Network play, multiple local eyes, disabled or unready sets retain all three ordinary members. There is no new actor, collision, census or save authority.

## Encounter and evidence

Choose solo **F10 → Explore Verdant Valleys → Wildwood**. At arrival look forward through the opening about 44 m ahead, slightly right. In the prior Wildwood 204 capture the closest herd was 277067188 with leader 2830876376, at approximately (44.7, 3.3) m relative to island origin. Use natural gaps between trees. Remain still and watch the adult lower its head. Press C to equip the camera, right click to raise, F to focus on the adult and left click once. Keep the saved photograph. Lower with right click and stow with C. Walk toward the herd until it reacts. Stop and watch the same adult slow down and feed again. Avoid following it through dense cover. Back away beyond 54 m and reapproach. Repeat once on a fresh visit. No forced wildlife or camera commands.

For Core's separate 24 Hz evidence run use `-WildsAudit` and, for editor path comparison, `-WildTravel`. Close the game normally. Read `python -B Tests/Wildlife/CoastalWalk.py LOG`, adding `--preview --paths` only for the corresponding staged editor visit. Check both LODs on the actual approach using [native LOD inspection](https://dev.epicgames.com/documentation/en-us/unreal-engine/skeletal-mesh-lods-in-unreal-engine). The log reports predicted level, render data count, evaluated neck height, actor position and matching ID. Require the real frame sequence and the actual print to show that animal. A print receipt cannot identify the subject or verify visibility. Recheck recovery if foliage or timing prevents a clean run. Do not treat a test flag as an ordinary release.

## Private controls

The original entry radius was 22 m, equal to stationary alert distance before habituation. At full approach speed the sight band reaches 33.44 m. The presentation alone now enters at 48 m and retains to 54 m. In Fringe146C, 989 prior complete group samples at the original glade span 43.88–78.31 m horizontally from (0,0). The 22 m screen covered zero, the 48 m screen covered 618. This comparison is independent of the actual player's view, line of sight and local camera height. It does not establish visibility. The new source reader recovered all 48 landmarks on 45 raw poses including 20 additional eighth-cycle samples. Filtered hash unchanged. TestCoastalWalk.py passed synthetic histories in both modes and rejected 21 corrupt histories. For subsequent native results see the current solo check above.
