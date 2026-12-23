"""Repair editor-only source metadata and re-audit existing private stage.
Run in isolated UE5.9 editor commandlet with both Nanite Voxel/Assembly flags.
The derivation does not re-import unchanged source surface textures.
"""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name=='Wildwood-Lantern-Hollow'
for name in ['RuntimeMaterials.py','RuntimeMeshes.py','RuntimeHismMaterials.py','RuntimeGround.py','InspectPalette.py','InspectTreeContacts.py']:
    path=root/'Tools/Verdant/Lantern'/name
    exec(compile(path.read_text(encoding='utf-8-sig'),str(path),'exec'),{'__file__':str(path),'__name__':'__main__'})
