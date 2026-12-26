"""Future isolated native UV0-rebase derivative; exact original 8-role MeadowSurface graph unchanged.
Author/fresh requires owner-reviewed exact closure. This does not move geometry.
"""
from pathlib import Path
import hashlib,json,os,sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from StudioHanamiMeadowSurface import HLSL
ROOT=Path(r"D:\UnwrittenLands\StudioHanamiGreenWholeFloorAuthor01")
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==ROOT
MODE=os.environ["STUDIO_GREEN_WHOLE_FLOOR_MODE"];assert MODE in ("author","fresh")
P=u.MaterialProperty;ea=u.EditorAssetLibrary;lib=u.MaterialEditingLibrary
SRC="/Game/Foundry/StudioTerrain/HanamiMeadowSurface/M_HanamiMeadowSurface"
DST="/Game/Foundry/StudioTerrain/HanamiGreenWholeFloor/M_HanamiGreenWholeFloor"
PKG="Content/Foundry/StudioTerrain/HanamiGreenWholeFloor/M_HanamiGreenWholeFloor.uasset"
E=ROOT/"Saved/HanamiGreenWholeFloor";PLAN=E/"admission.json"
def sha(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
assert sha(PLAN)==os.environ["STUDIO_GREEN_WHOLE_FLOOR_PLAN_SHA256"]
plan=json.loads(PLAN.read_bytes())
assert plan["status"]=="PRIVATE_EXACT_HANAMI_GREEN_WHOLE_FLOOR_UV_AUTHOR_APPROVED" and plan["root"]==str(ROOT) and not plan["release_eligible"]
def old_packages():return {p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/"Content").rglob("*.uasset") if p.relative_to(ROOT).as_posix()!=PKG}
old=old_packages();assert old==plan["original_packages"]
def links(mat,node):
 names=list(map(str,lib.get_material_expression_input_names(node)));nodes=list(lib.get_inputs_for_material_expression(mat,node));pins=list(map(str,lib.get_input_node_output_names_for_material_expression(node)))
 assert len(names)==len(nodes)==len(pins)
 return {name:(n,pin) for name,n,pin in zip(names,nodes,pins)}
def graph(mat):
 c=lib.get_material_property_input_node(mat,P.MP_BASE_COLOR);assert isinstance(c,u.MaterialExpressionCustom)
 assert c.get_editor_property("code").replace("\r","")==HLSL
 assert all(lib.get_material_property_input_node(mat,q)==c for q in (P.MP_NORMAL,P.MP_ROUGHNESS,P.MP_AMBIENT_OCCLUSION))
 assert not any(lib.get_material_property_input_node(mat,q) for q in (P.MP_WORLD_POSITION_OFFSET,P.MP_PIXEL_DEPTH_OFFSET,P.MP_EMISSIVE_COLOR))
 assert mat.get_editor_property("blend_mode")==u.BlendMode.BLEND_OPAQUE and mat.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_DEFAULT_LIT and mat.get_editor_property("tangent_space_normal") and not mat.get_editor_property("two_sided")
 return c,links(mat,c)
def description(node,pin):
 v=None
 if isinstance(node,u.MaterialExpressionScalarParameter):v=[str(node.get_editor_property("parameter_name")),node.get_editor_property("default_value")]
 elif isinstance(node,u.MaterialExpressionTextureObjectParameter):v=[str(node.get_editor_property("parameter_name")),node.get_editor_property("texture").get_path_name(),str(node.get_editor_property("sampler_type"))]
 elif isinstance(node,u.MaterialExpressionTextureCoordinate):v=[node.get_editor_property("coordinate_index"),node.get_editor_property("u_tiling"),node.get_editor_property("v_tiling")]
 else:assert isinstance(node,u.MaterialExpressionVertexColor)
 return [node.get_class().get_name(),pin,v]
