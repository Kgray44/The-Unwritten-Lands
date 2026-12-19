"""Offline comparison on uncarved FaciesSurvey vertices. No rendered frames.

24 m and reflected 54.9 m section weights on high exposed faces, and
the isolated 1.28 m near floor on a common walking transect. Outputs
are linear material inputs. Sea zero, 3 m wash limit, dry, no bank,
isotropic 8 mm sampling. No depth, lighting, occlusion, loose scatter,
cooked filtering, vegetation or claims of final screen colour.
"""
from pathlib import Path
import sys

import numpy as np

from HumusScale import Bake, duff, field, ground, read, sat, u


def geology(hard,x,y):
    h = sat(hard+.026*x+.013*y)
    sand,quartz = 1.-u(.36,.54,h),u(.63,.81,h)
    return np.column_stack((sand,1.-sand-quartz,quartz))


def section(grid,slope):
    z,channel,_,rock,_,deposit,_,_ = grid.transpose(2,0,1)
    dry = (z>7.)&(channel>26.)
    # Stay on exposed land above any wash with no active talus or fines.
    wall = dry&(slope>.23)&(rock>.76)&(deposit>=.48)&(deposit<=.52)
    j,i = np.nonzero(wall)
    p = np.column_stack((4*i-512,4*j-512,z[wall]))
    _,(x,y,*_) = ground(p,np.full(len(p),.008))
    w = geology(grid[wall,2],x,y)
    share = .58+w@[-.08,.19,-.20]
    joint = 1.+w@[-.21,.06,.19]
    strong = (w>.90).sum(0)
    assert np.all((share>0.)&(share<1.)) and np.all(joint>0.)
    print("wall",len(p),"sand/slate/quartz >90%",strong,
          "small chart p05/50/95",np.percentile(share,[5,50,95]),
          "joint gain",np.percentile(joint,[5,50,95]))


def floor(grid,slope,maps):
    # Check the entire one-node halo of the common path. No categorical
    # material extrapolation beyond the verified opening or near a creek.
    zone = grid[127:130,132:143]
    assert np.all((zone[:,:,1]>26.)&(zone[:,:,7]>=.063)&(zone[:,:,5]==.50))
    assert np.max(slope[127:130,132:143])<.035
    y,x = np.mgrid[-1.44:1.44:.04,16.:56.:.04].reshape(2,-1)
    p = np.column_stack((x,y,np.zeros_like(x)))
    z,_,hard,rock,moist,_,red,_ = field(p,grid).T
    p[:,2] = z
    foot = np.full(len(p),.008)
    uv,(x,y,t,w,tx,ty) = ground(p,foot)
    dx,dy = [ground(p+v,foot)[0]-uv for v in ([.008,0.,0.],[0.,.008,0.])]
    packed = read(maps[0],uv,dx,dy,0)[0]
    ao = read(maps[1],uv,dx,dy,0)[0][:,0]
    r,_,b,height = packed.T
    high = height-.5
    band = .65*x+.45*y+.28*t+.16*w
    coast = z+1.75*band
    mask = u(3.86,4.48,coast)*u(3.,3.9,z)
    green = sat((.215-red)*5.5+.39*x)
    cover = u(-.21,.23,band+.24*green)
    sod = u(-.11,.115,.57*band+.47*t+.27*w+.07)
    humus = u(1.38,3.86,coast)*(1.-sod)*.88*.86*(.94-.27*cover)
    old = u(.12,.86,.52+band+.24*green-.56*humus+1.80*high)*(1.-.88*u(.125,.22,b))
    moss = (.079+.068*green)*np.clip(.40+r*6.4,.41,1.7)
    before = Bake.mix(packed[:,:3],moss[:,None]*[.70,.89,.40],.87*old[:,None])

    mix = geology(hard,x,y)
    mineral = mix@[[1.28,1.025,.81],[.70,.79,.94],[1.19,1.18,1.14]]
    dust = mix@[[.135,.092,.050],[.071,.069,.058],[.124,.119,.099]]
    mat = sat(.08+1.04*u(.18,.86,moist)-.32*rock)
    chip = sat(21.*(b-.52*r)+1.32*high)
    opening = sat(mat+.26*green+.27*x+.33*tx+.28*ty-.18*humus-.68*high)
    soil = Bake.colour(dust,[.044,.074,.028],opening)
    grain = np.clip(.10+7.75*r-1.10*high+3.28*(ao-.89)+.35*green+.55*tx+.68*ty+.20*w,.28,2.1)
    grit = packed[:,:3]*(1.+.62*(mineral-1.))
    after = Bake.mix(before,Bake.mix(soil*grain[:,None],grit,chip[:,None]),mask[:,None])
    assert np.array_equal(before[mask==0.],after[mask==0.])
    relief = 1.+mask*(mix@[-.055,.06,.12]-.093*opening+.10*chip)
    # Include the differing parent earth tint for the near layer at full
    # coverage, before wet response. Report protected points separately.
    tint = Bake.colour([1.18,.94,.72],[.68,.90,.74],.13+.71*u(.18,.86,moist))
    tint *= 1.+.26*(mineral-1.)
    v = u(4.5,7.,z)[:,None]*(tint-1.)
    before *= 1.+v
    after *= 1.+v*(1.-mask[:,None])
    assert np.array_equal(before[mask==0.],after[mask==0.])
    visible = mask==1.
    print("trail",len(p),"protected",int((mask==0.).sum()),"full",int(visible.sum()),
          "mean mineral weights",mix[visible].mean(0),"mean normal gain",round(relief[visible].mean(),3))
    for layer in (before,after):
        rgb = layer[visible]
        assert np.isfinite(rgb).all() and rgb.min()>=0 and rgb.max()<=1.
        # Adjacent samples 4 cm apart in one row, no row wrap.
        pair = visible[1:]&visible[:-1]&(p[1:,1]==p[:-1,1])
        dy = np.abs(np.diff(layer@[.2126,.7152,.0722]))[pair]
        print("  linear RGB",rgb.mean(0),"Y p05/50/95",np.percentile(rgb@[.2126,.7152,.0722],[5,50,95]),
              "R-G std",round((rgb[:,0]-rgb[:,1]).std(),4),"mean 4 cm delta",round(dy.mean(),4))


if __name__=="__main__":
    np.set_printoptions(precision=4,suppress=True)
    maps = duff()
    for arg in sys.argv[1:]:
        print(Path(arg).name)
        grid = np.fromfile(arg,dtype="<f4").reshape(257,257,8).astype(float)
        assert np.isfinite(grid).all() and np.all((grid[:,:,2:6]>=0.)&(grid[:,:,2:6]<=1.))
        dy,dx = np.gradient(grid[:,:,0],4.)
        slope = 1.-1./np.sqrt(1.+dx*dx+dy*dy)
        section(grid,slope)
        floor(grid,slope,maps)
