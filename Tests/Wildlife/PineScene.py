"""Check one editor crossing and its actual screenshots. This grants no habitat."""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import PineCrossing as pine
import PineGlade as glade

require=glade.require


def commands(detail):
    base=glade.view['commands']()
    end='1820:Genesis.BookRoute RidgeEye'
    require(base.count(end)==1,'changed storm route')
    return base.replace(end,''.join(f'{i}:Shot,' for i in range(1605,1711 if detail else 1667))+end)


def check(log,folder,detail):
    ids,_=glade.check(log)
    args,=re.findall(r'LogInit: Command Line: (.+)',log)
    require({'-PineGladeMotion','-PineGlade','-PineSpring','-PineWindfall','-fps=24',
             '-RenderOffscreen','-unattended','-BookRoute'}<=set(args.split()) and
            ('-PineGladeDetail' in args.split())==detail,'different study')
    ready,=re.finditer(r'PINE_READY generation=(\d+) start=(\d+)',log)
    plants,=re.finditer(r'STORM_PLANTS world=\w+ generation=(\d+) ',log)
    require(ready[1]==plants[1] and len(ids)==22,'stale survey')
    rate=60 if detail else 24
    samples=list(struct.iter_unpack('<I10f',pine.crossing(rate)))
    rows=[line for line in log.splitlines() if 'PINE_PREVIEW ' in line]
    require(len(rows)==len(samples) and ready.start()<plants.start()<log.index(rows[0])
            and log.index(rows[-1])<log.index('WOODLAND_RETIRE '),'missing frame or expired scene')
    # Engine prefixes wrap after 1000 frames. Match only the crossing burst.
    burst=log[log.index(rows[0]):log.index('REGION_SITE name=StormRight')]
    captures={}
    for frame,number in re.findall(r'\]\[\s*(\d+)\].*Tracing Screenshot "ScreenShot(\d+)" taken with size: 1280 x 720',burst):
        captures.setdefault(int(frame),[]).append(int(number))
    seen=set()
    for i,(line,(action,t,*_)) in enumerate(zip(rows,samples,strict=True)):
        frame=int(re.search(r'\]\[\s*(\d+)\]',line)[1])
        fields=dict(token.split('=') for token in line.split('PINE_PREVIEW ')[1].split())
        require(frame==(int(ready[2])+i)%1000 and fields['event']=='9537249463941399647'
                and fields['generation']==ready[1] and int(fields['plants'])==len(ids)
                and int(fields['frame'])==i and int(fields['action'])==action
                and abs(float(fields['phase'])-t)<.000002,'mismatched playback')
        require(captures.get(frame)==[10+i],'missing or ambiguous shot')
        raw=(folder/f'ScreenShot{10+i:05}.png').read_bytes()
        require(raw.startswith(b'\x89PNG\r\n\x1a\n') and struct.unpack_from('>II',raw,16)==(1280,720),'bad screenshot')
        seen.add(hashlib.sha256(raw).digest())
    require(len(seen)==len(rows),'duplicate shot')
    return ids


if __name__=='__main__':
    opt=argparse.ArgumentParser(description=__doc__)
    opt.add_argument('--detail',action='store_true')
    opt.add_argument('--check',nargs=2,type=Path,metavar=('LOG','SHOTS'))
    opts=opt.parse_args()
    if opts.check:
        source,shots=opts.check
        community=check(source.read_text(encoding='utf-8-sig',errors='replace'),shots,opts.detail)
        print('PASS six clips,',95 if opts.detail else 38,'frames and',len(community),'neighbours')
    else:
        print(commands(opts.detail))
