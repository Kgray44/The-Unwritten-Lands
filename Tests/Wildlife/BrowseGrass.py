"""Rebuild the shared green stems from the authored Marram mesh recipe."""
from pathlib import Path
import sys
from math import dist, cos, sin, atan2
from unittest.mock import patch

root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'Tools'))
with patch.dict(sys.modules,{'unreal':object()}):
    from Marram import _patch


def midpoint(mesh,i):
    return tuple((a+b)/2 for a,b in zip(*mesh.points[i:i+2]))


def blades():
    near,mid,far=map(_patch,range(3))
    assert [len(x.faces) for x in (near,mid,far)]==[1140,342,57]
    for i in range(57):
        j=7*(12*(i//3)+i%3)
        h=5*(6*(i//3)+i%3)
        base=midpoint(near,j)
        tip=near.points[j+6]
        assert dist(base,midpoint(mid,h))<1e-7
        assert dist(base,midpoint(far,i*3))<1e-7
        assert tip==mid.points[h+4]==far.points[i*3+2]
        red,green=near.colors[j][:2]
        if red>=green:
            continue
        assert base[2]==-6
        for u,m,k in [(.46,near,j),(.53,mid,h)]:
            axis=[a+u*(b-a) for a,b in zip(base,tip)]
            axis[2]+=20*u*(1-u)
            assert dist(axis,midpoint(m,k+2))<1e-6
        yield i,base,tip


def table():
    return ''.join('    {'+str(i)+', '+', '.join(f'{x:.6f}' for x in (*a[:2],*b))+'},\n'
                   for i,a,b in blades())


def attempt(foot,tip):
    # Independent horizontal cuts through the three first blade segments.
    def cut(t):
        height=foot[2]+t*(tip[2]-foot[2])+20*t*(1.-t)
        if not foot[2]<2.746<height:
            return None
        w=t*(2.746-foot[2])/(height-foot[2])
        return complex(*(a+(b-a)*w for a,b in zip(foot[:2],tip[:2])))
    near,mid,far=map(cut,(.46,.53,1.))
    if None in (near,mid,far):
        return None
    angle=max(-.34,min(.34,atan2(near.imag,near.real-6.417)))
    jaw=6.417+7.047*complex(cos(angle),sin(angle))
    misses=[abs(p-jaw) for p in (near,mid,far)]
    return angle,misses


def sweep():
    found=miss=lod=0
    for _,a,b in blades():
        for sign in (-1.,1.):
            for angle in (-.31,-.12,0.,.12,.31):
                for gap in (-5.,0.,5.):
                    head=6.417+(7.047+gap)*complex(cos(angle),sin(angle))
                    root=(head.real,head.imag,-6.)
                    vertical=(*root[:2],b[2])
                    turn,gaps=attempt(root,vertical)
                    if gap:
                        assert min(gaps)>4.9
                    else:
                        assert max(gaps)<1.e-6 and abs(turn-angle)<1.e-6
                    assert attempt(root,(*vertical[:2],2.74)) is None
                    for z in (-8.,-3.,1.,3.):
                        trial=attempt((*root[:2],z),(root[0]+sign*(b[0]-a[0]),root[1]+b[1]-a[1],b[2]))
                        if trial is not None and max(trial[1])<2.:
                            found+=1
                        else:
                            miss+=1
                            if trial is not None and trial[1][0]<2.:
                                lod+=1
    assert found and miss and lod
    print('model fits, misses, including other-tier refusals',found,miss,lod)


def test():
    # The closed and open jaw tip define the midpoint used in the local fit.
    def swing(x,z,a):
        return complex(x,z)*complex(cos(a),sin(a))
    neck=complex(-1.7,11.7)+swing(8.3,1.4,-.435)
    assert abs(neck-complex(6.417,9.472))<.001
    worst=0
    for k in range(101):
        b=k/100
        t=-.84+.039*b
        point=neck+swing(3.7,3.2,t)+swing(1.8,-2.4,t-.043+.043*b)+swing(4.28,.13,t-.043-.065*b)
        worst=max(worst,abs(point-complex(13.464,2.746)))
    assert worst<.096
    header=root/'Source/UnwrittenLands/Wildlife/MarramBite.h'
    assert 'FVector(13.464,0.,2.746)' in header.read_text()
    assert len(list(blades()))==45
    print('Matched',len(list(blades())),'green stems on all three levels, jaw variation cm',worst)


if __name__=='__main__':
    if sys.argv[1:]==['--table']:
        print(table(),end='')
    else:
        test()
        sweep()
