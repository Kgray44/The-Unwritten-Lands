"""Compare the same three occupied banks with and without additional recruits."""
import argparse
from pathlib import Path
from CragWalk import records,parse,SEEDS,inspect,check


def survey(path,folder):
    check(path,SEEDS,True,True,folder,True)
    log=path.read_text(encoding='utf8',errors='replace')
    inspect(log,SEEDS)
    groups=[parse(r) for r in records(log,'GROVE')]
    native=[parse(r) for r in records(log,'UNDERSTORY')]
    packed=[parse(r) for r in records(log,'FLOOR_GPU')]
    assert len(groups)==len(native)==len(packed)==6
    result={}
    for g in groups:
        stamp=g['stamp']
        n,=[x for x in native if x['adults']==stamp]
        p,=[x for x in packed if x['adults']==stamp]
        assert n['patch']==p['patch'] and n['native']=='1'
        rows=[x for x in map(parse,records(log,'FLOOR_ROW')) if x['adults']==stamp]
        assert len(rows)==int(p['verified'])==int(n['rows'])<=72
        assert len({(x['code'],x['render']) for x in rows})==len(rows)
        assert len({x['id'] for x in rows})==len(rows)
        assert sum(int(n[k]) for k in ('pine','birch','curl','fan'))<=48
        result[stamp]={x['id']:tuple(x[k] for k in ('parent','code','x','y','z')) for x in rows}
    assert sum(map(len,result.values()))==len(records(log,'FLOOR_ROW'))
    return log,result


def compare(control,trial,folder):
    a,before=survey(control,None)
    b,after=survey(trial,folder)
    for tag in ('TREE','GROVE','FIELD','GRID','WALK','SITE','FALL','CRAG','SHINGLE','BOOKMARK','PORTRAIT'):
        assert records(a,tag) and records(a,tag)==records(b,tag),tag
    assert not records(a,'SHELF')
    assert list(before)==list(after)
    total=0
    for i,stamp in enumerate(before):
        control_rows=before[stamp]
        current=after[stamp]
        if i%2==0:
            assert control_rows==current
            continue
        assert control_rows.items()<=current.items()
        seed=SEEDS[i//2]
        receipt,=[r for r in map(parse,records(b,'SHELF')) if int(r['seed'])==seed]
        extra=current.keys()-control_rows.keys()
        n=len(extra)
        assert n==int(receipt['toe'])+int(receipt['lip']) and n%2==0 and n<=16
        assert n<=int(receipt['fit'])<=int(receipt['tested'])
        assert n==int(receipt['young'])+int(receipt['fern'])
        assert all(current[key][1] in ('114','314','503','504') and ((int(key)>>22)&15)>=14 for key in extra)
        assert sum(current[k][1] in ('114','314') for k in extra)==int(receipt['young'])
        print(seed,len(control_rows),'prior plants retained, new toe/lip',receipt['toe'],receipt['lip'])
        total+=n
    print('additional plants',total)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for k in ('control','trial','photos'):
        parser.add_argument(k,type=Path)
    args=parser.parse_args()
    compare(args.control,args.trial,args.photos)
