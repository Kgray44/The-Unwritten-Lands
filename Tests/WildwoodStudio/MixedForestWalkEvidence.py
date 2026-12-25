"""Actual continuous mixed forest walk: no screenshot-only qualification."""
import hashlib,math,re,struct
from pathlib import Path
def req(ok,why):
 if not ok:raise ValueError(why)
def fields(line):return dict(re.findall(r"(\w+)=([^\s]+)",line))
def vec(s):return tuple(map(float,s.split(",")))
def yaw(a,b):return abs((a-b+180)%360-180)
# The isolated walk uses the actual neutral first-person rig, not a pinhole
# rotated about its own screen origin. ExplorerGear.h EyeLead=30 cm and
# FreeGazeCamera.cpp RigEye=Here+Up*EyeZ+Forward*Reach, with Forward yaw-only.
# Verify this exact full reach relative to the seated station; never increase
# the old 8 cm tolerance to accommodate the 60 cm opposite-view eye travel.
RIG_LEAD_CM=30.
RIG_PIVOT_TOL_CM=.25
def rig_pivot(shot,station):
 eye=vec(shot['eye_cm']);aim=vec(shot['aim']);xy=vec(station['xy'])
 req(len(eye)==3 and len(aim)==3 and len(xy)==2 and all(math.isfinite(x)for x in eye+aim+xy),'Finite actual neutral first-person camera/seat')
 a=math.radians(aim[1]);pivot=(eye[0]-RIG_LEAD_CM*math.cos(a),eye[1]-RIG_LEAD_CM*math.sin(a),eye[2])
 seat_error=math.dist(pivot[:2],tuple(t*100. for t in xy))
 req(seat_error<=RIG_PIVOT_TOL_CM,'Actual yaw-relative camera rig differs from seated station')
 return pivot,seat_error
