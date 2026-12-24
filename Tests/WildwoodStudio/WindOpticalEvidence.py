"""Private actual Studio optical witness; never publication authority."""
import argparse,hashlib,json,re,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Verdant/Lantern"))
NAMES=("Tree_Norway_Spruce_01_A","Tree_European_Aspen_01_B","Tree_European_Aspen_01_D")
ROSTERS={"reference":NAMES,"aspen_all":tuple("Tree_European_Aspen_01_"+v for v in "ABCD"),"spruce_all":tuple("Tree_Norway_Spruce_01_"+v for v in "ABCD")}
PHASES=("Calm","Gust","Recovery")
NUM=r"[-+.0-9eE]+"
FRAME=re.compile(r"STUDIO_WIND_FRAME species=(\d+) visit=(\d+) phase=(\w+) seq=(\d+) frame=(\d+) t=(\S+) speed=(\S+) gust=(\S+) amp=(\S+) drift=(\S+) angle=(\S+) root=(\S+) top=(\S+) left=(\S+) right=(\S+) viewport=(\S+) full=([01]) normal_shadows=1 file=(\S+)")
SPEC=re.compile(r"STUDIO_WIND_SPECIMEN species=(\d+) visit=(\d+) asset=(\S+) root=(\S+) group=(\d+) index=(\d+) blocked=(\d+) checked=7 (.+)")
RETIRE=re.compile(r"STUDIO_WIND_RETIRED species=(\d+) actual_old_unregistered=1 root=(\S+) tile=(-?\d+,-?\d+) canopy=([01])")

