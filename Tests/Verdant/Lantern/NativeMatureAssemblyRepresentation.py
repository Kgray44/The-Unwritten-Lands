"""One actual mature spruce source/rest assembly, no mesh edit or save."""
import hashlib,json
from pathlib import Path
import unreal as u
ROOT=Path(r"D:\UnwrittenLands")
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==ROOT/"LanternRayProxyStudy"
out=root/"Saved/LanternMatureAssemblyRepresentation"
assert not out.exists()
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def exact(path,digest):
    assert path.is_file() and sha(path)==digest,str(path)
receipt=root/"Saved/LanternPrivate/receipt.json"
author=root/"Saved/ExactAssemblyAuthor.json"
native=root/"Saved/NativeAssemblyReadback.json"
prior=ROOT/"Evidence/lantern-needle-representation-reasons-result.json"
prior_native=root/"Saved/LanternNeedleRepresentationReasons/representation.json"
for p,digest in ((receipt,"865dead3ec846b692ea805510d7ea131fa294e75fc11a71ce1b8c69ec3c9e756"),
 (author,"a41c8d77238cfb1bdc73349e494664a5878ce3360d30c87c31fe358da29f0822"),
 (native,"4b7177137fafc32a4b41d5369af04f38ff7f8a269e4654eeab294995ec9fc774"),
 (prior,"b9b8335b7b2cfee4472bf6febe1a47aa41754e29f7de8b3bbd277a969a8c6342"),
 (prior_native,"a1ebbdda5c2706fb0f68ec59db247230c4c4c158f288081b3afeba2fe616c78d")):exact(p,digest)
previous=json.loads(prior_native.read_text())
assert previous["status"]=="MEASURED_READ_ONLY_REPRESENTATION"
assert previous["geometry"]["rt_proxy_uses_render_lods"] is True
assert previous["geometry"]["rt_proxy_lods"][0]["foliage"]["candidate_triangles"]==367
a=json.loads(author.read_text());n=json.loads(native.read_text())
files={row["package"]:row for row in json.loads(receipt.read_text())["files"]+a["files"]}
rows={row["source"]:row for row in a["rows"]}
source="/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_C.Tree_Norway_Spruce_01_C"
original=n[source];selected=rows[source]
assert len(original["parts"])==18 and len(original["nodes"])==906
def package(path):return "Content/"+path.split(".")[0].removeprefix("/Game/")+".uasset"
checked={}
def check_asset(path):
    rel=package(path);digest=files[rel]["sha256"];exact(root/rel,digest);checked[rel]=digest
def asset(path):
    check_asset(path)
    return u.load_asset(path)
parts=[]
for p in original["parts"]:
    check_asset(p["mesh"])
    part=asset(rows[p["mesh"]]["asset"]);assert isinstance(part,u.StaticMesh)
    parts.append(part)
s=asset(source);t=asset(selected["asset"])
assert isinstance(s,u.SkeletalMesh) and isinstance(t,u.StaticMesh)
raw=u.LanternAssemblyReadback.inspect_mature_tree_representation(s,t,parts)
assert raw,"native representation JSON missing"
g=json.loads(raw)
if g["representation_complete"]:
    assert g["source_geometry_verified"] and g["unique_source_triangles"]==885116
    assert g["expanded_source_triangles"]==34705751 and g["actual_instances"]==906 and g["actual_source_ray_count"]==3072
    status="MEASURED_MATURE_REPRESENTATION"
elif g["source_geometry_verified"]:status="MEASURED_MATURE_PARTIAL"
else:status="MEASURED_MATURE_REJECTION"
for rel,digest in checked.items():exact(root/rel,digest)
out.mkdir()
with (out/"representation.json").open("x",encoding="utf8") as f:
    json.dump({"status":status,"release_eligible":False,"publication_authority":False,"native_prior_sha256":sha(prior_native),
               "source_packages":checked,"geometry":g},f,indent=2)
u.log(f"LANTERN_MATURE_PROXY_READONLY COMPLETE status={status} reason={g['reason']} no_save=1")
