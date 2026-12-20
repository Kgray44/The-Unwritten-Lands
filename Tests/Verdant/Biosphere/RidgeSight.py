"""Transfer diagnostics on fixed adult grants. No generation, no camera feedback.

Compare both Ridge cohorts on the same 4 m terrain, using the original
Wildwood walk as a separate reference. The old Ridge V15 and Dense134
points are probes only. Test walking fitness separately with ForestPassage.
"""
import csv
from pathlib import Path
import sys
import NurseEyes as V
import ForestPassage as P

E, Zenith, np = V.E, V.Zenith, V.np


def sites(old,land,route):
    # Exclude the biased new thicket and game-camera samples. These sites
    # are defined by old data before either candidate is read.
    for i,x in enumerate(range(0,69,4)):
        yield "trail","",i,np.array([x,0.,E.ground(land,x,0.)])
    for label,name,i,eye in V.stations("Ridge",old,land,route):
        yield label,name,i,eye
    for i,row in enumerate(V.read(Path(old)/"RidgeMixedHoldout.csv")):
        if row["Stratum"]=="dense":
            yield "dense","",i,np.array([float(row[k]) for k in ("X","Y","GroundZ")])


def cast(stand,land,eye,alpha):
    pitch=(np.arange(E.N)-(E.N-1)*.5)*E.Pitch
    xx,yy=np.meshgrid(pitch+eye[0],pitch+eye[1])
    origin=E.ground(land,xx.ravel(),yy.ravel())-eye[2]
    bands=np.zeros((5,E.N*E.N),dtype=bool)
    lens=Zenith.Zenith(eye,land)
    V.tree_bands(stand,eye,alpha,bands,origin,lens)
    _,tree=stand.cast(eye,alpha,None,True)
    terrain=E.screen(land,eye)
    first=(tree<terrain)&(tree<=20.)
    ground=(terrain<=20.)&~first
    # All parent groups with an envelope inside the 20 m test. This
    # charge includes whole meshes and has no culling or screen LOD.
    tris=sum(len(E.geometry(*E.model_key(stand.rows[j],True))[0])
             for j in np.flatnonzero(stand.d2(*eye[:2])<26.**2)
             if np.linalg.norm(stand.pos[j,:2]-eye[:2])<=20.+float(stand.rows[j]["Crown"]))
    return bands.mean(axis=1),lens.report(),tree,first,ground,tris


def main(arbor,old,route,control,trial):
    sys.path[:0]=[str(Path(arbor)/leaf) for leaf in
                  ("Tools/Verdant/Arbor","Tools","Tests/Verdant/Arbor")]
    import Branchlets
    alpha=np.frombuffer(Branchlets.build(),np.uint8).reshape(1024,1024,4)[:,:,3].astype(float)/255.
    E.validate(alpha)
    Zenith.validate()
    assert E.Angles==360 and list(E.Heights)==[.90,1.25,1.58,1.90]
    sets=[]
    for world in ["Wildwood","Ridge"]:
        prefix=str(Path(control)/(world+"Mixed"))
        stand=E.Stand(prefix)
        P.check_parents(stand.rows,world)
        sets.append((world,stand,np.fromfile(prefix+"Cm.bin","<i4").reshape(257,257)))
    # The separate edition shares its terrain with Ridge, not its trees.
    assert Path(trial).stem=="RidgeLineage"
    fresh=E.Stand(str(Path(trial).with_suffix("")))
    P.check_parents(fresh.rows,"Lineage")
    assert all(int(r["Id"])>>32==204 for r in fresh.rows)
    assert not ({(float(r["X"]),float(r["Y"])) for r in fresh.rows}
                &{(float(r["X"]),float(r["Y"])) for r in sets[1][1].rows})
    sets.append(("Lineage",fresh,sets[1][2]))
    points=list(sites(old,sets[1][2],route))
    assert sum(label=="dense" for label,_,_,_ in points)==32
    assert {label for label,_,_,_ in points}=={"v15_0","v15_1","dense","trail"}
    with open("RidgeSight.csv","x",newline="") as f:
        out=csv.writer(f)
        out.writerow("Stage,Station,Index,Arm,X,Y,Z,Height,Low,Young,Mid,High,Top,Sky,FoliageUp,GroundUp,"
                     "FirstTree,First5to20,FirstTerrain,Open,MatchWildwood,MatchWildwoodRange,MedianCensored21,L1".split(","))
        for label,name,i,point in points:
            reference=None
            for arm,stand,land in sets:
                if arm=="Wildwood" and label!="trail":
                    continue
                eye=point.copy()
                eye[2]=E.ground(land,*point[:2])
                if arm!="Wildwood":
                    assert abs(eye[2]-point[2])<1.e-6
                bands,sky,tree,hit,earth,tris=cast(stand,land,eye,alpha)
                distant=hit&(tree>=5.)
                if arm=="Wildwood":
                    reference=(hit,tree)
                for k,height in enumerate(E.Heights):
                    matches=["",""]
                    if reference:
                        both=hit[k]&reference[0][k]
                        union=hit[k]|reference[0][k]
                        if union.any():
                            # No artificial credit for shared empty sky.
                            close=np.abs(tree[k,both]-reference[1][k,both])<=1.
                            matches=[both.sum()/union.sum(),close.sum()/union.sum()]
                    out.writerow([label,name,i,arm,*eye,height,*bands,*sky,hit[k].mean(),
                                  distant[k].mean(),earth[k].mean(),(~(hit[k]|earth[k])).mean(),*matches,
                                  np.median(np.where(hit[k],tree[k],21.)),tris])


if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("assertions required")
    main(*sys.argv[1:])
