"""Native CPD coverage and selected-shot readback, distinct from optical acceptance."""
import math,re
from collections import Counter
def rows(raw,tag):
 pat=re.compile(r'\b'+re.escape(tag)+r'\s+(.*)$',re.M)
 return [dict(re.findall(r'(\w+)=([^\s]+)',q)) for q in pat.findall(raw)]
def req(ok,reason):
 if not ok:raise ValueError(reason)
def n(v):
 f=float(v);req(math.isfinite(f),'finite actual native value required');return f
def v2(s):
 v=tuple(n(x) for x in s.split(','));req(len(v)==2,'native wind pair');return v
def coverage(raw):
 scans={4,5,6} # actual original Fern, Grass, Flower role ordinals
 sources={}
 for q in rows(raw,'STUDIO_GROUND_SOURCE'):
  k=(int(q['role']),int(q['variant']))
  if k[0] in scans:
   h=n(q['height_m'])*100.;req(h>=1.,'real source height')
   req(k not in sources or abs(sources[k]-h)<.002,'inconsistent actual native source dimensions')
   sources[k]=h
 actual=rows(raw,'STUDIO_SCAN_ROOTED_BATCH');batches=rows(raw,'STUDIO_ART_BATCH')
 def key(q):return q['tile'],int(q['role']),int(q['variant']),int(q['count'])
 expected=Counter(key(q) for q in batches if int(q['role']) in scans);measured=Counter(key(q) for q in actual)
 req(expected and measured==expected,'exact all original rooted native batch coverage, no omissions')
 for q in actual:
  k=(int(q['role']),int(q['variant']));req(k in sources and abs(sources[k]-n(q['height']))<=.002 and n(q['height'])>=1.,'CPD source height disagreement')
  req(q['registered']=='1' and q['wpo']=='1' and int(q['count'])>0,'actual registered rooted native data')
  for k in ('heel_z','heel_x','heel_y'):n(q[k])
 counts=Counter()
 for q in actual:counts[int(q['role'])]+=int(q['count'])
 req(set(counts)==scans,'actual three authentic rooted scan roles')
 return {'actual_registered_original_batches':len(actual),'actual_role_instance_registrations':dict(counts),'repeated_stream_registrations_included':True,'source_height_verified':True,'visual_motion_qualified':False}
def macro(raw,target='ForestFern',expected_count=12):
 shots=[q for q in rows(raw,'STUDIO_GROUND_MACRO_SHOT') if q['target']==target]
 root=[q for q in rows(raw,'STUDIO_GROUND_ROOT_WIND') if q['scene']==target]
 req(len(shots)==expected_count and len(root)>=expected_count,'actual selected macro CPD rows absent')
 checked=[]
 for shot in shots:
  match=[q for q in root if q['id']==shot['id'] and q['frame']==shot['frame']]
  req(len(match)==1,'exact shot-frame registered root witness')
  q=match[0];req(q['cpd_match']==q['registered']==q['heel_match']=='1' and q['role']==shot['role'] and n(q['height'])>=1.,'actual source CPD / heel match')
  for k in ('root_z','root_x','root_y'):n(q[k])
  scale=tuple(n(x) for x in q['pose_scale'].split(','));req(len(scale)==3 and min(scale)>0,'actual root pose scale')
  w,m,s=v2(q['owner_mps']),v2(q['mpc_mps']),v2(shot['wind_mps']);req(math.dist(w,m)<=.03 and math.dist(w,s)<=.03,'actual same-frame MPC/owner wind mismatch')
  checked.append({'id':q['id'],'frame':int(q['frame']),'role':int(q['role']),'index':int(q['index']),'local_root_cm':[n(q['root_x']),n(q['root_y']),n(q['root_z'])],'source_height_cm':n(q['height']),'pose_scale':scale,'provider_mps':m,'owner_mps':w})
 first=checked[0]
 req(all(all(q[k]==first[k] for k in ('id','role','index','local_root_cm','source_height_cm','pose_scale')) for q in checked),'same actual source/seat/offset throughout matched capture')
 completions=[q for q in rows(raw,'STUDIO_FERN_TRANSMISSION_MOTION_COMPLETE') if q['target']==target]
 owners=[q for q in rows(raw,'STUDIO_GROUND_ROOT_MPC_COMPLETE') if q['target']==target]
 req(len(completions)==len(owners)==expected_count,'actual completion shared MPC evidence')
 for q in checked:
  c=[x for x in completions if x['id']==q['id'] and int(x['request_frame'])==q['frame']];m=[x for x in owners if x['id']==q['id'] and int(x['request_frame'])==q['frame']]
  req(len(c)==len(m)==1 and c[0]['complete_frame']==m[0]['complete_frame'] and int(c[0]['complete_frame'])>q['frame'],'exact native completion frame shared MPC')
  m=m[0];req(math.dist(v2(m['mpc_mps']),v2(m['owner_mps']))<=.03 and math.dist(v2(m['mpc_mps']),q['provider_mps'])<=.03,'actual completion MPC versus request')
  q['complete_frame']=int(c[0]['complete_frame']);q['completion_provider_mps']=v2(m['mpc_mps'])
 return {'actual_selected_shot_root_wind':checked,'actual_heel_and_cpd_match':True,'actual_completion_shared_mpc_match':True,'physical_root_pixel_claim':False,'optical_motion_qualified':False}