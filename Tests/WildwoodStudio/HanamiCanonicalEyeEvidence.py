"""Actual independent Hanami walk + explicit canonical diagnostic eye. No player-camera or optical release claim."""
import hashlib,math,re,struct
from pathlib import Path
from PIL import Image
from MixedForestWalkEvidence import rig_pivot,RIG_LEAD_CM,RIG_PIVOT_TOL_CM
def req(ok,why):
 if not ok:raise ValueError(why)
def fields(line):return dict(re.findall(r"(\w+)=([^\s]+)",line))
def vec(s):return tuple(map(float,s.split(",")))
def yaw(a,b):return abs((a-b+180)%360-180)
RUNTIME_PARENT="/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MasterMaterials/MA_Foliage_Trees.MA_Foliage_Trees"
def runtime_yoshino_surface(source):
 return source["exact_slot_paths"]==source["migrated_runtime_parent_readback"]=="1" and source["bark_parent"]==source["foliage_parent"]==RUNTIME_PARENT and source["bark_blend"]==source["foliage_blend"]=="0" and source["bark_two_sided"]=="0" and source["foliage_two_sided"]=="1" and all(int(source[k+"_shading_mask"])>0 and 0<=float(source[k+"_opacity_clip"])<=1 for k in ("bark","foliage"))
def runtime_petal_surface(x):
 return x["two_sided"]==x["approved_source_geometry"]==x["exact_material_slot"]==x["migrated_runtime_parent_readback"]=="1" and x["material_parent"]==RUNTIME_PARENT and x["blend"]=="1" and int(x["shading_mask"])>0 and 0<=float(x["opacity_clip"])<=1
def inspect_primary(p,row,shot):
 import numpy as np
 b=p.read_bytes()
 req(len(b)==1280*720*4,"Actual complete R32 primary pixel bytes")
 req(row["main"]==row["lit"]==row["device_r32"]=="1" and vec(row["size"])==(1280,720),"Actual main Lit primary renderer identity")
 req(int(row["render_frame"])>0 and int(row["id"])==int(row["station"])*3+int(row["view"])-3,"Actual unique request identity")
 pitch,yaw_deg,_=map(math.radians,vec(shot["aim"]))
 direction=(math.cos(pitch)*math.cos(yaw_deg),math.cos(pitch)*math.sin(yaw_deg),math.sin(pitch))
 req(math.dist(vec(row["eye"]),vec(shot["eye_cm"]))<=.25 and math.dist(vec(row["direction"]),direction)<=.002 and abs(float(row["fov"])-float(shot["fov"]))<=.1,"Actual main render camera match")
 raw=np.frombuffer(b,dtype="<f4")
 req(np.all(np.isfinite(raw)) and np.min(raw)>=0 and np.max(raw)<=1,"Actual valid reversed device depth")
 hit=raw>0
 req(np.count_nonzero(hit)>=1280*720*.01,"Actual non-clear scene depth pixels")
 z=np.asarray(vec(row["z"]));req(z.size==4 and np.all(np.isfinite(z)),"Actual inverse device depth coefficients")
 d=raw[hit].astype(np.float64);denom=d*z[2]-z[3]
 req(np.all(denom>0),"Actual reconstructible view-space depth")
 cm=d*z[0]+z[1]+1/denom
 req(np.all(np.isfinite(cm)) and np.min(cm)>0,"Actual positive finite depth cm")
 q=np.percentile(cm,[1,10,50,90,99])
 req(q[-1]-q[0]>=10 and np.unique(raw[hit]).size>4,"Actual nonuniform geometry depth")
 return {"sha256":hashlib.sha256(b).hexdigest(),"size":(1280,720),"render_frame":int(row["render_frame"]),"device_clear_fraction":float(1-hit.mean()),"linear_view_depth_cm_percentiles_1_10_50_90_99":q.tolist(),"actual_inverse_device_z":z.tolist(),"source":"primary_lit_scene_depth_r32"}
