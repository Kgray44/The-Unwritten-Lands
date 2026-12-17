"""Exercise the bodice selector and rib-to-shoulder blend without an editor."""
import struct

from EmbodimentRidge import identify, panel, refit
from EmbodimentTailor import Cloth, tunic


def check(lod):
    cloth = Cloth(lod)
    tunic(cloth)
    points,span = panel(lod)
    # Approximate the installed mesh's float precision, reorder its vertices
    # and retain the folded hem seam. No sleeve vertex may be selected.
    buf = [struct.unpack("fff",struct.pack("fff",*p)) for p in cloth.p]
    loc = identify(reversed(list(enumerate(buf))),lod)
    assert len(loc)==len(points)//(span+1)*span
    assert sum(map(len,loc.values()))==len(points)+span+1
    assert all(i < len(points)+(span+1)*(12 if lod==0 else 7)
               for indices in loc.values() for i in indices)
    bones = {0:"spine_03",1:"spine_04",2:"upperarm_r",3:"upperarm_twist_01_l",4:"clavicle_l"}
    for side in (-1,1):
        arm = {3:1.}
        values = [refit((side*18.,0,z/10),arm,bones,4).get(3,0.) for z in range(1200,1460)]
        assert values[0]==0. and values[-1]==1.
        assert all(0.<=b-a<.012 for a,b in zip(values,values[1:]))
    for point in points:
        x,_,z = point
        for weights in ({0:.5,1:.5},{2:1.},{2:.25,3:.4,4:.35}):
            fixed = refit(point,weights,bones,4)
            assert 0<len(fixed)<=4 and min(fixed.values())>0.
            assert abs(sum(fixed.values())-1.)<1.e-6
            if abs(x)<=7. or z<=115. or z>=145. or 2 not in weights:
                assert fixed==weights
            if abs(x)>=12. and 120.<=z<=132.:
                assert not (fixed.keys() & {2,3})
    print("PASS",lod,len(loc),"sample positions and both sides")


if __name__=="__main__":
    for level in (0,1):
        check(level)
