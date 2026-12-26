"""Read-only actual grass12 original Pivot Painter function and wind-unit audit."""
from pathlib import Path
import hashlib,json,os
import unreal as u
R=Path(r"D:\UnwrittenLands");E=R/"Evidence";STAGE=R/"StudioVendorGrassRootGraph01"
PLAN=E/"studio-fab-grass-root-graph-01-plan.json";PRE=E/"PNFarGrassNativeSource01/NativeSource.json";HEEL=E/"studio-pn-grass12-root-geometry01.json"
OUT=E/"PNGrass12WindGraph01"
PINS={PLAN:"aa78d12f97a1a73d4efccfb740f137b164b97eedb5c1b138cda5b56777c40588",PRE:"337d3019c3710e1a2bbdb0d31d234b7579f3c687311894af3c73bfb776cc5490",HEEL:"5541ff028c8beb420141dfd49d442d146fdb19954e37e31afbfe9aebfbdddeb6"}
FUNCTIONS=("PN_AnimationShader","PN_WindAnimation","PN_Bending","PN_MultiBend","ms_PivotPainter2_DecodePostion","ms_PivotPainter2_DecodeAxisVector","ms_PivotPainter2_Decode8BitAlphaAxisExtent","ms_PivotPainter2_CalculateMeshElementIndex","ms_PivotPainter2_ReturnParentTextureInfo","ms_PivotPainter2_UnpackIntegerAsFloat")
def req(ok,why):
 if not ok:raise RuntimeError(why)
def sha(p):
 with p.open("rb")as f:return hashlib.file_digest(f,"sha256").hexdigest()
def check():
 for p,h in PINS.items():req(sha(p)==h,"exact prior native receipt "+str(p))
 plan=json.loads(PLAN.read_bytes())
 for x in plan["files"]:
  p=STAGE/x["path"];req(p.stat().st_size==x["bytes"] and sha(p)==x["sha256"],"original donor changed")
 for x in plan["exact_engine_dependencies"]:req(sha(Path(x["path"]))==x["sha256"],"exact engine original changed")
 return plan
def atom(x):
 if isinstance(x,u.Object):return x.get_path_name()
 if isinstance(x,u.LinearColor):return [x.r,x.g,x.b,x.a]
 if isinstance(x,u.Vector):return [x.x,x.y,x.z]
 if isinstance(x,u.Vector2D):return [x.x,x.y]
 if isinstance(x,(str,int,float,bool))or x is None:return x
 return str(x)
def props(o):
 result={}
 for k in ("parameter_name","collection","material_function","texture","desc","input_name","output_name","input_type","use_preview_value_as_default","preview_value","default_value","const_a","const_b","const_x","const_y","constant","period","r","g","b","a","coordinate_index","utiling","vtiling","code","output_type","sampler_type","const_coordinate","speed_x","speed_y","center_x","center_y","rotation_speed","transform_source_type","transform_type","transform_position_source","transform_position_type","world_position_shader_offset"):
  try:result[k]=atom(o.get_editor_property(k))
  except Exception:pass
 return result
def inspect(lib,p):
 f=u.load_asset(p);req(isinstance(f,u.MaterialFunction),"actual original native function")
 rows={}
 for n in lib.get_material_function_expressions(f):
  names=list(lib.get_material_expression_input_names(n));src=list(lib.get_inputs_for_material_function_expression(f,n));outs=list(lib.get_input_node_output_names_for_material_expression(n))
  req(len(names)==len(src)==len(outs),"exact native function pins")
  row=dict(type=n.get_class().get_name(),properties=props(n),edges=[dict(input=str(k),source=v.get_path_name()if v else None,output=str(o))for k,v,o in zip(names,src,outs)])
  if isinstance(n,u.MaterialExpressionNamedRerouteUsage):
   decl=lib.get_named_reroute_declaration(n);req(decl,"actual named reroute");row["named_declaration"]=decl.get_path_name()
  rows[n.get_path_name()]=row
 req(rows,"actual native function expressions")
 return dict(package=p,nodes=rows)
def main():
 req(os.environ.get("STUDIO_PN_GRASS12_WIND_GRAPH_REVIEW")=="1" and Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==STAGE and OUT.is_dir() and not (OUT/"NativeGraph.json").exists(),"isolated read-only source scope")
 plan=check();packages=[x["path"].removeprefix("Content/").removesuffix(".uasset")for x in plan["files"]];paths=["/Game/"+s for s in packages]+[x["package"]for x in plan["exact_engine_dependencies"]];selected=[]
 for name in FUNCTIONS:
  found=[p for p in paths if p.rsplit("/",1)[1]==name];req(len(found)==1,"exact original function "+name);selected.extend(found)
 lib=u.MaterialEditingLibrary;rows=[inspect(lib,p)for p in selected]
 m=u.load_asset("/Game/PN_FoliageCollection/Materials/PN_WindParameters");req(isinstance(m,u.MaterialParameterCollection),"actual original wind MPC")
 params={str(x.get_editor_property("parameter_name")):float(x.get_editor_property("default_value"))for x in m.get_editor_property("scalar_parameters")}
 req(params=={"WindDirection":0.,"WindStrength":1.},"actual vendor wind collection schema")
 checks=[r for f in rows for r in f["nodes"].values() if r["properties"].get("parameter_name")in params and "CollectionParameter"in r["type"]]
 req({r["properties"]["parameter_name"]for r in checks}==set(params),"actual original wind MPC function nodes")
 check()
 with (OUT/"NativeGraph.json").open("x",encoding="utf8")as f:json.dump(dict(status="ACTUAL_GRASS12_ORIGINAL_WIND_FUNCTIONS_PENDING_UNIT_AND_GPU_MOTION",functions=rows,wind_mpc=m.get_path_name(),actual_wind_defaults=params,original_packages_unchanged=True,owner_wind_bound=False,actual_render_motion=False,release_eligible=False),f)
 u.log("STUDIO_PN_GRASS12_WIND_GRAPH COMPLETE functions="+str(len(rows))+" owner_bound=0 motion=0")
if __name__=="__main__":main()
