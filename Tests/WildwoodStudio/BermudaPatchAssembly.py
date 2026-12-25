"""Deterministic measured native-scale Bermuda blade patch experiment.

Uses only the exact owner-authorized source FBX and provider alpha atlas. No
Unreal, no asset import or edit, no upscaling or source texture modification.
Output privately to a fresh local directory. OBJ candidates retain actual
source triangulated vertices, per-corner UVs and split normals. Source is
CC0; no binary/source atlas is checked into the repository.
"""
import argparse, hashlib, json, math, struct, zlib
from dataclasses import dataclass
from pathlib import Path
import numpy as np
from PIL import Image

FBX_PIN="75ed3a1e1cfa981f587bf781f1b98025bf5d6ee8db4c92150210313c53d261a1"
ALPHA_PIN="2750b808598d2c4116e494c20065a2dbf7fba5a098c3ed445772ff6d02ec3d3c"
ATLAS_CLIP=.333
STEP_M=.0005
PATCH_M=.50
GUARD_M=.080
TRIANGLE_CAP=10000
YAW_COUNT=16
MASK64=(1<<64)-1

def require(ok,msg):
    if not ok: raise ValueError(msg)
def digest(raw):return hashlib.sha256(raw).hexdigest()
def mix(x):
    x=(x+0x9e3779b97f4a7c15)&MASK64
    x=((x^(x>>30))*0xbf58476d1ce4e5b9)&MASK64
    x=((x^(x>>27))*0x94d049bb133111eb)&MASK64
    return x^(x>>31)
def unit(x):return (mix(x)>>11)/(1<<53)
def rotate(xy,yaw):
    angle=2*math.pi*yaw/YAW_COUNT;c,s=math.cos(angle),math.sin(angle)
    return xy@np.array([[c,s],[-s,c]],dtype=np.float64)

@dataclass
class Node:
    name:str
    props:list
    children:list

def child(node,name):
    rows=[x for x in node.children if x.name==name]
    require(len(rows)==1,"missing or duplicate FBX child "+name);return rows[0]

def read_fbx(raw):
    require(raw[:23]==b"Kaydara FBX Binary  \x00\x1a\x00" and struct.unpack_from("<I",raw,23)[0]==7400,"expected exact FBX7400")
    def prop(i):
        tag=chr(raw[i]);i+=1
        scalars={"Y":"h","C":"?","I":"i","F":"f","D":"d","L":"q"}
        if tag in scalars:
            f=scalars[tag];return struct.unpack_from("<"+f,raw,i)[0],i+struct.calcsize("<"+f)
        if tag in "SR":
            n=struct.unpack_from("<I",raw,i)[0];i+=4;v=raw[i:i+n]
            return (v.decode("utf8",errors="strict") if tag=="S" else v),i+n
        if tag in "fdlibc":
            n,enc,l=struct.unpack_from("<III",raw,i);i+=12;v=raw[i:i+l]
            if enc==1:v=zlib.decompress(v)
            else:require(enc==0,"unknown FBX array encoding")
            f={"f":"f","d":"d","l":"q","i":"i","b":"?","c":"b"}[tag]
            require(len(v)==n*struct.calcsize("<"+f),"invalid FBX array size")
            return struct.unpack("<"+str(n)+f,v),i+l
        raise ValueError("unsupported FBX property "+tag)
    def parse(i):
        end,n,sz,l=struct.unpack_from("<IIIB",raw,i);i+=13
        if not end:return None,i
        require(i+l<=end<=len(raw),"invalid FBX node extent")
        name=raw[i:i+l].decode("utf8");i+=l;stop=i+sz;props=[]
        for _ in range(n):v,i=prop(i);props.append(v)
        require(i==stop,"invalid FBX property bytes")
        children=[]
        while i<end:
            c,i=parse(i)
            if c is None:break
            children.append(c)
        require(i==end,"invalid FBX node end")
        return Node(name,props,children),i
    nodes=[];i=27
    while True:
        n,i=parse(i)
        if n is None:break
        nodes.append(n)
    return Node("Root",[],nodes)

@dataclass
class Blade:
    name:str
    vertices:np.ndarray
    tri:np.ndarray
    uv:np.ndarray            # [triangle, corner, 2]
    normals:np.ndarray       # [triangle, corner, 3]
    source_min_z:float

