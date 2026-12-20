"""Check the brush study against the actual isolated Relics 454 capsule layout.

Requires the V6 source object locally. Does not fetch, compile or install
anything. The geometry check is in the local level arch frame only.
"""
from math import hypot
from pathlib import Path
import re
import runpy
import subprocess

here=Path(__file__).resolve().parent
study=runpy.run_path(str(here/'BrushEnvelope.py'))
require=study['require']
pin='d139bcc9cf431c70aa476f84de62ae568ee0272c'
source='Source/UnwrittenLands/Verdant/Relics/Bodies.h'


def capsules(root):
    path=pin+':'+source
    def git(*args):
        return subprocess.check_output(['git','-C',str(root),*args]).decode()
    require(git('rev-parse',path).strip()=='ffca36ff33e68df1f0ef8ae26e5ce7ea82e961ca','different V6')
    header=git('show',path)
    require('ArchBody=[](){Layout l;l.Chamber(0,0);return l;}' in header,'different arch')
    chamber=header.split('constexpr void Chamber(double x,double y)')[1].split('constexpr void Plate()')[0]
    # Read the pinned local dimensions. No source execution or evaluation.
    result=[]
    def value(token,i,s):
        if token=='y': return 0.
        if token.startswith(('x+','y+')): token=token[2:]
        elif token.startswith('y-'): token=token[1:]
        if token=='i': return i
        if token=='i-2': return i-2.
        if token.endswith('*s'): return float(token[:-2])*s
        return float(token)
    for row in re.findall(r'Add\(([^()]*)\);',chamber):
        for i in ((6.,79.) if 'i' in row else (0.,)):
            for s in ((-1.,1.) if '*s' in row else (1.,)):
                dims=[value(k,i,s) for k in row.split(',')]
                require(len(dims)==7 and dims[-1]>0.,'capsule definition')
                result.append((dims[:3],dims[3:6],dims[6]))
    require(len(result)==20,'missing body segment')
    return result


def gap(bounds,wood):
    # AABB of the centreline encloses every point of the capsule segment.
    # Subtract the full radius from its separation from the occupied box.
    return min(hypot(*(max(0.,lo-max(p,q),min(p,q)-hi)
                       for (lo,hi),p,q in zip(bounds,a,b)))-r for a,b,r in wood)


def check(wood,span,depth=52.):
    extent,height=span
    require(depth==52. and extent<23. and height<44.,'outside proof')
    bound=((-160.-extent,depth+extent),(-extent,extent),(0.,height))
    margin=gap(bound,wood)
    require(margin>0.,'wood or obstacle inside path')
    return margin


if __name__=='__main__':
    shape,poses,span=study['controls'](bounds=True)
    wood=capsules(here.parents[1])
    for key in study['keys']:
        scale=study['scale'](key)
        print(key,'min cm',round(check(wood,[v*scale for v in span]),4))
    print('largest envelope cm',span,'at 1.06 minimum cm',check(wood,[v*1.06 for v in span]))
    # The local rear ray must cross a centre segment, independent of the
    # conservative clearance bound above. No inferred UE component hit.
    def rear(a,b,r):
        if a[2]==b[2] or a[1]!=0. or b[1]!=0.:
            return False
        u=(19.-a[2])/(b[2]-a[2])
        x=a[0]+u*(b[0]-a[0])
        return 0.<=u<=1. and 90.<=x-r and x<=118.
    require(any(rear(*item) for item in wood),'missing rear stop')
    for obstacle in ((0.,0.,14.),(52.,0.,17.),(-69.,4.,5.)):
        try:
            check(wood+[(obstacle,obstacle,3.)],span)
        except ValueError:
            continue
        raise AssertionError('unexpected clearance')
    print('PASS 454 level frame, rejected obstruction at lip, pocket and approach')
