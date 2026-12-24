# Actual failed FBX author: preserve source model transforms

First isolated native author log recorded all six nettle mesh names but
reported every polygon as degenerate. Provider FBX binary header readback
now decisively explains the failure: UnitScaleFactor and
OriginalUnitScaleFactor are both 1 cm, but raw tall nettle control point
coordinates are around 0.21 and actual FBX Model Lcl Scaling is 100 on
all axes, Lcl Rotation -90 degrees. The previous import set
transform_vertex_to_absolute false, dropping these model transforms. All
31 independently parsed FBX mesh nodes specify authored scale 100
(within 0.001), not an arbitrary correction. Import scale remains one
and convert scene units remains true. Bake the actual provider model
transforms exactly once; keep native topology without auto degenerate
stripping and continue native strict source triangle and size checks.

Actual provider formats differ: Dead Tree Trunk 02 FBX includes four
authored LOD sources, and Shrub 04 FBX separates four tiny shrubs whose
triangles sum to the grouped glTF source. Their real separate FBX
dimensions/triangle counts are preserved. Native source admission
expects 31 imported meshes and 28 prospective LOD0 pieces; the three
alternate log LODs remain catalogue-only until a separately qualified
native LOD chain. Common variants must agree with the independently
validated actual glTF triangles and source dimensions, including
Shrub 02's author rotations. No mesh generated or geometry edited.

The prior author log also explicitly warned that StaticMeshEditorSubsystem
was unavailable under run=pythonscript commandlet. Author and fresh verify
must start the full private editor with ExecutePythonScript and offscreen
rendering, no ordinary gameplay or package. No native success asserted
before actual fresh readback of every asset and subsequent rendered
contact/wind qualification.
