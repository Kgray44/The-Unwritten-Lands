# The Living Wilds · Windward field test

The isolated wildlife branch follows [the Wilds brief](../../39-LIVING-WILDS.md) and [shared ownership](../../43-EXPANSION-INTEGRATION.md). Core owns integration, settings, saves and publication. No map changes. The source base is the 096 implementation at `c01c0ded`. Main through `83e8d66c` adds the later water and camera work, including the 097 candidate. The scope here contains no shared edits. Use Core’s current implementation when integrating.

## WHAT YOU WILL NOTICE IN THE GAME

**Activation pending Core integration.** This is an opt-in trial. The stock 096 launcher has no wildlife. In an editor built with this branch, use `-LivingWilds` on the Windward host. Other maps keep their own populations. Omit the switch to disable the trial. Use `-FaceControls` for the weather comparison in a private session.

Walk down the open path from the clearing with W. Watch the meadow edges and listen toward the nearest firs. Use the mouse to turn, V to change perspective and Shift to run. On a fresh Windward start, follow the water to the left and look through the surface in a slow straight reach. Approach a school, turn away and step back at least four metres. Give the fish five seconds to settle. Continue downstream to open water and look above the horizon. Press O for an optional local photograph. Nothing needs to be hunted, collected or unlocked.

In the weather trial, choose 1 for morning, 3 for passing rain, 4 for tempest and 5 for moonlight. Look for pale wing undersides on the gliding turns, shorter woodland flights from boulders, copper wings in dry grass, fish holding into the current and scattered green flashes along the bank at night. The formation, habitat and weather change what is visible. This paragraph describes the intended test.

## Shared contracts

- One replicated host census checks ready island, WorldId, recipe, authored revision and terrain digest. Habitat v1 uses world-local sites at decimetre precision and species/member salts. Member IDs are scoped to the island GUID. No persisted instance indices. Alarm edges use server time and the current value of an interrupted ramp. The host samples every player's pawn at 10 Hz even without a view.
- The host selects sites from actual dry supports, seeded HabitatAt vegetation estimates, HISM spruce and boulder queries, and Confluence channel samples. Proximity to grass and shelter estimates food availability. No independent season, temperature, rainfall or pressure solver. Stream direction uses the local XY estimate, including reversals. No flux extraction. A dry sample never becomes a fish habitat.
- The census bounds 3 gull formations, 7 thrush perches, 7 copper patches, 6 lantern patches, 7 trout schools and 3 rabbit escape lanes. A group stays resident once presented. Animation resumes from the common clock and current alarm, with a distance fade around the outer range. Audio uses actual speaker distance, server-timed calls and island ambience. Detailed poses have no player-blocking collision.
- `UWildlifeWorld::Subjects()` is a game-thread view of current presentation centers for optical focus. Treat points as candidates only. Check frustum and visibility before use. `Observe(Eye,Direction,Out)` returns one current line-of-sight candidate. Revalidate world and ID on selection. No automatic journal writes or photo indexing. Wayfinder, Journey and Field Camera own those user actions.
- `ALivingWilds::ReadRegions` reports bounded authority groups. It supplies no future contact guarantee. `WildRelevance.h` optionally maps these facts into the Optimization expansion pilot. Coarse proxy presence does not certify visible pixels. No live adaptive-quality switch or change to authority, replication or collision depends on a camera.
- The recipe reproduces sites and identity on the same world. Alarm and session clock reset on restart. No Waymark schema change. Quieter animals do not become a second set of local animals. Future durable changes, migrations, population growth and food webs need Core's region-delta path.

## Reproduction and rollback

Use UE 5.9.0 CL 61469031, VS 2022 MSVC 14.44 and SDK 26100, the project LFS content and the repository's standard local template setup. Local fitted outfit files are optional for wildlife and remain private. Use the primary UnrealLease wildlife role for each heavy phase. Capture only in a private user directory or the isolated worktree with disposable test settings. Respect the owner and other callers before starting any phase.

1. Build the Win64 Development Editor target for this branch. The ordinary build consumes the native assets directly.
2. Run `Tests/Wildlife/Route.py` through the editor py command with the Windward map, `-unattended -RenderOffscreen -WildsAudit -WildsRoute -LivingWilds -WaymarkTest -FaceControls -Deterministic -fps=24 -DeterministicAudio -NoIni`. Add `-WildsFilm` for consecutive frames. The script moves with W, then places inspection cameras, moves the test pawn and shortens weather transitions to two seconds in memory. It never saves a map. Use `-WildsPair -MULTIHOME=127.0.0.1` separately to compare two local PIE worlds.
3. Check the log using `python Tests/Wildlife/Review.py <log>`. For solo, run `python Tests/Wildlife/Frames.py <log>` to associate unmodified PNGs under Saved/Screenshots with their frame times. Review the stereo mix under Saved/BouncedWavFiles. If needed run `python Tools/Wildlife/Calls.py` to recreate the original mono references. The optional NumPy check `python Tests/Wildlife/Calls.py <mix.wav>` compares forward and reversed chirps in each channel, allowing the live pitch variation. Listen separately. The mix includes sea, wind, water and footsteps.
4. Standalone MSVC C++20 checks under `Tests/Wildlife` include Ecology for identity, recovery, habitat and gait phases, Channel for repeated v7 fitted streams, and Lens for the optional detached Optimization provider. For Lens expose the provider's Source/UnwrittenLands on the include path. These checks do not run an Unreal renderer.
5. Disable host activation to roll back. Remove the scoped Wildlife source, tests, tools and assets together to back out the branch. No player profiles, maps, input, water materials or save data need conversion.

## Independent checks

- **PASS** Development Editor compilation and link at `6d089fd9` after renaming an argument that collided with a Windows macro. No changes to the shared engine, targets or camera. The later detached limb header is outside the game translation units.
- **PASS** MSVC fixtures. Ecology exercised 315 identity samples, interrupted alarms, habitat and dormant replay. Channel repeated eight v7 fits and found 524 candidate reaches before spacing. These fits do not test the final channel collision. Lens checked a detached provider with the Optimization branch and has no runtime control.
- **PASS** Gaits replayed 1,000 uneven-support steps over five species, with isolated sound, approach, shelter, ledge, climb and swim cases. Limbs checked 1,600 fixed-length limb poses after correcting a folded hind-paw placement. These are feasibility checks. Only the rabbit uses a live mammal animation, with a simpler hop and forage model. Squirrel, raccoon, deer, horse and riding have no player-facing representation.

## Asset provenance

Original project work, 18 December 2026. WildShapes defines the procedural surfaces and articulation. Native material and sound authoring lives under Tools/Wildlife. Calls.py synthesizes two short mono PCM sources into the ignored Local folder. Author.py uses Unreal's material graph, SoundFactory and Data Asset factory. Use `-AuthorWilds -unattended -RenderOffscreen -AllowCommandletRendering` with the Python commandlet under the shared lease only when authoring new assets. Existing assets are protected. Keep the project owner's distribution terms. No third-party animal source, field recording, copied animation or extra plug-in is required.
