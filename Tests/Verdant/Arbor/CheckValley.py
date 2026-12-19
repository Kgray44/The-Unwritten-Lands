"""Replay Biosphere's 204 T3 poses. Read-only geometry and support screen, no editor."""
from collections import Counter
from io import StringIO
import math
import subprocess
from pathlib import Path
import sys

import numpy as np
from CheckNeedle import ROOT
from CheckRoots import endpoints
import StandTable
import Birch

PROBE = ROOT/"Saved/ArborSeats/v8.exe"


def roots(code,recipe,name,ms):
    # D endpoints are verified by the C-to-D matched fixture. For the other
    # upright species read complete last rings of the actual generated tubes.
    if code<200:
        return endpoints(recipe.HABITS[name])[1]
    samples=[]
    for level,m in enumerate(ms[:3]):
        if recipe is Birch:
            root=Birch.Mesh()
            recipe.roots(root,recipe.HABITS[name],level)
            sides=(8,5,3)[level]
            layout=[(5,sides)]+([(3,4)] if level==0 else [])
            start=0
        else:
            root=m
            start=next(i for i,(u,v) in enumerate(m.uv) if u==2. and v==0.)
            if code==201:
                layout=[(4,(9,6,3)[level])]
            elif code in (202,203):
                layout=[(5,(10,6,4)[level])]+([(3,5),(3,5)] if level==0 else [])
            else:
                raise ValueError("unexpected maple")
        for rows,n in layout*7:
            end=start+rows*(n+1)
            assert root.uv[start]==(2.,0.) and root.uv[end-1][0]==3.
            ring=np.array(root.points[end-n-1:end-1])
            assert (ring[:,2]<0.).all()
            samples.extend(ring)
            start=end
        if recipe is Birch:
            assert start==len(root.points)
    return np.array(samples)


def main():
    if len(sys.argv)==3 and sys.argv[1]=="--pilot":
        manifest=Path(sys.argv[2]).read_text(encoding="utf-8-sig").splitlines()
        assert manifest[0]=="Terrain,Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown"
        for digest,n,physical in (("ed5ba057",25,20),("13780f7c",28,23)):
            family=[line for line in manifest[1:] if line.startswith(digest+",")]
            ids=[int(row.split(",")[1],16) for row in family]
            rows=np.loadtxt(family,delimiter=",",usecols=range(2,12))
            assert rows.shape==(n,10) and np.isfinite(rows).all() and len(set(ids))==n
            assert sorted(zip(rows[:,0],ids))==list(zip(rows[:,0],ids))
            assert np.count_nonzero(~np.isin(rows[:,0],[201,301]))==physical
            assert set(rows[:,0])=={101,201,202,301,302}
            print("after retained mask",digest,n,physical)
            measure(rows,[ROOT/"Saved/ArborSeats/pilot.exe",digest])
        return
    preview=np.loadtxt(StringIO(subprocess.check_output([PROBE],text=True)))
    assert preview.shape==(204,10)
    rows=preview
    if len(sys.argv)>1:
        manifest=Path(sys.argv[1]).read_text(encoding="utf-8-sig").splitlines()
        assert manifest[0]=="Id,Form,I,J,X,Y,Z,Yaw,Scale,Root,Crown"
        ids=[int(line.split(",")[0],16) for line in manifest[1:]]
        assert len(ids)==len(set(ids))==1252
        rows=np.loadtxt(manifest[1:],delimiter=",",usecols=range(1,11))
        assert rows.shape==(1252,10) and np.isfinite(rows).all()
        assert len({tuple(row[1:3]) for row in rows})==len(rows)
        assert set(map(tuple,preview))<=set(map(tuple,rows)), "preview poses changed"
        assert np.count_nonzero(~np.isin(rows[:,0],[201,301]))==1034
        assert np.all((rows[:,3:5]>=-512.) & (rows[:,3:5]<512.))
    assert set(rows[:,0])=={101,103,201,202,203,301,302}
    measure(rows,[PROBE,"--ground"])


def measure(rows,ground):
    poses=Counter(rows[:,0].astype(int))
    total=np.zeros(4,np.int64)
    corridor=[]
    groups48=set()
    checks=[]
    groups=[]
    for code,count in sorted(poses.items()):
        recipe,name=StandTable.RECIPES[code]
        ms=[recipe.model(name,l) for l in range(4)]
        total+=count*np.array([len(m.faces) for m in ms])
        tips=roots(code,recipe,name,ms)
        mask=rows[:,0]==code
        # Full vertices of any triangle that reaches the first 2.2 metres
        # under downward wind, including dead wood. Check at the local pivot
        # elevation. This is a conservative footprint, not a player trace.
        points_by_tier=[]
        for mesh in ms:
            p=np.array(mesh.points)
            f=np.array(mesh.faces)
            selected=f[p[f,2].min(axis=1)<=220./.90+8.]
            ids=np.unique(selected)
            movable=np.ones(len(ids),dtype=bool)
            if code in (202,203):
                # A2G has no trunk oscillation below its lock. Branch flex
                # still applies to attached limbs, even below the lock.
                movable=(p[ids,2]>recipe.lock(name))|(np.asarray(mesh.colors)[ids,3]>0.)
            points_by_tier.append(np.column_stack((p[ids],movable)))
        low=np.vstack(points_by_tier)
        for _,i,j,x,y,z,yaw,scale,root,crown in rows[mask]:
            groups48.add((int(x//48),int(y//48),code))
            a=math.radians(yaw)
            c,s=math.cos(a),math.sin(a)
            rotation=np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
            if x>=-crown and abs(y)<=crown+2.28:
                xy=low[:,:3]@rotation*(scale*.01)
                margin=.35*scale*(abs(c)+abs(s))
                gap=np.sign(y)*(y+xy[:,1])-2.28
                if (x+xy[:,0]).max()>=-margin and gap.min()<=margin:
                    refined=(gap-low[:,3]*margin).min()
                    print("low margin after lock",code,int(i),int(j),round(refined,5))
                    if refined<=0.:
                        corridor.append((code,int(i),int(j)))
            points=tips@rotation*(scale*.01)
            assert np.linalg.norm(points[:,:2],axis=1).max()<=root
            checks.extend(points+[x,y,z])
            groups.extend([code]*len(points))
    points=np.asarray(checks)
    data="".join(f"{x} {y}\n" for x,y in np.vstack([rows[:,3:5],points[:,:2]]))
    out=subprocess.check_output(ground,input=data,text=True)
    heights=np.fromstring(out,sep=" ")
    assert np.allclose(heights[:len(rows)],rows[:,5],rtol=0.,atol=.00001)
    heights=heights[len(rows):]
    assert len(heights)==len(points) and np.isfinite(heights).all()
    depths=100.*(heights-points[:,2])
    for code,count in sorted(poses.items()):
        d=depths[np.array(groups)==code]
        print(code,count,"trees",len(d),"tips","minimum burial cm",round(d.min(),3))
    print("terminal samples",len(depths),"exposed",int((depths<0.).sum()))
    print("forced triangles at each tier",total)
    print("48m patch/form groups",len(groups48),"low corridor candidates",corridor[:12],len(corridor))
    assert depths.min()>0. and not corridor


if __name__=="__main__":
    if not __debug__:
        raise ValueError("assertions required")
    main()
