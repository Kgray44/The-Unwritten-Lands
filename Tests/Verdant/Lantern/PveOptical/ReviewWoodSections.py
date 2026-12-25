"""Private native source triangle cross sections; no image/bounds surrogate."""
import argparse,csv,hashlib,json,math,re
from pathlib import Path
from collections import defaultdict,Counter
ROOT_CM=-1.769531
MERGE_CM=.001
PLANE_EPS_CM=1e-6
WOOD={
'/ProceduralVegetationEditor/SampleAssets/StarterContent/DeciduousTree_01/Materials/MI_PVE_Tree_01_Bark.MI_PVE_Tree_01_Bark',
'/ProceduralVegetationEditor/SampleAssets/StarterContent/DeciduousTree_01/Materials/MI_LeafTree_01_Bark.MI_LeafTree_01_Bark'}
def req(x,m):
 if not x:raise ValueError(m)
def sha(p):
 with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def intersect(t,z):
 ds=[p[2]-z for p in t]
 if min(ds)>PLANE_EPS_CM or max(ds)<-PLANE_EPS_CM:return None
 req(all(abs(d)>PLANE_EPS_CM for d in ds),'vertex/coplanar cut: hold this exact height')
 hits=[]
 for i,j in ((0,1),(1,2),(2,0)):
  if ds[i]*ds[j]<0:
   u=ds[i]/(ds[i]-ds[j]);hits.append(tuple(t[i][k]+u*(t[j][k]-t[i][k]) for k in (0,1)))
 req(len(hits)==2 and math.dist(*hits)>MERGE_CM,'degenerate/nonmanifold triangle cut')
 return tuple(hits)
def inside(p,poly):
 x,y=p;odd=False
 for a,b in zip(poly,poly[1:]+poly[:1]):
  if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]:odd=not odd
 return odd
def point_segment(p,a,b):
 v=(b[0]-a[0],b[1]-a[1]);d=v[0]*v[0]+v[1]*v[1];req(d>0,'zero contour edge')
 t=max(0.,min(1.,((p[0]-a[0])*v[0]+(p[1]-a[1])*v[1])/d))
 return math.dist(p,(a[0]+v[0]*t,a[1]+v[1]*t))
def cross(a,b,c):return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
def simple(poly):
 # Contours are modest cross sections. Reject intersecting / overlapping
 # nonadjacent edges, rather than trusting a self crossing polygon's radius.
 n=len(poly)
 req(n<=4096,'bounded contour too complex')
 for i in range(n):
  a,b=poly[i],poly[(i+1)%n]
  for j in range(i+2,n):
   if i==0 and j==n-1:continue
   c,d=poly[j],poly[(j+1)%n]
   if max(a[0],b[0])+MERGE_CM<min(c[0],d[0]) or max(c[0],d[0])+MERGE_CM<min(a[0],b[0]) or max(a[1],b[1])+MERGE_CM<min(c[1],d[1]) or max(c[1],d[1])+MERGE_CM<min(a[1],b[1]):continue
   x,y,u,v=cross(a,b,c),cross(a,b,d),cross(c,d,a),cross(c,d,b)
   if x*y<=0 and u*v<=0:return False
 return True
def cross_section(triangles,height_m,root_cm=ROOT_CM):
 req(math.isfinite(height_m) and 0.<height_m<4.1,'actual bounded cross-section height')
 z=root_cm+100*height_m;verts=[];buckets=defaultdict(list);edges=set();adj=defaultdict(list);contributors=Counter()
 def vertex(p):
  q=tuple(math.floor(x/MERGE_CM) for x in p);near=[]
  for dx in (-1,0,1):
   for dy in (-1,0,1):
    near.extend(i for i in buckets[(q[0]+dx,q[1]+dy)] if math.dist(verts[i],p)<=MERGE_CM)
  req(len(near)<=1,'ambiguous native contour weld')
  if near:return near[0]
  i=len(verts);verts.append(p);buckets[q].append(i);return i
 for meta,t in triangles:
  hit=intersect(t,z)
  if hit is None:continue
  a,b=map(vertex,hit);key=tuple(sorted((a,b)))
  req(a!=b and key not in edges,'duplicate or collapsed source edge')
  edges.add(key);adj[a].append(b);adj[b].append(a);contributors[meta]+=1
 req(edges and all(len(v)==2 for v in adj.values()),'open/nonmanifold actual wood contour')
 visited=set();loops=[]
 for start in adj:
  if start in visited:continue
  path=[start];previous=None;cur=start
  while True:
   visited.add(cur);opts=[x for x in adj[cur] if x!=previous]
   req(opts,'open contour');nxt=opts[0]
   if nxt==start:break
   req(nxt not in visited,'unexpected intersecting contour')
   path.append(nxt);previous,cur=cur,nxt
  poly=[verts[i] for i in path];req(len(poly)>=3 and simple(poly),'self-crossing or invalid native contour')
  loops.append(poly)
 trunk=[p for p in loops if inside((0.,0.),p)]
 req(len(trunk)==1,'no uniquely closed actual wood contour enclosing root axis')
 poly=trunk[0];edgepairs=list(zip(poly,poly[1:]+poly[:1]));terms=[a[0]*b[1]-b[0]*a[1]for a,b in edgepairs];area2=sum(terms)
 req(abs(area2)>MERGE_CM**2,'degenerate trunk section area')
 centroid=tuple(sum((a[k]+b[k])*w for (a,b),w in zip(edgepairs,terms))/(3*area2) for k in (0,1))
 req(inside(centroid,poly),'actual area centroid outside wood')
 minr=min(point_segment(centroid,a,b) for a,b in edgepairs);maxr=max(math.dist(centroid,p) for p in poly)
 req(minr>MERGE_CM and maxr>=minr,'actual finite wood radius')
 return dict(height_m=height_m,plane_z_cm=z,actual_closed_loops=len(loops),trunk_edges=len(poly),area_m2=abs(area2)*.5e-4,centroid_cm=centroid,min_bark_radius_m=minr*.01,max_bark_radius_m=maxr*.01,axis_error_m=math.hypot(*centroid)*.01,contour_weld_uncertainty_m=MERGE_CM*.01,source_edge_contributors=dict(contributors),actual_wood_readback=True)
