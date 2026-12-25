"""Authentic source-only feathered clump templates; never rescale or author assets.
Each alternative is independently reusable geometry, not pieces of a joined
mesh. The same original source ordinal may appear in different alternatives,
but every individual template and future instance has unique blade ownership.
"""
import argparse,hashlib,json,math
from pathlib import Path
from BermudaRootPartition import exact,partition,ROOTS,TRIANGLES,OBJ_SHA,ATTR_SHA,REPORT_SHA
from BermudaPatchAssembly import ALPHA_PIN,STEP_M,ATLAS_CLIP,Blade,silhouette,mix,unit
import numpy as np
from PIL import Image,ImageDraw

# cm-scale native foliage footprints, no scaling of any blade or atlas. Centers
# are inside the exact original 50cm root square with support beyond the edge.
SPECS=(
 ('small_round',-.100,.075,.065,.075,.23,101),
 ('small_elliptic',.105,-.085,.090,.055,.80,107),
 ('small_fringe',-.090,-.100,.105,.053,1.13,113),
 ('medium_round',.050,.070,.105,.105,.35,127),
 ('medium_elliptic',-.060,.025,.135,.085,1.90,131),
 ('medium_wild',.025,-.055,.120,.105,.64,137),
 ('large_asymmetric',-.015,.035,.145,.120,1.24,139),
 ('large_spreading',.025,-.020,.155,.105,2.51,149),
 ('dense_rounded',0.,0.,.172,.165,.51,151),
 ('dense_lobed',.005,-.005,.174,.146,1.72,157),
 ('dense_elongate',-.008,.003,.172,.127,2.17,163),
 ('dense_fringe',.012,.003,.165,.151,.82,167),
)
def req(b,m):
 if not b:raise ValueError(m)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def smooth(t):t=max(0.,min(1.,t));return t*t*(3.-2.*t)
def taper(spec,xy):
 _,cx,cy,a,b,rot,seed=spec;c,s=math.cos(rot),math.sin(rot);x,y=xy[0]-cx,xy[1]-cy
 u=(c*x+s*y)/a;v=(-s*x+c*y)/b;theta=math.atan2(v,u)
 boundary=1.+.13*math.cos(3*theta+2*math.pi*unit(seed^1))+.07*math.sin(5*theta+2*math.pi*unit(seed^2))+.06*math.cos(theta+2*math.pi*unit(seed^3))
 q=math.hypot(u,v)/boundary
 core=.76 if spec[0].startswith('dense_') else .58
 return q,1.-smooth((q-core)/(1.07-core))
def choose(spec,roots):
 return sorted(i for i,p in roots.items() if (lambda q,w:w>0. and unit(mix(spec[-1]^mix(i)))<w)(*taper(spec,p)))
def part(source,spec):
 vertices,owner,roots,bottom,faces=source;name,cx,cy,a,b,rot,seed=spec
 ids=choose(spec,roots);owned=set(ids);req(len(ids)==len(owned)>0,'native root ownership')
 vi=[k for k,o in enumerate(owner) if o in owned];fi=[k for k,(o,_) in enumerate(faces) if o in owned]
 local=[(vertices[k][0]-cx,-(vertices[k][1]-cy),vertices[k][2]) for k in vi]
 radius=max(math.hypot(x,y) for x,y,z in local);req(radius<.395,'source radius larger than original')
 req(all(max(abs(z) for z in roots[i])<.245 for i in ids),'source root at clipped rectangular boundary')
 rr=[]
 for i in ids:
  x,y=roots[i];bx,by=bottom[i];q,w=taper(spec,(x,y))
  row=dict(original_ordinal=i,ordinal_uv=(i+.5)/ROOTS,root_xy_m=[x-cx,-(y-cy)],bottom_xy_m=[bx-cx,-(by-cy)],normalized_radius=q,selection_weight=w)
  req(math.dist(row['root_xy_m'],row['bottom_xy_m'])<=.028251,'actual heel offset changed');rr.append(row)
 core=sum(r['normalized_radius']<=(.76 if name.startswith('dense_') else .58) for r in rr);edge=sum(r['normalized_radius']>.82 for r in rr)
 return dict(name=name,source_center_m=[cx,cy],native_ue_translation_m=[cx,-cy],nominal_ellipse_semiaxes_m=[a,b],nominal_rotation_rad=rot,seed=seed,native_static_radius_m=radius,clearance_radius_m=math.ceil(radius*1000.)/1000.+.002,source_vertices=len(vi),source_triangles=len(fi),source_roots=len(ids),core_roots=core,feather_edge_roots=edge,source_face_index_sha256=hashlib.sha256(','.join(map(str,fi)).encode()).hexdigest(),source_face_reference_sha256=hashlib.sha256(('\n'.join(faces[k][1] for k in fi)).encode()).hexdigest(),root_rows=rr)
