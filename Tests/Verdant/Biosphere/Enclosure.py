"""Static masked mesh sightlines on the mixed trial, with and without recruits.

Run beside the three *Mixed.csv, *MixedSaplings.csv and *MixedCm.bin exports.
Add --layers for matched Late/Early A31 trials instead of Saplings.
Pass an Arbor source tree containing Tools/{Landscape,Verdant/Arbor} and
Tests/Verdant/Arbor at 97ec2b86 for A31 and A35. No UE, native asset edits or camera input
to placement. Fractions of samples, never inferred from bounding discs.
"""
import csv
import math
import os
from collections import Counter
from functools import lru_cache
from pathlib import Path
import sys

for name in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[name] = "1"
import numpy as np


def scramble(x):
    x &= 0xffffffff
    x = (x ^ (x >> 16))*0x7feb352d & 0xffffffff
    x = (x ^ (x >> 15))*0x846ca68b & 0xffffffff
    return x ^ (x >> 16)


def model_key(row, upcoming=False):
    code = int(row["Form"])
    ident = int(row["Id"])
    if code in (114, 315):
        return "Pocket", ("FiveNeedle" if code==114 else "CopperBud")
    if code in (113, 314):
        return "Compact", ("SpindleFir" if code==113 else "Goldstem")
    if code in (111, 112, 311):
        return ("Layered" if upcoming else "Midstory"), {111:"Steeple", 112:"Curtain", 311:"Gilded"}[code]
    if code in (201, 301):
        return ("StandMaple","Whip") if code == 201 else ("Birch","Switch")
    slope = bool(int(row["Slope"]))
    if code == 101:
        # Arbor SpireFor. Site and growth are immutable inputs.
        k = scramble(ident ^ scramble(ident >> 32) ^ 0x36ef8775)
        t = min(1., max(0., (float(row["Exposure"])-.15)/.32))
        e = int(t*t*(3.-2.*t)*256.+.5)
        a = int(float(row["Maturity"])*256.+.5)
        load = 12*256 + 33*e + 16*a
        loss = 20*256 + 20*(256-e) + 36*a
        slot = 2 if (k & 65535)*100 >= (25600-load)*256 else int((k >> 16)*100 < loss*256)
        if upcoming:
            return "Canopy", ("Pennon", "Drape", "Saddle")[slot]
        if slope:
            return (("Hillside","Spire"), ("Hillwood","Mantle"), ("Hillwood","Twin"))[slot]
        return "SpruceFlush", ("Spire","Drawn","Relay")[slot]
    if code in (102, 103):
        return ("Bankwood" if slope else "Leader"), ("Gale" if code == 102 else "Break")
    forms = {202:("Vault","Bower","HighFork"), 203:("Reach","Fan"),
             302:("Lantern","Pillar","Arch")}[code]
    k = scramble(scramble(ident ^ (ident >> 32)) ^ scramble(code))
    return ("Bankwood", forms[0]) if slope else ("Folia", forms[k % len(forms)])


@lru_cache(maxsize=32)
def geometry(module, name):
    mesh = __import__(module).model(name, 1)
    f = np.asarray(mesh.faces)
    tri = np.asarray(mesh.points, float)[f]*.01
    uv = np.asarray(mesh.uv, float)[f]
    assert np.isfinite(tri).all() and np.isfinite(uv).all()
    if module in ("Compact", "Pocket"):
        uv.fill(0.)  # opaque HerbWind, no needle or birch card cutout
    return tri, uv, tri[:,:,2].min(axis=1), tri[:,:,2].max(axis=1)


def accepts(st, family, alpha):
    # Source alpha and resolved-width limit at rest. No BC or mip
    # heuristics. Constant .5 for the material's per-instance leaf phase.
    u, v = st.T
    card = (u >= 5.5) & (u < 9.5)
    ok = ~card
    if not card.any():
        return ok
    x = u[card] - np.where(u[card] > 7.5, 8.5, 6.5)
    v = v[card]
    axis = np.abs(x)
    if family == 1:
        from CrownProbe import bilinear
        s = .5*(x+np.where(u[card] > 7.5, 1.5, .5))
        keep = (bilinear(alpha, np.column_stack((s,v))) >= .48) | (axis <= .008+.005*(1.-v))
    elif family == 3:
        # BirchTissue.MASK
        lane = v*5.6 + .5 + .49*(x >= 0.) - axis*1.27
        w = np.clip((axis-.005)*2.14, 0., 1.)
        leaf = .42*np.sqrt(4.*w*(1.-w))*(1.16-.47*w)
        tooth = .034*np.abs((w*9.)%1.-.5)
        edge = np.minimum(.471-axis, leaf-np.abs(lane%1.-.5)-tooth)
        keep = np.where(u[card] > 7.5, .42-axis, np.maximum(.038-axis, edge)) >= -.005
    else:
        # MapleTissue.MASK
        dx = ((v*4.5-axis*1.18)%1.-.5)*1.94
        dy = (axis-.23)*3.74
        r = dx*dx+dy*dy
        y = dy/np.sqrt(np.maximum(.0001,r))
        edge = .92+.25*y*(16.*y**4-20.*y*y+5.)-r
        keep = np.where(u[card] > 7.5, .44-axis, np.maximum(.036-axis, edge)) >= -.02/3.
    ok[card] = keep
    return ok


