"""Forecast only. Run on binary stdout from FractureSurvey --duff.

Use 110-CoveMenuC player positions with a level 90 degree first-person
camera, 15 cm forward, 64 cm above capsule centre. No foliage occlusion,
motion blur, BC encoding, light, film, post, rain or measured residency.
Isolate the duff at the input to the near blend, excluding loose strokes,
and report the additional distant weight separately. Sea zero, 3 m
conservative wash line, full surface mix and no channel-bank coverage.
"""
import sys
from pathlib import Path
import numpy as np

from FractureScale import Bake, field, read, u
sat = Bake.sat

VIEWS = [(7,17.13854,8.37059),(10,28.42604,7.35472),
         (12,35.95104,6.66806),(15,47.71753,5.60863)]
AXES = np.array([[.8,.6],[-.6,.8]])


def duff():
    def load(name):
        path = Bake.DEST/"F1"/("T_Duff_"+name+".tga")
        return np.fromfile(path,np.uint8,offset=18).reshape(1024,1024,3)[:,:,::-1].astype(np.float32)/255.
    rgb = load("Base")
    linear = np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
    orh = load("ORH")
    # The two extra channels are independent of colour and do not need
    # sRGB decoding. A scalar AO broadcasts in the four-channel sampler.
    levels = [np.dstack((linear,orh[:,:,2]))]
    n = 1024
    ao = [orh[:,:,0]]
    while n>1:
        n //= 2
        levels.append(levels[-1].reshape(n,2,n,2,4).mean((1,3)))
        ao.append(ao[-1].reshape(n,2,n,2).mean((1,3)))
    return levels, [a[:,:,None] for a in ao]


def ground(p,foot):
    # Same rotated triangular noise and filtered gradients as StreamDeposits.
    uv = p[:,:2]+p[:,2:]*[.14,-.19]
    axis = AXES.copy()
    frequency = .214
    values = []
    for i in range(4):
        a,b = (uv@axis.T*frequency).T
        skew = np.column_stack((a-.57735027*b,1.15470054*b))
        base = np.floor(skew)
        fx,fy = (skew-base).T
        top = (fx+fy>=1.).astype(np.uint32)
        ex = np.stack((top,np.ones_like(top),np.zeros_like(top)),axis=1)
        ey = ex[:,[0,2,1]]
        x = fx[:,None]-ex+.5*(fy[:,None]-ey)
        y = .8660254*(fy[:,None]-ey)
        w = np.maximum(0.,.75-x*x-y*y)**3
        w /= w.sum(axis=1,keepdims=True)
        cx,cy = base.astype(np.int32).view(np.uint32).T
        bits = ((cx[:,None]+ex)*0x8da6b343)^((cy[:,None]+ey)*0xd8163841)
        bits ^= ((i+1)*0x9e3779b9)&0xffffffff
        bits = (bits^(bits>>16))*0x7feb352d
        bits ^= bits>>15
        visible = 1.-u(.24,.84,foot*frequency)
        values.append((((bits>>8)/16777216.-.5)*w).sum(axis=1)*visible)
        if i>=2:
            gradient = ((bits&255)*(2./255.)-1.)*x+(((bits>>8)&255)*(2./255.)-1.)*y
            values.append((gradient*w).sum(axis=1)*visible)
        frequency *= 4.57
        axis = np.array([[.28,.96],[-.96,.28]])@axis
    x,y,z,t0,w,t1 = values
    uv = p[:,:2]@AXES.T/1.28+np.column_stack((.12*x+.027*y,.081*y-.066*x))
    return uv,(x,y,z,w,t0,t1)


