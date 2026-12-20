"""Pure controls for the review adapter. No import or model construction."""
from pathlib import Path
import math
import runpy

a = runpy.run_path(str(Path(__file__).with_name('BeaverImport.py')))
p = dict(chest=(0., 19., 24.), pelvis=(0., -12., 23.), head=(0., 32., 24.),
         tail_base=(0., -21., 18.), tail_tip=(0., -42., 4.),
         front_left=(-8., 15., 2.), front_right=(8., 15., 2.),
         rear_left=(-10., -12., 1.), rear_right=(10., -12., 1.))
roles = {k: k for k in p}
parent = {'tail_tip': 'tail_base', 'tail_base': 'pelvis'}
for name in a['PAWS']:
    parent.update({name: name+'2', name+'2': name+'1', name+'1': 'pelvis'})
align = a['anatomy']
assert align(p, parent, roles) == -90.
assert abs(align({k: (y, -x, z) for k, (x, y, z) in p.items()}, parent, roles)) < .0001


def rejects(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError('expected veto')


rejects(align, p, dict(parent, tail_tip='head'), roles)
rejects(align, p, dict(parent, tail_base='tail_tip'), roles)
rejects(align, p, parent, dict(roles, front_left='front_right'))
rejects(align, p, parent, dict(roles, front_left='rear_left', rear_left='front_left'))
rejects(align, dict(p, rear_right=p['rear_left']), parent, roles)
rejects(align, dict(p, head=(math.nan, 0., 0.)), parent, roles)
rejects(align, {k: (x*.01, y*.01, z*.01) for k, (x, y, z) in p.items()}, parent, roles)
poses = [{k: (x, y+i, z) for k, (x, y, z) in p.items()} for i in range(17)]
rejects(a['inspect_stride'], poses)
for i, frame in enumerate(poses):
    for j, paw in enumerate(a['PAWS']):
        x, y, z = frame[paw]
        frame[paw] = x, y+4*math.sin(i*math.pi/8+j*math.pi), z
assert min(a['inspect_stride'](poses).values()) > 3.9
for i, frame in enumerate(poses):
    frame['rear_left'] = (-10., -12.+i, 1.)
rejects(a['inspect_stride'], poses)
print('PASS two axes, seven anatomy vetoes, stride, rigid slide and frozen paw')