def blades(fbx,alpha):
    raw=fbx.read_bytes();require(digest(raw)==FBX_PIN and digest(alpha.read_bytes())==ALPHA_PIN,"exact authorized source changed")
    root=read_fbx(raw)
    gp={v.props[0]:v.props[4:] for v in child(child(root,"GlobalSettings"),"Properties70").children}
    require(gp["UpAxis"]==[1] and gp["UpAxisSign"]==[1] and gp["UnitScaleFactor"]==[1.0],"FBX physical units changed")
    obj=child(root,"Objects").children
    models={v.props[0]:v for v in obj if v.name=="Model"}
    geos={v.props[0]:v for v in obj if v.name=="Geometry"}
    con=child(root,"Connections").children
    g2m={v.props[1]:v.props[2] for v in con if len(v.props)==3 and v.props[0]=="OO" and v.props[1] in geos and v.props[2] in models}
    require(len(g2m)==len(models)==len(geos)==21 and len(set(g2m.values()))==21,"actual 21 source geometry/model pairs required")
    result={}
    for gid,g in geos.items():
        model=models[g2m[gid]];name=model.props[1].split("\0")[0];p={v.props[0]:v.props[4:] for v in child(model,"Properties70").children}
        require(np.allclose(p["Lcl Scaling"],[100,100,100]) and np.allclose(p["Lcl Rotation"],[-90,0,0],atol=1.e-4),"native scale/orientation changed")
        # FBX is centimeters with model scale100 and Rx=-90 degrees into global Y-up.
        # Local authored coordinates are meters Z-up. Ignore lineup translation only.
        V=np.asarray(child(g,"Vertices").props[0],float).reshape(-1,3)
        minz=float(V[:,2].min());V[:,2]-=minz
        idx=child(g,"PolygonVertexIndex").props[0];U=child(g,"LayerElementUV");N=child(g,"LayerElementNormal")
        require(child(U,"MappingInformationType").props==["ByPolygonVertex"] and child(U,"ReferenceInformationType").props==["IndexToDirect"],"unexpected UV mapping")
        Uv=np.asarray(child(U,"UV").props[0],float).reshape(-1,2);Ui=np.asarray(child(U,"UVIndex").props[0],int)
        Nv=np.asarray(child(N,"Normals").props[0],float).reshape(-1,3)
        mapping=child(N,"MappingInformationType").props[0];ref=child(N,"ReferenceInformationType").props[0]
        require(mapping in ("ByVertice","ByPolygonVertex") and ref in ("IndexToDirect","Direct"),"unexpected normal mapping")
        Ni=np.asarray(child(N,"NormalsIndex").props[0],int) if ref=="IndexToDirect" else np.arange(len(Nv))
        require(len(Ui)==len(idx) and Ui.min()>=0 and Ui.max()<len(Uv),"invalid source UV index")
        tris=[];tex=[];normal=[];pv=[];pu=[];pn=[]
        for corner,i in enumerate(idx):
            v=i if i>=0 else -i-1;pv.append(v);pu.append(Ui[corner]);pn.append(Ni[v if mapping=="ByVertice" else corner])
            if i<0:
                require(3<=len(pv)<=4,"source face not triangle/quad")
                for j in range(1,len(pv)-1):
                    tris.append([pv[0],pv[j],pv[j+1]]);tex.append(Uv[[pu[0],pu[j],pu[j+1]]]);normal.append(Nv[[pn[0],pn[j],pn[j+1]]])
                pv=[];pu=[];pn=[]
        require(not pv and np.isfinite(V).all() and np.isfinite(Uv).all() and np.isfinite(Nv).all(),"malformed source geometry")
        result[name]=Blade(name,V,np.asarray(tris,int),np.asarray(tex),np.asarray(normal),minz)
    require(len(result)==21,"wrong source roster")
    image=Image.open(alpha);require(image.mode=="I;16" and image.size==(2048,2048),"linear 16-bit alpha atlas missing")
    return result,np.asarray(image,dtype=np.float32)/65535.

