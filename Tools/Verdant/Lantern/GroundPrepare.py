"""Incremental native comparison-only ground preparation, one isolated UE slot.
Preserve the already-qualified source spruce, instancing material and scans.
"""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name=='Wildwood-Lantern-Hollow'
for name in ('RuntimeGround.py','InspectPalette.py','InspectTwigSources.py'):
    path=root/'Tools/Verdant/Lantern'/name
    exec(compile(path.read_text(encoding='utf-8-sig'),str(path),'exec'),{'__file__':str(path),'__name__':'__main__'})
