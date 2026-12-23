"""One isolated editor commandlet: import derived scanned texture and verify actual assets."""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
for name in ['ImportORH.py','RuntimeMaterials.py','RuntimeMeshes.py','InspectPalette.py','InspectTreeContacts.py']:
    path=root/'Tools/Verdant/Lantern'/name
    exec(compile(path.read_text(encoding='utf-8-sig'),str(path),'exec'),{'__file__':str(path),'__name__':'__main__'})
