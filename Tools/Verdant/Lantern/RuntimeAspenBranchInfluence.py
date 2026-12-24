"""Actual source-native Aspen runtime metadata trial; two independent processes.
Only the three existing derived mature meshes may be changed. No source art edited.
"""
from pathlib import Path
import hashlib,json,sys,struct,re,time,shutil,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root.name=="Wildwood-Lantern-Hollow"
sys.path.insert(0,str(root/"Tools/Verdant/Lantern"))
from AspenBranchInfluence import MATURE,proposed,consistent
rp=root/"Saved/LanternPrivate/receipt.json";receipt=json.loads(rp.read_text(encoding="utf8"))
aspen=receipt["aspen_derivation"]; rows={a["package"]:a for a in receipt["files"]}
base="Content/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/Tree_European_Aspen_01_"
targets={base+x+".uasset" for x in MATURE}
def digest(path):
 with path.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def validate_receipt():
 for k,row in rows.items():
  p=root/k;assert p.resolve().is_relative_to(root/"Content") and p.stat().st_size==row["bytes"] and digest(p)==row["sha256"],k
def reflected(obj,exact,key):
 try:return obj.get_editor_property(exact)
 except Exception:return obj.get_editor_property(key)
names=(("bUseDualInfluence","use_dual_influence"),("Influence","influence"),("MinInfluence","min_influence"),("MaxInfluence","max_influence"),("ShiftTop","shift_top"),("bIsTrunkGroup","is_trunk_group"),("BaseFrequencyScale","base_frequency_scale"),("TipFrequencyScale","tip_frequency_scale"),("ModalFrequencyScale","modal_frequency_scale"),("TipFalloffPower","tip_falloff_power"),("FlutterFrequencyScale","flutter_frequency_scale"))
def groupdict(g):return {key:str(reflected(g,exact,key)) for exact,key in names}
def setproperty(obj,exact,key,val):
 # Test exact public reflected spelling before any mutation.
 try:obj.get_editor_property(exact); prop=exact
 except Exception:obj.get_editor_property(key); prop=key
 obj.set_editor_property(prop,val)
def dataof(asset):
 for prop in ("asset_user_data","asset_user_data_editor_only"):
  try:items=asset.get_editor_property(prop)
  except Exception:continue
  for item in items:
   if item and item.get_class().get_name()=="DynamicWindSkeletalData":return item
 raise RuntimeError("Missing native dynamic wind data")
