"""Isolated swim skin correction on the digest-pinned beaver. No source writes."""
import hashlib
from pathlib import Path

import numpy as np
import BeaverReach as source


def correct():
    raw=source.assemble(Path('Local/Fauna')/source.rig['file'])
    doc,buf=source.read(raw)
    start=len(raw)-len(buf)+doc['bufferViews'][3]['byteOffset']
    data=bytearray(raw)
    layout=np.dtype([('position','<3f'),('surface','V20'),('joint','4u1'),('weight','<4f')])
    v=np.frombuffer(data,layout,235438,start)
    xyz=v['position'].astype(float)*100
    x,z,y=xyz.T
    x=np.abs(x)
    ids=v['joint']
    w=v['weight'].astype(float)
    def fade(a,b,t):
        u=np.clip((t-a)/(b-a),0,1)
        return u*u*(3-2*u)
    # Keep the paws. Fade each limb away from the midline, belly
    # and upper rib cage. Return its influence to its own parent.
    rear=fade(1.,9.5,x)*fade(18.,1.,y)*fade(36.,14.,z)
    front=fade(1.,8.,x)*fade(15.,29.,y)*fade(43.,34.,y)*fade(31.,12.,z)
    legs=np.where((ids>=2)&(ids<=13),rear[:,None],
                  np.where((ids>=17)&(ids<=26),front[:,None],1.))
    keep=np.maximum(legs,fade(13.,6.,z)[:,None])
    changed=np.flatnonzero(((1-keep)*w).sum(axis=1)>1.e-5)
    # Coalesce repeated torso indices before reducing to four slots.
    scores=np.zeros((len(changed),44))
    col=ids[changed]
    rows=np.arange(len(changed))[:,None]
    np.add.at(scores,(rows,col),(w*keep)[changed])
    np.add.at(scores,(rows,np.where(col<14,1,16)),(w*(1-keep))[changed])
    order=np.argsort(-scores,axis=1,kind='stable')[:,:4]
    picked=scores[rows,order]
    ids[changed]=order
    v['weight'][changed]=picked/picked.sum(axis=1)[:,None]
    assert np.max(abs(v['weight'].sum(axis=1)-1))<.001
    assert z[changed].min()>=6 and len(changed)<len(v)
    assert data[:start]==raw[:start] and data[start+v.nbytes:]==raw[start+v.nbytes:]
    assert np.array_equal(np.frombuffer(raw,layout,len(v),start)['position'],v['position'])
    print('changed',len(changed),'original vertices',len(v),'digest',hashlib.sha256(data).hexdigest())
    return bytes(data)


if __name__=='__main__':
    correct()
