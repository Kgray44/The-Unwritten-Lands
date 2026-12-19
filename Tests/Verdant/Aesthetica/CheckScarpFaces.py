"""Verify ScarpFaces.cpp stdout against both actual source LODs, without UE."""
from pathlib import Path
import sys

import numpy as np

from CheckSpall import Flora, basis, clip, contact, projection, topology
from Tools.Verdant.Aesthetica import ScarpFaces as F

# Estimated +X eyes, 90 degree horizontal, 1280x720. The centres are
# approximate readings of bright groups in the stored editor controls.
# These are witnesses, never runtime placement or seed overrides.
WALKS = (
    ("845b1ddb",11,(32.33854,0.,10.79285),
     {(24,0):(664,341),(22,1):(718,337),(21,1):(739,363),(23,2):(752,306),
      (20,2):(797,334),(23,4):(830,242)}),
    ("845b1ddb",14,(43.62604,0.,9.30845),
     {(24,0):(672,314),(22,1):(740,306),(21,1):(771,333),(23,2):(786,264),
      (20,2):(854,295),(23,4):(887,182),(20,5):(1037,123),(19,5):(1139,121),
      (18,5):(1151,177),(17,4):(1252,235)}),
    ("0aeba0a3",14,(43.62604,0.,6.97592),
     {(24,11):(1243,195),(25,12):(1266,130),(33,13):(1059,218)}),
    ("0aeba0a3",16,(47.86753,3.46336,6.62599),
     {(24,11):(1252,168),(25,12):(1276,98),(33,13):(1053,199)}),
    ("88e632a1",7,(28.57604,0.,10.64991),
     {(18,9):(1255,130),(18,8):(1176,240),(19,8):(1128,238),(20,9):(1095,217),
      (19,10):(1213,95),(20,10):(1198,108)}),
    ("88e632a1",11,(43.62604,0.,8.79688),
     {(22,10):(1244,90),(25,10):(1147,86),(26,10):(1107,92),(27,11):(1101,53)}),
    ("1d843395",7,(28.57604,0.,14.27101),{(19,8):(1087,114)}),
)
DIGESTS = {"0aeba0a3":109,"13780f7c":1166,"d18624af":31,
           "1d843395":205,"bf9257ba":207,"88e632a1":222,"2d098083":205}


def sources():
    assert tuple(F.SHAPES)==("SM_Spall","SM_SlipBed","SM_Splinters")
    meshes = [(Flora.model("Scarp",0),Flora.model("Scarp",1))]
    for name,chips in F.SHAPES.items():
        levels = tuple(F.model(Flora,name,k) for k in (0,1))
        for level,m in enumerate(levels):
            p,t = topology(m,level,chips)
            crown = p[:,2]>0
            assert np.all(p[~crown,2]<=-11.)
            assert np.all(p.min(0)>[-112.1,-77.1,-15.1]) and np.all(p.max(0)<[112.1,77.1,8.88])
            assert np.all(p[crown].min(0)>=[-102.4,-69.2,3.8])
            assert np.all(p[crown].max(0)<=[102.4,67.7,8.88])
            cut = p[:,1]-.65*p[:,0]
            if name=="SM_Splinters":
                assert cut.min()>=-40.5
            elif name=="SM_SlipBed":
                assert cut.max()<=67.
            crossing = t[crown[t].any(1) & ~crown[t].all(1)]
            assert np.all(np.array(m.normals)[crossing]==Flora.UP)
            assert set(p[crossing,2].ravel())=={-11.,3.8}
            print(name,level,len(p),"vertices",len(t),"triangles")
        meshes.append(levels)
    for both in meshes:
        p = np.vstack([m.points for m in both])*.01
        assert np.all(np.abs(p[:,:2])<=[1.183,.878])
        assert np.max(np.abs(.9*p[:,2]-.012))<.217
        assert np.max(np.linalg.norm(p*[1.36,1.29,.9]-[0,0,.012],axis=1))<1.761
    return meshes