def coverage(p,jac,grid):
    h,channel,delta,red,nx,ny,nz,moist,talus,sediment,sand = field(p,grid).T
    slope = 1.-nz/np.sqrt(nx*nx+ny*ny+nz*nz)
    # This corridor stays outside the mapped channel and below the
    # first outcrop slope. Reject samples that violate those assumptions.
    assert np.all((channel>26.)&(delta>=.063)&(slope<.035))
    xy = jac[:,:,:2]+jac[:,:,2:]*[.14,-.19]
    foot = np.linalg.norm(xy,axis=2).max(axis=1)
    uv,signals = ground(p,foot)
    x,y,z,w,_,_ = signals
    coast = h+1.75*(.65*x+.45*y+.28*z+.16*w)
    strand = 1.-u(1.38,3.86,coast)
    sand_mask = strand*u(.07,.93,sand+.23*x+.17*z+.08*w)
    deposit = .5+.5*(2*talus-sediment)/(.12+sediment)
    loose = np.maximum(u(.52,.86,deposit),.61*(1.-u(.14,.48,deposit)))
    apron = u(.085,.82,loose*(1.+.61*x-.38*y+.26*z))
    earth = u(4.5,7.,h)*(1.-apron)
    gate = u(3.86,4.23,coast)*u(3.,3.64,h)*(1.-u(.018,.035,slope))*(1.-apron)
    extra = (np.maximum(earth,gate)-earth)*u(.012,.066,foot)
    protected = (strand>0.)|(h<=3.)
    assert np.all(gate[protected]==0.) and np.all(extra[protected]==0.)
    return gate,extra,sand_mask,foot,uv,signals,red,moist,coast


def sample(p,jac,grid,maps,minimum=0):
    gate,_,_,foot,uv,(x,y,z,w,tx,ty),red,moist,coast = coverage(p,jac,grid)
    dx,dy = [ground(p+jac[:,i],foot)[0]-uv for i in range(2)]
    packed,mip = read(maps[0],uv,dx,dy,minimum)
    ao = read(maps[1],uv,dx,dy,minimum)[0][:,0]
    r,g,b,height = packed.T
    high = height-.5
    band = .65*x+.45*y+.28*z+.16*w
    green = sat((.215-red)*5.5+.39*x)
    cover = u(-.21,.23,band+.24*green)
    sod = u(-.11,.115,.57*band+.47*z+.27*w+.07)
    humus = u(1.38,3.86,coast)*(1.-sod)*.88*.86*(.94-.27*cover)
    old = u(.12,.86,.52+band+.24*green-.56*humus+1.80*high)*(1.-.88*u(.125,.22,b))
    moss = (.079+.068*green)*np.clip(.40+r*6.4,.41,1.7)
    before = Bake.mix(packed[:,:3],moss[:,None]*[.70,.89,.40],.87*old[:,None])
    flake = sat(22.*np.maximum(g-1.46*b-.017,b-.53*r-.002))
    tint = sat(.27+.56*u(.18,.86,moist)+.32*green+.39*x+.21*y
               +.49*tx+.37*ty-.13*humus+.55*high)
    value = np.clip(.014+.90*r-.19*high+.254*(ao-.89),.023,.23)
    crumb = np.clip(1.+.71*ty+.62*tx+.24*w+.15*z+.28*y,.52,1.48)
    bed = Bake.colour([.99,.74,.48],[.815,1.034,.49],tint)*(value*crumb)[:,None]
    after = Bake.mix(before,Bake.mix(bed,packed[:,:3],.93*flake[:,None]),gate[:,None])
    assert np.array_equal(before[gate==0.],after[gate==0.])
    return np.stack((before,after)),gate,mip,foot


