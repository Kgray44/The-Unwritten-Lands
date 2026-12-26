"""Independent automatic-eye receipt, not the existing fixed-route acceptance.
Run the ordinary physical route gate separately; no fixed exposure row is made up.
"""
from pathlib import Path
import hashlib,math,statistics
from PIL import Image
from HanamiCanonicalEyeEvidence import req,fields,vec,inspect_primary,canonical_anchor,canonical_pose

LIT={0,1,2,3,7}
def rows(raw,marker):return [fields(x) for x in raw.splitlines() if marker+" " in x]
def key(x):return int(x["station"]),int(x["view"])
def unique(raw,marker,expected):
 a=rows(raw,marker);b={key(x):x for x in a};req(len(a)==len(b) and set(b)==expected,"Exact actual "+marker);return b
def window(samples,receipt):
 s=samples[-12:];req(len(s)==12 and int(receipt["samples"])==12,"Twelve fresh measured history samples")
 eye=[int(x["eye_frame"])for x in s];scene=[int(x["scene_frame"])for x in s];time=[float(x["time"])for x in s]
 req(eye==sorted(set(eye)) and scene==sorted(set(scene)) and all(0<=a-b<=10 for a,b in zip(eye,scene)),"Fresh actual monotonic render/scene histories")
 req(all(b-a>=.15-1e-7 for a,b in zip(time,time[1:])) and time[-1]-time[0]>=1.65-1e-6,"Actual bounded settle time")
 req(scene[0]==int(receipt["first_scene"]) and scene[-1]==int(receipt["last_scene"]),"Recorded exact accepted window")
 for x in s:
  req(x["fixed"]=="0" and x["hwgi"]==x["vsm"]=="1" and x["mode"]=="0" and int(x["method"]) in (0,1) and abs(float(x["highlight"])-.60)<.0001 and abs(float(x["shadow"])-.73)<.0001,"Actual engine auto/renderer policy")
  req(all(math.isfinite(float(x[k])) and float(x[k])>0 for k in ("exposure","luminance","raw_mid","eye_pre","scene_pre")),"Finite real eye and scene history")
 values={}
 for k,limit,label in (("exposure",1.10,"gain_ratio"),("luminance",1.20,"luminance_ratio"),("raw_mid",1.20,"raw_ratio")):
  a=sorted(float(x[k])for x in s);m=statistics.median(a);ratio=a[10]/a[1]
  req(ratio<=limit+1e-7 and math.isclose(float(receipt[k]),m,rel_tol=1e-7) and math.isclose(float(receipt[label]),ratio,rel_tol=1e-7),"Actual settled "+k)
  values[k]=m
 q=float(receipt["q"]);e=float(receipt["extended"]);req(q>0 and math.isfinite(q) and e in (0,1),"Actual lens calibration")
 lmax=.78/max(q,.01) if e else 1.
 ev=math.log2(1/(values["exposure"]*lmax))
 req(-10<=ev<=16 and abs(ev-float(receipt["derived_fixed_ev"]))<=1e-6 and receipt["fixed"]==receipt["release"]=="0","Derived equivalent fixed EV, not applied")
 return dict(**values,derived_fixed_ev=ev,first_scene=scene[0],last_scene=scene[-1],samples=s)
def inspect(raw,folder):
 expected={(i,v)for i in range(5)for v in range(8)};lit={(i,v)for i in range(5)for v in LIT}
 req(not rows(raw,"STUDIO_HANAMI_CANONICAL_TRANSPORT"),"Fixed route marker must not be fabricated")
 shots=unique(raw,"STUDIO_MIXED_WALK_SHOT",expected);images=unique(raw,"STUDIO_MIXED_WALK_IMAGE",expected)
 transport=unique(raw,"STUDIO_HANAMI_AUTO_EYE_TRANSPORT",expected);settled=unique(raw,"STUDIO_HANAMI_AUTO_EYE_SETTLED",lit)
 depth=unique(raw,"STUDIO_HANAMI_PRIMARY_DEPTH",expected-lit);all_samples=rows(raw,"STUDIO_HANAMI_AUTO_EYE_SAMPLE")
 req(set(map(key,all_samples))==lit,"Only exact 25 Lit exposure windows")
 by={};frames={};anchors=rows(raw,"STUDIO_HANAMI_CANONICAL_STATION");points=rows(raw,"STUDIO_MIXED_WALK_POINT");resident=rows(raw,"STUDIO_MIXED_WALK_RESIDENT")
 req(len(anchors)==len(points)==len(resident)==5,"Actual physical route and canonical seats")
 for i,(a,p,r)in enumerate(zip(anchors,points,resident,strict=True)):
  req(int(a["station"])==int(p["index"])==int(r["station"])==i and canonical_anchor(a,vec(p["xy"]),vec(r["xy"])),"Exact aligned source/canonical seat")
 for k,x in transport.items():
  s=shots[k];pitch,yaw,_=map(math.radians,vec(s["aim"]));direction=(math.cos(pitch)*math.cos(yaw),math.cos(pitch)*math.sin(yaw),math.sin(pitch))
  f=int(s["frame"]);req(x["fixed"]=="0" and x["main"]==x["lit"]=="1" and x["depth"]==str(int(k not in lit)) and int(x["request_frame"])==f and 0<=f-int(x["render_frame"])<=8 and math.dist(vec(x["eye"]),vec(s["eye_cm"]))<=.10001 and math.dist(vec(x["direction"]),direction)<=.002001 and abs(float(x["fov"])-float(s["fov"]))<=.03001,"Actual fresh main automatic camera parity")
  req(s["diagnostic_eye"]=="1" and s["first_person"]=="0" and int(images[k]["completion_frame"])>f,"Native completed diagnostic capture")
  canonical_pose(s,anchors[k[0]])
  p=Path(folder)/f"HanamiWalk{k[0]:02d}View{k[1]}.{'png' if k in lit else 'r32'}"
  if k in lit:
   req(s["buffer"]=="Lit","Actual Lit")
   b=p.read_bytes();req(len(b)==int(images[k]["bytes"]) and len(b)>8192,"Exact native image bytes")
   with Image.open(p) as im:req(im.size==(1280,720) and max(hi-lo for lo,hi in im.convert("RGB").getextrema())>4,"Actual nonuniform Lit")
   frames[f"{k[0]}:{k[1]}"]={"sha256":hashlib.sha256(b).hexdigest(),"size":[1280,720]}
   by[f"{k[0]}:{k[1]}"]=window([v for v in all_samples if key(v)==k],settled[k])
   req(by[f"{k[0]}:{k[1]}"]["last_scene"]<=int(x["render_frame"]),"Actual accepted exposure before capture")
  else:
   req(s["buffer"]=="PrimaryDeviceDepthR32","Actual primary depth; no exposure claim")
   frames[f"{k[0]}:{k[1]}"]=inspect_primary(p,depth[k],s)
 return dict(status="ACTUAL_AUTO_EYE_DIAGNOSTIC_PENDING_MATCHED_ART_REVIEW",actual_engine_auto=True,actual_player_camera=False,actual_fixed_ev_applied=False,physical_route_qualified=False,images=frames,settled_lit=by,anchors=anchors,transport=list(transport.values()),release_eligible=False)