def silhouette(blade,alpha,yaw):
    # Common integer source-relative grid, sample at fixed half-mm pixel centers.
    xy=rotate(blade.vertices[:,:2],yaw)/STEP_M
    lo=np.floor(xy.min(0)).astype(int)-1;hi=np.ceil(xy.max(0)).astype(int)+1
    W,H=hi-lo;solid=np.zeros((H,W),bool);masked=np.zeros_like(solid)
    for ids,uv in zip(blade.tri,blade.uv):
        p=xy[ids];x0=max(lo[0],math.floor(min(p[:,0])));x1=min(hi[0],math.ceil(max(p[:,0]))+1);y0=max(lo[1],math.floor(min(p[:,1])));y1=min(hi[1],math.ceil(max(p[:,1]))+1)
        if x0>=x1 or y0>=y1:continue
        s=p[1]-p[0];t=p[2]-p[0];den=s[0]*t[1]-s[1]*t[0]
        if abs(den)<1.e-10:continue
        X,Y=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5);dx=X-p[0,0];dy=Y-p[0,1]
        B=(dx*t[1]-dy*t[0])/den;C=(s[0]*dy-s[1]*dx)/den;A=1-B-C
        hit=(A>=-1.e-9)&(B>=-1.e-9)&(C>=-1.e-9)
        U=np.clip(A*uv[0,0]+B*uv[1,0]+C*uv[2,0],0.,1.)*(alpha.shape[1]-1)
        T=(1.-np.clip(A*uv[0,1]+B*uv[1,1]+C*uv[2,1],0.,1.))*(alpha.shape[0]-1)
        u=np.floor(U).astype(int);v=np.floor(T).astype(int);du=U-u;dv=T-v;u1=np.minimum(u+1,alpha.shape[1]-1);v1=np.minimum(v+1,alpha.shape[0]-1)
        av=(1-du)*(1-dv)*alpha[v,u]+du*(1-dv)*alpha[v,u1]+(1-du)*dv*alpha[v1,u]+du*dv*alpha[v1,u1]
        sl=(slice(y0-lo[1],y1-lo[1]),slice(x0-lo[0],x1-lo[0]));solid[sl]|=hit;masked[sl]|=hit&(av>=ATLAS_CLIP)
    return tuple(lo.tolist()),solid,masked

# Healthy low-cost medium A/B/E and small D provide different leaf angles
# rather than making every plant an identical clone. The exact source shapes
# remain complete; one source is chosen on its actual geometry cost.
HEALTHY=(("medium_b",.55),("medium_e",.20),("medium_a",.15),("small_d",.10))
def roster(names):
    result=[("grass_bermuda_01_"+n,w) for n,w in HEALTHY]
    require(all(n in names for n,_ in result),"missing intended authentic medium/small source")
    return result
def pick(k,rows):
    u=unit(k);c=0.
    for n,w in rows:
        c+=w
        if u<c:return n
    return rows[-1][0]
def plan(seed,pitch,source,cap=TRIANGLE_CAP):
    require(.012<=pitch<=.030 and 0<cap<=TRIANGLE_CAP,"bounded native grass pitch/cost required")
    rows=roster(source);out=[];used=0;n=math.floor(PATCH_M/pitch)
    candidates=[]
    for j in range(n):
        for i in range(n):
            k=mix(seed^mix(i+0x0115)^mix(j+0x871c))
            x=(i+.5-n/2)*pitch+(unit(k^1)-.5)*.32*pitch;y=(j+.5-n/2)*pitch+(unit(k^2)-.5)*.32*pitch
            # Texture-scale coherent density and natural thin gaps, not random lawn.
            broad=.5+.5*math.sin(2*math.pi*(1.8*x+1.1*y)+2*math.pi*unit(seed^0x90))
            pocket=.5+.5*math.cos(2*math.pi*(3.1*y-.8*x)+2*math.pi*unit(seed^0x21))
            density=.70+.24*broad+.06*pocket
            if unit(k^3)>density:continue
            name=pick(k^4,rows);yaw=int(mix(k^5)%YAW_COUNT)
            # Quantize root to measured raster grid; exact same coordinates in OBJ.
            X=round(x/STEP_M);Y=round(y/STEP_M)
            candidates.append((-(.70*density+.30*unit(k^6)),k,X,Y,yaw,name))
    for _,k,X,Y,yaw,name in sorted(candidates):
        cost=len(source[name].tri)
        if used+cost>cap:continue
        require(abs(X*STEP_M)<=PATCH_M/2 and abs(Y*STEP_M)<=PATCH_M/2,"root escaped patch core")
        out.append(dict(id=f"{k:016x}",x_px=X,y_px=Y,yaw=yaw,source=name));used+=cost
    out.sort(key=lambda r:r["id"])
    require(len({r["id"] for r in out})==len(out) and len({(r["x_px"],r["y_px"]) for r in out})==len(out),"duplicate source roots")
    return out,used