# 16 by 16 metres orthographic, vertical rays straight above eye level.
N, Pitch = 40, .4
Angles = 360
Radians = np.arange(Angles)*(2.*np.pi/Angles)
Axes = np.column_stack((np.cos(Radians),np.sin(Radians)))


def overhead(points, uv, family, alpha, top, origin):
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
    hit = good & (bary.min(axis=1)>=0.) & ((points[t,:,2]*bary).sum(axis=1)>origin[y*N+x])
    st = np.einsum("ki,kij->kj",bary[hit],uv[t[hit]])
    slot = (y*N+x)[hit]
    top[slot[accepts(st,family,alpha)]] = True

def section(points, uv, family, alpha, offset, depths):
    # Clip each triangle at an eye height. Interpolate its two crossed
    # edges, then intersect the resulting segment with the radial grid.
    z = points[:,:,2]-offset
    cross = (z>0.) != (np.roll(z,-1,axis=1)>0.)
    face, i = np.nonzero(cross)
    if not face.size:
        return
    assert (face[0::2] == face[1::2]).all()
    j = (i+1)%3
    weight = z[face,i]/(z[face,i]-z[face,j])
    def interp(t):
        a,b = t[face,i],t[face,j]
        return (a+(b-a)*weight[:,None]).reshape(-1,2,2)
    ends = interp(points[:,:,:2])
    theta = np.arctan2(ends[:,:,1],ends[:,:,0])*(Angles/(2.*np.pi))
    a = theta[:,0]
    b = a + (theta[:,1]-a+Angles*.5)%Angles-Angles*.5
    first = np.ceil(np.minimum(a,b)).astype(int)
    count = np.floor(np.maximum(a,b)).astype(int)-first+1
    k = np.repeat(np.arange(len(first)),count)
    if not k.size:
        return
    lane = (first[k]+np.arange(k.size)-(np.cumsum(count)-count)[k])%Angles
    dx,dy = Axes[lane].T
    u,v = ends[k,0].T
    du,dv = (ends[k,1]-ends[k,0]).T
    det = dx*dv-dy*du
    good = np.abs(det)>1.e-12
    det[~good] = 1.
    depth = (u*dv-v*du)/det
    t = (u*dy-v*dx)/det
    good &= (depth>0.) & (depth<=20.) & (t>=0.) & (t<=1.)
    uv0,uv1 = interp(uv)[k[good]].transpose(1,0,2)
    take = accepts(uv0+(uv1-uv0)*t[good,None],family,alpha)
    np.minimum.at(depths,lane[good][take],depth[good][take])


def ground(grid, x, y):
    i,j = np.floor(x/4).astype(int)+128, np.floor(y/4).astype(int)+128
    a,b = (x%4.)*.25,(y%4.)*.25
    # The land uses the anti-diagonal. These are dry, pre-channel cm.
    return .01*(grid[j,i]*np.maximum(0.,1.-a-b)+grid[j,i+1]*np.minimum(a,1.-b)+
                grid[j+1,i]*np.minimum(1.-a,b)+grid[j+1,i+1]*np.maximum(0.,a+b-1.))


Heights = np.array([1.25, 1.58, 1.90])


def screen(land, eye):
    r = np.arange(.25,20.01,.25)[:,None]
    x,y = eye[:2,None,None]+Axes.T[:,None,:]*r
    z = ground(land,x,y)-eye[2]
    return np.array([np.min(np.where(z>=h,r,np.inf),axis=0) for h in Heights])