def canonical_pose(shot,anchor):
 eye=vec(shot["eye_cm"]);aim=vec(shot["aim"]);pivot=vec(anchor["pivot_cm"]);lead=float(anchor["lead_cm"])
 yaw_rad=math.radians(aim[1]);expected=(pivot[0]+lead*math.cos(yaw_rad),pivot[1]+lead*math.sin(yaw_rad),pivot[2])
 req(shot["first_person"]=="0" and shot["diagnostic_eye"]=="1" and math.dist(eye,expected)<=RIG_PIVOT_TOL_CM,"Actual independent diagnostic camera pose, not player view")
 return (eye[0]-lead*math.cos(yaw_rad),eye[1]-lead*math.sin(yaw_rad),eye[2]),math.dist(eye,expected)
def canonical_anchor(x,nominal,observed):
 req(all(x[k]=="1"for k in ("source_collision","actual_ground","diagnostic_camera"))and x["water"]==x["pawn_relocated"]=="0","Actual canonical anchor physical source")
 seat,pivot=vec(x["seat_cm"]),vec(x["pivot_cm"]);floor=float(x["floor_cm"]);half=float(x["half_cm"]);base=float(x["base_eye_cm"])
 req(math.dist(vec(x["nominal"]),nominal)<=.00001 and math.dist(vec(x["actual_pawn"]),observed)<=.00001 and math.dist(nominal,observed)<=.75,"Actual nominal route and independently arrived player")
 req(math.dist(seat[:2],tuple(v*100 for v in nominal))<=.01 and abs(seat[2]-112-floor)<=3.,"Actual exact seat floor origin")
 req(half>0 and 0<base<=half-2 and float(x["lead_cm"])==RIG_LEAD_CM and abs(float(x["fov"])-90.)<=.03,"Actual neutral standing camera source rig")
 req(math.dist(pivot,(seat[0],seat[1],floor+half+base))<=.001,"Actual deterministic diagnostic pivot")
 return True
