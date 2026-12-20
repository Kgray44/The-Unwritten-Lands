"""Exercise CoastalWalk on synthetic receipts and the actual prior herd paths."""
from pathlib import Path
import runpy
import sys

walk = runpy.run_path(str(Path(__file__).with_name('CoastalWalk.py')))
key = 277067188
ids = walk['family'](key)
world = '0123456789abcdef'*2


def fixture():
    lines = []
    for i in range(95):
        t = i/24.
        run = 41<=i<71
        threat = 36<=i<73
        x = 4400.+min(30,max(0,i-40))*11.
        distance = 4000.-min(32,max(0,i-12))*45.
        if i==36:
            lines.append(f'WILDS_HERD key={key} serial=2 escape=1 clock=1.500 duration=1.292 choices=2')
        for j,member in enumerate(ids):
            lines.append(f'WILDS_PATH kind=8 id={member} time={t:.5f} xyz={x:.2f},{100+j*125},874 valid=1 effort=0.0')
        lod = int(i<24)
        lines.append(f'WILDS_COASTAL world={world} key={key} member={ids[0]} t={t:.5f} preview=0 '
                     f'lod={lod} faces={10500 if lod else 46000} x={x:.2f} y=100.00 z=800.00 '
                     f'range={distance} neck={94.+.1*i:.3f} run={int(run)} alarm={int(threat)} '
                     f'travel={.9 if run else 0.} listen={.9 if threat else 0.} feed={0. if threat else .48}')
        if i==0:
            lines.append(f'WILDS_STAG member={ids[0]} active=1 time=0.0000')
        if i==10:
            lines.extend(('GENESIS_PHOTO position=X=42','FIELD_CAMERA Checking photograph'))
        if i==12:
            lines.append('FIELD_PRINT ok=1 size=1920x1080 throughVerificationMs=80.1')
    return '\n'.join(lines+['LogExit: Exiting.'])


def test():
    text = fixture()
    verify = walk['verify']
    assert verify(text,key,False,True)==(95,{0:46000,1:10500})
    assert verify(text.replace('preview=0','preview=1'),key,True,False)[0]==95
    bad = [('faces=46000','faces=300000'),('faces=10500','faces=13000'),('active=1','active=0'),
           ('FIELD_PRINT ok=1','FIELD_PRINT ok=0'),('GENESIS_PHOTO','DELETED'),
           ('FIELD_CAMERA Checking photograph','missing'),('escape=1','escape=0'),('neck=94.100','neck=nan'),
           ('alarm=0','alarm=1'),('run=1','run=0'),('listen=0.9','listen=0.1'),('preview=0','preview=1'),
           ('id='+str(ids[2]),'id=56'),('member='+str(ids[0]),'member=0'),('range=4000.0','range=1600.0'),
           ('LogExit: Exiting.','LogExit: aborted'),('t=0.04167','t=0.60000'),
           ('WILDS_COASTAL world='+world+' key='+str(key)+' member='+str(ids[0])+' t=1.00000','LOST'),
           ('t=0.00000 preview=0 lod=1 faces=10500 x=4400.00','t=0.00000 preview=0 lod=1 faces=10500 x=4350.00')]
    edits = [text.replace(a,b) for a,b in bad]
    edits += [text.replace(world,'1'*32,1),text.replace('WILDS_COASTAL','REMOVED',3)]
    for i,candidate in enumerate(edits):
        try:
            verify(candidate,key,False,True)
        except ValueError:
            continue
        raise AssertionError(i)
    print('PASS 95 synthetic frames, both modes, vetoes',len(edits))


def held_out(path):
    # Earlier real route contains NO stag. Compare range only against a
    # stationary reference eye at the glade origin. No visibility claim.
    by_time = {}
    import math
    with path.open(encoding='utf-8',errors='replace') as src:
        for line in src:
            if 'WILDS_PATH kind=8 ' not in line:
                continue
            row = walk['fields'](line)
            member = int(row['id'])
            if member in ids and row['valid']=='1':
                frame = by_time.setdefault(row['time'],{})
                frame[member] = tuple(map(float,row['xyz'].split(',')))
    legs = [math.hypot(*v[ids[0]][:2])*.01 for v in by_time.values() if len(v)==3]
    assert legs and min(legs)>0.
    print('Prior complete herd frames',len(legs),'XY range m',min(legs),max(legs),
          'in 22 / 48 m',sum(v<22 for v in legs),sum(v<48 for v in legs))


if __name__=='__main__':
    test()
    if len(sys.argv)>1:
        held_out(Path(sys.argv[1]))
