"""Unlit dry-shore selection and physical variation on Storm 4a250c54.

Run CatchmentSurvey.cpp with VERDANT_STORM_SURVEY and the pinned headers.
The test omits the 26 m channel corridor, assumes full dry material gains,
sea level 0 and the 1.18 m minimum wash envelope. The transport survey
checks eligibility only. The material never receives the survey channels.
"""
from hashlib import sha256
import json
from pathlib import Path

import numpy as np

from CatchmentScale import Bake, field, ground, read, u
from Tools.Verdant.Aesthetica import Berm

DIGEST = "e7aa7c5836cbbfcc5ea5e2deb2456c2c7cede92d978213ee91f830975a8a691c"
A = np.array([[.8,.6],[-.6,.8]])
B = np.array([[8.,-15.],[15.,8.]])/17.


def weights(s,p,span=.016,line=1.18):
    h,_,_,rock,_,d,nz,sand,gb,woods,meadow,_ = s[:,:12].T
    x,y,z,w,_,_ = ground(p,np.full(len(p),span))[1]
    coast = 1.-u(1.38,3.86,h+1.75*(.65*x+.45*y+.28*z+.16*w))
    beach = coast*u(.07,.93,sand+.23*x+.17*z+.08*w)*u(.017,.063,gb)
    loose = np.maximum(u(.52,.86,d),.61*(1.-u(.14,.48,d)))*(1.-u(.27,.51,1.-nz))
    apron = u(.085,.82,loose*(1.+.61*x-.38*y+.26*z))
    wall = u(.20,.72,rock+.16*x+.09*y+.04*z+.34*u(.10,.37,1.-nz))
    wall *= u(.035,.165,1.-nz)*(1.-.84*apron)*u(4.5,7.,h)
    bluff = u(.17,.38,1.-nz)*(1.-apron)*u(line,line+1.2,h)*(1.-u(0.,.08,beach))
    growth = np.maximum(woods,meadow)
    open_area = 1.-u(.06,.65,growth)
    flat = (1.-u(.046,.166,1.-nz))*(1.-u(.08,.37,rock))
    high = u(.028,.244,abs(d-.5))*flat*(.21+.79*open_area)*(1.-u(4.63,6.4,h))
    sort = u(.255,.773,d+.122*x-.091*y)
    mask = u(line,line+.44,h)*np.maximum(beach,high)*(1.-u(.36,.60,growth))*(1.-np.maximum(wall,bluff))
    assert not mask[(h<=line)|(h>=6.4)|(growth>=.60)].any()
    return mask,beach,sort


def pyramid():
    source = Path(Berm.__file__)
    data = json.loads(source.with_suffix(".json").read_text())
    for name,digest in data["sources"].items():
        assert sha256(source.with_name(name).read_bytes().replace(b"\r",b"")).hexdigest()==digest
    path = Bake.DEST/"Berm"/Berm.NAME
    assert sha256(path.read_bytes()).hexdigest()==data["sha256"]
    tex = np.fromfile(path,np.uint8,offset=18).reshape(1024,1024,4)[:,:,[2,1,0,3]]/255.
    assert np.hypot(*((tex[:,:,:2]*2.-1.).transpose(2,0,1))).max()<1.005
    levels = [tex]
    for power in reversed(range(10)):
        n = 2**power
        levels.append(levels[-1].reshape(n,2,n,2,4).mean((1,3)))
    return levels


