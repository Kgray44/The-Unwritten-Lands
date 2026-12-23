"""After verified V3 only, continue native grass and tree audit without rewriting V3."""
from pathlib import Path
import os,json,hashlib,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r'D:\UnwrittenLands\Wildwood-Lantern-Hollow')
assert os.environ.get('UNWRITTEN_LANTERN_ECOLOGY_AUTHOR')=='1'
assert not (root.parent/'lantern-private-installed.json').exists()
rp=root/'Saved/LanternPrivate/receipt.json'
receipt=json.loads(rp.read_text());assert hashlib.sha256(rp.read_bytes()).hexdigest()==os.environ['UNWRITTEN_LANTERN_PRIOR_RECEIPT']
assert receipt['runtime_ground_derivation']['ecology_policy']=='habitat_litter_scan_composite_v3'
for name in ('RuntimeGrassOpaque.py','InspectVibrancyMaterials.py'):
    p=root/'Tools/Verdant/Lantern'/name
    u.log('LANTERN_VIBRANCY_STAGE start='+name)
    try:
        exec(compile(p.read_text(encoding='utf-8-sig'),str(p),'exec'),{'__file__':str(p),'__name__':'__main__'})
        u.log('LANTERN_VIBRANCY_STAGE complete='+name)
    except Exception as exc:
        # Grass can fail safely at preflight; still audit tree source in same session.
        if name!='RuntimeGrassOpaque.py':raise
        u.log_error('LANTERN_GRASS_OPAQUE_REJECTED '+str(exc))
