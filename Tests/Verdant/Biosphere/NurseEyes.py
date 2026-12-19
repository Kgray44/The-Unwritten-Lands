"""Static, near-ground V07/V06 comparison. See Recruits.md for source pins.

Read only signed portable exports. Camera samples select no placement.
Counts rays that were still open after A31, A35, the accepted
upright nursery and the tangent-mounted 441..444 and 521..524.
"""
import csv
import math
from functools import lru_cache
from pathlib import Path
import sys
import Enclosure as E
import Zenith
np = E.np
E.Heights=np.array([.90,1.25,1.58,1.90])
N,Pitch=E.N,E.Pitch
WORLDS = {"Wildwood": ("845b1ddb", "7a44f0a524e30890"),
          "Corrie": ("996ef6ce", "e42f6a24afc9ca47"),
          "Ridge": ("cdc194a5", "e9206c1404374d35")}
GROVE={6:(13.332782,.003683,12.565604),9:(24.621768,-.006643,11.666793),
       14:(43.434541,.019171,9.359210)}
LOW = {441:"CandleFir",442:"ShadeFir",443:"BowHemlock",444:"LayerHemlock",
       521:"Bluehill",522:"Garnet",523:"Greywand",524:"HazelFan"}


def read(path):
    with open(path,newline="") as src:
        return list(csv.DictReader(src))


@lru_cache(maxsize=30)
def opaque(form,underleaf=False):
    if 501<=form<=518:
        import Vale
        module,name="Vale",list(Vale.HABITS)[form-501]
    elif form==206:
        module,name=("Underleaf" if underleaf else "MoorMaple"),"MoorMaple"
    elif form in LOW:
        module,name=("Underspray" if form<500 else "Bower"),LOW[form]
    else:
        module,name=E.model_key(dict(Form=form, Id=0), True)
    if form in (314,315):
        module = "Brushwood"
    mesh = __import__(module).model(name,1)
    tri = np.asarray(mesh.points, float)[np.asarray(mesh.faces)]*.01
    assert tri.shape[1:]==(3,3) and np.isfinite(tri).all()
    return tri, np.zeros_like(tri[:,:,:2])


def project(points, uv, family, alpha, bands, origin):
    # Rasterize actual triangles into all sample centres in the projected
    # rectangle. Barycentric depth and UV, two-sided at fixed detail.
    q = points[:,:,:2]/Pitch + (N-1)*.5
    low = np.maximum(0,np.ceil(q.min(axis=1)).astype(int))
    high = np.minimum(N-1,np.floor(q.max(axis=1)).astype(int))
    size = np.maximum(high-low+1,0)
    count = size[:,0]*size[:,1]
    t = np.repeat(np.arange(len(points)),count)
    if not t.size:
        return
    offset = np.arange(t.size)-(np.cumsum(count)-count)[t]
    x,y = low[t].T
    x,y = x+offset%size[t,0],y+offset//size[t,0]
    a,b,c = q[t].transpose(1,0,2)
    dx,dy = x-a[:,0],y-a[:,1]
    bx,by = (b-a).T
    cx,cy = (c-a).T
    det = bx*cy-by*cx
    good = np.abs(det)>1.e-12
    det[~good] = 1.
    i,j = (dx*cy-dy*cx)/det,(bx*dy-by*dx)/det
    bary = np.column_stack((1.-i-j,i,j))
    indices = y*N+x
    z = (points[t,:,2]*bary).sum(axis=1)-origin[indices]
    hit = good & (bary.min(axis=1)>=0.) & (z>=.3)
    st = np.einsum("ki,kij->kj",bary[hit],uv[t[hit]])
    keep = E.accepts(st,family,alpha)
    slot, height = indices[hit][keep], z[hit][keep]
    bands[np.searchsorted([1.,3.,10.],height,side="right"),slot] = True
    bands[4,slot[height>1.58]] = True

