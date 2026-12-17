"""Approximate Wren hair card clearance along the local Y axis in centimetres.

This is a geometric check of LOD0 in the source data. Use actual Unreal
inspection views to check alpha, expressions, face position and movement.
"""
import argparse
from pathlib import Path
import re
import json

import numpy as np

from EmbodimentTresses import append_wren
from EmbodimentPortrait import remove_clear_shell


def load_mesh(lark=False,finch=False):
    source = json.loads(Path('Local/Anatomy/PortraitMesh.json').read_text(encoding="ascii"))
    remove_clear_shell(source)
    if lark:
        from EmbodimentLark import append_lark
        append_lark(source)
        if finch:
            from EmbodimentFinch import tailor
            tailor(source)
    else:
        append_wren(source)
    points, faces, colors = (np.asarray(source[s]) for s in ("vertices","faces","colors"))
    skin = np.all(colors[:,:3]==0.,axis=1)
    # Include both the free ends and shorter tucked sections. Exclude buried roots,
    # nape underlayer, short fringe above the brow and the neck seam.
    moving = ((colors[:,0]==1)&(colors[:,2]==1)&(colors[:,3]>.08)&
              (points[:,2]<4.)&(np.abs(points[:,1])>4.5))
    surface = faces[np.all(skin[faces],axis=1)]
    mapping = np.full(len(points), -1, dtype=int)
    mapping[moving] = np.arange(moving.sum())
    cards = mapping[faces[np.all(moving[faces],axis=1)]]
    return points[surface],points[moving],colors[moving,3],cards


def skin_sides(triangles,step=.05):
    """Rasterize the outside skin on each side. Y is the sample depth."""
    span = int(round(32/step))
    depth = np.full((2,span,span),-np.inf)
    for tri in triangles:
        if tri[:,2].min()>8. or tri[:,2].max() < -12.:
            continue
        tx,ty,tz = tri.T
        a,b = int(np.ceil((tx.min()+16)/step)),int(np.floor((tx.max()+16)/step))+1
        m,n = int(np.ceil((tz.min()+16)/step)),int(np.floor((tz.max()+16)/step))+1
        if a>=b or m>=n:
            continue
        p,q = tx[1:]-tx[0]
        r,s = tz[1:]-tz[0]
        det = p*s-r*q
        if abs(det)<1.e-10:
            continue
        x = np.arange(a,b)*step-16.-tx[0]
        z = np.arange(m,n)[:,None]*step-16.-tz[0]
        u,v = (s*x-q*z)/det,(p*z-r*x)/det
        covered = (u>=0.)&(v>=0.)&(u+v<=1.)
        y = ty[0]+u*(ty[1]-ty[0])+v*(ty[2]-ty[0])
        for side,value in enumerate((-y,y)):
            part = depth[side,m:n,a:b]
            np.maximum(part,value,out=part,where=covered)
    return step,depth


def gaps(table,samples):
    step,depth = table
    ix,iz = np.rint((samples[:,(0,2)]+16.)/step).astype(int).T
    inside = (ix>=0)&(ix<depth.shape[2])&(iz>=0)&(iz<depth.shape[1])
    gap = np.full(len(samples),np.inf)
    lateral = samples[inside,1]
    gap[inside] = abs(lateral)-depth[(lateral>0).astype(int),iz[inside],ix[inside]]
    return gap


def smooth(a,b,x):
    t = np.clip((x-a)/(b-a),0.,1.)
    return t*t*(3.-2.*t)


def displace(points,weight,groups,cling,length):
    x,y,z = points.T
    nape = 1.-smooth(-8.,2.,x)
    phase = np.sin(.73*x+.84*y+.27*z)
    rim = np.column_stack((x,y,np.full_like(z,.001)))
    rim /= np.linalg.norm(rim,axis=1)[:,None]
    follow = groups[(y>0).astype(int)+1]
    follow += nape[:,None]*(groups[0]-follow)
    move = follow*(1.08+.092*phase)[:,None]
    outward = (.24+.21*phase)*(1.-cling)-.71*cling-.83*np.minimum(0.,(move*rim).sum(axis=1))
    move += rim*outward[:,None]
    move[:,2] -= (length+cling*.87)*(1.-.85*nape)
    result = points+weight[:,None]*move
    flare = smooth(.005,.135,weight)*(1.-smooth(.50,.86,weight))*smooth(7.4,9.8,abs(y))*smooth(.5,4.,z)*smooth(-5.,3.,x)
    result[:,1] -= np.sign(y)*flare*.52*(.84+.16*cling)
    return result