def deposits(g):
    j,i = np.nonzero(g[:,:,1]>26.)
    s = g[j,i]
    p = np.column_stack((4.*i-512.,4.*j-512.,s[:,0]))
    mask,beach,sort = weights(s,p)
    support = s[:,12:].sum(axis=1)>0.
    ratio = s[support,12:14].sum(axis=1)/s[support,12:].sum(axis=1)
    r = np.corrcoef(ratio,s[support,5])[0,1]
    hit = (mask>.5)&support
    dry = (s[:,0]>1.18)&(s[:,0]<6.4)
    print("transport nodes",support.sum(),"sand mask / new",sum((beach>.5)&support),sum(hit),
          "other dry sand mask / new",sum((beach>.5)&~support&dry),sum((mask>.5)&~support&dry))
    print("deposit correlation",r,"coarse majority agreement",np.mean((sort[support]>.5)==(ratio>.5)))
    assert support.sum()==501 and np.sum(hit)>140 and r>.79
    assert not np.any((mask>.5)&(np.max(s[:,9:11],axis=1)>.5))
    crest = (p[:,0]==-292.)&(p[:,1]==280.)
    assert sum(crest)==1 and beach[crest]==0. and mask[crest]>.70 and sort[crest]<.01
    print("crest m",s[crest,0],"deposits cm",s[crest,12:],"weight",mask[crest])
    # Raising the wash envelope excludes all lower sites as a group.
    upper,_,_ = weights(s,p,line=5.25)
    assert not upper[crest].any()
    return p[hit],sort[hit]


def swatch(tex,p,span,sort):
    x,y = ground(p,np.full(len(p),span))[1][:2]
    d0,d1 = np.array([[.71,.54],[-.89,.76]])
    t0,t1 = np.array([[.12,-.16],[.103,.069]])
    theta = p[:,:2]@np.stack((d0,d1)).T
    warp = p[:,:2]+np.sin(theta)@np.stack((t0,t1))
    jac = np.eye(2)+np.cos(theta)[:,0,None,None]*np.outer(t0,d0)+np.cos(theta)[:,1,None,None]*np.outer(t1,d1)
    assert np.min(np.linalg.det(jac))>.90 and np.max(np.linalg.det(jac))<1.10
    gx,gy = jac[:,:,0]*span,jac[:,:,1]*span

    def pick(frame,period,phase):
        m = frame.T/period
        return read(tex,warp@m+phase,gx@m,gy@m,0)[0][:,2:]

    a = pick(A,3.84,0.)
    b = pick(B,4.37,[.43,.17])
    blend = u(-.154,.154,.73*x-.78*y+.84*(b[:,1]-a[:,1]))
    tone,height = Bake.mix(a,b,blend[:,None]).T
    near = 1.-u(.009,.052,span)
    lip = .55+(.024-.55)*sort
    width = .034+.14*(1.-near)
    crown = u(np.maximum(0.,lip-width),lip+width,height)
    shell = u(.68,.86,tone)*u(.009,.06,height)
    return tone,height,near*np.maximum(crown,.82*shell)


def profiles(tex,p):
    # Check each period in isolation from the geology transition. Draw
    # independent points on real dry nodes, at fixed height and sort.
    rng = np.random.default_rng(123)
    xy = np.repeat(p,144,axis=0)
    xy[:,:2] += rng.uniform(-1.98,1.98,(len(xy),2))
    y,h,pebbles = swatch(tex,xy,.004,1.)
    _,_,sand = swatch(tex,xy,.004,0.)
    print("average exposed fraction fine / coarse",sand.mean(),pebbles.mean())
    assert sand.mean()<.09 and pebbles.mean()>.25
    for matrix,period in ((A,3.84),(B,4.37)):
        for axis in matrix:
            off = xy+np.append(axis*period,0.)
            yt,ht,_ = swatch(tex,off,.004,1.)
            lag = np.array([np.corrcoef(y,yt)[0,1],np.corrcoef(h,ht)[0,1]])
            print("period m",period,"pigment and relief r",lag)
            assert abs(lag).max()<.085
    print("height p50/p95/p99 mm",np.percentile(h*52.,[50,95,99]))
    for span in (.009,.017,.032,.052,.091):
        _,_,cover = swatch(tex,xy,span,1.)
        print("span",span,"mean crown",cover.mean())
        if span>=.052:
            assert not cover.any()


if __name__=="__main__":
    path = Bake.DEST/"Storm204B/BermA.bin"
    assert sha256(path.read_bytes()).hexdigest()==DIGEST
    grid = np.fromfile(path,"<f4").reshape(257,257,15).astype(float)
    positions,_ = deposits(grid)
    profiles(pyramid(),positions)
