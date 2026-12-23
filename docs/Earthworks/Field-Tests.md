# Earthworks · Delivery and field tests

[Project Earthworks](README.md) · [Terrain](Terrain.md) · [Material fixture](Materials.md#a-garden-cut) · [Project tracker](../PROJECTS.md)

**Design only. All tests below are NOT RUN.** Phase IDs describe scope. They do not promise a release order or require completion of unrelated systems. Start with a minimal real material transfer, persistence and authority in EW01. Later phases extend and stress them.

## Twelve phases

| Phase | Playable change | Evidence needed |
| --- | --- | --- |
| EW01 · Breaking Ground | Cut into a dry hillside, collect spoil and walk beneath the surface | [First proof](#breaking-ground) including a seam, original world control, usable supply and cold restart |
| EW02 · Earth and Stone | Read exposed strata and recover different supplies from one cut | Compare a riverbank, rock ridge and rooted forest. Reconcile each material separately, including a partial layer. |
| EW03 · Hand Tools | Dig, fracture, rake and hoe with distinct hand and tool contact | Demonstrate the four primary implements in both views. Exercise the rest of the [tool kit](Tools.md), cancellation, wrong-material feedback and accessible controls. |
| EW04 · The Landscaper | Freehand smooth, match a threshold, grade between stakes and blend the edges | Compare the same path by hand and guided. Measure deviation from grade, strokes, corrections, menus opened, material moved and damage outside the footprint. |
| EW05 · Beneath the Surface | Enlarge a cave, cut an arch, sink a shaft and join a tunnel to a lower room | Traverse above and below, verify support, lighting, occlusion, headroom, local water and safe return on each level. |
| EW06 · Moving Earth | Sort spoil, load a cart, tip and compact, use automatic local delivery and make supplies | Repeat the [400 kg fixture](Materials.md#a-garden-cut) with overflow and no spare pad. Trace an installed stone through stacking, craft, reload and recovery. |
| EW07 · Changing Waters | Dig a pond, lower an inlet and make a spillway | Check a dry control, high sill, wet breach, downstream response, finite volume, sediment and stored water across unload. |
| EW08 · The Surveyor | Mark out and grade a road with a drainage ditch | Reproduce the [86 m survey](Tools.md#example-survey-card), compare as-built cross sections with preview and resume a paused job after a neighbouring edit. |
| EW09 · Living Ground | Wear a trail, expose roots and watch recovery | Compare controlled and travelled routes, rain, ruts, seasons, drainage, tree support, habitat and abandoned versus maintained paths. |
| EW10 · Foundations | Support a cut with a retaining wall and reinforce a tunnel | Compare supported and unsupported banks, protected homes, occupied areas, buried lines, saturated soil and safe refusal or permitted failure. |
| EW11 · Heavy Industry | Assemble and operate an earthmover and supply line | Test reach, drive limits, a full hopper, tipping, recovery, a stopped conveyor and power loss. Compare a hand cut with an equivalent machine cut. |
| EW12 · A Shared Landscape | Work together across regional boundaries and return to a mature world | Two players at different depths, remote machines, contention, interrupted saves, late join, migration, long-duration growth, measured cost and a packaged return. |

## Breaking Ground

**First question** — can removing rock change a real route, create usable stock and leave the original world safe? Start with a disposable copy, a dry rock shoulder spanning a region boundary, a nearby supply pad and a marked control patch. Use ordinary character movement, one simple tool action and one real receiving inventory or pile. A standalone calculation with no world contact is a useful preliminary test.

1. Record recipe, producer, terrain revision, material, starting stock, original roof profile, contact samples and the unmodified route. Photograph the same approach in both views. Keep the original save untouched.
2. Preview a shallow cut and cancel. Compare the bank, stock and revisions. Then accept a stroke, see an actual recess, collect the removed material and place a measured share as a small approach step. Walk onto it.
3. Cut sideways through the shoulder under a surviving cap. Cross the seam inside the opening, walk back over it, aim at both faces and verify floor, ceiling, old collider removal and no daylight cracks. A surface trench alone fails this check.
4. Retry the accepted command, then try a full destination, a stale revision and a protected patch. No extra supplies or hidden changes. Undo an independent stroke. Try undoing the used supply after a dependent build. Expect a conflict and an available repair path.
5. Leave until the region unloads. Return, save, close the process and reopen. Inspect the passage and step from both directions, stock and ancestry, protected patch and control samples. Verify the original world still opens separately.
6. Repeat on a different seed and across a different orientation. Capture what the candidate cannot represent. If a native inventory, network or persistent path is missing, name the substitute and leave that portion unverified.

Carry the same trace through the [backend comparison](Terrain.md#decide-by-experiment). Keep a dry route independent of full hydrology, machinery and final art. Promote only what the evidence actually demonstrates.

## The Garden by the Stream

This is the first **integrated** outing. Use a naturally situated clearing beside a flowing stream with a gentle slope, mature trees, dense understory, exposed rock, loose boulders and an accessible bank. Match Lantern Hollow quality at walking height. Bring a shovel, pickaxe, rake, hoe and surveying stakes. Supply a level, suitable building pieces and a place to receive spoil. Let the player choose the layout.

| Stop | Player action | What must be observable |
| --- | --- | --- |
| 1 | Photograph the original view and clear a cabin site | Selected vegetation and litter change. Surrounding grove remains recognizable. |
| 2 | Stake and flatten the pad | Footing is usable. Fertile earth sits separately from ordinary fill. |
| 3 | Excavate a shallow pond | A dry basin gains capacity. Clay and other supplies reach real destinations. |
| 4 | Dig an inlet, leaving a final lip | Water stays out while the lip remains above stream level. |
| 5 | Lower the lip and watch | Water enters from the stream, the downstream share changes and the new shoreline agrees with contact. |
| 6 | Rake a curving path and spread local gravel | Smooth walking grade, feathered edges, accounted material and no surprise flattening nearby. |
| 7 | Hoe the saved topsoil into beds and plant the bank | Plants use the placed substrate and the original stock decreases. |
| 8 | Pick a storage cave into the outcrop | Enter in first and third person. Stand on the roof. Use a recovered stone in the next step. |
| 9 | Build a retaining wall | Support changes, the stone is traceable and no duplicate remains on the pile. |
| 10 | Travel away and return | Streamed surfaces, supplies, cave and vegetation agree. Any elapsed changes have a cause. |
| 11 | Save inside the cave, exit fully and continue | Return to the right floor, with safe recovery only if the position became invalid. |
| 12 | Walk the entire loop and retake the photograph | Compare the bank, plantings, wall, water, stock, support and original control patch. Inspect the stone's history. |

Repeat in a flowering grove with a bridge and island. Try the same garden without opening precision settings. Ask a new player to make a path and correct a mistake without coaching. Record where they hesitate, how long useful work took, unnecessary inventory visits and whether the tool did what they expected.

## Tests that can disprove a good-looking demo

| Case | Expected invariant |
| --- | --- |
| Two players target the same last block with different command IDs | Only the still-valid cut yields stock. Both see the same void and remaining material. |
| A late joiner loads the roof first while a cart moves below | Wait for the correct contact revision. No wrong-floor spawn or lost load. |
| A cart leaves, rights change or another player steps into the stroke | Stop or re-preview before an unsafe commit. Preserve prior accepted sections. |
| Crash before commit, after commit and during snapshot compaction | Recover one complete state. Never combine a restored bank with a paid-out cart. |
| Old recipe, truncated change tail or unsupported material version | Protect the last valid world. Explain the failure. No silent new terrain. |
| Many tiny remove, smooth, compact and replace cycles | Report per-material residuals and rounding. No increase in stock from repeated actions. |
| Breach near a protected home, sealed cellar under water and diverted stream off camera | Respect indirect permissions, prevent leakage through solid rock and conserve accepted water transfers. |
| Rebuild or simplify a region under different visual quality settings | Identical stocks, rights, water, contact, supports and dig history. No new yield from rebuilding. |
| High-speed approach, rapid turn, distant companion and a large excavation | No exposed old surface, collision gap or whole-world rebuild. Record any delayed sections. |
| Long-lived world with thousands of edits and repeated visits | Report save growth, compaction, restore cost, provenance retention and bounded active work. No unexplained reset. |

## Evidence to return

Use [playable progress](../34-TANGIBLE-PLAYABLE-PROGRESS.md) and the [integration record](../43-EXPANSION-INTEGRATION.md). Record revision, engine and build, entry route, controls, world identity, fixtures, settings, camera path, device, resolution, frame cap, number of players and test duration. Separate portable logic, editor, standalone, package, network and human acceptance. Report PASS, FAIL, NOT RUN or OWNER ACCEPTED LIMITATION with specific evidence for each claim.

Compare the untouched route, single strokes, sustained grading, the largest supported change and the return after unloading. Measure input to visible response and safe contact, frame time median, p95, p99 and worst hitch, game/render/GPU costs, collision rebuilds, memory peak, changed region count, bytes saved and replicated, cold restore time, corrections and residuals. Declare operating budgets and tolerances before comparing candidates. Do not call an average frame rate a hitch test.

Show time-ordered in-game views before, during and after in sun, shade, rain, underground and from a distance. Check the same patch at normal speed and during rapid turns. Include measured cross sections, material receipts, water balances and both players' observations. A still image cannot establish usable collision, conservation or co-op. Update only the [project row](../PROJECTS.md) supported by the returned evidence.
