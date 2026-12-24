"""Exact one-tree dedicated RT geometry candidate, isolated private asset only."""
import hashlib,json,time,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MatureRTQualityGate import evaluate
ROOT=Path(r"D:\UnwrittenLands")
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==ROOT/"LanternRayProxyStudy"
out=root/"Saved/LanternMatureQualityAuthor"
assert not out.exists()
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def exact(p,d):assert p.is_file() and sha(p)==d,str(p)
r=root/"Saved/LanternPrivate/receipt.json";a=root/"Saved/ExactAssemblyAuthor.json";n=root/"Saved/NativeAssemblyReadback.json"
prior=ROOT/"Evidence/lantern-mature-assembly-representation-result.json"
prior_native=root/"Saved/LanternMatureAssemblyRepresentation/representation.json"
for p,d in ((r,"865dead3ec846b692ea805510d7ea131fa294e75fc11a71ce1b8c69ec3c9e756"),
 (a,"a41c8d77238cfb1bdc73349e494664a5878ce3360d30c87c31fe358da29f0822"),
 (n,"4b7177137fafc32a4b41d5369af04f38ff7f8a269e4654eeab294995ec9fc774"),
 (prior,"8d6602ecfdbc55a81324993ff92d621123603dbe26d6bd2b6a2b8a3117549c1e"),
 (prior_native,"96a87e002750f590bce2e3904ec0395e1d1ef160f398bafcee4df5773daf4c51")):exact(p,d)
baseline=json.loads(prior_native.read_text());assert baseline["status"]=="MEASURED_MATURE_REPRESENTATION"
assert baseline["geometry"]["rt_proxy_lods"][0]["triangles"]==2403
assert baseline["geometry"]["rt_proxy_uses_render_lods"] and baseline["geometry"]["rt_proxy_foliage_bias"]==0
source="/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_C.Tree_Norway_Spruce_01_C"
author=json.loads(a.read_text());native=json.loads(n.read_text());rows={row["source"]:row for row in author["rows"]}
files={row["package"]:row for row in json.loads(r.read_text())["files"]+author["files"]}
checked={}
def path_for(path):return "Content/"+path.split(".")[0].removeprefix("/Game/")+".uasset"
def verify(path):
    rel=path_for(path);d=files[rel]["sha256"];exact(root/rel,d);checked[rel]=d
def load(path):
    verify(path);return u.load_asset(path)
assert len(native[source]["parts"])==18 and len(native[source]["nodes"])==906
parts=[]
for p in native[source]["parts"]:
    verify(p["mesh"]);part=load(rows[p["mesh"]]["asset"]);assert isinstance(part,u.StaticMesh);parts.append(part)
s=load(source);t=load(rows[source]["asset"])
assert isinstance(s,u.SkeletalMesh) and isinstance(t,u.StaticMesh)
dest="/Game/Foundry/LanternRTQuality/SM_RT_Tree_Norway_Spruce_01_C_Quality20K"
dstfile=root/path_for(dest)
ea=u.EditorAssetLibrary
assert not dstfile.exists() and not ea.does_asset_exist(dest)
out.mkdir()
started=time.monotonic()
candidate=ea.duplicate_asset(rows[source]["asset"],dest)
assert isinstance(candidate,u.StaticMesh)
raw_config=u.LanternAssemblyReadback.configure_mature_quality_proxy(t,candidate)
config=json.loads(raw_config) if raw_config else {"status":"REJECTED","reason":"native_config_json_unavailable"}
with (out/"configuration.json").open("x",encoding="utf8") as f:json.dump(config,f,indent=2)
raw=u.LanternAssemblyReadback.inspect_mature_quality_proxy(s,t,parts,candidate) if config["status"]=="CONFIGURED" else ""
geometry=json.loads(raw) if raw else {"representation_complete":False,"reason":config["reason"] if config["status"]!="CONFIGURED" else "native_geometry_json_unavailable"}
elapsed=time.monotonic()-started
if geometry["representation_complete"]:
    gate=evaluate(geometry,config,elapsed)
else:gate={"qualified_geometry_only":False,"failures":[geometry["reason"]],"native_gpu_vram_qualified":False,
           "actual_instanced_skeletal_rt_qualified":False,"rendered_lighting_qualified":False,"release_eligible":False}
for rel,d in checked.items():exact(root/rel,d)
# An unqualified duplicate is never saved/promoted, even if actual geometry exists.
status="MEASURED_GEOMETRY_CANDIDATE_REJECTED";package=None
if gate["qualified_geometry_only"]:
    assert ea.save_loaded_asset(candidate,False)
    assert dstfile.is_file()
    package={"package":path_for(dest),"sha256":sha(dstfile),"bytes":dstfile.stat().st_size}
    status="AUTHORED_GEOMETRY_ONLY_PENDING_FRESH_AND_RUNTIME"
elif dstfile.exists():
    # Some editor duplication paths may persist a package immediately. Never
    # delete or promote it: accurately quarantine that exact rejected output.
    package={"package":path_for(dest),"sha256":sha(dstfile),"bytes":dstfile.stat().st_size}
    status="QUARANTINED_REJECTED_CANDIDATE"
for rel,d in checked.items():exact(root/rel,d)
with (out/"author.json").open("x",encoding="utf8") as f:
    json.dump({"status":status,"publication_authority":False,"release_eligible":False,"candidate":package,
               "configuration":config,"geometry":geometry,"quality":gate,"exact_source_packages":checked,
               "prior_native_sha256":sha(prior_native)},f,indent=2)
u.log(f"LANTERN_MATURE_QUALITY_AUTHOR COMPLETE status={status} runtime_unqualified=1")
