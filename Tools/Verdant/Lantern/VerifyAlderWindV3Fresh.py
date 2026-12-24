"""Fresh native process verifies the saved juvenile branch motion graph."""
from pathlib import Path
import hashlib,json,sys,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root.name=="Wildwood-Lantern-Hollow"
sys.path.insert(0,str(root/"Tools/Verdant/Lantern"))
from AlderMotionV3 import V3,V3_SHA
rp=root/"Saved/LanternPrivate/receipt.json";receipt=json.loads(rp.read_text(encoding="utf8"))
def digest(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
prior=digest(rp);wind=receipt["runtime_alder_wind"];proof=wind["young_flutter_v3"]
assert wind["shader_sha256"]==V3_SHA and proof["exact_topology_unchanged"]
assert proof["native_compile_errors"]==[] and not proof.get("fresh_saved_node_verified")
for row in receipt["files"]:
    f=root/row["package"]
    assert f.resolve().is_relative_to(root/"Content") and digest(f)==row["sha256"] and f.stat().st_size==row["bytes"]
func=u.load_asset("/Game/BlackAlder/RuntimeWind/MF_SimpleWind")
assert isinstance(func,u.MaterialFunction)
matches=[x for x in u.MaterialEditingLibrary.get_material_function_expressions(func) if isinstance(x,u.MaterialExpressionCustom) and x.get_editor_property("code").strip()==V3]
assert len(matches)==1,"Exact saved V3 shader missing"
assert digest(rp)==prior
proof["fresh_saved_node_verified"]=True;proof["fresh_saved_shader_sha256"]=V3_SHA
tmp=rp.with_suffix(".flutter-verified");tmp.write_text(json.dumps(receipt,indent=2),encoding="utf8");tmp.replace(rp)
u.log("LANTERN_ALDER_FLUTTER_V3_FRESH exact_saved_node=1 shader_sha256="+V3_SHA)
