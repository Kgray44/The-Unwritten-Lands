"""Screen the exact spruce and water endpoints from two survey visits.

This is a necessary-condition test for a hypothetical release at a measured
rest-pose tip. It supplies neither a natural shed seat nor a river velocity.
"""
import argparse
import math
from pathlib import Path
import re

from CragWalk import records, parse, SEEDS
from PlungeWalk import needles


def point(s):
    p = tuple(float(x)*.01 for x in s.split(','))
    assert len(p)==3 and all(math.isfinite(x) for x in p)
    return p


def bound(tip, target, wind):
    # Drift.h Move starts a fresh flake at rest, with the SAME exponential
    # response in each dimension. Project into coordinates along/across
    # a steady wind. With gust in [0,1] and nonnegative rain, descent is
    # at least 1.98 m/s at terminal velocity and transverse drive is at
    # most .087 times wind speed. Positive relaxation weights preserve
    # each ratio bound at every step and within a segment.
    dx,dy,drop = target[0]-tip[0],target[1]-tip[1],tip[2]-target[2]
    speed = math.hypot(*wind)
    if not speed or drop<=0:
        raise ValueError('requires lower endpoint and a nonzero steady wind')
    along = (dx*wind[0]+dy*wind[1])/speed
    across = abs(dy*wind[0]-dx*wind[1])/speed
    factor = drop*speed/1.98
    return along,across,.14*(.58+.81)*factor,.087*factor


def read(path):
    text=path.read_text(encoding='utf8',errors='replace')
    assert 'LogExit: Exiting.' in text and 'UnrealEditor.exe' in text
    needles(text)
    views=[parse(row) for row in records(text,'PORTRAIT') if row.startswith('id=')]
    photos=re.findall(r'GENESIS_PHOTO position=X=(\S+) Y=(\S+) Z=(\S+) rotation=',text)
    assert len(photos)==12
    data=[]
    for seed, tip, tree, photo, weather in zip(SEEDS,records(text,'NEEDLE'),views,photos[3::4],
                                               records(text,'BREAKUP'),strict=True):
        src, sky = map(parse,(tip,weather))
        assert src['seed']==sky['seed']==str(seed)
        # Use the actual shutter position after subtracting the survey origin.
        camera=tuple(float(x)*.01-o for x,o in zip(photo,(5000.,0.,0.)))
        assert math.dist(camera[:2],(float(tree['x'])*.01,float(tree['y'])*.01))<.001
        data.append((seed,src,camera,tuple(map(float,sky['wind'].split(',')))))
    return data


def ranges(text):
    rows = [parse(r) for r in records(text,'TIP_RANGE')]
    expected = [parse(r) for r in records(text,'NEEDLE')]
    expected = [r for r in expected if r['fall']==r['reach']]
    assert len(rows)==len(expected)==2
    for row, tip in zip(rows,expected):
        assert all(row[k]==tip[k] for k in ('seed','id','reach','heads'))
        wind = tuple(map(float,row['wind'].split(',')))
        assert len(wind)==2 and 0 < math.hypot(*wind) < 100
        tested, count, heads = (int(row[k]) for k in ('tested','possible','heads'))
        assert 0<=count<=tested and 0<heads<=tested and tested%heads==0
        slots = [int(row[k]) for k in ('local','patch','face')]
        a, b = point(row['tip_cm']),point(row['wet_cm'])
        if count:
            assert slots[0]>=2 and min(slots)>=0
            h,v,m,n=bound(a,b,wind)
            assert -.00001<=h<=m+.00001 and v<=n+.00001
        else:
            assert slots==[-1]*3 and a==b==(0.,0.,0.)
        print(row['seed'],count,'of',tested,'tip and clipped-face pairs retained by the wind screen')


def report(first, second, check_range=False):
    assert first.resolve()!=second.resolve()
    visits = read(first)
    assert visits==read(second)
    if check_range:
        ranges(second.read_text(encoding='utf8',errors='replace'))
    for seed,src,eye,wind in visits:
        if src['reach']!=src['fall']:
            print(seed, 'different reach, excluded')
            continue
        tip,wet = point(src['tip_cm']),point(src['wet_cm'])
        along,across,max_forward,max_side = bound(tip,wet,wind)
        distances = tuple(math.dist(p[:2],eye[:2]) for p in (tip,wet))
        print(seed,src['id'],'horizontal distances from portrait to tip and target m',
              *(round(x,3) for x in distances),'within 5 m',max(distances)<=5)
        print('At the logged fall wind held constant',wind,
              'needed vs maximum m along %.3f / %.3f across %.3f / %.3f' %
              (along,max_forward,across,max_side))
        print('outside envelope', along<0 or along>max_forward or across>max_side)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('first',type=Path)
    p.add_argument('second',type=Path)
    p.add_argument('--range',action='store_true')
    args=p.parse_args()
    report(args.first,args.second,args.range)
