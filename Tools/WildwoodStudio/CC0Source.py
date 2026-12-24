"""Private CC0 source admission: no engine or download on import."""
from __future__ import annotations
from pathlib import Path,PurePosixPath
import hashlib,json,math,struct
from urllib.parse import urlparse
IDS=("nettle_plant","shrub_04","moss_01","dead_tree_trunk_02","root_cluster_01","shrub_02")
PROVIDER="https://polyhaven.com"
NATIVE_ROOT="/Game/Foundry/StudioCC0"
EXPECTED_BYTES=148875272
EXPECTED_MANIFEST="f3d03235c588487f194292dfaf79a89472fb15e7efa2fc88a19701770a6a7a50"
def sha(path):
    with path.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def local_file(root,name):
    relative=PurePosixPath(name)
    if relative.is_absolute() or any(x in ("..",".","") for x in relative.parts):raise ValueError("unsafe manifest path")
    file=root.joinpath(*relative.parts)
    if file.resolve()!=file or file.is_symlink() or not file.is_file():raise ValueError("missing or redirected source "+str(file))
    return file
def geometry(folder,asset):
    scene=json.loads((folder/(asset+"_2k.gltf")).read_text())
    # Source bounds in glTF metres, Y-up. Native Unreal is Z-up in cm.
    result=[]
    for node in scene["nodes"]:
        if "mesh" not in node:continue
        if any(k in node for k in ("scale","matrix","children")):
            raise ValueError("non-rigid or hierarchical glTF node requires explicit transform review")
        rotation=node.get("rotation",[0,0,0,1])
        if len(rotation)!=4 or abs(sum(x*x for x in rotation)-1.)>.001:
            raise ValueError("invalid source rotation")
        def rotate(v):
            x,y,z,w=rotation;px,py,pz=v
            # glTF-authored rigid rotation, no arbitrary scaling or geometry.
            tx=2*(y*pz-z*py);ty=2*(z*px-x*pz);tz=2*(x*py-y*px)
            return (px+w*tx+y*tz-z*ty,py+w*ty+z*tx-x*tz,pz+w*tz+x*ty-y*tx)
        def positions(a):
            view=scene["bufferViews"][a["bufferView"]]
            name=scene["buffers"][view["buffer"]]["uri"]
            data=local_file(folder,name).read_bytes()
            if a["componentType"]!=5126 or a["type"]!="VEC3":raise ValueError("unsupported source vertex encoding")
            off=view.get("byteOffset",0)+a.get("byteOffset",0);stride=view.get("byteStride",12)
            for i in range(a["count"]):
                yield struct.unpack_from("<3f",data,off+i*stride)
        mesh=scene["meshes"][node["mesh"]]
        lo=[math.inf]*3;hi=[-math.inf]*3;local_lo=[math.inf]*3;local_hi=[-math.inf]*3;tris=0
        for p in mesh["primitives"]:
            if p.get("mode",4)!=4:raise ValueError("unsupported native triangle source")
            a=scene["accessors"][p["attributes"]["POSITION"]]
            for index in range(3):local_lo[index]=min(local_lo[index],a["min"][index]);local_hi[index]=max(local_hi[index],a["max"][index])
            if "rotation" in node:
                for v in positions(a):
                    q=rotate(v)
                    for index in range(3):lo[index]=min(lo[index],q[index]);hi[index]=max(hi[index],q[index])
            else:
                for index in range(3):lo[index]=min(lo[index],a["min"][index]);hi[index]=max(hi[index],a["max"][index])
            count=scene["accessors"][p["indices"]]["count"] if "indices" in p else a["count"]
            if count%3:raise ValueError("invalid source triangles")
            tris+=count//3
        dims=[100*(b-a) for a,b in zip(lo,hi)]
        if min(dims)<=0 or not all(map(math.isfinite,dims)):raise ValueError("invalid source dimensions")
        result.append({"node":node["name"],"triangles":tris,"source_dimensions_cm":[dims[0],dims[2],dims[1]],
                       "source_root_z_cm":100*lo[1],"source_node_translation_m":node.get("translation",[0,0,0]),
                       "source_node_rotation_xyzw":rotation,"source_authored_rotation_required":"rotation" in node,
                       "source_local_dimensions_cm":[100*(local_hi[k]-local_lo[k]) for k in (0,2,1)],
                       "admission":"catalogue_only_grouped" if asset=="shrub_04" else "native_qualification_pending"})
    if len({r["node"] for r in result})!=len(result):raise ValueError("duplicate mesh names")
    return result
def validate(root,require_digest=True):
    if root.resolve()!=root or root.is_symlink():raise ValueError("unsafe source folder")
    path=local_file(root,"manifest-v2.json")
    if require_digest and sha(path)!=EXPECTED_MANIFEST:raise ValueError("manifest differs from exact acquisition")
    m=json.loads(path.read_text())
    if (m.get("license")!="CC0 1.0 Universal" or m.get("license_source")!=PROVIDER+"/license" or
        m.get("total_bytes")!=EXPECTED_BYTES or tuple(x["id"] for x in m["assets"])!=IDS):raise ValueError("wrong provider manifest")
    total=0;rows=[]
    for asset in m["assets"]:
        name=asset["id"];folder=root/name
        if folder.resolve()!=folder or asset["asset_page"]!=PROVIDER+"/a/"+name:raise ValueError("wrong source path")
        seen=set()
        for row in asset["files"]:
            key=row["path"]
            if key in seen:raise ValueError("duplicate source path")
            seen.add(key)
            url=urlparse(row["url"])
            if url.scheme!="https" or url.hostname!="dl.polyhaven.org" or not url.path.startswith("/file/ph-assets/Models/"):raise ValueError("unverified download provider")
            f=local_file(folder,key)
            if f.stat().st_size!=row["size"] or sha(f)!=row["sha256"]:raise ValueError("source integrity mismatch "+key)
            total+=row["size"]
        required={name+"_2k.fbx",name+"_2k.gltf",name+".bin","textures/"+name+"_diff_2k.jpg","textures/"+name+"_nor_gl_2k.exr","textures/"+name+"_arm_2k.png"}
        if name in (*IDS[:3],"shrub_02"):required.add("textures/"+name+"_alpha_2k.png")
        if not required<=seen:raise ValueError("required map missing")
        rows.append({"id":name,"provider":asset["asset_page"],"authors":asset["metadata"]["authors"],"meshes":geometry(folder,name)})
    if total!=EXPECTED_BYTES:raise ValueError("size mismatch")
    return rows
if __name__=="__main__":
    import argparse
    ap=argparse.ArgumentParser();ap.add_argument("source",type=Path);args=ap.parse_args()
    print(json.dumps(validate(args.source),indent=2))
