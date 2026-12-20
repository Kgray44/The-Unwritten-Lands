# Original rabbit and pine squirrel pose check

Use `python -B Tests/Wildlife/TestOriginalReview.py` in the project containing
the unchanged 147 review files under `Local/Fauna`. The optional last argument
is a read-only path to that folder. No export, download or import takes place.
Both exact files passed offline. The 27-joint rabbit has 100 poses across four
clips. The 43-joint squirrel has 485 across five. A twist with all joint origins
unchanged, a displaced origin, combined bind and pose error, scaled bone,
duplicate, impostor and missing clip were rejected by the respective controls.

## Core editor check

Under an admitted 5.9 private editor use the existing Wildlife study area.
Run from the project root or resolve the path with unreal.Paths.project_dir().

```python
import runpy, unreal
from pathlib import Path
project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
check = runpy.run_path(str(project / 'Tests/Wildlife/OriginalReview.py'))
# For previously loaded study objects, no import
check['review']('BrushRabbit', mesh, list_of_clips)
```

Use `'PineEscape'` for the five-stage squirrel. Pass only the corresponding
sequences. For first import only, launch with `-OriginalStudy147` under Core's
normal asset admission and call `objects = check['trial']('BrushRabbit')`
instead of review. Trial calls review itself. Repeat for PineEscape only when
admitted. It reuses the stag's isolated Interchange settings with an explicit
24 or 96 Hz grid, requires an empty destination and can create transient or
on-disk packages in the selected stage. No overwrite, explicit save, cleanup,
runtime data asset or assignment. Stop on an exception and inspect any partial
output. An occupied destination requires the loaded-object path.

Require both SOURCE and COMPRESSED WILD_STUDY records per animal, sampled at
all original keys, same skeleton and no retarget or root motion. The checker
compares motion relative to each native reference orientation, including leaf
joints, and accounts for reference-origin drift. With rigid bones and unchanged
weights and vertices it bounds the point error of the worst contributing bone
by origin error plus reach times the Frobenius norm of the rotation difference,
plus bind drift. The 1 mm bound is a screen at sampled poses. It does not
qualify a new imported skin, key interpolation, material, bark contact or
shelter admission. Native checks remain unrun. Inspect skin, colour, ear/tail
and foot contact in motion on the installed body before considering gameplay.
Keep the rabbit's existing fallback when the exact arch or lane lacks clearance.

Epic's [evaluation types](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AnimDataEvalType?application_version=5.7),
[pose options](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/AnimPoseEvaluationOptions?application_version=5.7)
and [transform](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/Transform?application_version=5.7)
describe the two evaluation paths and transform components. These references
are for 5.7. The installed 5.9 editor remains the test target.
