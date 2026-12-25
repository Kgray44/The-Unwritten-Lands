"""Generate private exact native source plan; default read-only. No UE or assets."""
import argparse,hashlib,json,math
from pathlib import Path
import BermudaMediumSwardAssembly as M
B=M.B
DEN=M.ROOT_ORDINAL_DENOMINATOR

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def plan(report,source,alpha,expected):
    B.require(sha(report)==expected,'exact reviewed root-seated source report required')
    doc=json.loads(report.read_bytes());B.require(doc['status']=='ACTUAL_RAW_ROOT_SEATED_MASKED_MEDIUM_CELL_NATIVE_NOT_RUN' and doc['scale']==1. and doc['fbx_sha256']==B.FBX_PIN and doc['alpha_sha256']==B.ALPHA_PIN and not doc['release_eligible'],'actual corrected raw report, not rejected predecessor')
    blades,_=B.blades(source,alpha);parts=[]
    for result in doc['results']:
        rows=result['rows'];stats=result['stats'];n=len(rows);B.require(0<n<DEN and n==stats['roots'] and len({r['id'] for r in rows})==n and stats['root_pair_conflicts']==0 and stats['root_pair_separation_m']==.008,'complete bounded actual physical root roster')
        actual=M.PhysicalRoots();corners=[];attributes=[];roots=[];distinct={};used=0
        for i,row in enumerate(rows):
            b=blades[row['source']];B.require(row['source'] in M.NAMES,'only intended genuine source shapes');x,y,yaw=row['x_px'],row['y_px'],row['yaw'];points=M.actual_points(b,x,y,yaw)
            B.require(actual.clears(points) and math.dist(points[0],row['nominal_root_m'])<1.e-12 and len(points)-1==len(row['actual_bottom_vertices_m']) and all(math.dist(a,c)<1.e-12 for a,c in zip(points[1:],row['actual_bottom_vertices_m'])),'independent actual root footprint, no inter-root overlap');actual.add(points)
            V=b.vertices.copy();V[:,:2]=B.rotate(V[:,:2],yaw)+[x*M.STEP,y*M.STEP];N=b.normals.reshape(-1,3).copy();N[:,:2]=B.rotate(N[:,:2],yaw);N=N.reshape(-1,3,3)
            # Explicit same native OBJ conversion as previous actual qualified import.
            # Serialize to the exact source OBJ decimal precision before reflection.
            def q(a):return float(f'{float(a):.9f}')
            root=(x*M.STEP,-y*M.STEP);ordinal=(i+.5)/DEN
            root_row=dict(ordinal=i,id=row['id'],source=row['source'],nominal_m=list(root),actual_bottom_m=[[p[0],-p[1]] for p in points[1:]])
            roots.append(root_row)
            for k,ids in enumerate(b.tri):
                tri=[];attrs=[]
                for c,j in enumerate(ids):
                    vx,vy,vz=map(q,V[j]);u,v=map(q,b.uv[k,c]);nx,ny,nz=map(q,N[k,c]);p=(100*vx,-100*vy,100*vz);a=(root,(vz,ordinal),i)
                    B.require(0<=vz<=.097751 and abs(nx*nx+ny*ny+nz*nz-1)<1.e-5,'source height/normal outside preserved shader contract')
                    key=tuple(round(k,5) for k in p);B.require(distinct.setdefault(key,a)==a,'source position ambiguously shared between distinct roots')
                    tri.append((p,(u,1-v),(nx,-ny,nz)));attrs.append(a)
                corners.append(tri);attributes.append(attrs)
            used+=len(b.tri)
        B.require(used==stats['triangles']==len(corners)<=M.CELL_CAP and all(n in stats['source_variants'] and stats['source_variants'][n]>0 for n in M.NAMES),'complete real triangle palette')
        lo=[min(c[0][i] for t in corners for c in t) for i in range(3)];hi=[max(c[0][i] for t in corners for c in t) for i in range(3)]
        B.require(abs(lo[2])<=1.e-10 and hi[2]<=9.7751,'actual source bounds')
        radius=max(math.hypot(c[0][0],c[0][1])*.01 for t in corners for c in t)
        max_offset=max(math.dist(r['nominal_m'],q) for r in roots for q in r['actual_bottom_m'])
        B.require(radius+.003<=.80 and max_offset<=.028251,'same physical clearance/actual heel envelope')
        index=len(parts);name=f'SM_BermudaMediumSwardRootUV_CPU_{index:02d}'
        spec=dict(name=name,package='/Game/Foundry/StudioMeadowPrototype/BermudaPatch/MediumSward/'+name,seed=result['seed'],stats=stats,reference=corners,attrs=attributes,roots=roots,source_vertices=len(distinct),bounds_min_cm=lo,bounds_max_cm=hi,native_static_radius_m=radius,native_clearance_radius_m=radius+.003,max_actual_bottom_offset_m=max_offset,root_denominator=DEN)
        parts.append((spec,rows,blades))
    B.require(len(parts)==2,'exact two distinct source cells');return parts

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--raw-report',type=Path,required=True);p.add_argument('--raw-sha',required=True);p.add_argument('--fbx',type=Path,required=True);p.add_argument('--alpha',type=Path,required=True);p.add_argument('--private-output',type=Path);a=p.parse_args()
    parts=plan(a.raw_report,a.fbx,a.alpha,a.raw_sha)
    summary=dict(status='EXACT_MEDIUM_SWARD_SOURCE_PLAN_NATIVE_NOT_RUN',report_sha256=a.raw_sha,fbx_sha256=B.FBX_PIN,alpha_sha256=B.ALPHA_PIN,root_denominator=DEN,source_scale=1.,near_triangle_cap=M.NEAR_CAP,parts=[{k:v for k,v in s.items() if k not in ('reference','attrs','roots')} for s,_,_ in parts],actual_native_render=False,release_eligible=False)
    if a.private_output:
        out=a.private_output;B.require(out.resolve()==out and str(out).startswith('D:\\UnwrittenLands\\') and not out.exists(),'fresh D private output only');out.mkdir()
        for i,(s,rows,blades) in enumerate(parts):
            obj=out/(s['name']+'.obj');B.write_obj(obj,rows,blades,s['stats']['triangles']);s['obj_sha256']=sha(obj);spec=out/(s['name']+'.json');spec.write_text(json.dumps(s,separators=(',',':')),encoding='ascii');summary['parts'][i].update(obj_sha256=sha(obj),spec_sha256=sha(spec),obj_path=str(obj),spec_path=str(spec))
        (out/'NativeSourcePlan.json').write_text(json.dumps(summary,indent=2),encoding='utf8')
    print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
