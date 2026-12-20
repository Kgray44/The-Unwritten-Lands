"""Compare the erosion trial with an independent full grid and the original player route."""
import argparse
from pathlib import Path
import re
from CragWalk import records, SEEDS
from SurveyWalk import check
from SurveyBody import inspect

HEX = r'[0-9a-f]{16}'


def reference(grid, logs):
    groups = re.split(r'^PLC1 grid seed=(\d+) ground=('+HEX+r')\n',grid,flags=re.M)
    assert len(groups)==10 and grid.rstrip().endswith('PLC1 grid passed')
    expected, ledgers = {}, {}
    for i, seed in enumerate(SEEDS):
        key, ground, names = groups[3*i+1:3*i+4]
        assert int(key)==seed and int(ground,16)
        rows = re.findall(r'^site=(\d) spruce=\d+ maple=\d+ birch=\d+ vertices=\d+ stamp=([0-9a-f]+)$',names,re.M)
        assert [n for n,_ in rows]==['0','1'] and names.count('site=')==2
        expected[seed] = ground, tuple(v.zfill(16) for _,v in rows)
        assert all(int(v,16) for _,v in rows)
        detail = logs[seed].splitlines()
        assert len(detail)==5 and detail[-1]==f'PLC1 replay seed={seed} passed'
        result = re.fullmatch(r'PLC1 changed=(\d+) steep=(\d+)->(\d+) terrain='+ground,detail[3])
        assert result and int(result[1])>0 and int(result[3])>=int(result[2])
        for reach in range(3):
            row = re.fullmatch(fr'PLC1 seed={seed} r={reach} nodes=(\d+) cut=(\d+) kept=(\d+) deposits=(\d+)',detail[reach])
            assert row
            nodes,cut,kept,deposits = map(int,row.groups())
            assert cut>=kept>=2*deposits and (not reach and nodes>0 or reach)
            ledgers[seed,reach] = (nodes,cut,kept,deposits)
    return expected, ledgers


def verify(text, expected, ledgers):
    # A rolled preview can finish in the background. Only the three
    # selected seeds can satisfy a walk, in order and before installation.
    pending = []
    for match in re.finditer(r'PROVINCE_(PLUCK|GRID) ([^\r\n]+)', text):
        kind, line = match.groups()
        if kind=='GRID':
            seed = int(line.split()[0].split('=')[1])
            assert pending==[(seed,i) for i in range(3)]
            pending.clear()
        else:
            row = re.fullmatch(r'seed=(\d+) ground=('+HEX+r') reach=(\d) cuts=(\d+) removed_l=(\d+) retained_l=(\d+) deposits=(\d+)',line)
            assert row
            seed,reach = int(row[1]),int(row[3])
            if seed in expected:
                assert row[2]==expected[seed][0] and reach in range(3)
                assert tuple(map(int,row.groups()[3:]))==ledgers[seed,reach]
                pending.append((seed,reach))
    assert not pending and len(records(text,'GRID'))==len(SEEDS)


def compare(control, trial):
    for tag in ('GRID','SITE','FOAM','BODY','WALK','FALL'):
        def fields(text):
            return [re.sub(r'\b(?:(?:actor|floor)=\d+|(?:terrain|ground)='+HEX+r') ', '', r)
                    for r in records(text,tag)]
        assert fields(control) and fields(control)==fields(trial),tag
    shots=lambda text: re.findall(r'GENESIS_PHOTO position=([^\r\n]+)',text)
    assert len(shots(trial))==12 and shots(control)==shots(trial)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for field in ('native','control','trial','photos'):
        p.add_argument(field,type=Path)
    args=p.parse_args()
    ref, ledgers = reference((args.native/'Grid.log').read_text(),
        {s:(args.native/f'PLC{s}.log').read_text() for s in SEEDS})
    original = args.control.read_text(encoding='utf8',errors='replace')
    actual = args.trial.read_text(encoding='utf8',errors='replace')
    verify(actual,ref,ledgers)
    check(args.control,SEEDS,True,True,None,True)
    check(args.trial,SEEDS,True,True,args.photos,True,erosion=ref)
    for text in (original,actual):
        inspect(text,SEEDS)
        assert len(records(text,'BOOKMARK'))==3==text.count('PROVINCE_BOOKMARK site=2')
    compare(original,actual)
    print('PASS independent erosion and six groves, matched player paths and photos')
