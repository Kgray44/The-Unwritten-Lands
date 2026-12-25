"""Pure integrity/schema helpers for owner-private foliage family inventory.
No discovery, downloads, runtime activation or rendering.
"""
import hashlib,re
from pathlib import Path,PurePosixPath

def require(ok,why):
    if not ok:raise ValueError(why)

def sha(path):
    with path.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def hexpin(value,n):return isinstance(value,str) and bool(re.fullmatch('[0-9a-f]{'+str(n)+'}',value))

def asset(path):
    require(isinstance(path,str) and re.fullmatch(r'/Game/(?:[A-Za-z0-9_]+/)+[A-Za-z0-9_]+\.[A-Za-z0-9_]+',path),'Exact private asset object path')
    package,obj=path.rsplit('.',1);require(package.rsplit('/',1)[1]==obj,'Exact package object identity');return package

def plan(a,root,manifest_hash):
    root=Path(root);require(root.resolve()==root and root.parent==Path(r'D:\UnwrittenLands') and root.name.startswith('StudioNewFoliageAudit-'),'Separate owner-reviewed private D audit project only')
    require(a['project']==str(root) and a['read_only'] is True and a['publication_authority'] is False and hexpin(a['source_commit'],40) and a['manifest_sha256']==manifest_hash and hexpin(manifest_hash,64),'Exact source and private manifest admission')
    families=a['families'];require(isinstance(families,list) and 1<=len(families)<=12,'Bounded family audit')
    names=set();paths=set()
    for family in families:
        name=family['family'];require(isinstance(name,str) and 1<=len(name)<=80 and name not in names,'Distinct actual family');names.add(name)
        require(family['mechanism'] in ('skeletal','pivot_painter','rooted_wpo','static_only','unknown'),'Explicit claimed mechanism, not qualification')
        require(1<=len(family['meshes'])<=12,'Bounded actual family variants')
        for mesh in family['meshes']:
            path=mesh['object'];asset(path);require(path not in paths and mesh['class'] in ('SkeletalMesh','StaticMesh'),'Distinct exact source mesh');paths.add(path)
            slots=mesh['roles'];require(isinstance(slots,dict) and all(isinstance(k,str) and k and v in ('foliage','bark','branch','flower','grass','decoration','unknown') for k,v in slots.items()),'Explicit slot semantics; unknown stays unknown')
    ext=a.get('external_packages',{});require(isinstance(ext,dict) and all(k.startswith(('/Engine/','/InterchangeAssets/')) and isinstance(v,dict) and hexpin(v['sha256'],64) for k,v in ext.items()),'Explicit installed only dependencies, never guessed')
    return families

def manifest(root,rows):
    root=Path(root);out={};require(1<=len(rows)<=5000,'Bounded actual staged dependency closure')
    for row in rows:
        rel=row['path'];p=PurePosixPath(rel);require(str(p)==rel and p.parts[0]=='Content' and '..' not in p.parts and '\\' not in rel and p.suffix in ('.uasset','.uexp','.ubulk','.uptnl') and rel not in out,'Exact relative staged file')
        path=root/rel;require(path.resolve()==path and path.is_relative_to(root/'Content') and path.is_file() and not path.is_symlink() and hexpin(row['sha256'],64) and row['bytes']==path.stat().st_size and sha(path)==row['sha256'],'Exact staged package '+rel);out[rel]=row
    return out

def validate_slot_roles(declared,actual):
    names=[x['slot_name'] for x in actual];require(len(names)==len(set(names)) and len(names)>0,'Actual distinct slot names')
    require(set(declared)<=set(names),'Unknown declared native slot')
    return {name:declared.get(name,'unknown') for name in names}
