"""Fit already-resolved Cove poses to Arbor meshes. Never proposes or moves a tree."""
from collections import Counter
from pathlib import Path
import math
import struct
import subprocess
import sys
import numpy as np

from CheckValley import measure,ROOT,StandTable
from CheckCove import cove
from CrownProbe import levels,sample
from ShootProbe import project,screen_samples
import CoveVault
import GroveMaple

GROUND=[ROOT/"Saved/ArborSeats/Wider/CoveGround.exe"]
WINDOW=(0,0,1280,720)
# Island-local study eyes. No claim that a player can stand on these points.
VIEWS=[(0.,0.,180.,12.),(-17.,-15.,-147.,12.),(-48.,-20.,-130.,13.),(-48.,-20.,50.,13.)]


def read(path,west):
    lines=Path(path).read_text(encoding="utf-8-sig").splitlines()
    assert lines[0].split(",",1)[1]=="Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown"
    lines=[r for r in lines[1:] if r.startswith("13780f7c,")]
    ids=[int(line.split(",")[1],16) for line in lines]
    a=np.loadtxt(lines,delimiter=",",usecols=range(2,12))
    assert len(ids)==len(set(ids))==len(a) and np.isfinite(a).all()
    assert list(zip(a[:,0],ids))==sorted(zip(a[:,0],ids))
    assert Counter(a[:,0])==({101:5,202:5,301:2,302:5} if west else {101:8,201:2,202:8,301:3,302:7})
    # Replay the physical part of Biosphere PilotProof using the native
    # capsule definition. This verifies a request, not a spawned body.
    proof=14695981039346656037
    proxies=0
    for key,(code,i,j,x,y,z,yaw,scale,root,crown) in zip(ids,a,strict=True):
        assert int(i)==i and int(j)==j and key==(0x4253040000000000|((int(j)+32768)<<24)|((int(i)+32768)<<8))
        assert (-96.<=x<0. if west else 0.<=x<144.) and -48.<=y<48. and .90<=scale<=1.06
        assert 3.*i<=x<3.*(i+1) and 3.*j<=y<3.*(j+1)
        if code in (201,301):
            continue
        proxies+=1
        for word in (key,*struct.unpack("<7Q",struct.pack("<7d",x,y,z,yaw,scale,scale*.16,scale*4.67))):
            proof=((proof^word)*1099511628211)&0xffffffffffffffff
    assert (proxies,proof)==((15,0x74d7b3b70f98e90d) if west else (23,0x0f41108fc0a7ac08))
    print("west" if west else "opening",len(ids),"proxy requests",proxies,hex(proof))
    return set(ids),a


def camera(x,y,yaw,pitch):
    z=float(subprocess.check_output(GROUND,input=f"{x} {y}\n",text=True))
    return (x*100.,y*100.,100.*(z+1.65),yaw,pitch)


def rotated(yaw):
    a=math.radians(yaw)
    c,s=math.cos(a),math.sin(a)
    return np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])


def project_rows(rows,forms,eye,chain,crowns):
    # Same tier and depth approximations as the Windward cost replay.
    # Count all 17 for tier work. Screen occupancy is a pre-depth union
    # of these additions alone, excluding any occluding pre-existing forest.
    tiers=np.zeros(4,np.int64)
    triangles=0
    layers={}
    for code in sorted(forms):
        if code==201:continue
        group=rows[rows[:,0]==code]
        ms=forms[code]
        p=np.asarray(ms[0].points)
        origin=(p.min(axis=0)+p.max(axis=0))*.5
        radius=np.linalg.norm(p-origin,axis=1).max()*(group[:,7].max()+group[:,7].min())*.5
        bounds=radius*.72*(1280./720.)/math.tan(math.radians(41.5))/np.array(StandTable.RECIPES[code][0].SIZES[1:])
        pixels=np.zeros((720,1280),bool)
        for _,i,j,x,y,z,yaw,scale,root,crown in group:
            rot=rotated(yaw)*scale
            pivot=np.array([x,y,z])*100.
            d=np.linalg.norm(origin@rot+pivot-eye[:3])
            lod=int((bounds<d).sum())
            tiers[lod]+=1
            m=ms[lod]
            triangles+=len(m.faces)
            q=project(np.asarray(m.points)@rot+pivot,*eye)
            if q[:,2].max()<=1.:continue
            # Reject meshes wholly outside one side plane before testing
            # near clipping. Projected XY flips sign behind the camera.
            side=(q[:,:2]-[640.,360.])*q[:,2,None]
            extent=q[:,2,None]*[640.,360.]
            if (side>extent).all(axis=0).any() or (side< -extent).all(axis=0).any():continue
            assert q[:,2].min()>1., "choose a study eye clear of the near plane"
            wood,card,st,major,minor,deriv=screen_samples(m,q,WINDOW)
            if code<200:
                alpha=sample(chain,st,np.log2(np.maximum(major/8.,minor)))
                keep=cove(alpha,st,deriv) if crowns else alpha>=.48
            else:
                # Use the coarse shader limit for broadleaf cards. Real
                # maple lobes, birch serrations and temporal AA are omitted.
                keep=abs(np.mod(2*st[:,0],1.)-.5)<=(.42 if code>=300 else .44)
            pixels.flat[wood]=1
            pixels.flat[card[keep]]=1
        layers[code]=pixels
    visible=np.logical_or.reduce(list(layers.values()))
    print("Cove" if crowns else "original",tiers.tolist(),triangles,"triangles, union pixels",visible.sum(),
          {code:int(layer.sum()) for code,layer in layers.items()})


