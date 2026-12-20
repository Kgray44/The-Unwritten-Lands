"""Check submitted bites against the same rabbit's pose and last grass choice."""
from pathlib import Path
import re
import sys
from BrowseGrass import blades
import RabbitWalk

green={i for i,_,_ in blades()}


def check(lines,green=green):
    choices={}
    chews={}
    rows=set()
    used=set()
    no_food=0
    worst=0.
    for line in lines:
        m=re.search(r'WILDS_(BROWSE|NIBBLE|RABBIT) (.*)',line)
        if not m:
            continue
        role,fields=m.groups()
        data=dict(q.split('=',1) for q in fields.split())
        key=data['id']
        tick=float(data['time'])
        row=key,tick
        assert row not in rows
        if role=='BROWSE':
            stem=int(data['blade'])
            repeated=choices.get(key)
            assert repeated is None or tick>repeated[0]
            angle=float(data['yaw'])
            assert abs(angle)<=.34
            if stem==-1:
                assert int(data['item'])==-1 and angle==0.
                no_food+=1
            else:
                assert stem in green and int(data['item'])>=0
                assert 0.<=float(data['gap_cm'])<=2.121
            choices[key]=(tick,stem,angle)
        elif role=='NIBBLE':
            start,stem,angle=choices[key]
            assert start<=tick and stem in green and int(data['blade'])==stem
            assert row not in chews and .01<=float(data['jaw'])<=1.
            assert abs(float(data['turn'])-angle)<.054
            gap=float(data['lip_cm'])
            assert 0.<=gap<2.75
            worst=max(worst,gap)
            chews[row]=start
            used.add((key,start))
        else:
            rows.add(row)
            if row in chews:
                assert int(data['alarm'])==0 and float(data['arc'])==0.
                assert float(data['ears'])<=.01 and float(data['graze'])>=.99
    assert no_food and used and set(chews)<=rows
    assert all(pair in rows for pair in used)
    return no_food,len(used),len(chews),worst


def visit(path):
    RabbitWalk.read(path,True)
    text=Path(path).read_text(errors='replace')
    assert '-NoWildBrowse' not in text and 'WILDS_BROWSE ' in text
    accepted=green
    if '-RabbitSward' in text:
        from Sward import installed
        accepted=set(installed(text))
    elif '-WildBrowse' not in text:
        table=Path(__file__).parents[2]/'Source/UnwrittenLands/Wildlife/MarramFaces.inl'
        accepted={int(line.strip().split(',')[0][1:]) for line in table.read_text().splitlines()}
        assert len(accepted)==113
    return check(text.split('VALLEY_GENESIS recipe=8 digest=845b1ddb')[1].splitlines(),accepted)


def test():
    rows=[
        'WILDS_BROWSE id=8 time=2 item=-1 blade=-1 yaw=0',
        'WILDS_RABBIT id=8 time=2',
        'WILDS_BROWSE id=8 time=3 item=5 blade=2 yaw=-.25 gap_cm=.7',
        'WILDS_NIBBLE id=8 time=3 blade=2 turn=-.25 jaw=.22 lip_cm=.75',
        'WILDS_RABBIT id=8 time=3 alarm=0 arc=0 ears=0 graze=1']
    assert check(rows)==(1,1,1,.75)
    bad=[rows[2:],rows[:2]+rows[3:],rows[:-1],rows[:-1]+rows[-2:],rows+[rows[-1]]]
    for line,k,v in [(0,'item',4),(2,'blade',-1),(2,'yaw',.4),(2,'gap_cm',2.13),
                     (3,'id',7),(3,'blade',1),(3,'turn',-.1),(3,'jaw',1.1),
                     (3,'lip_cm',3.),(4,'alarm',1),(4,'arc',.1),(4,'ears',.2),(4,'graze',.8)]:
        changed=rows.copy()
        changed[line]=re.sub(k+r'=\S+',k+'='+str(v),rows[line])
        bad.append(changed)
    for sequence in bad:
        try:
            check(sequence)
        except (KeyError,AssertionError):
            continue
        raise AssertionError(sequence)
    print(len(bad),'damaged cases rejected')


if __name__=='__main__':
    test()
    for path in sys.argv[1:]:
        print('bare searches, accepted bouts, jaw samples, peak lip gap cm',visit(path))
