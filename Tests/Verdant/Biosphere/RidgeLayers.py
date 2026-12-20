"""Blind static geometry audit of retained 204 forests. No generation or feedback.

python -B RidgeLayers.py ARBOR Sprays136 RidgeLineage.csv Stations.csv
Sprays136 supplies frozen source poses only. No entries from the Sprays arm
are read. The old supplemental layers never transfer to another stand.
"""
from functools import lru_cache
import csv
import hashlib
from pathlib import Path
import sys

import FlankEyes as F
import ForestPassage as Walk
P, E, np = F.P, F.E, F.np
V, Z = P.V, P.Z

# Freeze the exact selector fields as well as canopy signatures. A stale
# tilt, height, material slot, ground or walk must invalidate the comparison.
SHA = {
    "RidgeMixedWood.csv":"d17f3087be5f75cb6bb61e000f3617602e285303a89cfc12a2bfe0466be32aba",
    "RidgeMixedLate.csv":"13237d8ac9856a929fcd3c076820146bf1f72fe18333c2ce16bdfbe7a26acd8f",
    "RidgeMixedCm.bin":"04c2933fc2344a21c81c37730f0907a3bfdbf064031b9b3619afefae91d16c07",
    "RidgeMixed.csv":"ca028ef529c5cedd52d920e66171f5e0e3185122e1a0b1bacdd116e240f9983f",
    "RidgeMixedHoldout.csv":"a6877aa9a2c1b9ec32ee70bcf29953b7707f758c1fbfbbe514aeaaad504e1374",
    "WildwoodMixed.csv":"22dc23bb97facbdc65c81907c3b8b27b18f2ed8acb1670d281c7118309684db9",
    "WildwoodMixedCm.bin":"eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752",
    "RidgeLineage.csv":"e849ff05983e787cc267268e6d6c2639553bf2f54c54e9f7cd10e55bf4b162e4",
    "Stations.csv":"c173770342d68ead8e1190329dadea3cb14bd445dc92ea3e09b06423db6eadfd"
}


def terrain(grid, eye, rays, heights, climb):
    """Solve all affine intervals, including half-grid held-out positions."""
    knots = [np.zeros(len(rays)), np.full(len(rays),20.)]
    for start,rate in zip((*eye[:2],sum(eye[:2])),
                          (rays[:,0],rays[:,1],rays.sum(axis=1))):
        d = np.where(rate < 0., start % 4., -start % 4.)
        for j in range(10):  # |dx+dy|<=2, at most ten interior crossings
            knots.append(np.minimum((d+j*4.)/np.maximum(abs(rate),1.e-15),20.))
    t = np.sort(knots,axis=0)
    x,y = eye[:2,None,None]+rays.T[:,None,:]*t
    assert max(abs(x).max(),abs(y).max()) < 512.
    dz = E.ground(grid,x,y)-eye[2]-t*climb
    a,b = dz[:-1],dz[1:]
    result=[]
    for h in heights:
        hit=(a<h)&(b>=h)
        t0=(h-a)/np.where(hit,b-a,1.)
        result.append(np.where(hit,t[:-1]+np.diff(t,axis=0)*t0,np.inf).min(axis=0))
    return np.array(result)


def fixtures():
    F.verify_wall()
    Z.validate()
    Walk.test()
    # One ridge point at signed x=-4. The start is off-grid and a tiny
    # peak would be missed by a quarter-metre terrain step.
    grid=np.zeros((257,257),int)
    grid[128,127]=200
    eye=np.array([-6.13,0.,E.ground(grid,-6.13,0.)])
    z=terrain(grid,eye,E.Axes,[1.,1.06,1.066],0.)
    assert abs(z[0,0]-2.)<1.e-10 and abs(z[1,0]-2.12)<1.e-10
    assert np.isinf(z[2,0]) and np.isinf(z[:,180]).all()
    assert np.isinf(terrain(grid,eye,Z.Ray[:,:2],[1.58],1.)).all()