def clearance(p,grid):
    # Opposite origins for the two triangular halves of a terrain quad.
    x,y,z = p.transpose(2,0,1)
    u,v = x*.25+128,y*.25+128
    i,j = np.floor(u).astype(int),np.floor(v).astype(int)
    second = (u-i+v-j)>1.
    a,b = i+second,j+second
    sign = np.where(second,-1.,1.)
    base = grid[b,a]
    dx = (grid[b,a+sign.astype(int)]-base)*sign
    dy = (grid[b+sign.astype(int),a]-base)*sign
    return 100*(z-base-dx*(u-a)-dy*(v-b))/np.sqrt(1.+(dx*dx+dy*dy)/16.)


def vertices(sites, grid, meshes):
    # Check every floor-qualified vertex, including candidates that will
    # retain stock for neighbourhood clearance. Also keep the worst sites
    # so each of their triangles can be clipped independently.
    extremes = {}
    for index,levels in enumerate(meshes[1:],1):
        points = np.vstack([m.points for m in levels])
        back = points[:,2]<0
        ids = np.flatnonzero(np.where(sites[:,3],sites[:,3],sites[:,2])==index)
        for start in range(0,len(ids),128):
            group = ids[start:start+128]
            transforms = [basis(row[4:]) for row in sites[group]]
            origin,frame,_ = map(np.array,zip(*transforms))
            p = origin[:,None,:]+points@frame*.01
            gaps = clearance(p,grid)
            for label,values in (("burial",-gaps[:,back].max(1)),
                                 ("rim",gaps[:,~back].min(1)),("headroom",10.22-gaps.max(1))):
                k = int(values.argmin())
                if label not in extremes or values[k]<extremes[label][0]:
                    extremes[label] = (values[k],group[k])
    assert extremes["burial"][0]>=6. and min(extremes[x][0] for x in ("rim","headroom"))>0.
    return extremes


def separation(sites,meshes):
    # Independent distance sweep. Include both LODs of every site, even
    # where an unchanged neighbour still uses the wider stock geometry.
    points = [np.vstack([m.points for m in levels]) for levels in meshes]
    pairs = 0
    ordered = sites[np.argsort(sites[:,4])]
    for k,row in enumerate(ordered):
        stop = np.searchsorted(ordered[:,4],row[4]+3.53)
        near = ordered[k+1:stop]
        near = near[np.linalg.norm(near[:,4:7]-row[4:7],axis=1)<3.53]
        for other in near:
            if not (row[3] or other[3]):
                continue
            (a,l,_),(b,r,_) = [basis(s[4:]) for s in (row,other)]
            def axes_for(frame):
                x,y,z = frame/np.linalg.norm(frame,axis=1)[:,None]
                cut = y/np.linalg.norm(frame[1])-.65*x/np.linalg.norm(frame[0])
                return [x,y,z,cut/np.linalg.norm(cut)]
            axes = np.vstack((axes_for(l),axes_for(r))).T
            left = (a+points[int(row[3])]@l*.01)@axes
            right = (b+points[int(other[3])]@r*.01)@axes
            gap = np.maximum(left.min(0)-right.max(0),right.min(0)-left.max(0))
            assert gap.max()>.002, (row,other)
            pairs+=1
    return pairs


def rim_width(mesh,chips,site,eye):
    # Each LOD1 fragment starts with a buried centre and two matching
    # rings. The second ring clears the terrain. Measure its narrowest
    # projected width after viewport clipping, before scene occlusion.
    origin,frame,_ = basis(site)
    p = origin+np.array(mesh.points)@frame*.01-eye
    assert (p[:,0]>0).all()
    uv = np.column_stack((639.5+640*p[:,1]/p[:,0],359.5-640*p[:,2]/p[:,0]))
    start,widths = 0,[]
    for _,_,outline in chips:
        n = len(outline)
        ring = list(uv[start+1+n:start+1+2*n])
        start+=2+4*n
        ring = clip(clip(ring,lambda a:a[0]),lambda a:1279-a[0])
        ring = clip(clip(ring,lambda a:a[1]),lambda a:719-a[1])
        if len(ring)<3:
            continue
        d = np.array(ring)[:,None,:]-np.array(ring)
        axes = d[np.linalg.norm(d,axis=2)>1.e-8]@np.array([[0,1],[-1,0]])
        axes/=np.linalg.norm(axes,axis=1)[:,None]
        widths.append(float(np.ptp(ring@axes.T,axis=0).min()))
    assert start==len(p)
    return max(widths,default=0.)


