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
    args=p.parse_args()
    runs=[]
    for f in (args.control,args.trial):
        check(f,SEEDS,True,True,args.photos if f==args.trial else None,True)
        runs.append(f.read_text(encoding='utf8',errors='replace'))
        inspect(runs[-1],SEEDS)
    match(*runs)
    print('PASS matched banks, trees, poses, walks and airborne sheets')
