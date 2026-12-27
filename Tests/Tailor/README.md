# Willowbend cloth · TL01–02 and W01-07

The portable case calls the production Tailor, Identity, Embodiment, Wayfinder focus, Kestrel, Artisan and Quartermaster headers. The mill, body measurements, Kestrel clearance decisions, controller map, local grants, canonical pins and atomic owner callback are fixtures. No live profile, world save, UE renderer or network is involved.

## Reproduce

Use an x64 MSVC developer PowerShell at the repository root with an empty private scratch directory in $work. Keep assertions enabled. Start each invocation in a fresh process.

```powershell
cl.exe /nologo /EHsc /std:c++20 /permissive- /W4 /WX /O1 /I Source\UnwrittenLands Tests\Tailor\Mill.cpp "/Fo:$work\Mill.obj" "/Fe:$work\Mill.exe"
if ($LASTEXITCODE) { throw "compile" }
& "$work\Mill.exe" make "$work\trial.bin"
if ($LASTEXITCODE) { throw "make" }
& "$work\Mill.exe" return "$work\trial.bin"
if ($LASTEXITCODE) { throw "return" }
```

To also exercise the adjacent owners' code, add `/DTAILOR_NEIGHBORS /I <overlay> /I Source\UnwrittenLands\Tailor` to the compile. Under the overlay place only the following paths relative to `Source/UnwrittenLands`. Use the one base copy of Quartermaster and Homestead. These are separate local returns.

- Keystone at `d7f28cdb12934adff0ed8be6a377d6bf02a98808` supplies `Keystone/Definitions.h`.
- Hearth at `6e3ee5dc51f44deabab37e107e3c6088cd17c41b` supplies `Hearth/{Home,Corner,Arrangement,ArrangementRecord,Curtain}.h`.
- Fellowship at `7687e9d8c8bba66e5ee93680af28d0008bb6c85d` supplies `Fellowship/Visit.h`.

For this configuration, run make and return again with a fresh file, then run `guest` on that file. Also run `make-short` followed by `guest` on a separate file. The ordinary order should restore a 1,350 mm drop gathered to 64 cm at 50%. The second order should restore a 1,330 mm drop gathered to 87 cm at 25%. Both readers must reject the old placement after a window move. The 841-byte Hearth arrangement, owner fixture dimensions, product bindings, two tags, stacks and eleven history events all cross the process boundary. The test supplies the fixed recipe catalogue in both processes. Guest is an isolated host-side admission test using Fellowship. No socket, client process or in-game peer is implied.

`Native.cpp` is a separate syntax-only consumer of the Slate group using the production field ink and button signatures. In an approved UE 5.9 editor development compiler environment, use MSVC `/Zs /Y- /std:c++20` with Core's module definitions, generated headers and include paths. Do not reuse object output, shared PCH, diagnostic or dependency destinations. Syntax checking does not exercise input, gameplay, linking or rendering.

The reference roll from docs/Tailor is 1,500 × 4,000 mm at 300 g/m². Start with two individually receipted pieces of 2,400 and 1,600 mm. The first is a pocketed jacket. The second hangs weft-down, reverse face out, with a finished drop of 1,350 mm. The lined size trial uses a separate longer fixture. This is a rectangular strip layout with fixed grain and paired seams, without arbitrary contour nesting. Edges shorter than 100 mm go to cutting waste. Seams and the rod pocket stay in sewn area. The fixture models folded/sewn panels and dye solids only. There is no debit for thread or separate hardware. Dye uptake, stretch, thickness, absorption, body ease and fold response are illustrative estimates. The fixture canvas pin, stock codes, recipe codes and color lots are local test values. No catalogue ID or legacy alias was registered.

The harness case builds Kestrel's stock 5,760-vertex leather section at six opening fractions. It samples all four corners of nine sections on each shoulder and the inner face midpoint against the tunic. Across three sizes, a left or right raised seam catches the original webbing despite a clear back point. The higher route clears. The shoulder transform, raised seam and 4 cm guide change are fixtures. The test checks reversal, a missing route, a malformed mesh and a sweep veto. This samples the upper straps only. The owner still controls equipment, collision sweeps and flight.

## Owner connections for the ordinary route

1. In third-person solo Windward with the camera stowed, open F10 → Wardrobe → Clothing → Ridge tunic. Verify **Wayfinder opened SFitting**. Exclude BookRoute, IdentityReview and LegacyWardrobe. Issue #88 and the Windows 145 entry check concern the existing fitting only.
2. In Wayfinder's coat section, include `Tailor/Swatches.h` and append `FittingGroup` to the existing choices. Keep one TryOn, SwatchKeys and FClothView per inspection. Supply SFitting's Button and Text factories, Ink, a live re-quoted design and the actual presentation result. Keep the focus scope, Back, layout version and input owner. A focused compare shortcut uses ComparePressed with the controller's logical binding. Dispatch through Activate and FClothView::Inspect. Never call Identity Apply for a canceled preview. Release the overlay before discarding, switching context or handing off to worn clothing. Keep the stock wardrobe available without a bench.
3. Embodiment supplies the current shoulder frame, sleeves and measurements to PosedFit. Kestrel supplies swept clearance for both routes. For a worn ground rig use WornHarness from Tailor/NativeHarness.h on the same wearer and shoulder transform. SampleHarness accepts the corresponding owner-proposed mesh in that frame for a different route. Refresh samples at the decision, including confirmation. Never substitute a ground sample during pilot override. Use Dress only with the accepted owned item and current compatible outfit. Call FClothView::Refresh with the existing RainDye white response when exposure or NearView changes. The overlay dyes Russet on the moving Ridge proxy. Hem, pockets and lining are represented in the cut plan. Separate skinned variants and motion approval remain open.
4. On one explicit confirmation the authoritative bench resolves the approved Keystone mapping, exact local cloth and dye members, separate access, current outfit or permitted Hearth rod, support revision, fresh IDs and recipe. Recheck via Confirm. Commit both remaining stacks, product, loss amounts, histories, original quote, Label, equipment or arrangement binding atomically under the existing world owner. Reserve output capacity and recheck membership and revisions at that boundary. Never spend on a failed callback. Use RecoverCut with the authoritative product reference, original receipt and complete authorized input and byproduct history after travel. Query Offcut for stock geometry. A missing receipt, contradictory consumption or incomplete set of scraps needs owner recovery. Preserve unknown records outside this extension. An outfit alone conveys no ownership.
5. Use the second piece in the same world. Resolve the current room and mount through Hearth, then Hang, Hearth::CurtainSize, Arrange and Weave. Supply window-local motion and the current sheltered wind component once. Keep the shared blind separate. Check a moved support, denied and returning guest, draw, orientation, changed breeze and reduced motion. Reject stale panels using Hearth::Panel::Current on the current ledger and setting. Resolve Fellowship Observe independently of Fit on each guest projection.
6. Native verification needs the correct private tunic and material, owner wiring and a Core session. Test instant A/B, turn, crouch, sit, pack, wing, cancel, interruption, outfit restart, both perspectives after exit, high contrast, 720p/1600p, controller and remaps. Capture motion and latency separately. Then test real host and guest cold return. Technical fit, visual review and owner approval are separate results.