def inspect(digest,sites,heights,meshes):
    picked = {(int(r[0]),int(r[1])):r for r in sites}
    assert len(picked)==len(sites)
    assert np.all((sites[:,3]==0) | (sites[:,2]!=0))
    if digest=="88e632a1":
        assert (picked[19,10][3],picked[20,10][3])==(3,2)
    extremes = vertices(sites,heights,meshes)
    pairs = separation(sites,meshes)
    counts = np.bincount(sites[:,3].astype(int),minlength=4)
    assert np.all(counts>0) and counts[0]<len(sites)*.25
    print(digest,len(sites),"floor fallback",int((sites[:,2]==0).sum()),
          "stock and variants",counts.tolist(),"clear pairs",pairs,
          "cm", {k:round(float(v[0]),4) for k,v in extremes.items()})
    grid = {(i*4-512,j*4-512):heights[j,i] for j in range(257) for i in range(257)}
    witness = {tuple(sites[i,:2]) for _,i in extremes.values()}
    for route,shot,eye,cells in WALKS:
        if route!=digest:
            continue
        witness.update(cells)
        near = {}
        widths = []
        for level in (0,1):
            totals = np.zeros((2,2))
            for key,observed in cells.items():
                row = picked[key]
                face,site = int(row[3]),row[4:]
                assert face!=0
                x,y,z = site[:3]-eye
                assert x>0 and np.linalg.norm([639.5+640*y/x-observed[0],359.5-640*z/x-observed[1]])<8.
                original,variant = (projection(meshes[m][level],site,grid,(eye,))[0] for m in (0,face))
                assert 0.<variant[0]<original[0] and variant[1]<original[1]
                if not level:
                    near[key]=variant[0]
                else:
                    chips = tuple(F.SHAPES.values())[face-1]
                    widths.append(rim_width(meshes[face][level],chips,site,eye))
                assert np.isclose(variant[0],near[key],rtol=.01)
                totals+=np.array([original,variant])
            print("  shot",shot,"LOD",level,"stock vs selected, total and >30 deg px^2",totals.round(2).tolist())
        print("  widest surviving fragment per site, min caliper px",np.round(widths,2))
        assert min(widths)>1.
    ranges = []
    for key in witness:
        row = picked[key]
        assert row[2]
        for level,mesh in enumerate(meshes[int(row[3] or row[2])]):
            low,high,rim,_ = contact(mesh,row[4:],grid,grid.keys())
            if not level:
                close = rim
            assert close==rim
            ranges.append((low,high))
    print("  exact clips",len(witness),"min back, max relief cm",
          np.round([min(r[0] for r in ranges),max(r[1] for r in ranges)],3))
    return np.r_[len(sites),(sites[:,2]==0).sum(),counts,pairs,len(witness)]


def check(path,drumlins=False,spurs=False):
    meshes = sources()
    expected = {"e5254341":204} if spurs else {"845b1ddb":204,"3f4774a5":204} if drumlins else DIGESTS
    seen = {}
    with Path(path).open(encoding="ascii") as stream:
        for header in stream:
            seed,digest,count = header.split()
            assert digest not in seen and expected[digest]==int(seed)
            heights = np.loadtxt(stream,max_rows=257)*.01
            sites = np.loadtxt(stream,max_rows=int(count))
            assert heights.shape==(257,257) and sites.shape==(int(count),11)
            assert np.isfinite(sites).all() and np.isin(sites[:,2:4],np.arange(4)).all()
            seen[digest] = inspect(digest,sites,heights,meshes)
    assert set(seen)==set(expected)
    if spurs:
        return
    if drumlins:
        print("Drumlins and Crags",sum(seen.values()))
        return
    print("six",sum(v for k,v in seen.items() if k!="2d098083"))
    print("with Ravines",sum(seen.values()))


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    check(sys.argv[1],"--drumlins" in sys.argv,"--spurs" in sys.argv)