def stations(folder, tape):
    for i in range(0,65,16):
        yield "trail",i,i,0.
    for row in tape:
        if row["Digest"]=="cdc194a5" and row["Station"]:
            yield ("primary" if row["Survey"]=="0" else "holdout",
                   row["Station"],float(row["X"]),float(row["Y"]))
    # New unseen probes, *between* original and held-out vertex inspections.
    # The rule uses only the order of the blind tape. Keep every midpoint,
    # even where a fresh body cuts through the walk.
    route = dict(Walk.paths("Ridge",tape))["V15-1"]
    for i in range(4,140,18):
        x,y=(np.asarray(route[i])+route[i+1])*.5
        assert x%4 or y%4
        yield "blind",i,x,y
    dense=[r for r in Walk.rows(folder/"RidgeMixedHoldout.csv") if r["Stratum"]=="dense"]
    assert len(dense)==32
    for i in range(0,len(dense),4):
        yield "dense",i,float(dense[i]["X"]),float(dense[i]["Y"])


@lru_cache(maxsize=40)
def tissue(module,name,ground):
    # Two disjoint passes permit the first visible leaf to be tested against
    # opaque wood. Neither stems nor background canopy earn leaf credit.
    m=__import__(module).model(name,1)
    faces=np.asarray(m.faces)
    tri=np.asarray(m.points,float)[faces]*.01
    uv=np.asarray(m.uv,float)[faces]
    if ground:
        tissue=np.rint(np.asarray(m.uv1)[:,0]-np.asarray(m.uv)[:,0])[faces]
        leaf=tissue==(20 if module=="Bower" else 6)
        uv.fill(0.)
    else:
        leaf=uv[:,:,0]>5.5
    assert (leaf==leaf[:,:1]).all() and np.isfinite(tri).all()
    return [(tri[which],uv[which]) for which in (leaf[:,0],~leaf[:,0])]