def masks(directory,alpha_path,source):
 req(sha(alpha_path)==ALPHA_PIN,'exact actual source alpha atlas')
 with Image.open(alpha_path) as im:
  req(im.mode=='I;16' and im.size==(2048,2048),'exact linear alpha source');alpha=np.asarray(im,dtype=np.float32)/65535.
 vertices,_,roots,_,faces=source;V=np.asarray(vertices);uv=[]
 for line in (directory/'BermudaPatch_candidate.obj').read_text().splitlines():
  if line.startswith('vt '):uv.append(tuple(map(float,line.split()[1:])))
 UV=np.asarray(uv);by={i:[] for i in roots}
 for i,line in faces:by[i].append([tuple(map(int,v.split('/'))) for v in line.split()[1:]])
 out={}
 for i,rows in by.items():
  ind=sorted({v-1 for row in rows for v,_,_ in row});index={v:k for k,v in enumerate(ind)}
  tris=np.asarray([[index[v-1] for v,_,_ in row] for row in rows],int);tex=np.asarray([[UV[t-1] for _,t,_ in row] for row in rows])
  blade=Blade(str(i),V[ind],tris,tex,np.empty((0,)),0.)
  out[i]=silhouette(blade,alpha,0)
 return out
def projected(part,all_masks):
 ids=[r['original_ordinal'] for r in part['root_rows']];rows=[all_masks[i] for i in ids]
 minx=min(x for (x,y),s,m in rows);miny=min(y for (x,y),s,m in rows);maxx=max(x+m.shape[1] for (x,y),s,m in rows);maxy=max(y+m.shape[0] for (x,y),s,m in rows)
 U=np.zeros((maxy-miny,maxx-minx),bool);opaque=np.zeros_like(U);summed=0
 for (x,y),s,m in rows:
  sl=(slice(y-miny,y-miny+m.shape[0]),slice(x-minx,x-minx+m.shape[1]));U[sl]|=m;opaque[sl]|=s;summed+=int(m.sum())
 ys,xs=np.where(U);req(len(xs)>0,'actual alpha-masked native shape empty');bbox=(int(xs.max()-xs.min()+1),int(ys.max()-ys.min()+1));area=int(U.sum())*STEP_M**2
 cx,cy=part['source_center_m'];xx=(np.arange(U.shape[1])+minx+.5)*STEP_M-cx;yy=(np.arange(U.shape[0])+miny+.5)*STEP_M-cy
 # Radial root taper measured separately from projected silhouette: actual leaf
 # overhang can exceed its root support. Shape raster is top-down raw atlas only.
 return dict(masked_union_m2=area,masked_sum_m2=summed*STEP_M**2,opaque_union_m2=int(opaque.sum())*STEP_M**2,masked_bbox_m=[bbox[0]*STEP_M,bbox[1]*STEP_M],masked_bbox_fill=float(U.sum()/(bbox[0]*bbox[1])),masked_area_for_10k_source_triangles=area*10000/part['source_triangles'],source_alpha_clip=ATLAS_CLIP,pixel_m=STEP_M,not_native_optical=True),U,xx,yy

def main():
 ap=argparse.ArgumentParser();ap.add_argument('--source',type=Path,required=True);ap.add_argument('--alpha',type=Path,required=True);ap.add_argument('--out',type=Path,required=True);a=ap.parse_args()
 req(not a.out.exists() and a.out.is_absolute(),'fresh private source report only')
 source=exact(a.source);parts=[part(source,s) for s in SPECS];old=partition(source,2);all_masks=masks(a.source,a.alpha,source)
 previews=[]
 for row in [*old,*parts]:
  key=row.get('name','quarter_'+str(row.get('cell')));m,U,xx,yy=projected(row,all_masks);row['raw_alpha_projection']=m;previews.append((key,row['source_roots'],U,xx,yy))
 a.out.mkdir();report=dict(status='SOURCE_ONLY_AUTHENTIC_FEATHERED_ALTERNATIVES_PENDING_NATIVE_AUTHOR',source_obj_sha256=OBJ_SHA,source_sidecar_sha256=ATTR_SHA,prior_source_report_sha256=REPORT_SHA,source_alpha_sha256=ALPHA_PIN,native_scale=1.,original_root_denominator=ROOTS,original_source_triangles=TRIANGLES,alternative_instance_identity='instance_id plus original_source_ordinal; no local duplicates; alternatives not stitched',all_original_triangle_corner_uv_normal_reference_preserved=True,parts=parts,prior_quarters=old,actual_native_render=False)
 (a.out/'FeatheredSourceManifest.json').write_text(json.dumps(report,indent=2));sheet=Image.new('RGB',(1000,1000),(12,18,13));d=ImageDraw.Draw(sheet)
 for i,(name,roots,U,xx,yy) in enumerate(previews):
  x=(i%4)*250;y=(i//4)*250;d.text((x+8,y+8),f'{name} | {roots} roots',fill='white')
  full=np.zeros((1000,1000),np.uint8)
  ix=np.round((xx+.25)/STEP_M-.5).astype(int);iy=np.round((yy+.25)/STEP_M-.5).astype(int);req(ix.min()>=0 and iy.min()>=0 and ix.max()<1000 and iy.max()<1000,'preview support outside fixed native scale')
  full[np.ix_(iy,ix)]=U*255
  im=Image.fromarray(full).resize((220,220),Image.Resampling.BOX).convert('RGB');sheet.paste(im,(x+15,y+27))
 sheet.save(a.out/'RawAlphaSourceShapeContact.png')
 print(sha(a.out/'FeatheredSourceManifest.json'),sha(a.out/'RawAlphaSourceShapeContact.png'))
if __name__=='__main__':main()
