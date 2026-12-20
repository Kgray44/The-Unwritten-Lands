"""Compare the full swimming stroke to a shorter hind sweep in shallow water."""
from BeaverWater import stroke
import numpy as np


def reduce_sweep(amplitude):
    def change(pose,wave,orient):
        for side,sign in [('L',1.),('R',-1.)]:
            pose['rearLeg.'+side+'_01']=orient(
                1.12+amplitude*.43*sign*np.sin(wave),-sign*(.15+.095*sign*np.cos(wave)))
    return change


def inspect(amplitude,offset,*,fitted=False):
    rows=[]
    theta=np.deg2rad(6.)
    for p,m,t,r in stroke(reduce_sweep(amplitude),offset,fitted=fitted):
        z=p[:,2]*np.cos(theta)+p[:,1]*np.sin(theta)
        y=p[:,1]*np.cos(theta)-p[:,2]*np.sin(theta)
        rows.append([z[m].min(),z[r].max(),z[t & (p[:,1]<-35.)].max(),z.min(),z.max(),
                     y.min(),y.max(),abs(p[:,0]).max(),y[r & (p[:,0]>0)].min()])
    data=np.array(rows)
    low,high=data.min(axis=0),data.max(axis=0)
    assert len(data)==96 and np.all(np.isfinite(data))
    waterline=37. if amplitude==1. else 34.
    margin=waterline-low[3]
    reach=np.ptp(data[:,8])
    assert low[0]>waterline+3.5 and max(high[1:3])<waterline-3.5
    assert low[5]>-62. and high[6]<51. and high[7]<26.
    if amplitude==1.:
        assert margin>36. and reach>13.
    else:
        assert margin<31. and reach>9.7
    print(f'sweep={amplitude} offset={offset} below_cm={margin:.4f} '
          f'above_cm={high[4]-waterline:.4f} rear_travel_cm={reach:.4f}')
    return margin


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser()
    parser.add_argument('--coat',action='store_true')
    args=parser.parse_args()
    for a in (1.,.7):
        first=inspect(a,0.,fitted=args.coat)
        half=inspect(a,.5,fitted=args.coat)
        assert abs(first-half)<.1