def study(path):
    grid = np.fromfile(path,dtype="<f8").reshape(257,257,11)
    maps = duff()
    y,x = np.mgrid[440:720:2,440:840:2].reshape(2,-1)
    d = np.column_stack((np.ones_like(x),(x-639.5)/640,(359.5-y)/640))
    light = np.array([.2126,.7152,.0722])
    for frame,e,h in VIEWS:
        eye = np.array([e+.15,0.,h+.64])
        def hit(direction):
            lo,hi = np.zeros(len(d)),np.full(len(d),52.)
            for _ in range(18):
                t = (lo+hi)*.5
                p = eye+direction*t[:,None]
                below = p[:,2]<=field(p,grid)[:,0]
                lo,hi = np.where(below,lo,t),np.where(below,t,hi)
            assert np.abs(field(p,grid)[:,0]-p[:,2]).max()<.001
            return p
        p = hit(d)
        jac = np.stack([hit(d+axis)-p for axis in ([0.,1./640,0.],[0.,0.,-1./640])],axis=1)
        _,extra,sand,*_ = coverage(p,jac,grid)
        low = p[:,2]<4.5
        print(frame,"of",len(p),"sand",np.count_nonzero(sand),
              "under 4.5 with added distant weight > .1",np.sum(low&(extra>.1)),
              "of which above row 548",np.sum(low&(extra>.1)&(y<548)))
        if frame==15:
            assert np.any(low&(extra>.1)&(y<548)) and np.any(sand>0.)
        p,jac = p[y>=548],jac[y>=548]
        pair,gate,mip,foot = sample(p,jac,grid,maps)
        near = (foot<.035)&(gate>.5)
        assert near.any()
        colours = pair[:,near]
        tone = colours@light
        print(frame,"median mip",round(np.median(mip[near]),2),"under 4.5, gate>50%",
              np.round([(p[:,2]<4.5).mean(),(gate>.5).mean()],3),
              "near mean, std",tone.mean(1).round(4),tone.std(1).round(4),
              "red-green std",(colours[:,:,0]-colours[:,:,1]).std(1).round(4))
        coarse = sample(p,jac,grid,maps,4)[0]
        print("64 top mip, mean abs change",np.abs((coarse[:,near]-colours)@light).mean(1).round(5))

    # 2.56 m swatches forward of the four recorded poses. Check loss of
    # centimetre-scale detail separately from 16 cm colour concentrations.
    y,x = np.mgrid[-1.28:1.28:.01,0:2.56:.01]
    jac = np.tile(np.array([[1.,0.,-.09],[0.,1.,0.]])*.012,(x.size,1,1))
    for start in (21.,32.,40.,51.5):
        p = np.column_stack((start+x.ravel(),y.ravel(),np.zeros(x.size)))
        p[:,2] = field(p,grid)[:,0]
        colours = sample(p,jac,grid,maps)[0]
        luma = (colours@light).reshape((2,*x.shape))
        fine = np.abs(np.diff(luma,axis=2)).mean((1,2))
        patch = (colours[:,:,0]-colours[:,:,1]).reshape(2,16,16,16,16).mean((2,4)).std((1,2))
        print(start,"1 cm mean luma step",fine.round(5),"16 cm red-green std",patch.round(5))
        assert fine[0]<=fine[1]<=1.3*fine[0] and patch[1]<patch[0]

    # At the same physical locations shifted by one duff tile in each
    # principal direction, with identical filtering. No camera alignment.
    x,y = np.mgrid[8.:42.:.075,-3.:3.:.075].reshape(2,-1)
    for pitch in (.003,.012,.028):
        jac = np.tile(np.array([[1.,0.,-.09],[0.,1.,0.]])*pitch,(len(x),1,1))
        for shift in ([0.,0.],*AXES):
            p = np.column_stack((x,y,np.zeros_like(x)))
            p[:,:2] += 1.28*np.array(shift)
            p[:,2] = field(p,grid)[:,0]
            tone = sample(p,jac,grid,maps)[0]@light
            if not np.any(shift):
                ref = tone
            else:
                repeat = [np.corrcoef(a,b)[0,1] for a,b in zip(ref,tone)]
                print("m/pixel",pitch,"axis",shift,"luma repeat",np.round(repeat,3))
                assert abs(repeat[1])<abs(repeat[0])


if __name__=="__main__":
    study(Path(sys.argv[1]))
