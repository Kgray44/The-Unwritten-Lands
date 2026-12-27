"""Strict offline role-visible aggregate native evidence; never claim raster or coverage from population alone."""
import hashlib,math,re,struct
from pathlib import Path
import numpy as np
from PIL import Image
def req(ok,why):
 if not ok:raise ValueError(why)
def rows(raw,key):return [dict(re.findall(r"(\w+)=([^\s]+)",l.split(key+" ",1)[1]))for l in raw.splitlines()if key+" "in l]
def geometry(p,row):
 b=p.read_bytes();req(hashlib.sha1(b).hexdigest().lower()==row['sha1'].lower(),'Exact native registered polygon bytes')
 magic,id,x,y,n,f,c=struct.unpack_from('<IQiiIII',b);req(magic==0x31564150 and f>0 and f<=6272 and 0<n<=3249 and c==3136 and f'{id:016x}'==row['patch'],'Exact actual bounded mesh ABI')
 req(len(b)==32+n*64+f*12+c and (n,f,c)==tuple(int(row[k])for k in ('vertices','faces','cells')),'Exact vertices, indices and canonical occupancy')
 v=np.frombuffer(b,dtype='<f8',offset=32,count=n*8).reshape(n,8);i=np.frombuffer(b,dtype='<u4',offset=32+n*64,count=f*3).reshape(f,3);mask=np.frombuffer(b,dtype=np.uint8,offset=32+n*64+f*12)
 req(np.all(np.isfinite(v)) and np.all(i<n) and set(np.unique(mask))<={0,1} and int(mask.sum())*2==f,'Actual complete valid canonical mask')
 req(np.max(np.abs(v[:,:2]-v[:,3:5]))<=.0001 and np.min(v[:,2]-v[:,5])>=-.0051 and np.max(v[:,2]-v[:,5])<=1.0051,'Native surface support range, not visible proof')
 req(np.max(np.abs(v[:,:3].min(axis=0)-np.array(list(map(float,row['bounds_min_cm'].split(','))))))<.00001 and np.max(np.abs(v[:,:3].max(axis=0)-np.array(list(map(float,row['bounds_max_cm'].split(','))))))<.00001,'Exact true world extents')
 return v,i,mask
def render_planes(root,row):
 folder=root/'Saved/Screenshots/Preview02Forest';base=folder/f"HanamiWalk{int(row['station']):02d}View{row['view']}.png"
 with Image.open(base) as im:req(im.size==(1280,720),'Actual ordinary Lit capture')
 def plane(suffix):
  b=Path(str(base)+suffix).read_bytes();req(len(b)==1280*720*4,'Actual two complete renderer depth planes');a=np.frombuffer(b,dtype='<f4').reshape(720,1280);req(np.all(np.isfinite(a))and np.min(a)>=0 and np.max(a)<=1,'Actual valid reversed scene depth');return a
 a,b=plane('.AggregateOnly.r32'),plane('.AggregateScene.r32');Z=np.array(list(map(float,row['z'].split(','))));req(np.all(np.isfinite(Z)),'Actual inverse depth coefficients')
 def linear(d):return d*Z[0]+Z[1]+1/(d*Z[2]-Z[3])
 custom=a>0;main=b>0;visible=np.zeros_like(custom);occluded=np.zeros_like(custom)
 both=custom&main
 ca,cb=linear(a[both].astype(float)),linear(b[both].astype(float));req(np.all(np.isfinite(ca)) and np.all(np.isfinite(cb)) and np.all(ca>0) and np.all(cb>0),'Actual positive linear view depth')
 # 0.03cm is much smaller than the aggregate source maximum 0.53cm; no broad 0.5cm
 # air-particle tolerance can classify underlay as petal. Coplanar source remains ambiguous.
 visible[both]=np.abs(ca-cb)<=.03;occluded[both]=(cb<ca-.03)
 return base,a,b,custom,visible,occluded,linear