def correct(points,weight,shifted):
    """Lateral lower-face profile in cm after the wind and rain response."""
    x,y,z = shifted.T
    side = np.sign(points[:,1])
    base = np.minimum(6.6+.17*z, np.minimum(6.0+.455*(z+3.),5.34+.785*(z+4.)))
    cheek = base-.085*np.maximum(0.,x-4.55)**2
    clearance = .60*(cheek+.055-y*side)+.42
    # Smooth the last millimetre before first contact.
    taper = np.clip((clearance+.10)*5.,0.,1.)
    lift = np.maximum(clearance-.10,0.)+.10*taper*taper
    edge = (smooth(.005,.10,weight)*smooth(1.6,3.4,points[:,0])*
            smooth(3.5,4.65,np.abs(points[:,1]))*(1.-smooth(2.5,4.,points[:,2])))
    fixed = shifted.copy()
    fixed[:,1] += side*edge*np.minimum(1.72,lift)
    return fixed


class Probe:
    def __init__(self,lark=False,finch=False):
        skin,self.p,self.w,self.cards = load_mesh(lark,finch)
        self.table = skin_sides(skin)
        if lark:
            assert len(self.p)==5540 and len(self.cards)==6252
        else:
            assert len(self.p)==5182 and len(self.cards)==5949
        self.count = 0
        self.low = np.full(4,np.inf)
        self.inside = np.zeros(4,dtype=int)
        self.lift = 0.
        self.minimum_ratio = np.inf
        self.maximum_ratio = 0.
        self.reversed = 0
        self.folded = 0
        owner = {}
        pairs = []
        for i,(a,b,c) in enumerate(self.cards):
            for edge in ((a,b),(b,c),(c,a)):
                key = tuple(sorted(edge))
                if key in owner:
                    pairs.append((owner[key],i))
                else:
                    owner[key] = i
        self.left,self.right = np.asarray(pairs).T
        self.area = np.inf

    def alignment(self,n):
        length = np.linalg.norm(n,axis=1)
        assert length.min()>1.e-10
        unit = n/length[:,None]
        return (unit[self.left]*unit[self.right]).sum(axis=1),length

    def shape(self,verts):
        corners = verts[self.cards]
        edges = corners[:,[1,2,0]]-corners
        return np.linalg.norm(edges,axis=2),np.cross(edges[:,0],edges[:,1])

    def pair(self,groups,cling,length):
        before = displace(self.p,self.w,groups,cling,length)
        self.check(before)

    def check(self,before):
        after = correct(self.p,self.w,before)
        lift = (after[:,1]-before[:,1])*np.sign(before[:,1])
        assert np.isfinite(after).all() and lift.min()>=-1.e-9 and lift.max()<=1.720001
        assert np.array_equal(before[:,(0,2)],after[:,(0,2)])
        self.lift = max(self.lift,float(lift.max()))
        # Compare each displaced triangle with the same pose before the
        # jaw response. A sign change flags an excessive change of facing.
        lengths,normals = self.shape(before)
        grown,shifted = self.shape(after)
        valid = lengths>.05
        ratios = grown[valid]/lengths[valid]
        self.minimum_ratio = min(self.minimum_ratio,float(ratios.min()))
        self.maximum_ratio = max(self.maximum_ratio,float(ratios.max()))
        old_angle,area = self.alignment(normals)
        new_angle,changed = self.alignment(shifted)
        self.area = min(self.area,float(np.min(changed/area)))
        self.folded += int(np.count_nonzero((old_angle>np.cos(np.pi/6))&(new_angle<=0.)))
        self.reversed += int(np.count_nonzero((normals*shifted).sum(axis=1)<=0.))
        for i,verts in enumerate((before,after)):
            sample = np.concatenate((verts,verts[self.cards].mean(axis=1)))
            d = gaps(self.table,sample)
            for j,part in enumerate((d[:len(verts)],d[len(verts):])):
                slot = i*2+j
                self.low[slot] = min(self.low[slot],float(np.min(part)))
                self.inside[slot] += int(np.count_nonzero(part<-.1))
        self.count += 1

    def summary(self):
        print("Wren poses",self.count,"per pose",len(self.p),"vertices and",len(self.cards),"centroids")
        print("Minimum lateral gaps in cm before and after, vertex then centroid",self.low.round(4))
        print("Total samples more than 1 mm inside the lateral envelope",self.inside)
        print("Largest outward correction in cm",round(self.lift,4))
        print("Edge length ratio range",round(self.minimum_ratio,4),round(self.maximum_ratio,4),
              "triangles turned 90 degrees or more",self.reversed)
        print("Min triangle area ratio",round(self.area,4),"new adjacent folds",self.folded)
        assert self.folded==0 and self.area>.20
        assert self.reversed==0 and self.minimum_ratio>.25 and self.maximum_ratio<1.25
        assert self.count>0 and np.isfinite(self.low).all() and self.low[2:].min()>=0.


