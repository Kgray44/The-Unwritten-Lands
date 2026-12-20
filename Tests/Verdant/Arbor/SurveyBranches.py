"""Check the same six walks across Unreal, the off-line build and a detail change."""
import argparse
from pathlib import Path
import re

def rows(s, key):
    return [dict(p.split('=',1) for p in line.split()) for line in
            re.findall(r'(?m)\b'+key+r' ([^\r\n]+)',s)]

def check(control, proof, trial, river):
    # SurveyGrid.cpp /DSURVEY_RIVER emits the selected mesh counts and all
    # eligible bank spruces at all four levels, in population order.
    r=rows(proof,'RIVER')
    rocks=rows(proof,'site=\\d')
    assert len(rocks)==6 and len(r)%4==0 and r
    detail=rows(proof,'BRANCH')
    chosen=rows(proof,'PORTRAIT')
    if chosen:
        assert len(chosen)==3
        for image in chosen:
            key=image['id']
            observation,=[t for t in rows(trial,'PROVINCE_PORTRAIT') if t.get('id')==key]
            assert all(image[k]==observation[k] for k in ('arms','model','reach'))
            assert 0<=int(observation['view'])<int(image['views'])
            assert any(p['id']==key and p['lod']=='0' and p['model']==image['model'] and
                       p['arms']==image['arms'] and int(p['moved'])>0 for p in r)
            detail=[p for p in detail if p['id']!=key]
            detail.append(dict(id=key,lod='0',vertices=image['vertices'],tris=image['tris']))
    target={p['id']:p for p in detail}
    assert target and len(target)==len(detail)
    def walk(s):
        assert 'LogExit: Exiting.' in s and not re.search('Fatal error|Ensure condition failed|Log.*: Error:|PROVINCE_TRUNK refused',s)
        return re.findall(r'PROVINCE_(?:FIELD|GRID|WALK|SITE) [^\r\n]+',s)
    assert walk(control)==walk(trial) and walk(control)
    old,new=[rows(t,'PROVINCE_TREE') for t in (control,trial)]
    assert len(old)==len(new)==1974 and len({x['id'] for x in old})==len(old)
    changed=[]
    for a,b in zip(old,new):
        choice=target.get(a['id'])
        if not choice:
            assert a==b
            continue
        assert a['form']=='101' and int(choice['lod'])<int(a['lod'])
        assert dict(a,lod=choice['lod'],v=choice['vertices'],tris=choice['tris'])==b
        changed.append(choice)
    assert sorted(detail,key=lambda t:t['id'])==sorted(changed,key=lambda t:t['id'])
    start=0
    totals=[rows(t,'PROVINCE_GROVE') for t in (control,trial)]
    assert all(len(t)==6 for t in totals)
    for a,b,expected in zip(*totals,rocks):
        assert a['stamp']==expected['stamp'] and a['vertices']==expected['vertices']
        assert a['recipe']=='6901' and b['recipe']==('8401' if river else '6901')
        assert dict(a,recipe=b['recipe'],sections=b['sections'],vertices=b['vertices'])==b
        end=start+sum(int(a[k]) for k in ('spruce','maple','birch'))
        cost=sum((24000,8000)[int(t['lod'])] for t in new[start:end] if t['id'] in target)
        assert int(b['sections'])>0 and cost<=64000+24000*sum(p["id"] in {x["id"] for x in chosen} for p in new[start:end])
        assert int(b['vertices'])==sum(int(t['v']) for t in new[start:end])<=640000+cost
        start=end
    assert start==len(old)
    # Survey opens on a random draft. It may finish growing even though
    # the tester types a seed before walking. Use only the last complete
    # worker result belonging to each opened grid.
    parts=trial.split("PROVINCE_GRID seed=")
    assert len(parts)==4
    actual=[]
    for part in parts[:-1]:
        selected_area=part.rsplit('PROVINCE_TILES ',1)[1]
        assert selected_area.count('PROVINCE_RELIEF surface=1 forest=1')==1
        actual.extend(rows(selected_area,'PROVINCE_RIVER_TREE'))
    by_id={p['id']:p for p in new}
    selected=[p for p in r if p['lod']==by_id[p['id']]['lod']]
    assert len(selected)*4==len(r)
    if river:
        assert len(actual)==len(selected) and any(int(p['moved'])>0 for p in actual)
        for u,v in zip(actual,selected):
            assert u=={k:v[k] for k in ('id','model','lod','moved','max_cm')}
            assert u['model']==by_id[u['id']]['model']
    else:
        assert not actual
    print('stable trees',len(old),'upgraded',len(detail),'banks',len(selected),
          'changed river meshes',sum(int(p['moved'])>0 for p in actual))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('control','proof','trial'):
        p.add_argument(k,type=Path)
    p.add_argument('--river',action='store_true')
    args=p.parse_args()
    check(*(x.read_text(encoding='utf8',errors='replace') for x in (args.control,args.proof,args.trial)),args.river)
