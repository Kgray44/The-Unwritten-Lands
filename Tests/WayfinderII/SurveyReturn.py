"""Second-process return through the visible survey menu and both saved shortcuts."""
import argparse
from pathlib import Path
import math
import re
import struct
import zlib

FORMAT = '<4I2Q6QIB15dI'


def decode(data,cliffs=False,talus=False,pluck=False,bedding=False,plunge=False):
    assert talus or not bedding
    assert cliffs or not talus
    assert len(data)==struct.calcsize(FORMAT)==209
    magic,seed,version,chart,layout,terrain,home,upper,plants,low,tree,model,art,site,*tail=struct.unpack(FORMAT,data)
    assert magic==0x01564c55 and version==(0x504c4331 if pluck else 0x53540201) and zlib.crc32(data[:-4])==tail.pop()
    assert all((chart,layout,terrain,home,upper,plants,low,tree,model)) and site==2 and art==(8401 | (3<<16 if cliffs else 0) | (1<<18 if talus else 0) | (1<<19 if bedding else 0) | (1<<20 if plunge else 0))
    for k in range(0,15,5):
        assert all(math.isfinite(v) and abs(v)<=r for v,r in zip(tail[k:k+5],(102400,102400,100000,78,180)))
        assert tail[k+3]>=-72
    return (seed,terrain,home,upper,plants,low,tree,model,tail)


def commands():
    items=[]
    def action(t,k):
        items.append(f'{t}:Genesis.BookRoute {k}')
    def choose(t,n):
        for i in range(n):
            action(t+5*i,'Down')
        action(t+45,'Enter')
    choose(205,6)
    action(1152,'Frame')
    choose(1160,5) # Latest view, following Walk
    action(2050,'Frame')
    choose(2060,4)
    for t,k in [(2330,'Frame'),(2340,'HoldO'),(2341,'LiftO'),(2390,'HoldT'),(2391,'LiftT'),
                (2410,'Frame'),(2440,'HoldF'),(2441,'LiftF'),(2470,'Frame'),(2495,'Escape'),
                (2530,'Frame'),(2550,'Escape')]:
        action(t,k)
    print(','.join(items))


def check(before,after,folder,cliffs=False,talus=False,pluck=False,bedding=False,plunge=False):
    first,again=[p.read_text(encoding='utf8',errors='replace') for p in (before,after)]
    assert before!=after and 'PROVINCE_RESTORE ' not in first and 'PROVINCE_BOOKMARK ' not in again
    for text in (first,again):
        assert 'LogExit: Exiting.' in text
        assert not re.search(r'Fatal error|Ensure condition failed|Log.*: Error:|PROVINCE_TRUNK refused',text)
    def rows(text,key):
        return re.findall(r'PROVINCE_'+key+r' ([^\r\n]+)',text)
    def unpack(record):
        return dict(x.split('=',1) for x in record.split())
    paths=sorted(folder.glob('*.view'))
    assert len(paths)==len(rows(first,'BOOKMARK')) and paths
    seed,terrain,home,upper,plants,low,tree,model,poses=decode(paths[-1].read_bytes(),cliffs,talus,pluck,bedding,plunge)
    if pluck:
        for text in (first,again):
            ledger=[r for r in rows(text,'PLUCK') if r.startswith(f'seed={seed} ground={terrain:016x} ')]
            assert [unpack(r)['reach'] for r in ledger]==['0','1','2']
    for name in ('CRAG','SHINGLE'):
        saved,restored=rows(first,name),rows(again,name)
        assert bool(saved)==cliffs and restored==saved[-1:],name
    if talus: assert cliffs
    debris=rows(first,'TALUS')
    assert bool(debris)==talus and rows(again,'TALUS')==debris[-1:]
    if plunge:
        # Restoring a spruce may never draw the falls. The installed river
        # still has to match the saved split and hold the same landing.
        split,=rows(again,'BRINK')
        assert split==rows(first,'BRINK')[-1]
        for tag in ('JET','FALL'):
            saved=[line for line in rows(first,tag) if line.startswith(
                f'seed={seed} ' if tag=='JET' else f'terrain={terrain:016x} ')]
            assert len(saved)==1 and saved[-1]==rows(again,tag)[-1]
    else:
        assert not rows(again,'BRINK')
    restore,=rows(again,'RESTORE')
    assert restore==rows(first,'BOOKMARK')[-1]
    assert f'site=2 tree={tree} ' in restore
    grid,=rows(again,'GRID')
    assert grid==rows(first,'GRID')[-1] and grid.startswith(f'seed={seed} ')
    assert f'ground={terrain:016x}' in again
    assert len(rows(again,'GROVE'))==2
    assert [unpack(s)['stamp'] for s in rows(again,'GROVE')]==[f'{v:016x}' for v in (home,upper)]
    assert [unpack(s)['patch'] for s in rows(again,'FLOOR_GPU')]==[f'{v:016x}' for v in (plants,low)]
    for key in ('FLOOR_GPU','FLOOR_ROW','GROVE','TREE','FIELD'):
        a,b=rows(first,key),rows(again,key)
        assert b and b==a[-len(b):],key
    assert len([s for s in rows(again,'TREE') if s.startswith(f'id={tree} model={model:016x} form=101 ') and ' lod=0 ' in s])==1
    assert 'saved=1' in rows(again,'PHOTO')[0]
    frames=re.findall(r'GENESIS_PHOTO position=([^\r\n]+)',again)
    assert len(frames)==1 and frames[0]==re.findall(r'GENESIS_PHOTO position=([^\r\n]+)',first)[-1]
    def same(p,expected):
        assert math.dist([float(v) for v in p],expected)<.002
    here=unpack(restore)
    same(here['feet'].split(',')+[here['pitch'],here['yaw']],poses[:5])
    back,=rows(again,'PORTRAIT')
    point=unpack(back)
    assert point['back']=='1'
    same([point[k] for k in 'xyz'],poses[10:13])
    end,=rows(again,'WALK')[1:]
    foot=unpack(end)
    assert foot['exit']==foot['restored']=='1' and foot['steps']=='0'
    same([foot[k+'_cm'] for k in 'xyz'],poses[5:8])
    assert len(rows(again,'SITE'))==1 and rows(again,'SITE')[0].startswith('falls=0 ')
    print('PASS restored seed',seed,'spruce',tree,'camera, plants, terrain and both returns')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',type=Path,nargs=3,metavar=('FIRST','RESTART','SURVEY_PROBE'))
    parser.add_argument('--cliffs',action='store_true')
    parser.add_argument('--talus',action='store_true')
    parser.add_argument('--pluck',action='store_true')
    parser.add_argument('--bedding',action='store_true')
    parser.add_argument('--plunge',action='store_true')
    args=parser.parse_args()
    if args.check:
        check(*args.check,cliffs=args.cliffs,talus=args.talus,pluck=args.pluck,bedding=args.bedding,plunge=args.plunge)
    else:
        commands()
