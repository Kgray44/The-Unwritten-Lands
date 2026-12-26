"""Actual fixed strip native root receipt, habitat and camera mapping.
Root-centre absence is not a claim of empty rendered pixels."""
import argparse,hashlib,json,math,re,struct
from pathlib import Path
ROW=struct.Struct("<QIIIIddddd")
def req(ok,why):
 if not ok:raise RuntimeError(why)
def sha(p,alg="sha256"):
 with p.open("rb")as f:return hashlib.file_digest(f,alg).hexdigest()
def fields(line):return dict(re.findall(r"(\w+)=([^\s]+)",line))
def vec(v,n):
 a=tuple(map(float,v.split(",")));req(len(a)==n and all(math.isfinite(x)for x in a),"actual finite vector");return a
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def project(world,eye,aim,fov):
 p,y,r=map(math.radians,aim);req(abs(r)<.003,"actual fixed camera zero roll")
 f=(math.cos(p)*math.cos(y),math.cos(p)*math.sin(y),math.sin(p));right=(-math.sin(y),math.cos(y),0.);up=cross(f,right)
 delta=tuple(x-y for x,y in zip(world,eye));depth=dot(delta,f)
 if depth<=0:return None
 k=640/math.tan(math.radians(fov)/2)
 x=640+k*dot(delta,right)/depth;y=360-k*dot(delta,up)/depth
 return dict(pixel=[x,y],inside=0<=x<1280 and 0<=y<720,depth_cm=depth,occlusion_verified=False)
def longest(flags):
 best=run=0;end=-1
 for i,x in enumerate(flags):
  run=run+1 if x else 0
  if run>best:best=run;end=i
 return dict(bins=best,start_bin=end+1-best if best else None,end_exclusive=end+1 if best else None)