class Stand:
    def __init__(self, name):
        with open(name+".csv",newline="") as src:
            self.rows = list(csv.DictReader(src))
        assert self.rows
        self.pos = np.array([[float(p[k]) for k in ("X","Y","Z")] for p in self.rows])
        self.adult = np.array([r.get("Body")=="1" for r in self.rows])
        self.keys = [model_key(row) for row in self.rows]

    def d2(self, x, y):
        return (self.pos[:,0]-x)**2+(self.pos[:,1]-y)**2

    def cast(self, eye, alpha, origin, future=False):
        cover = np.zeros(N*N,dtype=bool)
        depths = np.full((len(Heights),Angles),np.inf)
        nearby = self.d2(*eye[:2])
        for n in np.flatnonzero(nearby<26.**2):
            row = self.rows[n]
            family = int(row["Form"])//100
            key = model_key(row,True) if future else self.keys[n]
            tri, uv, z0, z1 = geometry(*key)
            size = float(row["Scale"])
            angle = math.radians(float(row["Yaw"]))
            a,b = math.cos(angle),math.sin(angle)
            rot = size*np.array([[a,b,0.],[-b,a,0.],[0.,0.,1.]])
            shift = self.pos[n]-eye
            if origin is not None and np.max(np.abs(shift[:2])) <= 8.+float(row["Crown"]):
                # Only count overhead hits higher than 1.58 m above
                # the ground below each sample, excluding uphill trunks.
                q = tri@rot+shift
                overhead(q,uv,family,alpha,cover,origin)
            for j,h in enumerate(Heights):
                z = (h-shift[2])/size
                pick = (z0<=z)&(z1>z)
                if pick.any():
                    section(tri[pick]@rot+shift, uv[pick], family, alpha, h, depths[j])
        return cover,depths


def probes(trees, saplings, grid):
    # Select independently of new growth. Mild dry 4 m grid neighbourhoods
    # outside the approach, with an existing stand and no trunk at the eye.
    # Also report a separate, expressly biased pocket sample.
    j,i = np.nonzero((grid>=500)&(grid<7800))
    # Independent 5-78 m elevation control, sampled without any tree, recruit,
    # slope or visible-cover filter. Includes bare hills and open ground.
    # This is a sightline statistic, not a claim of walkable camera poses.
    remaining = 32
    for k in np.random.default_rng(1607).permutation(len(i)):
        x,y = (i[k]-128)*4.,(j[k]-128)*4.
        if max(abs(x),abs(y))>=450. or (-30.<=x<=174. and abs(y)<=64.):
            continue
        yield "terrain",np.array([x,y,.01*grid[j[k],i[k]]]),0
        remaining -= 1
        if not remaining:
            break
    assert not remaining
    candidates = []
    for n in np.random.default_rng(742).permutation(len(i)):
        x,y = (i[n]-128)*4.,(j[n]-128)*4.
        if max(abs(x),abs(y))>=450. or (-30.<=x<=174. and abs(y)<=64.):
            continue
        z = .01*grid[j[n],i[n]]
        if np.max(np.abs(.01*grid[j[n]-1:j[n]+2,i[n]-1:i[n]+2]-z))>1.34:
            continue
        d = trees.d2(x,y)
        if d.min()<1.6**2 or np.sum((d<=100.) & trees.adult)<4:
            continue
        if abs(float(trees.rows[np.argmin(d)]["ChannelM"]))<35.:
            continue
        ds = saplings.d2(x,y)
        candidates.append((np.array([x,y,z]),int(np.sum(ds<=20.**2)),ds.min()))
        if len(candidates)>=256:
            break
    assert len(candidates)>=20
    for eye, n, _ in candidates[:16]:
        yield "stand",eye,n
    pockets = []
    for eye,n,nearest in sorted(candidates[16:],key=lambda item:-item[1]):
        if nearest<2.25 or any(np.linalg.norm(q-eye)<32. for q in pockets):
            continue
        pockets.append(eye)
        yield "pocket",eye,n
        if len(pockets)==4:
            break

def validate(alpha):
    # A wall facing +X spans azimuths -45..45 and crosses the wrap.
    tri = np.array([[[2.,-2.,-1.], [2.,2.,-1.], [2.,2.,1.]],
                    [[2.,-2.,-1.], [2.,2.,1.], [2.,-2.,1.]]])
    tri[:,:,2] *= .9  # avoid placing the boundary on a sample centre
    uv = np.zeros((2,3,2))
    d = np.full(Angles,np.inf)
    section(tri,uv,1,alpha,0.,d)
    assert np.isclose(d[0],2.) and np.isclose(d[-30],2./np.cos(np.pi/6))
    assert np.isinf(d[46:-45]).all() and np.isfinite(d).sum()>=89
    cover = np.zeros(N*N,dtype=bool)
    overhead(tri[:,:,[1,2,0]],uv,1,alpha,cover,np.zeros(N*N))
    assert cover.sum()==40
    high = np.zeros_like(cover)
    overhead(tri[:,:,[1,2,0]],uv,1,alpha,high,np.full(N*N,2.01))
    assert not high.any()


