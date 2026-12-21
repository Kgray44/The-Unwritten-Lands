"""Separate gained, lost and persistent wide openings on strict pairs of zenith masks."""
import math

import numpy as np

import CanopyDepth as cd


def interiors(hit,radius):
    """Full clear squares, even at cap edges. Reject clipped squares at image edges."""
    if hit.dtype!=bool or hit.ndim!=2 or radius<1 or 2*radius>=min(hit.shape):
        raise ValueError("invalid square or mask")
    integral=np.pad(hit.cumsum(0,dtype=np.int32).cumsum(1,dtype=np.int32),((1,0),(1,0)))
    k=2*radius+1
    return np.pad((integral[k:,k:]-integral[:-k,k:]-integral[k:,:-k]+integral[:-k,:-k])==0,radius)


def directions(stamp):
    if stamp["sight"]!="0":
        raise ValueError("unregistered cap")
    c,u,v=cd.project(stamp)
    x=(np.arange(cd.W)+.5)/800-1
    y=1-(np.arange(cd.H)+.5)/450
    def plane(k):
        return c[k]+x[None,:]*u[k]+y[:,None]*v[k]
    dz=plane(2)
    norm=dz**2+plane(0)**2+plane(1)**2
    yy,xx=np.nonzero(dz/np.sqrt(norm)>=math.cos(math.radians(25)))
    w=norm[yy,xx]**-1.5
    w*=100/w.sum()
    return yy,xx,w


def largest_opening(weights):
    """Angular area of the largest 4-connected sky region inside the cone.

    Positive pixels carry percent of the entire cone. Clipping before joining
    prevents gaps from merging via sky outside the measurement. A corner
    contact alone cannot join two openings.
    """
    parent=[]
    mass=[]
    def find(k):
        while parent[k]!=k:
            parent[k]=parent[parent[k]]
            k=parent[k]
        return k

    previous=[]
    for row in weights:
        if not np.any(row):
            previous=[]
            continue
        runs=np.flatnonzero(np.diff(row>0,prepend=False,append=False)).reshape(-1,2)
        active=[]
        start=0
        for left,right in runs:
            node=len(parent)
            parent.append(node)
            mass.append(float(row[left:right].sum()))
            while start<len(previous) and previous[start][1]<=left:
                start+=1
            j=start
            while j<len(previous) and previous[j][0]<right:
                root=find(previous[j][2])
                if root!=node:
                    mass[node]+=mass[root]
                    parent[root]=node
                j+=1
            active.append((left,right,node))
        previous=active
    return round(max(mass,default=0.),6)


def changes(stamp,a,b):
    yy,xx,w=directions(stamp)
    def score(mask):
        return int(mask.sum()),round(float(w[mask].sum()),6)
    old,new=a[yy,xx],b[yy,xx]
    result=dict(closed=score(~old&new),opened=score(old&~new),stillOpen=score(~old&~new))
    cap=np.zeros_like(a,dtype=float)
    cap[yy,xx]=w
    result["largestSkyPct"]=[largest_opening(np.where(hit,0.,cap)) for hit in (a,b)]
    for radius in (8,32):
        first=interiors(a,radius)[yy,xx]
        last=interiors(b,radius)[yy,xx]
        keep=first&last
        result[str(2*radius+1)]=dict(first=score(first),last=score(last),
                                     hitByTrial=score(first&new),persistent=score(keep))
    return result


def review(pairs,wind=False):
    if len(pairs)!=2:
        raise ValueError("expected two visible and hidden pairs")
    for row in cd.review(pairs,wind=wind):
        if row["mode"]!="zenith25":
            yield row
            continue
        f=row["f"]
        if "rejected" in row:
            # Debug rejected background only. No gap or tree statistics.
            if "hidden background" in row["rejected"]:
                stamp,first=pairs[0][1][f]
                diff=first!=pairs[1][1][f][1]
                row["hiddenFlips"]=int(diff.sum())
                if set(row["rejected"])<=set(("hidden background","gust")):
                    yy,xx,_=directions(stamp)
                    row["inCap"]=int(diff[yy,xx].sum())
            yield row
            continue
        stamp,old=pairs[0][0][f]
        new=pairs[1][0][f][1]
        delta=changes(stamp,old,new)
        net=100*(row["trial"]["main"]["adult"]-row["stock"]["main"]["adult"])
        if abs(net-delta["closed"][1]+delta["opened"][1])>.000002:
            raise ValueError("adult closure and sky changes disagree")
        yield dict(row,net=round(float(net),6),**delta)