def measure(rows,sil):
    half=round(PATCH_M/(2*STEP_M));guard=round(GUARD_M/STEP_M);N=2*(half+guard)
    union=np.zeros((N,N),bool);solid=np.zeros_like(union);summed=0;core=slice(guard,guard+2*half)
    for r in rows:
        (lx,ly),S,M=sil[r["source"],r["yaw"]]
        x=r["x_px"]+lx+half+guard;y=r["y_px"]+ly+half+guard;h,w=M.shape
        require(x>=0 and y>=0 and x+w<=N and y+h<=N,"source crown exceeded measured guard")
        solid[y:y+h,x:x+w]|=S;union[y:y+h,x:x+w]|=M;summed+=int(M.sum())
    pix=STEP_M**2;total=int(union.sum());core_count=int(union[core,core].sum())
    return dict(projected_masked_sum_m2=summed*pix,projected_masked_union_m2=total*pix,core_masked_union_m2=core_count*pix,
                core_masked_union_fraction=core_count/(2*half)**2,projected_opaque_union_m2=int(solid.sum())*pix,
                overlap_fraction=1-total/summed if summed else 0.,pixel_m=STEP_M,source_alpha_clip=ATLAS_CLIP,
                optical_native_claim=False,actual_overlap_measured_raw=True)

def write_obj(path,rows,source,triangles):
    # Native-scale meters, Z-up; no source geometry stretching or fabricated UVs/normals.
    # Explicit future native import units/orientation and authored masked two-sided material
    # must be verified separately. No loose roots on terrain until collision fit actually passes.
    vindex=tindex=nindex=1;count=0
    with path.open("x",encoding="ascii",newline="\n") as f:
        f.write("# authentic Poly Haven Bermuda raw source assembly; meters, Z up\no BermudaPatch\nusemtl BermudaSourceMasked\n")
        for r in rows:
            b=source[r["source"]];V=b.vertices.copy();V[:,:2]=rotate(V[:,:2],r["yaw"])+[r["x_px"]*STEP_M,r["y_px"]*STEP_M]
            N=b.normals.reshape(-1,3).copy();N[:,:2]=rotate(N[:,:2],r["yaw"])
            f.write("".join(f"v {x:.9f} {y:.9f} {z:.9f}\n" for x,y,z in V))
            f.write("".join(f"vt {u:.9f} {v:.9f}\n" for u,v in b.uv.reshape(-1,2)))
            f.write("".join(f"vn {x:.9f} {y:.9f} {z:.9f}\n" for x,y,z in N))
            for t,ids in enumerate(b.tri):
                f.write("f "+" ".join(f"{vindex+int(i)}/{tindex+3*t+j}/{nindex+3*t+j}" for j,i in enumerate(ids))+"\n")
            vindex+=len(V);tindex+=3*len(b.tri);nindex+=3*len(b.tri);count+=len(b.tri)
    require(count==triangles,"OBJ triangle count differs from source plan")

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument("--fbx",type=Path,required=True);ap.add_argument("--alpha",type=Path,required=True);ap.add_argument("--out",type=Path,required=True);ap.add_argument("--export-candidate",action="store_true");a=ap.parse_args()
    require(not a.out.exists(),"fresh isolated output only");source,alpha=blades(a.fbx,a.alpha);selected=roster(source)
    sil={(name,y):silhouette(source[name],alpha,y) for name,_ in selected for y in range(YAW_COUNT)}
    results=[]
    for seed in (0x05ad3341,0x12fc0283,0x89c24291):
        for pitch in (.025,.018,.014):
            rows,tri=plan(seed,pitch,source);again,again_tri=plan(seed,pitch,source);require(rows==again and tri==again_tri,"nonrepeatable rooted placement")
            stats=measure(rows,sil);results.append(dict(seed=seed,pitch_m=pitch,roots=len(rows),triangles=tri,metrics=stats,rows=rows))
    a.out.mkdir(parents=True)
    best=max(results,key=lambda q:(q["metrics"]["core_masked_union_fraction"],-q["triangles"]))
    proof=dict(status="MEASURED_RAW_ALPHA_AWARE_PATCH_UNION_NATIVE_NOT_RUN",fbx_sha256=FBX_PIN,alpha_sha256=ALPHA_PIN,source_nodes=len(source),patch_root_square_m=PATCH_M,triangle_cap=TRIANGLE_CAP,actual_native_scale=1.,terrain_fit="NOT_RUN; all current roots planar Z=0; actual terrain seating and per-blade root clearance required before admission",far_lod="NOT_RUN",native_render="NOT_RUN",release_eligible=False,results=results,best_summary={k:v for k,v in best.items() if k!="rows"})
    if a.export_candidate:
        candidate=a.out/"BermudaPatch_candidate.obj";write_obj(candidate,best["rows"],source,best["triangles"]);proof["private_candidate"]={"filename":candidate.name,"sha256":digest(candidate.read_bytes()),"native_import":"NOT_RUN","source_material":"exact source masked two-sided; no bundled texture or invented alpha"}
    (a.out/"report.json").write_text(json.dumps(proof,indent=2),encoding="utf8")
    print(json.dumps(proof["best_summary"],indent=2))
if __name__=="__main__":main()