def shaft_gap(both,first,forms):
    # Crown disks may overlap by design. For each added pair test an
    # independent separating plane against the other's actual scaled proxy.
    # Use every face within vertical reach, padded in both local wind axes.
    worst=math.inf
    for i,t in enumerate(both):
        for j,u in enumerate(both):
            if i==j or max(i,j)<first or u[0] in (201,301):continue
            if np.linalg.norm(t[3:5]-u[3:5])>t[9]+u[9]:continue
            center=u[3:5]+(np.array([.04,-.02,0.])@rotated(u[6]))[:2]*u[7]
            axis=center-t[3:5]
            local=rotated(t[6])[:2,:2]@(axis/np.linalg.norm(axis))
            height=(u[5]+(1.99+4.67*.5)*u[7]-t[5])*100./t[7]
            for m in forms[int(t[0])]:
                x,f=np.asarray(m.points),np.asarray(m.faces)
                low=f[x[f,2].min(axis=1)<=height+8.]
                if not len(low):continue
                extent=(x[np.unique(low),:2]@local).max()+35.*np.abs(local).sum()
                worst=min(worst,np.linalg.norm(axis)-extent*t[7]*.01-.16*u[7])
    assert math.isfinite(worst) and worst>0.
    print("minimum separating margin to another pilot capsule m",round(worst,4))


def main(opening,extension):
    base_keys,base=read(opening,False)
    keys,west=read(extension,True)
    assert not keys&base_keys
    measure(west,GROUND)
    both=np.vstack((base,west))
    delta=both[:,None,3:5]-both[None,:,3:5]
    d=np.linalg.norm(delta,axis=2)
    pairs=np.tril_indices(len(both),-1)
    ext=pairs[0]>=len(base)
    for kind,index in (("root",8),("wind envelope",9)):
        gaps=(d-both[:,None,index]-both[None,:,index])[pairs][ext]
        print(kind,"extension pairs min gap m",round(gaps.min(),4),"overlaps",int((gaps<0).sum()))
        if index==8: assert gaps.min()>0.
    forms={}
    totals=np.zeros((2,4),np.int64)
    for code in sorted(set(map(int,both[:,0]))):
        recipe,name=StandTable.RECIPES[code]
        ms=[recipe.model(name,lod) for lod in range(4)]
        forms[code]=ms
        counts=np.array([len(m.faces) for m in ms])
        xyz=np.vstack([m.points for m in ms])
        r=np.linalg.norm(xyz[:,:2],axis=1).max()+math.hypot(*recipe.PADDING[:2])
        for n,rows in enumerate((base,west)):
            group=rows[rows[:,0]==code]
            totals[n]+=len(group)*counts
            assert (r*.01*group[:,7]<=group[:,9]).all()
            if n and len(group):
                heights=xyz[:,2].max()*.01*group[:,7]
                print(code,name,"west",len(group),"height m",np.round([heights.min(),heights.max()],2),
                      "yaw degrees",np.round(group[:,6],1),"triangles",(counts*len(group)).tolist())
        if code==202:
            for k,m in enumerate(ms):
                c=CoveVault.model("Vault",k)
                assert len(c.faces)==len(m.faces)
                stem=GroveMaple.Mesh()
                h=GroveMaple.HABITS["Vault"]
                GroveMaple.shaft(stem,h,list(GroveMaple.branches(h)),k)
                n=len(stem.points)
                assert c.points[:n]==m.points[:n]==stem.points
    print("opening",totals[0],"west",totals[1],"combined",totals.sum(axis=0))
    shaft_gap(both,len(base),forms)
    revised={**forms,202:[CoveVault.model("Vault",k) for k in range(4)]}
    shaft_gap(both,len(base),revised)
    chain=levels()
    for view in VIEWS:
        eye=camera(*view)
        print("study view cm",np.round(eye,2))
        for crowns in (False,True):
            project_rows(west,revised if crowns else forms,eye,chain,crowns)


if __name__=="__main__":
    if not __debug__ or len(sys.argv)!=3:
        raise SystemExit("Use CheckWest.py opening.csv West.csv with assertions enabled")
    main(*sys.argv[1:])
