"""Measure swimming clearance from skinned positions on the pinned beaver.

Centimetres in UE axes, +Y forward. A waterline is a candidate, not an
observed surface. The leading muzzle cap is a proxy for keeping the nose
dry. No classification of hidden nostrils or continuous collision.
"""
from pathlib import Path
import runpy
import numpy as np


def stroke(variant=None,offset=0.,*,fitted=False):
    paddle=runpy.run_path(str(Path(__file__).with_name('BeaverPaddle.py')))
    rig=paddle['rig']
    if fitted:
        import BeaverCoat
        from BeaverReach import read,coat
        doc,buf=read(BeaverCoat.correct(),coat)
    else:
        doc,buf=rig['source'](Path('Local/Fauna')/rig['file'])
    nodes=doc['nodes']
    parent={c:i for i,node in enumerate(nodes) for c in node.get('children',[])}
    index={node['name']:i for i,node in enumerate(nodes)}
    skin=doc['skins'][0]
    names=[nodes[i]['name'] for i in skin['joints']]
    a=doc['accessors']
    views=doc['bufferViews']
    layout=np.dtype([('position','<3f'),('other','V20'),('joint','4u1'),('weight','<4f')])
    v=np.frombuffer(buf,layout,a[0]['count'],views[3]['byteOffset'])
    assert layout.itemsize==52 and len(v)==235438 and len(names)==44
    inv=np.frombuffer(buf,'<f4',44*16,views[a[skin['inverseBindMatrices']]['bufferView']]['byteOffset'])
    inv=inv.reshape(-1,4,4).transpose(0,2,1).astype('d')
    ids=v['joint']
    w=v['weight'].astype('d')
    sums=w.sum(axis=1)
    assert np.isfinite(sums).all() and np.max(np.abs(sums-1))<.001 and w.min()>=0 and ids.max()<44
    w/=sums[:,None]
    points=np.column_stack((v['position'],np.ones(len(v))))
    # Group a vertex's weighted homogeneous bind coordinates by bone. Each
    # bone contributes to a given row at most once.
    groups=[]
    for j in range(44):
        rows,slots=np.nonzero((ids==j)&(w>0))
        assert not (np.diff(rows)==0).any()
        groups.append((rows, (points[rows]@inv[j].T)*w[rows,slots,None]))

    def deform(pose):
        mats=rig['mats'](nodes,parent,{(index[k],'rotation'):q for k,q in pose.items()})
        out=np.zeros((len(v),3))
        for name,(rows,local) in zip(names,groups):
            out[rows]+=local@np.asarray(mats[name]).T
        return out[:,[0,2,1]]*100

    neutral=deform({})
    assert np.abs(neutral-100*points[:,[0,2,1]]).max()<.001
    # Same source vertices in every phase. Never re-select the highest
    # vertex to obtain a more generous breathing margin.
    muzzle=neutral[:,1] >= neutral[:,1].max()-1.
    assert muzzle.sum()>10
    primary=ids[np.arange(len(ids)),w.argmax(axis=1)]
    tail=np.isin(primary,[names.index(k) for k in rig['paddle']])
    rear=np.isin(primary,[j for j,n in enumerate(names) if n.startswith(('rearFoot','rearToe'))])
    for i in range(96):
        t=paddle['PERIOD']*(i+offset)/96
        angles=paddle['channels'](t,.125)
        if variant:
            variant(angles,2*np.pi*(.125+t/paddle['PERIOD']),paddle['orient'])
        yield deform(angles),muzzle,tail,rear


def inspect():
    # Candidate pitch relative to the local water plane. Leave at least
    # 2 cm of air and 2 cm above the rear feet and outer paddle.
    rows=[]
    for p,m,t,r in stroke():
        tail=t & (p[:,1]<-35.)
        for a in (0,3,6,9):
            angle=np.deg2rad(a)
            c,s=np.cos(angle),np.sin(angle)
            z=p[:,2]*c+p[:,1]*s
            y=p[:,1]*c-p[:,2]*s
            rows.append([a,z[m].min(),z[r].max(),z[tail].max(),z.min(),z.max(),y.min(),y.max(),abs(p[:,0]).max()])
    data=np.array(rows)
    for a in (0,3,6,9):
        block=data[data[:,0]==a]
        assert len(block)==96 and np.all(np.isfinite(block))
        low,high=block.min(axis=0),block.max(axis=0)
        gap=low[1]-max(high[2:4])
        print(f'pitch {a} cap {low[1]:.3f} foot {high[2]:.3f} paddle {high[3]:.3f} gap {gap:.3f} cm')
        if a==0:
            assert gap<0
        if a==6:
            # Candidate waterline Z=37. A 1.5 cm local deviation still
            # leaves >2 cm of air at the cap and water over the rear feet.
            assert low[1]>40.5 and max(high[2:4])<33.5
            assert low[4]>.9 and high[5]<51.
            assert low[6]>-62. and high[7]<51. and high[8]<26.
            print(f'lower extent {37-low[4]:.3f} upper {high[5]-37:.3f} cm')


if __name__=='__main__':
    inspect()