def rawmesh(asset):
 mesh=u.DynamicMesh()
 u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(asset,mesh,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
 raw=u.GeometryScript_MeshQueries.get_all_vertex_positions(mesh,True)
 vector=next(v for v in (raw if isinstance(raw,tuple) else (raw,)) if isinstance(v,u.GeometryScriptVectorList))
 positions=u.GeometryScript_List.convert_vector_list_to_array(vector)
 trianglesRaw=u.GeometryScript_MeshQueries.get_all_triangle_indices(mesh,True)
 triangle=next(v for v in (trianglesRaw if isinstance(trianglesRaw,tuple) else (trianglesRaw,)) if isinstance(v,u.GeometryScriptTriangleList))
 triangles=u.GeometryScript_List.convert_triangle_list_to_array(triangle)
 h=hashlib.sha256()
 for v in positions:h.update(struct.pack("<ddd",v.x,v.y,v.z))
 h.update(b"TRIANGLES")
 for t in triangles:h.update(struct.pack("<iii",t.x,t.y,t.z))
 result={"vertices":len(positions),"triangles":len(triangles),"geometry_digest":h.hexdigest()}
 mesh.reset();assert result["vertices"]>0 and result["triangles"]>0
 return result
def main_signature(a):
 b=a.get_bounds();return {"bounds":[b.origin.x,b.origin.y,b.origin.z,b.box_extent.x,b.box_extent.y,b.box_extent.z],
 "skeleton":a.get_editor_property("skeleton").get_path_name(),
 "materials":[m.material_interface.get_path_name() if m.material_interface else "" for m in a.get_editor_property("materials")],
 "nanite":re.sub(r" \(0x[0-9A-Fa-f]+\)","",str(a.get_editor_property("nanite_settings"))),
 "geometry":rawmesh(a)}
def load(k):
 pkg="/Game/"+k.removeprefix("Content/").removesuffix(".uasset")
 asset=u.load_asset(pkg);assert isinstance(asset,u.SkeletalMesh)
 return asset
prior=digest(rp)
validate_receipt()
if "--fresh" in sys.argv or Path(__file__).name.startswith("Verify"):
 proof=aspen["branch_influence_trial"];assert not proof.get("fresh_verified") and set(proof["changed_packages"])==targets
 for entry in proof["specimens"]:
  k=entry["package"];a=load(k);d=dataof(a)
  assert main_signature(a)==entry["native_geometry_and_binding"]
  groups=[groupdict(g) for g in reflected(d,"SimulationGroups","simulation_groups")]
  consistent(entry["before"],groups);assert groups==entry["after"] and digest(root/k)==entry["runtime_sha256"]
 proof["fresh_verified"]=True
 token="LANTERN_ASPEN_BRANCH_FRESH PASS"
else:
 assert "branch_influence_trial" not in aspen
 backup=root/"Saved/LanternPrivate"/f"AspenBranchTrialBefore-{time.time_ns()}"
 for f in (rp,*(root/k for k in targets)):
  out=backup/f.relative_to(root);out.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f,out);assert digest(out)==digest(f)
 entries=[]
 for k in sorted(targets):
  a=load(k);d=dataof(a);before=main_signature(a)
  audit=next(x for x in aspen["mesh_audit"] if x["package"]==k)
  original=[groupdict(g) for g in reflected(d,"SimulationGroups","simulation_groups")]
  assert original==audit["signature"]["dynamic_wind_groups"]
  groups=list(reflected(d,"SimulationGroups","simulation_groups"))
  assert proposed(original)
  for g,v in zip(groups,original):
   if v["is_trunk_group"]=="True":continue
   for exact,key,value in (("bUseDualInfluence","use_dual_influence",True),("MinInfluence","min_influence",.72),("MaxInfluence","max_influence",.98),("ShiftTop","shift_top",0.)):
    setproperty(g,exact,key,value)
  setproperty(d,"SimulationGroups","simulation_groups",groups)
  after=[groupdict(g) for g in reflected(d,"SimulationGroups","simulation_groups")]
  consistent(original,after);assert main_signature(a)==before
  assert u.EditorAssetLibrary.save_loaded_asset(a,False),"Native saved mesh failure"
  assert main_signature(a)==before and [groupdict(g) for g in reflected(d,"SimulationGroups","simulation_groups")]==after
  old=rows[k]["sha256"];new=digest(root/k);assert new!=old
  rows[k]["sha256"]=new;rows[k]["bytes"]=(root/k).stat().st_size;audit["runtime_sha256"]=new
  entries.append({"package":k,"before":original,"after":after,"previous_runtime_sha256":old,"runtime_sha256":new,"native_geometry_and_binding":before})
 for k,row in rows.items():assert digest(root/k)==row["sha256"] and (root/k).stat().st_size==row["bytes"]
 aspen["branch_influence_trial"]={"prior_receipt_sha256":prior,"changed_packages":sorted(targets),"source_unchanged":True,"specimens":entries,"fresh_verified":False}
 receipt["bytes"]=sum(row["bytes"] for row in rows.values())
 token="LANTERN_ASPEN_BRANCH_AUTHOR PASS"
assert digest(rp)==prior
temp=rp.with_suffix(".aspen-branch-pending");temp.write_text(json.dumps(receipt,indent=2),encoding="utf8");temp.replace(rp)
u.log(token+" changed=3 trunk_unchanged=1 exact_geometry=1")
