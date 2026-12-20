"""Replay a swimming stroke through one measured, inclined channel section.

This bounds each projected vertex against the four corners of its cell.
Valid for convex height interpolation on these samples, not hidden terrain
between probes. Real anatomy, buoyancy and collision need separate checks.
"""
from pathlib import Path
import sys
import numpy as np
from BeaverPassage import verify
from BeaverWater import stroke
from BeaverShoal import reduce_sweep


def lane(path):
    text=Path(path).read_text(errors='replace')
    assert 'Engine exit requested' in text and '-BeaverPassage' in text and 'Fatal error' not in text
    rows,f,r=verify(text,sampled=True)
    front,side=np.asarray(f),np.asarray(r)
    up=np.cross(front,side)
    # Account for horizontal displacement along the tilted normal.
    drift=np.linalg.solve(np.column_stack((front[:2],side[:2])),up[:2])
    values=np.empty((17,5,2))
    for (i,j),(point,_,water,bed) in rows.items():
        values[i+8,j+2]=(np.array([water,bed])-point[2])*up[2]*100
    low=np.minimum(values[:-1],values[1:])
    high=np.maximum(values[:-1],values[1:])
    return drift,np.minimum(low[:,:-1],low[:,1:]),np.maximum(high[:,:-1],high[:,1:])


def travel(path,amplitude):
    drift,lo,hi=lane(path)
    angle=np.deg2rad(6.)
    c,s=np.cos(angle),np.sin(angle)
    depth=34. if amplitude==.7 else 37.
    margins=[]
    for phase,(points,muzzle,paddle,foot) in enumerate(stroke(reduce_sweep(amplitude),fitted=True)):
        x,y,z=points.T
        height=c*z+s*y-depth
        ahead=c*y-s*z+height*drift[0]
        tail=paddle & (y < -35.)
        # Paired sign controls cover either source convention across the flow.
        for sign in (-1,1):
            col=np.floor((sign*x+height*drift[1])/17.5+2).astype(int)
            assert col.min()>=0 and col.max()<4
            for cycle in range(2):
                distance=(phase/96+cycle-1)*100
                row=np.floor((ahead+distance)/21.75+8).astype(int)
                assert row.min()>=0 and row.max()<16
                bed=(height-hi[row,col,1]).min()
                nose=(height[muzzle]-hi[row[muzzle],col[muzzle],0]).min()
                limb=(lo[row[foot],col[foot],0]-height[foot]).min()
                tip=(lo[row[tail],col[tail],0]-height[tail]).min()
                margins.append((bed,nose,limb,tip))
    assert len(margins)==384 and np.isfinite(margins).all()
    worst=np.min(margins,axis=0)
    print('amplitude',amplitude,'bed, muzzle, hind foot, paddle cm',worst.round(4))
    return worst


if __name__=='__main__':
    if not __debug__:
        raise SystemExit('Assertions required')
    logs=list(map(Path,sys.argv[1:]))
    control=lane(logs[0])
    for log in logs[1:]:
        for a,b in zip(control,lane(log)):
            np.testing.assert_allclose(a,b,rtol=0,atol=1.e-5)
    short=travel(logs[0],.7)
    full=travel(logs[0],1.)
    # Course 129 is a regression fixture only. Both lateral orientations and both
    # strokes must be measured, even if one fails the local depth screen.
    assert min(short)>0. and short[0]>full[0] and short[1]>full[1]
