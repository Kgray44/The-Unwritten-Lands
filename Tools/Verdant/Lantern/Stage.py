"""Stage licensed reference art into a private D: checkout; never Git add it.
Read-only source, no overwrite of differently hashed packages, private ORH packing.
Run with --source <Reach> --destination <private checkout>.
"""
import argparse, hashlib, json, shutil
from pathlib import Path
from PIL import Image

def sha(p):
    with p.open('rb') as f: return hashlib.file_digest(f,'sha256').hexdigest()

def main():
    parser=argparse.ArgumentParser(); parser.add_argument('--source',type=Path,required=True); parser.add_argument('--destination',type=Path,required=True); a=parser.parse_args()
    src=a.source.resolve(); dest=a.destination.resolve()
    assert dest.drive.upper()=='D:' and src!=dest and not dest.is_relative_to(src) and not src.is_relative_to(dest)
    assert (src/'Content/Foundry/L_LanternHollow.umap').is_file() and (dest/'UnwrittenLands.uproject').is_file()
    roots=['Foundry','BlackAlder','MSPresets','Megaplant_Library']; receipt=[]
    paths=[(f,dest/'Content'/f.relative_to(src/'Content')) for root in roots for f in (src/'Content'/root).rglob('*') if f.is_file()]
    need=sum(x.stat().st_size for x,y in paths if not y.exists()); assert shutil.disk_usage(dest).free-need>30*2**30
    # A per-workspace local exclude prevents accidental public publication.
    exclude=dest/'.git/info/exclude'; assert exclude.exists(); existing=exclude.read_text()
    with exclude.open('a') as h:
        for root in roots:
            rule=f'/Content/{root}/'
            if rule not in existing: h.write('\n'+rule+'\n')
    for x,y in paths:
        assert y.resolve().is_relative_to(dest/'Content') and not y.is_symlink()
        checksum=sha(x)
        if y.exists(): assert sha(y)==checksum, f'Private destination differs: {y}'
        else:
            y.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(x,y)
            assert sha(y)==checksum, f'Copy mismatch: {y}'
        receipt.append({'package':y.relative_to(dest).as_posix(),'bytes':x.stat().st_size,'sha256':checksum})
    # UE shader's existing packed surface expects R=occlusion, G=roughness,
    # B=height, not metallic. Combine original scanned ORM and actual H losslessly.
    stage=dest/'Saved/LanternPrivate'; stage.mkdir(parents=True,exist_ok=True)
    packed_files=[]
    for role,prefix,output in [('Floor','T_wjvpaff_4K','T_WildwoodLantern_ORH'),('Cliff','T_xibjbg3_4K','T_WildwoodLantern_CliffORH')]:
        scans=src/'Scans'/role/'Textures'
        with Image.open(scans/(prefix+'_ORM.png')) as orm,Image.open(scans/(prefix+'_H.png')) as height:
            r,g,_=orm.convert('RGB').split(); h=height.convert('L'); assert h.size==r.size
            packed=Image.merge('RGB',(r,g,h)); packed.save(stage/(output+'.png'))
            packed_files.append({'name':output,'source_orm':sha(scans/(prefix+'_ORM.png')),'source_height':sha(scans/(prefix+'_H.png')),'sha256':sha(stage/(output+'.png'))})
    (stage/'receipt.json').write_text(json.dumps({'files':receipt,'bytes':sum(p['bytes'] for p in receipt),'derived_textures':packed_files,
        'cook_roots':['/Game/'+r for r in roots],'cook_map':'/Game/Foundry/L_LanternHollow','source_revision':'f3b19a54bb05b75a874e9bd16bc3b515f380efd3'},indent=2))
    print(f'private stage: {len(receipt)} files, {sum(p["bytes"] for p in receipt)/2**30:.3f} GiB; original reference unchanged')
if __name__=='__main__':main()
