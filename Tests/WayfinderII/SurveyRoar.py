"""One spatial rapid at the pool on each uninterrupted visit. No loudness claim."""
from argparse import ArgumentParser
from pathlib import Path
from math import isclose
from CragWalk import parse,records


def check(text,seeds):
    seen=[]
    current=[]
    for raw in records(text,'ROAR'):
        row=parse(raw)
        if row=={'stop':'1'}:
            assert current
            seed=int(current[0]['seed'])
            seen.append(seed)
            assert {int(e['seed']) for e in current}=={seed}
            assert len({e['voice'] for e in current})==1
            walking=[e for e in current if e['walk']=='1']
            assert len(walking)>=3 and current[0]['walk']=='0' and current[-1]['walk']=='0'
            assert all(e['paused']=='0' and e['playing']=='1' for e in walking)
            ranges=[]
            for entry in current:
                cover,distance,depth,level,cutoff=map(float,(entry[k] for k in
                    ('cover','distance_m','depth_cm','gain','cutoff')))
                assert 0<=cover<=1 and 0<distance<95 and depth>=35 and 0<level<=1
                assert isclose(cutoff,(12500.-11000.*cover)/(1.+.011*distance),abs_tol=6.5)
                ranges.append(distance)
            assert max(ranges)-min(ranges)>4
            if seed in (232,204):
                # A projecting bank lies between the portrait and the pool.
                # The same bank is clear from the last part of the walk.
                at_tree=[i for i,e in enumerate(current) if e['tree']=='1']
                assert at_tree and max(float(current[i]['cover']) for i in at_tree)>.5
                assert float(walking[-1]['cover'])<.1
                assert any(float(e['cover'])<.25 for e in current[max(at_tree)+1:])
            print(seed,'reports',len(current),'on foot',len(walking),'range m',min(ranges),max(ranges))
            current=[]
        else:
            current.append(row)
    assert seen==seeds and not current


if __name__=='__main__':
    p=ArgumentParser(description=__doc__)
    p.add_argument('log',type=Path)
    p.add_argument('seeds',type=int,nargs='+')
    args=p.parse_args()
    check(args.log.read_text(encoding='utf8',errors='replace'),args.seeds)
    print('PASS component playback, movement, filter and release')