def inspect(raw,folder,petal_trial=False,primary_depth=False,bloom_pockets=None):
 req(primary_depth,"Canonical diagnostic requires actual primary depth")
 anchors=[fields(l)for l in raw.splitlines()if "STUDIO_HANAMI_CANONICAL_STATION "in l]
 req(len(anchors)==5 and [int(q["station"])for q in anchors]==list(range(5)),"Actual exact five diagnostic station anchors")
 points={};segments={};res={};sources={};shots={};images={};commit=None;end=None
 depth_rows={}
 for line in raw.splitlines():
  if "STUDIO_HANAMI_PRIMARY_DEPTH " in line:
   x=fields(line);k=(int(x["station"]),int(x["view"]))
   req(primary_depth and k not in depth_rows and 4<=k[1]<7,"Only exact requested primary depth records");depth_rows[k]=x
 req(not primary_depth or set(depth_rows)=={(i,v)for i in range(5)for v in range(4,7)},"Exact complete 15 primary depth readbacks")
 for line in raw.splitlines():
  if "STUDIO_MIXED_WALK_" not in line:continue
  x=fields(line)
  if "STUDIO_MIXED_WALK_PLANS " in line:continue
  if "STUDIO_MIXED_WALK_COMMIT " in line:req(commit is None,"Duplicate walk commitment");commit=x
  elif "STUDIO_MIXED_WALK_POINT " in line:
   i=int(x["index"]);req(commit is not None and i==len(points),"Actual committed plan points");points[i]=vec(x["xy"])
  elif "STUDIO_MIXED_WALK_SEGMENT " in line:
   i=int(x["index"]);req(i==len(segments) and int(x["actual_capsule_samples"])>=math.ceil(float(x["required_cm"])/25),"Native segment order or real capsule evidence");segments[i]=x
  elif "STUDIO_MIXED_WALK_SOURCE " in line:
   i=int(x["eye_station"]);k=x["source"];s=sources.setdefault(i,{})
   req(k not in s and x["actual_registered"]=="1" and int(x["instances"])>0,"Actual source owner");s[k]=int(x["instances"])
  elif "STUDIO_MIXED_WALK_RESIDENT " in line:
   i=int(x["station"]);req(i not in res and int(x["near"])>0 and int(x["far"])>0 and x["ground"]=="1","Actual station resident ground");res[i]=x
  elif "STUDIO_MIXED_WALK_SHOT " in line:
   k=(int(x["station"]),int(x["view"]));req(k not in shots and x["first_person"]=="0" and x["diagnostic_eye"]=="1" and 115<=float(x["eye_height_cm"])<=215,"Actual native eye-level scope");shots[k]=x
  elif "STUDIO_MIXED_WALK_IMAGE " in line:
   k=(int(x["station"]),int(x["view"]));req(k in shots and k not in images and int(x["completion_frame"])>int(shots[k]["frame"]) and int(x["bytes"])>8192,"Actual completed native raster")
   if primary_depth and 4<=k[1]<7:
    p=Path(folder)/f"HanamiWalk{k[0]:02d}View{k[1]}.r32"
    req(int(x["bytes"])==1280*720*4,"Exact actual raw byte count")
    images[k]=inspect_primary(p,depth_rows[k],shots[k]);continue
   p=Path(folder)/f"HanamiWalk{k[0]:02d}View{k[1]}.png";b=p.read_bytes();req(len(b)==int(x["bytes"]) and b[:8]==b"\x89PNG\r\n\x1a\n","Exact actual PNG")
   with Image.open(p) as im:
    req(im.size==(1280,720),"Actual requested viewport dimensions")
    extrema=im.convert("RGB").getextrema();req(max(hi-lo for lo,hi in extrema)>4,"Blank or uniform native raster")
   images[k]={"sha256":hashlib.sha256(b).hexdigest(),"size":struct.unpack(">II",b[16:24])}
  elif "STUDIO_MIXED_WALK_PASS " in line:req(end is None,"Duplicate actual terminal");end=x
  else:raise ValueError("Unexpected actual mixed walk record")
 req(commit and end and commit["initial_relocations"]=="1" and commit["post_commit_relocations"]==end["post_commit_relocations"]=="0" and end["release"]=="0","Actual committed no-relocation world walk")
 req(end["depth_visualization_only"]==("0" if primary_depth else "1"),"Actual native depth route mode")
 count=int(end["stations"]);length=float(commit["planned_m"]);actual=float(end["walked_m"])
 req(28<=length<=120 and .90*length<=actual<=1.10*length and count==5 and int(end["owner_events"])>=40,"Actual continuous five-station route distance")
 req(len(points)==int(commit["points"]) and len(segments)==len(points)-1==int(end["legs"]),"Actual complete committed legs")
 req(abs(sum(math.dist(points[i],points[i+1])for i in range(len(points)-1))-length)<.01,"Exact planned path length")
 for i,x in segments.items():
  req(math.dist(vec(x["from"]),points[i])<=1.3 and math.dist(vec(x["to"]),points[i+1])<.01,"Actual segment differs from committed route")
 req(set(res)==set(sources)==set(range(count)) and set(shots)==set(images)=={(i,v)for i in range(count)for v in range(8)},"Exact complete eye/canopy/depth captures")
 transport={}
 for line in raw.splitlines():
  if "STUDIO_HANAMI_CANONICAL_TRANSPORT " not in line:continue
  x=fields(line);k=(int(x["station"]),int(x["view"]))
  req(k not in transport and k in shots,"Unique actual canonical render transport evidence")
  shot=shots[k];pitch,yaw_deg,_=map(math.radians,vec(shot["aim"]))
  direction=(math.cos(pitch)*math.cos(yaw_deg),math.cos(pitch)*math.sin(yaw_deg),math.sin(pitch))
  render=int(x["render_frame"]);request=int(x["request_frame"])
  req(x["fixed"]==x["main"]==x["lit"]=="1" and abs(float(x["ev"])+4.614979)<=.00001 and request==int(shot["frame"]) and 0<=request-render<=8 and render>0 and math.dist(vec(x["eye"]),vec(shot["eye_cm"]))<=.10001 and math.dist(vec(x["direction"]),direction)<=.002001 and abs(float(x["fov"])-float(shot["fov"]))<=.03001,"Actual main render family fixed-EV camera parity")
  transport[k]=x
 req(set(transport)==set(shots),"Every actual canonical shot requires its own rendered fixed-EV camera witness")
 cherry_stations=[];mixed=False;camera_model={}
 for i in range(count):
  q=res[i];ss=sources[i]
  req(len(ss)==int(q["source_count"]),"Exact actual registered source count")
  cherry=any(k=="/Game/Megaplant_Library/Tree_Yoshino_Cherry/Tree_Yoshino_Cherry_01/SK_Yoshino_Cherry_01_A.SK_Yoshino_Cherry_01_A" for k in ss)
  spruce=any("Norway_Spruce" in k for k in ss);aspen=any("European_Aspen" in k for k in ss)
  if cherry and float(q["nearest_oak_m"])<=15.:cherry_stations.append(i)
  mixed|=cherry and (spruce or aspen)
  anchor=anchors[i];req(int(anchor["frame"])<int(shots[i,0]["frame"]) and int(anchor["leg"])==i and canonical_anchor(anchor,points[i],vec(q["xy"])),"Exact actual reference station identity");eye=vec(shots[i,0]["eye_cm"]);pivot,seat_error=canonical_pose(shots[i,0],anchor);forward=vec(shots[i,0]["aim"]);w=float(shots[i,0]["walked_m"]);model={"max_pivot_delta_cm":0.,"max_station_error_cm":seat_error,"max_raw_eye_delta_cm":0.,"max_matched_lit_depth_eye_delta_cm":0.}
  if i:req(w>float(shots[i-1,0]["walked_m"]),"Actual station travel must increase")
  for v in range(8):
   a=shots[i,v];rot=vec(a["aim"]);other,error=canonical_pose(a,anchor);drift=math.dist(pivot,other);raw_eye_delta=math.dist(eye,vec(a["eye_cm"]))
   req(drift<=RIG_PIVOT_TOL_CM and abs(float(a["fov"])-float(shots[i,0]["fov"]))<=.03 and abs(float(a["walked_m"])-w)<=.08,"Native same-station yaw-relative rig or pawn mismatch")
   model["max_pivot_delta_cm"]=max(model["max_pivot_delta_cm"],drift);model["max_station_error_cm"]=max(model["max_station_error_cm"],error);model["max_raw_eye_delta_cm"]=max(model["max_raw_eye_delta_cm"],raw_eye_delta)
   req(a["buffer"]==("Lit" if v<4 or v==7 else ("PrimaryDeviceDepthR32" if primary_depth else "SceneDepthWorldUnits")),"Actual depth owner")
   bearing=0 if v==7 else v if v<4 else v-4
   req(abs(rot[0]-(-58 if v==7 else 60 if bearing==3 else 0))<=.15 and yaw(rot[1],forward[1]+(180 if bearing==1 else 90 if bearing==2 else 0))<=.15,"Eye bearings/upward canopy distinct")
   if 4<=v<7:
    matched_eye=math.dist(vec(a["eye_cm"]),vec(shots[i,bearing]["eye_cm"]));req(matched_eye<=.25 and math.dist(vec(a["aim"]),vec(shots[i,bearing]["aim"]))<=.15,"Matched Lit/depth eye pose");model["max_matched_lit_depth_eye_delta_cm"]=max(model["max_matched_lit_depth_eye_delta_cm"],matched_eye)
   req(images[i,v]["size"]==images[0,0]["size"],"Actual raster dimensions consistent")
  camera_model[i]=model
 if primary_depth:
  frames=[images[i,v]["render_frame"]for i in range(5)for v in range(4,7)]
  req(frames==sorted(set(frames)),"Actual distinct ordered primary render frames")
 req({1,2}.issubset(cherry_stations) and mixed,"Actual nearby native Yoshino at grove/bank and mixed woodland absent")
 def records(marker):return [fields(l) for l in raw.splitlines() if marker+" " in l]
 def one(marker):
  rows=records(marker);req(len(rows)==1,"Exact actual marker "+marker);return rows[0]
 plan=one("STUDIO_HANAMI_NATIVE_PLAN");geo=one("STUDIO_HANAMI_GEOGRAPHY_PLAN");native=one("STUDIO_HANAMI_NATIVE_WALK_PASS");source=one("STUDIO_HANAMI_YOSHINO_SOURCE")
 req(geo["revision"]=="3" and float(geo["lake_depth_m"])>.08 and geo["island_dry_sample"]=="1" and native["stations"]=="5" and native["post_commit_relocations"]=="0" and native["release"]=="0","Exact actual versioned route/geography")
 req(source["bones"]=="1958" and source["groups"]=="3" and runtime_yoshino_surface(source) and source["source"].endswith("SK_Yoshino_Cherry_01_A.SK_Yoshino_Cherry_01_A"),"Exact native source geometry/rig and migrated runtime parent")
 for i,k in enumerate(("approach","grove","bank","grove","approach")):req(math.dist(vec(plan[k]),points[i])<.01,"Exact source committed geography point "+k)
 residents=records("STUDIO_HANAMI_RESIDENT");req(len(residents)==5 and {int(x["station"]) for x in residents}==set(range(5)),"Exact native Hanami station rows")
 for x in residents:
  i=int(x["station"]);req(int(x["cherry_count"])==int(res[i]["oak_count"]) and float(x["nearest_cherry_m"])==float(res[i]["nearest_oak_m"]) and int(x["near"])>0 and int(x["far"])>0,"Actual family count same owner")
 lighting=records("STUDIO_HANAMI_LIGHT")
 req(len(lighting)==5 and {int(x["station"]) for x in lighting}==set(range(5)) and all(all(x[k]=="1" for k in ("rt","rt_enable","lumen_hw","gi_method","vsm","fog")) and len(vec(x["values"]))==11 and all(math.isfinite(v) for v in vec(x["values"])) for x in lighting),"Actual hardware GI and physical light owner stations")
 perf=records("STUDIO_HANAMI_PERF")
 req(len(perf)==4 and {int(x["leg"]) for x in perf}==set(range(4)) and all(int(x["frames"])>=10 and 0<int(x["gpu_samples"])<=int(x["frames"]) and x["capture"]=="0" and float(x["wall_fps"])>0 and float(x["gpu_p99_ms"])>0 and int(x["graphics_budget_bytes"])>0 for x in perf),"Actual native movement-only CPU/GPU/memory samples")
 tex=records("STUDIO_HANAMI_TEXTURE");by_station={}
 suffixes={"T_Yoshino_Cherry_01_Foliage_CA","T_Yoshino_Cherry_01_Foliage_NT","T_Yoshino_Cherry_01_Bark_C","T_Yoshino_Cherry_01_Bark_NAH"}
 for x in tex:
  i=int(x["station"]);k=x["path"].rsplit(".",1)[-1];S=by_station.setdefault(i,{})
  req(k in suffixes and k not in S and x["actual_bound"]=="1" and x["default"]=="0" and x["forced"]=="0" and 0<int(x["resident"])<=int(x["available"]) and (x["fully"]=="1")== (int(x["resident"])==int(x["available"])),"Actual original source texture residency");S[k]=x
 for x in residents:
  i=int(x["station"]);
  if int(x["cherry_count"])>0:req(set(by_station.get(i,{}))==suffixes,"Actual four original texture sources "+str(i))
 fully=all(x["fully"]=="1" for x in tex)
 instances=records("STUDIO_HANAMI_YOSHINO_INSTANCE")
 indy_rows=records("STUDIO_HANAMI_INDY_ADULT_INSTANCE");indy_ids={}
 for x in indy_rows:
  req(x["native_scale"]==x["actual_pose"]==x["actual_registered"]==x["actual_root_seat"]==x["actual_trunk_query"]==x["research_only"]=="1" and x["root_ring"]=="8" and x["mesh_query"]=="0","Exact independent Indy physical row")
  val=(x["tile"],x["x_m"],x["y_m"],x["source"]);req(x["id"] not in indy_ids or indy_ids[x["id"]]==val,"Actual Indy stable source row");indy_ids[x["id"]]=val
 req(indy_ids and len(instances)>0,"Indy and original registered physical rows required")
 for x in instances:
  req(x["scale"]=="1" and x["actual_registered"]==x["actual_pose"]==x["actual_trunk_query"]=="1" and x["mesh_query"]=="0","Exact actual physical common cherry instance")
  if x["id"] in indy_ids:
   t=indy_ids[x["id"]];req((x["tile"],x["x_m"],x["y_m"])==t[:3] and "CherryBlossomTrees" in t[3] and abs(float(x["embed_m"])-.17)<1.e-6 and abs(float(x["proxy_half_cm"])-35)<.001 and abs(float(x["proxy_radius_cm"])-4)<.001,"Exact independently identified Indy root proxy")
  else:req(float(x["embed_m"])==float(source["embed_m"]) and abs(float(x["proxy_half_cm"])-100*float(source["proxy_half_m"]))<.001,"Exact actual original A physical cherry instance")
 req(set(indy_ids)<{x["id"]for x in instances},"Actual both adult identities and matching physical markers")
 unique={}
 for x in instances:
  key=x["id"];row=tuple(x[k] for k in ("tile","x_m","y_m","z_m","scale","proxy_radius_cm","proxy_half_cm","embed_m"))
  req(key not in unique or unique[key]==row,"Stable physical Yoshino ID changed on streaming");unique[key]=row
 water=records("STUDIO_HYDRAULIC_REGION");w={x["scene"]:x for x in water}
 req(set(w)=={"HanamiLakeCenter","HanamiFallsTop","HanamiFallsFoot","HanamiOutlet","HanamiBank"} and len(water)==5,"Exact actual registered water geography")
 for k,x in w.items():
  req(int(x["faces"])>=10 and int(x["wet_contacts"])>=4 and x["actual_section"]==x["material_abi"]=="1" and max(float(x["max_water_error_cm"]),float(x["max_ground_error_cm"]),float(x["max_contact_error_cm"]))<=1.5,"Actual water contact "+k)
  req(x["dry"]==("1" if k=="HanamiBank" else "0"),"Actual physical wet or dry "+k)
 dry=one("STUDIO_HANAMI_DRY_GEOGRAPHY");req(dry["scene"]=="IslandCrown" and dry["actual_collision"]==dry["actual_dry"]=="1" and float(dry["error_cm"])<=1.5 and dry["access_qualified"]=="0","Actual island dry geometry, not access")
 head=one("STUDIO_HANAMI_WATER_HEAD");req(float(head["head_m"])>=5. and head["actual_contact"]=="1" and head["flow_solved"]=="0","Actual source stage head, not discharge")
 section=one("STUDIO_HYDRAULIC_SECTION");roles=records("STUDIO_HYDRAULIC_ACTUAL_ROLE")
 req(section["actual_section"]==section["material_abi"]==section["source_indices"]=="1" and len(roles)==3 and sum(int(x["faces"]) for x in roles)==int(section["faces"]) and any(x["role"]=="rapid" and int(x["faces"])>0 for x in roles),"Actual complete registered hydraulic partition")
 petal_source=records("STUDIO_HANAMI_PETAL_SOURCE");petal_tiles=records("STUDIO_HANAMI_PETAL_GROUND_TILE");petal_stations=records("STUDIO_HANAMI_PETAL_STATION")
 bloom_rows=records("STUDIO_HANAMI_BLOOM_POCKET_TILE");bloom_admissions=records("STUDIO_HANAMI_BLOOM_POCKETS")
 if bloom_pockets is not None:
  req(petal_trial and bloom_pockets in ("control","candidate") and len(bloom_admissions)==1,"Explicit original petal bloom fixture")
  arm=bloom_admissions[0];candidate=int(bloom_pockets=="candidate")
  req(int(arm["candidate"])==candidate and int(arm["reserve_per_tree"])==4096 and int(arm["legacy_tile_cap"])==2048 and int(arm["candidate_tile_cap"])==4096 and int(arm["resident_parent_cap"])==9 and arm["same_ground_contact_owner"]==arm["initial_game_prior"]==arm["async"]=="1" and arm["measured_shedding"]==arm["carpet_source"]==arm["release"]=="0","Exact bounded bloom scope")
  req(bloom_rows and all(int(x["candidate"])==candidate and 0<=int(x["actual_core"])<=int(x["actual"]) and 0<=int(x["actual_pockets"])<=int(x["source_pockets"]) and 0<=int(x["resident_parent_tiles"])<=9 and x["biological_stock"]==x["release"]=="0" and x["actual_native_pose"]==x["actual_terrain_support"]=="1" and float(x["source_projected_m2"])>=0. and float(x["peak_core_source_projection"])>=0. for x in bloom_rows),"Actual native bloom pocket registration")
  if candidate:req(sum(int(x["actual_core"]) for x in bloom_rows)>=500 and max(float(x["peak_core_source_projection"]) for x in bloom_rows)>=.05,"Actual finite source-projected pocket concentration, optics separate")
  else:req(all(int(x["actual_core"])==int(x["actual_pockets"])==0 for x in bloom_rows),"Control has no introduced bloom core")
 else:req(not bloom_rows and not bloom_admissions,"Unrequested bloom pocket fixture")
 petal_cap=4096 if bloom_pockets=="candidate" else 2048
 if petal_trial:
  req(len(petal_source)==3 and {int(x["variant"]) for x in petal_source}=={0,1,2} and len({x["material"] for x in petal_source})==1 and all(runtime_petal_surface(x) and 1.3<=float(x["rendered_maximum_cm"])<=1.51 and float(x["scale"])==.48 and abs(float(x["rendered_maximum_cm"])-.48*float(x["native_maximum_cm"]))<.00001 for x in petal_source),"Actual three real loose petal assets and surface")
  req(petal_tiles and any(int(x["actual"])>0 for x in petal_tiles) and all(x["initial_game_prior"]==x["actual_registered"]==x["actual_terrain_support"]=="1" and x["measured_prior_shed"]==x["airborne"]==x["harvestable"]=="0" and int(x["reserve_per_tree"])==4096 and int(x["cap"])==petal_cap and float(x["scale"])==.48 and 0<=int(x["actual"])<=int(x["planned"])<=petal_cap for x in petal_tiles),"Actual finite registered historical-prior ground petals")
  by_tile={}
  for x in petal_tiles:
   key=x["tile"];value=(x["actual"],x["planned"],x["id_digest"],x["sources"])
   req(key not in by_tile or by_tile[key]==value,"Ground petal stable signed tile changed after residency");by_tile[key]=value
  req(len(petal_stations)==5 and {int(x["station"]) for x in petal_stations}==set(range(5)) and all(x["initial_game_prior"]=="1" and x["airborne"]=="0" and x["optical_pending"]=="1" for x in petal_stations) and all(int(x["near"])>0 for x in petal_stations if int(x["station"]) in (1,2)),"Actual station deposit presence, not inferred optical")
 else:req(not petal_source and not petal_tiles and not petal_stations,"Unrequested petal trial")
 return dict(status="ACTUAL_HANAMI_MAPPED_WORLD_WALK_PENDING_OPTICAL_REVIEW",planned_m=length,walked_m=actual,stations=count,actual_registered_mixed=True,actual_near_cherry_stations=cherry_stations,actual_unique_cherry_geometry=len(unique),actual_unique_indy_geometry=len(indy_ids),actual_unique_original_A_geometry=len(unique)-len(indy_ids),source_rows=sources,station_rows=res,images={f"{i}:{v}":x for (i,v),x in images.items()},depth_visualization_only=not primary_depth,linear_metric_depth_qualified=False,camera_model={"actual_player_camera":False,"actual_diagnostic_eye":True,"actual_fixed_ev_transport_frames":{f"{i}:{v}":x for (i,v),x in transport.items()},"canonical_station_anchors":anchors,"neutral_eye_lead_cm":RIG_LEAD_CM,"max_pivot_tolerance_cm":RIG_PIVOT_TOL_CM,"per_station":camera_model},actual_primary_device_depth=primary_depth,actual_linear_view_depth_reconstructed=primary_depth,actual_water_geometry=w,actual_dry_island=dry,actual_water_head=head,actual_hydraulic_section=section,actual_hydraulic_roles=roles,actual_hardware_lighting=lighting,actual_movement_performance=perf,actual_original_texture_residency=tex,actual_yoshino_runtime_surface=source,original_material_graph_claimed=False,all_cherry_textures_fully_resident=fully,boat_route_qualified=False,initial_ground_petal_registration=petal_trial,initial_ground_petal_source=petal_source,initial_ground_petal_tiles=petal_tiles,initial_ground_petal_stations=petal_stations,actual_bloom_pocket_admission=bloom_admissions,actual_bloom_pocket_tiles=bloom_rows,petals_qualified=False,optical_sightline_contrast_qualified=False,release_eligible=False)