def sha(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def need(v,msg):
 if not v:raise ValueError(msg)
def verdict(pairs):
 m={k:[x for x in pairs[k] if x["status"]=="MEASURED"] for k in PHASES}
 if any(len(v)<2 for v in m.values()):return "INSUFFICIENT_TEXTURE"
 calm_root=max(x["root_median_motion_px"] for x in m["Calm"])
 if any(x["root_median_motion_px"]>max(1.,calm_root+1.) for k in ("Gust","Recovery") for x in m[k]):return "ROOT_NOT_STABLE"
 for band in ("crown_left","crown_right"):
  for metric in ("global_residuals","anchored_residuals"):
   base=max(x[metric][band]["p90_px"] for x in m["Calm"])
   gust=[x[metric][band]["p90_px"] for x in m["Gust"]]
   if sum(v>max(1.25,base+.5) for v in gust)<2:return "RIGID_OR_UNMEASURED_CROWN"
   recovery=max(x[metric][band]["p90_px"] for x in m["Recovery"])
   if recovery>max(base+.5,.75*max(gust)):return "RECOVERY_UNRESOLVED"
 return "DIFFERENTIAL_CROWN_OPTICAL_CANDIDATE"

def inspect(log,profile,commit,attempt,exit_code,roster="reference"):
 need(roster in ROSTERS,"unsupported bounded native roster")
 names=ROSTERS[roster]
 from math import isfinite
 from PIL import Image
 import WindRenderedRigid as R
 import WindPyramid as W
 log=Path(log).resolve();profile=Path(profile).resolve();data=log.read_text(encoding="utf8",errors="replace")
 need(exit_code==0 and "LogExit: Exiting." in data and not re.search(r"STUDIO_WIND_OPTICAL_FAIL|Fatal error|STUDIO_ART failed|STUDIO_WORLD refused",data),"native route terminal failed")
 need(re.findall(r"GENESIS_BUILD ([^\r\n]*)",data)==[f"Studio {attempt} revision={commit[:8]}"],"exact native source stamp missing")
 need(re.findall(r"STUDIO_WIND_ROSTER name=(\w+) count=(\d+)",data)==[(roster,str(len(names)))],"actual bounded source roster mismatch")
 need(data.count(f"STUDIO_WIND_OPTICAL_CAPTURE_COMPLETE species={len(names)} visits=2 phases=3 frames_per_phase=4")==1,"complete native capture absent")
 members=SPEC.findall(data);retires=RETIRE.findall(data);frames=FRAME.findall(data)
 need(len(members)==2*len(names) and len(retires)==len(names) and len(frames)==24*len(names),"native evidence roster incomplete")
 results=[];used=set();last_frame=0
 for species,name in enumerate(names):
  source=[x for x in members if int(x[0])==species]
  gone=[x for x in retires if int(x[0])==species]
  need(len(source)==2 and [x[1] for x in source]==["0","1"] and len(gone)==1,"missing two actual visits")
  need(source[0][2]==source[1][2] and source[0][2].split(".")[-1]==name and source[0][3]==source[1][3]==gone[0][1] and "matched_previous_pose=1" in source[1][-1],"source/root identity changed")
  first=data.find("STUDIO_WIND_SPECIMEN species=%d visit=0"%species);retired=data.find("STUDIO_WIND_RETIRED species=%d"%species);returned=data.find("STUDIO_WIND_SPECIMEN species=%d visit=1"%species)
  need(first<retired<returned,"retirement chronology missing")
  owned=[re.search(r" tile=(-?\d+,-?\d+) canopy=([01])$",x[-1]) for x in source]
  need(all(owned) and owned[0].groups()==owned[1].groups()==gone[0][2:4],"actual owning tile/layer changed or guessed")
  need("STUDIO_ART_RETIRE tile="+gone[0][2]+" canopy="+gone[0][3] in data[first:retired],"actual matching owner tile retirement absent")
  visits=[];projection=None
  for visit in range(2):
   raw=[x for x in frames if int(x[0])==species and int(x[1])==visit];need(len(raw)==12,"per visit frame count")
   parts={};metrics={};region=None;files=[];full=True
   for phase in PHASES:
    seq=[x for x in raw if x[2]==phase];need([int(x[3]) for x in seq]==list(range(4)),"ordered phase sequence missing")
    images=[];times=[]
    for x in seq:
     frame=int(x[4]);t,speed,gust,amp,drift,angle=map(float,x[5:11]);need(frame>last_frame and all(isfinite(v) for v in (t,speed,gust,amp,drift,angle)) and amp>=0 and drift<=.25 and angle<=.05,"native camera/time/readback invalid");last_frame=frame;times.append(t)
     need((speed>=10 and amp>0) if phase=="Gust" else speed<=.02,"actual wind state absent")
     proj=x[11:16]
     if projection is None:projection=proj
     need(all(abs(float(a)-float(b))<=.25 for aa,bb in zip(projection,proj) for a,b in zip(aa.split(","),bb.split(","))),"projection changed across native captures")
     full=full and x[16]=="1"
     expected=f"StudioWind_{species}_{visit}_{phase}_{x[3]}.png";need(x[17]==expected and expected not in used,"wrong or duplicate image identity");used.add(expected)
     ready=re.findall(r"STUDIO_CAPTURE_READY stage="+re.escape(expected)+r" frame=(\d+) shaders=0 assets=0 compiling=0 editor_manager=[01] streak=(\d+)",data)
     need(len(ready)==1 and int(ready[0][0])<=frame and int(ready[0][1])>=8,"actual shader/asset readiness missing")
     found=list((profile/"Saved/Screenshots").rglob(expected));need(len(found)==1,"actual screenshot missing or duplicate");image=found[0].resolve();need(image.is_relative_to(profile),"image escaped private profile")
     with Image.open(image) as im:need(im.size==tuple(map(int,proj[4].split(","))),"actual frame resolution changed")
     images.append(image);files.append({"file":str(image),"sha256":sha(image),"frame":frame,"world_seconds":t,"wind_mps":speed,"amplitude":amp})
    need(all(b>a for a,b in zip(times,times[1:])),"non-temporal duplicate capture")
    parts[phase]=images
   if not full:status="CLIPPED_SPECIMEN"
   elif int(source[visit][6])!=0:status="VISUAL_OCCLUSION_UNRESOLVED"
   else:
    try:region=R.projected_bands((name,"",*projection))
    except ValueError:status="INSUFFICIENT_TEXTURE"
    else:
     metrics={k:[W.pair(a,b,region) for a,b in zip(v,v[1:])] for k,v in parts.items()};status=verdict(metrics)
   visits.append({"visit":visit,"status":status,"blocked_rays":int(source[visit][6]),"frames":files,"regions":region,"temporal_metrics":metrics})
  status="OPTICAL_CANDIDATE_BOTH_VISITS" if all(x["status"]=="DIFFERENTIAL_CROWN_OPTICAL_CANDIDATE" for x in visits) else "NOT_QUALIFIED"
  results.append({"species":name,"asset":source[0][2],"root":source[0][3],"actual_retirement":True,"status":status,"visits":visits})
 return {"status":"OPTICAL_CANDIDATES_REQUIRE_VISUAL_ATTRIBUTION" if all(x["status"]=="OPTICAL_CANDIDATE_BOTH_VISITS" for x in results) else "HELD", "publication_authority":False,"source":commit,"attempt":attempt,"roster":roster,"log_sha256":sha(log),"profile":str(profile),"results":results,"limitations":"Actual optical image correspondences and source projection, not bone measurements or automatic segmentation. Review branch/trunk ROI pixels and reject shadow/background contamination before any natural wind qualification."}

if __name__=="__main__":
 p=argparse.ArgumentParser();p.add_argument("--log",required=True);p.add_argument("--profile",required=True);p.add_argument("--commit",required=True);p.add_argument("--attempt",required=True);p.add_argument("--exit-code",type=int,required=True);p.add_argument("--roster",choices=tuple(ROSTERS),default="reference");a=p.parse_args();print(json.dumps(inspect(a.log,a.profile,a.commit,a.attempt,a.exit_code,a.roster),indent=2))
