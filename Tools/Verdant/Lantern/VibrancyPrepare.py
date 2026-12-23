"""One explicitly admitted private native author process, sequential receipts."""
from pathlib import Path
import os,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\Wildwood-Lantern-Hollow')
assert os.environ.get('UNWRITTEN_LANTERN_ECOLOGY_AUTHOR')=='1'
assert not (root.parent/'lantern-private-installed.json').exists()
# Each script begins by reading the current exact ledger. V3 updates only
# its two rows; grass appends its sole derivative; audit is read-only.
for name in ('RuntimeGroundVibrancy.py','RuntimeGrassOpaque.py','InspectVibrancyMaterials.py'):
    p=root/'Tools/Verdant/Lantern'/name
    u.log('LANTERN_VIBRANCY_STAGE start='+name)
    exec(compile(p.read_text(encoding='utf-8-sig'),str(p),'exec'),{'__file__':str(p),'__name__':'__main__'})
    u.log('LANTERN_VIBRANCY_STAGE complete='+name)
