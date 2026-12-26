"""Actual grouped named-site local walk, paired Lit and water-class raster review."""
import hashlib,math,re
from pathlib import Path
import numpy as np
from PIL import Image
SITES=('LakeShore','FallsTop','FallsFoot','Outlet')
def req(x,m):
 if not x:raise ValueError(m)
def rows(raw,name):
 return [dict(re.findall(r'(\w+)=([^\s]+)',x))for x in re.findall(r'\b'+name+r' ([^\r\n]+)',raw)]
def vec(x,n):
 v=tuple(map(float,x.split(',')));req(len(v)==n and all(math.isfinite(a)for a in v),'Actual finite camera/target');return v
def sha(p):
 with p.open('rb')as f:return hashlib.file_digest(f,'sha256').hexdigest()
def inspect(raw,profile):
 req(not rows(raw,'STUDIO_HANAMI_NAMED_WATER_HOLD'),'Actual named site HOLD')
 begin=rows(raw,'STUDIO_HANAMI_NAMED_WATER_APPROACH_BEGIN');walk=rows(raw,'STUDIO_HANAMI_NAMED_WATER_APPROACH_PASS')
 frame=rows(raw,'STUDIO_HANAMI_NAMED_WATER_FRAME');complete=rows(raw,'STUDIO_HANAMI_NAMED_WATER_COMPLETE')
 req([x['site']for x in begin]==[x['site']for x in walk]==list(SITES),'Actual four physical local approaches')
 req([(x['site'],x['selector'])for x in frame]==[(x['site'],x['selector'])for x in complete]==[(s,b)for s in SITES for b in ('Lit','ShadingModel')],'Actual paired Lit and material class raster per named site')
 end=rows(raw,'STUDIO_HANAMI_NAMED_WATER_PASS');req(len(end)==1 and end[0]['sites']=='4' and end[0]['frames']=='8' and end[0]['actual_local_approaches']=='4' and end[0]['direct_camera']==end[0]['optical_mask_review_pending']=='1','Actual native terminal')
 out={}
 for i,(s,b,w)in enumerate(zip(SITES,begin,walk)):
  req(b['actual_input']=='1' and b['post_commit_relocations']==w['post_commit_relocations']=='0' and int(b['diagnostic_relocations'])>=1 and int(b['corridor_samples'])>=math.ceil(float(b['corridor_cm'])/25.) and 100<=float(w['walked_cm']) and 100<=float(w['actual_along_cm'])<=250 and w['actual_grounded']==w['actual_clear_physical_ray']==w['actual_water_contact']=='1','Actual input/collision/corridor and no postcommit relocation '+s)
  a,z=frame[2*i:2*i+2];d,e=complete[2*i:2*i+2]
  req(all(a[k]==z[k]for k in ('eye_cm','aim','fov','wet_target_m','pixel')) and a['fov']=='60' and a['dry_camera']==z['dry_camera']==a['actual_view']==z['actual_view']=='1','Exact matched actual camera '+s)
  px=vec(a['pixel'],2);eye=vec(a['eye_cm'],3);aim=vec(a['aim'],3);target=vec(a['wet_target_m'],2)
  images=[]
  for row,done in ((a,d),(z,e)):
   p=Path(profile)/'Saved/Screenshots'/f"StudioHanamiNamedWater-{s}-{row['selector']}.png"
   req(row['frame']==done['request_frame'] and int(done['complete_frame'])>int(row['frame']) and p.stat().st_size==int(done['bytes'])>8192,'Actual committed native screenshot '+s)
   with Image.open(p)as im:
    req(im.format=='PNG'and im.size==(1280,720),'Actual 1280x720 native raster')
    images.append((p,np.asarray(im.convert('RGB'))))
  lit,mask=images[0][1],images[1][1];wet=np.all(mask==(186,186,255),axis=2)
  x,y=map(lambda a:int(round(a)),px);req(16<=x<1264 and 16<=y<704,'Actual target viewport')
  local=wet[y-6:y+7,x-6:x+7];req(int(local.sum())>=24 and int(wet.sum())>=100,'Actual visible SingleLayerWater near predeclared named target '+s)
  req(np.unique(lit.reshape(-1,3),axis=0).shape[0]>32,'Actual nonuniform Lit view')
  out[s]=dict(walk_cm=float(w['walked_cm']),eye_cm=eye,aim=aim,water_target_m=target,pixel=px,actual_local_water_pixels=int(local.sum()),actual_total_water_pixels=int(wet.sum()),images={p.name:sha(p)for p,_ in images})
 req(len({h for s in out.values()for h in s['images'].values()})==8,'Distinct actual files')
 return dict(status='ACTUAL_NAMED_ROSEWATER_DIRECT_WATER_MASK_VISIBLE_PENDING_ART_REVIEW',sites=out,actual_direct_optical_water=True,actual_flow_or_gust_qualified=False,release_eligible=False)
