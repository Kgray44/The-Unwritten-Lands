"""Private exact branch/twig source audit for ecology-compatible debris.
No conversion or asset writes. Native source object classes and their original
bounds determine whether small fallen artwork can be used without substitution.
"""
from pathlib import Path
import json,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name=='Wildwood-Lantern-Hollow'
base=root/'Content/Megaplant_Library/Tree_Norway_Spruce/Instances';rows=[]
for f in sorted(base.glob('*.uasset')):
    if 'Twig_' not in f.stem and 'Branch_' not in f.stem:continue
    p='/Game/'+f.relative_to(root/'Content').with_suffix('').as_posix();asset=u.load_asset(p);assert asset,p
    row={'package':p,'class':asset.get_class().get_name()}
    if isinstance(asset,(u.StaticMesh,u.SkeletalMesh)):
        bounds=asset.get_bounds();o=bounds.origin;e=bounds.box_extent
        row['dimensions_cm']=[2*e.x,2*e.y,2*e.z];row['origin_cm']=[o.x,o.y,o.z]
        if isinstance(asset,u.StaticMesh):row['materials']=[s.material_interface.get_path_name() for s in asset.get_editor_property('static_materials') if s.material_interface]
        else:row['materials']=[s.material_interface.get_path_name() for s in asset.get_editor_property('materials') if s.material_interface]
    rows.append(row)
(root/'Saved/LanternPrivate/native-twig-sources.json').write_text(json.dumps(rows,indent=2));u.log(f'LANTERN_TWIG_SOURCES packages={len(rows)} native_static={sum(r["class"]=="StaticMesh" for r in rows)} native_skeletal={sum(r["class"]=="SkeletalMesh" for r in rows)}')