def inspect(raw,root):
 root=Path(root);gs={};rs=rows(raw,'STUDIO_HANAMI_AGGREGATE_VISUAL_GEOMETRY')
 for x in rs:
  req(all(x[k]=='1'for k in ('actual_native_section','complete_indices','support_vertices','mask')),'Actual geometry identity')
  g=geometry(root/'Saved/AggregateVisual'/(x['patch']+'.bin'),x);req(x['patch'] not in gs or gs[x['patch']][0]==x['sha1'],'Stable reentry geometry');gs[x['patch']]=(x['sha1'],g)
 requests={x['id']:x for x in rows(raw,'STUDIO_HANAMI_AGGREGATE_VISUAL_REQUEST')};proof=[]
 first='STUDIO_HANAMI_PREVIEW02_GROUP_ADVANCE from=2 to=3 ';last='STUDIO_HANAMI_PREVIEW02_GROUP_ADVANCE from=3 to=4 '
 if first not in raw or last not in raw:return dict(status='HOLD_NO_COMPLETE_ACTUAL_FOREST_ROUTE',actual_patches=list(gs),release=False)
 section=raw.split(first,1)[1].split(last,1)[0]
 shots={(q['station'],q['view']):q for q in rows(section,'STUDIO_MIXED_WALK_SHOT')}
 images={(q['station'],q['view']):q for q in rows(section,'STUDIO_MIXED_WALK_IMAGE')}
 for x in rows(raw,'STUDIO_HANAMI_AGGREGATE_VISUAL_READ'):
  r=requests[x['id']];req(all(r[k]==x[k] for k in ('patch','station','view','band')) and r['custom_only']==r['world_visibility_unchanged']==x['same_main_depth']==x['same_pose_lit_only']=='1' and x['resolved_lit_same_frame']==x['optical']==x['release']=='0','Actual capture identity and no same-frame resolved color claim')
  if x['saved']!='1':continue
  k=(x['station'],x['view']);s=shots[k];j=images[k]
  eye=tuple(map(float,s['eye_cm'].split(',')));pitch,yaw,_=map(math.radians,map(float,s['aim'].split(',')));direction=(math.cos(pitch)*math.cos(yaw),math.cos(pitch)*math.sin(yaw),math.sin(pitch))
  req(s['buffer']=='Lit' and s['frame']==x['request']==r['frame'] and int(x['request'])<=int(x['render'])<=int(j['completion_frame']) and math.dist(eye,tuple(map(float,x['eye'].split(','))))<=.25 and math.dist(direction,tuple(map(float,x['direction'].split(','))))<=.002 and abs(float(x['fov'])-float(s['fov']))<=.1,'Actual ordinary fixed Lit and same-pose render readback identity')
  v,indices,_=gs[x['patch']][1];base,a,b,custom,visible,occluded,linear=render_planes(root,x)
  req(base.stat().st_size==int(j['bytes']),'Actual committed ordinary Lit bytes')
  # Actual jittered row-vector UE clip-to-world matrix, same two depth planes.
  M=np.array(list(map(float,x['clip_to_world'].split(',')))).reshape(4,4);req(np.all(np.isfinite(M))and abs(np.linalg.det(M))>1.e-15,'Actual invertible camera')
  T=np.linalg.inv(M)
  def project(points):
   q=np.column_stack((points,np.ones(len(points))))@T;req(np.all(np.isfinite(q)),'Actual projective coordinates');return np.column_stack(((q[:,0]/q[:,3]+1)*640,(1-q[:,1]/q[:,3])*360)),q[:,3]
  pix,w=project(v[:,:3])
  if np.any(w<=0)or np.any(pix<0)or np.any(pix[:,0]>=1280)or np.any(pix[:,1]>=720):continue
  import cv2
  projected=np.zeros((720,1280),np.uint8)
  # True registered triangle union, not a bounding rectangle or ad-hoc pink threshold.
  for tri in indices:cv2.fillConvexPoly(projected,np.rint(pix[tri]*16).astype(np.int32),1,shift=4)
  inner=cv2.erode(projected,np.ones((3,3),np.uint8))>0;outer=(cv2.dilate(projected,np.ones((9,9),np.uint8))>0)&~(cv2.dilate(projected,np.ones((3,3),np.uint8))>0)
  req(np.count_nonzero(custom&~(cv2.dilate(projected,np.ones((5,5),np.uint8))>0))==0,'No unrelated custom-depth source outside projected actual aggregate polygon')
  # Reconstruct physical scene/custom samples against registered support triangle at pixel.
  # No general terrain classifier; projected boundary ring is only an exclusive-role negative control.
  unknown=int(np.count_nonzero(custom&~visible&~occluded));strict_visible=0;coplanar=0
  ys,xs=np.nonzero(visible&inner)
  if len(xs):
   n=np.column_stack((2*(xs+.5)/1280-1,1-2*(ys+.5)/720,a[ys,xs],np.ones(len(xs))))@M;world=n[:,:3]/n[:,3,None]
   # Use true registered vertices and triangle support; triangle bbox filtering avoids treating an AABB as source.
   # Screen-local triangle windows bound cost by actual patch area, not every source triangle times the full screen.
   lookup=np.full((720,1280),-1,np.int32);lookup[ys,xs]=np.arange(len(xs));strict_seen=np.zeros(len(xs),bool);ambiguous_seen=np.zeros(len(xs),bool)
   for tri in indices:
    p=v[tri,:3];lo=p[:,:2].min(axis=0)-.03;hi=p[:,:2].max(axis=0)+.03
    mn=np.maximum(0,np.floor(pix[tri].min(axis=0)-2).astype(int));mx=np.minimum([1279,719],np.ceil(pix[tri].max(axis=0)+2).astype(int));cand=lookup[mn[1]:mx[1]+1,mn[0]:mx[0]+1].ravel();cand=cand[cand>=0]
    cand=cand[np.all(world[cand,:2]>=lo,axis=1)&np.all(world[cand,:2]<=hi,axis=1)]
    if not len(cand):continue
    A=np.column_stack((p[1,:2]-p[0,:2],p[2,:2]-p[0,:2]));det=np.linalg.det(A)
    if abs(det)<1.e-10:continue
    uv=(world[cand,:2]-p[0,:2])@np.linalg.inv(A).T;ok=(uv[:,0]>=-1.e-5)&(uv[:,1]>=-1.e-5)&(uv.sum(axis=1)<=1.00001)
    dst=cand[ok];uv=uv[ok];weights=np.column_stack((1-uv.sum(axis=1),uv));top=weights@p[:,2];support=weights@v[tri,5]
    positive=(np.abs(world[dst,2]-top)<=.03)&(top-support>.06)
    strict_seen[dst[positive]]=True;ambiguous_seen[dst[(np.abs(world[dst,2]-top)<=.03)&~positive]]=True
   strict_visible=int(strict_seen.sum());coplanar=int((ambiguous_seen&~strict_seen).sum())
  proof.append(dict(patch=x['patch'],band=int(x['band']),station=int(x['station']),view=int(x['view']),lit=str(base),projected_inside=int(inner.sum()),outside_ring=int(outer.sum()),outside_role_pixels=int((custom&outer).sum()),custom_pixels=int(custom.sum()),scene_equal_visible=int(visible.sum()),occluded=int(occluded.sum()),unmatched=unknown,strict_above_support_pixels=strict_visible,coplanar_ambiguous_pixels=coplanar))
 # Three actual viewing bands on same fixed patch, true source-excluded ring,
 # visible material opacity and source-above-support; never infer appearance of
 # the other terrain role or exact resolved Lit frame from R32 alone.
 groups={k:[z for z in proof if z['patch']==k]for k in gs}
 possible=[k for k,v in groups.items()if {z['band'] for z in v if z['strict_above_support_pixels']>=16 and z['outside_ring']>=16 and z['outside_role_pixels']==0}=={0,1,2}]
 return dict(status='ACTUAL_ROLE_VISIBLE_NEAR_MID_CLOSE_REVIEW_REQUIRED' if possible else 'HOLD_AGGREGATE_VISIBLE_ROLE_OR_DISTANCE_OPPORTUNITY',actual_patches=groups,same_patch_all_three_bands=possible,main_depth_role_exclusive=True,painted_underlay_classification=False,bare_ring_or_double_surface_visual_acceptance=False,release=False)