def read_triangles(path):
 rows=[];seen=set()
 with Path(path).open(encoding='utf-8',newline='') as f:
  reader=csv.DictReader(f,delimiter='\t')
  keys=['node','part','triangle','material']+[f'{a}{k}_cm' for a in 'abc' for k in 'xyz']
  req(reader.fieldnames==keys,'exact private wood triangle schema')
  for r in reader:
   node,part,tri=(int(r[x]) for x in keys[:3]);mat=r['material']
   req((node,part,tri) not in seen and node>=-1 and part>=-1 and tri>=0 and (node==-1)==(part==-1) and mat in WOOD,'exact unique native wood triangle identity')
   seen.add((node,part,tri));t=tuple(tuple(float(r[f'{a}{k}_cm'])for k in 'xyz')for a in 'abc')
   req(all(math.isfinite(q)for p in t for q in p),'finite actual wood coordinates');rows.append((f'{node}:{part}:{mat}',t))
 req(0<len(rows)<=250000,'bounded native wood triangle count')
 return rows
def inspect(log,tri_path,radius,halfheight):
 req(math.isfinite(radius) and math.isfinite(halfheight) and 0<radius<=halfheight and 2*halfheight<=4.0,'actual canonical capsule dimensions required')
 text=Path(log).read_text(encoding='utf-8',errors='replace')
 matches=re.findall(r'PVE_WOOD_SOURCE_PASS ([^\r\n]+)',text);req(len(matches)==1 and 'PVE_OPTICAL_END code=0' in text,'actual completed native geometry source audit')
 fields=lambda x:dict(re.findall(r'(\w+)=([^\s]+)',x));r=fields(matches[0]);req(r['actual_triangles']=='1' and r['asset_mutation']=='0' and r['release']=='0' and abs(float(r['native_min_z_cm'])-ROOT_CM)<.01,'actual native source identity')
 logs=[fields(x)for x in re.findall(r'PVE_WOOD_PART ([^\r\n]+)',text)]
 req(len(logs)==int(r['nodes'])+1 and len({int(x['node'])for x in logs})==len(logs) and any(x['node']=='-1'for x in logs),'complete actual base and all assembly node rows')
 req(all(int(x['actual_triangles'])==int(x['wood'])+int(x['leaf']) and int(x['wood'])==int(x['retained'])+int(x['outside']) for x in logs),'actual per-node material inventory')
 req(all(sum(int(x[k])for x in logs)==int(r[k])for k in ('wood','leaf','retained','outside')),'native total inventory')
 rows=read_triangles(tri_path);req(len(rows)==int(r['retained']),'actual exact retained wood triangle count')
 actual_counts=Counter(x.split(':',2)[0]for x,_ in rows)
 req(all(actual_counts[l['node']]==int(l['retained'])for l in logs),'actual retained triangle rows by node')
 heights=[radius+(2*halfheight-2*radius)*i/4 for i in range(5)];sections=[]
 for h in heights:
  try:sections.append(cross_section(rows,h,float(r['native_min_z_cm'])))
  except ValueError as exc:sections.append(dict(height_m=h,actual_wood_readback=False,hold=str(exc)))
 return dict(status='ACTUAL_WOOD_CROSS_SECTIONS_PENDING_PHYSICAL_SLOT_REVIEW' if all(x['actual_wood_readback']for x in sections) else 'HOLD_ACTUAL_WOOD_CROSS_SECTION_TOPOLOGY',actual_log_sha256=sha(log),private_triangle_sha256=sha(tri_path),native_inventory=r,canonical_capsule_radius_m=radius,canonical_capsule_halfheight_m=halfheight,sections=sections,caps_and_world_fit_qualified=False,release_eligible=False)
def main():
 p=argparse.ArgumentParser();p.add_argument('--log',type=Path,required=True);p.add_argument('--triangles',type=Path,required=True);p.add_argument('--radius',type=float,required=True);p.add_argument('--halfheight',type=float,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 root=Path(r'D:\UnwrittenLands');e=root/'Evidence'
 req(all(x.resolve()==x and x.is_relative_to(root) for x in (a.log,a.triangles,a.output)) and a.output.is_relative_to(e) and not a.output.exists(),'private D-only output, no overwrite')
 result=inspect(a.log,a.triangles,a.radius,a.halfheight);a.output.write_text(json.dumps(result,indent=2));print(json.dumps(result))
 return 0 if result['status'].startswith('ACTUAL_') else 1
if __name__=='__main__':raise SystemExit(main())