def inspect(raw,saved):
 complete={};samples={};bins={};shots={};phase=False
 for line in raw.splitlines():
  if "STUDIO_MIXED_WALK_COMMIT planned_m=32."in line:phase=True
  if phase and "STUDIO_HANAMI_PREVIEW02_EYE_PAIR_AUTO_SHOT "in line:
   q=fields(line)
   if q["view"]=="7":req(int(q["station"])not in shots,"distinct actual field view");shots[int(q["station"])]=q
  elif "STUDIO_MEADOW_STRIP_COMPLETE "in line:
   q=fields(line);i=int(q["station"]);req(i not in complete,"duplicate strip readback");complete[i]=q
  elif "STUDIO_MEADOW_STRIP_SAMPLE "in line:
   q=fields(line);key=(int(q["station"]),int(q["bin"]),int(q["sample"]));req(key not in samples,"duplicate sample");samples[key]=q
  elif "STUDIO_MEADOW_STRIP_BIN "in line:
   q=fields(line);key=(int(q["station"]),int(q["bin"]));req(key not in bins,"duplicate bin");bins[key]=q
 req(set(complete)==set(shots)==set(range(5)) and len(samples)==320 and len(bins)==80,"actual all fixed field samples and five view7 poses")
 results=[]
 for s in range(5):
  q=complete[s];shot=shots[s];start=vec(q["start_m"],2);end=vec(q["end_m"],2);L=float(q["length_m"]);ux=(end[0]-start[0])/L;uy=(end[1]-start[1])/L
  req(abs(L-16)<.01 and abs(math.hypot(ux,uy)-1)<1e-8 and q["width_m"]=="1" and q["bins"]=="16" and q["samples"]=="64" and q["actual_committed"]==q["fixed_route"]=="1" and q["raster_frame_claim"]==q["optical"]==q["release"]=="0","actual exact bounded strip")
  req(int(q["frame"])<int(shot["frame"]),"actual root snapshot precedes fixed view; not presumed same render frame")
  p=saved/q["root_file"];req(p.parent==saved and p.name==f"StudioMeadowStrip_{s:02d}.bin"and sha(p,"sha1")==q["sha1"],"actual committed binary root file")
  b=p.read_bytes();magic,version,N=struct.unpack_from("<III",b);req(magic==0x3153474d and version==1 and N==int(q["records"])<=65536 and len(b)==12+ROW.size*N==int(q["bytes"]),"actual root receipt format")
  counts=[[0]*5 for _ in range(16)];sums=[[0.,0.,0,0]for _ in range(16)];ids=set()
  for off in range(12,len(b),ROW.size):
   ident,gen,ordinal,kind,variant,x,y,z,raw_area,envelope=ROW.unpack_from(b,off)
   req(ident and kind<5 and all(math.isfinite(v)for v in (x,y,z,raw_area,envelope)) and (raw_area>=0 or raw_area==-1)and(envelope>=0 or envelope==-1) and (ident,gen,ordinal)not in ids,"actual unique native root")
   ids.add((ident,gen,ordinal));along=(x-start[0])*ux+(y-start[1])*uy;across=-(x-start[0])*uy+(y-start[1])*ux
   req(0<=along<L and -.5<=across<.5,"actual root in fixed 1m strip");i=int(math.floor(along*16/L));counts[i][kind]+=1
   if raw_area>=0:sums[i][0]+=raw_area
   else:sums[i][2]+=1
   if envelope>=0:sums[i][1]+=envelope
   else:sums[i][3]+=1
  eye=vec(shot["eye"],3);aim=vec(shot["aim"],3);fov=float(shot["fov"]);rows=[]
  for i in range(16):
   r=bins[(s,i)];c=[samples[(s,i,k)]for k in range(4)];known=[x for x in c if x["known"]=="1"]
   req(len(known)==int(r["known"]) and [int(r[k])for k in ("ordinary_or_v9","broad","habitat_recovery","horizon","atlas_blades")]==counts[i],"actual per-bin known native root count")
   req(abs(float(r["raw_source_projection_known_sum_m2"])-sums[i][0])<=1e-7 and abs(float(r["native_aabb_envelope_known_sum_m2"])-sums[i][1])<=1e-7 and int(r["raw_projection_unknown"])==sums[i][2]and int(r["envelope_unknown"])==sums[i][3],"actual projection/envelope sums and unknown counts")
   req(sum(int(x["atlas_discover_eligible"])for x in known)==int(r["atlas_discover_eligible"]) and sum(int(x["broad_center_eligible"])for x in known)==int(r["broad_center_eligible"]),"actual sampled habitat opportunity")
   for x in known:req(x["halo"]==x["valid"]=="1" and 0<=float(x["contact_cm"])<=1.5 and x["full_blade_seat"]==x["optical"]=="0","actual terrain contact; no full root-seat claim")
   eligible=[x for x in known if x["atlas_discover_eligible"]=="1" or x["broad_center_eligible"]=="1"]
   projected=[dict(sample=int(x["sample"]),ground_world_cm=vec(x["ground_world_cm"],3),projected_view7_auto=project(vec(x["ground_world_cm"],3),eye,aim,fov))for x in known]
   rows.append(dict(bin=i,expected_eligible_sample_m2=len(eligible)*float(r["sample_area_m2"]),known_samples=len(known),unknown_samples=4-len(known),wet=int(r["wet"]),shade=int(r["shade"]),physical_reject=int(r["physical_reject"]),clearance_reject=int(r["clearance_reject"]),actual_root_centres=counts[i],raw_source_unclipped_projection_known_sum_m2=sums[i][0],raw_source_unknown=sums[i][2],native_aabb_known_sum_m2=sums[i][1],native_aabb_unknown=sums[i][3],eligible_without_root_centres=bool(eligible)and len(known)==4 and q["ordinary_complete"]=="1"and not sum(counts[i]),actual_ground_sample_projection=projected))
  req(sum(4-r["known_samples"]for r in rows)==int(q["unknown_samples"]),"actual unknown sample accounting")
  im=saved/"Screenshots"/"Preview02Field"/f"HanamiWalk{s:02d}View7Auto.png";req(im.is_file(),"actual mapped fixed-view raster")
  results.append(dict(station=s,root_snapshot_frame=int(q["frame"]),view7_auto_frame=int(shot["frame"]),actual_image=str(im),actual_image_sha256=sha(im),root_receipt_sha1=q["sha1"],ordinary_complete=q["ordinary_complete"]=="1",root_records=N,actor_origin_cm=vec(q["actor_origin_cm"],3),actor_quat=vec(q["actor_quat"],4),actor_scale=vec(q["actor_scale"],3),bins=rows,longest_eligible_without_root_centres=longest([r["eligible_without_root_centres"]for r in rows]),actual_raster_time_root_parity=False,actual_rendered_optical_coverage=False))
 return dict(status="ACTUAL_FIXTURE_FIXED_MEADOW_STRIP_ROOT_AND_HABITAT_SAMPLES_PENDING_OPTICAL_AND_RASTER_TIME_PARITY",actual_results=results,unexplained_visual_bare_stretch_qualified=False,release_eligible=False)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument("--receipt",type=Path,required=True);p.add_argument("--sha",required=True);p.add_argument("--out",type=Path,required=True);a=p.parse_args()
 req(sha(a.receipt)==a.sha,"exact actual terminal receipt")
 q=json.loads(a.receipt.read_bytes());req(q.get("actual_game_exit")==0 and not q.get("owner_activated"),"actual private native terminal")
 log=Path(q["actual_log"]);req(sha(log)==q["actual_log_sha256"],"exact actual log")
 result=inspect(log.read_text(errors="replace"),Path(q["profile"])/"Saved");result.update(receipt_sha256=a.sha,actual_native_log_sha256=q["actual_log_sha256"])
 with a.out.open("x",encoding="utf8")as f:json.dump(result,f,indent=2)
 print(a.out,sha(a.out))
if __name__=="__main__":main()