def measure(world, alpha, out, coupled):
    name = world+"Mixed"
    grid = np.fromfile(name+"Cm.bin","<i4").reshape(257,257)
    stand = Stand(name)
    extra = Stand(name+("Early" if coupled else "Saplings"))
    late = Stand(name+"Late") if coupled else None
    counts = Counter(stand.keys)
    if world=="Wildwood":
        assert [counts[k] for k in (("Hillside","Spire"),("Hillwood","Mantle"),("Hillwood","Twin"),
                                      ("Folia","Bower"),("SpruceFlush","Drawn"))]==[1327,1524,1468,100,396]
    cases = list(probes(stand,extra,grid))
    if world=="Wildwood":
        cases.append(("ForestEye",np.array([-156.6215,-8.5578,45.3485-1.58]),0))
        # Pawn XY immediately after the captures. These are sightline
        # probes along +X, not reconstructions of the game camera.
        for shot,x in (("Walk11",32.36771),("Walk14",43.65521)):
            cases.append((shot,np.array([x,0.,ground(grid,x,0.)]),0))
    stats = {}
    pitch = (np.arange(N)-(N-1)*.5)*Pitch
    for kind,eye,n in cases:
        floor = screen(grid,eye)
        n = int(np.sum(extra.d2(*eye[:2])<=20.**2))
        x,y = np.meshgrid(pitch+eye[0],pitch+eye[1])
        origin = ground(grid,x.ravel(),y.ravel())+1.58-eye[2]
        base, d = stand.cast(eye,alpha,origin)
        trial,held = stand.cast(eye,alpha,origin,True)
        recruits,r = extra.cast(eye,alpha,origin)
        reserved,q = late.cast(eye,alpha,origin) if coupled else (recruits,r)
        fuller,s = extra.cast(eye,alpha,origin,True) if coupled else (recruits,r)
        after = np.minimum(held,r)
        if kind.startswith("Walk"):
            # Show any encroachment in the centre separately.
            for half in (8,41):
                sel = (np.abs((np.arange(Angles)+180)%360-180) <= half)
                print(world,kind,half,"first recruits",np.sum(((r<held)&(r<floor))[:,sel]),
                      "rays",3*sel.sum())
        def reaches(depth,limit):
            return ((depth<=limit)&(depth<floor)).mean()
        row = [base.mean(),trial.mean(),(trial|reserved).mean(),(trial|recruits).mean(),
               reaches(d,20.),reaches(held,20.),reaches(np.minimum(held,q),20.),reaches(after,20.),
               np.mean((r<held)&(r<floor)&(r>=5.)&(r<=20.)),np.mean(np.isfinite(floor)),
               reaches(held,5.),reaches(after,5.),reaches(held,10.),reaches(after,10.),
               (trial|fuller).mean(),reaches(np.minimum(held,s),20.),
               np.mean((s<held)&(s<floor)&(s>=5.)&(s<=20.))]
        assert all(row[i+1]>=row[i] for i in (1,5,10,12)) and row[3]>=row[1] and row[7]>=row[5]
        out.writerow([world,kind,*eye,n,*row])
        stats.setdefault(kind,[]).append(row)
    for kind,rows in stats.items():
        data = np.array(rows)
        print(world,kind,len(rows),"mean",np.round(100*data.mean(axis=0),2).tolist(),
              "20m min/max",np.round(100*np.array([data[:,7].min(),data[:,7].max()]),2).tolist(),
              "max first",round(100*data[:,8].max(),2),flush=True)


def main(root, coupled):
    sys.path[:0] = [str(Path(root)/part) for part in
                    ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor")]
    import Branchlets
    alpha = np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    validate(alpha)
    with open("LayerCoverage.csv" if coupled else "Enclosure.csv","w",newline="") as f:
        out = csv.writer(f)
        out.writerow("World,Sample,X,Y,GroundZ,Within20,Top,TopA31,TopLate,TopTrial,At20,At20A31,At20Late,At20Trial,First5to20,Terrain20,At5A31,At5Trial,At10A31,At10Trial,TopFuller,At20Fuller,FirstFuller5to20".split(","))
        for name in ("Wildwood","Corrie","Ridge"):
            measure(name,alpha,out,coupled)


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    assert len(sys.argv)==2 or sys.argv[2:]==["--layers"]
    main(sys.argv[1],len(sys.argv)==3)
