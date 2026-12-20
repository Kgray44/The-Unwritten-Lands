"""Check a plunge on all three real survey walks against the flared control."""
from pathlib import Path
import argparse
import math
import re
from CragWalk import records, parse, grass_audit, SEEDS
from SurveyBody import inspect
from SurveyWalk import check


def jets(text):
    data=[parse(row) for row in records(text,'JET')]
    airborne=[parse(row) for row in records(text,'PLUNGE')]
    falls=[parse(row) for row in records(text,'FALL')]
    assert len(falls)==len(airborne)==len(SEEDS)
    brinks=[parse(row) for row in records(text,'BRINK')]
    assert len(brinks)==3 and all(int(r['upper'])>0 and int(r['lower'])>0 for r in brinks)
    motions=[parse(row) for row in records(text,'FLIGHT')]
    assert len(motions)==len(SEEDS)
    for motion in motions:
        assert motion['updates']=='48' and abs(float(motion['elapsed'])-47/24)<.002
        # Vertical separation on the animated sheet at all stream midpoints.
        assert 0.<=float(motion.get('impact_cm','inf'))<.1
        assert .5<float(motion['motion_cm'])<14.
    for seed,sheet,water in zip(SEEDS,airborne,falls):
        selected=[r for r in data if int(r['seed'])==seed]
        assert len(selected)==1
        jet=selected[0]
        assert float(jet['depth_cm'])>=35.
        head,run,seconds=map(float,(jet['head_cm'],jet['run_cm'],jet['seconds']))
        assert abs(head-100*float(water['head_m']))<.02
        assert 190<run<400 and 380<head<1200
        assert seconds>0 and abs(head-490.3325*seconds**2)<.01
        assert sheet['streams']==water['paths']=='56'
        assert int(sheet['nodes'])==57*25 and int(sheet['faces'])==56*24*2
        assert 0<int(sheet['replaced'])<2000
        print(seed,'flight',seconds,'s, pool at least',jet['depth_cm'],'cm at sampled landings')


def breakup(text):
    basins=[parse(line) for line in records(text,'BASIN')]
    entries=[parse(line) for line in records(text,'BREAKUP')]
    assert len(entries)==len(basins)==len(SEEDS)
    for seed,basin,result in zip(SEEDS,basins,entries):
        assert int(result['seed'])==int(basin['seed'])==seed
        assert 0<int(basin['faces'])<=28*28*2
        assert int(result['frames'])==48
        start,held=int(result['start']),int(result['keep'])
        assert start+held==56*12*48 and 56*12<start<held
        assert 0<=float(result['wet_cm'])<.1 and 35<=float(result['depth_cm'])<1e4
        assert 0<float(result['travel_cm'])<600
        assert 0<int(result['visible'])<=48*56 and 0<=int(result['retired'])<=48*56
        x,y=map(float,result['wind'].split(','))
        assert math.isfinite(x) and math.isfinite(y)
        print(seed,'new contacts',start,'retained',held,'mist samples',result['visible'])


def needles(text):
    tips=[parse(row) for row in records(text,'NEEDLE')]
    trees=[parse(row) for row in records(text,'RIVER_TREE')]
    portraits=[parse(row) for row in records(text,'PORTRAIT') if row.startswith('id=')]
    falls=[parse(row) for row in records(text,'FALL')]
    assert len(tips)==len(portraits)==len(falls)==len(SEEDS)
    for seed,sample,tree,fall in zip(SEEDS,tips,portraits,falls):
        assert int(sample['seed'])==seed
        assert all(sample[k]==tree[k] for k in ('id','model','reach'))
        source=[row for row in trees if row['id']==tree['id'] and row['model']==tree['model']]
        assert len(source)==1 and source[0]['lod']=='0'
        assert 0<int(sample['heads'])<=int(source[0]['moved'])
        assert sample['fall']==fall['reach']
        assert int(sample['reach'])==(1 if seed==17437 else 0) and sample['fall']=='0'
        assert all(int(sample[k])>=0 for k in ('block','face','patch'))
        assert 2<=int(sample['local'])<=int(sample['vertex'])<65536
        assert sample['blocked'] in ('0','1')
        tip,wet=[tuple(map(float,sample[k].split(','))) for k in ('tip_cm','wet_cm')]
        assert len(tip)==len(wet)==3
        d=math.dist(tip,wet)
        assert 0<d<1600 and abs(d-float(sample['gap_cm']))<.0003
        print(seed,tree['id'],'reach',sample['reach'],'rest gap cm',round(d,2),
              'horizontal',round(math.dist(tip[:2],wet[:2]),2),'blocked',sample['blocked'])


def crest(text):
    samples=[parse(row) for row in records(text,'CREST')]
    assert len(samples)==len(SEEDS)
    for seed,row in zip(SEEDS,samples):
        assert int(row['seed'])==seed and int(row['samples'])==53*9*48


def match(old,new):
    for name in ('GRID','WALK','FIELD','TREE','GROVE','UNDERSTORY','FLOOR_GPU','FLOOR_ROW',
                 'SITE','PORTRAIT','BOOKMARK','STONE','CRAG','CRAG_VIEW','TALUS','TALUS_VIEW'):
        a,b=records(old,name),records(new,name)
        assert a and a==b,name
    legs=lambda s:[re.sub(r'(actor|floor)=\d+ ', '', line) for line in records(s,'BODY')]
    assert legs(old)==legs(new)
    photos=lambda t:re.findall(r'GENESIS_PHOTO position=([^\r\n]+)',t)
    assert len(photos(new))==12 and photos(new)==photos(old)
    assert not records(old,'JET')
    grass_audit(new)
    jets(new)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for arg in ('control','trial','photos'):
        p.add_argument(arg,type=Path)
    p.add_argument('--breakup',action='store_true')
    p.add_argument('--needles',action='store_true')
    p.add_argument('--crest',action='store_true')
    args=p.parse_args()
    runs=[]
    for f in (args.control,args.trial):
        check(f,SEEDS,True,True,args.photos if f==args.trial else None,True)
        runs.append(f.read_text(encoding='utf8',errors='replace'))
        inspect(runs[-1],SEEDS)
    match(*runs)
    if args.breakup: breakup(runs[1])
    if args.needles: needles(runs[1])
    if args.crest: crest(runs[1])
    print('PASS matched banks, trees, poses, walks and airborne sheets')
