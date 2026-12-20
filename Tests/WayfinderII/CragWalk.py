"""Compare an installed cliff experiment to the same three on-foot visits."""
import argparse
from pathlib import Path
import math
import re
from SurveyBody import inspect
from SurveyWalk import check

SEEDS=[232,204,17437]


def records(text,tag):
    return re.findall(r'PROVINCE_'+tag+r' ([^\r\n]+)',text)


def parse(line):
    return dict(kv.split('=',1) for kv in line.split())


def compare(control,trial,gravel,talus=False):
    for name in ('GRID','WALK','FIELD','TREE','GROVE','UNDERSTORY','FLOOR_GPU','FLOOR_ROW',
                 'FALL','FOAM','SITE','PORTRAIT','BOOKMARK','STONE'):
        old=records(control,name)
        assert old and old==records(trial,name),name
    def walk(text):
        # Object serials differ between processes. Match actual motion
        # and both lens positions and validate possession separately.
        return [re.sub(r'(actor|floor)=\d+ ', '', line) for line in records(text,'BODY')]
    assert walk(control)==walk(trial)
    photos=lambda text: re.findall(r'GENESIS_PHOTO position=([^\r\n]+)',text)
    assert photos(control)==photos(trial) and len(photos(trial))==12
    assert len(records(trial,'CRAG'))==len(records(trial,'CRAG_VIEW'))==3
    assert len(records(trial,'SHINGLE'))==3*int(gravel)
    deposits=records(trial,'TALUS')
    detail=records(trial,'TALUS_VIEW')
    assert len(deposits)==len(detail)==3*int(talus)
    if talus:
        assert gravel and not records(control,'TALUS')
        for seed in SEEDS:
            prefix=r'\bRIB '+str(seed)+r' ([^\r\n]+)'
            assert re.findall(prefix,trial)==re.findall(prefix,control)
    total=0
    for seed,rock,screen in zip(SEEDS,records(trial,'CRAG'),records(trial,'CRAG_VIEW')):
        r,v=map(parse,(rock,screen))
        n,m=int(r['left']),int(r['right'])
        assert 0<n<=18 and 0<m<=18 and r['ready']=='1'
        extra=0
        if talus:
            d=parse(deposits[SEEDS.index(seed)])
            count=int(d['pieces'])
            extra=42*count
            assert 0<=count<=3*(n+m) and extra==int(d['faces']) and d['stamp']==r['stamp']
            total+=count
            sample=parse(detail[SEEDS.index(seed)])
            seen,contacts=int(sample['pieces']),int(sample['hits'])
            assert sample['stamp']==r['stamp'] and int(sample['unknown'])==0
            assert 0<=seen<=min(count,contacts) and contacts<=int(v['rock'])
            assert bool(contacts)==bool(seen)
            print(seed,'loose rocks',count,'first-hit pieces',seen,'sample hits',contacts)
        assert int(r['faces'])==140*(n+m)+extra and 0<float(r['height'])<64
        hits,steep=int(v['rock']),int(v['steep'])
        assert 0<steep<=hits<=int(v['rays'])==57*32 and 0<float(v['near_cm'])<7500
        # The survey may also prepare an unvisited random seed.
        ribs=re.findall(r'\bRIB '+str(seed)+r' ([^\r\n]+)',trial)
        assert len(ribs)==n+m
        assert re.fullmatch('[0-9a-f]{16}',r['stamp']) and int(r['stamp'],16)
        keys=set()
        sides=[]
        for row in ribs:
            k,side,*coords=row.split()
            assert int(k) not in keys and int(side) in (-1,1)
            keys.add(int(k))
            sides.append(int(side))
            x,y,z,u,w,l,b,h=map(float,coords)
            assert all(math.isfinite(t) for t in (x,y,z,u,w,l,b,h))
            assert abs(math.hypot(u,w)-1)<1e-8 and 0<l<=2.5 and 0<b<=1.94 and h>0
        assert sides.count(1)==n and sides.count(-1)==m
        print(seed,'left/right',n,m,'faces',r['faces'],'first hits',hits,'steep',steep)
    if talus: assert total>0
    shade=[parse(line) for line in records(trial,'SHADE')]
    assert len(shade)>=6 and sum(int(x['trees']) for x in shade[-6:])==len(records(trial,'TREE'))
    assert all(0<int(x['pairs'])<=121*int(x['trees']) for x in shade[-6:])
    print('shade comparisons',sum(int(x['pairs']) for x in shade[-6:]))
    for row in records(trial,'SHINGLE'):
        assert parse(row)['material']=='1' and int(parse(row)['vertices'])>0


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('control',type=Path)
    p.add_argument('trial',type=Path)
    p.add_argument('photos',type=Path)
    p.add_argument('--gravel',action='store_true')
    p.add_argument('--talus',action='store_true')
    args=p.parse_args()
    runs=[]
    for f in (args.control,args.trial):
        check(f,SEEDS,True,True,args.photos if f==args.trial else None,True)
        runs.append(f.read_text(encoding='utf8',errors='replace'))
        inspect(runs[-1],SEEDS)
    compare(*runs,args.gravel,args.talus)


if __name__=='__main__':
    main()
