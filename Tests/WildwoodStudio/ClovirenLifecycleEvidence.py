"""Strict native fixed-patch five-state paired raster review. Source evidence is not an optical PASS."""
from pathlib import Path
import hashlib,json,math,re

def require(v,m):
 if not v:raise RuntimeError(m)
def rows(raw,marker):return [dict(re.findall(r'(\w+)=([^\s]+)',z))for z in raw.splitlines()if marker+' ' in z]
def vec(s,n):
 a=tuple(map(float,s.split(',')));require(len(a)==n and all(math.isfinite(x)for x in a),'finite actual geometry');return a
def inspect(raw,folder):
 import numpy as np
 from PIL import Image,ImageFilter
 frames=rows(raw,'STUDIO_CLOVIREN_LIFECYCLE_FRAME');commits=rows(raw,'STUDIO_CLOVIREN_LIFECYCLE_COMMIT');end=rows(raw,'STUDIO_CLOVIREN_LIFECYCLE_END');begin=rows(raw,'STUDIO_CLOVIREN_LIFECYCLE_BEGIN')
 require(len(end)==len(begin)==1 and end[0]['code']=='0' and end[0]['frames']=='10' and end[0]['release']=='0' and end[0]['native_optical_qualified']=='0' and end[0]['original_player_restored']=='1' and 'LogExit: Exiting.' in raw,'actual isolated native terminal and original player restored')
 require(begin[0]['physical_seats']==begin[0]['source_registered']==begin[0]['diagnostic_relocation']==begin[0]['no_locomotion_claim']=='1','actual diagnosed source and physical seats')
 expected=[(i,j)for i in range(5)for j in range(2)];require([(int(z['stage']),int(z['repeat']))for z in frames]==[(int(z['stage']),int(z['repeat']))for z in commits]==expected,'actual ten paired rasters in lifecycle order')
 refs=frames[0];images={};hashes={}
 for f,c,key in zip(frames,commits,expected):
  stage,repeat=key;require(f['id']==refs['id']==begin[0]['id'] and f['source']==refs['source']==begin[0]['source'] and f['eye']==refs['eye'] and f['aim']==refs['aim'] and f['roi']==refs['roi'] and f['influence']==refs['influence'],'actual fixed patch, pose, ROI/camera')
  require(int(f['pawn'])==int(stage!=1)==int(f['grounded']) and f['actual_mpc']==f['same_registered_pose']=='1' and f['optical_contact']=='0','actual canonical local owner and no-character witness')
  player=vec(f['actual_player'],3);require((math.dist(player,(0,0,0))>1000000) if stage==1 else math.dist(player,(0,0,0))<1000000,'actual neutral/grounded player position')
  require(math.dist(vec(f['owner_wind'],2),vec(refs['owner_wind'],2))<=.050001 and float(f['amplitude'])<=.060001 and abs(float(f['amplitude'])-float(refs['amplitude']))<=.010001,'actual calm held owner wind')
  require(int(c['frame'])>int(f['frame']) and int(c['bytes'])>=8192,'actual later frame commit')
  p=folder/f'ClovirenLifecycle-{stage}-{repeat}.png';require(p.is_file() and p.stat().st_size==int(c['bytes']),'actual committed PNG')
  with Image.open(p)as im:require(im.format=='PNG','native PNG only');images[key]=np.asarray(im.convert('RGB'));hashes[str(key)]=hashlib.sha256(p.read_bytes()).hexdigest()
 w,h=images[(0,0)].shape[1::-1];require(w>=1000 and h>=700 and all(z.shape==(h,w,3)for z in images.values()),'same actual native raster dimensions')
 def box(s,pad=0):
  x0,y0,x1,y1=vec(s,4);m=np.zeros((h,w),bool);x0=max(0,math.floor(x0-pad));y0=max(0,math.floor(y0-pad));x1=min(w,math.ceil(x1+pad));y1=min(h,math.ceil(y1+pad));
  if x1>x0 and y1>y0:m[y0:y1,x0:x1]=True
  return m
 excluded=np.zeros((h,w),bool)
 for f in frames:
  if f['body_visible']=='1':excluded|=box(f['body'],8)
 target=box(refs['roi'])&~excluded;outside=~(box(refs['influence'],12)|excluded)
 require(target.sum()>=1000 and outside.sum()>=10000,'actual source and physically independent visible control regions')
 def diff(a,b):
  v=np.max(np.abs(images[a].astype(np.int16)-images[b].astype(np.int16)),axis=2);m=v>=16;core=np.asarray(Image.fromarray(m.astype(np.uint8)*255).filter(ImageFilter.MinFilter(3)))>0
  return dict(a=a,b=b,inside_eroded=float(core[target].mean()),outside_p99=float(np.percentile(v[outside],99)),outside_fraction=float(m[outside].mean()))
 quiet=[diff((i,0),(i,1))for i in range(5)]+[diff((0,j),(2,j))for j in range(2)]+[diff((2,j),(4,j))for j in range(2)]+[diff((1,j),(3,j))for j in range(2)]
 transitions=[diff((a,j),(b,j))for a,b in ((0,1),(2,1),(4,3))for j in range(2)]
 outside_ok=lambda z:z['outside_p99']<=4 and z['outside_fraction']<=.01
 candidate=all(outside_ok(z)and z['inside_eroded']<=.02 for z in quiet)and all(outside_ok(z)and z['inside_eroded']>=.05 for z in transitions)
 return dict(status='ACTUAL_LIFECYCLE_RASTERS_PENDING_MANUAL_CONTACT_VISIBILITY',actual_frames=10,actual_png_sha256=hashes,actual_registered_patch=refs['id'],actual_source=refs['source'],target_pixels=int(target.sum()),outside_pixels=int(outside.sum()),quiet=quiet,transitions=transitions,reversible_local_candidate=candidate,independent_manual_visibility_required=True,whole_world_motion=False,release_eligible=False)
