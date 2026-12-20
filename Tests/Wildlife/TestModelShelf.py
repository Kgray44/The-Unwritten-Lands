"""No Unreal or model access. Exercise the review of required roles and paths."""
import runpy
from pathlib import Path

m=runpy.run_path(str(Path(__file__).with_name('ModelShelf.py')))
rows=m['MODELS']
spec=m['spec']
assess=m['assess']
assert {row.species for row in rows if row.species!=9}==set(range(9))|set(range(32,39))
assert [row.model for row in rows if row.species==8]==['CoastalStag','CoastalDoe','CoastalCalf']
assert set(m['AMBIENT'])=={'Gnat','Bee'}
assert len(rows)==len({row.file.casefold() for row in rows})==19
for row in rows:
    joints={j:'bind_'+j for j in row.joints}
    clips={k:'act_'+k for k in row.moves}
    result=assess(row.model,joints,clips)
    assert not result['missing_joints'] and not result['missing_moves']
    del clips[row.moves[-1]]
    assert assess(row.model,joints,clips)['missing_moves']==[row.moves[-1]]
water=assess('NorthAmericanBeaver',{},dict(walk='a',run='b',idle='c',sniff='d',sit='e'))
assert water['missing_moves']==['Swim','Surface','TailSlap','Dive','TurnInWater','HaulOut']
assert 'Enter' in assess('BrushRabbit',{},dict(Burrow='advertised'))['missing_moves']
assert 'BarkDown' in assess('PineSquirrel',{},dict(Climb='advertised'))['missing_moves']
for args in [('PineSquirrel',dict(front_left='paw',front_right='PAW'),{}),
             ('PineSquirrel',{},dict(BarkUp='a',BarkDown='A')),
             ('Deer',{},{}),('Bee',{},{}),('Horse',{},dict(Trot=None))]:
    try:
        assess(*args)
    except ValueError:
        continue
    raise AssertionError(args)
print('PASS 16 species, three deer bodies, one horse, two ambient exclusions, incomplete and aliased roles')
