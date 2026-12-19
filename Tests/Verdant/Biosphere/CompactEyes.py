"""V07 static sightlines on exact Survey133B preview and A39 companions.

Run beside the CompactStudy outputs with the Arbor 6092fe51 source tree.
No new proposals, UE, GPU or visibility changes. A sampled station is a
diagnostic eye, not a legal pawn start or a live camera clearance.
"""
from collections import defaultdict
import csv
import math
from pathlib import Path
import sys

import Enclosure as E

np = E.np


def interior(prefix,trees,leaders,youth,grid):
    """One dry, off-route observer per family where a clear station exists.

    Select independently of optical results. Keep 1.6 m from overstory
    centres, skip close saplings and leave recorded discs untouched.
    """
    families = defaultdict(list)
    for k,row in enumerate(youth.rows):
        families[int(row["Parent"])].append(k)
    obstacles = defaultdict(list)
    with open(prefix+"PreviewBounds.csv",newline="") as src:
        for row in csv.DictReader(src):
            x,y,r = map(float,(row["X"],row["Y"],row["RadiusM"]))
            assert r<=4.5
            obstacles[math.floor(x/6),math.floor(y/6)].append((x,y,r))
    def open_foot(x,y):
        i,j = math.floor(x/6),math.floor(y/6)
        return all(math.hypot(x-u,y-v)>r+.44 for p in range(i-1,i+2) for q in range(j-1,j+2)
                   for u,v,r in obstacles.get((p,q),()))
    for parent,group in sorted(families.items()):
        assert 2<=len(group)<=3
        center = youth.pos[group].mean(axis=0)
        bearing = E.scramble(parent ^ (parent>>32))%360
        for k in range(18):
            x,y = np.round(2.*(center[:2]+(6.6+.55*(k%3))*E.Axes[(bearing+137*k)%360]))*.5
            if max(abs(x),abs(y))>=450 or math.hypot(x,y)<100 or (-30<=x<=174 and abs(y)<=64):
                continue
            z = E.ground(grid,x,y)
            if not (5.<z<78. and open_foot(x,y)):
                continue
            ring = E.ground(grid,x+E.Axes[::45,0],y+E.Axes[::45,1])
            if np.max(np.abs(ring-z))>.33:
                continue
            d2 = trees.d2(x,y)
            if d2.min()<1.6**2 or np.count_nonzero((d2<=100)&trees.adult)<4:
                continue
            if float(trees.rows[np.argmin(d2)]["ChannelM"])<35.:
                continue
            if leaders.d2(x,y).min()<1.6**2 or youth.d2(x,y).min()<1.2**2:
                continue
            yaw = math.degrees(math.atan2(center[1]-y,center[0]-x))
            yield "family",np.array([x,y,z]),yaw,parent
            break


def measure(place,alpha,writer):
    prefix = place+"Mixed"
    land = np.fromfile(prefix+"Cm.bin","<i4").reshape(257,257)
    trees,leaders,youth = (E.Stand(prefix+suffix) for suffix in ("","Preview","Compact"))
    assert (len(leaders.rows),len(youth.rows))=={
        "Wildwood":(473,235),"Corrie":(378,186),"Ridge":(494,164)}[place]
    samples = [(kind,eye,0.,0) for kind,eye,_ in E.probes(trees,youth,land) if kind!="pocket"]
    assert len(samples)==48
    samples.extend(interior(prefix,trees,leaders,youth,land))
    for kind,eye,yaw,parent in samples:
        terrain = E.screen(land,eye)
        # Static level 1, accepted wind-at-rest stems. Trunk and leaf hits
        # use signed radial geometry and the current source alpha masks.
        _,adult = trees.cast(eye,alpha,None,True)
        _,mid = leaders.cast(eye,alpha,None,True)
        _,small = youth.cast(eye,alpha,None)
        base = np.minimum(adult,mid)
        after = np.minimum(base,small)
        blocked = (base<=20.) & (base<terrain)
        visible = (small<terrain) & (small<base)
        filled = (after<=20.) & (after<terrain) & ~blocked
        assert not (filled & ~visible).any()
        band = (small>=5.) & (small<=20.)
        sector = (np.abs((np.arange(E.Angles)-yaw+180)%360-180)<45.) if parent else np.ones(E.Angles,bool)
        n = int(np.sum(youth.d2(*eye[:2])<=400.))
        writer.writerow([place,kind,parent,*eye[:2],eye[2]+1.58,yaw,n,blocked.mean(),
                         (blocked|filled).mean(),(filled&band).mean(),(visible&band).mean(),
                         blocked[:,sector].mean(),(blocked|filled)[:,sector].mean(),
                         (filled&band)[:,sector].mean(),(visible&band)[:,sector].mean(),
                         np.count_nonzero((filled&band)[1,sector])])
    print(place,len(samples),"samples",flush=True)


def main(root):
    sys.path[:0] = [str(Path(root)/part) for part in
                    ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor")]
    import Branchlets
    alpha = np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    E.validate(alpha)
    for name,n in (("SpindleFir",3837),("Goldstem",2813)):
        assert len(E.geometry("Compact",name)[0])==n
    with open("CompactEyes.csv","x",newline="") as out:
        writer=csv.writer(out)
        writer.writerow("World,Site,Parent,X,Y,EyeZ,Yaw,Stems20,Before,After,New5to20,First5to20,"
                        "ViewBefore,ViewAfter,ViewNew5to20,ViewFirst5to20,CenterNewRays".split(","))
        for world in ("Wildwood","Corrie","Ridge"):
            measure(world,alpha,writer)
            out.flush()


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    main(sys.argv[1])