class Roster:
    def __init__(self,rows):
        self.rows=rows
        self.xy=np.array([[float(r[k]) for k in ("X","Y")] for r in rows])
        self.radius=np.array([float(r.get("Radius",r.get("Crown"))) for r in rows])
        assert len(rows)==len({r["Id"] for r in rows}) and (self.radius>0.).all()

    def add(self,eye,alpha,base,sky):
        parts=[P.Layer(sky),P.Layer(sky)]
        count=0
        for i in np.flatnonzero(abs(self.xy-eye[:2]).max(axis=1)<=20.+self.radius):
            r=self.rows[i]
            ground="Code" in r
            code=int(r["Code"] if ground else r["Form"])
            size=float(r["Scale"])
            az=np.radians(float(r["Yaw"]))
            axis=np.array([np.cos(az),np.sin(az),0.])
            z=np.array([-float(r.get("EdgeSlopeX",0.)),-float(r.get("EdgeSlopeY",0.)),1.])
            z/=np.linalg.norm(z)
            y=np.cross(z,axis)
            y/=np.linalg.norm(y)
            frame=np.vstack(([*self.xy[i],float(r["Z"])],size*np.array([np.cross(y,z),y,z])))
            if ground:
                module="Bower" if code>=521 else ("LowCrown" if code in (441,443) else "Underspray")
                name=V.LOW[code]
            else:
                module,name=E.model_key(r,True)
            count+=1
            row=(0,code,0,0,self.radius[i],0,size,frame)
            for layer,(tri,uv) in zip(parts,tissue(module,name,ground),strict=True):
                if len(tri):
                    layer.add(row,eye,alpha,base,False,(tri,uv,0 if ground else code//100))
        return parts,count


def measure(arm,entries,eye,earth,sky):
    leaves=P.Layer(sky).merge([p[0] for p,n in entries])
    wood=P.Layer(sky).merge([p[1] for p,n in entries])
    total=P.Layer(sky).merge((leaves,wood))
    first=(total.depth<earth)&(total.depth<=20.)
    leaf=first&(leaves.depth<wood.depth)
    bare=(earth<=20.)&~first
    open_ray=~(first|bare)
    upright=F.wall(total.depth,earth)
    green=F.wall(leaves.depth,np.minimum(wood.depth,earth))
    assert not (green&~upright).any()
    s=total.sky.report()
    assert abs(sum(s)-1.)<1.e-10
    fixed=[arm,*eye,sum(n for p,n in entries),total.tris,*leaves.bands.mean(axis=1),
           *s,upright.sum(),green.sum(),F.arc_width(green)]
    return fixed,first,leaf,bare,open_ray,total.depth


def run(folder,lineage,tape,alpha,out):
    forest={}
    land={}
    for label,path in (("Wildwood",folder/"WildwoodMixed.csv"),
                       ("Ridge",folder/"RidgeMixed.csv"),("Lineage",lineage)):
        rows=Walk.rows(path)
        Walk.check_parents(rows,label)
        forest[label]=Roster(rows)
        if label!="Lineage":
            land[label]=np.fromfile(folder/(label+"MixedCm.bin"),"<i4").reshape(257,257)
    land["Lineage"]=land["Ridge"]
    extra=[Roster(Walk.rows(folder/("RidgeMixed"+s+".csv"))) for s in ("Late","Wood")]
    parents={r["Id"] for r in forest["Ridge"].rows}
    assert all(r["Parent"] in parents for cohort in extra for r in cohort.rows)
    picks=list(stations(folder,tape))
    assert len(picks)==31 and len({(x,y) for _,_,x,y in picks})==31
    out.writerow(("Panel Index Arm X Y Z Meshes L1 LowLeaves YoungLeaves MidLeaves HighLeaves "
                  "AboveEyeLeaves Sky PlantsUp TerrainUp Wall LeafWall LongestLeafWall Height "
                  "Tree Leaf LeafFar First5to20 Terrain Open OpenArc Down DownOpen Gain5to20 "
                  "Loss5to20 NewNear LostNear Similar1m").split())
    for panel,index,x,y in picks:
        rows={}
        for label in (["Wildwood","Ridge","Lineage"] if panel=="trail" else ["Ridge","Lineage"]):
            grid=land[label]
            eye=np.array([x,y,E.ground(grid,x,y)])
            sky=terrain(grid,eye,Z.Ray[:,:2],[1.58],1.)[0]
            earth=terrain(grid,eye,E.Axes,P.Heights,0.)
            delta=E.ground(grid,x+8*E.Axes[:,0],y+8*E.Axes[:,1])-eye[2]
            pitch=(np.arange(E.N)-(E.N-1)*.5)*E.Pitch
            u,v=np.meshgrid(x+pitch,y+pitch)
            base=E.ground(grid,u.ravel(),v.ravel())-eye[2]
            fixed=forest[label].add(eye,alpha,base,sky)
            rows[label]=measure(label,[fixed],eye,earth,sky),delta
            if label=="Ridge":
                # Two isolated ablations. No inferred joint rights.
                for tag,layer in zip(("Late","Wood"),extra,strict=True):
                    arm=layer.add(eye,alpha,base,sky)
                    rows[tag]=measure(tag,[fixed,arm],eye,earth,sky),delta
        for (common,first,leaf,bare,opening,d),delta in rows.values():
            label=common[0]
            _,old,_,_,empty,depth=rows["Ridge"][0] if label!="Wildwood" else rows[label][0]
            if label in ("Late","Wood"):
                assert not (old&~first).any()
            down=delta< -1.6
            for k,height in enumerate(P.Heights):
                far=d[k]>=5.
                gain=first[k]&empty[k]
                loss=old[k]&opening[k]
                match=""
                if panel=="trail" and label in ("Ridge","Lineage"):
                    _,w,_,_,_,wd=rows["Wildwood"][0]
                    both=first[k]&w[k]
                    match=(abs(d[k,both]-wd[k,both])<=1.).sum()/max(1,(first[k]|w[k]).sum())
                out.writerow([panel,index,*common,height,first[k].sum(),leaf[k].sum(),(leaf[k]&far).sum(),
                              (first[k]&far).sum(),bare[k].sum(),opening[k].sum(),F.arc_width(opening[k]),
                              down.sum(),(down&opening[k]).sum(),(gain&far).sum(),
                              (loss&(depth[k]>=5.)).sum(),(gain&~far).sum(),(loss&(depth[k]<5.)).sum(),match])


def main(arbor,folder,lineage,route):
    for name,sha in SHA.items():
        p={"RidgeLineage.csv":lineage,"Stations.csv":route}.get(name,folder/name)
        assert p.name==name and hashlib.sha256(p.read_bytes()).hexdigest()==sha,name
    sys.path[:0]=[str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere"),
                  *(str(arbor/d) for d in ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor"))]
    import Branchlets
    fixtures()
    alpha=np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    E.validate(alpha)
    run(folder,lineage,Walk.rows(route),alpha,csv.writer(sys.stdout,lineterminator="\n"))


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    main(*map(Path,sys.argv[1:]))
