"""Actual continuous mixed forest walk: no screenshot-only qualification."""
import hashlib,math,re,struct
from pathlib import Path
def req(ok,why):
 if not ok:raise ValueError(why)
def fields(line):return dict(re.findall(r"(\w+)=([^\s]+)",line))
def vec(s):return tuple(map(float,s.split(",")))
def yaw(a,b):return abs((a-b+180)%360-180)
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
 oak_near=False;mixed=False
 for i in range(count):
  q=res[i];ss=sources[i]
  req(len(ss)==int(q["source_count"]),"Exact actual registered source count")
  oak=any("SK_English_Oak_Forest_01_A" in k for k in ss);spruce=any("Norway_Spruce" in k for k in ss);aspen=any("European_Aspen" in k for k in ss)
  oak_near|=oak and float(q["nearest_oak_m"])<=15.;mixed|=oak and spruce and aspen
  eye=vec(shots[i,0]["eye_cm"]);forward=vec(shots[i,0]["aim"]);w=float(shots[i,0]["walked_m"])
  if i:req(w>float(shots[i-1,0]["walked_m"]),"Actual station travel must increase")
  for v in range(7):
   a=shots[i,v];rot=vec(a["aim"]);req(math.dist(eye,vec(a["eye_cm"]))<=8. and abs(float(a["fov"])-float(shots[i,0]["fov"]))<=.03 and abs(float(a["walked_m"])-w)<=.08,"Native same-station camera or pawn mismatch")
   req(a["buffer"]==("Lit" if v<4 else "SceneDepthWorldUnits"),"Actual depth owner")
   bearing=v if v<4 else v-4
   req(abs(rot[0]-(60 if bearing==3 else 0))<=.15 and yaw(rot[1],forward[1]+(180 if bearing==1 else 90 if bearing==2 else 0))<=.15,"Eye bearings/upward canopy distinct")
   if v>=4:req(math.dist(vec(a["eye_cm"]),vec(shots[i,bearing]["eye_cm"]))<=.25 and math.dist(vec(a["aim"]),vec(shots[i,bearing]["aim"]))<=.15,"Matched Lit/depth eye pose")
   req(images[i,v]["size"]==images[0,0]["size"],"Actual raster dimensions consistent")
 req(oak_near and mixed,"Actual mixed Oak/spruce/aspen route opportunity absent")
 return dict(status="ACTUAL_CONTINUOUS_MIXED_FOREST_WALK_PENDING_OPTICAL_REVIEW",planned_m=length,walked_m=actual,stations=count,actual_registered_mixed=True,actual_near_oak=True,source_rows=sources,station_rows=res,images={f"{i}:{v}":x for (i,v),x in images.items()},depth_visualization_only=True,linear_metric_depth_qualified=False,optical_sightline_contrast_qualified=False,release_eligible=False)
