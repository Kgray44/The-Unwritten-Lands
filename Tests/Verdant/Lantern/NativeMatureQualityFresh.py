"""Fresh read-only proof of the one actual admitted geometry candidate."""
import hashlib,json,sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from MatureRTQualityGate import evaluate
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r"D:\UnwrittenLands\LanternRayProxyStudy")
out=root/"Saved/LanternMatureQualityAuthor";receipt=out/"author.json"
assert not (out/"fresh.json").exists()
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def exact(p,d):assert p.is_file() and sha(p)==d,str(p)
prior=root/"Saved/LanternMatureAssemblyRepresentation/representation.json"
exact(prior,"96a87e002750f590bce2e3904ec0395e1d1ef160f398bafcee4df5773daf4c51")
author=json.loads(receipt.read_text());author_sha=sha(receipt)
assert author["status"]=="AUTHORED_GEOMETRY_ONLY_PENDING_FRESH_AND_RUNTIME"
assert author["quality"]["qualified_geometry_only"] and not author["release_eligible"]
row=author["candidate"];path=root/row["package"];exact(path,row["sha256"])
assert path.stat().st_size==row["bytes"] and row["package"]=="Content/Foundry/LanternRTQuality/SM_RT_Tree_Norway_Spruce_01_C_Quality20K.uasset"
for rel,d in author["exact_source_packages"].items():exact(root/rel,d)
a=root/"Saved/ExactAssemblyAuthor.json";n=root/"Saved/NativeAssemblyReadback.json"
exact(a,"a41c8d77238cfb1bdc73349e494664a5878ce3360d30c87c31fe358da29f0822")
exact(n,"4b7177137fafc32a4b41d5369af04f38ff7f8a269e4654eeab294995ec9fc774")
rows={r["source"]:r for r in json.loads(a.read_text())["rows"]}
source="/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_C.Tree_Norway_Spruce_01_C"
original=json.loads(n.read_text())[source]
s=u.load_asset(source);t=u.load_asset(rows[source]["asset"])
parts=[u.load_asset(rows[p["mesh"]]["asset"]) for p in original["parts"]]
candidate=u.load_asset("/Game/Foundry/LanternRTQuality/SM_RT_Tree_Norway_Spruce_01_C_Quality20K")
assert isinstance(s,u.SkeletalMesh) and isinstance(t,u.StaticMesh) and all(isinstance(P,u.StaticMesh) for P in parts) and isinstance(candidate,u.StaticMesh)
raw=u.LanternAssemblyReadback.inspect_mature_quality_proxy(s,t,parts,candidate)
assert raw,"fresh actual candidate geometry readback rejected"
g=json.loads(raw)
gate=evaluate(g,author["configuration"],author["quality"]["author_seconds"])
assert gate["qualified_geometry_only"],gate["failures"]
assert gate["metrics"]==author["quality"]["metrics"] and gate["candidate_triangles"]==author["quality"]["candidate_triangles"]
assert sha(receipt)==author_sha and sha(path)==row["sha256"]
for rel,d in author["exact_source_packages"].items():exact(root/rel,d)
with (out/"fresh.json").open("x",encoding="utf8") as f:
    json.dump({"status":"FRESH_GEOMETRY_ONLY_VERIFIED_PENDING_RUNTIME","author_sha256":author_sha,
      "candidate":row,"quality":gate,"geometry":g,"release_eligible":False,"publication_authority":False},f,indent=2)
u.log("LANTERN_MATURE_QUALITY_FRESH COMPLETE geometry_only=1 no_save=1 runtime_unqualified=1")
