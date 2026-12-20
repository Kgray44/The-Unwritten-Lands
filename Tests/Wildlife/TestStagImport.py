"""Offline checks against Core's private source. No Unreal or generated files."""
from pathlib import Path
import hashlib
import json
import math
import runpy
import struct
import sys

api = runpy.run_path(str(Path(__file__).with_name('StagImport.py')))
path = Path(sys.argv[1])
filtered, bind, target, pivot = api['inspect_source'](path)
assert hashlib.sha256(filtered).hexdigest() == '894a090124e5ff28c26a8d98c66b39ce749270ccc48f696bcab73e6ce1bef3b1'


def decode(data):
    n = struct.unpack_from('<I', data, 12)[0]
    return json.loads(data[20:20+n]), data[20+n:]


old, original = decode(path.read_bytes())
new, payload = decode(filtered)
assert old.pop('animations')[5:] == new.pop('animations') and old == new and payload == original
assert len(bind) == 48 and len(target) == 5 and math.dist(pivot, (15.71584, -30.99121, .01977)) < .001
for name, frames in target.items():
    assert len(frames) == 5 and api['validate_pose'](frames[0], frames[-1], .001, name) < .001
    for toe in ['fronttoel', 'fronttoer', 'reartoel', 'reartoer']:
        motion = max(math.dist(frame[toe], bind[toe]) for frame in frames)
        assert motion > 10. if name in ('Walk', 'Flight') else motion < .001
assert target['Browse'][0]['head'][2] < target['Watch'][0]['head'][2] - 80.


class Clip:
    def __init__(self, name):
        self.get_name = lambda: name


clips = [Clip('SK_Coastal_'+k) for k in api['ACTIONS']]
assert api['match_clips'](reversed(clips))['Flight'] == clips[-1]
for bad in [clips[:-1], clips+[Clip('run')], clips+[clips[0]], [Clip('walk')]+clips[1:]]:
    try:
        api['match_clips'](bad)
    except ValueError:
        continue
    raise AssertionError('accepted an invalid sequence set')
for error in [1., math.nan]:
    try:
        api['validate_pose'](bind, dict(bind, neck01=(error, 0., 0.)), .25, 'bad')
    except ValueError:
        continue
    raise AssertionError('missed a bad neck')
lod = runpy.run_path(str(Path(__file__).with_name('StagLOD.py')))
names = [old['nodes'][i]['name'].replace('.', '_') for i in old['skins'][0]['joints']]
assert lod['anatomy'](names)[:5] == ['frontToe_L', 'frontToe_R', 'rearToe_L', 'rearToe_R', 'neck_01']
print('PASS unchanged BIN and non-animation JSON, five clips, 48 joints, 25 poses, role and geometry vetoes')
