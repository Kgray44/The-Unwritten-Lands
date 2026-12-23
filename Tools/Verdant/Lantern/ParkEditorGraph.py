"""Park verified editor-only authoring graph outside the runtime stage.
Run only after the isolated UE editor commandlet has exited successfully.
The original C: reference is untouched; the private backup's hash is verified.
"""
from pathlib import Path
import argparse,hashlib,json,os
PVE='Content/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/PVE_Norway_Spruce_01.uasset'
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def park(root):
    root=root.resolve();assert root.drive.upper()=='D:' and root.name=='Wildwood-Lantern-Hollow'
    stage=root/'Saved/LanternPrivate';receipt=json.loads((stage/'receipt.json').read_text());audit=json.loads((stage/'runtime-meshes.json').read_text())
    assert not audit['graph_referencers'] and receipt['runtime_mesh_derivation']['retained_dynamic_wind']==4
    assert PVE not in {r['package'] for r in receipt['files']}
    item=next(r for r in receipt['excluded_editor_packages'] if r['package']==PVE)
    src=(root/PVE).resolve();dest=(stage/'EditorOnly'/Path(PVE).name).resolve()
    assert src.is_relative_to(root/'Content/Megaplant_Library') and dest.is_relative_to(stage/'EditorOnly')
    assert not src.is_symlink() and not dest.is_symlink()
    dest.parent.mkdir(parents=True,exist_ok=True)
    if src.exists():
        assert sha(src)==item['sha256'] and src.stat().st_size==item['bytes'] and not dest.exists(),src
        os.replace(src,dest)
    assert dest.is_file() and sha(dest)==item['sha256'] and dest.stat().st_size==item['bytes']
    print(f'Private editor-only authoring backup parked; verified {item["bytes"]} bytes, sha256 {item["sha256"]}')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('root',type=Path);a=p.parse_args();park(a.root)
