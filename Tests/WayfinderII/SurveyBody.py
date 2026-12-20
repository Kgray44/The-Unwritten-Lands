"""Check a real on-foot visit and both ways back on the ordinary survey route."""
from itertools import groupby
from math import dist, isfinite
import re


def xyz(value):
    v = tuple(map(float,value.split(',')))
    assert len(v)==3 and all(map(isfinite,v))
    return v


def fields(line):
    return dict(x.split('=',1) for x in line.strip().split())


def inspect(text,seeds,blocked=False):
    runs = re.findall(r'PROVINCE_GRID seed=(\d+) (.*?)PROVINCE_WALK exit=1 [^\r\n]*restored=1',text,re.S)
    assert [int(s) for s,_ in runs]==seeds
    assert text.count("PROVINCE_BODY ")==sum(t.count("PROVINCE_BODY ") for _,t in runs)
    actors=set()
    for seed,visit in runs:
        start,bank,back=visit.split("PROVINCE_SITE falls=")
        assert bank.startswith('1 ') and back.startswith('0 ') and "PROVINCE_BODY " not in start
        for i,section in enumerate((bank,back)):
            rows=[fields(s) for s in re.findall(r'PROVINCE_BODY ([^\r\n]+)',section)]
            enter,*samples,leave=rows
            assert enter["entered"]==leave["returned"]=="1"
            assert int(leave["exact"])==int(not blocked)
            assert section.count("PROVINCE_HOME ")==int(blocked)
            if blocked:
                assert "PROVINCE_HOME blocked=1 actor="+enter["actor"]+"\n" in section
            assert 1<=float(enter["radius"])<=44 and float(enter["radius"])<=float(enter["half"])<=110
            assert int(enter["floor"])>0 and int(enter["actor"])>0
            actors.update(row["actor"] for row in rows)
            assert len(actors)==1
            frames=int(leave["samples"])
            assert [int(row["sample"]) for row in samples]==list(range(4,frames+1,4))
            assert samples and all(row["grounded"]=="1" and row["blocked"]=="0" and int(row["floor"])>0 for row in samples)
            assert samples[0]["floor"]==enter["floor"]
            x,y,z=xyz(enter["foot"])
            pos=[xyz(row["position"]) for row in samples]
            assert dist(pos[0][:2],(x,y))<.1
            assert -.25<=pos[0][2]-z-float(enter["half"])<=18
            assert all(dist(a,b)<100 for a,b in zip(pos,pos[1:]))
            assert all(0<dist(xyz(row["lens"]),(0,0,0))<600 for row in samples)
            moved=float(leave["travel_cm"])
            if i==0:
                states=[key for key,_ in groupby(row["first"] for row in samples)]
                assert states in (['0','1'],['1','0'])
                lens={s:max(dist(xyz(row["lens"]),(0,0,0)) for row in samples if row['first']==s) for s in states}
                assert lens['0']>lens['1']+65
                assert all(dist(xyz(row["lens"]),(0,0,0))>lens["1"]+65 for row in samples if row["first"]=="0")
                assert 125<dist(pos[0][:2],pos[-1][:2])<=moved+.1<450
            else:
                assert moved<.5 and samples[0]['first']==states[0]
            print("on foot",seed,enter["actor"],frames,moved)
