# Genesis delivery log

## 29 December · Aether hosted practice

[Draft #203](https://github.com/Kgray44/The-Unwritten-Lands/pull/203) · [First Light return, commands and phase evidence](returns/Aether/FirstLight.md). GCC 14.2 checks, sanitizer run and separate terminal processes passed. A named 4 W binding resumed with 60 J and the gifted staff remained with Sera. Optional Compass, Artisan and Architect header checks passed. [Ordinary shore](returns/Aether/Riverbank.md) wires Waymark, Homestead, Grimoire and sampled air for Core review. The [playable shore](returns/Aether/Riverbank.md#play-the-field-model-now) exercises field selection, simulated consent and measured DC traces. Portable cold return retained 317 J in regulator 48. [Shore works](returns/Aether/ShoreWorks.md) adds finite heat, a five-litre race, shared cargo and pattern exchange. [Workshop and channel](returns/Aether/WorkingShore.md) covers the installed battery, sail impulse, stream alarm, cut residues and swept freight controls. [Running water](returns/Aether/RunningWater.md) adds a playable Coast supply, paired machine records and a solo helm light gate. [From creek to staff](returns/Aether/WaterMill.md) restores 1.07673 J at the pack, 293 J in the core and 200 J in the lantern after generating, charging and binding. UE 5.9 development source is uncompiled. Native play, visuals, multiplayer, packaging and owner acceptance remain NOT RUN. No live Foundry submission or change to the published build.

## 27 December development checkpoint

[Current independent evidence and next work](returns/Development-20261227.md) covers the merged Foundry #167 controlled AUTO qualification, private Hanami 74/78 grouped technical checks after read-only reparse (four holds), and actual Kestrel bank authority with landing-quality HOLD. No new package or final art/owner acceptance.

## Foundry

[PR #164](https://github.com/Kgray44/The-Unwritten-Lands/pull/164) merged the F01–F04 implementation into main at [e5713046](https://github.com/Kgray44/The-Unwritten-Lands/commit/e5713046edf30b9718d07f2e2025d67075e5714f). The historical pilot used explicit processing. [#167](https://github.com/Kgray44/The-Unwritten-Lands/pull/167) subsequently qualified one controlled AUTO dispatch; standing host rollout remains separate. The [F05–F10 roadmap](Foundry/README.md#what-happens-after-submission) adds automatic scheduling, the visual development panel, recovery and broader qualification. [Acceptance tests](Foundry/Acceptance.md) distinguish the controlled proof from remaining standing-rollout and interactive acceptance. The tracker estimate now covers ten phases instead of four. The pilot results below are unchanged.

26 December 2026 · Private Win64 Development Editor · [Handoff](Foundry/Handoff.md)

- Batch 833ffc3b at ed3116d1 combined Material, Quartermaster and Artisan adapters. PID 56692 returned three positive gameplay assertions but triggered a Slate text scale ensure in the Artisan browser. PID 29276 reproduced it with Artisan first at 1080p, after an intentional failure. The later journal and delivery checks continued. Keep both runs as diagnostic evidence.
- Batch 890040c2 at 52d52e91 added the Wayfinder column fix from 470d6336. Only the affected module needed recompilation. PID 48792 yielded during the private retest. The next session, PID 57444, passed all three in fresh Windward worlds. PID 42752 reloaded the same private profile and verified journal chronology, custody and coil interaction, and basket 800 from twig 103, source 4003. PID 57332 recorded the injected failure, then passed Artisan, Quartermaster and Material in reverse order. PID 39788 passed recovery. No package, launcher switch or owner acceptance.

- Same compiled revision and DLL, island digest 84a44bd3, offscreen 1280 × 720. Summing leased phase durations, the three writes took 66.781 s and cold recovery 26.828 s. The six one-case editor launches took 126.501 s in total, compared with 93.609 s grouped. This saved 32.892 s (26.0%) and four launches in one local comparison. The grouped pair ran first, the fault control second and the individual pairs last, without flushing caches. Timings exclude compilation, the interrupted attempt and the fault control. No packaged performance inference.

## Forest eye

**PASS · Development Editor, SDR** · [Adaptive Highwood exposure](returns/Radiance/ForestEye.md) retains hardware GI with virtual sun. After 15 seconds under dense cover the measured camera adjustment reached +3.95 EV, returning to zero toward sunlight. The edge and away-facing trunk vary across runs. Compare the original, fixed limits, two adaptive passes and the extended walk in Highwood179.html. Windows 179 is the last verified package at this checkpoint. The candidate for 180 is opt-in. See the linked report for settings, outstanding checks and known limits.

## Highwood light

**PASS · Development Editor, SDR** · The original Hardware GI and Ray sun + mist · zero choices use hardware Lumen with zero skylight leaking. The latter preset passed actual menu selection and cold restart. The optional Eye setting changes exposure under dark cover and fades toward the live sun. The original remains selectable. [Settings, comparisons, limitations and replay](returns/Radiance/Highwood179.md).

**FAIL · separate experiments** · Four-sample directional shadows and diffuse hit lighting each produced a device hang before the forest. Both were removed from selection. The automatic startup image comparison exceeded the strict difference threshold. Physical HDR, paired multiplayer and owner acceptance are open. Windows 178 remains the last known good build at this source checkpoint.

## Shelter

**PASS · Development Editor, SDR** · The opt-in Highwood daylight walking meter now limits recovery under overlapping crowns. The 2 m field uses the installed upper and original tree locations and scales. It tapers with openness, height, rain and night. This estimates surrounding shelter, without modifying lighting, tree data or the field camera. The lens keeps the 0.60 highlight scale and 0.15 threshold at 0.75 strength. Windows 178 stays the fallback.

At 1600 × 900, Height179Pilot and Height179D walked the same 23 m in Wildwood, turned both ways, returned and repeated at sunset. Same tree rows and stops. Two walking camera records varied by up to 0.0042 cm and 0.00094°. At frame 1230, exposure 149.45 → 58.08 and fixed lower-window display luma 122.53 → 66.53. On return 136.1 → 135.9. Golden shade 120.5 → 65.7. A separate half-skylight comparison raised exposure to 174.66 at frame 1230. Retain full skylight. Five fixed Bend forward views fell from 123–141 to 85–98. Original 18.11 ms measurement was a different run. This walk yielded 32.09 → 33.00 ms median and 40.13 → 44.68 ms p95 across 304 samples with diagnostics. No 60 fps or hardware claim. Reproduce with Tests/Radiance/HeightStudy.py using fresh keys and 5 --clear --shelter --shade 0 then 3. Drop --shelter for Bend. See ReadShelter.py.

## Highwood and winch

**PASS · Development Editor** · Package results are tracked by the build worker. Keep Windows 177 until a new candidate passes. Highwood uses a separate profile and two new native meshes in Wildwood. The original 8,922 trees, ground poses, lower growth, shed seats and 8,594 original bodies stay in place. Living Canopy stand readings, exposure, elevation and maturity control 3,608 connected spruce and maple tops with query trunks. 776 reach the higher growth tier. This is a new forest trial. The original canopy data still governs ecological shade and habitat. Upper branches have no individual collision or new wildlife seats.

- **Scale** · The posed explorer measured 1.773 m. Around Bend, 74 trees within 28 m went from median 11.29 m to 22.06 m. Across Wildwood, the median moved from 10.94 m to 11.59 m and the maximum from 14.61 m to 32.86 m. The isolated 1.5×, 2× and mixed whole-tree experiments remain editor comparisons.
- **Render** · ForestLight177BendA, BendC, Height178BendB and Height178F share camera, projection and submitted wind. At the four mature stops the overhead cover within 25° went from 52/61/60/42% to 86/95/95/84%. Largest connected gaps went from 47/33/40/57% to 12/3/2/13%. Both hidden controls measured zero in the cap. Cloth gust differed slightly at stops 2–4. The existing 0.60 daylight highlight setting now receives the intended threshold transition in SDR. Optics and HDR excluded.
- **Cost** · Height178WalkA and Height178WalkF at 1600 × 900 matched 395 movement positions. Over 215 moving frames per arm the median frame time increased from 14.07 to 18.11 ms, p95 from 15.94 to 21.84 ms and GPU median from 13.64 to 17.66 ms. Local Highwood178.html links the original captures. These measurements do not establish performance elsewhere.
- **Winch** · BookRoute-WindLift178O reached the logged Windward hook within 1 cm from a different start. The explorer returned to walking 33 cm away. The nearby 178N shot landed 46 cm away. On the downhill test 178M, Space triggered a jump while attached and the final leap landed 13 cm from the pin. On a higher trunk shot in 178R the midair jump registered with 6.02 m out. The reel reached 54 cm between the muzzle and hook, held and released on command. A landing checks the feet and 24 swept chords before releasing. The harness can still encounter an impassable obstruction, and a shot that misses solid collision still recalls.
- **Play** · Use the Highwood launcher for a fresh profile after publication. F10 → Explore Verdant Valleys → Wildwood. V switches views. Follow the path to the meadow and use T for low sun. In solo play, 6 draws the winch, aim within 24 m and click once to pull. Space jumps on the line. S lowers and 7 releases. A walkable foothold and clear arc allow automatic landing. Solid obstructions can still stop travel. C crouches, then Space stands or Shift with movement stands and sprints. TestTravel and the launcher fixture passed. Multiplayer and owner visual acceptance are untested.

## Windows 177

**PASS · packaged Windows Development** · `ec66dbf55` published through the normal launcher. Stock Windward clear fog density .012 → .0096, daylight local highlight contrast .72 → .60 and bloom .21 → .15. Lower waterfall sheet brightness now increases more gently toward impact. Diffuse plume opacity and brightness reduced 24% and 16%. Forest sun, volume settings, water geometry and collision unchanged.

- **Gameplay** · Fresh solo launch and menu travel, ten valley checks and Riverbank restart. BookRoute-LightWalk176/177 matched all 439 sampled ground positions across walking, crouch, stand, sprint, jump and perspective changes. Wildwood retained the 4565 K daylight key. LightLoad177 loaded a copied 176 waymark, took a verified field photo and saved again. Evening177 restored that location in a new process and reached low sun at 2560 × 1600. PlayerProof-Jacket177 changed Ridge tunic to Base jacket and wrote an isolated wardrobe.
- **Visuals and timing** · Light177.html in local release evidence compares 11 original PNG pairs. At the entrance the selected sky patch above the player fell from 83.6% to 42.7% at luma ≥235. Shaded grass mean RGB changed by less than one code per channel. LightWalk at 1600 × 1000, 215 walking frames excluding input and capture windows, median frame time 13.03 → 12.18 ms and p95 15.10 → 14.34 ms. Separate 1280 × 720 Wildwood package smoke median 11.26 → 12.61 ms and median GPU 11.02 → 10.88 ms. Single offscreen pairs, no speedup claim.
- **Survey** · Both PoolLook runs used seed 204, the same 9.332 m drop and 2.926 m character approach after switching to the bank. SurveyBody passed both. The full SurveyWalk editor checker cannot validate packaged terrain tiles because PROVINCE_TILES is editor-only. The survey does not prove a continuous First Valley journey.
- **Limits** · Bright low-sun sky, steep rock texture stretching and occasional round spray shapes remain. No multiplayer retest, long-session stability test or human acceptance. No new winch or cable qualification this pass.

## Cable joints

Solo Windward field wiring now supports connections between laid ends and branches per conductor. The circuit uses measured tails and the original gauge. Limit of 24 complete leads including direct wires. No workshop board or save changes.

**PASS** · Portable MSVC tests for two lamps on shared junctions, disconnecting one branch, measured resistance across two cables, cutting and rejoining one, two and six cores, plus field loom, ends, jumper and circuit controls. The field device translation unit passed a syntax check with local UE headers. **NOT RUN** · In-game picking, powered joint edits after stopping, cutting a joined run, and the combined Windows playtest.

## Field winch travel

**After Windows 174** · The play log shows 28 catches from 30 shots. An accepted field shot now requests travel through flight and grip closure until the player brakes, lowers or releases. Take-up, braking and pull still use the fitted shared line and swept capsule. A separate 64 kJ assist per field shot powers a faster gear-dependent pull, counters transverse gravity and slows the player at the stop. It never recharges or draws from the saved bench cell. The training beam remains manual. A nearby supported lip with a clear capsule arc can transfer to normal falling physics. A bare wall keeps a current, unobstructed taut line.

**PASS · MSVC** · TestTravel covers 126 simulated pulls including variable frame intervals, low pins, a 23.99 m vertical catch, brake and resume, rejected motion and conserved drive work. TestGroundPull, TestBowerEdge and TestPierTransfer also passed. **NOT RUN · Live travel** · Try a high trunk and a walkable rock edge in both views. Check click release through flight, automatic pull, another click to brake, S, 7, a blocked lip, and downhill contact on uneven seams. Compare REEL_START, REEL_STOP, REEL_ARRIVE, REEL_VAULT and REEL_END. A numerical arrival measures anchor to muzzle. It does not prove footing in Unreal.

## Windows 174

**Integrated · NOT RUN in Unreal** · The solo Windward valley menu adds First Valley beside the existing destinations. Save before entering. This separate level visit generates one immutable walking surface, installs the two original grove groups and requests a normal character at the checked start. The proposed 1,458.52 m route passed 647 dry terrain links each way offline. About 1.31 km falls outside the two forest areas. The installed terrain has a collision boundary. No survey camera transfer, automatic journey save or falls shortcut. Use F10 to return. Check actual spawn, forest visibility, full outward and return walks, waterfall sound and the return menu in the packaged game. The 52-owner forest, second approach and settlement checks remain separate.

**PASS · Standalone winch tests** · TestShot, TestGroundPull, TestHookSeat, TestHandControl, TestBowerEdge and TestPierTransfer passed on MSVC. The field head now checks the first stationary blocking surface and its instance, including ground, rocks and trunks at arbitrary impact height within line reach. The old timber clamp still has its own fit and closure. No substitution after a seat is established. Added 32 swept shots at four rates and level and below-hand powered pulls. The hook rating is a gameplay assumption. Live height coverage depends on collision geometry. Unverified cases include uneven seams, thin branches, distant rock hits and first-person clearance. The eight changed Unreal translation units passed syntax checks against existing editor headers with temporary generated-line aliases. A later review found the First Valley ground and trunks ignored visibility traces. The follow-up enables visibility on the actual blocking terrain and trunk capsules and moves the invisible outer boundary to separate pawn-only collision. This last adjustment is source-checked only. Full header generation, link, native movement and menu checks are pending.

## Engineering field trial

**DISPATCHED · Windows 173** · Core sent `da4ad62ad` to the single Windows worker after all nine solo editor runs passed. Use the [engineering guide](ENGINEERING-ON-FOOT.md) once this revision passes packaged checks. No Odyssey changes are in this request.

**Windows 172** · The managed release is at `91cd0fe42`. [Current controls](ENGINEERING-ON-FOOT.md) include on-foot stands and a handheld cutter for laid lines. The maple update and this engineering trial have separate delivery boundaries.

**PASS · Portable** · Through `88604c069`, the hand reel test covered 1,092 layouts. The ground test checked unequal legs, three gauges, slack, retained lengths and measured cuts. The rig test covered distant and elevated stands, pulley alignment, a powered lamp and board isolation. These are fixture results.

**PASS · Solo Unreal Editor** · Build `63f4773c0` on Windward. Each Hoist173C test used a fresh local profile. The reel paid out 5.828 cm of slack then took it back to 0.950 cm on one span while the other span held its length. The single wire also paid out and rewound before cancellation. In Hoist173Cfocus losing focus during a drag cancelled the grip without committing a release. Inspection with free hands kept core 2 through a cancelled deletion, then removed the selected 0.84034 m cable.

In the grass test, the old 1.85 m limit blocked a valid target. With 3.5 m reach the character laid cable, split it twice and removed the 0.219507 m middle section. The ends retained 0.440597 m and 0.220848 m. A change of aim invalidated confirmation. The hand motion is approximate. The jaws closed about 1.2 m short of the actual cut points. Dense grass can still hide the line. Other terrain, steep slopes, unusual bindings, multiplayer and the packaged build remain unverified.

## Odyssey intake

[PR 93](https://github.com/Kgray44/The-Unwritten-Lands/pull/93) merged at `1a1d65ed3`. [Core and Odyssey handoff](23-INTEGRATION.md#odyssey-01). **NOT RUN · Ordinary walk** · Province survey starts and its falls shortcut do not supply a normal player spawn or distance-based impact audio in ordinary play. Preserve them as controls. No new geography is active in Windows 172 or requested in 173.

**PASS · Static terrain only** · Core integrated [the Odyssey return](returns/Odyssey/README.md) and two Terra headers at `f171dd7e0`. The 204 candidate has two walking approaches of 1,489.55 and 1,492.86 m. Each passed 665 terrain links in both directions with 52 forest owners and 2,072 proposed stems. The three possible homesites still need real foundation and flood checks. The four other controls retain their search or staging failures. No lake or ordinary landing has been verified.

**Source only** · FirstValleyEntry uses the registered ground at the installation origin. It asks the owner for current occupancy, water bounds, access and both camera sweeps. FirstValleyFalls uses the resolved local camera and checks the actual registered receiving pool. The existing survey keeps its displaced origin, shortcut and editor audio switch. A separate numerical flat-pool check matched 17,920 predicted impact points to the last sheet triangles at four rates.

**NOT RUN · Native** · Build both targets and check the survey control. Bind a fresh ordinary session with continuous ownership of the 21 terrain windows, ground, foliage, edits and water. Recheck both approaches from the ordinary spawn in both directions. Verify sound before sight from both cameras, the dry bank, real settlement access and save with restart. Neither the F shortcut nor a transferred survey character counts.

## Ground rig entry

**PASS · Solo Unreal Editor** · Workshop adds Ground rig beside Cable design. It exits to the normal walking view and requests a preview only. Turn away from the board and aim at open ground. First placement faces away from the cabinet. Existing installations retain their pulley alignment. The terminal overlay gives the stow and cutter keys. The winch and guided load remain board parts.

**PASS · Hoist173Cground and Hoist173Crange** · Cancelling and reopening the preview produced a fresh selection at the same footing within 1 cm. Four mounted stands, a direct lead and both conductors powered a 9.4527 W lamp. The outgoing and return readings were +0.88764 A and −0.88764 A. Opening the switch brought lamp power to zero. A second test mounted a crank 20.026 m away, checked the registered stand and confirmed that it could not be operated remotely.

## Field meter under load

The cutter now shows small drops in millivolts and losses in milliwatts. It distinguishes flowing current, a turning crank and a drive slowing to rest. The same edit checks still protect both laid cables and direct post wires.

**PASS · Reader only** · The original Windward lamp log returned 9.45235 W under load, ±0.88762 A on the two cores and zero lamp power after opening the switch. Two in-memory tests checked the new command order and rejected 21 altered readings or hand events.

**PASS · Solo Unreal Editor** · Hoist173Cjumper split a stopped 1.057127 m post wire into 0.443932 m and 0.613196 m. The deletion removed only the second piece. In Hoist173Clive the click, Delete and Enter left the running circuit intact. All four current, drop and loss readings matched the circuit. The last was 0.93862 A, 19.845 mV and 18.627 mW. The lamp stayed on and the hand never cut. These changes apply to the ground rig. Workshop wiring remains on the board.

## Windows maple retry

**FAIL · Windows 171 game target** · The editor target compiled, but two calls in the maple selector used an editor-only method. The Windows compiler reported C2039 on both. No game was staged. Core verified and retired the receipt-only reservation, kept 168–170 and preserved the failure logs. The last verified launcher target at dispatch was 170.

**PASS · Windows 172 published** · The single worker received `91cd0fe424ed72a358927845a6e1927cd4d17cb1`. Its only change from the tested forest revision is the game-target check for actual cooked Nanite resources. Editor behaviour, the 955-instance requirement, four detail levels, bounds and original fallback remain intact. The managed launcher now points to this revision. The post-wire cutter and branch trials are outside this request.

**PASS · Offline checks** · The original-ordinal reader, material wiring double, depth and reel suites passed 19 tests. At three of five matched upward views of Lift and Palm, binary masks were identical while RGB differed. The captures used the same submitted tree wind. Cloth gust differed at three views and remains separately reported. The colour reader measures differences without claiming a cause.

**PASS · Lower plant geometry checks** · `08ac2d34` separates the 8,922 existing root positions and 2,617 woody plants from 86,151 ground holds whose plant heights are unknown. The accelerated calculation matched all 128 sampled exhaustive checks. The smallest measured room above an archived ground anchor was 5.714 m. This is a terrain measurement. Registered mesh tops and branch permissions remain unverified.

**PASS · Offline membership replay** · The new editor survey reads the original Wildwood tree groups, terrain, regional profiles and lower meshes to select candidate branches. The reader recovered both original group fingerprints and 1,260 physical mappings from an archived roster with synthetic choices. It rejected 12 altered layouts. The survey cannot replace trees or change a save.

**NOT RUN · Larger upper branches** · The detached survey preserves each original tree, trunk index and source ordinal in the proposed render groups. A branch may not change the surviving trees’ leaf pattern or wind timing. The isolated material calibration, complete clearance survey, in-world registration and packed instance verification are still pending. [Reproduction notes](returns/Verdant/Biosphere/Reiteration.md).

## Post wires in Windward

**Source checkpoint after package request 171** · The field cutter can target a single wire fitted between two posts of a stopped field machine. The Workshop board is separate. A cut prepares both supported pieces before removing the electrical branch. A piece with a hanging end can be removed but needs support for another cut. Controls remain **Shift+8**, aim, click or **E**, then **Delete** for a length check. **Enter** confirms, **Backspace** cancels and **/** stows.

**PASS · Portable only** · In Proof171A, TestJumperCut split 105.390901 cm into 63.838573 cm and 41.552328 cm. The lamp drew 5.941785 W before opening the circuit and zero after restarting the generator. Two separately routed connections remained intact. TestCableCut and TestLaidCircuit also passed. TestCutterPosts.py exercises the input log reader with synthetic observations, including swapped pins, changed length, reused tickets and removing the wrong section. The older Hoist170C and Hoist170D logs still pass the laid-run checks.

**NOT RUN · Unreal** · Rebuild the editor and run `Tests/WayfinderII/RunWinch.py Hoist171A --roll jumper` through the normal guarded test window. Check the stopped field device, both post IDs and pins, free ends, retained lengths, stale confirmation and final removal. Repeat with fresh keys for `--roll cut` and `--roll cutwire`. This change is outside the 171 package.

## Wildwood hillside maples

**PASS · Solo UE 5.9 Development Editor** · ForestLight171Normal completed through the front door on the default daylight walk with 13 screenshots and no comparison switches. The normal Wildwood display now uses Palmate on the 955 hillside sugar maples that previously used Bankwood Vault. The signed 8,922-tree stand, 8,594 bodies, attachment profiles, weather and lower layers remain in place. The alternate Reach and additional growth studies stay separate. The new package smoke requires the intended model and count in each valley and a complete leaf attachment record. Corrie and Ridge retain Bankwood Vault. Windows verification and co-op are pending.

**Performance comparison** · At revision `4fa68f99f`, we ran the same display path twice in each order with a fixed 24 Hz simulation at 1600 × 900, without screenshots or depth capture. Of 720 requested frames, 696 matched exactly on the submitted camera across all four recordings. We excluded 24. Median GPU time for the original and Palmate was 16.59 and 17.99 ms in the first pair, then 18.02 and 16.49 ms in the second pair with Palmate first. The 95th percentiles were 19.76 and 21.65 ms, then 21.37 and 19.37 ms. The median of the two-order differences per frame was −0.12 ms. The order effect exceeds the measured difference. No consistent slowdown or speedup was established. These measurements do not establish real-time frame rate.

Reproduce with `Tests/Radiance/CanopyPace.py ForestLight171FirstStock ForestLight171FirstField --reverse ForestLight171AgainField ForestLight171AgainStock`. Exit 2 records the exclusions. The paired walk and leaf comparisons follow below. The ordinary walk used dynamic resolution. The two reviewed sunward views had 1336 × 751 primary resolution at 1600 × 900 output. Screenshot stalls were excluded from the timing study. At frame 1340 the foreground shafts remain visible, but the distant ground still fades toward white.

## Windows 170

**Verified Windows Development** · Revision `5679d49f2` adds the handheld cutter to solo Windward. The launch selection, slot receipt and verified revision agree. The four managed slots include this release. The cutter operates on stopped laid runs during this visit. Direct post jumpers and ground contact of the animated jaws remain unresolved. This package predates the hillside maple update.

### At the bend

**UE 5.9 Development Editor, solo, cd90ec852** · The straight West route failed at probe 10. Boulder 414 blocked the capsule at (−317.5, −232). We retained the obstruction and tested a separate 16 m route from (−312, −232) east, north, north and east in 4 m steps. Both directions passed 65 ground checks and five first-person stops on separate walks. The first four mixed plots also qualify as mature by their stem shares. None of these four met the 70–90% mature cover target in either version.

| Stop | Mature share | Adult cover before → after | Largest sky opening before → after |
| --- | ---: | ---: | ---: |
| 1 | 82.4% | 50.75% → 52.20% | 48.70% → 47.19% |
| 2 | 77.1% | 60.37% → 60.54% | 33.20% → 33.17% |
| 3 | 72.8% | 56.86% → 59.67% | 42.49% → 39.63% |
| 4 | 72.4% | 37.39% → 42.34% | 62.23% → 56.98% |
| 5 | 54.8% | 59.12% → 64.91% | 38.46% → 32.13% |

All four passes matched the five submitted upward views, adult material motion, weather and hidden backgrounds. Drifting debris was disabled. Clothing gust differed at stops 2 and 4. Cover and largest openings use angular shares of the full 25° cone. Each opening joins sky pixels sharing edges inside that cone. A single gap still dominates the sky at stop 4. The 955-maple treatment remains experimental.

**Reproduction** · ForestLight171Bend is the rehearsal. ForestLight171BendWood, BendWoodBare, BendSugar and BendSugarBare use the same prefix and `Default --crossing Bend --regions --depth-stops ForestLight171Bend --canopy-wind --no-drift`. Add `--hidden` on the Bare runs and `--sugar` on the Sugar runs. Use the Pines reader flags below.

### West crossing and young trees

**Editor trials only** · The original Pines plots did not meet the mature threshold. Before taking pictures, we selected a separate 24 m eastward walk from (−320, −232) on the same Wildwood. It stays at least 56 m from the previous 190 stations. Three sampled plots have estimated mature shares of 70.7%, 82.4% and 77.1% by the 12 m and 28 m stem kernels. These proportions describe the trees. The straight route remains a failed clearance control. Use the separate Bend for comparisons.

The slope experiment appends small groups of existing young trees after the original 4,563 nursery and fringe trees. Earlier growth, trail access, rock, channel, and shelter holds retain priority. These are nonblocking plants. This tests sightlines and leaves movement effects open. No ordinary generation or existing saves change.

On the Bend revision `cd90ec852` or later run `Tests/Radiance/ForestLight.py` with distinct ForestLight keys, `Default --crossing A --groves control` and the reverse. Then use each matching rehearsal key with `--depth-stops KEY --canopy-wind` on both control and slope. Pass the four new logs in control out, control back, slope out, slope back order to `Tests/Landscape/CanopyGroves.py` and `Tests/Verdant/Biosphere/GrovePoses.mjs`. Use Bend for the western comparison. The first reader compares actual central-row scene distances at 5, 10, 20 and 40 m. Terrain counts toward scene obstruction. The second checks placement, parents and complete registered transforms. Neither establishes foliage cost or overhead coverage. Omit diagnostics from timing runs.

**Portable checks passed** · Both archived Pines walks yield the same five level frame requests including 1454. Projection, depth corruption, missing poses, ordering and registration controls passed. The connected sky calculation agreed with a separate flood fill on 256 masks.

**Native slope comparison** · ForestLight171BendLine, BendLineBack, BendHill and BendHillBack used the Bend and BendBack rehearsals and disabled airborne debris. All original 4,563 young trees retained the same transforms, groups and owners. The slope pass added 12 in six groups from 869 draws. The nearest new stem was 125.2 m from the sampled stations. Neither direction changed a central-row sightline across the 5, 10, 20 or 40 m thresholds. At the first stop, 0% of the forward row and 95.39% of the reverse row saw past 10 m. The ground rises in front of the walker. Clothing gust differed at two return stops, with matching tree and young plant motion inputs. These results describe one scanline in each view and cannot establish cover lower down. Keep the slope pass out of ordinary generation.

### Visible sky on the Pines walk

The five upward stills in ForestLight171ReelStock and ReelPalm matched on the camera, projection, weather, adult wind and clothing gust. Percentages use solid angle within 25° of vertical. Each pair measures the full scene with airborne debris enabled. The recordings have no hidden control, so they cannot isolate the adult trees. None of these stops qualified as mature. The separate mature-stand result at the Bend still applies.

| Stop | Frame | Original sky | Palmate sky | Closed (pp) | Opened (pp) | Net sky (pp) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 1157 | 29.29% | 20.45% | 9.27 | 0.43 | −8.84 |
| 2 | 1329 | 9.94% | 9.40% | 0.56 | 0.02 | −0.54 |
| 3 | 1487 | 23.58% | 21.69% | 2.04 | 0.15 | −1.89 |
| 4 | 1647 | 5.37% | 5.23% | 0.17 | 0.02 | −0.15 |
| 5 | 1808 | 30.52% | 28.30% | 2.39 | 0.18 | −2.22 |

The clip viewer below includes these ten stills. Changes are computed before rounding.

### Low maple leaves

**PASS · Standalone UE 5.9 editor** · Arbor171A imported and verified the Palmate maple from `035075e95`. It retains the wider upper crown of SugarLift. LOD0 uses 26,413 triangles, 118 fewer. LOD1 uses 8,017 triangles, 456 more per visible instance. LOD2 and LOD3 stay at 2,627 and 518. Bounds, wind, material, 955 transforms and all leaf attachment profiles matched.

ForestLight171Lift, LiftBare, Palm and PalmBare isolated the low leaves with airborne debris off. All five first-person upward comparisons passed the tree wind, submitted camera and hidden background checks. The largest change in cover was +0.004325 percentage points. No pixel at the centre of a clear 65 × 65 square became covered. Clothing gust matched at two stops. This is a close-detail correction.

ForestLight171ReelStock and ReelPalm compared original gameplay trees against the combined wider crown and lobed leaves with airborne movement on. At 24 Hz, 23 consecutive overhead pairs and 24 walking pairs matched on submitted eye, clock, projection, crown inputs and clothing gust. The first recording skipped a frame immediately before the regular overhead still. We excluded the still and fixed the command schedule. The upper-right leaf had a visible stalk on the first, middle and last sampled overhead views. Low diamond shapes became lobed leaves. The walk retained shafts of light. Some upper edges still look blunt. Reproduce with `Tests/Radiance/CanopyReel.py ForestLight171ReelStock ForestLight171ReelPalm OUTPUT.html` on the evidence machine.

### Upper maple forks

Arbor171B imported a second model for 305 hillside Reach trees. The source check covered 34 joints, 23 moving height bands and four original attachment points. All four render tier counts matched the original. ForestLight171BendReach completed the separate Bend with the original 955 Vault maples and all 8,922 trees. Visible sky fell by 0.49, 1.51, 0.99, 0.25 and 0.00 percentage points at successive stops. Hidden controls are still required to attribute the differences to the adult trees. The large opening remains conspicuous. This display is excluded from the Windows cook.

### Pines maple comparison

**Development Editor, solo, UE 5.9** · The A107 trial changes upper shoot directions on 955 hillside sugar maples. The actual display group 11202 retained pose checksum `a419bd53` on both passes. All 8,922 tree placements and 8,594 query bodies stayed registered. Each walk completed 129 ground probes, five stops and 25 views. The first view shows a wider maple crown but conspicuously angular low leaves. The player can still see sunlight streaks and long sightlines at ground level.

| Pines stop | Registered class | Original visible sky | Trial visible sky | Adult cover before → after |
| --- | --- | ---: | ---: | --- |
| 1 | Mixed | 29.26% | 20.27% | Excluded, 4 hidden pixels changed within the cone |
| 2 | Mixed | 10.38% | 9.86% | Excluded, 307 hidden pixels changed outside the cone |
| 3 | Evergreen | 23.15% | 21.30% | 76.85% → 78.70% |
| 4 | Mixed | 5.55% | 5.32% | 94.45% → 94.68% |
| 5 | Mixed | 30.25% | 27.96% | 69.75% → 72.04% |

The 25° zenith cone uses solid angle at the submitted eye. Tree cover requires an identical background across both hidden passes. The largest drop in visible sky occurred at an excluded stop. None of the three matched stops closed the centre of an original 65 × 65 pixel clear patch. In both versions one of two matched mixed samples fell in range and the evergreen sample fell below 80%. No plot reached the mature-share threshold, so the mature success rate is unknown. No general release or frame-time conclusion follows from this crossing.

**Reproduction** · Build `dfa6c201` and run `Tests/Radiance/ForestLight.py` with distinct keys, `Default --crossing A --depth-stops ForestLight168Pines --canopy-wind --regions`. ForestLight170Fir, FirBare, Maple and MapleBare use original, original hidden, `--sugar` and `--sugar --hidden`. Read the four logs with `Tools/Radiance/CanopyDepth.py` and `--trial` before the final pair, then `--crossing --per-frame --crown-clock --sugar --distribution --gaps`. Exit 2 preserves both exclusions. The retained inputs of all 13 tree materials matched. Clothing gust differed at every stop. A separate `--no-drift` series isolates airborne particles. Do not mix it into the original comparison.

### Other trials

* **Forest structure** · Use `--regions` on all matching first-person crossings and `--distribution` with the paired depth reader. The registered 12 m and 28 m neighbourhoods classify plots before masks are scored. Mature here means at least 65% mature forms by weighted share in evergreen, mixed or hardwood stands. This proposed sampling rule can overlap other classes. It is separate from the age model and does not establish actual tree age. The reader reports 70–90% for that group, 80–95% for evergreen, 50–75% for mixed and 70–95% for regrowth as tuning bands. It withholds the whole-group percentage on missing comparisons. Openings, exposed sites and edges remain controls.
* **Floor** · On unchanged stock trees compare `--crossing D --floor control` out and back with `--reverse`, then repeat with `--floor local`. Check `Tests/Landscape/CanopyReturn.py OUT BACK LOCAL_OUT LOCAL_BACK`. Only previously rooted plants respond to canopy density, seedling share, shelter, litter, moss and opening. Existing placement and shorter-root support tests still apply. This uses structural cover, with no claim to measured irradiance. Five historical forward logs passed route checks. Native floor and stand trials NOT RUN.

* **Sunlight crossing** · The optional first-person `--sun-pair` uses the registered sun and the opposite azimuth at equal elevation. Run a fresh stock rehearsal per direction, then use that rehearsal with `--depth-stops` and `--canopy-wind` on all four walks. Each stop has three measured views among seven screenshots. The first integrates a 25° zenith cone. The other two measure the whole field and report a solar disk and 5° halo where fully visible. Ground litter, weather, exact eyes, registration and both neighbouring light samples must agree. These are occlusion measures only. The original 168Ever pair still yields three matched stops and two excluded gusts. Nine mask and three solar test groups passed offline. New sunlight walk in UE NOT RUN.
* **Isolated author** · `python -B Tests/Radiance/AuthorCanopy.py SugarLift Arbor170A` creates a fresh editor-only project with the artist's pinned scripts and checked material sources under the common Unreal lease. Use a fresh job label per attempt. The verifier checks native counts and dependencies. Arbor170A verified one 1,747,989-byte mesh. The editor trial uses the checked LFS asset at `97b39e77`. The next normal cook should exclude this package. Verify the cooked registry before reporting its size impact.

**Windows 169 published and verified** at `3526401f0`. The player launcher, installation receipt and verification record agree. The four retained slots are 166–169 at publication. The package passed the existing smoke routes, including Wildwood. The detailed winch and cable tests below used the standalone editor. The cutter, new crowns and regional floor trial are outside 169.

* **Canopy** · The separate A106 spruce review retains the existing Wildwood bodies, all six display groups and all three shape slots. Arbor source at `3b3d8be17` passed CheckMantle101 on all twelve tiers, including unchanged shed seats and wind bounds. Native authoring, Editor play and performance remain NOT RUN. Use the isolated `-ArborMantle` author and verify the three models before staging. Keep away from ordinary Content. The missing-mesh fallback cannot pass the trial.
* **Compare** · Run ForestLight Default with `--crossing A --depth-stops ForestLight168Pines --canopy-wind`, then repeat with D and ForestLight168Cross. Per walk use four distinct names for original, original hidden, `--mantle`, and `--mantle --hidden`. Use `CanopyDepth.py STOCK HIDDEN --trial MANTLE MANTLE_HIDDEN --per-frame --crossing --crown-clock --mantle`. Repeat the forward Golden opening separately. Reject hidden background or foliage clock mismatches. Eight mask checks and 18 offline command combinations passed. No change in ordinary forest coverage is claimed.
* **Hillside sugar maple** · Isolate A107 with `--sugar` in place of `--mantle` on the two trial walks and the reader. The stock spruce meshes must remain present. Only display group 11202 can change, retaining all 955 adult transforms and checksum `a419bd53`. Private Arbor source `f9e157d1e` passed CheckSugarLift for 403 shoots, 26 movement bands and four original seats. The native result is in [Pines maple comparison](#pines-maple-comparison).
* **Workshop follow-up** · Hoist169C showed a prompt covering the roller. Revision `0cdd38894` shifts it alongside the seat on wider displays. The cable grip now measures pixel scale on the selected strand only. Repeat the two-span interaction and inspect the roller in game before delivery.
* **Cutter** · Source `fbab39b87` adds Shift+8 for laid field sections. Aim and use E or the default left mouse button with the circuit stopped. Delete previews the section, Enter confirms, Backspace keeps it and slash stows. Fixed post jumpers remain separate. Hoist170A and B exposed arrow input moving the view and incomplete re-aim on short pieces. After `1c288c8f`, Hoist170C and D passed two cuts each, keeping a section, refusing a stale confirmation and deleting only the middle. The three-core cable retained 0.459867 and 0.192225 m. The single wire retained 0.459569 and 0.192847 m. First-person jaw contact FAIL. The tool closed 88.7 and 93.0 cm from the cuts in C. It is a targeting gesture. Hoist170E passed the unpowered jumper refusal. Hoist170F passed multicore laying, insertion, tension adjustment and core selection. The cutting runs used zero clips. Portable TestCableCut covered clip ownership, actual clip cleanup remains NOT RUN.

## Field wiring and canopy comparison

**PASS in Unreal Engine 5.9 Development Editor, solo Windward, gameplay revision `e44b95762`.** Inputs were replayed offscreen at 24 Hz with fresh test profiles. This work was subsequently included in Windows 169. Multiplayer remains NOT RUN.

### What the player can do

* **Hoist169B** · In F10 Workshop, select Winch guide and fit both rollers at the bed before lifting. Charge for 75 seconds and follow the 13 leads. Close the return before the feed. Use the levers marked V then U to lift, R then D to lower. Open the feed then the return before reversing. Both pairs are physical handles. A 4 kg load reached 38.32 cm, returned to the bed and reached the top again. Battery readings were 360.68, 281.77 and 130.73 J. The lower switch held for 22 seconds with zero current and no battery drain. A circuit built with just the upper limit still needs manual shutoff at the bed.
* **Hoist169C** · On foot face the board. Press E to fit each limit at its seat. Use E on a post and / to cancel, then E on two posts to connect. The player fitted both rollers and one lead and reopened the board with 511.72 J retained. The full 13 leads were tested separately in the Workshop.
* **Hoist169A, E and F** · Select Cable design in a stopped Workshop. Use arrows for core and colour, brackets for gauge and Insert or Delete for core count. Take 1 for wire or 2 for a cable with two to six cores. Use E or the default left mouse button to lay supports. Tap a span for a pivot, or hold at least a quarter second and drag to adjust slack. U cuts the run from the roll. Select a core with left or right and use E at field posts. The three-core drag added 4.55 cm to span one, leaving span two unchanged at 44.05 cm. The single wire added 4.56 cm. Losing focus cancelled the active grip. Limits are 16 spans and 24 m. Tall grass can obscure the run. These installations last for the visit and do not restore from disk.
* **Hoist169J** · Test harness `a0f761c1f` routed a two-core cable between a switched generator and a lamp. Four hand-connected ends carried +0.88762 and −0.88762 A. The lamp used 9.452 W and fell to zero as the switch opened with the crank still turning. Attempts D, G, H and I retain the rejected lead path. The rerun moved the near end 36 cm clear of the generator and stepped sideways to sight the switch handle. No interaction rules changed.

### Forest

The A97 change at Ever stop A2 closed 3.47 percentage points of the overhead view and opened 2.17. None of the 33,827 sky pixels with a 32-pixel clear margin became covered. Keep the existing Golden light, the opening in view 09 and the original saved forest. One matched view cannot establish a regional improvement.

* The [new competition test](returns/Verdant/Biosphere/Interlock.md) compares circular limits with the projected extent of each crown at different heights and orientations. Each policy starts afresh with 94,864 addresses per terrain and the same 23 access and opening claims. Neither policy reads camera positions. The test deliberately rejects the final displaced tree to check rollback. It cannot publish a forest.
* Run `Tests/Equipment/CheckLine.ps1 -Job Line169C -CanopyArchive <Canopy2e74>` from the project root in a free native window. Keep the separate Wildwood and Ridge logs and review both sets of generated trees before testing registered bodies. Archive reader PASS on 16 poses, 18 invalid records and five pair checks. Proof169C PASS with the displaced-tree refusal on both maps. Wildwood changed from 1,815 adults and 17 young trees to 2,431 and 61. Ridge changed from 1,581 and 1 to 2,278 and 14. The new Wildwood still had only 799 mature form 101 spruce against 5,502 on the playable stand. Keep all 8,922 original trees. These counts measure placement only.
* For a new four-way crossing comparison, use `--canopy-wind` on all four ForestLight runs and `--crossing --per-frame --crown-clock` in CanopyDepth. Compare actual wind inputs on 13 adult materials. Retain cape differences separately and reject mismatched backgrounds. Seven reader tests passed. This cannot qualify old mismatched captures retroactively.

### Reproduce

Run the machine-only CheckLine tests and use fresh profile names with `Tests/WayfinderII/RunWinch.py` for `--dual`, `--walk` and `--roll bundle|single|focus|lit`. The new cable and dual-limit fixtures passed, including a deliberate bypass at 60 Hz and repeated lift at 30, 60 and 120 Hz. The longer Bower coast over a shallow change of grade still needs the live join and refusal comparison. The earlier beam and short pulls remain separate.

## Living Canopy

**Windows 167 PASS** at `f04a5b6f` in the managed package smoke. The default build includes Golden Forest daylight, C crouch, B camera, V perspective, F5 earlier saves and the walking screenshot correction. Powered grapple ascent in that package remains limited to the training beam.

**UE 5.9 standalone Development Editor at `937adf36`** with the [crossing reader](../Tools/Radiance/CanopyDepth.py). The A97 trial loaded native Pennon, Drape and Saddle variants on 5,502 spruces across six groups. All 22 display groups, 8,922 transforms, 8,594 query bodies and seat assignments were preserved. The four tiers have equal submitted geometry counts. Visibility and frame cost can still change. No placement, save or ordinary light changes.

* **FAIL for closing the two Golden trail openings.** ForestLight168Sky, SkyBare, Tree and TreeBare used 1600×900 at 24 simulated steps per second, pitch 90°. In the 25° cone about world vertical, both stock and candidate left 100% sky on the walk at frame 1091 and the stop at 1341. The third matched frame, 1075, was over 99.99% sky. Seven of ten frames failed the exact gust comparison. The older Up and Bare captures faced forward and cannot measure overhead closure.
* **PASS for forward traversal.** ForestLight168Pines on A and ForestLight168Cross on D each reached five stations with 25 views. A walked 32 m with 129 ground probes and D walked 36 m with 145. Each begins at one checked location. The walks do not establish a route from spawn. Keep original obstacle refusals on the other paths.
* The repeat uses `--crossing A --depth-stops ForestLight168Pines` or `--crossing D --depth-stops ForestLight168Cross`, then `--hidden` with a fresh run name. The real 88° camera stays in control. Verify the submitted eye and the complete world-space cap. Use `CanopyDepth.py VISIBLE HIDDEN --crossing --per-frame` to exclude mismatches or `CanopyDepth.py VISIBLE --crossing --sky-only stock` to measure sky alone. A hidden pass removes the adult displays only. Bark counts toward adult interception. Other layers remain separate.
* ForestLight168Ever / EverBare measured 70.74%, 89.62% and 76.85% adult interception at the first three A stops. One of those three reached 80–95%. Two failed gust matching. ForestLight168Lane on D showed 99.87%, 94.52%, 14.09%, 67.45% and 100% visible sky. All five Lane / LaneBare pairs differed in gust. No D adult attribution or forest-wide coverage estimate. These are instrumented runs, unsuitable for real-time frame pacing.
* EverTrial and EverTrialBare repeated A with A97 on all six groups. Only A2 at 1463 matched across all four runs. Adult cover rose from 76.85% to 78.15%. The other stops differed in gust, with two also differing in the hidden background. Hold A97 for further work. The single matched change falls short of the 80% lower target.

## Woodland grip and Workshop winch

**PASS in solo UE 5.9 standalone Development Editor at `31765358` for a short pull, manual release and both beam ascents. Windows NOT RUN.** Grip168E and F used one checked starting mark per run, ordinary input and real contact. Under power the character advanced 8.74 and 8.30 cm along the approach axis at the pre-brake reading. After coasting, payout, recall and recovery, total travel along that axis was 59.97 and 57.05 cm. Closure plus line work used 98.24 and 94.95 J. Both returned to native ground movement. Grip168G struck low at 105.30 cm with no charge or attachment. Grip168J and K repeated the one-press beam ascent to grounded deck release in both views. H opened Journey Together and never reached the test.

**Longer coast limitation.** Grip168B held wind for one tick longer and crossed a change of slope on slack line. The transfer stopped at step 197, kept the accepted energy and returned to walking automatically, before the intended manual recall. The original sequence remains in `WoodGrip.py` as `coast`. E and F ended winding one 24 Hz tick earlier to test manual release on one supported face. Continuous pulls across changes of slope remain unqualified.

**Grip168A FAIL at `937adf36`.** The shot struck the Bower at 214.21 cm, closed and paid 54 J. At frame 1239 the line released immediately after ground step 106, before a useful pull. Native movement resumed. The grounded take-up correction brakes excess rotor speed at contact. The later E and F runs above cover this case.

### Wildwood

The original power transfer required a training pier. TreeGrip now has a separate path in solo Development Wildwood. Walk away from the landing. Stand still by a mature Bower maple. Draw with **6**. Aim with the right mouse button about two metres up a straight, clear section of trunk. Keep both buttons held while the sleeve closes. Release the left button to brake the drum, press **S** to pay out, **7** to recall and **6** to stow. The drum brake holds line length. It cannot stop a character coasting toward the tree on slack rope.

Core reviewed the Tether work through `7ad98f8a7` and integrated the filtered TreeGrip and WildHold path, the compliant belt and edge correction, Arbor's measured Bower band, Biosphere's existing registered-stem lookup, and Ingenuity and Tether's grounded pull. A sight ray and swept shot must agree on a body and instance. The current stand, rendered model, material, shaft band, root, shoe contacts, clearances, tool, line and power are rechecked. Closing costs 54 J on this head. Ratings are gameplay settings. The old rigid BarkBand fit failed on ordinary trees. The peeling Lantern and a general rock lift remain excluded. HookSurvey found no qualified shoulder for this route. TimberPull still needs an approved movable log, paid grip and swept hauling path. Never transfer a standing-tree grant to deadwood.

* First witness in the mixed Wildwood is 876183355565 near local (56.27, −5.33) m. The test sets the initial stance once and aims from the actual camera. It never supplies a hit. Gameplay uses the current population and never selects that ID by script.
* Run `Tests/Equipment/CheckLine.ps1 -MachineOnly` with a fresh Line job, then build Development Editor. Use `python -B Tests/Equipment/WoodGrip.py Grip168A wood` and distinct keys for `woodthird`, `low`, `seam`, `seamthird`, `first` and `third`. Require same-item contact, grounded motion, brake, payout, recall and return to walking. A low strike must hit the intended trunk and spend nothing. A refused surface transition must roll back before releasing movement. Keep `-NoWoodlandGrip` as a beam control.
* Both archived one-press ascents Pier147J and Pier147K passed the current verifier. Grip168J and K repeated them after the change. Review the closure, shoes, line, opening and landing in motion.

### Workshop

In solo Windward on open dry ground, use **F10 → Workshop → Winch guide** beneath Leave. The player fits each part. Assemble the starter, generator, charge switch and battery. **W** chooses wiring. Connect two posts, then confirm. **C** cranks or brakes inside the Workshop. Open the charge switch before braking. Fit the separate motor, supported 20 and 40 tooth gears, 5 cm drum and guided 4 kg load. Wire the roller limit in series with the run switch. The load should open the contact, then stay on the brake while isolated. Reverse the motor leads at rest to lower.

**Hoist168B PASS in solo UE 5.9 standalone Development Editor at `bdc25cbf`.** Ordinary Workshop inputs on the same board charged the battery from zero to 401.21 J, assembled the transmission and made seven physical connections. With Run still closed, the upper switch opened at a held height of 38.30 cm and 39.23 N tension. Opening Run and reversing at rest preserved height and battery energy at 251.42 J. The six-wire descent returned the load to the bed. The deliberate long powered hold there depleted the battery. The upper cutoff is automatic. The lower stop still needs the player to open Run. At 1280 × 720 the placement hint and switch label fit the dark backing. No controller or saved-machine result.

**Hoist168A FAIL at `31765358`.** The real Workshop charged the pack to 401.21 J and raised the load. The first post-lift switch observation failed. The MSVC fixture reproduced an energy trip at 0.383018 m. At 0.00280118 rad/s the brake stopped the isolated rotor within one step but the load continued to receive credit for a whole movement interval.

**TestElectricWinch PASS on the corrected drive in `bdc25cbf`.** A single MSVC diagnostic under the Core lease covered 30, 60 and 120 Hz. Each geared 5 cm drum lifted 4 kg to 0.383018 m. Charging delivered 401.21 J, the brake held with 251.42 J remaining, and lowering took about 6.33 s. **Open Run when the load lands.** Leaving the stalled motor powered to 22 seconds consumed the remaining 172 J as heat. Removing the upper limit from the circuit allowed travel past it. The direct 5 cm and geared 8 cm variants stalled at 4 kg.

The larger machine suite including water drive remains pending. The guided demonstration uses the hand crank. Field hydro charging, a powered timber move and disk restoration are unverified. The portable machine record preserves a held load and requires fresh admission. It is not connected to the journey save.

* Use `python -B Tests/WayfinderII/RunWinch.py Hoist168C` with an unused name. Repeat under a fresh name with `--resume` for exit and return within one session. Verify the full circuit, switch travel and reverse, inspect the guide during placement, and retain the original lamp route.
* Reviewers caught the missing third-person tree case, repeated blocked foot movement, placement guidance and early charging cue. The coast route retains the original slope rejection. The winch test checks the actual installed parts and every control response.

## Motion and terrain checks

**PASS for capture policy.** At 24 Hz the standalone 168Walk recording retained zero blur on 13 shots and 688 surrounding frames. At 60 simulation steps per second, 168Native retained zero on 162 shots and 543 adjacent frames. Primary and output were both 1600 × 900. [View the three local sequences](../Tools/Radiance/CrystalReplay.html) on the capture machine. [Radiance measurements](returns/Radiance/CrystalMotion.md) separate cape motion, camera movement, image quality and timing. The capture workload ran far below real time. Auto scale, alternate AA, TSR clamp, fog history and a clean moving timing comparison remain open. The Golden Forest treatment is unchanged.

**PASS for the isolated terrain fixture.** Basin167F ran the CAT1, High, Low and Plain cases on 61003. The High course loses 59.08, 17.31 and 22.11 m at its three main drops. The four-metre connecting strip retained 0.611 m minimum depth, the six-metre strip only 0.061 m. Keep the narrow strip for further work. The actual connected trail, forest and water installation still need separate checks. The next terrain route compares 153290 and 17437 with their controls, then quiet 152881. Existing worlds retain their identities.

## Golden light in Wildwood

**PASS in UE 5.9 standalone Development Editor at `36135a7d`.** Choose F10 → Explore Verdant Valleys → Wildwood. Walk straight ahead. After about two seconds tap V. At the white trunks on the right look toward the gap in the spruce on the left. Farther up the trail, stop and turn slightly left and up. Light breaks across the darker trunks as branches pass across the sun. This is the ordinary standalone view. It needs no test flags. The survey uses a separate environment.

### What changed

Core integrated Radiance's volumetric shafts, linked cloud shadow control and local highlight adjustment for the SDR walking camera. Zephyr reuses the existing airborne particles and checks light under the current canopy. The chosen response uses 55% of the extra woodland adjustment, respects the current fog grid and shadow quality, and leaves the regular key light and weather in charge. `-NoRadianceForest` restores the earlier presentation. The full-strength developer comparison loses too much distant foliage contrast. The .55 setting retains clear bands beside the spruce, though the hillside and sky can still look pale. The movement test does not establish clearly visible pollen. The dedicated Golden Coast temperature override, new sky materials and HDR calibration remain separate.

### Evidence

* The original ForestLight167 A–F sequence ran on `564e23ab`. Compare frame 1090 (shot 04, walking) and 1340 (shot 09, looking up). A is the original, B adds shafts, C changes cloud shadow strength, D combines them, E adds the walking highlight adjustment and local particles, F tests full woodland response. D and E logged 1,184 corresponding particle samples. The same small set of pollen samples grew, but the player often moved past their source.
* ForestLight167LiveB used no visual treatment switches. The sun remained at elevation 24°, yaw 132° for the light, intensity 8 and 4564.6 K. The directional light cast dynamic and volumetric shadows. Shadows onto clouds and atmospheric shadowing by the light were off. The engine's Simple Volumetric Cloud material was linked to the island. Cloud shadows on the atmosphere and surface stayed at 1.0 with 18 km extent and .65 resolution scale. The strength changed from .420 to .609. Sky Atmosphere, clouds and virtual shadow maps were enabled. Effects, shadows and post were at level 3. The volumetric grid was 8 × 128, view distance 60 m. Fog density remained .012. Extinction, phase and sun scattering were 1.77447, .41379 and 1.54725. The SDR highlight setting changed from .72 to .66.
* At frame 1345, automatic exposure gain changed from 22.65 to 14.65. A separate comparison locked EV100 at −4 with bias +.50 and verified gain 22.62742. Primary 1336 × 751, output 1600 × 900, TSR. The locked control versus ordinary candidate still shows structured light bands between the left trunks. On shot 09 the mean absolute difference in encoded luma was 19.23 out of 255, versus 3.88 for shafts alone and .84 for cloud shadows alone. These measure image change, including temporal variation. The cloud map covers too large an area to resolve individual branches.
* Reproduce locked comparisons with [ForestLight.py](../Tests/Radiance/ForestLight.py) using fresh profile names, `--ev -4` and arms Off, B, C, D, E and Default. Run [ForestStills.py](../Tests/Radiance/ForestStills.py) with the evidence root, control name and comparison names in order. Keep timing runs separate.

### Cost of the ordinary look

ForestLight167PBOff and PBDefault ran with `--realtime` on the same editor revision without screenshots, camera travel, fixed time or rendering diagnostics. The [pace reader](../Tools/Performance/Streaming/ForestLightPace.py) compared all 432 stationary frames 1617–2048 in each. No frame cap or VSync, dynamic resolution mode 0, automatic screen percentages, 1600 × 900 output. Internal resolution during the clean timing pair was unverified.

| Milliseconds | Previous median | Ordinary median | Previous p95 | Ordinary p95 |
|---|---:|---:|---:|---:|
| GPU | 14.09 | 14.75 | 16.01 | 16.80 |
| CPU game thread | 5.94 | 6.08 | 9.04 | 8.97 |
| CPU render thread | 14.79 | 15.41 | 18.59 | 18.12 |
| Frame interval | 14.78 | 15.41 | 19.04 | 18.10 |

Frames above 16.67 ms rose from 65 to 78. An early spike affected the control. Do not infer a pacing improvement from the lower frame p95. Median GPU time rose in all thirds of the pair. This short stationary comparison cannot establish sustained 60 fps, motion cost or package performance. Repeat in reverse order for a performance decision.


### Ordinary screenshot correction

**PASS** in ForestLight168Walk, editor code `40fa3dd06`. All 13 ordinary shots and 688 surrounding views retained gameplay blur. The earlier comparison showed 143 of 143 screenshot requests restoring .12 for one rendered frame, with zero on 8,228 other frames. Use those older stills for lighting observations only. The walking camera now classifies optics by the device and actual view blend. Hiding the HUD or requesting a screenshot no longer changes the walking lens. Field photography and Workshop retain their own settings. Check with [CaptureBlur](../Tools/Radiance/CaptureBlur.py). This resolves a capture defect. Softness during continuous movement requires separate investigation.

## On-foot controls

**PASS in UE 5.9 standalone Development Editor at `36135a7d`.** On foot, press C once to crouch and again to stand. Under a low obstacle the stand request waits for clearance. Tap C again to stay low. B equips or stows the camera, right click raises or lowers it, V switches perspective. Earlier saves move to F5. The Workshop retains C for its crank.

Beam167A and WoodLow167A exposed repeated presses on held keys. Core added a release latch and integrated Embodiment's clearance sweep, pose, boots, garment, eye and equipment support. [Beam167B](../Tests/Equipment/CrouchWalk.py) passed 135 recorded states. Hip drop was 46.0 cm, maximum crouched speed 165 cm/s even with Shift held. The character stayed low beneath a 1.5 m beam, cancelled a pending stand, requested it again and stood after leaving cover. In Beam167RunB the standing capsule slowed at the edge before lowering. All 39 under-beam samples stayed low. Peak head joint height was 110.84 cm. The test does not prove hair or garment clearance on every surface.

WoodLow167B recorded a 51.08 cm first-person eye drop and retained raised optics through standing. In Beam shot 04 the shoulder briefly obscures the left edge during a perspective transition. The cape hides the feet from behind. Keys167 passed both Unreal automation tests for view bindings and local preferences, including migration cases. The wildlife sight target follows actual crouch. Archived terrain replay matched 648 sight checks. Live stealth consequences, co-op and detailed sole contact on slopes remain unverified.


## Variation across the landscape

The starting woods are still too similar at eye height. Valley162CI's six installed groves contained 1,974 trees. The three start views all show a relatively open floor, clumps of grass, long bare trunks and gentle slopes. Changing the species mix alone is not enough. Use the following ordinary survey photographs as controls. Counts cover each installed start grove, including trees outside the frame.

| Seed | Start shot | Spruce | Maple | Birch | River shot |
|---|---|---:|---:|---:|---|
| 232 | 08 | 186 | 143 | 129 | 26 |
| 204 | 42 | 150 | 177 | 133 | 60 |
| 17437 | 76 | 244 | 160 | 109 | 94 |

Core checked the combined high waterfall and paired cascade intake against `36135a7d`. All 16 tracked changes applied in a dry run and seven additional paths were free. **Pending integration.** Connect the selected fall to generation, approach, exclusions, registered pool checks and saved identity. Verify first impact, short wet bowl, second brink and second impact from one bank. No changes to existing worlds. Windows 166 retains the single short drop.

For a wider comparison, keep the same original start, eye height and bearing on high, low and plain variants. Include unobstructed inland views, forests and negative cases with no waterfall. Judge ridgelines, valley width, sheer outcrops, tree height, crown gaps, ground cover and transitions along an ordinary walk. A terrain-only result cannot verify final silhouettes behind trees, collision, passage or playback. See [the work assignments](23-INTEGRATION.md#whole-landscape-comparison).

**PASS in a separate native C++20 test.** Basin167F on seed 61003 combined Terra's CAT1 and Basin sources. The tall and two successive stage losses were 59.082, 17.307 and 22.114 m. Minimum depth margin across the central four metres was .611 m, falling to .061 m over six metres. Both local approach tests passed at offsets of 12 and 11 m. The plain and low variants generated different surfaces and no drops. Each of the four start panoramas returned a terrain horizon. Gameplay continuity, registered water and a return journey remain open.

## Mist over the pool

**PASS · Unreal 5.9 standalone Development Editor.** Zephyr's rolling mist and fine spray use three existing splash positions in each of the 56 streams. Valley162CC recorded the previous effect. Valley162CE showed detached bright patches. Valley162CG reduced the outer rise and opacity. Valley162CH compiled the default and Valley162CI ran it without the trial switch. Use `-NoProvinceBillow` for the earlier treatment.

The three walks on 232, 204 and 17437 kept bank geometry, poses, tree records, registered pool support and the original sheet. In the 72-frame 17437 hold the lip, sheet and pool all moved. All 27 diagnostic rays kept their river and rock distances. The 31 portable survey reader tests passed. Both standalone C++ tests passed with assertions enabled. See the [motion check](../Tests/WayfinderII/PlungeWalk.md#checking-motion-at-the-pool).

**Limitations.** A bright edge tuft can still appear on 204. Timing without screen captures, packaged comparison and co-op remain untested for this revision. The streamlet and shared grove wind experiments are disabled in normal play. The [high and stepped terrain proposal](76-PROCEDURAL-WILDERNESS.md#waterfalls) requires a separate new-world trial. The forest signature mismatch remains open.

## Crest, spray and mist

**PASS · Windows 165** at `2b19c4da`. The package passed the managed Windows smoke and became the default. The Windows game also generated the 8.975 m free drop on 17437, opened the survey and restored the character after exit. **NOT RUN** for a controlled three-seed Windows replay of the new mist. The three walks and the image measurements below are from the Development Editor. The cross-platform forest discrepancy recorded under 164 remains open.

**PASS · Unreal 5.9 standalone Development Editor, solo trial.** Valley162BN built after correcting a pawn reference in the audio experiment. Valley162BO repeated the [three waterfall walks](../Tests/WayfinderII/PlungeWalk.md) from Valley162BI. The crest holds together until the water starts to break apart. Each splash starts where the animated sheet intersected the water when that splash began. A moving strike no longer pulls previously released foam sideways. Wind and gust carry fine spray away from the impact.

| Seed | Complete pool faces in the local lookup | New impacts in 48 updates | Visible mist samples | Maximum measured vertical offset |
|---|---:|---:|---:|---:|
| 232 | 376 | 2,369 | 1,579 | 0.254 mm |
| 204 | 370 | 2,351 | 1,535 | 0.239 mm |
| 17437 | 384 | 2,392 | 1,660 | 0.230 mm |

Six matched frames per site show less of the angular sky and foliage outline through the lip. The fixed vertical contrast measured in the three upper windows fell from 22.08 to 12.25, 15.33 to 8.32 and 32.71 to 11.78 SDR luma codes. A bright spot remains on 17437. Some of the lower streams still look too parallel. The sheet and foam share the earlier triangle budget. No timing or discharge claim.

**PASS · Default and return tests.** Valley162BP built the new default. Valley162BQ repeated all three walks and 12 photo poses with the separate listening test. Valley162BR passed `Genesis.Survey.ReturnToFalls` with a hidden interval, wind reversal, removal and missing support. All 24 survey reader tests passed.

**Audio trial only.** With `-ProvinceRoar` the non-realtime audio mixer reported one spatial voice through 44 observations at each fall including ten on foot. The rock filter closed at the 232 and 204 spruce and reopened at the bank. Balance and speaker playback remain untested. The option stays off in ordinary play.

**Tree to river.** Registered rest poses on 232 and 204 put the measured tips of the reshaped branches 3.46 m and 2.26 m horizontally from the nearest points found on their reach with at least 2 cm of water. The 17437 subject belongs to a tributary. No wet branch, needle transport or tree interaction is implied.

## Free fall into the pool

**PASS · Windows 164** at `958ec976` in the managed package smoke. ShutterPool164 completed both character visits on each of three seeds. The terrain, cliff and rockfall records, drops, sampled landing depths, registered brink counts, spruce portraits, bookmarks and twelve photo poses matched Valley162BI. Use a new survey for the detached waterfall.

**FAIL · Editor to Windows forest identity.** All six adult grove signatures and the dependent understory signatures differ across targets. Counts and section sizes match. ShutterA161 and ShutterPool164 agree exactly with each other on all six groves and understories. Keep the exact signature comparison. This is an existing platform discrepancy.

**PASS · Unreal 5.9 standalone Development Editor, solo.** [Plunge walk](../Tests/WayfinderII/PlungeWalk.md) on 232, 204 and 17437. Valley162BH built the default treatment. Valley162BI repeated Valley162BD with the same cliff and loose rock geometry, 1,974 adult trees, six character walks and twelve camera poses. New surveys split the river at the brink and render the airborne sheet separately. The pool keeps its own surface. Existing views select their saved treatment.

| Seed | Drop | Flight | Least sampled landing depth | Maximum vertical splash offset |
|---|---:|---:|---:|---:|
| 232 | 10.14 m | 1.44 s | 2.22 m | 0.254 mm |
| 204 | 9.33 m | 1.38 s | 2.14 m | 0.239 mm |
| 17437 | 8.98 m | 1.35 s | 1.76 m | 0.230 mm |

Each site supplied 48 updates at 24 Hz. Spray starts where the final strip meets the pool at each of 56 stream midpoints. Registered geometry and matched photographs show a direct impact. The brightness difference at the old reflection stripe against the region above it fell from 55/98/95 to 4/0/3 in the fixed image samples. The lip can still look translucent against the sky, and the white strands look too uniform in places.

**Limits.** This is a visual model on static survey levels. No swimming, canoe forces, flow changes or multiplayer qualification. Falls outside the fit checks retain the previous profile. The independent ledge experiment remains off. The grass lookup agreed with the original checks across 528 rock queries and 20,059 roots. No timing claim.

**PASS · Saved view.** Valley162BJ reopened the new 17437 view in another process with the old water override. The saved brink, landing depth, plant records, spruce, camera and both returns matched. Valley162BK reopened the previous Valley162BD view under the new default and retained the old river. In both checks all three saved files retained identical bytes.

## Rockfall below the cliffs

**PASS · Windows 163** at `aec8c887` in the managed package smoke. This build predates the detached waterfall.

**PASS · Unreal 5.9 standalone Development Editor, solo.** [Three-valley walk](../Tests/WayfinderII/CragWalk.md). Compared with Valley162AJ, the rockfall trial Valley162BA broadened the lowest faces inside the original rock bounds, interrupted vertical seams and continued the gravel mask across both stone sections. Stationary blocks share one visible and physical shape. Seed 232 placed three pieces, 204 placed fourteen and 17437 placed seventeen. The sparse camera rays hit two, three and six distinct fragments respectively. First hits on steep rock increased from 173/166/248 to 202/223/297. These are collision queries, not pixel counts.

The six walks, 12 camera positions, water, trees, ground plants and 60 parent blocks matched. Valley162BB restored the saved 17437 viewpoint in another process without the trial flag, including the same rock stamp and all three unchanged saves. Valley162BD on the new default matched all 15 geometry, sight and bookmark records from BA and passed the original route. Valley162BE opened a copy of AJ’s older views with the same default. It restored the original 3,080 faces and rock stamp c922e3686133ff25 in place of the new 3,794 faces, leaving all three files unchanged. A saved view selects its original rock edition before generation. The terrain remains smooth in parts of the bright shoulder on 232 and on the central face of 17437. The bright band in the falling water remains. No dynamic rockfall, wet interaction, grapple rating, co-op or frame-rate claim.

**Separate experiments.** The optional terrain retreat passed full-grid C++ replay on 232, 204, 17437 and 45739, preserving recorded drainage receivers, course and approach tests. The separate dry rock lighting and water material treatments require their own comparisons. They stay out of the ordinary world.

## Fractured waterfall cliffs

**PASS · Unreal 5.9 standalone Development Editor, solo.** [Route and controls](../Tests/WayfinderII/CragWalk.md). Valley162AJ against Valley161W on 232, 204 and 17437 added 19, 19 and 22 fractured rock masses respectively. Both sides use seeded rock with buried bases and collision on the visible triangles. The riverbank uses the riverbed material. Earlier AH missed that material and was rejected. AJ returned 242, 181 and 281 first hits on registered rock from 1,824 pawn-channel sightlines per bank. Of those hits 173, 166 and 248 had near-vertical faces. The figures measure collision coverage from one view. Six walks, 1,974 adult trees, water levels and the spruce subjects matched the earlier route. A fresh process (Valley162AK) restored 17437, rock, bank, spruce 74892703892322, photo pose and both returns. All three view files stayed byte-identical.

The map can open while the groves finish. The terrain index now retains 17 rows. The reduced grass shade search matched the exhaustive check on 55,843 candidates. No frame-time claim. Additional shelf growth is opt-in. The banks still show smooth areas near the lip, hard transitions at ground level, repeated texture and a bright band on the waterfall. Static survey water, separate from a persistent journey. Co-op NOT RUN.

**Windows 162** at `dbff895a` passed the packaged launch smoke test and was published. The cliff counts and restart above come from standalone editor runs.

**Windows 161 · prior package.** The published build passed its launch smoke. ShutterA161 completed all three surveys. Ground identities, six walks, subject choices and twelve photo positions matched the editor. Exact forest and lower-layer signatures FAILED across targets on all six groves. Keep that comparison open. The editor restart above checks a single target.

## On foot at the riverbank spruce

**PASS · UE 5.9 Development Editor, standalone solo.** From **Survey a world** choose a seed and **Walk the terrain**. Press F to visit the upper bank if available. E takes the current character onto firm ground. Use WASD to walk, right mouse drag or the arrows to look, V to change perspective and E to return to the survey camera. Escape returns directly to the map. In the river survey, T visits an existing spruce where the grove contains one with a suitable opening, dry viewpoint and clear physical sightline. T returns to the previous river view. O takes a photograph. K saves a viewpoint separately from the home journey. Select **Open view** and then **Return to saved view** to rebuild it.

* **Valley161W** covered seeds 232, 204 and 17437 with no special character switch. Each included cancellation, 2.926 m on foot along the bank, the first and third person cameras, a second visit at the start grove and both exits. All six visits restored the same possessed character to its original position. Twelve clean photographs passed file checks. The test exercised keyboard controls. Physical controller and pointer checks remain open.
* **Valley161O, Q and S** caught immediate menu closure, a view switch that left the lens behind the character, and a failed fallback when the home spot was occupied. Each was corrected. **Valley161U** blocked the starting point on both visits using a transient obstacle. Both alternate returns passed. Simultaneous loss of every alternate landing remains untested.
* **Valley161M/N** verified a separate process reopening the latest of three saved views, including the camera, the same 17437 tree, both groves and the two return shortcuts. The survey checks the forest and terrain before accepting a view. It does not save a new playable home or transfer items.

The camera-only branch comparison uses Valley161M against 160I. Applying that exact walk comparator to 161W fails because the character adds 19 movement steps. All six grove records, 1,974 individual tree records, 99 smaller plants and six GPU readbacks matched M in W. The measured construction batches in W spanned 55–61 frames with a maximum 17.037 ms of measured work on one frame. This excludes the earlier worker and play costs.

The six groves contained 1,974 distinct tree models including 705 spruces. Thirteen spruces responded to river openings. The selected subjects on 232, 204 and 17437 have 11, 13 and 12 affected branches. These are near-bank subjects in the same generated landscape. The third belongs to a different channel reach from the photographed drop. The shortcuts do not demonstrate a continuous route from the start or a spruce rooted at the waterfall lip.

**Open work.** The wet cliff stretches vertically, the brightest water can lose detail and some crowns show angular leaves. The two detailed groves leave large stretches sparse. No spray-dependent moss, wildlife occupancy, rated anchor, storm fall, navigable canoe route, bridge, winch movement or decomposition was established on these trees. The branch and camera checks do not establish sustained performance, co-op, packaged parity or owner acceptance. [Reproduce the checks](../Tests/WayfinderII/SurveyWalk.md).

## Surveying three rivers in Windows 160

**PASS · Windows Development 160 · `0cc0d3be`.** F10 → Survey a world → Enter a seed → 232 → Walk the terrain. Move the camera with WASD, look with the arrows, press Space to see the grove from above, F to switch to the upper river bank, O to take a photograph and Escape to return to the map. The Windows walk used the installed executable, three separate seeds, cancellation during construction, six groves, three waterfalls, nine 1280 × 720 photographs and three returns. The journey character stays home in this version.

**FAIL · editor and Windows agreement in 160.** The three generated ground signatures and all six forest signatures differed. The upper grove grass counts on 204 and 17437 changed from 3,007 to 3,006 and 3,291 to 3,293. The standalone C++ reproduction isolated the editor and game floating-point modes. Precise evaluation in the survey translation unit restored the editor results in the fast build of that test. The next Windows release needs the [independent comparison](../Tests/WayfinderII/SurveyWalk.md#packaged-comparison). This change is confined to surveys. No home generator or existing world saves were converted.

## Photograph the falls

**PASS · UE 5.9 standalone editor, solo.** [Survey walk and comparisons](../Tests/WayfinderII/SurveyWalk.md). F10 → Survey a world → Enter a seed → 232 → Walk the terrain. Press F for the upper bank, walk towards the river, turn left with the arrows and press O to save a photo. Try Space for the view above the grove. Escape can cancel setup or return from the walk. Windows 159 at `6b16133d` passed the package smoke test before these changes. The survey route was checked in the editor.

Valley160I, J and L kept the same 1,974 tree identities across the three seeds below. More branch detail reached 22 nearby spruces. On 13 other spruces the existing bank exposure now changes branch direction. Native comparisons found 119 responding arms. The closest of those trees was over 38 m from the standard camera route, so the photos cannot demonstrate a close-up. Valley160L verified 41 young plants, 34 ferns and 24 pieces of litter against their placements through GPU readback. The two groves still look open.

Valley160N passed on the default settings with diagnostics. All three cancelled entries cleaned up and reopened. Nine photos saved, all six floor readbacks passed and 2,001 ordered records matched J.

The terrain now batches registration across frames. In L, 53–59 batches per island took 491–540 ms total with a maximum timed batch under 15 ms. That excludes other game and render work. L had a cancellation before every open. These captures include diagnostics and photos. Performance, controller, multiplayer and packaged survey checks remain open.

The falling streaks follow the mapped drop. Water levels remain static. Dry wall faces use a separate rock material where available. Wet walls still stretch, the pool reflects too brightly and the foam can look striped. No individual survey spruce yet shelters wildlife, takes a rope, falls or changes flow. Existing journeys and saves are separate.

## Walking a surveyed island

**PASS · UE 5.9 standalone editor, solo.** From F10 choose **Survey a world**, enter `232` and choose **Walk the terrain**. Use WASD and the arrows. Space looks down from above the same spot. F moves to the river if the bank passed its approach check. Walk towards the water and turn left to see the drop. F returns to the original grove. Escape returns to the map.

[Valley159Q](../Tests/WayfinderII/SurveyWalk.md) opened three different two-kilometre surveys, walked at both sites, checked both eye heights and restored the original view in each case. All six forest signatures matched an independent native run. The trees have separate growth histories and generated branches. Grass placement uses shade from those same crowns.

| Seed | Trees across two groves | Surveyed drop |
|---|---:|---:|
| 232 | 798 | 10.145 m |
| 204 | 601 | 9.332 m |
| 17437 | 575 | 8.975 m |

All 1,974 tree models had distinct keys and each trunk passed a collision query. The cylinders cover lower trunks only. The raised view reveals the edges of the two 128 m planting areas. The river surface uses static water levels. Reflections on the steep face and stretched cliff textures need work. Opening the survey took 526–570 ms of synchronous terrain and grove work on the recorded routes. The runs included screenshots and diagnostics. Performance qualification remains open. This is a temporary survey camera with checked dry footing. The existing character and equipment stay at home. No saved settlement, animal populations, rope anchors, canoe access, continuous route between sites or multiplayer verified here.

## Swimming through Wildwood

**Editor study only.** [Beaver side views and creek measurements](../Tests/Wildlife/BeaverWater.md#side-view-and-channel-replay) compare two skins on the same four clips. Both imported in UE 5.9 after frame alignment. The new weights removed the sharp fold below the belly. Wildwood supplied one sloping section that passed the short stroke screen. The animal is absent from ordinary play. Continuous depth, current response, bank access and escape remain open.

## Grass and the grazing rabbit

**Windows 158 · `6e78412a` · published.** Open F10 → Explore Verdant Valleys → Wildwood. Pause beside the first white birch and look down into the grass. The Windows smoke walk passed, including five searches with no green blade in reach. The longer editor walk below is where actual bites were observed.

**PASS · UE 5.9 standalone editor, solo Wildwood.** In [the birch walk](../Tests/Wildlife/RabbitWalk.md#looking-for-a-blade) the same rabbit turned into a reachable green blade. It sniffed higher where nothing qualified. The original table failed against the installed grass reductions. Rebuilding the table from all three levels found 113 shared green strips. Browse158H recorded 13 unsuccessful searches and three bouts. The posed jaw crossed the selected resting strip at every level in all 73 chewing samples. The peak lower lip gap to a centreline was 1.70 mm.

Browse158I removed the extra terrain, blade and meadow diagnostics. It matched all 56 site records, the same 752 path samples for rabbit 2670579147 from second 36 onward and the same 73 chewing records. The 12-second camera hold captured 288 consecutive frames. Moving grass can mask the mouth. GPU blade deformation, co-op and a successful bite in the packaged build remain unverified. Grazing changes the pose only. It leaves the plant, population, travel and save state intact.

## A rabbit below the birches

**1892ab73 · Development Editor solo PASS.** Wildwood now animates a native 27-joint brush rabbit on its existing patch of ground. It crouches to graze, lifts its ears and bounds away under the birch where the pine squirrel lives. The shielded shelter encounter remains separate. [Repeat the walk](../Tests/Wildlife/RabbitWalk.md).

Hare157D recorded five rabbits in 2,799 poses. No limb target error was visible at log precision. The first daylight version capped grazing at 35 percent. The revised one reached full extension in 256 samples on the near rabbit. The motion capture in Hare157F spans 384 consecutive frames at 24 Hz. At this distance individual paw contact is hard to judge and the muzzle can dip over bare soil.

**Comparison limits.** D and the procedural control E saved field photographs. Their full clock comparison failed by three frames. The encounter alone matched 560 positions and effort readings from 36 seconds through alarm and departure. E and continuous capture F started together and matched all 2,563 recorded Wildwood rabbit path samples, with different capture schedules. F could not take a separate photograph during capture. Timing, co-op and owner acceptance are open.

**Windows 157 · packaged solo PASS.** The published Wildwood walk loaded the 27-joint rabbit 2670579147 and squirrel 644628634 under the birch. The stag 2830876376 became active at 36.33 seconds. The close photographs and continuous sequence above are from the editor.

## Pine squirrels in Wildwood

**39b9b37e · Development Editor solo PASS.** The native pine squirrel now follows ordinary residents on their own trees and foraging routes. No added homes or changes to saves, travel or authority. One hung head-down on a white birch, then turned across the bark. The saved photograph shows the squirrel and a rabbit below it. Walking closer raised its alarm from 39.17 to 42.00 seconds on the world clock. It bounded away and settled on a different tree. The separate fallen spruce crossing below still requires a fresh habitat decision.

The first fit missed a paw target in 36 of 4,965 poses by over a centimetre, with a 2.155 cm peak. Leaning into the reach while solving both sides together brought all 4,950 sampled poses in Red156D within the logged tolerance. These are limb targets. Visible claw contact on each bark mesh, close shadow quality, performance and co-op remain open. [Repeat the encounter](../Tests/Wildlife/ResidentWalk.md).

**Windows 156 · packaged solo PASS.** Published from 39b9b37e. The Wildwood smoke loaded six native pine squirrels, including the pair at the entrance, and the rigged stag. Windows 155 remains available as a fallback. Owner visual review and network play remain open.

## A route onto the fallen spruce

The [next 16 cm of climbing](../Tests/Wildlife/SaddleStep.md) passed a separate source check on the same Saddle tree. Across 789 poses and 22 stations, the measured gaps ranged from 0.60 to 0.95 mm. Moving the first grip straight up had left a 12.47 mm gap. No new residency or engine result for that step.

**PineBack156C/D** · Unreal Development Editor **PASS** for the return to the first grip. After the player withdraws, the squirrel leaves the log, turns on the bank, bounds four times and springs onto the living spruce. The 24 Hz interrupted visit matched the earlier wait and release. A separate slow visit sampled 190 poses. Windows 155 and the existing 38 homes remain unchanged.

The first attempt refused the wrong visible tree. The actual tree uses the Saddle crown. With the original catch its rear paw regions measured 3.79 and 1.82 mm off that mesh. After refitting both rear targets, all four regions measured 0.60–0.83 mm at rest in both runs. These are nearest distances on the imported close mesh. Contact further up the taper, other levels of detail, ordinary route selection and residency remain unverified. [Repeat the return and its negative controls](../Tests/Wildlife/Saddle.md).

**PineListen156C/D** · Unreal Development Editor **PASS** on the same spruce. The squirrel lifts its head toward the last player cue, moves its ears and flicks its tail. Approaching during the first jump left it listening on the trunk for 247 frames. Approaching earlier kept it beside the fern for 356 alert frames. At 24 Hz, both visits matched their respective PineChoice runs on the player cues, wait decisions, launches and 22 surrounding plants. Across 603 held poses the largest nose and tail joint shifts were 3.21 and 2.42 cm. All four paw joints stayed at their original transforms to the measured precision. The initial twist moved the tip only 0.36 cm on the log, so the revised motion bends the tail along the profile. These measurements describe the bones. Full skin contact, a safe sustained return climb and an independent home remain open. Windows 155 is unchanged.

**PineChoice156A–C** · Unreal Development Editor **PASS** for a player interrupting the temporary crossing. The authority reads the actual pawn through the existing squirrel hearing, line of sight and quiet interval rules. It checks dry support and sweeps each path again before jumping. The private route positions the observer once, then uses W and S. One approach from 3.34 to 2.385 m delayed takeoff by 242 ticks (10.08 s) relative to the quiet visit. A separate approach on the fourth flight sample left the first leap uninterrupted. The squirrel waited on the log for 247 ticks (10.29 s) before jumping down. Both decisions followed the same rain and forest as the control. The held pose stayed rigid. Only the timing and guards are responsive. The particular route and temporary animal remain editor studies outside the 38 homes.

**PineScene156B and C** · Unreal Development Editor **PASS** for a scripted crossing in Wildwood. The first run showed grey fur at takeoff. Preparing the mesh 120 ticks earlier restored its coat. On two fresh visits the same spruce, its fallen neighbour and all 22 plants matched both earlier wind controls by ID, parent, form, distance and model sun. The temporary squirrel jumps from the ferns, braces on the bark and springs into the grass. The two cameras captured 38 normal and 95 slow-motion samples. The checker rejected 13 damaged logs. [Repeat the scene](../Tests/Wildlife/PineSpring.md#crossing-in-wildwood).

The brief, brightly lit contact and angular paws limit visual judgement of the grip. The motion follows six imported clips in the installed log’s coordinate system. The component has no collision, navigation or wildlife identity. Autonomous selection, full paw contact, interruption and a continuous return to the standing spruce remain unverified. No save changes, timing claim or change to Windows 155.

**PineGlade156A and B** · Unreal Development Editor **PASS** for the same spruce, landing and 22 neighbouring plants in two independent worlds. Two moss hummocks, three spruce seedlings, one maple and sixteen ferns within four metres passed the registered and rendered transform checks. Model sun at these locations ranged from .096 to .638. Reversing the crosswind from −3.865 to +3.865 m/s gave **zero** sheltered updates in 1,600 samples each. The separate storm tree’s particle response cannot be attributed to this tree. No claim of new growth over time or shelter. Native156C retained the unapproved squirrel only in a private test project.

[Wildwood squirrel survey](../Tests/Wildlife/PineWindfall.md) · recorded geometry and Unreal Development Editor **PASS**. Pine156A on `0a45d2ed` verified both dry approaches, the body path and the far landing against installed wood on two visits. Both retained the 38 home sites. On both Den149G visits the nearest of 38 squirrel homes lay 106.53 m from the standing spruce. Its fallen neighbour offers a landing 3.68 m from the base. Twenty simulated jumps on ten lanes cleared the recorded wood by at least 18.6 mm around a 5 cm body sphere. The editor check connects those two exact trees to the current ground, vegetation, wildlife and collision after the rabbit shelters register. No new animal or home assignment. The storm log with recovering plants is a different tree.

[Squirrel crossing](../Tests/Wildlife/PineSpring.md) · Native156B **PASS** for an isolated unsaved editor draft. One 43-joint rig, six actions and 582 keys in both source and compressed playback. PineViews captured 95 poses at 60 samples per second against the same 3303 wood on a level test plane. The first staging copy lacked two wildlife defaults. Native156B included them and ran cleanly. The tail and shoulder joins still look rigid up close. A turn and grip on the upright tree and a fresh home assignment remain open. No ordinary activation.

## The stag in the glade

Windows 155 **PASS**, published from `99038a73`. Development Editor solo **PASS** at 1280 × 720. The native [Grab3D stag and five replacement actions](../Tests/Wildlife/Stag.md) appear on the existing adult leader. Its neighbours, escape choices and collision stay with the herd. The wildlife palette now references the two reduced levels. Clearing Coastal Leader in the palette restores the previous presentation. Solo only.

Glade155B preview and Glade155C normal palette each followed all three members, verified one field photograph, approach, escape and recovery across 960 samples. The hoof check passed 794 stationary poses with a peak lift of 1.40348 cm. The leader was small but visible in saved print 06. Glade155D without the required editor wildlife host showed no herd. Glade155E restored that host with diagnostics off and reproduced the photograph. The packaged Development game enables the host by default. Windows 155 Wildwood smoke recorded 549 native stag samples and exited cleanly.

Close views in Coastal155C showed a distinct rack, neck and coat. The browsing muzzle stays above the test floor. Only two of the 960 Glade155C samples predicted the nearer mesh. Close gait, forage contact and comparative GPU cost remain open. No new co-op support.

## Hooves on the Wildwood hillside

The original stance trial preceded the solo integration above. Offline replay of the source skin against measured Wildwood terrain **PASS**. The single-point correction still clipped the hoof at 21 of 52 leg placements, by up to 13.09 mm. The six-point correction cleared all 52 and 572 additional placements at rotated headings. These are 13 recorded positions with four legs each. [Replay the two reduced editor meshes](../Tests/Wildlife/StagRim.md#after-mesh-reduction) separately. The rabbit trial also checks which bones move each patch of fur and follows imported joint axes when the ears rise.

In the blocked exit replay, a full hop through a newly placed obstacle would cross it by 15.06 mm. The separate [brake, turn and retreat study](../Tests/Wildlife/BrushBlock.md) kept at least 43.64 mm of coat clearance against that obstacle. The lane-aligned collision check had only 5.96 mm to spare. These are source poses on the recorded shelter floor.

**PASS** in private UE 5.9 Native155C. The five stag clips and two mesh reductions loaded with 45,998 and 10,498 triangles. Replaying the original contacts on Native155B's smaller mesh exposed two crossings in 572 rotated placements. Using 25 contacts shared across detail levels cleared all 3,380 placements per level on both imports. This is a rest pose replay. The reducer warned about non-manifold edges. Native155B also lacked startup assets, corrected in Native155C.

The rabbit passed 5,061 poses and 5,100 extra samples each in source and compressed animation across 21 clips. Unreal read back all 1,660 skin vertices including 160 blended ones. Only the unapproved stag was saved in that private import. A separate reduced copy went through the glade review above. The installed rabbit remains unchanged.

## Maple leaves on the current

Windows 153 **PUBLISHED** at `ff8e62b5`. The packaged solo Riverbank visit and restart **PASS**. The verifier checked the same location, all 108 riverbank trees in order and both save files unchanged. The creek loses its muffled sound as the hillside opens. Leaves and twigs enter the current intermittently. The listening comparison and leaf tracking below were done in the editor.

Development Editor **PASS** on Riverbank. Drift153A and B followed the same on-foot return and a separate fixed camera at a shallow bend, 24 Hz for 60 seconds. Four pieces entered the current on each visit. With the old search none came from the new stand. With the upstream bank search three maple leaves and a twig came from tree 876182634654. The upstream source is selected from the live canopy. Transport starts in the water. No fall from that branch was observed.

Drift153C repeated the treatment with `Tests/Verdant/Zephyr/BankDrift.py --film 2746`. In original 1280 × 720 shots 25–48 the gold leaf to the right of the rock crosses 54.77 cm in 23 intervals. The simulation retained the same slot, parent and age sequence. The camera was detached after saving. There were no live strandings or releases. The separate C++ test exercised grounding on sloped beds, runoff and reversed currents at 24/60/120 Hz.

Drift153B → A peaked at 161 → 144 parent reads and 20 → 20 contacts per update. The instrumented drift scope averaged 0.0619 → 0.0654 ms over 1,440 updates each. These two captures with logging and screenshots cannot establish a frame-rate change or internal render resolution.

**Fallen spruce, editor only.** Storm153A/B switched wind shelter from the positive to the negative side of event 9537249463940356182. The folded leaf trial recorded seven projected sliding updates on the left and zero on the right, then zero under reversed wind. Two-sided leaf coverage **FAIL**. Standalone tests reduced mean moving vertex separation at oblique contact from 23.21 to 1.69 mm, with a remaining worst case of 50.86 mm. Keep the experiment off in ordinary worlds.

The same two runs verified five moss patches, five ferns and one maple seedling around the spruce. All eleven registered and packed rows matched across the separate worlds. Modelled canopy sun ranged from 0.057 to 0.509. The closest measured margin to the reserved ground was 42.19 mm after allowances. Both sightlines hit dry wood in each run. Neither was a canoe hit.

[Rebuild the interactive comparison](../Tests/Driftwood/Windfall.py) from the two closed Storm153A/B visits and their original eight frames. The projected contacts came from trees 876186042455 and 876186173526, also the recorded placement parents of moss 879127709053 and fern 879127725417. These are placement relationships. No new germination or physical support by the trunk was measured.

[BarkFilm.py](../Tests/Verdant/Zephyr/BarkFilm.py) isolates the four consecutive contacts at ticks 1709–1712 from parent 876186173526. Change only the second camera in a new run. Match the branch, age and position before comparing images. The synthetic reader comparison passed and rejected 13 alterations. Paired native films **NOT RUN**. Keep the original two-sided trial as a separate test.

### A birch leaf lands

Windows 154 **PUBLISHED** at `a3524368`. The packaged Riverbank visit and fresh-process return **PASS**. The same world reopened 47.72 m from the starting point, with all 108 bank trees in order and both saves unchanged. The close-up comparison below used the Development Editor. Birch and maple leaves released from the local canopy can settle on the Riverbank stream over 0.18 seconds. Already floating debris, footfalls, other worlds and the save format are unchanged.

Development Editor **PASS**. Drift154A followed seven leaves from three live birches into the current, all outside the original camera. B and C turned the fixed eye downstream with a 24° lens. Run BankDrift.py with `--film 2530`, `-ZephyrBranch -ZephyrDownbend` and the original bank review switches. On the current source use `-ZephyrSnap` only for the old motion. BranchFall.py checks the default with `--trial --film 2530`. D repeated the landing after adoption with the same tree, contact, transport and framing.

In B and C the same leaf on tree 876182241438, seat four, travelled from 19.28 m to 9.58 m elevation. All 208 reported positions matched. It entered at frame 2540 and travelled 18.08 cm in the next half-second. Shots 22–45 show the last part of the fall and initial drift. In C it snaps flat in shot 31. In B it almost vanishes edge-on against the gravel, rolls flat and rejoins the original pose by 36. The camera is detached, the branch origin uses the resting mesh and the leaf has no visible impact wave. B and C each used 19,505 contacts and 8,923 parent reads in 1,440 updates. Instrumented scope means 0.1235 and 0.1215 ms respectively. Captures were 1280 × 720. Internal resolution, sustained performance and multiplayer **NOT RUN**.

A separate editor-only surface study uses a single impact event and the measured initial velocity to perturb the WhiteRun normal. No extra water query, footstep slot, foam or change to water motion. On Drift154D the projected centre diverged from the moving leaf by up to 17.965 mm after eight intervals. Fade to zero by 0.25 s leaves five nonzero samples at 24 Hz with a worst recorded discrepancy of 6.563 mm. Shader authoring, native compilation of this follow-up and visual review **NOT RUN**.

### Editor study history

At `4752d38f` the Riverbank test follows the same leaf from a rest point on a particular tree to water contact. It uses the existing water sample to roll the blade onto the stream over 0.18 seconds. The branch position omits wind deformation. Use `-ZephyrBranch` for the control and add `-ZephyrBankFall` for the new contact. Check `BranchFall.py` on the same 24 Hz walk and hold, then check the frames for actual visibility. This remained separate from Windows 153. See the downstream comparison above for the subsequent adoption.

At the Wildwood rabbit shelter the existing Den149G/H save and restore replay **PASS**. The new rabbit approach and listening poses, four-toed tracks and an alternative bark surface are editor studies. An offline replay on the recorded slope reduced planted forefoot drift from 19.78 and 5.38 mm to below 0.01 mm. The four bark levels preserve 6,764 triangles and reproduce all 648 recorded sightlines. The angular roof remains and 39 optical probes still disagree with collision. Imported animation, rendered comparison and in-game performance **NOT RUN**. The rabbit shelter is a separate arch. The fallen spruce remains unoccupied.

## Wildwood Riverbank

Windows 152 **PUBLISHED** at `3a0cd8b0`. Development Editor standalone and Windows Development **PASS**. The packaged solo journey starts with 9,030 trees and 8,702 physical trunks, including 108 new riverbank trees. The on-foot test saved 47.72 m east of arrival. A separate process restored the same world and position, all 108 tree records in order and both save files byte for byte. See 152-RiverbankSmoke and 152-RiverbankReturn. The walk down to the water and sound comparisons below were in the editor. No new multiplayer or performance result.

Windows 151 **FAIL** before landing. The launcher kept 150 until 152 passed. The first 152 restart was blocked before launch because the verifier required a fresh profile. The worker rechecked the unchanged staged manifest, creator, movement and destination visits and ran the missing restart. Future restarts require the same private two-save profile and fresh logs, including after yielding to a player.

* Creek152D/E at 30 Hz followed the same 39 on-foot stations and 11 first-person views. The first sampled playing creek voice moved from 18.97 to 31.84 m from the nearest flowing source. Water was hidden at the 18.2 m walking position and visible through a sapling at 24.9 m. Both 25 s stereo recordings include other sounds. Nine early observations had no playing counterpart in the control. This measures voice onset, not a listener threshold.
* In Creek152F the same two saves survived a fresh process unchanged. The loaded forest passed all 108 GPU comparisons again. Asset wait was 521.51 ms of wall time, assets resident, forest asset work 2.62 ms and input ready at 1295.58 ms. These are one return, not throughput or frame-time estimates.
* A standalone replay under MSVC fast floating point reproduced the 151 rejection. Recomputing the original scatter differed on 286 parents by at most 2.85e-14 m. Only the redundant XY check now allows 1e-12 m. Parent hashes, original poses, water, collision and exact roster checks remain. Fast and precise runs both produced 108 new trees, with 46 and 40 mature near the respective banks.
* After 152, Creek153A/B **PASS** in Development Editor. Both updated loops reported 1,800 Hz behind the ridge and no filter at the open bank on the approach and return. Playback again started at 18.97 → 31.84 m in the matched controls. The 25 s stereo masters include the entire game mix. The original rabbit study compiled in Development Editor. The import, coat rendering, live skin and approval remain **NOT RUN**.

Solo **F10 → Explore Verdant Valleys → Wildwood Riverbank** starts a new journey on Wildwood's terrain. Save current progress first. Photo 07 keeps its original stand. Use V for first person, take a few steps forward, turn about 90° left and walk roughly 35 m. Look back uphill across the shaded water. K saves on dry ground and L returns to the latest save.

* Banks151B/D at 24 Hz followed 37 matched foot stations with 11 paired views. The new choice added 108 trees on both banks with registered collision. All 108 transforms were checked against GPU scene data. Across 13 creek stations mean modeled shade rose from 0.3353 to 0.7794. Young bank alders and willows fell from 33 to 12. Bright near grass and sparse ground cover remain visible. Initial placement cost 44.4 vs 71.2 ms in these individual sessions. Capture and diagnostics preclude a frame-rate conclusion.
* All nine photos loaded. Banks151E reopened D in a new process, restored the same site, world and all 108 placements, and left both private saves byte-identical. Packaged checks compare the menu and return separately without editor GPU inspection.
* Storm151B is a separate Wildwood editor study. Opposite sights reached the same fallen spruce. Eleven living neighbours within four metres of its trunk matched the rendered instances and dry ground, including five mosses, five ferns and one maple seedling. This records existing growth. The log stayed dry. No new wildlife assignment, fall animation, current change or rope support is claimed.
* In F10 → Workshop, stored energy and current direction stay visible while inspecting switches. Charge151A charged to 76.82 J, braked, powered the lamp at 11.47 W and preserved the remaining charge through a wiring undo and redo. The board lasts for the visit.

## Cedar canoe in solo Windward

Windows 150 **published** at `45c49d39`. The Development Editor round trip and the Windows smoke checks both passed. The Windows smoke route does not paddle the canoe.

* Enter Windward, open **F10 → The Explorer’s Journal → Find the canoe**, then walk toward the bearing. In the original Windward start the bank is 118 m away, 7° left. Choose a path around rocks and trees. The bearing tracks the most recent ordinary landing. **E** boards beside a clear seat and steps ashore alongside a safe bank. Release the key to confirm. A new visit can have a different landing or no suitable canoe.
* Tap **Left** and **Right** for individual strokes. Allow time to switch sides. Hold **Down** while tapping either arrow to back paddle. **Up** brakes. **WASD** shifts weight. **Delete** is an emergency return. Save with **K** on dry land. The canoe belongs to the current visit. Its position does not persist in a waymark.
* River150P selected the Journal action through Slate without canoe flags. River150Q used a separate isolated 24 Hz editor process, character movement from spawn and simulated key presses. The walker approached 117.56 m. A single craft travelled 11.728 m from its berth and returned to within 1.224 m of the starting bank by the ordinary shore action. The run measured 178 current samples, 9.19 cm median draft, 26 entries and exits, and 1,067 paired hand readings. Aboard saving was refused. After stepping off and walking inland, K saved a waymark.
* The strict hand check rejected River150O. Four log pairs crossed frame prefixes with forced flushing. All 5,335 hand, grip and rail readings matched the prior River150N control in order. Q passed with normal buffering. Eleven corrupt histories were rejected. In Q, 1,782 measured hull updates averaged 0.362 ms and peaked at 1.728 ms. This excludes animation, crew fitting and rendering. Fixed-step playback gives no frame rate comparison.
* The return needs steering. Two trials stepped off across the channel and another entered the shallows and required rescue. After emergency return, holding Down used to move the walker. River150R repeated the recovery with the key held and the walker stayed in place across six grounded samples. The output was 1280 × 720. Internal rendering resolution, physical controls, sailing and multiplayer remain unverified for this trip.

## Matching a canoe hit to a fallen tree

Outside the Windows 150 request. Later Development Editor visits Storm153A/B confirmed both sightlines against the same installed spruce. Submerged contact with a canoe **NOT RUN**.

The Development Editor can identify an installed log from a direct sightline or a blocking sweep of the occupied canoe. Each report checks the forest, installation, instance and current terrain. Confluence supplies the bed and water surface at the impact. A gap between the canoe and the bank, or clearance denied for the crew, cannot stand in for a hull hit.

Use the two opposing views from [StormView.py](../Tests/Verdant/Zephyr/StormView.py) with `-WoodlandTimberContact -DriftwoodReceipt` added. Run `python -B Tests/Driftwood/TimberContact.py LOG` on a closed log. The stricter `--require-submerged` also requires a seated canoe's hit on that same spruce strictly between bed and surface. All six existing Wildwood logs are dry. The strict check should fail there. The two earlier storm sessions and the separate Windward trip each failed to establish a shared hit, as expected. [Synthetic checks](../Tests/Driftwood/TestTimberContact.py) cover stale seats, changed identities, waterline boundaries and withdrawal. The observer changes neither the current nor the tree.

## Windows 149

Published at `69a01d3e` after Windows smoke checks, including Wildwood. Windows 148 failed to compile because a stag clip check called an editor-only API. The replacement checks the clip length using the runtime API. The Windows build retains the existing herd.

* In solo, select **Survey a world** from the main menu or F10. Choose **Another landscape** or **Enter a seed** and preview the result. **Back** discards the survey. It cannot yet take you to that island. The existing valleys remain playable.
* In **F10 → Workshop**, S places the starter, W starts wiring and Enter confirms a pair of posts. C drives or brakes the crank. Use P to measure between posts. Point at a wire and use Shift with the bracket keys for thinner or thicker wire. The battery starts empty and can supply a lamp after the crank stops. The board lasts for this visit. Some edit controls still look enabled during discharge in 149.
* For the powered lift, enter **Explore Verdant Valleys → Wildwood** and stand still at the landing. Draw with 6, hold the right mouse button and aim up at the brass diamond. Hold the left button to climb, release it to brake and press S to lower. Hold W near the edge to step onto the deck.
* Detailed map and battery measurements below came from the Development Editor. The Windows Wildwood smoke run logged a 4565 K key light and 218 wildlife members in 91 groups. It did not measure a rendering speed improvement or qualify internet play.

## Wildwood in the Development Editor

**PASS for the measured interactions.** These runs used isolated Windows Development Editor sessions, fixed 24 Hz review input and 1280 × 720 output. The checks exercise private assets and options outside Windows 149. They give no frame rate, internal rendering resolution or network verdict.

* **One spruce, two winds.** At `e4eb887b` both camera rays hit the same installed spruce, which remained linked to the same surviving neighbour in Storm149D and Storm149C. The two local canopy estimates were 0.3235 and 0.4957. The sun stayed at 24° elevation and 132° yaw. During rain, the key fell from 8 to 2.24 and cloud coverage rose from −0.20 to 0.28. The captures show rain streaks giving way to pools of direct sunlight. The sky changed across the whole scene.
* **Shelter switched sides.** In two 800-frame windows per run, the crosswind component went from +6.261 to −6.261 m/s. All 556 affected particle updates were on the positive side of the trunk in the first run. All 578 in the reversal were on the negative side. These counts include repeated updates. Within one second of the rainy views, the respective observations were 24 and 0, then 24 and 24. No shelter was observed in the final second before any cleared view. Both runs logged zero extra moisture retention and zero air colour changes. Still images alone cannot show the particle trajectories. See [StormView.py](../Tests/Verdant/Zephyr/StormView.py).
* **A separate rabbit shelter.** At `4fb145bc`, Den149F installed six fallen logs and three arches on two visits. Each visit checked 378 ground contacts, 144 root edges and all three shelter assignments. A grazing rabbit had previously wandered into a pending arch, preventing installation. The trial now keeps voluntary grazing clear while placement is pending. The same resident entered arch `10167019767438754`, paused its exit on the player's return and emerged after the player withdrew. The second visit checked withdrawal. The measured approach took two hops. The [reader](../Tests/Wildlife/InstalledWalk.py) at `d53f9ab8` verifies continuity and the first hop's full travel. Angular roots look constructed and grass obscures the feeding marks.
* **After restarting.** At `f1570e78` Den149G repeated the two visits with a closer look at the feeding patch. It grew from about 26 × 26 pixels to 48 × 75 in the first view. The impressions still blend into the grass. Den149H in a new process restored the same world, tree, rabbit, arch, entrance, rear stop, ground face and sign pattern. The three test saves remained byte-identical. This verifies identity across visits and leaves the transient animal pose free to change. The same spruce and neighbour were linked again. The separate Storm149E wide views include the exposed roots. Foreground trees still obscure part of the trunk.
* **Island survey.** At `a9bc1360`, Passage149B matched 212,980 map pixels against the same seed and changed 197,974 after a reroll. In a temporary set of 15 terrain sections, a player-sized capsule passed 292 checks out and back on a 145 m route. Back discarded the trial. The character stayed in the original world.

## One fallen spruce

Post-149 source and isolated tests. No new deadwood, shelter, lighting or water interaction has been accepted for ordinary play.

The standalone editor study adds an optional `-ZephyrLeafSlide` to the two-sided StormView route, after the existing `-ZephyrTrunkAir` installation. Run the same controls with the option absent. Natural airborne leaves, seeds and needles can hit the six existing trunk capsules. Tangent travel loses 18% of speed per contact, a visual tuning choice. A particle starting inside the protected envelope retires. The study adds no births, collision bodies, water obstacles or shelter permission. Ground support remains separate.

The C++20 `Tests/Verdant/Zephyr/LeafSlide.cpp` replay passed 720 prescribed arrivals at 24, 60 and 120 Hz and checked 208,080 leaf vertices against those capsules. The later fitted trial caught the projected contacts on only one side. See [the two visits](#maple-leaves-on-the-current). Use `python -B Tests/Verdant/Zephyr/StormView.py --check LOG --leaves` to require a framed slide on each side. The camera test alone cannot identify an edge-on gap of up to 7.7 cm on the largest leaf. Inspect consecutive frames before accepting it. On the same generation, match `ZEPHYR_BARK` and `ZEPHYR_STORM` by tick and event. Count embedded starts apart from slides. Drawn counts the same particles in the draw list, framed adds the existing one-pixel camera test. No rows means no observed contact. Only a matched film can establish visible contact. Branches, the root plate, rendered bark detail and resting litter are outside this test.

The recorded Wildwood storm event `9537249463940356182` and its surviving neighbour `876186304598` resolve against the same forest. The C++ replay matched 477 reserved volumes, including 73 for this tree, and two fern records and a maple seedling by the log. Three of ten approach points overlap another maple's protected roots. The full approach failed as required. The unoccupied trunk retained all ten pieces of debris. The three rabbit shelters are separate arches.

At those ten debris positions the reconstructed canopy returned sunlight fractions from 0.073 to 0.582. Under a prescribed crosswind, eight litter probes retained moisture longer. Reversing the wind sheltered one position on the other side. With a low sun eight pollen probes changed their rounded green channel. All ten probes two metres higher were unaffected. These are model comparisons. No tree was removed from the standing canopy, and the test does not establish a visible change in sunlight or new plant growth.

Reproduce the standalone study with the archived EventV3, Live133B survey, Live133B rebuilt and Site134R directories in that order. Generate the placement includes using `Tests/Verdant/Biosphere/WalkReplay.py SCRATCH --passage`. Compile `Tests/Verdant/Relics/FirstGrowth.cpp` with MSVC C++20, assertions, precise floating point, an 8 MiB stack and the RELICS_SURVIVOR, RELICS_MAPLE_PATH and RELICS_SCAR_SECTION defines. Include the module, scratch, Landscape and Verdant roots. Run from a disposable directory with `Tests/Verdant/Relics/Build/A33` created below it. The test exports claims there and in its parent. The local captures are required.

A separate weathered maple stalled at 2 to 1 and moved 5.03 mm at 4 to 1 in the paid-line test including 75 cm of slack. Its actual bore fails the grip test. Two different proposed tributary crossings left all the water opening clear but intercepted the canoe bow by 6.71 and 4.23 cm. Only the deliberately lowered, unseated controls obstructed flow. No current Wildwood log occupies a channel, and none is reachable by a resident squirrel within its current range.

## 148 integration checks at `abb1b316`

Windows 147 is the verified checkpoint at `e2b73afe`. In solo Wildwood the lift sets up when the winch is ready and the player stands still within 30 cm of the original landing. Both editor ascent routes reached the deck. Natural powered anchors remain unavailable.

* **Geography.** Surveying a world uses a separate cancellable 2,048 m terrain with one-metre spacing. The C++ preview for the tidal outlet and glacial spur returned 50% land on the pilot chart. Two Development Editor runs of the same seed matched all 212,980 pixels in the central crop. The repeatable SurveyPassage crop from (140, 78) to (600, 541) changed 199,644 pixels against the random map. World148B exercised the seed pad and return. The survey has no travel or save operation.
* **Forest.** Banks148A and B at `d0687dc0` both admitted two alders and ten willows. All 23 matched vegetation readings on the opening walk were unchanged. Twelve hillside additions failed to close the bare slope in the final view. This walk missed the river. The private Unreal authoring run saved spruce, maple and birch materials. Independent verification was interrupted under memory pressure. No mixed stand or new animal has been accepted for play.
* **Timber.** The engineering check used eleven contacts on the same weathered maple recorded by the forest and checked all 477 occupied areas. The grip, brace and mechanical ratings are test assumptions. No log is movable in play.
* **Workshop.** Depth148A hit the expected automatic seat, coarse and fine offsets, rejected the overlapping preview and preserved the installed depth after Undo and Redo. Depth148B isolated a 1.7454 mm pointer miss. Keeping the fractional viewport coordinates brought the centre within 0.001 mm in Depth148C and both connections held. Power148A passed six leads, charge, disconnect, brake, powered lamp and history. At 16 seconds the pack held 76.818 J. After three seconds of discharge with the crank stopped, the lamp drew 11.466 W. Subsequent Undo and Redo kept 32.342 J. These were editor runs with simulated input.
* **Fallen wood tests.** With a simulated axial grip and brace the maple stalled at 2 to 1 and moved 2.63 cm at 4 to 1. The physical head does not fit. A different fallen spruce failed the full approach test because a live maple blocks the hollow. No animal was assigned.

## 147 source integration

Windows 146 was published from `4ba1e114`. See the [fourteen outcomes, controls and open checks](VERDANT-146-DELIVERY.md). Pier147J at `9b83e7ba` passed first-person ascent in standalone editor play with W released during the supported step. The original check expected a longer press. `4ad16b31` separates those sequences. Use `--hold --through` for the longer one. Bench147A compiled the combined Development Editor at 61b34c71. Pier147K passed the third-person continuous pull in standalone editor play on that revision. The hook seated on the first shot, took 64 powered updates and spent 2,402.10 J. W was released during the step and the character was grounded on deck before and after stowing. Walking back to the lift, outside Workshop E and the in-game shaft controls still require player-route checks. No performance comparison during owner play.

* **Grapple** — Third-person Pier146G still stands as a failed lift. The new source moves the steep sight towards the tool side, raises the grip before seating, keeps the wrist on the captured tool and handles loaded drum slowdown. The solver pass and force limits remain. A refused stow still processes the trigger release. Recall takes priority over a simultaneous step or wind until a supported crossing starts. Subsequent equipment edges stay blocked through the drop to the deck.
* **Verification** — The original Pier146F log still passes the first-person verifier. A synthetic simultaneous recall transcript passed and eight altered transcripts failed. For Unreal, use Tests/Equipment/ReelWalk.py with separate first-person, `--third`, `--landing`, `--recall` and `--low` sessions. Check both shoulders, hands, beam clearance, the raised endpoint before gravity takes over and the final floor. Normal landing requires grounded=1, deck=1, claimed=0. Early recall requires the original ground and no further debit.
* **Wildlife** — Tests/Wildlife/ExportStudies.py reopened the local GLBs and checked clip channels, rotation lengths and sample order. PineTransfer has four clips. PineEscape has five, matched to the recorded Fringe146C drop, bound and catch on reconstructed surfaces. BrushRabbit has four poses with a minimum 26.08 mm conservative margin on the four centred shelter paths. The 7 cm lateral stress loses that guarantee. BeaverBank retains five land clips from the [Grab3D source](https://grab3d.com/models/animals/north-american-beaver/) and adds two original water actions. The source run has a 7.30 cm rear-foot loop gap. Keep this study separate from the five-clip importer. [Source terms](https://grab3d.com/license/).
* **Water** — Shore returns discard pending droplets for the traveller and preserve airborne ones. On entry, only a measured dry bank can prime the first wet contact from the previous sole. Repeat MouthWalk at the first dry-to-wet step, during brief submersion and after a short return with another walker nearby. ProvinceCascade validates world-space wet rows, converts centres to the local terrain, and requires surface publication before one lower impact. FallContact now contains the combined fixture. On nine archived profiles, an independent calculation recovered 189 translated trajectory positions within 1e-9 m. Actual connected wet rows, sheet renderer and flow remain pending.
* **Graphics** — F10 → Settings → Graphics → Internal resolution requests Auto, 75%, 85% or Native 100%. Existing custom values survive until changed. ScaleRoute.py generated 27, 76, 36 and 16 events for cancel, native, auto and restart. Exercise them in order on one fresh, writable review profile. Confirm requested and rendered dimensions separately. No default override.

### 147 Radiance checks

**Solo cloud movement and wiring.** Through `d68d469b`, solo wind edits preserve prior cloud displacement. A five-degree turn after ten minutes moved the old model by 52.34 seconds of travel. The independent model preserves position at the edit. The [held sky comparison](returns/Radiance/Cloud.md) and 96-tick empty-board test are ready. The field harness keeps its remaining cable contacts after a disconnect and displays wire details alongside the action. **PASS** for 89 portable Radiance tests, including synthetic frame checks. **NOT RUN** for the new material readback, actual cloud and shadow motion, field interaction and extended wire capture in Unreal.

**PASS on archived data.** The 71 Python tests at be12a975 passed. In the original 146L/O Workshop views the four removed wire identities disappear at 979. Over the next twelve frames, brightness contrast at those positions differed by at most 0.74 code values between the two materials. A pale line persisted in both. Keep the experimental velocity material off. Repeat with a longer pause before Undo and inspect scene colour before post-processing. [Removed wire measurements](returns/Radiance/After.md)

The 146R/S replay at 2560 × 1600 output confirmed 1507 × 942 and 2560 × 1600 internal sizes respectively. All 1,152 sampled G/N/R/S views reported SDR. The largest adjacent change in eye gain across those runs was 0.0158 stops. That does not establish brightness stability at a specific leaf or highlight. The separate 118 forest comparison found no channels reaching 250 in six selected regions under either lighting setup. Full scene exposure, moonlight, cloud movement and physical HDR remain **NOT RUN** with the new probes.

**Next editor checks.** Run ScaleRoute in four processes on one disposable profile with -RadianceReview -RadianceScale. Keep each disk check and compare all four logs with Tests/WayfinderII/ScaleViews.py. Inspect the last-view hint separately. Use [exposure probes](returns/Radiance/Exposure.md) only on controlled views, outside timing runs. The new field wire selection and these review hooks still need a combined Unreal build.

For the pier, use -ReelEdge -TetherReview with ReelWalk.py --third --edge and again in first person. Check every frame from 1394 through 1414, then 1426. The camera verifier tests the full space from eye to near plane against all 18 pier pieces. Six portable tests passed and the old Pier146F replay still passes the ordinary route. The first free wrist pose after docking needs visual review. TestPierTransfer --shot adds the shared thrower geometry and physical line claim to the portable replay. Its beam is a test plane.

### 147 standalone C++ verification

MSVC C++20, /Od /fp:precise, assertions enabled. One translation unit per job with an idle priority class and 384 MiB aggregate memory limit. Define UNWRITTEN_FUNCTIONAL_ONLY on the drive, assembly and bar tests to skip wall clock sampling. The simulated motion uses the recorded input intervals.

* **Lift control FAIL, revised drive PASS.** The recorded Pier146G coordinates with LineDrive.h from the parent of `662dcd9f` exhausted all 48 passes on frame 1260. With the same TestPierTransfer.cpp, assembly and commands, current LineDrive.h completed that frame in five passes. The old third-person contact still misses the W handoff with 84.30 cm lateral displacement and 91.76 cm reach. First person passes. All six predicted high-grip positions in `--brace` meet the W bounds with at most 0.30 cm lateral displacement. The replay has no beam, capsule sweep or deck. Native third-person landing remains **NOT RUN**.
* **Drive and anchors PASS.** TestLineDrive covers loaded slowdown, free approach, slack, brake and receipts. TestReelAssembly passed 398 checks. GrappleTransfer checked lift, brake, lower and power accounting. TestHookSeat rejected weak stone, expired support and lost contacts.
* **Field camera PASS for geometry and focus lifetime.** SubjectWindow passed 1,920 projections including thirds, off-frame refusal and centre acquisition. In source, the 180 ms hold requires the same ready wildlife presentation even on the same island. The finder hides the subject brackets and reports focus held through a brief obstruction. Verify composition, travel, lock, manual focus and two overlapping animals in Unreal. A visibility trace cannot establish leaf-mask coverage. Offline OriginalReview checked 100 rabbit and 485 squirrel poses. Actual compressed UE clips remain unverified.
* **Forest PASS for a synthetic cell.** TrioSample placed four test rows in a negative cell. The actual emitters produced four spruce, eight maple and four birch meshes across the four detail levels. It rejected wrong material channels, stale water, mismatched pose and bad registration. No standing forest, native material or live collision result. The optional 6501 birch collar remains a separate test.
* **Water PASS for isolated state and colour.** FallEpisode rejects duplicate and corrected clocks, withdraws queued fall spray on a selection change, and preserves airborne drops and unrelated spray until world teardown. ForkBlend passed all 52 placements of the one-metre bar with the same packed colour, all 969 unchanged compositions and 9,792 square-metre transfers. The largest channel change on a single transfer fell from 72 codes to six. The preview uses the same signed triangle sections as the survey.

ProvinceBar with PROVINCE_FORK_INK passed on all three generated BAR2 terrains. The check uses the chart, clipped sections, catchment routing and both preview painters. Counts below are at design stage. The supplied discharge is a test input. No actual depth, bank safety or live current is inferred.

| Terrain digest | Branch length | Paired stations | Consecutive dry sections | Changed / selected pixels |
| --- | ---: | ---: | ---: | ---: |
| `870d4bb3a902188a` | 98.016 m | 28 | 13 | 19 / 23 |
| `fe7ee5248b8f4656` | 83.733 m | 26 | 13 | 20 / 21 |
| `caa1b79c661b6d96` | 97.580 m | 29 | 15 | 17 / 24 |

All 83 paired rows descend within each branch. The two axes agree at the fork and rejoin and separate at every interior row. Both branch directions occur. Outside the selected region every map byte matched the original. Test the same terrain next with the registered water surface before relying on the preview for gameplay.

## Windows 146 development · Radiance, Tether and the Workshop

**Windows 145 stays the published reference until a new packaged smoke pass.** These results are from the UE 5.9 Development Editor and separate console tests. No multiplayer or owner acceptance is inferred.

### What changed in the player paths

* The Workshop now supports right mouse drag to orbit, middle mouse drag to pan, wheel zoom over the board and Home to reset. Hold right mouse while scrolling to zoom during tool adjustments. Pick Belt with R, choose compatible wheels and confirm Fit. Choose an occupied wheel and Cut to remove its belt. Deleting a connected wheel takes the belt and leads with it. U restores the assembly.
* Workshop146B passed belt removal, Undo/Redo, cancellation and refit with the lamp drawing 1.3196 W. Workshop146C passed the end-on shaft test after the original shaft failed to draw at 720p. It accepted click placement of the flywheel and drag placement of the crank, with five connected readings, orbit, zoom and reset.
* The default walking and bench motion blur amount is zero. Explicit values survive, and reduced motion takes precedence. Photography and optical blends remain separate. The unpacked cape now relieves collapsing folds before the final constraint. The dry turn test dropped from 58.15 to 17.02 cm peak displacement at the right hem in the reproduced direction. The opposite direction reached 21.83 cm. This is a solver measurement.
* The solo grapple can use a rated training beam at the Wildwood landing. Switch to first person with **V** if necessary and draw with **6** before leaving the arrival point. Stand still, look up and hold right mouse. Fire with left mouse, release it after the catch, then press again and hold to wind. Release to brake, hold **S** to lower and press **W** near the lip to step onto the deck. **7** recalls the hook and **6** stows. Exposed rock catches remain light holds. Other surfaces do not confer lift capacity.
* Pier146E at `7a42f071` passed the first-person field hoist route at 24 Hz. The test draws the tool at the start and steers the view with recorded commands. It measured 81.69 cm after braking, 52.25 after lowering and 186.15 after rewinding. The character landed on the deck and remained grounded after stowing. Metered consumption was 2,805.99 J. Pier146D had succeeded in stepping but failed the early hold check. E waits a full second before measuring the same eight-frame hold. First-person sleeve obstruction at steep aim was visible.

### Motion evidence

Radiance146G at `1238ca6c` captured all 288 frames of RQ01 at 1280 × 720, TSR, measured blur zero, sprint +760 cm/s, reverse −760 cm/s, then stop. Across three hem samples 365 moving, depth-matched vectors followed rigid movement more closely than the submitted cloth. Right hem median full-motion error was 7.32 pixels on 132 moving samples. Other pixels were excluded for missing depth correspondence or discontinuities. Diagnostics do not measure gameplay performance.

The cape and cable materials duplicate the original authored surfaces with a previous-frame displacement input. Wool146A and Cord146A authored both in UE with the originals intact. Radiance146H split the material argument. Radiance146I preserved the argument but selected the original at pawn startup. Both are negative results for activation. J bound the right material, but all 864 submitted triangle checks reset. The editor's all-level completeness check remained false while the active platform already had a drawable shader. K loaded the wire material without binding any lead. N and O now log the active resource, pending work and errors.

* **PASS RQ01 deformation, Development Editor** at `7e05f0ab`. N matched all 864 prior triangle submissions. 370/371 moving depth-qualified samples favored deformation over rigid motion, versus 0/365 in G. Right hem median / p95 full-motion error dropped from 7.324 / 25.023 to 0.113 / 0.470 primary pixels (132 / 131 samples). Many samples failed depth checks. The 288 frames cover crosswind, sprint, reversal and stop. Compare the trim through 1095–1098 and 1140–1143. The brief crease near the boot at 1095 remains. Gusts and folds differ, so direct pixel subtraction is misleading.
* At 2560 × 1600 output, R measured 1507 × 942 primary on 288/288 frames. S forced 100 percent for a diagnostic only, verifying 2560 × 1600 primary on all 288. Each gave 382/383 vectors closer to the cloth. This was offscreen SDR. No monitor or HDR judgment.
* P/Q capture-free runs requested 2560 × 1600 at default scaling. CSV input anchors matched. Frames 958–1245 median / p95 frame ms 18.99 / 22.49 → 18.88 / 22.80, GPU median 18.16 → 17.98 ms. WandererDisplay median / p95 0.272 / 0.438 → 0.352 / 0.522 ms, p99 0.876 → 4.429. One pair, separate from R/S. No speedup claim or measured internal size in P/Q.
* Local standalone Windows Development now requests the cape material by default, with original wool retained on missing cooked resources or `-StockCapeMotion`. The camera, dyed instance, hats and remote meshes retain their existing ownership. Check CAPE_VELOCITY admission and 2139 vertices in a package. Editor testing still requires private flags.
* **PASS RQ03 wire identity** on `dbc7a1a9` in M/L. Both runs exited clean with 368 consecutive frames, zero final blur and 38 layout records each. All three unaffected blue wires stayed seated across switch deletion and Undo. Peak displacement over nine frames fell 36.195 → 0.031 px and 35.328 → 0.048 px respectively, with 60/60 depth matches per arm. The old trailing blue arcs are visible at frame 982. Remnants of removed components still show through frame 990. Promoted to the ordinary bench in `7e05f0ab`. With editor review enabled use `-RadianceContinuity` to see the new behavior. Field machinery stays separate.
* O compared lead deformation with L. Only six moving depth-qualified samples after Undo, five successful and one zero input at frame 992. Keep this material editor-only.
* Pier146F repeated E's lift heights, energy and landing. The new support grip clears the centre through aim and catch at 87.19 degrees. The loose line is faint and the right sleeve remains large at the edge. The regular first-person grip now uses the brace. The beam instruction only appears while ready under the beam.
* **FAIL third-person lift.** Clarity146P built the Development Editor at `f8d61deb`. Pier146G caught the beam at a lateral offset of 59.51 cm. It released during the climb at frame 1260, feet 59.28 cm above the start, after 851.30 J. No successful third-person landing. Use first person until resolved. Core replaced two deprecated movement-base calls with the identical component cast from UE 5.9 after this build.

### World work

* Three BuildFalls terrain tests passed on 204, 232 and 17437 with nine drops and six measured junctions. The supply fixture conserved 14.726112, 14.879628 and 15.458016 m³/s at the three outlets. These are design flows. No new live water, collision, preview or saved geography is established by the test.
* The first Wildwood comparison added 852 shoots, including 790 beyond 100 m and zero in the measured approach areas. It preserved earlier planting signatures but failed the near-view goal. Keep that negative result when comparing the next planting pass.

* Fringe146C at `7e05f0ab` completed 397 groups, 896 shoots including 790 remote. Counts within the two approach shoulders rose from 0/0 to 27/10. Compare frames 6, 7 and 14 against B. Saplings fill a few gaps. Bright repeating crowns and the exposed right wall remain dominant. A single pass measured 389.771 ms worker and 3.942 ms game thread across seven frames, peak 1.497 ms. Different load prevents a cost comparison.
* **PASS trunk escape in Wildwood.** `python -B Tests/Wildlife/Crossing.py Fringe146C.log --escape` verified three sampled alarm, descending and running events on two residents. Peak displacement along the initial escape direction was 221.1, 342.7 and 413.7 cm. One squirrel returned to the same tree. The player was still approaching. The captures do not cover the entire drop. No conclusion about other valleys or updated animal models.

## Player request audit after Windows 145

The [14 requested outcomes](VERDANT-145-DELIVERY.md) distinguish published changes from the work still in trials. The real stag derivative passed a local rig and animation check. Squirrel escape passed the portable Excursion146A fixture. Both still require in-world verification.

## Radiance R1 · after the Windows 145 snapshot

**Integrated in local source** through `febce598`. One [assigned lead](23-INTEGRATION.md) returned the [measurement code and offline comparison](returns/Radiance/R1.md). The walking camera supplies 0.12 blur by default. The Workshop uses a separate camera outside the old preference check. The submitted cape and cable meshes lack a demonstrated previous local shape in the ordinary rendering path. The visible contribution of each factor is unresolved.

**Control and candidate.** Use the same Development Editor revision. Only the candidate gets `-RadianceClarity`. The trial requests zero default blur on the walker and the owner's active Workshop lens, respects explicit percentages and suppresses blur under reduced motion without rewriting preferences. The optical view, cached lens transition and quick photograph retain their prior treatment. No AA, resolution, exposure, wire width, simulation, save or operating system changes.

**PASS offline.** Eight motion decoder tests and three wire coverage tests. Synthetic route checks rejected 20 invalid inputs and the old Workshop144E sequence. Five paired settings fixtures accepted and seven invalid comparisons refused. Identity's existing card input fingerprint also passed. The fitting room now consumes optional cached portraits when available, with existing swatches and garment marks while absent. No new portrait art has been authored in this step.

**Development Editor, 1280 × 720.** Radiance146A/B recorded 368 consecutive Workshop frames per run with the default blur at 0.50 and 0.00. After Undo, all 139 depth-matched moving lead samples above the half-pixel threshold lacked an object velocity in each run. In Wildwood, C/D recorded 288 frames each at 0.12 and 0.00 blur. Where depth and motion qualified, the encoded hem motion was closer to rigid movement than to the full deformation in 346 of 346 and 374 of 374 samples. Many other samples failed depth checks. The two cloth trajectories differed. These results leave the visual contribution of blur unresolved.

**Preliminary Workshop comparison at `7c46db6b`.** E kept all three surviving wire simulations through deletion and Undo. F used the original array order. Across the first nine frames, peak projected displacement of those leads fell from 36.2 to 0.03 pixels on deletion and 35.3 to 0.05 on Undo. The connecting arcs stayed clearer in E. Faint trails on removed wires and smearing on the lamps remained. The F lease reported contention with the player, so repeat under an exclusive lease before acceptance. No timing credit. The continuity trial remains editor-only.

**Still open.** Repeat the comparison, test RQ02 and 2560 × 1600, check actual previous-shape motion and measure clean costs separately with readbacks and screenshots disabled. No Radiance changes shipped in Windows 145.

## Windows 145 published · Windward, live fitting and field systems

**Availability.** Windows 144 failed its Ridge gallery check. The travel command cancelled unfinished image requests. The launcher still pointed to 143 when 145 was prepared. Core lengthened the automated gallery interval by five seconds, retaining the nine-image requirement and normal player cancellation. The worker published Windows 145 from `a35f24b7` after the nine journey checks and the ordinary Wardrobe check. Both the launcher and verified record select that revision.

**Source implemented and integrated.** Both 143 and 144 lacked Identity/CreatorFitting.h. The conditional build silently lost the replacement. Core applied the nine-file handoff once on ea270b29. At 5a9ae690 the ordinary menu requires Identity. Only LegacyWardrobe, IdentityReview and BookRoute explicitly open the diagnostic interface. The home screen, showcase and unready sessions omit the row. Camera, profile and pending-state failures now refuse entry with feedback. At 933f621b Core also enforces dependencies for construction, field devices, board, refit, wildlife and field camera access. The separate optional Journey map reader is absent. No new survey map is claimed.

**Compiled.** Camp145C passed UE 5.9 Development Editor at 933f621b. Line145F includes the portable creator, focus, inspection, cape, support and device fixtures. Existing option codes and wardrobe format remain in use.

**Functional verification.** Tailor145E–J used standalone editor game sessions and disposable profiles. The editor enabled Free Gaze and Field Camera to match Windows defaults. No creator acceptance session used a legacy selector. F10 via PlayerInput and injected Slate key, pad and pointer events reached SFitting. E exercised dirty discard, cancellation and return. F tried Rowan, changed eyes, undid, changed clothes, saved Cedar and applied. G restarted the same profile and found the saved look and named outfit. J reloaded the level during an uncommitted change, returned to gameplay, reopened a clean fitting and left no wardrobe file. The separate screenshot-free I run recorded 1.624 ms of widget setup. Peak frame time in the nine-frame opening window was 17.54 ms. These figures exclude physical input latency and do not predict other hardware.

**Packaged Wardrobe check passed.** The gate at b6527469 requires the matching Development build, ten captures, the native menu and fitting markers, panel and discard transitions and restored focus. It rejects all three diagnostic routes. The editor log passed the checker and eleven negative controls were rejected.

**Visual review in progress.** Core reviewed actual gameplay at 1280×720 and 2560×1600 including high contrast and 130% scale. The pause view now includes a location, contours, native signs and a separate Resume action. The right-side character has adjustable fill, continuous inspection and automatic frames. The 22-second Tailor145F capture follows one uninterrupted sequence, every other simulated frame at 24 Hz, silent. A lower hint can be cropped until scrolled. Bright hair, field shadows, generic marks for some styles and limited facial geometry need work. Original concept images unavailable during review. Asset-derived portraits, wider facial and body variation, shade and obstruction trials, physical controller, HDR and peer checks are outstanding. **Owner visual acceptance pending.**

**Other systems.** Workshop145A passed the direct handle route at 933f621b including drag, cancel, movement, lead length, undo, redo, crank, brake, restart and returning from refit. The lamp reached 3.92 W before braking. Homestead and field machinery compiled with the same revision. Tailor145H selected Build but remained in the viewport without a visible catalogue. Placement, furnished saves, field devices, cape motion, slope seating and wading still need live qualification. E interacts and G opens gestures. The grapple remains a separate unpowered field preview.

**Fresh terrain only.** Line146B/C on 283f8f2c used the 2048 m grid with one-metre triangles, empty external claims and district revision 2. All three layouts had distinct terrain digests and all 16 families. 232 and 17437 passed. 204 failed the marsh check because area and span did not qualify together. The survey finished with 29,936, 28,149 and 34,397 potential trees respectively in 204, 232 and 17437. These are offline proposals. No new world selection, terrain replacement or change to existing saves.

## Windows 144 candidate · Workshop wiring

- Core integrated only the 15 runtime and test files from Bench 329fbff9 at ed0f86d3. All 15 matched the source commit. Existing Ingenuity drive, solo authority and Tether inventory stay in place. Wire exits bend at the fittings and the free span hangs under gravity. A terminal may branch up to the existing board budget of 24 wires. Duplicate connections remain invalid.
- Try **W**, select two highlighted posts, then **Enter**. The next connection can start immediately. With no endpoint pending, aim at a device, press **Delete**, then **U**. The complete wiring should return in one action. At rest **F** also opens the grapple bench between leads.
- Core added an exact before/after wire comparison, a three-lamp route with seven leads, synthetic pointer events through the widget, and an oblique view. Run Tests/Ingenuity/Workshop.py with the default route, --handle, and --branches --handle. Check the powered lamps, brake and restart, then walk into the loose lines. Run Tests/Equipment/Refit.py separately. Automated input does not establish physical mouse or controller behavior.
- **PASS** UE 5.9 standalone editor, Bench144A at 3a186a77. Workshop144A (--handle) reached 45.84 rpm and 3.92 W, stopped under braking, then powered back up. Workshop144B passed the default route. Both deleted the switch immediately after wiring and restored it and the same leads with one undo. Player contact displaced the lines and they swung back.
- **PASS** Workshop144D (--fan) connected 24 leads to one post through projected pointer events in the real widget. Delete and U removed and restored all 24 wire identities on this unpowered board. Leads overlap near the hub and the side panel covers part of the lower fan. A faint outline can linger briefly after deletion.
- **FAIL then PASS** Workshop144C showed the seven-lead assembly from the side. Three parallel lamps tripped the stock 6 A protection. The initial test incorrectly expected light. With the corrected route at 4b8ef94e and unchanged runtime, Workshop144E (--branches --handle) reproduced the trip, braked and removed one lamp. Two lamps drew 7.46 W combined, went dark on braking and restarted at 4.76 W. Opening refit and returning preserved the wiring.
- **PASS** Fitting144A (--field) reproduced the stock stall and 0.50 m pull with replacement gears at 2,100 N. Revision 8 and 10,642.44 J survived saving, loading and travel to Wildwood. Both perspectives fired and recovered. The seated line is hard to see. Ground clearance remains inconclusive. Line144A passed five Workshop checks and Line143F passed eleven line and refit checks, including matched grounded lift at 24, 30, 60 and 120 Hz.
- **NOT RUN** Windows 144 gameplay, physical mouse and gamepad handling, sustained performance and multiplayer. The board is solo and session-only. Powered field climbing remains private.

## Windows 143 published · grapple refit

Windows 143 at 4c4534ed passed destination smoke. The refit results below came from standalone editor runs.

- **PASS** Fitting143D, 13199189, Tests/Equipment/Refit.py --field. On a fresh solo Windward board the installed 30/60 gears stalled against 2,100 N. With 18/72 the carriage pulled 0.50 m using 1,357.56228 J. Changing the drum and cord separately, returning them and restoring stock gears reproduced the stall. The last exchange reinstated 18/72.
- **PASS** The raw waymark matched all nine part records and the full device before reconciliation. K and L, reopen, valley travel, then draw in Wildwood retained device, revision 8, 4:1 reduction, 24 m reach, 1 mm line and 10,642.43772 J. Each perspective missed and recalled, caught the approved rock, looked away, released and recovered. The editor driver selected the shot station and used real controls. Fitting143B and C had used the wrong saved-menu selection. The paused arrival can show the prior workshop until play resumes.
- **PASS** Line143E at 8b09eb62, eleven MSVC checks including bookkeeping, obsolete offers, ownership, line view, fitted shot, field drive, handoff and UI assertions. First refit uses Ingenuity components and the shared line. PR 87 governance incorporated. The experimental bench ancestry is excluded.
- **NOT RUN** Windows refit route, physical mouse picking, controller, legacy-save migration in a running game, peer replication and sustained cost. Exchanges are solo only. Tether.cmd selects the field preview. Powered ascent is restricted to editor trials.

## 142 candidate · standalone Development Editor

- **PASS** Bench142B at 663bd40f. After three connections, the exposed wooden grip started the drive. With the switch closed it showed 45.85 rpm and 3.89 W. Braking on the moving grip gave zero and restored editing. C restarted it at 39 rpm and 2.81 W. Walking displaced all three cables and each recovered. Bench142A had targeted the overlapping hub and failed. Use the outer grip.
- **PASS** Wildwood, High Corrie and Ridge placed 33, 34 and 32 riparian trees on both banks in Hook142B, Corrie142A and Ridge142A at c1753356. The latter two used fixed views. A gap to the mature forest remains. No change to steep-slope eligibility.
- **PASS** Hook142B on the new Wildwood rock lip, local metres (65.400,62.508,31.431), from (59.893,62.480,29.234). Both perspectives missed, recalled, caught, turned and released. Each catch had 75 cm of slack. No change to support admission. Third person still obscures the tool with a raised shoulder. First person shows the line most clearly.
- **Measured** LineRest142A and LineDraw142A at 663bd40f. GrappleWalk.py --rest and --draw, no shots captured, identical ledge and view commands, 1280×720, fixed simulation at 24 Hz. 490 frames starting 40 after HookStart. Stowed to active frame time median 11.18 to 11.57 ms, p95 12.95 to 13.79 ms, maximum 26.26 to 29.96 ms. GPU p95 12.07 to 12.19 ms. A single editor pair includes input and pose changes. No isolated attribution or sustained package claim.
- **PASS portable only** Line142C hand control and drive transfer with a simulated 80 kg load. Lift 102.04 cm, braking held height, payout 29.17 cm. **NOT RUN** Live T02 movement, landing and recovery, multiplayer and Windows 142 gameplay. Launching the optional T01 preview does not enable traction.

## Project Tether • initial editor result

PR 86 was merged and reconciled with the game changes. Windows 141 remains the ordinary release. No Tether package has been promoted.

- **PASS** Line142B corrected TestShot on 3a0d6f17. Grapple142B built for Development Editor. Hook142A entered Wildwood in standalone and drew, fired, changed view and stowed. The first-person range miss returned. Wildwood also completed the new bank population with 8 alders and 25 willows across both sides.
- **FAIL** Both ledge shots glanced and returned. Third-person range flight lost the span. The first-person grip appeared empty and the third-person launcher was obscured. Two independent reviews of this same run confirmed the limitations. The original tri-centre bedrock value of .363 overestimated the hit locations. Reconstructing the field from the archived faces and adjacent scatter samples suggests .229 and .231, below .25. The precise live refusal is still unknown. No changes to support thresholds.
- **NOT RUN** The corrected route and arm alignment, camera recovery, matched cost and the two other bank populations need fresh editor checks. Run CheckLine.ps1 with a new receipt and -DriveOnly for TestHandControl and GrappleTransfer. The new movement adapter has no gameplay activation. Ingenuity reported 1.02041466 m in one second against an 80 kg fixture on its independent drive branch. No player lift is established by that result.

## Windows 141 published • Tether integration underway

The verified Windows pointer is 141 at d35e4dd1. Play.cmd opens the combined solo Workshop, redesigned field book, photo gallery and woodland presentation. Packaged checks passed for all nine trips. The lamp wiring and cable walk below were exercised in editor standalone. They need a separate packaged interaction check. The new grapple and the riverbank change after 141 are absent from this package.

[Project Tether](23-INTEGRATION.md) entered Core at 933e8a7a. Local Line142A on 163499fb ran the original Strand, SpanBudget, Tackle and Reeving checks plus the Windward workshop, shared line and shelf profile. PASS including 166.921702 N single and 99.886657 N doubled, 1.20 m paid, 29.3859 cm sag and settled wake/recall tests. TestShot compilation failed on two test-only name collisions. Test correction 66996931 leaves mechanics unchanged. The original console transcript ties the run to 163499fb. Its revision file failed to write due to an inherited Git environment variable, corrected in the runner. No lift or energy supply for T02 is enabled.

Development Editor build Batch141E and standalone Bench141E at b3e56a2d passed in Windward at 1280 × 720. The new in-game F10 layout separates Journeys and Field Kit. This revision replaces the generic Valleys list with nine photos from the matching Windows 140 gameplay visits (frame 10 of each saved sequence). They are packaged game content, independent of the personal album. Every photo loaded, Cancel stayed selected, and Enter returned to the field menu. A missing photo leaves the destination usable. The Windows smoke test now requires all nine views on each route. Other settings and submenus keep their existing designs.

The first trial lost the Workshop while Slate was taking focus. The editor now accepts no interaction until that handoff completes. The next visual check caught invisible canvas type. All four label paths now supply a font. In Bench141E the test opened the real field book, navigated to Workshop and used projected reticle positions, Slate button events and live previews to fit the starter drive, place the switch and lamp, connect three leads, crank and toggle. The lamp lit with 11 parts fitted. First recorded output was 1.3066 W with 13.1783 J mechanical input. The character then left the board and walked through the rack. Recorded tip displacements peaked at 94.55, 174.39 and 218.29 cm, with 51.35, 80.77 and 103.56 cm of recovery at the respective checks. These are transient displacements, not settled positions. The rack is separate from the three electrical leads on the board.

Tests/Ingenuity/Workshop.py emits the private WorkshopReview route and checks a completed log. Seven invalid fixtures failed. Physical mouse and gamepad ergonomics, sustained cost, co-op and Windows Workshop behavior remain unverified. The Workshop is solo, session-only and requires dry clear ground. A return to the current bench requires standing in front of it.

## Deepwood · Wildwood after 140

Local source 95f6601a makes existing Wildwood fern, sedge and grass heights respond to shade, moisture and community in the standard solo game. It retains the original horizontal scales, plant locations and collision. The listener uses the same existing shade and regional reading to soften ground wind and distant surf. Shore wash, nearby creek and foot contacts keep their own inputs. The change requires no new save format.

At ea93dc9c the alternative spruce display is still a comparison. It requires all three models across the ordinary and hillside groups. A recorded control from Scamper140E passed the original dense check. A simulated full replacement passed the separate comparison check and all six single-group reversions failed. The route reader passed 17 positive and 120 negative fixtures including a 30 cm eye offset while turning. These are reader checks only.

Use V15PrimaryNorthReverse and V15PrimaryNorth, separately V15HoldoutReverse and V15Holdout. The original direct route failed on boulder 1010 before walking. Keep the two distinct routes and all capsule checks. In a first-person visual pass pair WoodlandWalkShots with DeepwoodWalk. Check the forward view, overhead, both sides and the way back at each stop. Compare WoodlandReliefControl and WoodlandSoundControl against the ordinary path, then isolate WoodlandCompetition. Check Native.py with --panorama and --timber 0 for control or --timber 1 for ordinary. Omit visual flags for timing. DeepNorth141A registered all six alternate spruce groups but stopped before walking on boulder 952. Keep this display and the experimental bank and steep terrain changes out of the ordinary package. Full walks, canopy improvement and owner review remain open.

Spread141B (b3e56a2d) passed the ordinary Wildwood editor menu, walk, save, new island and previous waymark path. Both Wildwood visits retained digest 845b1ddb, 8,922 trees, 8,594 bodies and identical 2f28620e5b94821d placement IDs. Both submitted 2,134 colony readings with none missing, 812 shorter and 3,718 taller instances. The first attempt Spread141A lacked reach verification and detailed floor logging. Spread141B enabled both and passed Tests/Verdant/Cove.py --book Wildwood. These are separate from packaged verification.

## Windows 140 published · 336b4fa9

The Windows worker verified and published the solo package on 19 December. The managed launcher and the verified and published receipts agree. All nine destination checks passed. The first-person comparison used the same 278 floor readings per destination in 139 and 140. Each row covers 114 moving frames outside the screenshot windows at 1280 × 720.

| Valley | Frame p95 ms 139 → 140 | GPU p95 ms 139 → 140 | Frames over 16.67 ms in 140 | Input → last landscape layer, seconds after request |
|---|---:|---:|---:|---:|
| Wildwood | 46.25 → 16.60 | 12.25 → 12.27 | 4 | 2.84 → 5.76 |
| High Corrie | 19.25 → 13.04 | 11.78 → 12.35 | 0 | 2.20 → 5.02 |
| Wildwood Ridge | 21.98 → 12.34 | 10.69 → 11.65 | 0 | 2.12 → 4.82 |

Host load differed. No sustainable speedup inferred. GPU time increased slightly on each route. Wildwood frame 10 retains a long view of deer, open sky and a pale hillside. Late vegetation remains possible after input. The earlier startled squirrel encounter was in standalone. No player acceptance or multiplayer result is implied.

## Windows 140 dispatch and follow-up experiments

The worker accepted request 140 at 336b4fa9. Build 139 was the latest published Windows version at dispatch.

Subsequent local changes are outside that package. In the editor comparison, V15Stand weights forest and upland communities independently using eight samples at 8 m. Compare both directions with identical weather, relief, regional plants, deposits and sound settings. The standard generation path remains unchanged. CheckNative passed 12 valid and 106 invalid synthetic cases. Banks.py generates eight observation points per destination including the two views along the river from the same bend. Its reader passed three positive control fixtures and rejected 15 incomplete or mismatched cases. The wildlife audit counts new trip plans, floor probes and collision sweeps per sensing tick, with no new movement cap. Combined Unreal build, rendered comparisons, two-way walks and profiling for these follow-ups remain NOT RUN.


## Between the birches · 19 December 2026

**Windows 139 PASS** at f8a5b6a2. Fuller young birch and beech, stronger gust response and background preparation for returns. The nine travel checks passed. The Wildwood walk still had a 159 ms frame. No general performance improvement claimed.

**Next candidate, standalone PASS for the Wildwood encounter.** The Development Editor game at c005c0df used the normal fresh solo menu at 24 Hz. In Scamper140E five squirrels changed trees ten times with 53 ground bounds. Resident 3364502891 reacted to a running observer on the ground at 20.292 s, reached tree 4044 from 4000 at 21.292 s and climbed to a 106 cm grip. Frames 07, 10 and 15 show the ground approach, leap and climb. Reproduce with Tests/Verdant/Excursions.py --follow and verify with Tests/Wildlife/Crossing.py LOG --key 3364502891 --flight --rise. No wildlife commands. Multiplayer and packaged encounters NOT RUN.

Wayfinder II keeps all nine destinations. Settings shows the running version under Developer. Wildwood bound all three new leaf materials and the warm fair-weather light at 4565 K. The airborne simulation uses local light and wind. Sustained visibility and cost still need comparison.

**Experimental only.** Spring140C placed 8 alders and 25 willows on both banks. The wide adult gap and bare slopes remain visible. The first reverse biome walk failed its collision check at a boulder before setup. The new northern detour retains all five stops and requires independent verification. No existing world was regenerated.

## Enclosure and return readiness · 19 December 2026

**Windows 138 remains the verified baseline for this comparison.** Core integrated [the field guides](54-VERDANT-II.md) and retained the [progress report](VERDANT-PROGRESS.md). Build 139 was in packaging when the owner launched 138. The player has priority. Core's later changes below are local candidates, outside both packages.

**Why preparation alone was misleading.** In the Wildwood standalone Grove139A return, the B command preceded placement by 837 ms. Young trees finished at 5,559 ms, forward input began at 5,924 ms and the landscape finished at 6,409 ms. The ground work therefore continued for 485 ms after input. This is a scripted observation. It measures registration, without establishing when pixels appeared. Cold entry and return differ. The final layer in the three Windows 138 walks was the nursery, while in both Grove139A visits it was the landscape.

**Implementation.** Local changes after the guide merge record the first grounded input opportunity with the menu dismissed and pawn camera restored. Small first and final floor submissions can share a slice in the ordinary mixed solo forest. Large groups and scarp preparation remain separate. Compare with `-WoodlandSerialFloor` in an isolated editor run. The slope pass keeps bounded copies of previously computed candidates and retains the original overflow path. Verify ordered identities, full layer counts and frame tails. The readiness reader passed all three Windows 138 walks and both Grove139A visits with the original logs. Use `Tests/Verdant/Readiness.py --controls --return-trip` on new paired logs. **New UE build, speedup and presentation NOT RUN.**

**Atmosphere.** The Zephyr integration includes source-driven particles and stream response. Flower and footfall hooks are private editor trials. Use `Tests/Verdant/Zephyr/Hold.py` for matched movements. Duration and weather checks cover 78 capture and timing script pairs. A cost comparison requires matching cameras and materials, no shots, zero submissions with `-ZephyrOff` and positive submissions in the enabled hold. Neither submissions nor projected points demonstrate visible motion. Film, listening and GPU cost remain unverified. Keep physical windthrow tests separate from habitat use.

## Windows 138 published · 19 December 2026

**PASS** at `ac9483e0eeb28cd6070bc0c3c4956f5c2926b2f8`. The Windows Development worker built the editor and game, cooked, staged, launched Windward, then exercised all nine solo destinations using separate profiles. The verified and published records, slot receipt and launcher target agreed. Build 139 entered packaging. Earlier queue notices below describe their original checkpoints.

**What you will notice in the game.** Choose a fresh solo forest from **F10 → Explore Verdant Valleys**. Walk off the trail, use **V** to change perspective, look up and tap **Y** to strengthen and ease the wind. Mature spruce, maple and birch have stronger, layered motion. Walk through brush and listen for the dry crunch. Existing older saves retain their original stand.

| Windows forest | Trees | Taller saplings | Small trees | Frame p95 131 → 138 | GPU p95 131 → 138 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Wildwood | 8,922 | 262 | 3,667 | 12.52 → 20.05 ms | 11.67 → 13.63 ms |
| High Corrie | 6,423 | 221 | 2,791 | 13.24 → 23.80 ms | 12.17 → 13.83 ms |
| Wildwood Ridge | 8,094 | 276 | 2,570 | 12.49 → 17.92 ms | 11.09 → 10.80 ms |

All 278 ground samples matched per destination. All three walks loaded the eleven mature wind groups and finished both young tree layers before walking. The muted Windows runs verified clip loading. Listening, wind comparisons and saved returns were separate editor tests. Return timing varies. Some paths still look similar and views remain open beneath the crowns. No player-ready fallen log crossings or burrows.

ForestWalk sampled 114 moving frames per walk at 1280 × 720 outside screenshot windows. Frame times increased in all three single runs, with the largest difference in High Corrie. These measurements cannot isolate the cause or verify sustained 60 FPS at 2560 × 1600. Multiplayer and owner acceptance remain open. [Review all twelve Verdant priorities](VERDANT-PROGRESS.md).

## Young woodland and high wind · 19 December 2026

**Windows 138 resumed, 139 queued.** The owner authorized removing the player data inside 128. Core verified the inactive slot, removed its two local Saved trees and restarted the sole worker. It retired 128 and admitted 138 with three older packages. Keep using Play.cmd for the latest verified package. Earlier references to the 128 hold below describe the original queue state.

**What you will notice in the game.** In a solo mixed valley, press V and walk among the small trees beyond the trail. Young yellow birch and American beech carry fuller foliage down the stem. Tap Y to see taller young trees bend across the wind, then tap Y again to ease it. Short plants keep their existing motion. Locations, collisions and old forest versions are unchanged.

**Visual comparison.** At 91bf4573, Trees139A and Trees139B compared the previous four models against four alternatives at 12 matched standing views across Wildwood, High Corrie and Wildwood Ridge. Each had two 1280 × 720 captures. Brushwood.py checked camera, plant rank, species count and population. The fir against open sky filled more space. Close fir in Wildwood 08 and pine in 10 exposed solid, sawtooth branches. Only the deciduous pair advanced to f8a5b6a2. In four 40-frame holds per valley, median GPU time in ms went 11.36 → 11.61, 11.47 → 12.07 and 11.86 → 12.14. These are single editor runs of the complete trial. They cannot establish the cost of the selected pair.

**Wind comparison.** Gust139A and Gust139B held the same experimental fir and camera. Across 18 observations per phase the horizontal range of the upper foliage centroid changed from 23.08 to 23.07 pixels at 6.3 m/s, 35.41 to 52.27 at 13.3 m/s and 23.22 to 23.19 after release. The ordinary fir retains its original model and shares the stronger wind material. Its motion has not been measured separately.

**Ordinary Wildwood PASS.** Grove139A at f8a5b6a2 verified both visits including save and return, 262 saplings, 3,667 smaller trees, the two new models and wind material. The worker proposed 2,494 sites in deterministic order. The game thread still checks ground, water, spacing and permission before placing each sapling. On return the sapling pass used 3.15 ms over five ticks, versus 201.72 ms over 103 in Grove138A. Worker preparation took 313 ms. Young trees finished 19 frames before W, but overall landscape readiness came 41 frames after W. This does not establish a shorter total load. The combined High Corrie and Ridge return runs deferred for packaging. Rapid cancellation during preparation, multiplayer, packaged 139 and owner visual review remain open.

## Wind in the canopy · 19 December 2026

**Standalone Unreal 5.9 PASS for movement and return. Young tree timing varied. Windows 138 deferred.** At a2a8fafc the ordinary mixed solo forest uses new spruce, maple and birch materials for 11 mature tree groups. Upper branches roll with the common wind. Small shoots bend and recover at a different phase. BoughSway is editable in the three new native masters. The wind that drives the sea, ground cover and wildlife stays unchanged. A missing material or shader falls back to the previous set. The four young tree species still use their original wind response.

Bough138A used -WoodlandBoughControl and Bough138B used the new materials. Both faced straight up from the same Wildwood stand with an 83° field of view. Tests/Verdant/Boughs.py checked 13 original 1280 × 720 captures per phase per run, 0.375 simulation seconds apart. The table reports the mean percentage of each crop switching between sky and foliage across adjacent captures, previous → new.

| Wind | Broadleaf tips | Spruce fringe |
| --- | ---: | ---: |
| Normal, 6.3 m/s | 3.09 → 3.99 | 12.62 → 15.12 |
| Gust, 13.3 m/s | 5.05 → 6.57 | 13.60 → 17.91 |
| Eased, 6.3 m/s | 3.96 → 4.95 | 13.25 → 16.24 |

The sampled silhouettes move more in all six comparisons. This measures screen changes at one site. It cannot establish continuous smoothness, travel readability or physical branch displacement. Against the light, spruce tips still show dark, repeated comb shapes.

Grove138A passed ordinary arrival, save, departure and return on Wildwood, High Corrie and Wildwood Ridge. Each visit used all three masters and retained the exact 137 young tree identities and counts. The seed planner now reuses each parent's habitat across sectors. Nursery.py's stricter readiness test **failed** on Wildwood return. The four groups completed 29 frames after W, versus 106 and 41 frames before W in High Corrie and Ridge. Solo138C passed the unattended launcher journey with the same Wildwood timing test failing by one frame. Grove138B repeated Wildwood with the same input sequence and finished 25 frames early. Late appearance remains possible.

Across photographed editor runs Grove137A → Grove138A, frame p95 for 2080–2129 in ms was 12.50 → 14.53, 14.74 → 16.01 and 12.44 → 12.62 in valley order. For 2430–2479 it was 12.75 → 12.72, 14.80 → 15.22 and 11.71 → 13.18. These single runs include loading variation and cannot isolate shader or planner cost.

Windows request ac9483e0 checks all 11 material groups and includes 132–137. The worker deferred before rotation to protect the Saved directory inside build 128. Windows 131 remains the verified package. Interactive owner review, multiplayer and Windows 138 are untested.

## Sheltered young woodland · 19 December 2026

**Standalone Unreal 5.9 PASS. Windows 137 deferred.** The ordinary solo mixed forest now has groups of two to six flexible young trees. Seed trees, climate, shade, leaf litter, exposure, soil and terrain guide each group. Young plants use the existing wind and contact material. They have no collision, do not change the parent stand and never displace existing plants. They appear after the taller saplings. Older forest versions and multiplayer skip the new layer.

| Destination | Groups | Balsam fir | Yellow birch | White pine | American beech | Total | Beyond 100 m from origin |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Wildwood | 1,452 | 482 | 1,132 | 778 | 1,275 | 3,667 | 3,393 |
| High Corrie | 1,057 | 688 | 995 | 875 | 233 | 2,791 | 2,616 |
| Wildwood Ridge | 1,045 | 503 | 966 | 705 | 396 | 2,570 | 2,350 |

Grove137A at 4fdf888c passed the ordinary walk, camera switch, save, departure and return. ReturnWoods.py checked the earlier plant layers against Grove135B. Nursery.py checked identities, counts, order and rejection cases. In table order, new groups finished 162/234/207 frames before scripted movement on arrival and 32/97/50 on return. Trees137B also verified four registered mesh groups per valley and paired 1280 × 720 views of each from standing height. These are selected views. Wildwood 06 shows birch growing between trunks. Its 04 fir looks thin against the sky and 10 has large bare patches. The trail and exposed wall are still open in Grove137A 11 and 18.

For the 50 return movement frames 2080–2129, frame p95 in ms from Grove136A to Grove137A was 15.49 → 12.50, 14.74 → 14.74 and 12.32 → 12.44. For 2430–2479 it was 12.07 → 12.75, 13.98 → 14.80 and 12.54 → 11.71. These single photographed editor runs do not isolate cost or establish native-resolution performance. Peak game-thread work in the new layer reached 2.54 ms. Placement computed on a worker and can finish later under load.

Solo137C completed the unattended launcher test. On return the last four groups finished one frame **after** movement began. Depart137A switched away after the first plan and before the new groups appeared. Only the restored visit showed those groups, once with the expected identity. The exact cancellation point was not measured.

Breeze137A held a standing-height view of a Wildwood fir against the sky. Y raised reported wind from 6.3 to 13.3 m/s and the next Y restored 6.3. FirMotion.py measured the horizontal centroid of the isolated upper foliage in six stills spaced nine simulation frames apart per condition. The spans were 22.75, 14.29 and 16.54 pixels at 1280 × 720. This verifies movement at one site. It does not establish smoothness or stronger motion in higher wind.

Windows request 07499dce checks each group before publication and includes 132–136. The worker deferred before rotation because 128 contains player data. 131 remains the last verified Windows package. Multiplayer, owner visual review and interactive launch testing remain open.

## Earlier woodland on return · 19 December 2026

**Standalone Unreal 5.9 PASS. Windows 136 deferred.** Grove136A at 13ee9fea uses one cancellable background job for the five dependent growth plans in ordinary solo mixed forests. The job owns a frozen rock index and pins terrain, trees and the ordered initial footprints. Live checks, registration and reveal stay on the game thread. The floodplain index now stays available until the last sapling check. Old forest recipes and the reserved-site experiment keep their serial path.

ReturnWoods.py compared Grove135B and Grove136A on arrival and after save, travel away and restore. All six visits reproduced each prior ordered planting receipt and all three young tree groups. Positive margins mean the saplings finished before the first scripted W press. Landscape time measures the return landscape stage, excluding other travel work.

| Destination | Arrival margin 135 → 136, frames | Return margin 135 → 136, frames | Return landscape 135 → 136, seconds |
| --- | ---: | ---: | ---: |
| Wildwood | 87 → 197 | −76 → 27 | 5.12 → 3.92 |
| High Corrie | 161 → 231 | 37 → 93 | 4.84 → 3.88 |
| Wildwood Ridge | 103 → 157 | −32 → 54 | 4.60 → 3.63 |

The first 50 return movement samples (2080–2129) had frame p95 of 13.72 → 15.49, 13.47 → 14.74 and 13.28 → 12.32 ms. The later 2430–2479 windows measured 12.41 → 12.07, 15.39 → 13.98 and 11.94 → 12.54 ms. These single photographed 1280 × 720 editor runs measure different readiness states. They do not establish an FPS gain or guarantee completion before manual movement.

Depart136A left Wildwood at frame 442 before any regrowth reveal. Returning restored the same world and produced exactly one completed plan and 262 saplings. The log does not establish the precise worker cancellation point. Solo136C also passed the automated standalone launcher route, with the saplings ready 24 frames before return movement. Interactive player and multiplayer tests remain open.

The matched Wildwood return in shot 18 still has long open sightlines below the canopy. Shot 17 belongs to the intervening island. Windows request e6ffd542 supersedes 135 and checks worker completion before first reveal. Build 128 has local player data and remains protected. Windows 131 remains the verified package.

## Young woodland · 19 December 2026

**Standalone Unreal 5.9 PASS. Windows 135 deferred.** Grove135B at 29e572fe adds three wind-responsive groups on the ordinary solo mixed forest route. Fir, hemlock and yellow birch fit into space left by all existing plants. They have no collision, change no grants and do not seed the parent canopy. Each test walked in from the menu, changed view, saved, left and restored the same position. YoungWoods.py checked both visits, including the existing forest, animal and floor records. The Windows request includes 132 through 134 and checks each new group before publication. The worker stopped before rotation because 128 contains player data. Windows 131 remains verified. Windows 135 and multiplayer remain unverified.

Solo135B exposed a missing editor wildlife switch. Solo135C passed the automated Wildwood walk and return with LivingWilds, FieldCamera and FreeGaze enabled. The interactive session itself was not tested.

| Destination | Fir | Hemlock | Birch | Added |
| --- | ---: | ---: | ---: | ---: |
| Wildwood | 182 | 36 | 44 | 262 |
| High Corrie | 145 | 36 | 40 | 221 |
| Wildwood Ridge | 208 | 39 | 29 | 276 |

Look left through the bright opening in Wildwood. A few conifers break up long views between trunks, with the deer and trail still clear. The nearby forest remains open. In the photographed Wildwood walk, frame and GPU p95 were 14.25 and 13.08 ms against 14.72 and 12.71 in Branches134A. This single comparison cannot isolate rendering cost. Saplings took 163.5 and 155.4 ms of cumulative work across the two visits, with 2.42 ms peak. They appeared before the first walk but 76 frames after the first return movement began. The later 50-frame walk captured a settled view. Fix return timing separately.

**Reserved sites remain experimental.** Early135A at 698b4e23 held 13 log and four entrance sites before planting. It rebuilt lower layers and reproduced 473, 378 and 494 young trees across the three destinations on both visits. The blocked Ridge lane stayed rejected. Those sites grant no bodies, visible wood or animal shelter. In Early135B on Wildwood only, all 473 trees appeared together before movement on both visits, including 154 ticks before return movement. The revised ordering changes existing small plants and stays out of normal journeys.

## Branch structure · 19 December 2026

**Unreal 5.9 standalone editor PASS. Windows 134 deferred.** The request at 2b61613c supersedes 133 and carries its shrub, contact and audio changes. Build 128 still contains player data. Rotation stopped before removal. Use Play.cmd for the verified Windows 131 build.

Branches134A at c25cceef entered each forest from the solo menu, walked, switched view and saved. A new journey followed by the previous waymark restored the same forest. The three changes preserve the existing plant positions, occupancy, trunk bodies and shared wind. The display now checks two juvenile layers and uses the hillside maple's own leaf release points. Lower.py, Dense.py --wide and BrushArrival.py passed all six visits. The game retains the original forms if the replacements cannot be validated. Windows publication requires the new meshes.

| Destination | Fir | Hemlock | Hillside maple | Existing trees |
| --- | ---: | ---: | ---: | ---: |
| Wildwood | 2,379 | 794 | 305 | 8,922 |
| High Corrie | 1,529 | 636 | 55 | 6,423 |
| Wildwood Ridge | 2,235 | 571 | 20 | 8,094 |

The first two columns are juvenile plants, counted separately from the stand. The maples belong to the stand. Lower134A and B and Reach134A at e6399029 isolated the changes in Wildwood. At the 43.5 m approach the low horizontal shelf on the right maple is gone. Bow hemlock fills more of the lower stem. Candle fir still competes with tall grass. Shade fir kept its original mesh. The ranked views matched on the first visit. The second verified the restored batches. The broad pale wall, long views beneath high crowns and similar Wildwood and Ridge approaches remain open issues.

**Wildwood performance.** Captures suggested a slower first walk with the new conifers. Without shots, Time134A and B at e6399029 measured 14.16 → 14.11 ms p95 frame and 13.60 → 13.43 ms p95 GPU over rows 886–1097. On the combined photographic return some groups were still appearing after movement began. Settle134A and B at 2b61613c repeated the combined test without shots. Final shrub reveal occurred at frames 2064 and 2060 before moving again at 2400. On the outward walk, frame/GPU p95 changed from 13.62/13.10 to 14.16/12.85 ms over 212 frames. On the 50 moving return frames they changed from 11.41/11.26 to 12.06/11.60 ms. Neither settled interval exceeded 16.67 ms. The higher cost during loading remains unresolved. These are short offscreen runs at 1280 × 720. They do not establish full-resolution performance, multiplayer or owner approval.

**Preview only.** Site134A tested Ridge twice. A rock prevents use of the first station on a proposed rabbit lane. Both runs removed the entire affected shelter and retained three log proposals and one other shelter, 206 checked parts, stamp d83e805d757882c0. No world edits, shelter use or fallen tree collision were activated. A compact planting experiment had little effect at independent interior viewpoints. It remains offline.

## Fuller woodland shrubs · 19 December 2026

**Unreal 5.9 standalone editor PASS. Windows 133 deferred.** The request at 1a4abb80 includes the underfoot audio and brush response from 132 and supersedes that pending request. The oldest package contains local player data. Rotation stopped before removal. Windows 131 remains the latest verified game.

Bloom133A at b37df4f8 went through the regular solo menu, walked and revisited all three forests. Four fuller shrubs appeared in each of the two growth layers. Bower.py matched the eight groups to the original plant identities and counts on both visits. Wildwood had 1,379, High Corrie 1,206 and Wildwood Ridge 1,205. Dense.py --wide and BrushArrival.py passed all six visits. Stock meshes remain available if the group fails validation. Windows publication now requires all eight groups.

Bower133A and Bower133B at 2e4a7794 recorded the same 14.79 m Ridge approach with brush response active throughout. BrushFilm.py --both-active verifies 104 floor samples, the walk, seven leaf sounds in each take and 192 successive frames across both takes. Bluehill looks fuller around the trailing boot and bends back after passing. The squirrel moved between takes. Direct sunlight still makes some leaves look flat. Open gaps persist under the right-hand trees in Wildwood. This comparison does not establish performance or physical contact with the other three species.

First133B at 2e4a7794 found a stone exclusion at the start of the second Ridge rabbit lane twice. The proposed shelters remain disabled. No existing animal routes or saves changed.

## Young woodland · 19 December 2026

**Editor comparison PASS.** These are isolated trials. Windows 131 remains the verified player build. Start with a new solo visit via F10. The ordinary opening walk still has long sightlines. Three additional species alone make little difference there.

Young133B at f4bbdb7f and Layer133A at ff606445 started from the same mixed stands. Both used the menu, the on-foot approach and a saved return. All six visits per version retained the earlier tree, shrub, juvenile and fern receipts. Midstory.py matches the following groups, the displayed model names, position rankings and nine 83° camera views at a horizontal distance of 4.55 m. The second run moved the save after the photographs to leave the bases visible.

| Destination | Balsam fir | Hemlock | Yellow birch | Total |
| --- | ---: | ---: | ---: | ---: |
| Wildwood | 182 | 36 | 44 | 262 |
| High Corrie | 145 | 36 | 40 | 221 |
| Wildwood Ridge | 208 | 39 | 29 | 276 |

The second hemlock and fir have more foliage below eye level. The fir still has regularly spaced shelves. A mature trunk overlaps the young birch in the Wildwood view. These trees add no collision or new seed sources. Their joints use the shared canopy wind. The optional work now uses the remaining time after the ordinary floor step. In Wildwood the floor finished at frame 741 versus 842 in the first trial. Trees became visible at 748. The trial retains its own inputs and retires all three groups together on failure.

Time133A and Time133B on ff606445 used the Wildwood menu route without shots, 1280 × 720, fixed simulation at 24 Hz. For CSV rows 886–1097 p95 frame/GPU went from 13.69/13.11 to 14.58/13.30 ms. Return rows 2070–2196 were 13.11/12.25 and 13.91/13.40 ms. The earlier photographed return peak of 37.55 ms did not recur. The second run spent 165.81 ms cumulative on saplings at first arrival, 2.42 ms peak on return. A single pair cannot establish steady cost. No cooked, multiplayer or human acceptance claim.

**Woodland history remains a preview.** Survey133B at 440bc3b2 captured 49,053 initial footprints and 53 rabbit offers twice with exact returns. A 5.28 cm difference in one rock radius matters to acceptance. Use the live order and full precision. First133A at 7fb7f393 inspected the same prior before regeneration. Wildwood matched six log and three entrance candidates, High Corrie four logs. Ridge rejected its group on both visits. No physical logs, shelters, edits or changed animal behavior were granted.

## Underfoot · 19 December 2026

**Editor PASS. Windows 132 queued at d167212a.** The initial worker stopped before rotation when it detected player data inside the oldest slot. The previous four builds remained intact. Use Play.cmd to keep player data separate. Windows 131 was the latest verified build at dispatch.

Ridge SideControl and SideD followed the same 14.79 m path, as did FirstControl and FirstD. Each pair matched 104 floor positions, camera poses and six ordered plant receipts. BrushFilm.py checked 96 successive editor frames at 30 Hz per take and the deterministic game mix. The three menu frames ahead of the walk are excluded. The initial 24 Hz experiment had a shorter audio clock and the first detached camera could not start recording. Both were corrected before comparison.

The blueberry yields near the trailing boot and recovers by the end of the side view. Through the first-person camera grass and motion blur obscure much of the movement. The squirrel changes position between takes. Each trial logged seven leaf or needle accents. The side recording has an audible dry crunch. The twig layer passed the offline selector test only. Wet conditions, a prolonged stationary press, other players and the GPU cost of the extra canopy read remain unqualified.

**Default editor menu PASS** on 1d169c64 with FootA and a return to each destination. All six visits loaded four clips, used the measured plant dimensions and matched the correct canopy texture. Dense.py --wide and BrushArrival.py passed positive and negative controls. The Windows build adds a separate shader readiness check. Its muted smoke route checks clip loading only.

| 1280 × 720 editor walk | Layered steps across two visits | Frame p95 ms | GPU p95 ms |
| --- | ---: | ---: | ---: |
| Wildwood | 21 | 14.48 | 12.01 |
| High Corrie | 24 | 13.32 | 13.16 |
| Wildwood Ridge | 10 | 12.30 | 11.51 |

Each timing sample contains 114 moving frames outside screenshot windows. No isolated speedup or sustained high-resolution frame rate follows from these walks. No wildlife entrance passed all current placement checks. Keep ordinary escape routes. The proposed fresh forest with event reservations and additional saplings is a separate offline experiment.

## Windows 131 · 19 December 2026

**Packaged Windows PASS** at 1fa74d46. The worker published 131. The verified, published and launcher receipts matched. All three new solo menu visits loaded the broader spruce crowns. Wildwood used them on 5,502 trees, High Corrie on 3,561 and Wildwood Ridge on 4,474 (1,015 ordinary and 3,459 hillside in the Windows log). The three stand totals and ordered tree identities match 130. All 23,439 trees had a release profile for drifting material.

| Windows walk | Frame p95 130 → 131 in ms | GPU p95 130 → 131 in ms |
| --- | ---: | ---: |
| Wildwood | 18.06 → 12.52 | 11.77 → 11.67 |
| High Corrie | 16.41 → 13.24 | 11.91 → 12.17 |
| Wildwood Ridge | 15.12 → 12.49 | 11.48 → 11.09 |

ForestWalk.py --mixed paired nine views and 114 moving frames per destination at 1280 × 720. This is a short walk outside capture windows with different host loads. It cannot establish a speedup or sustained 60 FPS. Matched frame 11 still shows a similar approach, open lower trunks and a pale slope on the right. The editor film and wildlife observations below are separate tests.

## Fuller crowns and local drift · 19 December 2026

**Development Editor standalone PASS** on 1fa74d46 for three WideA menu visits and returns. In a mixed forest, follow the path with **W**, use **V** for first person, then look up under the spruce. Three broader crowns reuse the existing physical stands. On the first visit each destination showed all five batches of ferns, debris, young trees and shrubs as they became ready. The first batch appeared 154, 112 and 160 simulation frames before the last in Wildwood, High Corrie and Ridge. On return the signed species, tree counts, terrain and plant cohorts matched. All six visits passed Dense.py --wide including deliberate damage to receipts.

| Editor walk, 114 moving frames at 1280 × 720 | Frame p95 ms | GPU p95 ms | Local motion peak objects |
| --- | ---: | ---: | ---: |
| Wildwood | 12.67 | 12.18 | 14 |
| High Corrie | 16.81 | 13.82 | 15 |
| Wildwood Ridge | 16.10 | 11.67 | 12 |

Fixed 24 Hz simulation, frames 907–1097 excluding ±4 around each photo. Local peaks cover both visits. A dense interior in WildernessD took 20.02 ms frame / 19.83 ms GPU p95 over a 38-frame hold. Sustained 60 FPS, 1600p and co-op remain open.

**Look-up improved, enclosure incomplete.** CrownFilmA/B on 44f0d587 compared identical approaches, positions and tree and ground identities at 24 Hz. ForestMotion.py joined the 264 consecutive frames per side across three cuts. In the five-second vertical hold the median fraction classified as clear blue sky fell from 79.02% to 49.30%. This is one lens and time of day. Bright gaps remain, undersides can look nearly black and sightlines beneath the boughs are still long.

**Motion and climate.** WildernessD recorded 96 local updates per four seconds in all nine stationary windows, up from 40. Over 36 seconds the simulation recorded 86 emission events. These counts measure simulation, without a visibility guarantee. The local batch uses actual branch profiles, wind, rainfall, stream contacts and boot disturbance. The native Ecoregion Palette supplies 16 blended communities to ambient sound and movement. The default regional mix ran in Unreal. A custom designer palette and subjective audio quality are untested.

**Wildlife and rain.** ClimbC followed the same squirrel on foot twice, at 2.61 m and 1.53 m horizontal distance from the trunk. It climbed to 122.05 cm, held for 6.125 seconds after losing sight of the player and moved 5.23 cm down. The equal-distance return in ClimbA missed a second alarm. The separate rain hold used a detached camera. The log recorded airborne drips on 140 frames between the zero-rain reading and camera release. The dry walk recorded none. This tests simulation and leaves the visual prominence of the drops open. Reproduce with `Tests/Verdant/Roam.py --refuge-route` at 24 Hz, then `--refuge` with the ClimbC log. Five damaged controls were rejected.

**Habitat limitation.** In WideA, none of the 15, 17 and 21 proposed entrances respectively cleared all plant reservations. No animal uses an unverified opening. Terrain and relic trials remain separate. No physical log crossing, persistent burrow or new map is claimed.

**Windows 131** entered packaging at 1fa74d46. The editor tests above are separate from packaged qualification. Windows 130 remained the verified reference at dispatch.

## The Living Wilderness · 19 December 2026

**Windows 130 PASS** at c63622f8. The worker published the verified package. The published, verified and latest receipts matched. The three fresh menu walks kept 8,922, 6,423 and 8,094 trees with new hillslope species and shrub and juvenile colonies. See [the controls](../README.md). A K save before travel preserves a return point. Previous visits keep their earlier forest.

| Windows walk | Frame p95 129 → 130 in ms | GPU p95 129 → 130 in ms |
| --- | ---: | ---: |
| Wildwood | 17.72 → 18.06 | 11.78 → 11.77 |
| High Corrie | 32.43 → 16.41 | 11.51 → 11.91 |
| Wildwood Ridge | 22.71 → 15.12 | 9.86 → 11.48 |

Tests/Verdant/ForestWalk.py --mixed matched nine photo pairs per walk, 114 moving frames from 907 through 1097 outside screenshot windows, Windows Development at 1280 × 720. Different CPU loads and photography limit timing comparisons. Sustained 60 FPS remains unverified. The steep pale wall and open trunk spacing on the Wildwood and Ridge approaches remain conspicuous. A blind agent correctly grouped nine anonymized MixedA editor views into three destinations. Repeated landmarks helped and no human recognition test was run.

**Look-up FAIL** for the intended enclosed forest. At one off-route Wildwood stand in WildernessA, the straight-up 83° lens showed 79.07% blue sky. This measures one screen. Four quadrant holds sampled nominal one-metre floor patches. The stationary 36 seconds after returning to the pawn used four-second intervals, too sparse to judge continuous motion. The two-player consistency check remains open.

**Windows 129 PASS** at d6687f45. Matching verified and published receipts. Three fresh woodland menu visits confirmed the tree and wildlife counts below. Keep old journeys intact. A new F10 selection gets the current forest.

**60 FPS qualification FAIL** on the three offscreen Windows 129 TimingA controls. With no photos, same 212 moving frames from 886 to 1097, same floor traces as Windows smoke, 1280 × 720 output and a fixed 24 Hz simulation, measured frame/GPU p95 in ms was 17.78/12.30 Wildwood, 21.34/14.72 High Corrie and 20.73/11.71 Ridge. Respectively 27, 23 and 50 rows exceeded 16.67 ms. Capture runs on 126 matched moving frames outside the photo windows had frame p95 17.72, 28.90 and 22.71 versus 16.35, 13.84 and 13.20 in 128. Host load varied. The Wildwood floor completion log came after walking began. These timings do not establish the cause, native 1600p or multiplayer performance.

**Mixed forests PASS in Development Editor** at 2e74f668. MixedA completed F10 selection, W, V, D, K, N and B on each destination. Both visits matched all seven hillside forms, ten colony groups, wildlife and save identities. Terrain and trunk positions are unchanged from 129. Wildwood gains 1,260 hillside maples, Corrie gains 1,029 birches, Ridge gains 1,520 wind-shaped spruce. The initial portable replay missed prior scarp and beach exclusions. Including those reservations reproduced the engine counts for Corrie and Ridge. Test against the repeated engine observations. Individual species swaps with unchanged totals are rejected. WoodlandSound passed 256 portable boundaries. MixedA 1280 × 720 p95 on the same 126 settled frames was 15.02, 16.28 and 13.51 ms with concurrent work. Whole arrival, onset and audio perception require separate inspection. Thin leaders, repeated separated maple tiers, light through the canopy and exposed hillsides remain visible. Windows results above. Shared play and human acceptance pending.

## Larger forests · 19 December 2026

**PASS** Development Editor standalone at aa2f14ed. The 129-EditorF build ran the three BeltD menu walks from Windward. Each arrived, walked 47.72 m, switched view, stepped sideways, saved, left for another world and restored its original ID and position. All six visits reproduced the corresponding forest, ground layers and wildlife survey. Tests/Verdant/Dense.py checks the logs and damaged copies. ForestWeather.cpp passed the version, capacity and 125,005 wind checks. Existing saves retain the old population. The new F10 destinations use forest version 1 with the original terrain and MI_Mulch.

| Destination | Prior trees | Trees | Trunk bodies | Additional deer families / rabbit refuges / climbing squirrels | Walk frame / GPU p95 ms |
|---|---:|---:|---:|---:|---:|
| Wildwood | 1,608 | 8,922 | 8,594 | 4 / 15 / 33 | 14.36 / 12.78 |
| High Corrie | 1,008 | 6,423 | 6,062 | 4 / 17 / 24 | 13.26 / 12.80 |
| Wildwood Ridge | 1,446 | 8,094 | 7,701 | 3 / 21 / 27 | 13.84 / 12.47 |

These are habitat counts. Animals may be hidden or far from the player. Timing uses 1280×720 CSV rows 831–1097, omitting each photo and three following rows. Single runs, loading hitches excluded. The combined change increases GPU work. The woodland floor finished binding by frames 516, 531 and 540. Wildwood ForestEye 21 and 23 look straight into the trees and up from the same point. The overhead gap is still large. The approach has thin repeated spruce and the two coastal walks still resemble one another. More variation and shade are needed. Windows verification, human judgement and multiplayer for this revision remain open.

## Windows 128 · 19 December 2026

**PASS** Windows Development a02042bbfcd0043f2caea16a0e0df2dcd9a44d68. Verified and published receipts match. The three packaged forest walks registered WhiteRun and their own canopy snapshots. Wildwood reported 988,944 bytes of data in 991,232 allocated bytes. The corrected test separates these numbers. No change to the stream course, flow, player contact, or saves.

| 126 → 128 | Frame p95 ms | GPU p95 ms | Above 16.67 ms |
|---|---:|---:|---:|
| Wildwood | 14.93 → 16.15 | 8.97 → 9.02 | 3 → 2 |
| High Corrie | 14.06 → 13.84 | 10.02 → 10.36 | 1 → 1 |
| Wildwood Ridge | 12.30 → 13.72 | 9.23 → 9.70 | 0 → 1 |

ForestWalk compared the original Windows smoke logs, the same floor positions and 168 approach frames per visit away from screenshot events. These walks measure the whole scene. The low water cameras in the local viewer are separate editor runs. No isolated cost claim, player verdict or co-op qualification.


## River release check and understory · 19 December 2026

**Windows 127 FAIL.** The Wildwood smoke route reported 991,232 bytes of capacity for 61,809 depth and gravel samples. The release test requires 988,944 bytes of data. An in-memory replay of that log passed after substituting only the payload size. The worker retired the failed candidate and protected 126. The revised game reports payload and allocation separately. The test still rejects a wrong sample count, wrong material or wrong payload.

**Windows 128 dispatched** at `a02042bbfcd0043f2caea16a0e0df2dcd9a44d68` with WhiteRun. WhiteB solo editor walks passed the picker, walking, view change, save, new journey and previous journey checks in all three woodland destinations. Both visits showed the same forest, canopy map and water sample counts. Walking p95 values use the 168 frames outside screenshot windows in each run. These are individual runs, including CPU and capture variability.

| WhiteB | Frame p95 | GPU p95 | Frames over 16.67 ms |
|---|---:|---:|---:|
| Wildwood | 12.19 ms | 9.65 ms | 0 |
| High Corrie | 10.98 ms | 10.43 ms | 0 |
| Wildwood Ridge | 11.72 ms | 9.52 ms | 1 |

**Separate editor studies.** All remain outside ordinary play.

- RidgeLight paired RockB with RockC and CuestaA with CuestaB. All twelve camera holds, population and light checks matched within each pair. Massif makes dark parallel cuts too prominent, particularly on the right of views 9–11. Keep Mulch.
- NeedleBed paired SurveyA and ShadeA. Added 1,453 / 597 / 1,146 plants in Wildwood / High Corrie / Ridge, with all earlier layers intact. Planning through registration took 16 / 9 / 13 ticks. Wildwood 21–22 gains ferns beside the boulder but the floor still looks sparse. Look at 39–42 for the selected spruce and fern nearly hidden among taller grasses.
- WhiteRun paired GlideRunA and GlideMistA. The spray variant reduces the median largest connected bright mark in the moving crop from 409 to 169 pixels across the first ten views. Gravel and reflection also contribute to that measure. Mean glare in the last three views rises from 7.05% to 7.30%. The shorter foam trails lose some energy.


## Fast shallows · 19 December 2026

**Editor PASS** for `f7cba164`, with comparison tests at `9de21b35`. Windows 127 dispatched on `9de21b35d240d2a8ebcc15bea9541c24be9d1372`. This entry records dispatch only. Windows 126 was the verified build at dispatch.

In solo play the original outlet remains the physical source. In the three signed woodland destinations the new material breaks highlights over shallow, fast runs using flow, depth and rock disturbance. The fitted bed, tide, water displacement, saves and movement queries are unchanged. Missing or incompatible materials fall back to the outlet. The package smoke test requires the selected material and the additional depth and gravel UVs. Cooking the water directory includes the comparison materials, which are selectable only in guarded editor runs.

- WhiteA standalone editor picker, walk, save, fresh world and return passed on Wildwood, High Corrie and Wildwood Ridge. Both visits matched the forest and canopy checks and installed WhiteRun on 61,809 / 65,425 / 61,809 water vertices. Maximum packed depth error was 0.000000019 m.
- PoolStockA vs PoolRunA and RiverStockA vs RiverRunA on `dad0641a` matched eight camera holds and water readings per pair. The central riffle area above Y′245 fell from 18.27% to 5.04% in Corrie and 7.96% to 3.26% in Wildwood. Calm pool centres moved from 8.67% to 8.87% and 9.27% to 9.28%. Bright areas spread more softly and obscure some gravel. High Corrie's sharp boulder-shadow edge remains.
- GlideOutletA vs GlideRunA matched 49 temporary camera positions over 2.4 m at Wildwood reach 44. All 13 moving photographs and the return to the player are in the local comparison. This checks the camera, not a pawn crossing. Some foam loops stay conspicuous on the near gravel. Multiplayer, personal acceptance and shipping performance remain untested.

| Editor YoungA → WhiteA | Walking p95 ms | GPU p95 ms | Entry peak ms |
|---|---:|---:|---:|
| Wildwood | 14.20 → 10.04 | 9.55 → 9.41 | 244 → 211 |
| High Corrie | 12.09 → 10.89 | 11.11 → 10.38 | 259 → 215 |
| Wildwood Ridge | 10.44 → 10.52 | 9.50 → 9.94 | 237 → 216 |

One pair per route at 1280×720, 168 moving frames outside capture windows. These timings mix machine load and other changes. In the separate close-up tests Wildwood riffle GPU p95 rose by 1.03 ms. Travel can still hitch.

## Grass and river controls · 19 December 2026

**Editor only** at `b037d544`. Both retained for comparison. The original grass and outlet remain in Windows 126.

- GrassB and SunB matched the installed transforms across 89 tiles and all 314 floor samples. SunNoon and SunCloud matched 12 camera holds each with LightNoon and LightCloud. In frame 14 the left shoulder at x100–439 and y515–560 had 0.6 / 13.6 / 0.4% of pixels below Y′45 for original, DuneBent and SunBent at noon, then 0.1 / 3.4 / 0.1% under cloud. SunBent addresses darkness but leaves thinner-looking slopes at 7 and 14 and repeated fans in the grove. Keep the original coverage. GPU p95 for the 168 moving samples changed from 8.60 to 8.94 ms at noon and 8.72 to 8.54 ms under cloud.
- PoolStockA vs PoolD and repeat PoolE, RiverStockA vs RiverCapillaryA. Each pair matched eight camera holds and stream observations. Against the ordinary outlet, Capillary reduced central pixels above Y′245 in the fast riffle from 18.27 to 4.64 / 4.61% in High Corrie and from 7.96 to 3.52% in Wildwood. Corrie stillwater increased from 8.67 to 13.69 / 13.67%. Wildwood stillwater measured 9.27 to 8.36%. PoolD's 80.46 ms spike did not repeat at the rock wake. No sustained timing or isolated shader cost claim.

## Woodland and stream studies · 19 December 2026

**Editor only** at `0080b3d3`. Windows 126 remains the ordinary game.

- SurveyA passed all ten detached camera sites in each of Wildwood, High Corrie and Wildwood Ridge, then returned to the walking view. The two holds at each station test motion. Walking to all thirty points remains untested. Wildwood has a particularly bare patch below a dense stand. The four Corrie ShootsA views also show pale regular needles on the shade fir and grass across the layer hemlock.
- RockB and CuestaA passed the fresh terrain and river checks. Tilted strata make a distinct upper ledge. The lower face presents a conspicuously straight yellow lip. This changes the forest as well as the mountain. Keep the established Ridge recipe and save identity.
- PoolC and RiverBrookA passed the physical checks on 65,425 and 61,809 fitted vertices. **Visual FAIL** against PoolB and RiverShoalA. The bright fraction of the Corrie riffle centre fell from 9.12% to 4.36% but the Wildwood pool rose from 7.99% to 19.95%. Keep Brook out of ordinary play.

## Young conifers · 19 December 2026

**Windows 126 PASS** on `d20bbdba9a28f904a3b279afddb937a95df9e2eb` for all nine solo destinations. The three forest receipts verified 543 young conifers in all. Windows 125 and 126 matched all 278 moving positions on each approach. Visibility varies by distance. These are small additions beneath the established crowns.

| Windows 125 → 126 | Young conifers | Walking p95 ms | GPU p95 ms | Entry peak ms |
|---|---:|---:|---:|---:|
| Wildwood | 201 | 14.35 → 14.93 | 9.35 → 8.97 | 445.23 → 390.02 |
| High Corrie | 144 | 13.36 → 14.06 | 10.75 → 10.02 | 395.71 → 494.15 |
| Wildwood Ridge | 198 | 13.76 → 12.30 | 8.75 → 9.23 | 448.06 → 398.16 |

One run per build at 1280×720. The 168 moving frames outside capture windows exclude arrival. Entry peaks cover frames 290–819. The Corrie hitch remains substantial. No isolated cost attribution, human acceptance or multiplayer result.

**Editor PASS** on `086ccd23`. Windows 126 uses the same game inputs with a correction to a negative test.

The solo picker, walk, lateral turn, save, new world and return succeeded on each YoungA route. Frames use the same seeds and 278 approach positions in each GroundA and YoungA pair. Counts are displayed instances island-wide, including trees away from the path. All four forms appeared twice with the same accepted identities. Older trunks and the fitted stream retain their original collision. The experimental bank plants are absent.

| Destination | Candle fir | Shade fir | Bow hemlock | Layer hemlock | Walking p95 ms | GPU p95 ms |
|---|---:|---:|---:|---:|---:|---:|
| Wildwood | 53 | 32 | 66 | 50 | 12.31 → 14.21 | 9.73 → 9.55 |
| High Corrie | 36 | 24 | 51 | 33 | 11.03 → 12.09 | 10.75 → 11.11 |
| Wildwood Ridge | 52 | 25 | 69 | 52 | 9.89 → 10.44 | 9.13 → 9.50 |

Each pair uses one editor run per revision and 168 walking frames outside capture windows. Frame p95 increased on all three walks. First-visit regrowth work spanned 33.59–42.62 ms over multiple frames, with a maximum step of 1.415 ms on Ridge. The builds also differ in terrain scheduling. Profile without captures before attributing cost. The young trees are subtle in the wide approach. Close views of the two less exposed forms remain unverified.

## Woodland comparisons · 19 December 2026

Editor PASS on a3bfaf10 for the three paired Stride SerialA and PoolA routes. Both paths matched the installed ground and sea hashes and 314 floor samples per route. All 66,049 coarse shading frames per visit and all signed creek nodes matched. The alternate creek path checks 53,325 patch interiors on Wildwood and Ridge, 56,475 on Corrie. It stays experimental.

The separate ColdA and QuickA editor walks disabled reference checks and shots. Wildwood frame construction fell from 3.77 to 1.07 ms and creek work from 15.41 to 11.66 ms. Entry peak fell from 169.28 to 161.40 ms. Ridge ran the alternate first. Frame construction fell from 4.05 to 1.13 ms, creek work from 17.20 to 13.57 ms and entry peak from 184.62 to 176.99 ms. These are single paired runs with both changes combined. Only parallel terrain frames enter the ordinary candidate.

DuneBent remains a study. The Wildwood GrassA and BentA runs matched all 89 distinct installed tile signatures and 314 floor samples. LightNoon/BentNoon and LightCloud/BentCloud each passed twelve paired camera holds. Frame 14 at x100–439, y515–560 gained dark clumps in both conditions. Pixels below 45/255 Rec.709 luma rose from 0.6% to 13.6% at noon and 0.1% to 3.4% under cloud. The ordinary game keeps Marram.

## Woodland soil and wildlife · 19 December 2026

**Editor PASS** on `67576d340315119ba8fbce76c451bbd6319c4188`. **Windows 125 PASS** on the same revision across all nine destinations. The three forest walks each matched 278 moving positions in Windows 124.

Windows 124 → 125, 1280×720. Walking p95 uses 168 moving frames per route outside the capture windows. Entry peaks span frames 290–819. One run per build, no sustained frame rate or isolated material cost claim.

| Destination | Walking p95 ms | GPU p95 ms | Entry peak ms |
|---|---|---|---|
| Wildwood | 15.59 → 14.35 | 9.11 → 9.35 | 414.7 → 445.23 |
| High Corrie | 14.30 → 13.36 | 11.26 → 10.75 | 433 → 395.71 |
| Wildwood Ridge | 11.04 → 13.76 | 8.86 → 8.75 | 363.9 → 448.06 |

- The Wildwood, High Corrie and Ridge GroundA picker walks each bound Mulch on two visits. The three packed terrain channels matched at all 127,987 / 131,612 / 127,987 vertices. Close ground gains broken twigs, moss and conifer litter. Part of the open right bank at the Wildwood pool also turns darker.
- The three Stride SoilA editor walks without shots each recorded 314 floor samples. In that order, walking p95 was 11.01 / 11.54 / 11.75 ms and entry peaked at 173.55 / 172.18 / 175.43 ms. The fused field pass took 2.45 / 2.54 / 2.74 ms. The matched Ridge allocation study recorded no provider calls on either run. No collision speedup measured. The editor timings include diagnostic work and cannot establish a change in packaged performance.
- LightNoon and LightCloud passed 12 paired Wildwood camera holds. The fixed bright and cloudy conditions are test profiles. Fine debris reads well in the grove. Exposed stone still loses contrast and some trunks retain sharp pegs.
- PoolA and PoolB in High Corrie matched eight camera holds and all three depth and speed samples. The riffle remained 18.324 cm deep at 2.63522 m/s. With the experimental surface the share of the central patch above luma 245 fell from 21.93% to 9.12%. At the still pool it rose from 12.44% to 13.75%. Keep the ordinary water for now.
- **FAIL** for the repeated equal-distance response in ClimbA. At 2.61 m from the first Wildwood trunk the second approach did not provoke another climb. The squirrel was on the far side of the trunk. **PASS** for the distinct ClimbB route. Six more frames of forward input brought the player to 1.53 m. The same squirrel responded to footsteps at 65.292 s. Run Roam.py with `--approach-near` to generate this route and `--climb-near` to verify its log. The original test remains available. Grip detail was obscured by the trunk.

The local FieldWalk viewer loaded 730 image pairs, including the three ordinary editor approaches, daylight and High Corrie stream controls. These are original gameplay stills. The approach sequence uses the recorded intervals between shots.

## Windows 124 · 19 December 2026

**PASS** for Windows Development `6cd8a765878326916c13e9b627bc795df259b8a2`. Published and verified receipts agree. All nine solo routes passed the package worker. Independent WoodlandPublication replay passed Wildwood, High Corrie and Wildwood Ridge. The Ridge walk saved at 47.718 m after the picker entry, with the original 1,446-tree identity, 6,464 additional low plants, 312 shrubs, one deer family and five squirrels. Changing destinations saves a new arrival. Save on dry ground before leaving.

| 1280×720 packaged runs | Walking p95, ms | GPU p95, ms | Peak entry frame, ms |
|---|---:|---:|---:|
| Wildwood 123 → 124 | 11.44 → 15.59 | 9.52 → 9.11 | 425.9 → 414.7 |
| High Corrie 123 → 124 | 11.37 → 14.30 | 10.38 → 11.26 | 437.7 → 433.0 |
| Wildwood Ridge 124 | 11.04 | 8.86 | 363.9 |

ForestWalk matched all 278 approach positions on each returning destination and used 168 movement frames outside capture windows. Peak entry includes travel through frame 819. Single runs show worse tail latency on both existing walks. No isolated cause or sustained frame-rate verdict. The Ridge menu image has a green profiling counter over Glacier Shelf during capture. That overlay belongs to the test.

## Ridge journey · 19 December 2026

**PASS in standalone editor** on `6cd8a765`. In 118-RidgeWalkMenuA the ninth entry in Explore Verdant Valleys reached Wildwood Ridge, walked in both views and saved. N travelled to another world. B restored the original world ID, ground `cdc194a5` and location (47.71753, 3.46336) m. Both visits populated 1,446 trees with 1,366 physical trunks. Earlier private 118-WildwoodWalkRidgeA and LoadRidgeA confirmed cold load. RollbackA rejected a failed landing and an inconsistent saved identity. Existing Wildwood still uses `845b1ddb`. New entries require the matching terrain signature at generation, restoration and rollback.

**Visual review** on `490d17ed`. The new glacial mass breaks the skyline into overlapping shoulders. The uphill wall is still sparse and the trees on the divide are too regular. AreteB and RockA compare finer terrain against the four-metre surface. The new silhouette comes mainly from the broad terrain. The finer version adds 78,507 vertices for limited visible gain on approach. Keep it outside saves.

**Timing caveat** for MenuA. The captured editor walk reached 21.83 ms p95 across 168 selected frames, GPU 8.50 ms, during concurrent gallery verification. No steady 60 FPS claim. Paired organic floor studies DuffA/C and DuffB/D recovered moss and twigs in both groves. GPU median at the grove rose by 0.44 and 0.35 ms respectively. The darker right bank and pale root joins need daylight review.

## Windows 123 · 19 December 2026

**PASS** for Win64 Development `489fcdd895d48df39957b8a0817eccde825b1664`. The published and verified records agree. Wildwood and High Corrie passed WoodlandPublication with the same geographic identities and original tree IDs. Choose either from solo F10 → Explore Verdant Valleys. The three spruce profiles now have 270/267/254 instances in Wildwood and 159/148/125 in High Corrie. Look for branching low shrubs and less regular distant soil. The large pale rock faces and the straight right-hand grade on the Wildwood approach still stand out.

| Windows 121 → 123, ms | Wildwood | High Corrie |
|---|---:|---:|
| Entry peak, frames 290–819 | 571.2 → 425.9 | 692.6 → 437.7 |
| Walking p95 | 12.94 → 11.44 | 12.43 → 11.37 |
| GPU p95 on the same samples | 9.14 → 9.52 | 10.20 → 10.38 |
| Draw calls p95 | 484 → 508 | 477 → 498 |

One offscreen 1280×720 run per build per forest. ForestWalk matched 278 locomotion samples and selected 168 moving frames outside capture windows. Pacing improved in this sample while GPU time and draw counts increased. Entry still had four frames over 50 ms in Wildwood and three in High Corrie. The new ridge geography, finer collision, experimental water and replacement UI remain separate. No multiplayer or owner verdict inferred.

## Woodland trials · 19 December 2026

**Windows 122 FAIL** at `af6d54cd`. A namespace in WildwoodStudies.h closed only for the editor. Win64 compilation exited 6 before staging. Core retired only the failed reservation after confirming it contained just its own receipt. Windows 121 remained protected. `f8b3d355` closes the namespace in both targets.

**Editor PASS** for the two ordinary solo visits on `af6d54cd`. F10 → Explore Verdant Valleys → Wildwood or High Corrie, W forward, V view, D right, K on dry ground, N, B. Both EntryA walks restored the mark at (47.71753, 3.46336) m. Escape on the next frame cancelled the Corrie trip with no travel or save. The book prepares terrain asynchronously. The game-thread work for generation fell from 106.73 to 1.02 ms in Wildwood and from 202.19 to 0.35 ms in High Corrie. First entry still hit 284 and 251 ms respectively. Return peaks were 302 and 298 ms. **FAIL** on exact meadow work parity for Wildwood. All 94 common tiles agreed but the old camera requested four distant tiles during handoff.

**Visual comparisons** on 118-WildwoodWalkRoamE through H. The new floor in F recovered fine contrast on the Divide without restoring the visible dot grid. G filled the upper spruce tips and gave the low blueberry bushes more branches. Growth, signed water and the 278 approach samples remained comparable. The 168 moving frames in E/F/G/H gave whole-frame p95 of 10.83/14.32/16.50/12.00 ms and GPU p95 of 9.72/9.16/9.82/9.91 ms. Pre-entry load varied. The later repeat makes single-run attribution unsafe.

**Isolated editor trials** on `0585fa59`. CorriesC verified 314 walking contacts and 231 distant samples against the same collision surface. The upper wall gained shallow recesses, while the apron remained pale and smooth. HeadB softened two straight moisture streaks, changing the tree population. SaplingsA and MarginsA seated 201 and 144 young conifers plus 30 and 26 streamside plants. Weak needle silhouettes and tall surrounding grass still obscure them. RiverD reduced white highlights on the riffle and increased them in calm water. Keep these trials outside ordinary worlds.

**Editor PASS** on corrected 123 game sources. EntryB kept all 94 Wildwood and 79 High Corrie grass tiles consistent across visits. Both journeys returned to (47.71753, 3.46336) m. The peak frame at entry fell from 371 to 279 ms in Wildwood and from 448 to 231 ms in High Corrie against their earlier controls. Return peaks changed from 297 to 260 ms and 285 to 288 ms. These are individual comparisons, and the pauses still interrupt play.

**Editor only** at `489fcdd8`. IceA and AreteA used matching movement inputs. The latter replaced the pointed skyline notch with overlapping shoulders and raised the relief in the distant divide. A long wall and repeated diagonal grooves remain. On the shared render and collision mesh, 314 walking and 1,826 remote checks agreed within 0.0004 cm. The finer surface added 78,507 vertices across 64 patches while retaining the 61,809 river nodes. Staging took 125 ms. The 168 movement samples outside captures had p95 frame times of 11.57 and 10.31 ms, with separately grown forests. A comparison against the same ridge without the fine surface is necessary to separate the gains.

**Water trial** RiverB and RiverShoalA on the same signed reaches. Both use experimental surface shading. The area over 245 luma in the white riffle patch fell from 9.17% to 4.54%. The pool stayed near 7.99%. The measured depth payload agreed within 0.000001 m. The shallow film is hard to see over the quiet gravel. The old bank edge is still visible on the control soil.

## Windows 121 · 19 December 2026

**PASS** for the Win64 Development publication at `a509b92dd7b0eaa7fcf2f5110039d73a2633b8a3`. The verified and published receipts agree. Both 121-WildwoodSmoke and 121-CorrieSmoke pass WoodlandPublication, including the platform-specific river and canopy signatures. Solo F10 opens Explore Verdant Valleys. The first walk now shows broken ledges, fuller spruce tops, shaded duff, moss and shrubs. Both forests registered a family of three deer and five squirrels. A registration count does not establish close hoof or paw contact.

| 121 ordinary forest | Trees | Physical trunks | First plants | Understory additions | Shrubs | Visible rock ledges |
|---|---:|---:|---:|---:|---:|---:|
| Wildwood | 1,608 | 1,541 | 17,122 | 7,121 | 328 | 1,050 |
| High Corrie | 1,008 | 932 | 14,988 | 4,674 | 206 | 756 |

ForestWalk measured the same 278 Wildwood floor samples on 118 and 121. Over 168 moving frames away from captures at 1280 × 720, frame p95 went from 13.602 to 12.941 ms, GPU p95 from 9.537 to 9.142 ms. Draw calls p95 rose from 432 to 484 and local GPU memory from 3,235 to 3,333 MB. High Corrie on 121 measured 12.431 ms frame and 10.197 ms GPU. No full-session 60 fps, co-op or human acceptance claim. The Wildwood skyline still follows a long diagonal. High Corrie has sparse ground cover, bright bare slopes and angular foliage.

**Editor experiments only.** Headwall, independent seepage, the river reflection treatment, brighter distant soil relief and supplemental juvenile trees and streamside plants require individual review. Existing slots retain their original terrain and stand identities.

## Two woodland returns and High Corrie relief / a509b92d

**PASS in standalone Unreal** with the 23f24561 module. The added a509b92d material is an isolated water trial. WildwoodWalkF and CorrieWalkMenuB entered through F10, walked, saved with K, changed worlds with N and returned with B. Both restored the exact XY (47.71753, 3.46336 m), original canopy signatures, and all 94 and 79 observed grass tile counts. The rigid moss follows the trail wear at two of 453 and one of 474 sites. Existing bilberry stayed in both worlds.

| B return, editor | Wildwood E to F | High Corrie MenuA to MenuB |
|---|---:|---:|
| Dry draft and assets, new elapsed wall time | 167.77 ms | 383.21 ms |
| Generation remaining on game thread | 113.956 to 0.386 ms | 233.114 to 0.351 ms |
| Island build | 323.14 to 180.86 ms | 426.85 to 195.50 ms |
| Peak frame | 484.00 to 296.85 ms | 547.73 to 284.89 ms |
| Frames over 33.33 ms of 377 | 2 to 6 | 2 to 1 |

The dry draft takes a new seed and field dimensions from the validated destination. Its work overlaps loading. Departure, pawn, target, recipe, digests, river, bodies and landing remain game-thread checks. The table measures the remaining hitch, not a guaranteed reduction in total travel time.

**Experimental only.** CorriesB retained the 720 signed sections and three obstacle contacts. A separate 1 and 2 m mesh changed 6,043 vertices across 816 cells. The 314 walk and 144 remote collision checks had maximum vertical error 0.000391 cm. The retained CPU floor used 6,874,492 bytes. The forest rebuilt to 997 trees and 921 trunks. In the matched 168-frame sample at 1280 by 720 the frame p95 changed from 14.299 to 13.989 ms and game thread from 8.358 to 10.790 ms. Startup rose from 956 to 1,594 ms including 479 ms of assets, 362 ms of collision and 18 ms of relief survey. Host load and population differ. The upper wall changed slightly, with a straight material edge and smooth lower slope remaining. Keep existing save geometry.

**Windows 120 failed publication.** The final High Corrie smoke recorded the verified game outlet 0.514687362 m³/s but the release parser expected the editor value 0.514678275. Archived logs pass the corrected platform-specific flow checks and reject crossed results. The new release also requires actual moss registration. The retired package stays retired.

## High Corrie and Wildwood returns / cee33846

**PASS in standalone Unreal** through F10, Explore Verdant Valleys, W, V, D, K, N and B. CorrieWalkMenuA and WildwoodWalkE restored their exact world and saved XY with no fallback. Both registered a deer family and five squirrels. High Corrie generated 720 signed stream sections, 1,008 trees, 932 physical trunks, 14,988 ground plants, 4,674 pieces of undergrowth and 206 shrubs. The bright right slope and bare floor under trees still need work.

**Return timing** on WildwoodWalkD versus E, 94 grass tiles each. Loading moved into prefetch with 292 ms of recorded wait. Asset resolution dropped from 246.706 to 2.658 ms. Peak frame time dropped from 691.513 to 484.000 ms. Travel still hitches.

**Windows 119 failed publication.** The smoke check expected the editor canopy fingerprint. Two MSVC replay modes reproduce the distinct Windows and editor values for Wildwood. The corrected test passes the archived 119 smoke and rejects crossed fingerprints. Windows 118 remains the last verified package at this checkpoint. High Corrie Windows qualification is pending.

## Wildwood beyond Windows 118

**PASS in standalone Unreal** on the ordinary solo route at a5aa7553. Compare 118-WildwoodWalkA and D. The latter registered 1,608 trees with 1,541 physical trunks, 17,122 base roots, 7,121 smaller plants and pieces of fallen wood, and 328 shrubs. The new forest floor reads a 513 by 513 field derived from the accepted canopy. Eleven tree meshes add upper shoots and articulated broadleaf branches. 1,050 of 1,200 accepted slope sites supported the three new fractured rock shapes. The other 150 expose the underlying rock face. K, N, B restored the same landscape and location. The earlier deer retry fault improved in RoamA. The herd changed course 1.5 seconds earlier after the first obstruction.

**Performance remains open.** The matched 168-frame walk sample at 1280 by 720 had p95 frame time 12.987 to 12.316 ms, GPU 9.135 to 9.530 ms and draws 430 to 484. A separate 267-frame comparison without shots or individual animal traces (StrideD control and StrideC treatment) had p95 13.550 to 22.013 ms, 3 to 35 frames over 16.67 ms and GPU 10.212 to 8.951 ms. Host load varied. These runs do not establish a stable 60 fps. First forest asset work fell from about 202 ms to under 1 ms with preloading, but the B return still had a 247 ms asset step. The follow-up prefetch needs a new walk.

**Experimental editor views.** RoamA and RoamD show the same detached locations and approach under several simultaneous changes. Spruce tips and near duff improved. Bilberries still have large angular leaves, the long skyline remains unnaturally smooth, distant soil shows a triangular pattern and some riverbanks have a hard edge. RiverA and B agree at eight camera holds with the same physical water queries. Bright grazing reflection remains excessive. TillA breaks up the skyline, with mean 64-pixel chord departure rising from 1.04 to 5.12 pixels. CorriesA registered 1,008 trees, 932 bodies and 720 signed sections on a second geography. Its upper apron is still bare. These fresh trials have no saved-world migration or regular destination. The cameras inspect rendering, without moving the player to those sites.

## Windows 118 / 4c2f712e

PASS. The verified and published package agrees with the launcher. Ordinary Windward and seven solo destinations passed the private packaged smoke runs. Wildwood saved the same world at arrival and at X 47.718 m. Signed forest and floor counts match the standalone walk. The herd reacted at 37.542 seconds. All 18 Vale groups registered. Compare 117-WildwoodSmoke.log and 118-WildwoodSmoke.log through Tests/Verdant/ForestWalk.py, which checks publication records and 278 matching contact samples. Across 168 walking frames outside capture windows, p95 frame time increased from 11.967 to 13.602 ms, GPU time changed from 9.688 to 9.537 ms and p95 draws from 382 to 432. Four frames exceeded 16.67 ms in 118, zero in 117. No sustained 60 fps claim. This is a single 1280 × 720 pass per package.

## 118 woodland walk / 4c2f712e

PASS for 118-WildwoodWalkA, a standalone 1280 × 720 D3D12 editor walk through the solo picker, K/N/B and walking again. Restored XY (47.718, 3.463) m. Both visits have 1,608 trees and 17,122 plant roots as in 117. Catchment uses woodland and meadow values at 127,987 terrain vertices. 13,100 of those plants use the 18 new Vale forms. The undergrowth has finer blades and less red mottling in the opening. Distant flowers lost definition, spruce tops are thin, and the smooth diagonal rock face still carries repeating pale discs. One family of three deer fled on approach. Five squirrels, with natural climbs only on this route. A deer family could get stuck retrying a flank. A follow-up in e2a70c44 passed portable trials, pending native retest.

Tests/Verdant/ForestWalk.py compares the two original 117/118 WildwoodWalkA logs. 278 equal floor positions and 168 moving samples outside shot windows. Frame p95 34.679 to 12.987 ms, GPU 8.826 to 9.135 ms, draws p95 380 to 430. Different CPU availability, no inferred speedup. Three frames over 16.67 ms in 118. Synchronous tree asset time 203 and 143 ms on entry and revisit. Windows results are recorded separately. Owner visual acceptance remains open.

## Next editor comparisons

Fresh isolated Storm (4a250c54) builds on Till without changing a saved journey. Portable tests reproduce 675 signed sections, 61,809 creek nodes and 1,853 supported boulders. Ground grass follows shade and deposition in the Sward trial. Mirrored enumeration matched at 65,536 locations per surface across Drumlins, Till and Storm. Separate opt-in tests cover decomposed stone clusters, higher detail crowns, litter, low colonies and stream optics. None of those tests are ordinary 118 gameplay.

## Wildwood 117 / 46613037

PASS for the standalone 1280 × 720 D3D12 editor walk 117-WildwoodWalkA. Entered via the solo menu, changed perspective, saved at (47.718, 3.463) m, generated a different island and returned. Drumlins 845b1ddb replaced the first Uplands prototype before any Wildwood release. The earlier c28d665d atlas candidate is historical. Seven signed journeys regenerated in portable tests. The previous six and Windward retain their geography.

Both visits produced 1,608 trees in 13 forms with 1,541 physical trunks and identical placement signature 6911f098e9386a2b. The trunk component carries queries only. No original tree scatter or additive pilot. 1,566 tree sites and 16,339 of 17,122 plant roots fell outside the old opening. 665 lupines use procedural geometry. Existing river, boulder, shingle, coastal debris and surface systems remain. The fitted river passed 675 sections and zero reach mismatches.

FAIL for sustained 60 fps in this editor sample. Of 168 walking frames away from photos, 11 exceeded 33.33 ms. Frame p95 was 34.68 ms and GPU p95 was 8.83 ms. Entry and return peaked at 783 and 631 ms. The Shelf control used different geography and background load. Sparse spruce leaders, repeated pale rock discs, flat ground and a smooth diagonal skyline remain visible at shot 14. Windows 117 PASS. The packaged menu visit reproduced the forest and floor counts and saved at 47.718 m. The seven-destination Windows package was verified and published locally. No multiplayer or owner acceptance claim.

## 116 development / three Uplands journeys

Glacier Shelf, Tidal Sound and River Gorge use the original Uplands generator (54530104). The valley picker starts a new solo journey. A saved recipe selects its generator again without consulting the menu. The alternate cut on Glacier Shelf, the southwest extension and the additional regional trees are excluded. The broadleaf models vary in the opening. The island-wide spruce stand keeps the existing Uplands appearance.

| Destination | Terrain | Fitted river points | Spruces replaced in the editor study | Mixed trees | Solid trunks added | Understory added |
|---|---|---:|---:|---:|---:|---:|
| Glacier Shelf | 1d843395 | 162 | 4,270 / 5,953 | 55 | 48 | 1,010 |
| Tidal Sound | bf9257ba | 127 | 2,358 / 3,476 | 45 | 31 | 700 |
| River Gorge | 88e632a1 | 155 | 4,440 / 5,915 | 70 | 62 | 934 |

The table describes 114-Uplands205A, 207A and 222A, before the menu connection. Tests/Verdant/Journey.cpp PASS with MSVC /O2 /fp:precise and /fp:fast for all six terrain identities and rejection of crossed recipes. Tests/Verdant/CanopyPublication.py PASS for earlier visits, bad group data and the new menu order. The full route in Tests/Verdant/Cove.py uses --book Shelf, Sound or Gorge, saves after walking and strafing, leaves and returns. Standalone menu and return PASS on 03dff7b8. Windows publication pending. The Windows worker must verify every offered destination before changing the launcher. No network expansion.

116-ShelfWalkA, 116-SoundWalkA and 116-GorgeWalkA were 1280×720 standalone Development Editor runs via the real solo menu. Each entered the expected terrain, verified all mapped ground points and stream nodes, placed the listed bodies and understory and displayed 10, 10 and 11 mixed tree groups respectively. All three saved at (47.71753,3.46336) m after walking and strafing. N created a different journey, B restored the original with exact world, placement and model records. All continued walking. 116-ShelfLoadA left the front menu focused and never attempted a load. 116-ShelfLoadB used -WayfinderSkipFront on the same private profile. L then B in a fresh process restored the same identity, location and display, with identical save file hashes. Windows 116 dispatched at 03dff7b8. The high shelf wall still looks too smooth. Some conifers are sparse, several crowns have angular leaf clusters and river access is beyond the opening walk.

Across 168 walking frames per route outside capture windows, frame p95 was 12.84 / 12.93 / 11.86 ms and GPU p95 was 11.76 / 11.99 / 11.45 ms respectively. Entry peaked at 304 / 308 / 298 ms, return at 421 / 309 / 391 ms. Treat the travel hitches separately from steady movement. No multiplayer trial.

## 115 / varied solo woodland / Windows PASS

Windows 115 at b90a3d10 passed all three menu walks and saves after 47.718 m. Request, receipt, verification, publication and launcher matched. The Windows builds displayed 5, 9 and 10 groups in Cove, Birch and Bluff with no skipped trees. The local comparison viewer includes 403 frames through the three 116 editor walks.

115-BluffWalkA and 115-BirchWalkA used the ordinary solo book menu with no experimental tree switch. Both reproduced the original parent placements, physical trunks and all new groups on entry and return after K, N and B. Use Tests/Verdant/Cove.py --ordinary-variety --variety-control with 114-BluffWalkA or 113-BirchWalkA respectively. Add --cancel on Bluff. The canopy buttons in Local/VerdantField.html use these comparisons. The viewer now covers 325 original frames.

On 168 walking frames per arm outside capture windows, Birch p95 was 11.58 ms, Bluff p95 was 13.84 ms. Bluff frames 850–852 exceeded 16.67 ms, peaking at 26.15 ms. GPU p95 on Bluff was 10.94 ms. The earlier trial had no slow frames in this window. Attribution is unresolved. Some bare trunks, broad leaf clusters and repeated cliff details remain visible.

### Fresh editor studies outside the menu

Connected.cpp reproduced 170 opening trees and 533 additional proposals over 44 patches per geography. For 205 alone, UplandStand.cpp replayed 16 tiles in both orders with 17 trees, 12 proposed bodies and 271 herbs. StageUpland compiled in the editor. The paired -UplandLook route with and without -UplandStand in Tests/Verdant/UplandLook.py is pending. It faces southwest because the eastbound walk misses the new trees.

A separate -ValleyRavines study uses -ValleyUplands -ValleySeed=205 and the same terrain and surface settings, with ValleyPilot, ValleyForest and UplandStand omitted on both arms. The portable Ravines.cpp comparison passed with 168 lowered and 151 raised points, at most 3.53 m change, 755 stream sections and 0.387033095 m³/s outlet. The new digest 2d098083 cannot reuse the original woodland permit. This terrain change still needs native compilation and matched images.

### Earlier controlled canopy trial

The five additional maple and birch meshes are selected deterministically by tree ID for Birch Strand and Amber Bluff. Turning off bCoveVariety restores the five original display groups. Placement, wind, save identity and physical trunks remain unchanged. The setting requires bCoveCrowns. The older Cove keeps its original tree meshes.

The editor trial compared 168 walking frames per arm outside screenshot windows. Birch Strand increased from 5 to 9 groups and median draws from 335 to 347. Walking frame p95 rose from 12.18 to 12.33 ms. Amber Bluff increased from 5 to 10 groups and 308 to 325 draws. Frame p95 rose from 11.27 to 11.37 ms. First canopy readiness increased from 0.493 to 0.653 seconds on Birch and 0.507 to 0.912 on Bluff. World changes can still take over 300 ms.

The new Windows display path passed MSVC syntax checking. CanopyPublication.py replayed the editor log excerpts and rejected missing, doubled, substituted and empty groups. These are parser tests. The ordinary editor checks are recorded above.

## 114 / Verdant Valleys and Uplands / UE 5.9

Windows 113 FAIL. Creek.cpp used the passage header outside an editor-only include. Revision 4178896a corrects that boundary. Editor compilation and Windows syntax checks passed. Windows 114 dispatched at 40f5f726. The release requires all three solo valley checks. The last confirmed Windows build at dispatch was 112.

**Windows 114 PASS**. The launch record, slot, publication and verification all match 40f5f726. Each of the three Windows smoke runs opened the book, selected the named valley, walked 47.718 m and saved. All three use Fracture. The 114 Windows canopy still uses five mixed groups. Compare view 12 of the three Windows walks in Local/VerdantField.html. Each menu choice creates a new solo journey. A Windows restart and multiplayer in these valleys remain untested.

| Solo valley | Spruce appearances replaced | Mixed trees | Extra physical trunks | Additional understory |
|---|---:|---:|---:|---:|
| Verdant Cove | 3,896 / 5,395 | 28 | 23 | 872 |
| Birch Strand | 4,136 / 5,186 | 48 | 41 | 761 |
| Amber Bluff | 3,662 / 5,117 | 26 | 24 | 776 |

Standalone editor PASS at 40f5f726. 114-BluffWalkA canceled, reopened and selected Amber Bluff, walked, saved with K and returned with B after N. The original five tree groups remain the 114 defaults. Experimental 114-BluffWalkB and 114-BirchWalkB added five maple and birch meshes across the two valleys. Compared with 114-BluffWalkA and 113-BirchWalkA, both retained every parent tree pose on arrival and return. The more varied crowns keep the beach visible. Some trunks remain unnaturally straight.

Separate Uplands trials passed Tests/Verdant/Genesis.py on 114-Uplands205A, 207A and 222A. Each covered a 47.7 m walk with V, 871 floor samples and a fitted stream. These three geographies have no menu entry, persistence or multiplayer qualification.

| Editor landscape | Mixed trees | Physical trunks among them | Extra herbs | Stream sections | Walking frame / GPU p95 (ms) |
|---|---:|---:|---:|---:|---:|
| Glacial bench | 55 | 48 | 1,010 | 755 | 13.54 / 12.51 |
| Open estuary | 45 | 31 | 700 | 565 | 12.18 / 11.47 |
| River trough | 70 | 62 | 934 | 725 | 13.09 / 12.08 |

These counts describe the opening woodland. The surrounding forest still shares the existing placement system. The timings cover 168 frames at 1280 × 720 per walk, excluding screenshot windows. The glacial wall still looks smooth and the estuary exposes sparse tops. Local/VerdantAtlas.html compares the seven generated elevation grids. Local/VerdantField.html compares 299 captures across 23 walks. The optional terrain atlas woodland layer plots the 170 opening trees and 533 further offline proposals separately across the three experimental landscapes.

## 113 / three solo valleys / UE 5.9 standalone editor PASS

F10 → Explore Verdant Valleys → Verdant Cove, Birch Strand or Amber Bluff → Return to the world. Cancel starts focused. Use K on dry ground before leaving to preserve your current position. Each choice starts a fresh journey in a repeatable landscape. N and older journeys keep their prior generation. Walk toward the coast and tap V after two seconds. Compare Birch Strand’s shaded approach with the open meadow and right-hand cliff of Amber Bluff at view 12 in Local/VerdantField.html. The viewer checks 182 original frames across 14 walks.

113-CoveWalkA, BirchWalkA and BluffWalkA at 264fc06a selected the actual solo book entries without a forced terrain flag. K saved the inland turn. N created a different journey and B returned to the saved position. The new choices match the two terrain and planting rows below. The warning about losing unsaved progress could disappear on focus. Revision 73e4d959 keeps that warning visible and adds a Windows smoke walk for each valley before publication.

113-BluffWalkB at 73e4d959 activated Cancel, reopened the picker and completed the same walk. 113-BluffLoadB reopened the saved waymarks in a fresh process, reproduced the position and planting, and continued moving. All three save hashes were unchanged. Combined SHA-256 was 99a52389f5b27f3c0e864b32268f8422a887d5b6c257559f6cc738a42da98680. Verify with Tests/Verdant/Cove.py --cancel --book Bluff and the menu log, profile, restart log and digest. The release worker accepted 73e4d959 with all three Windows checks enabled after a UTF-8 retry. Windows 113 remains unverified at dispatch. Solo coverage only.

Fidelity kept the visible warning and flagged repeated tree crowns against the sea. Optimization measured walking frame/GPU p95 of 11.27/10.68 ms on 168 editor frames outside screenshots at 1280 × 720. Entering, N and B peaked at 305, 356 and 326 ms. Large world changes still hitch. The next experimental maple and birch silhouettes are separate from 113.


## 113 development / 9a807b3b / editor only

Windows 112 remains the playable release. For the earlier change in Windward, Local/BeforeVerdant.html compares 204 original 105 and 109 Windows captures with identical inputs and 487 matching floor positions. Local/VerdantField.html includes the published 112 walk and the two new private trials. Each trial uses the same camera commands in a different geography.

113-Menu31A and 113-Menu109A passed the solo book route with K, N, B and resumed movement. 113-Restart31A and 113-Restart109A also passed after exiting and relaunching. L then B restored the expected world, position and plant poses, with unchanged save file hashes. Crossed passage checks rejected the wrong terrain. The private passage selections rely on separate test saves. No published map or old journey was converted. Each world retained its own fitted river obstacle, wildlife, opening plant and tree hashes across the two visits. Verify the logs with Tests/Verdant/Cove.py --detail --passage 31 or 109.

| Trial | Terrain | Fitted points | Spruce replacements | Mixed trees / solid | Understory | Walk frame / GPU p95 |
|---|---|---:|---:|---:|---:|---:|
| A, birch approach | d18624af | 129 | 4,136 of 5,186 | 48 / 41 | 761 | 12.59 / 11.54 ms |
| B, grass approach | 0aeba0a3 | 137 | 3,662 of 5,117 | 26 / 24 | 776 | 11.53 / 11.10 ms |

The 168 clean walking frames per arm at 1280 × 720 exclude capture windows. Entry peaked at 286 and 309 ms. Return peaked at 343 and 381 ms. The broadleaf silhouettes in B still repeat, especially in views 14 and 19. Different geography precludes attributing timings to an individual change.

113-WindwardBaseA and 113-WindwardCloseA passed Forest.py --close with 871 matching floor records and 13 views. The new five-level meshes have 56,143, 56,800 and 39,309 triangles at their highest detail. The visible difference at shot 7 is small. That frame had equal primitive counts, so the closest level is unconfirmed. Close GPU p95 rose from 11.09 to 12.33 ms over 48 samples. Keep the original default.

113-WestBaseA and 113-WestLiveA failed strict camera matching. All 16 pawn positions matched. The maximum eye difference was 1.17 cm and pitch differed by up to 0.272 degrees. Initial placement logs arrived in different order with identical contents. The extension registered 17 trees, 15 physical trunks and 605 plants with the expected three hashes. Frame p99 increased from 16.42 to 48.28 ms. Hold for investigation.

113-SupportsA failed strict replay. 21,012 records yielded 735 exclusion boxes and the same shape hash on both visits. The 3,249 contacts had one wet point on entry and none on return. The combined checksum includes wet state. Separate static elevation and time-dependent water observations before concluding whether any floor changed. No terrain detail or physical change was enabled.

113-SupportsB at 14cced0a passed the repeat walk, collection and return. The 735 boxes retained shape a4eb1e55. All 3,249 ground heights matched on return with checksum 1d2aa4f3. The time-varying water checksum changed from cdbac59e to 46f01ea2. Confluence reported one wet sample at (100, −4) m and −5 cm elevation in the outer survey collar, dry on return. The guard rejects a channel, unknown water or a wet reading at or above the 120 cm inland cutoff. The checker reconstructs the separate water checksum from the logged positions. 13 synthetic cases passed. Capture peak was 0.156 ms. Full external occupancy, a mesh swap and collision changes remain untested.

113-Menu109Soil and 113-Menu109Humus at a5b5c92f passed Tests/Verdant/CoveSoil.py. Both editor walks matched 400 floor positions, terrain, stream, creature sites, trees, saved return position and capture settings. Compare Ground trial in Local/VerdantField.html. In the dry centre path at shots 11 and 14 the standard deviation of display red minus green fell from 7.52 to 4.66 and 5.76 to 2.93. Median brightness increased by 2.12 and 1.79 on a 255-point scale. The change is subtle. Over 168 walking frames at 1280 × 720, frame p95 moved from 11.46 to 12.92 ms and GPU p95 from 10.89 to 11.26 ms. Candidate frame p99 reached 17.43 ms. Keep this material in editor review. No release change.

## Cove 112 / 14a1cd47 / standalone editor and packaged Windows PASS

### WHAT YOU WILL NOTICE IN THE GAME

In solo Windward use K on dry ground to save your spot. Choose F10 → Explore Verdant Cove, confirm and select Return to the world. Hold W toward the coast and tap V after two seconds. Watch the lower maple fork at left and the spruce against the sea. Rock joints become more visible across the cliff on the right. The slope around the single large stone still looks smooth. The shape of the land, river, tree locations and older journeys are preserved. The two visual settings are independent.

Use Local/VerdantField.html on the test machine. New valley compares the 109 Windward editor route with 112 on Windows. The Windows button compares packaged 111 and 112. Choose 111 editor on the left and 112 combined editor on the right for the matched walk. View 12 shows the change. The isolated 112-CrownsA and 112-FractureA arms at 2be78760 passed on their own. 112-CoveMenuA at 14a1cd47 used both defaults. Tests/Verdant/CoveDetail.py matched 400 floor samples, plant and wildlife placement receipts, water, input and capture context to 111-CoveMenuA. Tests/Verdant/Cove.py --detail verified K, N, B and resuming movement at the saved location after returning. The previous editor restart remains separate.

At 1280 × 720 the 168 walking frames outside shot windows gave frame p95 12.43 → 12.68 ms and GPU p95 11.89 → 11.89 ms. Median draws held at 339. Switching worlds still hitches. Entering Cove peaked at 269 ms and B at 323 ms in this run. These are short editor measurements. Windows 112 passed both Windward and Cove smoke checks. The request, slot, verification, publication and launcher records all identify 14a1cd47. The packaged walk showed all three updated spruce forms across 3,896 of 5,395 forest locations, the revised maple, 28 mixed trees, 872 understory placements and the Fracture ground material. The same 168-frame window in packaged 111 and 112 measured frame p95 11.78 → 12.86 ms and GPU p95 11.26 → 11.60 ms. Entering Cove peaked at 618 → 673 ms. Timing covers one short solo walk per build at 1280 × 720. No packaged restart or multiplayer claim.

112-Passage31A and 112-Passage109A passed as isolated editor tests only. These new Cove variants produced 65,600 and 125,824 m² basins and outlet rates of 0.563696 and 0.380302 m³/s, checked over 590 and 630 sections respectively. Each walk covered 47.718 m. The menu still offers only the established Cove. 112-WestLiveA retained the opening with no extension. The corrected two-group shingle and boulder check awaits a new paired test. Close spruce meshes entered Core separately at 2d309c5b after the 112 snapshot. Their five detail levels passed authoring verification and remain outside normal play.

## Verdant Cove 111 / e156c11d / Windows PASS, 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

Windward still opens on familiar ground. In solo play use K on dry ground to save your spot. Choose **Explore Verdant Cove** in the book or F10, confirm and select **Return to the world**. Walk toward the sea with W and tap V after two seconds. A mixed stand opens onto flowers and a steep headland on the right. The 13 matched editor views in Local/Cove111.html compare this walk with Windward 109. View 12 shows the biggest change. The rock face is still smooth, some spruce tops look bare and the maple has a visible gap between layers of foliage.

The Windows launcher, slot, request, publication and verification records match e156c11d. 111-CoveSmoke passed both river comparisons (80,321 and 63,505 vertices), opened Cove from the book, walked 47.718 m and saved. Local/Cove111Windows.html compares the 109 editor walk and 111 Windows game at the same 13 shot commands. View 12 shows the new cliff. These are different terrains. The Windows and editor opening plant IDs agree. The exact transform hashes of the physical trees differ between targets, under investigation. No cross-target or multiplayer equivalence claim.

At 1280 × 720 on an RTX 5070 Laptop GPU, the 168 walking frames outside the capture windows had median/p95 frame times of 10.31/11.78 ms, GPU 9.80/11.26 ms and game thread 5.39/6.50 ms. Median draw calls were 339. The change of world peaked at 618 ms per frame. This short fixed-step test does not establish sustained performance. The separate cold restart was in the editor.

The terrain and planting counts below apply to 111. The menu offers one repeatable v8 geography. N and older journeys retain their prior generation. The 1 m terrain study, higher resolution spruce, western mixed stands and alternative cliff material are outside this release. Cove multiplayer is untested.

110-CoveSmoke reached 47.718 m and wrote both waymarks but failed exact projection agreement on 309 of 63,505 Cove river vertices. Windward had 321 differences. The package was retired without publication. The editor compiled with precise floating point and the game allowed reassociation. Tests/Verdant/CoveReach.cpp reproduced 1,215 differences on 108,489 comparison samples using the game flags. Precise projection and segment terms reduced this to zero under both settings. The bitwise comparison is unchanged.

111-CoveMenuA and 111-CoveRestartA passed in standalone UE 5.9. The player returned within 1 cm of the saved spot, the three save files matched their original hashes and all seven channel checks had zero differences. At 1280 × 720 frame/GPU p95 was 12.97/12.26 ms standing and 12.43/11.89 ms walking over 168 frames excluding shots and their neighbors. B peaked at 360 ms. World changes can hitch. These are short editor runs.

## Verdant Cove 110 / 642b9a75 / standalone editor PASS, Windows FAIL

### WHAT YOU WILL NOTICE IN THE GAME

From the opening book or F10 in Windward solo play, select **Explore Verdant Cove**, confirm, then **Return to the world**. A new arrival waymark is saved. K saves the old position first if desired. Keep looking ahead and walk with W toward the water. Tap V after two seconds. Watch the change from mixed woodland to a flowered opening between steep rock faces. Compare it with the same walk in Windward using Local/Cove110.html on the test machine. All 17 input and shot commands line up across 13 pairs. Lighting time and ground elevations differ.

This is one reproducible new geography, with a distinct journey ID for each visit created from the menu. N still generates ordinary islands. Existing waymarks retain their recipe. The new 4 m base grid feeds the fitted river, 1,542 supported boulders and moisture and rock fields on 129,673 mesh points. The forest replaces 3,896 of 5,395 existing conifer appearances. The 96-tile opening area adds 8 red spruce, 10 sugar maples, 10 paper birches, 23 solid trunks in total and 872 understory placements. The wildlife survey reported seven shoals. This does not establish every animal was sighted. No new multiplayer claim.

110-CoveRestartA and B rejected an intact save. The drainage cost read an uninitialized outlet offset. Tests/Verdant/CoveFlow.cpp reproduces the missing channel with an invalid endpoint and verifies 130 fitted points after initialization. Drainage, Bends and Discharge passed. 110-CoveRestartC opened the original unchanged private saves with L and B, restored the requested spot within 1 cm at (47.718, 3.463) m and continued 8.84 m. Tests/Verdant/Cove.py checked the three file names and hashes against 110-CoveMenuA. Fresh 110-CoveMenuC repeated the Slate menu, W, V, D, K, N and B route. Both returned with no fallback, 63,505 verified reach vertices, zero mismatches and 0.515194 cubic metres per second at the outlet.

At 1280 x 720 on MenuC, frame and GPU p95 were 12.81 and 12.25 ms standing (700-819), 12.56 and 11.91 ms walking (168 frames excluding captures and four neighbors on each side). World changes peaked at 287 and 350 ms. RestartC took 2.18 real seconds to return after B in a fixed-step test. Briefly held movement, smooth cliff faces, thin crowns and repetitive branch shapes remain. A finer terrain grid and wider ecological population are still experimental. Windows publication requires both Windward and Cove smoke checks.

## Windward 109 · Windows PASS · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

From Windward's starting view, hold W toward the sea and tap V after three seconds. Watch the trees on the right as the view opens into the meadow. Look up at the broken tops, leaning trees and spaces between branches. Some crowns look too sparse, particularly against the sky. The expanded forest uses the same trunk positions, collision and island terrain.

The published, verified, launcher and slot records match 287ecce6. The packaged automatic walk covered 68.44 m. The new forest became visible at frame 251. On the capture machine compare Local/Windward109.html for the paired video and Local/Verdant.html#game for stills. The 108 and 109 Windows recordings match all 487 floor samples and 204 capture commands over 31.055 m. The GPU p95 in 56 stationary pre-capture frames at 1280 × 720 rose from 13.48 to 14.59 ms. Frame p95 changed from 15.44 to 15.49 ms. These short measurements do not establish a sustained frame rate. The first packaged test also spent about 41 seconds closing after the window was destroyed, with graphics pipeline waits logged.

At 287ecce6 (runtime aba59382), the standalone editor walk changed 46 fitted red spruce to 6,497 across the original standalone Windward island. Spire, Gale and Break account for 3,227, 2,353 and 917 trees. Another 1,169 retain the fir mesh where the roots could not be verified against the ground. All 7,666 physical trunks and 296 additional plants remain. The closest authored forms have 21,296, 21,545 and 15,812 triangles respectively against the fir's 21,108 source triangles. The improvements are in structure, variation and coverage. The 4 m base terrain grid is unchanged.

109-WindwardOriginal and 109-WindwardForest matched 871 floor samples, 17 input and capture commands, channel obstacle and discharge over 47.718 m. At 1280 × 720, GPU p95 for 120 stationary frames went from 12.58 to 13.04 ms. For 168 walking frames excluding captures and four adjacent frames on either side it went from 12.66 to 11.85 ms. The separate 130-view PIE pair matched weather, position and ford. Its ford GPU p95 increased from 15.85 to 17.36 ms, above 16.67 ms. One pair per route. No new co-op or legacy save qualification.

For comparison, 109-WoodlandA and 109-ForestD on the experimental cove preserved the 28 mixed trees, 23 additional collision bodies and 872 understory additions. The second arm changed 3,896 of 5,395 existing tree appearances. The local Verdant.html viewer includes both editor walks and a direct comparison of the two terrain recipes, with identical horizontal travel and different elevations. Windows still uses recipe 7. The separate 6272b862 editor experiment restricts recipe 8 travel to disposable CoveProbe waymarks near the centre of the opening track. No migration or general recipe 8 save support.

## Cove return · isolated Unreal Editor PASS · 10926827

110-CoveSaveA used W and K on dry ground at 19.588 m, N to create a separate revision 7 island, B to return to the Cove and W to continue. After a process restart 110-CoveLoadA used L, B and W with the same two files. Tests/Verdant/Return.py verified unchanged filenames and bytes, world IDs, actual landing within 1 cm, movement after return, 3,896 fitted spruce, five mixed group transforms, 23 additional trunks and 872 understory placements. Both returns reproduced the 84,064 m² watershed and the 0.318 to 0.515 m³/s flow with zero fitted reach mismatches. The four foreground rock slots matched on all four builds of the cove.

Returning rebuilt the island synchronously in 217 and 244 ms before the additional trees arrived. The placement test covers one dry position on the protected centreline only. Arbitrary landings near deferred collision bodies, other seeds and co-op are unverified. This experiment leaves Windows 109 and normal waymark files unchanged.

## Mixed woodland pilot · 91db2937 · Unreal Editor standalone only

109-WoodlandBaseA and 109-WoodlandA used the revised 13780f7c cove, MI_Escarpment and the same loose stone support rule. Both walked 47.718 m with identical inputs, 871 matching floor records, the same fitted channel obstacle and 0.515194 m³/s outlet flow. The rim and slope tests retained 1,542 of the original 3,557 boulders. One isolated rock still reads poorly against the cliff.

With ValleyPilot enabled in the disposable world, all 96 tiles resolved. The existing 5,395 trees remained. Five forms added eight red spruce, ten sugar maples and ten paper birches. Twenty-three have registered collision bodies and five are decorative. All five groups were visible before the walk. The existing stand writer added 872 understory plants. No whole-island replacement, path obstruction test outside this walk, save or network qualification.

At 1280 × 720, stationary frames 300–419 had median draw calls 254 → 295, median GPU 11.64 → 11.91 ms and GPU p95 13.07 → 13.81 ms. Frame time p95 rose 16.06 → 20.52 ms. A 116.4 ms frame coincided with a render thread wait. Cause unresolved. Hold promotion for performance and visual work. Some broadleaf crowns repeat and several exposed spruce look bare. Local comparison in Verdant.html, Forest 0–12. The Genesis.py --woodland check reads the control and trial logs in that order.

## Fresh valley experiment · Unreal Editor only · 18 December 2026

Windows 108 remains the playable release. The following tests used disposable standalone worlds with no save migration. The ordinary generator stays at revision 7. Fresh-world persistence, wildlife placement, full ecological replacement and multiplayer for revision 8 are unverified.

Using the native code at 560f9721, three independent worlds passed the 47.718 m W and V walk and the fitted channel check with zero mismatches. Each had 583 floor samples and 13 captures. The first valley changed elevation by more than 1 m at 49,625 of 66,049 samples, including submerged points. That comparison uses the same seed on the 4 m grid. It does not demonstrate finer terrain resolution. The first and second rows below use identical drainage inputs apart from the terrain change. Flow values are from the engine with the placed rocks included.

| Walk | Terrain digest | Fitted stream | Catchment | Spring to outlet |
|---|---|---:|---:|---:|
| 109-Valley1166A | ed5ba057 | 206.84 m | 86,848 m² | 0.299 → 0.513 m³/s |
| 109-CoveWalkA at 06b2f16d | 13780f7c | 206.84 m | 84,064 m² | 0.318 → 0.515 m³/s |
| 109-Valley31A | 03ce88fa | 206.71 m | 66,640 m² | 0.350 → 0.576 m³/s |
| 109-Valley109A | 29f974d6 | 215.72 m | 127,792 m² | 0.219 → 0.379 m³/s |

109-SurveyOldA and 109-SurveyNewA matched all 39 camera and weather records across three aerial paths. 109-SubstrateA and 109-SurveyWetA at da53c3f9 added watershed shading on the first valley. The engine populated both additional material channels on all 129,673 emitted ground vertices and verified the bound material in PIE. Across three stationary 40-frame samples, GPU p95 ranged from 7.285–9.303 ms before and 7.586–8.240 ms after. These short samples include different builds. The cliff still showed drawn lines and isolated stones. 109-CoveSurveyA also matched the 39 camera and weather records. The later cove opens ledges for trees but leaves smooth areas. Terrain generation remains synchronous during initial loading. The original three worlds took 65–86 ms for the generator alone.

The new maple and paper birch families passed native asset checks. The 1,252 tree and 20,510 understory proposals for ed5ba057 come from a portable fixture. The engine runs above still use the original stand placement. Do not reuse these proposals for 13780f7c.

## Windward 108 · Windows PASS · 18 December 2026

3574e49d enables the corrected spruce and 296 decorative plants on the original standalone Windward. Windows Development published and verified on 3574e49d. Unreal Editor standalone PASS on a fresh profile with W and V, 31.055 m and 204 captures. All 46 spruce were ready before the walk. The 7,666 physical tree transforms and v7 terrain digest 84a44bd3 remain unchanged. No new multiplayer or old save qualification.

From the initial path, look at the exposed roots and broken lower branches. The three new spruce forms have 15,812 to 21,545 triangles at their closest level and four authored levels apiece. The 72 m trail has 216 additional plants, with 21 more around the ford and 59 in the meadow. The remaining 7,620 firs retain the original mesh.

At 7396c862, 108-ValleyBaseA and TrailA matched all 130 reference views, weather, ford samples, channel count and tree transforms. This comparison starts from the 107 editor baseline. At 1280 × 720, 400 pre-capture stationary samples per arm gave frame p95 15.162 to 16.231 ms and GPU p95 14.425 to 15.031 ms. Ford GPU p95 increased from 15.693 to 17.108 ms. One matched run, no sustained frame rate claim. Some angular roots and detached shoots remain.

Separate BaseA and RockA views matched. The new bedrock and both outcrops remain disabled because of distant tiling and uneven frame times. LiveA alone had 150 channel contacts at landscape completion versus 149 in the other runs and failed strict comparison. Its three fixed-time ford sections matched. Do not use it for performance qualification.

### WHAT YOU WILL NOTICE IN THE GAME

From Windward's opening view hold W and press V about three seconds in. Check the roots and low branch stubs beside the path. Keep going for 44 to 72 metres to see the meadow clusters. From the start, hold S and A together for two seconds, then A toward the ford to see the planted banks.

Windows 106 (1e49d944) and 108 (3574e49d) matched 487 floor samples, 204 shots and input timing over 31.055 m in 106-Meadow106 and 108-Meadow108. Compare the paired recordings in Local/Windward108.html on the capture machine. At 1280 x 720, 56 pre-capture frames had median GPU time 10.810 to 11.443 ms, GPU p95 11.865 to 13.478 ms and median draw calls 320 to 339. The short stationary sample includes startup work. Neither it nor the 24 Hz footage establishes sustained performance.

## Windward 107 · Windows smoke FAIL · 18 December 2026

The packaged run assembled all 46 spruce but never switched to them by frame 481. The worker retired the candidate and retained 106. The next candidate requests pipeline preparation priority for every hidden group and records separate tree and pipeline readiness. Windows must still show all groups before publication.

81ae86c1 followed 106. The editor camera followed the opening path. Original Windward solo retains all 7,666 physical tree positions. Spire, Gale and Break spruce replaced 17, 18 and 11 visual forms in the editor. The 72 m corridor supplied 216 plants in place of the 24 from 106. No change to water, terrain, marks or persistent IDs.

107-ValleyBaseC and LiveC used the same 0fe3720f runtime with explicit controls. All 104 pairs matched camera, clock, weather and river checks. At 1280 by 720 the 320 stationary samples per arm gave frame p95 of 15.34 and 15.87 ms, GPU 14.86 and 15.43 ms. V05 frame p95 increased from 15.52 to 17.20 ms. Four of 40 candidate samples exceeded 16.67 ms. No sustained rate claim. Roots remain angular, particularly on the left of the trail. The separate 107-MeadowEditor on the selected defaults matched the ordered plant and pose checks. Player priority interrupted the review at 27.35 m with 160 images. Lease 75, partial evidence only.

## Windward 106 · Clearing, wind and water · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

- Follow the starting path with W. Switch with V to see the added clearing plants, forest soil and new stone surfaces up close. In standalone play on the original Windward, the new ground changes use the existing terrain, streambed and tree positions.
- Walk through the pink fireweed. Eleven plant groups respond to wind and contact. Try Y to compare calm and windy conditions. Moss, wood, litter and stone stay rigid.
- Wade into the stream near a trout and follow its escape. Walk on to the beach to see three more wood shapes and three more stone groups.

Windows Development 106 at 1e49d944, UE 5.9.0, passed the packaged 34.04 m input and smoke test on 84a44bd3. All five publication records agree. The single clearing offered 24 plants in 0.633 ms. Landscape reported a peak placement step of 5.340 ms and a 9.77 s cold arrival in that test. These are setup measurements. First-person views can still show angular petals.

105 and 106 Windows ran a matching 31.055 m W and V route. 204 images per run, all 487 floor records identical. The 56 stationary frames before the first capture gave median frame times of 12.35 and 14.05 ms, p95 of 14.03 and 22.85 ms. GPU p95 fell from 13.23 to 11.87 ms. Profiler processing and CPU availability changed substantially. This single pair does not isolate a rendering cost or establish an improvement.

Controlled PIE 106-ResponseB on the same revision logged 36 nearby footprint samples and clearance of the print buffer, all six shore groups and two placements directly on one tracked fish. Separation after one second reached 3.02 and 3.15 m. All 11,127 pool checks were valid. Narrow reaches can still block an escape. The editor walkthrough and contact test did not request ReachAudit. The separate packaged test did and confirmed 685 sections and 0.39502 m³/s outlet flow. No new network qualification. Match both peers for the updated animal movement data.

The 104 paired shots from the earlier four-layer study include experimental spruce and shelf geometry. Those two additions remain disabled in 106. The first spruce obstructed the camera and raised held forest GPU p95 by 5.89 ms. Revised needles, shelf and wider vegetation require a fresh comparison.

## Windward 105 · Wardrobe and coastal turns · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

- In third person open F10 → Wardrobe. Try Appearance, Clothing or My outfits. Save an outfit, wear a second one, switch back, or use Escape to discard a preview. Use V outside the book and hold Left Alt to look around.
- Walk east down the opening track to the shore. Watch gulls change the direction of their turns over successive passes. Look for flowers and oat heads beside the clearing.

Editor PASS with c905ea61 game inputs retained through 3bae1ae0. 105-FitWalkA and RestartA covered 28.92 m then 13.72 m with the same private file hash. Minimum hat clearance 37.60 px across three angles at 1440 × 900. BookRoute-editor-J passed 32 key events, including cancelling a fitting without saving and returning to the journal. 105-GullsA recorded 432 views at 6 Hz over 72 seconds. All 18 observed gulls banked both ways, flock mates still share patterns. Playback is for paths, not wing timing. Landscape peak work 3.529 and 3.064 ms under capture, not a frame rate test. No internet pair claim. Windows Development 105 PASS at 5bb9cf6c. The launch, slot, verified and published records match. The offscreen movement test reached 34.04 m and found 33 wildlife groups. Landscape completed 17,681 instances across 18 groups with 7,666 original spruce transforms. Peak placement step 1.847 ms. Dry fitted discharge was 0.333236, 0.360270 and 0.395023 m³/s at the source, middle and outlet. Shutdown took another 49 seconds after the exit request. This test did not exercise Wardrobe in the package. Verdant camera stations are a review tool, not new scenery.

## Windward 104 · Upstream and downstream · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

- Look into the channel from the ford. Watch a trout against one rock. It can swim past the next feeding spot, turn back upstream or pause against the current. Fish sense approaches where they are swimming. Narrow shallows still limit some groups to short trips.
- Nearby grass, ferns and flowers begin filling the clearing while the more distant forest floor and shingle are still loading. Original trees and the watershed are unchanged.

### Unreal checks

- PASS Win64 Development Editor b3d49544. In 104-SwimLivingA the same 39.71 m walk as 103-LayerLivingA produced 93 stills including the same 80 frame numbers. Tests/Wildlife/TravelLog.py matched nine individual trout with at least eight common seconds of observations. Median horizontal span rose from 2.87 to 5.53 m. The longest rose from 4.58 to 10.77 m. These are maximum separations between observed positions, not distances travelled.
- PASS 104-ReachA. An editor camera above the creek followed one shoal in place for 18 simulation seconds. All 216 sampled frames decoded. The six extreme points on each of three submitted meshes were checked 108 times. Smallest bed and surface clearances were 13.671 and 3.946 cm. This samples one shoal, not all terrain or every frame.
- PASS initial planting. Fescue appeared in the log at frame 26 and ferns at 31, previously 128 and 117. All 18 groups completed at 139 versus 137 previously. Total 17,681 decorative instances, 7,666 original query trees. No overall load time claim. A branch can still fill the camera when backing through the clearing in either build.
- Packaged 103 also passed a second ordinary Windows walk over 22.87 m with held free look and two V switches. Both returned to the original heading. Internet play remains untested.

### Windows publication · PASS

Play selects 104 at [b3d49544](https://github.com/Kgray44/The-Unwritten-Lands/commit/b3d49544b3a0bf908eed1661229437d02ef58339). The request, receipt, verification, publication and Play pointer matched. The packaged walk reached 34.04 m on Windward 84a44bd3 with 33 wildlife groups, both camera systems and 395 L/s at the outlet. Initial fescue and fern batches registered at frames 18 and 23. Full cover finished at 231 with 17,681 decorations in 18 groups. In this launch the first fescue took 6.92 seconds of wall time and complete planting took 10.64 seconds. The earlier fish measurements are from the two editor walks. Slots 101 through 104 remain, including 103 for rollback.

## Windward 103 · From spring to sea · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

- Walk downhill from the clearing. At the ford, look upstream along the riffles, then follow the creek toward the beach. Watch streaks move through the faster centre and peel back around the boulder. Water from connected hillsides joins the channel along its banks. **R** still controls rain for the host.
- Look under the trees and around the shore for new ferns, wildflowers, reeds, rock outcrops, beach wrack and patches of valley mist. The ground layer fills in during the first seconds. The original spruce stand remains visible and physical. Replacement crowns and the offshore arch are still separate experiments.
- Approach a brush rabbit, follow it and then give it space. It can flee again and browse near the new refuge. Thrushes fly to checked landing places. Watch trout pause, turn and swim between feeding spots. Look out over the beach for gulls making longer passes at different distances offshore. These animals use bounded habitats. They can revisit places.
- Hold **Left Alt** while walking, look to the side, press **V** and release Alt. Check the direction of travel through first and third person. Look down during a shallow crossing to see the camera settle with wet steps.
- Watch Wren's feet on uneven ground, glance around at rest, or try **E → Field actions** with a willing partner a metre away. The explorer making a high five or handshake offer leads the reach. Use matching builds for the changed pose and wildlife state.

### Evidence and limits

- Development Editor 1bd5e9ee, DLL 27DBBD66. Recorded route 103-RunoffLiveA across 132 Windward sections. The 5,424 m² catchment routes 339 dry grid cells through the terrain's steepest valid descent to the original stream trace. Base supply 0.333236 m³/s plus 0.061788 lateral reaches the outlet at 0.395023 m³/s after rounding. Distributed inflow is a model of the watershed. It includes no explicit tributary mesh, erosion or finite groundwater store. The dry weather inlet and specific yield are tuning values. Rendering uses the same velocity unit for primary drift. Secondary shading still uses the normalized speed.
- The v7 Windward C++ replay includes the surveyed boulder. The median fastest lane across 132 sampling points on slopes at least 20% rose from 1.731 to 3.147 m/s. Independent 103-strip flux integration had 0.90% mean absolute error, 18.65% worst local error. Unreal sampled 28,566 wet faces, no reversed encoding and 48 solid contacts brought to rest. These are not field measurements.
- The combined editor displayed 17,523 decorative placements in 18 groups, five mist sites and 7,666 original visible query trees. No new physical bodies. The separate mixed-forest test hit 7/16 centred short rays on both original and replacement even though all 16 capsule sweeps passed. Mixed forest remains disabled.
- LW03-ChaseA recorded ten planned escape legs totalling 18 m, then five more over 9 m with pressure from the opposite side, then two undisturbed feeding moves by the same rabbit. Thrush 3247237864 landed 10.94 m away and later relocated again. In 103-RunoffLiveA an individual trout ranged 4.55 m in 9.46 s. Fish turn within depth-tested reaches up to 5.3 m across. Gulls and trout use individually seeded trips. No whole-river migration or permanent population save.
- FG-103-HeldWalk passed eight V changes during 28.977 m of walking, no measured control or body drift. 103-GroundA/B on earlier 678e6327 covered 36.99 m and 198 frames each at 24 Hz. Median low forefoot displacement measured 3.64 → 2.53 cm walking and 3.28 → 0.00 sprinting with the same capsule path. Swing motion is included. First-step sliding can still occur. Development fallback `-ExplorerStockFeet`.
- FAIL 103-OrbitB. On frame 277 the guest's stand differed by 5.82 cm between the two local views. Its 347 images and failed log remain separate. No internet co-op claim.
- PASS 103-LayerLivingA, 80 offscreen frames from an editor game with the default landscape configuration. Ground cover finished in 2.75 seconds of wall time in this run, peak measured submission/update slice 3.235 ms. No FPS claim. Walking toward the thrush caused a 13.66 m flight. The twelve tracked gulls were 44.9–115.7 m from their starting positions after the old 22.2 s lap. Twelve trout had individual spans of 0.29–4.58 m, median 2.53 m. No invalid samples in 4,785 water checks. Short stays still occur.
- PASS FG-103-WetControl and FG-103-Wet. All 18 contacts agreed across 491 paired samples. The two wet contacts were 25.79 and 28.11 cm deep. At default sway the horizontal camera response was 0.48 cm left and 0.72 cm right. No measurable change to the dry finish or character path.

- PASS 103-RunoffControlB and 103-RunoffLiveB at d72fc406. Two 120-frame recordings at 24 Hz, same views, island 84a44bd3 and sampled width range 1.4–6.2 m. Mean net delivery in five consecutive bands across all 132 sections increased from 217, 219, 225, 228 and 229 L/s to 319, 338, 353, 384 and 392 L/s. The hash including surface elevation and normals differs. The mouth wave model uses the changed outflow. The terrain digest matches.
- PASS 103-OrbitC, two local editor worlds on d72fc406. The guest stand now accounts for elapsed time since receipt. The offscreen pose still lagged at frame 273. By frames 277 and 280 the two hip readings differed by 0.002 cm. Reentry, agreed high five and handshake passed, 930 ticks and 347 images. No internet or packaged pair test.
- PASS 103-LayerStockA, 80 matching input samples and the same 39.71 m final X offset as LivingA. Differences are subtle on the open grass. Look for leaves on the forest floor and pink flowers near the shore.
- FAIL recorded in LW03-ChaseA on direction change. The original five reverse landings revisited all five outbound positions. PASS 103-ChaseB on 1195facc with varied bound angles and lengths. Ten legs over 16.58 m, staged change of observer to the opposite side at 95 cm, five more legs over 7.94 m, closest repeat distance 85.41 cm. Two feeding moves during 28 s at rest, 224 captures. This route is local PIE with camera tracking, no claim of never returning to the same habitat.

### Windows publication · PASS

Play selects **103**, Win64 Development `8b7a20d1c76e4e4416f148fd846bf725fbbe6423`. All five records matched, including the request, slot receipt, verification, publication and Play pointer. The managed slots are 099, 101, 102 and 103. Retain 102 for rollback.

The 1280 × 720 offscreen check loaded Windward 84a44bd3 with Wren, Ridge, Welt, both camera systems, 33 wildlife groups and the 5,424 m² catchment. Forward travel reached X 3,403.959 cm from 0. The ordinary ground layer reported 17,523 placements in 18 groups with the original 7,666 spruce trees visible and physical. It finished at frame 180, 15.69 seconds of wall time after initialization. The first movement interval was 9.46 seconds. The game closed normally about 58 seconds after the last floor sample. These single-launch timings include startup and shutdown work. Audio and internet co-op were outside the smoke check.

### Next trial · source only

Local candidate 7b444d4b moves nearby meadow and undergrowth batches forward, then appends the remaining patches. The original collision trees stay active. Fish can cover longer connected reaches and face the trip direction through a cross current. Native editor testing remains open. The offline path sampler found zero invalid depths over 153,792 positions in eight terrains, with up to 12.5 m of available channel. The 103 release retains the shorter 5.3 m maximum.

## Windward 102 · Stream controls and keyboard shortcuts · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

- At the shallow ford in solo play, press **F10**, choose **Settings**, then **Developer → World tuning → Streams & rain**. Adjust stream foam, boulder spray or the bubbles behind your boots. Move to the coast for creek mouth spray. Rain on water controls the rate of surface impacts during rain. Restore section returns these five temporary settings to their original values.
- From a quick setting, press **End** to focus Apply. Press **Enter** to save or **Home** to return to the category list. End alone leaves the edit uncommitted.
- Existing wildlife surveys now ignore decorative copies of a tree mesh when selecting the forest for perches. The mixed forest remains a separate trial.

### Evidence and limits

- PASS 102-Streams Development Editor on 54cd13ba, module 3738B6AB. The added foam location diagnostic only runs in the opt-in editor trial. At 62af2c2b only the review script and documentation changed after compilation.
- PASS 102-Reference. The 50 camera views, 328,804 water queries in 3,811 batches and 13,128 tracked intervals matched 099-FordB. The largest endpoint estimate error was a turning fleck at 18.3667 s. Integrating all 14 measured steps reproduced its 14.412 cm displacement within 0.00044 cm.
- FAIL 102-Crossing visual target. The same module with -SeparateBootFoam matched the crossing but changed no opacity at 18.60–18.97 s. This experimental treatment stays off. Visible overlap by the ankle remains.
- PASS 102-Controls in the offscreen editor game on Windward 84a44bd3, with Free Gaze, Field Camera and Living Wilds active. 43 page steps and 18 shortcut steps, 29 checked 1536 × 864 PNG files. All five values changed and restored. Quick settings audio changed from 1.000 to 0.950. The audit counted 7,666 physical trees and 3,000 rocks, ignoring the decorative batch. A mixed forest swap and packaged UI remain unverified.
- PASS Windows Development 102 at [23dbc647](https://github.com/Kgray44/The-Unwritten-Lands/commit/23dbc647ab891433acb5b98bba99de8560ead6f4). Published and verified against the slot receipt, request and launch selection. Wren walked 16.84 m, Free Gaze and Field Camera were active and the survey found 33 groups. Exit completed after D3D12 pipeline creation waits. Retained 098, 099 and 101.

### Continuing development

Investigate stretched foam and overlapping parts of a single wake at the bend. Retain the new player controls independently of those experiments.

## Windward 101 · Wildlife · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

- **Meadow encounter** — At the dry clearing press V and walk straight toward the sea with W. Watch the lower right edge of the path. The rabbit raises its head and leaves the frame quickly. Slow down if you want a longer look.
- **Returning to an island** — Loading a Windward waymark restores the same habitat sites, including the thrush perches. The session clock and alarm states can change. This adds no player data to the world save.
- **Field notes** — With the camera stowed, centre a visible animal and open Field actions with E. Observe wildlife starts a private draft with species, bearing and distance. This source path still needs combined input and restart qualification.

### Evidence and rollback

- PASS UE 5.9 Development Editor 31755b86, module D2D792C7. Expedition-Return-A exposed the loss of all seven thrush sites when a decorative creek pebble batch shared the boulder mesh. Expedition-Return-B used queryable outcrops. A disposable copy of the 099 packaged waymark loaded, a different island was generated and the original was restored. Windward 84a44bd3 retained all 33 site locations and directions across all three visits. The position error was 0.000 cm at logged precision. Both copies of the 099 save remained byte-identical.
- PASS MeadowWalk-EditorStockA and MeadowWalk-EditorLivingA on c3d798a5, same runtime. Run Tools/MeadowWalk.py with Stock or Living and a fresh letter per profile through the shared lease. Both 1280 × 720 sessions matched all 271 movement records over 25.68 m, with 178 original frames each. Rabbit visible in frames 74–87, clearest at 84–85. Alarm at 5.583 simulation seconds, clear at 8.583. Other species were hard to identify from this walk. No packaged, paired, night or rain coverage from this comparison.
- F100 and O100 recommend keeping the change. Survey 8.915 ms once. The timed presentation section averaged 1.302 ms over 265 reported frames, peak 3.593 ms. A separate return reached 14.432 ms, including 14.264 ms on surfaces. These fixed-step captures do not measure full frame rate or GPU time.
- FAIL request 100 before cook. The isolated non-unity editor compile required GameStateBase.h in WildPresentation.cpp. Its inactive receipt-only slot was retired. The runtime source diff for 101 at c7d3edb5 adds the direct include only. F101 and O101 accepted the earlier editor comparison with this qualification. PASS non-unity editor compile for 101. PASS Windows Development 101 [c7d3edb5](https://github.com/Kgray44/The-Unwritten-Lands/commit/c7d3edb5c1c7f73d97a0ef144987ccd9197be4d1). Play selects 101. Keep 099 for rollback. The Development switch -NoLivingWilds disables the host census.

- PASS Windows 101 stock launch. Request, receipt, verification and publication match. The game walked 16.84 m on Windward 84a44bd3 with Wren, Free Gaze and Field Camera available, all six wildlife kinds and 33 surveyed groups. The first smoke test recorded a 253.790 ms presentation spike at frame 46, including 253.656 ms in the surface timer with no group creation. Cause unresolved.
- PASS MeadowWalk-CookStockA and MeadowWalk-CookLivingA on 099 and 101 with default features and isolated profiles. Use Tools/MeadowWalk.py Stock A --cook 99 and Living A --cook 101 with a fresh trial letter. The V and W walk covered 25.68 m. All 271 movement records and 178 shot command timings matched per arm. The 1280 × 720 originals at frame 84 show the rabbit low on the right in 101. Local evidence names are Windward101-Cook.html and Meadow101-CookLiving.mp4. Habitat positions and directions matched the 33 editor sites. The rabbit reacted at 5.583 s and relaxed at 8.583 s. The timed presentation work averaged 1.627 ms over 265 samples and peaked at 8.829 ms on this second run. These fixed-step captures do not establish live FPS or resolve the first-run spike.
- NOT RUN in packaged play during this comparison — save return, journal entry, animal autofocus and multiplayer. The editor waymark result above remains separate.

### Continuing development

Check the journal and Field Camera on the combined animal route. Measure surface generation and submission separately. The five solo water adjustments and the boot foam overlap comparison are separate integration trials.

## Windward 099 · Seated observation, field prints and broken water · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

At the dry arrival press E, or choose Field actions in F10. Sit down. The follow camera settles closer to your seated height. Switch to first person with V, hold Left Alt and look sideways with the mouse, then release it. Your explorer should keep facing the same way. Reopen Field actions and stand up. During an accepted handshake, turn to a side view with Alt in third person to bring both faces into the frame. Direct rear views can still hide a companion.

Equip with C, raise with the right mouse button and take a picture with the left. Wait for the save, then use Page Up with guides visible. The full frame can show UTC time, focus, bearing, wind and rain intensity at capture when there is space. Edge view and centre zoom hide these notes. The saved photograph stays clean. Page Up returns to the finder. Lower and stow to continue walking.

At the shallow crossing, look down beside the boulder. Watch small patches of foam widen and brighten where the current loses energy and fade as they drift into the pool. This is subtle. The response uses the existing wet tracks. It supplies no force to a hull or hydraulic work to a device.

### Evidence and rollback

- Candidate [274e2287](https://github.com/Kgray44/The-Unwritten-Lands/commit/274e22877374b688f90a9187df32eba6693534d0) combines [Free Gaze #76](returns/FreeGaze/Seated.md) through 736dc88d and [Field Camera #74](returns/FieldCamera/README.md) through a21bc9c7. Opt-in PNG worker remains off. Neither transport nor wildlife is enabled in this package. No new save schema, world, or key binding.
- PASS Win64 Development Editor 099-Expedition, module C93554017E5EFE2AFF2CFFEDE952DCBF210F8B55320F2AE1C22281AE2E75F497. PASS 42 camera reader and motion checks and MSVC Fleck at 24, 30, 60 and 120 Hz. These are separate from real play.
- FAIL BookRoute-editor-A. Benchmark mode hid the volume row. PASS BookRoute-editor-B on ba53b87b using the same editor DLL with a fixed clock, audio and normal camera switches. The 26 menu keys resulted in 95% volume, high contrast and a saved Windward weather note, followed by 246.035 cm walking. This run predates the combined camera.
- PASS e3b01a67 099-Reference and 099-Ford. Same DLL with the second run using the original editor-only foam trial. Exact trajectory, camera, water query and ribbon logs matched. F099 found a bright streak at the right boot, O099 flagged moving tide between steps. Halved the trailing width gain from 52% to 26% and compared the existing midpoint and endpoint at one clock time. Boot opacity is unchanged.
- PASS 099-Seated on the combined module, 165 real Windward frames at 1628 × 1110. Local RestReport reader changed the expected resolution only from 1014 × 550. Third-person camera dropped 47.12 cm, first-person Alt reached 68.6° with 0° heading change and returned to centre. Seated099.mp4 includes the ordinary ground sit, V, Alt and stand. The separate tilt and optical handoff portion used synthetic support. The accepted greeting was verified on the specialist's two-world PIE route, not a combined network session.
- PASS 099-PhotoWalk through frame 767 on Windward. The player orbited, changed perspective, walked, took one verified 2048 × 1280 photograph, stowed and walked again. ScreenShot06341 was visually checked. The one verification took 510.3 ms in PIE, not a performance benchmark. The new conditions line was tested separately by Field Camera.
- PASS 099-FordB against 099-Reference at 50 matched views. All 13,128 motion intervals for 817 tracked IDs followed the local current. The same 328,804 water queries in 3,811 batches yielded 1,450 ambient responses above 0.05 across 134 flecks in the revised run. O099 recommends keeping it. Identical query and active vertex counts do not measure translucent overdraw or GPU cost. The paired route covers the crossing only.
- F099 recommends keeping the narrower trail. The clearest change is beside the right shin at 18.60–18.97 seconds. Some white flecks still overlap at the ankle and the boulder response is subtle.
- PASS Windows Development 099 published at 274e2287. The build request, slot receipt, verification, publication and latest records agree. The worker rotated 095 before staging. Slots 096–099 include the preserved 098 fallback. The smoke run loaded Windward terrain 84a44bd3 with Wren, Ridge and Welt, Free Gaze active and Field Camera ready, walked 1,683.958 cm and exited cleanly.
- PASS BookRoute-099-Field, the published executable at 1536 × 864, offscreen with automated input and an isolated profile. No camera enable switches. Fifteen frames recorded. Checked the selected Sit down row, seated third and first person, Alt look and return, Stand up and the resulting clean photograph. One print verified in 314.9 ms including asynchronous work. The walker continued 382.202 cm and saved a separate 2,626-byte test waymark. Holding the synthetic K input for four frames produced three cooldown notices and only one save. Regular Shot suppresses the camera overlay, so these frames cannot verify the conditions line. Packaged co-op remains untested.
- Development switch `-QuietRiffles` restores the earlier foam treatment. Use 098 for full rollback.

## Windward 098 · Quick settings and field observations · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

At Windward press F10 and choose Settings. Press Right to reach the quick controls. Click the volume slider or use the arrows, try the interface size preview, then leave without applying. Cancel returns to the draft at the preview size. Discard restores the old settings. Apply keeps the changes on this device. Page Up and Page Down switch categories.

Look toward the cove, then open F10 → Journal. The compass, wind speed and rain are a snapshot from when you opened the page. Choose Record conditions, add text, press Enter and choose Save entry. The latest note should still be there after restart. Notes are local to the profile and span journeys. This release does not add a discovery map or a canoe.

### Evidence and limits

- Integrated [1edb4ef0](https://github.com/Kgray44/The-Unwritten-Lands/commit/1edb4ef05bde51fbb277e0c69958274020816120) with Wayfinder #75 through b3d26ae9. No map, authority, input registration or waymark schema changes. PASS 15 offline UI tests. FAIL 098-BookWalk on 7c6e4095 during automated slider input. The keyboard path lacked Slate pointer data. The corrected test resolves the slider leaf and menu on the actual hit grid and supplies pointer positions for press and release.
- PASS 098-HitGrid Win64 Development Editor. PASS 098-BookWalkB and 098-Return in two UnrealEditor game processes using one private profile at 1536 × 864, digest 84a44bd3. Module SHA256 912500872dcd4f4214a6fcf3008afdf2f3f41a171025384642cb5383b133284e. The 18-step route covered draft protection, Apply, camera options, 130% preview, key capture cancellation and a new entry. Final keyboard focus, cursor and pause flags all zero. The audio device changed from 1.000 to 0.950. The second launch passed five steps with 0.950, high contrast and the note intact. Preferences and note hashes matched before and after restart.
- Local evidence includes both named logs, ten original screenshots, Book098.mp4 (76 sampled frames, silent) and Windward098.html. The 093 reference pages 01 and 12 show the earlier Settings and Journal in the same world. Menu state and lighting differ. No frame-rate conclusion.
- F098 / fidelity94 and O098 / optimization94 independently reviewed 1edb4ef0 on this route. Both recommended keeping it. Visual follow-up concerns the distinction between selected category and active focus. The performance review found background index cancellation and stale-result guards. Selected image reading, hashing and decoding can still block the game thread. Large library teardown, physical input, smaller screens, Five Faces and co-op were not exercised by this route.
- PASS Windows Development 098. The request, slot receipt, verification, publication and Play pointer all identify 1edb4ef05bde51fbb277e0c69958274020816120. The worker retired 094, leaving 095 through 098. Keep verified 097 for rollback. The offscreen smoke loaded 84a44bd3, Wren, Ridge and Welt with Free Gaze active and the camera ready. Forward travel 16.84 m, clean exit. The log recorded 300 pipeline hitches by frame 3 and 54.7 s between last motion and exit. These are cold smoke observations, not gameplay timing. The smoke alone does not exercise the book.

## First Breath • 2026-12-16

Source [397e774](https://github.com/Kgray44/The-Unwritten-Lands/commit/397e7740d9df6cf5ff46d65902f07d902fd052e8) · UE 5.9.0 CL 61469031 · Windows Development · /Game/ThirdPerson/Lvl_ThirdPerson

- PASS in an unattended Play In Editor session. The Enhanced Input W, MouseX and SpaceBar route produced 780 cm of travel, 2.62 degrees of yaw, 128 cm of rise and a grounded finish. First confirmed movement about five minutes after discovery started.
- PASS for package request 1. Windows PowerShell archive extraction failed before staging. The PowerShell 7 retry succeeded, with 105.94 s in BuildCookRun. Offscreen 1280×720 Development smoke loaded the course, applied W and traced the character from X 0 to 1615 cm, then exited normally. Test config lived outside the stage. Local evidence includes 001-PIE.log, 001-UAT.log and 001-Smoke.log. Play.cmd resolves the verified pointer under the private build root.
- NOT RUN for two-player, LAN, internet, manual visual review and matched rendering performance. The timing probe measures editor callbacks only.

| Slice | Agent | Input | Ownership and return | Status |
|---|---|---|---|---|
| First Breath | /root/fidelity | 397e774 | Tools/CoastMaterials.py, a82d993 | Integrated for Horizon, visual comparison deferred |
| First Breath | /root/optimization | 397e774 | GenesisMetrics.py and TestMetrics.py, d310454 | Integrated, six synthetic tests passed |

Both agents reviewed the same movement route from logs. No second renderer ran during the cook. Core owns the map, local asset installation, shared generation and package registry.

## Asset dependencies

Epic Games UE 5.9.0 CL 61469031, Third Person Blueprint template and High Characters, Input and LevelPrototyping packs, installed locally 2026-12-16. Provided by the licensed engine distribution under its applicable terms. Run Tools/Setup.ps1 with the matching local engine. Raw Epic assets stay outside Git. The template course and character require those files. The project does not redistribute the engine. Original project code and material definitions have no separate public license grant.

## First Horizon • 2026-12-16

Source 8a433f0, UE 5.9.0, L_Horizon, synthetic seed 31, radius 512 m, relief 84 m, afternoon sun at pitch −24°, yaw 132°.

- PASS for the native Editor build, map save and reload, and two-view PIE movement. Enhanced Input W, Shift, V, MouseX, Space and V produced 688 cm of travel, 116 cm of rise, 2.97° of turn and a grounded finish. The same character switched camera distances between 325 cm and 72 cm. A held synthetic key retriggered V, so the probe now uses one-frame taps.
- PASS for 66,049 height samples per grid on three seeds and a repeated first seed in the MSVC field test. Digests a010c204, 71dc999a, a98c8582 and a010c204. No cross-machine claim.
- PASS for package 2. The initial combined UAT build conflicted with Live Coding. Separate isolated editor and game builds followed by cook and stage passed. Windows Development smoke loaded L_Horizon, matched PIE terrain digest b7b9197a, drove forward 1,655 cm and exited normally. See 002-PIE.log, 002-UAT.log and 002-Smoke.log in local evidence.
- Foreground screenshots interrupted editor timings. The warm capture showed 38.46 ms for generation including 23.03 ms to install terrain and collision. The preceding diagnostic took 151.56 ms overall. No measured optimization claim.
- NOT RUN for network connections, player save restoration and equivalent-quality GPU comparisons. The host owns admission and movement, with a digest check before remote possession. Readiness timeout and cross-build compatibility need testing.

| Slice | Agent | Input | Ownership and return | Status |
|---|---|---|---|---|
| First Horizon | /root/fidelity | 8a433f0 | Tools/GroveArt.py, fc23dec | Native grove mesh and material setup integrated |
| First Horizon | /root/optimization | 8a433f0 | PIE.py and TestMetrics.py, 37ec6d4 | Shore route integrated, ten synthetic tests passed |

## Windward • 2026-12-16

Source 0921010, UE 5.9.0, L_Windward, development seed 1166, same extent and afternoon lighting. Reopen the project to see the transient preview. From arrival, hold W and Shift toward the water.

- PASS for native creation and reload of three original mesh assets, their wind and surface materials and the map. The editor generated 2,191 spruces, 2,685 boulders and 33,961 grass clumps before PIE. These are cosmetic instances without obstacle collision. Preview generation leaves authored actors intact by design. A manual edit survival test is still pending.
- FAIL on the first diagnostic. The grounded pawn was walking on a different seed's collision. Unreal 5.9 expects the complex mesh provider to supply a geometry identity. The terrain now hashes exact vertices and triangle indices. The revised test compares foot height against interpolated terrain.
- PASS on the corrected PIE run with -ShoreWalk -CoastShots. The sprint peaked at 760 cm/s and stopped 66.78 m from spawn, 1.56 m inland. Both perspectives passed. The 15 logged samples matched the intended terrain within 1.1 cm using the observed origin offset. See 003-PIE.log and editor captures 8–11. Screenshots disturb timing.
- PASS for package 3 Windows Development smoke. The log showed island digest 87b1154d. The worker checked movement, isolated test settings, clean exit and unchanged package files. See 003-Smoke.log. First build of the island took 204 ms in this smoke run, including 125 ms to install the terrain section and collision.
- PASS for seven disposable retention tests. Three occupied slots, including the latest verified game. Production rotation has not yet been exercised at capacity. Public Git includes project-authored assets through LFS. They use standard engine classes and retain the local template dependency.

| Slice | Agent | Input | Ownership and return | Status |
|---|---|---|---|---|
| Windward | /root/fidelity | 0921010 | Tools/Inlet.py, 3c384ef | Alternative master water material returned |
| Windward | /root/optimization | 0921010 | Height sample reconstruction and load review | Keep geometry hash, separate placement and registration profiling next |

## Waymarks • 2026-12-16

Source 3535aca, L_Windward. Inlet water integrated. Solo save files preserve world identity and view. Opening the game starts in the authored clearing until the player selects a save.

- PASS for isolated editor save on dry ground, new island, previous save restored at X 630.2 cm and latest island restored at arrival. See 004-PIE.log.
- PASS for package 4 startup, forward movement and exit. See 004-Smoke.log. Packaged save restoration remains untested.
- /root/fidelity returned a smaller two-line HUD patch for 3535aca. /root/optimization returned Tools/VisitTiming.py in 825414c and identified missing terrain digests on new arrivals. Both integrated in Grove Paths. The original visit log took 176 ms to generate and visit a new island. This includes synchronous collision work and is visible as a hitch.

## Grove Paths • 2026-12-16

Source 69d6004, L_Windward. The native meshes have simple collision around the trunk and central rock volume. The shapes exclude branches and some of the rock surface.

- PASS for both instance-zero traces, a 66.78 m grounded sprint and two views. See 005-author.log, 005-PIE.log and editor captures 12–15. Branch and camera clipping remain possible.
- PASS for an isolated save at X 629.6 cm, new island, previous spot and latest island. See 005-visit.log. The new island took 197 ms from command to confirmation, including 116 ms to create the terrain section and collision. Revisiting it took 93 ms. This route used a different random world from the previous test.
- PASS for the first live capacity rotation. The worker checked all four verified receipts, validated the retiring file manifest and checked for leases, running games and locked files. It removed only slot 1 before reserving slot 5. The game profile lives outside the slots.
- PASS for Windows Development package 5. The startup log records digest 87b1154d, 243 ms for first generation, forward movement and clean exit. See 005-Smoke.log. The launcher now selects this package.
- /root/fidelity returned Tools/Meadow.py to give the ground more variation and reduce highlights. /root/optimization separated registration and placement in Tools/VisitTiming.py. Five parser tests passed. On the shore route, registration took 44.09 ms for trees and boulders combined, including both probes, and 35.66 ms for grass. No matched GPU comparison.

## First Companion • 2026-12-16

L_Windward with M_Meadow. The original M_Terrain remains available. The host shares a session world ID, recipe, tree cover and wind. The controller checks identity, authored revision and terrain digest before admitting a remote player.

- PASS in two local PIE worlds on loopback. Both saw two characters. Client 1 switched to first person and moved under injected W and Shift. The server measured 1,343.9 cm and the settled location differed by 0.0 cm at one decimal precision. Both islands reported 87b1154d. See 006-Pair.log.
- NOT RUN for independent processes, network loss, malicious clients, reconnects, LAN, internet or multiplayer saves. The digest is a compatibility check. It does not authenticate a player or hash each obstacle.
- PASS for the 66.78 m solo shoreline sprint in the revised meadow (editor captures 16–19). The Slate callback median was 16.64 ms and p95 was 17.95 ms, including image capture stalls up to 590 ms. This is not a GPU benchmark.
- PASS for Windows Development package 6 from 9b1c38d. Slot 2 retired before reservation. See 006-Smoke.log.
- /root/optimization found 164 warnings about network references to the generated terrain and extended Companion.py to compare terrain, world ID, groves and independent cameras. /root/fidelity prepared three optional, independent wind materials in Tools/Breeze.py. Their source materials are retained.

## Sea Breeze • 2026-12-16

Source 370e09b, L_Windward. Native material overrides evaluate a downwind gust moving at 12 m/s. The phase delays are 0.10 s for grass, 0.35 s for ripples and 0.65 s for spruce. These are art-directed offsets. Water still uses shading only. The wind mix uses an upwind height sample. Surf volume estimates proximity by ground elevation. Footfalls use speed and distance, independent of animation events.

- PASS for a 66.81 m shore run, 37 footfall events and two active ambient components. The surf control rose from 0.045 to 0.765. Application mute appeared in the log. Actual listening quality and the 16 s loop boundary were not established by the 15 s run.
- PASS for the local pair with the shared IslandGround movement base. Both players reported identical world IDs, recipe, revision and grove counts. Zero unsupported network object warnings, settled position error 0.0 cm, camera gaps 325.1 and 72.5 cm. See 007-Pair.log and 007-PIE.log.
- /root/optimization supplied Tools/CoastAudit.py. /root/fidelity compared captures 16–19 and 20–23. The canopy retains dark shadows and the sprint shows blur. The sunset pass uses their suggestions for sun direction, sky fill and haze.
- Eight rotation tests passed, including blocked cleanup of an active or altered failed candidate. Automatic cleanup is limited to a complete stage with a known manifest and a failed smoke verdict. Interrupted or ambiguous stages stay occupied for reconciliation.
- PASS for Windows Development package 7. The worker retired 3 and retained 4–7. Startup, movement and normal exit passed with sound disabled. See 007-Smoke.log.

## First Sunset • 2026-12-16

L_Windward, the same authored afternoon. T transitions to a lower sun and back. The network shares transition timing. Daylight is session state and isn't restored by a waymark.

- FAIL on the first scripted T during startup. The sun stayed at −24°. The retry sends input after possession has settled.
- PASS for a ten-second transition to pitch −9° and yaw 157° and a grounded 66.79 m sprint in both views. Editor captures 24–27 show the same clearing and inlet. Glare remains strong at the left of the grove. Both audio components were active during footfalls beyond 16 seconds. The test cannot detect audible clicks. See 008-PIE.log.
- PASS for G cycling shadows 3 → 1 → 2 → 3 → original 3, followed by an 8.58 m run, camera changes, jump and grounded finish. See 008-Quality.log. No frame rate promise or equivalent-quality improvement claim.
- The initial host test sent repeated synthetic presses for two seconds and reversed daylight 86 times. The one-frame tap passed. Both players reached pitch −9° and yaw 157°, with 14.86 m server-side movement, matching final position and independent camera distances. See 008-Pair-held.log and 008-Pair.log. Physical key holds remain unverified.
- PASS for package 8 from 7eff941. Slot 4 retired and the worker published 8 after the solo smoke test. See 008-Smoke.log. T and G were exercised in PIE only.
- /root/fidelity compared shots 20–23 and 24–27. The improved canopy read supports retaining the sunset orientation. The recommended blur reduction and a 2% blur cap are in the camera pass. /root/optimization found no rejected console settings. The camera pass also skips obsolete gust writes on the new materials and disables navigation on the empty root.

## Far Shore • 2026-12-16

L_Windward with the same sunset, a spring-arm camera and a local 45° inspection lens. The first focus check reached 45° from 90° and restored 90°. Motion blur is now 0.12 with a 2% cap. The post-process and focus settings can be tuned on the controller.

- The early hold test sent two release callbacks in one frame. The controller now applies at most one view, graphics or daylight change per frame. PASS in a fresh local pair with a 1.75 s T hold. One change, both pitches −9°, server travel 26.93 m and zero reported discrepancy. See 009-Pair-Final.log.
- The initial preview script used an unavailable Python method, then checked a temporary marker against an editor listing that can exclude transient actors. The revised check compares the level actors and their transforms, and queries the temporary marker separately. It never saves the map.
- PASS on the final 66.77 m sprint and first-person focus test. Five rendering groups cycled through 1, 2 and 3 and restored the starting profile. Texture quality, streaming pool and resolution scale were unchanged at the checkpoints. The profile began at 3 in all five groups. See 009-PIE-Final.log, editor captures 33–37 and the paired Tools/CoastAudit.py result. Mixed baseline presets and a physical keyboard test remain open.
- PASS for 009-Preview-Retry.log. Both surfaces and all three instance counts returned. The authored actor transforms and separate marker survived a preview clear and rebuild without saving the map.
- PASS for Windows Development package 9, ff4673a, startup, movement, stage integrity and exit. Slot 5 retired. Slots 6–9 remain, with 9 selected. A human session began on 8 during the gap between the last admission check and offscreen 9 startup. The human session retained its files and exited normally. A stale marker was reconciled against the exit log, processes and file handles. The worker now checks player admission inside the launcher lock immediately before each heavy process spawn. Two mocked tests passed. The updated PowerShell marker uses a delete-on-close handle. Its lifetime passed a disposable file test. No subsequent interactive launch was performed.
- /root/optimization confirmed no recurring movement-base or empty-root warnings. Five screenshot intervals exceeded 50 ms. Repeat without captures before attributing stalls to gameplay. /root/fidelity observed clearer motion in a sprint frame and identified a clipped sunset reflection in the 45° view.

## Water investigation • 2026-12-16

The first 45° roughness trial increased pure-white coverage from 2.47% to 3.38% and back to 2.44%. At 90° the sequence was 0.51%, 0.73%, 0.55%. The test alternated 0.094, 0.125, 0.094 at each lens with a fixed water phase target. Exposure and temporal history can still vary. See 010-Glint.log and editor captures 42–47. The original asset was kept.

Tests/Swell.cpp ran 8,750 cases on the standalone three-band Gerstner reference. Maximum inversion height error was below 1e-9 m, with finite difference slope and particle velocity errors below 5e-9. This checks the analytic model in isolation. It is not connected to water rendering, collision or actual gameplay. Compare against the displaced surface before using it for gameplay queries.

## Tidal Swell • 2026-12-16

Source 6835c06. Windward now uses M_TidalSwell. The native material and Blueprint Water At function share the three directional wave coefficients in CoastSwell.h. Shore depth fades out the displacement. The query interpolates the ground mesh and returns mean depth, analytic surface elevation, normal and particle velocity inside the playable region. It does not sample the GPU or cosmetic ripples.

- PASS for the solo 66.75 m sprint and both viewpoints, with the camera returning to 90° after inspection. Both local PIE players agreed on the sampled heights before and after a 14.83 m run. At X 160 m over 6.62 m of water, 41 heights spanned −50.33 to +49.85 cm from mean sea level. See 010-PIE.log, 010-Pair.log, captures 48–52.
- PASS for package 10 on Windows. Slot 6 retired first. The worker verified startup, the three grove batches, forward movement and exit. The terrain digest was 87b1154d. See 010-Smoke.log.
- /root/optimization returned Tests/SwellGrid.cpp. At default gain and 4 m grid spacing, the modelled absolute height difference at displaced triangle centres was 6.70 cm p95 in shallow water and 3.50 cm offshore. Maximum gain and chop reached 37.52 cm worst case. These are CPU estimates, not direct shader measurements. Wading recovery uses ground contact.
- /root/fidelity returned Tools/Surf.py for thinner foam and a sand fringe. The prior material remains available. Glare and temporal stability still need further work.

## Shore Wash • 2026-12-16

M_ShoreWash combines the Surf pass with four moving foot rings. The host remembers a dry landing per walker and checks ground and clearance again on return. The default 58 cm threshold is checked at 10 Hz. A fast step can go deeper before the next check.

- PASS for 011-Wade.log. Entered the shallows, rejected a wet save, observed rings at depths of 9 and 30 cm, then returned to X 67.02 m near the beach. Finished grounded and dry. See captures 53–54.
- PASS for 011-PIE.log and 011-Pair.log. The sunset route ended at X 66.76 m. Both local players sampled the same swell and the host measured 14.75 m travel with zero reported discrepancy. Digest 87b1154d. See captures 55–59.
- CoastAudit recorded 37 steps and surf controls from 0.046 to 0.765. Application mute was logged. NOT RUN for speaker listening, remote-client wading and internet play. The opaque foam and clipped reflection in the inspection lens need further work.
- PASS for Windows package 11, 0f6c935. Startup, movement, stage integrity and exit passed. Slot 7 retired, slots 8–11 retained.

## Clear Cove trials • 2026-12-16

The original grid used 131,072 triangles. Splitting edges in a 5 m depth band raised that to 148,378. Shared midpoint indices keep adjoining triangles connected. The shore uses the same seabed as the collision mesh, including at transitions. Digest 87b1154d stayed unchanged.

- PASS for Tests/ShoreGrid.cpp on four seeds and three radii. Area, winding, perimeter and interior edge pairs matched. Tests/SwellGrid.cpp estimated a shallow p95 of 2.16 cm versus 6.70 cm for the original grid. The worst shallow difference at maximum gain and chop was 20.62 cm. These samples compare analytic and triangulated heights on the CPU.
- PASS for editor captures 60–66. Sand and legs show through the water. Two rings and a nearby return at X 67.02 m were logged. Three transient unconnected-output diagnostics during authoring led to a revised parameter creation order. Fresh DX12 SM6 test loads showed no material fallback. The shadow at the waterline still looks split. See 012-WadeTrial.log and 012-SkyTrial.log.
- The [Single Layer Water pass](https://dev.epicgames.com/documentation/en-us/unreal-engine/single-layer-water-shading-model-in-unreal-engine) handles optical depth. The independent Gerstner surface and foot pulses remain separate, following the staged approach in [Ocean research](10-REFERENCES.md#ocean-research). The current approach omits spectral simulation, persistent foam and explicit refraction offsets.

Balanced sunset sprints in PIE, 532 frames per trial, 522 after trimming. Same movement, atmospheric settings, graphics groups and texture pool. DX12 SM6 on an RTX 5070 Laptop. The cap produced a 60 Hz cadence. The CSV system resolution does not establish internal render resolution.

| Trial | GPU median / p95 ms | Game median ms | Render median ms | Peak local GPU MiB | Frame p95 ms |
|---|---|---|---|---|---|
| Original grid | 4.09 / 4.65 | 7.66 | 4.90 | 3458 | 16.67 |
| Adaptive grid | 3.95 / 4.23 | 7.85 | 5.02 | 3497 | 16.67 |
| Adaptive with optical master | 4.60 / 5.01 | 7.96 | 5.40 | 3493 | 16.67 |

See 012-Base, 012-Grid and 012-Optics. No frame exceeded 33.3 ms. Median SingleLayerWater and depth prepass scopes were 0.158 ms and 0.079 ms. Median draw calls rose from 159 to 164. Construction took 3.06 ms on the original grid and 5.73 ms on the adaptive grid. These are single runs with editor overhead. Repeat before attributing small differences or inferring performance at sea. NOT RUN for sustained water-only frames, visual motion stability, streaming stress and multiple devices.

The optical master increased fully white pixels from 2.645% to 3.421% in the focused sunset capture. A separate fixed phase comparison alternated the master, a lower roughness and phase, then the master again. At 45° the sequence was 3.00%, 2.12%, 3.00%. At 90° it was 0.60%, 0.48%, 0.66%. MI_ClearCove uses the middle setting, roughness 0.060 and phase 0. The fresh integrated route reached 2.55% and 0.47% respectively. Some clipping and stippled cliff reflections remain. See 012-Glint.log, 012-PIE.log and captures 67–81. The GPU table predates the instance adjustment.

PASS for the integrated map and 012-Pair.log. Both local worlds sampled matching waves and sunset angles. Server movement 14.87 m, reported discrepancy zero. PASS for 012-Saves.log in the isolated test namespace. Saved at X 6.30 m, created another island, returned to the earlier spot and continued to the new arrival.

PASS for Windows package 12, c6e3e0c. No errors or warnings in the cook summary. Stage integrity, movement and clean exit verified. Slot 8 retired, slots 9–12 retained.

## Rising Wind • 2026-12-16

Tap Y to change the wind. The host replicates a transition timestamp, starting progress for wind and swell and the desired direction of change. The 7 s wind ramp affects vegetation, short waves and the audio mix. The 18 s swell ramp affects the wave mesh, query and surf. Reversing the ramp does not reset wave phase. Session weather continues across a solo visit. The particle velocity is the instantaneous orbital approximation at the current gain and omits the gain derivative.

- PASS for 013-PIE.log, captures 82–86. The host raised, eased and raised wind again. Wind sampled 6.32, 10.27, 8.89 and 13.28 m/s. The changing material gain stayed within 0.055 of the sampled swell. The camera restored its 90° view. Recorded 37 steps and surf levels of 0.048 to 0.891. Application mute logged.
- PASS for 013-Pair.log. Both local worlds sampled 13.28 m/s wind, swell 1.481 and projected gain 1.65 using the same timestamp. Host travel 14.79 m, zero reported discrepancy and unchanged island digest 87b1154d. External multiplayer and late join during an active transition remain untested.
- Cached material values invalidate when rebuilding the island. The old Left Shift debug action no longer logged on the sprint. CPU savings from these changes remain unmeasured. 26 local tool tests passed.
- PASS for 013-Visit.log. After a save, a new island, an earlier visit and a return to the latest island, wind speed was 13.28 m/s. Swell gain measured 1.246 at the query and 1.243 at the material during the ongoing change.

### Conifer comparison

Fidelity returned Tools/Fir.py. The original geometry has a curved trunk, flared roots, 100 limbs and 964 needle sprays. The native SM_Fir uses one wind material and 21,108 / 6,202 / 2,738 triangles across three detail levels, compared with 5,708 for the earlier spruce. The trunk capsule retains its existing offset, radius and length.

- PASS for 013-Fir, 013-GroveBase, 013-GroveFir and 013-Second. Both trees approached on heading −120.9° from 11.64 m, using both camera modes and a sweep in Balanced. The second coast used another seed and heading 62.21°. The two islands had 2,191 and 1,915 tree instances. Both returned a trunk hit and a boulder hit. See captures 87–98.
- The new mesh opens the crown and breaks up the old angular silhouette. The close approach still exposes solid triangular sprays, dark undersides and smooth bark. Review a separate needle and bark material against these captures. Temporal transitions and vegetation overdraw need further measurement.
- PASS for the two Balanced sunset sprints 013-Baseline and 013-FirBench. Median GPU time went from 4.17 to 4.43 ms, shadow depth from 0.56 to 0.67 ms, game thread from 7.35 to 7.48 ms and render thread from 4.86 to 5.12 ms. Frame p95 was 16.67 ms in both. No frame exceeded 33.3 ms. Peak local GPU memory went from 3493 to 3465 MiB, physical usage from 3859 to 3868 MiB. Median draws rose from 164 to 167. These single runs end at the water and underrepresent sustained dense canopy.

PASS for the saved map. See 013-PIEFinal and 013-PairFinal, captures 99-103. The sprint reached 66.84 m, both collision probes hit, and the host and peer agreed on the wind and swell with all 2,191 firs.

PASS for Windows package 13, 2605471. Cook summary clean, stage integrity and movement verified, slot 9 retired and slots 10–13 retained.

## Marine Air • 2026-12-16

An editable Volumetric Cloud actor and directional light cast shadows across the island. The map references the installed cloud instance. No engine material was copied into the repository. At runtime a tagged layer receives the wind direction and accumulated travel, with a slower response to increasing wind aloft. The cloud material's internal speed units are not calibrated to measured metres per second.

- PASS for 17,600 standalone wind ramp cases and 014-CloudView.log. The native layer linked its Layout_WindControls vector. See captures 104–108. Relative to 102, full-white coverage in 107 was 0.575% versus 0.585%. Exposure and phase vary. Reflection clipping remains visible.
- PASS for 014-Override.log. The host changed the four ramp settings at runtime. Local clients agreed on 14.863 m/s and 1.225 swell gain at a shared time. The client's estimate of server time lagged by 22 ms in the sample. Its material gain was 1.222 and local model 1.224. Late join and internet connections remain untested.
- PASS for the second-coast walk in 014-Needles and 014-OpenLeaf. See 95–98, 109–112 and 113–116. Needle transmission reveals branches that were almost black. The lower-density MI_OpenFir variant opens the tips. Individual sprays still look broad at arm's length.
- The opaque fir Balanced sprint in 013-FirBench measured 4.43 ms median GPU time. The masked foliage master alone measured 4.37 ms. The cloud layer alone measured 5.83 ms, of which cloud shadows took 0.80 ms. At 0.65 cloud shadow map scale the cloud trial measured 5.48 ms with 0.50 ms of cloud shadows. The tradeoff is reduced shadow detail. Render resolution and graphics preset were unchanged. See 014-LeafCost, 014-CloudCost and 014-ShadowCost. One trial per condition. Overdraw, temporal aliasing, dense canopy performance and sustained power remain unmeasured.
- PASS for 014-Combined.log. At the authored settings with both changes, the solo Balanced sprint measured 6.11 ms median GPU time, 6.92 ms GPU p95, 7.49 ms game and 5.33 ms render medians. Peak local GPU memory was 2913 MiB and peak physical memory 3952 MiB. Frame p95 16.67 ms with no frames above 33.3 ms. See 117–121 for the separate sunset captures.

### Two simultaneous editor views

The first integrated host and client passed movement and weather checks but frame pacing failed. Two default editor views measured 105 ms median and 202 ms p95. Cloud shadows alone took 69 ms GPU median. Compare the same 12 s local join and walk, with startup and tail trimmed in FrameAudit. The CSV render thread counter was implausibly low in paired PIE and is excluded here.

| Trial | Frame p95 ms | GPU median ms | Frames over 33.3 ms |
|---|---|---|---|
| 014-Double, authored | 201.61 | 107.29 | 91 of 91 |
| 014-Clear, hide layer | 22.03 | 9.90 | 0 |
| 014-Opaque, old tree material | 108.07 | 10.78 | 51 |
| 014-PairLow, lower cloud shadow resolution and samples | 64.40 | 52.37 | 216 |
| 014-NoShadow, visible sky without cloud shadows | 16.70 | 10.16 | 1 |
| 014-BalancedPair, both views switched to Balanced with cloud shadows | 19.48 | 9.37 | 0 |
| 014-PairFinal, disable projected shadows at runtime | 53.37 | 40.51 | 277 |
| 014-PairBalancedFinal, change presets after client admission | 186.65 | 9.41 | 66 |
| 014-PairEarly, Balanced on first host possession | 16.76 | 8.94 | 0 of 709 |

The initial shadow-only win did not hold in the runtime trial. Switching presets after loading the client still left about eight seconds of stalls. In 014-PairEarly the shared renderer changed on frame one and restored shadow quality 3 on exit. Across all 719 recorded frames, including the five normally trimmed at each end, p95 was 16.77 ms and one frame reached 42.76 ms. Peak local GPU memory in the trimmed interval was 4134 MiB. Client movement matched the server and its estimated clock differed by 21 ms. The join took 2.09 seconds before profiling.

These comparisons change lighting or quality and measure the tradeoff. They do not isolate the underlying driver or memory cause. Shared multiplayer PIE above Balanced shadow quality now trades shadow, effects, post-process, reflection and GI quality for responsiveness. The cloud projection stays enabled. Pass `-KeepPIEQuality` for diagnostic comparisons at the original quality, including the manual `-PairBalanced` route. Use `-ExpectBalanced` to assert the automatic preset. Solo and packaged sessions are unaffected. Packaged network performance is unmeasured.

PASS for 014-SoloEarly and 014-PairEarly in Unreal. The solo walk reached 66.77 m grounded with 37 logged footsteps and surf gain rising from 0.048 to 0.891. Application mute was logged. Audible output remains unverified. Paired PIE matched movement over 14.82 m with no network object warnings. See captures 132–136.

PASS for Windows package 14, 300639f. Clean cook and offscreen movement smoke. Retired slot 10 and retained 11–14.

## Dune Grass • 2026-12-16

The cosmetic grass layer follows the supporting triangle on both sides of its diagonal. Heightfield samples, collision, tree and rock placement and save identity are unchanged. The new wind-responsive mesh has 19 groups of leaves per patch. The three levels use 1140, 342 and 57 triangles. The grass still uses one noncolliding instanced component without dynamic shadows. This limits contact shading and leaves abrupt changes at the outer cull distance.

- PASS for editor asset creation and 27 Python tests. The new recipe test checks deterministic geometry, anchored roots, retained tips, normals and nonzero triangle area. It caught a small change in tip colour at a distance, corrected before import.
- PASS for 015-DownBase and 015-DownPatch on the second island. The camera approached the same fir from 7.94 m at 62.21°. Travel was 264.6 and 264.2 cm. Both generated terrain digest 0568d64b. The denser variant had 63,881 grass patches versus 29,115. Grass placement plus registration rose from 53.57 to 145.40 ms in this pair.
- PASS for 015-Dune gameplay with wind reversal and the sunset walk to 66.83 m. Visual review rejected the full-strength soil preset. Captures 137–140 and 141–144 show excessive contrast and a visible pattern in the simulated litter up close. See 145–149 for the first island. These small details are shading only.
- PASS for 015-Soft. The second island retained its geometry, obstacle counts and 264.2 cm walk. The separate MI_DuneFloor instance softens the green, relief and loose debris in captures 150–153. At close range the ground still looks smooth, the flecks repeat and grass roots lack contact shadows.

### Balanced daylight transition at the clearing

Three single runs of the same sunset sprint without screenshots. Same quality groups, resolution settings, weather, route and cap. Each profile contained 532 frames, 522 after trimming. Game, render and GPU columns are medians in milliseconds. Opening GPU is the first third by elapsed time. Memory is the peak local GPU allocation and physical usage in MiB from the editor CSV.

| Log | Game | Render | GPU | Opening GPU | GPU p95 | Frame p95 | GPU / physical MiB |
|---|---|---|---|---|---|---|---|
| 015-Sparse | 7.55 | 5.29 | 5.65 | 5.75 | 6.47 | 16.67 | 2890 / 3958 |
| 015-GrassOnly | 7.53 | 5.33 | 5.89 | 6.14 | 7.13 | 16.67 | 2931 / 4000 |
| 015-Cost | 7.83 | 5.89 | 6.20 | 6.48 | 7.44 | 16.67 | 2930 / 3998 |

No trimmed frame exceeded 33.3 ms. The opening median rose from 176 to 181 draws. Grass placement and registration rose from 36.81 to 102.89 ms and counts rose from 33,961 to 73,535. The extra detail costs both startup and rendering time. These short editor runs leave long-session performance and temporal stability unmeasured.

PASS for 015-Final and 015-Pair after saving and reopening Windward. Solo reached 66.84 m grounded, 37 footsteps with application mute logged, 13.282 m/s air and 1.375 swell. See captures 154-158. The paired walk matched over 14.85 m. The two views agreed on 73,535 grass patches, and all five graphics groups returned from 2 to 3 after play. Frame p95 was 16.67 ms, GPU median 9.56 ms, peak local GPU memory 4276 MiB. Mixed settings, aborted play and separate network processes remain untested.

PASS for Windows package 15 at 820b8d7. Slots 12–15 retained.

## Golden Coast • Five Faces F1 • 2026-12-16

The new Windward ocean instance MI_GoldenCoast uses M_WaterSurface. Tools/GoldenCoast.py adds four wind-driven normal bands, filtering, a narrower specular response and earlier crest compression foam. The displaced surface and CPU wave model stay intact. Additional normals are cosmetic. Reassign MI_ClearCove for rollback. Horizon, Photography, Island and Waymark add local photography and a standalone reference route isolated from player saves.

- PASS for 016-Glint. At frozen wave phase with the same roughness and scattering, percentage of all-white pixels across the full frame at 45° went 2.129 → 1.434 → 2.150 in shots 163–165 and at 90° went 0.457 → 0.329 → 0.494 in shots 166–168. The sun path remains bright. Cliff speckling, angular shoreline intersections and repetitive swells persist. Temporal stability requires further testing.
- PASS for 016-Cove and 016-WindSea, one Balanced sprint each with different shaders and 522 measured frames each. GPU median 5.83 → 5.89 ms, p95 6.45 → 6.83. Median SingleLayerWater scope 0.137 → 0.143 ms. Game 7.32 → 7.48, render 5.17 → 5.22. Peak GPU allocation 2981 → 3017 MiB, physical 4014 → 4018 MiB. Both had frame p95 16.67 ms and p99 16.68 ms, 1% lows about 59.95 Hz. Internal resolution and power state were unverified. Tools/FaceAudit.py reports missing comparison controls.
- PASS for 016-Route in an unattended editor with FaceRoute.py and `-FiveFaces -FaceRoute -FaceShots`. Captures 169–177 show the eight fixed 75° views and return to walking. Island digest f2b4f3cf. All positions and angles matched and the character moved 10.56 m. The forest view needs more canopy. Use `-FaceAudit -csvGpuStats -csvCategories=GPUMem` in place of `-FaceShots` to profile.
- PASS for 016-Solo and 016-Pair after reopening the map. Ordinary digest 87b1154d, grounded at 66.84 m, captures 178–182. Host and local client agreed on movement after 14.85 m. Audio mute logged. Packaged multiplayer, simultaneous local photography and network weather transitions remain unverified. 32 offline tests passed.

PASS for Windows package 16 at ddea96d. Slots 13–16 retained. The smoke checks walking on the ordinary island.

## Five Faces F2 • 2026-12-16

CoastClimate and the island's inline editable Faces share one server-time transition for light, fog, cloud parameters, wind magnitude, gusts, swell, foam and surf. Wind direction remains the authored island axis. The host replicates the starting conditions, destination, timing and accumulated cloud travel. Number keys are opt-in. Ordinary play retains T and Y. To bypass the profiles, omit the showcase and FaceControls switches.

- PASS for 017-Sequence. Eight fixed views per profile in one play session on reference seed 109. Captures 183–190 Morning, 191–198 Golden, 199–206 Squall, 207–214 Tempest and 215–222 Moonlit. The 4 s test duration shortens the 10 s default. Camera positions matched to 0.5 cm. The forest and ridge views changed since F1. The five settled wind speeds were 1.012, 6.325, 10.436, 17.709 and 2.403 m/s. Swell gains were 0.32, 1, 1.24, 1.88 and 0.69. Reversing mid-transition preserved 8.843 m/s and 0.751 gain at the switch. Shot 223 returns to walking.
- PASS for 017-Timed. Same route without screenshots, Balanced, 6694 measured frames. Frame median 16.667 ms, p95 16.679, p99 16.791. One above 33.3 ms. Slowest 1% mean rate 57.63 Hz. Game 9.01, render 6.98 and GPU 5.47 ms medians. GPU p95 6.65. Local GPU allocation 2986 MiB and physical 3974 MiB peak. Internal resolution and power state unverified.
- PASS for 017-Pair on the ordinary island. Host selected Tempest and the peer's Morning request was rejected. Both evaluated 17.709 m/s and 1.814 swell gain. Material gains were 1.813 and 1.808. Local two-view PIE only.
- FAIL for perceptible wind in the owner's walkthrough. Values reaching the shader do not demonstrate visible motion. Grass, trees and waves need stronger differentiated movement. Spray is absent. Moonlit Waters still reads as daylight. Rain, surface wetness, a separate moon, stars, weather saves, frequency-specific swell timing and host migration remain future work.

PASS for Windows package 17 at 630fa68. Walking smoke test verified. Slots 14–17 retained.

## Wind and spindrift • 2026-12-16

Windward now uses separate grass, fir and sea materials. Grass bends from the base, crowns follow more slowly and branch ends flutter. The sea adds wind-driven normals, breaking crests and streaks of foam. Near the camera a single transient mesh carries up to 640 droplets and mist wisps. The emitter queries the same surface height and vertical velocity as gameplay. Only the underlying weather is shared over the network. The old materials remain available.

- PASS for 018-Adjusted. Seed 109, Tempest, 17.71 m/s. Fixed camera bursts 352–361 shore, 362–371 clearing, 372–381 forest, 382–391 forest edge. Shot 392 returns to walking. The first draft had round puffs of spray. This pass narrows, dims and stretches them along each projected flight path. Still air 270–309 keeps swell gain 1.88. Previous materials 311–350 use the same wind and updated component settings. Runs are separate and exposure and wave phase can differ. Reproduce with FaceRoute.py and `-FiveFaces -FaceRoute -WindMotion -FaceShots`, adding `-NoAir` or `-OriginalWind` for controls. Use a dedicated unattended editor without saving.
- PASS for visible change at all nine intervals per crop above the corresponding maximum still-air change. WindMotion.py measures adjacent captures about 0.4 s apart, correcting uniform brightness and counting luma differences of at least 8. Values below are median percentages of each crop. This measures screen change, not physical speed or smoothness.

| View | Crop left, top, right, bottom | Previous | Still air | Gale |
|---|---|---:|---:|---:|
| Open sea | .51 .46 .93 .71 | 46.67 | 7.59 | 68.39 |
| Grass | .005 .82 .18 .995 | 16.84 | .09 | 46.05 |
| Clearing fir | .51 .04 .75 .48 | 2.43 | .82 | 40.68 |
| Close fir | .02 .42 .36 .95 | 7.45 | 1.56 | 66.67 |
| Edge branches | .009 .10 .325 .76 | 19.82 | .47 | 65.27 |

- PASS for 018-OldPerf and 018-NewPerf. Same route with FaceAudit in place of screenshots. Balanced editor timings over 2204 and 2206 measured frames. Frame p95 16.673 → 16.674 ms, slowest 1% mean 59.81 → 59.74 Hz. Neither exceeded 33.3 ms. Game median 8.64 → 8.39, render 6.67 → 6.65, GPU 5.16 → 5.63 ms and GPU p95 6.16 → 6.81 ms. Local GPU memory median 2950 → 2958 MiB. One comparison including all changes. Internal resolution, power and individual costs unverified.
- NOT RUN for internet play and human acceptance. Fine needles still shimmer. Spray uses translucent quads, has limited range and does not deposit wetness. Rain and spectral swell are still pending.
- PASS for 018-Final and 018-Pair after saving Windward. Ordinary shore walk 6674 cm grounded. The local host and client saw 17.709 m/s at the same clock time. The peer's profile request was rejected. CoastAudit recorded 37 footfalls, zero network object warnings and zero final distance discrepancy. Application audio was muted. All 32 Python tests passed.

PASS for Windows package 18 at e7f9f95. The packaged smoke test loaded MI_GaleFir and M_GaleGrass with displacement enabled and walked on Windward. Slots 15–18 retained. The packaged test does not measure visible spray or exercise every showcase view.

## Crosswind • 2026-12-16

- PASS for 019-Refined, with a dedicated low crosswind view on comma. The wind and surf mix samples the active reference camera. The host can change the speed without resetting the sky or swell. The profile stores a separate wind ramp and an integrated travel offset so cloud drift continues. Adjust the camera and ramp in Showcase on the island. The 018 map and assets are unchanged. Revert to e7f9f95 for the earlier controls.
- PASS for the 50-sample route with WindDial and WindMotion. Calm, 2 m/s, and restored 17.709 m/s were reflected on the fir, grass and water materials at constant 1.88 swell. Walking resumed for 1055 cm. Crosswind shots 398–407 showed large bright flecks. Shots 449–458 after reducing mist width and intensity and fading near the observer are subtler. Shots 500–509 use the same route with NoSpray. These are separate runs with differing wave phases.
- PASS for 019-Pair. Local listen server and peer both went calm while swell continued rising. The peer could not override wind. Host restoration reached 17.709 m/s in both windows. The subsequent change to mist colour and width was tested in solo play.
- FAIL for natural variation in the owner's review. Periodic gusts, repeating water detail and evenly spaced spray bursts need further work. Internet play, camera audio listening and user acceptance of this revision remain unverified.
- PASS for 019-Cost with WindDial in Balanced PIE. 3196 measured frames, 16.673 ms frame p95, 59.27 Hz slowest 1% mean, no frames above 33.3 ms. GPU median 5.664 and p95 6.736 ms. Game median 8.540 and render 7.006 ms. This longer route adds crosswind and calm, so timing is independent of 018.

PASS for Windows package 19 at c08b9a9. Launch and walking smoke verified. Slots 16–19 retained.

## Local gusts • 2026-12-16

The old forcing repeated every 14.96 s. CoastGust.h and WindField.py now evaluate three smooth layers of advected noise. Broad gusts pass over plants, spray, audio and water with different delays. Stable instance seeds drive individual plant recovery and flutter. Wavelet phase, strength and breaker coverage vary locally. Spray release time, burst size, carry, lateral deflection and lift vary with the gust and the crest. The material assets are independent copies. Restore the three previous material overrides for a visual comparison, or return to c08b9a9 for the full previous behavior. Terrain, waymark schema and long-wave displacement did not change.

- PASS for the numerical probe in 020-Trial. Unreal's Gust At matched the standalone GustTrace reference at all 16,200 logged values to seven decimal places. Sampled 20–199.9 s in 0.1 s steps at nine positions. Run GustTrace with arguments `old probe` and `new probe` and pipe each to `python -B Tools/GustAudit.py trace - --interval .1`. Median correlation 15 s apart was .9997 previously and −.0882 now. Median absolute correlation between locations fell from .508 to .140. The two closest positions retained .997 correlation. The strongest median correlation over 10–30 s fell from 1.000 to .099. These are CPU envelope results. Shader math was inspected separately.
- FAIL for the rest of 020-Trial after a host power interruption. Excluded shots 551–560. PASS for 020-Replay with 50 fixed-camera samples then 1055 cm of walking. Same Tempest route as 019, seed 109. Before and after bursts start at 449 and 561 for Crosswind, 459 and 571 shore, 469 and 581 clearing, 479 and 591 firs, 489 and 601 edge. Median grass crop change 54.91% → 52.87% and close fir 65.34% → 67.20%. Strong visible motion remains. These short captures cannot establish natural timing on their own.
- Remaining issues include some parallel bands at grazing angles, regular needle shapes, near-camera spray and no physical wetness or rain. The air field is procedural and shares a clock across peers. Individual cosmetic particles stay local. No internet session or human acceptance claimed.
- PASS for 020-Final and 020-Pair on saved Windward. Shore walk 6674 cm grounded. The listen server and peer both reached calm as the swell rose, rejected a peer wind request and restored 17.709 m/s. CoastAudit found no network object warnings, a final position discrepancy of 0 cm and 37 logged footfalls. Application audio was muted. All 40 Python tests passed.
- EXCLUDED from comparisons the first profile after resume on battery and the AC run that overlapped a new player launch. Automated shore, camera and two-player tests now check for managed launch leases once per second and end PIE on the next check. Manual launches outside the launcher still need process checks at admission.
- PASS for 020-PreviousAC and 020-SavedAC. Same Balanced WindDial route and current spray code with old and new materials. 3191 → 3194 measured frames, p95 16.684 → 16.674 ms and frames over 33.3 ms 1 → 0. GPU median 5.493 → 5.410 and p95 6.747 → 6.665 ms. Game and render medians 9.083 → 8.190 and 7.151 → 6.090 ms. Median local GPU allocation 2958 → 2991 MiB. AC online, single runs with unverified internal resolution. No speedup inferred.

PASS for Windows package 20 at 690cb47. The automated launch and movement check loaded both new foliage materials with displacement enabled. Verification, slot receipt and latest pointer agree. Slots 17–20 retained. Runtime controls are in the README.

## Crossing-wave experiment • 2026-12-16

**Not promoted.** The 021 prefix denotes local experiment logs only. Keep MI_WildSea on Windward. The optional MI_CrossSea material mixes four oblique wavelets into the wind normals, rotates fine slopes and changes foam coverage. The larger swells and water queries remain the same. In a dedicated editor use FaceRoute with WindMotion, WindDial, FaceShots and CrossTrial for the full-strength material or CrossMid for 65%. Add WaterBurst to exit after the first camera and walk. Reassign MI_WildSea to revert any manual trial.

- PASS for the short 021-Mid route and full 021-Cross route. FAIL for a clear reduction in near-water striping. Compare 020 shots 561–570 with 617–626 at 65% and 628–637 at full strength. A simultaneous test varied mist shape with carry. That change was also left out of the default game. Separate runs differ in phase.
- WaterPattern.py measures how strongly image gradients line up in a fixed left foreground region. At 2, 8 and 18 pixel averaging scales, median alignment was .620/.681/.589 for 020, .675/.682/.573 for 65% and .695/.658/.513 for full strength. Coarse alignment fell and fine alignment rose. Bright crest-region area changed from 9.84% to 10.09% and 8.71%. These measurements include perspective and reflections. The next comparison should isolate the fine ripples from the longer wind bands.
- PASS for 021-Timed in Balanced PIE. 3196 measured frames, 16.676 ms p95, no frame above 33.3 ms. GPU median 5.47 ms, p95 6.57 ms. Editor rebuilt after restoring the 020 spray shape. All 43 tool tests passed. No package was requested for this editor-only comparison.

## Moonlit Waters • 021

On Windward, press 5 in Showcase. The sun descends below the horizon, the second atmosphere light comes up and a masked star field appears. The disk and key share a direction. The water uses the existing Wild Sea material. Sky geometry is fixed at 1,500 km and generated once on clients. Select 1 to release the night exposure and hide the sky geometry. The Moon slider and island Night properties remain editable. The map does not change waymark format or world generation.

- PASS for 021-MoonSaved and 021-MoonFinal in UE 5.9 Balanced PIE. FaceRoute with FiveFaces, FaceShots and MoonRoute shortened the profile duration to four seconds. Eight camera checks, 1055.6 cm of grounded movement, lunar intensity, direction, sky visibility and restoration to morning passed. Local shots 706–713 and walking 714. The first two trials stopped on Python container and rotation API errors. Both corrected. Trial D overexposed the coast and was rejected.
- The fixed cameras in Trial C and Final have median near-black coverage of 47.89% and 6.82% respectively. The close fir view still has 75.43% at or below luma 8, down from 93.92%. The disk clips at the top of the ridge view. Inspect silhouettes, regular offshore wave spacing and star shimmer in motion. Run `python -B Tools/NightAudit.py 706 --reference 679 --table` locally. Exposure differs deliberately.
- PASS for 021-MoonPair. PairedFace with PairedMoon, FaceControls and ExpectBalanced. A local client could not override the host. Both views matched moon direction, 2.403 m/s wind and .714 sea material gain. Final movement discrepancy 0 cm. Of 697 measured frames, p95 was 19.06 ms with GPU p95 16.42 ms and none over 33.3 ms. This includes two PIE worlds in one editor. No isolated cost or internet test. All 47 tool tests passed.
- /root/fidelity supplied NightSky.py and /root/optimization supplied NightAudit.py and tests from base 3663c7f. Core authored the material and map. Package and same-revision review follow the checkpoint. No physical lunar orbit, precipitation or verified cloud occlusion timing yet.

### Moonlit Waters release and review

- PASS for package 021, 19e0847. 1280×720 Windows Development smoke reached X 1654.75 cm on L_Windward. This smoke tests launch and movement, with the night profile checked in PIE.
- /root/fidelity reviewed 021 shots 706–714. The disk retained more detail than 679. Forest darkness and reflection clipping remain. /root/optimization found a 15.71 ms GPU median with two lights during the transition and 12.33 ms after 8 seconds in the PairedMoon capture. Shadow depths rose from 1.70 to 3.54 ms. Different moments of one run do not isolate causality.
- Core added native Night Shadow Gamma, Moon Specular and Moon Cloud Resolution settings with unchanged defaults. For independent comparisons use MoonRoute plus MoonShadows (1.23 instead of 1.14), MoonGlint (.7 instead of 1) or MoonClouds (.75 instead of 1). PairedMoon also accepts MoonClouds. NOT RUN for these adjustments at this checkpoint.

## Reading gusts • 022

Press J in regular play or Showcase to compare three live samples 15 m apart. The arrow turns relative to the view. The number is mean speed and the bars show Gust At, including the weather profile gain. Wind at rest zeros the bars. These are local field samples, not measured blade deflections, forecasts or a per-particle readout. No new replicated state or waymark changes.

- PASS for 022-Walk. In regular Windward PIE, add GustDisplay to the WindTest, ShoreWalk, SunsetTest, CoastAudio, GroveTest, InspectTest, CoastShots and SwellTest route. Verified initial off, toggle on, movement, wind reversal, first and third person, focus and toggle off. Grounded at X 6681 cm. Captures 715–719 show independent bars and a camera-relative arrow. First sampled values .408/.151/.400 at 6.59 m/s. Reached 13.282 m/s.
- PASS for 48 tool tests. Build Tools/GustTrace.cpp as C++17 and pipe `GustTrace display probe` into `python -B Tools/GustAudit.py trace - --interval .1 --display`. The 1,800 samples at the origin had strongest adjacent correlation at +1.6 seconds (.946 and .938, versus .744 and .732 at zero lag). This is a stationary three-minute CPU probe.
- PASS for 022-Pair with PairedFace, WindDial and GustDisplay. The client enabled the overlay while the host retained a clear view. Both views reached calm while the swell continued. Final position discrepancy 0 cm, no network object warnings. Paired PIE timing over 710 frames had p95 16.675 ms and GPU p95 11.433 ms. Overlay cost is not isolated. Internet tests and human acceptance remain open.
- PASS for package 022, 4958011. 1280×720 Windows Development smoke reached X 1654.75 cm on L_Windward. Launcher, receipt and verification record agreed. The display itself was checked in PIE.
- /root/fidelity reviewed 715–719 and flagged conflicting J hints. Core changed the wind notice to “J Gusts” for the next checkpoint. /root/optimization found no reason to change HUD timing based on the paired run. Keep capture spikes separate from ordinary gameplay. Small viewport readability with J on remains untested.

## Wind-driven showers • 023

Showcase 3 and comma for the squall, 4 for the tempest, Y to calm and restore the wind, 1 to clear the shower. The shared transition delays rain until after the wind starts to rise. Rain At samples a moving field with the same integrated wind clock as the cloud layer. Per-view streaks fall at different speeds and bend with the local gust. The 2,400 drop limit is independent of the 640 spray quads. No terrain generator, save or map revision. Windward inherited the new rain defaults without a map rewrite (023-Saved).

- PASS for the C++17 RainProbe and all 48 Python tests. The probe covers interrupted transitions, spatial continuity, motion of the pattern and coordinate wrapping.
- FAIL on the initial 023-RainTrial return to walking. Period from the first view advanced the camera. The route now enters and exits Crosswind to return to the character. Closer rain strokes were shortened and softened after visual review.
- PASS for 023-RainFinal, Balanced PIE, seed 109, FaceRoute with FiveFaces, RainRoute and FaceShots. Verified rising wind before rain, local intensity .298 in the squall and .916 during the storm, then zero in morning. Shots 728–736 include tilted rain, vertical rain at calm, renewed wind and cleared sky. J was enabled and O omitted the HUD. Eight view checks and 1055.7 cm of grounded travel passed.
- Limitations include sparse streaks from some angles, a local rain volume with no distant curtains, no roof or canopy interception, wetness, impact rings or dedicated rain sound. Local particles are cosmetic. The rain field is shared.
- PASS for 023-Pair. Balanced local listen server and client with WindDial and GustDisplay agreed on rain at the same position and time (1.0), calm, restored wind and final movement (0 cm discrepancy). Frame p95 16.699 ms and GPU p95 11.815 ms across 711 measured frames. The saturated sample alone cannot establish spatial agreement across an entire island.

- PASS for 023 Win64 Development, verified at c69f44f. The owner still saw repeated sea and tree patterns.

## Crossing seas and squalls • 024

Showcase 4, comma and Y for a calm patch with falling rain. Toggle Y again to restore wind. Walk to the water in third person. Native Windward now uses MI_StormWake, MI_WildFloor, MI_CanopyFir, M_CanopyGrass and SM_BoulderFit. Geometry and saving stay on generator 1.

- PASS for 52 Python tests, 17,500 C++ swell cases across old and new waves, and the rain integration probe. The native spectrum and Water At share 16 wave vectors, gravity dispersion and a smooth height limiter. The shorter crossing chop and rain are visual. The terrain only tracks profile wetness. It does not store puddles.
- PASS for 024-PatternBefore, PatternAfter and PatternStorm in rendered UE 5.9. Each captured 50 fixed-view shots and walked over 10 m afterward. The first change left prominent offshore stripes. With the final wind chop and a rougher foam edge, median 16–40 px alignment on ten shore frames fell from .937 to .780 (crop .47 .42 .96 .82). Crosswind alignment fell from .758 to .651, but its repeat score increased from .184 to .207. Rain and reflections affect the result. Three-second bursts do not establish long-term motion quality.
- PASS for 024-RockWalk. Four tilted/scaled placed hulls intercepted both shoulder probes at local x 107.98 and 100.07 cm. Convex contact can bridge small hollows. The storm route logged 1,830 ground strikes and 65 character bursts in the first 480 measured rain frames with mean game-thread rain time .547 ms. Head and arm splashes are sampled from bone positions. There is no per-drop skeletal collision or canopy shelter. The new wake can blend into shore foam and the last four contacts are shared between walkers.
- PASS for 024-WetFinal. Ground moisture rose from zero to .886 and fell to .688 after the shower. Nearby rain rings remained subtle. Local listen server and client agreed on .590 moisture and 1.0 local rain (024-Pair). On the Balanced paired route, frame p95 was 16.677 ms and GPU p95 13.290 ms over 713 frames, up from 11.815 ms GPU on 023. This measures the combined change inside PIE. Packaged timing, owner acceptance and internet play remain unverified.

- FAIL for the 024 release check. The archived log reaches X 1655 cm and normal exit. The test expected SM_Boulder and rejected the new SM_BoulderFit. The worker retired the candidate and kept 023 available. Regression checks cover both names, positive grass tile counts and missing data.

## Woods and meadows • 025

New World Version 2 uses a shared procedural field for tree density, ground cover and height. The landscape mesh, sea, collidable firs and rocks are still generated for the whole island. Local cosmetic grass uses deterministic 12 m tiles with a turn buffer, distance culling and a single shared material instance per world. Tiling may briefly reveal gaps after a camera cut. The editor preview generates grass near the landing only. Version 1 waymarks preserve the earlier distribution.

- PASS for 53 Python tests and the four-seed habitat probe. 025-Marks created a version 1 test waymark, moved to version 2, recovered the original position in version 1 and continued on version 2. Probe saves were isolated. This is a compatibility test in the current binary.
- PASS for 025-ViewsMotion. 50 samples, all wind settings and 10.55 m of walking in the same session. Showcase 4, period four times for the meadow, again for the forest and again for the edge. The meadow contained 4,991 grass patches. Crosswind had 858. The dense stand had 4,653. Fir cards are still visible up close.
- PASS for 025-Wade on Windward. The island placed 7,992 firs versus 2,191 previously. Four fitted rocks passed both shoulder checks. Three wading contacts each emitted 32 droplets and the character returned to dry ground. Mean game-thread rain time across 480 frames fell from .547 to .440 ms. Visibility varies with exposure, weather and angle. No claim of full fluid simulation.

- PASS for 025-Wet and 025-Shared. The first paired check incorrectly required every local grass batch to match. The revised check still requires an identical island, terrain, trees and rocks. Host and peer saw 48 and 54 grass batches. Counts and three sampled transforms agreed in each of the 39 common tiles. Rain and wetness also agreed. Balanced paired frame p95 increased to 21.06 ms and GPU p95 to 18.94 ms across 673 frames. Dense foliage needs further optimization. No internet co-op or packaged frame timing result.

- PASS for Win64 025 at 05580a5. The offscreen packaged walk generated 48 local tiles and 3,847 patches at the first settled report and reached X 1655 cm. The launcher advanced after verification.

## Local rain • 026

Press R to cycle through showers, heavy rain and clearing. Solo and listen hosts can change the weather while walking. Ordinary islands keep their current wind and daylight clocks. The rain layer changes light, fog and cloud cover, then restores the authored conditions. When a showcase profile is selected it controls the sky, and R adjusts just the rain. Windward uses a native looping stereo Sound Wave, authored from the original signal in Tools/RainSound.py. Local playback gain follows the moving shower and wind exposure.

- PASS for 026-Weather in UE 5.9. The standalone PIE route walked 840 cm across two interrupted transitions and returned to clear conditions. Sun intensity changed from 8 to 5.005 to 2.240 and back to 8. Rain audio reported playback, then silence, with .679 ground wetness retained at finish. Automated playback state does not verify subjective audio quality.
- PASS for 026-RainDial. Local listen host and peer agreed on rain and moisture. The client could not override the host shower. The peer moved 14.81 m with zero final position discrepancy.
- PASS for 026-Motion. The new fir shader uses staggered shoots and filtered fine needles. Wind deformation fades from 85 to 135 m. Beyond 145 m the renderer can skip vertex displacement. The grass mesh changes detail earlier without removing patches. The first combined paired run had GPU p95 of 19.12 ms. An additional trial switches fir detail levels earlier.

- PASS for 026-Distance after the fir change. Balanced paired frame p95 measured 20.05 ms and GPU p95 measured 18.29 ms over 682 frames. A single run per setting does not establish a sustained speedup. No packaged frame rate or human co-op result.

### 027 · Standing depth and forest shadows

Core integrated E01 2735eed with all-role pawn installation on Windward. UE 5.9 Development Editor passed. On the ordinary shoreline 027-Wade reached X 7517 cm, at least 335 cm beyond the first sampled crossing of the former limit. Last wake at 124 cm water depth, dry return at X 6691. Captures 1107–1109. The authority now uses a replicated 145 cm mean-depth cutoff. No swimming. 027-Marks passed isolated save, new, earlier, latest, selected, rejected selection and clock sampling. 027-Pair passed local listen PIE, server travel 1476.7 cm, settled difference 0.0 cm, independent views, matched wetness. No remote network claim.

025-OwnerVSM-2103 logged an Epic non-Nanite marking queue overflow. Replay 027-StressStock on the other affected island ca62fc4c overflowed at -1.5, 027-StressHalf overflowed at -0.5. 027-StressZero completed 38 seconds of turns and walking without that message. Peak reported overlaps 1236, 438, 184 respectively, diagnostic samples only. Epic now uses directional bias 0 for moving and stationary light. Retains dynamic shadows with softer fine edges. Warnings remain enabled. Repeat with ShadowWalk.py and -unattended -ShadowWalk -ShadowStress -WaymarkTest -ShadowDiag. Long play and all seeds remain unverified. The default Showcase walk itself did not reproduce the owner report. Use verified 026 for rollback, saves unchanged. Package, Fidelity and Optimization pending.

### 028 · Field book and daylight

027 was published from 4898afd. Subsequent play reproduced non-Nanite marking overflow, including on the owner route. Keep diagnostics enabled. The bias change alone is insufficient. The next investigation is a separate Nanite fir with preserved collision and fallback.

Core merged I01 through b2c7e61, enabled its HUD and added the Settings → Keybinds page, host wading control, dynamic Field guide and local daylight compensation. UE 5.9 Development Editor, D:/UnwrittenLands/Evidence/028-Frontc.log covers first arrival, dry save, new island, earlier entry selected by displayed number, latest and cancel. 028-Bindd tests H to Q, W and A swap, sprint release, reset, camera exposure apply, disk read and camera reset. The first review found a blank canvas and an invalid Slate text layout scale. Both were corrected before delivery.

Compare Tests/WayfinderTest-028-Bindb and -028-Bindd Saved/Screenshots/FieldGuide.png. In these 1536×864 clearing frames, the upper 36% of the image at luma ≥250/255 drops from 7.693% to 0.028%. Lower-right meadow p95 drops from 227 to 210. These are sRGB screenshot diagnostics with animated vegetation, not calibrated light measurements. Daylight defaults to −0.5 EV, bloom .21, local contrast .72 highlights and .73 shadows. Moonlit Waters retains its night meter. F10 remains available if the guide key changes. Known limits include keyboard and selected mouse rebinding only, single master volume and the ongoing shadow investigation. Keep verified 027 as fallback. No change to save identity.

028 published bb334cb with verified movement. Refinement review confirmed legible remapped guide, exposure retention, and a misleading Showcase caption and interface reset scope. Core corrected both for 029. No controlled timing claim. D:/UnwrittenLands/Evidence holds request, smoke, file manifest and verified receipts.

### 029 · The moving strand

UE 5.9 Development Editor and native asset creation passed. 029-Author, Needles and Promote preserve the Windward source hash and asset log. 029-StrandA and StressA found a missing Nanite permutation. MI_NaniteNeedles now explicitly opts in and 029-ShowA completed with wind enabled, without the material fallback or queue overflow. This short test cannot establish long-term shadow stability. Use ShadowWalk.py with -unattended -ShadowWalk -ShadowStress -ShadowSoak -WaymarkTest for the longer ordinary v2 clearing case.

029-StrandB on the saved level measured a 119.45 m still shoreline, 156 analytic observations over 16 seconds from −6.23 m to +5.20 m relative to that line. ScreenShot01120 and 01121 are a fixed-camera ebb and flood, not the extrema. Shading uses actual pixel displacement for foam. Water queries approximate the triangulated surface. Wet sand follows the swell envelope, not a history buffer per grain. Trace Creek Course returned 56 downhill nodes with floor checks, no rendered stream. Portable MSVC Creek, Swash, ShoreGrid and TestLandform passed. 029-Wade passed wet save rejection, wakes through 139.5 cm mean depth, recovery at 147.9 cm and a grounded return. 029-Legacy passed v2 → v3 → v2 travel and wind restoration.

029-BindB verified exposure survived interface reset, reload and subsequent camera reset. 029-Faces captured all five views and the corrected Showcase menu. First pair test still treated v3 camera-local grass as persistent. 029-PairB compared 39 overlapping tiles, 7,381 trees, 3,128 boulders and 48 synchronized wet/dry samples (27/21). Settled location discrepancy 0 cm, separate cameras and matched soil and rain in local listen PIE. No WAN, physical-controller or owner acceptance claim. Keep 028 as the rollback for older waymarks. v3 saves require a v3-capable build. Package and independent refinement pending.

029 published 11f242c. The packaged 029-Smoke log confirmed terrain digest 65c76b9b, movement, 7,381 firs and local grass. One issue was specific to the cooked default SM_FirNanite slot. The island component uses the correct MI_NaniteNeedles override, but M_BreezeSpruce on the underlying mesh raised a Nanite usage warning at load. Keep 028 for legacy fallback and 029 for v3 saves.

Fidelity reviewed 1116–1124 and 029-Faces. Retain the daylight grade, investigate a lighter transition at the exposed edge and broken reflections behind a retreating wave. Moonlit forest shadows need separate evaluation. Optimization found an unnecessary exposure calculation outside the coastal band. 029-ShowA had 11 opt-in shadow overlap diagnostics with a maximum of 187 pages and no marking queue overflow. 029-PairB Balanced CSV p95 frame 20.34 ms over 676 trimmed frames. This was a small editor window with different geometry from 027. Neither native-resolution performance nor a lasting shadow fix has been established.

### 030 · Foam, reflected light and fir material

030-Author and 030-FilmMap confirmed the fir mesh slot matches MI_NaniteNeedles after reload and promoted MI_Afterwash and MI_Lace on L_Windward. The sand samples the shared wave train with a short delay, modulating roughness close to the water. This is an approximation without stored fluid history. Foam thins across the last centimetres. 030-Film passed the unsaved trial. 030-Final on the saved map measured 154 samples over 16 seconds, −6.23 to +5.20 m. ScreenShot01127 and 01128 show the edge movement. The extra sheen is subtle at this angle. Development Editor compile, MSVC landform coverage and TestCoastSmoke passed. The latter rejects a packaged Nanite usage warning even when the foliage counts pass. Long shadow stability remains unverified. Restore the 029 material pair together for visual rollback or run 029 for full rollback.

030-Faces completed all five views, with a video memory exhaustion warning on the images during a simultaneous 029 owner launch. Exclude this run from timing and quality acceptance. The isolated test exited. Stop new GPU trials while the owner plays and add mid-run yielding to unattended reviews. Package smoke pending.

030 review at 2dcded7. Fidelity compared 1120 and 1127 at matched ebb. The left foam band fell from 22 to 19 bright pixels per column. Keep this pair. Golden Coast retains the central glare. Retest a water-only reduction against matching phases. Optimization found overlapping offscreen workloads on both 029 launches and a separate 642 ms handled Slate text scale ensure immediately after a Showcase photograph. Menu frame rate remains unmeasured in isolation at native output resolution. I01 already moved CheckShot to the core ticker on its own branch. Test the integration before closing that defect.

031 in preparation. MSVC TestStoneClearance passed 100,000 synthetic rotated pairs. 43,955 retained full size, 27,377 reduced and 28,668 excluded. This deliberately concentrates on rock edges and is not a world density estimate. The eight projection directions include the full tilted convex hull and reserve 43 cm for wind. Check both halo size and actual gust clearance in the nearest-stone route and compare deterministic tiles in the paired visit. No terrain, collision, waymark or authority migration. The Sun Glint Scale trial remains at unity in production. Two admission and two lease tests passed. The launcher script passed PowerShell parsing and was installed with a prior copy retained. Existing sessions and the already-running 030 worker still use their original logic. Unreal compile, rendering, packaged verification and independent review for 031 remain pending.

030 published 2dcded7. 030-Smoke verified 7,381 firs, 3,128 rocks, digest 65c76b9b and walking, without the previous material fallback. 029 Showcase closed cleanly after a 21-minute visit with a handled text layout error after the shutter. No marking queue overflow appeared in its log. This does not qualify the ordinary clearing shadow case.

### 031 · Rock clearance

Developer Editor compile passed. The 031-Stone route hit an obstructed view despite passing movement. 031-StoneB selected two stones with grass nearby and captured reverse angles on the first. ScreenShot01132–01135 show clear faces, with conservative bare ground at the perimeter. 3,128 rocks, 74 vertices per fitted hull. 031-Pair passed two local players, 39 matching shared meadow tiles, zero settled correction and 27 wet, 21 dry synchronized waterline samples. 031-Menu used the isolated editor game at requested 2048×1280 Epic. Three 180-frame menu windows averaged 76.31, 73.91, 66.41 FPS and field windows 76.67, 69.50, 70.98 FPS. No sampled frames exceeded 33.3 ms after warm-up. Offscreen timings do not measure input latency or packaged opening hitches. Pending package, owner retest, tighter grass margins and integrated shutter check. Roll back to 030 for the previous scatter. No world migration.

031 published 3ff8de6 after the isolated package test confirmed 3,128 rocks, 74 fitted vertices, 7,381 firs, digest 65c76b9b, local grass and movement. 031-Smoke exited normally. Both reviewers identified double counting of 20 cm per side in the SM_Marram fit. Fidelity checked all generated blade positions against the undeformed LOD0 box. Optimization counted 99 exclusions and 166 reduced patches from the initial 3,959. The two-player editor p95 rose from 20.34 to 28.38 ms, while GPU p95 fell from 17.35 to 16.20 ms. Increased game-thread waits persisted after grass settled. The runs do not isolate a cause. Profile that path separately before trading quality for a speedup.

### 032 · Fresh water trial

First unsaved 032-Trial generated a 219.10 m course, 17,986 vertices, 20,526 triangles, 12.40 ms construction. 350 inland water checks, wet-save rejection and grounded movement passed. Ring and footfall events fired. After a shower the sampled depth rose from 11.00 to 13.03 cm with 0.676 surface wetness. The original capture showed a trunk in the water, so it is excluded from visual acceptance. The follow-up omits trunks close to an active creek. This changes nearby foliage and tree collision in compatible v3 islands. It leaves floor triangles, waymark schema and the Five Faces reference geometry unchanged. The creek is a shallow layer following the existing terrain, with downhill animation and a wetness response. It does not simulate erosion, hydraulic barriers or real catchment discharge. Clearing Creek Material and rebuilding restores the previous dry slope and tree scatter.

MSVC Rill verified connected centreline sampling on 16 of 24 synthetic island cases, eight dry cases, negative-coordinate triangle selection and an excluded source at recovery. TestStoneClearance passed. 57 Python tests passed after allowing for filesystem clock skew when switching launchers. Native and portable results are distinct. Still pending combined rendering, multiplayer, standalone packaging and review.

### 032 · Windward creek and banks

Supersedes the first unsaved runoff experiment. Seed 1166, radius 512 m, relief 84 m, version 3. The initial fixed grade dug a trench up to 4.46 m below grade in the upper reach (032-Reach, shots 1170–71). Rejected. Resampled the low bank and allowed steeper natural descent. Maximum centreline incision to the water surface now measures 0.75 m on this seed. The local collision subdivision and FloorAt use the same triangle split. The deck of original grid samples and the waymark recipe digest are unchanged. Physical terrain, rocks and trees near a creek can change on existing v3 visits. Keep 031 for rollback.

Development Editor rebuilt. 032-Slope passed, shots 1179–82 show both ends of the measured range, 1.4 to 5.5 m. 032-Ford passed 931 inland samples, 91 reverse flow samples on separate cross sections, first and third person wading and wet-save rejection. At the clearing ford rain raised depth from 26.33 to 28.36 cm. 032-FordPair matched 152 path nodes and 133 inland midpoints on a local listen server and client including velocity, with matching rain response at the source. 032-Edges yielded to the owner pause, then 032-EdgesB passed on the existing two stone positions. No change to the rock clearance envelope after that retest.

Bed colour, bank width and embedded cosmetic shingle respond to the local environment. The flow is a steady approximation with signed circulation and advected shader detail. It cannot account for every rock, transient flood dynamics or a network of tributaries. A local synthetic particle loop is evidence for the current function only. Tests ran with audio disabled. Packaging and checkpoint reviews pending. Living Horizon handoff 68ef625 is in the integration register. No native throughput claim.

032 published as de7674e. UE 5.9 Win64 Development import, cook, isolated launch, movement and normal exit passed. Four slots 029–032 at publication. The single packaged smoke recorded 750.72 ms total generation including a 443.14 ms mesh/collision interval. This does not qualify steady play or a native-output benchmark. 61 Python tests passed. MSVC tested 24 recipes with 12 viable channels and 12 dry, plus the actual Windward seed. Wet mesh vertices retained at least 3 cm below the original ground for rain rise. Collision is authoritative, but this is an incision check against the pre-channel floor, not a guarantee against wave overtopping.

Fidelity kept the revised banks and traced repeating white flecks to identical packets trading places every 0.704 s. Optimization found paired rain cost at frame 360 rose from 0.561/0.617 to 0.829/0.911 ms on different runs. A padded local bounding box can skip the fine-grained map lookup for remote points. No isolated performance attribution. Both reviews used 032-Slope, 032-Ford and 032-FordPair. Keep M_Rill as an editable material fallback. No O00/O10 acceptance implied.

### 033 · Current and tidal outlet

M_Estuary gives each arriving layer an independent texture origin, changes it at zero weight and reduces low-shear foam. Preserve M_Rill for rollback. Ocean waves sample the original shoreline lattice. Contact tests still compare against the carved floor. M_Estuary and the water query share CoastEstuary and CoastSwash. The creek surface tucks under the shore wave at the outlet. This remains an approximation, with exposed gravel possible between waves. No terrain or save change relative to 032.

Editor compile and 033-Author, Trial, Map, Final, Pair and Strand passed. Shots 1203–08 use a stationary camera in dry weather and rain, with dry offsets 0.718 and 1.413 seconds. 1209–11 show the outlet. 931 inland checks, 91 reverse samples and 240 sea samples at the mouth with 76.60 cm vertical range. 154 beach transects showed 11.43 m horizontal travel. The two-world run matched 152 nodes and 133 inland midpoints. Rain at frame 360 averaged 0.502 and 0.492 ms after skipping remote creek map lookups, compared with 0.829 and 0.911 ms in 032. Different simulation frames and impact counts preclude attributing a speedup or claiming equivalent native performance. MSVC passed 290,880 synthetic mouth samples and 63 Python tests passed. Cook and refinement reviews pending.

Campaign PR 7 replay reproduced, proposal still isolated. PR 8 at 0c64481 passed nine governor, nine shadow and eight qualification fixtures in a source-only review. No live profiler, elapsed clock or resource patch activated. Continued verification belongs to the individual returns.

033 published as 09dfaa0 with slots 030–033. The packaged movement and exit check passed. The O09 replay at c6932e5 confirms a 651 ms island build including 101.63 ms for the creek. It also flagged 300 pipeline creation hitches by frame three and 39.254 s to LogExit. Cache state unknown. Separate startup and shutdown from steady play.

Fidelity kept M_Estuary. The bright area in the stationary central ford crop fell from 5.61% to 1.46–2.46% across three dry captures. The rain captures have different wetness. Shots 1209–11 show gravel emerging and submerging at the outlet. Optimization found frame p95 rose from 22.72 to 27.41 ms in 032-FordPair versus 033-Pair, while GPU p95 moved from 17.44 to 17.78 ms. Eight frames exceeded 33.3 ms in 033 including three over 60 ms. The paired samples have different lengths. Keep this regression under investigation.

### 034 · High-water line and local performance capture

The original island tick sampled a single frame's delta about ten times per second. O05 from 44b9a6a passes elapsed actor time into weather and initializes without advancing. Control30 stopped with an early assertion because sea blend lasts 1.8 times the air transition. The corrected 033 controls Base30 and Base60 at the same beach measured 0.3098 and 0.1787 cm/s respectively. Both crested at 78.96 cm. The intended recession is 0.8 cm/s. These are material parameters on the dry side of the active wave, not water speeds or a performance benchmark.

At the outlet, preserve the original wave phase and use the incised floor to evaluate wet derivatives. Cache one swell gain per mouth query. Estuary and Swash passed in MSVC, including 290,880 mouth samples and the flat-normal regression.

O00 and O06 are selected returns from 0c64481. The replay matched all 13 summary fields on two trimmed traces of 394 and 225 frames. Oversized windows were rejected. Core owns session lifetime and launcher handoff. See 23 for I01. No HUD change, default capture, generated frames or altered quality. Simulated launch failure cleared the intent marker. Direct-launch contention and owner acceptance remain unverified. Revert the elapsed change independently in Island.cpp and Horizon.h. Restore 033 for the previous gameplay and the prior launcher separately for the old handoff.

Editor build and 66 Python tests passed. Elapsed30 retreated 9.666 cm in 12.049 game seconds (0.8022 cm/s) and Elapsed60 retreated 9.606 cm in 12.006 (0.8000). Measured Slate callbacks per game second were 28.38 and 56.47 at the two caps. Storm reached 78.960 cm in all four captures. Shots 1215–30 show the same wet beach and a subtle change under strong reflection. 034-Pair matched the storm runup within 0.005 cm at one rising sample. The two local worlds agreed across 133 creek midpoints, including velocity, then passed the rain depth and movement checks. Separate client recession and late joins remain unmeasured.

The comparable PIE pair profile 011202 retained 625 frames across 11.93 s with five trimmed from each end. Frame p95 was 23.31 ms, GPU p95 17.20 ms, one frame over 33.3 ms and none over 50 ms. This single result lies between the previous two frame p95 values. It cannot establish a speedup or close native qualification.

034-Mouth passed 931 checks, 91 reverse-flow samples, first and third person entry, wet-save rejection and runoff. Shots 1231–42 cover the ford, rain rings and tidal outlet. 034-Observer passed Wayfinder actions with an explicitly enabled offscreen session. Shutdown reported a full 512 engine intervals. The mean belongs to that mixed UI exercise only. No interactive performance page or overhead qualification yet. Packaging and refinement reviews pending.

034 refinement on 33f2cfb kept the elapsed change. The first row above a mean red-minus-blue threshold of 70 across x=967–1174 starting at row 370 moved from 436 to 426 in both candidates. Controls shifted three to four pixels. Treat this as a local colour comparison only. The ford and mouth retained visible rain rings and tidal cover. Repeated dark flecks in shots 1234–36 and 1241 motivated an isolated sediment trial. Water p95 was 0.24 ms in both pair runs. Opening a second project editor after admission could invalidate a profile without detection. Core is narrowing the exemption to the owned review process tree.

034 published and verified as 33f2cfb. Slots 031–034. Win64 Development launched on Windward and completed the movement and exit check with the same 65c76b9b base digest. Island initialization took 683.79 ms in this single packaged run including 96.25 ms in BuildCreek. No steady-state inference.

### 035 · Riverbed comparison

Keep the collision and water inputs together through SampleGround. SampleEnvironment previously located the same triangle three times, WaterAt twice. The two queries now each locate it once. Floor-only calls do no wave, runoff or current work. Keep dry triangles, leave the input height alone on miss and sample original sea depth where a tide can enter the carved bed. No shared node cache or authority change.

The host monitor now exempts the review and its child processes during execution. Another session on this project or an unreadable editor command line makes the measurement ineligible. Admission still checks the owner session before taking work. No process termination. The 68 Python checks include a simulated second editor and restricted inventory.

O02 from 737dc26 dry-applied cleanly. Leave it independent of this comparison. I01's local page at 9e580ba uses the 034 session and distinguishes engine timing. O00 unit data from 499d374 requires a separate RHI trial. Neither that instrument nor new I01 and character drafts are in this checkpoint.

The 034 control and 035 trial both produced 4c8baa676ab89cdacade49348a3198661777a2e6313603bd92cab9eb4f555213. This covers 453 course samples and 2,261 cross-section samples including repeats. Pack the three water flags, local contact floor in world space, depth, surface, normal and particle velocity in a fixed order with WaterAt pinned to two seconds. This tests one seed, not every recipe.

MI_Alluvium is a separate native instance. SlateContrast and GravelCover in the Stream bed group control the fine mottling and shingle. Larger deposits follow existing terrain fields. Keep the previous MI_Riverbed for rollback. At the stationary ford (1234–36 vs 1246–48) the standard deviation of the 6-pixel luma residual fell from 3.04–3.09 to 2.05–2.12. The exposed outlet (1241 vs 1253) went from 7.52 to 4.56. Compare the centre 32–68% of width and 53–84% of height against the mean of four axial neighbours. These are contrast checks on single views with moving water. Some mottling remains. Embedded stones and rings remain distinct. No extra texture samples or mesh changes. GPU impact unmeasured.

035-Map and 035-Final passed after reloading the saved L_Windward. Same contact hash as 034, 931 centreline tests, 91 backflow samples and 240 tidal samples. Rain raised the ford from 26.33 to 27.57 cm. Shots 1255–66 show the saved material. 035-Pair passed with the same 152 nodes and 133 midpoints. The 013159 PIE trace retained 599 frames in 11.92 s. Frame p95 rose from 23.31 to 25.55 ms, GPU p95 from 17.20 to 17.81 ms. One frame exceeded 33.3 ms in each run. No speedup claim. Retain 034 for rollback. Packaging and checkpoint reviews pending.

035 review at 304497f kept the new material. Rec.709 contrast at the exposed outlet fell from 7.42 to 4.32 on the saved map. The reviewer singled out a bright circular footstep in 1257. A separate wake trial can reuse the current and breakup fields without altering the ocean, surface displacement, rain or authority.

Core split the completed 035 profile at the two Y events, using FrameAudit's nearest-rank calculation and five-frame trim. Rows [251,381) contain 27 of the 30 slowest frames. In this interval frame p95 was 28.34 ms, game thread 21.88 ms and game-thread event wait 11.52 ms. The equivalent 034 interval yielded 23.71, 17.55 and 7.40 ms. GPU p95 went from 17.19 to 16.17 ms. Positive scope readings can overlap. Do not sum them. Repeat unmodified 035 before attributing the difference to a subsystem. The lease exemption assumes wrappers launch only their own review processes.

Core replayed the proposed O02 projection in isolation with MSVC precise arithmetic. Boundary and dry-depth probes passed. All nine values per generated vertex matched in the offline comparison. On Windward 241,485 interpolation groups became 53,497 and 16,627 distant nodes skipped the fine noise. Seven of eight local trials were faster with overlapping ranges during unrelated background work. No adoption or Unreal savings claimed.

035 published as 304497f. The Win64 Development cook, isolated movement check and normal exit passed, with 032–035 retained. On 035-PairRepeat, profile 014042 contained 626 retained frames, frame p95 22.14 ms, GPU p95 17.87 ms, zero over 33.3 ms. The middle Y interval [250,417) contained one of the slowest 30 frames with p95 frame 19.80 ms and game thread event wait 6.57 ms. The earlier cluster was not repeatable in this second observation. Do not infer a sustained improvement or attribute the change to creek sampling.

### 036 · Footfalls in moving water

The initial 035 ford shots 1267–78 showed a broad white ring. Trial 1279–90 broke the ring but lost too much definition. Retain those receipts outside the game. 036-Step shots 1291–1302 use M_CreekWake, derived from M_Estuary. The local signed current transports the pulse with a bounded offset. A narrower main crest and a weaker trailing crest follow the existing streaks. Rain strikes, tidal displacement, ocean wakes, collision and authority remain independent. Reassign M_Estuary for rollback.

The step review samples a forward step in each direction at the clearing, then targets a measured return lane. The water velocity at the last start had X −43.55 cm/s. Actual steps generated three events in 26.7, 26.5 and 11.0 cm of water. Windward directions, distances and capture times are in the private logs. Four screenshots per case include capture overhead and are unsuitable for frame timing. Timestamps, camera and foot position differ slightly across runs. Glare makes the reverse lane hard to judge. These wakes use local advection, not tracked water parcels or a solver for individual rocks.

The original unit check incorrectly assumed the two unequal peaks had a midpoint trough. It now samples between the peaks. The 71 Python tests passed. The material compiler and packaged smoke checks include the new material name.

036-Map, Ford and Pair passed. Saved shots 1303–14 include footfalls in 26.5 and 31.3 cm of water, separate rain impacts and the exposed outlet. The same 2,714-record hash matched. Local host and peer matched 152 nodes and 133 midpoints. Wet line values differed by 0.048 cm during the rising storm. The 014818 profile had 564 retained frames, p95 28.47 ms, GPU p95 17.19 ms, 12 frames over 33.3 ms and three over 50 ms. Investigate this timing regression separately from the cosmetic material. This route does not isolate an active footfall. Retain 035. Review and Win64 publication pending.

036 refinement on ddfbcc0 retained M_CreekWake. In 1257 and 1305 the near-foot area above luma 190 fell from 29.1% to 9.2%. The reverse lane needs a side view away from glare. In 014818 all twelve frames over 33.3 ms occurred in rows 35–72 during the opening sprint. Rows 66 and 67 reached 118.81 and 116.33 ms with GPU below 15 ms. No matching shader spike. The paired run did not log footfalls. Repeat the same route before timing active footfalls without screenshots. No causal attribution. Keep 035 as rollback until the package passes.

036 published after verified standalone launch, movement and exit. The launch target stayed on 036 during the 037 integration. Keep 036 for comparison. The product and PIE timings have different workloads.

### 037 · A field report and the creek crossing

Core selected the O02 projection from 737dc26 and the Wayfinder UI through 73df90c on the existing HorizonMode. The UI return includes the graph, report, Expedition creek reading, photo album and notes, lens, audio, control and solo tuning pages. The shared Observatory stays local and off by default. These are engine frame intervals. The instrument does not establish presentation rate, GPU throughput or performance qualification.

Core stores applied v5 preferences separately in Interface.v5.txt, reading the older Interface.txt when no v5 file exists. The 037-Options isolated v3 trial preserved the old file byte for byte and carried its exposure value into v5. Returning to 036 reads the old settings. Later changes in either version do not synchronize. The review reader can now check the production game mode explicitly.

O02 delays interpolation until the winning segment and skips dry shaping beyond the blend reach. The fixed replay matched all nine vertex fields on 855,789 vertices. Windward interpolation groups fell from 241,485 to 53,497. The 037-Ford Unreal test retained the 2,714-record 035 digest, 931 channel samples, 91 reverse samples and widths 1.4–5.5 m. The outlet tide spanned 76.6 cm. 037-Pair matched 152 nodes and 133 midpoints across host and client and passed storm runoff. In 020135, 651 retained frames had p95 21.40 ms and GPU p95 18.08 ms. One frame reached 50.27 ms. The 036 opening sprint cluster did not recur in this run. No isolated speedup claim.

The 037-Wake pass logged three real footfalls with screenshots disabled, including current X at −43.55 cm/s. In 020948 the 633 retained frames had p95 16.68 ms, GPU p95 9.41 ms and one 40.14 ms frame. This includes settling, movement and idle time in a single PIE view. It cannot isolate the shader cost. 037-Side held the camera within 1 cm at the return lane. Shots 1327–30 reduced glare, but capture stalls pushed the second sample to 0.734 s and the third to 0.751 s. Visual transport still needs independent timed passes.

037-Cost rotated disabled, recording hidden and graph visible in nine 180-frame unpaused intervals. Median of each condition's three p95 values was 12.77, 13.39 and 13.06 ms respectively. Overlap and order effects preclude ranking. 037-Actions, Options, Optics, Faces, Bindings, Meter and Creek passed with isolated players. The first Creek view exposed a malformed degree symbol. On the subsequent rebuild 037-Compass verified its corrected position and 1.42 m/s at 26 cm, and 037-Shutter verified the photograph marker in the stopped snapshot. 71 Python checks passed. Keep the draft UI branch separate. Revert UI independently of CoastRill.h for source rollback.

037-Deep passed solo tuning and timed display reversion. 037-Profile alternated three unpaused menu windows with three field windows of 180 frames. Median window p95 was 13.44 ms in the menu and 13.23 ms in the field. No slow counts. These are offscreen editor trials, with owner input latency and native packaged qualification open. Publication and both reviews pending.

037 refinement on a7b1574 retained the graph and M_CreekWake. The paired spike was near stop, row 648. The isolated 40.14 ms wake-route frame followed a physics wait and preceded the second input by 16 rows. After each of three contacts the next 72 frames stayed below 17.31 ms. The side view reduced the bright fraction in the same relative crop from 47.8–49.3% to 1.8–8.4%. Replay one contact per target age with a matched ring-free control. O07 at 6ac9e54 found chart minus off p95 differences of +0.286, +0.118 and +0.422 ms within the three triplets. The median is a preliminary condition difference. Repeat with controlled world motion before attributing it to the graph.

037 published after Win64 launch, travel and exit. The log took 48.38 seconds between Slate user destruction and exit preparation. The O10 reader at 805a5be passed four independent fixture tests on Core. It recovered p95 16.68/16.72/16.68 ms for the downstream, upstream and return step windows from the closed 037-Wake log and 020948 trace. This is a replay of the same measurement.

### 038 · Gravel along the channel

CoastShingle uses the carved channel width, grade, bend direction, rocky apron and a separate continuous pocket pattern for each bank. Clusters reach across the wet edge. Larger stones favour the toe of the bank. The broad face sits against the actual floor triangle. No change to the water model, collision, HISM batch policy or authority. Roll back ScatterShingle and the optional floor normal in Creek.cpp and Horizon.h together, or launch 037.

MSVC Shingle.cpp passed nine seed cases and a synthetic bend. 1,324 of 1,959 stones on its inner side. Mean lengths 13.6 cm at the toe and 11.0 cm above. Windward generated 1,518 candidate placements. The engine retained 1,517, with 1,454 tilted over the test threshold of about 5.7 degrees. 038-Banks 1331–34 covers the narrow grassy reach and broad sandy outlet. 038-Ford 1341–52 retained the fixed 2,714-record digest, wet save protection, first and third person, dry depth 26.33 cm rising to 27.57 cm and rain strikes. The close ground still looks soft.

038-Side 1335–40 isolates the ring by removing its timestamp on a transient material during a frozen frame. Three independent real contacts, each timed from its actual shader parameter at 0.25, 0.50 and 0.75 s, in a lane flowing screen right. The difference is clearer in the first two pairs. The last pair is faint. The contacts differ by up to 12 cm and local flow changes across the crest, so these are not a continuous track or a measured drift velocity.

038-Pair passed host and peer movement, storm runoff, wet and dry swash and 152 nodes plus 133 midpoints. 022823 included 649 retained frames with frame p95 20.87 ms, GPU p95 17.73 ms, maximum frame 24.95 ms. Short editor evidence only. Reviews and Win64 smoke pending. Retain verified 037.

038 published for 8f5d177 after packaged launch, movement and exit. 035–038 retained at publication. Both refinement reviews recommend keeping the distribution. Water pass p95 stayed at 0.24 ms in 020135 and 022823. HISM count and culling unchanged. No additional per-frame lookups. The close-up cost remains unmeasured. 038-Side showed stronger rightward than leftward change in the first two pairs. An image-space estimate using the central 30 rows placed opposing peak midpoints about 47 and 66 pixels right of the projected contacts. It cannot establish speed. The later pair remains inconclusive. The small stones still showed the same lichen and cracks as large boulders. Test a separate material instance on the existing shingle batch.

### 039 · Washed stone and rain at inspection distance

Shingle Wear under Island → Hydrology blends the authored boulder material toward reduced lichen, veins and relief on a single transient instance for the small stone batch. A 0.28 damp floor under the stock setting rises with the same wetness as the landscape. Setting wear to zero restores the old boulder override. Preserve the template, collision, maps and large stones. Windward smoke now checks for M_StoneDetail and MI_StoneDetail failures.

The shared rain renderer incorporates the E01 inspection proposal from 6094767. Body splashes use projected size limits of 0.32% and 0.64% of frame width, keeping ground hits, water contacts and random draws. MSVC passed 960 combinations in Tests/Splash.cpp. 039-Shoulder photos 1353–60 include both inspection and follow views. The ordinary 847.8 cm RainWalk passed lens checks at 45° and 90°, reversal and clearing. RainAudit reported 5,279 ground contacts, 176 body contacts and 1,231 peak quads in 874 sampled frames. This is the stock walker, without the separate outfit or a physical controller trial. The bright streaks against the forest need further review. Revert CoastRain.h, Rainfall.cpp and Spindrift.h together to restore the previous splash rendering. 71 Python checks passed.

039-Banks shots 1361–64 retained 1,517 stones. 039-Ford 1365–76 checked the dedicated instance and authoring values. The wetness parameter rose from 0.280 to 0.578 with ground wetness 0.413 and channel depth 26.33 to 27.57 cm. The visual change is subtle. The 2,714-record digest stayed fixed. 039-Pair passed movement, swash, runoff and 152 node/133 midpoint comparisons. The 024330 capture had 445 retained frames, median 18.10 ms and p95 107.19 ms. All 35 retained frames above 33.3 ms fell in raw indices 5–39. Peak GPU time 186.63 ms at row 31 with high cloud shadow and cloud timings. This run stays in the record. No attribution to rain or material changes.

039-PairRepeat passed the same checks without changing the workload. 024508 had 601 retained frames, median 19.13 ms, p95 25.40 ms, GPU p95 17.47 ms. Three frames above 33.3 ms, none above 50 ms. The long opening stalls did not repeat. Keep the arrival issue open for O09 and O03. Retain 038 for rollback. Packaging and review pending.

039 refinement on 9b4275f. F039 kept the washed shingle and shoulder sizing after comparing the same banks and ford. In 1356 a near-white airborne streak spanned 133 of 1,062 pixels vertically. O039 found the early cluster began before the first rain samples. In rows 5–39 median cloud shadow and cloud times were 66.78 and 25.77 ms, against 0.62 and 0.49 on repeat. Their combined time was about 82% of summed GPU time over that interval. Four rows had invalid zero budget and usage. Keep visual settings and investigate cold and warm starts separately. A local record went to O03 and O09.

### Airborne streak trial · isolated

Tests/StreakProjection.cpp compares three visual-only lens responses without modifying the renderer or consuming random draws. The fixed limits retained 66% and 76% of estimated projected area at a 45° lens. A third candidate allows partial magnification. That retained 90% at 45° and 96% at 90°. Max fully faded-in vertical travel at 1,628 px width changed from 167 to 89 px and 69 to 48 px respectively in the candidate. The calculation ignores oblique wind, overlap, terrain occlusion, colour and the actual alpha texture. It does not establish rendered coverage or cost. Keep the live drop field unchanged pending a side-by-side lens trial. The standalone MSVC grid passed at 45°, 60°, 90° and 110°.

039 published on 9b4275f. The Win64 Development worker verified movement and clean exit and advanced the launcher. Stock Windward retained 1,517 stones, the 219.20 m course and terrain digest 65c76b9b. Builds 036–039 retained. 038 remains the previous verified build. The isolated projection test above is outside the package. The first exploratory 29% shortening target did not hold at the widest 110° view (26% measured reduction). The fixture checks reduced length at every angle, the stronger reduction through 90°, and coverage at both zoom and wide angles.

### 040 · Rain in the inspection lens

The live air streaks now use the third response from StreakProjection. Dimensions and opacity soften above the angular width threshold, with partial magnification while inspecting. The trajectory, wind, spacing, count, hit selection, contact splashes and random stream stay intact. MSVC compared the renderer math with the independent expression at four lens angles over 101 sizes and 1,216 depths. Restore the 039 airborne quad lines and remove the two helpers to roll back.

040-Before and 040-After on Windward used RainWalk with -ShoulderReview -StreakFilm -Deterministic -fps=30 -CoastShots. Both completed 849.4 cm, 5,549 ground impacts and 171 character impacts. The 30 logged times, lens angles and local rain values matched. At 45° review 1380–94 vs 1418–32. At 90° review 1396–1410 vs 1434–48. On rows 96–763, luma above 213 and at least 66 brighter than both neighbours 11 columns away, eight-connected groups taller than 60 px fell from 57 to 37 at 45° and 9 to 1 at 90°. Groups at least 6 px tall were 1651/1650 and 1891/1895. These are screen-space proxies that also pick up glints. No fixed-step timing claims.

040-Walk ran without screenshots or fixed time, returning to follow after inspection. 979 sampled rain frames, mean 0.4632 ms on the game thread including submission, peak 1.4208 ms. 5,570 ground contacts and 193 character contacts. This is one local editor run.

040-Pair passed movement, 27 wet and 21 dry swash probes, 152 nodes, 133 midpoints and storm runoff. Trace 025959 had 606 retained frames, p95 23.60 ms, GPU p95 17.42 ms, peak frame 31.45 ms. No reproduction of the 039 startup cluster. Keep 039 until verified publication. Reviews pending.

040 published from 10c4071 after Win64 verification. F040 and O040 both recommend keeping the change. Peak transient white pixels in the inspection film fell from 10,682 to 5,505. Glints are included. The earlier cloud cost spike remains open.

## 041 · Reuse creek corners during generation

Adapted only the node walk from Living Horizon O02, PR 13 at cb89558. Each coarse patch reuses a scratch grid of (D+1)² IDs. Only perimeter vertices enter the temporary stitch map. The full water map and all render, collision and seam vertices stay in place. O04 water compaction stays out pending separate evidence. Restore the previous Creek.cpp walk and remove RillPatch and its test to roll back.

MSVC Tests/RillPatch.cpp compared ownership, ordered vertices, faces and perimeter IDs at every resolution from 8 to 32. Local/Channel041 replayed the 040 and integrated assembly loops with the campaign's detached types. Of 25 recipes, 13 produced courses. All 52 render/tide comparisons matched ground, flow, banks, tangents, indices, bounds and both water maps. Windward temporary lookups fell from 269,312 to 16,832 and keys from 68,465 to 9,290. The 68,465 water points and 21,505 triangles remain unchanged.

041-Banks kept the 2,714-sample water and bed digest 4c8baa67…, 1,517 stones and 1,454 tilted placements. Two editor creek builds took 48.89/50.53 ms versus 72.63/60.78 in 039-Banks. These are single runs. Shots 1453–56 cover grass, shade, beach and ford. 041-Side shots 1457–62 pair a return current with ring-off controls at 0.25, 0.50 and 0.75 seconds. 041-Ford shots 1463–74 include rain impacts, wet stones and tidal outlet. Ford depth rose from 26.33 to 27.57 cm.

041-Pair passed host/client movement, 152 nodes, 133 midpoints, 27 wet and 21 dry swash probes and storm runoff. Trace 031253 retained 631 frames with p95 21.69 ms and GPU p95 18.01 ms. Six frames exceeded 33.3 ms including a 52.01 ms frame. Investigate the game thread spike separately. Keep 040 until verified. F041 and O041 pending.

041 published and verified at 3ff4675. F041 found no new breaks across the inspected banks, outlet or wake pairs. Rightward return motion was visible at 0.25 and 0.50 seconds. The late wake was faint. O041 confirmed the six slower frames clustered around the weather switch after generation, including stalls before rain submission. No cause assigned. In package smoke the 041 creek took 105.62 ms versus 040 at 133.19 and 039 at 102.31. No overall load or FPS claim.

## 042 · Gravel pockets and sheltered fines

The same 24 candidate slots per segment now move along each bank with two seeded noise scales. Each candidate uses the destination bar width, bank turn, substrate and gradient. Small stones can settle behind recent cobbles. A bounded footprint check gives crowded stones two alternate lateral positions. Each accepted position still uses the actual local bed and normal. No change to terrain, water, collision, saves or per-frame work. Revert CoastShingle.h and Tests/Shingle.cpp together to restore 041 placement.

MSVC Tests/Shingle.cpp on a constant-width 199 m fixture, both banks, compared with 041. Bare one-metre bins rose 18→32, bins with at least ten stones 20→46, fines sheltered behind cobbles 83→249 and severe centre overlaps 25→0. Rotating the channel 90° rotated the placements. The rolling footprint window cannot guarantee zero intersections in all recipes. Local/Gravel042/Timing.cpp measured the standalone Windward scatter with a checksum visitor over 50 iterations per version at median 0.184→0.529 ms amid other host work. This excludes UE transforms, instancing and drawing.

042-Banks and 042-Side retained the previous bed digest and reverse current. The game placed 1,507 stones including 1,461 tilted to the surface. Compare beach 1455→1477, dry ford 1466→1488 and wet ford 1469→1491. 042-Ford passed wet save refusal, perspective change, 26.33→27.57 cm runoff, wet stone parameter 0.280→0.578 and outlet. The repeated dimpling still visible on exposed turf in 1475–76 needs a separate material trial.

042-Pair passed 152 nodes, 133 midpoints, 27 wet and 21 dry probes, runoff and movement. Trace 032505 retained 633 frames, p95 22.50 ms, GPU p95 18.06 ms, two frames over 33.3 ms including a 56.85 ms peak. Timing outliers remain open. Hold 041 until verified publication. F042 and O042 pending.

042 published at c8b3ec9 after the Win64 smoke route. F042 and O042 recommended keeping the gravel pass. The right-bank groups leave more exposed wet ground, and the upper reach and opposite bank stay quiet. The long frame in 032505 came after game and render thread waits. GPU time there was 15.43 ms. No attribution to the gravel generator or to a specific CPU task. Investigate 4.5–5.0 s on recurrence.

## 043 · Loam on the grassy banks

The low ground in 1475 and 1476 shows regular pits in grazing light. At the centres of the triangular field the old value gradient vanishes. Loam adds a hashed slope per vertex to the two finest normal bands, then blends only by the post-gravel turf mask. The original height fields still feed tint, wetness, beach coverage, gravel, and water response. LoamRelief zero restores the old shading contribution. MI_Alluvium remains the fallback.

Local/LoamFit.py sampled one analytic band at 24×24 positions on 128 sets of triangular samples. The relative variation of RMS slope by position within the cell fell from 0.685 to 0.188. Before softening, overall RMS slope moved from 0.830 to 0.826. This is a mathematical proxy. All 73 Python tests passed including tilted slope finite differences.

The first authoring attempt missed the local editor script and the second stopped on an outdated M_Estuary expectation. The check now verifies M_CreekWake. 043-Normals produced the candidate pair. 043-Trial views 1497–1500 improved the sunlit bank but made the shaded bank rougher. 043-Shoulder and 043-Soft added a smooth limit to strong normal deviations on turf. Compare 1475–78 with 1501–04. In two fixed 128 px square crops at (245,782) and (1060,820), the number of pixels more than 25 luma levels below all four neighbours eight pixels away after a 3×3 box filter went from 641/511 to 273/598 and finally 36/17. This also reduces local contrast. The shaded crop mean rose from 115 to 130. Some coarse mottling and the sediment pattern remain. These stills do not establish motion quality.

043-Map saved only the bank material reference change among project asset paths in Windward. 043-Ford shots 1505–16 passed bank, wet save, first and third person, runoff and outlet checks. The 2,714 water and floor records still hash to 4c8baa67… and ford depth went from 26.33 to 27.57 cm. Reassign MI_Alluvium in the map to roll back, including the new shader cost.

043-Pair and 043-Repeat passed client movement, 152 nodes, 133 midpoints, 27 wet and 21 dry probes and squall runoff. Retain both traces. Against 042 trace 032505, 034154 and 034310 had p95 frame 22.50→31.52/24.28 ms, GPU 18.06→16.75/17.09 ms and game thread 17.23→24.41/20.24 ms. Frames over 33.3 ms were 2→19/1. The repeat improves but does not establish timing equivalence. No shader gain claim. Keep 042 until verified publication. F043 and O043 pending.

043 published at 7f974b2. Both reviews kept the softened Loam and identified the exposed outlet as the next visible issue. The 034154 count is 19 above 33.3 ms, 18 above 1000/30 ms. One 33.3128 ms frame accounts for the difference. O043 measured Basepass means 0.559/0.540/0.567 ms and UI means 4.60/5.63/5.28 ms on 032505, 034154 and 034310 respectively. These paired samples do not isolate a material.

## 044 · Sediment at the tidal outlet

Windward CreekReview at -Deterministic -fps=30 with the same outlet, rain and stone checks. 044-Base (1517–28) uses MI_Loam. 044-Slate (1529–40) lowered only SlateContrast from .53 to .32 on the play instance. The repeating spots remained. 044-Trial (1541–52) used the two filtered Loam plane samples to vary the fine sediment tint and relief. The surface was still too even. 044-Bars (1553–64) graded patches of fine silt and angular chips, but some of the bed looked too smooth.

044-Sorted (1565–76) restored fine detail in the silt and increased the chance of small chips away from thick deposits. The grain, roughness, and fine-angle changes are restricted to the river material mask. Existing wetness and bank masks stay intact. To compare the exposed mouth use shots 1527, 1539, 1551, 1563 and 1575. Check the rainy ford at 1523, 1535, 1547, 1559 and 1571. Timing, 240 tide samples, bed digest, stone wetness, 17/32 footfall emissions and runoff (26.33→27.59 cm) matched in all five runs. Fixed step cannot establish speed.

For the exposed outlet, the median RMS luma contrast at 5–13 px wavelengths was 1.38/1.20/1.82/0.59/0.96 across those five stills. Six 192 px squares starting at x=474/700/926 and y=625/825, windowed with separable Hann weights. This includes glints. The final surface deliberately leaves smooth areas between patches. The isolated GPU cost and full range of seeds remain open.

044-Map changed the Windward bank reference from MI_Loam to MI_StreamDeposits. Reassign MI_Loam for rollback. SedimentVariety=0 restores the earlier contribution within the new graph but retains shader work. 74 Python checks passed.

044-Ford (1577–88) passed the saved map at live speed with runoff 26.33→27.57 cm. 044-Pair/Repeat passed movement, 152 nodes, 133 midpoints, swash and runoff. 040307 had 334 retained frames, p95 112.49 ms, GPU p95 111.60 ms, and 70 frames over 33.3 ms. The 039 cloud spike recurred. The first 33 retained frames had cloud shadow/cloud medians 67.26/25.29 ms, then 0.84/0.73 in the last 150 frames. Repeat 040434 retained 543 frames, p95 27.00 ms, GPU p95 16.91 ms, one frame over 33.3 ms. Both used the same shared PIE Balanced setting. Cause unresolved. No isolated material cost claim. Retain 043 until verified. F044 and O044 pending.

044 packaged smoke passed and the worker published 7c983b0. F044 and O044 keep. Repeated bright ovals at the ford remain. The second slow cloud start coincided with a change in streaming activity. Attribution is open.

## 045 · Riverbed assembly and cloud startup evidence

Core integrated the bounded ground layout from O02 (1d6ebb9). Only the uncut triangles touching the refined edge defer writes. The original stitch pass remains the fallback outside the supported layout. No asset, environment setting, save or movement changes. MSVC layout tests covered 75 cases. Local/Ground045/Replay.txt recorded 156 comparisons on 13 courses, 12 skipped, 855,789 vertices, 3,411,792 terrain triangles and 16,564 matching stone fits. Windward reduced region probes from 326,628 to 263 and exchanged 3,182,424 bytes of logical intermediate indices for 68,689 bytes of scratch. These are generator data sizes, not process memory measurements.

Development Editor succeeded. 045-Banks (1589–92), Side (1593–98) and Ford (1599–1610) passed with unchanged bed digest 4c8baa676ab89cdacade49348a3198661777a2e6313603bd92cab9eb4f555213. Windward used 263 patches, 132 deferred fans, 68,465 nodes, 802,788 ground indices and 309 reverse-current samples. 045-Pair, Cloud and Repeat passed local listen host and client tests including swash, 152 nodes, 133 midpoints and storm runoff.

045-Pair 041819 had 343 retained frames, p95 frame/GPU 120.43/119.62 ms and 37 over 33.3 ms. The opening GPU spike again dominated cloud shadow and volume, medians 67.49/25.53 ms versus 0.81/0.62 in the last 150. Repeat 042024 had 630 retained frames and p95 22.43/17.79 ms, none over 33.3 ms. These are shared PIE runs, not a packaged speedup.

Added an opt-in PIE-only -CloudMips observer without residency requests. 045-Cloud 041945 was smooth (605 retained, p95 frame/GPU 23.02/17.49 ms) while CloudPattern, CloudMask and Profile_08 started at 7/9, 7/11 and 7/9 resident levels. Full requests at frame 187 completed by 199. Partial residency alone does not reproduce the spike. Need a slow traced capture. Preserve 044 for rollback and revert the 045 source changes to restore the old path. F045/O045 and package verification pending.

F045 and O045 keep ba8e2d3. No visible seam or displaced shingle in 1589–1610. The late footfall was faint. Matched BuildCreek times in ms (044 to 045) were Ford 53.76 to 39.21, Pair 53.94/63.04 to 43.36/34.59 and Repeat 49.82/72.72 to 40.41/36.65. Total Pair host time rose from 242.52 to 245.41 ms, so this is not a general loading-speed claim.

Timing clarification for 041945 above. The retained interval was smooth. The first two raw cloud-shadow frames were 68/69 ms then 0.56 ms on row 2, before the full texture requests. 041819 also had a later slowdown across shadow depths, water and base pass. Keep the raw pre-roll for future trials. Inspect residency and pipeline readiness before changing quality.

045 packaged smoke passed. Worker published ba8e2d3.

## 046 · Broken foam in the ford and return current

Derived M_CreekStreamers in the editor from M_CreekWake. Reuse each signed packet's cross-band, bend and riffle fields to carry short, uneven strands. Blend back to broad flecks between .008 and .028 m per pixel. Footfalls still read the original flecks. Rain rings, tidal motion, banks and gameplay current are unchanged. Reassign M_CreekWake on Windward to roll back. Stock Windward smoke now rejects material warnings for the new graph and previously uncovered Loam and StreamDeposits. 75 Python checks passed.

Matched fixed-step 046-Base (1611–22) and Ribbons (1623–34) passed including 240 tide samples and runoff from 26.33 to 27.59 cm. In the three dry frames starting at 1614 and 1626, mean luma was 139.02 and 138.74. Bright area fell from 6.02% to 4.50% and a width estimate fell from 14.78 to 7.18 px. Local/FoamWidth046.py measures the central crop (418,510) to (1114,929), threshold 19 above a 49 px Gaussian background. Width is twice bright area divided by horizontal and vertical edge crossings. Glints also contribute.

PullBase and Pull passed, 18 stills per pass over the downstream ford (+141.515 cm/s) and the bank return (−50.991 cm/s). Compare 1635–1670 with 1671–1706. Fine strands are strongest nearby. Some round flecks persist at distance. Stills do not bound shimmer. 046-Side passed 1707–12 including the footfall controls. 046-Map assigned the creek reference. Live 046-Ford (1713–24) passed both views, wet save rejection, shingle wet response .280 to .577 and runoff 26.33 to 27.57 cm. Full bed digest unchanged from 045. Channel digest excluding particle velocity is 681ba9eb08fc0ff9f86c29b586f0b79bcd8d2b4d58d339d910e15203c242395d.

046-Pair passed local listen host and client movement, 27 wet and 21 dry shoreline samples, 152 nodes, 133 midpoints and runoff. 043635 retained 652 frames, p95 frame/GPU 20.94/17.77 ms and none over 33.3 ms. This short PIE sample cannot establish isolated shader cost or eliminate the intermittent startup issue. F046/O046 and package verification pending.

046 packaged smoke passed and worker published 7dd607a. F046/O046 keep. The 0.25 and 0.50 s reversal wake controls show rightward drift. Later contact is faint. Closed loops recur in 1676–80. The near-white diamond in the return channel appears in both 1661 and 1697. Compare normals at fixed exposure before adjusting lighting. 043635 opening frame took 52.38 ms but cloud shadows were under 1 ms in all first five frames. Water p95 was .24 ms in both 045 Repeat and 046 Pair. This pair did not isolate close-up shader cost.

## 047 · Smoother flow around river bends

The old nearest-segment velocity changed sharply where heading, grade or expansion switched. Blend those drivers near each join. On an inside bend the closest segment switches before the endpoint. Adjust the station using the half-angle tangent at each end so the recirculation phase and direction turn together. Only apply the correction to current and turbulence after computing the carved floor, masks and wet depth. Extra course storage is one 512-element double array. This remains a steady depth-averaged model. It does not solve fluid transport around individual stones.

Local/CurrentStep047.txt and CurrentBlend047.txt compared generated flow 1 cm either side of each inland join. Windward peak dropped from .40549 to .04969 m/s. The initial centreline change still left an inside-bank peak of .1547. Bisector047.txt and BisectorB047.txt show .0374 after the station correction. Tests/Rill.cpp passed 13 wet courses and 12 dry cases. Across 1,447 centreline and 4,521 off-axis comparisons, peak differences were .06940 and .05806 m/s. These are generated field probes, not direct on-screen measurements.

Fixed editor-only name clashes with AIsland::Faces and Water. Development Editor passed. 047-Ford (1725–36) kept the 046 channel digest including floor, surface, normal, depth and water ownership. Full digest including velocity changed to e8efcc342493fb71eb4f31bbb5ad799ce9d3618e23138001ac31a9254c53d2c5. -CreekFlowAudit compared the actual procedural section's 8-bit colour inputs with gameplay at 19,783 wet face centres at t=2 s. Peak horizontal discrepancy 1.10902 cm/s and zero opposing directions above 5 cm/s. This checks the shader input, not final pixel motion. Runoff reached 27.57 cm from 26.33 cm. 047-Side (1737–42) passed the footfall controls on the same returning lane at −52.13 cm/s.

047-Margins passed host/client comparisons with 1,611 wet off-centre samples including 44 in reverse. Both paired runs passed 152 nodes, 133 midpoints, movement, swash and runoff. Use 045147 (047-Pair) for the ordinary route without the extra cross-channel queries. 644 retained frames, p95 frame/GPU 21.60/17.78 ms, none over 33.3 ms. Shared editor test only. Revert the CoastRill.h change to restore the old motion and retain verified 046 as fallback. F047/O047 and packaged verification pending.

F047 and O047 keep 256f3d8. The return wake remained readable at .25 and .50 seconds and faint at .75. The extra cross-channel checks in Margins took about 110 ms before CSV capture on the same tick as the 151 ms opening frame. Ordinary Pair opened at 41.59 ms and water p95 stayed at .24 ms. Check .8 and .9 of the local width on wider banks in future field sweeps, including the tight-bend fallback. Compare shot 8 of the return pullback at 239.40 cm and t=8.7667 s for the reflection study.

047 packaged smoke passed and worker published 256f3d8. Expanded Rill.cpp coverage to 80% and 90% of the half-width. MSVC WideRill048 tested 13 wet courses and 12 dry cases. All 9,392 lateral comparisons (410 beyond two metres) stayed below .059 m/s difference. The shortest conservative run between inner cuts was .5394 m on these courses. The .01 m fallback remains available elsewhere.

## 048 · Reflections at the returning bend

A fixed return-lane pullback reproduced a white diamond in M_CreekStreamers. M_CreekGlints blends to the existing interpolated water-mesh normals inland. It keeps the displaced triangle normal for the tidal strip through .69 m of original terrain elevation and finishes blending at 1.45 m. This does not change the time, displacement, weather, roughness, exposure, rain, footfalls, or current queries. Reassign M_CreekStreamers on Windward for rollback.

Matched 30 Hz editor runs at 1628×1062. 048-Original 1743–78, Glint 1779–1814, Water 1815–50 (original with Relief=0), Bed 1851–86 (original with GrainRelief=0). The last two controls changed one transient PIE material each. At 239.40 cm and 8.7667 s, the largest connected patch with all RGB channels above 247 in x=[860,975), y=[400,535) measured 1821/0/1693/1812 pixels respectively. The two neighbouring views went from 642/1333 pixels to 0/0. This is a local correction. Frame mean stayed 121.6 in both middle captures. Nearby sunlit luma averaged 212.7 to 214.2, with mean horizontal pixel difference 2.80 to 2.46 in x=[690,840), y=[325,460). The smoother reflection loses a little fine contrast. See Local/MeasureGlare048.py and shots 1769/1805/1841/1877.

048-Tide (1887–98) passed, with runoff from 26.33 to 27.59 cm and 240 tidal samples. 048-Map changed just the creek reference in the saved Windward level. 048-Ford (1899–1910) kept 047's full digest, passed wet save rejection and both perspectives. Rain increased depth to 27.57 cm and shingle wetness from .280 to .578. Host/client 048-Pair passed including swash, 152 nodes, 133 midpoints and runoff. 050814 retained 611 frames, p95 frame/GPU 23.96/17.55 ms with no frames over 33.3 ms. PIE route only. 76 Python checks passed. Stock channel package smoke checks now include M_CreekGlints.

048-Weather (1913–17) passed all five climate profiles on the same returning bend. Local rain/runoff was 0/0, 0/0, .492/.323, 1/.726 and 0/.677. Broad bright highlights remain in Golden Coast and Ocean Tempest. 048-Faces sampled early and 048-Settled incorrectly compared local rainfall with the global envelope. The corrected check waits through the 1.8× sea transition, verifies the profile, tests rain against RainAt at the camera and runoff against GroundWetness. F048/O048 and packaging pending.

F048 and O048 keep 9c77b3a. The ford and return-lane controls preserve the foam and ring detail. Broader tempest glare is still visible in 1916. The water pass stayed at .24 ms p95 on the ordinary paired route. Frame p95 rose 21.60→23.96 ms and game thread p95 rose 17.37→19.13 ms. The ten slowest retained frames fell between rows 5 and 35. No isolated shader claim.

048 published from 9c77b3a after 048-Smoke confirmed startup and movement. See 048-verified.json. Keep 048 available during the next rollout.

## 049 · Lower temporary memory use during arrival

Integrated the O09 allocation order from 62660b8. Height, ground collision and the material choice are unchanged. Build the sea inputs after copying the ground section, then release sea scratch before Populate. Keep P until vegetation placement completes. Development -GroundImmediate restores the old order. Replay passed 90 comparisons with 3,531,857 vertices and 7,017,544 triangles (Local/Stage049/Replay.txt).

Windward -GroundVerify in 049-Early and 049-Staged matched section bounds, indices, colors, positions, normals, tangents and all UVs. Both preview and PIE gave ground 3AC8590D92D59DE6F62DA8A8DF863F2AA5EA0E16 and sea 94719BAE999AEBC3C0AAA557B5DAEFD7A8B00A7E with valid game physics state. Same bed digest as 048.

Separate -GroundAudit runs in both orders (LateAudit, EarlyAudit, EarlyRepeat, LateRepeat) consistently cut temporary array allocations by 2,641,960 bytes at ground creation, 17,214,336 at sea creation and 27,669,072 at Populate. These snapshots exclude component storage, GPU allocations and process overhead. They cannot be added. Whole Build including cleanup in PIE took 232.57→273.61 and 243.36→233.91 ms. Inconclusive for load time. 76 Python checks passed.

049-Ford 1918–29 passed both views, wet save rejection and outlet. 049-Pair passed local listen server and remote client, swash and runoff. 052716 retained 629 frames at p95 23.58 ms frame and 17.52 ms GPU with none over 33.3 ms. 049-Weather 1930–34 passed all five profiles. Mean absolute RGB differences from 048 at 30 Hz were 0.15–0.36 of 255. Broad storm glare is still present. Package and reviews pending.

F049/O049 keep 515261b. 049-Weather and 049-Ford show no visible regression in the inspected views. Both 048 and 049 crossed 33.3 ms in the first two raw rows omitted by the steady frame comparison. -GroundImmediate is the Development rollback. Before reusing the base terrain UVs for the creek, compare capacity retained at sea creation on long and dry courses. No change to UV ownership in 049.

049 published, 049-Smoke and 049-verified.json at 515261b. Packaged island generation reported 690.44 ms vs 680.88 for 048. Single samples only.

## 050 · Rain on the returning bend

Windward PIE at fixed 30 Hz. Compare all RGB channels at least 248 over (760,0)–(1140,440) in Ocean Tempest. Also check broader highlights at 220 and local luma contrast in the adjacent ring crop (100,350)–(580,660), using standard deviation after subtracting a 7 px Gaussian blur. 049 reference 1933 was 17.87% / 45.16% and 13.38 levels of ring contrast. A sparkle-only change (050-Rings 1938) was ineffective. Rain roughness offsets .035/.105/.18 in 050-Trial/Wide/Diffuse (1943/48/53) raised coverage at 220 to 52.41/61.14/62.33%. Rejected. 050-Specular 1958 used a transient WaterSpecular reduction tied to RainIntensity. Result 13.86% / 38.07% and 13.62. Compare the native material separately.

050-RainAuthor isolated M_CreekStorm, with WaterSpecular=.21 and RainScatter=.42. It follows local rainfall and leaves the original ripple normals, roughness, opacity, current and tidal displacement intact. 050-Scatter 1960–64 reproduced the specular trial within 0.36 RGB levels. 050-Map assigned it to Windward. 050-Weather 1965–69 passed all five profiles and produced 13.86% / 38.05% and 13.62 on the same crop. Whole-frame near-white area decreased 1.10→.97% in Passing Squall, 1.80→1.40% in Tempest. Dry and moonlit differences stayed within .35 RGB levels. This is one camera with visible direct sun remaining. Restore M_CreekGlints to compare.

050-Ford 1970–81 kept both digests and passed the ford, dry-ground save requirement and outlet. Depth rose 26.33→27.56 cm under rain and shingle wetness .280→.574. 77 Python checks passed including the new material smoke gate.

050-Pair, Repeat, Control (-GlintControl in memory only) and Bracket exercised two PIE worlds. 054729 and 054901 gave p95 frame/GPU 25.25/17.33 and 26.93/17.65 ms. Both retained seven frames over 33.3 ms. The original M_CreekGlints (055045) also had seven, with an 80.09 ms maximum and 24.40/17.22 ms p95. The new shader alone cannot explain this. 055126 back on M_CreekStorm retained 600 frames with p95 24.19/17.59 ms and seven over 33.3 ms, maximum 71.17 ms. All four passed swash, runoff and host/client checks. Investigate stalls independently. Package and reviews pending.

F050 and O050 keep e53fe36. Squall glare in the upper right also receded. GPU time stayed below 15.6 ms on all 28 slow retained frames and water p95 was .24 ms on both bracket runs. 27 of 28 fell near wall-clock seconds ending in 7–8 based on approximate CSV anchors. CPU idle and process share fell together. O00/O10 follow-up recorded in the host handoff. No process attribution. M_CreekGlints is the visual rollback.

## 051 · Lower inside gravel bars

New recipe v4 retains the v3 coarse surface, route and wet nodes. Additional incision on low-gradient broad bars fades out across the existing bank blend, along tight outer turns and on steep reaches. Version selection comes from the saved or replicated recipe. No change to the save schema. Existing visits use their recorded generators. New generator testing is in progress.

Before integration, Local/PostBar051.cpp compared the original and trial vertex evaluations on 25 cases with MSVC /O2 /fp:precise. On Windward 6,564 nodes lowered over 1 mm, 787 by over 5 cm, 13.1 cm maximum. No dry vertex raised and wet-node depths and currents matched. The 21,168 analytical transects sampled flat surrounding ground only. These checks do not cover actual terrain collision or render alignment.

050 published after 050-Smoke at e53fe36. The verified rollback is in slot 50. The 051 Editor compiled. Creek, Rill and RillPatch passed, including matching 66,049 base heights and the v3/v4 stock digests 65c76b9b/6670f321, both now covered by the packaging stream check. 77 Python tests passed.

051-Legacy and Shelves PIE survey, 133 sections × two banks × 31 samples. None of 8,246 sampled floors rose, all center heights matched, 186 points on 35 half-sections dropped by at least 5 cm. The steepest transverse 20 cm segment stayed at 49.44°. 70 segments exceeded 42° vs 69 previously, so these are not universally walkable banks. Legacy section and bed digests matched 049. V4 ground changed, ocean mesh remained 94719BAE999AEBC3C0AAA557B5DAEFD7A8B00A7E. Both game worlds reported valid collision. 051-LegacyRill switched v3→4→3→4→3 through isolated save, new, previous, continue and selected actions.

051-Before 1982–83 and After 1984–85 looked across section 116 at the positive lateral offset from 1.5 m above the opposite bank. The lens height differed by .13 cm with identical aim. Maximum drop at this section was 12.47 cm at 4 m offset. Center depth 39.44→40.95 cm in both profiles. The change is subtle. 051-Map changed only the default new-world recipe. 051-Ford 1986–97 and Weather 1998–2002 passed with 1,507 shingle instances, ford depth 26.33→27.57 cm and storm near-white area 13.97% of the reference crop. 051-Pair 060810 passed the host/client route, but 73 of 221 retained frames exceeded 33.3 ms. The first 72 showed cloud shadow/cloud medians 68.61/31.29 ms. Keep the startup cost in the evidence.

051-Margins 061014 repeated the same paired route with extra pre-capture checks. Peers agreed on 1,611 wet / 44 reversing / 3,177 dry margin samples. 619 retained frames, p95 frame/GPU 23.06/17.23 ms and none above 33.3 ms. This does not resolve the intermittent startup problem. 051-Strand and 051-Meadow passed save, new, earlier, continue, selected, invalid and sample checks between versions 2/3 and 1/2. All save tests used isolated Probe slots.

051-Repeat used -CloudMips after the normal repeat window deferred for another editor lease. 061314 retained 647 frames at 21.64/17.59 ms p95 frame/GPU, none over 33.3 ms. T_CloudMask reached 11 of 11 levels at frame 190 in both worlds. The slow start did not recur in this instrumented run. F051/O051 and package publication pending.

F051/O051 keep cac59ce. Sections 115–117 taper naturally and the stones appear seated, but the green turf still dominates parts of the shelf. Check finer gravel at low angle next. The 060810 slow cloud interval lasted about 9.4 s. Residency alone has not explained it. Retain the v4 reader on rollback to the previous new-world default. A 050 binary cannot open v4 visits.

052 work in progress. Use the additional cut on the dry v4 shelf to expose more of the existing mineral material between 3 and 10 cm of lowering. Preserve the soak mask. Compare the same side at 116,1,400 including a new low angle. The new mixed-triangle test samples signed dry and wet depths with no runoff and full runoff. It deliberately excludes tidal displacement. Validation pending.

051 published with the shelf generator on new islands. Keep 051 as the v4 rollback for this material pass.

## 052 · Fine gravel on sheltered bends

F051 requested a close look at the exposed shelf. 052-LowBase and LowTrial use -ShelfLow on section 116, positive 4 m (2003→2005 and 2004→2006). The exposed mineral patch reaches into the green turf in both sun and rain. The wet view still looks smooth. Across the channel 1984→2007 and 1985→2008 the change is slight. No new geometry, materials or scatter pass.

Local/Rill052 on Windward found 699 points gaining over .08 gravel. O051 requested checks between nodes. In 3,703 non-tidal mixed triangles, 154 of 155,526 barycentric observations became wet from v3 to v4 across both runoff endpoints. Peak signed depth change 2.838 cm. This is the shelf introduced in 051. Local/Mask052 compared 051 and 052 on the same v4 nodes over 12 flowing routes. Bed, depth, wet mask, along/across, current and eddy values matched exactly. No gravel loss.

052-Lenses adds -CreekLensPair after the paired capture. With the host and peer cameras over different reaches the local field read .3986 / 1.0000, and the two creek material instances read .3853 / 1.0000. Expected specular is calculated, not read back from the GPU. 052-Ford 2009–20 passed through the tidal outlet and retained 1,507 shingle instances. The standalone Python suite passed 77 tests.

052-Weather 2021–25 passed all five faces. Tempest near-white crop 13.955% versus 13.968% in 051. Bed and channel digests unchanged. 052-Pair 062716 passed runoff at 17.096 cm, 603 retained frames, p95 frame/GPU 24.94/17.71 ms, 5 over 33.3 ms. 052-Lenses 062455 retained the slow start with 36/396 over 50 ms. The first 35 GPU frames over 45 ms had median cloud shadow/cloud 66.94/25.37 ms. Last 150 returned to .83/.74 ms. F052/O052 and package publication pending.

052 published 0744459 and retained after F052/O052. Measured gap about 42 s between Slate user teardown and the next D3D12 pipeline wait in 052-Smoke. This is an observed log gap. The reported wait was 100 ms, insufficient to account for the gap.

F052 spotted red rectangles in Moonlit Waters frame 2025. R>60, R>G+30, R>B+20 identified 1,371 pixels. Repeat 052-NightRepeat 2030–35 showed none. 052-NightStart 2036,2038–41 also clean. Exclude 2037, a daytime editor viewport captured by Shot. 053-Check 2046–51 reproduced the blocks, decreasing from 1,088 pixels to 700 in six frames. Both 053 direct night controls 2052–53 were clean. Keep investigating separately. -MoonSequence adds five adjacent shots and -DirectMoon skips the prior profiles in the disposable creek test.

## 053 · Reuse segment directions while carving the river

Integrated the exact Terms.h from Living Horizon 43684c4. One local table for the completed route, released before stitching. Retain one implementation of bank shape, sediment and currents. No persistent cache. An absent or incomplete table uses the original projection. In Development use -ReachImmediate for that control, -ReachVerify for both with bitwise comparison and per-node fallback, and -ReachAudit for patch timing. Roll back to 0744459 without changing the recipe or visiting older save slots.

Local/Reach053 JoinedLegacy and JoinedShelf compared the integrated path to the pinned 052 Vertex in MSVC C++20. For each recipe 855,789 nodes across 13 flowing routes and 12 dry cases, 8,589,020 segment projections and 34,671 join checks passed. Sixteen alternating Windward trials including table creation showed lower projection time in 13 pairs per recipe. Median paired reductions 9.62% v3 and 8.65% v4. These exclude the rest of the island and say nothing about FPS. Tests/Rill.cpp also passed.

053-Check found zero mismatches in 68,465 nodes per preview and PIE, 8,456 bytes temporary storage on Windward. Bed and channel digests matched. 2042–46 covered all five faces. Tempest crop near-white 13.967%. 053-Baseline and Candidate walk 33.67→33.43 ms preview, 35.39→31.60 ms PIE. Total creek 44.21→44.28 and 44.63→41.28 ms respectively. A single launch per arm is insufficient to estimate startup savings.

053-Ford 2054–65 passed to the outlet. 053-Pair 064254 runoff depth 17.089 cm, 588 retained frames p95 frame/GPU 24.45/17.36 ms, 7 over 33.3 ms. 053-Pulse 064334 tested the disposable PIE -CloudShadowPulse switch from .606 to 1.519 s. Median shadow map cost in raw rows 10–20 / 36–55 / 80–96 was .854 / 0 / .579 ms, cloud .519 / .514 / .596 ms. Neither launch reproduced the long cloud startup, so the cause is open. No shipped lighting or shadow change.

053-Legacy v3 PIE 2066–75 had zero mismatches and reproduced 051-Legacy bed and channel hashes. 053-Surface 2076–85 passed with the prepared table and all five profiles. Neither set showed red in the six Moonlit Waters shots. The Python suite passed 77 tests. Independent O02 seam return ec2f709 also found the 051→052 gravel changes restricted to dry corners and the other eight fields unchanged. The proposed page index remains a separate trial.

053-Cut 2090–95 used -MoonHistoryCut for one frame after three regular shots. No red blocks before or after the cut, so it cannot identify the cause. Keep 2025 and 2046–51 as evidence. F053/O053 and package verification pending.

053 pushed 44029fa and dispatched to the sole package worker. F053 and O053 keep. F053 saw similar ford, wake and outlet, and no red squares in the 12 Surface and Cut night shots. O053 found median paired projection savings .748/.665 ms v3/v4. The later 064254 hitch coincided with 38.63 ms of EndPhysics wait. Treat this separately from generation. Page index ec2f709 remains an independent follow-up. No changes to settings, visits or movement.

054 in progress. F053 recommended varying the double rings in 2060–62 and 2079. Tools/CreekRain.py duplicates M_CreekStorm into a separate trial, deriving trailing speed .13–.17 and gain .15–.75 from each impact. Preserve the outer radius, player wake, rain linkage, displacement, normals calculation and reflection response. The new -CreekRainSequence control adds five fixed-time samples in each shower. All 78 Python tests passed. Material creation, UE render comparisons, surface cost and promotion pending. Retain M_CreekStorm unless the comparison supports a change.

053 published at 44029fa. 053-Smoke again took around 44 seconds to exit after Slate shutdown, with a 100 ms pipeline wait near the end. Keep the 053 material as a control and rollback.

## 054 · Rain follows the current

Native M_CreekRain changes the speed and strength of the trailing ripple. At the stream camera the difference remained subtle. Native M_CreekDrift also moves both crests with the signed flow. Estimate travel from the strike lifetime, limit both axes by the same fraction to preserve direction, and leave .332 grid units for the moving crest. This samples the current at each shaded point. It is a visual approximation, not particle tracking or a change to player force. Both materials retain the inlet, runoff and displacement math. Keep both editor assets for reproducing the comparison. Select M_CreekStorm on the island to roll back. No new controls or world version.

054-Control 2096–2110, Trial 2111–25 and Drift 2126–40 used identical profile and runoff samples, including six shots per storm at 0.1 s intervals. Squall and Tempest near-water contrast measured 9.51 / 12.79 on the original material and 9.46 / 12.73 with drift. Tempest mean near-white fraction in the glint crop 14.81% → 14.87%. The new rings travel and overlap with the returning current. Some still form bright complete circles. 054-DriftFord 2141–52 passed to the outlet.

054-BaseCost, TrialCost, DriftCost and BaseAgain (065803, 065840, 070057, 070152) recorded the same 24 half-second rainfall values. Each retained 350 frames after excluding five at each end. SingleLayerWater medians .474 / .487 / .501 / .476 ms. Median GPU time 10.98 / 10.91 / 11.00 / 11.11 ms. The drift adds about .026 ms to this water pass in this comparison. These are whole pass and GPU measurements at a fixed camera in deterministic PIE. No FPS or packaged performance inference. 054-Map promoted M_CreekDrift. Python suite passed 79 tests.

054-Saved 2153–62 reloaded M_CreekDrift with .42 rain scatter and .21 dry specular, unchanged channel and bed samples, all five faces and six moon frames without the red pattern. 054-Ford 2163–74 passed to the outlet. 054-Pair 070630 agreed at 1,611 wet / 44 reverse / 3,177 dry samples, 17.103 cm runoff depth and distinct rain inputs .3956 / 1.0000 at the two cameras. Slow cloud opening recurred with mip instrumentation. 36/428 retained frames over 50 ms, p95 frame/GPU 107.02/106.01 ms. Cloud shadow/cloud medians 66.88/25.06 ms for the first 35 slow GPU frames, .84/.71 ms over the final 150. T_CloudMask reported 7 levels at frame 53 and 11 at 68. Acquisition timing alone does not establish cause. F054/O054 and package verification pending.

F054/O054 keep c073d33. F054 tracked the lower left ring between 2119 and 2134, about 10 px right and 8 px up, repeated in 2156. Some bright circles still compete with foam. O054 found cloud shadow recovery by raw row 39, before full T_CloudMask residency. Post-recovery rows from 41 to trim end p95 frame/GPU 22.30/17.11 ms. Look for an early slow capture under -CloudShadowPulse -CloudMips after authoring. Keep all diagnostic toggles out of ordinary play.

055 in progress. Trial view and slope dependent rim brightness independently from transport and wave normals. Test -FacetTrial against -RainDriftSaved in the standard view and with -CreekOverhead. Check squall visibility when the viewing direction is nearly vertical, Tempest glare and SingleLayerWater cost. Five source tests passed. Unreal authoring and render verification pending behind 054. Only the packaged smoke worker can publish the new launcher target.

054 published at c073d33. Keep investigating the roughly 43 seconds between Slate shutdown and process exit.

## 055 · Rain crest highlights

M_CreekFacets weights the brightness around each rain crest using the undisturbed slope and view direction. Normal perturbation, drift, wave displacement and gameplay are unchanged. Restore M_CreekDrift on the island to roll back. 055-Map promoted the trial to Windward. Smoke now rejects failures to compile this material. Python suite passed 80 tests.

055-Control / Trial (2175–89 / 2190–2204) and 055-HighBase / HighTrial (2205–19 / 2220–34, -CreekOverhead) matched weather and runoff with six samples per storm. The bright rims break up. Mean high frequency luma contrast in the near patch fell from 9.46 to 9.19 in Squall and 12.73 to 12.27 in Tempest, with 14.86% → 14.94% near-white in the separate Tempest glint patch. Overhead centre contrast 9.62 → 9.47 and 9.08 → 8.56. Some circular outlines remain. 055-Saved 2235–44 reloaded all five profiles with unchanged channel digest and no detected red blocks in six moon frames.

055-BaseCost / TrialCost (072400 / 072436) matched 24 half-second rain samples, 350 retained frames each in deterministic PIE. SingleLayerWater median .494 → .497 ms. GPU p50 / p95 11.06 / 12.05 → 11.09 / 12.05 ms. Whole frame p95 13.48 → 14.66 ms, one pair only. 055-Pulse on the previous material toggled cloud shadows briefly in the diagnostic pair. Neither cloud pass reproduced the early stall. No speedup or diagnosis inferred.

055-Ford 2245–56 passed wet save rejection and outlet with v4 bed samples unchanged. 055-Pair 072901 local listen server and peer agreed on 1,611 wet, 44 reversing and 3,177 dry samples with runoff 17.096 cm. Camera rain inputs .3952 and 1.0. 594 retained frames, p95 frame / GPU 26.62 / 17.48 ms and no frame over 50 ms. F055/O055 and package verification pending.

055 published at 98bedba. F055 confirmed the double ring remains legible with fewer bright pixels. O055 identified a game thread wait before the trial hitch. No demonstrated GPU regression. Keep investigating cold starts and shutdown.

## 056 · Follow the land

Windward and the default Five Faces route use recipe 5. Period opens the river bend. Keep -FiveFaces -ClassicCoast for the original comparison geometry. Older waymarks retain their original layout. 056-Saves passed isolated 4 → 5 → 4 → 5 → 4 switching. 056-Five 2293–2301 passed eight cameras and resumed walking. 056-Slope and Slope109 2257–68 include hills and banks. These early trials preceded discharge and outflow. Seed 1166 v4 raw distance was 219.10 m, not seed 109's 166.43 m. Checkpoints before 056 remain the rollback for assets and code. Use 055 only with saves it understands.

Route along downhill triangle edges and test both halves of a crossing diagonal. Search up to 40 springs. Prefer the fall line on steep slopes and allow meanders on flats. A viable outlet is still required. Tests/Drainage.cpp on 1166 at 512 m saw 30/64 steep segments with downhill cosine below .8 on v4, zero of 49 on v5. Seven gentler swings retained. The sampled 256 and 1024 m courses also passed. The new channel is 218.48 m to the mean shoreline. A 20 m submerged extension keeps water in the exposed channel. Tests/Plume.cpp found no dry points in its idealized tide sweep. The crest and foam response is a local approximation.

Fit signed flux across 48 strips at five stations per reach. Tests/Discharge.cpp sampled the result independently. Windward mean absolute target error .8%, worst 6.2%. 056-Flux at fixed time measured 132 inland mesh sections, .20655–.23438 m³/s, mean .22604 and 2.16% mean absolute deviation from that mean. 11,160 queries along the channel and 21 m out into the surf over 24 s returned zero dry samples. The existing rainfall gain and tidal overlap change water storage. No transient conservation claim. Rain, first/third person, wet save rejection and reversal passed. 056-Breakers removed repeated offshore foam stripes seen in 2290–92. Check 2311–13 and 056-Weather 2314–23 for latest surface. 056-CoastPair 081117 passed local authority, 1836 wet / 16 reversing / 2916 dry, 17.855 cm runoff and distinct camera rain inputs. 643 retained frames p95 frame / GPU 21.84 / 18.16 ms. Discharge adds 19.74 / 11.93 ms at host / peer construction.

80 Python tests and the rotated stone fit check passed. Additional small grass patches and scaled wind bounds preserve bank clearance, but 056-Stone 2324–27 still show bare rock margins. Continue refining. F056/O056 and packaged verification pending.

## 057 • Sheltered grass and river construction

056 packaged PASS at 1f650b7. F056 kept the channel and revised breaker, flagged bare rock margins. O056 identified duplicate sampling while fitting current. Both reviews informed this revision.

Windward uses M_StoneGrass from Tools/StoneGrass.py. A narrow strip is planted parallel to a collision support plane and bends less in the shelter of a rock. The meadow keeps its original wind limit and banks retain the full buffer. Small tufts have their own habitat roll. Assign M_FieldGrass to restore the previous gust graph and conservative margin. No change to the generator version, saves, rock collision, authority or controls.

057-Stone 2328–31 still showed large gaps. The initial material compile failed on a duplicated shader variable before saving the map. Corrected and saved in 057-Shelter. 057-Edge 2345–53 formed dark rings. Rejected. 057-Tufts 2354–62 PASS at two matched rocks, three angles, Morning Stillness and Ocean Tempest (1.012 and 17.709 m/s wind). The final view had 5,175 patches vs 5,147 for 056. The two tiles took 132 and 116 µs to place before component submission. Six and seven patch centres respectively traced to within 50 cm of collision at 12 cm above their roots. Still visible bare ground, especially on the reverse side. These traces do not establish blade contact or prove no visual clipping.

80 Python tests and 100,000 rotated fit checks PASS. Tests/FlowCache.cpp matched 8,365 station gains across 15 routes and skipped 397,056 terrain reads. Optimization campaign 8fc2120 independently matched 216,335 probes on the same normalized header 6f6c6473 and measured 6.65 ms less median fit time in a standalone Windward replay. Construction only.

057-Flux PASS in PIE, 2363–74. The fit took 9.41 ms vs 22.56 ms in 056-Flux. The same 132 inland sections measured .20655 / .22604 / .23438 m³/s minimum / mean / maximum. Zero dry samples among 11,160 outlet queries. 057-Pair PASS local host and peer, 1,836 wet, 16 reversing and 2,916 dry probes, runoff 17.848 cm. Distinct rain input by camera. No human or internet test. Fit 9.05 / 8.34 ms. Frame timing excludes five frames at each end. Profile 083930, 517 retained frames, p95 frame / GPU 30.78 / 16.98 ms vs 21.84 / 18.16 ms in 056. Game and render event waits rose from 5.89 / .28 to 11.69 / 6.59 ms at p95. 057-Repeat 084037 p95 30.75 / 16.49 ms, 507 frames. 057-Control 084212 with M_FieldGrass and conservative fit p95 30.54 / 16.27 ms, 541 frames. Both passed local pairing. The older grass material did not restore 056 frame times. This control still uses the new planting algorithm. Isolate host contention and whole-build pacing before claiming an improvement. Use 056 for rollback. F057/O057 and package checks pending.

## 058 • Troughs and wet footsteps

057 verified and published at 552d4c0. Keep 057 for rollback. 058 package and F058/O058 reviews pending.

058-Cross exposed the creek again 21 m offshore during drawdown. Deep overlap now follows the ocean swell envelope below 46 cm of bed depth in both rendering and queries. Local/Plume058.txt synthetic sweep reduced 4,418 exposures to zero. Editor Development build passed. 058-Surf PIE 2396–98 kept the central 3 m wet through 14 phases at 85 stations out to 21 m. Ocean on top at every end station, maximum handoff step 1.86 cm over 25 cm. 11,160 centre samples stayed wet across 24 s. 132 inland sections averaged .22604 m³/s, mean deviation 2.16%. Packed flow audit 28,563 wet, zero direction reversals relative to reference. Wet save and both cameras passed. This tests a local interaction model on Windward.

058-Spray 2408–19 tested wet toe selection and current-driven spray. Ring offsets 25.9 / 23.2 / 30.0 cm, emitted 15 / 19 / 12. The return pocket reversed at the target but the toe landed in forward flow. Unequal walking speeds. Equal-speed standalone downstream / still / upstream emitted 27 / 32 / 37. Bright droplets remain visible. No change to network movement or saves.

F057 follow-up used 16 planes around stones. 100,000 rotated cases passed. 058-Round 2399–2407 first grass roots 24.9 / 27.7 → 19.4 / 17.1 cm. Counts within half a metre 6 / 7 → 10 / 11. Bare pockets remain. Placement cost on the two tiles rose from 132 / 116 to 160 / 141.5 µs. O057 follow-up 058-Pulse 085538 hid and restored 103 batches in an editor test. Frame / GPU p95 hidden 25.20 / 14.73 and 25.86 / 14.62 ms, visible 30.25 / 16.57 and 30.26 / 15.83 ms. Visibility also changed render waits. No production density reduction. 058-Baseline 090235 with ordinary visibility passed local listen and remote PIE pairing, swash, channel, banks, runoff and separate lenses. 512 retained frames, median 22.30 ms, p95 frame / GPU 30.73 / 16.15 ms. Frame pacing remains open. 80 Python tests passed.

## 059 • Keyboard return and matched breakers

058 verified and published at 78e590a. Roll back to that checkpoint. 059 package and F059/O059 pending. Accepted only the UI diff through Wayfinder 977525e (12acf63 and 828ae9e), retaining the current HorizonMode, profile, inputs and map. Development Editor build passed. Isolated native 059-Bindings and 059-Optics passed WayfinderAudit --require-focus at 1536×864. Rebound.png keeps Field guide selected after changing H to Q. ReturnPhoto.png keeps the second album row selected after draft cancellation. Journal, guide return to play and input ownership passed. No physical controller, display switch or packaged menu test. 11 UI tests and 82 tool tests passed.

059-Jet kept the ocean camera and game clock fixed at 26.0234 / 28.1281 / 30.2420 s. 2429–34 compare the active ocean material rate .23207 m³/s with zero on the transient ocean only. The channel through the breaker is visible in the first pair. The second pair shows the change in the visible waterline at the handoff. Rounded foam is still prominent. Same 132-section mean .22604 m³/s, 2.16% deviation, no dry centre samples in 11,160. No gameplay state or material asset edits.

O058 follow-up 059-Direct 091901 and 059-Reverse 091949 passed paired host and peer checks. Direct held 103 batches and 8,269 patches. Reverse held 104 batches and 8,361 patches. Compare within each run. Both had wind 17.709 m/s at switches, visibility restored. Median GPU ms hidden / visible in successive pairs 13.50 / 14.17 and 13.13 / 15.03. Reversed order visible / hidden 14.51 / 13.57 and 14.68 / 13.39. Basepass medians .24–.25 hidden and .51–.54 visible. Frame p95 overlapped. These exclude movement and wind switching, and do not establish a cause for whole-run stalls. Keep production grass, velocities and bounds unchanged.

F058 follow-up 059-Eddy failed as intended on a downstream contact (+102.86 cm/s). 059-Pocket selects a wider reversing sample and aims the stride from a wet starting position. 2443–54 passed. At 11.2333 s the actual WakeC contact measured −7.684 cm/s along the reach in 9.75 cm of water. Nine emitted droplets inherited horizontal carry −4.32 / +2.18 cm/s in world axes. The effect is subtle. This verifies the signed input at impact, not an equal-speed visual comparison.

## 060 • A continuous breaker

059 verified and published at d1d6960. Use 059 as rollback. 060 package and F060/O060 pending. F059 saw two isolated blue patches at the handoff. The storm wave function was sampled every 2 m over the mouth and every 25 cm in the river. A local triangle subdivision now brings the inner surf to the same interval and tapers out through half and full metre bands. Windward added 2,147 sea vertices and 4,294 triangles, with 70,920 temporary bytes for shared edges. No changes to authority, world version, waymarks, bed or water queries. O059 retained grass density and velocities. The new foam gaps reuse the existing ripple bands in M_RiverSurf and fade with the near detail mask.

Initial MSVC build rejected mixed INDEX_NONE and int32 return types. Explicit int32 fixed it. Development Editor rebuild passed. Tests/ShoreGrid.cpp covers six prior shores and three v5 outlet grids with consistent winding, area and internal edge counts. Local/Grid060.txt compares linear interpolation of storm runup alone with its analytic value at fixed points over 24 phases. Windward p95 6.750 → .188 cm. This excludes the horizontal swell and shader filtering.

Unreal PIE 060-Coarse 2464–69, 060-Fine 2479–84 and 060-Jet 2494–99. The editor control disables extra subdivision. Fine uses the prior material. Jet uses the new material saved by 060-Author. All three matched bed and channel hashes, 132 section flux, 11,160 wet centre samples, 14 cross-channel phases and three timed material comparisons with the ocean response enabled and disabled. 28.1 s showed a continuous front in place of two blue patches. A right-bank shading seam and rounded foam remain. Bright neutral pixels in the central foreground (13–87% X, 41–72% Y, RGB minimum >170 and spread <42) went from 8.89% to 7.10% at 26 s and 13.30% to 8.87% at 30.2 s between Fine and Jet. Includes reflections.

060-Base 093511 and 060-Cost 093731. Ocean Tempest fixed camera, no screenshots, 574 and 577 retained frames. Prior mesh and shader vs combined change. Frame p95 29.64 → 29.70 ms, GPU median 8.29 → 8.39 ms, GPU p95 9.02 → 9.19 ms. SingleLayerWater median .543 → .615 ms. One comparison, no speedup claimed.

060-Faces 2500–09 passed two views per profile. Golden Coast 2503 shows a sheen boundary on the falling wave. Tempest still has conspicuous loops. 060-Pair passed local listen and client, including 1,836 wet bank samples, 16 reversals and 2,916 dry points, runoff 17.853 cm and distinct rain at each camera. Profile 094037, 508 retained frames, p95 frame / GPU 30.91 / 16.54 ms. 84 Tools and 11 UI unit tests passed. No physical multiplayer or owner acceptance.

## 061 • Reflections at the mouth

060 verified and published at 42e1187. Use 060 as rollback. F060 confirmed the isolated surf patches were gone but found a strong dividing line in Golden Coast. O060 asked to keep the fine mesh in both controls. Only the M_RiverOutlet reflection changes at runtime. The Estuary group eases the triangle grade out of the reflection near sea level and brings the base roughness closer to the sea. Retains the flow, rain and wake slopes and foam. Neither collision, authority, maps, water elevation nor saves changed.

061-Blend, 2513–16, frozen Golden Coast. Rejected ripple and opacity fades. Median jump across the line barely changed. 061-Grade, 2526–41, all Five Faces. Fixed Golden Coast 22.9000 s, 2529–32 with both controls off, grade only, gloss only and both. For each column in 35–65% of the width, take the largest downward increase between adjoining four-row means of RGB luma in 46.6–50.7% of the height, then median across columns. 25.08, 8.22, 24.58, 8.26 out of 255. Grade did most of the work. 2534–37 Passing Squall 33.7000 s retains drop rings. Some sheen changes remain, particularly at the sides. Foam loops in Ocean Tempest remain conspicuous.

060-Cost vs 061-Storm, same Ocean Tempest camera, CSV 093731 / 095852, 577 / 562 retained frames. GPU p95 9.19 / 8.95 ms, frame p95 29.70 / 29.64 ms, SingleLayerWater median .615 / .612 ms. 061-Host local listen and client passed 1,836 wet samples, 16 reversals, 2,916 dry, distinct rain inputs. CSV 095931, 472 retained frames, frame / GPU p95 31.65 / 16.06 ms. Single trials, no performance claim. 85 Tools tests including native shader equality passed. No remote hardware or owner acceptance.

061-Jet 2551–56 matched all 24 signatures of 060-Jet including the 132 sections, no gaps in 11,160 centre samples and ocean response controls at 26, 28.1 and 30.2 s. Controls only switch ocean material response during pause. Dry outflow .23207 m³/s is still used during rain. Package and F061/O061 pending.

## 062 • Runoff reaches the sea

061 verified and published at 2090685. Rollback 061. F061 confirmed the receding seam was smaller and saw fainter rain rings. O061 noted a frame tail in the pair and pointed out that a stronger jet saturates at .28 m³/s. Keep dry discharge immutable. The existing shared climate integral now increases supply and the wet cross-sectional area together. At full saturation the 3 cm rise at a reference 24 cm and 20% speed gain imply 35% more flow. This is a tuning choice. Scale signed speed after interpolating local area gain (UV1 on fitted rendered streams). Apply the same rate in both materials and arbitrary-time gameplay queries. Beyond the banks, allow the outgoing fan to widen as the central response saturates. No new replicated data, save changes or UI controls.

Standalone MSVC Discharge, Plume and Swash passed. 1,632 inland sections, five seeds. Full rain mean absolute error relative to the target decreased from 2.2–3.6% to .7–1.2% per river. 86 Tools tests passed including updated native shader comparisons. 062-Author saved both materials in Editor. 062-Jet matched 061-Jet dry signatures, 132 sections, 11,160 wet centre points, 14 span checks and three paired wave times. Packed current audit at 2 s, 28,563 wet triangles, no reversals relative to gameplay and peak error 1.11 cm/s.

Windward PIE dry target .23207, measured mean .22604 m³/s, mean deviation from measured mean 2.16%. Normalized against each section's own dry measurement, mean error in scaling at .4215 / .8590 wetness .072 / .136%, peak .387%. Drying .1964 / .0002 gave .035 / <.001%. Samples include future queries after rain stops. The mesh still carries about 2.6% less on average than the fitted target. This is a steady feeder plus local wave interaction, with no conservation assertion inside tidal storage.

062-Jet 2566–71, compared with 061-Jet 2551–56. 26 / 28.1 / 30.2 s paused ocean response .27401 / .27792 / .28127 m³/s vs zero. Using the same foreground bright-pixel measure as 060, 26 s 7.12% → 4.55% and 30.2 s 8.87% → 5.71% between releases with jet on. Visible wider break in the incoming foam. Includes reflections.

062-Faces 2572–87. All five profiles had zero dry samples in 11,160 centre checks each across 24 seconds of queries. Golden Coast 22.9 s median strongest jump 25.14 → 8.20. Passing Squall 33.7 s compared .93 / .75 / .60 / .93 grade blend. Kept .93 because lower values brightened the transition without a clear recovery of the central rain rings. Rounded storm foam remains.

Fixed Tempest 061-Storm 095852 → 062-Cost 101421, 562 / 581 retained frames. Frame p95 29.64 → 29.73 ms, GPU p95 8.95 → 9.40 ms and SingleLayerWater median .612 → .622 ms. Small increase in this pair of runs. Using the 73e8738 O04 ring review region, 2580–83 spatial contrast 4.50 / 4.55 / 4.78 / 4.51. Includes reflected light. No adoption of the separate experimental shader.

062-Pair passed local listen and client, including wet banks, 16 reverse samples, different camera rain and runoff velocity. Materials carry .28172 / .28164 m³/s at .6280 / .6270 wetness, both normalize to .23207. CSV 101538, 467 retained frames, frame p95 33.53 ms and peak 110.46 ms, GPU p95 16.27 ms. Investigate the hitch. No remote hardware or owner acceptance. Package and F062/O062 pending.

## 063 • Foam crossing the outflow

062 verified and published at 4be7f60. Use 062 as rollback. F062 highlighted closed storm outlines in 2585. Tested the proposed moving cut first. 063-Author / 063-Lace 2588–2606 attenuated the low-frequency contour and made little difference to the shapes. Rejected. 063-Thread / 063-Streaks 2607–2625 instead elongates small patches along the current. The wind, short ripples and swell warp them. The effect fades out within 14 m of the discharge, in deeper water and as the details become subpixel. M_RiverSurf → Estuary → OutletLaceBreak .72, zero restores the old appearance. No change to displacement, currents, rain density, saves or network state.

All five faces PASS, 11,160 wet samples per face. Tempest paused at 44.5000 s in 2614–17 (0, .46, 1, .72) then three 0 / .72 pairs spaced .1833 s apart through 2623. Mask the same region as 060. At minimum RGB >155 with spread <42, four-connected enclosed dark patches of at least 80 px totalled 45 → 29 across the four paired frames. At >170, 27 → 27. Bright area at >170 went from 16.60 / 16.96 / 19.02 / 22.09% to 21.14 / 20.52 / 22.40 / 24.27%. Centre third stayed below either side in all four. Short streaks are clearer and move more between captures. Residual rounded forms remain and the effect brightens foam. Includes reflections. Brief sequence only.

O062 traced the old 110.46 ms paired frame to a period of CPU activity. Added opt-in RainAudit / RainRoute CSV totals for both worlds and per-world frame IDs on allocation, growth or updates ≥4 ms. In the rejected foam trial 063-Pair 103000 (494 retained frames), the peak 38.61 ms was before rain. First mesh submissions occurred at rows 85 and 86. Combined peak preparation plus submission was 3.37 ms at row 86. No evidence yet for preallocating earlier.

062-Cost → 063-Storm, 101421 → 103322, 581 / 578 retained frames. Same Tempest camera, frame p95 29.73 → 29.74 ms, GPU p95 9.40 → 9.28 ms, SingleLayerWater median .622 → .636 ms and p95 .820 → .857 ms. Single comparison, no speedup claim.

063-Host 103401 local listen and client PASS including wet flow .28150 / .28142, 510 retained frames. Frame / GPU p95 31.31 / 16.41 ms, largest frame 42.43 ms at row 90 including 1.57 ms of recorded rain work. Peak combined rain 2.97 ms elsewhere. The earlier hitch is unresolved. 063-Jet 2635–40 matched all 24 signatures from 062-Jet, including flux, water continuity, crossings, wave times and ocean controls. 86 Tools tests PASS. Remote hardware and owner acceptance NOT RUN. Package and F063/O063 pending.

## 064 • Spray on rising waves at the river mouth

063 verified and published at 24200f9. Use 063 as rollback. F063 retained .72 lace and proposed short asymmetric bursts. O063 found no repeated 110 ms peak and recommended reusing the crest pass. Both informed this revision. Water → Spindrift → Mouth Spray defaults to .72. Set zero to restore ordinary targeting. Within 32 m at most two of the existing 42 attempts look for a shallow exposed ocean wave rising across either edge of the outgoing flow. At most one group of 6–10 droplets per interval shares the original 640 slots. No extra emitter, changes to saves, authority, terrain or wave displacement.

Tests/Break.cpp rejected 1,631 falling samples and accepted 340 / 336 rising candidates in a synthetic 30 s sequence. 064-Spray and 064-Hidden in UE 5.9 passed the five faces, 11,160 wet samples per face. 2641–74 / 2675–2708 include 24 matching 60 Hz simulation times at quarter-second intervals in Tempest. The editor control only skips submission of these droplets. Identical 17 bursts (10 left, 7 right), 132 droplets across the route and peak logged post-burst occupancy 595. At 42.5333 s compare 2664 / 2698 around (420,435) and (1050,410). Fine flecks, easy to miss over white foam. Other frame differences exist even without recent spray.

063-Storm 103322 → 064-Storm 104911 frame p95 29.74 → 29.75 ms, GPU 9.28 → 9.21 ms, SingleLayerWater .857 → .836 ms. Single runs. 064-Host 104949 local listen and peer PASS including wet flow and independent rain. 538 retained frames, p95 frame / GPU 30.70 / 16.89 ms. Slowest frame 46.31 ms included 1.80 ms rain. Peak combined rain 3.28 ms elsewhere. No 60 Hz qualification.

064-Jet 2718–23 matched all 24 signatures from 063-Jet including channel, floor, flux, wet spans and ocean controls at 26.0, 28.1 and 30.2 s. No targeted bursts logged on this separate route. 86 Tools tests PASS. Wren b5a49e6 requires character play evidence. Optimization 82ab88f reviewed including 062 wet-flow and shader candidates. No new third-party trial overlays. Remote hardware and owner acceptance NOT RUN. Package and F064/O064 pending.

## 065 • Where the foam meets the channel

064 verified and published at ec337fb. Use 064 as rollback. F064 and O064 retained the .72 spray, and F064 flagged the clipped foam and ring boundary visible with or without the new droplets. This pass addresses the foam. The existing ocean UV1.y stores the exposed river level + 2 m at wet channel vertices, zero outside. Sample the fitted channel triangles once on the finished ocean lattice. Use TidalShift at low tide and attenuate the shallow fringes. RiverMouth.b carries wetness on the ocean instance. The pixel graph compares the interpolated wave displacement against that approximate level and thins foam over roughly the last 11 cm, before footsteps and rain. Native M_RiverSurf → Estuary → OutletFoamJoin .94. At zero the original foam is restored. No new wave trains, mesh streams, displacement or gameplay queries.

065-Author, 065-Fade 2724–57, 065-Hard 2758–91. Windward had 1,351 contact vertices. Paired Tempest simulation time 41.5333 s, control 2776 vs enabled 2742. Right edge x 1035..1294 at y interpolated through (1035,619), (1105,626), (1130,628), (1182,631), (1270,636), (1295,636). Mean of largest adjacent downward RGB-mean step per column from -4..+5 px relative to the edge fell from 38.58 to 11.03 / 255. 90th percentile 78.07 → 16.67. Mean brightness 66–96 px farther out 177.78 → 177.38. Same region selected on 064 frame 2659 before inspecting 065. This is one transition. Residual reflections, channel rain rings and some angular boundaries can still give away the intersection.

064-Storm 104911 → 065-Storm 110406, 566 / 564 retained frames, frame p95 29.75 → 29.67 ms, GPU 9.21 → 9.16 ms, SingleLayerWater .836 → .830 ms. Sea mesh build 12.43 → 15.62 ms. One sample each. 065-Host 110445, host/peer runoff .6293 / .6276 and jet .28182 / .28169 m³/s, both normalized to .23207. 367 retained frames. FAIL performance, frame / GPU p95 109.97 / 110.37 ms. GPU exceeded 40 ms on CSV rows 5–36. Frame peak 207.55 ms at row 32, GPU 195.56 including 68.54 cloud shadow, 26.40 volumetric cloud and .22 SingleLayerWater. Separate 20.33 ms mode 2 rain preparation outlier at row 239. Sent closed evidence to Living Horizon in the coordination record, including the recurring packaged PSO startup warnings. No established cause.

Both deterministic five-face runs matched on 24 storm times and 17 spray bursts. Each had 11,160 connected water samples per face. 065-Jet 2801–06 matched all 24 signatures from 064-Jet. 132 flux sections spanning .20655 to .23438 m³/s, average .22604 against .23207 target. No change to this approximation. Tools tests 86 PASS.

065-Repeat 110909 unchanged local host/peer PASS, 510 retained frames, no frame above 40 ms. Frame p95 30.63 ms and peak 35.03, GPU p95 16.41, cloud shadow p95 1.07, water p95 .209 ms. Both worlds matched the ocean runoff input to the creek. This repeat does not eliminate the first spike. Remote hardware and owner acceptance NOT RUN. Package and F065/O065 pending.

## 066 • Rain contacts on moving water

065 verified and published at b0f7d54, retained as rollback. F065 and O065 recommend keeping OutletFoamJoin .94. F065 identified a residual clipped ring in 2743. Testing the rain flecks separately from ring shading. O065 identified a transient cloud cost in 110445. The higher-resolution cloud mask arrived after the recovery. No confirmed cause. Wren 43ba6ec and Living Horizon 4ec6a48 reviewed. Keep the original terrain loop following the campaign's negative DropFloor trial.

Water → Spindrift → Rain Impact Rate defaults to 108 candidate samples per second at full rain, capped at four per frame per view. Set to zero to disable. Independent cosmetic samples use the upper exposed surface from WaterAt and follow the local wave speed and partial horizontal flow. Flight ends by approximate re-entry at constant vertical wave velocity. No individual streak or shader ring linkage. Two fragments per strike, maximum 32 from the existing 448 splash budget, after character and ground impacts. No network state or extra mesh growth. FrameAudit flags now distinguish visual controls and the cloud pulse.

UE 5.9 066-Water 2807–40 and 066-Hidden 2841–74. Run Tests/WaterBeads.py on these two closed logs in that order with --baseline pointing to 065-Fade. Both five-face passes returned 11,160 wet queries per face. Identical 1,370 rain frames and 1,667 existing ground strikes. 1,325 probes, 483 creek / 715 sea contacts, 29 peak beads. Matched all 7,918 early bead projections including offscreen. Rejected a repeated visible log as the hidden control.

Inspect 2826 vs 2860 at (891,717) and (830,796). On 24 storm frames, compare the brightest positive change in mean RGB within 4 pixels of each young bead at the logged simulation time. 135 of 140 in-frame samples exceeded 16/255 against one of 140 shifted 30 px right. Median maxima 96.3 vs 1.0. Some samples share the same strike. Evidence of rendered flecks only. 960 projection cases plus launch budgets, re-entry and capacity checks in Tests/Splash.cpp PASS. 86 Tools tests PASS.

066-Pulse 112427 paired test, cloud shadow maps disabled at .608 s and restored at 1.503 s in disposable PIE. Peak frame 34.24 ms, no recurrence of prior stall. At rain frame 360 both views had zero wet hits over land and the host logged 90 body strikes. Diagnostic only, no production change to cloud quality.

065-Storm 110406 → 066-Storm 112515 retained 564 / 568 frames. Frame p95 29.67 → 29.83 ms, GPU 9.16 → 9.13, water .830 → .873, rain preparation 1.625 → 1.691. Max 32 beads. 066-Host 112556 local listen and peer PASS without the pulse, 536 retained frames, frame p95 30.30 ms and peak 32.87, GPU p95 15.88. At 360 rain frames both views logged zero wet hits over land. 84 body strikes in host view. Runoff .6250 / .6268, normalized discharge .23207 both. Single comparisons, no 60 Hz or remote play qualification.

066-Jet 2884–89 matched all 24 signatures from 065-Jet including flux, wave response, terrain and continuous water. Owner acceptance NOT RUN. Package and F066/O066 pending.

## 067 • Wren at the ford

066 published and verified at a31d225, rollback 066. F066 retained small rain beads and found clipped rings at the lip. O066 retained density and flagged saturation at 32 beads for later measurement. The editable M_RiverOutlet passes swash clearance to a local rain fade. A second pulse follows the boot and paired contacts spread a directional wake. Supported plants, travel fallback and landing drive current-relative spray with a low sheet and delayed fragments. Flight uses an approximate moving surface. No new mesh capacity, per-step network messages or change to waymark identity.

Merged Wayfinder through 977525e, Optimization through a6018dc with separate trial roots from 22 branches, and Embodiment through 95dcad7. Integrated the fir placement bounds check and left isolated experiments opt-in. Ordinary Windward installs motion, expression, clothing and the Wren set. The editor trial remains separate. LocalOutfit admits only two exact private skeletal bindings. Cook the character folder and require the outfit marker before publication. FPS is a local engine-frame counter independent of capture. The isolated 067-FPS route exercised the toggle in both directions, controls, report, photo and clean view. Graph.png shows the walker and counter. Photos and automated screenshots affect those timings.

UE 5.9 Development Editor build and 067-Author PASS. Initial 067-Fade and 067-Step stopped at an assertion requiring forward flow even inside the boulder. 067-Joined verified the exception within 46.2 cm of a colliding instance and net forward section flow .22191 m³/s. All five profiles passed 11,160 wet throat probes each. Same island digest 84252641, 7,357 firs and 3,128 boulders with obstacle hits. 067-Walk PASS 2936–47. Downstream, upstream and shallow return strikes emitted 14, 19 and 7 fragments. Individual stills can miss short flights. 067-Jet PASS, three paired outflow controls, 132 sections averaging .22394 m³/s against .22997 fitted, no packed direction reversals over 28,563 wet triangles. Approximate elliptical blockage, no free-surface solver. A completely obstructed reach retains open-channel supply. Grade focuses the fast thread while conserving signed flow. Current, Obstacle, Discharge, Plume, Rill, FlowCache and CreekStep standalone tests passed. 86 Tools and 11 Wayfinder tests passed. No owner or external multiplayer acceptance.

067-Host PASS local listen server and client, independent lens inputs and shared runoff. Wren logged in both worlds. 067 package and F067/O067 pending.

## 068 • First-person crossing and frame report

067 published and verified at 1d05797. Roll back with verified 067. F067 retained the ring fade and flagged a line near the trouser trim for Embodiment. O067 requested a matched classic comparison after the local two-player route slowed. Merged Optimization through f16f5a5 and Embodiment through 0aa8ae9. Kept experimental features isolated. Modern fir placement skips unused legacy sampling. Boot spray has a separate random stream. No change to admission, save keys or replicated movement.

UE 5.9 editor build passed. 068-Boots confirmed Wren looking down and restored third person. 068-FPS exercised saved counter, toggling, graph and report under isolated preferences. Report now shows retained seconds and slow sample size. 86 tools checks, three local outfit and 34 additional performance tests passed. Keep private bindings local. Controls include -ClassicWalker for the old presentation and -HideStepSpray for spray review.

068-Classic and 068-Host passed the local listen server and client route. CSV 122321 and 122358, 660 and 645 frames respectively. Raw 1% low 21.74 and 15.89 FPS, maxima 163.78 and 256.59 ms. Trimming five frames from each end left 650 and 635 frames, neither above 33.3 ms. Mean 54.70 and 53.49 FPS, 1% low 38.48 and 36.91 FPS, p99 24.91 and 25.32 ms. Game p95 16.48 and 19.86 ms, animation .596 and .895 ms, GPU 20.32 and 19.05 ms. One pair including startup in the raw data. Cannot attribute the owner's 13 FPS low or isolate animation cost from this pair. No external multiplayer or owner acceptance.

068-Burst, Strike, Eddy and Ford missed the reverse-current requirement on the actual boot. Refined the fixed-rate test approach using the two measured stride offsets and a local pocket search. Kept the -5 cm/s criterion. 068-Plants and 068-Hidden passed at -5.429 cm/s. Same contact ages across 12 early pairs, 3043–66 against 3067–90 including late frames. Emitted 15, 19 and 14 fragments downstream, upstream and in the eddy. Visible flecks in 3046, 3053 and 3062. Pre-contact pixels differ too, so avoid exact pixel attribution. Refined the aim speed diagnostic after these tests. F068/O068 and package pending.

## 069 • Wren in the wind and the walk before the menu

068 verified and published at 1a444b3. Roll back to verified 068. F068 confirmed first-person visibility and flagged the upstream splash, which looked detached 67 ms after the strike. 069-Pose passed all three steps and measured the nearest toe at contact 10.67 cm from the downstream ring, 5.58 cm upstream and 7.43 cm in reverse flow. At 67 ms the upstream toe was already 33.42 cm away. Follow up on sampling after pose evaluation. Leave each ripple at the point of disturbance.

O068 found every interval over 33.3 ms in the first two rows of the paired timing test. Added opt-in -SettlePair so projection and bank assertions finish two callbacks before movement and CSV start. No discarded opening rows in the raw comparison. 069-Host local server and client passed shared swash, 132 creek midpoints, 8 reverse bank samples, runoff and separate lenses. CSV 124650 raw 665 intervals, 54.89 FPS mean, 35.14 FPS low, 24.48 ms p99, 31.39 ms worst. None over 33.3 ms. Different capture conditions, no performance gain claim. Trimmed 655 rows hair p95 .203 ms and cloth p95 1.785 ms across the process.

Integrated Living Horizon through e10453a and isolated b6bd918, Embodiment through 3ba32c1. Admitted the reviewed hair-only dynamics header to the cloth replay after the source check rejected it. No solver trial enabled. Wren uses M_ChestnutFace with two layers of moving guides. -ExplorerLegacyHair selects the earlier finish. Both standalone and paired routes logged 336 bound guides per Wren. Require this marker in 069 package smoke. UE 5.9 editor build passed. Standalone hair solver 15–240 Hz and synthetic 86/13 cases passed, as did 89 Tools tests, 41 qualification and 3 isolated drape checks. 069-FPS logged a full 512 frame window, 83.27/8.58 FPS before opening and 82.98/10.65 at stop. Includes screenshots and photography. Six slowest interval IDs, times and menu/photo event flags are logged only when stopping a manual capture. Events mark transitions and do not establish causes.

069-Walk PASS in standalone editor game at 1536×864. Moved 42.98 m with W over 10 seconds. No photograph, graph or screenshot during capture. Before menu 83.934 FPS mean, 49.134 FPS low. At stop 86.360 mean, 49.134 low, p99 15.7 ms, maximum 28.2 ms. Both windows retained the same six slowest IDs. Recomputed both lows from the logged durations. Neither test establishes a cause for the owner's session. 069-Water passed all five tidal profiles, 1,325 probes over 1,370 wet frames, 484 river and 714 ocean hits, peak 29 of 32 beads and zero blocked probes. No claim about saturation outside this run. Package, owner acceptance, remote co-op and F069/O069 pending.

## 070 • Contact at the ford

069 verified and published at 5c64199. Rollback 069. F069 kept the frame report and requested a direct measurement of the toe as the ring starts. O069 confirmed the identical six slowest intervals on both sides of the menu in the clean 069 walk and proposed measuring early rain rejection. Integrated 4a54876 for hidden hair cadence, ea2d1af for timing analysis and e42e977 for isolated canopy controls. 56 focused tests passed. Native UE 5.9 editor build passed.

Windward now updates local wakes in the spray component after pose evaluation. Recovery, player authority and waymarks stay on the original tick. An authored island without a spray component can still issue rings. 070-Pose failed the reverse-flow test at -4.789 cm/s after contact timing changed. Aim the fixed-rate review at the measured entry stride. 070-Stride passed without changing gameplay or the -5 cm/s requirement. Downstream, upstream and return strikes were within .001 cm horizontally of the animated toe on the frame of material publication. Return flow -12.546 cm/s. Frames 3237–3260. Observed sole position after the turn can differ from the original wake. These three samples cannot verify every animation.

070-Wade passed with 19 recorded foot contacts. The walker entered in first person, failed to save while wet and returned from -145.9 cm to dry ground at +37.28 cm. Restored third person. Frames 3261–3263. The surface still follows foot XY even in deep water. Water dynamics are approximate.

070-Water and 070-Control passed all five profiles with identical impact counts across checkpoints, 484 river and 714 ocean, peak 29 beads and 1,325 queries each. No skipped probes in these views. In 070-Sky the level, up and down camera route used 1,029 queries versus 1,282 in 070-FullSky. The same 253 candidates failed the conservative bound. The control continued through the actual surface query and no visible contact was rejected. No water hits on this dry-land route. No GPU time or FPS gain established. Standalone Splash retained all 3,621,398 eligible synthetic projections.

070-Host PASS for paired listen server and client. Same island digest 84252641, 132 midpoints, 8 reverse bank samples, swash, runoff and independent lenses. Performance regression under investigation. CSV 130949 raw 528 rows, 42.96 FPS mean, 16.36 FPS low, p99 33.38 ms. Six intervals over 33.3 ms, including 180.94 ms at raw index 97. That row reported game thread 35.48 ms and GPU 15.67 ms with zero rain preparation and submission times. No specific attribution. External co-op, package and F070/O070 pending.

## 070 publication and review

Published 48bab626f31809b18927bc1703a9a422669d239c after the packaged walk. Matching stage, verification, publication and launcher receipts. Island 84252641 and 336 Wren hair guides. The smoke test verifies startup and movement, not deep wading or sustained frame rate.

F070 found a 52.4 cm horizontal offset from the body at 94.4 cm water depth and an incorrectly encoded recovery caption. Keep shallow step timing. O070 recommends keeping the conservative rain bound. CSV 130949 shows a render-thread skinning scope near 149 ms at row 95 and a game-thread wait near 160 ms at row 96. Intervals may overlap. Excluding only row 97 still leaves 43.52 FPS versus 54.89 on 069. Investigate the timing independently of the player's reported 13 FPS low. No graphics reductions.

## 071 · Wading at the moving waterline

Shallow ripples keep their current pose timing. Blend from boot to the animated leg across 35–60 cm depth. At the waist, converge on the pelvis and spine. Estimate the intersection with a moving tangent plane and query the shared surface once more at the chosen point. Both materials and spray use the resulting contact. Keep fallback movement, impact crowns, random draw count, drop budget, recovery and save rules. Deep steps push two lower fans aside. Cosmetic approximation, no fluid solver or new replication. Corrected the shore notice.

Reviewed 170788b, 3cb726a, cda492f, 21d5787 and 54b0d17. Wren still has 336 moving guides. Lark surface is for comparisons only. O11 design integrated, no automatic quality adjustment. Standalone MSVC CreekStep passes, 89 Tools tests and 403 campaign cases pass. The motion patch rejects current production inputs by design. Restored its reviewed historical fixtures through CampaignTests, added missing SurfaceDemand tools and a separate Companion digest to the isolated fir trial. Local campaign subprocesses ran without injected Git config pairs after empty values were lost on Windows. No original source checks removed.

071-Stride passed down/up/eddy contacts to within .001 cm of the evaluated toe, backflow -12.546 cm/s. Frames 3264–3287. 071-Wade passed, 17 strikes with 15 depth adjustments. At 106.7 cm depth the toe was 51.96 cm from center, the waterline 2.03 cm. Refused wet save, recovered at -146.3 cm to ground at +36.98 cm. Camera restored. Frames 3288–3290.

071-Host passed paired PIE including 132 midpoints and digest 84252641. Same settled route, CSV 132526 raw 664 frames at 54.84 FPS, 37.92 FPS low, 25.07 ms p99, 30.14 ms worst. The previous 181 ms hitch did not recur in this sample. Cause unresolved. Unattended -PairTrace diagnostic only, file Saved/Profiling/20261217_132603_5265C0.utrace. Separate 071-Trace run passed gameplay but tracing was highly intrusive, 38 intervals over 33.3 ms in CSV 132603. Exclude from native comparison. No attribution of player hitches or packaged speedup.

071-Bow third-person route passed, frames 3291–3299. Spray at the sides is subtle and intermittent. A brown taper appears to the right of the walker in several frames. Review separately. F071/O071 and packaging pending. Roll back with verified 070.

## 072 · Moving bow spray

071 published at 906db1f with matching verification, launcher and publication records, movement and Wren binding. F071 and O071 returned. Retain the contact adjustment. Regular 071 had a maximum skinning scope of 0.72 ms, with no recurrence of the 149 ms scope. All 38 slow frames of the 071 trace fell in the first 38 intervals after the initial frame. Treat that trace separately.

072 spreads existing deep spray across two sides over up to 155 ms. Four fixed slots track pending releases. Release positions follow the actual walker and the moving tangent plane. Airborne drops detach, with no per-drop surface queries. Shallow pulses, landing crowns, materials, recovery, saves, authority and the 640-quad limit are unchanged. Wren remains the default. Merged Lark editor comparisons, opt-in hand trial, O11 offline perception tools, O00 and O05 release readers, and O04/O06 offline reviews. Prediction remains disabled.

PASS MSVC CreekStep, UE editor build, 91 Tools tests, 470 campaign cases before the final offline readers arrived. 072-Bow and 072-Shadow passed on Windward. Tools/WadingReview.py matched six depths and 19 contacts, 608 scheduled and released drops across 175 frames each. No pending drops at return in either sample. Frames 3300–3308 and 3309–3317. Disabling five character shadow casters during the second play world removed both the brown shape and the seabed shadow. Restored all five. Keep production shadows. Volumetric shading mechanism unconfirmed.

PASS 072-Host paired PIE. Matching digest 84252641 and 132 midpoints. Performance concern remains open. CSV 134225 raw 461 rows, 37.92 FPS average, 20.30 low, p99 44.04 ms, worst 52.77 ms, 24 frames over 33.3 ms. No claim of speedup or cause. 072-Stride matched the down and up contacts within .001 cm, then yielded to owner play. Return eddy, first-person repeat and forced mid-burst return NOT RUN to completion. Retry when available. Package and external co-op unverified. Rollback 071.

### 073 · Foot contact and roots

072 published and verified at 4b79855. Roll back to its slot or revert the 073 commit, including the five native materials together. 073 retains the v5 map default. No change to the rate model. See [river research](research/RIVER-PHYSICS.md).

PASS Win64 Editor and native ContactAuthor, 073-Stride PIE motion route with both stationary legs active at 10.5–11.0 s, observer speed zero, slip about 0.59 m/s. 113 logged tile checks with zero residual root gap by fitted envelope. 073-Host local listen server and client PASS, 0 cm reported discrepancy. Raw CSV 142926, 497 frames, 40.87 FPS mean, 19.54 low, p99 48.11 ms and 15 frames over 33.3 ms. Frame pacing remains open. Portable steering, footing, roots, ridge, creek, obstacle, current, discharge, creek steps and grass, soil and outlet authoring tests PASS. Optional v6 uplands reduce v5 reference fold count above 3 m from 204 to 37. Existing saves unchanged.

NOT RUN owner camera comparisons of crest and boulder, hardware input feel, all five lighting profiles, external co-op and packaged acceptance. Foot effects are local approximations with eight limb slots and eight transient marks. Authoring references are Tools/WaterContact.py, FootGrass.py and FootSoil.py. Source templates for the predecessor masters still describe their original graphs.

### 074 · Wake continuity and keyboard turns

073 verified and published at 35f0629. F073 and O073 reviewed. 073-Stride had 9119 modeled grass patches with no residual gap. 073-Host had 15 frames above 33.3 ms in the initial 34. No root cause assigned.

074-Control rejected by Tools/FordReview.py for a snap from 42.20° to 0°. 074-Ford and 074-Arc also snapped. 074-Continuity found the one-frame empty key list with full diagonal vector after release. 074-Chord PASS v5 Windward PIE, deterministic 60 Hz -StepReview -FootSurvey -LegAudit -SteeringAudit -RockSprayAudit. Both W→W+D→W arcs at 6/61 s passed 24 heading samples each. 3574 wet intervals, peak 0.168335 rad, both standing contacts active, dry bank zero. Frames 3408–3421 including boulder, idle, low frontal view and turns. Five stock native contact masters checked, two water nodes changed. Portable 1200s phase and steering PASS, MSVC /W4 /WX. Original checkerboard absent in these views. Bright white trails still broad in shallow water.

NOT RUN all profiles, live physical keys, external co-op, or measured frame pacing under this deterministic capture. Unchanged v5 physical speed and collision. Roll back both materials and code together or use 073. Package smoke pending.

### 075 · Windward clothing and diagonal release

074 confirmed verified, published, slot and launcher at 8c2d724. F074 found white trails broad in the shallow frontal view. O074 found the missing direction sample on release in the 074 proof. New Tools/FordReview.py rejects that log as incomplete. New steering holds the last filtered direction once only for an already present full matching diagonal. No synthetic steps on zero input. No river rate or save changes.

Merged Embodiment e72e036 and both scoped assets at db14ecd after b30c2ce. PASS standalone ExplorerDrapeTest, ExplorerGustTest, ExplorerLocksTest, mirrored keyboard taps 30–240 Hz, TestFordReview 3 tests and Windows Editor. D:/UnwrittenLands/Evidence/075-Sleeve.log, 60 Hz PIE Windward, both turns 25 post-correction samples including release, peak 42.20°, strength preserved. 3574 wet intervals, peak phase increment 0.168335 rad. Frames 3422–3435. 075-Mantle.log, 24 Hz PIE regular outfit, EmbodimentRainCheck PASS 312 poses zero sampled cloak and boot crossings. Relative nape travel 0.7964 cm, peak hair wetness 0.5157, ending 0.4351. Frames 3436–3747, first view still settling. Direct sun highlights remain strong. Screenshots can trail a pose by a frame.

NOT RUN hardware keys, all lighting profiles, other fittings, external co-op or real time performance on this revision. No conclusion on unsampled garment poses. Package smoke pending. Fallback verified 074. To revert character changes use the first parent of db14ecd as mainline for a merge revert and remove the integration rain wrapper. Full pre-slice source aee56e7.

### 076 · Foam on the current

075 confirmed verified and published c7e26fc. F075/O075 kept the cloak and steering. Daylight highlight detail and real-time tunic cost remain open. New local surface batch on the existing spray component with its own random sequence, up to 48 clusters of four quads. Sample the native channel, rain rise and rock outlines, deflect near immersed boots. Local cosmetic transport only. Unchanged v5 flow rates, authority, saves and default map.

PASS MSVC Fleck, Development Editor. First compile required explicit float conversions. 076-Drift tracked motion but bright white marks were distracting. 076-Quiet disabled the layer. 076-Froth 60 Hz Windward PIE repeated the ford with lower tint and varied shape. Tools/FoamReview.py reports 303 sampled IDs, 5838/5838 signed intervals in the same direction as mean endpoint velocity above 8 cm/s. ID 334 displaced 499.8 cm in 6.73 s. Both turns and 3574 wet phase intervals PASS. Tools/FoamPixels.py compares matched fixed lens screenshots 3762–3771 and 3772–3785. It found moving highlights near predicted positions for 2 rock-view and 8 idle-view IDs in at least two frames. The projection assumes the 16:9 reference vertical angle. This brightness check cannot identify every visible particle or establish physical accuracy.

NOT RUN combined network, frame-time or all weather profiles. Very small marks can still read as bright dots. One centre sample places the entire small cluster on the surface tangent. A dry or solid sample retires that cluster. Package smoke pending. Authoring fallback Stream Foam zero, complete rollback 075.

### 076 · Refinement and Living Horizon returns

F076 and O076 keep Froth. In matched overhead frames Drift had 4373 pixels brightened over 90 luminance levels versus 1689 for Froth in F076's review. Low frontal views had no repeated pixel matches. O076 recommends per-update reuse of ground wetness. No measured frame timing claim.

Integrated 1b23ce2 and 0087bfe as offline Observatory, resource and perception tools. No generated patches applied. The 075 observer and phase trials require the reviewed source set at 1b23ce2. 076 changed Horizon.h, Spindrift.cpp and FootSurvey.py. Keep the four affected modules in the historical test group with original digests intact. The changed garment trial is covered by the Observatory return. PASS CampaignTests 430 current and 104 historical tests, including the 25 observer branch checks, Local/Campaign076c.txt. PASS python -B -m Tools.Performance.Perception.Sleeve on 076-Froth. NOT RUN optional callback experiments. These tools do not change shipping gameplay.

### 077 · Shared wetness and softer bubble trails

076 verified and published 1bd75f9. Integrated O076 and F076. Each active foam update samples ground wetness once at its own server timestamp. The two trailing bubble quads have 25% lower opacity. Leading foam and flow rates unchanged. New editor-only -CheckFleckWater compares each water sample with the original query exactly. -FleckShower interrupts rain transitions and moves the test lens to the outlet and back.

PASS Win64 Editor and Windward PIE. 077-Bubbles dry replay checked 278103 probes over 3811 batches, all 6449 logged path samples identical to 076-Froth. Tools/FoamPixels.py versus 076-Quiet matched 2 rock, 8 overhead and 1 side-view tracks using brightness near predicted motion. 077-Shower FAIL after 14 s away from pawn, correctly culled beyond 24 m but too few wet samples. 077-Tide retains the 3000 interval minimum and visits mouth for 7 s. Verified absent contacts away and both back on return. PASS 3153 wet intervals, both keyboard arcs, 273981 compared probes in 3811 batches and 5233/5233 motion samples following local velocities. Tools/TestFoamReview.py and TestFordReview.py PASS. No change to hydraulic velocity or world identity.

NOT RUN real time profiling, all weather faces, hardware steering and external co-op on this build. The extra editor checks deliberately re-evaluate the reference path. No FPS conclusion. Smoke pending. Roll back to slot 076 or revert this slice.

### 077 · Visual evidence correction and O11 return

F077 and O077 keep. Correction to the initial 077 side-view count above. ID 45's predicted patch on frame 3793 gained 51 pixels over 40 luminance levels and lost 59, consistent with a shifted silhouette. The stricter Tools/FoamPixels.py matches time as well as lens and rejects mixed changes. Rerunning on both 076-Froth and 077-Bubbles with 076-Quiet confirmed 2 rock and 8 overhead tracks each, zero repeated side tracks. Low-angle improvement unverified. F077 reports 1689 to 1613 pixels brighter by more than 90 levels over three overhead frames. O077 reviewed all 552084 probes. Performance cost of mesh updates and repeated same-triangle samples remains open.

Integrated da04b93 as isolated O11 qualification files only. CheckIndirect, CheckInterest, CheckScreen, CheckRidge, CheckLens, CheckStages and CheckLimbPhase compiled and ran under MSVC C++20. WarmBytes expects the same pre-076 source set as MeadowReplay. Kept its checks pinned to the original input. Local/Campaign077.txt PASS 430 current and 113 historical tests. No runtime visibility or replication switch. No FPS claim.

### 078 · Current around the shins and the Twill handoff

077 published 7242752, fallback slot 77. #42 integrated at 54ea91a, camera records, route and shared lease roles at 6950b58. Stock V and O remain. Neither equipment nor orbit activated. Embodiment #38 c9a3cac4 uses runtime 602bf55, including the optional Finch LFS asset verified by SHA256. Wren, Chestnut, Ridge, Welt and SaltWool remain the regular fitting. No sitting key. No recipe or waymark migration.

PASS Win64 Development Editor, Fleck.cpp and 8 foam tool tests. D:/UnwrittenLands/Evidence/078-Plain and 078-Shins on pre-Twill code, same fixed PIE lens, 1628×1062, frames 3828–3851. All 62 control tracks agree over their sampled prefix. Tools/FoamPixels.py detects moving highlights near four projected shin paths overhead and three from the side. Changes can overlap, no independent count of individual visible bubbles. Dry 13196/13196 aligned, distance error p95/p99 1.24/2.07%. Combined 078-Tide interrupted shower and tidal outlet, 319927 exact queries, 11868/11868 aligned, 1.34/2.25%. Endpoint trapezoid estimates use the logged velocity field, no independent flow measurement. Worst wet ID 2147484120 at 63.6 s reverses between samples, expected 0.463 cm and observed 5.816 cm. Resolve intermediate steps before attributing acceleration. Leg foam is a local surface approximation, no hydraulic speed or discharge change.

PIE timing pilot before Twill, 078-FordCost and MouthCost, Saved/Profiling/CSV/Profile(20261217_162626).csv and 162708. Four seconds settling, ten recorded, five frames trimmed each end. Tools/Confluence/FoamCost.py retained 577 and 516 frames. Foam update p50/p95/p99/max 0.101/0.155/0.315/1.303 and 0.138/0.204/0.412/1.669 ms. Frame p99 25.21 and 29.87 ms. Repeated triangles 48.58 and 49.34 percent. Includes transport and game thread mesh updates, excludes source refresh, actual rendering and GPU work. No matched timing advantage or hardware-wide inference.

PASS combined 078-Host local listen server plus client, independent V, server travel 1567 cm and sampled discrepancy 0 cm. No new replicated foam, no water-specific agreement test. NOT RUN external multiplayer, two-player seat, full Five Faces, packaged timing and cooked garment LOD inspection. Rollback via 077 or revert the foam and character changes separately.

PASS combined 078-Mantle regular Windward 24 Hz, EmbodimentRainCheck all 312 poses including sheet, boots and dye, zero sampled crossings. Crown travel .369 cm, tailwind lateral nape travel 1.0096 cm. Hair remains subtle. Packaged smoke pending.

### 078 published · Confluence investigations

Verified b99563c on the 078 receipt, verified and published records and latest launcher pointer. F078 and O078 keep. Review found square overlaps near the cuff and low wet-wool contrast. No default change from these findings. At 16:40 101 Audio and Environment files were missing locally after a sparse checkout operation in another worktree with shared directory links. Cause likely, unproven. Restored only absent paths and checked every SHA256 against the LFS object and worker snapshot. Avoid shared directory junctions. Private bindings intact.

PASS editor-only 079-Rain against 078-Tide, exact 319927 water comparisons and 12923 identical logged samples on 773 IDs. Cache and lighter second fragment still opt-in. Midpoint integration over 425 selected leg intervals reproduced motion within .00120 cm. At 63.6 s adjacent endpoints almost cancel. Three actual substeps give 5.816 cm within .0008 cm, undisturbed velocity sampled along those same positions gives 2.687 cm. The earlier endpoint error remains visible. PASS 079-Query Genesis.Confluence.Query engine automation. Native editor build only for these trials.

See [Confluence](33-CONFLUENCE.md). MSVC C++20 PASS FlowEncoding, Reach and Patch, and Python PASS 4 Ports, 4 FoamReview and 5 FoamCost tests. These runs measure synthetic or recorded inputs, no live solver promotion. Keep 078 for rollback.

### 079 candidate · held for combined validation

Mouth timing 079-Open, Cache, Cache2 in that order, CSV stamps 165541, 165622, 165704. Foam CPU p50/p95/p99 in ms 0.1425/0.1976/0.3402, 0.1200/0.1504/0.2830 and 0.1225/0.2075/0.4320. Frame p99 29.69, 30.12 and 29.88 ms. 079-Open2 yielded before setup to player 078. Incomplete sequence, no performance claim. Preserve the high tail in the second cache run. Full matched repeats needed before a default switch.

Free Gaze fb39fb5 plus shared Core adapters, held key remapping and test are a local source checkpoint. Standalone branch and combined results are separate in the [register](23-INTEGRATION.md). The player has priority over continued Unreal trials. No 079 publication.

### 079 · ford detail and combined input checks

PASS integrated UE 5.9 Development Editor. 079-WideRef and WideOn ran CreekReview with the 078 foot survey switches, LevelEditor.ToggleImmersive, RenderOffscreen, FleckProjection and FleckThreadTrial. HideLegFoam only for the reference. Native calibration and fourth-point reprojection passed at 2048×1280. FoamPixels confirmed four overhead and three side tracks. ScreenShot04210 still shows small bright clusters close up. The second overlapping patch now uses 65% of its former opacity only on foam from legs. The path, lifetime, river speed, rock foam and particle limits stay unchanged. Seven offline foam checks passed. Cache remains editor-only.

PASS Genesis.Discovery.ViewBindings both ways (079-Keys, 079-Ordinary). F079 and O079 preflight found a double inspection risk, a stock lookup and held-key edge cases. Core gated the lookup, avoided stock camera writes under a trial reference view, preserved the displayed pose during pause and accepted same-frame perspective intent. See [camera evidence and transition failure](23-INTEGRATION.md). Leave Free Gaze disabled by default. Keep O, normal V and 078 rollback. FCWalk20 and FCPair20 passed separately on 6ed6395. Pending integrated equipment validation. No camera release claim.

PASS 079-WideFinal with the new default and FleckSteps. 823 IDs, 13,196 movement intervals. Endpoint distance errors p95 1.24%, p99 2.07%, worst 107.07% on ambient id 87 at 18.10 s. Endpoint estimates can miss turns. For 492 sampled leg intervals peak integrated error was .00120 cm. WideRef vs WideFinal confirmed the same four overhead and three side IDs at 2048×1280. Screens 04219–04221 and 04223–04225. No packaged acceptance implied.

### 079 published · 080 Field Camera preview

079 verified and published 426ed85 with matching launcher, receipt and records. F079/O079 keep. Some bright patches remain square at close range. Trial a narrower leading bubble under FleckSlim. FleckSteps with FleckTurn targets the 14 ticks of ambient id 87. StreamFoamHits now distinguishes actual reuse from repeat probes. Neither cache nor width trial is enabled by default.

080 integrates #48 at 2f41f3b, Free Gaze 39e63ef and Field Camera 018e839 plus the Core adapters. Run the editor via DiscoveryRoute.py with WaymarkTest, unattended and RenderOffscreen. PASS 080-JointKeys, 080-Camera and 080-Faces. Use FreeGaze, FieldCamera, DiscoveryKeys, FieldEdges, FieldEvidence, FieldSound and WayfinderSkipFront. Faces adds FieldOptics, FaceControls and FieldFaces. Swapped equip/focus and shutter/inspect for the second walk. Both perspectives walked again after stowing. Solo captures 04232 and 04235 had no HUD or guides on inspection. AuditFieldWalk matched 13 distinct prints including the five settled profiles in Faces. 253.7–444.3 ms request to verification. Distant trees soft at initial focus. Hands cover part of the prop. No sound playback claim.

PASS 080-Pair, listen server and client on loopback in a single editor. Independent captures both ways at 39.60° with observer at 90°. One verification took 1565.2 ms. Review frame stalls separately. No internet claim. PASS 080-Hem per FreeCape.md without CapeProfile. The checker initially rejected the Core wrapper name. Updated the checker to recognize the specific invocation and regular fitting marker, then rechecked the original log. 312 poses, 52 upward folds, 45.158 cm tailwind excursion, zero sampled proper crossings. Only mesh LOD 0 observed, normal follow 325 cm. Sharper hem reversals possible. Packaged gameplay, lower LODs, real controls, release on focus loss and combined transition continuity remain open. Keep normal Play with stock V and O. Roll back to 079 for prior cape motion.

### 080 review · player priority

f6857b0 dispatched. Editor and Game targets compiled. At 18:08 local time the worker had yielded to a new 079 session before cooking. Default, showcase and preview launcher arguments and lease handling passed a simulated launch, with a mismatched receipt rejected. Existing root launcher backed up, updated and hash checked. Field Camera.cmd requires a verified 080 or later. See [controls and remaining checks](23-INTEGRATION.md).

F080 and O080 retain the optional preview. 04549 → 04550 and 04552 → 04553 lose guides cleanly. Both paired shots are clear. Distant focus, support hand on lens and cape recoil remain. The centre hem moved 61.16 cm over i83–84 during landing at 24 Hz. No damping change yet. The 1565.2 ms verification spans 42 frame IDs, with an estimated 422 ms to file write, followed by 1143 ms to delivery. The host changed to Held before completion. This is not a single frame-time measurement. Next check is FieldPair with FieldLatency, post-print assertions and receipt-linked timings, plus both FleckTurn runs under the existing lease. Do not promote the cache or narrow patch from editor evidence alone.

## Confluence · joined bed candidate

[Five Windward courses](research/CONFLUENCE-SURVEY.md) compare recipe 6 against opt-in 7. PASS standalone MSVC Survey, FlowCache, Discharge, Creek, Footing, Drainage and Rill. The existing Rill test shadows step at line 104. No new default, map, save migration or velocity cap. The incoming momentum comparison stays isolated. Pending editor, collision and package qualification.

## 081 · running cape and river conformance

080 published f6857b0. Verified receipt, slot and latest pointer agreed. 081 runtime 6cb56af integrates #49 at 4435d82. Development Editor PASS. Windward 081-Stride and 081-Profile each passed 312 poses at 24 Hz, no sampled crossing pairs or boot crossings. Matched Tempo-stride control. Peak one-frame lateral hem shift 37.94 → 19.99 cm, synchronized hem response −1.412 → +0.108 cm/degree, interior bending 5.95 → 5.71 cm. Examined 38, 74, 110 and the longest pin segment at 65 in 04585–04896. First row reaches 17.63 cm. No obvious detachment at follow distance. Profile 04897–05208 shows quick recoil on landing, bright dry dust, wind and release. Pack absent.

081-Join with BankVersion=7, FleckSteps, FleckTurn and ReachAudit passed the ford and contact review. 823 IDs, 13197/13197 tracked intervals follow signed velocity, max integrated discrepancy 0.00135 cm over 492 leg intervals. ID 87 from 18.1 to 18.3333 s measured 14.329 cm with 0.00057 cm integration error. Endpoints alone predict 6.838 cm. Inspect 04569–04582. No new standard map or older world changes. 081-Pair FieldLatency passed post-shot ownership in both directions at 39.60° and observer 90°. End-to-end 245.223 and 294.778 ms, no long-gap reproduction this run. This leaves the 080 hitch unresolved. No internet or packaged camera claim. Roll back to protected 080 before generating trial v7 worlds.

## 082 · regenerated Windward

Owner requested actual development-world regeneration. Core changed L_Windward in the native editor, from recipe 5 to 7 on seed 1166, radius 512 m, relief 84 m. RegenerateWindward.py checked the original LFS hash and seven actor identities and transforms. 082-Generate and separate 082-Reload passed with three generated surfaces and matching instance counts. 082-Saves used isolated Probe slots. Passed 5→7→5→7→5 with position restored and invalid slot rejected. For rollback set New World Version to 5 and regenerate, retaining code that reads v7 waymarks. Do not discard new saves.

PASS integrated Development Editor 082-Windward with no version override. 166 reaches, one obstacle, 0.22997 m³/s fitted supply. 05541–05554. 823 tracked IDs and 13197/13197 signed intervals. Exact comparison to the earlier override run FAILED. Of 14328 samples, 114 from boots differed by at most 0.0111 cm spatially. Times, age, fade, identity and all non-boot traces matched. No assumption of bitwise player effects. The independent 082-Cache trial on the previous map with recipe 7 override matched 081-Join exactly with 329006 queries. Keep the optional cache off. No speedup claim for ordinary play.

PASS 082-Gap nine live owner, cut and lens probes including a synthetic 750 ms delta with zero shift and turn. Free Gaze 63b0b86 and 5816b7f adapted to this rig. Keep stock O. 082-Pair and 082-Host passed both shutter orders. Cold indexed request calls 5.275 and 2.442 ms. 082-Reverse host-first sequential control 907.767 ms with 5210 numbered screenshots. Host verification total 286.6 vs 1306.7 ms. These are individual editor observations. Encoder, readback and disk still contribute. FieldSequential restores the older naming for comparison. Sparse folders may skip gaps. PASS standalone Motion, PhotoIndex, audit, timing and shutter checks.

F081 and O081 retain cape and joined bed. Dry soil now has a separate tint from bright spray. 082-Trail passed the 312-pose garment review. Tools/TrailLight.py compares 081-Profile and 082-Trail at landing before map promotion. In the fixed ground region, luma ≥230 fell from 9121 to 104 pixels at i85 while the image median changed by 0.1. Tan puffs still visible. Camera and dust reviews preceded the map save. Repeat the regular view and camera walk on the promoted map. Live pair over internet and packaged preview still unverified.

## 082 · terrain and refinement evidence

F082 retained Windward and the dust change. Reflection stair steps remain near the rock and boot. Next isolate reflection and shadow contributions on matched views. O082 retained the numeric filename search. The 114 differing samples are on eleven boot IDs at 5.033–6.383 seconds before the scripted walk. Initial slip differs on three emissions. Capture socket input and slip at higher precision to test the settling hypothesis. All six camera pictures verified. The 907.767 ms sequential and 2.442 ms indexed host-first measurements are single observations.

Ridge.cpp PASS six reference routes, two additional scales and matched Unreal digests 84252641 → 84a44bd3 on 1166. The maximum crest changed from 96.69 to 88.36 m. Of 66,049 grid points, 8,979 changed elevation and 5,024 moved more than 1 m. Sharp upper vertices by the test's 3 m second-difference criterion fell from 204 to 37. The high point is now at (84, −156) m. The sheltered approach and low coast stay fixed.

To reproduce the offline height atlas, compile Tests/Ridge.cpp with C++20, assertions and WINDWARD_MAP. Redirect its output to Local/Ridge082.txt and run `python -B Tools/WindwardMap.py Local/Ridge082.txt Local/Windward-082.html`. Browser checks passed initial heights, switch to old surface, change view, location presets, point selection, arrow keys and narrow layout. This is the island grid before river carving. No main map or gameplay files are modified by the atlas.

## 082 publication

Published 0b74290fc9e7dc7af47b192466440aac1e5e2d87 on the standard launcher. Verified, published, latest and slot receipts all agree. Packaged Win64 startup reported digest 84a44bd3 at 66,049 vertices, 238.48 m creek and 368 reverse vertices. Retained 079–082. Choose **Enter Windward** to walk the regenerated 1166 map. Continue Journey loads the latest saved recipe. Begin New Journey generates a new seed on recipe 7.

Tools/FoamReview.py now reports numerical differences by emitter, time and maximum displacement when exact replay fails. No tolerance changes. Six analysis tests passed. Reconfirmed 114 boot differences, zero ambient, 5.0333–6.3833 seconds, 0.011045 cm maximum. The experimental cache remains disabled by default. A sparse photo directory with index 99999 occupied could report no room even when earlier gaps exist. No claim of a guaranteed first available index.

### 083 · Ford shadows on regenerated Windward

UE 5.9 Windward 1166 v7. Reproduced staircase edges in 082-Windward. Disabling the whole water reflection composite removed them but flattened the water. Denoising and captures-only reflections retained them (083-Filter and 083-Sky). Separating and filtering the directional term in 083-SoftShadow resolved the large steps while keeping reflections. Configured shader support at startup and filtering from High through Cinematic shadow quality. No new input, save or generator changes. Revert both config hunks to restore 082 rendering. Low and Medium skip filtering but support can still incur render target cost.

083-Native used project defaults, no value overrides. Epic, both flags 1, reflections 1. Contact survey passed. Tools/WaterEdges.py compares three matched 2048×1280 views per pose from the local evidence logs. Adjacent brightness steps above 30 fell from 1495 to 242 at the rock and 2056 to 88 between boots. Crop standard deviations stayed above 33. Bright boot highlights, fine noise and broad foam remain. No GPU cost or all-weather qualification yet.

Tools/FoamReview.py passed 823 IDs and 13197 direction intervals. Exact comparison with 082 still differs on 114 boot samples only, max 0.011045 cm from 5.0333–6.3833 s. Ambient samples match. Keep face cache off.

## 083 publication and follow-up

Published 7d5638307b4e6aa25aa202cc854a6e7c9014de68. Latest, slot, verified and published receipts match, slots 080–083 retained. Win64 smoke loaded digest 84a44bd3, 66049 vertices and both water settings at 1. F083 kept the softer rock and boot shadows across idle and turn views. O083 found exact replay between 083-Native and 083-SoftShadow. Early boot differences from 082 also occurred without filtering.

Survey.cpp and --spacing passed under MSVC with assertions. See docs/research/CONFLUENCE-SURVEY.md for 2720 common sections. No solver promotion. Seven FoamCost tests passed including missing and trimmed memory readings. For GPU cost compare support/filter 0/0, 1/0 and 1/1 on matched FleckCost ford and MeasureOutlet runs. The separate target can cost memory even when the filter is off. Test still pending.

For the broad bright patch compare 083-Native with -SurveyWakeGainOff on the same FootSurvey route. Only the PIE stream instance's WakeGain changes from the low to high camera events. The diagnostic passed a mock toggle and restore test. A player session deferred the live run. No changes to the published build.

## 084 · Ordinary camera start

Normal Win64 Development games launch both Free Gaze and Field Camera without flags. The stock rollback uses -StockCamera. Five Faces stays isolated. PIE remains opt-in. Keep the separate camera binding file with stock fallback and the ordinary quick photograph path. Draft #46 excluded.

UE 5.9 editor build and 084-Camera DiscoveryRoute passed using explicit PIE switches. Two verified prints, both viewpoints and stow. Launcher fixture passed default, stock, showcase and failure cleanup. Require a flagless packaged Windward run with the local coordinator submitting its base and the Field Camera component begun before publishing. No claim of full optics, internet or physical device qualification.

## 084 publication

Latest, slot, verified and published receipts agree on 5af98cd07ab56e7fdf96dc9e150e4b454a6d35c4. The packaged game ran without camera switches on 84a44bd3 and logged GENESIS_DISCOVERY gaze=active field=ready on frame 2. Play.cmd, Play.ps1 and Stock Camera.cmd match the installed launcher files. Slots 081–084 retained.

F084 compared both prints and grip distances against 080. Both clear the guides and character. Stow passed in the log. O084 identified a conflict when an older binding profile already uses a new camera key. The 084 importer can ignore the entire profile. Preserve the old file and resolve displaced actions on import in the next build.

Confluence Survey.cpp --spacing measured each bank's fastest downstream speed. All 36 apparent changes of side had margins below one centimetre per second on both finer grids. The greatest on 1166 was about 0.9 millimetres per second. Keep the experimental fit offline.

### 084 ordinary play

Normal Play started slot 084 with no camera switches, digest 84a44bd3. The game recorded GENESIS_DISCOVERY gaze=active field=ready at frame 2 and FIELD_PRINT ok=1 size=2048x1280 throughVerificationMs=408.2 at frame 875. Save verification time includes asynchronous work. No player images copied or reviewed. Stow in packaged play and packaged rollback still need independent verification. The private automated walk deferred to the player's session.

The review lease now distinguishes an unattended offscreen packaged test in a direct child of Tests under its own review process from a normal player launch. Any player lease or additional game still takes priority. Six lease tests and the launcher test passed.

## 085 · Carry existing controls into the camera build

When there is no Field Camera profile, keep inherited actions on their existing keys and move displaced camera actions to the keys left free. W=C and V=Q retain movement on C and view on Q, with W now equipping the camera. A camera-specific profile still wins. Original files stay intact. Duplicate physical keys and invalid collisions between old actions remain invalid.

UE 5.9 Development editor built. Genesis.Discovery.ViewBindings passed stock inheritance, reload of expanded rows, invalid profiles and two simultaneous chains. DiscoveryRoute PIE passed the equipment swaps, restore defaults, both views, two verified 1628×1110 prints and stow. These are parser and session checks. A packaged restart with a private inherited profile still needs verification. Rollback to 084 or Stock Camera.cmd.

## 085 publication and inherited controls

Published 75239fd35040de8fe1865b6a4eed1fd5f1798f2d with matching latest, slot, verified and published receipts. Four retained slots 082–085. F085 matched both 084 prints, including the swapped right-click shutter. O085 confirmed the import runs on bounded profile data at startup. First private exercise 085-Carry finished all child launches but the review reported contention. Exclude that result. The monitor now confirms process exit before skipping a vanished process and still defers to a live session, including a live process with a vanished parent. All six lease tests passed.

085-Inherit then passed under an uncontended lease. Tools/FreeGaze/PackagedWalk.ps1 runs in a private test root on a verified package, with W=C and V=Q in the stock profile. Enhanced Input C moved 1250 cm on both ordinary and -StockCamera launches. After restarting without camera flags, W equipped the camera, RMB raised it and LMB produced one verified 1280×720 print. Stow and Q switched to an unobstructed first-person view. Original file hash unchanged, no generated keys override. This exercises simulated input. The 156.5 ms verification time is not a frame cost or a hardware input latency measurement.

## 086 · Rock contact on the ford

UE 5.9 build and 086-Edge and 086-Contact surveys passed on Windward 1166 v7. Tracers now remove the interpolated normal near exposed elliptical waterlines after leg deflection. No changes to shared water queries, mesh topology or world identity. The earlier 086-Rim run passed the native route but its ambient diagnostic missed the turn as changes to tracer lifetime moved the event by 0.2667 s. Use tracer 87's same ages 4.0167 to 4.2500 s instead of absolute world time. All fourteen 60 Hz steps remain mandatory. Rechecked 083. Six analysis tests passed, including shifted clocks and incorrect ages.

086-Edge had 7915 near-rim samples, 13128 intervals following local velocity and 0.00044 cm error over the selected turn. See docs/research/CONFLUENCE-SURVEY.md for the measured rock, remaining 21.36% worst section flux error and standalone results. MSVC Obstacle passed 360 angles, submerged clearance and eight fits. Revert the tracer projection or use -FleckOriginalRim in PIE for original motion.

086-Contact temporarily set WakeGain to zero for three side frames only. Traces matched 086-Edge exactly across 328804 queries in 3811 batches. Only 13 of 12500 pixels initially at or above 210 remained that bright near the boot. Do not turn off all wake foam. Next evaluate a partial reduction with the same filtered shadows and lens.

086 published at 344da56 with slots 083–086. F086 kept the curl around the rock and requested a partial contact trial. O086 counted 7915 of 328804 probes at the rim (2.41%, six per frame at most), with no additional velocity queries. No frame-cost claim.

087-Partial on the 086 material lowered WakeGain from .67 to .3125 for the three matched stationary side views only. 2588 of the original 12500 bright pixels remained above threshold. The green reflection persisted. FoamReview matched all queries against 086-Edge. The experimental section fits in Tests/Confluence remain offline pending broader evidence.

## 087 · Foot contact in the ford

087-Author saved only M_RiverOutlet in UE 5.9. 087-Wade reloaded the asset and passed the normal Windward contact survey with no gain switches. River foam on each leg eases from 46.64% of the original contribution at or below 0.55 m/s of relative slip to full at 1.65 m/s. The turn reached 4.089 m/s. No change to displacement, normal relief, coastal water, saved settings or tracer motion.

WaterEdges retained 2612 of 12500 side samples with luminance at least 210 on three aligned frames versus 086-Edge. Boulder mean absolute difference 0.37 on the 0–255 scale. Pale green reflections remain. FoamReview matched 328804 queries in 3811 batches with peak integrated errors 0.00135 cm over 492 leg intervals and 0.00044 cm on tracer 87. Four RiverMouth tests passed. Compare frames 5699–5702 with 5657–5660. Use 086 for rollback. The partial gain diagnostic is relative to the installed master, so repeat the original .3125 trial on 086 only.

087 published at 0bbe7acd230b6ebee1d611a84dd7358c0b4f523c. Slot, latest, published and verified agree. 084–087 retained. 087-Smoke logged Windward 84a44bd3 with 238.48 m of creek, 80321 vertices, 30012 triangles, active Free Gaze and Field Camera ready at frame 2. The worker running 087 used the earlier list of known stream worlds. A post-run check added the missing Windward digest. Replayed all four real logs and verified missing stream and material error cases were rejected. Subsequent workers use the expanded check.

F087 retained the boot treatment and proposed isolating leg normal changes in a controlled pass to identify the remaining green reflection. O087 found no new samples or uploads, with GPU cost unmeasured. Kept the grid correction offline after the five dry and rainy rock comparisons in docs/research/CONFLUENCE-SURVEY.md. Fit 3 reduced visible cross-section errors but raised the discarded interior contribution in three cases.

## 088 · Free Gaze and Field Camera reworks

Combined #46 eb68e79 and #47 3b2d199 (f9d8bf9 adds only handoff notes) with review and histogram mapped through Settings → Keybinds. Keys-*-FieldCamera2.ini falls back to the earlier camera, gaze or stock files. Wayfinder v7 reads earlier settings and keeps v5 intact. Normal Development launch enables both. Stock Camera.cmd and 087 remain fallback routes.

UE 5.9 Development Editor passed. 088-Joint on Windward verified seven 1628×1110 photographs including first person. Finger joints at least 2.473 cm clear of the front glass. 99 mm manual 3.672 m → autofocus 102.218 m → 3.266 m → 102.218 m. Gradient .007002 → .029437 at the distant trees. See 05739–05756. No sleeve in the wide captures. 088-Settings passed ViewBindings and LocalPreferences including a previous shutter on I. 088-Motion passed frame 913, two landings, 81 reduced motion samples with no measured drift, sprint 113.955° to test finder 42°. 28 Free Gaze and five Field Camera Python tests passed. Combined remote play, continuous subject tracking in varied lighting and hardware controllers remain unverified.

088-Flat removed the leg slope contribution in memory only. 328804 probes match 087. The green shape across the boot remained (5700 vs 5714 and 5702 vs 5716), so retain the current normals. Next isolate the reflection and directional light separately.

088 published dacd8ea43061d9490eef97c8e58300fbad5083a3 with slots 085–088. Both PR heads are ancestors. Windward smoke reached frame 2 with gaze active and field ready, stream length 238.48 m, normal exit. F088 inspected 05739–05756, kept the controls and confirmed clean saved frames. Check near foliage with a 99 mm paired shot through a gap. O088 reports median 271.3 ms to verification over the seven instrumented PIE captures. This is capture latency only.

088-Gallery on the published package passed without camera activation switches. The isolated W=C, V=Q profile moved 1250 cm on C. Restart used W for equip and stow, RMB and LMB for finder and shutter, Page Up to reopen and close, I to mark edges, then Q to return in first person. One 1280×720 print confirmed in 170.8 ms. Inspected the six private captures. Mean tile error 0.01242 and correlation 0.99936 between print and preview. 110685 cyan pixels appeared on the marked review. The stock route again moved 1250 cm without activating either camera and left the key profile unchanged. CheckFieldClarity, 29 Free Gaze Python tests and five Field Camera Python tests passed. Packaged photo review confirmed on this route. Packaged album persistence across worlds and external co-op remain separate checks.

## 089 · Current at the waterline

Development Editor 5.9 and 089-Flow Windward PIE passed. See 05757–05770. At 28,566 wet triangle centres the grid packing peak remained 1.10919 cm/s with no reversals. Inside exposed stone, 17 of 48 samples had speed before correction, peaking at 47.88453 cm/s. All 48 now zero. 20 rim samples, zero surface or direction check failures. The visible material retains its grid. See the [standalone tests](research/CONFLUENCE-SURVEY.md#interpolation-at-a-boulder).

FoamReview against 087-Wade matched 328,804 probes in 3,811 batches and exact fleck trajectories. 13,128/13,128 intervals followed local velocity. Worst endpoint-only prediction missed by 107.94%, integrated substeps agreed to 0.00044 cm on that turn. Both keyboard turns passed. No claim of a visible change to the standing boot reflection. Dedicated server parity and multiplayer unverified. Retain 088 for rollback.

Published 089 ea904788f834afd9f44132ed49ce7dd244180b19, matching verified, published, latest and slot 89 receipts. Retained 086–089. F089 saw no new seam or visible water improvement. O089 retained the shared query. Check overlapping rims separately.

## 090 · Living Lens O11 · Meadow residency

Integrated #41 and #54. Bounded reuse of original ordered placement arrays for local standalone games, never HISM readback. Active and retired transform payloads share 1536 KiB. Up to 48 retired keys for 6.5 real seconds. The map, expiry list, ordinary component and renderer allocations are separate. World rebuild and authoring inputs invalidate results. No extra visible tiles, draw-distance change, collision, networking or save changes. Use -MeadowStock or 089 to revert.

The original 090-Proof receipt failed due to two sequence counters. Share one across callback types. Core's editor-only integration reader now cross-checks engine log frame numbers and records extra editor frames without moving any game ticks. The optimization reader still requires exact frame cadence. 090-Clock and 090-Match passed all 1440 ticks and 108 populated returns (8532 ordered transforms), plus two bare returns. Match reused 82 patches, 6966 plants. Peak payload 1382400 bytes and map allocation 4432. 090-Stock measured the baseline before introducing the cache.

UE 5.9 Development Editor, Windward 1166 v7, 68ec903. Each run used DiscoveryKeys, TurnSurvey, TurnLens, TurnTrack, TurnWork and deterministic 60 Hz. Proof adds TurnProof. A used MeadowStock, B MeadowReuse. All saw 160 populated arrivals. Core windows only, another editor was open. These are instrumented game-thread observations, no FPS or GPU qualification.

| Run | Reused | Placement total ms | Update total ms | Update p95 ms | Updates over 1.5 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 090-A1 | 0 | 47.97 | 83.47 | 1.536 | 16 |
| 090-B1 | 74 | 22.96 | 57.26 | 1.193 | 4 |
| 090-B2 | 82 | 20.11 | 51.30 | .997 | 2 |
| 090-A2 | 0 | 44.27 | 76.15 | 1.497 | 12 |

090-Windward tested default-on with no cache flag. See 05771–05784. Same 328804 probes and exact foam trajectories as 089. The ford route had zero cache hits. No claim of visual parity through all turns or on every profile. CampaignTests passed 482 current and 157 historical tests. The new historical group pins original uninstrumented grass proposal tests to #54. Added an isolated in-memory SurveyScatterOff control, not used in this run. Follow up with combined packaged validation and longer pressure tests.

## 090 published and 091 integration

090 dd995fc published and verified in slot 90. Verified latest, stage, published and verified SHA. F090 and O090 keep the change. 090-Return was rejected because BugItGo leaves ghost on. 090-Walk restored walking but was too short for reuse. PackagedReturn.ps1 under a Core lease, slot 90 run Sprint, then passed stock and normal with separate private profiles. The 30 Hz sprint uses a scripted 180° pose correction plus immediate Walk. All 268 floor samples match, two patches with 212 plants were reused starting at frame 123. Eight pairs from frames 116–220 show similar cover without an obvious new gap. This is sampled visual review, not pixel equality. See D:/UnwrittenLands/Tests/090-Sprint-{Stock,Normal} and corresponding Evidence logs.

091 f000cb0 compiled in UE 5.9. Extends the solo return window to 11 wall seconds after replaying the observed B1, B2 and Match traces. Same first eviction limits of 48 retired keys and 1536 KiB total placement payload. 091-Long TurnProof and TurnReceipt passed with 108 actual hits over 108 populated returns, 8532 bitwise identical ordered transforms and 2 bare returns. Peak payload 1382400, peak retired 44. Proof mode excluded from timing comparisons. Use -MeadowStock to disable or restore the 090 duration in MeadowResidency.h. No change to multiplayer, draw range or profiles.

Integrated Free Gaze #52 and #55 at c22b2b3. Retained both landing and inspection checks. 35 Python checks passed. Combined 091-Full and 091-Trail each passed 720 Windward samples. FeelReport used the Free Gaze archived Landing1, Still3, Default1 and Rigid1 references. Zero measured movement or control divergence, −2.34° landing at full, 33.53 cm sprint setback, 14.10 cm residual after braking. 091-Orbit passed 175° V and Field Camera entry at 90° and 36° plus diagonal input. Existing activation and -StockCamera fallback retained. Pine occlusion, two-process shutdown and combined packaged checks remain open. Preserve 090 as rollback.

## 091 published

091 07c51ed2ad731224d289c5ffa3e125071081e801 published. Latest, slot, verified and published records match. 088 through 091 retained. Both camera paths active in the default packaged smoke. F091 and O091 keep, with visibility through low boughs still open. No change to saved identities or player settings.

* 091-Sprint, private packaged 30 Hz turn via Tools/Performance/Perception/PackagedReturn.ps1. 268 identical floor samples across normal and -MeadowStock on 090 and 091. Normal 091 recorded 2 hits for 212 plants. Eight screenshot pairs show similar grass and shadows. Pine boughs cross the edge of both views. This short route checks real use and visual continuity, not the extended lifetime or frame rate.
* 091-CoreEye, private packaged runs via Tools/FreeGaze/PackagedEye.ps1. Default and saved profiles passed both remapped perspective changes with a 90 degree default eye and a 65 degree saved eye. Both returned to 90 degrees in third person. No physical device or internet qualification.
* Next editor measurement f6a6c34. 483 current and 157 historical campaign tests passed and Win64 Development Editor compiled. TurnProof separately accounts for candidate, habitat, fitting and seating work on uncached tiles. Its observations include timer overhead, launch warmup and the release interval. It adds no packaged timers.

092-Cold is an editor measurement only. UE 5.9, f6a6c34, same solo sprint with -TurnProof -MeadowReuse. Closed lease and TurnReceipt passed. 104 uncached tiles, 19971 candidates, 14451 habitat evaluations, 7952 fitting calls and 7464 seated transforms. Fitting including recursive refits took 2.383 ms, seating 19.711 ms and all other placement 11.076 ms. Of the seating total, 16.273 ms came from just 27 tiles above 300 microseconds each. Investigate repeated creek-bed node lookup near (-4,-2), (4,-3), (1,-2) and (3,-1). Preserve exact root hull crossings and bank safety. Do not infer FPS from proof mode. The separate 108 populated returns still reused all 8532 ordered transforms exactly. See Local/092-Cold.json and D:/UnwrittenLands/Evidence/092-Cold.log. No new packaged version for these editor-only measurements.

## 092 · O11 riverbank grass placement

c633a31 compiled in UE 5.9. A 16 × 16 direct-mapped table of borrowed creek nodes lives on the stack during a single solo tile placement. Hits require the full signed key, including known holes. A collision always looks up the actual node. No new residency, pooling, world, simulation, profile or save change. Disable with -MeadowStock or retain 091. 092-Bed with -MeadowReuse -TurnProof passed 107860 comparisons of hit state and, when present, exact height bits against BedAt. All 108 populated returns reused 8532 bit-identical transforms. Proof excluded from timing.

Matched Windward, v7 1166, 1440 ticks, 240 updates per run. Private editor -TurnSurvey -TurnLens -TurnTrack -TurnWork. Both arms suppress whole-patch reuse. A adds -MeadowStock. Another editor was open. 164 measured additions, including 54 first visits after warmup and two bare returns. Same key and population multisets. Pooled p95 1.586 → 1.513 ms and 39 → 26 updates above 1.5 ms across 480 updates per arm. A1 and B1 p95 were nearly equal. These are CPU grass measurements, no end-to-end FPS claim.

| Run | First visits ms | Placement ms | Update ms | Updates over 1.5 ms |
| --- | ---: | ---: | ---: | ---: |
| 092-A1 | 13.868 | 49.343 | 88.317 | 18 |
| 092-B1 | 14.188 | 45.542 | 83.104 | 17 |
| 092-B2 | 12.098 | 42.786 | 80.072 | 9 |
| 092-A2 | 14.650 | 51.803 | 90.099 | 21 |

092-Ford UE5.9 PIE default, CreekReview with FootSurvey, RootAudit and FoamReview passed. 131 root records with zero residual at five decimal places. See 05785–05798 paired with 05771–05784. No evident new gap in sampled banks, no claim of a fix for green near-boot reflection. Compare normal and -MeadowStock in the package.

## 092 published

Verified and published bb1d6b021dc0c384053c4c34af210358b28787b3 in slot 92. Latest and both receipts agree. Slots 089–092. Both cameras active in default smoke. F092 and O092 keep. The two additional 20 Hz private packaged routes use scripted positions and camera jumps, with -RootAudit and -StoneAudit. Not a wall-clock performance qualification.

* 092-Glance with -Bank. First-person comparison on tile (−3,−5), HISM seed 780200064. The seed disappears while turned away and returns in both arms. Same 165 floor samples. Stock fitted the target twice and default once. First fit 305.8 and 291.8 µs respectively.
* 092-Bank, recreated by -Bank -BankPressure. The original short-turn assertion of a hit failed on this larger jump. Both arms fitted the target twice. Default reached 48 retired keys and fell back to fresh placement. Same 136 floor samples. First fit 366.1 and 402.1 µs respectively. Both saved logs passed the separate fallback checks. No single-fit speed claim.
* In both comparisons the initial correction was 29.474 cm. 153 clumps, 15 seated and 7 narrowed. Zero residual at reported precision. The stock and normal samples show consistent grass coverage at eye height. No claim of continuous visibility on every intervening frame. See D:/UnwrittenLands/Tests/092-{Glance,Bank}-{Stock,Normal} and matching evidence logs.

## 093 O11 sprint boundary

Runtime d58367b. Win64 Development Editor succeeded, campaign passed 520 current and 157 historical tests. Windward v7, same private 1440-tick route as 092. Match populated additions by key, visit and plant count against both 092 stock traces. Fourteen additions in seven pairs were six ticks late in both 092 bed-only trials. The sprint covers 76 cm per update and the settled check permits 100 cm. Solo reuse now remembers up to 16 missing centers in the outer metre. A crossing wakes the scan. Overflow forces a scan. No change to patch density, burst limit or stock mode.

093-Edge1 and Edge2 with -MeadowReuse each recovered all 14. Zero of 160 populated arrivals later than the later stock visit in either run. 145 scans of 240, 45.879 and 45.331 ms total update, one update above 1.5 ms in each. These runs include reuse unlike the 092 bed-only comparison. No isolated speedup or guarantee of visible continuity. 093-Check adds -TurnProof and passed 107860 bed comparisons and exact order, seed and transform bits on 108 returns covering 8532 plants. Disable via -MeadowStock or roll back to 092.

Separate Confluence optics probes kept 26194, 27971, 26899 and 23502 of 28830 marked boot-area pixels in Scatter, Specular, Transmit and Shadow respectively. The green artifact remains open. No global reflection or lighting reductions in normal play.

## 094 · Following the creek by ear

### WHAT YOU WILL NOTICE IN THE GAME

Start Windward in fair weather. Follow the sound of running water from the starting area using WASD and the mouse. Stop by the boulder, turn slowly and step into the current. Listen for a gentle burble near the channel and a second, rougher sound in faster water. Look down at the submerged boots with V. Their brown leather should show through more clearly. Follow the creek to sea and stand in the rising wash, then try R in solo play and compare tree cover with the open bank. The sounds use sampled flow, ground cover and wave motion. Individual leaves and individual breakers have no separate sources. No boat or new controls.

Editor PASS on 7526db24, UE 5.9 Win64, fixed 60 Hz 094-ListenB. The earlier Listen failed on mixer setup. Use -DeterministicAudio -ListenSurvey -Deterministic without benchmark for this route. Stereo master 12.99 s, no clipped samples, runnel 262/262 and riffle 254/262 polls playing. Peak gains .675 and .043 before Ambience. Riffle is subtle at this ford. Five Faces, subjective stereo localization and packaged parity remain open. Campaign passed 520 current plus 157 historical tests.

Compare 092-Ford and 094-ListenB, native 2048 × 1280, WaterEdges --lace. Of 28,830 pale green pixels across three fixed boot crops, 219 still cross the threshold. Diffuse tint reduced across the creek. Some highlights remain. The rock window darkens from 126.08 to 99.16 mean luma and hard adjacent steps increase from 235 to 557. This needs review in motion. Reflection model and lighting switches unchanged. Contact survey passed 3,574 wet intervals and 13,128/13,128 signed fleck directions. This does not establish watershed conservation. No change to geography, waymarks, bindings or player assets.

Published 2595697708aacde52b9610dcd184e2a9cda1009d. The request, slot receipt, verification, publication and launcher pointer agreed. Managed slots 091–094, previous good 093 at 3bee5ce. Editor and game builds passed, BuildCookRun 130.41 s. The separate unattended 094-Smoke used a blank private profile at 1280 × 720 with sound off. PASS island 84a44bd3, 66,049 vertices, Wren/Ridge/Welt, both cameras active, W from X 0 to 1,683.958 cm and clean exit. F094 and O094 recommended keeping this release. Follow up the rock edge, stereo direction at the bank and silent processing when ambient gain is zero. No standalone FPS or internet co-op claim.

094-WalkA used the published executable, private profile, fixed 24 Hz, default third person and the offline stereo renderer. S+A at frame 5, release S at 53 and A at 116. No repositioning. Final X −584.327, Y −1697.608, Z 968.995 cm. From 17.4 m to 0.97 m listener distance, runnel control gain .010 to .657 and riffle .000 to .040. Both voices remained active at rest. The game logged exit status 0 and completed shutdown. The Windows PowerShell 5.1 wrapper failed afterward on a negative MatchCollection index. Corrected at b45b9357. Offline replay of the log and frame checks passed with 199 floor samples and 96 frames. This is a recovered capture, not a green wrapper run. The four-second video is silent. The separate 094-ListenB WAV is the editor master. No owner profile and no matched 093 video in this result.

### PlayLoop01 · 093 and 094

One warm, uncapped, offscreen packaged traversal on each release, native 2560 × 1600 Epic, no sound. Separate from the pictures. Both exited 0 with identical movement and view samples according to the Optimization comparison. In each 1,100-row CSV, rows 45–1,099 inclusive cover the 1,055 active intervals after the initial W command. Use the observed higher rank for percentiles. Local receipts and logs are 093-PlayLoop01 and 094-PlayLoop01.

| Frame measure | 093 | 094 |
| --- | ---: | ---: |
| Frames / elapsed seconds | 34.00 | 35.23 |
| Median ms | 29.70 | 28.52 |
| P95 ms | 34.48 | 32.31 |
| P99 ms | 38.67 | 34.31 |
| Worst ms | 49.31 | 120.43 |
| Frames above 40 / 50 ms | 9 / 0 | 2 / 2 |
| Median game thread ms | 5.21 | 4.91 |
| Median render thread ms | 29.70 | 28.51 |
| Median GPU ms | 28.80 | 27.73 |

094 hit 50.64 ms at row 189 and 120.43 ms at row 201. The first mouse turn was issued at row 199. At row 200 the game thread took 120.56 ms with GPU time 25.56 ms. This identifies a moment for tracing, not a cause. No repeatability, cold-start, hardware-wide, VRAM, real-time sound or Five Faces performance conclusion. Preserve the full tail when repeating.

## 095 · Camera and stride candidate

### WHAT YOU WILL NOTICE IN THE GAME

On Windward's beach with the sun behind you, press V, look at your shadow and turn on the spot. The head and cloak should remain joined. Press C to hold the camera and turn slowly. The introductory strip should leave the grip visible. Right-click to raise it, focus with F, left-click once, right-click to lower and C to stow. Press V to return to third person. Hold Left Alt to look around without forcing the character to turn.

For the change in weight, walk downhill, hold Shift to run, then stop. Compare the four sliders in F10 → Settings → Camera → First person → Stride and balance. Settings → Audio → Surf & streams uses the saved water level for both the coast and the creek. No extra controls for seating or paired actions in this candidate. The shore sampling experiment is off by default.

Integrated source 797e69b8252db791597f0df0d444d7b3f321b9db combines #56 f347885b, #65 16cc823c, the intro correction and shared audio changes. PASS Win64 Development Editor 095-Stride, 520 current and 157 historical campaign checks, 37 gaze and seven equipment offline checks. 095-Spin in Windward PIE used scripted yaw sweeps, V and injected equipment edges. 120 samples each stowed, held and raised, zero peak yaw difference at reported precision, 0.00 cm peak wrist joint error, 1.21 cm index joint to shutter. 24 frames, independent 160 degree orbit and 203.1 cm return walk. A joint proxy does not measure skin intersections. The thumb overlaps the edge of the rear display at some angles. No new stationary stepping animation. Rollback 094.

PASS 095-PhotoWalk, fixed 60 Hz Windward PIE, no equipment edge overrides. Free look reached 71.05° with no change in facing, then returned to 0.016°. First person, walking, third person, C, RMB, F, LMB, RMB, C and forward travel passed through frame 767. One verified photograph, ScreenShot05907, 2048 × 1280. Returned to 90° after the 39.598° finder. No internet or paired certification. The mute recovery, individual sound trims, profile migration in the combined game and signed shore trial remain unqualified. Publication requires the independent package smoke.

Matched 093-WalkA and 094-WalkA are now both available. 199 identical floor samples, same 96 screenshot times. The bank bough obscures the walking view briefly in both. Both four-second clips are fixed-step and silent, not performance captures.

### 095 published · 18 December 2026

PASS Win64 Development 1d2b61d8556e839f1aaf5d87060765c15078163f. The request, slot, verification, publication and latest records matched. Windward digest 84a44bd3, 66,049 terrain vertices, Wren / Ridge / Welt. Offscreen, silent 1280 × 720 smoke travelled from X 0 to 1683.958 cm and exited normally. Ordinary Play also reported the same digest, outfit and both cameras ready. Neither observation certifies the complete packaged shutter or the sound mix. 094 is the immediate fallback.

Both 095 refinement reviews recommended keeping the changes. The right thumb can overlap the bezel. First-person cloak simulation and mesh updates still need matched CPU and shadow measurements. In the short 093 / 094 / 095 package checks, the intervals from Slate teardown to LogExit were 42.378 / 63.198 / 45.577 seconds. Late PSO wait messages alone do not establish the cause. These are teardown times, independent of gameplay FPS.

### Next ford test · candidate only

Local source b36dca51 contains Field Camera ca14d5a0, the 093 performance comparison tools c0de67d6, a request for Windows shader key metadata and the revised foam trail. The shader request does not install a pipeline cache. No new gameplay key, save format or authority change. Do not treat this as a released build.

Both preflight reviewers found an intermittent visibility problem in 16daba3a. At full stretch the last fragment needs 6.615 particle sizes while eight knots guaranteed only 5.88. The new test failed on the original ring. PASS after retaining ten knots and preserving the most recent samples on large accepted steps. At 24, 30, 60, 120 and 240 Hz the portable test covers three sizes and three fast currents. The separate 12 cm radius turn measured 0.07629 cm maximum position error and 2.064 degrees heading error. History storage for 48 double-precision test particles totals 16,128 bytes. This is an offline geometry fixture. It cannot measure the rendered effect or actual frame cost.

NOT RUN in Unreal on this revision. Compare the fixed Windward contact survey with and without `-StraightFoam`, using `-RibbonFilm -RibbonAudit` on both. Check the rock, idle boots, W → W+D → W and the 36-frame overhead turn. Require identical leader trajectories, water probe counts and camera samples, inspect the images and repeat the ordinary equipped walk before packaging. Rollback to 095 retains the prior trails and equipment.

## Windward 096 · Field actions and the ford · 18 December 2026

**WHAT YOU WILL NOTICE IN THE GAME**

Stop at arrival in third person. E opens Field actions on the default profile. Wave or sit on the gentle grade. Reopen the book to stand. Unavailable seats need room and dry supported ground. Use F10 → Field actions if a previous layout already uses E. Remap in Settings → Keybinds → Travel.

Use C, right-click, hold F, reframe and left-click. Once saved, Page Up with the guide visible opens the photo. The wheel moves between a two-to-one centre inspection and the overview. I marks edges and clipped channels. Backspace closes review. Lower and stow. The Journal now offers favorites, lens details and image-only PNG export. The loupe is centre-only.

At a fresh arrival keep the starting heading, hold S+A for two seconds then A for about 2.6 seconds. Pause and turn in the creek. Small patches now follow the current’s recent path around the boots. Wet footfalls use supported contact and moisture, with a distance fallback for unavailable poses. The brighter trails can still read as white streaks.

### Evidence

- PASS Win64 Development Editor on 438f4249, including #64 5b707a8f, #66 af351c96, #67 ca14d5a0 with 0792962c, #72 1ae02598 and the #69 performance tools. The first combined compile caught C4702 in the camera fallback. The constexpr else fixed it. Wayfinder’s WalkC passed 40 steps in the integrated editor game. First-try sitting, remapped actions, lens details and identical exported image pixels were observed. Paired consent and seating are separate local tests. The earlier paired run found a Slate layout warning and a lingering invitation.
- PASS matched 096-FordA and 096-FordB at 60 Hz on 438f4249. Control used -DistanceTreads -StraightFoam. Two distance cues were each five frames from a plant. All six new cues occurred on a plant frame. Each stereo recording covers the first crossing for 12.99 s with zero full-scale samples. Timing measures dispatch, excluding device latency. The 095-BankSound editor control also reversed stereo emphasis on turning, with left/right RMS 0.00801/0.02586 becoming 0.02527/0.00978. The separate ambient mute window reached zero.
- PASS 36 matched bend frames at 30 Hz, 817 tracked IDs and 328,804 water probes in 3,811 matching batches. Peak 652 of 768 vertices used. The highest sampled lateral displacement was 6.352 cm. A two-endpoint speed estimate missed a reversal by 107.94% at parcel 87. Replaying the actual substeps agreed within 0.00044 cm for that interval. This is a local presentation improvement. Full watershed accounting and GPU cost remain open.
- PASS 096-Reply build and 096-PhotoWalk on 1fe17d56 including #66 b8988086 and 6e762dab. The rerun captured one print at 2048 × 1280 (06022), lowered, stowed and returned to travel through frame 767. The 704 performance suite cases include historical fixtures and do not measure FPS. 093 weather diagnostics showed duplicated identical selections in a frame. The controller now ignores that repeat. Retest the packaged showcase. Shader key generation requests metadata only.
- Keep 095 at 1d2b61d8 as rollback. World identity and existing waymarks are unchanged. NOT RUN here for internet play, packaged two-player, combined frame pacing and full Five Faces qualification. See the separate publication receipt for Windows availability. The First Expedition tracks are independent follow-ups.

### 096 publication · PASS

Win64 Development **096** at `c01c0ded8f45d6b28a33f38c3672f4ea5f319974` is the verified Play target. The request, published and verified records and slot receipt agree. The four managed slots at handoff are 093–096. Retain 095 for rollback. The existing launcher resolves the verified latest pointer and preserves the player directory.

096-Smoke loaded Windward 84a44bd3, Wren / Ridge / Welt and both ordinary camera implementations, moved from X 0 to 1683.958 cm and exited cleanly. The island log measured 724.27 ms including 410.23 ms collision. This is one offscreen startup result with audio disabled. The combined editor film at 1fe17d56 recorded 236 sampled frames and one photograph. The isolated PairB run on b8988086 + 6e762dab cleared the Slate warning and expired the accepted prompt. Two local players saw all five paired interactions and all four seated pelvis measurements fell within 14.5000–14.5002 cm. At a metre the rear camera can obscure the other explorer. Internet and packaged multiplayer remain unverified.

The same-cook SM6 global and game shader keys were retained privately with digests. No new cache is enabled. Both 096 reviewers recommended keeping the slice. The fixed camera shows merged white trails beside the boots. Another trial will measure thinner trailing fragments without altering leader motion or the active budget. The photo listing can still stall on a large directory. Wayfinder is testing cancellable indexing separately.

The seven new Expedition assignments are active in isolated branches. Their fixtures, the proposed shared water adapters and a separate sprint posture are outside 096. No new interactive boat, map, wardrobe, wildlife, home, machine or landscape claim is made for this package.

## Windward 097 · Sprint and ford · 18 December 2026

### WHAT YOU WILL NOTICE IN THE GAME

Try V at Windward arrival. Face the gap between the firs, hold W then Left Shift, release both and repeat with Space before stopping. The first-person view leans forward and drops with speed, relaxes in flight and settles when braking. Running motion in F10 → Settings → Camera → First person → Stride and balance controls this extra lean. Set it to zero for the earlier posture.

From the original heading try S+A for two seconds then A alone for about 2.6 seconds and stop in the creek. Look down as the bubbles turn. The small overlapping fragments behind each leading patch now let more water show through. The Island actor exposes Boot Trail Opacity in Hydrology. Restore 1 for 096 opacity. Some highlights still merge.

### Evidence by stage

- First-person comparison on the isolated [Free Gaze route](returns/FreeGaze/Pace.md) with #71 at b42ef2df matched the player track in 720 samples. At full motion the running view was about 6 cm farther forward and 3.8 cm lower. The supplementary strip alignment failed for the sprint. Use the actual paired footage and view measurements for this comparison.
- PASS 097-Water on 48a1fc3c. PASS 097-Ford on c70e642f with the editor-only 0.8 trial. Six sets of four submerged columns read 0.12 m mean immersion and 0.51867 m/s mean horizontal speed. The dry bank displaced zero water. Both rejected stale worlds. These are water contacts, without a vessel.
- PASS bend film only. In 36 matched frames comparing 096-FordB to 097-Ford, the fixed near and far windows fell from 22,961 to 21,965 and 18,242 to 16,892 bright pixels. All 36 retained highlights. The count includes sunlight. The 17.0–19.2 s comparison matched 548 fleck observations, 133 ribbon records and 133 batch records. FAIL full-route exact trajectory comparison. At 5.0333–6.3833 seconds 114 boot observations differed by up to 0.011045 cm. No ambient trajectory differences. Six of six wet cues matched the plant frame. Both runs used 328,804 probes across 3,811 batches. No speedup claimed.
- The two bounded 9ad4c0a5 reviewers recommended retaining the 0.8 opacity and requiring the fitted wall retest. FAIL 097-Stop and 097-StopFull as evidence for #71. The first omitted the motion test gate and used the template. The second restored the body with a switch that disables Free Gaze. A stock near corner crossed the wall by 4.90 cm. The new check requires the ordinary island installer, actual Free Gaze modifier and full-motion acknowledgment.
- PASS 097-Fitted editor build at fed2d0dc. fe1420c7 adds only test scripts. The player’s geography, marks, settings and input layout are unchanged. The new [Confluence adapters](returns/Confluence/Expedition.md) do not enable boats, hydraulic construction or offshore scenery by themselves.
- PASS 097-StopIsland at fe1420c7 on a disposable solo PIE course. The real Windward arrival installed Wren, Ridge, Welt and Free Gaze. 37 ocean samples near the outlet reported non-reversing horizontal drift with a peak of 0.4395 m/s. On the test wall with full motion at 60 Hz, a 7.6 m/s approach held for 73 stopped frames. The jumping approach logged 55 airborne frames and 32 stopped frames. Minimum deprojected corner clearance across both was 11.289 cm. This covers a perpendicular flat wall. Both final refinement reviews recommended keeping these changes. Angled rock contact and personal comfort remain open.
- PASS both Genesis.Confluence tests, 097-WaterFinal, including the final readable reservoir revision. The combined particle velocity remains available. Surface drift at the coast is the outlet's horizontal contribution, and the oscillatory remainder includes wave runup. The extra readout keeps the existing water geometry. The standalone plume fixture had zero disconnected overlaps and zero offshore exposures after the existing bed and clearance corrections. These are fixture results only.
- Rollback to verified 096 for the previous camera and trail appearance. No slot, settings or waymark migration is required.

- PASS Windows Development 097 at fe1420c7bce6fea2de9b266e9548edc735d6f1fb. The request, slot receipt, verification, publication and Play pointer agree. Slots 094–097 remain. The ordinary offscreen smoke loaded Windward digest 84a44bd3 with Wren, Ridge, Welt, Free Gaze active and Field Camera ready, walked 16.84 m and exited normally.
- Cold smoke caveat. Unreal logged 300 pipeline creation hitches by frame 3. The first two floor queries were 6.901 s apart. From the final movement sample to exit took about 63 s with repeated D3D12 pipeline creation waits during shutdown. These are fixed-step diagnostic log intervals. They do not establish gameplay frame rate. Further investigation is with Optimization.
- PASS 096-SprintB and 097-SprintA with both development packages. Fresh private profiles, offscreen 1536 × 864, fixed 60 Hz, default settings, no camera override. Code 0 on both leases and game processes. Discard 096-SprintA after admission flagged the directly launched game as competing. The accepted pair ran through private wrappers. All 21 scheduled inputs and shots and 415 FindFloor positions matched to log precision. Final forward distance 22.968 m. Normal gameplay frame rate and internet play remain unqualified.
- Start at Windward facing the sea. Press V at CSV frame 65, release at 69. Hold W from 110, add Left Shift at 150, hold Space from 240 to 246, release Shift at 310 and W at 311. Frames 55, 100, 142, 169, 190, 210, 230, 255, 275, 299, 319, 350 and 385 form the local interactive comparison. At frame 210 four upper image windows shifted up by 10, 12, 11 and 11 pixels. At 100, 142, 350 and 385 all four measured zero. For each window compare luminance over rows [70,400), every second column of width 200 starting at x 150, 500, 930 and 1180. Minimize mean absolute error over vertical integer offsets from −30 through 30. This measures apparent motion in the rendered view, including foliage.
