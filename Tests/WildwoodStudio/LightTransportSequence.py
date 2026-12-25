"""Actual private native sequential light transport diagnostic, never art approval."""
import argparse,hashlib,json,math,re
from pathlib import Path
NAMES=("AutoBaseline","FixedBaseline","NoDirect","NoDiffuse","NoSky","NoFog","RestoredFixedBaseline","RestoredAuto")
MASKS=(31,31,30,27,23,15,31,31)
MODES=("baseline","baseline","no-direct","no-diffuse","no-sky","no-fog","baseline","baseline")
A=re.compile(r"STUDIO_TRANSPORT_SEQUENCE_ARM arm=(\d+) epoch=(\d+) start=(\d+) mode=(\S+) fixed=([01]) ev=(\S+)")
S=re.compile(r"STUDIO_TRANSPORT_SEQUENCE_SAMPLE arm=(\d+) epoch=(\d+) seq=(\d+) eye_frame=(\d+) scene_frame=(\d+) mask=(\d+) fixed=([01]) ev=(\S+) previous_exposure=(\S+) previous_luminance=(\S+) eye_pre=(\S+) scene_pre=(\S+) p10=(\S+) p50=(\S+) p90=(\S+) ground75=(\S+) centre75=(\S+) dark=(\S+) open=(\S+) lit=(\S+)")
C=re.compile(r"STUDIO_TRANSPORT_SEQUENCE_CAPTURE arm=(\d+) epoch=(\d+) name=(\S+) mask=(\d+) samples=12 eye_frame=(\d+) scene_frame=(\d+) fixed=([01]) ev=(\S+) median_previous_exposure=(\S+) median_scene_pre=(\S+) median_scene_p50=(\S+) file=(\S+)")
CAL=re.compile(r"STUDIO_TRANSPORT_SEQUENCE_CALIBRATION measured_exposure=(\S+) q=(\S+) extended=(\S+) lmax=(\S+) ev=(\S+) exposure_p10=(\S+) exposure_p90=(\S+)")
FIELDS=("ev","previous_exposure","previous_luminance","eye_pre","scene_pre","p10","p50","p90","ground75","centre75","dark","open","lit")
def digest(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def require(ok,msg):
 if not ok:raise ValueError(msg)
def med(values):return sorted(values)[len(values)//2]
def close(a,b,rel=1e-4):return math.isclose(a,b,rel_tol=rel,abs_tol=1e-8)
def image_stats(p):
 import numpy as np
 from PIL import Image
 with Image.open(p) as im:rgb=np.asarray(im.convert("RGB"),dtype=np.float32)/255.
 require(rgb.ndim==3 and rgb.shape[2]==3,"invalid screenshot")
 l=rgb@np.array([.2126,.7152,.0722]);pcts=np.percentile(l,[1,10,50,90,99]);return {"dimensions":[rgb.shape[1],rgb.shape[0]],"code_p01_p10_p50_p90_p99":pcts.tolist(),"near_black_fraction":float(np.mean(l<.02)),"near_white_fraction":float(np.mean(l>.98)),"mean_rgb":rgb.mean(axis=(0,1)).tolist()}
def compare(rows):
 base=rows[1]["scene_medians"];restore=rows[6]["scene_medians"]
 def ratio(a,b):return a/b if b>0 else None
 r={k:ratio(restore[k],base[k]) for k in ("p10","p50","p90","ground75","scene_pre")}
 # Restore exact full-light flags and fixed EV first; if the measured scene
 # has not settled back close to the baseline, causal attribution stays held.
 stable=all(x is not None and .85<=x<=1.15 for x in r.values())
 comparisons={rows[i]["name"]:{k:ratio(rows[i]["scene_medians"][k],base[k]) for k in ("p10","p50","p90","ground75","centre75")} for i in range(2,6)}
 return {"status":"MEASURED_PERTURBATIONS" if stable else "RESTORE_UNRESOLVED","restored_fixed_ratio":r,"relative_to_fixed_baseline":comparisons,"not_additive_light_channels":True}
def inspect(log,profile,commit,attempt,exit_code,expected_matched_ev=None):
 data=log.read_text(encoding="utf8",errors="replace");profile=profile.resolve()
 require(exit_code==0 and "LogExit: Exiting." in data and not re.search(r"STUDIO_TRANSPORT_SEQUENCE_FAIL|Fatal error|STUDIO_ART failed|STUDIO_WORLD refused",data),"actual native terminal failure")
 require(re.findall(r"GENESIS_BUILD ([^\r\n]*)",data)==[f"Studio {attempt} revision={commit[:8]}"],"missing exact source stamp")
 require(data.count("STUDIO_TRANSPORT_SEQUENCE_CAMERA ")==1 and data.count("STUDIO_TRANSPORT_SEQUENCE_COMPLETE arms=8 samples_per_arm=12 restored_auto=1")==1,"native camera/terminal receipt absent")
 arms=A.findall(data);samples=S.findall(data);caps=C.findall(data);cal=CAL.findall(data)
 require(len(arms)==len(caps)==8 and len(samples)==96 and len(cal)==1,"native route evidence incomplete")
 e,q,extended,lmax,ev,lo,hi=map(float,cal[0]);require(all(map(math.isfinite,(e,q,extended,lmax,ev,lo,hi))) and e>0 and q>0 and lo>0 and hi<=lo*1.20,"unstable actual auto exposure")
 require(close(lmax,.78/max(q,.01) if extended>0 else 1.) and close(ev,math.log2(1/(e*lmax))) and -10<=ev<=16,"fixed EV not derived from actual baseline")
 matched=re.findall(r"STUDIO_TRANSPORT_MATCHED_EV measured=([-+.0-9eE]+) baseline=([-+.0-9eE]+)",data)
 if expected_matched_ev is not None:
  require(len(matched)==1 and close(float(matched[0][0]),ev) and close(float(matched[0][1]),expected_matched_ev) and -10<=expected_matched_ev<=16,"external measured baseline EV mismatch")
  ev=expected_matched_ev
 else: require(not matched,"unexpected external matched EV")
 results=[];previous_eye=previous_scene=previous_start=previous_epoch=0;dimensions=None;names=set()
 for i,name in enumerate(NAMES):
  arm,epoch,start,mask=tuple(map(int,(arms[i][0],arms[i][1],arms[i][2],caps[i][3])));fixed=i>0 and i<7;require(arm==i and epoch>previous_epoch and start>previous_start and mask==MASKS[i] and arms[i][3]==MODES[i] and int(arms[i][4])==fixed,"actual arm identity mismatch")
  require(int(caps[i][0])==i and int(caps[i][1])==epoch and caps[i][2]==name and int(caps[i][6])==fixed,"capture identity mismatch")
  if fixed:require(close(float(arms[i][5]),ev) and close(float(caps[i][7]),ev),"fixed EV changed between arms")
  subset=samples[i*12:(i+1)*12];values=[]
  for seq,row in enumerate(subset):
   a,b,c,eye,scene,flags,fix=map(int,row[:7]);v=dict(zip(FIELDS,map(float,row[7:])))
   require((a,b,c,flags,fix)==(i,epoch,seq,MASKS[i],int(fixed)) and eye>previous_eye and scene>previous_scene and eye>=scene>=start and eye-scene<=10,"stale or wrong actual renderer sample")
   require(all(map(math.isfinite,v.values())) and min(v["scene_pre"],v["eye_pre"],v["previous_exposure"])>0 and 0<=v["p10"]<=v["p50"]<=v["p90"],"invalid actual scene signal")
   if fixed:require(close(v["ev"],ev),"actual renderer fixed EV changed")
   values.append(v);previous_eye=eye;previous_scene=scene
  require((int(caps[i][4]),int(caps[i][5]))==(previous_eye,previous_scene),"capture not tied to final actual sample")
  m={k:med([v[k] for v in values]) for k in FIELDS}
  require(all(close(m[k],float(caps[i][j])) for k,j in (("previous_exposure",8),("scene_pre",9),("p50",10))),"capture median mismatch")
  if i==0:require(close(m["previous_exposure"],e),"calibration not from actual arm samples")
  file=f"StudioLightTransport{i:02}_{name}.png";require(caps[i][11]==file and file not in names,"screenshot identity mismatch");names.add(file)
  matches=list((profile/"Saved/Screenshots").rglob(file));require(len(matches)==1,"actual screenshot missing/duplicated")
  path=matches[0].resolve();require(path.is_relative_to(profile),"private screenshot escaped profile");stats=image_stats(path)
  if dimensions is None:dimensions=stats["dimensions"]
  require(dimensions==stats["dimensions"],"render dimensions changed")
  results.append({"arm":i,"name":name,"epoch":epoch,"fixed":fixed,"mask":mask,"scene_medians":m,"screenshot":{"path":str(path),"sha256":digest(path),**stats}})
  previous_epoch=epoch;previous_start=start
 return {"source":commit,"attempt":attempt,"status":"HELD_OR_DIAGNOSTIC_ONLY","publication_authority":False,"log_sha256":digest(log),"actual_calibration":{"exposure":e,"lens_q":q,"extended":extended,"fixed_ev":ev},"arms":results,"comparison":compare(results),"limitations":"Renderer flag perturbations interact; ratios are not additive light decomposition. Final SDR code values are not photometric measurements. Fixed exposure is private diagnosis, not a gameplay default."}
if __name__=="__main__":
 p=argparse.ArgumentParser();p.add_argument("--log",type=Path,required=True);p.add_argument("--profile",type=Path,required=True);p.add_argument("--commit",required=True);p.add_argument("--attempt",required=True);p.add_argument("--exit-code",type=int,required=True);a=p.parse_args();print(json.dumps(inspect(a.log,a.profile,a.commit,a.attempt,a.exit_code),indent=2))
