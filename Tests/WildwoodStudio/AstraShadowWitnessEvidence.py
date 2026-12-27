"""Strict bounded witness; collection PASS is not optical caster identity."""
import hashlib, math, re, struct
from pathlib import Path
SCENES={'BankWalked':[(1090,600),(1120,625),(1150,610),(1000,600),(1215,625),(1120,500)],'OfftrailGround':[(962,337),(982,348),(991,358),(925,375),(1040,350),(960,305)],'OfftrailGroundShifted':[(750,316),(776,328),(795,337),(715,360),(850,325),(765,280)]}
PLANES=('GBufferA','GBufferB','GBufferC','SceneColor','DeviceDepthR32')
def require(ok,why):
 if not ok: raise ValueError(why)
def inspect(raw,folder):
 folder=Path(folder); result={}
 def rows(marker,scene):
  return [dict(re.findall(r'(\w+)=([^\s]+)',line)) for line in raw.splitlines() if f'STUDIO_ASTRA_SHADOW_{marker} scene={scene} ' in line]
 for scene,pixels in SCENES.items():
  done=rows('COMPLETE',scene); require(len(done)==1 and all(done[0].get(k)==v for k,v in {'samples':'6','raw_main':'1','visual_caster_proven':'0','light_changed':'0','material_changed':'0'}.items()),scene+' complete')
  frame=done[0]['frame']; plane=rows('PLANE',scene); require(len(plane)==5 and [p['name'] for p in plane]==list(PLANES),scene+' planes'); files={}
  for p in plane:
   b=int(p['bpp']); path=folder/f'ShadowWitness{scene}{p["name"]}.bin'; data=path.read_bytes(); require(p['frame']==frame and 1<=b<=16 and len(data)==int(p['bytes'])==1280*720*b,scene+' actual bytes'); files[p['name']]=(data,b,hashlib.sha256(data).hexdigest());
  require(plane[-1]['format']=='13' and files['DeviceDepthR32'][1]==4,scene+' depth format');mat=rows('MATRIX',scene);require(len(mat)==4 and [int(m['row']) for m in mat]==list(range(4)) and all(m['frame']==frame for m in mat),scene+' matrix'); M=[[float(v) for v in m['values'].split(',')] for m in mat]; require(all(len(row)==4 and all(math.isfinite(v) for v in row) for row in M),scene+' finite matrix')
  light=rows('LIGHT',scene); require(len(light)==1 and light[0]['frame']==frame,scene+' unique actual sun'); samples=rows('SAMPLE',scene);census=rows('CENSUS',scene);require(len(samples)==len(census)==6,scene+' six samples'); details=[]
  for i,(x,y) in enumerate(pixels):
   s=samples[i];c=census[i];require(s['sample']==c['sample']==str(i) and s['frame']==frame and s['pixel']==f'{x},{y}' and s['inner']==str(int(i<3)),scene+' predefined sample');z=struct.unpack_from('<f',files['DeviceDepthR32'][0],4*(1280*y+x))[0]; require(0<z<=1 and abs(z-float(s['depth']))<=1e-7,scene+' actual depth');clip=(2*(x+.5)/1280-1,1-2*(y+.5)/720,z,1);w=[sum(clip[k]*M[k][j] for k in range(4))for j in range(4)];require(abs(w[3])>1e-8,scene+' projective W');point=[v/w[3] for v in w[:3]];require(math.dist(point,[float(v) for v in s['world_cm'].split(',')])<=.01,scene+' actual depth world')
   cand=[v for v in rows('CANDIDATE',scene) if v['sample']==str(i)];n=int(c['candidates']);require(len(cand)==min(n,32) and c['truncated']==str(int(n>32)) and all(v['bounds_only']=='1' and v['optical_caster']=='0' for v in cand),scene+' bounded caster census'); raw_codes={name:files[name][0][(y*1280+x)*files[name][1]:(y*1280+x+1)*files[name][1]].hex() for name in PLANES[:-1]}; details.append({'sample':i,'raw_codes':raw_codes,'receiver':s['receiver'],'physical_receiver_close':s['receiver_hit']=='1' and 0<=float(s['receiver_error_cm'])<=2.,'sun_query':s['sun_query'],'candidate_bounds':cand,'truncated':n>32})
  lit=folder/f'StudioCoverage{scene}.png';require(lit.is_file() and lit.stat().st_size>1000,scene+' same requested pose Lit file');result[scene]={'lit_sha256':hashlib.sha256(lit.read_bytes()).hexdigest(),'same_render_frame_lit_claim':False,'frame':frame,'planes':{k:v[2]for k,v in files.items()},'samples':details}
 return {'status':'ACTUAL_BOUNDED_RECEIVER_CASTER_CENSUS_COMPLETE_OPTICAL_CAUSE_HOLD','scenes':result,'decoded_material_claim':False,'optical_caster_proven':False}