def stress():
    # All anchors at the 2.5 cm safety limit. Includes deliberately
    # extreme cases beyond the steady wind target of saturated hair.
    probe = Probe()
    vectors = [np.zeros((3,3))]
    for h in np.deg2rad((-35.,0.,35.,65.)):
        for a in np.arange(16)*np.pi/8:
            axis = [np.cos(a)*np.cos(h),np.sin(a)*np.cos(h),np.sin(h)]
            together = np.tile(axis,(3,1))*2.5
            vectors.append(together)
            # Turn in either direction. Drive temples on opposing arcs,
            # with a perpendicular response at the back of the neck.
            across = np.array([-axis[1],axis[0],axis[2]])
            vectors.append(np.array([across,axis,-np.array(axis)])*2.5)
    for length in (-1.,.45,2.):
        for cling in (0.,.76,1.):
            for v in vectors:
                probe.pair(v,cling,length)
    probe.summary()
    assert probe.inside[0]>0 and probe.inside[1]>0
    print("PASS source mesh stress sweep")


def recorded(path,enabled):
    from EmbodimentTurn import read
    flags,frames,pose,tips = read(path,True)
    if ("-explorerfullhair" in flags or not {"-tiltreel","-explorerchestnut","-explorerwren"}<=flags or
            ("-explorerdrapehair" in flags)!=enabled):
        raise ValueError("Use matched TiltReel takes with the Wren head and Chestnut surface")
    lines = path.read_text(encoding="utf-8-sig",errors="replace")
    data = re.findall(r"EMBODY_TILT i=(\d+) gravity=(\S+) contact=(\d+) up=(\S+)",lines)
    assert len(data)==len(frames)==312
    assert all(int(row[0])==i and int(row[2])==int(enabled) and float(row[1])==(.86 if enabled else 0.)
               for i,row in enumerate(data))
    up = np.array([list(map(float,row[3].split(","))) for row in data])
    assert np.allclose(np.linalg.norm(up,axis=1),1.,rtol=0.,atol=.0001)
    yaw,pitch = np.radians(pose[:,:2]).T
    forward = np.stack((np.cos(yaw)*np.cos(pitch),np.sin(yaw)*np.cos(pitch),np.sin(pitch)),axis=1)
    assert np.max(np.abs((forward*up).sum(axis=1)))<.005
    basis = np.stack((forward,np.cross(up,forward),up),axis=1)
    return flags-{"-explorerdrapehair"},frames,pose,basis,tips


def compare(before,after):
    a,ids,angles,basis,base = recorded(before,False)
    b,other,moved,axes,tips = recorded(after,True)
    if a!=b or set(ids)&set(other) or not np.allclose(angles,moved,rtol=0.,atol=[.02,.02,.001]):
        raise ValueError("Pose, settings, frames or rain mismatch")
    assert np.allclose(basis,axes,rtol=0.,atol=.001)
    assert np.median(angles[40:65,1])-np.median(angles[155:177,1])>25.
    # Material vector inputs arrive in world cm in left, right, nape order.
    local = np.einsum("nij,nkj->nki",axes,tips[:,[2,0,1]])
    down = -axes[:,0,2]
    change = np.einsum("nj,nkj->nk",axes[:,0],tips-base)
    for name,span in (("up in sun",slice(43,65)),("down in rain",slice(158,177))):
        result = np.median(change[span]*np.sign(down[span,None]),axis=0)
        print(name,"left/right/nape added movement toward gravity in cm",result.round(4))
        assert min(result[:2])>.07 and result[2]>0.
    study = Probe()
    for vectors,wet in zip(local,moved[:,2]):
        study.pair(vectors,wet*.76,.45)
    study.summary()
    print("PASS matched tilt poses and spring motion, estimated clearance from recorded anchors")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--takes",type=Path,nargs=2,metavar=("CONTROL","TRIAL"))
    args = parser.parse_args()
    if args.takes:
        compare(*args.takes)
    else:
        stress()