def tree_bands(stand,eye,alpha,bands,origin,sky):
    for i in np.flatnonzero(stand.d2(*eye[:2])<34.**2):
        row=stand.rows[i]
        local=stand.pos[i]-eye
        if max(abs(local[:2]))>20.+float(row["Crown"]):
            continue
        tri,uv,_,_=E.geometry(*E.model_key(row,True))
        angle=np.radians(float(row["Yaw"]))
        a,b=np.cos(angle),np.sin(angle)
        basis=float(row["Scale"])*np.array([[a,b,0.],[-b,a,0.],[0.,0.,1.]])
        q=tri@basis+local
        if max(abs(local[:2]))<=8.+float(row["Crown"]):
            project(q,uv,int(row["Form"])//100,alpha,bands,origin)
        sky.add(q,uv,int(row["Form"])//100,alpha)


class Layer:
    def __init__(self, path):
        self.rows=read(path+".csv")
        if self.rows and "Id" in self.rows[0]:
            assert len({row["Id"] for row in self.rows})==len(self.rows)
        self.xyz=np.array([[float(row[k]) for k in ("X","Y","Z")] for row in self.rows]).reshape(-1,3)
        self.r=np.array([float(row["Crown"]) for row in self.rows])

    def footprint(self,eye):
        return np.hypot(*(self.xyz[:,:2]-eye[:2]).T)-self.r

    def cast(self,eye,bands,origin,sky,maple=None,underleaf=False):
        depths=np.full((len(E.Heights),E.Angles),np.inf)
        for i in np.flatnonzero(self.footprint(eye)<=29.):
            row=self.rows[i]
            form=int(row["Form"])
            if maple is not None and (form==206)!=maple:
                continue
            factor=float(row["Scale"])
            local=self.xyz[i]-eye
            nearby=max(abs(local[:2]))<=8.+self.r[i]
            if not nearby and local[2]+3.*factor<min(E.Heights):
                continue
            tri,uv=opaque(form,underleaf)
            angle=np.radians(float(row["Yaw"]))
            z=np.array([-float(row.get("East",0.)),-float(row.get("North",0.)),1.])
            z/=np.linalg.norm(z)
            y=np.cross(z,[np.cos(angle),np.sin(angle),0.])
            y/=np.linalg.norm(y)
            basis=factor*np.array([np.cross(y,z),y,z])
            basis[2]=float(row.get("Tall",factor))*z
            if nearby:
                project(tri@basis+local,uv,0,None,bands,origin)
            if max(abs(local[:2]))<=local[2]+4.*factor:
                sky.add(tri@basis+local,uv,0,None)
            vertical=tri@basis[:,2]+local[2]
            lo,hi=vertical.min(axis=1),vertical.max(axis=1)
            for j,h in enumerate(E.Heights):
                pick=(lo<=h)&(hi>h)
                if pick.any():
                    E.section(tri[pick]@basis+local,uv[pick],0,None,h,depths[j])
        return depths


def patches(prefix,land):
    # Biased effect check in connected thickets. The 88 withheld sites
    # per map are independent and reported separately. No access claim.
    shoots=read(prefix+"Recruits.csv")
    if not shoots:
        return
    pos=np.array([[float(row[k]) for k in ("X","Y")] for row in shoots])
    bins={}
    for i,p in enumerate(pos):
        bins.setdefault(tuple(np.floor(p/3.).astype(int)),[]).append(i)
    seen=set()
    groups=[]
    for i in range(len(pos)):
        if i in seen:
            continue
        seen.add(i)
        group=[i]
        for index in group:
            x,y=pos[index]
            u,v=np.floor(pos[index]/3.).astype(int)
            for a in range(u-1,u+2):
                for b in range(v-1,v+2):
                    for j in bins.get((a,b),()):
                        if j not in seen and math.hypot(x-pos[j,0],y-pos[j,1])<=3.:
                            seen.add(j)
                            group.append(j)
        groups.append(group)
    # Sample a connected 8 m strip rather than searching viewing angles.
    for i,g in enumerate(sorted(groups,key=len,reverse=True)[:3]):
        middle=pos[g].mean(axis=0)
        for j in (-4.,0.,4.):
            x,y=middle+np.array([j,0.])
            yield "thicket",len(g),3*i+int(j/4)+1,np.array([x,y,E.ground(land,x,y)])


def stations(world,old,land,route):
    prefix=world+"Mixed"
    if route:
        retained=set()
        for item in read(route):
            if item["Digest"].lower()!=WORLDS[world][0]:
                continue
            assert item["Snapshot"].lower()==WORLDS[world][1]
            i=int(item["Index"])
            if not item["Station"] and i%5:
                continue
            key=(item["Survey"],i)
            assert key not in retained
            retained.add(key)
            yield ("v15_"+item["Survey"],item["Station"] or "between",i,
                   np.array([float(item[k]) for k in ("X","Y","GroundM")]))
        assert retained
        if world=="Wildwood":
            from ForestPassage import north_arm
            # The original index 65 is already sampled. Reuse its unchanged
            # neighbours and add only the three alternate optical probes.
            north=north_arm(read(route))
            for i in range(65,68):
                yield "v15_0_side1_delta","between",i,np.array(north[i])
        return
    samples=read(Path(old)/(prefix+"Holdout.csv"))
    assert len(samples)==88 and sum(r["Stratum"]=="dense" for r in samples)==32
    for i,r in enumerate(samples):
        yield r["Stratum"],"",i,np.array([float(r[k]) for k in ("X","Y","GroundZ")])
    yield from patches(prefix,land)
    # Captured positions are test inputs only, after the grants are sealed.
    if world=="Wildwood":
        for shot,(x,y,z) in GROVE.items():
            yield "Grove139A",shot,shot,np.array([x,y,E.ground(land,x,y)])
    for i,x in enumerate(range(0,69,4)):
        yield "trail","",i,np.array([x,0.,E.ground(land,float(x),0.)])
    for i,x in enumerate(np.linspace(47.718,56.558,4)):
        yield "resume","",i,np.array([x,3.463,E.ground(land,x,3.463)])



def maple_pair():
    # A52 is a display comparison. Reuse A47 roots, branch attachment,
    # draw section and registration. Reject a changed tier or woody vertex.
    import MoorMaple
    import Underleaf
    for lod,total in enumerate((14540,920,680,440)):
        a,b=[module.model("MoorMaple",lod) for module in (MoorMaple,Underleaf)]
        assert a.faces==b.faces and len(a.faces)==total and a.colors==b.colors
        assert a.uv==b.uv and a.uv1==b.uv1
        tree=np.array([round(tag[0]-uv[0])!=20 or uv[1]==0.
                       for uv,tag in zip(a.uv,a.uv1,strict=True)])
        assert tree.any() and (~tree).any()
        assert np.array_equal(np.array(a.points)[tree],np.array(b.points)[tree])
    assert opaque(206,True)[0].shape==opaque(206)[0].shape
    assert not np.array_equal(opaque(206,True)[0],opaque(206)[0])


def variants(alternatives,eye,bands,origin,sky,retained,paired):
    for trial,added in alternatives.items():
        arm=bands.copy()
        sky.depth=retained.copy()
        if not paired or trial!="Moor":
            yield trial,added,added.cast(eye,arm,origin,sky),arm
            continue
        # One shared non-maple pass. Neither branch gets a second chance
        # at selection or a different transform, even if it has no effect.
        fixed=added.cast(eye,arm,origin,sky,maple=False)
        common=sky.depth.copy()
        for changed in (False,True):
            sky.depth=common.copy()
            photo=arm.copy()
            leaves=added.cast(eye,photo,origin,sky,maple=True,underleaf=changed)
            yield ("Underleaf" if changed else "Moor"),added,np.minimum(fixed,leaves),photo


def compare_rows(writer,key,heights,ranges,earth,original,altered,cost):
    before=(original<earth)&(original<=20.)
    after=(altered<earth)&(altered<=20.)
    gained=after&~before
    lost=before&~after
    if not ranges.size:
        assert np.array_equal(original,altered)
    for k,height in enumerate(heights):
        young=(altered[k]>=5.)&gained[k]
        gone=(original[k]>=5.)&lost[k]
        assert after[k].sum()-before[k].sum()==gained[k].sum()-lost[k].sum()
        writer.writerow([*key,height,len(ranges),cost,int(before[k].sum()),int(after[k].sum()),
                         int(gained[k].sum()),int(lost[k].sum()),int(young.sum()),int(gone.sum()),
                         int((young&(altered[k]<12.)).sum()),int((gone&(original[k]<12.)).sum())])


def study(world,old,route,alpha,out,direction,paired=None):
    prefix=world+"Mixed"
    land=np.fromfile(prefix+"Cm.bin","<i4").reshape(257,257)
    adults=E.Stand(prefix)
    leaders=E.Stand(prefix+"Late")
    herbs,lower,nurse=[Layer(prefix+x) for x in ("Herbs","Lower","Nurse")]
    alternatives={x:Layer(prefix+x) for x in ("Recruits","Moor")}
    ids=set()
    for layer in [adults,leaders,lower,nurse,*alternatives.values()]:
        for r in layer.rows:
            assert r["Id"] not in ids
            ids.add(r["Id"])
    pitch=(np.arange(E.N)-(E.N-1)*.5)*E.Pitch
    for label,station,i,eye in stations(world,old,land,route):
        assert abs(E.ground(land,*eye[:2])-eye[2])<1.e-6
        optical=GROVE[i][2]-eye[2] if label=="Grove139A" else 1.58
        assert 1.45<optical<1.75
        E.Heights[2]=optical
        terrain=E.screen(land,eye)
        x,y=np.meshgrid(pitch+eye[0],pitch+eye[1])
        origin=E.ground(land,x.ravel(),y.ravel())-eye[2]
        bands=np.zeros((5,N*N),dtype=bool)
        sky=Zenith.Zenith(eye,land,optical)
        tree_bands(adults,eye,alpha,bands,origin,sky)
        adult_cover=bands[4].mean()
        tree_bands(leaders,eye,alpha,bands,origin,sky)
        _,tree=adults.cast(eye,alpha,None,True)
        _,tall=leaders.cast(eye,alpha,None,True)
        wood=np.minimum(tree,tall)
        low=np.minimum(lower.cast(eye,bands,origin,sky),herbs.cast(eye,bands,origin,sky))
        base=np.minimum(np.minimum(wood,low),nurse.cast(eye,bands,origin,sky))
        prefix_bands=bands.mean(axis=1)
        sky_base=sky.report()
        retained=sky.depth.copy()
        control=None
        for trial,added,plus,arm in variants(alternatives,eye,bands,origin,sky,retained,paired):
            after=np.minimum(base,plus)
            after_bands=arm.mean(axis=1)

            def visible(d):
                return (d<terrain)&(d<=20.)

            assert not (visible(base)&~visible(after)).any()
            opened=visible(after)&~visible(base)
            first=(plus<base)&visible(plus)&(plus>=5.)
            for k,height in enumerate(E.Heights):
                for sector in range(8):
                    indices=(45*sector+np.arange(-22,23))%360
                    old_hits=visible(base)[k,indices]
                    new_hits=visible(after)[k,indices]
                    earth=(terrain[k,indices]<=20.)&~new_hits
                    direction.writerow([trial,world,label,station,i,*eye,height,45*sector,int(old_hits.sum()),
                                        int(new_hits.sum()),int(earth.sum()),int((~(earth|new_hits)).sum()),
                                        int(first[k,indices].sum())])
            r=added.footprint(eye)
            local_cost=sum(len(opaque(int(added.rows[j]["Form"]))[0]) for j in np.flatnonzero(r<=20.))
            if paired and trial=="Moor":
                control=(added,after,local_cost)
            elif trial=="Underleaf":
                assert control is not None and control[0] is added and control[2]==local_cost
                near=np.array([r[j] for j in np.flatnonzero(r<=20.)
                               if int(added.rows[j]["Form"])==206])
                compare_rows(paired,(world,label,station,i),E.Heights,near,
                             terrain,control[1],after,local_cost)
            out.writerow([trial,world,label,station,i,*eye,adult_cover,
                          int((r<=20.).sum()),r.min(initial=1024.),visible(tree).mean(),visible(wood).mean(),
                          visible(np.minimum(wood,low)).mean(),visible(base).mean(),visible(after).mean(),
                          (opened&(plus<5.)).mean(),(opened&(plus>=5.)).mean(),first.mean(),
                          (opened[2]&(plus[2]>=5.)).mean(),(visible(plus)&(plus>=5.)).mean(),
                          *prefix_bands,*after_bands,
                          (visible(after)&(after>=3.)&(after<=12.)).mean(),
                          (visible(after)&(after>=5.)).mean(),
                          (visible(base)&(base>=3.)&(base<=12.)).mean(),
                          (visible(base)&(base>=5.)).mean(),
                          np.median(np.where(visible(base[2]),base[2],21.)),
                          np.median(np.where(visible(after[2]),after[2],21.)),
                          (terrain[2]<np.minimum(20.,after[2])).mean(),*sky_base,*sky.report(),local_cost])


def main(arbor,old,route=None,*,underleaf=False):
    sys.path[:0]=[str(Path(arbor)/leaf) for leaf in
                  ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor")]
    import Branchlets
    alpha=np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    E.validate(alpha)
    Zenith.validate()
    for code in [*LOW,113,314,114,315,206,501]:
        opaque(code)
    if underleaf:
        maple_pair()
    name="RecruitsRoute.csv" if route else "RecruitsEyes.csv"
    from contextlib import ExitStack
    with ExitStack() as stack:
        dst=stack.enter_context(open(name,"x",newline=""))
        sectors=stack.enter_context(open("Sectors"+name,"x",newline=""))
        paired=None
        if underleaf:
            paired=csv.writer(stack.enter_context(open("A52"+name,"x",newline="")))
            paired.writerow("World,Stratum,Station,Index,Height,Maples,AddedL1,A47,A52,Gain,Loss,"
                            "Gain5to20,Loss5to20,Gain5to12,Loss5to12".split(","))
        direction=csv.writer(sectors)
        direction.writerow("Trial,World,Stratum,Station,Index,X,Y,Z,Height,Yaw,Base45,After45,Ground45,Open45,First5to20".split(","))
        out=csv.writer(dst)
        out.writerow("Trial,World,Stratum,Station,Index,X,Y,Z,ProjectedAdultCover,Additional,NearestEdge,"
                     "Tree,PlusMid,PlusLower,Base,After,GainBelow5,Gain5to20,First5to20,EyeGain5to20,UnoccludedByGround,"
                     "BaseLow,BaseYouth,BaseMid,BaseHigh,BaseTop,Low,Youth,Mid,High,Top,First3to12,"
                     "AllFirst5to20,Base3to12,Base5to20,MedianBefore21,MedianAfter21,TerrainFirst,"
                     "SkyBefore,FoliageBefore,GroundBefore,SkyAfter,FoliageAfter,GroundAfter,AddedL1Within20".split(","))
        for world in WORLDS:
            study(world,old,route,alpha,out,direction,paired)
            dst.flush()
    rows=read(name)
    for trial in sorted({r["Trial"] for r in rows}):
        for label in sorted({r["Stratum"] for r in rows}):
            for world in WORLDS:
                group=[r for r in rows if r["Stratum"]==label and r["World"]==world and r["Trial"]==trial]
                if not group:
                    continue
                print(trial,label,world,len(group),sum(float(r["Gain5to20"])>0. for r in group),
                      *(round(100*np.mean([float(r[k]) for r in group]),3)
                        for k in ("Tree","PlusLower","Base","After","Gain5to20","First5to20")))


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("assertions required")
    main(*(a for a in sys.argv[1:] if a!="--underleaf"),underleaf="--underleaf" in sys.argv[1:])