def inspect(raw,folder):
 points={};segments={};res={};sources={};shots={};images={};commit=None;end=None
 for line in raw.splitlines():
  if "STUDIO_MIXED_WALK_" not in line:continue
  x=fields(line)
  if "STUDIO_MIXED_WALK_PLANS " in line or "STUDIO_MIXED_WALK_SEARCH " in line:continue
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
   k=(int(x["station"]),int(x["view"]));req(k not in shots and x["first_person"]=="1" and 115<=float(x["eye_height_cm"])<=215,"Actual native eye-level scope");shots[k]=x
  elif "STUDIO_MIXED_WALK_IMAGE " in line:
   k=(int(x["station"]),int(x["view"]));req(k in shots and k not in images and int(x["completion_frame"])>int(shots[k]["frame"]) and int(x["bytes"])>8192,"Actual completed native raster")
   p=Path(folder)/f"MixedWalk{k[0]:02d}View{k[1]}.png";b=p.read_bytes();req(len(b)==int(x["bytes"]) and b[:8]==b"\x89PNG\r\n\x1a\n","Exact actual PNG")
   images[k]={"sha256":hashlib.sha256(b).hexdigest(),"size":struct.unpack(">II",b[16:24])}
  elif "STUDIO_MIXED_WALK_PASS " in line:req(end is None,"Duplicate actual terminal");end=x
  else:raise ValueError("Unexpected actual mixed walk record")
 req(commit and end and commit["initial_relocations"]=="1" and commit["post_commit_relocations"]==end["post_commit_relocations"]=="0" and end["release"]=="0","Actual committed no-relocation world walk")
 count=int(end["stations"]);length=float(commit["planned_m"]);actual=float(end["walked_m"])
 req(200<=length<=300 and 200<=actual<=300 and count>=7 and int(end["owner_events"])>=100,"Actual continuous distance/stations")
 req(len(points)==int(commit["points"]) and len(segments)==len(points)-1==int(end["legs"]),"Actual complete committed legs")
 req(abs(sum(math.dist(points[i],points[i+1])for i in range(len(points)-1))-length)<.01,"Exact planned path length")
 for i,x in segments.items():
  req(math.dist(vec(x["from"]),points[i])<=1.3 and math.dist(vec(x["to"]),points[i+1])<.01,"Actual segment differs from committed route")
 req(set(res)==set(sources)==set(range(count)) and set(shots)==set(images)=={(i,v)for i in range(count)for v in range(7)},"Exact complete eye/canopy/depth captures")
 oak_near=False;mixed=False;camera_model={}
 for i in range(count):
  q=res[i];ss=sources[i]
  req(len(ss)==int(q["source_count"]),"Exact actual registered source count")
  oak=any("SK_English_Oak_Forest_01_A" in k for k in ss);spruce=any("Norway_Spruce" in k for k in ss);aspen=any("European_Aspen" in k for k in ss)
  oak_near|=oak and float(q["nearest_oak_m"])<=15.;mixed|=oak and spruce and aspen
  eye=vec(shots[i,0]["eye_cm"]);pivot,seat_error=rig_pivot(shots[i,0],q);forward=vec(shots[i,0]["aim"]);w=float(shots[i,0]["walked_m"]);model={"max_pivot_delta_cm":0.,"max_station_error_cm":seat_error,"max_raw_eye_delta_cm":0.,"max_matched_lit_depth_eye_delta_cm":0.}
  if i:req(w>float(shots[i-1,0]["walked_m"]),"Actual station travel must increase")
  for v in range(7):
   a=shots[i,v];rot=vec(a["aim"]);other,error=rig_pivot(a,q);drift=math.dist(pivot,other);raw_eye_delta=math.dist(eye,vec(a['eye_cm']))
   req(drift<=RIG_PIVOT_TOL_CM and abs(float(a["fov"])-float(shots[i,0]["fov"]))<=.03 and abs(float(a["walked_m"])-w)<=.08,"Native same-station yaw-relative rig or pawn mismatch")
   model['max_pivot_delta_cm']=max(model['max_pivot_delta_cm'],drift);model['max_station_error_cm']=max(model['max_station_error_cm'],error);model['max_raw_eye_delta_cm']=max(model['max_raw_eye_delta_cm'],raw_eye_delta)
   req(a["buffer"]==("Lit" if v<4 else "SceneDepthWorldUnits"),"Actual depth owner")
   bearing=v if v<4 else v-4
   req(abs(rot[0]-(60 if bearing==3 else 0))<=.15 and yaw(rot[1],forward[1]+(180 if bearing==1 else 90 if bearing==2 else 0))<=.15,"Eye bearings/upward canopy distinct")
   if v>=4:
    matched_eye=math.dist(vec(a["eye_cm"]),vec(shots[i,bearing]["eye_cm"]))
    req(matched_eye<=.25 and math.dist(vec(a["aim"]),vec(shots[i,bearing]["aim"]))<=.15,"Matched Lit/depth eye pose")
    model['max_matched_lit_depth_eye_delta_cm']=max(model['max_matched_lit_depth_eye_delta_cm'],matched_eye)
   req(images[i,v]["size"]==images[0,0]["size"],"Actual raster dimensions consistent")
  camera_model[i]=model
 req(oak_near and mixed,"Actual mixed Oak/spruce/aspen route opportunity absent")
 return dict(status="ACTUAL_CONTINUOUS_MIXED_FOREST_WALK_PENDING_OPTICAL_REVIEW",planned_m=length,walked_m=actual,stations=count,actual_registered_mixed=True,actual_near_oak=True,source_rows=sources,station_rows=res,images={f"{i}:{v}":x for (i,v),x in images.items()},camera_model={"neutral_eye_lead_cm":RIG_LEAD_CM,"max_pivot_tolerance_cm":RIG_PIVOT_TOL_CM,"per_station":camera_model},depth_visualization_only=True,linear_metric_depth_qualified=False,optical_sightline_contrast_qualified=False,release_eligible=False)
