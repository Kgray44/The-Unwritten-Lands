# Photographic terrain relief: actual EC8376 artifact and UV rebase candidate

Actual native material-only vs relief pair terminal receipt SHA256
58bf3595de1ccadf4185d443de420b99b90ce56707efdff40d6009dac00c1650.
The independent optical review is HOLD: Forest and Bank close pictures nearly
identical; Offtrail Ground trial contains obviously broken rectangular colored
terrain stripes directly left of the foreground tree, absent control. No release.
Actual 90 unique patches, 126 registered and retired, 5 rejected; 190409
physical native vertex seats, maximum seat residual .000242 cm.
Wide coherent resident envelope Forest 19.804 m2, Bank 20.402 m2,
Offtrail 9.009 m2, ForestReturn 19.804 m2, Raised/Slope 0.
This is genuinely submitted native area, not visible-pixel coverage.
Wide owner camera drift max .000258 cm, rotation/FOV zero; close camera
position only; capture-readiness ledger is not raster visibility.
Native actual successful patch build median 9.6135ms, p95 13.4645ms,
max 17.679ms. No claim optically accepted or causal performance improvement.

## Specific likely renderer cause and numerical reproduction

Installed UE5.9 ProceduralMeshComponent.cpp ConvertProcMeshToDynMeshVertex
uses FVector2f for UV0/UV1, then line 135 invokes
FStaticMeshVertexBuffers::InitFromDynamicVertex. StaticMesh.cpp 1731-1739
initializes static mesh UV buffer without enabling full precision;
StaticMeshVertexBuffer.cpp 62-70 defaults bUseFullPrecisionUVs=false.
CPU procedural buffer exact readback therefore did not prove GPU UV precision.
Original coarse terrain increments have enough representable coordinates;
dense 3cm tessellation uses world UV0 steps .015. At actual Offtrail patch
centers x=-175..-189m UV0 is about -88..-94, binary16 spacing .0625.
Actual 41-sample patch lattice yields only 10-11 unique x UVs, 30-31 adjacent
duplicate pairs, absolute UV error up to .0311 (6.22cm physical equivalent).
Y likewise only 20-21 unique samples. Native ordinary and overlay both
convert linear vertex color with bSRGBConversion=false per installed header;
no mismatch there. No arbitrary color adjustment or global material change.

## Narrow proposed rebase

Patch center local meters / 2 is the exact original world UV0 origin.
The same original scanned DuffBeds PBR graph now receives UV0 reconstructed
from patch-relative procedural UV0 (within +/-.300001) plus MID uniform
ReliefUVOrigin.RG. No AbsoluteWorldPosition substitute: the original domain
is the island's actual local XY even if transformed, and all mixed texture
scales/habitat hashes must receive the exact original coordinates. Rebased
binary16 roundtrip maximum tested .0001172 UV (0.0234cm physical). Actual
native code bounds max reconstructed error .00015 UV and reads uniform
back; original UV1 remains untouched and unused by this PBR graph.
One new private derivative master only, author via exact duplicate of prior
verified Duff master. Byte-identical HLSL, same 23 original non-UV custom
connections, texture asset pointers for all15 original textures, same four
scalar values and all output wiring. No WPO/PDO/emissive, tint, geometry,
physical terrain, collision, save or gameplay change. Original master/MI
private hashes preserved. Runtime trial fails closed without exact new
StudioPhotographicReliefUVRebase flag and actual derivative material,
which is never used by ordinary terrain. No assets or sidecar written here.

Six Python source and numerical/parser tests PASS. Native duplicate author,
fresh reopen, actual runtime rebuild and matched optical acceptance NOT_RUN.
The actual failed optical comparison remains immutable.
