"""Read-only native SDF inspection, against a disposable exact staged project.
No asset save, no author, no placeholder materials. Run only in serialized native slot.
"""
import unreal as u,json,os,hashlib
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root==Path(r"D:\UnwrittenLands\LanternCacheNative")
assert os.environ.get("UNWRITTEN_LANTERN_SDF_PROBE")=="1"
receipt=root/"Saved/LanternPrivate/receipt.json"
assert receipt.exists(),"Staged exact private receipt required"
names=("Tree_Norway_Spruce_01_A","Tree_Norway_Spruce_01_B","Tree_Norway_Spruce_01_C","Tree_European_Aspen_01_D")
rows=[]
for name in names:
    path="/Game/Foundry/LanternRTProxy/SM_RT_"+name
    asset=u.load_asset(path)
    assert isinstance(asset,u.StaticMesh),path
    proof=u.LanternAssemblyReadback.inspect_static_distance_field(asset)
    assert proof,path
    row=json.loads(proof)
    assert row["asset"].endswith("SM_RT_"+name) and row["assembly"] and row["nodes"]>0
    rows.append(row)
result={"status":"VALID" if all(x["valid"] and not x["compiling"] for x in rows) else "UNAVAILABLE", "rows":rows,"publication_authority":False}
(root/"Saved/LanternAssemblySDFProbe.json").write_text(json.dumps(result,indent=2))
u.log("LANTERN_SW_DF_PROBE "+result["status"])