base=u.load_asset(SRC);assert isinstance(base,u.Material)
bc,orig=graph(base);assert len(orig)==39
old_wires={n:description(*v) for n,v in orig.items()}
assert len([v for v in old_wires.values() if v[0]=="MaterialExpressionTextureObjectParameter"])==24
assert old_wires["StudioMappedPigmentActive"][2]==["StudioMappedPigmentActive",0.]
assert old_wires["StudioMeadowSurfaceActive"][2]==["StudioMeadowSurfaceActive",0.]
assert old_wires["StudioMappedHabitat"][2]==[2,1.,1.]
assert old["Content/Foundry/StudioTerrain/HanamiMeadowSurface/M_HanamiMeadowSurface.uasset"]==plan["base_meadow_source_sha256"]
for key in ("independent_green_actual_visual_pass","independent_whole_floor_actual_visual_pass"):
 record=plan[key];receipt=Path(record["path"]);assert receipt.is_file() and sha(receipt)==record["sha256"] and len(record["sha256"])==64
 assert record["owner_reviewed_actual_visual_pass"] is True
out=E/(MODE+".json");assert not out.exists()
if MODE=="author":
 assert not ea.does_asset_exist(DST) and not (ROOT/PKG).exists()
 mat=ea.duplicate_asset(SRC,DST);assert isinstance(mat,u.Material)
 c,w=graph(mat);assert {n:description(*v) for n,v in w.items()}==old_wires
 uv,_=w["UV0"]
 vector=lib.create_material_expression(mat,u.MaterialExpressionVectorParameter,-700,0);vector.set_editor_property("parameter_name","ReliefUVOrigin");vector.set_editor_property("default_value",u.LinearColor(0,0,0,0))
 mask=lib.create_material_expression(mat,u.MaterialExpressionComponentMask,-500,0)
 for k,v in (("r",True),("g",True),("b",False),("a",False)):mask.set_editor_property(k,v)
 add=lib.create_material_expression(mat,u.MaterialExpressionAdd,-300,0)
 assert lib.connect_material_expressions(vector,"",mask,"") and lib.connect_material_expressions(uv,"",add,"A") and lib.connect_material_expressions(mask,"",add,"B") and lib.connect_material_expressions(add,"",c,"UV0")
else:mat=u.load_asset(DST)
assert isinstance(mat,u.Material);c,w=graph(mat);assert len(w)==39
assert {n:description(*v) for n,v in w.items() if n!="UV0"}=={n:v for n,v in old_wires.items() if n!="UV0"}
add,_=w["UV0"];assert isinstance(add,u.MaterialExpressionAdd)
z=links(mat,add);assert set(z)=={"A","B"} and description(*z["A"])==old_wires["UV0"]
mask,_=z["B"];assert isinstance(mask,u.MaterialExpressionComponentMask) and mask.get_editor_property("r") and mask.get_editor_property("g") and not mask.get_editor_property("b") and not mask.get_editor_property("a")
vector,_=next(iter(links(mat,mask).values()));assert isinstance(vector,u.MaterialExpressionVectorParameter) and str(vector.get_editor_property("parameter_name"))=="ReliefUVOrigin"
zero=vector.get_editor_property("default_value");assert all(abs(getattr(zero,k))<1e-7 for k in ("r","g","b","a"))
assert not list(lib.recompile_material(mat))
if MODE=="author":assert ea.save_loaded_asset(mat,False)
assert old_packages()==old
receipt=dict(status="AUTHORED_PENDING_FRESH" if MODE=="author" else "FRESH_NATIVE_GREEN_WHOLE_FLOOR_UV_GRAPH_PENDING_RENDER",plan_sha256=sha(PLAN),new_package=PKG,new_sha256=sha(ROOT/PKG),original_wires=old_wires,unchanged_pbr=True,local_uv_rebase=True,release_eligible=False)
if MODE=="fresh":
 a=json.loads((E/"author.json").read_bytes());assert a["new_sha256"]==receipt["new_sha256"] and a["original_wires"]==old_wires and a["plan_sha256"]==sha(PLAN)
 receipt["author_sha256"]=sha(E/"author.json")
with out.open("x",encoding="utf8") as f:json.dump(receipt,f,indent=2,sort_keys=True)
