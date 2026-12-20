"""Paired at-rest, L1 mask and clearance diagnostics on the same accepted adults.

FlankEyes.py ARBOR_ROOT SURVEY_LOG TREES_BIN. A55 and optional A56/A63 meshes come
from the signed Arbor builders in the very same survey. This reader never chooses sites.
"""
from pathlib import Path
import csv
import struct
import sys

import ProvinceEyes as P

np, E, Z = P.np, P.E, P.Z
if not __debug__:
    raise RuntimeError("Qualification requires assertions")


def notes(path):
    sites, models, owners = {}, {}, {}
    with open(path, encoding="utf-8-sig") as src:
        for line in src:
            fields = line.split()
            if not fields:
                continue
            if fields[0] == "site55":
                k = tuple(map(int, fields[1:4]))
                assert k not in sites and len(fields) == 11
                sites[k] = np.array(fields[4:], float)
                assert np.isfinite(sites[k]).all()
            if fields[0] == "plan55":
                world, x, y, ident = map(int, fields[1:5])
                assert ident not in models and ident >> 32 == world and len(fields) == 11
                t = tuple(map(float, fields[6:]))
                assert int(t[0]//64) == x and int(t[1]//64) == y
                models[ident] = (int(fields[5],16), t)
            if fields[0] == "owner55":
                world, x, y, count, planned = map(int, fields[1:6])
                assert (world,x,y) not in owners and 0 <= planned <= count <= 400
                owners[world,x,y] = (count,planned)
    assert len(sites) in (16,24,32) and len(owners) == 64
    assert sum(t[1] for t in owners.values()) == len(models)
    return sites, models, owners


class Meshes:
    def __init__(self, src, key, rows, plans, owners):
        self.src = src
        self.offsets = {}
        seed = int(key[0])
        self.origin = np.array(key[-2:],float)
        x, y = (int(a/64) for a in self.origin)
        head = struct.unpack("<9Q",src.read(72))
        self.birch = head[0] == 0x56334136334c3101
        self.maples = self.birch or head[0] == 0x56334135364c3101
        assert self.maples or head[0] == 0x56334135354c3101
        # Geometry writes a format word before Seed. In the text key Seed
        # is first, so Ecology is key[5] but head[6]. Occupancy is opaque.
        ecology = head[6]
        assert self.birch == (ecology >> 48 == 0x6356), "mixed ecology and binary palette"
        assert head[1:] == (seed, *[int(a,16) for a in key[1:6]], x+16, y+16)
        assert set(owners) == {(seed,x+i,y+j) for i in range(-4,4) for j in range(-4,4)}
        types = {(0,101,1)}
        if self.maples:
            types.update(((0,202,2),(0,203,2)))
        if self.birch:
            types.add((0,302,2))
        wanted = {i for i,r in rows.items() if r[:3] in types}
        assert wanted == {i for i,(_,t) in plans.items()
                          if x-1 <= t[0]//64 <= x and y-1 <= t[1]//64 <= y}
        triangles = 0
        for _ in range(len(wanted)):
            ident, stamp, nv, ni, *pose = struct.unpack("<QQII5d",src.read(64))
            assert ident in wanted and ident not in self.offsets and plans[ident] == (stamp,tuple(pose))
            assert 0 < nv <= 8000 and 0 < ni <= 24000 and ni%3 == 0
            frame = rows[ident][-1]
            px, py, pz, scale, yaw = pose
            angle = np.deg2rad(yaw)
            cs, sn = scale*np.cos(angle), scale*np.sin(angle)
            expected = [[px-self.origin[0],py-self.origin[1],pz],[cs,sn,0],[-sn,cs,0],[0,0,scale]]
            assert np.allclose(frame,expected,rtol=0.,atol=1.e-12)
            self.offsets[ident] = (src.tell(),nv,ni,stamp,rows[ident][1])
            src.seek(20*nv+2*ni,1)
            triangles += ni//3
        assert struct.unpack("<3Q",src.read(24)) == (0,len(wanted),triangles)
        assert not src.read(1)

    def get(self, ident):
        pos, nv, ni, stamp, code = self.offsets[ident]
        self.src.seek(pos)
        vertices = np.frombuffer(self.src.read(20*nv),dtype="<f4").reshape(nv,5)
        indices = np.frombuffer(self.src.read(2*ni),dtype="<u2").reshape(-1,3)
        assert indices.size == ni and indices.max() < nv and np.isfinite(vertices).all()
        tri = vertices[indices].astype(float)
        uv = tri[:,:,3:]
        if code == 302:
            assert self.birch
            # BirchTissue adds the key phase to 5.6*v. The original
            # resolved-width mask uses +.5. Shift V before interpolation.
            uv[:,:,1] += (((stamp >> 32) & 1023)/1024.-.5)/5.6
        elif code != 101:
            assert self.maples and code in (202,203)
            # Enclosure accepts() evaluates the original 4.5*v at rest.
            # Reparameterize its linear coordinate to the actual (4+phase)*v
            # before barycentric interpolation. Opaque regions ignore V.
            uv[:,:,1] *= (4.+((stamp >> 32) & 1023)/1024.)/4.5
        return tri[:,:,:3]*.01, uv, code//100


def signature(rows, layer):
    return {ident: (*row[:-1], row[-1].tobytes()) for ident,row in rows.items() if row[0] == layer}


def changes(before, after, layer):
    a, b = signature(before,layer), signature(after,layer)
    return [len(a.keys()-b.keys()),len(b.keys()-a.keys()),sum(a[k]!=b[k] for k in a.keys() & b.keys())]


def arc_width(mask):
    # Number of consecutive one-degree directions, wrapping past zero degrees.
    assert mask.shape == (360,) and mask.dtype == np.bool_
    blocked = np.flatnonzero(~mask)
    return 360 if not len(blocked) else int(np.diff(np.r_[blocked, blocked[0]+360]).max()-1)


def wall(depth, earth):
    # Aligned first surface from waist to head in a 3 m depth band.
    # Exclude terrain-first, foreground and disconnected vertical hits.
    j = [int(np.flatnonzero(P.Heights == h)[0]) for h in (.90,1.25,1.58,1.90)]
    d = depth[j]
    valid = ((d >= 5.) & (d <= 20.) & (d < earth[j])).all(axis=0)
    v = np.where(valid, d, 0.)
    return valid & (v.max(axis=0)-v.min(axis=0) <= 3.)


def verify_wall():
    d = np.full((len(P.Heights),360),np.inf)
    land = d.copy()
    assert not wall(d,land).any() and arc_width(~wall(d,land)) == 360
    d[:,[-2,-1,0,1,2]] = 7.
    assert arc_width(wall(d,land)) == 5
    d[P.Heights==1.58,1] = 10.01
    land[P.Heights==.90,2] = 6.
    assert arc_width(wall(d,land)) == 3
    d[P.Heights==1.90,0] = 4.99
    assert arc_width(wall(d,land)) == 2


def report(grid, sample, trees, trial, meshes, alpha, spread=None, release=None):
    eye = sample[:3]
    assert abs(P.elevation(grid,*eye[:2])-eye[2]) < 1.e-6
    sky = P.terrain(grid, eye, Z.Ray[:,:2], [1.58], 1.)[0]
    earth = P.terrain(grid, eye, E.Axes, P.Heights, 0.)
    xy = (np.arange(E.N)-(E.N-1)*.5)*E.Pitch
    x,y = np.meshgrid(xy+eye[0],xy+eye[1])
    ground = P.elevation(grid,x.ravel(),y.ravel())-eye[2]
    fixed, plain, grown, deep, sugar, bank, paper = (P.Layer(sky) for _ in range(7))
    for ident,r in trees.items():
        if r[0]:
            continue
        if r[1:3] == (101,1):
            if max(abs(r[-1][0,:2]-eye[:2])) > r[4]+20.:
                continue
            plain.add(r,eye,alpha,ground,False)
            grown.add(r,eye,alpha,ground,False,meshes.get(ident))
        elif meshes.maples and r[1] in (202,203):
            assert r[2] == 2
            if max(abs(r[-1][0,:2]-eye[:2])) > r[4]+20.:
                continue
            deep.add(r,eye,alpha,ground,False)
            sugar.add(r,eye,alpha,ground,False,meshes.get(ident))
        elif meshes.birch and r[1] == 302:
            assert r[2] == 2
            if max(abs(r[-1][0,:2]-eye[:2])) > r[4]+20.:
                continue
            bank.add(r,eye,alpha,ground,False)
            paper.add(r,eye,alpha,ground,False,meshes.get(ident))
        else:
            fixed.add(r,eye,alpha,ground,False)
    original = P.Layer(sky).merge([fixed,plain,deep,bank])
    spruce = P.Layer(sky).merge([fixed,grown,deep,bank])
    pair = P.Layer(sky).merge([fixed,grown,sugar,bank]) if meshes.maples else spruce
    parent = P.Layer(sky).merge([fixed,grown,sugar,paper]) if meshes.birch else pair
    assert original.meshes == spruce.meshes == pair.meshes == parent.meshes
    adult = "A55+A56+A63" if meshes.birch else "A55+A56" if meshes.maples else "A55"
    cases = [("A31",original),("A55light" if meshes.maples else "A55",spruce)]
    if meshes.maples:
        cases.append(("A55+A56",pair))
    if meshes.birch:
        cases.append((adult,parent))
    studies = [("control",trees),("flank",trial)]
    if spread is not None:
        studies.append(("spread",spread))
    if release is not None:
        assert spread is not None
        studies.append(("release",release))
    parts = {}
    for label, rows in studies:
        shrub, maple, underleaf, floor = (P.Layer(sky) for _ in range(4))
        for r in rows.values():
            if r[0] == 2:
                floor.add(r,eye,alpha,ground,False)
            elif r[0] == 1:
                if r[1] == 206:
                    maple.add(r,eye,alpha,ground,False)
                    underleaf.add(r,eye,alpha,ground,True)
                else:
                    shrub.add(r,eye,alpha,ground,False)
        assert maple.tris == underleaf.tris
        parts[label+"Wood"] = (shrub,maple,None)
        parts[label+"All"] = (shrub,maple,floor)
        parts[label+"A52"] = (shrub,underleaf,floor)
        full = P.Layer(sky).merge([parent,shrub,maple,floor])
        cases.extend([(label+"Wood",P.Layer(sky).merge([parent,shrub,maple])),
                      (label+"All",full),
                      (label+"A52",P.Layer(sky).merge([parent,shrub,underleaf,floor]))])
        # Keep the identical admitted lower vegetation to isolate paper
        # birch in a complete scene. No implied fallback or alternate grant.
        if meshes.birch:
            parts[label+"Pair"] = (shrub,maple,floor)
            parts[label+"Trio"] = parts[label+"Pair"]
            paired = P.Layer(sky).merge([pair,shrub,maple,floor])
            assert paired.meshes == full.meshes
            cases.extend([(label+"Pair",paired),(label+"Trio",full)])
    # Split by terrain 8 m from the station, independently of vegetation.
    z8 = P.elevation(grid,eye[0]+E.Axes[:,0]*8.,eye[1]+E.Axes[:,1]*8.)-eye[2]
    uphill, downhill = z8>1.6, z8< -1.6
    control = dict(cases)["controlAll"]
    for label,layer in cases:
        # Isolate each tree family before changing any of the lower layers.
        compare = ("A55+A56" if label.endswith("Pair") else
                   label[:-4]+"Pair" if label.endswith("Trio") else
                   {"A31":"A31","A55":"A31","A55light":"A31","A55+A56":"A55light","A55+A56+A63":"A55+A56",
                   "controlWood":adult,"controlAll":adult,
                   "controlA52":"controlAll","flankWood":"controlWood",
                   "flankAll":"controlAll","flankA52":"flankAll",
                   "spreadWood":"flankWood","spreadAll":"flankAll","spreadA52":"spreadAll",
                   "releaseWood":"spreadWood","releaseAll":"spreadAll","releaseA52":"releaseAll"}[label])
        before = dict(cases)[compare]
        base = pair if label.endswith("Pair") else parent
        prior = np.minimum(before.depth,earth)
        same_band, old_band = wall(layer.depth,earth), wall(before.depth,earth)
        young, broad, herbs = parts.get(label,(None,None,None))
        for j,h in enumerate(P.Heights):
            hit = (layer.depth[j] < earth[j]) & (layer.depth[j] <= 20.)
            soil = ~hit & (earth[j]<=20.)
            gap = ~hit & ~soil
            far = hit & (layer.depth[j]>=5.)
            gained = far & (prior[j]>20.)
            lost = gap & (prior[j]<=20.)
            arc = arc_width(gap)
            # Credit only the first visible surface. Break an exact tie
            # in stable order adult, compact/leader, stool, then herbs.
            other = hit.copy()
            ownership = []
            for portion in (base if young is not None else layer, young, broad, herbs):
                take = other & (layer.depth[j] == portion.depth[j]) if portion is not None else np.zeros_like(hit)
                ownership.append((take & far).mean())
                other &= ~take
            assert not other.any() and abs(sum(ownership)-far.mean()) < 1.e-12
            med = np.median(np.where(gap,21.,np.minimum(layer.depth[j],earth[j])))
            added = layer.tris-base.tris
            baseline = (base.depth[j]>20.) & (earth[j]>20.)
            unique = (far & baseline).mean()
            isolated = label.endswith(("Pair","Trio"))
            efficiency = 100000.*unique/added if added>0 and not isolated and label in parts else ""
            yield [label,compare,h,*layer.bands.mean(axis=1),*layer.sky.report(),soil.mean(),hit.mean(),
                   gap.mean(),far.mean(),gained.mean(),lost.mean(),arc,med,layer.meshes,layer.tris,
                   layer.tris-before.tris,layer.tris-control.tris,efficiency,
                   uphill.sum(),(uphill & far).sum(),(uphill & soil).sum(),
                   downhill.sum(),(downhill & far).sum(),(downhill & soil).sum(), *ownership,
                   same_band.mean(),arc_width(same_band),(same_band & ~old_band).mean(),
                   (old_band & ~same_band).mean(),arc_width(far),
                   (downhill & gained).sum(),(downhill & lost).sum(),
                   (downhill & gap).sum(),(downhill & hit & ~far).sum()]


def main(arbor, path, binary):
    sys.path[:0] = [str(Path(arbor)/leaf) for leaf in
                    ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor")]
    sys.path.insert(0,str(Path(__file__).resolve().parents[3]/"Tools/Verdant/Biosphere"))
    import Branchlets
    alpha = np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    P.verify()
    verify_wall()
    sites, plans, owners = notes(path)
    records = list(P.read(path))
    assert len(records) in (2,3,4) and len(sites) == 8*len(records)
    (key,grid,eyes,original), (k,land,stations,trial) = records[:2]
    assert (key[10],k[10]) == ("3","4") and key[:7]==k[:7]
    assert key[9] == k[9] and key[11:] == k[11:]
    assert key[7]!=k[7] and key[8]!=k[8] and np.array_equal(grid,land) and np.array_equal(eyes,stations)
    assert signature(original,0)==signature(trial,0)
    spread = release = None
    delta = changes(original,trial,1)+changes(original,trial,2)
    if len(records) >= 3:
        ticket,terrain,coords,spread = records[2]
        assert ticket[10] == "5" and ticket[:7] == k[:7] and ticket[9] == k[9] and ticket[11:] == k[11:]
        assert all(len({key[i],k[i],ticket[i]}) == 3 for i in (7,8))
        assert np.array_equal(terrain,grid) and np.array_equal(eyes,coords)
        assert signature(spread,0) == signature(original,0)
        second = changes(trial,spread,1)+changes(trial,spread,2)
    if len(records) == 4:
        tag,terrain,coords,release = records[3]
        assert tag[10] == "6" and tag[:7] == k[:7] and tag[9] == k[9] and tag[11:] == k[11:]
        assert all(len({key[i],k[i],ticket[i],tag[i]}) == 4 for i in (7,8))
        assert np.array_equal(terrain,grid) and np.array_equal(eyes,coords)
        assert signature(release,0) == signature(original,0)
        third = changes(spread,release,1)+changes(spread,release,2)
    out = csv.writer(sys.stdout)
    out.writerow(("Seed Layout Terrain Ecology Sample X Y Z Grade Coast Bank TrunkMargin "
        "Breakage Disturbance Regrowth Shade Sun Soil Bedrock "
        "WoodyLost WoodyNew WoodyChanged GroundLost GroundNew GroundChanged "
        "Arm Against Eye Low Young Mid High Top Sky ZenithPlants ZenithGround "
        "Earth Plant Open First5to20 OpenTo5to20 NewlyOpen ArcDeg Median21 "
        "Meshes TrisL1 DeltaL1 AgainstControlL1 GainPer100k "
        "UpRays Up5to20 UpEarth DownRays Down5to20 DownEarth "
        "AdultFar SaplingFar StoolFar HerbFar WaistHead WallDeg NewWall LostWall FarDeg "
        "DownOpenTo5to20 DownNewlyOpen DownOpen DownNear PlacementFrom PlacementTo").split())
    with open(binary,"rb") as src:
        meshes = Meshes(src,key,original,plans,owners)
        for eye in eyes:
            u,v=map(int,eye[:2])
            fields=sites[3,u,v]
            assert np.array_equal(fields,sites[4,u,v])
            if spread is not None:
                assert np.array_equal(fields,sites[5,u,v])
            if release is not None:
                assert np.array_equal(fields,sites[6,u,v])
            prefix=[*key[:3],key[5],"holdout" if v<0 else "primary",*(eye[:2]+meshes.origin),*eye[2:],
                    P.path_margin(original,eye[:3]),*fields]
            for values in report(grid,eye,original,trial,meshes,alpha,spread,release):
                name=values[0]
                if name.endswith(("Pair","Trio")):
                    place=name[:-4]
                    out.writerow(prefix+[0]*6+values+[place,place])
                elif name.startswith("A") or name.endswith("A52") or name.startswith("control"):
                    place="adults" if name.startswith("A") else name[:-3] if name.endswith("A52") else "control"
                    out.writerow(prefix+[0]*6+values+[place,place])
                elif name.startswith("release"):
                    out.writerow(prefix+third+values+["spread","release"])
                elif values[0].startswith("spread"):
                    out.writerow(prefix+second+values+["flank","spread"])
                else:
                    out.writerow(prefix+delta+values+["control","flank"])


if __name__=="__main__":
    main(*sys.argv[1:])
